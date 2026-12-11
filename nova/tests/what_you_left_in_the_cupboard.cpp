#include "WollayHome.cpp"
#include <memory>
#include <cstdio>
#include <cstdlib>
using namespace cube;using namespace cube::wollay;
static void check(bool value,const char *s){if(!value){std::fprintf(stderr,"Failed: %s\n",s);std::exit(1);}}
int main(){
    auto heap=std::make_unique<World>(nullptr,false);auto &w=*heap;w.m_name="The full cupboard";check(w.m_database.open("shelves.db"),"db");
    w.m_regions[0][0]=new Region;auto *z=new Zone;z->m_position={0,0};w.m_regions[0][0]->m_zones[0][0]=z;
    Zone::Object o;o.type=StaticObjectCupboard;o.unused38=0x484f0200|Withdraw;o.position={51,52,17};o.size={2,2,2};z->m_objects.push_back(o);
    Cottage h;h.owner[0]=24;h.tier=2;h.revision=137;h.count=24;
    for(int i=0;i<h.count;++i){auto &s=h.stored[i];s.category=ItemCategoryWeapon;s.id=WeaponBow;s.flags=1;s.level=short(3+i);
        s.modifier=0xfa123419u+i;s.formulaCategory=0x10203040+i;s.rarity=i%4;s.material=11;
        s.spiritCount=1;s.spirits[0].position={1,2,3};s.spirits[0].level=10+i;s.spirits[0].material=6;}
    check(w.m_database.write(houseKey,reinterpret_cast<const char*>(&h),sizeof(h)),"stock");
    Creature p(9);p.m_entityData.hostilityType=HostilityPlayer;p.m_entityData.hp=60;p.m_entityData.position={51,50,17};p.m_legacySeal=h.owner;
    Interaction a;a.position={0,0,0};a.type=InteractionUseObject;a.homeOwner[0]=24;a.pickupKey=91;a.unused12a=cottage_card::Read;
    ServerUpdates out;std::set<Zone*> changed;
    auto use=[&]{out.scarPassages.clear();operateHome(w,*z,p,a,out,changed);};use();
    check(out.scarPassages.size()==25 && out.scarPassages.front().deepest==24,"every shelf");
    for(const auto &r:out.scarPassages)if(r.reply==cottage_card::Shelf){auto copy=cottage_card::appearance(r);auto expected=h.stored[r.move];
        check(copy.category==expected.category && copy.id==expected.id && copy.formulaCategory==expected.formulaCategory &&
            copy.modifier==expected.modifier && copy.level==expected.level && copy.rarity==expected.rarity && copy.flags==expected.flags && r.discoveries==91,"item appearance");}
    a.homeOwner[0]=p.m_legacySeal[0]=7;use();check(out.scarPassages.size()==1 && out.scarPassages.front().archiveDone==cottage_card::Guest,"guests see no item rows");
    a.homeOwner[0]=p.m_legacySeal[0]=24;a.unused12a=cottage_card::Choose;a.homeRevision=137;a.item.modifier=24;use();check(z->m_items.empty(),"bad slot");
    a.item.modifier=7;use();check(z->m_items.size()==1 && z->m_items[0].item==h.stored[7] && z->m_items[0].item.spirits[0].level==17 &&
        (z->m_items[0].flags&HomeDeliveryFlag),"exact seventh-index weapon");
    use();check(z->m_items.size()==1,"old page cannot lift shifted weapon");
    w.m_database.close();check(w.m_database.open("shelves.db"),"cold reopen");Cottage saved;check(load(w,saved) && saved.count==23 && saved.revision==138,"stock persisted");
    for(int i=0;i<saved.count;++i)check(saved.stored[i].modifier==h.stored[i+(i>=7)].modifier,"shelf order");
    std::puts("PASS: full 24-place page, original naming fields, visitor privacy, middle slot, complete spirit, stale selection, private return, preserved order on cold reopen.");
}
