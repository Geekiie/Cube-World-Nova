// Production charge gate, weapon flags, aerial selection, and two-player strike windows.
#include "cube/WollayJourney.h"
#include <cassert>
#include <cstdio>
using namespace cube;
using namespace cube::journey;
#if __has_include("cube/ClassSchools.h")
#include "cube/ClassSchools.h"
#endif
#if __has_include("cube/RestraintMotion.h")
#include "cube/RestraintMotion.h"
#endif
#if __has_include("cube/TravelLessons.h")
#include "cube/TravelLessons.h"
#endif
int main() {
#if __has_include("cube/ClassSchools.h")
    for(int role=ClassWarrior;role<=ClassRunekeeper;++role)
        for(int spec=0;spec<=1;++spec) {
            const int school=schools::school(role,spec),art=fourthArt(role,spec);
            assert(schools::iconKey(role,spec,art)==schools::firstIcon+school);
            assert(schools::iconKey(role,spec,AbilityNone)==AbilityNone);
            assert(schools::lessons[school].name[0] && schools::lessons[school].icon[0]);
        }
#if __has_include("cube/RestraintMotion.h")
    static_assert(schools::restraint(false)==3500 && schools::restraint(true)==900);
    const binding::P strike(Fixed(8340650)+.75f,Fixed(8389727)+.125f,Fixed(131)+.03125f);
    for(int school:{schools::Entangle,schools::RunningSnare,schools::CinderBind,schools::RimeBind,schools::ShadowBind,schools::GuidingRune}) {
        for(auto phase:{binding::Draw,binding::Hold,binding::Spent}) {
            const auto msg=binding::message(5120041288LL,2015,school,phase,900,strike,{0,-1,0},true);
            binding::Pose observer;
            assert(msg.actor==5120041288LL && binding::read(observer,msg,7250));
            assert(observer.anchor==strike && observer.phase==phase && observer.kind==school && observer.heading[1]==-1.f);
            assert(observer.visible(8149) && observer.visible(8150)==(phase==binding::Hold) && !observer.visible(8410));
        }
    }
    binding::Pose other;
    assert(!binding::read(other,Cue{},0) && !other.visible(0));
#else
    assert(schools::restraint(schools::Entangle,3,18,false,false)>schools::restraint(schools::Entangle,3,5,false,false));
    assert(schools::restraint(schools::ShadowBind,5,4,true,false)>schools::restraint(schools::ShadowBind,5,4,false,false));
    for(int i=0;i<schools::Count;++i)assert(schools::restraint(i,20,21,true,true)==900);
#endif
#endif
#if __has_include("cube/TravelLessons.h")
    assert(lessons::availablePoints(1,0)==0 && lessons::availablePoints(6,3)==10);
    assert(lessons::availablePoints(6,4)==11 && lessons::availablePoints(7,0)==12);
    assert(!lessons::interruptedWalk(8340602,8389805,8340599,8389803,33));
    assert(lessons::interruptedWalk(8340902,8389805,8340599,8389803,33));
    assert(!lessons::interruptedWalk(8340674,8389803,8340599,8389803,1100));
#endif
    State state;
    Vec facing(0,1,0);
    assert(!releaseCharge(state));
    assert(beginCharge(state,true,false,facing));
    state.held=820;
    assert(!beginCharge(state,false,true,facing) && state.shift && state.held==820);
    assert(releaseCharge(state) && !releaseCharge(state) && !beginCharge(state,false,false,facing));
    Item empty,sword; sword.category=ItemCategoryWeapon; sword.id=WeaponSword;
    assert(equippedArt(ClassWarrior,sword,empty)==SwordBeam);
    assert(equippedArt(ClassWarrior,sword,sword)==BladeTornado);
    assert(equippedArt(ClassWarrior,empty,empty)==EarthPillar);
    assert(equippedArt(ClassMage,empty,empty)==GreatOrb);
    Item tool=sword;tool.category=ItemCategorySpecial;tool.flags=Awake|Form;
    assert(equippedArt(ClassRanger,tool,sword)==CometShot);
    assert(grounded(ClassRanger,WeaponBow,-1,false,false)==CometShot);
    assert(grounded(ClassMage,WeaponStaff,-1,false,false)==GreatOrb);
    assert(grounded(ClassRogue,WeaponDagger,WeaponDagger,false,false)==BladeTornado);
    assert(grounded(ClassWarrior,WeaponGreatmace,-1,false,false)==HolyHammer);
    unsigned stored=deepen(deepen(3,false),false);
    assert(deepen(stored,false)==stored && deepen(stored,true)==(Awake|3));
    assert(grounded(ClassWarrior,WeaponSword,0,true,true)==AwakenedWave);
    // 2.2.222: the art key no longer air-dashes or air-combos (the dash key and the attack button do).
    assert(aerial(false,-1,false,30,false,0)==None);
    assert(aerial(false,-1,true,359,false,0)==None && aerial(false,-1,true,360,false,0)==GliderDive);
    assert(aerial(false,-1,false,35,true,2)==None && aerial(false,-1,false,35,true,3)==None);
    assert(aerial(true,Hook,false,35,false,0)==Grapple && aerial(true,Wing,false,35,false,0)==WingSurge);
    assert(together(EarthPillar,BladeTornado,850,true,false,false)==Fusion);
    assert(together(BladeTornado,EarthPillar,851,true,false,false)==None);
    assert(together(HolyHammer,AirCombo,1300,true,false,true)==FollowUp);
    assert(together(HolyHammer,AirCombo,100,true,false,false)==None);
    assert(together(ThrownSpear,SwordBeam,280,true,true,false)==Finisher);
    assert(together(ThrownSpear,SwordBeam,281,true,true,false)==None);
    assert(together(EarthPillar,BladeTornado,10,false,false,false)==None);
    plasma::Vector<3,Fixed> origin{Fixed(892511),Fixed(813122),Fixed(33)};
    auto spear=castSpear(71,origin,facing,900,17.f,222);
    assert(thrownSpear(spear) && !thrownSpear(BulletPacket{}));
    assert(spear.ownerId==71 && spear.position==origin && spear.unused34==222 && spear.unused38==900);
    assert(spear.velocity[1]>22 && spear.velocity[0]==0 && spear.velocity[2]==0 && spear.damage==17.f);
    auto cap=castSpear(71,origin,facing,3000,17.f,222);
    assert(cap.velocity[1]==castSpear(71,origin,facing,FullCharge,17.f,222).velocity[1]);
    Firestorm regular,coarse;
    regular.start(origin); coarse.start(origin);
    assert(regular.centre==origin && regular.advance(399)==0 && regular.advance(1)==1);
    assert(regular.advance(800)==2 && regular.beats==0 && regular.advance(8000)==0);
    assert(coarse.advance(2500)==3 && coarse.advance(1)==0);
    std::puts("Journey charge, moving spear, weapon growth, aerial branches, fusion pulses and cooperative timing passed.");
}
