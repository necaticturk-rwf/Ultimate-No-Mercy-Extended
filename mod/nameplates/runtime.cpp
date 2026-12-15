// N64ModernRuntime native library for the standalone 0.87.0 Windows build.
#define NOMINMAX
#include <windows.h>
#include <recomp.h>
#include "motion.h"
#include "caption.h"
#include <cstdio>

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
    U cursor,limit;
    void emit(U a,U b) {
        if(cursor+8>limit) fail("Display list full");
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

// Diagnostics are off by default. Creating ONE of the two named folders
// enables a bounded per-process log. Observe mode never patches a list.
struct Trace {
    bool observe=false;
    HANDLE file=INVALID_HANDLE_VALUE;
    unsigned rows=0;
    explicit Trace(const fs::path& game) {
        auto dir=game/L"unm-plates-observe";
        observe=fs::is_directory(dir);
        if(!observe) dir=game/L"unm-plates-trace";
        if(!fs::is_directory(dir) || (GetFileAttributesW(dir.c_str())&FILE_ATTRIBUTE_REPARSE_POINT)) return;
        auto path=dir/(L"plates-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64())+L".log");
        file=CreateFileW(path.c_str(),GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    }
    ~Trace() { if(file!=INVALID_HANDLE_VALUE) CloseHandle(file); }
    static U hash(Ram r,U p,U n) {
        U h=2166136261;
        for(U i=0;i<n;i+=4) h=(h^r[p+i])*16777619;
        return h;
    }
    struct Pass {
        Trace& log;
        Ram r;
        U list,end,storage,t,arena,before=0;
        const char* result="native";
        Caption caption;
        U replay=0;
        Pass(Trace& d,Ram ram,U a,U b,U s,U timer,U id):log(d),r(ram),list(a),end(b),storage(s),t(timer),arena(id) {
            if(enabled()) before=hash(r,list,end-list);
        }
        bool enabled() const { return log.file!=INVALID_HANDLE_VALUE && log.rows<4096; }
        ~Pass() {
            if(!enabled()) return;
            U pal=0,tex=0,cmd=0,tlut=0,ci4=0,ci8=0,draws=0;
            for(U p=list;p<end;p+=8) {
                U a=r[p];
                if(a==0xfd100000) pal=r[p+4];
                if(a==0xf0000000) tlut=r[p+4];
                // load_texture_tile(format=1) uses IA8 with the RGBA TLUT on.
                if((r[0x800a872c]%6)==4 && (a==0xfd500000 || a==0xfd68003f)) {
                    cmd=a; tex=r[p+4];
                    if(a==0xfd500000) ++ci4; else ++ci8;
                }
                draws+=a==0x07000206;
            }
            U ptr=r[0x80133c28],at=r[0x80133c20],id=0;
            if(ptr>=0x80000000 && ptr<0x81fff000 && at<2048)
                id=(r.byte(ptr+at*2)<<8)|r.byte(ptr+at*2+1);
            U header=0,pixels=0;
            if(pal>=16 && pal<=0x7fedf0 && !(pal&3)) {
                U a=0x80000000+pal-16;
                if((r[a]>>8)==0x544558 && r[a+4]==0x00400040) {
                    header=r[a+8];
                    if(header==0x04020010 || header==0x08020100)
                        pixels=hash(r,a,header==0x04020010 ? 2096:4624);
                }
            }
            char b[1024];
            int n=std::snprintf(b,sizeof b,
                "0.1.1 #%u arena=%u step=%u t=%u slot=%u list=%x bytes=%u bss=%x mode=%s result=%s "
                "dl=%08x/%08x replay=%u draws=%u video=%u at=%u id=%x ci4=%u ci8=%u fd=%x tex=%x pal=%x tlut=%x "
                "fmt=%08x frame=%08x panelA=%08x panelB=%08x vidDL=%08x/%08x lines=%d",
                ++log.rows,arena,r[0x800a872c],t,r[0x80106260]>>8,list,end-list,storage,
                log.observe?"observe":"apply",result,before,hash(r,list,end-list),replay,draws,
                r[0x80133c24],at,id,ci4,ci8,cmd,tex,pal,tlut,header,pixels,
                hash(r,0x806e8100,4624),hash(r,0x806ea000,4624),
                hash(r,0x806bc000,4096),hash(r,0x806bd000,4096),caption.count);
            for(int i=0;i<caption.count && n>0 && n<880;++i) {
                auto& l=caption.lines[i];
                n+=std::snprintf(b+n,sizeof b-n," [%d,%d,%d,%d]->[%d,%d,%d,%d]",
                    l.left,l.top,l.right,l.bottom,l.x,l.y,l.x+l.width,l.y+l.height);
            }
            if(n>0 && n<1022) {
                b[n++]='\r'; b[n++]='\n';
                DWORD written;
                WriteFile(log.file,b,n,&written,nullptr);
            }
        }
    };
};

void frame(Ram r,U storage) {
    U step=r[0x800a872c];
    if(r[0x800457a0] || r[0x800457a4]>>16!=42 || !step || step>29) return;
    U t=r[0x80106260]&255, list=r[0x80133ab0];
    if(list!=0x8015cda8 && list!=0x80164da8) return;
    static const U base=arcade(r);
    constexpr U half=0x2800, commands=0xc00;
    if(!base || (storage&15) || storage<base+0x3973e8+233*36 ||
       storage>0x82000000-2*half) return;
    U extra=r[base+0x3973e0], venue=r.byte(0x800bd5a0);
    if(venue>=10 || (extra && venue!=7) || extra>246) return;
    U arena=extra ? 9+extra : venue;
    static const auto game=root();
    static Trace trace(game);
    bool captionStep=step%6==5;
    if((!captionStep || !t) && trace.file==INVALID_HANDLE_VALUE) return;
    U limit=list;
    while(limit<list+0x8000 && r[limit]!=0xdf000000) limit+=8;
    if(limit==list+0x8000) return;
    Trace::Pass pass(trace,r,list,limit,storage,t,arena);
    if(!captionStep || !t || t>=144) { pass.result="pass"; return; }
    pass.result="signature";
    U p=list;
    for(;p+40<=limit;p+=8) {
        if(r[p]==0xde000000 && r[p+4]==0xf3780 && r[p+8]==0xfc119623 && r[p+12]==0xff2fffff &&
           r[p+16]==0xfa000000 && r[p+24]==0xde000000 && r[p+28]==0x80125150) break;
    }
    if(p+40>limit) return;
    U start=p+8, text=start+16, record=r[0x801254ac+4*venue];
    if(record<0x80125280 || record>=0x801254ac || (record&1)) return;
    int count=0;
    while(record+18<=0x801254ac && (r.byte(record)||r.byte(record+1))) {
        if(++count>4) return;
        // Before the frame files arrive the engine emits only the vertex
        // call for each piece. At tick one, lay out text only in this case.
        if(t==1 && text+8<=limit && r[text]==0xde000000 && r[text+4]==0x80125150 &&
           (text+16>limit || r[text+8]!=0xfd100000)) text+=8;
        else {
            if(text+184>limit || !Caption::frameLayer(r,text)) return;
            text+=184;
        }
        record+=18;
    }
    auto& caption=pass.caption;
    if(!count || record+18>0x801254ac || !caption.parse(r,text,limit)) return;
    pass.result="fallback";
    static const Show* show=nullptr;
    static Bytes data;
    static int last=-1;
    static U prev=0;
    if(last!=int(arena) || t<=prev) {
        show=nullptr; last=int(arena); prev=t;
        const Show* found=arena<23 ? resolve(game,arena) : folder_show(game,r,base,arena-23);
        if(found) { data=load(game,*found); show=found; }
    }
    prev=t;
    if(!show) return;
    Motion m(show->venue,int(t));
    if(!caption.fit(show->venue,m.tx,m.ty)) return;
    if(trace.observe) { pass.result="observe"; return; }
    if(text!=start+16+184*count) {
        if(text!=start+16+8*count) return;
        caption.apply(r,m.text);
        pass.result="text";
        return;
    }
    // One private half per front list, with no assumptions about frame parity.
    static_assert(half-commands>=6288);
    if(data.size()>half-commands || data.size()%4 || show->layers.size()>3) return;
    U dl=storage+(list==0x80164da8 ? half:0), tex=dl+commands;
    for(size_t i=0;i<data.size();i+=4) r[tex+U(i)]=be32(data,i);
    Writer out{r,dl,tex};
    out.emit(0xe7000000,0);
    int index=0;
    for(auto& l:show->layers) {
        out.layer(l,m.quad(l,index),tex,show->venue,index,m.alpha);
        tex+=show->venue==5 ? 2096 : l.bytes();
        ++index;
    }
    // Re-execute the game's original setup, vertex loads, TLUT, TMEM
    // loads, tile descriptors and syncs without drawing any WWF triangles.
    // OtherMode, environment, scissor and render targets never change.
    out.emit(0xe7000000,0);
    for(U a=start;a<text;a+=8) if(r[a]!=0x07000206) out.emit(r[a],r[a+4]);
    out.emit(0xdf000000,0);
    pass.replay=(text-start)/8-count;
    // No writes to the game list until the entire replacement is ready.
    caption.apply(r,m.text);
    r[start]=0xde000000; r[start+4]=dl;
    r[start+8]=0xde010000; r[start+12]=text;
    pass.result="patched";
}
} // namespace

extern "C" {
__declspec(dllexport) unsigned recomp_api_version=1;
__declspec(dllexport) void plate_frame(uint8_t* ram,recomp_context* ctx) noexcept {
    try { frame({ram},uint32_t(ctx->r6)); }
    catch (...) {} // malformed or missing external files leave the game's list intact
}
}
