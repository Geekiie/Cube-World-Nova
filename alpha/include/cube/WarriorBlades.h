#pragma once
#include <algorithm>
#include <cmath>

namespace cube::warrior_blades {
enum class Move {
    None, Forehand, Return, Diagonal, Chop, Wheel, Rush, Sweep, Counter, Roll, Riposte,
    AirCut, AirWheel, AirThrust, Land, Brace, Release, Cyclone, Smash
};

// In the torso frame (+Y forward). Pitch turns a blade down from vertical,
// roll presents its edge and yaw leads it across the target. Keep wrist angles
// in a single chart throughout the chain. Only the root makes full turns.
struct Grip { float x,y,z, pitch,roll,yaw; };
struct Key {
    Grip right,left;
    float twist, pitch, bank, sink, forward, stride, tuckRight, tuckLeft;
};
struct Pose {
    Key key;
    float turn, entry;
    bool trail;
};

inline float unit(float x) { return (std::clamp)(x,0.f,1.f); }
inline float ease(float x) { x=unit(x); return x*x*(3.f-2.f*x); }

inline Grip mirror(Grip g) {
    return {-g.x,g.y,g.z,g.pitch,-g.roll,-g.yaw};
}
inline Key mirror(Key k) {
    return {mirror(k.left),mirror(k.right),-k.twist,k.pitch,-k.bank,k.sink,k.forward,
            -k.stride,k.tuckLeft,k.tuckRight};
}

// One continuous path through three keys. Shape-preserving tangents let the
// wrists accelerate *through* contact without overshooting a reach or a bend.
inline Key curve(Key a,Key b,Key c,float t,float middle) {
    const bool first=t<middle;
    const float span=first?middle:1.f-middle;
    const float u=unit((first?t:t-middle)/span);
    const float h=u*u*(3.f-2.f*u);
    const float tangent=span*(first?u*u*(u-1.f):u*(1.f-u)*(1.f-u));
    auto axis=[&](float x,float y,float z) {
        const float in=(y-x)/middle,out=(z-y)/(1.f-middle);
        const float velocity=in*out>0.f?2.f*in*out/(in+out):0.f;
        return (first?x+(y-x)*h:y+(z-y)*h)+tangent*velocity;
    };
    auto hand=[&](Grip x,Grip y,Grip z) -> Grip {
        return {axis(x.x,y.x,z.x),axis(x.y,y.y,z.y),axis(x.z,y.z,z.z),
                axis(x.pitch,y.pitch,z.pitch),axis(x.roll,y.roll,z.roll),axis(x.yaw,y.yaw,z.yaw)};
    };
    return {hand(a.right,b.right,c.right),hand(a.left,b.left,c.left),
            axis(a.twist,b.twist,c.twist),axis(a.pitch,b.pitch,c.pitch),
            axis(a.bank,b.bank,c.bank),axis(a.sink,b.sink,c.sink),
            axis(a.forward,b.forward,c.forward),axis(a.stride,b.stride,c.stride),
            axis(a.tuckRight,b.tuckRight,c.tuckRight),axis(a.tuckLeft,b.tuckLeft,c.tuckLeft)};
}

inline Pose sample(Move move,bool flip,float time,float wind,float strike,float duration) {
    using M=Move;
    const Key guard{{5.7f,2,-2.6f,-38,21,-15},{-5.8f,2.6f,-2,-31,-24,14},0,0,0,0,0,0,0,0};
    Key load=guard, hit=guard, exit=guard;
    const float t=(std::max)(0.f,time);
    const float a=(std::max)(0.f,wind), s=(std::max)(1.f,strike);
    const float beat=unit((t-a)/s);
    const float recover=unit((t-a-s)/(std::max)(1.f,duration-a-s));
    float turn=0;
    switch(move) {
    case M::Forehand:
        // A level cut under the other guard. The left hand rolls out as
        // the right passes the centre line, ready for the low return.
        load={{7,-1,1,-72,77,-65},{-4,5,-1,-41,-16,19},-32,4,5,-.6f,-.06f,-1,0,0};
        hit={{2,9,1,-90,80,-6},{-7,1,-2,-59,-31,46},4,-5,1,-1,.17f,1.8f,0,0};
        exit={{-3,6,-1,-102,69,54},{-7,-1,-3,-47,-65,53},31,-6,-6,-1,.14f,2,0,0};
        break;
    case M::Return:
        // The other edge scoops up, with the lead weapon circling back
        // outside the shoulder for the falling third stroke.
        load={{4,5,2,-45,47,30},{-7,0,-4,-31,-126,47},29,-6,-8,-1.6f,.08f,1,0,0};
        hit={{7,1,2,-31,33,-30},{-2,9,-.5f,-86,-118,8},-5,-3,-3,-.7f,.19f,-1.6f,0,0};
        exit={{6,0,5,-8,18,-44},{3,6,4,-139,-114,-32},-30,6,7,0,.12f,-2,0,0};
        break;
    case M::Diagonal:
        load={{5,1,7,15,26,-37},{-4,5,1,-53,-47,-9},-33,9,9,0,-.02f,-1.4f,0,0};
        hit={{2,9,2,-75,38,-5},{-7,1,-2,-66,-42,54},5,-8,3,-1,.21f,1.4f,0,0};
        exit={{-2,6,-3,-119,45,31},{-7,-1,1,-28,-26,63},24,-12,-8,-1.8f,.18f,2,0,0};
        break;
    case M::Chop:
    case M::Smash:
        // Twin axes fall a fraction apart and flare to either side.
        load={{5,1,7,24,18,-19},{-5,3,6,3,-12,14},-13,13,4,-.3f,-.07f,-1,0,0};
        hit={{3,8,3,-69,13,1},{-3,9,1,-89,-12,2},3,-10,-3,-1.1f,.24f,1.5f,0,0};
        exit={{6,6,-3,-113,19,-26},{-6,5,-3,-111,-24,31},9,-17,2,-2.4f,.18f,2,0,0};
        if(move==M::Smash) {
            load.tuckLeft=4; load.tuckRight=2; load.pitch=19;
            hit.pitch=-16; hit.forward=.31f; exit.sink=-3.1f;
        }
        break;
    case M::Sweep:
        load={{7,0,-3,-78,99,-64},{-5,4,3,-16,-38,8},-29,-4,11,-2,0,-1,0,0};
        hit={{2,9,-2,-87,96,-7},{-7,1,4,-31,-47,47},5,-7,8,-2,.23f,1.4f,0,0};
        exit={{-3,6,0,-100,99,51},{-7,-2,1,-58,-42,61},34,-3,-2,-1,.15f,2,0,0};
        break;
    case M::Rush:
    case M::Counter:
    case M::Riposte:
        load={{5,-1,-2,-68,27,-19},{-4,6,2,-26,-22,-9},-28,3,6,-1,-.08f,-1.8f,0,0};
        hit={{3,10,1,-81,16,-5},{-7,0,-1,-65,-28,42},10,-9,-3,-1.3f,.28f,2.2f,0,0};
        exit={{4,8,2,-81,34,2},{-6,-2,-3,-59,-55,65},19,-8,-6,-.8f,.22f,2,0,0};
        if(move==M::Counter) {
            load.forward=-.19f; load.pitch=11;
            hit.left={-4,7,3,-40,-45,17};
            flip=true;
        } else if(move==M::Riposte) {
            load.left={-3,6,3,-35,-17,-39};
            hit.left={-3,9,3,-82,-19,-4};
            exit.left={-6,5,4,-61,-53,52};
            hit.twist=0; exit.twist=5;
        }
        break;
    case M::Roll:
        load={{6,2,-5,-35,136,-29},{-6,5,0,-49,-15,14},-28,-14,9,-2.5f,.06f,-1,0,0};
        hit={{2,9,0,-87,141,-7},{-7,1,-2,-64,-38,42},5,-4,1,-1,.21f,1.6f,0,0};
        exit={{-1,6,6,-153,145,17},{-6,0,-3,-55,-49,56},25,9,-8,0,.13f,2,0,0};
        break;
    case M::AirCut:
        // Kick the trailing heel up and bank across a rising outside cut.
        load={{7,0,-4,-35,126,-34},{-5,5,4,-18,-28,16},-34,7,13,0,0,0,1,4};
        hit={{2,9,1,-88,130,-5},{-7,1,2,-37,-38,57},4,-6,5,0,.13f,0,3,3};
        exit={{-2,6,5,-132,116,33},{-7,-1,-2,-60,-53,56},31,-4,-12,0,.1f,0,4,1};
        break;
    case M::Wheel:
    case M::AirWheel: {
        // Start close, let the two edges open into different planes and
        // draw the hands back inside the turn before the next attack.
        const bool air=move==M::AirWheel;
        load={{5,4,4,-54,57,22},{-6,0,-3,-73,-65,51},26,4,-9,-.8f,0,-1,0,0};
        hit={{7,2,3,-64,67,-58},{-5,8,0,-91,-85,35},-8,-6,-3,-1,.11f,1,0,0};
        exit={{6,2,-2,-66,49,-45},{-5,5,3,-51,-48,-5},-22,-4,7,-1,.14f,1.6f,0,0};
        if(air) {
            load.tuckRight=4; load.tuckLeft=1; load.bank=-17;
            hit.tuckRight=3; hit.tuckLeft=4; hit.bank=-22;
            exit.tuckRight=1; exit.tuckLeft=4; exit.bank=10;
            load.stride=hit.stride=exit.stride=0;
        }
        // The lead blade meets the aim at the start of the rotation.
        turn=-360.f*ease((beat-.06f)/.94f);
        break;
    }
    case M::AirThrust:
        load={{6,0,-2,-60,32,-21},{-5,2,4,-36,-21,8},-19,11,12,0,0,0,1,4};
        hit={{3,10,0,-83,19,-1},{-3,9,3,-87,-17,8},3,-12,3,0,.23f,0,3,2};
        exit={{6,6,-2,-91,47,-43},{-7,4,1,-83,-43,47},15,-15,-8,0,.17f,0,4,1};
        break;
    case M::Land: {
        // Contact can interrupt any air move, even mid-turn. Catch low
        // over the front foot, then let the blades drift down last.
        const float f=unit(t/(std::max)(1.f,duration));
        const Key catchLow{{7,4,-3,-94,44,-49},{-6,6,-2,-79,-52,39},12,-16,-7,-2.6f,.12f,1.7f,0,0};
        const Key rise{{7,3,-2,-68,39,-37},{-6,5,0,-53,-33,25},7,-8,-3,-1,.06f,1,0,0};
        return {curve(catchLow,rise,guard,(f-.27f)/.73f,.46f),0,ease(f/.33f),false};
    }
    case M::Brace:
    case M::Release:
    case M::Cyclone: {
        const Key coil{{6,0,3,-66,68,-54},{-4,6,-1,-48,-26,-14},-36,-3,7,-1.5f,-.06f,-1.5f,0,0};
        if(move==M::Brace) {
            Key held=coil;
            const float breath=std::sin(t*.006f);
            held.right.z+=.4f*breath;
            held.left.pitch+=4*breath;
            held.twist-=4*breath;
            return {held,0,ease(t/170.f),false};
        }
        const Key wide{{8,2,1,-84,75,-66},{-8,2,-1,-90,-68,70},6,-5,1,-1,.08f,0,0,0};
        const Key brake{{5,5,-3,-90,44,19},{-6,3,3,-39,-38,38},29,-9,-8,-2,.12f,1,0,0};
        const bool longSpin=move==M::Cyclone;
        // Three pulses per release. The sustained whirlwind banks gradually
        // and alternates which tip rides high without restarting each turn.
        const float phase=beat*(longSpin?16.f:1.f);
        const float pulse=std::sin(6.2831853f*phase*(longSpin?.5f:1.5f));
        Key k=curve(coil,wide,brake,beat,.45f);
        if(longSpin)
            k=beat<.5f?curve(coil,wide,wide,beat*2,.1f):curve(wide,wide,brake,beat*2-1,.9f);
        k.right.z+=pulse*2.4f; k.left.z-=pulse*2.4f;
        k.bank+=7*pulse;
        k.twist+=5*std::sin(phase*18.849556f);
        if(recover>0)k=curve(brake,guard,guard,recover,.98f);
        return {k,360.f*phase,ease(t/(longSpin?(std::max)(1.f,a):45.f)),t>=a && t<a+s};
    }
    default: return {guard,0,1,false};
    }

    // Nova checks contact in the last 100 ms of the first half-strike.
    // Release before the window opens, then coast into the next chamber.
    // A buffered attack cuts off recovery, retaining that actual pose.
    const float start=a*(move==M::Smash?.70f:.52f);
    const float window=(std::min)(100.f,.5f*s);
    const float contact=a+.5f*s-.68f*window;
    const float end=a+.89f*s;
    const float middle=unit((contact-start)/(end-start));
    Key k=curve(load,hit,exit,(t-start)/(end-start),middle);
    if(recover>0) {
        Key drift=guard;
        drift.right.y+=1.4f; drift.left.y+=1;
        drift.right.z+=1.6f; drift.left.z+=1;
        drift.right.pitch-=16; drift.left.pitch-=13;
        drift.twist=exit.twist*.42f; drift.stride=exit.stride*.52f;
        drift.tuckRight=exit.tuckRight*.5f; drift.tuckLeft=exit.tuckLeft*.5f;
        k=curve(exit,drift,guard,recover,.52f);
    }
    const float entry=ease(t/(std::max)(1.f,start));
    return {flip?mirror(k):k,flip?-turn:turn,entry,t>start && t<end};
}
}
