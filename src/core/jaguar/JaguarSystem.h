#pragma once

#include "IEmulatorCore.h"

#include "JaguarHackDB.h"
#include "tom_utils.h"

#include <cstdint>
#include <string>
#include <vector>

// Forward declarations
struct JoystickState;
struct JaguarInputState;

class JaguarSystem : public IEmulatorCore
{
public:
    uint32_t programCounter() const;
    uint32_t cartridgeCRC() const;
    std::string cartridgeWarning() const {
        return m_activePatch && m_activePatch->crc32 == cartridgeCRC()
            ? m_activePatch->warning : std::string{};
    }
    JaguarSystem();
    ~JaguarSystem() override;

    bool   loadROM(const std::string& path) override;
    void   start()   override;
    void   stop()    override;
    void   step()    override;
    int frameStride() const override { return kTexW; }
    double frameSeconds() const override;
    bool   isRunning() const override { return m_running; }

    const uint32_t* getFrameBuffer() const override;
    int getFrameWidth() const override;
    int getFrameHeight() const override;

    void setJoystickState(const JoystickState& s) override;
    void setJaguarInputState(const JaguarInputState& s);

    void initAudio(const std::string& deviceName = std::string()) override;
    void closeAudio() override;
    void setAudioVolume(int percent) override;
    void setAudioEnabled(bool enabled) override;
    bool isAudioEnabled() const override { return m_audioEnabled; }

    bool saveState(const std::string& path);
    bool loadState(const std::string& path);

private:
    void applyPatches();

    void patch_Doom_MenuStall();
    void patch_CF_DrawSky();
    void patch_CF_BufferFlip();
    void patch_CF_GameBegin();
    void patch_CF_GameEnd();
    void patch_AvP_SetVidParams();
    void patch_CM_UploadGPU();
    void patch_CM_UploadGPUFinish();
    void patch_CM_BgBlit();
    void patch_CM_EndFrame();

    static constexpr int kTexW = 2048;
    static constexpr int kTexH = 512;
    std::vector<uint32_t> m_framebuffer;
    int m_frameWidth = 326;

    bool m_running      = false;
    bool m_initialized  = false;
    bool m_audioEnabled = true;
    int  m_audioVolume  = 80;

    const JaguarGameHack* m_activePatch = nullptr;

    bool     m_doomInStall  = false;
    uint32_t m_doomTicStall = 0;

    bool     m_cfInGame        = false;
    uint32_t m_cfCurrentFbAddr = 0;

    uint32_t m_cmUploadPrgAddr  = 0;
    uint32_t m_cmCurrentBufAddr = 0;

    uint8_t m_joypad0[21] = {};
    uint8_t m_joypad1[21] = {};
};
