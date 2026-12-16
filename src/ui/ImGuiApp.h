#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <deque>
#include "FrameClock.h"
#include "SDLInput.h"
#include <SDL_opengl.h>

class IEmulatorCore;

class ImGuiApp
{
public:
    ImGuiApp() = default;
    ~ImGuiApp();

    bool init();
    bool loadROM(const std::string& path);
    void draw();
    void shutdown();

private:
    // Core management
    enum class ConsoleMode { Auto, Atari2600, AtariLynx, AtariJaguar };
    IEmulatorCore* createCore(ConsoleMode mode);
    void destroyCore(IEmulatorCore*& core);

    void startEmulation();
    void stopEmulation();
    void togglePause();
    bool m_audioBeforePause = true;

    // UI panels
    void drawMainMenu();
    void drawDisplayPanel();
    void drawLogPanel();
    void drawInfoPanel();
    void drawFileDialog();

    // Emulator texture
    GLuint m_emuTexture = 0;
    int    m_emuTexW = 0;
    int    m_emuTexH = 0;
    void   updateEmuTexture();

    // Cores
    IEmulatorCore* m_core2600   = nullptr;
    IEmulatorCore* m_coreLynx   = nullptr;
    IEmulatorCore* m_coreJaguar = nullptr;
    IEmulatorCore* m_activeCore = nullptr;

    bool m_running = false;
    bool m_paused  = false;
    int  m_romLoading = 0; // 0=none, 1=selecting, 2=loaded

    // Log buffer
    struct LogEntry {
        std::string msg;
        int type; // 0=debug, 1=info, 2=warn, 3=error
    };
    std::deque<LogEntry> m_log;
    void log(int type, const char* fmt, ...);

    // File dialog state
    bool m_showFileDialog = false;
    std::string m_pendingROMPath;

    // Timing
    FrameClock m_clock;
    SDLInput m_input;
    double   m_fps = 0;
    int      m_frameCount = 0;
    double   m_fpsTimer = 0;
};
