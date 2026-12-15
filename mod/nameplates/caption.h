#pragma once
#include <algorithm>
#include <cstdint>

namespace plates {
// Quarter-pixels in the port's 480 x 240 overlay. The order of the runs
// is NOT visual order. For instance partner, name, nickname is valid.
struct Run {
    uint32_t first=0, end=0;
    int left=32767,right=-32768,top=32767,bottom=-32768;
    int x=0,y=0,width=0,height=0;
    void include(uint32_t xy) {
        int a=int16_t(xy>>16),b=int16_t(xy);
        left=std::min(left,a); right=std::max(right,a);
        top=std::min(top,b); bottom=std::max(bottom,b);
    }
    static int scale(int n,int dest,int src) { return (n*dest+src/2)/src; }
    uint32_t place(uint32_t xy,bool visible) const {
        int a=x+scale(int16_t(xy>>16)-left,width,right-left);
        int b=y+scale(int16_t(xy)-top,height,bottom-top);
        return uint32_t(a)<<16 | uint16_t(visible ? b : -1024);
    }
};

struct Box { int halfWidth,centerY,height; };
inline constexpr Box boxes[] = {
    {99,200,28}, // Nitro, inset from the raised orange border
    {99,200,28}, // Souled Out, after the square badge
    {100,202,36}, // SuperBrawl, after the bell drops
    {100,199,36}, // Bash, between the mirrored sides
    {99,200,38}, // Havoc, right of the figure
    {99,200,40}  // Starrcade, inside the full-width band
};
struct Caption {
    using U=uint32_t;
    Run lines[3]{};
    int count=0;
    template<class Memory>
    static bool vertices(Memory r,U p) {
        for(U k=0;k<4;k++)
            if(r[p+8*k]!=0x02180000+2*k || r[p+32+8*k]!=0x02140000+2*k) return false;
        return r[p+64]==0x07000206 && r[p+68]==0x604;
    }
    template<class Memory>
    static bool frameLayer(Memory r,U p) {
        return r[p]==0xde000000 && r[p+4]==0x80125150 &&
            r[p+8]==0xfd100000 && r[p+16]==0xe8000000 && r[p+24]==0xf5000100 &&
            r[p+32]==0xe6000000 && r[p+40]==0xf0000000 && r[p+44]==0x0703c000 &&
            r[p+48]==0xe7000000 && r[p+56]==0xfd500000 && r[p+64]==0xf5500000 &&
            r[p+72]==0xe6000000 && r[p+80]==0xf3000000 && r[p+88]==0xe7000000 &&
            (r[p+96]&0xffff01ff)==0xf5400000 && r[p+104]==0xf2000000 && vertices(r,p+112);
    }
    // A DE F3748 per text picture, then one or more 17-command strips.
    // limit points to the first DF. Never scan past an unknown command.
    template<class Memory>
    bool parse(Memory r,U p,U limit) {
        if(p+72>limit || r[p]!=0xfa000000 || r[p+8]!=0xde000000 || r[p+12]!=0x80125150 ||
           r[p+16]!=0xde000000 || r[p+20]!=0x45830 || r[p+24]!=0xfd100000 || r[p+28]!=0x45860 ||
           r[p+32]!=0xe8000000 || r[p+40]!=0xf5000100 || r[p+48]!=0xe6000000 ||
           r[p+56]!=0xf0000000 || r[p+60]!=0x0703c000 || r[p+64]!=0xe7000000) return false;
        p+=72;
        while(p+8<=limit && r[p]==0xde000000 && r[p+4]==0xf3748) {
            if(count==3) return false;
            auto& l=lines[count++];
            p+=8;
            l.first=p;
            while(p+16<=limit && r[p]==0xe7000000 && (r[p+8]>>16)==0xfd68) {
                if(p+136>limit || p-l.first>=136*16 || (r[p+16]&0xffff01ff)!=0xf5680000 ||
                   r[p+24]!=0xe6000000 || (r[p+32]>>24)!=0xf4 || r[p+40]!=0xe7000000 ||
                   (r[p+48]&0xffff01ff)!=0xf5600000 || (r[p+56]>>24)!=0xf2 || !vertices(r,p+64)) return false;
                for(U k=0;k<4;k++) l.include(r[p+68+k*8]);
                p+=136;
            }
            l.end=p;
            if(p==l.first || l.left<0 || l.right>1920 || l.top<0 || l.bottom>960 ||
               l.right<=l.left || l.bottom<=l.top || l.bottom-l.top>64) return false;
        }
        if(!count || p+8>limit || r[p]!=0xe7000000 || r[p+4]) return false;
        p+=8;
        // The native scene may fade over an active caption (short intros).
        // Leave the entire fade, including its first sync, in the caller.
        return p==limit || (p+24<=limit && r[p]==0xe7000000 && !r[p+4] &&
            r[p+8]==0xfcffffff && r[p+12]==0xfffdf6fb && r[p+16]==0xfa000000);
    }
    bool fit(int venue,int tx,int ty) {
        auto box=boxes[venue];
        int order[3]={0,1,2};
        for(int i=1;i<count;++i) for(int j=i;j>0 && lines[order[j]].top<lines[order[j-1]].top;--j)
            std::swap(order[j],order[j-1]);
        int total=0;
        for(int i=0;i<count;++i) {
            auto& l=lines[order[i]];
            if(i && l.top==lines[order[i-1]].top) return false;
            total+=l.bottom-l.top;
        }
        int gap=count==3?3:5;
        int space=std::min(total,box.height*4-gap*(count-1));
        int y=4*(ty+box.centerY-202)-(space+gap*(count-1))/2;
        int used=0;
        for(int i=0;i<count;++i) {
            auto& l=lines[order[i]];
            int w=l.right-l.left,h=l.bottom-l.top;
            int h0=Run::scale(used,space,total);
            used+=h;
            int slot=Run::scale(used,space,total)-h0;
            // Retain aspect within the slot, never enlarge short words.
            l.width=std::min(box.halfWidth*8,Run::scale(w,slot,h));
            l.height=std::min(slot,Run::scale(h,l.width,w));
            if(!l.height || !l.width) return false;
            l.x=4*tx-l.width/2;
            l.y=y+h0+gap*i+(slot-l.height)/2;
        }
        return true;
    }
    template<class Memory>
    void apply(Memory r,bool visible) const {
        for(int i=0;i<count;++i) for(U p=lines[i].first;p<lines[i].end;p+=136)
            for(U a=p+68;a<p+100;a+=8) r[a]=lines[i].place(r[a],visible);
    }
};
}
