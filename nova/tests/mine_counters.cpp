// Match the working table, actual merchant inventory and native cooking formula.
#include "cube/MineCounter.h"
#include "cube/Formula.h"
#include "cube/World.h"
#include "cube/Spawn.h"
#if __has_include("cube/CavernVisibility.h")
#include "cube/CavernVisibility.h"
#include "cube/SpeechBubbleFrame.h"
#endif
#include <cassert>
#include <cstdio>
#include <cwchar>
#include <memory>
#include <set>
#include <string>
using namespace cube;
int main() {
#if __has_include("cube/CavernVisibility.h")
    using cavern_air::drawDistance;
    std::set<float> mineRanges,scarRanges;
    for(int theme=0;theme<6;++theme) {
        const float mine=drawDistance(550.f,1.f,theme,false);
        const float scar=drawDistance(550.f,1.f,theme,true);
        mineRanges.insert(mine);scarRanges.insert(scar);
        assert(mine>96.f && scar>mine && scar<320.f);
        assert(drawDistance(42.f,.6f,theme,false)==42.f);
        assert(drawDistance(700.f,.6f,theme,false)==mine);
    }
    assert(mineRanges.size()==6 && scarRanges.size()==6);
    assert(drawDistance(520.f,.5f,-1,false)==260.f);
    assert(drawDistance(520.f,1.f,-1,false)==520.f);
    std::printf("Six finite gallery horizons and six larger Scar horizons stay stable as terrain streams, preserve first-load range, rain and map visibility.\n");
#ifdef NOVA_MERCHANT_SPEECH_FRAME
    for(auto screen: {std::pair<int,int>{640,480},{800,600},{1024,768},{1280,720},{1920,1009},{2560,1440}}) {
        const float width=float(screen.first),height=float(screen.second);
        const float x=(width-400.f)*.5f,y=height*.5f-284.f;
        const auto at=speech_frame::merchantOrigin(width,height,x,y,400.f,284.f);
        assert(at.x>=0 && at.y>=0 && at.x+speech_frame::width<=width && at.y+speech_frame::height<=height);
        assert(at.x+speech_frame::width<=x || at.y+speech_frame::height<=y-42.f || at.y>=y+284.f);
        assert(at.x+speech_frame::width<=x+410.f);
    }
    std::printf("Native full seven-line merchant frame fits outside both stock and inventory on six viewport sizes including 1920 x 1009.\n");
#endif
#endif
    auto world=std::make_unique<World>(nullptr,false);
    world->m_spriteManager.loadSprites("");
    world->setup(2015,"undertakings",LayoutSource::LivingHost);
    assert(world->m_database.open(":memory:"));
    constexpr int tx=8340608,ty=8387712;
    world->generateZone(tx/256,ty/256);
    auto *zone=world->zone(tx/256,ty/256);
    assert(zone && zone->m_depthPlan.count==14);
    std::set<int> themes,stockedFloors;
    std::set<std::wstring> greetings;
    for(auto *spawn:zone->m_spawns) {
        const int theme=mine_counter::theme(spawn->questZone[2]);
        if(theme<0)continue;
        const int floor=town_depths::floorOf(spawn->questZone[2]);
        assert(stockedFloors.insert(floor).second && spawn->classType==ClassItemVendor);
        const auto &offers=spawn->inventory.m_inventoryTabs.front();
        assert(offers.size()>mine_counter::Samples);
        constexpr int stock=mine_counter::Samples-mine_counter::Meal;
        for(int i=0;i<stock;++i) {
            assert(offers[i].quantity==1 && offers[i].item.price()>0);
            assert(fieldcraft::itemIndex(offers[i].item)==mine_counter::item(theme,i+mine_counter::Meal));
        }
        Formula recipe;
        assert(fieldcraft::formula(offers.front().item,recipe));
        assert(recipe.workstationRequired==WorkstationCampfire && recipe.ingredients.size()==2);
        assert(recipe.ingredients.front().item==fieldcraft::catalogItem(mine_counter::item(theme,mine_counter::Specimen)));
        assert(recipe.ingredients.back().item==fieldcraft::catalogItem(mine_counter::item(theme,mine_counter::Herb)));
        const int direction=floor%2?-1:1;
        const auto *counter=(const Zone::Object*)nullptr;
        for(const auto &object:zone->m_objects)if(object.unused38==mine_counter::Mark+theme &&
            int(object.position[0])==tx-direction*20 && int(object.position[1])==ty+22 &&
            std::abs(float(object.position[2]-spawn->position[2]))<5.f){counter=&object;break;}
        assert(counter && counter->type==StaticObjectCounter && counter->size[0]>3.f);
        auto old=counter->position;old[2]=Fixed(zone->m_depthGrade-36-floor*36+1);
        assert(town_depths::savedCounterTheme(*world,old)==theme);
        old[0]+=Fixed(1);
        assert(town_depths::savedCounterTheme(*world,old)<0);
        Creature clerk(55);
        clerk.m_entityData.questZone=spawn->questZone;
        const wchar_t *speech=town_depths::dialogue(clerk,true);
        assert(speech && std::wcslen(speech)>30);
        greetings.insert(speech);themes.insert(theme);
        Inventory oldShelf;
        oldShelf.add(offers.back().item,0);
        fieldcraft::stockMineCounter(oldShelf,theme);
        const auto size=oldShelf.m_inventoryTabs.front().size();
        fieldcraft::stockMineCounter(oldShelf,theme);
        assert(oldShelf.m_inventoryTabs.front().size()==size && size==stock+1);
    }
    assert(themes.size()==6 && greetings.size()==6 && stockedFloors.size()==14);
    std::printf("Two prepared local goods in each of fourteen real mine shops, six distinct greetings, six campfire dishes with their foraged ingredients, fourteen display counters at their current and legacy positions, old inventories repaired idempotently.\n");
}
