#include "TravelCamp.cpp"
#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include "cube/ServerUpdates.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
using P=plasma::Vector<3,Fixed>;
static void check(bool ok,const char *why){if(!ok){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    auto w=std::make_unique<World>(nullptr,false);w->m_name="Moonwake";w->m_livingGeography=true;
    check(w->m_database.open("range.db"),"world");
    auto *r=new Region;w->m_regions[0][0]=r;auto *z=new Zone;r->m_zones[0][0]=z;z->m_position={0,0};
    using namespace wollay;Creature lead(8),guest(9);lead.m_entityData.hp=guest.m_entityData.hp=20;
    lead.m_entityData.hostilityType=guest.m_entityData.hostilityType=HostilityPlayer;
    lead.m_entityData.appearance.size=guest.m_entityData.appearance.size={1,1,2};lead.m_entityData.position={64,61,24};guest.m_entityData.position={64,66,24};
    lead.m_entityData.equipment.special.category=ItemCategorySpecial;lead.m_entityData.equipment.special.id=ReedPipe;
    lead.m_travelHasPlayed=true;lead.m_travelMelody=2;lead.m_travelSongBeat=1;check(playingPhrase(lead) && hearsPhrase(*w,guest,lead,10),"open tune");
    for(int x=63;x<=65;++x)for(int h=21;h<=27;++h)w->setBlock(x,64,h,Block({76,68,60},BlockBuilding),z);
    check(!hearsPhrase(*w,guest,lead,10),"wall blocks lesson or calming");
    for(int h=22;h<=26;++h)w->setBlock(64,64,h,airCube,z);check(hearsPhrase(*w,guest,lead,10),"open doorway");
    ServerUpdates out;lead.m_entityData.equipment.special=Item();campTick(*w,lead,20,out);
    check(!playingPhrase(lead) && lead.m_travelSongBeat<0 && out.sounds.empty(),"released instrument");
    guest.m_entityData.hp=0;check(!hearsPhrase(*w,guest,lead,10),"fallen listener");
    std::puts("PASS: audible source, closed wall, open doorway, instrument put down and a fallen listener.");
}
