#include "ImGuiApp.h"

#include <SDL.h>
#include <SDL_opengl.h>

#include "imgui.h"
#include "imgui_internal.h"

#include "core/IEmulatorCore.h"
#include "core/EmulatorCore.h"
#include "core/lynx/LynxSystem.h"
#include "core/jaguar/JaguarSystem.h"
#include "core/AppSettings.h"

#include <cstdarg>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <algorithm>
namespace fs = std::filesystem;

static bool strEndsWith(const std::string& str, const std::string& suffix)
{
    if (str.size() < suffix.size()) return false;
    return str.compare(str.size() - suffix.size(), suffix.size(), suffix) == 0;
}

// ─────────────────────────────────────────────────────────────────────────────
// Constructor / Destructor
// ─────────────────────────────────────────────────────────────────────────────
ImGuiApp::~ImGuiApp()
{
    shutdown();
}

bool ImGuiApp::init()
{
    if (m_emuTexture == 0)
        glGenTextures(1, &m_emuTexture);

    log(0, "Iris Emulator v0.2 started");
    log(0, "SDL version: %d.%d.%d", SDL_MAJOR_VERSION, SDL_MINOR_VERSION, SDL_PATCHLEVEL);
    log(0, "ImGui version: %s", ImGui::GetVersion());

    return true;
}

void ImGuiApp::shutdown()
{
    stopEmulation();
    m_activeCore = nullptr;
    destroyCore(m_core2600);
    destroyCore(m_coreLynx);
    destroyCore(m_coreJaguar);

    if (m_emuTexture) {
        glDeleteTextures(1, &m_emuTexture);
        m_emuTexture = 0;
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Logging
// ─────────────────────────────────────────────────────────────────────────────
void ImGuiApp::log(int type, const char* fmt, ...)
{
    char buf[4096];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);

    // Timestamp
    time_t now = time(nullptr);
    struct tm* tm_info;
#ifdef _WIN32
    tm_info = localtime(&now);
#else
    struct tm tm_result;
    tm_info = localtime_r(&now, &tm_result);
#endif
    char ts[32];
    strftime(ts, sizeof(ts), "%H:%M:%S", tm_info);

    std::string entry = std::string("[") + ts + "] " + buf;
    m_log.push_back({ entry, type });
    if (m_log.size() > 5000)
        m_log.pop_front();
}

// ─────────────────────────────────────────────────────────────────────────────
// Core Management
// ─────────────────────────────────────────────────────────────────────────────
IEmulatorCore* ImGuiApp::createCore(ConsoleMode mode)
{
    switch (mode) {
    case ConsoleMode::Atari2600: return new EmulatorCore();
    case ConsoleMode::AtariLynx: return new LynxSystem();
    case ConsoleMode::AtariJaguar: return new JaguarSystem();
    default: return nullptr;
    }
}

void ImGuiApp::destroyCore(IEmulatorCore*& core)
{
    if (core) {
        core->stop();
        delete core;
        core = nullptr;
    }
}

bool ImGuiApp::loadROM(const std::string& path)
{
    stopEmulation();

    std::error_code ec;
    if (!fs::is_regular_file(path, ec)) {
        log(3, "ROM not found: %s", path.c_str());
        return false;
    }

    std::string lower = path;
    std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);

    // Large raw dumps can use .bin/.rom on both Atari systems.
    const auto size = fs::file_size(path, ec);
    if (ec || size == 0) return false;
    char signature[4]{};
    std::ifstream(path, std::ios::binary).read(signature, 4);
    const bool jaguarFolder = fs::path(lower).generic_string().find("/jaguar/") != std::string::npos;
    const bool raw = strEndsWith(lower, ".bin") || strEndsWith(lower, ".rom");
    ConsoleMode mode;
    if (std::memcmp(signature, "LYNX", 4) == 0 || strEndsWith(lower, ".lnx") || strEndsWith(lower, ".lyx"))
        mode = ConsoleMode::AtariLynx;
    else if ((raw && (jaguarFolder || size >= 0x100000 - 8192)) || strEndsWith(lower, ".j64") || strEndsWith(lower, ".jag") || strEndsWith(lower, ".abs") || strEndsWith(lower, ".cof"))
        mode = ConsoleMode::AtariJaguar;
    else
        mode = ConsoleMode::Atari2600;

    log(0, "Loading ROM: %s (console: %d)", path.c_str(), (int)mode);

    // Virtual Jaguar owns global device state. Release it before initializing another cart.
    m_activeCore = nullptr;
    m_emuTexW = m_emuTexH = 0;
    destroyCore(m_core2600);
    destroyCore(m_coreLynx);
    destroyCore(m_coreJaguar);
    IEmulatorCore* core = createCore(mode);
    if (!core) {
        log(3, "Failed to create emulator core");
        return false;
    }

    bool loaded = core->loadROM(path);
    if (!loaded) {
        log(3, "Failed to load ROM: %s", path.c_str());
        delete core;
        return false;
    }

    // Swap core into active slot
    if (mode == ConsoleMode::Atari2600) { destroyCore(m_core2600); m_core2600 = core; }
    else if (mode == ConsoleMode::AtariLynx) { destroyCore(m_coreLynx); m_coreLynx = core; }
    else { destroyCore(m_coreJaguar); m_coreJaguar = core; }
    m_activeCore = core;
    m_pendingROMPath = path;
    startEmulation();

    if (m_coreLynx && !static_cast<LynxSystem*>(core)->biosFound())
        log(2, "Missing Lynx BIOS. Check BIOS/lynxboot/lynxboot.img");
    log(0, "ROM loaded successfully");
    return true;
}

void ImGuiApp::startEmulation()
{
    if (!m_activeCore) return;
    m_activeCore->initAudio();
    m_activeCore->start();
    m_running = true;
    m_paused = false;
    m_clock.reset(double(SDL_GetPerformanceCounter()) / SDL_GetPerformanceFrequency());
    m_frameCount = 0;
    m_fpsTimer = SDL_GetTicks64();
    log(0, "Emulation started");
}

void ImGuiApp::togglePause()
{
    if (!m_running || !m_activeCore) return;
    if (!m_paused) m_audioBeforePause = m_activeCore->isAudioEnabled();
    m_paused = !m_paused;
    m_clock.reset(double(SDL_GetPerformanceCounter()) / SDL_GetPerformanceFrequency());
    m_activeCore->setAudioEnabled(!m_paused && m_audioBeforePause);
}

void ImGuiApp::stopEmulation()
{
    if (m_paused) togglePause();
    if (m_activeCore) {
        m_activeCore->stop();
        m_activeCore->closeAudio();
    }
    m_running = false;
    m_paused = false;
}

// ─────────────────────────────────────────────────────────────────────────────
// OpenGL texture update
// ─────────────────────────────────────────────────────────────────────────────
void ImGuiApp::updateEmuTexture()
{
    if (!m_activeCore) return;

    const uint32_t* pixels = m_activeCore->getFrameBuffer();
    if (!pixels) return;

    int w = m_activeCore->getFrameWidth();
    int h = m_activeCore->getFrameHeight();
    if (w <= 0 || h <= 0) return;

    glBindTexture(GL_TEXTURE_2D, m_emuTexture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glPixelStorei(GL_UNPACK_ROW_LENGTH, m_activeCore->frameStride());
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, m_core2600 ? GL_BGRA : GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);

    m_emuTexW = w;
    m_emuTexH = h;
}

// ─────────────────────────────────────────────────────────────────────────────
// Main draw
// ─────────────────────────────────────────────────────────────────────────────
void ImGuiApp::draw()
{
    if (!m_showFileDialog) {
        if (ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_O, false)) m_showFileDialog = true;
        if (m_activeCore && !m_running && ImGui::IsKeyPressed(ImGuiKey_F5, false)) startEmulation();
        if (m_running && ImGui::IsKeyPressed(ImGuiKey_F6, false)) stopEmulation();
        if (ImGui::IsKeyPressed(ImGuiKey_F7, false)) togglePause();
        if (m_activeCore && ImGui::IsKeyPressed(ImGuiKey_F8, false)) loadROM(m_pendingROMPath);
    }

    // Emulation step
    if (m_running && !m_paused && m_activeCore) {
        uint64_t now = SDL_GetTicks64();
        const double seconds = double(SDL_GetPerformanceCounter()) / SDL_GetPerformanceFrequency();
        const int frames = m_clock.advance(seconds, [&] {
            if (m_coreJaguar)
                static_cast<JaguarSystem*>(m_coreJaguar)->setJaguarInputState(m_input.pollJaguar());
            else if (m_coreLynx)
                static_cast<LynxSystem*>(m_coreLynx)->setLynxInputState(m_input.pollLynx());
            else
                m_activeCore->setJoystickState(m_input.poll());
            m_activeCore->step();
            return m_activeCore->frameSeconds();
        });

        // FPS counter
        m_frameCount += frames;
        double elapsed = (now - m_fpsTimer) / 1000.0;
        if (elapsed >= 1.0) {
            m_fps = m_frameCount / elapsed;
            m_frameCount = 0;
            m_fpsTimer = (double)now;
        }
        if (frames) updateEmuTexture();
    }

    drawMainMenu();

    const auto area = ImGui::GetMainViewport();
    const auto origin = area->WorkPos;
    const auto size = area->WorkSize;
    auto place = [&](float x, float y, float w, float h) {
        ImGui::SetNextWindowPos({origin.x+x*size.x, origin.y+y*size.y}, ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize({w*size.x, h*size.y}, ImGuiCond_FirstUseEver);
    };
    place(0, 0, .75f, 1);
    ImGui::Begin("Display", nullptr, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    drawDisplayPanel();
    ImGui::End();

    place(.75f, 0, .25f, .32f);
    ImGui::Begin("Info");
    drawInfoPanel();
    ImGui::End();

    place(.75f, .32f, .25f, .68f);
    ImGui::Begin("Log");
    drawLogPanel();
    ImGui::End();

    // File dialog
    if (m_showFileDialog)
        drawFileDialog();
}

// ─────────────────────────────────────────────────────────────────────────────
// Main menu
// ─────────────────────────────────────────────────────────────────────────────
void ImGuiApp::drawMainMenu()
{
    if (ImGui::BeginMainMenuBar()) {
        if (ImGui::BeginMenu("File")) {
            if (ImGui::MenuItem("Open ROM...", "Ctrl+O"))
                m_showFileDialog = true;
            if (ImGui::MenuItem("Quick Open...", nullptr, false, !m_pendingROMPath.empty()))
                loadROM(m_pendingROMPath);
            ImGui::Separator();
            if (ImGui::MenuItem("Exit", "Alt+F4")) {
                SDL_Event e;
                e.type = SDL_QUIT;
                SDL_PushEvent(&e);
            }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Emulation")) {
            if (ImGui::MenuItem("Start", "F5", nullptr, m_activeCore && !m_running))
                startEmulation();
            if (ImGui::MenuItem("Stop", "F6", nullptr, m_running))
                stopEmulation();
            if (ImGui::MenuItem("Pause / Resume", "F7", nullptr, m_running))
                togglePause();
            if (ImGui::MenuItem("Reset", "F8", nullptr, m_activeCore)) {
                loadROM(m_pendingROMPath);
            }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("View")) {
            ImGui::MenuItem("Log", nullptr, true);
            ImGui::MenuItem("Info", nullptr, true);
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Help")) {
            ImGui::MenuItem("About Iris Emulator");
            ImGui::EndMenu();
        }

        // Status bar items
        if (m_activeCore) {
            ImGui::SameLine(ImGui::GetWindowWidth() - 250);
            ImGui::Text("FPS: %.1f", m_fps);

            if (m_running) {
                ImGui::SameLine();
                ImGui::TextColored(ImVec4(0,1,0,1), m_paused ? "[PAUSED]" : "[RUNNING]");
            }
        }

        ImGui::EndMainMenuBar();
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Display panel
// ─────────────────────────────────────────────────────────────────────────────
void ImGuiApp::drawDisplayPanel()
{
    ImVec2 avail = ImGui::GetContentRegionAvail();
    if (avail.x <= 0 || avail.y <= 0) return;

    if (m_emuTexture && m_emuTexW > 0 && m_emuTexH > 0) {
        // Maintain aspect ratio
        float aspect = m_coreLynx ? float(m_emuTexW) / m_emuTexH : 4.0f / 3.0f;
        ImVec2 imgSz = avail;
        if (imgSz.x / imgSz.y > aspect)
            imgSz.x = imgSz.y * aspect;
        else
            imgSz.y = imgSz.x / aspect;

        ImGui::SetCursorPos(ImVec2(
            (avail.x - imgSz.x) * 0.5f,
            (avail.y - imgSz.y) * 0.5f
        ));

        ImGui::Image((ImTextureID)(intptr_t)m_emuTexture, imgSz);
    } else {
        const char* msg = "Open a ROM file to start emulation\n\nCtrl+O to open";
        ImVec2 textSz = ImGui::CalcTextSize(msg);
        ImGui::SetCursorPos(ImVec2(
            (avail.x - textSz.x) * 0.5f,
            (avail.y - textSz.y) * 0.5f
        ));
        ImGui::TextDisabled("%s", msg);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Info panel
// ─────────────────────────────────────────────────────────────────────────────
void ImGuiApp::drawInfoPanel()
{
    ImGui::Text("FPS: %.1f", m_fps);
    ImGui::Separator();

    if (m_activeCore) {
        ImGui::Text("Console: ");
        ImGui::SameLine();
        if (m_activeCore == m_core2600) ImGui::Text("Atari 2600");
        else if (m_activeCore == m_coreLynx) ImGui::Text("Atari Lynx");
        else if (m_activeCore == m_coreJaguar) ImGui::Text("Atari Jaguar");

        if (m_coreLynx)
            ImGui::Text("BIOS: %s", static_cast<LynxSystem*>(m_coreLynx)->biosFound() ? "OK" : "Missing");
        if (m_coreJaguar)
            ImGui::Text("Target: %.2f Hz", 1.0 / m_activeCore->frameSeconds());
        ImGui::Text("Frame: %dx%d", m_emuTexW, m_emuTexH);
        ImGui::Text("Status: %s", m_running ? (m_paused ? "Paused" : "Running") : "Stopped");
    } else {
        ImGui::TextDisabled("No ROM loaded");
    }

    ImGui::Separator();
    ImGui::Text("Window: %.0fx%.0f", ImGui::GetIO().DisplaySize.x, ImGui::GetIO().DisplaySize.y);
}

// ─────────────────────────────────────────────────────────────────────────────
// Log panel
// ─────────────────────────────────────────────────────────────────────────────
void ImGuiApp::drawLogPanel()
{
    ImGui::BeginChild("LogScroll", ImVec2(0, 0), false, ImGuiWindowFlags_HorizontalScrollbar);

    for (const auto& entry : m_log) {
        ImVec4 color;
        switch (entry.type) {
        case 0: color = ImVec4(0.6f, 0.6f, 0.6f, 1); break; // debug
        case 1: color = ImVec4(0.5f, 0.8f, 1.0f, 1); break; // info
        case 2: color = ImVec4(1.0f, 0.8f, 0.0f, 1); break; // warn
        case 3: color = ImVec4(1.0f, 0.3f, 0.3f, 1); break; // error
        default: color = ImVec4(1,1,1,1);
        }
        ImGui::PushStyleColor(ImGuiCol_Text, color);
        ImGui::TextUnformatted(entry.msg.c_str());
        ImGui::PopStyleColor();
    }

    // Auto-scroll
    if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
        ImGui::SetScrollHereY(1.0f);

    ImGui::EndChild();
}

// ─────────────────────────────────────────────────────────────────────────────
// Simple file dialog
// ─────────────────────────────────────────────────────────────────────────────
void ImGuiApp::drawFileDialog()
{
    ImGui::SetNextWindowSize(ImVec2(600, 400), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Open ROM", &m_showFileDialog)) {
        ImGui::End();
        return;
    }

    static std::string currentPath = fs::current_path().string();
    static std::string selectedFile;

    // Let users change drives and paste full paths in the SDL file browser.
    static char typedPath[1024]{};
    ImGui::SetNextItemWidth(-80);
    const bool enterPath = ImGui::InputText("##path", typedPath, sizeof(typedPath),
                                            ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::SameLine();
    if (ImGui::Button("Go") || enterPath) {
        std::error_code ec;
        fs::path target(typedPath);
        if (fs::is_directory(target, ec)) {
            currentPath = fs::absolute(target).string();
            selectedFile.clear();
            typedPath[0] = 0;
        } else if (fs::is_regular_file(target, ec) && loadROM(target.string())) {
            selectedFile.clear();
            typedPath[0] = 0;
            m_showFileDialog = false;
        } else {
            log(3, "Cannot open: %s", typedPath);
        }
    }

    // Path navigation
    if (ImGui::Button("..")) {
        fs::path p = fs::path(currentPath).parent_path();
        currentPath = p.string();
        selectedFile.clear();
    }
    ImGui::SameLine();
    ImGui::Text("  %s", currentPath.c_str());

    // Browser
    ImGui::BeginChild("FileList", ImVec2(0, -ImGui::GetFrameHeightWithSpacing()));
    try {
        for (const auto& entry : fs::directory_iterator(currentPath)) {
            bool isDir = entry.is_directory();
            std::string name = entry.path().filename().string();

            if (isDir) {
                if (ImGui::Selectable(name.c_str())) {
                    currentPath = entry.path().string();
                    selectedFile.clear();
                    break;
                }
            } else {
                // Filter ROM extensions
                std::string ext = entry.path().extension().string();
                std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
                bool isROM = (ext == ".bin" || ext == ".a26" || ext == ".rom" ||
                              ext == ".lnx" || ext == ".lyx" ||
                              ext == ".j64" || ext == ".jag" || ext == ".abs" || ext == ".cof");
                if (!isROM) continue;

                if (ImGui::Selectable(name.c_str(), selectedFile == name)) {
                    selectedFile = name;
                }
            }
        }
    } catch (...) {}
    ImGui::EndChild();

    // Open button
    if (!selectedFile.empty() && !ImGui::GetIO().WantTextInput) {
        std::string fullPath = (fs::path(currentPath) / selectedFile).string();
        if (ImGui::Button("Open") || ImGui::IsKeyPressed(ImGuiKey_Enter)) {
            loadROM(fullPath);
            m_showFileDialog = false;
            selectedFile.clear();
        }
        ImGui::SameLine();
    }

    if (ImGui::Button("Cancel") || ImGui::IsKeyPressed(ImGuiKey_Escape)) {
        m_showFileDialog = false;
        selectedFile.clear();
    }

    ImGui::End();
}
