#include "WollayHome.cpp"
#include <memory>
#include <cstdio>
#include <cstdlib>
using namespace cube;
using namespace cube::wollay;
static void check(bool value,const char *s){if(!value){std::fprintf(stderr,"Failed: %s\n",s);std::exit(1);}}
int main() {
    auto heap=std::make_unique<World>(nullptr,false);auto &w=*heap;w.m_name="An old cottage";check(w.m_database.open("house.db"),"db");
    w.m_regions[0][0]=new Region;auto *z=new Zone;z->m_position={0,0};w.m_regions[0][0]->m_zones[0][0]=z;
    Zone::Object o;o.type=StaticObjectStatue;o.unused38=0x484f0100|Deed;o.position={64,64,16};o.size={2,2,2};
    z->m_objects.push_back(o);
    Cottage h;h.owner[0]=19;h.tier=1;h.revision=8;
    check(w.m_database.write(houseKey,reinterpret_cast<const char*>(&h),sizeof(h)),"older deed");
    Creature p(28);p.m_entityData.hostilityType=HostilityPlayer;p.m_entityData.hp=40;p.m_entityData.position={64,62,16};p.m_legacySeal=h.owner;
    Interaction a;a.type=InteractionUseObject;a.position={0,0,0};a.homeOwner[0]=19;a.pickupKey=177;a.unused12a=cottage_card::Read;
    Zone::ZoneItem log;log.dropDay=2;log.rotation=0;log.item.category=ItemCategoryMaterial;log.item.id=MaterialItemLog;log.position={64,62,16};
    for(int i=0;i<3;++i)z->m_items.push_back(log);log.reservationMs=100;z->m_items.push_back(log);
    ServerUpdates out;std::set<Zone*> changed;
    auto use=[&]{operateHome(w,*z,p,a,out,changed);};
    use();check(out.scarPassages.size()==1 && out.scarPassages.back().anchor==3 && out.scarPassages.back().depth==8 &&
        out.scarPassages.back().discoveries==177 && out.scarPassages.back().archiveDone==cottage_card::Keeper &&
        z->m_items.size()==4 && changed.empty(),"read only; three available logs");
    a.homeOwner[0]=27;use();check(out.scarPassages.size()==1,"other seal on request");
    p.m_legacySeal[0]=27;use();check(out.scarPassages.back().archiveDone==cottage_card::Guest && !out.scarPassages.back().anchor,"visitor card");
    a.unused12a=cottage_card::Choose;a.homeRevision=8;use();check(z->m_items.size()==4 && changed.empty(),"visitor cannot pay");
    p.m_legacySeal[0]=a.homeOwner[0]=19;a.homeRevision=7;use();check(z->m_items.size()==4,"old revision");
    a.homeRevision=8;use();check(z->m_items.size()==1 && z->m_items.front().reservationMs==100 && changed.count(z),"explicit building order");
    w.m_database.close();check(w.m_database.open("house.db"),"reopen");Cottage after;check(load(w,after) && after.tier==2 && after.revision==9 && after.owner==h.owner,"durable east wing");
    use();check(z->m_items.size()==1 && out.scarPassages.back().layer==2,"repeated order");
    auto n=out.scarPassages.size();p.m_entityData.position={110,64,16};a.unused12a=cottage_card::Read;use();check(out.scarPassages.size()==n,"left the deed");
    std::puts("PASS: original deed, read-only visitor and owner cards, reachable logs, explicit expansion, duplicate order, cold save, out-of-reach reader.");
}
