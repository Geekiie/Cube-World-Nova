#pragma once
#include "cube/Item.h"

namespace cube::glade {
constexpr int Mark=0x474c0000, Active=0x100, Done=0x200, Young=0x8000;
enum Find {
    Curl,
    Pod,
    Pear,
    Acorn,
    Tear,
    Moss,
    Nectar,
    Fern,
    Dew,
    Cap,
    Brush,
    Berry,
    Pipe,
    Fiber,
    Down,
    Ivy,
    CrownChip,
    Silk,
    Glass,
    StarIron,
    Honey,
    Wool,
    Tuft,
    Knot,
    SpringSilk,
    Heel,
    Pane,
    Rope,
    Fin,
    Cage,
    Chalk,
    Shadow,
    LampPart,
    Butter,
    Pike,
    Saucer,
    Eel,
    Button,
    Flour,
    Jam,
    Oil,
    Pocket,
    Carrot,
    Drop,
    Roll,
    Biscuit,
    Stew,
    Lantern,
    Bag,
    Reel,
    Tracker,
    Decoy,
    Hammock,
    Clogs,
    Box,
    Line,
    Rudder,
    Swarm,
    Arrows,
    Boots,
    Bronze,
    Basket,
    Lens,
    Cape,
    Sail,
    Pearl,
    Toll,
    Scarf,
    MapCase,
    Diver,
    Hat,
    Cup,
    Chart,
    Lure,
    Rattle,
    Ration,
    Tart,
    Soup,
    Skewer,
    Pillow, Count
};
enum Animal {
    Hare,
    Fawn,
    Sheep,
    Snail,
    Moth,
    Toad,
    Mouse,
    Otter,
    Bill,
    Bat,
    Pond,
    Crow,
    Stag,
    Sow,
    Bear,
    Owl,
    Crab,
    Giant,
    Wolf,
    Lynx,
    False,
    Spider,
    Jack,
    Shepherd,
    Burr,
    Hornet,
    Maw,
    Bellman,
    Skater,
    Carp,
    Thief,
    Keeper,
    Knight,
    Late,
    LongHare,
    Doe,
    Voyager,
    Suit,
    Mother,
    Duke,
    Starling,
    Guest,
    Queen,
    OldGulp,
    Antlers,
    Bandits,
    Pella,
    Hobb,
    Miri,
    Orro,
    Nettle,
    Sailor,
    Smoker, SpeciesCount
};
inline int kind(int tag) {
    return (tag&0xffff0000)==Mark && (tag&255)<SpeciesCount?tag&255:-1;
}
inline int foodFor(int k){
    return k==Mouse?Pocket:k==Hare?Carrot:k==Sheep?Biscuit:k==Toad?Drop:k==Otter?Roll:-1;
}

inline int treat(const Item &i){
    if(i.category!=ItemCategoryPetFood)return -1;
    unsigned n=i.modifier-unsigned(Mark);
    if(n<Pocket || n>Biscuit)return -1;
    constexpr int pet[]={Mouse,Hare,Toad,Otter,Sheep};
    return pet[n-Pocket];
}
inline bool accepts(int tag,const Item &i){
    int k=kind(tag),m=treat(i);
    return k<0?m<0:m==k;
}
// An equipped pet already uses modifier for XP. Store its original Glades
// identity in the unused recipe field so the name and XP survive normally.
inline void carryBond(Item &pet,const Item &meal){
    int k=treat(meal);
    if(k>=0)pet.formulaCategory=Mark|k;
}
inline int bond(const Item &pet){
    int k=kind(pet.formulaCategory);
    return pet.category==ItemCategoryPet && foodFor(k)>=0?k:-1;
}
}
