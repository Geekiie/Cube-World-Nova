#include "WollayScar.cpp"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;using namespace cube::wollay;
static void check(bool b,const char *s){if(!b){std::fprintf(stderr,"%s\n",s);std::exit(1);}}
int main(){
    auto w=std::make_unique<World>(nullptr,false);w->m_livingGeography=true;w->m_marketTerritories=7;w->m_name="Keeper";
    check(w->m_database.open("keeper.db"),"scratch world");auto *r=new Region;w->m_regions[0][0]=r;auto *z=new Zone;r->m_zones[0][0]=z;
    z->m_position={0,0};z->m_scarBasin=25;z->m_scarBed=30;
    Creature p(7),keeper(8),pet(9);auto &e=p.m_entityData;e.position={101,128,32};e.appearance.size={1,1,2};e.hp=20;e.hostilityType=HostilityPlayer;
    p.m_legacySeal[0]=5;keeper.m_entityData.position={126,128,32};keeper.m_entityData.appearance.size={1,1,2};
    check(witnessedKeeper(*w,p,keeper),"witness across open floor");
    for(int x=115;x<118;++x)for(int y=126;y<131;++y)for(int h=29;h<=39;++h)w->setBlock(x,y,h,solidCube,z);
    check(!witnessedKeeper(*w,p,keeper),"closed sightline");p.m_hitCounts[8]=1;check(witnessedKeeper(*w,p,keeper),"participant behind pillar");
    p.m_hitCounts.clear();e.position={10,128,32};check(!witnessedKeeper(*w,p,keeper),"faraway");
    w->m_creatures[9]=&pet;p.m_companionId=9;pet.m_entityData.ownerId=7;pet.m_hitCounts[8]=1;
    check(witnessedKeeper(*w,p,keeper),"bonded pet fought");pet.m_entityData.ownerId=98;check(!witnessedKeeper(*w,p,keeper),"another party's pet");
    w->m_creatures.clear();p.m_companionId=0;
    bool inRoom=false;for(int x=120;x<135 && !inRoom;++x)for(int h=25;h<65 && !inRoom;++h){
        e.position={x,128,h};inRoom=town_depths::inScarChamber(z,e.position);}
    check(inRoom,"actual chamber");keeper.m_entityData.position=e.position+plasma::Vector<3,Fixed>(3,0,0);
    auto *s=abyss::session(*w,p);check(s!=nullptr,"book");s->book.weight=200;check(abyss::save(*w,p,*s),"store weight");abyss::forget(*w);
    w->m_creatures[7]=&p;abyssKeeperFell(*w,*z,keeper);abyss::forget(*w);check(abyss::session(*w,p)->book.weight==120,"fresh arrival receives lasting relief");
    e.position[2]+=100;abyssKeeperFell(*w,*z,keeper);check(abyss::session(*w,p)->book.weight==120,"surface above the chamber");
    w->m_creatures.clear();std::puts("PASS: earshot, open and blocked passages, fighter, bonded pet, fresh arrival and surface exclusion.");
}
