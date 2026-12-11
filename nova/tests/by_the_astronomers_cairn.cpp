#include "WollayLegends.cpp"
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
    z->m_skyFloor=10;const auto &crown=heights::reaches[heights::HaloCrown];w->setBlock(crown.u-4,crown.v,10+crown.h+1,Block({221,224,207},BlockBuilding),z);
    const Block bone({226,221,203},BlockBuilding);for(auto edge:{std::pair<int,int>{-1,0},{1,0},{0,-1},{0,1}})w->setBlock(52+edge.first,161+edge.second,78,bone,z);
    Zone::Object stone;stone.type=StaticObjectStoneTable;stone.unused38=heights::ReachMark|heights::BoneWords;stone.position={52.5f,154.5f,74};stone.size={2,2,2.5f};z->m_objects.push_back(stone);
    Creature p(7);p.m_entityData.hp=10;p.m_entityData.hostilityType=HostilityPlayer;p.m_entityData.position={52,151,75};p.m_legacySeal[0]=7;
    Interaction i;i.position={0,0,0};i.pickupKey=unsigned(w->getSeed());std::memcpy(i.homeOwner,p.m_legacySeal.data(),16);ServerUpdates out;
    auto read=[&]{return legends::readWhaleRest(*w,*z,p,i,out);};
    check(!read(),"ordinary reader");w->m_day=14;check(legends::fileFlight(*w,p,90,out),"real flight");
    ++i.pickupKey;check(!read(),"different world");--i.pickupKey;
    p.m_entityData.position[0]=70;check(!read(),"too far");p.m_entityData.position[0]=52;
    w->m_day=24;check(read(),"at the cairn");const auto &leaf=out.scarPassages.back();check(leaf.reply==legends::WhaleRestPage && leaf.archiveDone==24 && leaf.depth==14 && int(leaf.position[1])==154,"both original dates");
    w->m_day=31;check(read() && out.scarPassages.back().archiveDone==24,"later trip preserves page");
    out.scarPassages.clear();w->m_database.close();check(w->m_database.open("range.db"),"restart");
    legends::restoreMoonwake(*w,p,out);check(out.scarPassages.size()==2 && out.scarPassages.front().archiveDone==14 &&
        out.scarPassages.back().archiveDone==24 && out.scarPassages.back().depth==14,"both memories on reconnect");
    std::puts("PASS: first encounter and return, actual monument and reach, both dates, signed world and later visits.");
}
