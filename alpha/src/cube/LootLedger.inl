// The loot ledger: what each found material is for, what it trades for, and
// the smith materials that bosses and elites leave. Included once, at the end
// of TownGuildGoods.cpp, which already links the guild and fieldcraft goods.
#include "cube/LootLedger.h"
#include "cube/Mycology.h"
#include "cube/StarterKit.h"
#include "cube/QuestScenarios.h"
#include "cube/WollaySky.h"
#include "cube/CustomizationBench.h"
#include <array>
#include <cstdlib>
#include <cwctype>
#include <string>

namespace cube { namespace loot {
namespace {
using guild::FirstGather; using guild::FirstTrophy; using guild::TrophyCount;
// Specimen parts by their place in a habitat's ten: teeth, shells, claws,
// plumes, horns, roe, wings, bladders, pelts and the keeper's core.
constexpr int partFamily[10]={Bone,Bone,Bone,Hide,Bone,Essence,Hide,Essence,Hide,Crystal};
// guild::plants order. The six surface plants, then two per mine gallery.
constexpr Material gathered[guild::GatherCount]={
    {Common,Herb},{Common,Essence},{Common,Herb},{Common,Herb},{Common,Herb},{Common,Herb},
    {Uncommon,Crystal},{Uncommon,Herb},{Uncommon,Fibre},{Uncommon,Crystal},{Uncommon,Gem},{Uncommon,Herb},
    {Uncommon,Herb},{Uncommon,Herb},{Uncommon,Herb},{Uncommon,Crystal},{Uncommon,Herb},{Uncommon,Crystal}};
// guild::creatures order: ordinary quarry, harder quarry, then the great beasts.
// The smith's heart trophies (golem, lich, ember golem, snow golem, mire
// oracle) are the rare and prized ones; smithy::part keys the same indices.
constexpr Material trophies[TrophyCount]={
    {Common,Hide,true},{Common,Hide,true},{Common,Essence,true},{Common,Essence,true},{Common,Essence,true},
    {Uncommon,Bone,true},{Uncommon,Ore,true},{Common,Bone,true},{Uncommon,Fibre,true},{Uncommon,Fibre,true},
    {Uncommon,Bone,true},{Common,Bone,true},{Common,Essence,true},{Common,Essence,true},{Uncommon,Bone,true},
    {Uncommon,Essence,true},{Rare,Ore,true},{Prized,Crystal,true},{Uncommon,Hide,true},{Rare,Essence,true},
    {Rare,Crystal,true},{Rare,Fibre,true},{Uncommon,Bone,true},{Uncommon,Fibre,true}};
Material nugget(int material) {
    switch(material) {
    case ItemMaterialIron: return {Common,Ore,true};
    case ItemMaterialSilver: case ItemMaterialGold: return {Uncommon,Ore,true};
    case ItemMaterialEmerald: return {Uncommon,Gem,true};
    case ItemMaterialSapphire: case ItemMaterialRuby: return {Rare,Gem,true};
    case ItemMaterialDiamond: return {Prized,Gem,true};
    default: return {};
    }
}
const wchar_t *const tierNames[]={L"",L"common",L"uncommon",L"rare",L"prized"};
const wchar_t *const familyNames[]={L"",L"ore",L"gem",L"hide",L"bone",L"crystal",L"fibre",L"essence",L"herb"};
// Tooltip descriptions say what a thing is, in a line or two, never what to
// do with it. Specimen parts read "<feel>, taken from a <beast>. <land>."
constexpr const wchar_t *partFeel[10]={
    L"Hard and keen-edged",L"A tough, curved plate",L"Small, hooked and stubborn",L"Light as a breath",
    L"Heavy and ridged",L"Soft, rich and faintly sweet",L"Thin enough to see the light through",
    L"A taut little sac that sloshes when shaken",L"Thick, soft and warm",L"A dense, strange keepsake"};
constexpr const wchar_t *habitatAir[10]={
    L"Gritty with quarry dust.",L"It smells of oil and warm brass.",L"Still damp from the river.",
    L"Flecked with moss and bark.",L"Warm, and smelling of soot.",L"Dry as an old page.",
    L"It smells of peat and still water.",L"Cold to the touch.",L"Bleached pale by the sun.",
    L"It smells of hedgerow and dew."};
// fieldcraft::herbs order, one for each land.
constexpr const wchar_t *fieldHerbs[10]={
    L"A jointed blue stem that grows among quarry stones.",
    L"A crust of grey-green lichen that creeps over old metal.",
    L"A pale river reed with a pearly sheen.",
    L"A sour-leaved vine that climbs the woodland trunks.",
    L"A dark, wrinkled cap that thrives in warm ash.",
    L"Small white starred flowers that grow over old graves.",
    L"A fragrant marsh herb with tiny purple flowers.",
    L"A woolly blue flower from the high snowfields.",
    L"A salty, jointed desert plant dried crisp by the sun.",
    L"Pale seed heads that open only on clear nights."};
// guild::plants order: the six surface plants, then two per mine gallery.
constexpr const wchar_t *gatheredLore[guild::GatherCount]={
    L"A wiry stem of small lilac flowers that lines old roads.",
    L"A bead of golden tree sap, hardened and faintly fragrant.",
    L"Tiny dark seeds shaken from a tall blue spire.",
    L"A stinging nettle that leans with the hilltop wind.",
    L"A pale, leathery bracket that grows on old birch trunks.",
    L"Deep orange threads from a crocus of the wet meadows.",
    L"Clear salt crystals that split the light into thin colours.",
    L"A small violet that roots in the cracks of ore veins.",
    L"Grey flax that grows in the still, dry air of old tombs.",
    L"Old amber with dark marks inside, like a script no one reads.",
    L"A cave pearl rolled smooth by dripping water.",
    L"Cool, peppery cress from the pools under the hills.",
    L"A pale daisy that blooms without ever seeing the sun.",
    L"An orange, honeycombed cap that grows in the dark.", // patch 750: its model is orange (the player: the text said white)
    L"A dried bud that stays warm long after it is picked.",
    L"Thin flakes of glittering stone from the kiln galleries.",
    L"A dark leaf with a soothing, resinous smell.",
    L"A quartz point with a faint star caught inside."};
// guild::creatures order.
constexpr const wchar_t *trophyLore[TrophyCount]={
    L"A tough cord of sinew from a grey wolf.",
    L"A thin, leathery wing membrane from a cave bat.",
    L"A papery comb from a hornet nest, still sticky with honey.",
    L"A wobbling lump of green slime that smells of cut grass.",
    L"Cool blue slime, clear as spring water.",
    L"An old bone scratched all over with tiny marks.",
    L"A heavy stone from a rockling that tugs at iron.",
    L"A broad plate of crab shell, ridged like the tideline.",
    L"A wisp of grey veil that drifts even without wind.",
    L"A coarse braid of gnoll hair, knotted with beads.",
    L"A lump of stone worn smooth in an ogre's fist.",
    L"A wing case from a bark beetle, grained like elm wood.",
    L"Dark wax from a fire beetle. It smoulders when rubbed.",
    L"A spitter's sac, sloshing with clear rainwater.",
    L"A thick, knobbly scale from a river crocodile.",
    L"Pale threads of fungus that grew through the restless dead.",
    L"A carved stone bearing from a golem's joint, still humming.",
    L"A sliver of a lich's vessel, cold and faintly whispering.",
    L"A heavy hank of mammoth wool, warm even when wet.",
    L"The glowing core of an ember golem, heavy and hot.",
    L"A clear disc of ice from a snow golem. It never melts.",
    L"A hollow reed from a mire oracle's staff, carved with rings.",
    L"An antler tip from a cinder hart, blackened and still warm.",
    L"Soft silk from a lumen moth that glows faintly in the dark."};
const std::wstring &specimenLore(int index) {
    static const auto table=[] {
        std::array<std::wstring,fieldcraft::Count> t;
        for(int n=0;n<fieldcraft::Count;++n) {
            std::wstring beast;
            for(const char *c=fieldcraft::species[n].name;*c;++c) beast.push_back(wchar_t(static_cast<unsigned char>(*c)));
            const wchar_t first=beast.empty()?L'x':wchar_t(std::towlower(beast[0]));
            const bool vowel=first==L'a'||first==L'e'||first==L'i'||first==L'o'||first==L'u';
            t[n]=std::wstring(partFeel[n%10])+L", taken from "+(vowel?L"an ":L"a ")+beast+L". "+habitatAir[(n/10)%10];
        }
        return t;
    }();
    return table[index<0||index>=fieldcraft::Count?0:index];
}
const wchar_t *nuggetLore(int material) {
    switch(material) {
    case ItemMaterialIron: return L"A lump of raw iron ore, rust-red at the edges.";
    case ItemMaterialSilver: return L"A bright nugget of raw silver.";
    case ItemMaterialGold: return L"A soft, heavy nugget of raw gold.";
    case ItemMaterialEmerald: return L"A rough green stone with a clear heart.";
    case ItemMaterialSapphire: return L"A rough stone of deep, cold blue.";
    case ItemMaterialRuby: return L"A rough stone the colour of embers.";
    case ItemMaterialDiamond: return L"A hard, flawless stone that throws back every light.";
    default: return nullptr;
    }
}
}

Material classify(const Item &item) {
    // Mushroom Woods parts and forage (Mycology.h): the thread and the heartwood are smith stock.
    switch(mycology::itemIndex(item)) {
    case mycology::Spores: case mycology::SporeSac: return {Common,Essence};
    case mycology::CapSlice: return {Common,Hide};
    case mycology::Thread: return {Uncommon,Fibre,true};
    case mycology::Gills: return {Uncommon,Essence};
    case mycology::Heartwood: return {Rare,Bone,true};
    case mycology::Button: case mycology::Chanterelle: return {Common,Herb};
    case -1: break;
    default: return {};
    }
    const int field=fieldcraft::itemIndex(item);
    if(field>=0) {
        if(field<fieldcraft::Count) return {field%10==9?Rare:Uncommon,partFamily[field%10],true};
        if(field<fieldcraft::FirstPattern) return {Common,Herb};
        return {};
    }
    // Sky relics keep their own appraisal and story; they are not smith stock.
    if(sky::relicIndex(item)>=0) return {};
    if(item.category!=ItemCategoryMaterial) return {};
    if(item.id>=FirstGather && item.id<FirstGather+guild::GatherCount) return gathered[item.id-FirstGather];
    if(item.id>=FirstTrophy && item.id<FirstTrophy+TrophyCount) return trophies[item.id-FirstTrophy];
    // A marked nugget or crystal is someone's relic (old-court artifacts), not ore.
    if(item.modifier) return {};
    switch(item.id) {
    case MaterialItemNugget: return nugget(item.material);
    case MaterialItemCube: return item.material==ItemMaterialIron && !item.flags && !item.spiritCount
                                  ? Material{Common,Ore,true} : Material{};
    case MaterialItemCrystal: return item.material==ItemMaterialIce?Material{Uncommon,Crystal}:Material{};
    case 87: return {Prized,Hide};  // Wind-plume, one per sky garden
    case 88: return {Prized,Gem};   // Sun opal, one per sky ruin
    default: return {};
    }
}
const wchar_t *tierName(int tier) {return tier>=0 && tier<=Prized?tierNames[tier]:L"";}
const wchar_t *familyName(int family) {return family>=0 && family<=Herb?familyNames[family]:L"";}

const wchar_t *hint(const Item &item) {
    if(int n=glade::find(item);n>=0)return glade::hint(n);
    if(const wchar_t *mushroom=mycology::lore(item)) return mushroom;
    if(const wchar_t *potion=elixir::lore(item)) return potion; // patch 748: the brewed potions (ElixirItems.h)
    if(const wchar_t *humble=starter::lore(item)) return humble; // the tallow stub (StarterKit.h)
    if(const auto *s=quests::scenario(quests::keepsakeScenario(item))) return s->done;
    const int field=fieldcraft::itemIndex(item);
    if(field>=fieldcraft::Count && field<fieldcraft::FirstPattern) return fieldHerbs[(field-fieldcraft::Herb)%10];
    if(field>=0 && field<fieldcraft::Count) return specimenLore(field).c_str();
    if(field>=0) return nullptr;
    if(item.category!=ItemCategoryMaterial) return nullptr;
    if(item.id>=FirstGather && item.id<FirstGather+guild::GatherCount) return gatheredLore[item.id-FirstGather];
    if(item.id>=FirstTrophy && item.id<FirstTrophy+TrophyCount) return trophyLore[item.id-FirstTrophy];
    // Marked pieces are relics with their own names; sky relics keep their story.
    if(item.modifier || sky::relicIndex(item)>=0) return nullptr;
    switch(item.id) {
    case 87: return L"A long plume that rides the wind of the high islands.";
    case 88: return L"A warm opal that holds a little of the sunset.";
    case MaterialItemNugget: return nuggetLore(item.material);
    case MaterialItemCube:
        return item.material==ItemMaterialIron && !item.flags && !item.spiritCount
            ? L"A block of worked iron, squared and heavy." : nullptr;
    case MaterialItemCrystal:
        return item.material==ItemMaterialIce?L"A shard of deep ice that never quite melts.":nullptr;
    case MaterialItemSpirit: return ::cube::bench::spiritLore(item.material); // 2.2.15 (CustomizationBench.h)
    case MaterialItemLog: return L"A rough length of timber, still in its bark.";
    case MaterialItemFiber: return L"A bundle of tough, stringy plant fibres.";
    case MaterialItemCapsule: return L"A soft, fluffy seed capsule.";
    case MaterialItemCobweb: return L"A sticky tangle of spider silk.";
    case MaterialItemYarn: return L"A neatly spun skein of yarn.";
    case MaterialItemHeartflower: return L"A red, heart-shaped flower, warm to the touch.";
    case MaterialItemFrozenHeartflower: return L"A heartflower sealed in a shell of clear ice.";
    case MaterialItemMushroom: return L"A pale, earthy cap that grows in damp shade.";
    case MaterialItemGinsengRoot: return L"A forked, knobbly root with a bitter, earthy smell.";
    default: return nullptr;
    }
}

int tradeValue(const Item &item) {
    // Specimens, herbs, patterns and sky relics keep their own appraisals.
    if(fieldcraft::itemIndex(item)>=0 || sky::relicIndex(item)>=0 || mycology::itemIndex(item)>=0) return -1;
    if(item.category!=ItemCategoryMaterial) return -1;
    const auto m=classify(item);
    if(m.tier==NoTier) return -1;
    if(m.family==Herb) return m.tier==Common?3:7;
    constexpr int value[]={0,6,14,40,120};
    return value[m.tier];
}

void spoils(World &w,Creature &victim,Creature *owner,std::set<Zone *> *changed) {
    if(w.m_client || victim.m_entityData.hostilityType!=HostilityEnemy) return;
    const int race=victim.m_entityData.race,level=victim.m_entityData.level;
    const bool tinted=(victim.m_entityData.appearance.appearanceFlags&(1<<AppearanceFlagTinted))!=0;
    Item gem;
    gem.category=ItemCategoryMaterial; gem.id=MaterialItemNugget; gem.level=1;
    float scale=3.f;
    if(victim.isBoss()) {
        // The great beasts leave the stone the smith wants most. The four
        // legends always leave a diamond; the other boss races half the time
        // leave a gem graded by how strong they were.
        const bool legend=race==RaceDragon || race==RaceHellDemon || race==RaceRuneGiant || race==RaceLich;
        if(!legend && std::rand()%2) return;
        if(legend) {gem.material=ItemMaterialDiamond;gem.rarity=ItemRarityYellow;}
        else if(level<10) {gem.material=ItemMaterialEmerald;gem.rarity=ItemRarityGreen;}
        else if(level<25) {gem.material=ItemMaterialSapphire;gem.rarity=ItemRarityBlue;}
        else {gem.material=ItemMaterialRuby;gem.rarity=ItemRarityPurple;}
    } else if(tinted) {
        // Elites carry a little worked iron (the smith's base stock), now and
        // then a green stone.
        if(std::rand()%3) return;
        if(std::rand()%10==0) {gem.material=ItemMaterialEmerald;gem.rarity=ItemRarityGreen;}
        else {gem.id=MaterialItemCube;gem.material=ItemMaterialIron;gem.level=2;scale=1.f;}
    } else return;
    w.dropReservedItem(gem,victim.m_entityData.position,0.f,scale,changed,owner);
}
} }
