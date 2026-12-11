#pragma once
// Patch 712 (the player: "you put this beam up, but it just spawns in then falls through the ground and repeats, it
// doesn't stay in place, it doesn't have any glow, and the rune shape in the stone doesn't even light up ... Fix
// the activation effects for all point of interest things that can be activated"): the dungeon's activation
// effects. They used ParticleGlow, which the particle update drops under gravity, so every one of them fell into
// the floor. These are built from Nova's drifting effects (NovaFxIds.h: they keep their own rise), self-lit, with
// a light that swells and fades where the thing stands.
//   Wake   a host packet (TownDepths burst()): something answered here. count is its strength, spread its reach.
//   wake() the client's effect for it: a flash, a ring on the ground, a column of motes that rises and thins.
//   way()  a ring round a stone and a line of motes along the ground toward where it points.
//   idle() a woken thing's steady breath: a mote now and then and a soft light.
#include <cmath>
#include <cstdlib>
#include "cube/GameController.h"
#include "cube/NovaFxIds.h"

namespace cube { namespace standing {
constexpr int Wake=0x57474c31;
using V3=plasma::Vector<3,float>;
using Spot=plasma::Vector<3,Fixed>;
using Tone=plasma::Vector<4,float>;
inline float unit() {return float(rand())/float(RAND_MAX);}
inline float range(float a,float b) {return a+(b-a)*unit();}
inline void speck(GameController &g,int type,const Spot &at,const V3 &offset,const V3 &velocity,const Tone &tone,
                  float size,int lifetime,float lit=2.4f) {
    if(g.m_particles.size()>=4700)return;
    Particle p;p.type=type;p.age=0;
    p.position=at+Spot(Fixed(offset[0]),Fixed(offset[1]),Fixed(offset[2]));p.startPosition=p.position;
    p.velocity=velocity;p.color=Tone(tone[0],tone[1],tone[2],lit);p.size=size;p.lifetime=lifetime;
    p.rotation=V3(0.f,0.f,range(0.f,360.f));p.spin=V3(0.f,0.f,range(-90.f,90.f));
    g.m_particles.push_back(p);
}
inline void light(GameController &g,const Spot &at,const Tone &tone,float radius,int duration) {
    Light l;l.position=at;l.color=V3(tone[0],tone[1],tone[2]);l.radius=radius;l.age=0;l.duration=duration;
    g.m_lights.push_back(l);
}
inline Tone pale(const Tone &t,float k) {return Tone(t[0]+(1.f-t[0])*k,t[1]+(1.f-t[1])*k,t[2]+(1.f-t[2])*k,t[3]);}
inline void wake(GameController &g,const Spot &at,const Tone &tone,int count,float spread) {
    const float strength=(std::min)(1.f,(std::max)(.15f,count/14.f));
    const float reach=(std::min)(3.2f,(std::max)(.35f,spread));
    speck(g,fx::Flash,at,V3(0.f,0.f,.9f),V3(0.f,0.f,0.f),pale(tone,.55f),.45f+.7f*strength,220+int(80.f*strength),2.f);
    speck(g,fx::Shock,at,V3(0.f,0.f,.08f),V3(0.f,0.f,0.f),tone,.9f+reach*1.1f,380+int(160.f*strength));
    if(strength>.5f)speck(g,fx::Shock,at,V3(0.f,0.f,.08f),V3(0.f,0.f,0.f),pale(tone,.5f),.6f+reach*.6f,300);
    const int motes=(std::min)(44,6+count*2);
    for(int i=0;i<motes;++i) {
        const float a=range(0.f,6.2831853f),r=range(0.f,.28f+.22f*reach),h=range(.05f,1.2f+1.3f*strength);
        speck(g,fx::Ember,at,V3(std::cos(a)*r,std::sin(a)*r,h),V3(0.f,0.f,range(.35f,.9f+.8f*strength)),
              i%4==0?pale(tone,.6f):tone,range(.05f,.085f),int(range(700.f,1100.f+700.f*strength)));
    }
    light(g,at+Spot(Fixed(0),Fixed(0),Fixed(1.2f)),tone,4.f+5.f*strength,900+int(900.f*strength));
}
inline void way(GameController &g,const Spot &at,const V3 &toward,const Tone &tone,float height,bool blocked) {
    for(int i=0;i<12;++i) {
        const float a=i*.5235988f;
        speck(g,fx::Ember,at,V3(std::cos(a)*.72f,std::sin(a)*.72f,height),V3(0.f,0.f,.16f),tone,.07f,1250);
    }
    if(!blocked && toward.squaredLength()>.01f)
        for(int i=1;i<=14;++i) {
            const float along=.5f+i*.46f;
            speck(g,fx::Ember,at,V3(toward[0]*along,toward[1]*along,height+.1f*std::sin(along)),
                  V3(toward[0]*.55f,toward[1]*.55f,.05f),i%3==0?pale(tone,.5f):tone,.075f-.002f*i,900+40*i);
        }
    light(g,at+Spot(Fixed(0),Fixed(0),Fixed(height)),tone,5.f,1300);
}
// Called every frame a woken thing is drawn; about three motes a second and a light that never quite goes out.
inline void idle(GameController &g,const Spot &at,const Tone &tone,float height,int milliseconds) {
    const int chance=(std::min)(900,(std::max)(1,milliseconds)*3);
    if(rand()%1000<chance)
        speck(g,fx::Ember,at,V3(range(-.3f,.3f),range(-.3f,.3f),range(.2f,height)),
              V3(range(-.06f,.06f),range(-.06f,.06f),range(.3f,.7f)),tone,.055f,int(range(800.f,1400.f)));
    if(rand()%1000<chance/3)light(g,at+Spot(Fixed(0),Fixed(0),Fixed(height*.6f)),tone,3.6f,1100);
}
} }
