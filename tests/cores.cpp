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
#include <blitter.h>
#include <gpu.h>
#include "dsp.h"
#include "core/jaguar/JaguarCD.h"
extern "C" void IrisCDService(uint32_t, uint32_t*);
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

static bool discBoot()
{
    std::vector<uint8_t> track(2352);
    std::memcpy(track.data()+66,"ATARI APPROVED DATA HEADER ATRI ",32);
    track[100]=0x40;
    // Read sector 00:02:00 into $6000 via the native CD_read entry.
    const uint8_t code[]={0x20,0x3c,0,0,2,0,0x20,0x7c,0,0,0x60,0,
        0x22,0x7c,0,0,0x60,4,0x4e,0xb8,0x30,0x3c,0x60,0xfe};
    track[105]=sizeof(code);
    std::copy_n(code,sizeof(code),track.begin()+106);
    track[0]=0x51;
    // Seven sectors of constant stereo PCM following the boot sector.
    track.resize(2352*8);
    for(unsigned i=2352;i<track.size();i+=4){
        track[i]=0x12;track[i+1]=0x34;track[i+2]=0xfe;track[i+3]=0xdc;
    }
    for(size_t i=0;i<track.size();i+=2) std::swap(track[i],track[i+1]);
    std::ofstream("iris-test.bin",std::ios::binary).write(reinterpret_cast<char*>(track.data()),track.size());
    std::ofstream("iris-test.cue")<<"FILE \"iris-test.bin\" BINARY\n TRACK 01 AUDIO\n INDEX 01 00:00:00\n";
    JaguarSystem core;
    AppSettings::instance().setString("Jaguar/TVStandard","PAL");
    if(!core.loadROM("iris-test.cue") || core.programCounter()!=0x4000 || jagMemSpace[0x2c03]!=1) return false;
    core.start();
    core.step(); core.step();
    if(core.programCounter()!=0x4016 || jagMemSpace[0x6000]!=0x51) return false;
    uint32_t r[16]{};
    auto read=[&]{
        r[0]=0x201; r[8]=0x10000; r[9]=0x18000;
        IrisCDService(0x303c,r);
        core.step();
    };
    for(unsigned speed=1;speed<=2;speed++){
        r[0]=speed+1;
        IrisCDService(0x3006,r);
        read();
        IrisCDService(0x304e,r);
        int words=(r[8]+4-0x10000)/4;
        printf("CD %ux PAL pairs=%d\n",speed,words);
        if(std::abs(words-int(882*speed))>1) return false;
        IrisCDService(0x3030,r);
        core.step();
        auto before=r[8]; IrisCDService(0x304e,r);
        if(r[8]!=before) return false;
    }
    r[0]=2; IrisCDService(0x3006,r);
    r[0]=0x14; IrisCDService(0x3012,r);
    jagMemSpace[0x10000]=0;
    read();
    printf("SSI %x %x\n",DSPReadLong(0xf1a148),DSPReadLong(0xf1a14c));
    if(jagMemSpace[0x10000] || DSPReadLong(0xf1a148)!=0x1234 || DSPReadLong(0xf1a14c)!=0xfedc) return false;
    r[0]=0; IrisCDService(0x3012,r); IrisCDService(0x3006,r);
    IrisAudio::peak=0;
    read();
    int l=0,h=0;
    JaguarCDMix(l,h);
    if(l!=0x1234 || h!=-292 || !IrisAudio::peak.load()) return false;
    IrisCDService(0x3024,r);
    l=h=0;
    JaguarCDMix(l,h);
    if(l || h) return false;
    IrisCDService(0x302a,r);
    IrisCDService(0x3060,r);
    r[0]=2; IrisCDService(0x3006,r);
    r[1]=0x1234fedc; r[2]=4;
    jagMemSpace[0x10010]=0x77;
    read();
    return jagMemSpace[0x10000]==0x12 && jagMemSpace[0x10010]==0x77;
}

static bool gpuInstructions()
{
    constexpr uint32_t base = GPU_WORK_RAM_BASE;
    auto execute = [](uint16_t opcode) {
        GPUWriteWord(GPU_WORK_RAM_BASE, opcode);
        GPUWriteLong(GPU_CONTROL_RAM_BASE + 0x10, GPU_WORK_RAM_BASE);
        GPUWriteLong(GPU_CONTROL_RAM_BASE + 0x14, 1);
        GPUExec(1);
        GPUWriteLong(GPU_CONTROL_RAM_BASE + 0x14, 0);
    };
    GPUReset();
    gpu_reg_bank_0[15] = base + 0x100;
    gpu_reg_bank_0[1] = 2;
    gpu_reg_bank_0[2] = 0x1234abcd;
    GPUWriteLong(base + 0x104, 0xdeadbeef);
    execute((61 << 10) | (1 << 5) | 2); // STORE R2,(R15+R1)
    if (GPUReadLong(base + 0x100) != 0x1234abcd ||
        GPUReadLong(base + 0x104) != 0xdeadbeef) return false;
    for (unsigned value : {1u, 320u, 0x800000u, 0x80000000u}) {
        gpu_reg_bank_0[1] = value;
        execute((56 << 10) | (1 << 5) | 2); // NORMI R1,R2
        const int shift = int(gpu_reg_bank_0[2]);
        if (shift < -23 || shift > 8) return false;
        auto normalized = shift < 0 ? value << -shift : value >> shift;
        if (normalized < 0x800000 || normalized > 0xffffff) return false;
    }
    GPUReset();
    return true;
}

static bool blitterTiming()
{
    // Two 64-bit phrases, each with source read, destination read and write.
    auto copy = [] {
        BlitterWriteLong(0x00, 0x10000);
        BlitterWriteLong(0x04, 0x4220);
        BlitterWriteLong(0x24, 0x20000);
        BlitterWriteLong(0x28, 0x4220);
        BlitterWriteLong(0x3c, 0x00010008);
        BlitterWriteLong(0x38, 0x01800609);
    };
    auto idle = [] { return BlitterReadLong(0x38) & 1; };
    copy();
    if (!idle()) return false;
    BlitterSetTiming(true);
    copy();
    BlitterAdvance(5);
    if (idle()) return false;
    BlitterAdvance(1);
    if (!idle()) return false;
    copy();
    BlitterReset();
    if (!idle()) return false;
    BlitterSetTiming(false);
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
            if (!gpuInstructions() || !blitterTiming()) return false;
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
    cart.resize(0x100000,0xff);
    std::ofstream(path,std::ios::binary).write(reinterpret_cast<char*>(cart.data()),cart.size());
    std::vector<uint8_t> bios(0x20000);
    const uint8_t vector[]={0,0x20,0,0,0,0xe0,0,8,0x4e,0xf9,0,0x80,0x20,0};
    std::copy_n(vector,sizeof(vector),bios.begin());
    std::ofstream("iris-test.rom",std::ios::binary).write(reinterpret_cast<char*>(bios.data()),bios.size());
    settings.setBool("Jaguar/UseBIOS",true);
    settings.setString("Jaguar/BIOSFile","iris-test.rom");
    settings.setInt("Jaguar/Performance",150);
    JaguarSystem boot;
    if(!boot.loadROM(path) || boot.programCounter()!=0xe00008) return false;
    boot.start();
    boot.step();
    if(boot.programCounter()!=0x802000) return false;
    boot.step();
    if(m68k_get_reg(nullptr,M68K_REG_D0)<21000 || std::abs(boot.frameSeconds()-0.02)>1e-6) return false;
    settings.remove("Jaguar/UseBIOS");
    settings.remove("Jaguar/BIOSFile");
    settings.remove("Jaguar/Performance");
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
    std::ofstream audit;
    if(std::getenv("IRIS_AUDIT")){
        audit.open("frames.csv");
        audit<<"frame,pc,w,h,hash,lit,pixels,peak,samples\n";
    }
    uint32_t last = 0;
    while (count < frames) {
        const int ran = clock.advance(realtime ? now() : start + count * core.frameSeconds() + 1e-7, [&] {
            if (count >= frames) return core.frameSeconds();
            JaguarInputState pad{};
            pad.a = count >= 180 && count % 120 < 10;
            if(std::getenv("IRIS_TEST_BIOS") && count<650) pad.a=false;
            if(auto keys=std::getenv("IRIS_TEST_KEYS")){
                pad={};
                for(std::string script=keys;!script.empty();){
                    int at=0,len=0;char button=0;
                    if(sscanf(script.c_str(),"%c%d:%d",&button,&at,&len)==3 && count>=at && count<at+len){
                        if(button=='A')pad.a=true;
                        if(button=='B')pad.b=true;
                        if(button=='C')pad.c=true;
                        if(button=='D')pad.down=true;
                        if(button=='L')pad.left=true;
                        if(button=='R')pad.right=true;
                        if(button=='U')pad.up=true;
                        if(button=='P')pad.pause=true;
                        if(button=='O')pad.option=true;
                    }
                    auto split=script.find(',');
                    if(split==std::string::npos)break;
                    script.erase(0,split+1);
                }
            }
            core.setJaguarInputState(pad);
            core.step();
            const uint32_t* pixels = core.getFrameBuffer();
            if(auto every=std::getenv("IRIS_TEST_SHOTS");every && atoi(every)>0 && count%atoi(every)==0){
                auto img=SDL_CreateRGBSurfaceWithFormatFrom(const_cast<uint32_t*>(pixels),core.getFrameWidth(),core.getFrameHeight(),32,core.frameStride()*4,SDL_PIXELFORMAT_RGBA32);
                if(img){SDL_SaveBMP(img,(std::to_string(count)+".bmp").c_str());SDL_FreeSurface(img);}
            }
            uint32_t hash = 0, lit = 0;
            for (int y=0; y<core.getFrameHeight(); y+=2)
                for (int x=0; x<core.getFrameWidth(); x+=2)
                {
                    auto px=pixels[y*core.frameStride()+x];
                    hash = hash * 31 + px;
                    lit += !!(px & 0xf0f0f0);
                }
            if(audit.is_open()){
                int w=core.getFrameWidth(),h=core.getFrameHeight();
                audit<<count<<","<<core.programCounter()<<","<<w<<","<<h<<","<<hash<<","<<lit<<","<<((w+1)/2)*((h+1)/2)<<","<<IrisAudio::peak.exchange(0)<<","<<IrisAudio::count.load()<<"\n";
                if(count%120==0) audit.flush();
            }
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
    if(auto scale=std::getenv("IRIS_TEST_SCALE")) AppSettings::instance().setInt("Jaguar/Performance",atoi(scale));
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
    if (mode == "jaguar") ok = jaguar() && discBoot();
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
