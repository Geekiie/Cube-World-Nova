// Real regional source generation and the same authority response called by World::update.
#include "src/server/ExpeditionSurvey.h"
#include "cube/WorldBlocks.h"
#include "cube/SoundIds.h"
#include "src/cube/StreetWatch.inl"
#if __has_include("cube/TravelRemedies.h")
#include "cube/TravelRemedies.h"
#include "cube/MerchantBrowse.h"
#endif
#if __has_include("cube/MarketSaleBalance.h")
#include "cube/MarketSaleBalance.h"
#define NOVA_TOWN_SALE_BALANCE 1
#endif
#include <cassert>
#include <cstdio>
#include <memory>
#include <set>

using namespace cube;
using namespace cube::wollay;
using Position=plasma::Vector<3,Fixed>;

static void dress(Creature &actor,const Spawn &resident,const Position &position,const Region::Record *r)
{
    auto &e=actor.m_entityData;
    e.race=resident.race;e.classType=resident.classType;e.equipment=resident.equipment;e.appearance=resident.appearance;
    e.hp=100;e.level=resident.level;e.hostilityType=resident.hostilityType;e.questZone=resident.questZone;
    e.position=e.origin=position;actor.m_streetDuty=street_watch::duty(resident,r);
    actor.m_schedule=resident.schedule;
}

static void survey(int seed)
{
    auto world=std::make_unique<World>(nullptr,false);World &w=*world;
    w.m_spriteManager.loadSprites("");
    w.setup(seed,"working-street",seed==8675309?LayoutSource::FoldedHost:LayoutSource::RegionalHost);
    w.m_time=10*MarketHour;
    w.prepareArrival();
    int zx=int(w.m_spawnPoint[0])/256,zy=int(w.m_spawnPoint[1])/256;
    if(seed==8675309){zx=32580;zy=32764;}
    if(!w.zone(zx,zy))w.generateZone(zx,zy);
    const auto *r=w.getRecord(zx/8,zy/8);assert(r && r->kind==Region::Record::SceneryCity);
    const auto p=townPlan(r->seed,int(r->center[0]),int(r->center[1]),r->radius);
    const Spawn *guard=nullptr,*master=nullptr,*helper=nullptr;
    std::set<long long> ids;int counters=0,hands=0;
    for(int i=(p.cx-p.extent-12)/256;i<=(p.cx+p.extent+12)/256;++i)
        for(int j=(p.cy-p.extent-12)/256;j<=(p.cy+p.extent+12)/256;++j){
            if(!w.zone(i,j))w.generateZone(i,j);
            auto &z=*w.zone(i,j);
            for(int n=0;n<int(z.m_spawns.size());++n){
                auto *s=z.m_spawns[n];
                if(!s || s->questZone[0]!=p.cx || s->questZone[1]!=p.cy)continue;
                if((s->questZone[2]&0xffff00ff)==(0x57440000|Guard))guard=s;
                if((s->questZone[2]&0xffff0000)!=CrossworkTag)continue;
                assert(n<z.m_baseSpawnCount && ids.insert(s->creatureId).second && s->m_behavior);
                int x=int(s->position[0]),y=int(s->position[1]),h=int(s->position[2]);
                assert(w.getBlock(x,y,h-1,&z).isSolid());
                assert(!w.getBlock(x,y,h,&z).isSolid() && !w.getBlock(x,y,h+1,&z).isSolid());
                if(s->questZone[2]&1){++hands;helper=s;}
                else {
                    ++counters;master=s;assert(s->classType==ClassItemVendor);
                    bool food=false,goods=false;
                    for(const auto &tab:s->inventory.m_inventoryTabs)for(const auto &stack:tab){
                        food|=stack.quantity>0 && stack.item.category==ItemCategoryConsumable;
                        goods|=stack.quantity>0 && stack.item.category==ItemCategoryMaterial;
                    }
                    assert(food && goods);
                }
            }
        }
    std::printf("seed %d seat %d %d radius %.1f, paired street trades %d/%d\n",seed,p.cx,p.cy,r->radius,counters,hands);
    std::fflush(stdout);assert(counters>0 && hands==counters && guard && master && helper);
    assert(guard->equipment.weaponRight.id==WeaponSword && guard->equipment.weaponLeft.id==WeaponShield);
    // Use a real uncluttered section of public road alongside the generated work pitch.
    const auto local=wardLocal(p,int(master->position[0]),int(master->position[1]));
    WardPoint lane=std::abs(local.u)>std::abs(local.v)?WardPoint{local.u,0}:WardPoint{0,local.v};
    const int x=wardX(p,lane),y=wardY(p,lane);auto *z=w.zone(x/256,y/256);assert(z);
    const auto *f=w.getField(x,y,z);int h=f->m_baseZ+f->m_size-1;
    Position spot{Fixed(x)+.5f,Fixed(y)+.5f,Fixed(h+1)};
    Creature keeper(8011),worker(8012),hound(8013);
    dress(keeper,*guard,spot,r);dress(worker,*master,spot,r);
    assert(keeper.m_streetDuty==street_watch::Defender && worker.m_streetDuty==street_watch::Civilian);
    auto &dog=hound.m_entityData;dog.position=spot;
    const int axis=(std::abs(local.u)>std::abs(local.v))!=p.turn?0:1;
    dog.position[axis]+=Fixed(5);dog.hostilityType=HostilityEnemy;dog.race=RaceWolf;dog.hp=100;
    hound.m_opponentId=worker.m_id;
    w.m_creatures[hound.m_id]=&hound;
    ServerUpdates output;
    const Position ground=dog.position;
    dog.position[2]-=Fixed(10);assert(!street_watch::visible(w,worker,20));
    dog.position=ground;assert(street_watch::visible(w,worker,20)==&hound);
    assert(street_watch::respond(w,keeper,200,output));assert(keeper.m_aggro.count(hound.m_id));
    assert(street_watch::respond(w,worker,200,output));
#ifdef NOVA_LIVE_TRAVELER_MEDICINES
    assert(street_watch::classify(ClassRunekeeper)==street_watch::Defender);
    assert(worker.m_entityData.classType==master->classType && shopping::takingCover(worker));
#endif
    assert(worker.m_streetActive && street_watch::distance(worker.m_streetCover,ground)>street_watch::distance(spot,ground));
    dog.hp=0;w.m_clock+=4200;assert(!street_watch::respond(w,worker,200,output));
    assert(!worker.m_streetActive && worker.m_streetThreat==0);
#ifdef NOVA_LIVE_TRAVELER_MEDICINES
    assert(worker.m_entityData.classType==master->classType && !shopping::takingCover(worker));
#endif
    w.m_creatures.erase(hound.m_id);
}
#ifdef NOVA_TOWN_SALE_BALANCE
static void savedCounterAndWalk()
{
    Database db;
    const std::string file="working-street-sale.db";
    assert(db.open(file));
    const int zx=18,zy=32;
    assert(db.erase(market_sale::key(zx,zy)));
    MarketStock stock;stock.delivery=480;stock.units=6;stock.place=UnderCover;
    assert(db.writeAtomically([&]{return market_sale::store(db,zx,zy,480,5);}));
    assert(!db.writeAtomically([&]{return market_sale::store(db,zx,zy,480,4) && false;}));
    db.close();assert(db.open(file));
    market_sale::restore(db,zx,zy,stock);
    assert(stock.units==5 && stock.place==UnderCover);
    stock.units=4;market_sale::restore(db,zx,zy,stock);assert(stock.units==4);
    stock.delivery++;stock.units=6;market_sale::restore(db,zx,zy,stock);assert(stock.units==6);
    db.close();

    auto w=std::make_unique<World>(nullptr,false);
    Creature c(38);c.clearPath();
    const plasma::Vector<3,int> start{85,64,7},direct{86,64,7},side{85,65,7},end{87,64,7};
    c.m_pathStart=Position(start);c.m_pathGoal=Position(end);
    c.setPathNode(85,64,7,{1,45,45,start});
    c.setPathNode(86,64,7,{20,30,50,start});
    c.setPathNode(85,65,7,{10,40,50,start});
    c.setPathNode(87,64,7,{56,0,56,direct});
    assert(c.m_pendingPathNodes.size()==4);
    assert((std::next(c.m_pendingPathNodes.begin())->second==Creature::PathKey{85,65,7}));
    w->finishPathSearch(&c);assert(c.m_path.size()==3 && *std::next(c.m_path.begin())==direct);
    w->finishPathSearch(&c);assert(c.m_path.size()==3);
    c.setPathNode(87,64,7,{38,0,38,side});
    assert((c.m_pendingPathNodes.begin()->second==Creature::PathKey{87,64,7}));
    assert(c.m_pendingPathNodes.size()==4);
    w->finishPathSearch(&c);assert(c.m_path.size()==3 && *std::next(c.m_path.begin())==side);
    assert(!w->continuePathSearch(&c) && !c.isPathNodePending(87,64,7));
}
#endif
int main(){
    survey(2015);survey(8675309);
#ifdef NOVA_TOWN_SALE_BALANCE
    savedCounterAndWalk();
#endif
}
