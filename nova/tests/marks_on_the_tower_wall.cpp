#include "EndlessTower.cpp"
#include <memory>
#include <cstdlib>
#include <cstdio>
using namespace cube;
namespace tower=cube::endless_tower;
static void check(bool yes,const char *why){if(!yes){std::fprintf(stderr,"Failed: %s\n",why);std::exit(1);}}
int main(){
    auto h=std::make_unique<World>(nullptr,false);auto &w=*h;w.m_livingGeography=true;w.m_marketTerritories=7;
    check(w.m_database.open("wall.db"),"native personal ledger");w.m_regions[0][0]=new Region;auto *z=new Zone;
    z->m_position={0,0};w.m_regions[0][0]->m_zones[0][0]=z;
    Zone::Object stone;stone.type=StaticObjectRuneStone;stone.position={66,65,21};stone.size={1,1,2};stone.unused38=tower::StationMark|tower::Tally;z->m_objects.push_back(stone);
    Creature a(72),b(73);for(auto *p:{&a,&b}){p->m_entityData.hostilityType=HostilityPlayer;p->m_entityData.hp=26;
       p->m_entityData.position={67,65,22};p->m_legacySeal[0]=(unsigned char)p->m_id;}
    tower::Book old;old.highest=103;old.attuned=100;old.climbs=4;old.kinds=(1u<<tower::Storm)|(1u<<tower::Arena);
    old.relics=(1u<<0)|(1u<<6);
    check(w.m_database.write(tower::bookKey(a.m_legacySeal.data()),reinterpret_cast<const char*>(&old),sizeof(old)),"earlier book");
    ServerUpdates out;auto touch=[&](Creature &p){Interaction i;i.type=InteractionUseObject;i.position={0,0,0};std::memcpy(i.homeOwner,p.m_legacySeal.data(),16);tower::operate(w,*z,p,i,out);};
    touch(a);tower::TallyRecord seen;check(!out.scarPassages.empty() && out.scarPassages.back().reply==tower::TallyPage &&
        seen.read(out.scarPassages.back()) && seen.highest==103 && seen.crystals==1 && seen.attuned==100 && seen.climbs==4,"earlier genuine crystal only");
    check(seen.visited(tower::Storm) && !seen.visited(tower::Library) && seen.earned(6) && !seen.earned(5) &&
        tower::relicNameAt(6) && tower::relicFloor(6)==100,"only earned carvings and actual places");
    touch(b);check(seen.read(out.scarPassages.back()) && !seen.highest && !seen.kinds && !seen.relics,"new climber");
    ServerUpdates::ScarPassage e{};tower::TallyRecord all{1000,1000,100,0xfedcba98u,(1u<<(tower::Top+1))-1,(1u<<tower::Relics)-1};
    all.write(e,4);check(seen.read(e) && e.move==5 && seen.climbs==all.climbs && seen.crystals==100 &&
        tower::TallyRecord::count(seen.relics)==18,"all pieces, large climb count and highest possible landing");
    e.archiveDone|=1<<tower::Relics;check(!seen.read(e),"unrecognized relic bits");
    all.write(e,0);e.anchor=40;check(!seen.read(e),"impossible number of crystals");
    std::puts("PASS: addressed stone, original record, earned relics, unknown slots, visited halls, co-op isolation, complete collection and invalid records.");
}
