#include "JaguarCD.h"
#include <algorithm>
#include <array>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <vector>

#include "dac.h"
#include "dsp.h"
#include "event.h"
extern "C" { int irisDiscActive = 0; }

namespace {
constexpr unsigned sectorSize=2352, ramEnd=0x200000;
struct Track {
    std::filesystem::path file;
    unsigned offset, start, length, session;
};
struct Drive {
    std::vector<Track> tracks;
    unsigned pos=0, dest=0, end=0, error=0, rate=75, offset=sectorSize;
    unsigned start=0, last=0, marker=0;
    bool serial=false, audio=false, muted=false, scheduled=false;
    bool circular=false, markerMode=false, searching=false;
    int left=0, right=0;
    std::array<uint8_t,sectorSize> data{};
    std::filesystem::path file;
    std::ifstream stream;
    bool paused=false, reading=false, swap=false;
} drive;

void msf(uint8_t* out, unsigned n) {
    out[0]=n/4500; out[1]=n/75%60; out[2]=n%75;
}
uint32_t be32(const uint8_t* p) {
    return (uint32_t(p[0])<<24)|(p[1]<<16)|(p[2]<<8)|p[3];
}
void swapSamples(uint8_t* p,size_t len) {
    for(size_t i=1;i<len;i+=2) std::swap(p[i-1],p[i]);
}
bool parseCue(const std::filesystem::path& cue) {
    std::ifstream in(cue);
    unsigned session=1, number=0, total=150, sectors=0, gap=0;
    std::filesystem::path file;
    bool pending=false;
    for(std::string line;std::getline(in,line);){
        std::istringstream fields(line);
        std::string key, name, type;
        fields>>key;
        if(key=="REM" && fields>>name && name=="SESSION"){
            unsigned next;
            if(!(fields>>next) || next<session || next>2) return false;
            if(next!=session) total+=11400;
            session=next;
        } else if(key=="FILE"){
            if(pending || !(fields>>std::quoted(name)>>type) || type!="BINARY") return false;
            auto leaf=std::filesystem::u8path(name);
            if(leaf.has_parent_path() || leaf.empty()) return false;
            file=cue.parent_path()/leaf;
            if(!is_regular_file(file)) return false;
            auto n=file_size(file);
            if(!n || n%sectorSize || n/sectorSize>450000) return false;
            sectors=unsigned(n/sectorSize);
        } else if(key=="TRACK"){
            if(pending || !(fields>>number>>type) || number!=drive.tracks.size()+1 ||
               number>99 || !sectors || (type!="AUDIO" && type!="MODE1/2352" && type!="MODE2/2352")) return false;
            pending=true;
        } else if(key=="PREGAP" || key=="INDEX"){
            unsigned i=1,m,s,f;
            char a,b;
            if(key=="INDEX" && (!(fields>>i) || i!=1)) continue;
            if(!pending || !(fields>>m>>a>>s>>b>>f) || a!=':' || b!=':' || m>99 || s>=60 || f>=75) return false;
            unsigned offset=(m*60+s)*75+f;
            if(key=="PREGAP"){gap=offset;continue;}
            if(offset>=sectors) return false;
            if(!drive.tracks.empty() && drive.tracks.back().file==file){
                auto& prev=drive.tracks.back();
                if(offset<=prev.offset) return false;
                prev.length=offset-prev.offset;
                total-=sectors;
            }
            total+=gap;
            drive.tracks.push_back({file,offset,total+offset,sectors-offset,session});
            total+=sectors;
            if(total>=450000) return false;
            pending=false; gap=0;
        }
    }
    if(pending || !number) return false;
    auto toc=jagMemSpace+0x2c00;
    memset(toc,0,1024);
    toc[2]=1; toc[3]=number; toc[4]=session; msf(toc+5,total);
    unsigned id=0;
    for(const auto& t:drive.tracks){
        toc+=8; toc[0]=++id; toc[4]=t.session-1;
        msf(toc+1,t.start); msf(toc+5,t.length);
    }
    return true;
}
}

namespace { void transferWord(); }
void JaguarCDClose(){
    if(drive.scheduled) RemoveCallback(transferWord);
    irisDiscActive=0;
    drive=Drive{};
}

bool JaguarCDBoot(const std::string& path,uint32_t& entry) {
    JaguarCDClose();
    memset(jagMemSpace,0,ramEnd);
    if(!parseCue(std::filesystem::path(path))) return false;
    constexpr char marker[]="ATARI APPROVED DATA HEADER ATRI ";
    for(const auto& t:drive.tracks){
        std::ifstream in(t.file,std::ios::binary);
        in.seekg(uint64_t(t.offset)*sectorSize);
        std::vector<uint8_t> data(std::min(t.length*sectorSize,0x300000u));
        if(!in.read(reinterpret_cast<char*>(data.data()),data.size())) return false;
        for(int order=0;order<2;++order){
            if(order) swapSamples(data.data(),data.size());
            auto p=std::search(data.begin(),data.end(),marker,marker+32);
            if(data.end()-p<40) continue;
            auto addr=be32(&p[32]), size=be32(&p[36]);
            if(addr<0x4000 || addr>=ramEnd || addr%2 || size<2 || size>ramEnd-addr || size>data.end()-p-40) continue;
            std::copy_n(p+40,size,jagMemSpace+addr);
            for(unsigned pc=0x3000;pc<=0x306c;pc+=6){
                jagMemSpace[pc]=0x4e; jagMemSpace[pc+1]=0x75; // RTS after BIOS service
            }
            jagMemSpace[0x3004]=1;
            drive.swap=order!=0;
            entry=addr;
            irisDiscActive=1;
            return true;
        }
    }
    return false;
}

namespace {
bool nextSector(){
    auto& d=drive;
    const auto t=std::find_if(d.tracks.begin(),d.tracks.end(),[&](const Track& x){
        return d.pos>=x.start && d.pos-x.start<x.length;
    });
    if(t==d.tracks.end()) return false;
    if(d.file!=t->file){
        d.stream=std::ifstream(t->file,std::ios::binary);
        d.file=t->file;
    }
    d.stream.clear();
    d.stream.seekg(uint64_t(t->offset+d.pos-t->start)*sectorSize);
    if(!d.stream.read(reinterpret_cast<char*>(d.data.data()),sectorSize)) return false;
    if(d.swap) swapSamples(d.data.data(),sectorSize);
    d.offset=0;
    ++d.pos;
    return true;
}

void transferWord();
void scheduleWord(){
    auto& d=drive;
    if(d.scheduled || !d.reading || d.paused) return;
    d.scheduled=true;
    // 588 stereo pairs per sector at 75 or 150 sectors per second.
    SetCallbackTime(transferWord,1000000.0/(588*d.rate));
}

void transferWord(){
    auto& d=drive;
    d.scheduled=false;
    if(!d.reading || d.paused) return;
    if(d.offset==sectorSize && !nextSector()){
        d.error=d.dest;
        d.reading=false;
        return;
    }
    auto p=d.data.data()+d.offset;
    d.offset+=4;
    const uint32_t pair=be32(p);
    if(d.serial && !(smode & SMODE_INTERNAL)){
        lrxd=pair>>16;
        rrxd=uint16_t(pair);
        DSPSetIRQLine(DSPIRQ_SSI,1);
    }
    if(d.audio){
        d.left=int16_t(pair>>16);
        d.right=int16_t(pair);
    } else if(!d.serial){
        // High-level CD BIOS buffer service. Custom SSI handlers own
        // all memory transfers when CD_jeri selects the serial path.
        if(d.searching){
            if(pair==d.marker) d.searching=false;
        }else{
            if(d.dest>=d.end || d.end>ramEnd || d.start>=d.end){d.reading=false;return;}
            const unsigned count=std::min(4u,d.end-d.dest);
            memcpy(jagMemSpace+d.dest,p,count);
            d.last=d.dest;
            d.dest+=count;
            if(d.dest==d.end){
                if(d.circular) d.dest=d.start;
                else d.reading=false;
            }
        }
    }
    scheduleWord();
}
}

void JaguarCDMix(int& left,int& right){
    const auto& d=drive;
    if(d.reading && d.audio && !d.paused && !d.muted && !d.serial){
        left+=d.left;
        right+=d.right;
    }
}

// Jaguar CD BIOS entry table. All destinations are offsets into emulated RAM.
extern "C" void IrisCDService(uint32_t pc,uint32_t* r) {
    auto& d=drive;
    switch(pc){
    case 0x3000: case 0x3060: case 0x3066:
        d.markerMode=pc==0x3060;
        d.serial=false;
        d.reading=false;
        break;
    case 0x3006:
        d.rate=(r[0]&1)?150:75;
        d.audio=!(r[0]&2);
        break;
    case 0x3012: d.serial=(r[0]&0xffff)!=0; break;
    case 0x301e: case 0x3042: d.reading=false; break;
    case 0x3024: d.muted=true; break;
    case 0x302a: d.muted=false; break;
    case 0x3030: d.paused=true; break;
    case 0x3036: d.paused=false; scheduleWord(); break;
    case 0x303c:
        d.reading=false;
        d.pos=((r[0]>>16&255)*60+(r[0]>>8&255))*75+(r[0]&255);
        d.offset=sectorSize;
        d.dest=d.start=r[8]; d.end=r[9]; d.error=0;
        d.last=d.dest-4;
        d.paused=false;
        d.left=d.right=0;
        if(r[0]&0x80000000) break;
        d.searching=d.markerMode;
        d.marker=r[1];
        d.circular=d.markerMode && r[2]!=0;
        if(!d.audio && !d.serial){
            if(d.circular){
                if(r[2]<3 || r[2]>21 || d.start>ramEnd-(1u<<r[2])) break;
                d.end=d.start+(1u<<r[2]);
            }
            if(d.dest>=d.end || d.end>ramEnd) break;
        }
        d.reading=true;
        scheduleWord();
        break;
    case 0x304e: r[8]=d.last; r[9]=d.error; break;
    case 0x305a: if(r[8]<=ramEnd-1024) memmove(jagMemSpace+r[8],jagMemSpace+0x2c00,1024); break;
    }
}
