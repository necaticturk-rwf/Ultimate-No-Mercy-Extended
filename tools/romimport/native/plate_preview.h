#pragma once
#include "../../../mod/nameplates/motion.h"

namespace plates {
// Sample a settled frame (before SuperBrawl drops). No synthetic logos,
// menu thumbnails or font substitution. Top 152 rows are out of view.
inline Bytes preview(const Show& show,const Bytes& data) {
    if(sha256_hex(data)!=show.digest) fail("Önizleme verisi bozuk.");
    Bytes pixels(480*88*4,34);
    Motion m(show.venue,show.venue==2 ? 20:64);
    int layer=0;
    size_t offset=0;
    for(auto& l:show.layers) {
        auto q=m.quad(l,layer);
        for(int y=q.y[0];y<q.y[2];++y) for(int x=q.x[0];x<q.x[1];++x) {
            if(x<0 || x>=480 || y<152 || y>=240) continue;
            int u=(x-q.x[0])*l.tw/(q.x[1]-q.x[0]);
            int v=(y-q.y[0])*l.th/(q.y[2]-q.y[0]);
            int index=v*l.tw+(q.mirror ? l.tw-1-u:u);
            auto b=data.at(offset+48+index/2);
            int entry=(index&1)?b&15:b>>4;
            auto rgba=be16(data,offset+16+2*entry);
            auto at=((y-152)*480+x)*4;
            int ramp=128*(y-q.y[0])/(q.y[2]-q.y[0]);
            for(int c=0;c<3;++c) {
                int component=((rgba>>(1+c*5))&31)*255/31;
                if(show.venue==5 && layer==0) pixels[at+c]=(34+ramp)/2;
                else if(rgba&1) pixels[at+c]=show.venue==5 ? component*(128+ramp)/255 : component;
            }
        }
        offset+=show.venue==5 ? 2096:l.bytes();
        ++layer;
    }
    return pixels;
}
} // namespace plates
