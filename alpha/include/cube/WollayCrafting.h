#pragma once
#include "cube/Creature.h"
#include "cube/AncientRestoration.h"
#define NOVA_CARRIED_RESTORATION 1
#include "cube/Formula.h"
#include "cube/World.h"
#include <algorithm>
#include <cstdlib>
#include <limits>

namespace cube { namespace wollay {
enum CraftResult { Crafted, MissingIngredients, InventoryFull };

// Most materials encode the quantity of a pickup in its level. In the bag each
// unit has level one. Spirit levels describe the actual spirit and must survive.
inline bool measuredMaterial(const Item &item) {
    return item.category==ItemCategoryMaterial && item.id!=MaterialItemSpirit;
}
inline bool validIngredient(const Ingredient &line) {
    return line.quantity>0 && line.item.category!=ItemCategoryNone &&
           line.item.spiritCount>=0 && line.item.spiritCount<=Item::SpiritCapacity;
}
inline bool poultice(const Item &i) {
    // Preserve the original saved item and remedy ID, only change its recipe and shelf.
    return i.category==ItemCategoryConsumable && i.id==ConsumableLifePotion && i.modifier==0x17610003;
}
inline bool bottled(const Item &i) {
    return i.category==ItemCategoryConsumable && !poultice(i) &&
        (i.id==ConsumableLifePotion || i.id==ConsumableCactusPotion || i.id==ConsumableManaPotion ||
         i.id==ConsumableFocusDraught || i.id==ConsumableVigorTonic);
}
inline Formula recipeForBook(Formula formula) {
    if(poultice(formula.result)) formula.workstationRequired=WorkstationNone;
    if(bottled(formula.result) && !formula.ingredients.empty()) {
        const bool flask=std::any_of(formula.ingredients.begin(),formula.ingredients.end(),[](const Ingredient &line){
            return line.item.category==ItemCategoryMaterial &&
                (line.item.id==MaterialItemFlask || line.item.id==MaterialItemWaterFlask);
        });
        if(!flask) {
            Ingredient water;
            water.item.category=ItemCategoryMaterial;
            water.item.id=MaterialItemWaterFlask;
            water.item.level=1;
            water.quantity=1;
            formula.ingredients.push_back(water);
        }
        if(formula.workstationRequired==WorkstationWater)formula.workstationRequired=WorkstationNone;
    }
    std::vector<Ingredient> combined;
    for(const auto &line:formula.ingredients) {
        if(!validIngredient(line)) { formula.ingredients.clear();return formula; }
        auto it=std::find_if(combined.begin(),combined.end(),[&](const Ingredient &old){return old.item==line.item;});
        if(it==combined.end())combined.push_back(line);
        else {
            if(it->quantity>(std::numeric_limits<int>::max)()-line.quantity) {
                formula.ingredients.clear();return formula;
            }
            it->quantity+=line.quantity;
        }
    }
    formula.ingredients.swap(combined);
    return formula;
}
inline int unitsInBag(const Inventory &bag,const Item &item) {
    long long total=0;
    for(const auto &tab:bag.m_inventoryTabs)for(const auto &stack:tab)
        if(stack.quantity>0 && stack.item==item)total+=stack.quantity;
    return int((std::min)(total,static_cast<long long>((std::numeric_limits<int>::max)())));
}
// Every formula displayed by the book has already combined identical lines.
inline int batchesInBag(const Inventory &bag,const Formula &formula) {
    if(formula.ingredients.empty())return 0;
    int count=(std::numeric_limits<int>::max)();
    for(const auto &line:formula.ingredients) {
        if(!validIngredient(line))return 0;
        count=(std::min)(count,unitsInBag(bag,line.item)/line.quantity);
    }
    return count;
}
inline bool sameRecipe(const Formula &a,const Formula &b) {
    if(a.workstationRequired!=b.workstationRequired || a.result!=b.result || a.ingredients.size()!=b.ingredients.size())return false;
    return std::equal(a.ingredients.begin(),a.ingredients.end(),b.ingredients.begin(),[](const Ingredient &x,const Ingredient &y) {
        return x.quantity==y.quantity && x.item==y.item;
    });
}
inline bool addCraftBonus(Creature &player,Item unit) {
    if(measuredMaterial(unit) || unit.category==ItemCategoryCoin || unit.category==ItemCategoryPlatinumCoin ||
       unit.category==ItemCategoryQuestItem)unit.level=1;
    if(!player.canTakeItem(unit))return false;
    player.m_inventory.add(unit);
    return true;
}
// Called at the end of the player's crafting action. Inventory edits are
// committed together so a changed or incomplete stack cannot consume ingredients.
inline CraftResult completeRecipe(World &world,Creature &player,const Formula &formula,Item &result,bool &extra)
{
    result=formula.result;
    extra=false;
    if(formula.ingredients.empty() || result.category==ItemCategoryNone ||
       result.level>player.m_entityData.level || (bottled(result) && !sameRecipe(formula,recipeForBook(formula))))
        return MissingIngredients;
    auto available=player.m_inventory.m_inventoryTabs;
    for(const auto &ingredient:formula.ingredients) {
        if(!validIngredient(ingredient))return MissingIngredients;
        int needed=ingredient.quantity;
        for(auto &tab:available) for(auto &stack:tab) {
            if (!needed || stack.quantity<=0 || stack.item!=ingredient.item) continue;
            int used=(std::min)(needed,stack.quantity);
            stack.quantity-=used;
            needed-=used;
            if (!stack.quantity) stack.item=Item();
        }
        if (needed) return MissingIngredients;
    }
    player.m_inventory.m_inventoryTabs.swap(available);
    if (result.category>=ItemCategoryWeapon && result.category<=ItemCategoryRing)
        result.flags|=(1<<ItemFlagAdapted);
    if(measuredMaterial(result)) {
        const int promised=(std::max)(1,int(result.level));
        Item unit=result;unit.level=1;
        for(int i=0;i<promised;++i) {
            if(!addCraftBonus(player,unit)) {
                player.m_inventory.m_inventoryTabs.swap(available);
                return InventoryFull;
            }
        }
        result.level=static_cast<short>(promised);
        if(result.id!=MaterialItemWaterFlask && !restoredArtifact(result) && rand()%5==0) {
            for(int i=0;i<3;++i) {
                if(!addCraftBonus(player,unit))break;
                ++result.level;extra=true;
                if(rand()%5!=0)break;
            }
        }
    } else {
        if(!player.canTakeItem(result)) {
            player.m_inventory.m_inventoryTabs.swap(available);
            return InventoryFull;
        }
        player.m_inventory.add(result);
    }
    return Crafted;
}
} }
