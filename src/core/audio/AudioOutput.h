#pragma once
#include <SDL.h>
#include <atomic>
#include <algorithm>
#include <string>

// Single active console. Only the 2600 callback writes from the audio thread.
namespace IrisAudio {
inline std::atomic<unsigned> peak{0};
inline std::atomic<uint64_t> count{0};
inline SDL_AudioDeviceID device=0;
inline std::string error;
inline void observe(const int16_t *samples, int n){
    unsigned high=0;
    for(int i=0;i<n;++i) high=std::max(high,unsigned(std::abs(int(samples[i]))));
    peak.store(std::max(peak.load(),high));
    count.fetch_add(n);
}
inline bool live(){
    return device && SDL_GetAudioDeviceStatus(device)==SDL_AUDIO_PLAYING;
}
inline void close(SDL_AudioDeviceID &id){
    if(id) SDL_CloseAudioDevice(id);
    if(device==id) device=0;
    id=0;
}
inline SDL_AudioDeviceID open(const char *name,SDL_AudioSpec &spec, SDL_AudioSpec *have=nullptr,int flags=0){
    count=0; peak=0; error.clear();
    auto attempt=[&](const char *target){return SDL_OpenAudioDevice(target,0,&spec,have,flags);};
    device=attempt(name);
    if(!device && name) device=attempt(nullptr);
#ifdef _WIN32
    // Recover when the selected Windows backend has no working endpoint.
    if(!device && !SDL_getenv("SDL_AUDIODRIVER")){
        for(auto driver:{"wasapi","directsound","winmm"}){
            SDL_AudioQuit();
            if(SDL_AudioInit(driver)==0 && (device=attempt(nullptr))) break;
        }
    }
#endif
    if(!device) error=SDL_GetError();
    return device;
}
}
