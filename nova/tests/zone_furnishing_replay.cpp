// The production zone serializer reads each prior fixed layout from its real
// bytes, followed immediately by the persisted handcart cargo.
#include "cube/World.h"
#include "cube/Serializer.h"
#include "cube/Zone.h"
#include "cube/GuildSurveyFinds.h"
#include <cstdio>
#include <memory>
#include <utility>

using namespace cube;

static bool furnishingPrefixReplay() {
    auto world=std::make_unique<World>(nullptr,false);
    auto layout=std::make_unique<Zone>();
    layout->m_depthTownX=128;
    auto append=[&](int tag) {
        Zone::Object model;model.type=StaticObjectSack;model.unused38=tag;
        model.active=StaticObjectInactive;layout->m_objects.push_back(model);
    };
    auto snapshot=[&](){
        BytesIO save;Serializer(&save).saveZone(layout.get());save.m_offset=0;return save;
    };
    // There were two settled fixtures, then an inn hearth, one hill shell, and
    // four survey instruments. A deployed travel camp follows the fixed range.
    append(0);append(0);
    layout->m_market.delivery=17;layout->m_market.units=3;layout->m_market.place=wollay::RollingIn;
    layout->m_market.cartX=58;layout->m_market.cartY=61;
    auto original=snapshot();
    layout->m_innHearthSlot=int(layout->m_objects.size());append(0);
    auto withHearth=snapshot();
    layout->m_sleepingHill.fossil=int(layout->m_objects.size());append(0);
    auto withShell=snapshot();
    for(int f=0;f<4;++f) append(guild::SurveyFindTag|(f<<8)|f);
    auto current=snapshot();
    layout->m_travelCampBase=int(layout->m_objects.size());
    append(0);
    auto deployed=snapshot();
    bool ok=current.m_data==deployed.m_data;
    auto restored=[&](BytesIO &save,int prefix){
        for(auto &model:layout->m_objects)model.active=StaticObjectActive;
        layout->m_market={};save.m_offset=0;
        Serializer(&save).loadZone(world.get(),layout.get());
        bool same=layout->m_market.delivery==17 && layout->m_market.units==3 &&
            layout->m_market.cartX==58 && layout->m_market.cartY==61 && layout->m_market.place==wollay::RollingIn;
        for(int i=0;i<int(layout->m_objects.size());++i)
            same &= layout->m_objects[i].active==(i<prefix?StaticObjectInactive:StaticObjectActive);
        return same;
    };
    for(auto sample:{std::make_pair(&original,2),{&withHearth,3},{&withShell,4},{&current,8},{&deployed,8}})
        ok &= restored(*sample.first,sample.second);
    // The save writer records only fixed objects. An unrecognized partial
    // instrument suffix must still leave the entire generated layout intact.
    layout->m_travelCampBase=6;auto unmatched=snapshot();
    layout->m_travelCampBase=8;ok &= restored(unmatched,0);
    // An ancient gate, landmark, sky reach and tower may have been added on different visits.
    // Repeat each historical read with a pitched camp attached and with the camp packed.
    layout->m_objects.resize(8); layout->m_travelCampBase=-1;
    for(auto &o:layout->m_objects)o.active=StaticObjectInactive;
    layout->m_ancientFirstObject=8;append(0);auto ruins=snapshot();
    layout->m_landmarkFirstObject=9;append(0);auto landmark=snapshot();
    layout->m_reachFirstObject=10;append(0);auto sky=snapshot();
    layout->m_towerFirstObject=11;append(0);auto tower=snapshot();
    for(int camp=0;camp<2;++camp) {
        if(camp){layout->m_travelCampBase=12;append(0);}
        for(auto sample:{std::make_pair(&original,2),{&withHearth,3},{&withShell,4},{&current,8},
                         {&ruins,9},{&landmark,10},{&sky,11},{&tower,12},{&unmatched,0}})
            ok &= restored(*sample.first,sample.second);
    }
    std::printf("Historical furnishing states and cart cargo across ruins, landmarks, sky reaches and towers, with and without a deployed camp: %s.\n",ok?"passed":"FAILED");
    return ok;
}

int main() {
    return furnishingPrefixReplay()?0:1;
}
