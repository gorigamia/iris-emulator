#include "JaguarSystem.h"
#include "JaguarCD.h"

#include "jaguar.h"
#include <tom.h>
#include "jerry.h"
#include "dsp.h"
#include "gpu.h"
#include "blitter.h"
#include <memory.h>
#include <settings.h>
#include "joystick.h"
#include "dac.h"
#include "file.h"
#include "event.h"
#include "modelsBIOS.h"
#include "log.h"
#include "AppSettings.h"
#include "SDLInput.h"
#include "m68000/m68kinterface.h"

#include <cstdio>
#include <cstring>
#include <algorithm>
#include <filesystem>
#include <fstream>

VJSettings vjs{};
extern bool        jaguarCartInserted;
extern uint32_t    jaguarMainROMCRC32;
extern uint32_t    jaguarRunAddress;


uint32_t JaguarSystem::cartridgeCRC() const { return jaguarMainROMCRC32; }
uint32_t JaguarSystem::programCounter() const { return m68k_get_reg(nullptr,M68K_REG_PC); }

JaguarSystem::JaguarSystem()
    : m_framebuffer(kTexW * kTexH, 0xFF000000)
{
    if (AppSettings::instance().getBool("Jaguar/DebugLog", false))
        LogInit("jaguar_iris.log");
}

JaguarSystem::~JaguarSystem()
{
    stop();
    if (m_initialized) {
        JaguarCDClose();
        JaguarDone();
        m_initialized = false;
    }
    LogDone();
}

bool JaguarSystem::loadROM(const std::string& path)
{
    if (m_initialized) {
        JaguarCDClose();
        JaguarDone();
        m_initialized = false;
    }

    AppSettings& qs = AppSettings::instance();
    memset(&vjs, 0, sizeof(vjs));
    vjs.hardwareTypeNTSC        = (qs.getString("Jaguar/TVStandard", "NTSC") != "PAL");
    vjs.GPUEnabled              = qs.getBool("Jaguar/GPUEnabled", true);
    vjs.DSPEnabled              = qs.getBool("Jaguar/DSPEnabled", true);
    vjs.usePipelinedDSP         = qs.getBool("Jaguar/PipelinedDSP", false);
    vjs.audioEnabled            = qs.getBool("Audio/Enabled", true);
    vjs.useJaguarBIOS           = qs.getBool("Jaguar/UseBIOS", false);
    vjs.useRetailBIOS           = qs.getBool("Jaguar/RetailBIOS", false);
    vjs.DRAM_size               = 0x200000;
    vjs.jaguarModel             = JAG_M_SERIES;
    vjs.biosType                = qs.getBool("Jaguar/KSeries",false) ? BT_K_SERIES : BT_M_SERIES;
    vjs.allowM68KExceptionCatch = false;
    vjs.allowWritesToROM        = true;

    {
        std::string ep = qs.getString("Jaguar/EEPROMPath", "eeproms");
        if (ep.empty()) ep = "eeproms";
        if (ep.back() != '/' && ep.back() != '\\') ep += '/';
        std::error_code ec;
        std::filesystem::create_directories(ep, ec);
        if (ec || ep.size() + 16 >= sizeof(vjs.EEPROMPath)) return false;
        strncpy(vjs.EEPROMPath, ep.c_str(), MAX_PATH - 1);
    }

    jaguarCartInserted = true;
    JaguarInit();
    m_initialized = true;

    JaguarSetScreenBuffer(m_framebuffer.data());
    JaguarSetScreenPitch(kTexW);

    printf("JaguarSystem: loading ROM %s\n", path.c_str());
    extern uint32_t jaguarROMSize;
    try {
        printf("JaguarSystem: calling JaguarLoadFile...\n");
        std::string pathMut = path; // mutable copy
        auto ext=std::filesystem::path(path).extension().string();
        std::transform(ext.begin(),ext.end(),ext.begin(),[](unsigned char c){return char(std::tolower(c));});
        bool loadResult;
        if(ext==".cue"){
            jaguarCartInserted=false;
            jaguarROMSize=jaguarMainROMCRC32=0;
            loadResult=JaguarCDBoot(path,jaguarRunAddress);
        }else loadResult=JaguarLoadFile(&pathMut[0]);
        printf("JaguarSystem: JaguarLoadFile returned: %d\n", loadResult);
        printf("JaguarSystem: ROM size: %u\n", jaguarROMSize);
        printf("JaguarSystem: CRC32: %08X\n", jaguarMainROMCRC32);
        if (!loadResult) {
            printf("JaguarSystem: failed to load %s\n", path.c_str());
            JaguarCDClose();
            JaguarDone();
            m_initialized = false;
            return false;
        }
        printf("JaguarSystem: ROM loaded successfully. CRC32: %08X\n", jaguarMainROMCRC32);
    } catch (...) {
        printf("JaguarSystem: FATAL CRASH in JaguarLoadFile for %s\n", path.c_str());
        return false;
    }
    printf("JaguarSystem: ROM loaded, CRC32: %08X\n", jaguarMainROMCRC32);

    std::filesystem::path fp(path);
    m_activePatch = !jaguarMainROMCRC32 ? nullptr : JaguarHackDB::find(jaguarMainROMCRC32, fp.filename().string());
    // Filename matches are useful for discovery, but only use a verified
    // image for timing-sensitive blitter defaults. An explicit setting wins.
    const bool exact = m_activePatch && m_activePatch->crc32 == jaguarMainROMCRC32;
    extern uint32_t irisGPUWaitPC;
    irisGPUWaitPC = exact ? m_activePatch->compat.gpu_wait_pc : 0;
    BlitterSetTiming(exact && m_activePatch->compat.timed_blits);
    DSPSetIgnoreHaltedIRQ(exact && m_activePatch->compat.ignore_halted_dsp_irq);
    const bool original = exact && m_activePatch->compat.use_original_blitter;
    vjs.useFastBlitter = qs.getBool("Jaguar/FastBlitter", original);
    if (m_activePatch)
        printf("JaguarSystem: hack active for %s\n", m_activePatch->name.c_str());

    m_doomInStall      = false;
    m_doomTicStall     = 0;
    m_cfInGame         = false;
    m_cfCurrentFbAddr  = 0;
    m_cmUploadPrgAddr  = 0;
    m_cmCurrentBufAddr = 0;

    printf("JaguarSystem: resetting core...\n");
    vjs.useJaguarBIOS = vjs.useJaguarBIOS && jaguarCartInserted &&
                        jaguarROMSize >= 0x100000 && jaguarROMSize % 0x100000 == 0 &&
                        !(exact && m_activePatch->compat.raw_load_address) &&
                        JaguarReadLong(0x800404)==jaguarRunAddress;
    if (vjs.useJaguarBIOS) {
        auto bios = qs.getString("Jaguar/BIOSFile","");
        if (bios.empty()) {
            if (!SelectBIOS(vjs.biosType)) return false;
        } else {
            extern uint8_t jagMemSpace[];
            auto rom = jagMemSpace + 0xe00000;
            std::ifstream file(std::filesystem::u8path(bios),std::ios::binary);
            if (!file.read(reinterpret_cast<char*>(rom),0x20000) || file.peek()!=EOF ||
                rom[4] || (rom[5]&0xfe)!=0xe0 || (rom[7]&1)) return false;
        }
    }
    extern double irisProcessorScale;
    irisProcessorScale = std::clamp(qs.getInt("Jaguar/Performance",100),100,200) / 100.0;
    JaguarReset();
    printf("JaguarSystem: core reset complete.\n");
    m_audioEnabled = vjs.audioEnabled;

    memset(m_joypad0, 0, sizeof(m_joypad0));
    memset(m_joypad1, 0, sizeof(m_joypad1));
    std::fill(m_framebuffer.begin(), m_framebuffer.end(), 0xFF000000);

    printf("JaguarSystem: loaded %s CRC32=%08X runAddr=%08X\n",
           fp.filename().string().c_str(), jaguarMainROMCRC32, jaguarRunAddress);
    return true;
}

void JaguarSystem::start()
{
    m_running = true;
    printf("JaguarSystem: start()\n");
    if (m_initialized)
        DACPauseAudioThread(!m_audioEnabled);
}

void JaguarSystem::stop()
{
    m_running = false;
    printf("JaguarSystem: stop()\n");
    if (m_initialized)
        DACPauseAudioThread(true);
}

void JaguarSystem::step()
{
    if (!m_initialized || !m_running) return;
    // The retail BIOS skips its 3D sequence on a button press.
    // Keep Option available as a deliberate skip, including on restart.
    if (vjs.useJaguarBIOS && !m_joypad0[BUTTON_OPTION]) {
        memset(joypad0Buttons, 0, sizeof(m_joypad0));
        memset(joypad1Buttons, 0, sizeof(m_joypad1));
    } else {
        memcpy(joypad0Buttons, m_joypad0, sizeof(m_joypad0));
        memcpy(joypad1Buttons, m_joypad1, sizeof(m_joypad1));
    }
    JaguarExecuteNew();
    m_frameWidth = std::clamp<int>(TOMFinishFrame(), 1, kTexW);
    applyPatches();
}

double JaguarSystem::frameSeconds() const
{
    return vjs.hardwareTypeNTSC ? 525 * 31.777777777e-6 : 625 * 32e-6;
}

const uint32_t* JaguarSystem::getFrameBuffer() const
{
    return m_framebuffer.data();
}

int JaguarSystem::getFrameWidth() const
{
    return m_frameWidth;
}

int JaguarSystem::getFrameHeight() const
{
    return TOMGetVideoModeHeight() * ((TOMGetVP() & 1) ? 1 : 2);
}

void JaguarSystem::applyPatches()
{
    if (!m_activePatch) return;
    const uint32_t pc = m68k_get_reg(nullptr, M68K_REG_PC);
    for (const auto& entry : m_activePatch->patches) {
        if (entry.m68kPC != pc) continue;
        switch (entry.action) {
        case JagPatchAction::Doom_MenuStall:     patch_Doom_MenuStall();     break;
        case JagPatchAction::CF_DrawSky:         patch_CF_DrawSky();         break;
        case JagPatchAction::CF_BufferFlip:      patch_CF_BufferFlip();      break;
        case JagPatchAction::CF_GameBegin:       patch_CF_GameBegin();       break;
        case JagPatchAction::CF_GameEnd:         patch_CF_GameEnd();         break;
        case JagPatchAction::AvP_SetVidParams:   patch_AvP_SetVidParams();   break;
        case JagPatchAction::CM_UploadGPU:       patch_CM_UploadGPU();       break;
        case JagPatchAction::CM_UploadGPUFinish: patch_CM_UploadGPUFinish(); break;
        case JagPatchAction::CM_BgBlit:          patch_CM_BgBlit();          break;
        case JagPatchAction::CM_EndFrame:        patch_CM_EndFrame();        break;
        default: break;
        }
    }
}

void JaguarSystem::patch_Doom_MenuStall()
{
    const uint32_t ticCount = JaguarReadLong(0x00047DA4);
    if (m_doomInStall) {
        if (ticCount >= m_doomTicStall) m_doomInStall = false;
    } else {
        m_doomTicStall = ticCount + 2;
        m_doomInStall  = true;
    }
    if (m_doomInStall)
        m68k_set_reg(M68K_REG_PC, 0x00009CAA - 2);
}

void JaguarSystem::patch_CF_DrawSky()
{
    if (!m_cfInGame) return;
    const uint32_t fbOffset = JaguarReadLong(0x00004044);
    m_cfCurrentFbAddr = 0x000E8000 + fbOffset;
}

void JaguarSystem::patch_CF_BufferFlip()  { m_cfCurrentFbAddr = 0; }
void JaguarSystem::patch_CF_GameBegin()   { m_cfInGame = true; }
void JaguarSystem::patch_CF_GameEnd()     { m_cfInGame = false; }

void JaguarSystem::patch_AvP_SetVidParams()
{
    const uint16_t cur = JaguarReadWord(0x0002EE8C);
    if (cur > 2) JaguarWriteWord(0x0002EE8C, 2);
}

void JaguarSystem::patch_CM_UploadGPU()
{
    m_cmUploadPrgAddr = m68k_get_reg(nullptr, M68K_REG_D0);
}

void JaguarSystem::patch_CM_UploadGPUFinish() {}

void JaguarSystem::patch_CM_BgBlit()
{
    const uint32_t a0     = m68k_get_reg(nullptr, M68K_REG_A0);
    const uint32_t bgAddr = JaguarReadLong(a0);
    if (bgAddr >= 0x00110000 && bgAddr <= 0x00110010) {
        const uint16_t fadeCount = JaguarReadWord(0x00009A50);
        m_cmCurrentBufAddr = (fadeCount == 0) ? bgAddr : 0;
    }
}

void JaguarSystem::patch_CM_EndFrame() { m_cmCurrentBufAddr = 0; }

bool JaguarSystem::saveState(const std::string& path) { (void)path; return false; }
bool JaguarSystem::loadState(const std::string& path) { (void)path; return false; }

void JaguarSystem::setJoystickState(const JoystickState& s)
{
    memset(m_joypad0, 0, sizeof(m_joypad0));
    if (s.up)    m_joypad0[BUTTON_U]     = 1;
    if (s.down)  m_joypad0[BUTTON_D]     = 1;
    if (s.left)  m_joypad0[BUTTON_L]     = 1;
    if (s.right) m_joypad0[BUTTON_R]     = 1;
    if (s.fire)  m_joypad0[BUTTON_B]     = 1;
    if (s.reset) m_joypad0[BUTTON_PAUSE] = 1;
}

void JaguarSystem::setJaguarInputState(const JaguarInputState& s)
{
    memset(m_joypad0, 0, sizeof(m_joypad0));
    if (s.up)     m_joypad0[BUTTON_U]      = 1;
    if (s.down)   m_joypad0[BUTTON_D]      = 1;
    if (s.left)   m_joypad0[BUTTON_L]      = 1;
    if (s.right)  m_joypad0[BUTTON_R]      = 1;
    if (s.a)      m_joypad0[BUTTON_A]      = 1;
    if (s.b)      m_joypad0[BUTTON_B]      = 1;
    if (s.c)      m_joypad0[BUTTON_C]      = 1;
    if (s.option) m_joypad0[BUTTON_OPTION] = 1;
    if (s.pause)  m_joypad0[BUTTON_PAUSE]  = 1;
    if (s.star)   m_joypad0[BUTTON_s]      = 1;
    if (s.hash)   m_joypad0[BUTTON_d]      = 1;
    if (s.n0)  m_joypad0[BUTTON_0] = 1;
    if (s.n1)  m_joypad0[BUTTON_1] = 1;
    if (s.n2)  m_joypad0[BUTTON_2] = 1;
    if (s.n3)  m_joypad0[BUTTON_3] = 1;
    if (s.n4)  m_joypad0[BUTTON_4] = 1;
    if (s.n5)  m_joypad0[BUTTON_5] = 1;
    if (s.n6)  m_joypad0[BUTTON_6] = 1;
    if (s.n7)  m_joypad0[BUTTON_7] = 1;
    if (s.n8)  m_joypad0[BUTTON_8] = 1;
    if (s.n9)  m_joypad0[BUTTON_9] = 1;
}

void JaguarSystem::initAudio(const std::string& name)
{
    if (m_initialized) DACSelectDevice(name.empty() ? nullptr : name.c_str());
    if (m_initialized && m_running) DACPauseAudioThread(!m_audioEnabled);
}

void JaguarSystem::closeAudio()
{
    if (m_initialized) DACPauseAudioThread(true);
}

void JaguarSystem::setAudioVolume(int percent)
{
    m_audioVolume = std::clamp(percent, 0, 100);
    DACSetVolume(m_audioVolume);
}

void JaguarSystem::setAudioEnabled(bool enabled)
{
    m_audioEnabled = enabled;
    if (m_initialized) DACPauseAudioThread(!enabled);
}
