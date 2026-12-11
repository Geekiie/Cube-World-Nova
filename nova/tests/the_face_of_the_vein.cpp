#include "cube/OreMining.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
static void check(bool yes,const char *why){if(!yes){std::fprintf(stderr,"Failed: %s\n",why);std::exit(1);}}
struct Mine {
    std::unique_ptr<World> heap=std::make_unique<World>(nullptr,false);
    World &w=*heap;Zone *z=new Zone;Creature *miner=new Creature(77);
    Mine() {
        w.m_regions[0][0]=new Region;z->m_position={0,0};w.m_regions[0][0]->m_zones[0][0]=z;
        w.m_livingGeography=true;w.m_marketTerritories=7;w.m_creatures[77]=miner;w.m_localPlayer=miner;
        auto &e=miner->m_entityData;e.hp=50;e.hostilityType=HostilityPlayer;e.appearance.size={.8f,.8f,2.f};e.position={60.5f,64.5f,16.5f};
        e.equipment.weaponRight.category=ItemCategoryWeapon;e.equipment.weaponRight.id=WeaponIronPickaxe;
        w.setBlock(65,64,16,ore_blocks::block(ore_blocks::Iron,0),z);
    }
    void hit(ServerUpdates &out){HitPacket h{};h.targetId=ore_mining::Target;h.attackerId=77;h.position={65.5f,64.5f,16.5f};ore_mining::strike(w,h,out);}
};
int main(){
    Mine a,b;ServerUpdates out;const Block air({0,0,0},BlockAir);
    check(ore_mining::reachableFace(a.w,*a.miner,65,64,16),"exposed face");
    a.w.setBlock(63,64,16,solidCube,a.z);check(!ore_mining::reachableFace(a.w,*a.miner,65,64,16),"rock between miner and seam");
    a.hit(out);check(a.z->m_oreWear.empty() && out.sounds.empty(),"host rejects hidden face");
    a.w.setBlock(63,64,16,air,a.z);auto &tool=a.miner->m_entityData.equipment.weaponRight;tool.id=WeaponBow;
    a.hit(out);check(a.z->m_oreWear.empty() && !out.sounds.empty(),"wrong tool rings and leaves no wear");
    tool.id=WeaponIronPickaxe;a.hit(out);a.hit(out);b.hit(out);
    check(a.z->m_oreWear.size()==1 && b.z->m_oreWear.size()==1 && a.z->m_oreWear[0].done>b.z->m_oreWear[0].done,"world isolation");
    const float single=b.z->m_oreWear[0].done;b.w.m_clock+=21000;b.hit(out);check(b.z->m_oreWear.size()==1 && b.z->m_oreWear[0].done==single,"twenty-second recovery");
    a.w.setBlock(65,64,16,ore_blocks::block(ore_blocks::Ruby,2),a.z);a.hit(out);
    check(a.z->m_oreWear.size()==1 && a.z->m_oreWear[0].kind==ore_blocks::Ruby && a.z->m_oreWear[0].done<single,"different stone starts fresh");
    std::puts("PASS: visible face, intervening rock, native wrong-tool feedback, isolated worlds, timed recovery, replacing a seam.");
}
