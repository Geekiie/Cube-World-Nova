#include "cube/WollayCrafting.h"
#include "cube/WollayLegends.h"
#include "cube/WollayLegendRoute.h"
#include "cube/TravelCamp.h"
#include "cube/ServerUpdates.h"
#include "cube/RaceIds.h"
#include "cube/WildCompanion.h"
#include <cassert>
#include <cstdio>
#include <memory>

int main() {
    using namespace cube;
    auto w=std::make_unique<World>(nullptr,false);
    Creature owner(1),castle(2),bull(3),ordinary(4);
    w->m_localPlayer=&owner;
#ifdef NOVA_CARRIED_RESTORATION
    {
        Item fragment, artifact;
        fragment.category=artifact.category=ItemCategoryMaterial;
        fragment.id=MaterialArtifactSeal; artifact.id=MaterialRestoredArtifact;
        assert(fragment.price()==6 && artifact.price()==28);
        shopping::PersonalSales sources;
        sources.record(2015,"Willow",1942,artifact);
        sources.record(2015,"Willow",812,fragment);
        assert(sources.find(2015,"Willow",1942,0)->item==artifact);
        assert(sources.find(2015,"Other",1942,0)==sources.recent.end());
        assert(sources.find(3,"Willow",1942,0)==sources.recent.end());
        BytesIO bytes; sources.write(bytes); bytes.m_offset=0;
        shopping::PersonalSales cold; cold.read(bytes);
        auto sale=cold.find(2015,"Willow",1942,0);
        assert(sale!=cold.recent.end() && sale->item==artifact && sale->paid==28);
        cold.recent.erase(sale);
        assert(cold.find(2015,"Willow",1942,0)==cold.recent.end());
        bytes.m_data.pop_back(); bytes.m_offset=0;
        shopping::PersonalSales corrupt; corrupt.read(bytes); assert(corrupt.recent.empty());
        Inventory stock; stock.m_copperBalance=2;
        Item leftover; leftover.category=ItemCategoryLeftovers; leftover.material=ItemMaterialIceSpirit;
        stock.add(leftover);
        const int tab=stock.itemTab(leftover);
        stock.m_inventoryTabs[tab][0].quantity=2;
        Item spirit;
        assert(!wollay::reclaimSpirits(stock,tab,0,4,5,spirit));
        assert(stock.m_inventoryTabs[tab][0].quantity==2 && stock.m_copperBalance==2);
        assert(wollay::reclaimSpirits(stock,tab,0,2,7,spirit));
        assert(stock.m_inventoryTabs[tab][0].quantity==1 && !stock.m_copperBalance);
        int received=0;
        for(const auto &row:stock.m_inventoryTabs)for(const auto &stack:row)
            if(stack.item==spirit)received+=stack.quantity;
        assert(received==7 && spirit.material==ItemMaterialIceSpirit);
    }
#endif
    auto &bag=owner.m_inventory;
    Item fiber;fiber.category=ItemCategoryMaterial;fiber.id=MaterialItemFiber;fiber.material=ItemMaterialPlant;
    Item merchant=fiber;merchant.material=0;merchant.level=3;
    Item marked=fiber;marked.modifier=0x4f59ab21u;
    Item timber;timber.category=ItemCategoryMaterial;timber.id=MaterialItemLog;timber.material=ItemMaterialWood;
    for(int i=0;i<3;++i)bag.add(fiber);
    bag.add(merchant);
    // A ground parcel stores its count in level. The inventory preserves its
    // material and converts a three-fiber parcel into three rank-one units.
    merchant.level=1;
    bag.add(marked);bag.add(timber);
    Item roll;roll.category=ItemCategorySpecial;roll.id=wollay::CampKit;roll.material=ItemMaterialWood;
    Item pipe=roll;pipe.id=wollay::ReedPipe;
    assert(roll.price()==64 && pipe.price()==12);
    auto quantity=[&](const Item &item) {
        int result=0;
        for(const auto &tab:bag.m_inventoryTabs)for(const auto &stack:tab)if(stack.item==item)result+=stack.quantity;
        return result;
    };
    Formula needsWood;assert(w->findFormula(roll,needsWood));Item result;bool extra=false;
    assert(needsWood.workstationRequired==WorkstationNone && needsWood.ingredients.size()==3);
    assert(wollay::completeRecipe(*w,owner,needsWood,result,extra)==wollay::MissingIngredients);
    assert(quantity(merchant)+quantity(fiber)==6 && quantity(timber)==1);
    bag.add(timber);
    Formula enough;assert(w->findFormula(roll,enough));
    assert(wollay::completeRecipe(*w,owner,enough,result,extra)==wollay::Crafted && result==roll);
    assert(quantity(roll)==1 && quantity(timber)==0 && quantity(fiber)+quantity(merchant)==0 && quantity(marked)==1);
    bag.add(merchant);bag.add(merchant);bag.add(timber);
    Formula whistle;assert(w->findFormula(pipe,whistle));
    assert(wollay::completeRecipe(*w,owner,whistle,result,extra)==wollay::Crafted && result==pipe);
    assert(quantity(marked)==1 && quantity(pipe)==1);
    castle.m_entityData.race=ordinary.m_entityData.race=RaceTurtle;
    castle.m_entityData.questZone[2]=legends::Tag|legends::Castle;
    castle.m_entityData.hostilityType=ordinary.m_entityData.hostilityType=HostilityFriendlyNpc;
    bull.m_entityData.race=RaceSkullBull;bull.m_entityData.hostilityType=HostilityEnemy;
    owner.m_entityData.hostilityType=HostilityPlayer;
    assert(!w->areEnemies(&bull,&castle) && !w->isHostile(&castle,&bull));
    assert(w->areEnemies(&bull,&ordinary) && w->areEnemies(&bull,&owner));
    assert(!legends::passesTheCastle(castle,owner));
    w->m_localPlayer=nullptr;
    std::puts("Two field patterns, merchant and wild supplies, exact prices, intact marked specimen, and the Crownback herd.");
}
