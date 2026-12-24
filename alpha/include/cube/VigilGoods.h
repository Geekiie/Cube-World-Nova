#pragma once
#include "cube/Item.h"
#include <string>
namespace cube::vigil::goods {
enum Id { Estus, Ashen, Splinter, Spiral, Flag, Effigy, Bowl, Library, Abyss, Devourer, Giant, Twins, Jail, Dungeon, Remnant, Catarina, Vision, Pose, Canvas, LibraryWinch, PilgrimFlag, Paint, Small, Large, Chunk, Slab, Twinkle, Scale, Refined, Raw, Fire, Heavy, Sharp, Venom, Crystal, Blessed, Deep, Lightning, Simple, Chaos, Dark, BloodGem, HollowGem, Shrink, Farron, Sage, Anor, Profaned, Captain, Cornyx, DragonChaser, Dreamchaser, Easterner, Excrement, GraveWarden, Greirat, Hollow, Irina, Karla, Mortician, OldWoman, Orbeck, Paladin, Patches, PrisonerChief, Xanthous, Yuria, BloodMoss, Bloom, Divine, Hidden, Purge, Purple, Repair, Rime, BlackPellet, BluePellet, Bud, Blossom, Fruit, RedPellet, Coin, GoldCoin, Brew, YellowPellet, Rouge, CoalBundle, PineFire, GoldBundle, PineGold, PineHuman, PinePale, PineRot, Skull, BlackBomb, Shiv, DivineSpear, Duel, Dung, Bomb, Kukri, Urn, ToxicKnife, RitualSpear, RopeBlack, Rope, Stalk, Knife, Hunter, Ember, Bone, Fragment, Branch, Prism, Soul0, Soul1, Soul2, Soul3, Soul4, Soul5, Soul6, Soul7, Soul8, Soul9, Soul10, Soul11, Soul12, Soul13, Soul14, Soul15, Soul16, Soul17, Soul18, Soul19, Soul20, Soul21, Soul22, Soul23, Soul24, Soul25, Soul26, Soul27, Soul28, Soul29, Soul30, Soul31, Soul32, Soul33, Soul34, Soul35, Soul36, Soul37, Soul38, Soul39, Soul40, Soul41, Soul42, Soul43, Soul44, Total, None=255 };
enum class Form { Ore, Slab, Scale, Gem, Coal, Ash, Moss, Bottle, Dust, Pellet, Fruit, Coin, Brew, Resin, Bundle, Skull, Bomb, Knife, Spear, Charm, Bone, Soul, Legacy };
struct Detail { const wchar_t *name,*tip; int price; Id after; Form shape; unsigned color; int copper; };
inline constexpr Detail book[]={
    {L"Estus Flask",L"Drink for health. Rest to refill.",0,None,Form::Legacy,0xffffff,0},
    {L"Ashen Estus Flask",L"Drink for mana. Rest to refill.",0,None,Form::Legacy,0xffffff,0},
    {L"Estus Shard",L"Reinforce a flask at Andre's anvil.",0,None,Form::Legacy,0xffffff,0},
    {L"Coiled Sword",L"The Judge's twisted blade.",0,None,Form::Legacy,0xffffff,0},
    {L"Small Lothric Banner",L"Emma's insignia.",0,None,Form::Legacy,0xffffff,0},
    {L"Small Doll",L"A token of Irithyll.",0,None,Form::Legacy,0xffffff,0},
    {L"Basin of Vows",L"The High Priestess's sacred basin.",0,None,Form::Legacy,0xffffff,0},
    {L"Grand Archives Key",L"A heavy key bearing the scholars' crest.",0,None,Form::Legacy,0xffffff,0},
    {L"Cinders of the Watchers",L"The remains of a lord.",0,None,Form::Legacy,0xffffff,0},
    {L"Cinders of Aldrich",L"The remains of a lord.",0,None,Form::Legacy,0xffffff,0},
    {L"Cinders of Yhorm",L"The remains of a lord.",0,None,Form::Legacy,0xffffff,0},
    {L"Cinders of Lothric",L"The remains of a lord.",0,None,Form::Legacy,0xffffff,0},
    {L"Cell Key",L"An iron key from the High Wall.",0,None,Form::Legacy,0xffffff,0},
    {L"Old Cell Key",L"Corroded teeth and a long shaft.",0,None,Form::Legacy,0xffffff,0},
    {L"Loretta's Bone",L"A memory of the Settlement.",0,None,Form::Legacy,0xffffff,0},
    {L"Catarina Armour",L"A stranded knight's plates.",0,None,Form::Legacy,0xffffff,0},
    {L"Eyes of a Fire Keeper",L"A sight long denied.",0,None,Form::Legacy,0xffffff,0},
    {L"Path of the Dragon",L"A lesson in stillness.",0,None,Form::Legacy,0xffffff,0},
    {L"Painting Scrap",L"A wind stirs inside the cloth.",0,None,Form::Legacy,0xffffff,0},
    {L"Contraption Key",L"Fits the library mechanism.",0,None,Form::Legacy,0xffffff,0},
    {L"Small Envoy Banner",L"The sign of a pilgrim.",0,None,Form::Legacy,0xffffff,0},
    {L"Blood of the Dark Soul",L"A pigment for a new world.",0,None,Form::Legacy,0xffffff,0},
    {L"Titanite Shard",L"Reinforce to +3.",320,Dreamchaser,Form::Ore,0x998e81,0},
    {L"Large Titanite Shard",L"Reinforce to +6.",950,Easterner,Form::Ore,0xa4a7b5,0},
    {L"Titanite Chunk",L"Reinforce to +9.",2750,DragonChaser,Form::Ore,0x626780,0},
    {L"Titanite Slab",L"Finish a weapon at +10 or +5.",0,None,Form::Slab,0xccc3ad,0},
    {L"Twinkling Titanite",L"Reinforce rare weapons to +4.",3100,DragonChaser,Form::Ore,0x7bddea,0},
    {L"Titanite Scale",L"Reinforce legendary weapons to +4.",3600,DragonChaser,Form::Scale,0x755da1,0},
    {L"Refined Gem",L"Balanced scaling. Lower base power.",1600,Captain,Form::Gem,0xaa8372,0},
    {L"Raw Gem",L"High base damage. Removes scaling.",960,Mortician,Form::Gem,0xfaf0d4,0},
    {L"Fire Gem",L"Fire damage. Removes scaling.",970,Cornyx,Form::Gem,0xfb6224,0},
    {L"Heavy Gem",L"Strength scaling at the cost of dexterity.",1500,GraveWarden,Form::Gem,0x647288,0},
    {L"Sharp Gem",L"Dexterity scaling at the cost of strength.",1500,Easterner,Form::Gem,0xcfbda9,0},
    {L"Poison Gem",L"Adds poison. Less physical damage.",1250,Hollow,Form::Gem,0x888542,0},
    {L"Crystal Gem",L"Magic scaling. Less physical damage.",1900,Orbeck,Form::Gem,0x77bfff,0},
    {L"Blessed Gem",L"Slow healing. Lower physical damage.",1800,Irina,Form::Gem,0xfce0a7,0},
    {L"Deep Gem",L"Split dark damage. Removes scaling.",1850,Paladin,Form::Gem,0x684873,0},
    {L"Lightning Gem",L"Lightning scaling. Less physical damage.",2350,PrisonerChief,Form::Gem,0xffcf43,0},
    {L"Simple Gem",L"Magic and mana recovery. Lower base.",2200,Xanthous,Form::Gem,0x8a8afe,0},
    {L"Chaos Gem",L"Scaling flame. Lower physical damage.",2400,Karla,Form::Gem,0xb62d1c,0},
    {L"Dark Gem",L"Scaling darkness. Lower physical damage.",2500,Yuria,Form::Gem,0x533159,0},
    {L"Blood Gem",L"Adds bleed. Less physical damage.",2400,Excrement,Form::Gem,0xae2540,0},
    {L"Hollow Gem",L"Improves discovery at lower base power.",2350,Greirat,Form::Gem,0xc9be92,0},
    {L"Shriving Stone",L"Remove the current infusion.",580,Dreamchaser,Form::Gem,0xe8f6eb,0},
    {L"Farron Coal",L"Heavy, sharp and poison infusions.",0,None,Form::Coal,0xab6b4d,0},
    {L"Sage's Coal",L"Crystal, blessed and deep infusions.",0,None,Form::Coal,0x70afb2,0},
    {L"Giant's Coal",L"Lightning, simple and chaos infusions.",0,None,Form::Coal,0xf38629,0},
    {L"Profaned Coal",L"Dark, blood and hollow infusions.",0,None,Form::Coal,0xeded96,0},
    {L"Captain's Ashes",L"Offer to the Shrine Handmaid.",0,None,Form::Ash,0x7f665e,0},
    {L"Cornyx's Ashes",L"Offer to the Shrine Handmaid.",0,None,Form::Ash,0x635053,0},
    {L"Dragon Chaser's Ashes",L"Offer to the Shrine Handmaid.",0,None,Form::Ash,0x9996ae,0},
    {L"Dreamchaser's Ashes",L"Offer to the Shrine Handmaid.",0,None,Form::Ash,0xad9e9a,0},
    {L"Easterner's Ashes",L"Offer to the Shrine Handmaid.",0,None,Form::Ash,0x61525e,0},
    {L"Excrement-covered Ashes",L"Offer to the Shrine Handmaid.",0,None,Form::Ash,0x7f665e,0},
    {L"Grave Warden's Ashes",L"Offer to the Shrine Handmaid.",0,None,Form::Ash,0x635053,0},
    {L"Greirat's Ashes",L"Offer to the Shrine Handmaid.",0,None,Form::Ash,0x9996ae,0},
    {L"Hollow's Ashes",L"Offer to the Shrine Handmaid.",0,None,Form::Ash,0xad9e9a,0},
    {L"Irina's Ashes",L"Offer to the Shrine Handmaid.",0,None,Form::Ash,0x61525e,0},
    {L"Karla's Ashes",L"Offer to the Shrine Handmaid.",0,None,Form::Ash,0x7f665e,0},
    {L"Mortician's Ashes",L"Offer to the Shrine Handmaid.",0,None,Form::Ash,0x635053,0},
    {L"Old Woman's Ashes",L"Offer to the Shrine Handmaid.",0,None,Form::Ash,0x9996ae,0},
    {L"Orbeck's Ashes",L"Offer to the Shrine Handmaid.",0,None,Form::Ash,0xad9e9a,0},
    {L"Paladin's Ashes",L"Offer to the Shrine Handmaid.",0,None,Form::Ash,0x61525e,0},
    {L"Patches' Ashes",L"Offer to the Shrine Handmaid.",0,None,Form::Ash,0x7f665e,0},
    {L"Prisoner Chief's Ashes",L"Offer to the Shrine Handmaid.",0,None,Form::Ash,0x635053,0},
    {L"Xanthous Ashes",L"Offer to the Shrine Handmaid.",0,None,Form::Ash,0x9996ae,0},
    {L"Yuria's Ashes",L"Offer to the Shrine Handmaid.",0,None,Form::Ash,0xad9e9a,0},
    {L"Bloodred Moss Clump",L"Clear bleeding buildup.",110,Mortician,Form::Moss,0xdb3944,0},
    {L"Blooming Purple Moss Clump",L"Cure poison and toxic buildup.",360,Excrement,Form::Moss,0xf8bbef,0},
    {L"Divine Blessing",L"Fully heal and purge ailments.",2500,Irina,Form::Bottle,0xe7ba64,0},
    {L"Hidden Blessing",L"Fully restore mana.",2200,Karla,Form::Bottle,0x668aff,0},
    {L"Purging Stone",L"Clear curse buildup.",900,Yuria,Form::Gem,0x918178,0},
    {L"Purple Moss Clump",L"Cure poison.",170,Mortician,Form::Moss,0x9d5dce,0},
    {L"Repair Powder",L"Restore guard and stamina.",225,Dreamchaser,Form::Dust,0xcfcbaf,0},
    {L"Rime-blue Moss Clump",L"Dispel frostbite.",260,Easterner,Form::Moss,0x97e2fc,0},
    {L"Black Bug Pellet",L"Resist dark damage for 120s.",200,Paladin,Form::Pellet,0x60405c,0},
    {L"Blue Bug Pellet",L"Resist magic for 120s.",200,Paladin,Form::Pellet,0x6181dc,0},
    {L"Budding Green Blossom",L"Greatly boost stamina recovery for 60s.",360,Captain,Form::Moss,0xe3dfa9,0},
    {L"Green Blossom",L"Boost stamina recovery for 60s.",120,None,Form::Moss,0x9abc4c,0},
    {L"Mossfruit",L"Resist status effects for 120s.",280,PrisonerChief,Form::Fruit,0xab7ea0,0},
    {L"Red Bug Pellet",L"Resist fire for 120s.",200,Mortician,Form::Pellet,0xc95031,0},
    {L"Rusted Coin",L"Boost item discovery for 60s.",105,Patches,Form::Coin,0xac754b,0},
    {L"Rusted Gold Coin",L"Greatly boost discovery for 60s.",490,Patches,Form::Coin,0xf2c552,0},
    {L"Siegbr\u00e4u",L"Restore health and resist frost for 60s.",990,Greirat,Form::Brew,0xac6823,0},
    {L"Yellow Bug Pellet",L"Resist lightning for 120s.",200,GraveWarden,Form::Pellet,0xefcf54,0},
    {L"Carthus Rouge",L"Add bleed to attacks for 60s.",270,GraveWarden,Form::Resin,0xc43641,0},
    {L"Charcoal Pine Bundle",L"Intense fire coating for 10s.",100,Mortician,Form::Bundle,0xed5f24,0},
    {L"Charcoal Pine Resin",L"Fire coating for 60s.",175,Mortician,Form::Resin,0xde501a,0},
    {L"Gold Pine Bundle",L"Intense lightning coating for 10s.",180,Xanthous,Form::Bundle,0xffe253,0},
    {L"Gold Pine Resin",L"Lightning coating for 60s.",350,Xanthous,Form::Resin,0xffc741,0},
    {L"Human Pine Resin",L"Dark coating for 60s.",330,Excrement,Form::Resin,0x815586,0},
    {L"Pale Pine Resin",L"Magic coating for 60s.",310,PrisonerChief,Form::Resin,0x6baaea,0},
    {L"Rotten Pine Resin",L"Poison coating for 60s.",210,Dreamchaser,Form::Resin,0x99a63f,0},
    {L"Alluring Skull",L"Lure nearby enemies to the impact.",145,Mortician,Form::Skull,0x93bed3,0},
    {L"Black Firebomb",L"Explode in a powerful fire burst.",210,Patches,Form::Bomb,0x3f333c,0},
    {L"Church Guardian Shiv",L"Homing blade. Costs mana.",0,None,Form::Knife,0x9eb0e7,0},
    {L"Divine Spear Fragment",L"Raise a line of spears. Reusable.",0,None,Form::Spear,0xffe48c,0},
    {L"Duel Charm",L"Dispel temporary effects on impact.",210,Paladin,Form::Charm,0xc4966a,0},
    {L"Dung Pie",L"Spread toxic buildup. Affects the thrower.",50,Excrement,Form::Fruit,0x704934,0},
    {L"Firebomb",L"Explodes on impact.",65,None,Form::Bomb,0xae6737,0},
    {L"Kukri",L"A heavy blade that causes bleed.",110,GraveWarden,Form::Knife,0xc4977b,0},
    {L"Lightning Urn",L"Shatter in an arc of lightning.",295,Greirat,Form::Bomb,0xffe470,0},
    {L"Poison Throwing Knife",L"A light poisoned blade.",105,Hollow,Form::Knife,0xa3b83c,0},
    {L"Ritual Spear Fragment",L"Raise lightning spears. Reusable.",0,None,Form::Spear,0xbb9bc8,0},
    {L"Rope Black Firebomb",L"Drop a strong bomb behind you.",240,Patches,Form::Bomb,0x5e3b34,0},
    {L"Rope Firebomb",L"Drop a bomb behind you.",85,None,Form::Bomb,0xbc7134,0},
    {L"Stalk Dung Pie",L"Cast toxic waste backwards.",55,Excrement,Form::Fruit,0x846645,0},
    {L"Throwing Knife",L"Quick thrown blade.",25,None,Form::Knife,0xb2bac5,0},
    {L"Undead Hunter Charm",L"Silence healing. Put mimics to sleep.",285,Paladin,Form::Charm,0xe6d9b3,0},
    {L"Ember",L"Ignite vitality until death.",750,Hollow,Form::Coal,0xff4323,0},
    {L"Homeward Bone",L"Return to the last bonfire.",190,None,Form::Bone,0xede9da,0},
    {L"Coiled Sword Fragment",L"Reusable return to the last bonfire.",0,None,Form::Spear,0xd76c40,0},
    {L"Young White Branch",L"Conceal yourself until you act.",120,Xanthous,Form::Bundle,0xe6e6d9,0},
    {L"Prism Stone",L"Leave a coloured light.",12,None,Form::Gem,0xf3acfe,0},
    {L"Fading Soul",L"Consume for 50 copper.",0,None,Form::Soul,0xcde4fa,50},
    {L"Soul of a Deserted Corpse",L"Consume for 100 copper.",0,None,Form::Soul,0xc3cae6,100},
    {L"Large Soul of a Deserted Corpse",L"Consume for 200 copper.",0,None,Form::Soul,0xdcdaf1,200},
    {L"Soul of an Unknown Traveler",L"Consume for 300 copper.",0,None,Form::Soul,0xcde4fa,300},
    {L"Large Soul of an Unknown Traveler",L"Consume for 400 copper.",0,None,Form::Soul,0xc3cae6,400},
    {L"Soul of a Nameless Soldier",L"Consume for 500 copper.",0,None,Form::Soul,0xdcdaf1,500},
    {L"Large Soul of a Nameless Soldier",L"Consume for 600 copper.",0,None,Form::Soul,0xcde4fa,600},
    {L"Soul of a Weary Warrior",L"Consume for 700 copper.",0,None,Form::Soul,0xc3cae6,700},
    {L"Large Soul of a Weary Warrior",L"Consume for 800 copper.",0,None,Form::Soul,0xdcdaf1,800},
    {L"Soul of a Crestfallen Knight",L"Consume for 900 copper.",0,None,Form::Soul,0xcde4fa,900},
    {L"Large Soul of a Crestfallen Knight",L"Consume for 1100 copper.",0,None,Form::Soul,0xc3cae6,1100},
    {L"Soul of a Proud Paladin",L"Consume for 1300 copper.",0,None,Form::Soul,0xdcdaf1,1300},
    {L"Large Soul of a Proud Paladin",L"Consume for 1500 copper.",0,None,Form::Soul,0xcde4fa,1500},
    {L"Soul of an Intrepid Hero",L"Consume for 1800 copper.",0,None,Form::Soul,0xc3cae6,1800},
    {L"Large Soul of an Intrepid Hero",L"Consume for 2250 copper.",0,None,Form::Soul,0xdcdaf1,2250},
    {L"Soul of a Seasoned Warrior",L"Consume for 2550 copper.",0,None,Form::Soul,0xcde4fa,2550},
    {L"Large Soul of a Seasoned Warrior",L"Consume for 2800 copper.",0,None,Form::Soul,0xc3cae6,2800},
    {L"Soul of an Old Hand",L"Consume for 3000 copper.",0,None,Form::Soul,0xdcdaf1,3000},
    {L"Soul of a Venerable Old Hand",L"Consume for 3500 copper.",0,None,Form::Soul,0xcde4fa,3500},
    {L"Soul of a Champion",L"Consume for 4000 copper.",0,None,Form::Soul,0xc3cae6,4000},
    {L"Soul of a Great Champion",L"Consume for 5000 copper.",0,None,Form::Soul,0xdcdaf1,5000},
    {L"Soul of a Crystal Sage",L"Consume for 1500 copper.",0,None,Form::Soul,0x824583,1500},
    {L"Soul of a Demon",L"Consume for 2000 copper.",0,None,Form::Soul,0x8ad8fc,2000},
    {L"Soul of a Stray Demon",L"Consume for 2000 copper.",0,None,Form::Soul,0xd19758,2000},
    {L"Soul of Aldrich",L"Consume for 5000 copper.",0,None,Form::Soul,0xab8186,5000},
    {L"Soul of Boreal Valley Vordt",L"Consume for 1300 copper.",0,None,Form::Soul,0xe28b42,1300},
    {L"Soul of Champion Gundyr",L"Consume for 3800 copper.",0,None,Form::Soul,0xcfbf8f,3800},
    {L"Soul of Consumed Oceiros",L"Consume for 3200 copper.",0,None,Form::Soul,0x824583,3200},
    {L"Soul of Darkeater Midir",L"Consume for 6200 copper.",0,None,Form::Soul,0x8ad8fc,6200},
    {L"Soul of Dragonslayer Armour",L"Consume for 3800 copper.",0,None,Form::Soul,0xd19758,3800},
    {L"Soul of High Lord Wolnir",L"Consume for 2400 copper.",0,None,Form::Soul,0xab8186,2400},
    {L"Soul of Pontiff Sulyvahn",L"Consume for 3000 copper.",0,None,Form::Soul,0xe28b42,3000},
    {L"Soul of Rosaria",L"Consume for 1600 copper.",0,None,Form::Soul,0xcfbf8f,1600},
    {L"Soul of Sister Friede",L"Consume for 5500 copper.",0,None,Form::Soul,0x824583,5500},
    {L"Soul of Slave Knight Gael",L"Consume for 6700 copper.",0,None,Form::Soul,0x8ad8fc,6700},
    {L"Soul of the Blood of the Wolf",L"Consume for 2200 copper.",0,None,Form::Soul,0xd19758,2200},
    {L"Soul of the Dancer",L"Consume for 3500 copper.",0,None,Form::Soul,0xab8186,3500},
    {L"Soul of the Deacons of the Deep",L"Consume for 1800 copper.",0,None,Form::Soul,0xe28b42,1800},
    {L"Soul of the Demon Prince",L"Consume for 5000 copper.",0,None,Form::Soul,0xcfbf8f,5000},
    {L"Soul of the Lords",L"Consume for 6200 copper.",0,None,Form::Soul,0x824583,6200},
    {L"Soul of the Nameless King",L"Consume for 5400 copper.",0,None,Form::Soul,0x8ad8fc,5400},
    {L"Soul of the Old Demon King",L"Consume for 2500 copper.",0,None,Form::Soul,0xd19758,2500},
    {L"Soul of the Rotted Greatwood",L"Consume for 1400 copper.",0,None,Form::Soul,0xab8186,1400},
    {L"Soul of the Twin Princes",L"Consume for 4800 copper.",0,None,Form::Soul,0xe28b42,4800},
    {L"Soul of Yhorm the Giant",L"Consume for 3400 copper.",0,None,Form::Soul,0xcfbf8f,3400},
};
static_assert(sizeof(book)/sizeof(Detail)==Total && Total<255);
constexpr bool usable(int n){return n==Estus||n==Ashen||(n>=BloodMoss&&n<Total);}
constexpr bool gift(int n){return n>=Farron&&n<=Yuria;}
constexpr bool projectile(int n){return n>=Skull&&n<=Hunter;}
constexpr int tabKind(int n){return usable(n)?ItemCategoryConsumable:
    (n>=Small&&n<=Shrink)?ItemCategoryMaterial:ItemCategoryQuestItem;}
constexpr unsigned Mark=0x56474e00;
inline Id identify(const Item &item) {
    unsigned k=item.modifier-Mark;
    return k<Total&&item.formulaCategory==0x56534e31&&item.category==tabKind(k)?Id(k):None;
}
inline bool personal(const Item &item) {return identify(item)!=None;}
inline Item stack(int n) {
    Item x;
    if(unsigned(n)>=Total)return x;
    x.category=static_cast<unsigned char>(tabKind(n));x.id=0;
    x.formulaCategory=0x56534e31;x.modifier=Mark+n;
    x.rarity=static_cast<unsigned char>(n<Small||gift(n)||n>=Soul21?3:n>=Refined&&n<=Shrink?2:1);
    return x;
}
constexpr unsigned giftBit(int n){return gift(n)?1u<<(n-Farron):0u;}
constexpr int Recipes=17;
// Campaign inlays use the normal iron pigment renderer with a separate tag.
// Filter these out of all character saves and reapply from this world's ledger.
inline bool overlay(const Spirit &s){return s.material==ItemMaterialIron&&(unsigned(s.level)>>24)==0x4a;}
inline bool worked(const Item &x) {
    if(x.category==ItemCategoryWeapon)
        for(int j=0;j<x.spiritCount&&j<Item::SpiritCapacity;++j)if(overlay(x.spirits[j]))return true;
    return false;
}
// Identification comes from painted pairs on the item being inspected.
// This works on a guest's equipped weapon without reading another bag.
struct Finish {int rank=0,gem=0;};
inline Finish finish(const Item &x) {
    Finish result;
    if(!worked(x))return result;
    for(int j=0;j+1<x.spiritCount&&j+1<Item::SpiritCapacity;++j) {
        const auto &a=x.spirits[j],&b=x.spirits[j+1];
        if(!overlay(a)||!overlay(b))continue;
        const unsigned rgb=unsigned(a.level)&0xffffff;
        if((unsigned(b.level)&0xffffff)!=((rgb>>1)&0x7f7f7fu)+0x686868u)continue;
        for(int id=Small;id<Shrink;++id)if(book[id].color==rgb) {
            if(id>=Refined)result.gem=id;
            else ++result.rank;
            ++j;break;
        }
    }
    return result;
}
inline void unwork(Item &x) {
    if(!worked(x))return;
    int n=0;
    for(int j=0;j<x.spiritCount&&j<Item::SpiritCapacity;++j)
        if(!overlay(x.spirits[j]))x.spirits[n++]=x.spirits[j];
    for(int j=n;j<x.spiritCount&&j<Item::SpiritCapacity;++j)x.spirits[j]=Spirit{};
    x.spiritCount=n;
}
}
