#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include "cube/ServerUpdates.h"
#include "cube/WonderNights.h"
#include <memory>
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace cube;
static void check(bool condition,const char *message){if(!condition){std::fprintf(stderr,"Failed: %s\n",message);std::exit(1);}}
int main(){
    auto own=std::make_unique<World>(nullptr,false);auto &w=*own;
    w.m_livingGeography=w.m_hasMarketWard=true;w.m_name="prism";check(w.m_database.open("prism.db"),"save");
    w.m_regions[0][0]=new Region;auto *z=new Zone;z->m_position={0,0};w.m_regions[0][0]->m_zones[0][0]=z;
    wonders::Phantom ring;bool found=false;
    for(int seed=1;seed<10000 && !found;++seed) {
        if(wonders::auroraRuin(seed,0,0,ring) && ring.x>=130 && ring.x<220 && ring.y>=30 && ring.y<220) {
            w.m_generationSeed=seed;found=true;
        }
    }
    check(found,"real seeded ring");
    const Block turf({98,121,64},BlockGrass),air({0,0,0},BlockAir);
    for(int x=ring.x-10;x<=ring.x+10;++x)for(int y=ring.y-10;y<=ring.y+10;++y)w.setBlock(x,y,10,turf,z);
    auto &vault=z->m_skyFeature;vault.kind=sky::Site::StarVault;vault.x=64;vault.y=60;vault.z=10;vault.last=1;
    for(int x=60;x<=68;++x)for(int y=55;y<=63;++y)w.setBlock(x,y,10,turf,z);
    int night=3;w.m_time=23*sky::Hour;
    while(night<4000 && wonders::now(w.m_generationSeed,night,w.m_time)!=wonders::Aurora)++night;
    check(night<4000,"real aurora night");w.m_day=night;
    Creature first(71),friendOnRoad(72);
    for(auto *p:{&first,&friendOnRoad}) {
        strcpy_s(p->m_entityData.name,p==&first?"Wren":"Rowan");p->m_entityData.hp=25;p->m_entityData.hostilityType=HostilityPlayer;p->m_entityData.level=7;
        p->m_legacySeal[0]=static_cast<unsigned char>(p->m_id);
        p->m_entityData.position={Fixed(ring.x)+.5f,Fixed(ring.y-2)+.5f,11};
    }
    wonders::Prism prism;
    check(wonders::nearPrism(w,first,prism) && !prism.inVault && z->m_items.empty(),"standing within ring leaves prism alone");
    auto action=[&](const Creature &p){Interaction a;a.type=InteractionUseObject;a.homeRevision=wonders::LiftPrism;
        a.position=prism.site;a.pickupKey=unsigned(wonders::occurrence(w.m_day,w.m_time));std::memcpy(a.homeOwner,p.m_legacySeal.data(),16);return a;};
    auto a=action(first);
    std::set<Zone *> changed;ServerUpdates out;
    for(int h=11;h<=14;++h)w.setBlock(ring.x,ring.y-1,h,solidCube,z);
    check(!wonders::touchPrism(w,first,a,out,changed),"solid wall blocks an old aim");
    for(int h=11;h<=14;++h)w.setBlock(ring.x,ring.y-1,h,air,z);
    check(!wonders::touchPrism(w,friendOnRoad,a,out,changed),"other traveler's proof");
    check(wonders::touchPrism(w,first,a,out,changed) && z->m_items.size()==1 &&
          z->m_items.back().reservedId==first.m_id,"picked prism is actually saved for its finder");
    check(!wonders::touchPrism(w,first,a,out,changed),"no second prism for repeated tap");
    check(wonders::touchPrism(w,friendOnRoad,action(friendOnRoad),out,changed) && z->m_items.size()==2,"friend can collect independently");
    w.m_time=12*sky::Hour;check(!wonders::nearPrism(w,first,prism),"daylight removes open-air target");
    first.m_entityData.position={Fixed(64)+.5f,Fixed(60)+.5f,11};
    check(wonders::nearPrism(w,first,prism) && prism.inVault && prism.light==wonders::vaultLight(64,60,10),"open chamber's visible target");
    check(!wonders::touchPrism(w,first,action(first),out,changed),"song cannot repeat an existing claim");
    first.m_legacySeal[0]=99;
    auto fresh=action(first);++fresh.pickupKey;check(!wonders::touchPrism(w,first,fresh,out,changed),"expired occurrence");
    first.m_entityData.position[1]=50;check(!wonders::touchPrism(w,first,action(first),out,changed),"cannot reach it from the porch");
    first.m_entityData.position[1]=Fixed(60)+.5f;
    w.setBlock(64,57,12,solidCube,z);check(!wonders::nearPrism(w,first,prism),"actual bronze door closed");
    w.setBlock(64,57,12,air,z);check(wonders::touchPrism(w,first,action(first),out,changed),"first song-opened prism");
    w.m_wonderLedger.reset();check(!wonders::touchPrism(w,first,action(first),out,changed),"claim read back from disk");
    std::puts("PASS: real seeded aurora ring, clear aim, wall, morning fade, co-op ownership, sealed and open vault, stale occurrence, shared claims and cold returns");
}
