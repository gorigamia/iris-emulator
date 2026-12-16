// Iris Emulator — SDL2 + OpenGL + Dear ImGui
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <ctime>

#include <SDL.h>
#include <SDL_opengl.h>
#include <gl/GL.h>

#include "ui/imgui/imgui.h"
#include "ui/imgui/backends/imgui_impl_sdl2.h"
#include "ui/imgui/backends/imgui_impl_opengl3.h"

#include "core/AppSettings.h"
#include "core/IEmulatorCore.h"
#include "ui/ImGuiApp.h"

// Enable full GL core profile on modern systems
#define IMGUI_IMPL_OPENGL_LOADER_CUSTOM

// Window size
static constexpr int kWinW = 1280;
static constexpr int kWinH = 800;

int main(int argc, char* argv[])
{
    const bool smoke = argc > 1 && std::strcmp(argv[1], "--smoke") == 0;
    // ── Init SDL2 ─────────────────────────────────────────────────────────
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER | SDL_INIT_EVENTS) < 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    // GL 3.3 core profile
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

    SDL_Window* window = SDL_CreateWindow(
        "Iris Emulator",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        kWinW, kWinH,
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI | (smoke ? SDL_WINDOW_HIDDEN : 0)
    );
    if (!window) {
        fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_GLContext glContext = SDL_GL_CreateContext(window);
    if (!glContext) {
        fprintf(stderr, "SDL_GL_CreateContext failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    SDL_GL_MakeCurrent(window, glContext);
    SDL_GL_SetSwapInterval(1); // VSync

    // ── Init ImGui ────────────────────────────────────────────────────────
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    if (smoke) io.IniFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    // Docking requires the imgui docking branch; not available in main v1.91.8
    // io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

    ImGui::StyleColorsDark();

    ImGui_ImplSDL2_InitForOpenGL(window, glContext);
    ImGui_ImplOpenGL3_Init("#version 330");

    // ── Load settings ─────────────────────────────────────────────────────
    if (!smoke) AppSettings::instance().load();
    srand((unsigned)time(nullptr));

    // ── Create application ────────────────────────────────────────────────
    auto app = std::make_unique<ImGuiApp>();
    if (!app->init()) {
        app.reset();
        fprintf(stderr, "ImGuiApp::init failed\n");
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplSDL2_Shutdown();
        ImGui::DestroyContext();
        SDL_GL_DeleteContext(glContext);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    bool ok = true;
    int remaining = 60;
    if (smoke && argc > 2) ok = app->loadROM(argv[2]);
    if (!smoke && argc > 1) app->loadROM(argv[1]);

    // ── Main loop ─────────────────────────────────────────────────────────
    bool running = true;
    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL2_ProcessEvent(&event);
            if (event.type == SDL_DROPFILE) {
                app->loadROM(event.drop.file);
                SDL_free(event.drop.file);
            }
            if (event.type == SDL_QUIT)
                running = false;
            if (event.type == SDL_WINDOWEVENT &&
                event.window.event == SDL_WINDOWEVENT_CLOSE)
                running = false;
        }

        // Start ImGui frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();

        // Let the app draw its UI
        app->draw();

        // Render
        ImGui::Render();
        glViewport(0, 0, (int)io.DisplaySize.x, (int)io.DisplaySize.y);
        glClearColor(0.10f, 0.10f, 0.10f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        SDL_GL_SwapWindow(window);
        if (smoke) {
            if (glGetError() != GL_NO_ERROR) ok = false;
            if (--remaining == 0) running = false;
        }
    }

    // ── Shutdown ──────────────────────────────────────────────────────────
    app.reset();
    if (!smoke) AppSettings::instance().save();

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();

    SDL_GL_DeleteContext(glContext);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return ok && (!smoke || remaining == 0) ? 0 : 1;
}
