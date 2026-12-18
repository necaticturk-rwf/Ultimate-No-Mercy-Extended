// ROM-free test for the actual parser and quarter-pixel transform.
#include "../../../mod/nameplates/caption.h"
#include <array>
#include <cassert>
#include <cstdio>
using U=uint32_t;
struct Memory {
    std::array<U,1024>& w;
    U& operator[](U a) { return w.at(a/4); }
};
static U xy(int x,int y) { return U(x)<<16 | uint16_t(y); }
int main() {
    std::array<U,1024> words{};
    Memory r{words};
    U p=0;
    auto emit=[&](U a,U b=0){r[p]=a;r[p+4]=b;p+=8;};
    emit(0xfa000000,255); emit(0xde000000,0x80125150); emit(0xde000000,0x45830);
    emit(0xfd100000,0x45860); emit(0xe8000000); emit(0xf5000100); emit(0xe6000000);
    emit(0xf0000000,0x0703c000); emit(0xe7000000);
    auto line=[&](int left,int right,int top,int height) {
        emit(0xde000000,0xf3748);
        for(int i=0;i<2;++i) {
            emit(0xe7000000); emit(0xfd68003f); emit(0xf5680800); emit(0xe6000000);
            emit(0xf4000000); emit(0xe7000000); emit(0xf5600800); emit(0xf2000000);
            for(int k=0;k<4;++k)
                emit(0x02180000+2*k,xy(left+(right-left)*(i+k%2)/2,top+(k/2)*height));
            for(int k=0;k<4;++k) emit(0x02140000+2*k,0x01020304);
            emit(0x07000206,0x604);
        }
    };
    // Measured No Mercy bounds, drawn partner first. Then add a synthetic title.
    line(600,1560,788,44); line(636,1524,716,64);
    U two=p;
    emit(0xe7000000);
    plates::Caption pair;
    assert(pair.parse(r,0,p) && pair.count==2 && pair.fit(0,240,202));
    assert(pair.lines[1].y+pair.lines[1].height<pair.lines[0].y);
    p=two;
    line(916,1004,656,44);
    emit(0xe7000000);
    U end=p;
    emit(0xe7000000);emit(0xfcffffff,0xfffdf6fb);emit(0xfa000000,0xffffffff);
    auto saved=words;
    for(int show=0;show<6;show++) {
        plates::Caption c;
        assert(c.parse(r,0,p) && c.count==3 && c.fit(show,240,202));
        c.apply(r,true);
        auto box=plates::boxes[show];
        for(auto& l:c.lines) {
            assert(l.x>=4*(240-box.halfWidth) && l.x+l.width<=4*(240+box.halfWidth));
            assert(l.y>=4*box.centerY-2*box.height && l.y+l.height<=4*box.centerY+2*box.height);
            assert(l.width<=l.right-l.left && l.height<=l.bottom-l.top);
            assert(r[l.first+68]==xy(l.x,l.y) && r[l.end-44]==xy(l.x+l.width,l.y+l.height));
            assert(r[l.first+76]==r[l.first+136+68] && r[l.first+100]==0x01020304);
        }
        assert(c.lines[2].y<c.lines[1].y && c.lines[1].y<c.lines[0].y);
        assert(std::equal(words.begin()+end/4,words.end(),saved.begin()+end/4));
        words=saved;
    }
    for(U n=0;n<end;n+=8) {
        plates::Caption bad;
        // After a complete strip the following E7 may itself be the
        // terminator of a legitimate single-strip line.
        bool complete=(n==224 || n==504 || n==784);
        assert(bad.parse(r,0,n)==complete);
    }
    for(U a:{72u,80+64u,80+128u,two+8+64u,end+8}) {
        r[a]=0;
        plates::Caption bad;
        assert(!bad.parse(r,0,p));
        words=saved;
    }
    std::puts("PASS caption parser, companion, title, six bounds, tile continuity, fade and rejection");
}
