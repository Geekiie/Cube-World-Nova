#pragma once
// Joint-local voxel sculptures. +Y faces forward and +Z is height.
// Build only the pieces a visible actor needs, once per device and stage.
#include "cube/VigilRosterSpec.h"
#include "cube/Sprite.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <vector>

namespace cube::vigil::art {
using namespace atelier;
using Ink=unsigned;
struct Pigment { Ink cloth,metal,edge,fire; };
constexpr Pigment pigments[]={
    {0x363543,0x77798c,0xc7c3b9,0xff9658}, // Iron
    {0x2c405d,0x7296b6,0xc3e4f5,0x97efff}, // Frost
    {0x48352f,0x837048,0xc1bf72,0xf4dc91}, // Wood
    {0x33365d,0x7975ae,0xc9bfe8,0xe088ff}, // Crystal
    {0x722b39,0x766572,0xd3a577,0xff564f}, // Blood
    {0x38333f,0x716f80,0xb6b7c5,0xf4aa6a}, // Ash
    {0x594e4c,0xbda993,0xf0dbb8,0xff7249}, // Bone
    {0x532d33,0x924539,0xff9950,0xffdb6c}, // Flame
    {0x312640,0x66587e,0xa394ca,0xca82ff}, // Deep
    {0x2c2531,0x594953,0xbe8c69,0xff592d}, // Coal
    {0x4f577a,0x93a9c0,0xe6ecea,0x89e8ff}, // Moon
    {0x363e52,0x939cab,0xe4e7da,0xfab873}, // Steel
    {0x49434b,0x918776,0xd2c5a6,0xffad54}, // Stone
    {0x654835,0xc28e4d,0xffdf93,0xfffaab}, // Sun
    {0x532f2c,0x956748,0xdaaa79,0xff874e}, // Leather
    {0x27223c,0x564d7a,0xa599cf,0xe276ff}, // Abyss
    {0x563c3a,0x916452,0xd49b6f,0xff784c}, // Rust
    {0x36524e,0x759060,0xdcd994,0xedfb70}  // Fang
};
static_assert(sizeof(pigments)/sizeof(*pigments)==unsigned(Dye::Fang)+1);
constexpr Ink blood=0xa12736,ember=0xff622d,gold=0xe8ba69,bone=0xe6d2ad,
              ice=0x9ae9ff,coal=0x322537,steel=0x9da8bc,violet=0xc28cf9;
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


// Four-sided tapered spines, feathers, hair tips and chips on broken blades.
inline void barb(Clay &g,int x,int y,int z,int u,int v,int t,Ink base,Ink tip) {
    g.stroke(x,y,z,(2*x+u)/3,(2*y+v)/3,(2*z+t)/3,base,1);
    g.stroke((2*x+u)/3,(2*y+v)/3,(2*z+t)/3,u,v,t,tip);
}
inline void fracture(Clay &g,int s,int y,int z,Ink hot) {
    g.stroke(0,y,z,3*s,y,z-2,ember);
    g.stroke(3*s,y,z-2,s,y,z-2,hot);
    g.stroke(s,y,z-2,4*s,y,z-5,ember);
    g.put(s,y,z-3,pearl);
}
#include "cube/VigilRosterCloth.inl"
#include "cube/VigilRosterBeasts.inl"
#include "cube/VigilRosterArms.inl"

inline void gloves(Clay &g,Clay &boot,int k,Pigment p,int phase) {
    const auto [cloth,metal,edge,fire]=p;
    const auto f=castList[k].form;
    const bool claws=crawler(f) || f==Form::Goat || f==Form::Gargoyle ||
        f==Form::Demon || f==Form::Greatwood || f==Form::Serpent;
    boot.bevel(0,0,0,2,3,2,cloth);
    boot.block(-2,-2,-2,2,2,-2,shadow);boot.block(-1,3,-1,1,3,0,metal);
    boot.block(-1,-1,1,1,1,2,metal);
    g.bevel(0,0,0,2,2,2,metal);
    g.block(-2,-2,0,2,-1,1,cloth);g.block(-1,2,0,1,2,1,edge);
    g.block(-2,-1,1,2,-1,2,edge);
    g.bevel(-2,1,-1,1,1,1,metal);
    if(claws)for(int i=-1;i<=1;++i) {
        boot.stroke(i*2,2,-1,i*2,4,-2,edge);
        g.stroke(i*2,1,0,i*2,4,-1,k==25?ember:edge);
    }
    if(f==Form::Crab) {
        g.bevel(0,0,0,3,3,2,metal);
        g.stroke(2,1,0,3,5,1,edge,1);g.stroke(-2,1,0,-1,5,0,metal,1);
    }
    if(f==Form::Wolnir) {
        g.bevel(0,0,0,3,3,1,bone);
        for(int i=-2;i<=2;++i) {
            g.stroke(i,2,0,i*2,5,-1,bone);g.put(i*2,6,-1-std::abs(i)/2,pearl);
            g.put(i,2,1,0xbca689);
        }
        for(int s:{-1,1}) {
            g.stroke(s,-1,0,s*2,-8,1,bone,1);
            g.stroke(s,-4,2,s*2,-8,2,0x95826b);
            g.bevel(2*s,-8,1,2,1,2,bone);
        }
        if(phase<3) {
            g.rim(0,-3,1,3,0x986a39);g.rim(0,-4,1,3,gold);
            g.rim(0,-4,1,4,pearl);g.rim(0,-5,1,4,gold);
            g.rim(0,-5,1,3,0x986a39);
            g.put(0,-4,5,0x40babe);
        } else for(int s:{-1,1})g.stroke(s,-3,2,s*2,-5,2,0x9a7242);
    }
    if(f==Form::Frostwolf) {
        g.bevel(0,-2,1,3,3,2,cloth);
        for(int j=-4;j<-1;++j) {
            g.stroke(-3,j,2,3,j,2,j==-3?gold:metal);
            for(int s:{-1,1})g.stroke(s*3,j,2,s*3,j,-1,j==-3?gold:edge);
        }
        for(int s:{-1,1})barb(g,s,-3,1,s*3,-5,5,metal,edge);
    }
    if(f==Form::Greatwood) {
        for(int s:{-1,1}) {
            g.stroke(s,-1,0,s*2,-6,2,cloth,1);
            g.stroke(s,0,1,s*3,-5,3,metal);
            g.stroke(s,1,1,s*3,4,0,0x7d643c);
            g.stroke(s*3,4,0,s*4,5,-2,0xb69564);
            g.stroke(s*4,5,-2,s*3,6,-3,cloth);
            boot.stroke(s,2,0,s*3,3,-2,metal);
        }
        g.bevel(2,-2,2,2,2,1,0xbbad83);
        g.put(2,-1,3,bone);
        g.stroke(1,2,0,0,5,1,metal);
        g.put(0,6,0,cloth);
    }
    if((f==Form::Yhorm && phase>1) || f==Form::Cinder || (k==6 && phase>1)) {
        g.block(-2,1,1,2,2,1,ember);
        g.block(-1,2,1,1,2,1,gold);boot.block(-1,2,1,1,2,1,ember);
    }
}
struct Body {
    Piece skull,lower,chest,hands,feet,wings,tail,right,left,halo,affliction,choir,bracelet,coiled,growth;
    bool hideRight=false,hideLeft=false;
};
using Cache=std::map<IDirect3DDevice9 *,std::map<int,Body>>;
inline Cache &shelf() {static Cache cache;return cache;}
inline void release(IDirect3DDevice9 *device) {shelf().erase(device);}

#include "cube/VigilPeople.inl"

inline const Body *dress(int t,unsigned stage,Sprite *source) {
    if(!marked(t) || !source)return nullptr;
    if(slot(t)>=FirstNPC && slot(t)<=FirstNPC+6)return visitor(t,source->m_device);
    const int k=kind(t);
    if(k<0)return nullptr;
    // Ordinary actors with a second behavior pattern can reuse one sculpture.
    const int phase=k>=FirstRegular && k<FirstSubordinate && k!=43 && k!=62?
                    1:stage>2?3:stage==2?2:1;
    auto *device=source->m_device;
    auto &model=shelf()[device][k*4+phase];
    if(model.skull)return &model;
    const auto &spec=castList[k];
    const auto f=spec.form;
    auto p=pigments[unsigned(spec.dye)];
    if(k>=FirstInvader && k<EndInvader)p=k==180?Pigment{0x411441,0x821258,0xf523bd,0xff7eda}:
        Pigment{0x381321,0x7a1728,0xf32038,0xff8172};
    if(k==28 && phase>1)p.fire=0xff93fb;
    if(k==170)p={0x222137,0x343b57,0x939eb9,0xffbc63};
    if(k==25 && phase==1)p={0x382836,0x87372f,0xfa6245,0xffc361};
    if(k==23 && phase==3)p={0x2a213a,0x635577,0xe0cede,0xb888ff};
    if((k==0 || k==17 || k==20 || k==29) && phase>1)p.fire=ember;
    if(k==5 && phase>1)p.cloth=0x902735;
    Clay face(23,23,23),jaw(23,23,23),body(27,29,25),hand(11,k==7?19:13,11),foot(7,9,5);
    if(k==43 && phase==1) {
        helm(face,32,p,phase);chest(body,32,p,phase);
    } else if(crawler(f))quadruped(face,jaw,body,k,p,phase);
    else if(!apparition(face,jaw,body,k,p,phase)) {
        helm(face,k,p,phase);chest(body,k,p,phase);
    }
    if(k==191) {
        for(int s:{-1,1}) {
            face.stroke(5*s,2,3,2*s,5,-3,gold);
            body.rim(5*s,4,3,2,gold);
            body.stroke(5*s,5,3,s,5,-1,p.edge);
        }
        face.block(0,4,2,0,4,5,p.edge);
    }
    if(k==192) {
        for(int s:{-1,1}) {
            body.stroke(5*s,4,3,2*s,4,-5,ice);
            crystal(face,4*s,1,4,3,ice);
            face.stroke(4*s,3,3,s,5,2,pearl);
        }
        crystal(face,0,4,2,5,ice);
    }
    if(k>=FirstInvader && k<EndInvader) {
        // A thin bright perimeter, leaving the facets of the inner armour dark.
        for(auto *part:{&body,&face}) {
            auto &g=*part;
            for(int z=1;z<g.h-1;++z)for(int y=1;y<g.d-1;++y)for(int x=1;x<g.w-1;++x) {
                int n=(z*g.d+y)*g.w+x;
                if(!g.cells[n][0])continue;
                auto clear=[&](int j){return !g.cells[n+j][0];};
                const bool edge=(clear(1)||clear(-1))+(clear(g.w)||clear(-g.w))+
                                (clear(g.w*g.d)||clear(-g.w*g.d))>=2;
                const bool mid=g.cells[n][0]>91;
                g.put(x-g.w/2,y-g.d/2,z-g.h/2,edge?p.edge:mid?p.metal:p.cloth);
            }
        }
        if(k==182)for(int s:{-1,1})for(int z:{-3,0,3})barb(body,5*s,0,z,9*s,0,z+3,p.metal,p.edge);
        if(k==181)face.bevel(0,0,7,3,3,3,p.edge);
        if(k==189)for(int s:{-1,1})barb(face,4*s,0,4,6*s,0,10,p.metal,p.edge);
        face.block(-1,5,0,1,5,0,p.fire);
    }
    if(std::any_of(jaw.cells.begin(),jaw.cells.end(),[](const Pixel &c){return c[0]!=0;}))
        model.lower=jaw.bake(device);
    if(winged(f) && (f!=Form::Pontiff || phase>1) &&
       (k!=25 || phase>1) && (k!=62 || phase>1) && k!=143) {
        Clay air(k==170?33:29,k==170?35:25,k==170?7:5);wing(air,k,p,phase);
        model.wings=air.bake(device);
    }
    if(longTail(f)) {
        Clay whorl(17,23,25);tail(whorl,k,p);
        model.tail=whorl.bake(device);
    }
    if(k==0 && phase>1) {
        Clay serpent(39,29,47);corruption(serpent);model.affliction=serpent.bake(device);
    }
    if(k==0 && phase==1) {
        Clay iron(13,7,21);
        iron.block(0,0,-10,0,0,9,coal);
        for(int i=0;i<13;++i) {
            int x=std::abs(i%6-3)-1;
            iron.stroke(x,0,i-10,std::abs((i+1)%6-3)-1,0,i-9,ember);
            iron.put(x,1,i-10,i%3?gold:pearl);
        }
        for(int s:{-1,1}) {
            iron.stroke(s,0,3,s*4,0,4,steel,1);
            iron.stroke(s*4,0,4,s*5,0,6,gold);
        }
        iron.bevel(0,0,9,1,1,1,gold);
        iron.bevel(0,1,4,1,1,1,ember);
        model.coiled=iron.bake(device);
    }
    if(k==3 && phase>1) {
        Clay limb(21,15,27);
        limb.stroke(0,0,-12,-2,2,-7,0xb79478,1);
        limb.stroke(-2,2,-7,2,3,-2,bone,1);
        limb.stroke(0,2,-7,3,4,-1,pearl);
        limb.bevel(3,3,0,3,2,3,bone);
        for(int n=-2;n<=2;++n) {
            const int h=8-std::abs(n);
            limb.stroke(3+n,4,1,4+2*n,4,h,pearl);
            limb.stroke(4+2*n,4,h,4+2*n,6,h-2,0xcdad8a);
        }
        model.growth=limb.bake(device);
    }
    if(k==7 && phase==1) {
        Clay trim(11,3,11);
        trim.rim(0,0,0,3,0x986a39);trim.rim(0,0,0,4,gold);trim.rim(0,1,0,4,pearl);
        model.bracelet=trim.bake(device);
    }
    if(k>=163 && k<=165) {
        // Additional votaries stand behind the three independently mobile celebrants.
        Clay row(17,17,25);
        robe(row,4,7,k==164?p.cloth:0x671f2f,p.metal);
        row.bevel(0,0,8,5,4,4,p.cloth);
        row.bevel(0,1,8,4,4,3,0xc99d80);
        for(int s:{-1,1}) {
            row.put(2*s,5,8,ember);
            row.stroke(4*s,4,4,s,5,0,gold);
        }
        row.block(6,4,0,6,4,7,bone);row.put(6,4,8,ember);
        model.choir=row.bake(device);
    }
    if(k==10 || k==27 || k==169) {
        Clay sun(27,3,27);
        for(int i=0;i<18;++i) {
            const float a=.34906585f*i;
            const int r=(i%2?12:10);
            sun.stroke(int(7*std::sin(a)),0,int(7*std::cos(a)),
                       int(r*std::sin(a)),0,int(r*std::cos(a)),i%2?gold:pearl);
        }
        sun.rim(0,0,0,7,gold);model.halo=sun.bake(device);
    }
    gloves(hand,foot,k,p,phase);
    if(hasHands(f))model.hands=hand.bake(device);
    if(hasLegs(f))model.feet=foot.bake(device);
    model.hideLeft=(k==23 && phase<3) || (k==13 && phase<2) || (k==29 && phase<2);
    model.hideRight=k==16 && phase>1;
    if(!model.hideRight)model.right=grip(device,spec.right,k,false,p,phase);
    if(!model.hideLeft)model.left=grip(device,spec.left,k,true,p,phase);
    model.chest=body.bake(device);model.skull=face.bake(device);
    return &model;
}
}
