#include "cube/Fieldcraft.h"
#include "cube/Mycology.h"
#include "cube/FarmPlots.h"
#include "cube/TownGuild.h"
#include "cube/TownGuildGoods.h"
#include "cube/ElixirItems.h" // patch 748: the brewed potions' lore (LootLedger.inl) and their carrot
#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include "cube/WollayLands.h"
#include "cube/Creature.h"
#include "cube/Formula.h"
#include "cube/RaceIds.h"
#include "cube/SpriteIds.h"
#include "cube/CreatureIds.h"
#include "cube/ClassKin.h"
#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <cstdlib>

#include "MoonGoods.h"
namespace cube { namespace guild {
namespace {
struct Forage { const wchar_t *name; int sprite; };
constexpr Forage plants[] = {
    {L"Roadside vervain",SpriteGinsengRoot},{L"Amber resin",SpriteWoodCube},
    {L"Larkspur seed",SpritePlantFiber},{L"Wind nettle",SpriteParrotFeather},
    {L"Birch polypore",SpriteMushroom},{L"Marsh saffron",SpriteHeartflower},
    {L"Prism salt",SpriteIceCrystal},{L"Vein violet",SpriteSoulflower},
    {L"Tomb flax",SpritePlantFiber},{L"Cipher amber",SpriteGoldNugget},
    {L"Mirror pearl",SpriteSilverNugget},{L"Moonwater cress",SpriteGinsengRoot},
    {L"Feverfew of the deep",SpriteHeartflower},{L"Blind morel",SpriteShimmerMushroom},
    {L"Ember clove",SpriteFireCube},{L"Kiln mica",SpriteRubyNugget},
    {L"Night balm",SpriteSoulflower},{L"Star quartz",SpriteDiamondNugget}
};
struct Specimen { int race; const wchar_t *quarry,*part; int model; };
constexpr Specimen creatures[] = {
    {RaceWolf,L"wolf",L"Greywolf sinew",SpriteIceCoatedYarn},
    {RaceBat,L"bat",L"Echo membrane",SpriteParrotFeather},
    {RaceHornet,L"hornet",L"Hornet honeycomb",SpriteGoldNugget},
    {RaceGreenSlime,L"green slime",L"Meadow gel",SpriteJellyGreen},
    {RaceBlueSlime,L"blue slime",L"Springwater gel",SpriteJellyBlue},
    {RaceSkeleton,L"skeleton",L"Scriven bone",SpriteIceCrystal},
    {RaceRockling,L"rockling",L"Rockling lodestone",SpriteIronNugget},
    {RaceCrab,L"crab",L"Tideplate shell",SpriteCopperCoin},
    {RaceFrightener,L"frightener",L"Vesper veil",SpriteCobweb},
    {RaceGnoll,L"gnoll",L"Gnoll braid",SpriteIceCoatedYarn},
    {RaceOgre,L"ogre",L"Ogre knucklestone",SpriteSandstone},
    {RaceBarkBeetle,L"bark beetle",L"Elm carapace",SpriteWoodCube},
    {RaceFireBeetle,L"fire beetle",L"Coalheart wax",SpriteFireCube},
    {RaceSpitter,L"spitter",L"Rain bladder",SpriteFlask},
    {RaceCrocodile,L"crocodile",L"River scute",SpriteIronCube},
    {RaceZombie,L"zombie",L"Grave mycelium",SpriteShimmerMushroom},
    {RaceGolem,L"golem",L"Rune bearing",SpriteIronNugget},
    {RaceLich,L"lich",L"Phylactery shard",SpriteUnholyCube},
    {RaceMammoth,L"mammoth",L"Winter fleece",SpriteMammothHair},
    {RaceEmberGolem,L"ember golem",L"Crucible heart",SpriteRubyNugget},
    {RaceSnowGolem,L"snow golem",L"Rime lens",SpriteIceCube},
    {RaceMireOracle,L"mire oracle",L"Oracle reed",SpriteReed},
    {RaceCinderHart,L"cinder hart",L"Cindered tine",SpriteFireCube},
    {RaceLumenMoth,L"lumen moth",L"Lantern silk",SpriteIceCoatedYarn}
};
static_assert(sizeof(plants)/sizeof(*plants)==GatherCount && sizeof(creatures)/sizeof(*creatures)==TrophyCount);
static_assert(elixir::CarrotId==wollay::farm::Carrot, "the Hawkeye Potion's carrot is the farm's");
enum Craft { Mail, Ring, Amulet, Meal, Draught, Boots, Gloves, Mantle };
struct Pattern { const wchar_t *name; Craft craft; int herb,level; };
constexpr Pattern book[] = {
    {L"Trailrunner boots",Boots,0,2},{L"Echo pendant",Amulet,1,3},{L"Honeyed seedcakes",Meal,2,2},
    {L"Nettle poultice",Draught,3,1},{L"Clearwater tonic",Draught,4,2},{L"Scrivener's signet",Ring,5,5},
    {L"Lodestone gauntlets",Gloves,6,7},{L"Tidebreak mantle",Mantle,7,6},{L"Veilweave coat",Mail,8,9},
    {L"Wayfarer's wraps",Gloves,9,6},{L"Knucklebone collar",Amulet,10,10},{L"Elmward cuirass",Mail,11,6},
    {L"Firekeeper's cordial",Draught,12,7},{L"Rainsong broth",Meal,13,8},{L"Ferryman's boots",Boots,14,9},
    {L"Gravewort broth",Meal,15,8},{L"Gatewright's ring",Ring,16,14},{L"Last-light amulet",Amulet,17,18},
    {L"Frostpath cloak",Mantle,0,13},{L"Furnaceworker's mitts",Gloves,14,17},
    {L"Snowblind signet",Ring,7,15},{L"Oracle's tisane",Draught,11,14},
    {L"Ember runner's mail",Mail,15,17},{L"Mothlight stole",Mantle,17,13}
};
// 2.2.15 (ClassKin.h): the stem a class-gear pattern lends its kin (Lodestone gauntlets: Lodestone
// gloves, Lodestone handwraps, Lodestone bracers); nullptr for patterns every calling uses.
constexpr const wchar_t *kinStems[]={
    L"Trailrunner",nullptr,nullptr,nullptr,nullptr,nullptr,L"Lodestone",L"Tidebreak",L"Veilweave",L"Wayfarer's",
    nullptr,L"Elmward",nullptr,nullptr,L"Ferryman's",nullptr,nullptr,nullptr,L"Frostpath",L"Furnaceworker's",
    nullptr,nullptr,L"Ember runner's",L"Mothlight"};
static_assert(sizeof(kinStems)/sizeof(*kinStems)==sizeof(book)/sizeof(*book));
constexpr int PatternMark=0x17610000;
Item output(int index) {
    const auto &p=book[index]; Item i; i.modifier=PatternMark+index;i.level=short(p.level);
    i.rarity=p.level>=14?2:p.level>=5?1:0;
    switch (p.craft) {
    case Ring:i.category=ItemCategoryRing;i.material=ItemMaterialSilver;break;
    case Amulet:i.category=ItemCategoryNeck;i.material=ItemMaterialGold;break;
    case Mail:i.category=ItemCategoryChest;i.material=ItemMaterialIron;break;
    case Boots:i.category=ItemCategoryFeet;i.material=ItemMaterialCotton;break;
    case Gloves:i.category=ItemCategoryHands;i.material=ItemMaterialIron;break;
    case Mantle:i.category=ItemCategoryShoulder;i.material=ItemMaterialLinen;break;
    case Meal:i.category=ItemCategoryConsumable;i.id=ConsumableGinsengSoup;break;
    case Draught:i.category=ItemCategoryConsumable;i.id=ConsumableLifePotion;break;
    }
    return i;
}
// The calling whose kin of its pattern this item is (0 for the pattern itself), or -1.
int kinCalling(const Item &i) {
    if(i.modifier<PatternMark || i.modifier>=PatternMark+TrophyCount) return -1;
    return kin::calling(i,output(int(i.modifier-PatternMark)));
}
int pattern(const Item &i) {
    return kinCalling(i)>=0?int(i.modifier-PatternMark):-1;
}
const wchar_t *kinName(int n,const Item &i) {
    static const auto table=[] {
        std::array<std::wstring,TrophyCount*kin::CallingCount> t;
        for(int p=0;p<TrophyCount;++p) if(kinStems[p])
            for(int c=0;c<kin::CallingCount;++c) t[p*kin::CallingCount+c]=kin::name(kinStems[p],kin::of(output(p),kin::callings[c]),true);
        return t;
    }();
    const int slot=kin::callingSlot(kinCalling(i));
    if(slot<0) return nullptr;
    const auto &label=table[n*kin::CallingCount+slot];
    return label.empty()?nullptr:label.c_str();
}
void sprig(Zone &z,int x,int y,int h,int id,float offset=.5f) {
    if(x/256!=z.m_position[0] || y/256!=z.m_position[1]) return;
    Zone::ZoneItem d;d.item=goods(id);d.position={Fixed(x)+offset,Fixed(y)+offset,Fixed(h)+.3f};
    d.rotation=float(wollay::landHash(id,x,y)%360);
    d.flags=1<<ZoneItemFlagGeneratedMaterial;z.m_items.push_back(d);
}
}
Item goods(int id) { Item i;i.category=ItemCategoryMaterial;i.id=static_cast<unsigned char>(id);return i; }
const wchar_t *goodsName(int id) {
    if(id>=FirstGather && id<FirstGather+GatherCount) return plants[id-FirstGather].name;
    if(id>=FirstTrophy && id<FirstTrophy+TrophyCount) return creatures[id-FirstTrophy].part;
    return nullptr;
}
const wchar_t *quarryName(int n) {return n>=0 && n<TrophyCount?creatures[n].quarry:L"quarry";}
int trophyForRace(int race) {
    for(int n=0;n<TrophyCount;++n)if(creatures[n].race==race)return FirstTrophy+n;
    return -1;
}
int trophyRace(int index) {return creatures[index].race;}
const wchar_t *name(const Item &i) {
    if(i.category==ItemCategoryMaterial)return goodsName(i.id);
    const int n=pattern(i);if(n<0)return nullptr;
    return kinCalling(i)>0?kinName(n,i):book[n].name;
}
int materialSprite(const Item &i) {
    if(i.category!=ItemCategoryMaterial)return -1;
    if(i.id>=FirstGather && i.id<FirstGather+GatherCount)return plants[i.id-FirstGather].sprite;
    if(i.id>=FirstTrophy && i.id<FirstTrophy+TrophyCount)return creatures[i.id-FirstTrophy].model;
    return -1;
}
bool crafted(const Item &item) {return pattern(item)>=0;}
bool recipe(const Item &item,Formula &f) {
    int n=pattern(item);if(n<0)return false;
    f.ingredients.push_back({goods(FirstTrophy+n),1});
    f.ingredients.push_back({goods(FirstGather+book[n].herb),2});
    switch(book[n].craft) {
    case Meal:f.workstationRequired=WorkstationCampfire;break;
    case Draught:f.workstationRequired=WorkstationWater;break;
    case Mail:case Gloves:f.workstationRequired=WorkstationAnvil;break;
    case Boots:case Mantle:f.workstationRequired=WorkstationLoom;break;
    default:f.workstationRequired=WorkstationWorkbench;break;
    }
    if(kinCalling(item)>0)f.workstationRequired=kin::bench(item);
    return true;
}
// 2.2.6 (recipe-discovery): a guild pattern is learnt by holding its creature's trophy for the
// first time (the guild book's own key material). Before, every pattern up to the traveler's level
// was known outright, so a level-9 character saw a Veilweave coat without ever meeting a
// frightener. Patterns already known (saved in knownFormulas) are kept.
void teach(Creature &c) {
    if(!c.m_playerData)return;
    for(const auto &tab:c.m_inventory.m_inventoryTabs)for(const auto &stack:tab) {
        if(stack.quantity<=0 || stack.item.category!=ItemCategoryMaterial ||
           stack.item.id<FirstTrophy || stack.item.id>=FirstTrophy+TrophyCount)continue;
        // 2.2.15: gear another calling wears is taught as this calling's kin of it (ClassKin.h).
        Item i=kin::of(output(stack.item.id-FirstTrophy),c.m_entityData.classType);
        if(!c.knowsFormula(i))c.m_playerData->knownFormulas.push_back(i);
    }
}
// Patch 750 (the player: "I keep finding these blind morel next to the flowers every single time. It's weird that
// they're spawning together"): every stand grew the floor's two growths side by side on one block. A stand now
// grows one of them. `stand` counts the floor's stands, so the two alternate from stand to stand and a floor
// always grows both, each in its own places.
void harvest(World &,Zone &z,int x,int y,int h,int theme,int stand) {
    if(theme<0||theme>=GalleryThemeCount)return;
    sprig(z,x,y,h,galleryMaterial(theme,stand&1));
}
bool renewable(const Zone::ZoneItem &d) {
    if((d.flags&(1<<ZoneItemFlagGeneratedMaterial)) && glade::find(d.item)>=0)return true;
    if((d.flags&(1<<ZoneItemFlagGeneratedMaterial)) && mycology::forage(d.item)) return true;
    // 2.2.17: field and wild produce grows back after it is picked (FarmPlots.h).
    if(wollay::farm::produce(d)) return true;
    if((d.flags&(1<<ZoneItemFlagGeneratedMaterial)) && fieldcraft::itemIndex(d.item)>=fieldcraft::Herb &&
       fieldcraft::itemIndex(d.item)<fieldcraft::FirstPattern) return true;
    return (d.flags & (1<<ZoneItemFlagGeneratedMaterial)) && d.item.category==ItemCategoryMaterial &&
           d.item.id>=FirstGather && d.item.id<FirstGather+GatherCount;
}
namespace {
// The open ground a wild plant can root in (not a canopy, roof, road or pool).
int wildFloor(World &w,Zone &z,int x,int y) {
    auto *f=w.getField(x,y,&z);if(!f || !f->m_size)return -1;
    const int floor=f->m_baseZ+f->m_size-1;
    const int type=w.getBlock(x,y,floor,&z).blockType();
    if(floor<1 || (type!=BlockGrass && type!=BlockGround && type!=BlockSand && type!=BlockSnow && type!=BlockRock))return -1;
    return floor;
}
// A trunk foot within a few blocks: resin and polypore grow on old wood.
bool besideTrunk(World &w,Zone &z,int x,int y,int floor) {
    for(int dx=-2;dx<=2;++dx)for(int dy=-2;dy<=2;++dy)
        for(int h=1;h<=3;++h)if(w.getBlock(x+dx,y+dy,floor+h,&z).blockType()==BlockTree)return true;
    return false;
}
// Open water near the plot: marsh saffron keeps its feet wet.
bool besideWater(World &w,Zone &z,int x,int y,int floor) {
    for(int dx=-6;dx<=6;dx+=2)for(int dy=-6;dy<=6;dy+=2)
        for(int h=floor-2;h<=floor+1;++h)if(w.getBlock(x+dx,y+dy,h,&z).blockType()==BlockWater &&
            w.getBlock(x+dx,y+dy,h+1,&z).blockType()==BlockAir)return true;
    return false;
}
bool supportsHerb(World &w,Zone &z,int x,int y,int floor,int kind) {
    if(floor<0 || w.getBlock(x,y,floor+1,&z).blockType()!=BlockAir)return false;
    if(kind==1 || kind==4)return besideTrunk(w,z,x,y,floor);
    if(kind==5)return besideWater(w,z,x,y,floor);
    const int ground=w.getBlock(x,y,floor,&z).blockType();
    return ground==BlockGrass || ground==BlockGround;
}
}
// ---- Patch 725: the six herbs of the factor's supply orders grow round every town ----
// The player, holding an order for three marsh saffron: "I can't find them anywhere ... I followed the feet and it
// put me back into the center of town ... I looked all over the woods and fields around town and nothing."
// Two things were wrong. No wild herb grew anywhere in a town's own 2,048-block square of the map (the rule
// below skipped every zone of a city's record), and outside it a zone held only the three herbs of its
// biome, so an order could name a plant the country never grows. And the order's marker was the hall door.
// Now each zone of a town's square outside the town itself carries two stands of three sprigs of one
// herb, the six herbs taking turns from zone to zone so every one of them is within a few hundred blocks
// of every hall. A stand roots in its own kind of place in its patch (saffron by open water, resin and
// polypore at a trunk foot, the rest on open grass or earth), or on open ground where the patch has no
// such place. herbSpot gives the journal the nearest patch's middle, not the plants themselves.
namespace {
bool townGround(const Region::Record &r,int x,int y,float margin) {
    const float dx=float(x)-float(int(r.center[0])),dy=float(y)-float(int(r.center[1])),reach=float(r.radius)+margin;
    return dx*dx+dy*dy<reach*reach;
}
int orderKind(int zx,int zy) { return ((zx+2*zy)%SurfaceGatherCount+SurfaceGatherCount)%SurfaceGatherCount; }
// The middle of one of a zone's two herb patches, clear of the town.
bool orderPatch(unsigned seed,const Region::Record &r,int zx,int zy,int stand,int &ax,int &ay) {
    for(int attempt=0;attempt<6;++attempt) {
        const unsigned h=wollay::landHash(seed^0x68657262u,zx*8+stand,zy*8+attempt);
        ax=zx*256+46+int(h%164u);ay=zy*256+46+int((h>>10)%164u);
        if(!townGround(r,ax,ay,70.f))return true;
    }
    return false;
}
void orderStands(World &w,Zone &z,const Region::Record &r) {
    const int zx=z.m_position[0],zy=z.m_position[1],kind=orderKind(zx,zy);
    // Test harness only (NOVA_PLAYTEST_UI): NOVA_HERB_LOG names a file that lists each sprig planted.
    static const std::wstring log=[] {
        const wchar_t *ui=_wgetenv(L"NOVA_PLAYTEST_UI"),*v=_wgetenv(L"NOVA_HERB_LOG");
        return ui && *ui && v?std::wstring(v):std::wstring();
    }();
    for(int stand=0;stand<2;++stand) {
        int ax=0,ay=0;
        if(!orderPatch(unsigned(w.m_generationSeed),r,zx,zy,stand,ax,ay))continue;
        // The plants stand some twenty to thirty-five blocks off the patch's middle (the journal's mark), so the
        // mark brings the traveler to the right ground and the looking is still theirs (the player: "I don't want the
        // quest marker to just show me where they are obviously").
        const unsigned off=wollay::landHash(unsigned(w.m_generationSeed)^0x7374616eu,ax,ay);
        const float bearing=float(off%360u)*.0174533f,away=float(20+int((off>>9)%16u));
        ax+=int(std::lround(std::cos(bearing)*away));ay+=int(std::lround(std::sin(bearing)*away));
        int planted=0;
        for(int pass=0;pass<2 && planted<3;++pass)
            for(int ring=0;ring<=13 && planted<3;++ring)for(int k=0;k<(ring?8:1) && planted<3;++k) {
                const float turn=(float(k)*45.f+float(ring)*17.f)*.0174533f;
                const int x=ax+int(std::lround(std::cos(turn)*float(ring*3))),y=ay+int(std::lround(std::sin(turn)*float(ring*3)));
                if(x/256!=zx || y/256!=zy || townGround(r,x,y,24.f))continue;
                const int floor=wildFloor(w,z,x,y);
                if(floor<0 || w.getBlock(x,y,floor+1,&z).blockType()!=BlockAir)continue;
                if(pass==0 ? !supportsHerb(w,z,x,y,floor,kind) : w.getBlock(x,y,floor,&z).blockType()==BlockRock)continue;
                bool taken=false;
                for(const auto &d:z.m_items)if(int(d.position[0])==x && int(d.position[1])==y)taken=true;
                if(taken)continue;
                sprig(z,x,y,floor+1,FirstGather+kind);++planted;
                if(!log.empty()) {
                    FILE *out=nullptr;
                    if(!_wfopen_s(&out,log.c_str(),L"a") && out) {
                        std::fprintf(out,"herb %d at %d %d %d patch %d %d pass %d\n",kind,x,y,floor+1,ax,ay,pass);
                        std::fclose(out);
                    }
                }
            }
    }
}
}
bool herbSpot(World &w,int townX,int townY,int kind,int &x,int &y) {
    if(!w.m_livingGeography || kind<0 || kind>=SurfaceGatherCount)return false;
    const auto *r=w.getRecord(townX/2048,townY/2048);
    if(!r || r->kind!=Region::Record::SceneryCity)return false;
    const int zx0=(townX/2048)*8,zy0=(townY/2048)*8;
    long long best=-1;
    for(int zx=zx0;zx<zx0+8;++zx)for(int zy=zy0;zy<zy0+8;++zy) {
        if(orderKind(zx,zy)!=kind)continue;
        for(int stand=0;stand<2;++stand) {
            int ax=0,ay=0;
            if(!orderPatch(unsigned(w.m_generationSeed),*r,zx,zy,stand,ax,ay))continue;
            const long long dx=ax-townX,dy=ay-townY,d=dx*dx+dy*dy;
            if(best<0 || d<best){best=d;x=ax;y=ay;}
        }
    }
    return best>=0;
}
// 2.2.3: before, every wild zone carried three clusters of three sprigs (up
// to nine pickups) dropped on whatever block topped the column, canopies
// included. Now one wild zone in three has one stand of two, and only where
// that plant would grow: resin and polypore at a trunk foot, saffron by
// water, the others on open grass or earth. The stand regrows after picking.
void wildHarvest(World &w,Zone &z,const Region::Record &r) {
    if(w.m_layoutSource==LayoutSource::LegacyHost || (!w.m_client && !w.shownWorld()))return;
    if(w.m_livingGeography && r.kind==Region::Record::SceneryCity){orderStands(w,z,r);return;} // patch 725
    if(r.kind==Region::Record::SceneryCity || z.cell.kind!=Region::Cell::StructureNone)return;
    int x0=z.m_position[0]*256,y0=z.m_position[1]*256;
    unsigned seed=wollay::landHash(w.m_generationSeed,x0,y0);
    if(seed%3u)return;
    for(int probe=0;probe<12;++probe){
        unsigned h=wollay::landHash(seed,probe,31);
        int x=x0+8+int(h%233),y=y0+8+int((h>>10)%233);
        int kind=(int(wollay::landAt(w.m_generationSeed,x,y,w.m_compactSettlements,w.m_livingGeography).biome)+int((h>>24)%3))%6;
        const int floor=wildFloor(w,z,x,y);
        if(!supportsHerb(w,z,x,y,floor,kind))continue;
        sprig(z,x,y,floor+1,FirstGather+kind);
        const int px=x+1+int((h>>26)&1),py=y+int((h>>27)&1);
        const int next=wildFloor(w,z,px,py);
        if(std::abs(next-floor)<=1 && supportsHerb(w,z,px,py,next,kind))
            sprig(z,px,py,next+1,FirstGather+kind);
        return;
    }
}
} }
#include "LootLedger.inl"
