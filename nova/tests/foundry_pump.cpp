// Prepared for the existing serial release-object fixtures. Do not run until
// this source and its authored assets enter a matched combined candidate.
#include "cube/WollayCaves.h"
#if __has_include("cube/ChamberBanks.h")
#include "cube/ChamberBanks.h"
#include "cube/GalleryAttention.h"
#endif
#include "cube/RaceIds.h"
#include "cube/WorldBlocks.h"
#include "cube/ServerUpdates.h"
#include "cube/TravelerIdentity.h"
#include <algorithm>
#include <cassert>
#include <filesystem>
#include <memory>
#if __has_include("cube/CinderCrossing.h")
#include "cube/CinderCrossing.h"
#include "cube/WollayHeights.h"
#endif
using namespace cube;
using namespace cube::wollay;

int main() {
    std::filesystem::create_directories("Save");
    const std::string name="foundry_return_"+std::to_string(GetCurrentProcessId())+"_"+std::to_string(GetTickCount64());
    constexpr int zx=32582,zy=32770;
    const std::string key="nova/cave-pump/v1/"+std::to_string(zx)+"_"+std::to_string(zy);
    bool cold=false;
    for(int visit=0;visit<2;++visit) {
        auto world=std::make_unique<World>(nullptr,false);auto &w=*world;
        w.m_spriteManager.loadSprites("");w.setup(2015,name,LayoutSource::LocalSave);
        w.generateZone(zx,zy);
        Zone &z=*w.zone(zx,zy);assert(z.m_pumpIndex>=0 && z.m_pumpIndex+1<int(z.m_objects.size()));
        auto &hand=z.m_objects[z.m_pumpIndex];
        const int x=zx*256+69,y=z.m_pumpAxisY-9,h=z.m_pumpBed;
        assert(hand.unused38==FoundryPump && z.m_objects[z.m_pumpIndex+1].type==StaticObjectAnvil);
        assert(z.m_pumpIndex+2<=z.m_travelCampBase);
        auto type=[&](int dx,int dy,int dz){return w.getBlock(x+dx,y+dy,h+dz,&z).blockType();};
#if __has_include("cube/ChamberBanks.h")
        assert(z.m_objects[z.m_pumpIndex+1].rotation==1);
        for(int dx:{-3,0,3})for(int dy:{-15,-12,-10})for(int dz:{-2,0,2})
            assert(type(dx,dy,dz)==BlockAir);
        assert(type(3,-8,0)==BlockRock && type(5,-12,0)==BlockRock && type(0,-12,4)==BlockRock);
        assert(chamber_banks::shore(0,10,22)>=5 && chamber_banks::shore(8,18,20)==0);
        for(int dx=-14;dx<=14;++dx)for(int height=1;height<13;++height)
            assert(chamber_banks::facet(dx,2,height)==0);
        assert(chamber_banks::fault(-12)<0 && chamber_banks::fault(12)>0);
        assert(gallery_attention::interval(false,31)==32 && gallery_attention::interval(true,31)>=196);
#endif
#if __has_include("cube/CinderCrossing.h")
        for(int dx=-8;dx<=8;++dx)for(int dy=0;dy<=3;++dy) {
            int axis=heights::rooms[heights::Machine];
            int grade=heights::tunnelFloor(0,axis+dx)-heights::tunnelFloor(0,axis);
            int tread=cinder_crossing::pumpTop(0,grade,dx,dy);
            assert(type(dx,dy,tread)==BlockBuilding);
            for(int k=1;k<=4;++k)assert(type(dx,dy,tread+k)==BlockAir);
        }
#endif
        if(cold) {
            assert(hand.active==StaticObjectActive && z.m_pumpStage==3 && hand.transitionTime>=PumpRunMs);
            assert(type(0,-6,-2)==BlockAir && type(0,-8,-1)==BlockAir);
            ServerUpdates late;snapshotFoundryPump(w,z,late);assert(late.blocks.size()==72 && late.sounds.empty());
            break;
        }
        assert(z.m_pumpStage==0 && type(0,-6,0)==BlockWater && type(0,-8,-1)==BlockBuilding);
        assert(type(0,-10,-3)==BlockBuilding && type(0,-10,-1)==BlockAir);
        Creature user(1);auto &e=user.m_entityData;e.race=RaceHumanMale;e.hostilityType=HostilityPlayer;
        e.level=1;user.m_playerData=new Creature::PlayerData;
        fillAppearance(e.race,e.appearance,nullptr);e.hp=user.maxHP();
        e.position={Fixed(x)+.5f,Fixed(y)+2.4f,Fixed(h)+4.05f};
        Interaction use;use.type=InteractionUseObject;use.position={zx,zy,z.m_pumpIndex};
        BytesIO receipt;bool found=false;
        ServerUpdates first;useFoundryPump(w,z,user,use,first);
        assert(first.sounds.empty() && w.m_database.readOptional(key,receipt,found) && !found);
        user.m_legacySeal[2]=0x92;use.homeOwner[2]=0x92;
        e.position[1]-=25.f;useFoundryPump(w,z,user,use,first);assert(first.objects.empty());
        e.position[1]+=25.f;
        const Block repair({119,94,68},BlockBuilding|(1<<BlockFlagInterior));
        w.setBlock(x-4,y-6,h,repair,&z);
        useFoundryPump(w,z,user,use,first);
        assert(first.sounds.size()==1 && first.objects.size()==1 && first.blocks.empty());
        assert(w.m_database.readOptional(key,receipt,found) && found && receipt.size()==32);
        Creature second(2);second.m_entityData=e;second.m_legacySeal[1]=7;
        Interaction again=use;again.homeOwner[1]=7;again.homeOwner[2]=0;
        ServerUpdates duplicate;useFoundryPump(w,z,second,again,duplicate);
        assert(duplicate.sounds.empty() && duplicate.objects.empty());
        hand.transitionTime=720;stepFoundryPump(w,z,hand,first);
        assert(type(0,-6,0)==BlockAir && type(0,-6,-1)==BlockWater && type(0,-8,-1)==BlockBuilding);
        ServerUpdates joining;snapshotFoundryPump(w,z,joining);assert(joining.blocks.size()==72);
        hand.transitionTime=1540;stepFoundryPump(w,z,hand,first);
        assert(type(0,-6,-1)==BlockAir && type(0,-6,-2)==BlockWater);
        hand.transitionTime=2530;stepFoundryPump(w,z,hand,first);
        assert(type(0,-6,-2)==BlockAir && type(0,-8,-1)==BlockAir && type(-4,-6,0)==BlockBuilding);
        assert(first.blocks.size()==71);
        w.saveZone(&z);
        cold=true;
    }
}
