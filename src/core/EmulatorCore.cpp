#include "core/audio/AudioOutput.h"
#include "EmulatorCore.h"
#include <filesystem>
#include <cstdio>
#include <cstring>
#include <algorithm>

EmulatorCore::EmulatorCore()
{
    tia = new TIA();
    riot = new RIOT();
    memset(ram128, 0, sizeof(ram128));
    frameW = 160;
    frameH = 312;
    frameBuffer.resize(frameW * frameH, 0xFF000000);
}

EmulatorCore::~EmulatorCore()
{
    closeAudio();
    delete cpu;
    delete tia;
    delete riot;
}

bool EmulatorCore::loadROM(const std::string& path)
{
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz <= 0 || sz > 0x80000) { fclose(f); return false; }
    romData.resize((int)sz);
    if (fread(romData.data(), 1, sz, f) != size_t(sz)) { fclose(f); return false; }
    fclose(f);
    romPath = path;
    auto name = std::filesystem::path(path).filename().string();
    std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c){ return std::toupper(c); });
    setTVStandard(name.find("(PAL)") != std::string::npos || name.find("[PAL]") != std::string::npos
                  ? TVStandard::PAL : TVStandard::NTSC);

    auto rcb = [this](uint16_t addr)->uint8_t { return this->busRead(addr); };
    auto wcb = [this](uint16_t addr, uint8_t v) { this->busWrite(addr, v); };
    if (cpu) delete cpu;
    cpu = new CPU6507(rcb, wcb);

    cpu->cycleCallback = [this]() {
        riot->tick(1);
        if (tia) {
            tia->tickSingleClock();
            tia->tickSingleClock();
            tia->tickSingleClock();
            m_tiaClocksAdvanced += 3;
        }
    };

    mapper = MapperFactory::createMapperForROM(&romData, QString::fromStdString(path), "");
    if (mapper) mapper->reset();

    return true;
}

void EmulatorCore::start()
{
    if (!cpu) return;
    cpu->reset();
    m_running = true;
}

void EmulatorCore::stop()
{
    m_running = false;
}

void EmulatorCore::setTVStandard(TVStandard std)
{
    if (tia) tia->setTVStandard(std);
    cyclesPerFrame = (std == TVStandard::NTSC) ? 19912 : 23712;
}

TVStandard EmulatorCore::getTVStandard() const
{
    return tia ? tia->getTVStandard() : TVStandard::NTSC;
}

uint8_t EmulatorCore::busRead(uint16_t addr) const
{
    addr &= 0x1FFF;

    if (addr & 0x1000) {
        if (mapper) return mapper->read(addr);
        if (romData.isEmpty()) return 0;
        uint32_t idx = (addr - 0x1000) % (uint32_t)romData.size();
        return static_cast<uint8_t>(romData[(int)idx]);
    }

    if (!(addr & 0x0080)) {
        return tia->read(addr & 0x0F);
    }

    if (addr & 0x0200) {
        return riot->read(addr);
    }

    return ram128[addr & 0x7F];
}

void EmulatorCore::busWrite(uint16_t addr, uint8_t val)
{
    addr &= 0x1FFF;

    if (addr & 0x1000) {
        if (mapper) mapper->write(addr, val);
        return;
    }

    if (!(addr & 0x0080)) {
        tia->lastDataBus = val;
        tia->write(addr & 0x3F, val);
        return;
    }

    if (addr & 0x0200) {
        riot->write(addr, val);
        return;
    }

    ram128[addr & 0x7F] = val;
}

void EmulatorCore::step()
{
    if (!m_running || !cpu) return;
    int cycles = 0;
    while (cycles < cyclesPerFrame) {
        if (tia && tia->wsyncHalt()) {
            int wsyncClocks = 0;
            while (tia->wsyncHalt() && wsyncClocks < 228) {
                tia->tickSingleClock();
                wsyncClocks++;
            }
            if (tia->wsyncHalt()) tia->clearWsync();
            riot->tick((wsyncClocks + 2) / 3);
            cycles += (wsyncClocks + 2) / 3;
            continue;
        }
        m_tiaClocksAdvanced = 0;
        int c = cpu->step();
        cycles += c;
        int remaining = c * 3 - m_tiaClocksAdvanced;
        for (int i = 0; i < remaining; ++i)
            tia->tickSingleClock();
        if (remaining > 0) riot->tick(remaining / 3);
    }
    if (tia) {
        QImage img = tia->getFrame();
        int w = img.width();
        int h = img.height();
        if (!img.isNull() && w > 0 && h > 0) {
            frameBuffer.resize(w * h);
            for (int y = 0; y < h; y++) {
                const QRgb* src = reinterpret_cast<const QRgb*>(img.scanLine(y));
                for (int x = 0; x < w; x++)
                    frameBuffer[y * w + x] = src[x];
            }
            frameW = w;
            frameH = h;
        }
    }
}

const uint32_t* EmulatorCore::getFrameBuffer() const
{
    return frameBuffer.empty() ? nullptr : frameBuffer.data();
}

int EmulatorCore::getFrameWidth() const
{
    return frameW;
}

int EmulatorCore::getFrameHeight() const
{
    return frameH;
}

bool EmulatorCore::saveState(const std::string& path)
{
    (void)path;
    return false;
}

bool EmulatorCore::loadState(const std::string& path)
{
    (void)path;
    return false;
}

// Audio output via SDL

void EmulatorCore::audioCallback(void* userdata, Uint8* stream, int len)
{
    auto* core = static_cast<EmulatorCore*>(userdata);
    int samples = len / sizeof(int16_t);
    auto* out = reinterpret_cast<int16_t*>(stream);

    if (!core->m_audio_enabled || !core->tia) {
        memset(stream, 0, len);
        return;
    }

    core->tia->readAudioBuffer(out, samples);

    if (core->m_audio_volume < 100) {
        int vol = core->m_audio_volume;
        for (int i = 0; i < samples; i++) {
            out[i] = static_cast<int16_t>((int)out[i] * vol / 100);
        }
    }
    IrisAudio::observe(out,samples);
}

void EmulatorCore::initAudio(const std::string& deviceName)
{
    closeAudio();

    SDL_AudioSpec desired{};
    SDL_AudioSpec obtained{};

    desired.freq = m_audio_sample_rate;
    desired.format = AUDIO_S16SYS;
    desired.channels = 1;
    desired.samples = 1024;
    desired.callback = audioCallback;
    desired.userdata = this;

    const char* devName = nullptr;
    if (!deviceName.empty() && deviceName != "System Default" && deviceName != "default")
        devName = deviceName.c_str();

    m_audio_device = IrisAudio::open(devName, desired, &obtained, SDL_AUDIO_ALLOW_FREQUENCY_CHANGE);
    if (m_audio_device == 0) {
        printf("SDL_OpenAudioDevice failed: %s\n", SDL_GetError());
        return;
    }

    m_audio_sample_rate = obtained.freq;
    if (tia) tia->setAudioSampleRate(m_audio_sample_rate);

    printf("Audio device opened: %s rate=%d channels=%d samples=%d\n",
           devName ? devName : "default", obtained.freq, obtained.channels, obtained.samples);

    SDL_PauseAudioDevice(m_audio_device, 0);
}

void EmulatorCore::closeAudio()
{
    if (m_audio_device != 0) {
        IrisAudio::close(m_audio_device);
        m_audio_device = 0;
    }
}

void EmulatorCore::setAudioVolume(int percent)
{
    m_audio_volume = std::clamp(percent, 0, 100);
}

void EmulatorCore::setAudioEnabled(bool enabled)
{
    m_audio_enabled = enabled;
    if (m_audio_device != 0) {
        SDL_PauseAudioDevice(m_audio_device, enabled ? 0 : 1);
    }
}

void EmulatorCore::setJoystickState(const JoystickState& s)
{
    if (riot) {
        riot->setJoystickState(s);
        riot->setSelect(s.select);
        riot->setReset(s.reset);
        if (s.p0DiffToggle && !m_prev_js.p0DiffToggle)
            riot->setP0Diff(!riot->getP0Diff());
        if (s.colorBWToggle && !m_prev_js.colorBWToggle)
            riot->setColorBW(!riot->getColorMode());
    }
    if (tia) {
        tia->setFireButton(0, s.fire);
        tia->setFireButton(1, s.p1fire);
    }
    m_prev_js = s;
}
