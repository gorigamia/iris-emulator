#pragma once

#include <SDL.h>
#include "IEmulatorCore.h"
#include "CPU6507.h"
#include "TIA.h"
#include "RIOT.h"
#include "SDLInput.h"
#include "Mapper.h"
#include "MapperFactory.h"
#include <memory>
#include <atomic>
#include <string>
#include <QByteArray>
#include <vector>

class EmulatorCore : public IEmulatorCore
{
public:
    EmulatorCore();
    ~EmulatorCore() override;

    bool loadROM(const std::string& path) override;
    uint16_t programCounter() const { return cpu?cpu->PC:0; }
    void start() override;
    void stop() override;
    void step() override;
    double frameSeconds() const override { return getTVStandard() == TVStandard::NTSC ? 1.0/60 : 1.0/50; }
    bool isRunning() const override { return m_running; }

    const uint32_t* getFrameBuffer() const override;
    int getFrameWidth() const override;
    int getFrameHeight() const override;

    // TV standard (palette + timing) — 2600-specific
    void setTVStandard(TVStandard std);
    TVStandard getTVStandard() const;

    // feed input state from SDLInput (from UI thread)
    void setJoystickState(const JoystickState& s) override;

    // Audio control
    void initAudio(const std::string& deviceName = std::string()) override;
    void closeAudio() override;
    void setAudioVolume(int percent) override;
    void setAudioEnabled(bool enabled) override;
    bool isAudioEnabled() const override { return m_audio_enabled; }

    bool saveState(const std::string& path);
    bool loadState(const std::string& path);

private:
    // SDL audio callback
    static void audioCallback(void* userdata, Uint8* stream, int len);

    // memory bus handlers used by CPU
    uint8_t busRead(uint16_t addr) const;
    void busWrite(uint16_t addr, uint8_t val);

    QByteArray romData;
    TIA* tia = nullptr;
    RIOT* riot = nullptr;
    CPU6507* cpu = nullptr;
    std::unique_ptr<Mapper> mapper;
    uint8_t ram128[128];

    std::vector<uint32_t> frameBuffer;
    int frameW = 160;
    int frameH = 192;
    bool m_running = false;
    JoystickState m_prev_js;
    std::string romPath;
    int cyclesPerFrame = 19886;
    int m_tiaClocksAdvanced = 0;

    // Audio
    SDL_AudioDeviceID m_audio_device = 0;
    int m_audio_sample_rate = 44100;
    std::atomic<bool> m_audio_enabled{true};
    std::atomic<int> m_audio_volume{80};
};
