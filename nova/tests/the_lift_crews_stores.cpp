#include "WollayScar.cpp"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
using namespace cube::wollay;
namespace deep=cube::wollay::abyss;
static void check(bool ok,const char *why) {
    if(!ok){std::fprintf(stderr,"Failed: %s\n",why);std::exit(1);}
}
int main() {
    auto heap=std::make_unique<World>(nullptr,false);auto &w=*heap;
    w.m_name="The lower landing";w.m_livingGeography=true;w.m_marketTerritories=7;w.m_hasMarketWard=true;
    check(w.m_database.open("under-the-hush.db"),"scratch journal");
    w.m_regions[0][0]=new Region;auto *z=new Zone;w.m_regions[0][0]->m_zones[0][0]=z;
    z->m_position={0,0};z->m_scarBasin=31;z->m_scarInstance=31;z->m_scarPageLoaded=true;
    for(int x=34;x<=48;++x)for(int y=34;y<=48;++y)w.setBlock(x,y,20,solidCube,z);
    Zone::Object sack;sack.position={40,40,20};sack.type=StaticObjectSack;sack.size={1.5f,1.5f,2};
    sack.unused38=ScarMark|int(ScarStation::Cache);z->m_objects.push_back(sack);
    Creature traveler(8),guest(9);traveler.m_legacySeal[0]=44;guest.m_legacySeal[0]=45;
    ScarLedger progress;progress.active=31;progress.deepest=50;progress.anchor=25;
    auto save=[&](Creature &p) {
        const auto key=cube::traveler::key("nova/living-world/scar/",p.m_legacySeal.data());
        check(w.m_database.write(key,reinterpret_cast<const char*>(&progress),sizeof(progress)),"save descent");
    };
    for(auto *p:{&traveler,&guest}) {
        strcpy_s(p->m_entityData.name,p==&traveler?"Fen":"Birch");
        p->m_entityData.hostilityType=HostilityPlayer;p->m_entityData.hp=10;
        p->m_entityData.appearance.size={1,1,2};p->m_entityData.position={42,40,21};save(*p);
    }
    ServerUpdates out;size_t priorDrops=0;
    auto act=[&](Creature &p,int choice=0,int expected=0,int index=0) {
        priorDrops=z->m_items.size();out.scarPassages.clear();out.items.clear();out.pickedUpItems.clear();
        Interaction a;a.type=InteractionUseObject;a.position={0,0,index};
        std::memcpy(a.homeOwner,p.m_legacySeal.data(),16);
        if(choice){a.homeRevision=deep::StationMark+choice;a.pickupKey=deep::stationStamp(z->m_scarInstance,choice,expected);}
        operateScar(w,*z,p,a,out);
    };
    act(traveler);check(out.scarPassages.size()==1 && out.scarPassages.back().reply==deep::StationPage &&
                          out.scarPassages.back().discoveries==7 && (z->m_items.size()==priorDrops && out.pickedUpItems.empty()),"quiet full cache");
    act(traveler,deep::TakeDraught,7);check((z->m_items.size()==priorDrops+1 && z->m_items.back().reservedId==traveler.m_id && out.pickedUpItems.empty()) && z->m_items.back().item.id==ConsumableLifePotion,"single draught");
    act(traveler,deep::TakeDraught,7);check((z->m_items.size()==priorDrops && out.pickedUpItems.empty()) && out.scarPassages.back().discoveries==6,"stale selection refreshes");
    deep::forget(w);act(traveler);
    check(out.scarPassages.back().discoveries==6,"cold reopening");
    act(guest);check(out.scarPassages.back().discoveries==7,"personal co-op share");
    act(traveler,deep::TakeBroth,6);check((z->m_items.size()==priorDrops+1 && z->m_items.back().reservedId==traveler.m_id && out.pickedUpItems.empty()) && z->m_items.back().item.id==ConsumableGlowcapBroth,"take broth");
    act(traveler,deep::PackStores,2);check((z->m_items.size()==priorDrops+2 && out.pickedUpItems.empty()) && out.scarPassages.back().archiveDone==0,"pack both remaining bottles");
    act(traveler);check(out.scarPassages.back().move==1 && (z->m_items.size()==priorDrops && out.pickedUpItems.empty()),"empty cache");
    const auto historic=deep::cacheKey(31,guest.m_legacySeal.data());const char oldTaken=1;
    check(w.m_database.write(historic,&oldTaken,1),"old cache");
    act(guest);check(out.scarPassages.back().move==1,"historical claim remains empty");
    const char damaged=4;check(w.m_database.write(historic,&damaged,1),"damaged record");
    act(guest);check(out.scarPassages.back().move==3 && (z->m_items.size()==priorDrops && out.pickedUpItems.empty()),"unknown record protected");
    z->m_scarInstance=40;z->m_scarBasin=40;progress.active=40;progress.anchor=50;save(traveler);
    auto &stone=z->m_objects.front();stone.type=StaticObjectRuneStone;stone.unused38=ScarMark|int(ScarStation::Shrine);
    z->m_scarGate=1;act(traveler);check(out.scarPassages.back().reply==deep::ShrinePage && out.scarPassages.back().move==1,"sealed shrine");
    z->m_scarGate=2;act(traveler);check(out.scarPassages.back().reply==deep::StationPage && out.scarPassages.back().anchor==50 && (z->m_items.size()==priorDrops && out.pickedUpItems.empty()),"read stone and prior anchor");
    traveler.m_entityData.position={75,40,21};act(traveler,deep::RestHere);
    check((z->m_items.size()==priorDrops && out.pickedUpItems.empty()) && out.scarPassages.empty(),"out of reach");
    traveler.m_entityData.position={42,40,21};act(traveler,deep::RestHere);
    check((z->m_items.size()==priorDrops+1 && z->m_items.back().reservedId==traveler.m_id && out.pickedUpItems.empty()) && out.scarPassages.back().reply==deep::ShrinePage && out.scarPassages.back().anchor==50,"first rest gives relic and preserves higher anchor");
    act(traveler,deep::RestHere);check((z->m_items.size()==priorDrops && out.pickedUpItems.empty()) && out.scarPassages.back().move==4,"quiet repeat visit");
    std::puts("PASS: first look, one draught, broth, stale choice, cold stock, remaining bottles, co-op shares, old and damaged records, sealed stone, physical reach and one shrine relic.");
    return 0;
}
