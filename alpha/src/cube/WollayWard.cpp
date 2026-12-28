#include "cube/WindowRuns.h"
#include "cube/WollayWard.h"
#include "cube/TownFrontage.h"
#include "cube/TradeFronts.h"
#include "cube/TradeShells.h"
#include "cube/HomeInteriors.h"
#include "cube/InnRooms.h"
#include "cube/StreetParcels.h"
#include "cube/ShopWares.h"
#include "cube/HouseDoors.h"
#include "cube/FurnitureModels.h"
#include "cube/TravelCamp.h"
#include "cube/HamletGateYards.h"
#include "cube/WollayResidents.h"
#include "cube/TradingCargo.h"
#include "cube/WardFamilies.h"
#include "cube/WollayHome.h"
#include "cube/WollayLandGeneration.h"
#include "cube/AshCountry.h"
#include "cube/RegionalIdentity.h"
#include "cube/WorldBlocks.h"
#include "cube/CustomizationBench.h"
#include "cube/FarmPlots.h"
#include "cube/RoadSurface.h"
#include "cube/WardFreight.h"
#include "cube/LanternHanger.h"
#include "cube/MerchantBrowse.h" // patch 736: what a counter retails (OrganicFrontage.inl keeperStock)
#include "cube/HouseholdOrders.h"
#include "cube/Spawn.h"
#include <algorithm>
#include <array>
#include <initializer_list>
#include <vector>

namespace cube {
namespace wollay {

namespace {
using Color = plasma::Vector<3,unsigned char>;
using Material = WardMaterial;

// Patch 711: the ward (organic::Ward) of the house whose column is being laid, 0 off a wide capital's houses.
thread_local int t_quarter=0;
struct QuarterScope { explicit QuarterScope(int q) { t_quarter=q; } ~QuarterScope() { t_quarter=0; } };
// Patch 731: set while a wide capital's trade house is laid (shells::grandShop): its stone is the city's cream.
thread_local bool t_guildStone=false;

Color pigment(Material material,const TownPlan &town,WardPoint p,int z,unsigned lot=0)
{
    // Order matches WardMaterial. Roofs and paving pick up the regional palette.
    static const Color colors[] = {
        {0,0,0},{172,163,142},{113,139,76},{150,148,137},{142,104,66},{108,72,43},
        {72,51,40},{228,212,175},{139,137,127},{0,0,0},{0,0,0},{115,91,78},
        {244,132,51},{67,56,51},{54,112,121},{226,202,151},{148,105,53},
        {77,130,112},{200,153,62},{213,190,138},{77,104,113},{74,51,39},{175,90,47},
        {178,177,154},{112,128,110},{71,76,73},
        {190,48,58},{58,100,196},{62,168,90},{226,158,46},{212,184,94},{176,146,84},{126,102,58},
        {86,138,60},{140,136,70},{172,46,62},{50,84,158},{220,182,62},
        {118,84,50},{188,152,100},{60,56,54},{226,124,38},{160,156,140}
    };
    Color result=(material==Material::Roof || material==Material::TileEdge) ? civicRoof(town.key) : colors[int(material)];
    if(lot && (material==Material::Roof || material==Material::TileEdge)) {
        // Kiln tile, blue slate, old copper, brown shingle and weathered clay.
        // The ward keeps its regional roof; neighboring households have their own weathering.
        const Color palette[]={{151,77,58},{81,103,123},{76,115,97},{118,88,63},{165,102,71}};
        const auto &local=palette[(lot>>13)%5];
        for(int ch=0;ch<3;++ch) result[ch]=static_cast<unsigned char>((2*local[ch]+result[ch])/3);
    }
    if(lot && material==Material::Plaster && (lot&4)) result=Color(207,196,168);
    if(lot && material==Material::Plaster && settlement::tiered(town)) {
        // Tiered towns: hamlet cottages are mostly weathered board; larger places wash
        // their walls in their own colours, lot by lot.
        static const Color wash[]={{228,212,175},{214,182,124},{208,166,146},{184,196,198},{236,231,218},{189,198,158}};
        result=settlement::tierOf(town)==settlement::HamletTier && (lot>>5)%3u!=0 ? Color(150,111,74) : wash[(lot>>5)%6u];
    }
    if(town.workshopLand!=Native) {
        // Local masons share materials. Grain, eave and stone finish remain individual to the lot.
        const bool slate=town.workshopLand==DeadLands,reed=town.workshopLand==Swamp,grain=town.workshopLand==Savanna;
        if(material==Material::Roof || material==Material::TileEdge) {
            const Color top=slate?Color(74,84,93):reed?Color(116,116,78):grain?Color(167,108,70):Color(110,87,103);
            for(int k=0;k<3;++k)result[k]=static_cast<unsigned char>((result[k]+3*int(top[k]))/4);
        }else if(material==Material::Soil)result=slate?Color(117,116,103):reed?Color(104,123,86):
            grain?Color(146,141,86):Color(109,121,99);
        else if(material==Material::Plaster && slate)result=Color(181,181,168);
        else if(material==Material::Stone && slate)result=Color(112,120,125);
    }
    if(town.country) {
        // Patch 731 (the player, 2026-12-09: "create different building designs for everything depending on the
        // biome the city or grand city is in"): a town is built of what its country has. Forest towns are
        // log and dark board under moss-green shingle; snow towns painted board (barn red, ochre, slate
        // blue) under roofs that carry the snow; desert towns pale adobe with sandstone and baked tile;
        // mountain towns cut stone under blue slate; jungle towns bamboo and teak under palm thatch; marsh
        // towns weathered grey-green board under reed; savanna towns ochre mud brick under straw; spore
        // country washes its walls pale and caps its roofs in the colours of its mushrooms. Meadow towns
        // stay as they were. Lot by lot within each, as the washes were.
        const bool roof=material==Material::Roof || material==Material::TileEdge;
        const bool thatch=material==Material::Thatch || material==Material::ThatchEdge;
        const bool wall=material==Material::Plaster;
        const bool board=material==Material::Board || material==Material::Wood;
        const bool timber=material==Material::DarkWood;
        const bool stone=material==Material::Stone || material==Material::WeatheredStone || material==Material::Limestone ||
                         material==Material::Ashlar || material==Material::Flagstone;
        auto lean=[&](const Color &to,int share) {
            for(int k=0;k<3;++k) result[k]=static_cast<unsigned char>((int(result[k])*(4-share)+int(to[k])*share)/4);
        };
        const unsigned pick=(lot>>5)%4u;
        switch(town.country) {
        case 1: { // forest
            static const Color walls[4]={{146,108,70},{166,128,86},{198,182,146},{124,96,64}};
            if(wall) lean(walls[pick],3); else if(roof || thatch) lean(Color(86,108,70),2);
            else if(board) lean(Color(120,88,56),2); else if(stone) lean(Color(132,136,118),2);
            break; }
        case 2: { // snow
            static const Color walls[4]={{170,64,54},{198,162,86},{94,122,152},{216,208,192}};
            if(wall) lean(walls[pick],3);
            else if(material==Material::Roof || material==Material::Thatch) {
                // The snow lies on the roof, and the tile shows along the eaves and where it has slid.
                if(landHash(town.key^0x736e6f77u,p.u,p.v)%7u) result=Color(238,242,248); else lean(Color(86,92,108),2);
            } else if(material==Material::TileEdge || material==Material::ThatchEdge) lean(Color(86,92,108),2);
            else if(board) lean(Color(104,74,54),2); else if(timber) lean(Color(64,48,42),2);
            else if(stone) lean(Color(150,158,170),2);
            break; }
        case 3: { // desert
            static const Color walls[4]={{228,198,148},{216,178,124},{238,216,174},{206,162,114}};
            if(wall) lean(walls[pick],3); else if(roof || thatch) lean(Color(196,132,88),3);
            else if(board) lean(Color(180,144,98),3); else if(timber) lean(Color(132,96,62),2);
            else if(stone) lean(Color(212,188,144),3);
            break; }
        case 4: { // swamp
            static const Color walls[4]={{126,130,106},{144,134,102},{110,118,100},{152,144,118}};
            if(wall) lean(walls[pick],3); else if(board) lean(Color(112,112,92),2);
            break; }
        case 5: { // mountain
            static const Color walls[4]={{160,162,164},{176,174,166},{144,150,158},{188,184,174}};
            if(wall) lean(walls[pick],3); else if(roof || thatch) lean(Color(84,98,120),3);
            else if(timber) lean(Color(70,56,48),1); else if(stone) lean(Color(150,154,160),2);
            break; }
        case 7: { // savanna
            static const Color walls[4]={{208,152,94},{224,174,110},{192,134,86},{232,192,132}};
            if(wall) lean(walls[pick],3); else if(thatch) lean(Color(216,182,98),2);
            else if(stone) lean(Color(196,160,116),2);
            break; }
        case 8: { // spore
            static const Color walls[4]={{228,216,226},{210,198,222},{234,224,206},{198,208,222}};
            static const Color caps[3]={{176,72,92},{112,86,162},{72,142,152}};
            if(wall) lean(walls[pick],3);
            else if(material==Material::Roof || material==Material::Thatch) {
                if(landHash(town.key^0x73706f72u,p.u/2,p.v/2)%9u==0) result=Color(236,228,214); else lean(caps[(lot>>9)%3u],3);
            } else if(material==Material::TileEdge || material==Material::ThatchEdge) lean(Color(226,216,200),3);
            break; }
        case 9: { // jungle
            static const Color walls[4]={{178,136,80},{152,106,62},{200,172,106},{228,210,162}};
            if(wall) lean(walls[pick],3); else if(roof || thatch) lean(Color(112,126,64),3);
            else if(board) lean(Color(164,122,70),2); else if(stone) lean(Color(138,146,118),2);
            break; }
        default: break;
        }
    }
    if(town.territory) {
        // The seat's country shows in its roofs and in every awning and banner cloth.
        const auto local=identity::palette(town.territory);
        if(material==Material::Roof || material==Material::TileEdge)result=identity::blend(result,local.roof,1,3);
        else if(material==Material::Canvas)result=identity::blend(result,local.banner,3,4);
        else if(material==Material::CanvasLight)result=identity::blend(identity::blend(local.banner,Color(236,226,204),1,2),result,1,4);
    }
    if(t_quarter) {
        // Patch 711: each ward of a wide capital has its own stone and its own roofs. The fine wards cut a
        // pale stone (the Crown ward a warm sandstone, the High Ward ivory, the Spire Ward a cool blue-white)
        // and roof in slate; the Warrens are weathered board, stained wash and brown shingle. Muted, all of it.
        const bool stone=material==Material::Stone || material==Material::Limestone ||
                         material==Material::WeatheredStone || material==Material::Ashlar;
        const bool roof=material==Material::Roof || material==Material::TileEdge;
        // The dressings (quoins, sills, cornices) are a clear step lighter than the wall and the footings a
        // step darker, so a stone house reads as cut stone and not as a washed wall.
        auto cut=[&](const Color &to) {
            const int lift=material==Material::Limestone?18:material==Material::Stone?-12:material==Material::WeatheredStone?-22:0;
            for(int k=0;k<3;++k) result[k]=static_cast<unsigned char>(std::clamp(int(to[k])+lift,0,255));
        };
        auto lean=[&](const Color &to,int share) {
            for(int k=0;k<3;++k) result[k]=static_cast<unsigned char>((int(result[k])*(4-share)+int(to[k])*share)/4);
        };
        switch(t_quarter) {
        case organic::WardCrown:    if(stone) cut(Color(214,204,182)); else if(roof) lean(Color(92,96,108),2); break;
        case organic::WardNoble:    if(stone) cut(Color(222,216,200)); else if(roof) lean(Color(82,96,116),3); break;
        case organic::WardArcane:   if(stone) cut(Color(190,193,208)); else if(roof) lean(Color(88,80,110),3); break;
        case organic::WardMerchant: if(material==Material::Limestone || material==Material::Ashlar) cut(Color(198,188,162)); break;
        case organic::WardWarrens:
            if(roof) lean(Color(98,80,64),3);
            else if(material==Material::Plaster) lean(Color(158,146,122),3);
            else if(material==Material::Board) lean(Color(104,80,56),2);
            break;
        default: break;
        }
        if(t_guildStone && stone && !organic::stoneWard(t_quarter)) cut(Color(224,212,184));
        // (Patch 731: and the fine wards' stone takes a cast of the country it was quarried in.)
        if(stone && (t_guildStone || organic::stoneWard(t_quarter)) && town.country) {
            static const Color cast[10]={{0,0,0},{176,178,152},{234,238,246},{222,196,150},{160,168,146},{196,200,210},
                                         {150,146,150},{218,186,138},{214,202,220},{174,186,146}};
            lean(cast[town.country<10?town.country:0],1);
        }
    }
    unsigned grain=landHash(town.key,p.u/3,p.v/2+z*7);
    int shade=int(grain%9)-4;
    if (material==Material::TileEdge) shade-=14;
    if (material==Material::Road && ((p.u+(p.v/3%2)*3)%7==0 || p.v%3==0)) shade-=8;
    if (material==Material::Board && (p.u+(p.v/2)*3)%8==0) shade-=9;
    // Patch 711: the fine wards' walls show their courses: a bed joint every third block and a broken upright one.
    if (organic::stoneWard(t_quarter) && (material==Material::Ashlar || material==Material::Stone || material==Material::WeatheredStone)) {
        if (((z%3)+3)%3==0) shade-=11;
        else if (((p.u+p.v+(z/3)*2)%5+5)%5==0) shade-=6;
    }
    for(int k=0;k<3;++k) result[k]=static_cast<unsigned char>((std::max)(0,(std::min)(255,int(result[k])+shade)));
    return result;
}

#include "TavernHall.inl"

// Patch 737 (InnRooms.h voxel underRoof): whether the ward inn's shell builds anything over this cell. Asked only
// for the open cells above the plate on the line of an upstairs wall, which are closed up to the roof.
static bool innRoofOver(const TownPlan &town,const WardHouse &inn,shells::Family shell,WardPoint p,int dz,unsigned lot)
{
    if(dz<=inns::Upper+4 || !inns::wallLine(town,p.u-44,47-p.v)) return false;
    for(int t=dz+1;t<=inns::Upper+16;++t) if(shells::voxel(town,inn,shell,p,t,lot,true)!=Material::Air) return true;
    return false;
}

void layColumn(World &world,Zone &zone,const TownPlan &town,int base,WardPoint p,
               const WardHouse *house=nullptr,int houseGrade=0,bool path=false,bool rearDoor=false,unsigned household=0)
{
    // A house is laid in its own frame (houseSpot turns a revision-7 house that faces +-u).
    const WardPoint at=house ? houseSpot(*house,p) : p;
    const int x=wardX(town,at),y=wardY(town,at),floor=house ? houseGrade : wardFloor(town,base,p);
    const QuarterScope quarter(house && !path ? organic::wardAt(town,house->u,house->v) : 0);
    // An unrelated approach or paved yard must never shear a modeled roof or its furniture.
    if((path || (!house && wardVoxel(town,p,0)==Material::Road)) && zone.roadParcel(x,y))return;
    Field *field=world.getField(x,y,&zone);
    if(!field) return;
    int top=field->m_baseZ+field->m_size-1;
    // Revision 7 (2.2.8): the ward's open soil is the country's own cover, not green turf
    // laid over snow or sand. Read the column's natural top before it is cut.
    Block cover;bool countryCover=false;
    if(world.m_livingGeography && organic::active(town) && field->m_size>0) {
        const Block &b=world.getBlock(x,y,top,&zone);
        if(!b.isInterior() && (b.blockType()==BlockSnow || b.blockType()==BlockSand)) {cover=b;countryCover=true;}
    }
    for(int z=top;z>floor;--z) world.setBlock(x,y,z,Block(Color(0,0,0),BlockAir),&zone);
    const bool coursed=house && organic::active(town);
    for(int z=top+1;z<floor;++z) world.setBlock(x,y,z,coursed ? Block(pigment((z&1)?Material::Ashlar:Material::Stone,town,p,0),BlockRock) :
                                                      Block(Color(129,123,111),BlockRock),&zone);
    const WardHouse *dressed=world.m_livingGeography && !path ? house : nullptr;
    if(world.m_livingGeography && !house && !path) for(const auto &candidate:wardBuildings(town)) {
        if(magnitude(p.u-candidate.u)<=candidate.halfU+1 && magnitude(p.v-candidate.v)<=candidate.halfV+1) {
            if(wardStands(town,candidate))dressed=&candidate;
            break;
        }
    }
    const unsigned lot=dressed?1u|landHash(town.key,dressed->u,dressed->v):0;
    const auto biome=landAt(world.m_generationSeed,x,y,world.m_compactSettlements,world.m_livingGeography);
    // Family seats only: the fixed inn, forge, bakery and stable keep their fronts.
    const Elevation look=dressed && house && !path ?
        elevation(*house,frontage(*house,lot),lot,household,town.workshopLand) : Elevation{};
    // 2.2.8 (revision 7): each trade's own architectural family (TradeShells.h), the ward's inn,
    // forge and stable included; city and farmland homes dress their frontage.
    const shells::Family shell=house ? (path ? shells::Family::None : shells::family(town,*house)) :
        dressed ? shells::wardFamily(town,*dressed) : shells::Family::None;
    // 2.2.9: homes are whole shells too (TradeShells.h home), no longer a dressing of the old chain.
    const bool homeShell=false;
    // 2.2.9: a home's rooms inside its shell (HomeInteriors.h): partitions, stair, hearth, fittings.
    const interiors::Layout *rooms=house && !path && dressed && interiors::applies(town,*house) ?
        &interiors::layout(town,*house,lot,household) : nullptr;
    // Patch 731: a wide capital's trade house (shells::grandShop).
    const bool guildHouse=house && !path && shell!=shells::Family::None && int(shell)<int(shells::Family::Townhouse) &&
        town.size==Capital && town.extent>=GrandExtent;
    struct GuildStone { bool on; explicit GuildStone(bool b):on(b) { if(on) t_guildStone=true; } ~GuildStone() { if(on) t_guildStone=false; } } guildStone(guildHouse);
    const bool hall=!house && shell==shells::Family::Inn && tavern_hall::active(town);
    const int topCourse=hall?tavern_hall::Top:guildHouse?shells::GrandShopTop:21;
    for(int dz=0;dz<=topCourse;++dz) {
        if(hall && dz>=14) {
            const auto m=tavern_hall::voxel(town,p,dz,Material::Air);
            if(m!=Material::Air) world.setBlock(x,y,floor+dz,Block(pigment(m,town,p,dz,lot),BlockBuilding),&zone);
            continue;
        }
        if(dz>21) {
            const auto over=shells::grandShop(*house,p,dz,Material::Air);
            if(over!=Material::Air) world.setBlock(x,y,floor+dz,Block(pigment(over,town,p,dz,lot),BlockBuilding),&zone);
            continue;
        }
        auto material=house ? (path ? (dz==0 ? Material::Road : Material::Air) : wardHouseVoxel(*house,p,dz)) : wardVoxel(town,p,dz);
        // Public furniture and the hearth remain on their original floor.
        if(dressed && (house || dz>=dressed->eaves-1 ||
           (dz>=2 && (magnitude(p.u-dressed->u)==dressed->halfU || magnitude(p.v-dressed->v)==dressed->halfV))))
            material=frontageVoxel(*dressed,frontage(*dressed,lot),p,dz);
        if(town.houseLanes && house && !path) {
            if(!house->lowEaves) material=workroomVoxel(*house,p,dz,household,lot,rearDoor,material);
            else if(dz<house->lowEaves) {
                // The work bay stays one storey; the upper floor runs over it.
                WardHouse ground=*house;ground.eaves=house->lowEaves;
                material=workroomVoxel(ground,p,dz,household,lot,rearDoor,material);
            }
        }
        if(look.loft || look.windows || look.porch || look.plinth)
            material=dressFrontage(*house,frontage(*house,lot),look,p,dz,material);
        if(house && !path && (house->lowEaves || house->shop>=0)) {
            material=dressStorey(*house,frontage(*house,lot),p,dz,material);
            // City houses build their ground storey in stone under a washed upper floor.
            if(house->lowEaves && dz>=2 && dz<house->lowEaves && material==Material::Plaster && (lot>>11)&1u &&
               settlement::tierOf(town)>=settlement::CityTier)material=Material::Stone;
        }
        if(shell!=shells::Family::None) {
            if(house) material=homeShell ? shells::dressHome(town,*house,shell,p,dz,lot,material) :
                                           shells::voxel(town,*house,shell,p,dz,lot);
            else if(!shells::wardFixture(p,dz)) {
                // The ward's own ground (lane doorsteps, paving) stays where the shell leaves it open.
                const auto built=shells::voxel(town,*dressed,shell,p,dz,lot,true);
                if(dz>0 || built!=Material::Air) material=built;
                // 2.2.11 (InnRooms.h): the inn's stair, opening, rails and upstairs rooms.
                if(dressed->kind==WardBuilding::Inn && inns::applies(town))
                    material=inns::voxel(town,p.u-44,47-p.v,dz,material,
                                         material==Material::Air && innRoofOver(town,*dressed,shell,p,dz,lot));
            }
        }
        if(hall) material=tavern_hall::voxel(town,p,dz,material);
        // 2.2.17 (TownFrontage.h wardFrontJamb): a revision-7 ward cottage's and bakery's door is
        // framed apart from the windows beside it.
        if(!house && dressed && shell==shells::Family::None && organic::active(town))
            material=wardFrontJamb(*dressed,p,dz,material);
        if(rooms) material=rooms->at(p.u-house->u,(p.v-house->v)*house->front,dz,material);
        // Revision 7: the counter's emblem board and its interior dressing.
        if(house && !path && (house->shop>=0 || house->board>=0) && organic::active(town)) material=trade::voxel(*house,p,dz,material);
        if(guildHouse) material=shells::grandShop(*house,p,dz,material);
        if (material==Material::Air) {
            if(dz>0) continue;
            material=Material::Soil; // grass under the eaves
        }
        unsigned char type=BlockBuilding;
        if(shell==shells::Family::Smithy && material==Material::DarkWood && dressed &&
           shells::smithRail(magnitude(p.u-dressed->u),(p.v-dressed->v)*dressed->front,dz,
                             dressed->halfU,dressed->halfV))type=BlockSolid;
        if(dz==0 && material==Material::Soil) type=BlockGrass;
        if(dz==0 && (material==Material::Flagstone || material==Material::Road)) type=BlockRoad;
        Color color=pigment(material,town,p,dz,lot);
        if(dz==0 && material==Material::Soil && countryCover) {color=cover.color;type=static_cast<unsigned char>(cover.blockType());}
        if(world.m_livingGeography && dz==0 && biome.biome==DeadLands) {
            const auto shale=ashStratum(biome.key,x,y,floor);
            if(material==Material::Soil) {color=shale;type=BlockRock;}
            else if(material==Material::Flagstone || material==Material::Road)
                for(int k=0;k<3;++k)color[k]=static_cast<unsigned char>((3*int(color[k])+2*int(shale[k]))/5);
        }
        if(coursed && !path && !dz && material==Material::Soil && house->kind==WardBuilding::Cottage &&
           house->shop<0 && house->board<0) {
            const int dx=magnitude(p.u-house->u),dy=(p.v-house->v)*house->front;
            const bool outside=dx>house->halfU || magnitude(dy)>house->halfV;
            const bool step=dy==house->halfV+1 && dx<=2;
            if(outside && !step && shells::voxel(town,*house,shell,p,1,lot)==Material::Air) {
                // Grass under an overhang used to be raised to the finished indoor floor.
                // Expose the stone sill while leaving the chimney and doorstep supported.
                world.setBlock(x,y,floor,Block(Color(0,0,0),BlockAir),&zone);
                world.setBlock(x,y,floor-1,Block(color,type),&zone);
                continue;
            }
        }
        world.setBlock(x,y,floor+dz,Block(color,type),&zone);
    }
}

struct Furnishing { int kind; WardPoint at; float width,depth,height; int rotation; };
constexpr Furnishing furnishings[] = {
    // Tables and seating use the same interactive objects as the Alpha inns.
    {StaticObjectTable,{50,47},3.0f,2.0f,1.2f,0},
    {StaticObjectStool,{48,48},1.0f,1.0f,0.8f,1},
    {StaticObjectStool,{52,48},1.0f,1.0f,0.8f,3},
    {StaticObjectCounter,{37,52},4.0f,1.0f,1.0f,0},
    {StaticObjectBarrel,{34,54},1.4f,1.4f,1.7f,0},
    {StaticObjectShelf1,{43,54},3.2f,0.8f,2.2f,0},
    {StaticObjectBed,{51,53},2.0f,3.0f,1.0f,3},
    // The player, 2026-12-06: "The anvil is huge, the furnace/smelter isn't up against the wall properly."
    // Both take Alpha's own smithy sizes (anvil 1, furnace 3). At 3 wide the furnace fills u78..80,
    // v54..56: its stack against the back wall (v57) and its side against the hearth (u81..83).
    {StaticObjectAnvil,{79,45},1.0f,1.0f,1.0f,0},
    {StaticObjectFurnace,{79,55},3.0f,3.0f,3.0f,0},
    {StaticObjectWorkbench,{70,53},2.5f,1.4f,1.0f,0},
    {StaticObjectSack,{41,10},1.4f,1.2f,1.2f,0},
    {StaticObjectDesktop,{41,15},2.0f,1.3f,1.0f,1},
    {StaticObjectCounter,{80,18},4.0f,1.0f,1.0f,0},
    {StaticObjectOpenCrate,{83,12},1.6f,1.6f,1.3f,2},
    {StaticObjectBed,{15,50},2.0f,3.0f,1.0f,0},
    {StaticObjectCupboard,{23,52},1.8f,1.0f,2.0f,0},
    {StaticObjectSack,{94,51},1.5f,1.2f,1.3f,2},
    {StaticObjectBarrel,{99,52},1.4f,1.4f,1.7f,0},
    {StaticObjectBench,{26,32},3.0f,1.0f,0.8f,0}
};

struct WardSign { int kind; WardPoint at; float elevation; int rotation; };
constexpr WardSign signs[] = {
    {PlantInnSign,{49,36},4.5f,2}, {PlantSmithySign,{81,36},4.5f,2},
    {PlantShopSign,{85,20},4.0f,0}, {PlantLantern02,{39,46},7.8f,0},
    {PlantLantern02,{51,48},7.5f,0}, {PlantLantern02,{45,15},6.2f,0}
};

#include "TradingYard.inl"
#include "WardRefit.inl"

void furnish(Zone &zone,const TownPlan &town,int base)
{
    auto belongs=[&](WardPoint p) {
        return wardX(town,p)/256==zone.m_position[0] && wardY(town,p)/256==zone.m_position[1];
    };
    auto position=[&](WardPoint p,float dz) {
        return plasma::Vector<3,Fixed>(Fixed(wardX(town,p))+0.5f,Fixed(wardY(town,p))+0.5f,
            Fixed(wardFloor(town,base,p))+dz);
    };
    auto rotate=[&](int rotation) { return town.turn ? (3-rotation)&3 : rotation; };
    // Patch 725 (the player, with a picture of the hauler's empty handcart standing by the dungeon stair hall: "There's
    // still this thing outside the dungeon that I've told you to remove like 5 times"): no handcart is parked
    // at the freight berth any more. The hauler's own cart shows only while it carries a load (GameControllerRender).
    // Plot coordinates include wardPlan's seeded rearrangement. A carpenter
    // fixing a fence and a smith visiting the inn are not shop locations.
    if(town.revision>=7) {
        for(const auto &house:wardBuildings(town)) {
            const WardPoint p{house.u,house.v};
            if(!wardStands(town,house) || !belongs(p))continue;
            const int trade=house.kind==WardBuilding::Inn?int(settlement::Innhouse):
                house.kind==WardBuilding::Bakery?int(orders::OvenTrade):
                house.kind==WardBuilding::Forge?-1:-2;
            if(trade!=-2)zone.m_shopRoofs.push_back({wardX(town,p),wardY(town,p),
                wardFloor(town,base,p)+(house.kind==WardBuilding::Inn && tavern_hall::active(town)?
                    tavern_hall::Top+1:house.eaves+3),trade});
        }
    }
    if(organic::active(town)) {
        // Revision 7: the ward's trades show at their doors: the forge's quench tub and
        // stock crate, the inn's table and bench out front, feed sacks at the stable.
        constexpr Furnishing outside[]={
            {StaticObjectBarrel,{70,35},1.4f,1.4f,1.7f,0},{StaticObjectCrate,{83,35},1.3f,1.3f,1.3f,0},
            {StaticObjectTable,{38,35},2.4f,2.f,1.2f,0},{StaticObjectBench,{52,35},3.f,1.f,.8f,0},   // 2.2.16: the table stood in a porch post
            {StaticObjectSack,{93,36},1.5f,1.2f,1.3f,2},{StaticObjectSack,{103,36},1.5f,1.2f,1.3f,1}};
        for(const auto &f:outside) {
            if(!belongs(f.at)) continue;
            Zone::Object object;
            object.type=f.kind;object.size=plasma::Vector<3,float>(f.width,f.depth,f.height);
            object.position=position(f.at,1);object.rotation=rotate(f.rotation);
            zone.m_objects.push_back(object);
        }
    }
    // 2.2.11 (InnRooms.h): a revision-7 inn keeps the ward's inn furniture in its order, but the
    // counter is the front desk, the shelf stands on the left wall and the bed is room 1's upstairs.
    const bool innRooms=inns::applies(town);
    for(const auto &f:furnishings) {
        inns::Refit moved{f.at,1,f.rotation,0,{0.f,0.f,0.f}};
        const bool refitted=innRooms && inns::refit(town,f.at,moved);
        if(!belongs(moved.at)) continue;
        Zone::Object object;
        object.type=f.kind;
        object.size=plasma::Vector<3,float>(f.width,f.depth,f.height);
        object.position=position(moved.at,float(moved.lift));
        object.rotation=rotate(moved.rotation);
        if(refitted) object.unused38=moved.tag;
        // 2.2.222: the front desk and the key cabinet take their own models' size (InnRooms.h).
        if(refitted && moved.size[0]>0.f) object.size=plasma::Vector<3,float>(moved.size[0],moved.size[1],moved.size[2]);
        zone.m_objects.push_back(object);
    }
    // Floor fittings share the generator and baked indoor light of the shop signs.
    // Neither an old object's network index nor a saved seat changes here.
    struct InnPiece { int type; WardPoint at; float scale; int straightAngle,turnedAngle; };
    constexpr InnPiece inn[]={
        // 2.2.222 (the player: "how big these boots are at the entrance"): .083 drew each boot over a block
        // tall, half a traveler. At .036 a boot is about half a block long, a traveler's foot.
        {PlantInnRoadBoots,{40,40},.036f,180,90},
        {PlantInnRoadMap,{35,44},.102f,90,180},
        {PlantInnStewPot,{35,49},.096f,0,90}
    };
    for(const auto &piece:inn) {
        // 2.2.11: the boots move to the right of the door, out of the front desk's way. 2.2.222: on the
        // boot mats along the front wall right of the door (inns::BootRow; the client lays one pair for
        // each person inside, GameControllerRender).
        const WardPoint spot=innRooms && piece.type==PlantInnRoadBoots ? inns::at(inns::BootRowX,inns::BootRowY) : piece.at;
        if(!belongs(spot))continue;
        Zone::Plant furnishing;
        furnishing.type=piece.type;
        furnishing.position=position(spot,1);
        furnishing.scale=piece.scale;
        furnishing.rotation=float(town.turn?piece.turnedAngle:piece.straightAngle);
        furnishing.flags=0;
        furnishing.daylight=255.f;
        zone.m_plants.push_back(furnishing);
    }
    if(organic::active(town)) {
        // 2.2.6 (WardStations.h): the road map and the stew pot work through the interact key.
        // Revision 7 only, so no older zone's object list changes.
        struct InnStation { int type,tag; WardPoint at; float width,height; };
        constexpr InnStation stations[]={
            {StaticObjectDesktop,InnRoadMapDesk,{35,44},2.6f,1.6f},
            {StaticObjectCampfire,InnStewPot,{35,49},1.6f,1.4f}};
        for(const auto &st:stations) {
            if(!belongs(st.at)) continue;
            Zone::Object object;
            object.type=st.type;object.unused38=st.tag;
            object.size=plasma::Vector<3,float>(st.width,st.width,st.height);
            object.position=position(st.at,1);object.rotation=0;
            zone.m_objects.push_back(object);
        }
        // 2.2.9 (the player: "I have no idea what this is supposed to be"): the market stall under the
        // canvas is Mara's skewer stall, so it gets the grill she roasts on, a fire under the
        // canopy beside her counter. It is an ordinary campfire: R opens the Cooking tab, as at
        // any camp. Appended after the inn stations, revision 7 only; no rand() draw.
        constexpr WardPoint grill{75,17};
        if(belongs(grill)) {
            Zone::Object fire;
            fire.type=StaticObjectCampfire;fire.size={2.4f,2.4f,.5f};   // the travel camp's fire
            fire.position=position(grill,1);fire.rotation=0;
            zone.m_objects.push_back(fire);
        }
        // 2.2.11 (WardRefit.inl): the inn's rooms, the bakery's kitchen, the hamlet's garden.
        furnishWardRefit(zone,town,base);
    }
    for(const auto &s:signs) {
        if(!belongs(s.at)) continue;
        // 2.2.11 (WardSigns.inl): a revision-7 ward hangs lettered boards on projecting brackets.
        if(innRooms && (s.kind==PlantInnSign || s.kind==PlantSmithySign)) continue;
        // Patch 725: nor Alpha's shop sign, which stood inside the market canopy's corner post (WardSigns.inl).
        if(s.kind==PlantShopSign && organic::active(town)) continue;
        const bool lamp=s.kind==PlantLantern02;
        Zone::Plant plant;
        plant.type=s.kind;
        plant.position=position(s.at,s.elevation);
        plant.rotation=float((-1-rotate(s.rotation))*90);
        plant.scale=lamp ? 0.075f : 0.1f;
        plant.daylight=255.f;
        plant.flags=lamp ? (1<<PlantFlagEmissive) : 0;
        if(lamp) plant.color=plasma::Vector<3,float>(0.68f,0.48f,0.28f);
        zone.m_plants.push_back(plant);
    }
    if(tavern_hall::active(town)) tavern_hall::dress(ward_refit::Put{zone,town,base});
}
} // namespace

static void paveSmithyPassage(World &world,Zone &zone,const TownPlan &town,int base,WardPoint low)
{
    // Existing houses and their contents keep their slots and original columns.
    // Sweep only the natural fill above the new paving. The smithy's roof and
    // neighboring household eaves can continue to overhang the walking route.
    const int east=(std::max)(78,town.spacing+2);
    for(int u=(std::max)(60,low.u);u<=(std::min)(east,low.u+255);++u) {
        for(int v=(std::max)(28,low.v);v<=(std::min)(62,low.v+255);++v) {
            const WardPoint p{u,v};
            if(!smithyPassage(town,p))continue;
            const int x=wardX(town,p),y=wardY(town,p),floor=wardFloor(town,base,p);
            Field *field=world.getField(x,y,&zone);
            if(!field)continue;
            const int top=field->m_baseZ+field->m_size-1;
            for(int z=top;z>floor;--z) {
                const auto type=world.getBlock(x,y,z,&zone).blockType();
                if(type!=BlockAir && type!=BlockBuilding && type!=BlockRoad)
                    world.setBlock(x,y,z,Block(Color(0,0,0),BlockAir),&zone);
            }
            for(int z=top+1;z<floor;++z)world.setBlock(x,y,z,Block(Color(125,119,107),BlockRock),&zone);
            const bool edge=(u==60 && v<60) || (v==62 && u<town.spacing-2);
            const auto tone=edge?Material::Flagstone:Material::Road;
            world.setBlock(x,y,floor,Block(pigment(tone,town,p,0),BlockRoad),&zone);
        }
    }
    const WardPoint bracket{70,58};
    const int x=wardX(town,bracket),y=wardY(town,bracket);
    if(x/256!=zone.m_position[0] || y/256!=zone.m_position[1])return;
    const int floor=wardFloor(town,base,bracket);
    world.setBlock(x,y,floor+7,Block(Color(91,72,51),BlockBuilding),&zone);
    Zone::Plant sign;
    sign.type=PlantSmithySign;
    sign.position={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(floor)+5.5f};
    sign.rotation=float((-1-(town.turn?3:0))*90);
    sign.scale=.10f;
    sign.daylight=255.f;
    sign.flags=0;
    zone.m_plants.push_back(sign);
}

// A tiered counter: the outer awning row, the counter behind the open front, a shelf, the
// trade's own station and the hanging Alpha trade sign under an oak bracket.
static void dressShop(World &world,Zone &zone,const TownPlan &town,const WardHouse &house,int floor,WardPoint low)
{
    const int u=house.u,v=house.v,w=house.halfU,d=house.halfV,f=house.front;
    auto belongs=[&](WardPoint pt) {
        return pt.u>=low.u && pt.u<=low.u+255 && pt.v>=low.v && pt.v<=low.v+255;
    };
    const unsigned lot=1u|landHash(town.key,u,v);
    const auto form=frontage(house,lot);
    if(form==Frontage::LowWorkshop) {
        const int z=floor+shopAwningZ(house)-1;
        for(int x=3;x<=w-1;++x) {
            const WardPoint pt{u+x,v+f*(d+2)};
            if(!belongs(pt))continue;
            const int wx=wardX(town,pt),wy=wardY(town,pt);
            if(world.getBlock(wx,wy,z,&zone).blockType()!=BlockAir)continue;
            const auto m=(x&1)?Material::Canvas:Material::CanvasLight;
            world.setBlock(wx,wy,z,Block(pigment(m,town,pt,z-floor,lot),BlockBuilding),&zone);
        }
    }
    // toward +1 faces the house front, -1 its back wall (Alpha furniture faces -y at rotation
    // 0, +x 1, +y 2, -x 3). 2.2.6: was town.turn?1:0 whichever side of the street the house stood.
    auto object=[&](int type,WardPoint pt,float width,float depth,float height,int toward=1) {
        if(!belongs(pt))return;
        Zone::Object o;
        const bool positive=f*toward>0;
        o.type=type;o.rotation=town.turn?(positive?1:3):(positive?2:0);
        o.position={Fixed(wardX(town,pt))+.5f,Fixed(wardY(town,pt))+.5f,Fixed(floor+1)};
        o.size={width,depth,height};
        zone.m_objects.push_back(o);
    };
    object(StaticObjectCounter,{u+(w+1)/2,v+f*(d-1)},3.f,1.f,1.1f,-1);
    using namespace settlement;
    if(house.shop==Innhouse) {
        // The hearth fills the back corner: a bar, a guests' table with stools and a cask.
        object(StaticObjectTable,{u-2,v},3.f,2.f,1.2f);
        object(StaticObjectStool,{u-2,v+2},1.f,1.f,.8f,-f);  // both stools face the table
        object(StaticObjectStool,{u-2,v-2},1.f,1.f,.8f,f);
        object(StaticObjectBarrel,{u-w+2,v+f*(d-2)},1.4f,1.4f,1.7f,-1);
    } else object(StaticObjectShelf1,{u+(w+1)/2,v-f*(d-1)},3.2f,.8f,2.2f);
    switch(house.shop) {
    case Innhouse: break;
    case Tailor: object(StaticObjectSpinningWheel,{u-w+2,v+f*(d-2)},1.5f,1.5f,1.f,-1); break;
    case Weaponsmith: case Armourer: object(StaticObjectAnvil,{u-w+2,v+f*(d-2)},1.f,1.f,1.f,-1); break;
    case Materials: object(StaticObjectSaw,{u-w+2,v+f*(d-2)},1.5f,1.5f,1.f,-1); break;
    case Herbalist: case Apothecary: case Jeweller: object(StaticObjectDesktop,{u-w+2,v+f*(d-2)},2.f,1.3f,1.f,-1); break;
    case FarmStall: object(StaticObjectOpenCrate,{u-w+2,v+f*(d-2)},1.6f,1.6f,1.3f,-1); break;
    default: object(StaticObjectSack,{u-w+2,v+f*(d-2)},1.4f,1.2f,1.2f,-1); break;
    }
    const WardPoint hook{u-3,v+f*(d+1)};
    if(!belongs(hook))return;
    const int hx=wardX(town,hook),hy=wardY(town,hook);
    world.setBlock(hx,hy,floor+6,Block(pigment(Material::DarkWood,town,hook,6,lot),BlockBuilding),&zone);
    Zone::Plant sign;
    sign.type=house.shop==Innhouse?PlantInnSign:house.shop==Weaponsmith?PlantWeaponShopSign:house.shop==Armourer?PlantArmorShopSign:
              house.shop==Tailor?PlantWeavingmillSign:house.shop==Materials?PlantCarpentersshopSign:
              house.shop==Jeweller?PlantIdentifierSign:PlantShopSign;
    const int facing=f<0?2:0, turned=town.turn?(3-facing)&3:facing;
    sign.position={Fixed(hx)+.5f,Fixed(hy)+.5f,Fixed(floor)+4.5f};
    sign.rotation=float((-1-turned)*90);
    sign.scale=.1f;
    sign.daylight=255.f;
    sign.flags=0;
    zone.m_plants.push_back(sign);
}

// Tiered towns: a lamp hangs in three houses of four (every shop), in the upper room of a
// two-storey house, so the windows show warm light after dark. The ward lamp colour makes
// burningPlantLamp put it out between 07:00 and 18:00 unless it rains, as the street lamps.
static void lightWindows(Zone &zone,const TownPlan &town,const WardHouse &house,int floor,WardPoint low,unsigned seed)
{
    if(house.shop<0 && ((seed>>13)&3u)==0)return;
    const WardPoint at{house.u+((seed>>3)&1u?1:-1),house.v};
    if(at.u<low.u || at.u>low.u+255 || at.v<low.v || at.v>low.v+255)return;
    Zone::Plant lamp;
    lamp.type=PlantLantern02;
    lamp.position={Fixed(wardX(town,at))+.5f,Fixed(wardY(town,at))+.5f,Fixed(floor)+float(house.eaves)-1.4f};
    lamp.rotation=0.f;lamp.scale=.06f;lamp.daylight=255.f;
    lamp.flags=1<<PlantFlagEmissive;
    lamp.color=plasma::Vector<3,float>(0.68f,0.48f,0.28f);
    zone.m_plants.push_back(lamp);
}

#include "OrganicFrontage.inl"
#include "WardSigns.inl"

// 2.2.16 (the player: "Houses need doors"): the ward's inn (its front door, the four guest rooms and the
// keeper's room upstairs), forge, bakery, cottage and stable get Alpha's doors (HouseDoors.h). The
// doorways are measured in the ward's own voxels: the material layColumn lays for a ward column,
// as a pure function (the same chain: wardVoxel, the frontage dressing, the trade family's shell
// and the inn's rooms), so every zone finds the same opening.
static Material wardMaterialAt(const TownPlan &town,WardPoint p,int dz)
{
    const WardHouse *dressed=nullptr;
    for(const auto &candidate:wardBuildings(town)) {
        if(magnitude(p.u-candidate.u)<=candidate.halfU+1 && magnitude(p.v-candidate.v)<=candidate.halfV+1) {
            if(wardStands(town,candidate)) dressed=&candidate;
            break;
        }
    }
    const unsigned lot=dressed?1u|landHash(town.key,dressed->u,dressed->v):0;
    auto material=wardVoxel(town,p,dz);
    if(dressed && (dz>=dressed->eaves-1 ||
       (dz>=2 && (magnitude(p.u-dressed->u)==dressed->halfU || magnitude(p.v-dressed->v)==dressed->halfV))))
        material=frontageVoxel(*dressed,frontage(*dressed,lot),p,dz);
    const shells::Family shell=dressed ? shells::wardFamily(town,*dressed) : shells::Family::None;
    if(shell!=shells::Family::None && !shells::wardFixture(p,dz)) {
        const auto built=shells::voxel(town,*dressed,shell,p,dz,lot,true);
        if(dz>0 || built!=Material::Air) material=built;
        if(dressed->kind==WardBuilding::Inn && inns::applies(town))
            material=inns::voxel(town,p.u-44,47-p.v,dz,material,
                                 material==Material::Air && innRoofOver(town,*dressed,shell,p,dz,lot));
    }
    if(shell==shells::Family::Inn && tavern_hall::active(town)) return tavern_hall::voxel(town,p,dz,material);
    // 2.2.17: the cottage's and bakery's door framed apart from their windows (as layColumn).
    if(dressed && shell==shells::Family::None && organic::active(town)) material=wardFrontJamb(*dressed,p,dz,material);
    return material;
}
static void hangWardDoors(Zone &zone,const TownPlan &town,int base)
{
    if(!organic::active(town)) return;
    auto solid=[&](int u,int v,int z){ return wardMaterialAt(town,{u,v},z)!=Material::Air; };
    auto hang=[&](const house_doors::Doorway &f) {
        const WardPoint p{f.x,f.y};
        house_doors::Doorway w=f;
        w.x=wardX(town,p);w.y=wardY(town,p);
        w.stepX=wardX(town,{f.x+f.stepX,f.y+f.stepY})-w.x;w.stepY=wardY(town,{f.x+f.stepX,f.y+f.stepY})-w.y;
        w.inX=wardX(town,{f.x+f.inX,f.y+f.inY})-w.x;w.inY=wardY(town,{f.x+f.inX,f.y+f.inY})-w.y;
        // A slab moved whole: one step in the plan is one block in the world.
        if(magnitude(w.stepX)+magnitude(w.stepY)!=1 || magnitude(w.inX)+magnitude(w.inY)!=1) return;
        w.floor=wardFloor(town,base,p)+f.floor;
        std::vector<Zone::Object> made;
        house_doors::leaves(w,made);
        house_doors::add(zone,made);
    };
    for(const auto &h:wardBuildings(town)) {
        if(!wardStands(town,h)) continue;
        house_doors::Doorway d;
        if(house_doors::measure(solid,h.u,h.v+h.front*h.halfV,1,1,0,0,-h.front,6,false,d)) hang(d);
        if(h.kind!=WardBuilding::Inn || !inns::applies(town)) continue;
        // Upstairs: the guest rooms off the hall (frame y 0, the rooms toward the front, -v) and the
        // keeper's room at the back (frame y -3, its room behind, +v).
        for(const auto &r:inns::rooms) {
            const WardPoint at=inns::at(r.door,inns::guestWall(town));
            // Patch 737: a guest room's door is locked to all but its guest (HouseDoors.h GuestRoom).
            if(house_doors::measure(solid,at.u,at.v,inns::Upper+1,1,0,0,-1,3,true,d)) { d.guestRoom=true;hang(d); }
        }
        const WardPoint keeper=inns::at(3,inns::keeperWall(town));
        if(house_doors::measure(solid,keeper.u,keeper.v,inns::Upper+1,1,0,0,1,3,true,d)) {
            // A zone boundary sometimes keeps the bed close to this wall. Open its
            // single leaf into the wide, unfurnished hall, retaining its anchor and saved slot.
            if(inns::keeperWall(town)==-6 && inns::hallWall(town,-8,-11)==-8)d.inY=-1;
            d.guestRoom=false;hang(d);
        }
    }
}

// Each frontage faces a real street. Vary width, roof pitch, use and furnishings
// per lot while keeping the door and its approach on a single traversable grade.
static void buildFrontages(World &world,Zone &zone,const TownPlan &town,int base,WardPoint low)
{
    if(organic::active(town)) { organic_build::build(world,zone,town,base,low); return; }
    const int commonFloor=townPublicFloor(town,base);
    const bool tiered=settlement::tiered(town);
    const auto fronts=shopFronts(town,town.workshopLand);
    frontageSeats(town,low,0,[&](const FrontageSeat &seat) {
                WardHouse house=seat.house;
                const int u=house.u,v=house.v,hw=house.halfU,hd=house.halfV;
                const auto kind=house.kind;const unsigned h=seat.seed;
                const int street=seat.street,row=seat.row,side=seat.side,lot=seat.lot;
                const auto back=backOfHouse(town,house);
                // Tiered towns: the lot's counter, storeys and terrace lift. The lift never
                // exceeds the steps the door path (and an open rear lane) has room for.
                int lift=0;
                if(tiered) {
                    if(kind==WardBuilding::Cottage)house.shop=shopAt(fronts,u,v);
                    // A city's further inn: the inn's hearth stack, dormer roof and ridge.
                    if(house.shop==settlement::Innhouse)house.kind=WardBuilding::Inn;
                    if(kind==WardBuilding::Cottage && settlement::storeys(town,h,house.shop>=0)>1) {
                        house.lowEaves=house.eaves;house.eaves+=4;
                    }
                    if(town.houseLanes) {
                        // The house stands on its own lot's terrace (which may sit above or below
                        // its street on the valley side) plus a seeded plinth. Both door paths
                        // change one block per column, so the lift stays within their room.
                        lift=terrace(town,v)-terrace(town,street)+settlement::plinth(town,u,v);
                        const int frontRoom=stepRoom(town,house,house.front,houseRowCenter(town,u,street))-1;
                        if(back.open) {
                            const int rearRoom=stepRoom(town,house,-house.front,back.center(u));
                            const int lane=terrace(town,back.center(u))-terrace(town,street);
                            lift=std::clamp(lift,lane-rearRoom,lane+rearRoom);
                        }
                        lift=frontRoom>0?std::clamp(lift,-frontRoom,frontRoom):0;
                    }
                }
                const int streetFloor=commonFloor+terrace(town,street),floor=streetFloor+lift;
                auto belongs=[&](WardPoint pt) {
                    return pt.u>=low.u && pt.u<=low.u+255 && pt.v>=low.v && pt.v<=low.v+255;
                };
                for (int a=-hw-1;a<=hw+1;++a) for (int b=-hd-1;b<=hd+1;++b) {
                    WardPoint pt{u+a,v+b};
                    if (belongs(pt)) layColumn(world,zone,town,base,pt,&house,floor,false,back.open,h);
                }
                // Take the doorstep all the way to the street at the door's
                // own longitude. Rear thresholds open into the yard network.
                auto pathTo=[&](int frontage,int target) {
                    const int doorV=v+frontage*(hd+1),step=target>=doorV?1:-1;
                    for(int dv=0;dv<=magnitude(target-doorV);++dv) for(int a=-2;a<=2;++a) {
                        WardPoint pt{u+a,doorV+step*dv};
                        if(!belongs(pt))continue;
                        const int wx=wardX(town,pt),wy=wardY(town,pt);
                        const auto road=streetAt(town,wx,wy);
                        if(road.road || road.plaza || road.crossing || road.channel || wardReserved(town,pt) ||
                           civicHallPlot(town,pt.u,pt.v) || townPublicPlot(pt.u,pt.v))continue;
                        int grade=commonFloor+terrace(town,pt.v);
                        // A terraced house walks one block per column to its street or lane.
                        if(tiered)grade=std::clamp(grade,floor-dv,floor+dv);
                        else if(dv<=2)grade=floor;
                        const int ax=magnitude(a);
                        const auto material=ax<2?Material::Flagstone:Material::Road;
                        auto *f=world.getField(wx,wy,&zone);
                        if(!f || f->m_size<=0)continue;
                        int existing=f->m_baseZ+f->m_size-1;
                        // The generated terrain is bare here. Leave any solid
                        // belonging to a different building or fixture intact.
                        // A tiered valley path may cut or fill its own slope by a few blocks.
                        if(existing>grade+(tiered?8:2) || existing<grade-(tiered?8:3))continue;
                        const int type=world.getBlock(wx,wy,existing,&zone).blockType();
                        if(type==BlockBuilding || type==BlockWater || type==BlockTree)continue;
                        for(int z=existing+1;z<grade;++z)
                            world.setBlock(wx,wy,z,Block(Color(128,122,116),BlockRock),&zone);
                        for(int z=existing;z>grade;--z)
                            world.setBlock(wx,wy,z,Block(Color(0,0,0),BlockAir),&zone);
                        world.setBlock(wx,wy,grade,Block(pigment(material,town,pt,0,h),BlockRoad),&zone);
                    }
                };
                if(town.houseLanes) {
                    pathTo(house.front,houseRowCenter(town,u,street));
                    if(back.open)pathTo(-house.front,back.center(u));
                } else for(int b=3;b<19-hd;++b)for(int a=-2;a<=2;++a) {
                    WardPoint pt{u+a,street+b*side};
                    if(belongs(pt))layColumn(world,zone,town,base,pt,&house,floor,true);
                }
                if(world.m_livingGeography && house.shop<0) {
                    // The working yard shares the occupied house's public street, beside its door.
                    // Check every column against the actual city plan, including water and guild lots.
                    const unsigned lotKey=1u|landHash(town.key,u,v);
                    const auto form=frontage(house,lotKey);
                    const int hand=(h&2)?1:-1;
                    for(int a=-2;a<=2;++a) for(int b=0;b<=3;++b) {
                        WardPoint at{u+hand*(hw-1)+a,v+house.front*(hd+1+b)};
                        if(!belongs(at) || magnitude(at.u-u)<3) continue;
                        auto country=streetAt(town,wardX(town,at),wardY(town,at));
                        if(country.road || country.plaza || country.channel || country.garden || country.wall ||
                           townPublicPlot(at.u,at.v) || wardReserved(town,at)) continue;
                        int wx=wardX(town,at),wy=wardY(town,at);
                        int footing=streetFloor;
                        if(world.getBlock(wx,wy,footing+1,&zone).isSolid()) ++footing;
                        const auto &soil=world.getBlock(wx,wy,footing,&zone);
                        const int norm=soil.blockType();
                        if(!soil.isSolid() || norm==BlockBuilding || norm==BlockRoad || norm==BlockTree) continue;
                        bool vacant=true;
                        for(int z=1;z<=4 && vacant;++z) vacant=world.getBlock(wx,wy,footing+z,&zone).blockType()==BlockAir;
                        if(!vacant) continue;
                        for(int z=0;z<=4;++z) {
                            Material m=yardVoxel(form,a,b,z,lotKey);
                            if(m!=Material::Air) world.setBlock(wx,wy,footing+z,Block(pigment(m,town,at,z,lotKey),m==Material::Soil?BlockGround:BlockBuilding),&zone);
                        }
                    }
                }
                auto furnish=[&](int type,WardPoint pt,float width,float depth,float height) {
                    if (!belongs(pt)) return;
                    Zone::Object o;
                    o.type=type; o.rotation=town.turn ? 1 : 0;
                    o.position={Fixed(wardX(town,pt))+.5f,Fixed(wardY(town,pt))+.5f,Fixed(floor+1)};
                    o.size={width,depth,height};
                    zone.m_objects.push_back(o);
                };
                furnish(kind==WardBuilding::Cottage ? StaticObjectBed : StaticObjectBarrel,
                        {u-hw+3,v+side*(hd-2)},2.f,3.f,1.1f);
                if(house.shop<0)
                    furnish(kind==WardBuilding::Bakery ? StaticObjectCounter : StaticObjectTable,
                            {u+hw-3,v-side},2.f,1.5f,1.1f);
                else dressShop(world,zone,town,house,floor,low);
                if(tiered)lightWindows(zone,town,house,floor,low,h);
                if (world.m_livingGeography && belongs({u,v}))
                    placeHousehold(world,zone,town,house,street,floor,h,familySeat(row,side,lot),lift);
    });
}

// Small fruit trees on the common make the gate approach read as a working
// village. The whole planting must own a level, vacant parcel in one zone.
static void plantGateCommons(World &world,Zone &zone,const TownPlan &town) {
    constexpr int radius=4;
    // Revision 7 gates face the town's roads (organic::Gate); a common stands inside each.
    const bool organicGates=organic::active(town);
    const int gates=organicGates?int(organic::net(town).gates.size()):4;
    for(int side=0;side<gates;++side) {
        const unsigned tree=landHash(town.key,side,337);
        const int lateral=(tree&1?18:-18), along=town.extent-18-int((tree>>5)%9);
        WardPoint c=side==0?WardPoint{-along,lateral}:side==1?WardPoint{along,lateral}:
                    side==2?WardPoint{lateral,-along}:WardPoint{lateral,along};
        if(organicGates) {
            const auto q=organic::gateFrame(town,organic::net(town).gates[size_t(side)],along-town.extent,lateral);
            c={q.u,q.v};
        }
        const int wx=wardX(town,c),wy=wardY(town,c);
        if((wx-radius)/256!=zone.m_position[0] || (wx+radius)/256!=zone.m_position[0] ||
           (wy-radius)/256!=zone.m_position[1] || (wy+radius)/256!=zone.m_position[1]) continue;
        int floors[9][9];int low=1000000,high=-1000000;bool free=true;
        for(int y=-radius;y<=radius && free;++y) for(int x=-radius;x<=radius && free;++x) {
            auto p=wardLocal(town,wx+x,wy+y);
            auto road=streetAt(town,wx+x,wy+y);
            if(road.road || road.crossing || road.channel || road.wall || road.garden || road.plaza || wardReserved(town,p)) {free=false;break;}
            const auto *field=world.getField(wx+x,wy+y,&zone);
            int z=field->m_baseZ+field->m_size-1;
            while(z>=field->m_baseZ && world.getBlock(wx+x,wy+y,z,&zone).blockType()==BlockAir) --z;
            int type=world.getBlock(wx+x,wy+y,z,&zone).blockType();
            free=type==BlockGrass || type==BlockGround || type==BlockSnow;
            floors[x+radius][y+radius]=z;
            low=(std::min)(low,z);high=(std::max)(high,z);
        }
        if(!free || high-low>1) continue;
        const int base=floors[radius][radius];
        // Knotted trunk, two climbing limbs, layered crowns and a handful of
        // fruit on their outer twigs. Keep clear space beneath the branches.
        for(int y=-radius;y<=radius;++y) for(int x=-radius;x<=radius;++x) {
            const int ax=magnitude(x),ay=magnitude(y),ground=floors[x+radius][y+radius];
            if(ax+ay<=2) world.setBlock(wx+x,wy+y,ground,Block(Color(119+ax*4,110+ay*5,69),BlockGround),&zone);
            for(int h=1;h<=9;++h) {
                const bool trunk=(!x && !y && h<=5) || (!y && ((x==-1 && (h==4 || h==5)) ||
                    (x==-2 && (h==5 || h==6)) || (x==1 && (h==5 || h==6)) || (x==2 && h==6)));
                bool left=(x+2)*(x+2)+y*y<=((h==6 || h==7)?6:h==8?2:-1);
                bool right=(x-1)*(x-1)+(y+1)*(y+1)<=((h==7 || h==8)?7:h==9?2:-1);
                if(!trunk && !left && !right) continue;
                const unsigned fleck=landHash(tree,x+7*h,y);
                bool fruit=!trunk && h<=8 && fleck%19==0;
                const int tint=int(fleck%11)-5;
                Color color=trunk?Color(104,76,44):fruit?((tree&4)?Color(181,87,64):Color(201,151,74)):
                    left?Color(85+tint,133+tint,61+tint):Color(101+tint,147+tint,64+tint);
                world.setBlock(wx+x,wy+y,base+h,Block(color,trunk?BlockTree:BlockLeaves),&zone);
            }
        }
    }
}

// 2.2.39 (the player: town approaches "weren't reworked"): outside each revision-7 gate, a few blocks
// past the foot of the street, the approach is dressed for arrivals: a hitching rail on one side of
// the cart apron and, in a village or larger, a stone water trough on the other. Each piece stands
// whole in one zone on level, open, unpaved ground clear of the apron, or is left out.
static void dressGateApproaches(World &world,Zone &zone,const TownPlan &town) {
    const auto &gates=organic::net(town).gates;
    const auto &edge=organic::outline(town);
    const Color oak(104,76,48),bark(82,62,44),stone(141,136,124),rim(158,152,139),water(58,108,128);
    for(size_t gi=0;gi<gates.size();++gi) {
        const unsigned h=landHash(town.key,int(gi),0x41505052);
        const float street=gi<edge.gates.size() && edge.gates[gi].valid?float(edge.gates[gi].half):4.f;
        const int lateral=int(std::ceil(street))+3;
        const int side=(h&1u)?1:-1;
        for(int piece=0;piece<2;++piece) {
            const bool trough=piece==1;
            const int across=(trough?-side:side)*lateral,out=6+int((h>>3)%5u);
            auto cell=[&](int a,int b){ return organic::gateFrame(town,gates[gi],out+a,across+(across>0?b:-b)); };
            // Measure: every column in this zone, open ground, within one block of level.
            int low=1000000,high=-1000000;bool free=true;
            struct Col { int x,y,a,b; };
            std::vector<Col> cols;
            for(int a=-2;a<=2 && free;++a) for(int b=0;b<=(trough?3:0) && free;++b) {
                const auto q=cell(a,b);
                const int x=wardX(town,{q.u,q.v}),y=wardY(town,{q.u,q.v});
                if(x/256!=zone.m_position[0] || y/256!=zone.m_position[1]) {free=false;break;}
                const auto road=streetAt(town,x,y);
                if(road.road || road.crossing || road.channel || road.wall || road.plaza || road.garden) {free=false;break;}
                const Field *field=world.getField(x,y,&zone);
                if(!field || !field->m_size) {free=false;break;}
                int z=field->m_baseZ+field->m_size-1;
                while(z>=field->m_baseZ && world.getBlock(x,y,z,&zone).blockType()==BlockAir) --z;
                const int type=world.getBlock(x,y,z,&zone).blockType();
                if(type!=BlockGrass && type!=BlockGround && type!=BlockSnow && type!=BlockSand) {free=false;break;}
                for(int k=1;k<=4;++k) if(world.getBlock(x,y,z+k,&zone).blockType()!=BlockAir) {free=false;break;}
                low=(std::min)(low,z);high=(std::max)(high,z);
                cols.push_back({x,y,a,b});
            }
            if(!free || high-low>1) continue;
            const int floor=high;
            for(const auto &c:cols) {
                const int x=c.x,y=c.y,a=c.a,b=c.b;
                // Level the footing up to the higher ground.
                const Field *field=world.getField(x,y,&zone);
                int z=field->m_baseZ+field->m_size-1;
                while(z>=field->m_baseZ && world.getBlock(x,y,z,&zone).blockType()==BlockAir) --z;
                for(++z;z<=floor;++z) world.setBlock(x,y,z,Block(stone,BlockRock),&zone);
                if(!trough) {
                    // Two posts and the rail between them.
                    if(a==-2 || a==2) for(int z=1;z<=3;++z) world.setBlock(x,y,floor+z,Block(z==3?oak:bark,BlockBuilding),&zone);
                    else world.setBlock(x,y,floor+3,Block(oak,BlockBuilding),&zone);
                } else {
                    const bool wall=a==-2 || a==2 || b==0 || b==3;
                    world.setBlock(x,y,floor+1,wall?Block(rim,BlockBuilding):Block(water,BlockWater),&zone);
                    if(!wall) world.setBlock(x,y,floor,Block(stone,BlockRock),&zone);
                }
            }
        }
    }
}

// 2.2.17: the grand cities' back alleys (OrganicTown.h fillAlleys), for streetAt.
bool organic::alleyAt(const TownPlan &p,int u,int v) { return organic::alleyNear(p,u,v); }

bool lampFitted(World &w,Zone &zone,int x,int y,int lampZ)
{
    // Both the authority and its guests use the repaired housing in the replicated terrain.
    const Block &socket=w.getBlock(x,y,lampZ+2,&zone);
    return socket.blockType()==BlockBuilding && socket.color==Color(79,73,67);
}

void restoreLampGlass(World &w,Zone &zone) {
    for(const auto &plant:zone.m_plants) {
        if(!(plant.flags&(1<<PlantFlagNeedsLitBracket)))continue;
        const int x=int(plant.position[0]),y=int(plant.position[1]),z=int(plant.position[2]);
        if(!lampFitted(w,zone,x,y,z))continue;
        const Block &old=w.getBlock(x,y,z+1,&zone);
        if(old.blockType()!=BlockBuilding || old.color!=Color(252,195,92))continue;
        // Previous saves have an opaque amber block exactly here. Their iron
        // socket remains the gameplay record; the new glass hangs from it.
        const Block air(Color(0,0,0),BlockAir);
        for(auto &change:zone.m_blockChanges) {
            if(change.position[0]==x && change.position[1]==y && change.position[2]==z+1 &&
               change.block.blockType()==BlockBuilding && change.block.color==Color(252,195,92)) {
                change.block=air;
                w.setBlock(x,y,z+1,air,&zone);
                zone.m_modified=true;
                break;
            }
        }
    }
}

void furnishInnHearth(Zone &zone,const Region::Record &record)
{
    const TownPlan town=townPlan(record.seed,int(record.center[0]),int(record.center[1]),record.radius);
    if (town.size==Village && !town.compact) return;
    const WardPoint hearth{54,52}, bracket{43,41};
    auto belongs=[&](WardPoint p) {
        return wardX(town,p)/256==zone.m_position[0] && wardY(town,p)/256==zone.m_position[1];
    };
    const int base=int(record.height);
    if (belongs(hearth)) {
        // On the stone hearthstone, in front of the chimney and clear of the bench and bed.
        Zone::Object fire;
        fire.type=StaticObjectCampfire;
        fire.rotation=town.turn?1:0;
        fire.size={1.65f,1.65f,.70f};
        fire.position={Fixed(wardX(town,hearth))+.5f,Fixed(wardY(town,hearth))+.5f,Fixed(wardFloor(town,base,hearth)+1)};
        zone.m_innHearthSlot=int(zone.m_objects.size());
        zone.m_objects.push_back(fire);
    }
    if (belongs(bracket)) {
        addTownLantern(zone,wardX(town,bracket),wardY(town,bracket),wardFloor(town,base,bracket)+6,.085f,true);
        zone.m_plants.back().flags|=1<<PlantFlagNeedsLitBracket;
    }
}

// 2.2.15 (CustomizationBench.h): the ward forge's customization bench in a revision-7 town that has
// a forge (not a hamlet). Appended as the zone's last fixed object, just before its saved changes
// load (Serializer recognises a save made before it by m_benchSlot). No rand() draw.
void furnishCustomizationBench(World &world,Zone &zone,const Region::Record &record)
{
    if(!world.m_livingGeography || record.kind!=Region::Record::SceneryCity) return;
    TownPlan town=townPlan(record.seed,int(record.center[0]),int(record.center[1]),record.radius,true);
    town.revision=world.m_marketTerritories;
    if(!organic::active(town)) return;
    const WardPoint at{::cube::bench::WardU,::cube::bench::WardV};
    const int x=wardX(town,at),y=wardY(town,at);
    if(x/256!=zone.m_position[0] || y/256!=zone.m_position[1]) return;
    Zone::Object object;
    object.type=StaticObjectCustomizationBench;
    // Alpha's smithy bench size (WorldGeneration PlacementSmithy).
    object.size=plasma::Vector<3,float>(1.8f,1.8f,1.2f);
    object.position=plasma::Vector<3,Fixed>(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(wardFloor(town,int(record.height),at)+1));
    object.rotation=town.turn ? (3-::cube::bench::WardRotation)&3 : ::cube::bench::WardRotation;
    object.unused38=::cube::bench::Tag|(settlement::tierOf(town)>=settlement::TownTier ? ::cube::bench::AdaptFlag : 0);
    zone.m_benchSlot=int(zone.m_objects.size());
    zone.m_objects.push_back(object);
}

void buildMarketWard(World &world,Zone &zone,const Region::Record &record)
{
    TownPlan town=townPlan(record.seed,int(record.center[0]),int(record.center[1]),record.radius,world.m_livingGeography);
    if(world.m_livingGeography)town.workshopLand=landAt(world.m_generationSeed,town.cx,town.cy,world.m_compactSettlements,true).biome;
    if(world.m_livingGeography && world.m_marketTerritories)town.territory=identity::territory(world.m_generationSeed,town.cx,town.cy);
    if(world.m_livingGeography)town.revision=world.m_marketTerritories;
    if(town.size==Village && !town.compact) return;
    if(world.m_livingGeography && organic::active(town)) {
        // (Patch 731: the country, read once at the town's centre as its streets read it.)
        const int cx=town.cx,cy=town.cy;
        const float hum=world.terrainHumidity(cx,cy,nullptr),temp=world.terrainTemperature(cx,cy,nullptr);
        const Block native=world.terrainBlock(cx,cy,(std::max)(10,int(record.height)),hum,temp,nullptr);
        town.country=static_cast<unsigned char>(roadsurf::classify(native.blockType(),temp,hum,world.blendedFirelands(cx,cy),town.workshopLand));
    }
    WardPoint low=wardLocal(town,zone.m_position[0]*256,zone.m_position[1]*256);
    if(town.compact && low.u<=town.extent && low.u+255>=-town.extent &&
       low.v<=town.extent && low.v+255>=-town.extent) buildFrontages(world,zone,town,int(record.height),low);
    if(world.m_livingGeography && town.compact) plantGateCommons(world,zone,town);
    if(world.m_livingGeography && town.compact && organic::active(town)) dressGateApproaches(world,zone,town);
    auto bell=wardBell(town);
    bool quarter=low.u<=111 && low.u+255>=0 && low.v<=(organic::active(town)?62:58) && low.v+255>=0;
    // Revision 7: the bell hangs in the ward's belfry (wardBelfry), so there is no trail.
    bool trail=!wardBelfry(town) && low.u<=bell.u+8 && low.u+255>=town.extent+4 && low.v<=bell.v+7 && low.v+255>=-2;
    const bool wholesale=town.size==TradingVillage && low.u<=-43 && low.u+255>=-71 && low.v<=-7 && low.v+255>=-29;
    const bool passage=world.m_livingGeography && hasSmithyPassage(town) && low.u<=88 && low.u+255>=60 && low.v<=62 && low.v+255>=28;
    if(!quarter && !trail && !wholesale && !passage) return;
    zone.m_plants.remove_if([&](const Zone::Plant &plant) {
        const auto p=wardLocal(town,int(plant.position[0]),int(plant.position[1]));
        return plant.type<PlantInnSign && (wardReserved(town,p) || (passage && smithyPassage(town,p)));
    });
    const int base=int(record.height);
    auto rectangle=[&](int u0,int v0,int u1,int v1) {
        if(wardShuffled(town)) {
            // Revision 7: the north row's slabs are laid in this town's order; take every ward
            // column whose place on the plan falls in this zone.
            for(int u=u0;u<=u1;++u) for(int v=v0;v<=v1;++v) {
                const WardPoint p{u,v},at=wardPlan(town,p);
                if(at.u<low.u || at.u>low.u+255 || at.v<low.v || at.v>low.v+255) continue;
                if(wardReserved(town,p)) layColumn(world,zone,town,base,p);
            }
            return;
        }
        for(int u=(std::max)(u0,low.u);u<=(std::min)(u1,low.u+255);++u)
            for(int v=(std::max)(v0,low.v);v<=(std::min)(v1,low.v+255);++v) {
                WardPoint p{u,v};
                if(wardReserved(town,p)) layColumn(world,zone,town,base,p);
            }
    };
    if(quarter) {
        rectangle(0,0,111,organic::active(town)?62:58);
        furnish(zone,town,base);
        ward_signs::hangAll(world,zone,town,base);
        hangWardDoors(zone,town,base);
        if(organic::active(town)) for(const auto &h:wardBuildings(town)) {
            // The ward's own buildings are authoritative too (reassertTownBuildings).
            if(!wardStands(town,h)) continue;
            for(int u=h.u-h.halfU-1;u<=h.u+h.halfU+1;++u) for(int v=h.v-h.halfV-1;v<=h.v+h.halfV+1;++v) {
                const WardPoint p{u,v};
                const int x=wardX(town,p),y=wardY(town,p),floor=wardFloor(town,base,p);
                organic_build::keep(world,zone,x,y,floor);
                // Keep records are in groups of 22. Cover the taller roof
                // without changing the stride or clearing above its ridge.
                if(h.kind==WardBuilding::Inn && tavern_hall::active(town))
                    organic_build::keep(world,zone,x,y,floor+tavern_hall::Top-21);
            }
        }
        if(wardBelfry(town)) for(int du=-5;du<=5;++du) for(int dv=-5;dv<=5;++dv) {
            // The belfry rises past layColumn's 22 levels (a tower's pyramid, a campanile's
            // spire); its upper courses are laid here, and the whole belfry is kept.
            const WardPoint p{wardBelfryAt.u+du,wardBelfryAt.v+dv};
            const int x=wardX(town,p),y=wardY(town,p);
            if(x/256!=zone.m_position[0] || y/256!=zone.m_position[1]) continue;
            const int floor=wardFloor(town,base,p);
            for(int dz=22;dz<=36;++dz) {
                const Material m=wardBelfryVoxel(town,du,dv,dz);
                if(m!=Material::Air) world.setBlock(x,y,floor+dz,Block(pigment(m,town,p,dz),BlockBuilding),&zone);
            }
            organic_build::keep(world,zone,x,y,floor);
        }
    }
    if(passage)paveSmithyPassage(world,zone,town,base,low);
    if(trail) rectangle(town.extent+4,-2,bell.u+8,bell.v+7);
    if(wholesale)buildTradingYard(world,zone,town,base);
}

void reassertTownBuildings(World &world,Zone &zone,bool last)
{
    if(last && world.m_livingGeography && world.m_marketTerritories>=7) {
        for(auto &lamp:zone.m_plants) {
            if(lamp.type!=PlantLantern02 || !(lamp.flags&(1u<<PlantFlagEmissive)) ||
               (lamp.flags&((1u<<PlantFlagNeedsLitBracket)|(1u<<PlantFlagUndergroundLamp))) || lamp.scale<.045f)continue;
            const int x=int(lamp.position[0]),y=int(lamp.position[1]),z=int(lamp.position[2]);
            for(int h=1;h<=18;++h) {
                const auto block=world.getBlock(x,y,z+h,&zone).blockType();
                if(block==BlockAir)continue;
                if(block==BlockBuilding)lantern_hanger::set(lamp.flags,h);
                break;
            }
        }
    }
    auto &store=organic_build::kept();
    if(store.zone!=&zone) return;
    // Saved edits (a player's or a raid's) win over the generated building.
    std::vector<long long> edited;
    edited.reserve(zone.m_blockChanges.size());
    auto pack=[](int x,int y,int z){ return (static_cast<long long>(x&0xffffff)<<36)|(static_cast<long long>(y&0xffffff)<<12)|static_cast<long long>(z&0xfff); };
    for(const auto &c:zone.m_blockChanges) edited.push_back(pack(c.position[0],c.position[1],c.position[2]));
    std::sort(edited.begin(),edited.end());
    if(!last) {
        // No tree grows through a house: any trunk or canopy within two columns of a recorded
        // house is taken out whole (every connected trunk and leaf block in this zone), so
        // neither a half-cut crown nor a trunk through a wall is left behind.
        std::vector<std::array<int,3>> open;
        auto woody=[&](int x,int y,int z) {
            if(x/256!=zone.m_position[0] || y/256!=zone.m_position[1] || z<1) return false;
            const int t=world.getBlock(x,y,z,&zone).blockType();
            return t==BlockTree || t==BlockLeaves;
        };
        for(size_t i=0;i<store.cells.size();i+=22) {
            const auto &k=store.cells[i];
            for(int dx=-2;dx<=2;++dx) for(int dy=-2;dy<=2;++dy) for(int z=k.z-2;z<=k.z+30;++z)
                if(woody(k.x+dx,k.y+dy,z)) open.push_back({k.x+dx,k.y+dy,z});
        }
        // Wild ground plants left on a house's pad (inside its walls) are cleared too.
        std::vector<long long> columns;
        for(size_t i=0;i<store.cells.size();i+=22) columns.push_back(pack(store.cells[i].x,store.cells[i].y,0));
        std::sort(columns.begin(),columns.end());
        zone.m_plants.remove_if([&](const Zone::Plant &plant) {
            if(!(plant.flags&(1u<<PlantFlagNeedsSupport)) || (plant.flags&(1u<<PlantFlagEmissive)) || plant.type>=PlantInnSign) return false;
            return std::binary_search(columns.begin(),columns.end(),pack(int(plant.position[0]),int(plant.position[1]),0));
        });
        size_t budget=60000;
        while(!open.empty() && budget) {
            const auto c=open.back();open.pop_back();
            if(!woody(c[0],c[1],c[2])) continue;
            world.setBlock(c[0],c[1],c[2],Block(Color(0,0,0),BlockAir),&zone);--budget;
            for(int d=0;d<6;++d) {
                const int x=c[0]+(d==0)-(d==1),y=c[1]+(d==2)-(d==3),z=c[2]+(d==4)-(d==5);
                if(woody(x,y,z)) open.push_back({x,y,z});
            }
        }
    }
    for(const auto &k:store.cells) {
        const Block &now=world.getBlock(k.x,k.y,k.z,&zone);
        if(now.type==k.block.type && now.color==k.block.color) continue;
        if(std::binary_search(edited.begin(),edited.end(),pack(k.x,k.y,k.z))) continue;
        world.setBlock(k.x,k.y,k.z,k.block,&zone);
    }
    if(last){store.zone=nullptr;store.cells.clear();}
}

void furnishTradeProcessing(World &world,Zone &zone,const Region::Record &record) {
    if(world.m_marketTerritories<3 || record.kind!=Region::Record::SceneryCity || record.radius!=300.f)return;
    const auto town=townPlan(record.seed,int(record.center[0]),int(record.center[1]),record.radius);
    const int grade=townPublicFloor(town,int(record.height));
    // The mill and saw have the same physical size as the native carpenter's and weaver's tools.
    // Both face the open shop approach. Leave the central bay clear for two travelers.
    tradingFixture(zone,town,grade,StaticObjectSpinningWheel,{-52,-19},1.5f,1.5f,1.f,0);
    tradingFixture(zone,town,grade,StaticObjectSaw,{-46,-14},1.5f,1.5f,1.f,1);
    const auto land=landAt(world.m_generationSeed,town.cx,town.cy,true,true);
    tradingFixture(zone,town,grade,StaticObjectCounter,{-67,-12},3.2f,1.2f,1.25f,0,CargoSampleTag|int(land.biome));
}

#include "HamletGateYards.inl"

} }

#include "RegionalFreight.inl"
#include "HarborCrew.inl"

#include "CrossingWork.inl"
