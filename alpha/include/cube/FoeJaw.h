#pragma once
// Patch 712 (the player: "I fought a crocodile and it was really underwhelming. He only did 1 attack, and it was just a
// lunge jump. Why doesn't he have a bite attack? You should give him an actual animation where he opens his mouth
// and bites you. It's like the enemies biggest characteristic."): a crocodile's head opens. The head model is cut
// once along its snout into the skull and the lower jaw (the snout is the forward third of the head; the cut runs
// through the middle of its height, back to a hinge under the eyes), the cut faces painted as a mouth with teeth
// along the rim. While the beast bites, Animation.cpp draws the two parts, the jaw swung down about the hinge; at
// every other time the head is the one model it always was. Built once per head model (a repainted hide included).
#include <map>
#include <memory>
#include "cube/FoeSkin.h"
#include "cube/Sprite.h"

namespace cube { namespace foe_jaw {
struct Jaws {
    std::unique_ptr<Sprite> skull, jaw;
    float hingeY = 0.f, hingeZ = 0.f;   // in the head's voxels
};
inline const Jaws *of(Sprite *head) {
    if(!head || !head->m_voxels)return nullptr;
    static std::map<Sprite*,std::unique_ptr<Jaws>> made;
    const auto found=made.find(head);
    if(found!=made.end())return found->second.get();
    std::unique_ptr<Jaws> &kept=made[head];
    const int sx=head->sizeX(),sy=head->sizeY(),sz=head->sizeZ();
    const long long n=1ll*sx*sy*sz;
    if(sx<3 || sy<6 || sz<3 || n>400000)return nullptr;
    auto index=[&](int x,int y,int z){return std::size_t((z*sy+y)*sx+x);};
    auto full=[&](int x,int y,int z){
        return x>=0 && y>=0 && z>=0 && x<sx && y<sy && z<sz && foe_skin::solid(head->m_voxels[index(x,y,z)]);
    };
    int y0=sy,y1=-1;
    for(int z=0;z<sz;++z)for(int y=0;y<sy;++y)for(int x=0;x<sx;++x)if(full(x,y,z)){y0=(std::min)(y0,y);y1=(std::max)(y1,y);}
    const int length=y1-y0+1;
    if(length<6)return nullptr;
    // The snout's layers: those of the forward third that hold a fair share of its widest one (a horn or a
    // crest over it is not the snout).
    const int snout=y1-(length-1)/3;
    std::unique_ptr<int[]> layer(new int[std::size_t(sz)]());
    int widest=0,at=-1;
    for(int z=0;z<sz;++z) {
        for(int y=snout;y<=y1;++y)for(int x=0;x<sx;++x)if(full(x,y,z))++layer[std::size_t(z)];
        if(layer[std::size_t(z)]>widest){widest=layer[std::size_t(z)];at=z;}
    }
    if(at<0)return nullptr;
    int s0=at,s1=at;
    while(s0>0 && layer[std::size_t(s0-1)]*20>=widest*7)--s0;
    while(s1+1<sz && layer[std::size_t(s1+1)]*20>=widest*7)++s1;
    const int thick=s1-s0+1;
    if(thick<2)return nullptr;
    const int cut=s0+(std::max)(1,thick/2);            // the jaw is every layer under this one
    const int hinge=y0+(length*42+50)/100;
    std::unique_ptr<plasma::Vector<3,unsigned char>[]> upper(new plasma::Vector<3,unsigned char>[std::size_t(n)]);
    std::unique_ptr<plasma::Vector<3,unsigned char>[]> lower(new plasma::Vector<3,unsigned char>[std::size_t(n)]);
    const plasma::Vector<3,unsigned char> none(0,0,0),gum(150,38,46),palate(118,28,40),tongue(214,104,112),tooth(240,236,218);
    long jawCount=0;
    for(int z=0;z<sz;++z)for(int y=0;y<sy;++y)for(int x=0;x<sx;++x) {
        const std::size_t i=index(x,y,z);
        const auto &c=head->m_voxels[i];
        const bool ofJaw=y>=hinge && z<cut;
        upper[i]=ofJaw?none:c;
        lower[i]=ofJaw?c:none;
        if(ofJaw && foe_skin::solid(c))++jawCount;
    }
    if(jawCount<6)return nullptr;
    // The mouth: the jaw's top layer and the skull's layer over it, row by row from the hinge to the snout's tip.
    for(int y=hinge;y<=y1;++y) {
        for(int side=0;side<2;++side) {
            const int z=side?cut:cut-1;
            auto *part=side?upper.get():lower.get();
            int first=-1,last=-1;
            for(int x=0;x<sx;++x)if(full(x,y,z)){if(first<0)first=x;last=x;}
            if(first<0)continue;
            for(int x=first;x<=last;++x) {
                const std::size_t i=index(x,y,z);
                const bool rim=x==first || x==last || !full(x,y+1,z);
                if(rim) {
                    if(!full(x,y,z))continue;
                    if(((x+y)&1)==side)part[i]=tooth;
                    continue;
                }
                const int middle=(first+last)/2;
                part[i]=side?palate:(std::abs(x-middle)<=((last-first)>=6?1:0) && y<y1-1?tongue:gum);
            }
        }
    }
    // The throat behind the hinge, seen when the jaw drops.
    if(hinge>0)for(int z=0;z<cut;++z)for(int x=0;x<sx;++x)
        if(full(x,hinge-1,z) && full(x-1,hinge-1,z) && full(x+1,hinge-1,z) && full(x,hinge-1,z-1))upper[index(x,hinge-1,z)]=palate;
    kept.reset(new Jaws);
    kept->skull.reset(new Sprite(head->m_device,false));
    kept->skull->setVoxels(sx,sy,sz,upper.get(),head->m_showMarkers);
    kept->jaw.reset(new Sprite(head->m_device,false));
    kept->jaw->setVoxels(sx,sy,sz,lower.get(),head->m_showMarkers);
    kept->hingeY=float(hinge);
    kept->hingeZ=float(cut);
    return kept.get();
}
// How far the mouth is open, in degrees, at a time in a bite of the given wind-up and strike: it gapes through the
// wind-up, holds, and snaps shut in the strike's first quarter.
inline float gape(int time,int windup,int strike) {
    if(time<0 || windup<=0)return 0.f;
    if(time<windup) {
        float u=float(time)/(float(windup)*.6f);
        if(u>1.f)u=1.f;
        return 46.f*u*u*(3.f-2.f*u);
    }
    const int snap=(std::max)(40,strike/4);
    if(time<windup+snap)return 46.f*(1.f-float(time-windup)/float(snap));
    return 0.f;
}
} }
