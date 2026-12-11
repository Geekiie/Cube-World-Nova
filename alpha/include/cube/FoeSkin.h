#pragma once
// Patch 712 (the player: "why are they pink all over. That looks terrible. It's nice to have the color contrast, but that
// just looks like you put a filter over the mob. Same for some of the tortoise, same for the mud crocodile, the
// grubs, they don't look properly textured, just a filter over them"): a dungeon beast's accent colour is no longer a
// multiply over its whole body. Its hide alone takes the accent: the hide is the commonest colour family of its
// trunk, and every voxel of that family, on every part of the body, is repainted in the accent's hue at the voxel's
// own brightness (its shadow tones a little deeper and cooler, its lit tones a little warmer). Eyes, teeth, tusks,
// claws, bellies, shell rims and markings keep the colours they were sculpted in, so the creature reads as a kind
// with its own coat, not a tinted copy. The repainted parts are built once per model and accent and kept.
// Client only (Animation.cpp dresses them in; GameControllerRender.cpp chooses the accent).
#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <tuple>
#include "cube/Sprite.h"

namespace cube { namespace foe_skin {
struct Hsv {float h,s,v;};
inline Hsv toHsv(const plasma::Vector<3,unsigned char> &c) {
    const float r=c[0]/255.f,g=c[1]/255.f,b=c[2]/255.f;
    const float mx=(std::max)({r,g,b}),mn=(std::min)({r,g,b}),d=mx-mn;
    Hsv o{0.f,mx>0.f?d/mx:0.f,mx};
    if(d>1e-4f) {
        if(mx==r)o.h=std::fmod((g-b)/d,6.f);
        else if(mx==g)o.h=(b-r)/d+2.f;
        else o.h=(r-g)/d+4.f;
        o.h*=60.f;if(o.h<0.f)o.h+=360.f;
    }
    return o;
}
inline plasma::Vector<3,unsigned char> toRgb(Hsv c) {
    c.h=std::fmod(c.h,360.f);if(c.h<0.f)c.h+=360.f;
    c.s=(std::min)(1.f,(std::max)(0.f,c.s));c.v=(std::min)(1.f,(std::max)(0.f,c.v));
    const float k=c.v*c.s,x=k*(1.f-std::fabs(std::fmod(c.h/60.f,2.f)-1.f)),m=c.v-k;
    float r=0.f,g=0.f,b=0.f;
    switch(int(c.h/60.f)%6){case 0:r=k;g=x;break;case 1:r=x;g=k;break;case 2:g=k;b=x;break;case 3:g=x;b=k;break;case 4:r=x;b=k;break;default:r=k;b=x;break;}
    auto byte=[&](float f){return static_cast<unsigned char>((std::max)(1,(std::min)(255,int(std::lround((f+m)*255.f)))));};
    return plasma::Vector<3,unsigned char>(byte(r),byte(g),byte(b));
}
inline bool solid(const plasma::Vector<3,unsigned char> &c) {
    if(c[0]==0 && c[1]==0 && c[2]==0)return false;
    return !((c[0]==255 && c[1]==0 && c[2]==0) || (c[0]==0 && c[1]==255 && c[2]==0) || (c[0]==0 && c[1]==0 && c[2]==255));   // a joint marker
}
constexpr int Grey=12;
inline int familyOf(const Hsv &c) {return c.s<.17f || c.v<.10f?Grey:(int(c.h/30.f)%12);}
// The hide: the commonest colour family of a part (twelve hues of thirty degrees, and grey). -1: nothing to go by.
inline int hide(Sprite *part) {
    if(!part || !part->m_voxels)return -1;
    static std::map<Sprite*,int> known;
    const auto seen=known.find(part);
    if(seen!=known.end())return seen->second;
    const long long n=1ll*part->sizeX()*part->sizeY()*part->sizeZ();
    if(n<=0 || n>400000)return known[part]=-1;
    int count[13]={};
    for(long long i=0;i<n;++i){const auto &c=part->m_voxels[i];if(solid(c))++count[familyOf(toHsv(c))];}
    int best=-1,most=0;
    for(int f=0;f<13;++f)if(count[f]>most){most=count[f];best=f;}
    return known[part]=best;
}
inline bool ofHide(const Hsv &c,int family) {
    if(family==Grey)return c.s<.22f;
    if(c.s<.13f || c.v<.08f)return false;
    float gap=std::fabs(c.h-(float(family)*30.f+15.f));
    if(gap>180.f)gap=360.f-gap;
    return gap<=34.f;
}
// The accents: FoeContrast.h's ten natural coats (patch 729: hue, saturation, lightness; they were ten saturated
// hues round the wheel).
constexpr float accentHue[10]={95.f,66.f,28.f,14.f,40.f,208.f,30.f,30.f,22.f,42.f};
constexpr float accentSat[10]={.42f,.44f,.50f,.55f,.50f,.20f,.06f,.12f,.46f,.26f};
constexpr float accentValue[10]={.96f,.94f,.88f,.92f,1.04f,.98f,1.06f,.70f,.74f,1.14f};
inline Sprite *skinned(Sprite *base,int accent,int family) {
    if(!base || !base->m_voxels || accent<0 || accent>=10 || family<0)return base;
    const long long n=1ll*base->sizeX()*base->sizeY()*base->sizeZ();
    if(n<=0 || n>400000)return base;
    static std::map<std::tuple<Sprite*,int,int>,std::unique_ptr<Sprite>> made;
    const auto key=std::make_tuple(base,accent,family);
    const auto found=made.find(key);
    if(found!=made.end())return found->second?found->second.get():base;
    std::unique_ptr<plasma::Vector<3,unsigned char>[]> paint(new plasma::Vector<3,unsigned char>[std::size_t(n)]);
    // The hide's middle brightness: tones under it deepen, tones over it warm.
    double sum=0.;long hits=0;
    for(long long i=0;i<n;++i){const auto &c=base->m_voxels[i];if(!solid(c))continue;const Hsv h=toHsv(c);if(ofHide(h,family)){sum+=h.v;++hits;}}
    if(!hits){made[key]=nullptr;return base;}
    const float mid=float(sum/double(hits));
    for(long long i=0;i<n;++i) {
        const auto &c=base->m_voxels[i];
        paint[std::size_t(i)]=c;
        if(!solid(c))continue;
        const Hsv h=toHsv(c);
        if(!ofHide(h,family))continue;
        const float lean=(std::min)(1.f,(std::max)(-1.f,(h.v-mid)*4.f));   // -1 deep shadow .. +1 full light
        Hsv o;
        o.h=accentHue[accent]+(lean<0.f?-8.f:6.f)*std::fabs(lean);
        // Patch 729: at the coat's own saturation (shadows a little richer, lights a little paler) and lightness.
        o.s=(std::min)(.62f,(std::max)(0.f,accentSat[accent]*(.85f+.3f*h.s)-.06f*lean));
        o.v=h.v*accentValue[accent];
        paint[std::size_t(i)]=toRgb(o);
    }
    std::unique_ptr<Sprite> skin(new Sprite(base->m_device,false));
    skin->setVoxels(base->sizeX(),base->sizeY(),base->sizeZ(),paint.get(),base->m_showMarkers);
    Sprite *out=skin.get();
    made[key]=std::move(skin);
    return out;
}
// The body's parts in the accent: the hide is read from the trunk (the head where there is none).
inline void dress(int accent,Sprite *&head,Sprite *&chest,Sprite *&hands,Sprite *&feet,Sprite *&tail,Sprite *&wings,Sprite *&shoulders,
                  bool ownChest,bool ownHands,bool ownFeet) {
    const int family=hide(ownChest && chest?chest:head);
    if(family<0)return;
    head=skinned(head,accent,family);
    if(ownChest)chest=skinned(chest,accent,family);
    if(ownHands)hands=skinned(hands,accent,family);
    if(ownFeet)feet=skinned(feet,accent,family);
    tail=skinned(tail,accent,family);
    wings=skinned(wings,accent,family);
    shoulders=skinned(shoulders,accent,family);
}
} }
