#pragma once
#include <cstdint>
#include <string>
#include <vector>

struct JoystickState;
struct LynxInputState;
struct JaguarInputState;

class IEmulatorCore
{
public:
    virtual ~IEmulatorCore() = default;

    virtual bool loadROM(const std::string& path) = 0;
    virtual void start() = 0;
    virtual void stop() = 0;
    virtual void step() = 0;
    virtual double frameSeconds() const { return 1.0 / 60.0; }
    virtual int frameStride() const { return getFrameWidth(); }
    virtual bool isRunning() const = 0;

    virtual void setJoystickState(const JoystickState& s) = 0;

    virtual void initAudio(const std::string& deviceName = std::string()) = 0;
    virtual void closeAudio() = 0;
    virtual void setAudioVolume(int percent) = 0;
    virtual void setAudioEnabled(bool enabled) = 0;
    virtual bool isAudioEnabled() const { return true; }

    // Returns RGBA pixel data (width * height * 4 bytes). Size may change
    // between frames (e.g. Jaguar mode switching).
    virtual const uint32_t* getFrameBuffer() const = 0;
    virtual int getFrameWidth() const = 0;
    virtual int getFrameHeight() const = 0;

    // Save and load state
    virtual bool saveState(const std::string& path) { return false; }
    virtual bool loadState(const std::string& path) { return false; }
};

