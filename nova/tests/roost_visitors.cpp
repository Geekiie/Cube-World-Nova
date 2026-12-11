#include "cube/WollayEcology.h"
#include <cstdio>

int main() {
    using namespace cube::ecology;
    int still=0,noise=0;
    for (int i=0;i<400;++i) if (listenAtRoost(still,noise,false,false)!=None) return 1;
    for (int i=0;i<6;++i) if (listenAtRoost(still,noise,true,false)!=None) return 2;
    if (listenAtRoost(still,noise,true,false)!=LanternHart) return 3;
    if (listenAtRoost(still,noise,false,false)!=None) return 4;
    for (int i=0;i<16;++i) {
        if (listenAtRoost(still,noise,false,true)!=None) return 5;
        if (listenAtRoost(still,noise,false,false)!=None) return 6;
        if (listenAtRoost(still,noise,false,false)!=None) return 7;
    }
    for (int i=0;i<2;++i) if (listenAtRoost(still,noise,true,true)!=None) return 8;
    if (listenAtRoost(still,noise,true,true)!=BriarMoth) return 9;
    if (role(tag(LanternHart,Trusting))!=LanternHart || role(tag(BriarMoth,Quiet))!=BriarMoth) return 10;
    if (mimic(LanternHart) || mimic(BriarMoth) || role(tag(Role(250),Quiet))!=None) return 11;
    long long listener=-1;
    int beats=0;
    for(int i=0;i<8;++i)if(staysByPerch(listener,beats,7))return 12;
    if(!staysByPerch(listener,beats,7))return 13;
    if(staysByPerch(listener,beats,8) || beats!=1)return 14;
    if(staysByPerch(listener,beats,-1) || beats!=0)return 15;
    for(int a:{cube::AbilityTwoHandedSweep,cube::AbilityTwoHandedThrust,cube::AbilityCrush,
               cube::AbilityChargedShot,cube::AbilityWandFirebolt,cube::AbilityRockFist})
        if(!disturbsPerch(a))return 16;
    for(int a:{cube::AbilityNone,cube::AbilitySit,cube::AbilityEat,cube::AbilitySwiftness,
               cube::AbilitySupportRay,cube::AbilityBlock,cube::AbilityRidePet})
        if(disturbsPerch(a))return 17;
    std::puts("A quiet trail calls neither spirit, listening calls the hart, overlapping witnesses yield to danger, isolated noise decays, repeated disturbance calls the moth, and both tags stay outside the mimic array.");
}
