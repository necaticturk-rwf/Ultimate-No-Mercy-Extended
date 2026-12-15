// N64ModernRuntime native library for the standalone 0.87.0 Windows build.
#define NOMINMAX
#include <windows.h>
#include <recomp.h>
#include "motion.h"

namespace {
using namespace plates;
using U=uint32_t;
struct Ram {
    uint8_t* ram;
    U& operator[](U address) const { return *reinterpret_cast<U*>(ram+(address-0x80000000u)); }
    int byte(U address) const { return ram[(address-0x80000000u)^3]; }
};

fs::path root() {
    wchar_t file[32768];
    DWORD len=GetModuleFileNameW(nullptr,file,32768);
    if (!len || len>=32768) fail("No program path");
    return fs::path(file).parent_path();
}

// Locate arena_current in the release mod regardless of the order of the
// three stock optional mods. Offsets are relative to its relocated section.
// a_in is the actual choice BEFORE arena_plays_as folds folder arenas.
U arcade(Ram r) {
    for (U mask=0;mask<8;++mask) {
        U base=0x81000000u + (mask&1?0x1db0:0) + (mask&2?0x2550:0) + (mask&4?0x870:0);
        if (r[base+0x11ff18]==0x3c018139 && r[base+0x11ff1c]==0x8c2273e0 &&
            r[base+0x11ff30]==0x24420009 && r[base+0x11ff68]==0x342110f1) return base;
    }
    return 0;
}

struct Writer {
    Ram mem;
    U cursor;
    void emit(U a,U b) {
        mem[cursor]=a; mem[cursor+4]=b; cursor+=8;
    }
    static U pair(int x,int y) { return (U(x)<<16) | uint16_t(y); }
    void layer(const Layer& l,const Quad& q,U texture,int v,int index,U alpha) {
        emit(0xde000000,0x80125150); // NM's existing front layer vertices
        if(v==5) {
            emit(index ? 0xfc121824 : 0xfcffffff,index ? 0xff33ffff : 0xfffe793c);
            for(int k=0;k<4;++k)
                emit(0x02100000+2*k,index ? ((k<2?0x80808000:0xffffff00)|alpha)
                                           : ((k<2?0:0x80808000)|(alpha/2)));
        } else emit(0xfc119623,0xff2fffff);
        emit(0xfa000000,0xffffff00|alpha);
        emit(0xfd100000,texture+16); emit(0xe8000000,0);
        emit(0xf5000100,0x07000000); emit(0xe6000000,0);
        emit(0xf0000000,0x0703c000); emit(0xe7000000,0);
        emit(0xfd500000,texture+48); emit(0xf5500000,0x07000000);
        emit(0xe6000000,0);
        U line=l.tw/16;
        emit(0xf3000000,0x07000000 | ((l.tw*l.th/4-1)<<12) | (((2047+line)/line)&4095));
        emit(0xe7000000,0); emit(0xf5400000|(line<<9),0);
        emit(0xf2000000,((l.tw-1)<<14)|((l.th-1)<<2));
        for(int k=0;k<4;++k) emit(0x02180000+2*k,pair(q.x[k]*4,q.y[k]*4));
        for(int k=0;k<4;++k) emit(0x02140000+2*k,pair(((k&1)!=q.mirror)?l.tw*32:0,k>=2?l.th*32:0));
        emit(0x07000206,0x604);
    }
};

// Match arcade_arenas.cpp ordering and require agreement with the loaded
// folder record. A missing opt-in never inherits the based_on graphic.
const Show* folder_show(const fs::path& game,Ram r,U base,U n) {
    if(n>=233 || n>=r[base+0x175b0c]) return nullptr;
    auto env=std::getenv("WCW_ARENAS_DIR");
    auto dir=env && *env ? fs::path(env) : game/"arenas";
    std::vector<fs::path> folders;
    for(auto& e:fs::directory_iterator(dir))
        if(e.is_directory() && e.path().filename().native()[0]!=L'_') folders.push_back(e.path());
    std::sort(folders.begin(),folders.end());
    U i=0;
    for(auto& folder:folders) {
        auto file=folder/"arena.json";
        if(!fs::is_regular_file(file)) continue;
        auto j=json_file(file);
        if(!j.contains("name") || !j["name"].is_string() || j["name"]=="" ||
           !j.contains("based_on") || !j["based_on"].is_number_integer()) continue;
        if(i++!=n) continue;
        U addr=base+0x3973e8+36*n;
        auto name=j["name"].get<std::string>().substr(0,27);
        if(!j.contains("nameplate") || j["based_on"]!=r[addr] || r.byte(addr+8+name.size())) return nullptr;
        for(U k=0;k<name.size();++k) if(r.byte(addr+8+k)!=uint8_t(name[k])) return nullptr;
        return by_id(j["nameplate"].get<std::string>());
    }
    return nullptr;
}

// Locate a COMPLETE caption (including the native text preamble) before
// changing a single command. No writes to venue tables, global files or names.
void frame(Ram r,U storage) {
    if (r[0x800457a0] || r[0x800457a4]>>16!=42 || !r[0x800a872c] || r[0x800a872c]>29) return;
    U t=r[0x80106260]&255, list=r[0x80133ab0];
    if(!t || t>=144 || (list!=0x8015cda8 && list!=0x80164da8)) return;
    static const U base=arcade(r);
    if(!base || storage<0x81000000 || storage>0x82000000) return;
    U extra=r[base+0x3973e0], venue=r.byte(0x800bd5a0);
    if(venue>=10 || (extra && venue!=7) || extra>246) return;
    int arena=extra ? int(9+extra) : int(venue);
    const U limit=list+0x8000;
    U p=list;
    for(;p+32<limit;p+=8) {
        if(r[p]==0xdf000000) return;
        if(r[p]==0xde000000 && r[p+4]==0xf3780 && r[p+8]==0xfc119623 && r[p+12]==0xff2fffff &&
           r[p+16]==0xfa000000 && r[p+24]==0xde000000 && r[p+28]==0x80125150) break;
    }
    U start=p+8, text=start+16, record=r[0x801254ac+4*venue];
    if(record<0x80125280 || record>=0x801254ac || (record&1)) return;
    int count=0;
    while(record+18<=0x801254ac && (r.byte(record)||r.byte(record+1))) {
        if(++count>4 || text+184>=limit || r[text]!=0xde000000 || r[text+4]!=0x80125150 ||
           r[text+8]!=0xfd100000 || r[text+176]!=0x07000206) return;
        text+=184; record+=18;
    }
    if(!count || record+18>0x801254ac || text+24>=limit || r[text]!=0xfa000000 ||
       r[text+8]!=0xde000000 || r[text+12]!=0x80125150 || r[text+20]!=0x45830) return;
    U end=text+24;
    while(end+8<limit && r[end]!=0xdf000000 && r[end]!=0xde000000) end+=8;
    // The shared palette includes a second list call; the text quads follow it.
    if(end+8<limit && r[end]==0xde000000 && r[end+4]==0xf3748) {
        end+=8;
        while(end+8<limit && r[end]!=0xdf000000 && r[end]!=0xde000000) end+=8;
    }
    if(end+8>=limit) return;
    static const auto game=root();
    static const Show* show=nullptr;
    static Bytes data;
    static int last=-1;
    static U prev=0;
    if(last!=arena || t<=prev) {
        show=nullptr; last=arena; prev=t;
        const Show* found=arena<23 ? resolve(game,arena) : folder_show(game,r,base,arena-23);
        if(found) { data=load(game,*found); show=found; }
    }
    prev=t;
    if(!show) return;
    Motion m(show->venue,int(t));
    // Same ping-pong schedule as the game. 0x400 bytes of list, then at
    // most 6288 bytes of TEX per 0x2800-byte half of our own NRM BSS.
    U dl=storage+(list==0x80164da8 ? 0x2800:0), tex=dl+0x400;
    for(size_t i=0;i<data.size();i+=4) r[tex+U(i)]=be32(data,i);
    Writer out{r,dl};
    int index=0;
    for(auto& l:show->layers) {
        out.layer(l,m.quad(l,index),tex,show->venue,index,m.alpha);
        tex+=show->venue==5 ? 2096 : l.bytes();
        ++index;
    }
    out.emit(0xe7000000,0); out.emit(0xfc119623,0xff2fffff); out.emit(0xdf000000,0);
    int cx=(r.byte(record+10)<<8)+r.byte(record+11);
    int cy=(r.byte(record+12)<<8)+r.byte(record+13)+5;
    for(U a=text+24;a<end;a+=8) if((r[a]>>16)==0x218) {
        U xy=r[a+4];
        int x=int16_t(xy>>16),y=int16_t(xy);
        r[a+4]=Writer::pair(4*m.tx+(x-4*cx)*4/5,m.text ? y+4*(m.ty-cy) : -1024);
    }
    r[start]=0xde000000; r[start+4]=dl;
    r[start+8]=0xde010000; r[start+12]=text;
}
} // namespace

extern "C" {
__declspec(dllexport) unsigned recomp_api_version=1;
__declspec(dllexport) void plate_frame(uint8_t* ram,recomp_context* ctx) noexcept {
    try { frame({ram},uint32_t(ctx->r6)); }
    catch (...) {} // malformed or missing external files leave the game's list intact
}
}
