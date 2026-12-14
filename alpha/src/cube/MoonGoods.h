#pragma once
#include "Moonland.h"
#include "cube/MoonBond.h"
#include "cube/Item.h"
#include "cube/ItemIds.h"
#include "cube/RaceIds.h"
#include "Nova.h"
#include <string>

namespace cube::glade {
constexpr const wchar_t *labels[]={
    L"Birch Curls",
    L"Bell Pods",
    L"Night Pear",
    L"Cradle Acorn",
    L"Pine Tears",
    L"Moonprint Moss",
    L"Bell Nectar",
    L"Fiddleheads",
    L"Lily Dew",
    L"Thimblecap",
    L"Brush Tails",
    L"Hearthberries",
    L"Reed Pipe",
    L"Clover Fiber",
    L"Puff Down",
    L"Window Ivy",
    L"Shed Crown",
    L"Moth Silk",
    L"Lake Glass",
    L"Star Iron",
    L"Honeycomb",
    L"Pillow Wool",
    L"Wick Tuft",
    L"Knotted Heartwood",
    L"Spring Silk",
    L"Hollow Heel",
    L"Glasswing Pane",
    L"Braided Bell Rope",
    L"Skater Fin",
    L"Empty Swarm Cage",
    L"Etched Chalk",
    L"Spare Shadow",
    L"Stolen Lamp",
    L"Butterfin",
    L"Pocket Pike",
    L"Moon Saucer",
    L"Chimney Eel",
    L"Grandfather's Button",
    L"Cradle Flour",
    L"Hearthberry Jam",
    L"Chimney Oil",
    L"Pear Pocket",
    L"Honey Carrot",
    L"Nectar Drop",
    L"Butterfin Roll",
    L"Shepherd's Biscuit",
    L"Ferryman's Stew",
    L"Dewglass Lantern",
    L"Crow's Postbag",
    L"Stargazer's Reel",
    L"Tracker's Scarf",
    L"Wooden Decoy",
    L"Folding Hammock",
    L"Hollow Clogs",
    L"Viewing Box",
    L"Climbing Line",
    L"Skater Rudder",
    L"Moth Lantern",
    L"Trail Chalk",
    L"Stitched Shadow",
    L"Bronze Tongue",
    L"Orchard Basket",
    L"Surveyor's Lens",
    L"Guest's Cape",
    L"Mothwing Sail",
    L"Old Gulp's Pearl",
    L"Toll Chest",
    L"Night Mail Scarf",
    L"Burrow Chart",
    L"Bell Diver's Boots",
    L"Pippin Hat",
    L"Tiny Carved Cup",
    L"Waterproof Map Case",
    L"Foxbrush Lure",
    L"Bell Rattle",
    L"Smoked Pike",
    L"Night Pear Tart",
    L"Fiddlehead Soup",
    L"Thimble Skewer",
    L"Camp Pillow"
};
struct Beast {const char *name;int race;float size;int gift;};
constexpr Beast guide[]={
    {"Button Hare",RaceBunny,.8f,CrownChip},
    {"Candle Fawn",RaceBrownAlpaca,.77f,CrownChip},
    {"Pillow Sheep",RaceSheep,1.12f,Wool},
    {"Inkwell Snail",RaceBarkBeetle,.72f,Glass},
    {"Lantern Moth",RaceMidge,.72f,Silk},
    {"Teacup Toad",RaceFrog,.72f,Nectar},
    {"Pearmouse",RaceSquirrel,.8f,Pear},
    {"Ribbon Otter",RaceDuckbill,.95f,Glass},
    {"Bellbill",RacePeacock,1.0f,Pod},
    {"Dandelion Bat",RaceBat,.8f,Down},
    {"Pondback Turtle",RaceTurtle,2.8f,Moss},
    {"Letter Crow",RaceCrow,1.0f,Fiber},
    {"Crown Stag",RaceHorse,1.22f,CrownChip},
    {"Bramble Sow",RacePig,1.5f,Berry},
    {"Orchard Bear",RaceSkullBull,1.28f,Honey},
    {"Cathedral Owl",RaceOwl,1.65f,Down},
    {"Bell Crab",RaceCrab,1.2f,Rope},
    {"Moss Giant",RaceGolem,1.04f,StarIron},
    {"Wick Wolf",RaceWolf,1.05f,Tuft},
    {"Velvet Lynx",RacePanther,1.08f,Down},
    {"False Fawn",RaceBrownAlpaca,.8f,Knot},
    {"Thimble Spider",RaceBarkBeetle,1.18f,SpringSilk},
    {"Hollow Jack",RaceRockling,1.1f,Heel},
    {"Briar Shepherd",RaceGnobold,1.2f,Knot},
    {"Burrling",RacePorcupine,.91f,Brush},
    {"Glasswing Hornet",RaceHornet,1.22f,Pane},
    {"Lily Maw",RacePlantCreature,1.2f,Dew},
    {"Drowned Bellman",RaceSkeleton,1.28f,Rope},
    {"Silt Skater",RaceDuckbill,1.24f,Fin},
    {"Mirror Carp",RacePiranha,1.54f,Glass},
    {"Lantern Thief",RaceGoblinMale,1.0f,LampPart},
    {"Mothkeeper",RaceWitch,1.1f,Cage},
    {"Chalk Knight",RaceSkeleton,1.26f,Chalk},
    {"The Late Traveler",RaceSpectrino,1.0f,Shadow},
    {"The Long Hare",RaceBunny,1.4f,MapCase},
    {"Nine-Lantern Doe",RaceHorse,1.2f,CrownChip},
    {"Traveling Orchard",RaceTurtle,3.8f,Pear},
    {"The Empty Suit",RaceSkeleton,1.2f,Chalk},
    {"Mother Clapper",RaceSeaCrab,1.4f,Bronze},
    {"Duke Pippin",RaceGoblinMale,2.5f,Basket},
    {"The Missing Star",RaceGolem,1.24f,Lens},
    {"The Last Guest",RaceVampire,2.0f,Cape},
    {"Last Brood Queen",RaceLumenMoth,3.5f,Sail},
    {"Old Gulp",RaceFrog,4.2f,Pearl},
    {"The Antler Gate",RaceHorse,2.35f,Toll},
    {"Hundred Feet",RaceGnoll,2.15f,Scarf},
    {"Pella",RaceHumanFemale,1.0f,LampPart},
    {"Hobb",RaceHumanMale,1.0f,Rope},
    {"Miri",RaceDwarfFemale,1.0f,Pocket},
    {"Orro",RaceGoblinMale,1.0f,Chalk},
    {"Aunt Nettle",RaceElfFemale,1.0f,Fiber},
    {"Old Wick",RaceHumanMale,1.0f,Glass},
    {"Smoke Pump",RaceBush,1.4f,Honey}
};
static_assert(sizeof(labels)/sizeof(*labels)==Count && sizeof(guide)/sizeof(*guide)==SpeciesCount);
// The built site's code travels with its inhabitants. A rejected plot
// leaves no phantom destination on the HUD, and wildlife stays unmarked.
inline int landmark(int tag) {
    int n=((tag>>10)&31)-1;
    return kind(tag)<0 || n>Regatta?Wild:n;
}
inline bool boss(int k){return k>=Mother && k<=Bandits;}
inline bool gentle(int tag){
    int k=kind(tag);
    return k>=0 && ((k<Wolf && !(tag&Active)) || (k==False && !(tag&Active)) ||
          (k>=LongHare && k<=Suit && !(tag&Active)) || k>=Pella || (tag&Done));
}
inline int art(char set,int n){
    // Appended after all existing fieldcraft models. Keep old model numbers stable.
    if(n<0 || n>=Count)return -1;
    thread_local int cache[4][Count]={};
    auto &slot=cache[set=='i'?0:set=='h'?1:set=='b'?2:3][n];
    if(!slot)slot=nova::modelSlot("zz-nova-fieldcraft",std::string("moon-")+set+std::to_string(n)+".cub",-1);
    return slot;
}
inline Item good(int n) {
    Item item;
    if(n<0 || n>=Count)return item;
    item.modifier=Mark+n;
    item.category=ItemCategoryMaterial;item.id=194;
    if(n>=Pocket && n<=Biscuit){
        item.category=ItemCategoryPetFood;item.id=guide[treat(item)].race;
    } else if(n==Stew || (n>=Ration && n<=Skewer)){
        item.category=ItemCategoryConsumable;item.id=ConsumableGinsengSoup;item.level=n==Stew?6:3;
    } else if(n==Lantern || n==Swarm){
        item.category=ItemCategoryLamp;item.id=LampLamp;item.level=6;item.material=ItemMaterialIron;
    } else if(n==Cape || n==Bag || n==Scarf || n==Tracker || n==Diver || n==Clogs || n==Boots || n==Hat){
        item.category=n==Diver||n==Clogs||n==Boots?ItemCategoryFeet:n==Hat?ItemCategoryHeadgear:ItemCategoryShoulder;
        item.id=0;item.material=ItemMaterialLinen;item.level=5;
    }
    if(n>=Bronze && n<=Hat)item.rarity=ItemRarityBlue;
    return item;
}
inline int find(const Item &item) {
    unsigned n=item.modifier-unsigned(Mark);
    if(n>=Count)return -1;
    auto x=good(n);
    return x.category==item.category && x.id==item.id?int(n):-1;
}
inline int price(int n){return n>=Bronze && n<=Hat?145:n>=Pocket?40:n>=Butter?18:n>=CrownChip?12:4;}
struct Plan {int result;int ingredients[4];};
constexpr int NativeCarrot=-2,End=-1;
constexpr Plan plans[]={
 {Flour,{Acorn,End}},{Jam,{Berry,Berry,End}},{Oil,{Eel,End}},
 {Pocket,{Pear,Flour,End}},{Carrot,{Honey,NativeCarrot,End}},{Drop,{Nectar,Jam,End}},
 {Roll,{Butter,Fern,End}},{Biscuit,{Flour,Berry,End}},{Stew,{Butter,Cap,Fern,End}},
 {Lantern,{Dew,Glass,Tear,Oil}},{Bag,{Silk,Curl,Fiber,End}},{Reel,{StarIron,Pipe,Fiber,End}},
 {Tracker,{Tuft,Wool,End}},{Decoy,{Knot,Moss,End}},{Hammock,{SpringSilk,Fiber,End}},
 {Clogs,{Heel,Curl,End}},{Box,{Pane,Glass,End}},{Line,{Rope,Fiber,End}},
 {Rudder,{Fin,Curl,End}},{Swarm,{Cage,Tear,End}},{Arrows,{Chalk,Moss,End}},
 {Boots,{Shadow,Silk,End}},{Diver,{Bronze,Glass,End}},{Hat,{Pear,Silk,End}},
 {Chart,{Curl,Tear,End}},{Lure,{Brush,Fiber,End}},{Rattle,{Pod,Pipe,End}},
 {Ration,{Pike,End}},{Tart,{Pear,Flour,Honey,End}},{Soup,{Fern,Fern,End}},
 {Skewer,{Cap,Cap,End}},{Pillow,{Down,Wool,End}}
};
template<class C> bool has(const C &c,int id) {
    for(auto &t:c.m_inventory.m_inventoryTabs)for(auto &s:t)
        if(s.quantity>0 && find(s.item)==id)return true;
    return false;
}
template<class C> void teach(C &c){
    if(!c.m_playerData)return;
    bool held[Count]={};
    for(auto &t:c.m_inventory.m_inventoryTabs)for(auto &s:t)
        if(int n=find(s.item);n>=0 && s.quantity>0)held[n]=true;
    for(auto &plan:plans)if(held[plan.ingredients[0]]) {
        auto result=good(plan.result);
        if(!c.knowsFormula(result))c.m_playerData->knownFormulas.push_back(result);
    }
}
template<class F> bool formula(const Item &in,F &f) {
    int n=find(in);
    if(n<0)return false;
    for(auto &plan:plans)if(n==plan.result) {
        for(int ingredient:plan.ingredients) {
            if(ingredient==End)break;
            Item use=good(ingredient);
            if(ingredient==NativeCarrot){use.category=ItemCategoryPetFood;use.id=PetFoodCarrot;}
            if(!f.ingredients.empty() && f.ingredients.back().item==use)++f.ingredients.back().quantity;
            else f.ingredients.push_back({use,1});
        }
        f.workstationRequired=decltype(f.workstationRequired)(n<=Stew || (n>=Ration && n<=Skewer)?9:8);
        return true;
    }
    return false;
}
inline const wchar_t *hint(int n){
    switch(n) {
    case Curl:return L"From milk birches. Seal a map case with pine tears.";
    case Pod:return L"Pair this with a reed pipe to make a fishing rattle.";
    case Pear:return L"Leave one at the Last Picnic or distract an orchard bear.";
    case Moss:return L"Prints shine at dusk. Cross water to lose a hunting wolf.";
    case Nectar:return L"Moon Saucers rise to nectar, even before sunset.";
    case Fern:return L"The living fan springs back under a falling traveler.";
    case Dew:return L"Gather at dawn for an extra drop. Useful for lanterns.";
    case Pipe:return L"Drop one at the Reed Organ to mend its highest note.";
    case Fiber:return L"Drop at the Moth Loom to mend its spindle.";
    case Flour:return L"Drop in Wickwater to open the bakery window.";
    case Chart:return L"Drop in Wickwater to finish a Letter Crow's delivery.";
    case LampPart:return L"Drop in Wickwater to restore Pella's lamplights.";
    case Bronze:return L"Drop by the ferry in Wickwater to restore its chime.";
    case Shadow:return L"The Late Traveler leaves this behind. Stitch with silk.";
    case Rope:return L"Drop at the inn to rehang the landing bell.";
    case Glass:return L"Gather with a Dewglass Lantern for a second shard.";
    case Butter:return L"Roll in fiddleheads for an otter or simmer in stew.";
    case Pike:return L"Smoke over a fire to make travel rations.";
    case Eel:return L"Press for oil. A rattling line brings more to the hook.";
    case Pocket:return L"Offer this to a Pearmouse.";
    case Carrot:return L"Offer this to a Button Hare.";
    case Drop:return L"Offer this to a Teacup Toad.";
    case Roll:return L"Offer this to a Ribbon Otter.";
    case Biscuit:return L"Feed a Pillow Sheep or drop at the giant's breakfast.";
    case Arrows:return L"Drop to point out a route to the party.";
    case Diver:return L"Walk the lake bed. Jump to swim up.";
    case Basket:return L"Extra pears when gathering. Drop at the mill below to start the lift.";
    case Cape:return L"Petals follow your dodge.";
    case Lantern:return L"Pin the Last Guest's hem and repel a Mothkeeper.";
    case Tracker:return L"A warning sounds when a hunter picks up your tracks.";
    case Lure:return L"Carry while fishing the Glades for more Pocket Pike.";
    case Rattle:return L"Carry while fishing the Glades for more Chimney Eels.";
    case Reel:return L"Listen for a second click when a large fish strains the line.";
    case Rudder:return L"Carry on a boat for quicker turns.";
    case Decoy:return L"Drop one to shake off a wolf or a Late Traveler.";
    case Ration:return L"Drop near Old Gulp to stop his charge.";
    default:return nullptr;
    }
}
inline const wchar_t *line(int k){
    switch(k) {
    case Pella:return L"Follow the masked thieves. Drop a stolen lamp here and I'll light the bridge.";
    case Hobb:return L"Follow little hoofprints north to the tower at dusk. Bring the bronze tongue back to our bridge.";
    case Miri:return L"Grind a cradle acorn into flour. Drop some here and I'll open the bakery window.";
    case Orro:return L"My star fell down the well. Look east for a cracked white dome. There's a stair beneath it.";
    case Nettle:return L"Square heels are travelers. Two long toes mean hare. Four toes pointing in? That's no fawn.";
    case Sailor:return L"I traded my boat for a turtle. Have a look beneath the pear tree.";
    default:return L"";
    }
}
}
