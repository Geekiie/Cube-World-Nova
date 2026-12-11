#include "cube/ForgeTicket.h"
#include <cstdio>
#include <cstdlib>
using namespace cube;namespace ticket=smithy::orders;
static void check(bool value,const char *why){if(!value){std::fprintf(stderr,"Failed: %s\n",why);std::exit(1);}}
int main(){
    Creature seller(321),other(222);auto fit=[](Creature &p,const char *n){auto &b=p.m_entityData;b.hostilityType=HostilityFriendlyNpc;b.classType=ClassWeaponVendor;b.spawnSlot={3,5,7};b.position={800,1300,18};strcpy_s(b.name,n);};
    fit(seller,"Road Smith");fit(other,"Road Smith");ticket::OldSlip old;old.seller=seller.m_id;old.zoneX=3;old.zoneY=5;
    old.item.category=ItemCategoryWeapon;old.item.id=WeaponBow;old.item.level=13;old.item.modifier=99;
    BytesIO prior;prior.write(&old,sizeof(old));prior.m_offset=0;ticket::Slip s;
    check(ticket::read(prior,s) && !s.maker.role && s.item==old.item && ticket::belongs(s,other),"original district receipt");
    s.maker=ticket::identify(seller);BytesIO bytes;bytes.write(&s,sizeof(s));bytes.m_offset=0;ticket::Slip cold;check(ticket::read(bytes,cold) && cold.maker.x==800 && cold.maker.z==18,"signed workbench");
    other.m_entityData.spawnSlot[2]=11;check(!ticket::belongs(cold,other),"another counter in the same room");
    other.m_entityData.spawnSlot[2]=7;other.m_entityData.position={790,1295,18};check(ticket::belongs(cold,other),"same maker after reloading with another id");
    other.m_entityData.classType=ClassArmorVendor;check(!ticket::belongs(cold,other),"different profession");
    seller.m_entityData.spawnSlot={-1,-1,0};s.maker=ticket::identify(seller);other.m_entityData.classType=ClassWeaponVendor;other.m_entityData.spawnSlot={-1,-1,0};
    other.m_entityData.position={802,1302,17};check(ticket::belongs(s,other),"named counter without a spawn record");
    other.m_entityData.position={802,1302,48};check(!ticket::belongs(s,other),"another storey");
    other.m_entityData.position={800,1300,18};strcpy_s(other.m_entityData.name,"Another smith");check(!ticket::belongs(s,other),"different maker");
    s.maker.role=247;BytesIO broken;broken.write(&s,sizeof(s));broken.m_offset=0;check(!ticket::read(broken,cold),"malformed new receipt");
    std::puts("PASS: earlier district ticket, original gear, named maker and coordinates, exact spawn identity, changed runtime id, different workshop and wrong floor.");
}
