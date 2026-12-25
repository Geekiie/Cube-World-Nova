#pragma once
#include "cube/AttackMotion.h"
#include "cube/WollayJourneyRules.h"

namespace cube::attack_motion {
using V = plasma::Vector<3,float>;
// Sample the replicated Journey cue instead of a normal attack's clock. Windup
// parks at the loaded pose. The release runs from there through the same arc.
inline Profile journeyProfile(int art, bool preparing, int elapsed, int duration, int &clock)
{
    using A = Action;
    A action;
    switch (art) {
    case journey::SwordBeam: action=A::Sweep; break;
    case journey::AwakenedWave: action=A::LowCut; break;
    case journey::HolyHammer: action=A::Chop; break;
    case journey::ThrownSpear: action=A::Pitch; break;
    case journey::EarthPillar: action=A::Lift; break;
    case journey::CometShot: action=A::Draw; break;
    case journey::GreatOrb: action=A::Orb; break;
    case journey::SpiritArt: action=A::Chop; break;
    case journey::ConcordCross: action=A::Cross; break;
    case journey::ConcordCircle: action=A::Orbit; break;
    case journey::ConcordSkyfall: action=A::Drop; break;
    case journey::ConcordRiposte: action=A::Stab; break;
    default: return {};
    }
    const int release=art==journey::HolyHammer ? 224 : 128;
    const int loaded=int(release*.47f);
    clock=preparing ? loaded*std::clamp(elapsed,0,280)/280 : loaded+elapsed;
    return {action,Accent::Steel,release,loaded+(std::max)(duration,190)};
}

struct Pose {
    V right{5,3,0}, left{-5,3,0}, wrist{0,0,0}, off{0,0,0};
    float weight=0, twist=0, turn=0, lean=0, dip=0, stride=0, lift=0, bank=0;
    bool trail=false, arrow=false, grip=false;
};

// Wand strokes follow the actual anticipation and recovery clocks, including
// haste. Draw back into a shallow arc, cast from its leading edge and let the
// wrist travel past contact, returning to ready ahead of the next downbeat.
inline Pose wand(int ms,int windup,int duration,bool stone,bool spark)
{
    Pose p;
    if(ms<0 || ms>=duration) return p;
    auto ease=[](float x){ x=std::clamp(x,0.f,1.f);return x*x*(3.f-2.f*x); };
    const float load=float(ms)/(std::max)(1,windup);
    const float recover=float(ms-windup)/(std::max)(1,duration-windup);
    const float cast=ease((load-(spark?.72f:.54f))/(spark?.28f:.46f));
    const float curl=std::sin(3.141593f*cast);
    const float through=std::sin(3.141593f*ease(recover));
    p.weight=ease(load*2.6f)*(1.f-ease((recover-.06f)/.94f));
    p.right=V(5.9f-3.3f*cast,1.9f+7.5f*cast-1.2f*through,
              (stone?-.9f:4.5f)+(stone?4.5f:-1.2f)*cast+1.7f*curl+.8f*through);
    p.left=V(-3.f-3.f*cast,5.f-2.8f*cast,stone?1.f+3.f*curl:3.f-1.1f*cast);
    p.wrist=V(10.f-89.f*cast-10.f*through,-29.f+22.f*cast,-27.f+24.f*cast);
    p.off=V(-36.f+18.f*curl,-17.f,24.f+28.f*cast);
    p.twist=-26.f+52.f*cast+8.f*through;
    p.dip=stone?-1.8f*(1.f-cast)-.7f*through:-.42f*curl;
    p.bank=(stone?6.f:3.f)*(2.f*cast-1.f);
    p.lean=7.f-(stone?18.f:13.f)*cast+4.f*through;
    return p;
}

// +Y is forward, +Z is up. Positions are detached glove centres in Alpha model units.
// Angles are in degrees. Only the whole figure can rotate through multiple revolutions.
inline Pose sample(Profile m, int ms, bool twoHands, bool bowRight, bool crossbow, int art=0)
{
    using A = Action;
    Pose p;
    if (!m || ms < 0 || ms >= m.length) return p;
    auto ramp = [](float x) { x = std::clamp(x,0.f,1.f); return x*x*(3.f-2.f*x); };
    const float last = float(m.release + (m.beats-1)*m.period);
    const float lead = (std::min)(m.release*.53f, 205.f);
    const float age = float(ms);
    const int beat = m.period ? std::clamp(int((age-m.release+.5f*m.period)/m.period),0,m.beats-1) : 0;
    const float delta = age - float(m.release + beat*m.period);
    const float side = beat%2 ? -1.f : 1.f;
    const float load = ramp(age/(m.release-lead));
    const float out = ramp((age-last-40.f)/(m.length-last-40.f));
    // Between repeated strokes the wrists must come back to the next cock,
    // rather than jumping there as the nearest beat changes.
    const float hit = 1.f-ramp(std::fabs(delta)/(m.period ? .47f*m.period : 145.f));
    const float k = m.beats>1 ? hit : ramp((delta+lead)/(lead+65.f));
    const float swing = 2.f*k-1.f;
    const float reach = std::sin(3.141593f*k);
    const float t = age/m.length;
    const float phase = 6.2831853f*t;
    p.weight = load*(1.f-out);
    p.lean = 5.f-15.f*k;
    p.dip = -.6f*hit;
    p.stride = .38f+.52f*hit;
    p.left = V(-5.f,4.f,2.f);
    p.off = V(-35.f,0.f,20.f);
    auto both = [&](float x,float y,float z,float angle) {
        p.right = V(x,y,z); p.left = V(-x,y,z);
        p.wrist = V(angle,0,-18); p.off = V(angle,0,18);
    };
    switch (m.action) {
    case A::Chop: case A::Leap: {
        const bool leap=m.action==A::Leap;
        p.right=V(1.8f,3.f+5.6f*reach+2.f*k,9.f-13.f*k);
        p.wrist=V(39.f-166.f*k,7.f,0.f);
        p.left=V(-6.f,2.f-4.f*k,4.f-6.f*k);
        p.twist=-18.f+26.f*k;
        p.lean=14.f-35.f*k;
        p.dip=-2.f*k;
        p.lift=leap ? 3.5f*(1.f-k) : 1.2f*(1.f-k);
        p.trail=true; p.grip=twoHands;
        break;
    }
    case A::Sweep: case A::LowCut: {
        const bool low=m.action==A::LowCut;
        // Y is the edge of the iron sword. Turn that edge into the
        // horizontal arc, with the foot and hip arriving ahead of the hilt.
        const float sweep=ramp(.5f+delta/(low?300.f:390.f));
        const float hip=ramp(.5f+(delta+48.f)/(low?375.f:460.f));
        const float step=ramp(.5f+(delta+86.f)/390.f);
        const float arc=std::sin(3.141593f*sweep);
        const bool rune=m.accent==Accent::Rune;
        const float sideCut=low||rune?1.f:-1.f;
        p.right=V(sideCut*(6.f-12.f*sweep),3.2f+5.6f*arc,
            low?-2.4f+.65f*arc:rune?3.f-3.f*sweep:-2.2f+8.f*sweep);
        p.wrist=V(0,low?94.f:rune?84.f:105.f-36.f*sweep,
                  90.f+sideCut*((sweep-.5f)*(low?92.f:126.f)-11.f));
        p.left=V(-6.f,2.f-3.f*hip,3.f);
        p.twist=sideCut*(hip-.5f)*(low?62.f:78.f);
        p.turn=sideCut*(hip-.5f)*29.f;
        p.lean=low?-4.f:-6.f+8.f*sweep;
        p.dip=low?-2.5f+.6f*sweep:-2.1f+2.45f*hip;
        p.bank=sideCut*(low?4.f:9.f)*(2*hip-1);
        p.stride=sideCut*(2.f*step-.9f);
        p.lift=1.8f*std::sin(3.141593f*step);
        p.trail=true; p.grip=twoHands;
        break;
    }
    case A::Rush:
        if(m.accent==Accent::Steel) {
            const float go=ramp((age-ChargeStart+55.f)/145.f);
            const float run=chargeFraction(ms),foot=std::sin(run*15.708f);
            p.right=V(4.f-3.f*hit,3.f+6.f*hit,2.f+hit);
            p.wrist=V(-28.f-38.f*go-11.f*hit,29.f*(1-hit),-12.f);
            p.left=V(-4.f,7.f+4.f*go,3.f);
            p.twist=-38.f+45.f*hit;p.lean=-9.f-16.f*go+11.f*hit;
            p.stride=-.85f+go*(.85f+1.35f*foot)+.9f*hit;
            p.lift=2.4f*std::abs(foot);p.dip=-2.4f+.65f*std::abs(foot);
            p.grip=twoHands;p.trail=go>.5f;
            break;
        }
        [[fallthrough]];
    case A::Stab: case A::Bash: {
        const bool bash=m.action==A::Bash;
        const float drive=m.action==A::Rush ? k : hit;
        p.right=V(6.f-4.7f*drive,-2.f+16.f*drive,3.f+1.2f*drive);
        p.wrist=V(-43.f-46.f*drive,8.f,-20.f+21.f*drive);
        p.left=V(-4.f-2.f*drive,5.f-7.f*drive,3.f);
        p.twist=-37.f+73.f*drive; p.lean=6.f-31.f*drive;
        p.stride=1.38f*drive; p.dip=-1.5f; p.grip=twoHands && !bash;
        if (bash) {
            p.left=V(-4.f+2.f*drive,4.f+7.5f*drive,2.f);
            p.off=V(0,0,90); p.right=V(5.f,-2.f,1.f);
            p.wrist=V(-18,0,-42); p.twist*=-1.f; p.stride*=-1.f;
        }
        p.trail=!bash;
        break;
    }
    case A::Flurry: case A::Bolt: {
        const bool blade=m.action==A::Flurry || m.accent==Accent::Steel;
        both(4.3f,2.7f,3.f,blade ? -85.f : -25.f);
        V &hand=side>0 ? p.right : p.left;
        hand+=V(-2.7f*side,8.1f,blade ? -1.f : 1.6f)*hit;
        (side>0 ? p.wrist : p.off)[0]-=(blade ? 5.f : 60.f)*hit;
        p.twist=side*30.f*hit; p.lean=-12.f*hit;
        p.dip=blade ? -1.25f : -.3f; p.trail=blade;
        break;
    }
    case A::Spin: {
        const float turns=float(m.beats)*.5f;
        const float travel=std::clamp((age-m.release*.48f)/(last+.46f*m.period-m.release*.48f),0.f,1.f);
        p.turn=360.f*turns*travel;
        const float weave=std::sin(3.141593f*(age-m.release)/m.period);
        both(8.f,2.f,1.f,-90.f);
        p.right[2]+=2.7f*weave; p.left[2]-=2.7f*weave;
        p.wrist=V(0,90,18); p.off=V(0,90,162);
        p.bank=6.f*weave; p.lean=-6.f; p.dip=-1.f; p.stride=.25f;
        p.trail=true; p.grip=twoHands;
        break;
    }
    case A::Cross: case A::Scatter: {
        const bool cut=m.action==A::Cross;
        both(-2.7f+10.6f*k,5.2f+3.f*reach,cut ? 3.f-3.f*k : 1.f,-84.f);
        p.left[2]-=2.5f*(1.f-k); p.right[2]+=2.5f*(1.f-k);
        p.wrist[2]=-69.f*swing; p.off[2]=69.f*swing;
        if(cut){p.wrist=V(0,98,90.f-69.f*swing);p.off=V(0,82,90.f+69.f*swing);}
        p.lean=7.f-21.f*k; p.dip=-1.1f; p.trail=cut;
        break;
    }
    case A::Draw: case A::Volley: case A::Strafe: case A::Recoil: {
        const float mirror=bowRight ? 1.f : -1.f;
        const float high=m.action==A::Volley ? 1.f : 0.f;
        // Keep tension until the arrow is released. Draw the next one
        // between beats, and let the bow arm settle after the final shot.
        const float pull=m.beats>1 ? 1.f-ramp(delta/75.f)*(1-ramp((delta-75.f)/45.f)):
            ramp(age/(m.release*.80f))*(1.f-ramp(delta/95.f));
        const float sweep=m.action==A::Strafe ? (m.beats>1 ? t*2.f-1.f : swing) : 0.f;
        const float distance=crossbow ? 7.f : 9.6f;
        p.twist=mirror*(45.f+13.f*pull);
        p.turn=36.f*sweep;
        p.lean=high*(10.f+18.f*pull)+hit*4.f;
        p.bank=m.action==A::Recoil ? -24.f*hit : -6.f*mirror;
        p.lift=m.action==A::Recoil ? 3.2f*hit : 0.f;
        p.stride=-mirror*.8f;
        // Mirrored weapon and string hands. The shaft leaves at the release, never on recovery.
        (bowRight ? p.right : p.left)=V(mirror*(distance-hit),5.7f,2.f+4.f*high+hit);
        (bowRight ? p.left : p.right)=V(mirror*(2.8f-pull*(crossbow ? 1.f : 4.4f)),3.6f,2.6f);
        (bowRight ? p.wrist : p.off)=V(12.f*hit,crossbow ? -90.f : -10.f,-mirror*58.f);
        (bowRight ? p.off : p.wrist)=V(0.f,0.f,-mirror*58.f);
        p.arrow=delta<0.f && !crossbow;
        break;
    }
    case A::Pitch: case A::Falcon: {
        const bool bird=m.action==A::Falcon;
        p.right=V(5.f-3.f*k,-3.f+12.f*k,bird ? 3.f+5.f*k : 8.f-7.f*k);
        p.wrist=V(35.f-123.f*k,0,-15);
        p.left=V(-5.f,7.f-9.f*k,3.f-4.f*k);
        p.twist=-41.f+73.f*k;
        p.lean=bird ? 8.f : 12.f-28.f*k;
        break;
    }
    case A::Stamp:
        p.lift=5.f*(1.f-k); p.dip=-2.5f*k; p.stride=k;
        both(5.7f,4.f+3.f*k,5.6f-9.f*k,10.f-92.f*k);
        p.lean=10.f-28.f*k; p.twist=22.f-35.f*k;
        break;
    case A::Guard:
        both(6.5f-3.f*k,3.f+4.8f*k,5.f-3.8f*k,-18.f);
        p.off[2]=90.f; p.dip=-1.6f; p.stride=-.8f; p.lean=-8.f;
        break;
    case A::Open: case A::Clap: case A::Shout: {
        const bool clap=m.action==A::Clap;
        const float open=clap ? 1.f-hit : k;
        both(1.5f+6.9f*open,7.f-4.f*open,2.f+open*(m.action==A::Shout ? 5.f : 1.f),-52.f);
        p.dip=-1.6f*(1.f-open); p.lean=clap ? -12.f*hit : 15.f*open;
        break;
    }
    case A::Lift: case A::Drop: {
        const float up=m.action==A::Lift ? k : 1.f-k;
        both(4.f+1.5f*up,5.f+2.8f*reach,-3.5f+12.5f*up,-78.f+102.f*up);
        p.lean=-18.f+32.f*up; p.dip=-2.2f*(1.f-up);
        p.right[2]+=1.f; p.left[2]-=1.f;
        break;
    }
    case A::Pull: case A::Push: case A::Orb: case A::Breath: {
        const float extend=m.action==A::Pull ? 1.f-k : m.action==A::Breath ? .76f+.24f*hit : k;
        const float gap=m.action==A::Orb ? 2.2f+2.f*extend : 3.f+2.8f*extend;
        both(gap,3.4f+6.4f*extend,2.2f+1.6f*reach,-15.f-64.f*extend);
        p.lean=11.f-27.f*extend; p.dip=-.9f;
        if (m.action==A::Breath) { p.turn=20.f*std::sin(phase); p.lean=-14.f; }
        break;
    }
    case A::Orbit: case A::Seal: {
        const float radius=m.action==A::Seal ? 1.f-k : 1.f;
        const float a=phase*1.4f;
        both(2.f+radius*(3.8f+1.6f*std::cos(a)),6.f+2.f*k,2.5f,-55.f);
        p.right[2]+=4.f*std::sin(a)*radius; p.left[2]-=4.f*std::sin(a)*radius;
        p.twist=24.f*std::cos(a)*radius; p.lean=-9.f*k;
        if(m.action==A::Orbit) {
            if(m.accent==Accent::Water) { // low spiral, pulling toward the eye
                p.right=V(7.f*std::cos(a),5+3*std::sin(a),-2+6*k);
                p.left=V(-4,8-5*k,3+3*k);p.dip=-2*(1-k);p.bank=12*std::cos(a);
            } else if(m.accent==Accent::Ember) {
                both(2+6*k,4,7-8*k,-52);p.turn=65*swing;p.stride=1.2f*swing;
            } else if(m.accent==Accent::Spark) {
                both(2+4*k,5,8-11*k,20-100*k);p.dip=-2.4f*k;p.lift=3*(1-k);
            } else if(m.accent==Accent::Arcane) {
                both(8-6*k,6+4*k,5, -35);p.dip=-2*k;p.lean=16-28*k;
            }
        }
        break;
    }
    case A::Sky:
        p.right=V(2.f,3.f,9.f-3.6f*hit); p.wrist=V(20.f-90.f*hit,0,0);
        p.left=V(-5.f,6.f,2.f+3.f*hit); p.twist=-25.f+37.f*hit; p.lean=12.f-18.f*hit;
        break;
    default: break;
    }
    // Give the schools a second, independent motion in the free hand and
    // feet. The release markers still come from the gameplay profiles. Each
    // art loads, crosses its contact pose and recoils on the same clock.
    using namespace skill_tree;
    const float snap=ramp((delta+92.f)/102.f);
    const float spring=std::sin(3.141593f*ramp((delta+12.f)/285.f));
    switch(art) {
    case tid(TkUltMountain):
        both(6.f-2.5f*reach,6.f+2.f*reach,-4.f+13.f*k,-89.f+118.f*k);
        p.stride=.6f+.54f*reach; p.dip=-2.5f*(1.f-k); p.lean=-17.f+41.f*k;
        p.wrist[1]=38.f*reach; p.off[1]=-38.f*reach;
        break;
    case tid(TkUltTitanFist):
        p.grip=false; p.trail=false; p.right=V(2.f,5.f,9.f-13.f*snap);
        p.left=V(-7.f,6.f-4.f*snap,3.f); p.lean=8.f-29.f*snap; p.dip=-2.3f*hit;
        break;
    case tid(TkUltStormCrown):
        both(3.f+3.f*reach,5.f,2.f+8.f*k,-53.f+86.f*k);
        p.twist=21.f*std::sin(phase); p.lean=14.f*k; p.left[2]-=1.6f*reach;
        break;
    case tid(TkUltThunderfall):
        both(8.f-5.f*k,5.f,9.f-11.f*snap,15.f-95.f*snap); p.dip=-2.2f*hit;
        p.twist=20.f-39.f*snap; p.lean=12.f-25.f*snap;
        break;
    case element_arts::StoneSpikes:
        // Pull the first outcrop up and drag the fingers along its path.
        p.left=V(-5.f,4.f+5.f*snap,-2.f+3.5f*snap+2.f*spring);
        p.right=V(4.f-2.f*snap,6.f+2.f*reach,-3.f+10.f*k+spring);
        p.twist=24.f-42.f*k; p.bank=6.f*swing; p.stride=.35f+.65f*snap;
        break;
    case element_arts::BoulderToss:
        // Cradle the weight with the off hand, pitch and catch the shoulder.
        p.left=V(-2.1f-5.f*k,1.f+5.f*reach,5.f+2.f*reach-6.f*k);
        p.right[2]+=2.3f*reach; p.bank=-8.f+14.f*snap; p.stride=1.24f*k;
        p.dip-=1.65f*(1.f-k)+.62f*spring; p.wrist[1]+=46.f*k;
        break;
    case element_arts::Tremor:
        p.lift=5.7f*(1.f-snap); p.stride=.65f+hit*.78f;
        p.dip=-2.5f*hit-.55f*spring; p.right[1]+=1.9f*k;
        p.left[2]+=4.f*(1.f-snap); p.bank=7.f*hit;
        break;
    case element_arts::FaultLine:
        p.grip=false; p.trail=false;
        p.right=V(4.f-3.f*snap,3.5f+4.f*snap,8.f-12.f*snap+1.4f*spring);
        p.left=V(-4.f-4.f*k,6.f-5.f*k,2.f+2.8f*k);
        p.wrist=V(16.f-112.f*k,0,-8.f); p.twist=-34.f+63.f*k;
        p.stride=1.35f*k; p.dip=-2.55f*hit; p.lean=9.f-34.f*k;
        break;
    case element_arts::Rockfall:
        // One hand beckons the sky as the other plucks the rocks down.
        p.left=V(-5.f,3.2f+3.1f*k,8.8f-4.f*k); p.off=V(20.f-43.f*snap,8,32);
        p.right[1]+=1.55f*snap; p.twist=-19.f+35.f*k; p.lean+=3.f*spring;
        break;
    case tid(TkPetrify):
        p.right=V(6.f-3.f*k,4.f+6.f*k,4.f+reach); p.wrist[2]=55.f-78.f*snap;
        p.left=V(-4.f,6.f,3.f-3.f*snap); p.bank=7.f*(1.f-k); p.lean=-8.f*k;
        break;
    case tid(TkEarthenWall):
        both(2.2f+5.5f*k,6.f+reach,-3.f+9.f*k,-73.f+71.f*k);
        p.off[2]=72.f*k; p.wrist[2]=-72.f*k; p.dip=-2.6f*(1.f-k); p.stride=1.2f*k;
        break;
    case element_arts::ChainLightning:
        p.right=V(6.f-4.f*snap,1.f+9.f*snap-1.6f*spring,4.f+2.f*reach);
        p.left=V(-4.f-3.f*k,5.f-6.f*k,4.f-2.f*k); p.wrist=V(-26.f-62.f*snap,0,18.f-40.f*k);
        p.twist=-36.f+68.f*snap-9.f*spring; p.bank=-8.f*hit; p.trail=false;
        break;
    case element_arts::Thunderclap:
        p.left[2]-=reach; p.right[2]+=reach; p.lean+=14.f*spring;
        p.off[1]=64.f*hit; p.wrist[1]=-64.f*hit; p.stride=.44f+hit*.4f;
        break;
    case element_arts::StormCall:
        p.left=V(-4.f,6.f,7.f-10.f*snap); p.right=V(3.f,3.f,9.f+1.6f*spring);
        p.lean=16.f-17.f*snap; p.bank=11.f*hit; p.twist=-30.f+44.f*k;
        break;
    case element_arts::Overcharge:
        both(1.9f+6.f*snap,5.f-3.f*k,1.8f+5.5f*k,-54.f+85.f*k);
        p.right[2]+=spring; p.left[2]-=spring; p.lean=18.f*k; p.lift=2.f*hit;
        break;
    case element_arts::BallLightning:
        p.right[2]+=3.f*(1.f-snap); p.left[2]-=2.f*(1.f-snap);
        p.wrist[1]=54.f*(1.f-snap); p.off[1]=-p.wrist[1];
        p.lean+=8.f*spring; p.twist=23.f-34.f*k;
        break;
    case element_arts::StaticField:
        both(1.9f+6.4f*snap,5.f-4.f*k,6.5f-8.5f*k,27.f-97.f*k);
        p.turn=-24.f+60.f*k; p.bank=6.f*reach; p.dip=-1.85f*snap;
        break;
    case tid(TkLightningStrike):
        p.right=V(3.f,3.f+6.f*snap,10.f-7.f*snap); p.left=V(-7.f,3.f,2.f+4.f*spring);
        p.twist=-29.f+51.f*snap; p.lean=10.f-29.f*snap; p.wrist[0]=18.f-94.f*snap;
        break;
    case tid(TkSparkDash):
        p.grip=false; p.trail=false;
        p.left=V(-5.f,-2.f,3.f*reach); p.right=V(2.f,5.f+5.f*k,2.f);
        p.lean=-12.f-14.f*hit; p.bank=14.f*hit; p.lift=2.f*spring;
        break;
    default: break;
    }
    // Weight transfer before contact and a delayed recoil on the free side.
    const float loadBeat=std::sin(3.141593f*ramp(age/m.release));
    const float settle=std::sin(3.141593f*out);
    if(m.action!=A::Spin && m.action!=A::Leap) {
        p.dip-=.95f*loadBeat+.43f*settle;
        p.lean+=6.f*loadBeat-3.f*settle;
        if(!p.grip)p.left[2]+=.75f*loadBeat-.5f*settle;
    }
    if (p.grip) {
        // The haft runs along local +Z. Rotate it with the same Rz Ry Rx basis as the weapon.
        const float r=.017453293f, a=p.wrist[0]*r, b=p.wrist[1]*r, c=p.wrist[2]*r;
        const float x=std::cos(a)*std::sin(b), y=-std::sin(a);
        p.left=p.right-V(x*std::cos(c)-y*std::sin(c),x*std::sin(c)+y*std::cos(c),std::cos(a)*std::cos(b))*1.8f;
        p.off=p.wrist;
    }
    p.trail=p.trail && (m.action==A::Spin ? age>m.release-lead : delta > -lead && delta<150.f);
    return p;
}
} // namespace cube::attack_motion
