#pragma once
// 2.2.11 (the player: "Remove the 'drop something by me and I'll make you something' NPC mechanic.
// Instead a give slot in the talk UI: give the NPC the wanted item -> they walk to their cooking
// station, do a little animation, and hand you the food."): the village cooks take an ingredient
// from the traveler's own hand through the conversation's give slot (CookGiveView.inl, client),
// which sends InteractionGiveItem. The host (CookOrders.inl, WollayResidents.cpp) checks the
// cook and the ingredient, walks the cook to the station, works it, walks back and hands the dish
// over when the guest comes back. Signed orders use the traveler's saved kitchen slip.
// The ground-drop exchange (wardBarter) is retired in revision-7 living worlds.
#include <array>
#include "cube/Item.h"
#include "cube/CookingPot.h"
#include "cube/ItemIds.h"
#include "cube/WollayResidents.h"
#include "cube/WollayWard.h"

namespace cube::wollay::cookorders {
// Patch 733 (the player: "I don't want the options to just be the basic stuff I can already craft myself, it
// should be like actual unique food items. Also, make it so I just pay for the food rather than giving them
// the materials"): a cook now sells four house specials (CookingPot.h) for coin. An order is still a signed
// kitchen slip; what it names is the special's token (a material id no real goods use) in place of an
// ingredient, so the host's claim, the walk to the fire and the reply are unchanged. The old ingredient
// dishes stay known to dishFor only so a slip saved before this patch still reads and is served.
struct Dish { int ingredient; int dish; const wchar_t *from,*to; int special=0; };
constexpr int FirstToken=231;      // token id = FirstToken + the special's number (1..12)
constexpr unsigned TakeMark=0x54414b45u; // Interaction::item.modifier of "I take the dish you hold out"
// The four specials a cook sells, by ward role.
inline int specials(int role,const int *&list) {
    static const int keeper[]={1,2,3,4},baker[]={5,6,7,8},merchant[]={9,10,11,12};
    switch(role) {
    case Keeper: list=keeper; return 4;
    case Baker: list=baker; return 4;
    case Merchant: list=merchant; return 4;
    default: list=nullptr; return 0;
    }
}
inline int specialOf(const Item &token) {
    const int n=token.category==ItemCategoryMaterial?int(token.id)-FirstToken:0;
    return n>=1 && n<=cooking::SpecialCount?n:0;
}
inline Item tokenOf(int special) {
    Item i;i.category=ItemCategoryMaterial;i.id=static_cast<unsigned char>(FirstToken+special);return i;
}
// What each cook makes, by ward role. nullptr/0 for anyone who does not cook for travelers.
inline int menu(int role,const Dish *&dishes) {
    static const Dish baker[]={{MaterialItemPumpkin,ConsumablePumpkinMuffin,L"Pumpkin",L"Pumpkin muffin"}};
    static const Dish keeper[]={{MaterialItemGinsengRoot,ConsumableGinsengSoup,L"Ginseng root",L"Ginseng soup"},
                                {MaterialItemSnowBerry,ConsumableSnowBerryMash,L"Snow berry",L"Snow berry mash"}};
    static const Dish merchant[]={{MaterialItemMushroom,ConsumableMushroomSpit,L"Mushroom",L"Mushroom skewer"}};
    switch(role) {
    case Baker: dishes=baker; return 1;
    case Keeper: dishes=keeper; return 2;
    case Merchant: dishes=merchant; return 1;
    default: dishes=nullptr; return 0;
    }
}
inline const Dish *dishFor(int role,const Item &given) {
    const Dish *d=nullptr;
    const int n=menu(role,d);
    if(given.category!=ItemCategoryMaterial) return nullptr;
    if(const int special=specialOf(given)) {
        static const auto table=[] {
            std::array<Dish,cooking::SpecialCount+1> t{};
            for(int k=1;k<=cooking::SpecialCount;++k)t[k]={FirstToken+k,cooking::DishId,L"",cooking::special(k).name,k};
            return t;
        }();
        const int *mine=nullptr;
        const int count=specials(role,mine);
        for(int i=0;i<count;++i) if(mine[i]==special) return &table[special];
        return nullptr;
    }
    for(int i=0;i<n;++i) if(d[i].ingredient==given.id) return &d[i];
    return nullptr;
}
// Whether this cook is at work now (the give slot shows only then). flags = wardActions.
inline bool cooking(int role,int flags,int hour) {
    switch(role) {
    case Baker: return (flags&AtWork) && hour>=4 && hour<19;
    case Keeper: return (flags&AtInn) && hour>=5 && hour<23;
    case Merchant: return (flags&HasStock) && !(flags&Sheltered);
    default: return false;
    }
}
inline const wchar_t *offer(int role) {
    switch(role) {
    case Baker: return L"What's baking?";
    case Keeper: return L"What's cooking?";
    case Merchant: return L"What's on the grill?";
    default: return nullptr;
    }
}
// The ground-drop exchange is gone in new worlds.
inline bool dropsRetired(bool living,int territories) { return living && territories>=7; }

// Host (WollayResidents.cpp, CookOrders.inl). take: the traveler hands the cook an ingredient
// (InteractionGiveItem); false and the ingredient goes straight back to the bag if the cook does
// not make anything of it now. steer: in the ward routine, the order's place for this cook
// (true while an order runs). work: after the step, the order's progress and the work flags.
bool take(World &,Creature &player,Creature &cook,const Item &given,ServerUpdates &);
bool steer(World &,Creature &cook,const TownPlan &,int base,int role,WardPoint &target,ServerUpdates &);
int work(World &,Creature &cook,const TownPlan &,int base,int role,bool arrived,int flags,ServerUpdates &);
}
