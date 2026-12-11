#include "WollayScar.cpp"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;using namespace cube::wollay;
static void check(bool b,const char *s){if(!b){std::fprintf(stderr,"%s\n",s);std::exit(1);}}
int main(){
    auto w=std::make_unique<World>(nullptr,false);check(w->m_database.open("berth.db"),"storage");w->m_day=47;
    auto floor=std::make_unique<Zone>();auto &z=*floor;z.m_position={3,2};z.m_scarBed=21;z.m_scarCeiling=14;z.m_scarInstance=340;z.m_scarPageLoaded=true;
    Zone::ZoneItem d;d.position=pageOrigin(z);d.item=abyss::relic(2,30);d.spawnKey=91;d.reservedId=7;d.reservationMs=8500;strcpy_s(d.reservedName,"Kit");
    z.m_items.push_back(d);d.reservedId=8;strcpy_s(d.reservedName,"Tarn");z.m_items.push_back(d);
    check(saveDeepScar(*w,z),"save two at same site");
    z.m_items.clear();z.m_position={5,6};check(restorePage(*w,z) && z.m_items.size()==2,"moved floor");
    const auto &first=z.m_items[0],&second=z.m_items[1];
    check(first.position==pageOrigin(z) && first.pickupKey()!=second.pickupKey() && first.pickupKey()!=0,"two exact pickup identities after moving");
    check(first.availableTo(7,"Kit") && !first.availableTo(8,"Tarn") && second.availableTo(8,"Tarn") && second.reservationMs==8500,"separate holds");
    BytesIO saved;check(w->m_database.read(pageKey(z),saved),"saved page");saved.m_data.pop_back();
    check(w->m_database.write(pageKey(z),saved),"truncated write");z.m_items.clear();check(!restorePage(*w,z) && z.m_items.empty(),"no partial restoration");
    BytesIO old;putPage(old,oldPageMagic);putPage(old,z.m_scarInstance);int n=2,zero=0;putPage(old,n);for(int i=0;i<3;++i)putPage(old,zero);
    SavedDrop earlier{};earlier.item=d.item;earlier.day=-1;earlier.offset={0,0,0};putPage(old,earlier);putPage(old,earlier);
    check(w->m_database.write(pageKey(z),old) && restorePage(*w,z) && z.m_items.size()==2,"existing world");
    check(z.m_items[0].pickupKey()!=z.m_items[1].pickupKey() && !z.m_items[0].reservationMs,"disambiguated legacy items");
    z.m_items[0].reservedId=7;strcpy_s(z.m_items[0].reservedName,"Kit");z.m_items[0].reservationMs=2000;
    check(saveDeepScar(*w,z),"migrate");z.m_items.clear();w->m_day+=3;
    check(restorePage(*w,z) && z.m_items.size()==2 && z.m_items[0].availableTo(8,"Tarn"),"past-day reservation expires");
    std::puts("PASS: two identical pieces, separate owners, another physical berth, short page, legacy migration and expired claim.");
}
