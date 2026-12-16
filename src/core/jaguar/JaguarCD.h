#pragma once
#include "IEmulatorCore.h"
#include "input/SDLInput.h"
#include "core/audio/AudioOutput.h"
#include "../../../third_party/libretro/libretro.h"
#include <QtCore>
#include <QImage>

// The libretro API is process-global. Iris destroys a session before opening the next.
class JaguarCD final : public IEmulatorCore {
    inline static JaguarCD *active=nullptr;
    QLibrary lib{QCoreApplication::applicationDirPath()+"/cores/virtualjaguar_libretro.dll"};
    QByteArray base,disc;
    QHash<QByteArray,QByteArray> defaults;
    QImage frame;
    SDL_AudioDeviceID audio=0;
    int volume=80, sampleRate=48000;
    double period=1./59.94;
    bool initialized=false, loaded=false, playing=false, sound=true;
    QVector<int16_t> pcm;
    decltype(&retro_run) run=nullptr;
    decltype(&retro_deinit) deinit=nullptr;
    decltype(&retro_unload_game) unload=nullptr;
    decltype(&retro_get_memory_data) memory=nullptr;
    decltype(&retro_get_memory_size) length=nullptr;
    static bool environment(unsigned cmd,void *data){
        switch(cmd){
        case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT: return *static_cast<retro_pixel_format*>(data)==RETRO_PIXEL_FORMAT_XRGB8888;
        case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:
        case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY:
            *static_cast<const char**>(data)=active->base.constData(); return true;
        case RETRO_ENVIRONMENT_GET_CAN_DUPE: *static_cast<bool*>(data)=true;return true;
        case RETRO_ENVIRONMENT_SET_CONTENT_INFO_OVERRIDE: return true;
        case RETRO_ENVIRONMENT_GET_CORE_OPTIONS_VERSION: *static_cast<unsigned*>(data)=2;return true;
        case RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2_INTL:
            data=static_cast<retro_core_options_v2_intl*>(data)->us;
            [[fallthrough]];
        case RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2:{
            for(auto d=static_cast<retro_core_options_v2*>(data)->definitions;d && d->key;++d)
                active->defaults.insert(d->key,d->default_value);
            return true;
        }
        case RETRO_ENVIRONMENT_GET_VARIABLE:{
            auto v=static_cast<retro_variable*>(data);
            auto it=active->defaults.constFind(v->key);
            v->value=it==active->defaults.cend()?nullptr:it.value().constData();
            return v->value!=nullptr;
        }
        case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE:*static_cast<bool*>(data)=false;return true;
        case RETRO_ENVIRONMENT_SET_SYSTEM_AV_INFO:active->timing(*static_cast<retro_system_av_info*>(data));return true;
        default:return false;
        }
    }
    void timing(const retro_system_av_info &av){
        if(av.timing.fps>20 && av.timing.fps<120) period=1./av.timing.fps;
        if(av.timing.sample_rate>=8000 && av.timing.sample_rate<=192000) sampleRate=qRound(av.timing.sample_rate);
    }
    static int16_t readInput(unsigned port,unsigned device,unsigned,unsigned id){
        if(port) return 0;
        auto &s=active->pad;
        if(device==RETRO_DEVICE_KEYBOARD){
            const bool nums[]={s.n0,s.n1,s.n2,s.n3,s.n4,s.n5,s.n6,s.n7,s.n8,s.n9};
            if(id>=RETROK_0 && id<=RETROK_9) return nums[id-RETROK_0];
            return (id==RETROK_MINUS && s.star)||(id==RETROK_EQUALS && s.hash);
        }
        if(device!=RETRO_DEVICE_JOYPAD) return 0;
        const bool buttons[]={s.b,s.c,s.pause,s.option,s.up,s.down,s.left,s.right,s.a};
        return id<9 && buttons[id];
    }
    static void video(const void *data,unsigned w,unsigned h,size_t pitch){
        if(data && w && h && w<=4096 && h<=4096 && pitch>=4*w)
            active->frame=QImage(static_cast<const uchar*>(data),w,h,pitch,QImage::Format_RGB32).copy();
    }
    static size_t batch(const int16_t *data,size_t frames){
        if(data && frames && active->sound && active->audio && frames<=65536){
            for(size_t i=0;i<frames*2;++i) active->pcm.append(int16_t(data[i]*active->volume/100));
        }
        return frames;
    }
    static void one(int16_t l,int16_t r){int16_t pair[]={l,r};batch(pair,1);}
    void memoryTrack(bool write){
        auto n=length(RETRO_MEMORY_SAVE_RAM);
        auto bytes=static_cast<char*>(memory(RETRO_MEMORY_SAVE_RAM));
        if(!bytes || !n || n>1024*1024) return;
        auto file=QString::fromUtf8(base)+"/memory-track.sav";
        if(write){
            QSaveFile f(file);
            if(f.open(QFile::WriteOnly) && f.write(bytes,n)==qint64(n)) f.commit();
        } else {
            QFile f(file);
            if(f.open(QFile::ReadOnly) && f.size()==qint64(n)) f.read(bytes,n);
        }
    }
public:
    JaguarInputState pad;
    QString error;
    JaguarCD(QString dir):base(dir.toUtf8()){ QDir().mkpath(dir); }
    ~JaguarCD() override {
        closeAudio();
        if(loaded){memoryTrack(true);unload();}
        if(initialized) deinit();
        if(active==this) active=nullptr;
    }
    bool loadROM(const std::string &path) override {
        if(active || !lib.load()){error=lib.errorString();return false;}
        active=this;
#define BIND(name, fn) auto name=reinterpret_cast<decltype(&fn)>(lib.resolve(#fn)); if(!name){error=lib.errorString();return false;}
        BIND(setEnv,retro_set_environment)
        BIND(setVideo,retro_set_video_refresh)
        BIND(setAudio,retro_set_audio_sample)
        BIND(setBatch,retro_set_audio_sample_batch)
        BIND(setPoll,retro_set_input_poll)
        BIND(setState,retro_set_input_state)
        BIND(init,retro_init)
        BIND(load,retro_load_game)
        BIND(info,retro_get_system_av_info)
        BIND(stepFn,retro_run)
        BIND(doneFn,retro_deinit)
        BIND(unloadFn,retro_unload_game)
        BIND(getMemory,retro_get_memory_data)
        BIND(getSize,retro_get_memory_size)
#undef BIND
        run=stepFn;deinit=doneFn;unload=unloadFn;memory=getMemory;length=getSize;
        setEnv(environment);setVideo(video);setAudio(one);setBatch(batch);
        setPoll([]{});setState(readInput);
        init(); initialized=true;
        disc=QByteArray::fromStdString(path);
        retro_game_info game{disc.constData(),nullptr,0,nullptr};
        if(!load(&game)){error="Disco inválido ou incompleto. Confira as sessões e as faixas do CD.";return false;}
        loaded=true;
        retro_system_av_info av{};
        info(&av);timing(av);memoryTrack(false);
        return true;
    }
    void step() override {
        pcm.clear();
        run();
        if(audio && sound && !pcm.isEmpty()){
            IrisAudio::observe(pcm.data(),pcm.size());
            if(SDL_GetQueuedAudioSize(audio)<unsigned(sampleRate/3))
                SDL_QueueAudio(audio,pcm.constData(),pcm.size()*sizeof(int16_t));
        }
    }
    void initAudio(const std::string &name) override{
        closeAudio();
        SDL_AudioSpec spec{};
        spec.freq=sampleRate;spec.channels=2;spec.samples=1024;spec.format=AUDIO_S16SYS;
        audio=IrisAudio::open(name.empty()?nullptr:name.c_str(),spec);
        setAudioEnabled(sound);
    }
    void closeAudio() override{IrisAudio::close(audio);}
    void setAudioEnabled(bool on) override{
        sound=on;
        if(audio){SDL_PauseAudioDevice(audio,!on);if(!on)SDL_ClearQueuedAudio(audio);}
    }
    void setAudioVolume(int v) override{volume=qBound(0,v,100);}
    bool isAudioEnabled()const override{return sound;}
    void start() override{playing=true;}
    void stop() override{playing=false;}
    bool isRunning() const override{return playing;}
    void setJoystickState(const JoystickState&) override{}
    double frameSeconds() const override{return period;}
    const uint32_t *getFrameBuffer()const override{return reinterpret_cast<const uint32_t*>(frame.constBits());}
    int getFrameWidth()const override{return frame.width();}
    int getFrameHeight()const override{return frame.height();}
};
