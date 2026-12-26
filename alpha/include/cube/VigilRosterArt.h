#pragma once
// Joint-local voxel sculptures. +Y faces forward and +Z is height.
// Build only the pieces a visible actor needs, once per device and stage.
#include "cube/VigilRosterSpec.h"
#include "cube/PackHunt.h"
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
inline void skullFace(Clay &g,Ink c,Ink eye) {
    g.bevel(0,1,1,5,5,4,c);
    g.bevel(0,3,-3,4,3,2,c);
    for(int s:{-1,1}) {
        g.block(2*s,6,0,4*s,6,2,shadow);
        g.put(3*s,7,0,eye);g.put(5*s,5,-2,shadow);
        g.stroke(4*s,6,-1,3*s,6,-2,c);
    }
    g.block(0,6,-1,0,6,0,shadow);
    g.block(-3,6,-3,3,6,-3,shadow);
    for(int i=-3;i<=3;i+=2)g.put(i,6,-3,pearl);
}
inline void mantle(Clay &g,int breadth,int length,Ink cloth,Ink trim,int tears) {
    for(int z=4;z>=-length;--z) {
        const int y=-4-(5-z)/3,w=breadth+(5-z)/5;
        for(int x=-w;x<=w;++x) {
            const int fray=tears?((std::abs(x*7+13)+x*x)%tears):0;
            if(z<fray-length)continue;
            g.put(x,y-((x+21)%4==0),z,std::abs(x)==w || z==fray-length?trim:cloth);
        }
    }
}

#include "cube/VigilRosterBeasts.inl"
#include "cube/VigilRosterValley.h"
#include "cube/VigilRosterFauna.h"

// Coloration and local markings. Each feature is built once in the native
// joint frame. The same brushwork follows the skull, breast or jaw when
// the rig moves, including on a late join during a second form.
inline void districtColors(int k,int phase,Pigment &p) {
    switch(k) {
    case 0:p={0x576627,0xb28a24,0xeee583,0xff7849};break;
    case 72:p={0x4c652e,0x979436,0xcede64,0xf3d463};break;
    case 129:p={0x634143,0x9e6449,0xd0b98b,0xffae43};break;
    case 17:p={0x45385e,0x8c76a5,0xe5bc8e,0xb0f1ea};break;
    case 3:p={0x4c3428,0x817235,0xccba66,0xff7c33};break;
    case 5:case 163:case 164:case 165:
        p={0x213948,0x3b837f,0xf2ceac,0x93f3eb};break;
    case 6:case 166:case 167:p={0x34453b,0x87966a,0xe9bd73,0xffbe4c};break;
    case 8:p={0x392e46,0x8d5347,0xffad63,0xffdc70};break;
    case 9:p={0x24404f,0x4ca5a3,0xf7ecde,0xacf8ff};break;
    case 10:p={0x24233b,0x376688,0x97e4db,0xffcc6e};break;
    case 12:p={0x472e32,0xa86449,0xe7bb77,0xff852e};break;
    case 13:p={0x674058,0xce778a,0xffbd9e,0xb5f3f8};break;
    case 14:p={0x272945,0x6e77a7,0xd9dac7,0xb6fdff};break;
    case 15:p={0x3d3f5c,0x706f9e,0xedc36a,0xffae66};break;
    case 169:p={0x3c4e68,0x76adb2,0xffda89,0xcbffff};break;
    case 16:p={0x253b41,0x4a8461,0xadc765,0xff8885};break;
    case 19:p={0x613e41,0x83605a,0xdfbb97,0xffad60};break;
    case 22:p={0x2e414f,0x95714c,0xffdfb3,0xaff6fa};break;
    case 23:p={0x303959,0x638da6,0xf4d9a3,0xdaeeff};break;
    case 25:p=phase>1?Pigment{0x372747,0xcb5940,0xffae44,0xffdc7a}:
                Pigment{0x382836,0x87372f,0xfa6245,0xffc361};break;
    case 27:p={0x52234b,0xaf5661,0xe9b45e,0xffefaa};break;
    case 28:case 135:p={0x172b41,0x285971,0x7488c2,0x8effda};break;
    case 29:p={0x1f443d,0x917750,0xe6bf85,0xffac4a};break;
    }
}
inline void districtMarks(Clay &h,Clay &b,Clay &jaw,int k,int phase,Pigment p) {
    const auto [cloth,metal,edge,fire]=p;
    const bool hot=phase>1;
    // A flattened disk of enamel with a double rim and reflected light.
    auto brooch=[](Clay &g,int x,int y,int z,int r,Ink field,Ink trim) {
        for(int i=-r;i<=r;++i)for(int j=-r;j<=r;++j) {
            const int n=i*i+j*j;
            if(n<=r*r+r)g.put(x+i,y,z+j,n>=r*r-r?trim:j<0?shade(field,74):field);
        }
        g.put(x-1,y,z+1,pearl);
    };
    auto lantern=[&](int x,int y,int z,Ink glass) {
        b.bevel(x,y,z,2,2,3,cloth);
        b.bevel(x,y,z,2,2,2,glass);
        for(int s:{-1,1}) {
            b.block(x+s,y+2,z-2,x+s,y+2,z+2,metal);
            b.block(x-1,y+2,z+2*s,x+1,y+2,z+2*s,edge);
        }
        b.put(x,y+2,z,pearl);
    };
    switch(k) {
    case 2:
        // The cheek guards sweep forward into ice tusks.
        for(int s:{-1,1}) {
            h.stroke(5*s,4,-2,7*s,7,-5,cloth,1);
            h.stroke(7*s,7,-5,6*s,9,-2,bone,1);
            h.stroke(6*s,9,-2,5*s,11,2,hot?ice:pearl);
            h.block(s*4,7,-2,s*3,8,0,shadow);
            h.put(s*3,9,-1,pearl);
        }
        break;
    case 3:
        // Cider apples at the branch forks, turning to coals as the
        // root bed gives way. Leave the low weak points uncovered.
        for(int i=-2;i<=2;++i) {
            const int x=i*4,z=5+(i*i+3*i+10)%4;
            h.stroke(x,1,z,x+1,4,z+1,0x718750,1);
            h.stroke(x+1,4,z+1,x+2,5,z,0x5c4332);
            h.bevel(x+2,5,z-1,1,1,1,hot?ember:0xc44538);
            h.put(x+2,6,z-1,hot?pearl:0xffbe6c);
        }
        break;
    case 4:case 160:case 161:case 162:
        // Tilted pane set into the forehead. Reflection copies
        // keep the silhouette but reverse the diagonal glint.
        brooch(h,0,7,6,3,0x59b0b8,edge);
        h.stroke(k==4?-2:2,8,5,k==4?1:-1,8,8,pearl);
        for(int s:{-1,1}) {
            h.stroke(5*s,0,4,9*s,-2,7,metal,1);
            h.rim(9*s,-2,8,2,fire);
            h.put(9*s,-2,8,ice);
        }
        break;
    case 5:case 163:case 164:case 165:
        // Sea glass choir. Unequal lengths identify the lead piper.
        for(int i=-2;i<=2;++i) {
            const int x=i*2,u=(i+2+(k==164?2:0))%5,z=5+u+(k==5?2:0);
            b.stroke(x,-4,2,x,-7,z,metal,1);
            b.stroke(x,-5,2,x,-8,z,edge);
            b.rim(x,-7,z,1,hot?fire:gold);
            b.put(x,-7,z,shadow);
        }
        brooch(b,0,5,0,2,fire,gold);
        break;
    case 6:case 166:case 167: {
        // A small lantern tangled in a reed harness behind the left shoulder.
        b.stroke(3,-3,3,7,3,4,metal,1);
        b.stroke(7,3,4,7,5,2,gold);
        lantern(7,5,0,k==167?0xee3e45:hot?ember:fire);
        break;
    }
    case 7:
        for(int s:{-1,1}) {
            // Tied, tapering fans of finger bones.
            for(int n=0;n<4;++n) {
                const int x=s*(7+n),z=10-2*n;
                h.stroke(4*s,-3,1,x,-4,z,bone);
                h.bevel(x,-4,z,1,1,1,pearl);
            }
            h.stroke(5*s,-3,4,8*s,-3,1,hot?fire:0x56867a);
        }
        break;
    case 8: {
        // Broad frog skull and glowing throat sac, with a bronze
        // grate below the jaw.
        h.block(-11,-11,-11,11,11,11,0);
        h.bevel(0,0,0,8,6,5,cloth,3);
        h.bevel(0,3,1,9,5,4,metal,3);
        h.bevel(0,7,0,7,3,2,0xa65b3a,2);
        jaw.bevel(0,4,-3,8,6,2,0x6b3634,2);
        jaw.block(-6,10,-2,6,10,-2,gold);
        h.block(-6,10,-1,6,10,-1,shadow);
        const int r=hot?6:5;
        b.bevel(0,4,1,r,4,r-1,0xae4533,2);
        b.bevel(0,6,1,r-1,3,r-2,hot?0xffae32:ember,2);
        for(int i=-2;i<=2;++i)b.stroke(i*2,8,4,i*2,9,-2,cloth);
        for(int s:{-1,1}) {
            h.bevel(6*s,2,5,3,3,3,cloth,2);
            brooch(h,6*s,5,5,2,fire,edge);
            h.block(5*s,6,5,7*s,6,5,shadow);
            h.put(5*s,6,6,pearl);
            h.put(2*s,10,1,coal);
            h.stroke(4*s,6,2,8*s,2,3,edge);
            jaw.stroke(6*s,7,-2,8*s,4,-1,edge);
            for(int n=0;n<3;++n)h.bevel(7*s,-n*2,2-n,1,1,1,hot?fire:0xac7244);
        }
        break;
    }
    case 9:case 168:
        // Vey's fan of glass needles.
        for(int x=-3;x<=3;++x) {
            const int z=10-std::abs(x);
            h.stroke(x,1,3,x*3,-2,z,metal,1);
            h.stroke(x,3,3,x*3,-1,z,edge);
        }
        brooch(h,0,6,4,2,k==168?violet:fire,gold);
        break;
    case 10:
        // A moray with a thin sail and a trail of yellow star spots.
        h.block(-12,-11,-11,11,11,11,0);
        h.bevel(0,-1,1,5,6,5,cloth,2);
        h.bevel(0,3,0,5,6,3,metal,2);
        jaw.bevel(0,4,-3,4,6,1,0x25425f);
        h.block(-3,8,-2,3,9,-2,shadow);
        for(int s:{-1,1}) {
            h.block(2*s,6,1,4*s,7,2,shadow);
            h.put(s*3,8,2,fire);h.put(s*2,8,2,pearl);
            h.stroke(4*s,1,1,10*s,-4,6,edge);
            for(int j=0;j<5;++j) {
                h.stroke(5*s,1,-j+1,s*(10-j),-4,5-2*j,j%2?metal:edge);
                h.put(s*(10-j),-4,5-2*j,fire);
                b.put((5-j)*s,8,-3-j%2,hot?gold:ice);
            }
            h.stroke(3*s,8,-1,10*s,9,-6,edge);
            h.put(10*s,9,-7,fire);
        }
        for(int i=-4;i<=2;++i)h.stroke(0,i,4,0,i-2,8-i/2,i%2?metal:edge);
        break;
    case 13:
        for(int s:{-1,1})for(int i=0;i<3;++i) {
            const int z=5-i*2,tip=hot?z+4-i:z-6+i;
            b.stroke(s*4,-2,z,s*(7+i),-8,z-2,metal,1);
            b.stroke(s*(7+i),-8,z-2,s*(10+i),-12,tip,edge);
        }
        break;
    case 14:case 190:
        for(int s:{-1,1}) {
            h.stroke(5*s,-1,4,8*s,-2,8,metal,1);
            h.block(8*s,-3,7,8*s,-3,10,gold);
            h.put(8*s,-3,11,fire);
            b.stroke(6*s,2,4,4*s,5,1,gold);
            b.stroke(4*s,5,1,6*s,5,-2,hot?fire:edge);
        }
        break;
    case 15:case 169:
        // The archivists wear the two halves of one astrolabe.
        for(int i=0;i<7;++i) {
            const int s=k==15?-1:1,z=6-i;
            h.stroke(4*s,0,3,9*s,-3,z,i%2?metal:gold);
            h.put(9*s,-3,z,edge);
        }
        h.rim(k==15?-8:8,-2,3,3,gold);
        b.stroke(-5,2,4,4,5,-4,cloth,1);
        brooch(b,0,6,0,2,fire,edge);
        break;
    case 16:
        for(int s:{-1,1})for(int i=0;i<4;++i) {
            const int y=i*4-8,x=s*(6+i);
            b.stroke(s*4,y,2,x,y-2,7-i,0x457450,1);
            b.stroke(x,y-2,7-i,x+s,y-3,10-i,edge);
            b.bevel(x,y-1,7-i,2,1,1,hot?0xe25363:0x8eab56);
            b.put(x,y,7-i,hot?pearl:edge);
        }
        break;
    case 18:case 47:
        for(int i=-3;i<=3;++i) {
            const int j=std::abs(i);
            h.stroke(i,0,4,i*2,-2,10-j,metal,1);
            h.stroke(i,1,4,i*2,-1,10-j,0xebc998);
        }
        break;
    case 20:
        // Ceramic grate with a furnace door in the breast.
        h.bevel(0,0,4,5,4,2,metal);
        h.rim(0,1,7,3,edge);
        brooch(b,0,5,0,4,cloth,metal);
        b.rim(0,6,0,3,edge);
        for(int j=-2;j<=2;++j)b.stroke(j,7,-2,j,7,2,j%2?metal:hot?pearl:ember);
        break;
    case 22:case 171:
        for(int s:{-1,1}) {
            h.bevel(s*5,0,2,2,4,2,bone);
            h.stroke(s*5,1,2,s*8,-4,7,edge,1);
            h.put(s*8,-4,8,ice);
        }
        if(k==22) {
            b.stroke(-6,0,4,5,5,-4,0x884a38,1);
            b.rim(5,4,-2,3,bone);
        }
        break;
    case 25:case 175:
        // Two soft, asymmetric antennae emerge as the last shell splits.
        h.block(-11,-11,-11,11,11,11,0);
        jaw.block(-11,-11,-11,11,11,11,0);
        h.bevel(0,0,0,6,6,6,cloth,2);
        h.bevel(0,1,2,5,6,4,metal,2);
        for(int s:{-1,1}) {
            h.bevel(s*4,5,2,3,3,3,shadow,2);
            brooch(h,s*4,8,2,2,fire,hot?gold:metal);
            h.put(s*4,9,2,shadow);h.put(s*4-1,9,3,pearl);
            h.stroke(s*3,0,4,s*(hot?9:6),-2,hot?10:6,edge);
            if(hot)for(int j=0;j<4;++j)h.stroke(s*(5+j),-2,6+j,s*(4+j),-3,8+j,fire);
            jaw.stroke(s*4,3,-2,s*3,8,-4,edge,1);
            jaw.stroke(s*3,8,-4,s,9,-3,gold);
            for(int y=-3;y<=3;++y)b.bevel(s*5,y*3,3,2,2,3,hot?metal:cloth);
        }
        h.stroke(0,6,0,0,10,-3,metal);
        h.stroke(0,10,-3,0,8,-6,edge);
        break;
    case 28:case 135:
        for(int s:{-1,1})for(int j=0;j<6;++j) {
            h.stroke(s*5,1,3-j,s*10,1-j,8-2*j,j%2?edge:metal);
            h.put(s*10,1-j,8-2*j,hot?fire:ice);
            b.stroke(s*5,3-j*2,3,s*(8+j%2),1-j*2,7-j/2,j%2?edge:metal);
        }
        break;
    }
}

inline void paws(Clay &g,Clay &boot,int k,Pigment p,int phase) {
    const auto [cloth,metal,edge,fire]=p;
    const auto f=castList[k].form;
    boot.bevel(0,0,0,2,3,2,cloth);
    boot.block(-2,-2,-2,2,2,-2,shadow);boot.block(-1,3,-1,1,3,0,metal);
    boot.block(-1,-1,1,1,1,2,metal);
    g.bevel(0,0,0,2,2,2,metal);
    g.block(-2,-2,0,2,-1,1,cloth);g.block(-1,2,0,1,2,1,edge);
    g.block(-2,-1,1,2,-1,2,edge);
    g.bevel(-2,1,-1,1,1,1,metal);
    if(f==Form::Mammoth || f==Form::Boar || f==Form::Stag || f==Form::Ram) {
        for(auto *hoof:{&g,&boot}) {
            hoof->bevel(0,0,1,3,3,2,metal);
            hoof->bevel(0,0,-1,3,3,1,cloth);
            for(int s:{-1,1})hoof->block(s,3,-2,2*s,3,-1,f==Form::Mammoth?edge:shadow);
            if(k==12 && phase>1)hoof->stroke(-2,3,1,2,3,1,ember);
        }
        return;
    }
    if(f==Form::Mantis || f==Form::Locust) {
        g.stroke(0,0,1,-2,4,5,metal,1);
        g.stroke(-2,4,5,0,8,4,edge,1);
        g.stroke(0,8,4,2,9,-3,k==13 && phase>1?fire:edge);
        g.stroke(2,9,-3,2,8,-5,edge);
        for(int n=0;n<3;++n)g.stroke(1,8,3-2*n,2,6,2-2*n,metal);
    }
    if(f==Form::Spider)for(auto *claw:{&g,&boot}) {
        claw->stroke(0,0,-2,2,0,5,cloth);
        claw->stroke(2,0,5,-1,-4,6,metal);
        claw->put(2,0,6,edge);
    }
    if(f==Form::Lynx || f==Form::Wolf || f==Form::Hound || f==Form::Rat || f==Form::Lycan) {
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
    if(crawler(f))for(int i=-1;i<=1;++i) {
        boot.stroke(i*2,2,-1,i*2,4,-2,edge);
        g.stroke(i*2,1,0,i*2,4,-1,k==25?ember:edge);
    }
    if(f==Form::Mole)for(int x=-2;x<=2;++x) {
        g.stroke(x,1,1,x,6-std::abs(x),-2,x%2?edge:bone);
    }
    if(f==Form::Toad || f==Form::Plume)for(auto *paw:{&g,&boot}) {
        for(int s=-1;s<=1;++s) {
            paw->block(2*s,1,-1,2*s,3,-2,edge);
            if(f==Form::Toad)paw->bevel(2*s,4,-1,1,1,1,metal);
        }
    }
    if(f==Form::Crab) {
        g.bevel(0,0,0,3,3,2,metal);
        g.stroke(2,1,0,3,5,1,edge,1);g.stroke(-2,1,0,-1,5,0,metal,1);
    }
    if(f==Form::Marrowbinder) {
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
    if(f==Form::OldRoot || f==Form::Birch) {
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
    if(k==20 || (k==6 && phase>1)) {
        g.block(-2,1,1,2,2,1,ember);
        g.block(-1,2,1,1,2,1,gold);boot.block(-1,2,1,1,2,1,ember);
    }
}
struct Body {
    Piece skull,lower,chest,hands,feet,wings,tail,right,left,halo,choir,bracelet,growth,aperture;
    bool hideRight=false,hideLeft=false;
};
using Cache=std::map<IDirect3DDevice9 *,std::map<int,Body>>;
inline Cache &shelf() {static Cache cache;return cache;}
using Fittings=std::map<IDirect3DDevice9 *,std::map<Sprite *,std::map<int,Piece>>>;
inline Fittings &fittings(){static Fittings all;return all;}
inline void release(IDirect3DDevice9 *device) {fittings().erase(device);shelf().erase(device);}

#include "cube/VigilPeople.inl"
#include "cube/BurrowRat.inl"
#include "cube/GoblinBrute.inl"

// Native parts stay centred on their original joint. The painter receives
// occupied (not padded) extents in joint-local cells. Preserve attachment
// markers even when a horn or hood runs directly through their coordinates.
// Used only on render-thread parts whose lifetime follows the sprite manager.
template<class Paint>
inline Sprite *fitted(Sprite *src,int code,int pad,Paint paint) {
    if(!src || !src->m_voxels || pad<0 || pad>16)return src;
    const int w=src->sizeX(),d=src->sizeY(),h=src->sizeZ();
    if(w<=0 || d<=0 || h<=0 || w>96 || d>96 || h>96 || w*d*h>112000)return src;
    auto &slot=fittings()[src->m_device][src][code];
    if(slot)return slot.get();
    Clay g(w+2*pad,d+2*pad,h+2*pad);
    int x0=w,x1=-w,y0=d,y1=-d,z0=h,z1=-h;
    auto index=[&](int x,int y,int z){return ((z+pad)*g.d+y+pad)*g.w+x+pad;};
    for(int z=0;z<h;++z)for(int y=0;y<d;++y)for(int x=0;x<w;++x) {
        const auto &v=src->voxel(x,y,z);
        if(src->isEmpty(&v,false))continue;
        g.cells[index(x,y,z)]=v;
        x0=(std::min)(x0,x);x1=(std::max)(x1,x);
        y0=(std::min)(y0,y);y1=(std::max)(y1,y);
        z0=(std::min)(z0,z);z1=(std::max)(z1,z);
    }
    if(x1<0)return src;
    paint(g,x0-w/2,x1-w/2,y0-d/2,y1-d/2,z0-h/2,z1-h/2);
    for(int z=0;z<h;++z)for(int y=0;y<d;++y)for(int x=0;x<w;++x) {
        const auto &v=src->voxel(x,y,z);
        if((v[0] || v[1] || v[2]) && src->isEmpty(&v,false))g.cells[index(x,y,z)]=v;
    }
    slot=g.bake(src->m_device);
    return slot.get();
}

#include "cube/HabitatCrests.inl"

inline const Body *dress(int t,unsigned stage,Sprite *source,SpriteManager *sprites) {
    if(!marked(t) || !source)return nullptr;
    if(slot(t)>=FirstNPC && slot(t)<=FirstNPC+6)return visitor(t,source->m_device,sprites);
    const int k=kind(t);
    if(k<0)return nullptr;
    // Ordinary actors with a second behavior pattern can reuse one sculpture.
    const int phase=k>=FirstRegular && k<FirstSubordinate && k!=43 && k!=62?
                    1:stage>2?3:stage==2?2:1;
    auto *device=source->m_device;
    if(castList[k].form==Form::Rat)
        return rodent(device,k==41?8:k==58?9:k==59?10:k==115?11:12);
    auto &model=shelf()[device][k*4+phase];
    if(model.skull)return &model;
    const auto &spec=castList[k];
    const auto f=spec.form;
    auto p=pigments[unsigned(spec.dye)];
    if(k>=FirstInvader && k<EndInvader)p=k==180?Pigment{0x411441,0x821258,0xf523bd,0xff7eda}:
        Pigment{0x381321,0x7a1728,0xf32038,0xff8172};
    if(k==28 && phase>1)p.fire=0xff93fb;
    if(k==170)p={0x222137,0x343b57,0x939eb9,0xffbc63};
    if(k==23 && phase==3)p={0x2a213a,0x635577,0xe0cede,0xb888ff};
    if((k==20 || k==29) && phase>1)p.fire=ember;
    districtColors(k,phase,p);
    Clay face(25,25,25),jaw(25,25,25),body(27,29,25);
    Clay hand(k==7?17:11,k==7?31:f==Form::Mantis || f==Form::Locust?21:13,
              f==Form::Spider || f==Form::Mantis || f==Form::Locust?15:11);
    Clay foot(7,11,f==Form::Spider?15:7);
    carve(face,jaw,body,k,p,phase);
    districtMarks(face,body,jaw,k,phase,p);
    crests::kin(face,body,k,p);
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
        // A thin bright perimeter, leaving the interior of the hide dark.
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
    if(f==Form::Plume) {
        Clay air(29,25,5),whorl(17,23,25);
        plumeFlight(air,whorl,k,p,phase);
        model.wings=air.bake(device);model.tail=whorl.bake(device);
    } else {
        if(winged(f) && (k!=25 || phase>1) && (k!=62 || phase>1) && k!=143 && k!=175) {
            Clay air(k==170?33:29,k==170?35:25,k==170?7:5);wing(air,k,p,phase);
            model.wings=air.bake(device);
        }
        if(longTail(f)) {
            Clay whorl(17,23,25);tail(whorl,k,p);
            model.tail=whorl.bake(device);
        }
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
        // Each moving singer has two small froglets beating time behind it.
        Clay row(17,17,25);
        row.bevel(0,-1,-1,5,4,3,p.cloth,2);
        row.bevel(0,1,1,6,4,3,p.metal,2);
        row.bevel(0,3,-1,4,3,2,p.edge);
        row.block(-4,5,1,4,5,1,shadow);
        for(int s:{-1,1}) {
            row.bevel(s*4,2,4,2,2,2,p.cloth);
            row.bevel(s*4,4,4,1,1,1,p.fire);
            row.put(s*4,5,4,shadow);
            row.bevel(s*5,-1,-2,2,3,2,p.metal);
            row.stroke(s*3,1,-1,s*5,4,-4,p.metal);
            row.stroke(s*3,4,-4,s*6,4,-4,p.edge);
        }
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
    paws(hand,foot,k,p,phase);
    if(hasHands(f))model.hands=hand.bake(device);
    if(hasLegs(f))model.feet=foot.bake(device);
    model.hideLeft=model.hideRight=true;
    model.chest=body.bake(device);model.skull=face.bake(device);
    return &model;
}
}
