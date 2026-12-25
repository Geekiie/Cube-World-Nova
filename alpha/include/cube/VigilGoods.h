#pragma once
#include "cube/Item.h"
#include <string>
namespace cube::vigil::goods {
enum Id { Cordial, Azure, Splinter, Spiral, Flag, Effigy, Bowl, Library, Abyss, Devourer, Giant, Twins, Jail, Dungeon, Remnant, Barrel, Vision, Pose, Canvas, LibraryWinch, PilgrimFlag, Paint, Small, Large, Chunk, Slab, Twinkle, Scale, Refined, Raw, Fire, Heavy, Sharp, Venom, Crystal, Blessed, Deep, Lightning, Simple, Chaos, Dark, BloodGem, HollowGem, Shrink, Reedwatch, Sage, Starwell, Glasskiln, Captain, Soot, KiteHunterDust, DreamerDust, CaravanDust, SluiceDust, BarrowDust, Pip, DrifterDust, Leda, Rilla, UndertakerDust, MidwifeDust, Alder, GuardianDust, Buckle, WardenDust, Saffron, Sable, BloodMoss, Bloom, Divine, Hidden, Purge, Purple, Repair, Rime, BlackPellet, BluePellet, Bud, Blossom, Fruit, RedPellet, Coin, GoldCoin, Brew, YellowPellet, Rouge, CoalBundle, PineFire, GoldBundle, PineGold, PineHuman, PinePale, PineRot, Skull, BlackBomb, Shiv, DivineSpear, Duel, Dung, Bomb, Kukri, Urn, ToxicKnife, RitualSpear, RopeBlack, Rope, Stalk, Knife, Hunter, Ember, Bone, Fragment, Branch, Prism, Soul0, Soul1, Soul2, Soul3, Soul4, Soul5, Soul6, Soul7, Soul8, Soul9, Soul10, Soul11, Soul12, Soul13, Soul14, Soul15, Soul16, Soul17, Soul18, Soul19, Soul20, Soul21, Soul22, Soul23, Soul24, Soul25, Soul26, Soul27, Soul28, Soul29, Soul30, Soul31, Soul32, Soul33, Soul34, Soul35, Soul36, Soul37, Soul38, Soul39, Soul40, Soul41, Soul42, Soul43, Soul44, Total, None=255 };
enum class Form { Ore, Slab, Scale, Gem, Coal, Ash, Moss, Bottle, Dust, Pellet, Fruit, Coin, Brew, Resin, Bundle, Skull, Bomb, Knife, Spear, Charm, Bone, Soul, Legacy };
struct Detail { const wchar_t *name,*tip; int price; Id after; Form shape; unsigned color; int copper; };
inline constexpr Detail book[]={
    {L"Amber Flask",L"Drink for health. Rest to refill.",0,None,Form::Legacy,0xffffff,0},
    {L"Azure Flask",L"Drink for mana. Rest to refill.",0,None,Form::Legacy,0xffffff,0},
    {L"Amber Shard",L"Reinforce a flask at Borin's anvil.",0,None,Form::Legacy,0xffffff,0},
    {L"Orchard Bell",L"Return this little brass bell to Nia in Hearthstead.",0,None,Form::Legacy,0xffffff,0},
    {L"Rook Pennant",L"Elsa's insignia.",0,None,Form::Legacy,0xffffff,0},
    {L"Frost Doll",L"A token of Shivergate.",0,None,Form::Legacy,0xffffff,0},
    {L"Chapel Basin",L"The brass bowl from Rook Chapel.",0,None,Form::Legacy,0xffffff,0},
    {L"Cloud Library Key",L"A heavy key bearing the scholars' crest.",0,None,Form::Legacy,0xffffff,0},
    {L"Hunter's Seal",L"Green wax stamped with the reeds of the fen.",0,None,Form::Legacy,0xffffff,0},
    {L"Orra's Seal",L"A spiral of pale wax from Starwell.",0,None,Form::Legacy,0xffffff,0},
    {L"Brann's Seal",L"Copper flakes glint in the foundry wax.",0,None,Form::Legacy,0xffffff,0},
    {L"Pell's Seal",L"Twin quills pressed into the wax of the library.",0,None,Form::Legacy,0xffffff,0},
    {L"Tower Key",L"A key from the Rookwall watchtower.",0,None,Form::Legacy,0xffffff,0},
    {L"Sluice Key",L"Corroded teeth and a long shaft.",0,None,Form::Legacy,0xffffff,0},
    {L"Merrin's Keepsake",L"A silver locket from Ciderfall. Pip in Hearthstead would know it.",0,None,Form::Legacy,0xffffff,0},
    {L"Barrel Armour",L"A stranded knight's plates.",0,None,Form::Legacy,0xffffff,0},
    {L"Dusk Lenses",L"Smoke glass lenses for Nia, the lamplighter in Hearthstead.",0,None,Form::Legacy,0xffffff,0},
    {L"Kite Stance",L"A lesson in stillness.",0,None,Form::Legacy,0xffffff,0},
    {L"Snowcloth",L"A wind stirs inside the cloth.",0,None,Form::Legacy,0xffffff,0},
    {L"Winch Key",L"Fits the crank for the library stairs in Frostleaf Vale.",0,None,Form::Legacy,0xffffff,0},
    {L"Cairn Pennant",L"The sign of a pilgrim.",0,None,Form::Legacy,0xffffff,0},
    {L"Midnight Pigment",L"Blue ink for the painter at Frostleaf Vale or Winter Mill.",0,None,Form::Legacy,0xffffff,0},
    {L"Sunsteel Chip",L"Reinforce to +3.",320,DreamerDust,Form::Ore,0x998e81,0},
    {L"Large Sunsteel Chip",L"Reinforce to +6.",950,CaravanDust,Form::Ore,0xa4a7b5,0},
    {L"Sunsteel Chunk",L"Reinforce to +9.",2750,KiteHunterDust,Form::Ore,0x626780,0},
    {L"Sunsteel Plate",L"Finish a weapon at +10 or +5.",0,None,Form::Slab,0xccc3ad,0},
    {L"Glowing Sunsteel",L"Reinforce rare weapons to +4.",3100,KiteHunterDust,Form::Ore,0x7bddea,0},
    {L"Sunsteel Scale",L"Reinforce legendary weapons to +4.",3600,KiteHunterDust,Form::Scale,0x755da1,0},
    {L"Balance Stone",L"Balanced scaling. Lower base power.",1600,Captain,Form::Gem,0xaa8372,0},
    {L"Granite Heart",L"High base damage. Removes scaling.",960,UndertakerDust,Form::Gem,0xfaf0d4,0},
    {L"Firespark",L"Fire damage. Removes scaling.",970,Soot,Form::Gem,0xfb6224,0},
    {L"Iron Knot",L"Strength scaling at the cost of dexterity.",1500,BarrowDust,Form::Gem,0x647288,0},
    {L"Razor Quartz",L"Dexterity scaling at the cost of strength.",1500,CaravanDust,Form::Gem,0xcfbda9,0},
    {L"Thorn Jade",L"Adds poison. Less physical damage.",1250,DrifterDust,Form::Gem,0x888542,0},
    {L"Spellglass",L"Magic scaling. Less physical damage.",1900,Alder,Form::Gem,0x77bfff,0},
    {L"Spring Pearl",L"Slow healing. Lower physical damage.",1800,Leda,Form::Gem,0xfce0a7,0},
    {L"Inkstone",L"Split dark damage. Removes scaling.",1850,GuardianDust,Form::Gem,0x684873,0},
    {L"Storm Opal",L"Lightning scaling. Less physical damage.",2350,WardenDust,Form::Gem,0xffcf43,0},
    {L"River Sapphire",L"Magic and mana recovery. Lower base.",2200,Saffron,Form::Gem,0x8a8afe,0},
    {L"Lava Ruby",L"Scaling flame. Lower physical damage.",2400,Rilla,Form::Gem,0xb62d1c,0},
    {L"Moonless Onyx",L"Scaling darkness. Lower physical damage.",2500,Sable,Form::Gem,0x533159,0},
    {L"Red Garnet",L"Adds bleed. Less physical damage.",2400,SluiceDust,Form::Gem,0xae2540,0},
    {L"Lucky Agate",L"Improves discovery at lower base power.",2350,Pip,Form::Gem,0xc9be92,0},
    {L"Clearstone",L"Remove the current infusion.",580,DreamerDust,Form::Gem,0xe8f6eb,0},
    {L"Reedwatch Coal",L"Iron Knot, Razor Quartz and Thorn Jade.",0,None,Form::Coal,0xab6b4d,0},
    {L"Mirror Coal",L"Spellglass, Spring Pearl and Inkstone.",0,None,Form::Coal,0x70afb2,0},
    {L"Starwell Coal",L"Storm Opal, River Sapphire and Lava Ruby.",0,None,Form::Coal,0xf38629,0},
    {L"Glasskiln Coal",L"Moonless Onyx, Red Garnet and Lucky Agate.",0,None,Form::Coal,0xeded96,0},
    {L"Captain's Dust",L"Trade for new stock at the dust merchant.",0,None,Form::Ash,0x7f665e,0},
    {L"Soot's Dust",L"Trade for new stock at the dust merchant.",0,None,Form::Ash,0x635053,0},
    {L"Kite Hunter's Dust",L"Trade for new stock at the dust merchant.",0,None,Form::Ash,0x9996ae,0},
    {L"Dreamer's Dust",L"Trade for new stock at the dust merchant.",0,None,Form::Ash,0xad9e9a,0},
    {L"Caravan Dust",L"Trade for new stock at the dust merchant.",0,None,Form::Ash,0x61525e,0},
    {L"Sluice Dust",L"Trade for new stock at the dust merchant.",0,None,Form::Ash,0x7f665e,0},
    {L"Barrow Dust",L"Trade for new stock at the dust merchant.",0,None,Form::Ash,0x635053,0},
    {L"Pip's Dust",L"Trade for new stock at the dust merchant.",0,None,Form::Ash,0x9996ae,0},
    {L"Drifter's Dust",L"Trade for new stock at the dust merchant.",0,None,Form::Ash,0xad9e9a,0},
    {L"Leda's Dust",L"Trade for new stock at the dust merchant.",0,None,Form::Ash,0x61525e,0},
    {L"Rilla's Dust",L"Trade for new stock at the dust merchant.",0,None,Form::Ash,0x7f665e,0},
    {L"Undertaker's Dust",L"Trade for new stock at the dust merchant.",0,None,Form::Ash,0x635053,0},
    {L"Midwife's Dust",L"Trade for new stock at the dust merchant.",0,None,Form::Ash,0x9996ae,0},
    {L"Alder's Dust",L"Trade for new stock at the dust merchant.",0,None,Form::Ash,0xad9e9a,0},
    {L"Guardian's Dust",L"Trade for new stock at the dust merchant.",0,None,Form::Ash,0x61525e,0},
    {L"Buckle's Dust",L"Trade for new stock at the dust merchant.",0,None,Form::Ash,0x7f665e,0},
    {L"Warden's Dust",L"Trade for new stock at the dust merchant.",0,None,Form::Ash,0x635053,0},
    {L"Saffron Dust",L"Trade for new stock at the dust merchant.",0,None,Form::Ash,0x9996ae,0},
    {L"Sable's Dust",L"Trade for new stock at the dust merchant.",0,None,Form::Ash,0xad9e9a,0},
    {L"Redleaf Moss",L"Clear bleeding buildup.",110,UndertakerDust,Form::Moss,0xdb3944,0},
    {L"Violet Moss Flower",L"Cure poison and toxic buildup.",360,SluiceDust,Form::Moss,0xf8bbef,0},
    {L"Heartwell Elixir",L"Fully heal and purge ailments.",2500,Leda,Form::Bottle,0xe7ba64,0},
    {L"Moonwell Elixir",L"Fully restore mana.",2200,Rilla,Form::Bottle,0x668aff,0},
    {L"Dawn Pearl",L"Clear curse buildup.",900,Sable,Form::Gem,0x918178,0},
    {L"Violet Moss",L"Cure poison.",170,UndertakerDust,Form::Moss,0x9d5dce,0},
    {L"Armorer's Salts",L"Restore guard and stamina.",225,DreamerDust,Form::Dust,0xcfcbaf,0},
    {L"Snowmelt Moss",L"Dispel frostbite.",260,CaravanDust,Form::Moss,0x97e2fc,0},
    {L"Onyx Seed",L"Resist dark damage for 120s.",200,GuardianDust,Form::Pellet,0x60405c,0},
    {L"Sapphire Seed",L"Resist magic for 120s.",200,GuardianDust,Form::Pellet,0x6181dc,0},
    {L"Wild Mint Bud",L"Greatly boost stamina recovery for 60s.",360,Captain,Form::Moss,0xe3dfa9,0},
    {L"Wild Mint",L"Boost stamina recovery for 60s.",120,None,Form::Moss,0x9abc4c,0},
    {L"Bogberry",L"Resist status effects for 120s.",280,WardenDust,Form::Fruit,0xab7ea0,0},
    {L"Ruby Seed",L"Resist fire for 120s.",200,UndertakerDust,Form::Pellet,0xc95031,0},
    {L"Tin Luck Piece",L"Boost item discovery for 60s.",105,Buckle,Form::Coin,0xac754b,0},
    {L"Gold Luck Piece",L"Greatly boost discovery for 60s.",490,Buckle,Form::Coin,0xf2c552,0},
    {L"Honey Cider",L"Restore health and resist frost for 60s.",990,Pip,Form::Brew,0xac6823,0},
    {L"Topaz Seed",L"Resist lightning for 120s.",200,BarrowDust,Form::Pellet,0xefcf54,0},
    {L"Redthorn Oil",L"Add bleed to attacks for 60s.",270,BarrowDust,Form::Resin,0xc43641,0},
    {L"Firestarter Wick",L"Intense fire coating for 10s.",100,UndertakerDust,Form::Bundle,0xed5f24,0},
    {L"Firestarter Sap",L"Fire coating for 60s.",175,UndertakerDust,Form::Resin,0xde501a,0},
    {L"Storm Wick",L"Intense lightning coating for 10s.",180,Saffron,Form::Bundle,0xffe253,0},
    {L"Storm Sap",L"Lightning coating for 60s.",350,Saffron,Form::Resin,0xffc741,0},
    {L"Night Sap",L"Dark coating for 60s.",330,SluiceDust,Form::Resin,0x815586,0},
    {L"Moon Sap",L"Magic coating for 60s.",310,WardenDust,Form::Resin,0x6baaea,0},
    {L"Nettle Sap",L"Poison coating for 60s.",210,DreamerDust,Form::Resin,0x99a63f,0},
    {L"Rattling Skull",L"Lure nearby enemies to the impact.",145,UndertakerDust,Form::Skull,0x93bed3,0},
    {L"Pitch Bomb",L"Explode in a powerful fire burst.",210,Buckle,Form::Bomb,0x3f333c,0},
    {L"Sunseeker Dart",L"Homing blade. Costs mana.",0,None,Form::Knife,0x9eb0e7,0},
    {L"Sunsteel Shard",L"Raise a line of spears. Reusable.",0,None,Form::Spear,0xffe48c,0},
    {L"Null Charm",L"Dispel temporary effects on impact.",210,GuardianDust,Form::Charm,0xc4966a,0},
    {L"Mire Cake",L"Spread toxic buildup. Affects the thrower.",50,SluiceDust,Form::Fruit,0x704934,0},
    {L"Spark Bomb",L"Explodes on impact.",65,None,Form::Bomb,0xae6737,0},
    {L"Hook Knife",L"A heavy blade that causes bleed.",110,BarrowDust,Form::Knife,0xc4977b,0},
    {L"Thunder Pot",L"Shatter in an arc of lightning.",295,Pip,Form::Bomb,0xffe470,0},
    {L"Nettle Knife",L"A light poisoned blade.",105,DrifterDust,Form::Knife,0xa3b83c,0},
    {L"Stormglass Shard",L"Raise lightning spears. Reusable.",0,None,Form::Spear,0xbb9bc8,0},
    {L"Trailing Pitch Bomb",L"Drop a strong bomb behind you.",240,Buckle,Form::Bomb,0x5e3b34,0},
    {L"Trailing Spark Bomb",L"Drop a bomb behind you.",85,None,Form::Bomb,0xbc7134,0},
    {L"Trailing Mire Cake",L"Cast toxic waste backwards.",55,SluiceDust,Form::Fruit,0x846645,0},
    {L"Spinning Knife",L"Quick thrown blade.",25,None,Form::Knife,0xb2bac5,0},
    {L"Hush Charm",L"Silence healing. Lull treasure maws.",285,GuardianDust,Form::Charm,0xe6d9b3,0},
    {L"Heart Coal",L"Ignite vitality until death.",750,DrifterDust,Form::Coal,0xff4323,0},
    {L"Return Charm",L"Return to the last campfire.",190,None,Form::Bone,0xede9da,0},
    {L"Wayfarer's Compass",L"Reusable return to the last campfire.",0,None,Form::Spear,0xd76c40,0},
    {L"Snowleaf Twig",L"Conceal yourself until you act.",120,Saffron,Form::Bundle,0xe6e6d9,0},
    {L"Glow Pebble",L"Leave a coloured light.",12,None,Form::Gem,0xf3acfe,0},
    {L"Lost Penny",L"Consume for 50 copper.",0,None,Form::Soul,0xcde4fa,50},
    {L"Copper Button",L"Consume for 100 copper.",0,None,Form::Soul,0xc3cae6,100},
    {L"Copper Brooch",L"Consume for 200 copper.",0,None,Form::Soul,0xdcdaf1,200},
    {L"Traveler's Button",L"Consume for 300 copper.",0,None,Form::Soul,0xcde4fa,300},
    {L"Traveler's Brooch",L"Consume for 400 copper.",0,None,Form::Soul,0xc3cae6,400},
    {L"Scout's Button",L"Consume for 500 copper.",0,None,Form::Soul,0xdcdaf1,500},
    {L"Scout's Brooch",L"Consume for 600 copper.",0,None,Form::Soul,0xcde4fa,600},
    {L"Ranger's Button",L"Consume for 700 copper.",0,None,Form::Soul,0xc3cae6,700},
    {L"Ranger's Brooch",L"Consume for 800 copper.",0,None,Form::Soul,0xdcdaf1,800},
    {L"Knight's Button",L"Consume for 900 copper.",0,None,Form::Soul,0xcde4fa,900},
    {L"Knight's Brooch",L"Consume for 1100 copper.",0,None,Form::Soul,0xc3cae6,1100},
    {L"Warden's Button",L"Consume for 1300 copper.",0,None,Form::Soul,0xdcdaf1,1300},
    {L"Warden's Brooch",L"Consume for 1500 copper.",0,None,Form::Soul,0xcde4fa,1500},
    {L"Hero's Button",L"Consume for 1800 copper.",0,None,Form::Soul,0xc3cae6,1800},
    {L"Hero's Brooch",L"Consume for 2250 copper.",0,None,Form::Soul,0xdcdaf1,2250},
    {L"Veteran's Button",L"Consume for 2550 copper.",0,None,Form::Soul,0xcde4fa,2550},
    {L"Veteran's Brooch",L"Consume for 2800 copper.",0,None,Form::Soul,0xc3cae6,2800},
    {L"Captain's Button",L"Consume for 3000 copper.",0,None,Form::Soul,0xdcdaf1,3000},
    {L"Captain's Brooch",L"Consume for 3500 copper.",0,None,Form::Soul,0xcde4fa,3500},
    {L"Champion's Button",L"Consume for 4000 copper.",0,None,Form::Soul,0xc3cae6,4000},
    {L"Champion's Brooch",L"Consume for 5000 copper.",0,None,Form::Soul,0xdcdaf1,5000},
    {L"Mirror Spindle",L"Consume for 1500 copper.",0,None,Form::Soul,0x824583,1500},
    {L"Kiln Medal",L"Consume for 2000 copper.",0,None,Form::Soul,0x8ad8fc,2000},
    {L"Stray Spark",L"Consume for 2000 copper.",0,None,Form::Soul,0xd19758,2000},
    {L"Orra's Pearl",L"Consume for 5000 copper.",0,None,Form::Soul,0xab8186,5000},
    {L"Tundra Fang",L"Consume for 1300 copper.",0,None,Form::Soul,0xe28b42,1300},
    {L"Chimehorn Bell",L"Consume for 3800 copper.",0,None,Form::Soul,0xcfbf8f,3800},
    {L"Briarback Thorn",L"Consume for 3200 copper.",0,None,Form::Soul,0x824583,3200},
    {L"Nightfin Scale",L"Consume for 6200 copper.",0,None,Form::Soul,0x8ad8fc,6200},
    {L"Stormplate Shell",L"Consume for 3800 copper.",0,None,Form::Soul,0xd19758,3800},
    {L"Marrow Ring",L"Consume for 2400 copper.",0,None,Form::Soul,0xab8186,2400},
    {L"Vey's Mirror",L"Consume for 3000 copper.",0,None,Form::Soul,0xe28b42,3000},
    {L"Pearl Pendant",L"Consume for 1600 copper.",0,None,Form::Soul,0xcfbf8f,1600},
    {L"Sella's Spindle",L"Consume for 5500 copper.",0,None,Form::Soul,0x824583,5500},
    {L"Dialback's Sundial",L"Consume for 6700 copper.",0,None,Form::Soul,0x8ad8fc,6700},
    {L"Hunter's Lantern",L"Consume for 2200 copper.",0,None,Form::Soul,0xd19758,2200},
    {L"Silk Ribbon",L"Consume for 3500 copper.",0,None,Form::Soul,0xab8186,3500},
    {L"Choir Bell",L"Consume for 1800 copper.",0,None,Form::Soul,0xe28b42,1800},
    {L"Magma Wing",L"Consume for 5000 copper.",0,None,Form::Soul,0xcfbf8f,5000},
    {L"Coalheart Jewel",L"Consume for 6200 copper.",0,None,Form::Soul,0x824583,6200},
    {L"Elder Plume Quill",L"Consume for 5400 copper.",0,None,Form::Soul,0x8ad8fc,5400},
    {L"Furnace Pearl",L"Consume for 2500 copper.",0,None,Form::Soul,0xd19758,2500},
    {L"Orchard Seed",L"Consume for 1400 copper.",0,None,Form::Soul,0xab8186,1400},
    {L"Twin Signet",L"Consume for 4800 copper.",0,None,Form::Soul,0xe28b42,4800},
    {L"Foundry Seal",L"Consume for 3400 copper.",0,None,Form::Soul,0xcfbf8f,3400},
};
static_assert(sizeof(book)/sizeof(Detail)==Total && Total<255);
constexpr bool usable(int n){return n==Cordial||n==Azure||(n>=BloodMoss&&n<Total);}
constexpr bool gift(int n){return n>=Reedwatch&&n<=Sable;}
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
constexpr unsigned giftBit(int n){return gift(n)?1u<<(n-Reedwatch):0u;}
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
