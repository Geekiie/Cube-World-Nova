#pragma once
// Body-local effects. X/Y units are a shoulder width, Z is a body height.
// Animation comes from the attack or buff clock, independent of movement.
#include "cube/ElementArtIds.h"
#include "cube/SkillTree.h"
#include <algorithm>
#include <cmath>
namespace cube::ability_forms {
using Ink=unsigned;
constexpr Ink ivory=0xffedc0, steel=0x95b6cf, amber=0xf9aa49, jade=0x4fa465, dusk=0x6d559f;
template<class Brush>
bool status(int type, int origin, float fraction, int left, float t, Brush &paint)
{
    using namespace skill_tree;
    const float end=std::clamp(left*.0033f,0.f,1.f);
    if(left<=0)return true;
    if(type==BuffManashield) {
        if(origin==element_arts::GraniteSkin) {
            // Six interlocked stones settle onto the ribs. A stepped shoulder
            // ridge and quartz inlays survive until the outer slabs break.
            const float q=std::clamp((8000-left)/430.f,0.f,1.f);
            const float rise=(1.f-q)*(1.f-q);
            for(float s:{-1.f,1.f}) {
                for(int j=0;j<3;++j) {
                    if(j==2 && fraction<.35f)continue;
                    const float x=s*(.18f+.07f*j+.28f*rise);
                    const float z=-.18f+.126f*j-rise*(.23f+.12f*j)-.20f*(1-end);
                    const float y=j==1?.255f:.225f;
                    const float angle=s*(5.f+rise*26.f);
                    const float w=(.41f-.045f*j)*end;
                    paint(x,y,z,w,.22f,.064f,angle,0,j==0?0x544f54:0x786f69);
                    paint(x,y+.015f,z+.041f,w*.83f,.242f,.036f,angle,0,j==1?0xa6998c:0x93867c);
                    paint(x,-y,z,w,.19f,.093f,angle,0,j==1?0x827870:0x615d60);
                    if(j==1 && fraction>.53f)paint(x,y+.138f,z+.024f,.083f,.021f,.02f,angle,-18*s,0xe5d1aa);
                }
                const float shoulder=s*(.47f+rise*.25f),up=.107f-.55f*rise;
                paint(shoulder,0,up,.32f*end,.53f,.108f,s*8,s*12,0x524e50);
                paint(shoulder,-.04f,up+.058f,.28f*end,.39f,.054f,s*8,s*9,0xa49885);
                if(fraction>.72f)paint(shoulder+.065f*s,-.04f,up+.087f,.10f*end,.24f,.034f,0,16*s,0xd0c1a7);
            }
            return true;
        }
        if(origin==tid(TkBubbleWard)) {
            // Several tilted arcs of a bubble surface, with a moving glint.
            for(int k=0;k<20;++k) {
                const float a=k*.314159f+t*.55f,b=.18f*std::sin(t*1.5f+a*2);
                const float r=.83f*(1.f-b*b)*end;
                paint(r*std::cos(a),r*std::sin(a),b,.038f,.126f,.02f,57.296f*a,0,k%5?0x65cfdb:0xe1fff5);
                if(k%4==0)paint(.54f*std::cos(a),.54f*std::sin(a),.36f+.06f*std::cos(a),.079f,.079f,.032f,0,0,0xb2f7f0);
            }
            return true;
        }
        if(origin==tid(TkRuneWard)) {
            // Counterturning interlocked seals at the hips.
            for(float s:{-1.f,1.f})for(int k=0;k<4;++k) {
                const float a=k*1.5707963f+t*s;
                const float z=.1f*std::sin(t*2.f);
                paint(.72f*s+.20f*std::cos(a),0,z+.10f*std::sin(a),.055f,.055f,.12f*end,0,-57.296f*a,0x73ddd4);
                paint(.72f*s+.12f*std::cos(a),0,z+.06f*std::sin(a),.05f,.06f,.038f,0,0,ivory);
            }
            return true;
        }
        if(origin==tid(TkUltGrasp)) {
            for(float s:{-1.f,1.f})for(int k=0;k<4;++k) {
                const float b=.075f*std::cos(t*2+k*.65f);
                paint((.62f+b)*s,-.32f+.21f*k,-.08f,.144f,.15f,.30f*end,0,-16*s,0x976a49);
                paint((.61f+b)*s,-.32f+.21f*k,.103f,.105f,.16f,.12f*end,0,26*s,0xeaba67);
            }
            return true;
        }
        if(isTechnique(origin)) {
            // Passive protection, granted in addition to a technique's own tell.
            for(int k=0;k<5;++k) {
                float a=1.256637f*k;
                paint(.61f*std::cos(a),.61f*std::sin(a),-.20f+.035f*std::cos(t*3),.08f,.22f,.067f*end,57.296f*a,0,0xb3a780);
            }
            return true;
        }
        return false; // Native Mana Shield
    }
    if(type==BuffInstantShoot || type==BuffGuaranteedCritical) {
        for(float s:{-1.f,1.f}) {
            if(type==BuffInstantShoot) {
                for(int k=0;k<3;++k) {
                    float y=std::fmod(t+k*.31f,1.f)-.60f;
                    paint(s*(.53f+.09f*k),y,-.08f*k,.036f,.24f,.024f,0,0,0x9beed4);
                    paint(s*(.53f+.09f*k),y+.14f,-.08f*k,.074f,.065f,.04f,45,0,ivory);
                }
            } else {
                const float x=s*(.52f+.075f*std::cos(t*4));
                paint(x,.24f,.13f,.082f,.072f,.16f,0,31*s,dusk);
                paint(x-s*.069f,.24f,.20f,.056f,.072f,.081f,0,-34*s,0xe9cdff);
            }
        }
        return true;
    }
    if(type==BuffWarFrenzy || type==BuffTempoBoost || type==BuffBulwark) {
        for(float s:{-1.f,1.f})for(int k=0;k<3;++k) {
            if(type==BuffWarFrenzy) {
                const float f=std::fmod(t*1.9f+k*.31f,1.f);
                paint((.48f+.13f*f)*s,-.16f*k,-.24f+.52f*f,.09f*(1-f),.068f,.10f,0,-14*s,k==2?amber:0xde5035);
            } else if(type==BuffTempoBoost) {
                const float f=std::fmod(t*2.f+.30f*k,1.f);
                paint(s*(.35f+.08f*k),-.15f-f*.74f,-.35f+.055f*k,.058f,.19f,.025f*(1-f),s*9,0,0xb4ead5);
            } else {
                paint(s*(.20f+.14f*k),.37f-.105f*k,-.155f,.105f,.06f,.096f*end,-s*25,0,k==0?amber:steel);
            }
        }
        return true;
    }
    return false;
}

// Short accents for the active class actions. The original weapon sprites,
// projectiles and bind target poses remain responsible for contact.
template<class Brush>
void cast(int id,float q,float clock,Brush &paint)
{
    const float e=std::sin(q*3.14159f);
    const float f=1.f-(1.f-q)*(1.f-q);
    switch(id) {
    case AbilitySalvo:
        for(int k=-2;k<=2;++k)
            paint(k*.29f,q*.54f+.45f-std::abs(k)*.085f,.02f,.042f,.25f,.018f,-11.f*k,0,steel);
        break;
    case AbilitySmash:
        for(int k=0;k<9;++k) {
            const float a=k*.37f;
            paint(std::cos(a)*f*1.6f,std::sin(a)*f*1.6f,-.45f+e*.081f,.09f+.15f*e,.122f,.052f*e,57.f*a,a*40,0xb59470);
        }
        break;
    case AbilityCyclone:
        for(int k=0;k<13;++k) {
            const float a=clock*13.f-k*.25f;
            paint(std::cos(a)*1.22f,std::sin(a)*1.22f,.18f-.03f*k,.055f,.30f,.054f-.004f*k,57.296f*a,0,k<2?ivory:steel);
        }
        break;
    case AbilityRockFist:
        for(int j=0;j<6;++j)
            paint(-.48f+.139f*(j%3),.22f+f*.83f,-.1f+.095f*(j/3),.145f,.31f*e,.093f,0,0,j<3?0x74624e:0xbda084);
        break;
    case AbilityHeroicShout:
        for(int k=-5;k<=5;++k)
            paint(std::sin(k*.22f)*1.9f*f,std::cos(k*.22f)*1.9f*f,.21f+.05f*std::cos(k*1.4f),.24f*e,.046f,.12f*e,-k*12.6f,0,amber);
        break;
    case AbilityRangerKick:
        for(int j=0;j<7;++j)
            paint(.24f-j*.058f,.45f+.78f*f,-.35f+.044f*j,.128f,.092f,.045f*e,0,-28.f,ivory);
        break;
    case AbilityRetreat:
        for(int i=-1;i<=1;i+=2)for(int j=0;j<4;++j)
            paint(i*(.29f+.11f*j),j*.19f+f,-.43f+.09f*e,.14f,.23f,.041f*e,-i*28.f,0,0xd3b796);
        break;
    case AbilityAim:
        for(float s:{-1.f,1.f}) {
            paint(s*(.37f-.23f*f),.81f,.08f,.022f,.15f,.105f,0,0,ivory);
            paint(s*(.32f-.23f*f),.81f,.137f,.116f,.13f,.016f,0,0,amber);
        }
        break;
    case AbilityTeleport:
        for(int k=-3;k<=3;++k) {
            const float y=.3f*std::sin(float(k));
            paint(k*.24f*(1.f-.61f*e),y,(q-.5f)*.4f,.045f,.052f,(.36f+.26f*std::cos(k*2.f))*e,0,0,k%2?0xac93ed:0xe6deff);
        }
        break;
    case AbilityHealingStream:
        for(int i=0;i<9;++i) {
            float a=std::fmod(i/9.f+clock,1.f);
            paint(.25f*std::cos(13.f*a),a*.99f+.36f,.04f+.21f*std::sin(a*3.14f),.092f,.13f,.043f,0,0,i%3?0x76dad3:0xc2ffe4);
        }
        break;
    case AbilityShuriken:
        for(int i=0;i<4;++i) {
            const float a=i*1.570796f+q*10;
            paint(.16f*std::cos(a),.46f+.66f*q,.08f+.08f*std::sin(a),.185f,.052f,.036f,0,-57.296f*a+28,steel);
        }
        break;
    case AbilityAssassinate:
        for(float s:{-1.f,1.f})
            paint(.72f*s*(1.f-2.f*q),.67f,.12f-.31f*q,.049f,.08f,.48f*e,0,s*49,0xac80ce);
        break;
    case AbilityIntercept:
        for(int k=-1;k<=1;++k)
            paint(k*.45f,-.25f-q*.35f,-.17f+.08f*k,.072f,(1.f-.18f*std::abs(k))*e,.028f,0,0,0xd7b1f0);
        break;
    case AbilityEntangle:
        for(int k=0;k<7;++k)
            paint(.28f*std::sin(k*1.4f),.54f+.08f*k,-.45f+.081f*k*f,.108f,.079f,.075f*e,42,24,jade);
        break;
    case AbilityShadowBind:
        for(int k=0;k<5;++k)
            paint(.22f*std::cos(k*3.14f),.27f+.16f*k,-.05f,.054f,.082f,(.35f-.05f*k)*e,0,k%2?28.f:-28.f,dusk);
        break;
    case AbilityArcaneBind:
        for(int k=0;k<6;++k) {
            const float a=1.0472f*k+q*4;
            paint(.44f*std::cos(a),.62f,.18f*std::sin(a),.156f*e,.07f,.06f,0,-57.296f*a,0x78beff);
        }
        break;
    case AbilityCamouflage:
        for(int k=0;k<8;++k) {
            float a=k*.785f+q*1.54f;
            paint(.67f*std::cos(a),.67f*std::sin(a),.3f-q*.71f,.172f*e,.062f,.04f,57.296f*a,61.f*k,jade);
        }
        break;
    default:break; // Mana Shield, Bulwark, Fire Explosion and the timed boons keep their own displays.
    }
}
}
