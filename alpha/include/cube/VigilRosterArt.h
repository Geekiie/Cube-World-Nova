#pragma once
// Joint-local voxel sculptures. +Y faces forward and +Z is height.
// Build only the pieces a visible actor needs, once per device and stage.
#include "cube/VigilRosterSpec.h"
#include "cube/Sprite.h"
#include "cube/SpriteManager.h"
#include "cube/SpriteIds.h"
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


// The player's loaded parts provide the eye pixels, forelocks, ears, shirt
// seams, mittens and soles. Only the local copy is fitted to the new costume.
// Never edit a shared Sprite or copy the marker colors used by the native rig.
inline Ink shade(Ink c,int percent) {
    auto channel=[percent](Ink v) {return (std::min)(255u,(v&255u)*unsigned(percent)/100u);};
    return (channel(c>>16)<<16)|(channel(c>>8)<<8)|channel(c);
}
enum class Cut { Face, Hair, Cloth, Glove, Shoe };
inline bool piece(Clay &g,SpriteManager *sprites,int id,Cut cut,Ink dye,Ink other=0,
                  int dx=0,int dy=0,int dz=0) {
    auto *src=sprites?sprites->sprite(id):nullptr;
    if(!src || !src->m_voxels)return false;
    const int w=src->sizeX(),d=src->sizeY(),h=src->sizeZ();
    bool copied=false;
    for(int z=0;z<h;++z)for(int y=0;y<d;++y)for(int x=0;x<w;++x) {
        const Pixel &v=src->voxel(x,y,z);
        if(src->isEmpty(&v,false))continue;
        const int r=v[0],green=v[1],b=v[2],light=(r+green*2+b)/4;
        Ink c=(unsigned(r)<<16)|(unsigned(green)<<8)|b;
        switch(cut) {
        case Cut::Face:
            // Preserve lashes and iris highlights at native resolution.
            if(c==0x8433ff || c==0x5514b8)c=shade(other?other:dye,light<90?70:90);
            else if(r>green && r>b && r>140)c=shade(dye,light*100/215);
            break;
        case Cut::Hair:
            // Human hair sources include alignment copies of the underlying
            // skin and face. Paint only the neutral strands and the ribbon.
            if((std::max)({r,green,b})-(std::min)({r,green,b})<=6)c=shade(dye,light*100/245);
            else if(c==0x233042 && other)c=other;
            else continue;
            break;
        case Cut::Cloth:
            if(c==0x8433ff || c==0x85f200)c=other;
            else if((c==0x4c7c82 || c==0x574b74) && other)c=shade(other,light==112?90:75);
            else c=shade(dye,45+light/2);
            break;
        case Cut::Glove:
            c=r>210 && green<225 && r>b+24?shade(other,light*100/215):shade(dye,42+light*2/5);
            break;
        case Cut::Shoe:
            c=z==0?shade(dye,53):shade(dye,45+light*2/5);
            break;
        }
        g.put(dx+x-w/2,dy+y-d/2,dz+z-h/2,c);
        copied=true;
    }
    return copied;
}
// Use an even-sized voxel frame for original human heads. Their center line
// falls between x=-1 and x=0. Two-pixel pupils are asymmetric at that scale.
inline void portrait(Clay &g,SpriteManager *sprites,int head,int hair,Ink skin,Ink locks,
                     int lift=0,int forward=0) {
    if(!piece(g,sprites,head,Cut::Face,skin,locks,0,forward,lift)) {
        g.bevel(0,forward,lift-2,5,4,4,skin);
        for(int x:{-4,3}) {
            g.block(x,forward+4,lift-4,x,forward+4,lift-2,shadow);
            g.put(x,forward+4,lift-3,pearl);
        }
    }
    if(hair>=0)piece(g,sprites,hair,Cut::Hair,locks,shade(locks,55),0,forward,lift);
}
inline void bootsAndHands(Clay &hand,Clay &shoe,SpriteManager *sprites,int glove,int boot,
                          Ink skin,Ink cuff,Ink leather,Ink stitch) {
    if(!piece(hand,sprites,glove,Cut::Glove,cuff,skin))hand.bevel(0,0,0,2,3,2,skin);
    if(!piece(shoe,sprites,boot,Cut::Shoe,leather))shoe.bevel(0,0,0,2,3,1,leather);
    if(glove!=SpriteHand2) {
        hand.stroke(-1,-2,1,1,-2,1,shade(cuff,124));
        hand.put(1,-2,1,stitch);
    }
    if(boot==SpriteIronFoot1 || boot==SpriteBoot) {
        shoe.stroke(-1,2,1,1,2,1,shade(leather,120));
        shoe.put(1,0,1,stitch);
    } else {
        shoe.stroke(-1,1,0,1,1,0,shade(leather,130));
        shoe.put(1,-1,0,stitch);
    }
}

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

inline void gloves(Clay &g,Clay &boot,int k,Pigment p,int phase,SpriteManager *sprites) {
    const auto [cloth,metal,edge,fire]=p;
    const auto f=castList[k].form;
    const bool claws=crawler(f) || f==Form::Goat || f==Form::Gargoyle ||
        f==Form::Demon || f==Form::Greatwood || f==Form::Serpent;
    if(clothed(f)) {
        const bool armored=cladInSteel(f);
        const bool flesh=f==Form::Wild || f==Form::Friede || f==Form::Giant || f==Form::Gael;
        const Ink fleshTone=f==Form::Friede?0xfccdb5:f==Form::Wild?0xe8b890:
            armored?shade(metal,69):0xb2826b;
        bootsAndHands(g,boot,sprites,flesh?SpriteHand2:armored?SpriteIronHand1:
            castList[k].style==Role::Mage?SpriteSilkHand1:SpriteWoolHand1,
            armored?SpriteIronFoot1:castList[k].style==Role::Mage?SpriteSilkFoot1:SpriteLinenFoot1,
            fleshTone,metal,armored?metal:cloth,edge);
        if(armored) {
            g.stroke(-2,-1,1,2,-1,1,edge);
            g.stroke(-2,1,1,1,1,1,shade(metal,118));
            boot.put(0,2,1,edge);
        }
    } else {
        boot.bevel(0,0,0,2,3,2,cloth);
        boot.block(-2,-2,-2,2,2,-2,shadow);boot.block(-1,3,-1,1,3,0,metal);
        boot.block(-1,-1,1,1,1,2,metal);
        g.bevel(0,0,0,2,2,2,metal);
        g.block(-2,-2,0,2,-1,1,cloth);g.block(-1,2,0,1,2,1,edge);
        g.block(-2,-1,1,2,-1,2,edge);
        g.bevel(-2,1,-1,1,1,1,metal);
    }
    if(f==Form::Wolf || f==Form::Hound || f==Form::Rat || f==Form::Lycan) {
        const Ink pad=f==Form::Rat?0xbf756a:shade(cloth,68);
        for(Clay *paw:{&g,&boot}) {
            paw->bevel(0,-1,1,2,2,2,cloth);
            paw->stroke(-1,0,-2,1,0,-2,pad);
            for(int n=-1;n<=1;++n) {
                const int y=3-std::abs(n);
                paw->block(2*n,y,-1,2*n,y+1,0,metal);
                paw->put(2*n,y,-2,pad);
            }
        }
    }
    if(claws)for(int i=-1;i<=1;++i) {
        boot.stroke(i*2,2,-1,i*2,4,-2,edge);
        g.stroke(i*2,1,0,i*2,4,-1,k==25?ember:edge);
    }
    if(f==Form::Giant) {
        // Exposed knuckles and different bindings on the same bare-hand rig.
        const Ink hide=k==119?0x826d66:0x976855;
        g.bevel(0,-2,0,2,1,2,hide);
        for(int x=-1;x<=1;++x)g.put(x,2,1,shade(hide,x==0?126:110));
        g.put(-2,1,0,hide);
        if(k==119) {
            g.rim(0,-3,0,2,metal);
            g.rim(0,-4,0,2,shade(metal,80));
            g.put(0,-3,2,edge);
            g.rim(2,-3,-2,1,steel);g.put(2,-3,-2,0);
        } else {
            g.stroke(-2,-2,1,2,-3,1,0xa37757);
            g.stroke(-2,-3,2,1,-2,2,0xc1996e);
            g.put(-2,-2,2,edge);
        }
    }
    if(f==Form::Crab) {
        g.bevel(0,0,0,3,3,2,metal);
        g.stroke(2,1,0,3,5,1,edge,1);g.stroke(-2,1,0,-1,5,0,metal,1);
    }
    if(f==Form::Wolnir) {
        // The native right palm mirrors +X. Bend the broken bones back
        // toward that edge on both hands, leaving the elbow joint free.
        g.block(-3,-3,-2,3,3,2,0);
        g.bevel(0,0,0,3,3,1,bone);
        for(int i=-2;i<=2;++i) {
            const int length=6-std::abs(i)/2;
            g.stroke(i,1,0,i*2,length-1,-1,bone);
            g.put(i*2,length-1,0,0xa69375);
            g.put(i*2,length,-1,pearl);
            g.put(i*2,length,-2,0xcbb598);
            g.put(i,2,1,0xbca689);
        }
        for(int s:{-1,1}) {
            g.stroke(s,-1,0,s*2,-8,1,bone,1);
            g.stroke(s,-4,2,s*2,-7,2,0x95826b);
            g.bevel(2*s,-8,1,2,1,2,bone);
            const int x=s>0?6:2,y=s>0?-14:-12,z=s>0?2:1;
            g.stroke(s*2,-8,1,x,y,z,bone,1);
            g.stroke(s*2,-8,2,x,y,z+1,0xb4a081);
            g.stroke(s*2,-9,0,x,y,z-1,0x857563);
            g.put(x,y-1,z,0x584a43);
            g.put(x+s,y-1,z+1,pearl);
            g.put(x-s,y-1,z,0xcdb894);
        }
        // The broken fastening remains on the splintered wrist after
        // the last gold band shatters. Keep it visibly duller than a seal.
        g.stroke(-4,-8,1,-4,-9,-1,0x90715a);
        g.rim(-4,-9,-2,1,0x977f62);
        g.put(-4,-9,-2,0);
        g.stroke(-4,-9,-3,-4,-10,-4,0x5d4e43);
        g.put(-4,-10,-5,0xb89772);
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
    Piece skull,lower,chest,hands,feet,wings,tail,right,left,halo,affliction,choir,bracelet,coiled,growth,aperture;
    bool hideRight=false,hideLeft=false;
};
using Cache=std::map<IDirect3DDevice9 *,std::map<int,Body>>;
inline Cache &shelf() {static Cache cache;return cache;}
inline void release(IDirect3DDevice9 *device) {shelf().erase(device);}

#include "cube/VigilPeople.inl"

inline const Body *dress(int t,unsigned stage,Sprite *source,SpriteManager *sprites) {
    if(!marked(t) || !source)return nullptr;
    if(slot(t)>=FirstNPC && slot(t)<=FirstNPC+6)return visitor(t,source->m_device,sprites);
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
    const bool fitted=clothed(f);
    Clay face(fitted?24:23,23,23),jaw(23,23,23),body(fitted?28:27,29,25);
    Clay hand(k==7?17:11,k==7?31:fitted?12:13,fitted?10:11),foot(7,fitted?10:9,fitted?6:5);
    if(k==43 && phase==1) {
        helm(face,32,p,phase,sprites);chest(body,32,p,phase,sprites);
    } else if(crawler(f))quadruped(face,jaw,body,k,p,phase);
    else if(!apparition(face,jaw,body,k,p,phase)) {
        helm(face,k,p,phase,sprites);chest(body,k,p,phase,sprites);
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
        Clay iron(15,9,29);
        // A dark twisted blade, divided guard and wrapped grip. The lower
        // point sits inside the breastplate until the extraction begins.
        iron.block(0,0,-14,0,0,13,coal);
        // Join both edges of each turn to its predecessor, so the hot
        // bevel reads continuously even against a dark cuirass in profile.
        int px=0,py=0;
        for(int i=1;i<19;++i) {
            const float a=.68f*i+.4f,r=(std::min)(2.3f,.55f*i);
            const int x=int(std::round(r*std::cos(a))),y=int(std::round(r*std::sin(a))),z=i-14;
            iron.stroke(0,0,z,x,y,z,0x962a15);
            iron.stroke(0,0,z,-x,-y,z,0x352d33);
            iron.stroke(px,py,z,x,py,z,i>=9?0xff8e32:0xf16123);
            iron.stroke(x,py,z,x,y,z,i>=9?0xffcd62:0xff9635);
            if(i>=9 && y)iron.put(x,y-(y>0?1:-1),z,0xff621f);
            iron.stroke(-px,-py,z,-px,-y,z,0x877471);
            iron.stroke(-px,-y,z,-x,-y,z,0xb08b77);
            iron.put(0,0,z,0x693434);
            px=x;py=y;
        }
        for(int s:{-1,1}) {
            iron.stroke(s,0,4,s*5,0,5,0x534653,1);
            iron.stroke(s*4,0,5,s*6,0,7,0x896144);
            iron.stroke(s*2,1,4,s*5,1,5,0xd78b4c);
            iron.stroke(s*2,-1,4,s*5,-1,5,0x9a6944);
            iron.stroke(s*5,0,5,s*7,0,4,0x5b5366);
            iron.put(4*s,1,5,0xe3b054);
        }
        for(int z=6;z<13;++z) {
            iron.block(-1,-1,z,1,1,z,z%3?0x532618:0x995638);
            iron.put(z%2?1:-1,1,z,0xbb895a);
        }
        iron.bevel(0,0,13,1,1,1,gold);
        iron.bevel(0,1,4,1,1,1,ember);
        model.coiled=iron.bake(device);
    }
    if(k==2 && phase==1) {
        // An uneven disk of cold fog ringed with soot. Its centre is
        // opaque so the first glimpse is the hand breaching the veil.
        Clay veil(53,7,53);
        for(int z=-26;z<=26;++z)for(int x=-26;x<=26;++x) {
            const float r=std::sqrt(float(x*x+z*z));
            const float a=std::atan2(float(z),float(x));
            const float swirl=r+.87f*std::sin(4*a-.24f*r)+1.14f*std::cos(7*a-.37f*r);
            const int grain=(x*x*17+z*z*31+x*z*13)%17;
            if(swirl>24.7f || (swirl>21.f && grain>12))continue;
            const int depth=swirl<9.f?1:swirl<16.f?0:-1;
            Ink c=swirl>19.f?0x10111d:swirl>14.f?0x161f31:swirl>9.f?0x25334c:
                  swirl>4.f?0x435572:0x607b91;
            if(grain==6 || grain==7)c=swirl>15.f?0x232534:0x4b667f;
            veil.block(x,depth-1,z,x,depth+1,z,c);
            if(grain==0 && swirl>10.f && swirl<18.f)veil.put(x,depth-2,z,0x627b92);
        }
        model.aperture=veil.bake(device);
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
        // Animation places the band at (0,1,1) from the hand mesh corner.
        // Match the new center while keeping the ring at local (0,-7,1).
        Clay trim(hand.w,hand.d-16,hand.h);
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
    gloves(hand,foot,k,p,phase,sprites);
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
