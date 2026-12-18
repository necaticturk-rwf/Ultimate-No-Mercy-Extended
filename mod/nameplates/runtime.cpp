// N64ModernRuntime native library for the standalone 0.87.0 Windows build.
#define NOMINMAX
#include <windows.h>
#include <recomp.h>
#include "motion.h"
#include "caption.h"
#include "versus.h"
#include <cstdio>
#include <cstring>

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
    void solid(int x0,int y0,int x1,int y1,U color) {
        emit(0xe7000000,0);
        emit(0xfcffffff,0xfffdf6fb);
        emit(0xfa000000,color);
        for(int k=0;k<4;++k)
            emit(0x02180000+2*k,pair((k&1?x1:x0)*4,(k>=2?y1:y0)*4));
        emit(0x07000206,0x604);
    }
    void layer(const Layer& l,const Quad& q,U texture,int v,int index,U alpha,U vertexList=0x80125150) {
        emit(0xde000000,vertexList); // NM's existing front layer vertices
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

bool gameMemory(U address,U bytes) {
    return !(address&3) && address>=0x80000000 && address<=0x80800000-bytes;
}

struct VsStatus {
    U screen=0, mode=0, match=0, index=0;
    int arena=-1, venue=-1, venueCopy=-1, row=-1;
    const char* signature="unchecked";
    const char* profile="-";
    const char* result="screen";
    bool scene=false;
};

class VsDiagnostics {
    HANDLE file=INVALID_HANDLE_VALUE;
    char last[384]{};
    unsigned rows=0;
public:
    VsDiagnostics() {
        const auto dir=root()/L"unm-vs-diagnostics";
        const auto attributes=GetFileAttributesW(dir.c_str());
        if(attributes==INVALID_FILE_ATTRIBUTES || !(attributes&FILE_ATTRIBUTE_DIRECTORY) ||
           (attributes&FILE_ATTRIBUTE_REPARSE_POINT)) return;
        const auto name=L"vs-"+std::to_wstring(GetCurrentProcessId())+L"-"+
                        std::to_wstring(GetTickCount64())+L".log";
        file=CreateFileW((dir/name).c_str(),GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_NEW,
                         FILE_ATTRIBUTE_NORMAL,nullptr);
    }
    ~VsDiagnostics() { if(file!=INVALID_HANDLE_VALUE) CloseHandle(file); }
    void record(const VsStatus& s) {
        if(file==INVALID_HANDLE_VALUE || rows>=512) return;
        char line[384];
        const int n=std::snprintf(line,sizeof line,
            "runtime=0.2.1 revision=transition hook=queue_frame_draw_passes vs=%u screen=%u mode=%d match=0x%08x "
            "arena=%d venue=%d venue_copy=%d row=%d signature=%s profile=%s applied=%u result=%s\r\n",
            unsigned(s.scene),s.screen,int32_t(s.mode),s.match,s.arena,s.venue,s.venueCopy,s.row,
            s.signature,s.profile,unsigned(std::strcmp(s.result,"applied")==0),s.result);
        if(n<=0 || size_t(n)>=sizeof line || std::strcmp(line,last)==0) return;
        std::memcpy(last,line,n+1);
        DWORD written;
        if(WriteFile(file,line,n,&written,nullptr) && written==DWORD(n)) ++rows;
    }
};

U versusList(Ram r,VsStatus& status) {
    constexpr U screen=0x80158360+25*0x138;
    const U page=r[screen], rows=r[screen+0x14];
    status.result="row_page_pointer";
    if(!gameMemory(page,8)) return 0;
    const unsigned count=r.byte(page+4);
    status.result="row_array";
    if(!count || count>32 || !gameMemory(rows,count*0x88)) return 0;
    status.result="row_absent";
    for(U i=0;i<count;++i) {
        const U row=rows+i*0x88;
        if(r.byte(row+0x60)!=0x21) continue;
        status.row=int(i);
        status.result="row_inactive";
        if(!r.byte(row+0x56)) return 0;
        const U object=r[row+0x6c];
        status.result="row_object";
        if(!gameMemory(object,0x128) || (r.byte(object+0x18)&0x80)) return 0;
        return r[object+0x10];
    }
    return 0;
}

struct VsProfile {
    int arena=-1;
    const Show* show=nullptr;
    Bytes bytes;
    const char* result="no_profile";
};
VsProfile vsProfile;

// The singles VS card uses the existing arena tables to place names, match
// title, VS indicator and any belt. Replace only its foreground draw span.
void versus_frame(Ram r,U storage,VsStatus& status) {
    status.result="front_end_mode";
    if(status.mode) return;
    status.result="match_type";
    if((status.match&0xff)!=1) return;
    status.result="frame_index";
    if(status.index>1) return;
    static const U base=arcade(r);
    constexpr U half=0x2800, commands=0xc00, total=4*half;
    status.result="arcade_signature";
    if(!base) return;
    status.result="storage_bounds";
    if((storage&15) || storage<base+0x3973e8+233*36 || storage>0x82000000-total) return;
    const U extra=r[base+0x3973e0];
    const int venue=r.byte(0x800a10f1), venueCopy=r.byte(0x800bd5a0);
    status.venue=venue;
    status.venueCopy=venueCopy;
    status.result="arena_identity";
    // The menu follows NM_VENUE, like arena_current(). The copy used
    // by the entrance scene can still hold the previous arena.
    if(venue>=10 || extra>246 || (extra && venue!=7)) return;
    const int arena=extra ? int(9+extra) : venue;
    status.arena=arena;
    U list=versusList(r,status);
    if(!list) return;
    status.result="list_bounds";
    if((list&7) || list<0x80150000 || !gameMemory(list,0x8000)) return;
    status.result="list_end";
    U end=list;
    while(end<list+0x8000 && r[end]!=0xdf000000) end+=8;
    if(end==list+0x8000) return;

    status.result="signature";
    status.signature="foreground";
    U start=0, resume=0, alpha=0;
    for(U p=list;p+88<=end;p+=8) {
        if(r[p]!=0xde000000 || r[p+4]!=0xf3780 || r[p+8]!=0xde000000 ||
           r[p+12]!=0xf3748 || r[p+16]!=0xfa000000 || r[p+20]>127 ||
           r[p+56]!=0xde000000 || r[p+60]!=0x14a568 ||
           r[p+64]!=0xfa000000 || r[p+68]>255 || r[p+20]!=r[p+68]/2 ||
           r[p+72]!=0xfc5196a3 || r[p+76]!=0x112cfe7f) continue;
        bool quad=true;
        for(U k=0;k<4;k++)
            quad=quad && r[p+24+8*k]==0x02180000+2*k;
        if(!quad) continue;
        status.signature="texture";
        U q=p+80;
        // The metal frame is a 256x32 CI4 picture. While its load is
        // pending the engine emits only the flat rectangle.
        if(q+16<=end && r[q]==0xfd100000) {
            if(q+192>end || r[q+8]!=0xe8000000 || r[q+16]!=0xf5000100 ||
               r[q+24]!=0xe6000000 || r[q+32]!=0xf0000000 || r[q+36]!=0x0703c000 ||
               r[q+40]!=0xe7000000 || r[q+48]!=0xfd500000 || r[q+56]!=0xf5500000 ||
               r[q+64]!=0xe6000000 || r[q+72]!=0xf3000000 || r[q+80]!=0xe7000000 ||
               r[q+88]!=0xf5401000 || r[q+96]!=0xf2000000 || r[q+100]!=0x001fc07c ||
               !Caption::vertices(r,q+104)) continue;
            q+=176;
        }
        status.signature=start?"ambiguous":"resume";
        if(q+16>end || r[q]!=0xde000000 || r[q+4]!=0xf3780 ||
           r[q+8]!=0xde000000 || r[q+12]!=0x45830 || start) return;
        start=p; resume=q; alpha=r[p+68];
    }
    if(!start) return;
    status.signature="matched";
    status.result="profile";
    static const auto game=root();
    static Trace trace(game);
    if(trace.observe) { status.result="observe"; return; }
    // Each match reads the same installed profile as the entrance hook.
    // Small files are read once per contiguous card, including rematches.
    if(arena!=vsProfile.arena) {
        vsProfile.arena=arena;
        vsProfile.show=nullptr;
        vsProfile.result="no_profile";
        try {
            auto found=arena<23 ? resolve(game,arena) : folder_show(game,r,base,arena-23);
            if(found) {
                status.profile=found->id;
                vsProfile.bytes=load(game,*found);
                vsProfile.show=found;
            }
        } catch(...) {
            vsProfile.result="profile_invalid";
        }
    }
    const auto* show=vsProfile.show;
    const auto& data=vsProfile.bytes;
    if(!show) { status.result=vsProfile.result; return; }
    status.profile=show->id;
    status.result="profile_size";
    if(data.size()>half-commands || data.size()%4) return;
    status.result="write";
    const auto style=vsStyles[show->venue];
    const U dl=storage+2*half+status.index*half, tex=dl+commands;
    for(size_t i=0;i<data.size();i+=4) r[tex+U(i)]=be32(data,i);

    Writer out{r,dl,tex};
    out.emit(r[start],r[start+4]);
    out.emit(r[start+8],r[start+12]);
    auto fade=[alpha](U color){return (color&0xffffff00) | ((color&255)*alpha/255);};
    out.solid(26,160,454,182,fade(0x10121de6));
    out.solid(62,184,219,207,fade(0x10121de8));
    out.solid(261,184,418,207,fade(0x10121de8));
    out.solid(221,184,259,207,fade(0x10121da0));
    out.solid(26,160,454,162,fade((style.color<<8)|232));
    out.solid(62,205,219,207,fade((style.color<<8)|232));
    out.solid(261,205,418,207,fade((style.color<<8)|232));

    U picture=tex;
    for(size_t i=0;i<show->layers.size();++i) {
        const auto& layer=show->layers[i];
        auto draw=[&](int x,int y,int w,int h,bool mirror=false,U alpha=255) {
            Quad quad{{x,x+w,x,x+w},{y,y,y+h,y+h},mirror};
            out.layer(layer,quad,picture,0,0,fade(alpha),0xf3748);
        };
        if(int(i)==style.band) {
            draw(62,184,157,21,false,126);
            draw(261,184,157,21,false,126);
        }
        if(show->venue==0 && i==1) draw(26,157,428,4);
        if(int(i)==style.emblem) {
            const int width=show->venue==3 ? 16 : show->venue==2 ? 53:42;
            const int height=show->venue==2 ? 19:31;
            draw(61-width,200-height/2,width,height,show->venue==3);
            draw(419,200-height/2,width,height);
        }
        picture+=show->venue==5 ? 2096:layer.bytes();
    }
    out.emit(0xe7000000,0);
    // Replay stock graphics state, skipping the flat panel and triangles.
    for(U p=start;p<resume;p+=8) {
        if(r[p]==0x07000206 || (r[p]==0xde000000 && r[p+4]==0x14a568)) continue;
        out.emit(r[p],r[p+4]);
    }
    out.emit(0xdf000000,0);
    r[start]=0xde000000; r[start+4]=dl;
    r[start+8]=0xde010000; r[start+12]=resume;
    status.result="applied";
}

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
__declspec(dllexport) void plate_frame_021(uint8_t* ram,recomp_context* ctx) noexcept {
    try {
        Ram memory{ram};
        U storage=uint32_t(ctx->r6);
        static VsDiagnostics diagnostics;
        VsStatus status{memory[0x800457a4]>>16,memory[0x800457a0],memory[0x800a957c],uint32_t(ctx->r4)};
        // The menu continues drawing the VS row for a few frames after
        // it sets screen 42. The entrance has not started at step zero.
        static bool leavingVersus=false;
        if(status.screen==25) leavingVersus=true;
        else if(status.screen!=42 || status.mode || memory[0x800a872c]!=0) leavingVersus=false;
        status.scene=leavingVersus;
        if(status.scene) {
            try { versus_frame(memory,storage,status); }
            catch (...) {} // status identifies the operation that failed
            diagnostics.record(status);
        } else {
            diagnostics.record(status);
            vsProfile.arena=-1;
            frame(memory,storage);
        }
    }
    catch (...) {} // malformed or missing external files leave the game's list intact
}
}
