#include "WollayHome.cpp"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;using namespace cube::wollay;
static void check(bool value,const char *s){if(!value){std::fprintf(stderr,"Failed: %s\n",s);std::exit(1);}}
int main(){
    auto heap=std::make_unique<World>(nullptr,false);auto &w=*heap;w.m_name="An offered companion";check(w.m_database.open("offering.db"),"db");
    w.m_regions[0][0]=new Region;auto *z=new Zone;z->m_position={0,0};w.m_regions[0][0]->m_zones[0][0]=z;
    Zone::Object berth;berth.type=StaticObjectShelter;berth.unused38=0x484f0200|Berth;berth.position={40,40,18};berth.size={2,2,2};
    z->m_objects.push_back(berth);Cottage h;h.owner[0]=15;h.tier=2;h.revision=66;
    check(w.m_database.write(houseKey,reinterpret_cast<const char*>(&h),sizeof(h)),"house");Creature p(15);p.m_entityData.hostilityType=HostilityPlayer;
    p.m_entityData.hp=20;p.m_entityData.position={40,39,18};p.m_legacySeal=h.owner;
    auto drop=[&](int id,int x){Zone::ZoneItem i;i.dropDay=4;i.rotation=0;i.item.category=ItemCategoryPet;i.item.id=static_cast<unsigned char>(id);
        i.item.level=5;i.item.spiritCount=1;i.item.spirits[0].level=17;i.item.modifier=4321;i.position={x,40,18};z->m_items.push_back(i);};
    drop(4,39);drop(0,43);drop(7,41);z->m_items.back().reservationMs=300;drop(8,55);
    Interaction a;a.position={0,0,0};a.type=InteractionUseObject;a.homeRevision=66;a.homeOwner[0]=15;a.pickupKey=803;a.unused12a=cottage_card::Read;
    ServerUpdates out;std::set<Zone*> changed;
    auto use=[&]{out.scarPassages.clear();operateHome(w,*z,p,a,out,changed);};use();
    check(out.scarPassages.size()==3 && out.scarPassages.front().anchor==2,"only two usable offerings");
    auto page=out.scarPassages.back();check(page.move==1 && cottage_card::appearance(page).id==0,"named further companion");
    a.unused12a=cottage_card::Choose;a.item.modifier=page.move;a.item.formulaCategory=int(static_cast<unsigned long long>(page.deepest)>>32);
    z->m_items[1].item.spirits[0].level=18;use();check(changed.empty() && z->m_items.size()==4,"modified spirit level prevented transfer");
    z->m_items[1].item.spirits[0].level=17;z->m_items[1].position[2]+=Fixed(1);use();check(changed.empty(),"moved offering");
    z->m_items[1].position[2]-=Fixed(1);z->m_items[1].reservationMs=2;use();check(changed.empty(),"new reservation");
    z->m_items[1].reservationMs=0;use();check(z->m_items.size()==3 && z->m_items[0].item.id==4 && changed.count(z),"selected further companion alone");
    check(occupiedDisplay(z->m_objects[0]) && !exhibited(z->m_objects[0]),"zero-valued display retained");
    check(out.scarPassages.back().reply==cottage_card::Display && cottage_card::appearance(out.scarPassages.back()).level==5,"display named");
    a.homeRevision=67;a.item={};use();check(z->m_items.size()==4 && (z->m_items.back().flags&HomeDeliveryFlag) &&
        z->m_items.back().item.spirits[0].level==17 && !occupiedDisplay(z->m_objects[0]),"collect original companion");
    std::puts("PASS: sorted nearby pets, distant and reserved excluded, precise far offering, moved/changed/re-reserved rejection, actual zero-valued display and private return.");
}
