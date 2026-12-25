#pragma once
// Original sculptures. Work in integer joint coordinates (+Y is the face, Z is
// height). Preserve the axes of the native hand grip and plant the boot soles.
#include "cube/WickRoster.h"
#include "cube/Sprite.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <vector>

namespace cube::wick::art {
using Ink=unsigned;
struct Pigment { Ink cloth,metal,edge,fire; };
constexpr Pigment pigments[]={
 {0x66403c,0xa16447,0xe9c494,0xffdf84},{},
 {0x70333b,0xbd7537,0xf7cd7a,0xfff6b0},{0x315474,0x708198,0xd7e3de,0xffc25e},
 {0x62345d,0xb25458,0xf0b991,0xe6edef},{0x576627,0xb28a24,0xeee583,0xff7849},
 {0x365064,0x62a499,0xffe2ad,0x9ffff7},{0x283265,0x5279b5,0xc6ecff,0xf4fdff},
 {0x64384a,0x967e74,0xf0ba75,0xffb164},{0x83452e,0x898186,0xf7ac65,0xffdc74},
 {0x314e74,0x87aaa6,0xede6cc,0x83eaff},{0x613e41,0x83605a,0xdfbb97,0xffad60},
 {0x372e54,0x736784,0xffdaa3,0xfffccc},{},
 {0x4d5640,0x865b46,0xd39e6d,0xffca68},{0x43455c,0x766a79,0xc0c5d9,0x83e7ff},
 {0x652c31,0x927950,0xead4a0,0xffbf5c},{0x653452,0xa26545,0xd9a667,0xffeb7a},
 {0x234b68,0x6f8390,0xaacede,0xffbf74},{0x343845,0x64697a,0xc0c9d6,0xe17759},
 {0x852e38,0xb56657,0xe7ab70,0xffe6b4},{0x444330,0x7e4133,0xd9c080,0xffaa68},
 {0x4c652e,0x979436,0xcede64,0xf3d463},{0x475533,0x8b6234,0xd1b982,0xe0fe7a},
 {0x334d49,0x4f7c77,0xb6c99c,0x82efbc},{0x34425a,0x3e6a84,0xaac8b9,0x6fdfef},
 {0x385487,0x6693b6,0xc5e4eb,0xa3f6ff},{0x32435e,0x5f7a91,0xabcdd3,0x6fc4f2},
 {0x503839,0x796358,0xb9b3a4,0xff9753},{0x4e3032,0x797277,0xdcb698,0xff985a},
 {0x42373c,0x695a57,0xd58f62,0xffa83d},{0x6d392c,0x9e5744,0xe3a365,0xffc554},
 {0x303f66,0x647993,0xc0d0da,0xb0ecff},{0x22455f,0x73918a,0xcbd1c1,0x86e9f1},
 {0x634143,0x9e6449,0xd0b98b,0xffae43},{0x49463d,0x9d5548,0xe0c689,0xffd96c},
 {0x2a2140,0x504467,0x927a94,0xffb972},{0x443550,0x78545f,0xf4daac,0xffe6af},
 {0x374043,0x61736e,0xbaa174,0x78ccb6},{0x334450,0x6a7573,0xc7a577,0x99f0b0}
};
constexpr Ink shadow=0x211d29, pearl=0xfff4ce;
using Pixel=plasma::Vector<3,unsigned char>;
using Piece=std::unique_ptr<Sprite>;

struct Clay {
    int w,d,h;
    std::vector<Pixel> cells;
    Clay(int x,int y,int z):w(x),d(y),h(z),cells(w*d*h,Pixel(0,0,0)){}
    void put(int x,int y,int z,Ink c) {
        x+=w/2;y+=d/2;z+=h/2;
        if(x<0 || y<0 || z<0 || x>=w || y>=d || z>=h)return;
        // Short patches of material grain follow the strata. Avoid pure-primary rig markers.
        const int n=((x/2*7+y/3*13+z*5)%11)-5;
        auto channel=[n](Ink a){return static_cast<unsigned char>((std::clamp)(int(a&255)+n,1,255));};
        cells[(z*d+y)*w+x]=c?Pixel(channel(c>>16),channel(c>>8),channel(c)):Pixel(0,0,0);
    }
    void block(int x,int y,int z,int u,int v,int t,Ink c) {
        for(int a=(std::min)(x,u);a<=(std::max)(x,u);++a)
        for(int b=(std::min)(y,v);b<=(std::max)(y,v);++b)
        for(int j=(std::min)(z,t);j<=(std::max)(z,t);++j)put(a,b,j,c);
    }
    // Rounded bevels with flat faces typical of native heads and gloves.
    void bevel(int x,int y,int z,int u,int v,int t,Ink c,int edge=1) {
        for(int a=-u;a<=u;++a)for(int b=-v;b<=v;++b)for(int j=-t;j<=t;++j) {
            const int dx=u-std::abs(a),dy=v-std::abs(b),dz=t-std::abs(j);
            if(dx+dy>=edge && dy+dz>=edge && dx+dz>=edge)put(x+a,y+b,z+j,c);
        }
    }
    void stroke(int x,int y,int z,int a,int b,int j,Ink c,int r=0) {
        const int n=(std::max)({1,std::abs(a-x),std::abs(b-y),std::abs(j-z)});
        for(int i=0;i<=n;++i) {
            int u=x+(a-x)*i/n,v=y+(b-y)*i/n,t=z+(j-z)*i/n;
            block(u-r,v-r,t-r,u+r,v+r,t+r,c);
        }
    }
    void rim(int x,int y,int z,int r,Ink c,int gap=0) {
        for(int a=-r;a<=r;++a)for(int b=-r;b<=r;++b) {
            int m=a*a+b*b;
            if(m<r*r-r || m>r*r+r || (gap && a>0 && b>=gap))continue;
            put(x+a,y,z+b,c);
        }
    }
    Piece bake(IDirect3DDevice9 *device) {
        auto sprite=std::make_unique<Sprite>(device,false);
        sprite->setVoxels(w,d,h,cells.data(),false);
        return sprite;
    }
};

inline void head(Clay &g,int k,Pigment p,int phase) {
    const auto [cloth,metal,edge,fire]=p;
    const Ink eye=phase>1?pearl:fire;
    // A padded skull, hood, mask and two sockets, fitted around the neck at -5.
    g.bevel(0,0,0,6,5,5,cloth,2);
    g.bevel(0,1,0,5,5,4,metal,1);
    g.block(-4,6,-1,4,6,1,shadow);
    g.block(-3,6,-3,3,6,-2,cloth);
    for(int s:{-1,1}) {
        g.block(2*s,7,0,3*s,7,0,eye);
        g.block(5*s,3,-3,5*s,5,2,cloth);
        g.stroke(s,6,1,4*s,6,2,edge);
        g.block(3*s,-4,-3,4*s,-4,3,metal);
        g.put(4*s,-5,0,edge);
    }
    g.block(0,-5,-3,0,-5,3,metal);
    switch(k) {
    case 0: case 14: {
        for(int s:{-1,1}) {
            g.stroke(2*s,6,2,6*s,1,4,metal,1);
            g.stroke(0,7,-4,s*4,7,-1,edge);
            g.stroke(s,5,2,s*3,2,5,edge);
            if(k==0) {
                g.stroke(5*s,0,3,8*s,-2,7,shadow,1);
                g.stroke(8*s,-2,7,10*s,-3,11,edge);
                g.stroke(8*s,-2,7,6*s,-1,10,edge);
                g.stroke(6*s,0,4,8*s,-1,7,metal);
                g.put(10*s,-3,11,fire);
                g.block(8*s,-2,5,9*s,-2,6,edge);
                g.block(9*s,-2,1,9*s,-2,4,0x9d3736);
                g.put(9*s,-2,0,pearl);
            } else g.stroke(-4*s,4,3,4*s,3,7,cloth,1);
        }
        g.block(0,6,-4,0,7,3,edge);
        if(k==0)g.bevel(0,6,3,2,1,2,fire);
        break;
    }
    case 2: case 16: {
        g.bevel(0,0,4,7,6,2,metal);
        g.block(-6,6,3,6,6,3,edge);
        for(int x=-3;x<=3;x+=2)g.block(x,7,-3,x,7,-1,metal);
        g.block(-3,7,-3,3,7,-3,edge);
        if(k==2) {
            for(int s:{-1,1}) {
                g.rim(s*3,3,7,3,edge);
                g.rim(s*3,2,7,3,metal);
                g.block(s*3,4,5,s*3,4,8,fire);
                g.stroke(6*s,0,4,7*s,-1,8,edge);
                g.block(6*s,5,-2,6*s,5,3,edge);
            }
            g.block(0,7,2,0,7,4,fire);
        } else {
            g.block(-3,7,0,3,7,0,edge);
            g.block(-2,7,4,2,7,4,cloth);
            g.put(0,8,4,fire);
        }
        break;
    }
    case 3: case 18: case 35: {
        for(int s:{-1,1}) {
            for(int j=0;j<(k==3?4:2);++j) {
                const int reach=6+j;
                g.stroke(4*s,2,2-j,reach*s,-5-j,6-j,metal,1);
                g.stroke(5*s,2,3-j,reach*s,-5-j,7-j,edge);
                if(k==3)g.stroke(reach*s,-4-j,6-j,(reach+2)*s,-6-j,7-j,j%2?fire:pearl);
            }
        }
        if(k==3) {
            g.stroke(0,6,2,0,9,0,edge,1);
            g.block(0,10,-3,0,10,0,0xcf8636);
            g.stroke(-4,4,4,4,4,4,edge);
        } else if(k==18) {
            g.block(0,0,4,0,0,9,edge);
            g.block(0,-6,7,0,-1,9,cloth);
            g.block(0,-8,8,0,-6,9,fire);
        } else for(int s=-1;s<=1;++s)g.stroke(3,-1,3,5+s*3,-5,9-std::abs(s),edge);
        break;
    }
    case 19: {
        // Crenellated iron kettle. The rim projects over a single hot slit.
        g.bevel(0,0,3,7,6,3,metal,2);
        g.bevel(0,0,5,8,7,1,edge);
        g.block(-5,7,1,5,7,3,metal);
        g.block(-4,8,0,4,8,1,shadow);
        g.block(-3,9,0,3,9,0,fire);
        g.block(-1,8,-4,1,8,-1,metal);
        g.block(-1,9,-3,1,9,-3,edge);
        for(int s:{-1,1}) {
            for(int x:{-5,0,5}) {
                g.block(x-1,4*s,6,x+1,5*s,8,metal);
                g.block(x-1,4*s,8,x+1,5*s,8,edge);
            }
            g.block(6*s,-1,6,7*s,1,8,metal);
            g.block(6*s,-1,8,7*s,1,8,edge);
            g.block(5*s,2,-4,6*s,6,2,metal);
            g.stroke(6*s,7,1,4*s,7,-4,edge);
            g.put(5*s,8,2,fire);
        }
        break;
    }
    case 4: case 20: case 21: {
        g.bevel(0,0,4,k==21?9:7,7,1,cloth);
        g.bevel(-2,-1,5,4,4,2,metal);
        if(k==4) {
            for(int i=-1;i<=1;++i) {
                g.stroke(-2,0,6,-3+i*3,0,9+i,edge);
                g.put(-3+i*3,0,10+i,fire);
            }
            g.block(1,7,-3,4,7,1,cloth);
            for(int i=1;i<=4;++i)g.block(i,8,-3,i,8,-1-i%2,edge);
            g.bevel(5,5,2,2,1,2,0xda6250);
            g.put(5,6,2,pearl);
        } else if(k==20) {
            for(int i=-4;i<=4;++i)for(int j=1;j<=3;++j)g.put(i,7,-j,(i+j)%2?cloth:edge);
            g.stroke(-4,0,6,-7,-4,6,edge,1);
        } else {
            g.stroke(-4,2,5,-8,-2,9,edge,1);
            g.stroke(-4,2,5,-8,-2,10,fire);
        }
        break;
    }
    case 6: case 24: {
        for(int s:{-1,1}) {
            g.stroke(5*s,4,4,0,8,6,metal,1);
            g.stroke(5*s,4,3,0,8,5,edge);
            g.stroke(5*s,4,-2,0,7,-5,metal,1);
            for(int i=0;i<4;++i)g.put(s*5,6,2-i,edge);
        }
        if(k==6) {
            for(int s:{-1,1}) {
                g.stroke(0,9,-4,5*s,7,-1,edge);
                g.stroke(5*s,7,2,2*s,8,0,fire);
                g.put(2*s,8,0,pearl);
                g.stroke(3*s,5,5,7*s,0,7,edge);
            }
            g.block(0,8,1,0,8,7,edge);
            g.rim(0,8,8,2,edge);
            g.put(0,8,8,fire);
            for(int i=0;i<5;++i)g.block(-6-i%2,4,-i,-6-i%2,4,-1-i,edge);
            g.stroke(5,0,3,7,0,-6,metal,1);
            g.rim(7,2,-4,2,edge);g.put(7,2,-4,fire);
        }
        break;
    }
    case 7: case 26: case 27: {
        for(int s:{-1,1}) {
            g.stroke(5*s,5,-1,5*s,4,-5,edge,1);
            g.stroke(5*s,6,1,2*s,6,4,edge);
            if(k==7) {
                g.stroke(4*s,0,3,6*s,-1,9,metal,1);
                g.stroke(4*s,0,3,6*s,0,10,edge);
                g.stroke(6*s,3,0,7*s,2,-6,edge);
            } else if(k==26) {
                g.stroke(0,4,3,5*s,2,7,edge,1);
                g.stroke(0,5,3,5*s,3,7,metal);
            } else {
                g.stroke(5*s,4,1,3*s,5,4,edge,1);
                g.bevel(0,3,4,4,2,2,edge);
            }
        }
        if(k==7) {
            g.stroke(0,2,4,0,1,10,edge,1);
            g.block(0,6,-1,0,6,5,metal);g.put(0,7,2,eye);
        } else if(k==27)g.block(-4,7,0,4,7,1,fire);
        else {g.block(-1,7,3,1,7,3,eye);g.block(0,7,2,0,7,4,eye);}
        break;
    }
    case 8: case 28: case 38: {
        g.bevel(0,0,4,7,6,2,metal);
        g.block(-5,7,3,5,7,3,edge);
        if(k==28) {
            g.block(-1,0,5,1,0,8,shadow);g.bevel(0,0,9,3,2,1,edge);
            g.block(-2,0,10,2,0,10,shadow);g.block(0,7,-2,0,7,3,metal);
        } else {
            for(int x=-4;x<=4;x+=2)g.block(x,8,-4,x,8,3,metal);
            g.block(-5,8,-4,5,8,-4,edge);
            if(k==8) {
                g.rim(0,0,7,3,edge);
                for(int s:{-1,1}) {
                    // Sockets between the bars, with a warm inner edge.
                    g.block(3*s,7,-1,3*s,7,1,fire);
                    g.put(3*s,7,0,pearl);
                    g.block(5*s,8,-3,5*s,8,2,edge);
                    for(int z:{-4,3})g.put(4*s,9,z,fire);
                    g.block(6*s,-4,-3,6*s,4,-3,metal);
                    for(int y=-4;y<=4;y+=3)g.block(s*6,y,-3,s*6,y,4,edge);
                    g.stroke(5*s,7,-4,6*s,4,-3,metal);
                }
            } else g.block(-5,8,-2,5,8,-2,edge);
        }
        break;
    }
    case 9: case 30: case 31: {
        g.bevel(0,6,0,5,1,5,metal);
        g.block(-4,8,0,4,8,2,shadow);
        g.block(-3,8,1,3,8,1,fire);
        if(k==9) {
            g.stroke(0,8,-3,0,8,-1,edge);
            g.block(-2,9,1,2,9,1,pearl);
            for(int x:{-3,-2,2,3})g.put(x,8,-2,shadow);
            for(int s:{-1,1}) {
                g.bevel(6*s,2,1,2,2,2,edge);
                g.stroke(4*s,8,2,4*s,8,-3,edge);
                g.stroke(3*s,8,5,2*s,8,3,cloth);
            }
        } else if(k==30) {
            g.block(-3,8,-4,3,8,-2,fire);
            for(int i=-2;i<=2;i+=2)g.block(i,8,-4,i,8,-2,shadow);
            g.block(-2,-2,4,2,1,7,cloth);g.block(-1,-1,7,1,0,7,fire);
        } else for(int s:{-1,1})g.stroke(0,8,-1,5*s,8,-3,edge,1);
        break;
    }
    case 10: case 33: case 32: {
        for(int j=0;j<=6;++j) {
            const int width=(k==32?3:6)-j*(k==32?1:2)/2;
            g.block(-width,-2,4+j,width,3,4+j,cloth);
            g.put(-width,4,4+j,edge);g.put(width,4,4+j,edge);
            g.put(0,4,4+j,metal);
        }
        for(int s:{-1,1}) {
            g.block(4*s,6,-4,4*s,6,3,edge);
            if(k==10) {
                g.block(6*s,5,-6,6*s,5,4,metal);
                for(int j=0;j<4;++j)g.put(6*s,6,2-2*j,fire);
                g.put(6*s,6,-6,pearl);
            }
        }
        if(k==32)g.block(0,7,-3,0,7,5,edge);
        if(k==33)g.block(-3,7,-4,3,7,-1,edge);
        g.bevel(0,4,5,2,1,2,fire);
        break;
    }
    case 12: case 36: case 37: {
        if(k==12) {
            for(int i=-10;i<=10;++i)for(int j=-8;j<=11;++j) {
                int d=i*i+(j-2)*(j-2);
                if(d>95 || d<68 || (i>=4 && j>=6) || (i<-7 && j==-1))continue;
                g.put(i,-6+i/4,j,d>84?edge:metal);
            }
            g.block(0,7,-5,0,7,5,fire);
            g.stroke(-5,4,0,-8,3,-7,cloth,1);
            g.stroke(5,4,0,6,3,-5,cloth,1);
            if(phase>1) {
                for(int s:{-1,1}) {
                    g.stroke(s*6,6,1,s*8,5,4,fire);
                    g.stroke(s*8,4,4,s*9,3,6,edge);
                    g.stroke(s*9,1,-1,s*10,0,-3,phase==3?pearl:edge);
                    if(phase==3) {
                        g.stroke(s*3,8,1,s*6,7,4,pearl,1);
                        g.stroke(s*6,6,5,s*10,2,10,fire);
                        g.stroke(s*6,6,5,s*9,2,11,pearl);
                        g.stroke(s*5,7,-1,s*6,5,-7,edge);
                    }
                }
            }
        }
        if(k==36)for(int i=-5;i<=5;++i)g.block(i,7,2,i,7,2+std::abs(i)/2,edge);
        if(k==37) {
            g.block(-4,7,-3,0,7,3,edge);
            g.block(-3,8,0,-2,8,0,shadow);
            g.block(1,7,-3,4,7,-1,shadow);
        }
        break;
    }
    case 15: case 25: {
        for(int x=-5;x<=5;++x) {
            if(k==15)for(int j=-4;j<=2;++j) { if((x+j)%3==0)g.put(x,7,j,cloth); }
            else if(x<=-1 || x>3)g.block(x,7,4,x,7,-2-(x*x%5),x%2?cloth:metal);
        }
        if(k==15) {g.block(-1,0,4,1,1,7,edge);g.put(0,0,8,fire);}
        else for(int s:{-1,1})g.put(s*5,7,-6,eye);
        break;
    }
    case 17: case 23: case 29: case 39: {
        if(k==23) {
            g.stroke(0,6,1,0,9,-3,edge,1);g.put(0,10,-5,shadow);
            for(int s:{-1,1})g.rim(3*s,7,0,2,edge);
            g.bevel(0,0,4,8,7,1,metal);
        } else if(k==17) {
            g.rim(-3,7,0,2,edge);g.block(-5,7,-4,-5,7,0,edge);
            g.block(-5,6,3,5,6,4,cloth);
        } else if(k==29) {
            g.block(-4,7,-4,0,7,4,edge);
            g.block(-3,8,0,-1,8,0,shadow);
            for(int j=0;j<3;++j)g.stroke(3+j,6,-2,4+j,6,-5,metal);
        } else {
            for(int s:{-1,1})g.stroke(3*s,0,4,6*s,-3,8,metal,1);
            g.rim(0,7,1,3,edge);g.bevel(0,7,1,2,1,2,fire);
        }
        break;
    }
    }
    if(phase>1) {
        for(int s:{-1,1}) {
            g.stroke(4*s,7,-1,5*s,6,-3,fire);
            g.stroke(2*s,4,4,3*s,3,6,fire);
        }
        if(phase>2) {
            g.rim(0,-5,2,7,pearl,3);
            g.block(-1,7,-4,1,7,4,pearl);
            g.put(0,8,1,metal);
        }
    }
}

inline void vestment(Clay &g,int k,Role role,Pigment p,int phase) {
    const auto [cloth,metal,edge,fire]=p;
    const bool mantle=role==Role::Mage || role==Role::Shade || k==6 || k==4;
    const bool plate=role==Role::Guard || role==Role::Maul;
    g.bevel(0,0,0,4,3,4,cloth);
    g.bevel(0,0,2,5,4,2,metal);
    g.block(-4,3,-2,4,3,-2,shadow);
    g.block(-4,-3,-2,4,-3,-2,shadow);
    g.block(-1,4,-2,1,4,-2,edge);
    g.put(0,5,-2,fire);
    for(int s:{-1,1}) {
        g.stroke(4*s,4,3,0,4,0,edge);
        g.stroke(4*s,-4,3,0,-4,0,cloth);
        if(mantle) {
            g.block(2*s,-4,-5,4*s,-4,2,cloth);
            g.block(3*s,-4,-5,4*s,-4,-5,edge);
            g.block(4*s,2,-4,4*s,2,2,metal);
            g.stroke(3*s,4,1,3*s,4,-4,edge);
        } else if(plate) {
            g.bevel(5*s,0,2,1,3,2,metal);
            g.block(5*s,2,1,6*s,2,1,edge);
            g.block(s,4,1,3*s,4,1,metal);
            g.put(4*s,4,1,edge);
        } else {
            g.block(4*s,-1,-3,4*s,2,-1,metal);
            g.put(4*s,2,-2,edge);
        }
    }
    if(role==Role::Archer)g.stroke(-3,4,3,2,4,-3,edge);
    if(k==0 || k==14) {
        for(int i=-4;i<5;i+=2)g.stroke(i,-4,3,i+1,-4,-3-i%3,metal);
        g.stroke(0,5,0,-2,5,3,fire);
        g.stroke(0,5,0,2,5,2,fire);
    } else if(k==2) {
        for(int j=-3;j<=3;j+=3) {
            g.rim(j,5,j/2,1,edge);g.put(j,5,j/2,fire);
        }
    } else if(k==3 || k==35 || k==18) {
        for(int s:{-1,1})for(int i=0;i<3;++i)g.stroke(s*(4-i),-3,4,s*(5-i),-5,-2-i,edge);
    } else if(k==19) {
        // A broken wicket hangs from a heavy pair of chains.
        for(int s:{-1,1})for(int i=0;i<3;++i)g.rim(s*(4-i),5,3-i*2,1,edge);
        g.block(-2,5,-2,2,5,-1,metal);
        for(int x:{-2,0,2})g.block(x,5,-2,x,5,x==2?-3:-5,edge);
        g.put(0,6,-1,fire);
    } else if(k==4 || k==20) {
        for(int j=-3;j<=3;++j)g.put(j%2,5,j,edge);
        g.stroke(-3,4,0,3,4,-3,fire);
    } else if(k==23) {
        // Split reed basket, with three cut stems above the shoulder.
        g.bevel(-3,-5,0,3,2,4,metal);
        for(int z:{-2,2})g.block(-5,-7,z,-1,-7,z,edge);
        for(int i=0;i<3;++i) {
            g.stroke(-3-i,-5,2,-3-2*i,-6,6-i,cloth);
            g.put(-3-2*i,-6,7-i,fire);
        }
        g.stroke(-4,4,3,3,4,-2,edge);
        g.bevel(3,4,-2,1,1,2,metal);g.put(3,5,-2,fire);
    } else if(k==6 || k==24) {
        g.block(0,4,-4,0,4,3,edge);
        for(int j=0;j<3;++j)for(int s:{-1,1})g.stroke(4*s,4,3-2*j,0,4,1-2*j,metal);
    } else if(k==7 || k==26) {
        g.rim(0,5,1,2,edge);g.put(0,5,1,fire);
        for(int i=-3;i<=3;++i)g.stroke(i,-4,0,i,-4,-3-std::abs(i%3),i%2?edge:metal);
    } else if(k==8) {
        for(int i=-3;i<=3;i+=3) {
            g.rim(i,5,2,1,edge);g.block(i,5,-2,i,5,1,edge);g.put(i+1,5,-2,fire);
        }
    } else if(k==9 || k==31) {
        g.block(-3,4,-4,3,4,1,cloth);
        for(int j=0;j<3;++j)g.block(-3,4,-2*j,3,4,-2*j,metal);
        for(int s:{-1,1})for(int j=0;j<3;++j)g.put(2*s,5,-2*j,edge);
    } else if(k==10 || k==33) {
        for(int side:{-1,1})g.stroke(side*2,4,3,side,5,-4,edge);
        g.block(0,5,0,0,5,2,fire);
    } else if(k==12 || k==37) {
        g.block(-4,4,-3,-1,4,2,edge);
        g.block(0,5,-4,0,5,3,fire);
        for(int x=-4;x<=4;++x)g.block(x,-4,2,x,-4,-3-(x*x%3),x<0?metal:cloth);
    }
    if(phase>1) {
        g.stroke(-3,5,3,0,5,-1,fire);g.stroke(0,5,-1,3,5,3,fire);
    }
}

inline void animal(Clay &face,Clay &jaw,Clay &body,int k,Pigment p,int phase) {
    const auto [hide,scale,bone,eye]=p;
    const bool dragon=k==11 || k==34;
    body.bevel(0,0,0,6,dragon?10:7,5,hide,2);
    body.bevel(0,2,-2,5,dragon?7:5,3,bone,2);
    face.bevel(0,dragon?-3:0,0,dragon?6:8,dragon?7:6,4,scale,2);
    if(dragon) {
        // Both drake pieces center on the same neck joint.
        face.bevel(0,4,0,4,7,2,scale);
        face.block(-3,2,-2,3,10,-2,hide);
        jaw.bevel(0,5,-4,4,6,1,bone);
        jaw.block(-2,2,-3,2,9,-3,0xae5341);
        for(int j=-9;j<=6;j+=3) {
            body.bevel(0,j,4,2,2,2,scale);
            body.stroke(0,j,5,0,j-2,7,bone);
            for(int s:{-1,1})body.stroke(3*s,j,4,5*s,j-1,2,scale);
        }
    } else {
        jaw.bevel(0,5,-3,7,3,1,bone);
        jaw.block(-5,4,-2,5,7,-2,0xa84c36);
        face.block(-6,5,-1,6,7,0,hide);
        body.bevel(0,-1,1,7,6,4,scale,2);
        for(int x=-3;x<=3;x+=3)for(int y=-4;y<=0;y+=2)body.bevel(x,y,4,1,1,1,bone);
    }
    for(int s:{-1,1}) {
        if(dragon) {
            for(int i=0;i<3;++i)face.stroke(4*s,-3-i*2,2-i,8*s,-5-i*2,5-i*2,bone);
            face.stroke(4*s,-5,3,7*s,-9,k==11?8:6,bone,1);
            if(k==11)face.stroke(6*s,-8,7,5*s,-10,10,bone);
            face.bevel(5*s,1,2,2,3,2,hide);
            face.block(4*s,4,1,6*s,4,3,shadow);
            face.block(5*s,5,1,6*s,5,3,eye);
            face.put(5*s,6,2,shadow);
            face.put(6*s,6,3,pearl);
            face.stroke(7*s,4,4,4*s,6,3,bone);
            face.stroke(3*s,6,2,2*s,9,1,hide);
            face.block(2*s,11,0,3*s,11,1,shadow);
            face.stroke(6*s,3,-2,8*s,-1,-4,bone);
            face.stroke(6*s,3,-1,9*s,0,-2,scale);
            if(k==11) {
                face.stroke(4*s,-4,4,5*s,-7,8,eye);
                face.stroke(7*s,-6,3,10*s,-8,4,bone);
                jaw.stroke(4*s,3,-4,5*s,0,-6,bone);
            }
            for(int i=0;i<4;++i)face.put(3*s,4+2*i,-3,bone);
        } else {
            face.bevel(5*s,1,4,3,3,3,hide);
            face.bevel(5*s,3,4,2,2,2,eye);
            face.block(4*s,5,3,5*s,5,5,shadow);
            face.put(4*s,6,5,pearl);
            face.stroke(3*s,5,6,7*s,4,5,bone);
            face.bevel(7*s,3,0,2,3,2,bone);
            face.block(2*s,6,1,2*s,6,2,shadow);
            if(k==5) {
                face.stroke(4*s,-1,5,7*s,-3,9,hide);
                face.bevel(7*s,-3,9,2,2,1,eye);
                body.stroke(2*s,-4,3,5*s,-6,7,hide);
                face.stroke(2*s,7,0,6*s,7,1,bone);
                face.bevel(8*s,4,s,2,2,1,s>0?eye:scale);
                face.put(7*s,6,0,hide);face.put(6*s,6,-1,hide);
                jaw.stroke(5*s,7,-3,3*s,8,-4,hide);
                jaw.put(2*s,8,-4,scale);
                jaw.put(4*s,7,-2,pearl);
                if(phase>1) {
                    face.stroke(7*s,0,3,10*s,-2,6,eye,1);
                    face.stroke(5*s,-2,5,7*s,-5,10,bone);
                    jaw.bevel(4*s,5,-4,2,2,2,eye);
                }
            }
        }
        if(phase>1) {
            body.stroke(4*s,1,3,6*s,1,7,eye);
            face.stroke(2*s,3,2,4*s,1,4,pearl);
        }
    }
}

inline void dragonFlight(Clay &wing,Clay &tail,int k,Pigment p,int phase) {
    const auto [hide,scale,bone,fire]=p;
    // Wing root is y=0 in its own sprite. The secondary feathers taper
    // independently off a crooked leading spar.
    const int length=k==11?23:15;
    for(int j=0;j<=length;++j) {
        const int x=j<8?j/2:4-(j-8)/2;
        const int spread=j<8?j+2:(length-j)*2/3+1;
        wing.block(x-spread,-12+j,0,x,-12+j,0,hide);
        wing.block(x-1,-12+j,0,x,-12+j,1,scale);
        wing.put(x,-12+j,1,bone);
        if(spread>4)wing.put(x-spread+2,-12+j,0,phase>1?fire:scale);
        if(j>=8 && j%4==0)wing.stroke(x,-12+j,1,x+2,-11+j,1,bone);
        if(j%3==0)wing.stroke(x,-12+j,0,x-spread-2,-12+j+2,0,phase>1?fire:bone);
    }
    for(int j=0;j<18;++j) {
        const int width=j>12?1:j>6?2:3;
        const int z=j<10?0:(j-10)/3;
        tail.block(-width,9-j,z-width,width,9-j,z+width,scale);
        tail.block(-width+1,9-j,z-width,width-1,9-j,z-width,bone);
        if(j%3==0)tail.stroke(0,9-j,z+width,0,8-j,z+width+2,bone);
    }
    for(int s:{-1,1})tail.stroke(s,-5,1,s*3,-9,3,bone);
}

inline void gloveAndBoot(Clay &hand,Clay &foot,Role role,Pigment p,int k) {
    const auto [cloth,metal,edge,fire]=p;
    hand.bevel(0,0,0,2,2,2,role==Role::Mage?edge:metal);
    hand.block(-2,-1,0,-2,1,1,cloth);
    hand.block(-1,-2,-1,1,-2,1,cloth);
    hand.block(-1,-2,1,1,-2,1,edge);
    if(k==7) {
        hand.block(-1,-2,-1,1,-2,1,cloth);
        hand.block(-2,0,0,-2,1,1,metal);
        hand.block(-1,2,-1,1,2,1,cloth);
        hand.put(0,2,0,fire);
    }
    foot.bevel(0,0,0,2,3,2,cloth);
    foot.block(-1,2,-1,1,3,0,metal);
    foot.block(-1,-1,-2,1,1,-2,shadow);
    if(role==Role::Beast) {
        for(int s=-1;s<=1;++s) {
            hand.block(2*s,1,-1,2*s,3,-2,edge);
            foot.block(2*s,2,-1,2*s,3,-2,edge);
        }
    } else {
        for(int x=-1;x<=1;++x)hand.put(x,2,1,(x+k)%2?edge:cloth);
        foot.block(-1,1,1,1,1,1,edge);
        if(k<14) { hand.put(0,-2,0,fire);foot.put(0,2,1,fire); }
    }
}

// Coin stamp with clipped rim, and a furnace door with a hot slit.
// The relief faces the opponent. The raised grip meets the glove at y=0.
inline void guardPlate(Clay &g,int k,Pigment p,int phase) {
    const auto [leather,iron,edge,fire]=p;
    const Ink rim=phase>1?fire:edge;
    for(int x=-6;x<=6;++x)for(int z=-7;z<=7;++z) {
        const int r=x*x+z*z;
        if(k==2) {
            if(r>40)continue;
            g.block(x,-1,z,x,0,z,r>=29?rim:iron);
            if(r>=20 && r<29)g.put(x,1,z,leather);
        } else {
            if(std::abs(x)>5 || std::abs(x)+std::abs(z)>10)continue;
            const bool seam=std::abs(x)==5 || std::abs(z)==7 || std::abs(x)+std::abs(z)==10;
            g.block(x,-1,z,x,0,z,seam?rim:iron);
            if(z==-4 || z==5)g.put(x,1,z,shadow);
        }
    }
    if(k==2) {
        g.rim(0,1,0,3,edge);
        g.block(0,2,-4,0,2,4,rim);
        g.block(-2,2,0,2,2,0,rim);
        g.bevel(0,2,0,1,1,1,fire);
        for(int s:{-1,1})for(int t:{-1,1})g.put(4*s,1,4*t,pearl);
        g.block(4,-1,4,6,1,6,0);
    } else {
        for(int x:{-2,0,2}) {
            g.block(x,1,-2,x,1,3,shadow);
            g.block(x,1,-2,x,1,phase>1?2:0,fire);
        }
        for(int s:{-1,1})for(int t:{-1,1})g.put(4*s,1,4*t,rim);
        g.stroke(-2,1,-6,0,1,-4,edge);g.stroke(2,1,-6,0,1,-4,edge);
    }
    g.block(-1,-2,-2,1,-2,2,leather);
}

// Staff grips are ten voxels from the foot, as on the native equipment.
inline void staff(Clay &g,int k,Pigment p,int phase) {
    const auto [cloth,metal,edge,fire]=p;
    g.block(0,0,-15,0,0,5,cloth);
    for(int z:{-14,-9,-2,3})g.block(-1,0,z,1,0,z,edge);
    if(k==7) {
        for(int s:{-1,1}) {
            g.stroke(0,0,2,4*s,0,7,metal,1);
            g.stroke(4*s,0,7,5*s,0,12,metal);
            g.stroke(0,1,3,3*s,1,7,edge);
            g.stroke(3*s,1,7,4*s,1,10,edge);
            g.stroke(4*s,0,7,5*s,0,4,cloth);
        }
        g.bevel(0,0,8,1,1,4,phase>1?fire:metal);
        g.block(0,1,5,0,1,13,edge);
        g.put(0,1,14,pearl);
    } else {
        for(int s:{-1,1}) {
            g.stroke(0,0,3,5*s,0,8,edge);
            g.stroke(5*s,0,8,0,0,14,edge);
            g.stroke(5*s,0,7,5*s,0,4,metal);
            g.put(5*s,0,3,fire);
        }
        g.bevel(0,0,8,2,1,2,metal);
        g.stroke(0,0,8,0,0,11,fire,1);
        g.put(0,1,8,pearl);g.put(0,1,7,fire);
        if(phase>1)g.rim(0,0,8,6,fire);
    }
}

// Held tools use the same four-voxel butt as Nova's two-handed weapons.
// Their ordinary equipment counterpart survives the kill as the native drop.
inline void tool(Clay &g,int k,Pigment p) {
    const auto [cloth,metal,edge,fire]=p;
    g.block(0,0,-15,0,0,6,cloth);
    g.block(-1,0,-15,1,0,-14,edge);
    for(int j=0;j<3;++j)g.block(-1,0,-6+4*j,1,0,-6+4*j,metal);
    if(k==2) {
        for(int z=-5;z<=12;++z) {
            const int x=z<=4?0:(z-3)*(z-3)/20;
            g.block(x-1,0,z,x+1,0,z,metal);
            g.put(x+1,0,z,pearl);g.put(x,1,z,edge);
        }
        g.stroke(3,0,12,5,0,14,pearl);
        g.block(-4,0,-6,4,0,-6,edge);
        g.rim(-2,0,-9,3,edge);
        g.put(0,1,-6,fire);
    } else if(k==9) {
        g.bevel(0,0,4,2,2,3,metal);
        for(int z=-2;z<10;++z) {
            int x=std::abs(z-4);
            g.block(x>3?3:0,0,z,5-x/4,0,z,metal);
            g.put(6-x/4,0,z,pearl);
            if(z%3==0)g.put(4,1,z,fire);
        }
        g.block(-4,-1,2,-2,1,6,edge);
        g.block(0,0,7,0,0,11,edge);
        g.put(0,2,4,fire);
    } else if(k==0 || k==8 || k==31 || k==19 || k==28) {
        g.bevel(0,0,7,5,3,3,metal);
        g.block(-4,3,7,4,3,7,edge);
        for(int s:{-1,1})g.block(4*s,-2,4,4*s,2,10,edge);
        if(k==0) {
            for(int i=0;i<5;++i)g.block(-4+i,0,10+i,4-i,0,10+i,edge);
            g.block(0,1,10,0,1,12,metal);
        }
        if(k==19) {
            for(int s:{-1,1})for(int y:{-1,1})for(int z:{5,9})
                g.block(5*s,y,z,6*s,y,z,edge);
            g.rim(0,3,7,2,shadow);g.put(0,3,7,fire);
        }
        if(k==8) {
            g.rim(0,0,10,4,edge);g.block(0,3,6,0,3,8,fire);
            for(int i:{-2,2})g.block(i,3,4,i,3,10,shadow);
            g.block(-5,0,1,-3,0,5,edge);g.put(-4,0,2,0);
        }
    } else if(k==6) {
        g.bevel(0,0,7,3,1,7,metal);
        g.block(0,1,0,0,1,13,edge);
        for(int s:{-1,1})g.stroke(0,1,6,2*s,1,10,edge);
    } else if(k==4) {
        g.rim(-2,0,-12,3,edge);
        g.rim(1,0,-12,2,metal);
        g.stroke(-3,0,-10,0,0,-6,edge);
        for(int z=-6;z<=10;++z) {
            int w=(10-z)/7;
            g.block(-1,0,z,w,0,z,0x88a8bc);
            g.put(w+1,0,z,pearl);
            if(z<0)g.put(0,1,z,metal);
        }
        g.bevel(0,1,-5,1,1,1,fire);
        g.stroke(0,0,10,1,0,12,pearl);
    } else if(k==12) {
        g.block(-2,0,-8,2,0,-8,edge);
        for(int j=-7;j<=7;++j) {
            const int x=(j+7)/6;
            g.block(x-1,0,j,x,0,j,j%2?metal:edge);
            g.put(x+1,0,j,edge);
        }
        g.stroke(2,0,7,4,0,9,fire);
    } else {
        for(int j=0;j<11;++j) {
            const int w=(10-j)/4;
            g.block(-w,0,4+j,w,0,4+j,edge);
            g.put(0,1,4+j,metal);
        }
        g.block(-2,0,2,2,0,3,edge);
        g.put(0,1,2,fire);
        if(k==3 || k==18)g.stroke(-1,0,2,-4,0,-3,cloth,1);
    }
}

struct Body {
    Piece skull,lower,chest,hands,feet,wings,tail,right,left,halo;
};
using Cache=std::map<IDirect3DDevice9 *,std::map<int,Body>>;
inline Cache &shelf() {static Cache cache;return cache;}
inline void release(IDirect3DDevice9 *device) {shelf().erase(device);}
inline const Body *dress(int t,unsigned stage,Sprite *source) {
    if(!marked(t) || !source)return nullptr;
    int k=kind(t);
    if(k<0)return nullptr;
    const int phase=stage>2?3:stage==2?2:1;
    auto *device=source->m_device;
    auto &model=shelf()[device][k*4+phase];
    if(model.skull)return &model;
    Pigment colors=pigments[k];
    if(k==12 && phase==3)colors={0x714868,0xe36757,0xffca7d,0xfffccc};
    const Role style=role(t);
    Clay face(23,23,23),body(15,21,15),hand(5,7,5),foot(5,7,5);
    if(style==Role::Beast) {
        Clay jaw(23,23,23);
        animal(face,jaw,body,k,colors,phase);
        model.lower=jaw.bake(device);
        if(k==11 || k==34) {
            Clay wing(27,25,3),tail(9,19,13);
            dragonFlight(wing,tail,k,colors,phase);
            model.wings=wing.bake(device);
            model.tail=tail.bake(device);
        }
    } else {
        head(face,k,colors,phase);
        vestment(body,k,style,colors,phase);
    }
    if(k==12 && phase>1) {
        // Shattered outer circumference, on its own pivot behind the mask.
        Clay orbit(27,3,27);
        for(int s:{-1,1}) {
            orbit.stroke(s*11,0,-3,s*11,0,2,colors.edge);
            orbit.stroke(s*11,0,2,s*9,0,6,colors.fire);
            orbit.stroke(s*9,0,6,s*6,0,9,colors.edge);
            orbit.bevel(s*11,0,-5,1,1,1,colors.fire);
            orbit.stroke(s*7,0,-8,s*4,0,-10,colors.edge);
            if(phase==3) {
                orbit.stroke(s*12,0,2,s*10,0,6,pearl);
                orbit.stroke(s*4,0,10,s,0,11,pearl);
                orbit.stroke(s*3,0,-11,0,0,-11,colors.fire);
            }
        }
        model.halo=orbit.bake(device);
    }
    gloveAndBoot(hand,foot,style,colors,k);
    if(k==7 || k==10) {
        Clay wand(13,7,31);
        staff(wand,k,colors,phase);
        model.right=wand.bake(device);
    } else if(style==Role::Pike || style==Role::Maul || k==4 || k==12 || k==2 || k==9) {
        Clay weapon(13,7,31);
        tool(weapon,k,colors);
        model.right=weapon.bake(device);
        if(k==4 || k==12)model.left=weapon.bake(device);
        if(k==2 || k==9) {
            Clay plate(13,7,15);
            guardPlate(plate,k,colors,phase);model.left=plate.bake(device);
        }
    }
    model.chest=body.bake(device);
    model.hands=hand.bake(device);
    model.feet=foot.bake(device);
    model.skull=face.bake(device);
    return &model;
}
}
