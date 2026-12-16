#include "core/audio/AudioOutput.h"
#include "LynxSystem.h"
#include "gearlynx.h"
#include "core/AppSettings.h"

#include <cstring>
#include <algorithm>
#include <filesystem>
#include <vector>
#include <string>
#include <cstdio>

#ifdef _WIN32
#include <windows.h>
#include <shlobj.h>
#endif

namespace fs = std::filesystem;

// Gearlynx logging uses this platform flag to reserve stdout for its CLI.
bool g_mcp_stdio_mode = false;

static constexpr int GLYNX_FRAME_BYTES    = GLYNX_SCREEN_WIDTH * GLYNX_SCREEN_HEIGHT * 4;
static constexpr int MAX_AUDIO_SAMPLES    = 65536;

#include "SDLInput.h"

LynxSystem::LynxSystem()
    : m_core(new GearlynxCore())
    , m_frame_buffer(GLYNX_FRAME_BYTES)
    , m_sample_buffer(MAX_AUDIO_SAMPLES)
{
    m_core->Init(GLYNX_PIXEL_RGBA8888);
}
LynxSystem::~LynxSystem()
{
    closeAudio();
    delete m_core;
}

bool LynxSystem::loadROM(const std::string &path)
{
    if (!m_core)
        return false;

    printf("[Lynx] Loading ROM: %s\n", path.c_str());

    std::string configuredBios = AppSettings::instance().getString("Lynx/BiosPath", "");
    // Trim configuredBios
    configuredBios.erase(0, configuredBios.find_first_not_of(" \t\r\n"));
    configuredBios.erase(configuredBios.find_last_not_of(" \t\r\n") + 1);

    bool biosLoaded = false;

    // Try configured BIOS path first
    if (!configuredBios.empty()) {
        if (fs::exists(configuredBios)) {
            auto state = m_core->LoadBios(configuredBios.c_str());
            if (state == BIOS_LOAD_OK) {
                biosLoaded = true;
                printf("[Lynx] BIOS loaded successfully from configured path: %s\n", configuredBios.c_str());
            } else {
                printf("[Lynx] Failed to load BIOS from configured path: %s - state: %d\n", configuredBios.c_str(), state);
            }
        } else {
            printf("[Lynx] Configured BIOS path does not exist: %s\n", configuredBios.c_str());
        }
    } else {
        printf("[Lynx] No BIOS path configured, searching for BIOS automatically...\n");
    }

    // Search for BIOS in common locations
    if (!biosLoaded) {
        std::vector<std::string> bootNames = { "lynxboot.img", "LinxBoot.lnx", "lynxboot.lnx", "lynx.rom", "lynxboot.mig" };
        
        // Find directories to search in
        std::vector<std::string> bootDirs;
        bootDirs.push_back(".");
        auto addBiosDirs = [&](fs::path root) {
            for (int i = 0; i < 5 && !root.empty(); ++i) {
                bootDirs.push_back((root / "BIOS" / "lynxboot").string());
                bootDirs.push_back((root / "BIOS").string());
                if (root == root.parent_path()) break;
                root = root.parent_path();
            }
        };
        addBiosDirs(fs::absolute(path).parent_path());
        addBiosDirs(fs::current_path());
        if (char* base = SDL_GetBasePath()) {
            addBiosDirs(base);
            SDL_free(base);
        }
        
        try {
            fs::path romDir = fs::path(path).parent_path();
            bootDirs.push_back(romDir.string());
            bootDirs.push_back((romDir / "..").string());
        } catch (...) {}
        
#ifdef _WIN32
        char buf[MAX_PATH];
        if (SHGetFolderPathA(nullptr, CSIDL_APPDATA, nullptr, 0, buf) == S_OK) {
            bootDirs.push_back(std::string(buf) + "\\IrisEmulator");
        }
#else
        const char* home = getenv("HOME");
        if (home) {
            bootDirs.push_back(std::string(home) + "/.config/irisemulator");
        }
#endif

        for (const auto &dir : bootDirs) {
            if (biosLoaded)
                break;
            for (const auto &name : bootNames) {
                std::string bootPath = (fs::path(dir) / name).string();
                if (!fs::exists(bootPath))
                    continue;

                printf("[Lynx] Found BIOS at: %s\n", bootPath.c_str());
                auto state = m_core->LoadBios(bootPath.c_str());
                if (state == BIOS_LOAD_OK) {
                    biosLoaded = true;
                    printf("[Lynx] BIOS loaded successfully from: %s\n", bootPath.c_str());
                    break;
                } else {
                    printf("[Lynx] Failed to load BIOS from: %s - state: %d\n", bootPath.c_str(), state);
                }
            }
        }
    }

    if (!biosLoaded) {
        printf("[Lynx] BIOS not found; encrypted/commercial ROMs may fail to boot. Homebrew with HLE magic byte should work.\n");
    }

    m_bios_found = biosLoaded;

    // A boot image can have a .lnx extension, but is not a cartridge.
    if (fs::file_size(path) <= 512) return false;

    // Load ROM
    bool ok = m_core->LoadROM(path.c_str());
    if (!ok) {
        printf("[Lynx] Failed to load ROM: %s\n", path.c_str());
        return false;
    }

    printf("[Lynx] ROM loaded successfully: %s\n", path.c_str());
    printf("[Lynx] BIOS status: %s | ROM path: %s\n", (biosLoaded ? "OK" : "MISSING"), path.c_str());

    m_lynx_keys = 0;
    m_core->Pause(false);
    return true;
}

void LynxSystem::start()
{
    m_running = true;
}

void LynxSystem::stop()
{
    m_running = false;
}

void LynxSystem::step()
{
    if (!m_running || !m_core)
        return;

    int sampleCount = 0;
    const auto before = m_core->GetTotalCycles();
    m_core->RunToVBlank(m_frame_buffer.data(), m_sample_buffer.data(), &sampleCount, nullptr);

    const double seconds = double(m_core->GetTotalCycles() - before) / GLYNX_MASTER_CLOCK;
    if (seconds >= 0.005 && seconds <= 0.1) m_frameSeconds = seconds;

    if (m_audio_enabled && m_audio_device > 0 && sampleCount > 0) {
        // Apply volume in-place before queuing
        if (m_audio_volume < 100) {
            float vol = m_audio_volume / 100.0f;
            for (int i = 0; i < sampleCount; i++)
                m_sample_buffer[i] = static_cast<int16_t>(m_sample_buffer[i] * vol);
        }
        IrisAudio::observe(m_sample_buffer.data(),sampleCount);
        // Keep queue bounded to ~2 frames to avoid growing latency
        constexpr Uint32 MAX_QUEUED = GLYNX_AUDIO_BUFFER_SIZE * 2 * sizeof(int16_t);
        Uint32 queuedSize = SDL_GetQueuedAudioSize(m_audio_device);
        if (queuedSize < MAX_QUEUED)
            SDL_QueueAudio(m_audio_device, m_sample_buffer.data(), sampleCount * sizeof(int16_t));
    }
}

const uint32_t* LynxSystem::getFrameBuffer() const
{
    return reinterpret_cast<const uint32_t*>(m_frame_buffer.data());
}

int LynxSystem::getFrameWidth() const
{
    return GLYNX_SCREEN_WIDTH;
}

int LynxSystem::getFrameHeight() const
{
    return GLYNX_SCREEN_HEIGHT;
}

bool LynxSystem::saveState(const std::string &path)
{
    if (!m_core)
        return false;
    return m_core->SaveState(path.c_str());
}

bool LynxSystem::loadState(const std::string &path)
{
    if (!m_core)
        return false;
    return m_core->LoadState(path.c_str());
}

void LynxSystem::setJoystickState(const JoystickState &s)
{
    if (!m_core)
        return;

    // Legacy mapping: 2600 actions -> Lynx keys (kept for backward compatibility)
    auto updateKey = [&](GLYNX_Keys key, bool pressed) {
        if (pressed && !(m_lynx_keys & key))
            m_core->KeyPressed(key);
        else if (!pressed && (m_lynx_keys & key))
            m_core->KeyReleased(key);
    };

    updateKey(GLYNX_KEY_RIGHT, s.right);
    updateKey(GLYNX_KEY_LEFT, s.left);
    updateKey(GLYNX_KEY_DOWN, s.down);
    updateKey(GLYNX_KEY_UP, s.up);
    updateKey(GLYNX_KEY_OPTION1, s.reset);
    updateKey(GLYNX_KEY_OPTION2, s.select);
    updateKey(GLYNX_KEY_B, s.p0DiffToggle);
    updateKey(GLYNX_KEY_A, s.fire);
    updateKey(GLYNX_KEY_PAUSE, s.colorBWToggle);

    m_lynx_keys = 0;
    if (s.right) m_lynx_keys |= GLYNX_KEY_RIGHT;
    if (s.left) m_lynx_keys |= GLYNX_KEY_LEFT;
    if (s.down) m_lynx_keys |= GLYNX_KEY_DOWN;
    if (s.up) m_lynx_keys |= GLYNX_KEY_UP;
    if (s.reset) m_lynx_keys |= GLYNX_KEY_OPTION1;
    if (s.select) m_lynx_keys |= GLYNX_KEY_OPTION2;
    if (s.p0DiffToggle) m_lynx_keys |= GLYNX_KEY_B;
    if (s.fire) m_lynx_keys |= GLYNX_KEY_A;
    if (s.colorBWToggle) m_lynx_keys |= GLYNX_KEY_PAUSE;
}

void LynxSystem::setLynxInputState(const LynxInputState &s)
{
    if (!m_core)
        return;

    // Native Lynx input with correct semantics
    auto updateKey = [&](GLYNX_Keys key, bool pressed) {
        if (pressed && !(m_lynx_keys & key))
            m_core->KeyPressed(key);
        else if (!pressed && (m_lynx_keys & key))
            m_core->KeyReleased(key);
    };

    updateKey(GLYNX_KEY_UP, s.up);
    updateKey(GLYNX_KEY_DOWN, s.down);
    updateKey(GLYNX_KEY_LEFT, s.left);
    updateKey(GLYNX_KEY_RIGHT, s.right);
    updateKey(GLYNX_KEY_A, s.a);
    updateKey(GLYNX_KEY_B, s.b);
    updateKey(GLYNX_KEY_OPTION1, s.leftShoulder);  // OPTION1 = Left Shoulder
    updateKey(GLYNX_KEY_OPTION2, s.rightShoulder); // OPTION2 = Right Shoulder
    updateKey(GLYNX_KEY_PAUSE, s.start);           // PAUSE = Start

    m_lynx_keys = 0;
    if (s.up) m_lynx_keys |= GLYNX_KEY_UP;
    if (s.down) m_lynx_keys |= GLYNX_KEY_DOWN;
    if (s.left) m_lynx_keys |= GLYNX_KEY_LEFT;
    if (s.right) m_lynx_keys |= GLYNX_KEY_RIGHT;
    if (s.a) m_lynx_keys |= GLYNX_KEY_A;
    if (s.b) m_lynx_keys |= GLYNX_KEY_B;
    if (s.leftShoulder) m_lynx_keys |= GLYNX_KEY_OPTION1;
    if (s.rightShoulder) m_lynx_keys |= GLYNX_KEY_OPTION2;
    if (s.start) m_lynx_keys |= GLYNX_KEY_PAUSE;
}


LynxSystem::DebugInfo LynxSystem::getDebugInfo() const
{
    DebugInfo info;
    info.isRunning = m_running;

    if (m_core && m_running) {
        // Get CPU state from Gearlynx M6502
        M6502* cpu = m_core->GetM6502();
        if (cpu) {
            M6502::M6502_State* state = cpu->GetState();
            if (state) {
                info.pc = state->PC.GetValue();
                info.a = state->A.GetValue();
                info.x = state->X.GetValue();
                info.y = state->Y.GetValue();
                info.sp = state->S.GetValue();
                info.p = state->P.GetValue();
                info.totalCycles = state->total_ticks;
            }
        }
    }

    return info;
}


void LynxSystem::initAudio(const std::string &deviceName)
{
    closeAudio();

    printf("[Lynx] Initializing audio...\n");

    SDL_AudioSpec want{}, have{};
    want.freq = 44100;
    want.format = AUDIO_S16SYS;
    want.channels = 2;
    want.samples = 1024;
    want.callback = nullptr;  // push model
    want.userdata = nullptr;

    const char *dev = nullptr;
    if (!deviceName.empty() && deviceName != "default") {
        dev = deviceName.c_str();
        printf("[Lynx] Using audio device: %s\n", dev);
    }

    m_audio_device = IrisAudio::open(dev, want, &have);
    if (m_audio_device > 0) {
        m_audio_sample_rate = have.freq;
        SDL_PauseAudioDevice(m_audio_device, 0);
        printf("[Lynx] Audio initialized: %d Hz, %d channels, device ID: %d\n", have.freq, have.channels, m_audio_device);
    } else {
        printf("[Lynx] SDL audio init failed: %s\n", SDL_GetError());
    }
}

void LynxSystem::closeAudio()
{
    if (m_audio_device > 0) {
        IrisAudio::close(m_audio_device);
        m_audio_device = 0;
    }
}

void LynxSystem::setAudioVolume(int percent)
{
    m_audio_volume = percent < 0 ? 0 : (percent > 100 ? 100 : percent);
}

void LynxSystem::setAudioEnabled(bool enabled)
{
    m_audio_enabled = enabled;
    if (m_audio_device > 0 && !enabled)
        SDL_ClearQueuedAudio(m_audio_device);
}

