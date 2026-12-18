#pragma once
#include "plates.h"
#include <cmath>

namespace plates {
// Translation of Revenge USA ROM 0x41ff4..0x42de0. Coordinates at 480x240.
// Compute bounce from t so that a skip never carries state to the next entrance.
struct Quad { int x[4], y[4]; bool mirror=false; };
struct Motion {
    int v,t,alpha,tx=240,ty=202;
    bool text=true;
    Motion(int venue,int timer):v(venue),t(timer) {
        alpha = t>128 ? std::max(0,(144-t)*16) : (v==0 || v==1 || v==5) ? std::min(255,t*8) : 255;
        if (v==2) {
            text=t>=16;
            int h=0,speed=0;
            for (int i=16;i<=t && i<=128;++i) {
                h+=speed;
                if(h>=240) {h=240; speed=-speed/2;}
                else speed+=2;
            }
            ty=t>128 ? t*32-3856 : h-38;
        } else if (v==3) {
            text=t>=16;
            ty+=std::max(0,32-t)*4;
        } else if (v==4) {
            text=t>=32;
            tx+=std::max(0,48-t)*32;
        }
    }

    Quad quad(const Layer& l, int i) const {
        int x0=l.x*3/2,x1=(l.x+l.width)*3/2,y0=l.y,y1=l.y+l.height;
        int x=240,y=200;
        if(v==2) {
            float a=float(std::max(0,15-t)*8*360*0.000034088433159722225);
            int h=l.height/2;
            float dx=h*std::sin(a);
            y1=int(h*std::cos(a)); y0=-y1;
            if(t>=30) y=t>=36 ? 300 : t*16-280;
            return {{x+int(x0-dx),x+int(x1-dx),x+int(x0+dx),x+int(x1+dx)},
                    {y+y0,y+y0,y+y1,y+y1}};
        }
        if(v==3) x+=(i?1:-1)*std::max(0,16-t)*9;
        if(v==4) {
            x+=std::max(0,32-t)*15;
            int tilt=t<32 ? int(30*std::sin(float(t*32*360*0.000034088433159722225))) : 0;
            float a=float(tilt*0.01745327777777778), c=std::cos(a), s=std::sin(a);
            Quad q{};
            for(int k=0;k<4;++k) {
                int u=k%2 ? l.width/2 : -l.width/2, h=k<2 ? -l.height : 0;
                q.x[k]=x+int(1.5f*(l.x+u*c+h*s));
                q.y[k]=y+int(l.y+h*c-u*s);
            }
            return q;
        }
        return {{x+x0,x+x1,x+x0,x+x1},{y+y0,y+y0,y+y1,y+y1},v==3 && i==0};
    }
};
} // namespace plates
