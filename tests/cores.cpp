#include <SDL.h>
#include "core/audio/AudioOutput.h"
#include "ui/FrameClock.h"
#include "core/AppSettings.h"
#include "core/jaguar/JaguarSystem.h"
#include "core/lynx/LynxSystem.h"
#include "core/EmulatorCore.h"
#include <cmath>
#include "m68000/m68kinterface.h"
#include <tom.h>
#include <cstdio>
#include <fstream>
#include <filesystem>

extern uint8_t jagMemSpace[];
extern uint32_t RGB16ToRGB32[];

static bool clocks()
{
    for (int hz : {50, 60, 75}) {
        for (int display : {30, 60, 120, 144, 240}) {
            FrameClock clock;
            int frames = 0;
            for (int i = 0; i < 10 * display; ++i)
                frames += clock.advance(double(i)/display, [=]{ return 1.0/hz; });
            if (std::abs(frames - 10 * hz) > 3) return false;
            if (clock.advance(20, [=]{ return 1.0/hz; }) != 1) return false;
        }
    }
    return true;
}

static bool jaguar()
{
    // A minimal 68000 cartridge. MOVE.L #$12345678,$1000 then count 18-cycle ADDQ.L/BRA loops.
    std::vector<uint8_t> cart(0x4000, 0xff);
    cart[0x404] = 0; cart[0x405] = 0x80; cart[0x406] = 0x20; cart[0x407] = 0;
    const uint8_t program[] = {0x21,0xfc,0x12,0x34,0x56,0x78,0x10,0x00,0x70,0x00,0x52,0x80,0x60,0xfc};
    std::copy(std::begin(program), std::end(program), cart.begin()+0x2000);
    const char* path = "iris-test.j64";
    std::ofstream(path, std::ios::binary).write(reinterpret_cast<char*>(cart.data()), cart.size());
    auto& settings = AppSettings::instance();
    for (bool pal : {false, true}) {
        for (bool audio : {false, true}) {
            settings.setBool("Audio/Enabled", audio);
            settings.setString("Jaguar/TVStandard", pal ? "PAL" : "NTSC");
            JaguarSystem core;
            if (!core.loadROM(path)) return false;
            if (RGB16ToRGB32[0] != 0xff000000u || RGB16ToRGB32[0xf800] != 0xff0000f8u ||
                RGB16ToRGB32[0x003f] != 0xff00fc00u || RGB16ToRGB32[0x07c0] != 0xfff80000u)
                return false;
            core.start();
            for (int i=0; i<12; ++i) core.step();
            const double loops = m68k_get_reg(nullptr, M68K_REG_D0);
            const double expected = 12 * core.frameSeconds() * (pal ? 13296950 : 13295453) / 18;
            std::printf("PAL=%d audio=%d loops=%.0f expected=%.1f\n", pal, audio, loops, expected);
            if (std::abs(loops - expected) > 25) return false;
            if (std::memcmp(jagMemSpace+0x1000, program+2, 4) ||
                core.getFrameWidth() > core.frameStride() ||
                core.getFrameHeight() != (pal ? 256 : 240) ||
                std::abs(core.frameSeconds() - (pal ? 0.02 : 1/59.94)) > 0.00001)
                return false;
            if (!pal) {
                // A 163-pixel border line followed by 326-pixel lines.
                TOMWriteWord(0xf00028, 0x0ec1);
                TOMWriteWord(0xf0002a, 0x00ff);
                TOMExecHalfline(32, true);
                TOMWriteWord(0xf00028, 0x06c1);
                TOMExecHalfline(34, true);
                const auto* row = core.getFrameBuffer();
                if (TOMFinishFrame() != 326 || row[0] == 0xff000000u || row[325] != row[0])
                    return false;
            }
            core.stop();
        }
    }
    return true;
}

// Exercise the same scheduler as the UI without tying it to monitor refresh.
static bool timedJaguar(const char* path, int frames, bool realtime)
{
    JaguarSystem core;
    if (frames < 2 || !core.loadROM(path)) return false;
    if(std::getenv("IRIS_TEST_BIOS") && core.programCounter()!=0xe00008) return false;
    core.start();
    auto now = [] { return double(SDL_GetPerformanceCounter()) / SDL_GetPerformanceFrequency(); };
    FrameClock clock;
    const double start = now();
    clock.reset(start);
    int count = 0, changes = 0, late = 0;
    uint32_t last = 0;
    while (count < frames) {
        const int ran = clock.advance(realtime ? now() : start + count * core.frameSeconds() + 1e-7, [&] {
            if (count >= frames) return core.frameSeconds();
            JaguarInputState pad{};
            pad.a = count >= 180 && count % 120 < 10;
            if(std::getenv("IRIS_TEST_BIOS") && count<650) pad.a=false;
            core.setJaguarInputState(pad);
            core.step();
            if(std::getenv("IRIS_TEST_BIOS") && count%10==0)
                fprintf(stderr,"%d %06X\n",count,core.programCounter());
            const uint32_t* pixels = core.getFrameBuffer();
            uint32_t hash = 0;
            for (int y=0; y<core.getFrameHeight(); y+=2)
                for (int x=0; x<core.getFrameWidth(); x+=2)
                    hash = hash * 31 + pixels[y*core.frameStride()+x];
            changes += count && hash != last;
            late += count >= frames/2 && hash != last;
            last = hash;
            ++count;
            return core.frameSeconds();
        });
        if (!ran) SDL_Delay(1);
    }
    const double elapsed = now() - start;
    const double fps = (count - 1) / elapsed;
    if (std::getenv("IRIS_CAPTURE_FRAME")) {
        SDL_Surface* image = SDL_CreateRGBSurfaceWithFormatFrom(
            const_cast<uint32_t*>(core.getFrameBuffer()), core.getFrameWidth(), core.getFrameHeight(),
            32, core.frameStride() * 4, SDL_PIXELFORMAT_RGBA32);
        if (image) {
            SDL_SaveBMP(image, "frame.bmp");
            SDL_FreeSurface(image);
        }
    }
    std::printf("PROBE fps=%.3f elapsed=%.3f changes=%d late=%d pc=%06X %s\n",
        fps, elapsed, changes, late, m68k_get_reg(nullptr, M68K_REG_PC), path);
    return changes > 0 && (!realtime || fps <= 1.0/core.frameSeconds() + 0.1);
}

static bool probe(IEmulatorCore& core, const char* path, int frames)
{
    if (!core.loadROM(path)) return false;
    bool sound=std::getenv("IRIS_TEST_SOUND");
    if(sound) core.initAudio();
    core.start();
    int changes = 0;
    uint32_t previous = 0;
    double seconds = 0;
    bool visible = false;
    for (int i=0; i<frames; ++i) {
        if(sound) if(auto lynx=dynamic_cast<LynxSystem*>(&core)){
            LynxInputState keys{};
            keys.a=i%120<15;
            keys.b=i%180<10;
            lynx->setLynxInputState(keys);
        }
        core.step();
        seconds += core.frameSeconds();
        const auto* data = core.getFrameBuffer();
        if (!data || !core.isRunning()) return false;
        uint32_t hash = 0;
        for (int y=0; y<core.getFrameHeight(); ++y)
            for (int x=0; x<core.getFrameWidth(); x+=3) {
                uint32_t pixel = data[y*core.frameStride()+x];
                visible |= pixel != data[0];
                hash = hash * 31 + pixel;
            }
        changes += i && hash != previous;
        previous = hash;
    }
    std::printf("PROBE changes=%d visible=%d seconds=%.4f %s\n", changes, visible, seconds, path);
    if(sound){
        printf("SOUND peak=%u samples=%llu\n",IrisAudio::peak.load(),(unsigned long long)IrisAudio::count.load());
        if(!IrisAudio::peak.load()) return false;
    }
    return visible && changes > 0;
}

int main(int argc, char** argv)
{
    if (argc < 2) return 2;
    std::string mode = argv[1];
    if (const auto* fast = std::getenv("IRIS_TEST_BLITTER"))
        AppSettings::instance().setBool("Jaguar/FastBlitter", std::atoi(fast) != 0);
    if (std::getenv("IRIS_TEST_PIPELINE"))
        AppSettings::instance().setBool("Jaguar/PipelinedDSP", true);
    if (std::getenv("IRIS_TEST_BIOS"))
        AppSettings::instance().setBool("Jaguar/UseBIOS",true);
    if (mode == "riot") {
        RIOT timer;
        timer.write(0x296, 0);
        timer.tick(66);
        if (timer.read(0x285) != 0x80 || timer.read(0x284) != 253) return 1;
        timer.tick(63);
        if (timer.read(0x285) != 0 || timer.read(0x284) != 253) return 1;
        timer.tick(1);
        return timer.read(0x284) == 252 ? 0 : 1;
    }
    if (mode == "clock") return clocks() ? 0 : 1;
    if (SDL_Init(SDL_INIT_AUDIO | SDL_INIT_TIMER) != 0) return 2;
    bool ok = false;
    if (mode == "jaguar") ok = jaguar();
    else if (argc >= 3) {
        int frames = argc > 3 ? std::atoi(argv[3]) : 180;
        if (mode == "j64-timed" || mode == "j64-auto") ok = timedJaguar(argv[2], frames, mode == "j64-timed");
        else if (mode == "lynx") {
            LynxSystem core;
            ok = probe(core, argv[2], frames) && core.biosFound();
        } else if (mode == "2600") {
            EmulatorCore core;
            ok = probe(core, argv[2], frames);
        } else if (mode == "j64") {
            JaguarSystem core;
            ok = probe(core, argv[2], frames);
        }
    }
    SDL_Quit();
    return ok ? 0 : 1;
}
