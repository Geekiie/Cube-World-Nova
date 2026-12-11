#include "TravelWays.cpp"
#include <memory>
#include <cstdio>
#include <cstdlib>
using namespace cube;
namespace ways=cube::travelways;
static void check(bool yes,const char *why){if(!yes){std::fprintf(stderr,"Failed: %s\n",why);std::exit(1);}}
int main(){
    auto h=std::make_unique<World>(nullptr,false);auto &w=*h;w.m_name="Hidden road";w.m_day=10;check(w.m_database.open("way.db"),"store");
    w.m_regions[0][0]=new Region;auto *z=new Zone;z->m_position={0,0};w.m_regions[0][0]->m_zones[0][0]=z;
    w.setBlock(64,87,19,Block({75,97,67},BlockGrass),z);
    Creature a(71),b(72);a.m_legacySeal[0]=71;b.m_legacySeal[0]=72;a.m_entityData.level=12;strcpy_s(a.m_entityData.name,"Wren");
    for(int k=1;k<=4;++k){const auto i=way_keepsakes::make(k,12);check(i.level==12 && way_keepsakes::read(i)==way_keepsakes::name(k),"distinct named keepsake");
        auto ordinary=i;ordinary.modifier=42;check(!way_keepsakes::read(ordinary),"ordinary jewelry");
        ordinary=i;ordinary.category=ItemCategoryWeapon;check(!way_keepsakes::read(ordinary),"different kind of item");}
    ways::Site s;s.zx=s.zy=0;s.kind=ways::Dawn;s.rx=64;s.ry=87;s.rz=20;ServerUpdates out;
    ways::reward(w,s,a,{64,87,20},out);check(s.claimed && z->m_items.size()==1 && z->m_items.back().reservedId==a.m_id &&
        way_keepsakes::read(z->m_items.back().item)==way_keepsakes::name(1),"physical first visitor's prize");
    ways::Site old=s;old.claimed=false;ways::reward(w,old,b,{64,87,20},out);
    check(old.claimed && z->m_items.size()==1,"older site receipt prevents a second item");
    check(ways::rememberWalk(w,s,a,out) && out.scarPassages.back().depth==10 && out.scarPassages.back().player==a.m_id,"first walk");
    w.m_day=55;check(ways::rememberWalk(w,s,b,out) && out.scarPassages.back().depth==55 && out.scarPassages.back().discoveries==traveler::stamp(b.m_legacySeal.data()),"later traveler");
    w.m_database.close();check(w.m_database.open("way.db") && ways::rememberWalk(w,s,a,out) && out.scarPassages.back().depth==10,"original date after a cold return");
    s.zx=3;check(ways::rememberWalk(w,s,a,out) && out.scarPassages.back().depth==55,"different site of same kind");
    b.m_legacySeal={};check(!ways::rememberWalk(w,s,b,out),"unidentified witness");
    std::puts("PASS: four original jewelry patterns, unrelated gear, first reserved drop, old spent claim, two signed travelers, separate sites and cold first dates.");
}
