#include "cube/TownGuild.h"
#include "cube/WollayLandGeneration.h"
#include "cube/AshCountry.h"
#include "cube/Waterfalls.h"
#include "cube/WollayPond.h"
#include "cube/WollayHome.h"
#include "cube/WollayWard.h"
#include "cube/TownApproach.h"
#include "cube/OrganicTown.h"
#include "cube/WorldBlocks.h"
#include "cube/RaceIds.h"
#include "cube/CreatureRarity.h"
#include "cube/Spawn.h"
#include "cube/WalkPathBehavior.h"
#include "cube/ItemIds.h"
#include "cube/RoadSurface.h"
#include "cube/SettlementTier.h"
#include <algorithm>
#include <cmath>

namespace cube {
namespace wollay {

typedef plasma::Vector<3, unsigned char> Color;

// The square-land tint of older worlds (revisions 1-6), unchanged.
static void tintSquare(Block &block, const Land &land, int x, int y, int z)
{
    if(land.biome==DeadLands) {
        const Color rock=ashStratum(land.key,x,y,z);
        const int share=(std::min)(9,2*(z-3));
        for(int ch=0;ch<3;++ch)block.color[ch]=static_cast<unsigned char>(
            (int(block.color[ch])*(10-share)+int(rock[ch])*share)/10);
        if(share>=6)block.type=BlockRock;
        return;
    }
    const Color palette[] = {Color(0,0,0), Color(207,172,55), Color(88,73,103), Color(66,103,58), Color(134,161,89)};
    const Color &base = palette[land.biome];
    // Large coherent patches and a finer mottling still allow Alpha's ground shading through.
    int shade = wave(unsigned(x / 2 + y / 4) + land.key) / 45 +
                int(landHash(land.key, x / 5, y / 5) % 9) - 4;
    int weight = (std::min)(4, z - 3);
    for (int i = 0; i < 3; ++i)
        block.color[i] = (unsigned char)((block.color[i] * (6 - weight) + (int(base[i]) + shade) * weight) / 6);
    if (weight == 4) block.type = land.biome == DeadLands ? BlockRock : BlockGrass;
}

// Revision 7 ground of one biome kind at a column: two or three related shades drawn through
// slow noise (about 100 and 30 blocks), a patch layer (about 40 blocks) and a light grain,
// paler with height. `scheme` (the country's key) turns the mixture and shifts the hues a
// little, so two countries of one kind do not look alike. Ordinary country keeps Alpha's own
// grass and adds only gentle drifts to its snow, sand and bare rock.
struct Ground { float c[3]; int type; };
static Ground groundOf(Biome biome, WildForm habitat, unsigned scheme, int x, int y, int z, const Block &alpha)
{
    using biome_country::valueNoise;
    auto clamp01=[](float v){return v<0.f?0.f:v>1.f?1.f:v;};
    const float slow=.5f+.5f*(.65f*valueNoise(scheme^0x51u,x,y,104)+.35f*valueNoise(scheme^0x52u,x,y,30));
    const float patch=clamp01((valueNoise(scheme^0x53u,x,y,40)-.28f)*3.f);
    const float grain=float(int(landHash(scheme,x/2,y/2)%11)-5);
    const float lift=clamp01(float(z-10)/90.f);
    Ground g{{float(alpha.color[0]),float(alpha.color[1]),float(alpha.color[2])},int(alpha.type&BlockTypeMask)};
    auto mix3=[&](const float a[3],const float b[3],const float c[3],float t,float p,float into[3]) {
        for(int k=0;k<3;++k){const float ab=a[k]+(b[k]-a[k])*t;into[k]=ab+(c[k]-ab)*p;}
    };
    const int turn=int(scheme%3u);
    const float hue[3]={float(int((scheme>>3)%13)-6),float(int((scheme>>7)%13)-6),float(int((scheme>>11)%13)-6)};
    float t[3]={0,0,0};
    // Leave the original material intact for footsteps, ground plants and
    // gathering. Large fields of snow-veiled heather or rust-coloured needles
    // are broken up by patches of exposed stone and fine grain.
    if(habitat!=WildForm::None) {
        const auto &look=wildLook(habitat);
        if(look.kind==Frostbloom) {
            const float violet[3]={143,136,180},drift[3]={208,231,240},moss[3]={96,166,166};
            const float ice=clamp01(slow*.86f+lift*.62f+(g.type==BlockSnow?.16f:0.f));
            mix3(violet,drift,moss,ice,patch*(1.f-lift)*.76f,t);
        } else {
            const float heath[3]={164,97,52},fern[3]={99,112,64},rock[3]={74,67,77};
            mix3(heath,fern,rock,slow,clamp01(.28f*lift+patch*.68f+(g.type==BlockRock?.36f:0.f)),t);
        }
        const float cover=clamp01(float(z-3)*.16f)*(g.type==BlockSand?.32f:.72f);
        for(int k=0;k<3;++k) {
            const float mixed=.63f*t[k]+.37f*wildChannel(look.turf,k);
            g.c[k]+=(mixed+hue[k]+grain-g.c[k])*cover;
        }
        return g;
    }
    switch(biome) {
    case Savanna: {
        const float straw[3]={207,172,55},olive[3]={150,148,62},pale[3]={226,204,124},dust[3]={172,128,70};
        mix3(turn==1?olive:straw,turn==1?straw:olive,turn==2?dust:pale,slow,patch*.7f,t);
        break; }
    case Swamp: {
        const float olive[3]={86,102,50},teal[3]={50,96,84},peat[3]={84,70,46},moss[3]={64,110,56};
        mix3(turn==2?moss:olive,teal,peat,slow,patch*.6f,t);
        break; }
    case Mushroom: {
        const float violet[3]={118,86,140},magenta[3]={152,78,128},orange[3]={198,128,70},pale[3]={170,150,172};
        const float teal[3]={70,120,130};
        mix3(turn==1?magenta:violet,turn==2?teal:(turn==1?violet:magenta),orange,slow,patch*.75f,t);
        for(int k=0;k<3;++k) t[k]+=(pale[k]-t[k])*lift*.4f;
        break; }
    case DeadLands: {
        const Color rock=ashStratum(scheme,x,y,z);
        const float charcoal[3]={62,58,66},rust[3]={130,84,62};
        const float ash[3]={float(rock[0]),float(rock[1]),float(rock[2])};
        mix3(ash,charcoal,rust,clamp01((slow-.55f)*2.2f)*.6f,patch*.35f,t);
        const int share=(std::min)(9,2*(z-3));
        for(int k=0;k<3;++k) g.c[k]=(g.c[k]*(10-share)+t[k]*share)/10.f;
        if(share>=6) g.type=BlockRock;
        return g; }
    default: {
        // Ordinary country: Alpha's surface, with drifts in snow, sand and bare rock.
        if(g.type==BlockSnow) {
            const float white[3]={238,244,252},blue[3]={176,204,236},grey[3]={168,176,186};
            mix3(white,blue,grey,slow,patch*.35f,t);
            for(int k=0;k<3;++k) g.c[k]=g.c[k]*.55f+t[k]*.45f;
        } else if(g.type==BlockSand) {
            const float gold[3]={226,190,104},ochre[3]={196,142,74},pale[3]={238,222,170};
            mix3(gold,ochre,pale,slow,patch*.5f,t);
            for(int k=0;k<3;++k) g.c[k]=g.c[k]*.6f+t[k]*.4f;
        } else if(g.type==BlockRock) {
            const float band=.5f+.5f*valueNoise(scheme^0x54u,x/4,z*8,6);
            for(int k=0;k<3;++k) g.c[k]*=.86f+.24f*band;
        }
        return g; }
    }
    const int weight=(std::min)(4,z-3);
    for(int k=0;k<3;++k) g.c[k]=(g.c[k]*(6-weight)+(t[k]+hue[k]+grain)*weight)/6.f;
    if(weight==4) g.type=BlockGrass;
    return g;
}

void tintSurface(Block &block, const Land &land, int x, int y, int z, float firelands)
{
    if (z < 4 || firelands > 0.4f) return;
    if (!land.organic) {
        if (land.biome != Native) tintSquare(block, land, x, y, z);
        return;
    }
    // Revision 7: the countries at this column blend across their border belt (120 blocks).
    float w[3];
    countryWeights(land, 120.f, w);
    float c[3] = {0, 0, 0};
    int type = block.type & BlockTypeMask;
    for (int i = 0; i < land.mixCount; ++i) {
        if (w[i] <= 0.f) continue;
        const Ground g = groundOf(land.mixBiome[i], land.mixWild[i], land.mixKey[i], x, y, z, block);
        for (int k = 0; k < 3; ++k) c[k] += g.c[k] * w[i];
        if (i == 0) type = g.type;
    }
    for (int k = 0; k < 3; ++k) block.color[k] = (unsigned char)std::clamp(c[k], 0.f, 255.f);
    block.type = (block.type & ~BlockTypeMask) | type;
}

float settlementBlend(const TownPlan &p,int x,int y)
{
    int u=magnitude((p.turn?y-p.cy:x-p.cx)),v=magnitude((p.turn?x-p.cx:y-p.cy));
    int edge=largest(u-(p.extent-(v>p.extent*2/3?32:0)),v-p.extent);
    if(organic::active(p)) {
        // Revision 7: the ward bell's trail and yard beyond the east gate are town ground too,
        // laid at the town grade (wardFloor), so the bell frame stands on level, flush ground
        // that feathers into the country instead of sitting in a cut or on a causeway.
        const WardPoint bell=wardBell(p);
        const int su=p.turn?y-p.cy:x-p.cx,sv=p.turn?x-p.cx:y-p.cy;
        // 2.2.8: the bell now hangs in the ward belfry (wardBelfry), inside the town: no yard.
        const int yard=wardBelfry(p) ? 1<<20 : largest(largest(p.extent+4-su,su-(bell.u+8)),largest(-2-sv,sv-(bell.v+7)));
        // The town itself ends at its own outline (organic::outline: round what is built,
        // its wall and outer lane), not at the square of its frame; each gate's main street
        // carries a level strip out from the gate to where its country road meets it.
        int reach=int(organic::outside(p,su,sv))-2;
        const auto &shape=organic::outline(p);
        const auto &n=organic::net(p);
        for(size_t gi=0;gi<shape.gates.size() && gi<n.gates.size();++gi) {
            const auto &g=shape.gates[gi];
            const int way=n.gates[gi].way;
            if(!g.valid || way<0) continue;
            const auto &end=n.ways[size_t(way)].pts.back();
            const float du=float(end.u)-g.u,dv=float(end.v)-g.v,len=du*du+dv*dv;
            float t=len>0?((su-g.u)*du+(sv-g.v)*dv)/len:0.f;
            t=t<0?0:t>1?1:t;
            const float d=std::hypot(su-(g.u+t*du),sv-(g.v+t*dv))-float(g.half+2);
            reach=(std::min)(reach,int(d));
        }
        edge=(std::min)({reach,(std::max)(yard,0)});
    }
    if(edge<=8) return 0.f;
    // (Patch 709: a wide capital's wall stands 76 blocks or more from the short sides of its square of the
    // world, where the next square's country begins: its ground is back to the country in 70.)
    const int skirt=p.extent>=GrandExtent ? 70 : 120;
    if(edge>=skirt) return 1.f;
    const float t=float(edge-8)/float(skirt-8);
    return t*t*(3.f-2.f*t);
}
float townHeight(float original, const Region::Record &record, int x, int y,bool workingLand)
{
    const TownPlan p=townPlan(record.seed,int(record.center[0]),int(record.center[1]),record.radius,workingLand);
    if(!p.compact && p.size==Village) return original;
    const float blend=settlementBlend(p,x,y);
    if(blend>=1.f) return original;
    const float grade=float((std::max)(10,int(record.height))+terraceAt(p,p.turn?y-p.cy:x-p.cx,p.turn?x-p.cx:y-p.cy));
    if(organic::active(p)) {
        // Revision 7: one ground for the whole town. Its top block lies at the street grade
        // (a column tops out one above its height), flush with streets, door paths, house
        // floors and the square, as World::generateZone commits it, and follows the town's
        // hillside (OrganicStreets.inl) with no lot-grid banks.
        const float flush=grade-1.f;
        return flush+(original-flush)*blend;
    }
    float yard=grade;
    if(workingLand && p.compact && blend==0.f) {
        const auto c=streetAt(p,x,y);
        if(c.garden && openMarketTown(p.size) && !c.road && !c.plaza && !c.crossing && !c.channel && !c.wall) {
            const WardPoint garden{-p.spacing/2,p.spacing/2};
            const float relief=angling::pond::gardenRelief(p.key,x-wardX(p,garden),y-wardY(p,garden),original-grade);
            return grade+relief;
        }
        const int clear=(std::min)(avenueDistance(c.u,p.spacing)-14,avenueDistance(c.v,p.spacing)-31);
        if(clear>0 && !c.road && !c.channel && !c.garden && !c.crossing && !c.wall && !c.plaza &&
           !wardReserved(p,{c.u,c.v}) && !civicHallPlot(p,c.u,c.v) && !tradingYard(p,c.u,c.v) &&
           !(startingCapital(p) && magnitude(x-homeX(p))<38 && magnitude(y-homeY(p))<32)) {
            // A house and its street keep their threshold. Between back gardens, preserve the
            // direction of the real hillside with a gradual apron and at most five blocks relief.
            const float rise=std::clamp((original-grade)*.38f,-5.f,5.f);
            const float bank=std::clamp(clear/13.f,0.f,1.f);
            yard+=rise*bank*bank*(3.f-2.f*bank);
        }
    }
    return yard+(original-yard)*blend;
}

bool reserveCityPlot(const TownPlan &p, int x, int y, bool hasMarketWard)
{
    if (!p.compact && p.size == Village) return false;
    if (startingCapital(p) && magnitude(x-homeX(p))<35 && magnitude(y-homeY(p))<29) return true;
    StreetColumn c = streetAt(p, x, y);
    if (p.compact && c.within && (townPublicPlot(c.u,c.v) || magnitude(c.v) < p.extent - 6)) return true;
    if (civicHallPlot(p,c.u,c.v) || (hasMarketWard && wardReserved(p,{c.u,c.v}))) return true;
    return c.within && (c.road || c.plaza || c.garden || c.wall || c.channel ||
        magnitude(c.waterOffset) <= c.waterRadius + 3);
}

// Edits belong only to the requested zone. Crossing structures are evaluated from
// absolute coordinates again by the neighbouring zone, in either visitation order.
static void solid(World &w, Zone &zone, int x, int y, int z, const Color &color, int type)
{
    if (x / 256 != zone.m_position[0] || y / 256 != zone.m_position[1]) return;
    w.setBlock(x, y, z, Block(color, (unsigned char)type), &zone);
}

Color civicRoof(unsigned townKey)
{
    const Color colors[] = {Color(58,91,178), Color(145,68,59), Color(56,132,121), Color(139,105,64)};
    return colors[(townKey >> 4) & 3];
}
// The roof colour of a grand capital's walls, towers and set pieces: the town's own. (Patch 707 gave it
// the same four at full strength, and the houses bright roofs and cream walls to match. The player, 2026-12-07:
// "I liked the old look of most of the buildings better. The bright colorful roofs look terrible." The
// houses are as they were again, and every roof is back in the town's own colour.)
Color grandRoof(unsigned townKey) { return civicRoof(townKey); }

void addTownLantern(Zone &zone,int x,int y,int z,float scale,bool sheltered)
{
    Zone::Plant lamp;
    lamp.type=PlantLantern02;
    lamp.position={Fixed(x)+0.5f,Fixed(y)+0.5f,Fixed(z)};
    lamp.rotation=0.0f;
    lamp.scale=scale;
    lamp.daylight=255.0f;
    lamp.flags=1<<PlantFlagEmissive;
    lamp.color=sheltered?plasma::Vector<3,float>(0.81f,0.59f,0.36f):plasma::Vector<3,float>(0.68f,0.48f,0.28f);
    zone.m_plants.push_back(lamp);
}

// Along the four through streets the verge changes with its working frontage.
struct StreetEdge {
    int shoulder=0, along=0, across=0, work=0;
    bool active=false, bay=false;
};
static StreetEdge approachEdge(const TownPlan &p,const StreetColumn &c)
{
    StreetEdge e;
    // Revision 7 streets curve; their verges are laid by the street builder itself.
    if(organic::active(p))return e;
    if(!p.compact || c.plaza || c.channel || c.crossing || c.basinRun>=0 || c.wall ||
       wardReserved(p,{c.u,c.v}) || civicHallPlot(p,c.u,c.v) || tradingYard(p,c.u,c.v))return e;
    const bool east=magnitude(c.u)>magnitude(c.v);
    const int axis=east?c.u:c.v, side=east?c.v:c.u;
    const int run=magnitude(axis),across=magnitude(side);
    if(run<27 || run>(east?c.extent:p.extent)+22 || across<3 || across>16)return e;
    const int face=(east?0:2)+(axis<0?1:0);
    const int step=run/9,off=run%9;
    const auto edgeAt=[&](int i){return 8+int(landHash(p.key^unsigned(face+17*(side<0)),i,4)%4);};
    e.shoulder=(edgeAt(step)*(9-off)+edgeAt(step+1)*off+4)/9;
    e.across=across;e.along=run;e.work=(face+(side<0?1:0)+int(p.key%4))%4;
    const int berth=(east?c.extent:p.extent)-(side<0?27:38);
    e.bay=run>=berth && run<=berth+6 && across>=10 && across<=14 && !c.road;
    if(e.bay)e.along=run-berth;
    e.active=across<=e.shoulder+2 || e.bay;
    return e;
}
static void dressStreetWork(World &w,Zone &z,int x,int y,int floor,const StreetEdge &e)
{
    if(!e.bay)return;
    const int a=e.along,b=e.across-10;
    auto put=[&](int h,Color color){solid(w,z,x,y,floor+h,color,BlockBuilding);};
    const Color oak(130,95,60),endgrain(163,126,80),wicker(160,128,76),stone(135,138,124);
    switch(e.work) {
    case 0: // A timber rest, with two sawn poles above the low cross-trees.
        if((a==1 || a==5) && b>=1 && b<=3)put(1,oak);
        if(a<=5 && (b==1 || b==3)){put(2,(a==0 || a==5)?endgrain:oak);}
        break;
    case 1: // Two shallow produce baskets, a handle and the open packer’s end of the bench.
        if((a==1 || a==5) && (b==1 || b==3))put(1,oak);
        if(a>=1 && a<=5 && b>=1 && b<=3)put(2,oak);
        if(a>=1 && a<=3 && (b==1 || b==3))put(3,wicker);
        if(a>=1 && a<=3 && b==2)put(3,(a&1)?Color(159,93,57):Color(149,158,77));
        break;
    case 2: // The last roadside repair leaves graded stone and a split timber measure.
        if(a>=1 && a<=4 && b>=2 && b<=3)put(1,stone);
        if(a==2 && b==3)put(2,stone);
        if(a>=4 && b==1)put(1,oak);
        break;
    default: // Resting bench beside a small herb bed, open to the side lane.
        if((a==1 || a==5) && b==3)put(1,stone);
        if(a>=1 && a<=5 && b==3)put(2,oak);
        if(a==6 && (b==1 || b==2))put(1,Color(95,124,69));
    }
}
#include "StreetGround.inl"
// Revision 7: a lamp post every few lots along each street, on its edge, alternating sides.
static void organicStreetLamps(World &w,Zone &zone,const TownPlan &p,int base)
{
    const auto &net=organic::net(p);
    const Color stone(145,151,149), iron(68,76,87);
    for(size_t wi=0;wi<net.ways.size();++wi) {
        const auto &way=net.ways[wi];
        const int every=way.kind==0?5:4;
        for(size_t i=2;i+1<way.pts.size();i+=size_t(every)) {
            const auto &a=way.pts[i-1],&b=way.pts[i+1],&c=way.pts[i];
            const double tu=b.u-a.u,tv=b.v-a.v,len=std::sqrt(tu*tu+tv*tv);
            if(len<1)continue;
            const int side=((i/size_t(every))+wi)&1?1:-1;
            const int u=c.u+int(std::lround(-tv/len*(c.half+1)*side)),v=c.v+int(std::lround(tu/len*(c.half+1)*side));
            if(townPublicPlot(u,v) || organic::civicLot(p,u,v,0))continue;
            bool clear=true;
            for(const auto &lot:organic::lots(p).lots) {
                const int du0=(std::min)(lot.door.u,lot.street.u)-3,du1=(std::max)(lot.door.u,lot.street.u)+3;
                const int dv0=(std::min)(lot.door.v,lot.street.v)-3,dv1=(std::max)(lot.door.v,lot.street.v)+3;
                if((u>=du0 && u<=du1 && v>=dv0 && v<=dv1) ||
                   (u>=lot.lo[0]-1 && u<=lot.hi[0]+1 && v>=lot.lo[1]-1 && v<=lot.hi[1]+1)){clear=false;break;}
            }
            if(!clear)continue;
            const WardPoint at{u,v};
            const int x=p.cx+(p.turn?at.v:at.u),y=p.cy+(p.turn?at.u:at.v);
            if(x/256!=zone.m_position[0] || y/256!=zone.m_position[1] || zone.roadParcel(x,y))continue;
            const auto street=streetAt(p,x,y);
            if(street.road || street.channel || street.crossing || street.wall)continue;
            const int grade=base+terraceAt(p,u,v);
            auto *f=w.getField(x,y,&zone);
            if(!f || f->m_size<=0)continue;
            int top=f->m_baseZ+f->m_size-1;
            while(top>f->m_baseZ && w.getBlock(x,y,top,&zone).blockType()==BlockAir)--top;
            if(top>grade+2 || top<grade-2 || w.getBlock(x,y,top,&zone).blockType()==BlockBuilding)continue;
            // The post stands on the finished ground of its own column, never sunk into a bank.
            const int foot=top;
            // The quarter shows on its posts: a market banner of red and gold, the crafting
            // street's sooted iron, the adventurers' quarter's guild blue.
            const int district=organic::wayDistrict(p,net,int(wi));
            const bool odd=((i/size_t(every))&1)!=0;
            const Color band=district==organic::Market?(odd?Color(178,58,52):Color(214,170,64)):
                             district==organic::Adventurers?Color(58,91,178):
                             district==organic::Crafting?Color(52,50,52):iron;
            solid(w,zone,x,y,foot+1,district==organic::Crafting?Color(98,96,92):stone,BlockBuilding);
            solid(w,zone,x,y,foot+2,district==organic::Market?Color(112,80,50):iron,BlockBuilding);
            solid(w,zone,x,y,foot+3,band,BlockBuilding);
            solid(w,zone,x,y,foot+4,Color(113,93,64),BlockBuilding);
            addTownLantern(zone,x,y,foot+5,0.13f);
        }
    }
}
// 2.2.8 (revision 7, the player: "make the fountains look more like fountains and not just squares with
// blue water blocks"): an octagonal basin on the square, by tier. A hamlet or village has a small
// well-fountain (a low rim and a spouting post); a market town a stepped basin, carved rim and
// a pedestal carrying one bowl; a city or seat a wider stepped basin with two bowls. Water sits
// one block under each rim. Per column, a pure function of the plan (du,dv from the centre).
inline int fountainRing(int du,int dv) {
    const int a=magnitude(du),b=magnitude(dv);
    return (std::max)({a,b,(3*(a+b)+2)/4});
}
inline int fountainRadius(const TownPlan &p) {
    const auto tier=settlement::tierOf(p);
    return tier<=settlement::VillageTier?3:tier==settlement::TownTier?5:6;
}
static void organicFountain(World &w,Zone &zone,const TownPlan &p,int x,int y,int floor,int du,int dv)
{
    const auto tier=settlement::tierOf(p);
    const int R=fountainRadius(p),o=fountainRing(du,dv);
    const bool small=tier<=settlement::VillageTier,grand=tier>=settlement::CityTier;
    const Color water(52,120,196),deep(40,98,168),cap(196,190,172),stone(150,147,136),carved(121,118,110),bed(104,101,94);
    // Patch 723 (the player: "Fix the fountain a bit, it doesn't look liked it's working. It's just a water
    // block on a pillar."): the water is seen moving now. A jet stands on the spout and four pale arcs
    // of it leave the top along the axes and fall into the basin; a bowl pours through a notch in its
    // lip on each axis, down to the bowl or the basin below. `ax` is the distance along an axis from
    // the centre, -1 off the axes.
    const Color foam(178,214,240);
    const int ax=du==0?magnitude(dv):dv==0?magnitude(du):-1;
    auto put=[&](int h,const Color &c,int type){solid(w,zone,x,y,floor+h,c,type);};
    if(o>R+1 || (small && o>R)) return;
    if(o==R+1) { put(1,stone,BlockBuilding); return; }                      // the low step
    if(o==R) {                                                               // the rim
        put(0,stone,BlockBuilding);
        put(1,((du+dv)&1)?carved:stone,BlockBuilding);                       // carved panels
        put(2,cap,BlockBuilding);
        if(!small && (magnitude(du)==R || magnitude(dv)==R) && (du==0 || dv==0)) put(3,cap,BlockBuilding); // corner posts on the axes
        return;
    }
    // The basin: a bed two below the square, water to one under the rim's cap.
    put(-1,bed,BlockBuilding);
    put(0,o<=1?deep:water,BlockWater);
    put(1,water,BlockWater);
    if(small) {
        // The well-fountain's post spouts into the basin.
        if(o==0){put(1,stone,BlockBuilding);put(2,stone,BlockBuilding);put(3,stone,BlockBuilding);put(4,cap,BlockBuilding);put(5,foam,BlockWater);}
        else if(ax==1) put(4,foam,BlockWater);                               // the arc leaves the spout
        else if(ax==2) {put(3,foam,BlockWater);put(2,foam,BlockWater);}      // and falls into the basin
        return;
    }
    if(o<=1) for(int h=1;h<=4;++h) put(h,h==4?cap:stone,BlockBuilding);     // the pedestal
    if(o<=3) {
        // The first bowl: a stone dish at +5, its lip at +6 round water.
        put(5,o==3?carved:stone,BlockBuilding);
        if(o==3) put(6,ax==3?foam:cap,ax==3?BlockWater:BlockBuilding);        // a notch on each axis pours
        else if(o>0 || grand) put(6,water,BlockWater);
    }
    if(ax==4) for(int h=2;h<=5;++h) put(h,foam,BlockWater);                 // from the bowl's lip to the basin
    if(!grand) {
        if(o==0){put(6,stone,BlockBuilding);put(7,cap,BlockBuilding);put(8,foam,BlockWater);}
        else if(ax==1) put(7,foam,BlockWater);                               // the spout's arcs into the bowl
        return;
    }
    // A city's column rises through the first bowl to a second, smaller one.
    if(o==0) for(int h=6;h<=9;++h) put(h,h==9?cap:stone,BlockBuilding);
    if(o<=2) {
        put(10,o==2?carved:stone,BlockBuilding);
        if(o==2) put(11,ax==2?foam:cap,ax==2?BlockWater:BlockBuilding);
        else if(o==1) put(11,water,BlockWater);
    }
    if(ax==3) for(int h=7;h<=10;++h) put(h,foam,BlockWater);                // the upper bowl pours into the lower
    if(ax==1) put(12,foam,BlockWater);
    if(o==0){put(11,stone,BlockBuilding);put(12,cap,BlockBuilding);put(13,foam,BlockWater);}
}

int organicFountainSpout(const TownPlan &p)
{
    if(!organic::active(p)) return -1;
    const auto tier=settlement::tierOf(p);
    return tier<=settlement::VillageTier?5:tier==settlement::TownTier?8:13;
}

static void buildTownStreets(World &w, Zone &zone, const Region::Record &r)
{
    TownPlan p = townPlan(r.seed, (int)r.center[0], (int)r.center[1], r.radius,w.m_livingGeography);
    if (!p.compact && p.size == Village) return;
    if(p.houseLanes)p.workshopLand=landAt(w.m_generationSeed,p.cx,p.cy,w.m_compactSettlements,true).biome;
    const int baseX = zone.m_position[0] * 256, baseY = zone.m_position[1] * 256;
    if (magnitude(baseX + 128 - p.cx) > p.extent + 145 ||
        magnitude(baseY + 128 - p.cy) > p.extent + 145) return;
    // The player, 2026-12-07, of the grand capital: "This kingdom looks too medieval as well. It's all very
    // dark colors and gray." Its walls, towers, gates, bridge and paving are cream and pale stone under
    // the city's colour at full strength, as in Wollay's own grand cities.
    const bool brightCity = grandCapital(p);
    const Color chalk = brightCity ? Color(250,236,200) : Color(223,207,170), iron(68,76,87),
              stone = brightCity ? Color(226,220,204) : Color(145,151,149), brick = brightCity ? Color(238,214,170) : Color(185,109,78),
              grass(92,155,72), timber(99,68,42), water(35,116,201), white(252,248,236);
    const Color accent = brightCity ? grandRoof(p.key) : civicRoof(p.key);
    int base = (std::max)(10, int(r.height));
    const StreetGround ground(w,baseX,baseY,base,w.m_livingGeography && p.compact);
    // Revision 7 (2.2.8): streets are paved by the settlement's rank in its own country's
    // materials (RoadSurface.h). The country is read once at the town centre, so every zone
    // of a town agrees.
    roadsurf::Ground townCountry=roadsurf::Meadow;
    int townTier=settlement::VillageTier;
    if(organic::active(p) && w.m_livingGeography) {
        const float hum=w.terrainHumidity(p.cx,p.cy,nullptr),temp=w.terrainTemperature(p.cx,p.cy,nullptr);
        const Block native=w.terrainBlock(p.cx,p.cy,base,hum,temp,nullptr);
        townCountry=roadsurf::classify(native.blockType(),temp,hum,w.blendedFirelands(p.cx,p.cy),p.workshopLand);
        townTier=settlement::tierOf(p);
    }
    for (int x = baseX; x < baseX + 256; ++x) {
        for (int y = baseY; y < baseY + 256; ++y) {
            StreetColumn c = streetAt(p, x, y);
            if(w.m_livingGeography && p.compact && !organic::active(p) && !c.road && !c.plaza && !c.garden && !c.channel &&
               !c.crossing && !c.wall && !townPublicPlot(c.u,c.v) && !zone.roadParcel(x,y)) {
                const int au=magnitude(c.u),av=magnitude(c.v),run=(std::max)(au,av),side=(std::min)(au,av);
                const int edge=(au>=av?c.extent:p.extent);
                if(side>8 && side<42 && run>20 && run<edge+26) {
                    auto *f=w.getField(x,y,&zone);
                    const int top=f->m_baseZ+f->m_size-1;
                    if(f->m_size && top>=base+terrace(p,c.v)-4 && top<=base+terrace(p,c.v)+3) {
                        auto &surface=f->getMutableBlock(f->m_size-1);
                        if(surface.blockType()==BlockGrass) {
                            const int fade=std::clamp((42-side)*3,0,100)*
                                std::clamp((edge+26-run)*5,0,100)/100;
                            const Color color=ground.spread(x,y,p.key,24+(42-side)/2);
                            for(int k=0;k<3;++k)surface.color[k]=static_cast<unsigned char>(
                                (surface.color[k]*(100-fade)+color[k]*fade)/100);
                        }
                    }
                }
            }
            if (!c.within) {
                // Beyond the gate follow the existing road grade; only tint exposed
                // ground on the narrow lip. Keep trees, banks, doors and streams intact.
                if(w.m_livingGeography && p.compact) {
                    const auto edge=approachEdge(p,c);
                    if(edge.active) {
                        Field *outside=w.getField(x,y,&zone);
                        const int top=outside->m_baseZ+outside->m_size-1;
                        const int expected=base+terraceAt(p,c.u,c.v);
                        if(top>=expected-3 && top<=expected+3 && outside->m_size>0) {
                            const auto &surface=outside->getMutableBlock(outside->m_size-1);
                            if(surface.blockType()==BlockGrass || surface.blockType()==BlockRoad) {
                                const bool green=edge.across>=edge.shoulder;
                                const Color worn=ground.spread(x,y,p.key,green?31:70,edge.across+1==edge.shoulder);
                                solid(w,zone,x,y,top,worn,green?BlockGrass:BlockRoad);
                            }
                        }
                    }
                }
                continue;
            }
            if((c.road || c.crossing) && !civicHallPlot(p,c.u,c.v) && zone.roadParcel(x,y))continue;
            int au = magnitude(c.u), av = magnitude(c.v);
            const bool organicTown=organic::active(p);
            bool tower = organicTown ? (c.wall && organic::towerDistance(p,c.u,c.v)<=4.5f) :
                         (magnitude(av - p.extent) <= 5 && (magnitude(au - 13) <= 4 ||
                         magnitude(au - (p.extent - 32)) <= 5)) ||
                         (magnitude(au - c.extent) <= 5 && magnitude(av - 13) <= 4);
            if (p.compact && (openMarketTown(p.size) || (c.road && (!c.wall || c.gate<9)))) tower=false;
            bool lamp = !organic::active(p) && avenueLamp(c,w.m_livingGeography);
            bool pennant = av == 11 && au <= 11;
            bool canalLamp=p.compact && !openMarketTown(p.size) && c.u==8 && c.v==watersideLanternV(p) && !townriver::dry(p);
            if (canalLamp) lamp=true;
            if (p.compact && townPublicPlot(c.u,c.v)) lamp=pennant=false;
            bool hall = civicHallPlot(p,c.u,c.v);
            const bool flankU = au >= av;
            int along = flankU ? au-c.extent : av-p.extent;
            int lateral = flankU ? c.v : c.u;
            int jamb = magnitude(lateral-avenueFor(p,lateral));
            if(organicTown) {
                // Revision 7: the gate stands where its arm crosses the town's outline, square to
                // that road, not on the frame's square edge.
                float a=99.f,b=99.f;int half=4;
                if(organic::nearGate(p,c.u,c.v,a,b,half)){along=int(std::lround(a));jamb=int(std::lround(b));lateral=jamb;}
                else {along=99;jamb=99;}
            }
            const bool entry = w.m_livingGeography && p.compact && magnitude(along)<=3 && jamb<=12;
            auto edge=w.m_livingGeography?approachEdge(p,c):StreetEdge{};
            if (!c.road && !c.plaza && !c.garden && !c.wall && !c.channel && !c.crossing &&
                !tower && !lamp && !pennant && !hall && !entry && !edge.active) continue;
            if(w.m_livingGeography && p.compact && openMarketTown(p.size) && c.garden &&
               !c.road && !c.crossing && !c.channel && !c.wall && !c.plaza &&
               !tower && !lamp && !pennant && !hall && !entry && !edge.active)continue;
            Field *field = w.getField(x,y,&zone);
            int floor = base + terraceAt(p, c.u, c.v);
            if(edge.active && !c.road && !entry) {
                // Existing houses, yards, water and their doors keep their threshold.
                for(int z=floor;z<=floor+8 && z<field->m_baseZ+field->m_size;++z) {
                    if(z<field->m_baseZ)continue;
                    const auto type=field->getMutableBlock(z-field->m_baseZ).blockType();
                    if(type==BlockBuilding || type==BlockWater){edge.active=edge.bay=false;break;}
                }
                if(!edge.active && !c.plaza && !c.garden && !c.wall && !c.channel && !c.crossing &&
                   !tower && !lamp && !pennant && !hall)continue;
            }
            // Truncate boulders/vegetation before placing streets. Plots occupied by these
            // works were reserved before Alpha assigns houses, beds, vendors and stations.
            int wanted = floor;
            if (c.channel) wanted = base - 6;
            // Patch 707: a grand capital's river (TownRiver.inl) is the river pass's own water. Its columns
            // keep the bed, water and banks that pass gave them; the town adds only what stands over the
            // water: a bridge deck on its piers, the wall's water gate, a tower's footing.
            const bool river = townriver::flows(p) && c.channel;
            int oldTop = field->m_baseZ + field->m_size - 1;
            // Patch 731 (the player: "the city walls near the river are broken"; a wide capital no longer keeps the
            // country's rivers out of its outer ground): where a river of the country lies under a street or
            // a wall of a revision-7 town, the river keeps its bed and its water. A street crosses on a deck
            // laid at its own grade (or fords, where the water stands as high), and the wall goes over on an
            // open arch five clear over the water, so neither dams it.
            int wildWater = -100000;
            if (!river && !c.channel && organicTown && w.m_livingGeography && field->m_size > 0) {
                int k = field->m_size - 1;
                while (k > 0 && field->m_blocks[k].blockType() == BlockAir) --k;
                if (field->m_blocks[k].blockType() == BlockWater && !field->m_blocks[k].isInterior()) wildWater = field->m_baseZ + k;
            }
            const bool overWater = wildWater > -1000;
            if (overWater) {
                if (wanted <= wildWater && !(c.wall && c.gate >= 9) && !tower) continue;   // a ford: the river as it lies
            } else
            if (!river) {
            for (int z = oldTop; z > wanted; --z)
                w.setBlock(x,y,z,Block(Color(0,0,0), BlockAir), &zone);
            for (int z = field->m_baseZ + field->m_size; z < wanted; ++z)
                solid(w,zone,x,y,z,stone,BlockRock);
            }
            Color paving=chalk;
            bool verge=false;
            if(w.m_livingGeography) {
                const int joints=(c.u+((c.v/3)&1)*3+4096)%7;
                const int tint=int(landHash(p.key,(c.u+4096)/4,(c.v+4096)/3)%11)-5;
                const bool threshold=entry && along==0;
                const int value=tint+(threshold?10:0)-(joints==0 || c.v%3==0?11:0);
                paving=Color(173+value,158+value,131+value);
                verge=entry && jamb>=5 && !c.plaza && !c.road;
            }
            if(organic::active(p) && c.road && !c.crossing && !c.plaza && w.m_livingGeography) {
                int way=-1,seg=0;const auto &net=organic::net(p);
                const float edge=net.nearest(c.u,c.v,&way,&seg);
                const int kind=way>=0?net.ways[size_t(way)].kind:0;
                const unsigned cobble=landHash(p.key,(x+(y/3&1)*2)/4,y/3);
                const int tone=int(cobble%15)-7;
                if(kind>0) {
                    // Lanes: flat flags down the middle feathering into worn earth at the edges.
                    const int wear=int(-edge);
                    const bool flags=wear>=2 || (wear==1 && (cobble&3)!=0);
                    const Color grey=p.workshopLand==DeadLands?Color(119,112,127):Color(151,146,132);
                    paving=flags?Color(grey[0]+tone,grey[1]+tone,grey[2]+tone):ground.spread(x,y,p.key,62-(2-wear)*9);
                } else if(edge>-1.5f) {
                    // A kerb of darker setts along the main street.
                    paving=Color(141+tone,133+tone,118+tone);
                }
                // Each quarter paves its streets its own way (OrganicTown.h districts): warm
                // sandstone setts on the market street, dark basalt and cinders in the crafting
                // quarter, blue-grey flags in the adventurers' quarter; homes keep chalk and flags.
                if(way>=0) {
                    const int district=organic::wayDistrict(p,net,way);
                    const bool kerb=kind==0 && edge>-1.5f;
                    Color hue(0,0,0);bool dressed=true;
                    if(district==organic::Market) hue=kind?Color(176,152,116):Color(186,160,120);
                    else if(district==organic::Crafting) hue=kind?Color(108,102,96):Color(124,119,113);
                    else if(district==organic::Adventurers) hue=kind?Color(140,146,154):Color(150,156,166);
                    else dressed=false;
                    const bool earth=kind>0 && -edge<1.f && (cobble&3)==0;
                    if(dressed && !earth) {
                        const int d=tone-(kerb?20:0);
                        paving=Color(static_cast<unsigned char>(std::clamp(hue[0]+d,0,255)),
                                     static_cast<unsigned char>(std::clamp(hue[1]+d,0,255)),
                                     static_cast<unsigned char>(std::clamp(hue[2]+d,0,255)));
                    }
                }
                // Revision 7 (2.2.8): the street's surface follows the settlement's rank. A hamlet
                // keeps dirt lanes, a village gravel and packed earth edged with stones, a town
                // cobbled main streets and gravel lanes, a city or seat dressed paving with kerbs and
                // gutters. The district stone above becomes the paver of a cobbled or dressed
                // street, so the quarters keep their own paving within the hierarchy.
                if(way>=0) {
                    static const int mainRank[]={0,1,2,3,3},laneRank[]={0,0,1,2,2};
                    const int tier=std::clamp(townTier,0,4);
                    int rank=kind==0?mainRank[tier]:laneRank[tier];
                    const auto &pts=net.ways[size_t(way)].pts;
                    const float half=float((std::max)(1,pts[size_t(seg)].half));
                    const float across=std::clamp(1.f+edge/half,0.f,1.f);
                    const int district=organic::wayDistrict(p,net,way);
                    Color hue=roadsurf::paver(townCountry);bool dressed=false;
                    if(district==organic::Market){hue=Color(186,160,120);dressed=true;}
                    else if(district==organic::Crafting){hue=Color(124,119,113);dressed=true;}
                    else if(district==organic::Adventurers){hue=Color(150,156,166);dressed=true;}
                    if(dressed) for(int k=0;k<3;++k)
                        hue[k]=static_cast<unsigned char>((2*int(hue[k])+int(roadsurf::paver(townCountry)[k]))/3);
                    // Patch 711: a wide capital paves by ward. The fine wards dress every street and lane in
                    // their own pale stone; the Commons keep gravel lanes; the Warrens have cobbled main
                    // streets and nothing but trodden earth behind them.
                    switch(organic::wardAt(p,c.u,c.v)) {
                    case organic::WardCrown: rank=3;hue=Color(198,186,158);break;
                    case organic::WardNoble: rank=3;hue=Color(208,204,192);break;
                    case organic::WardArcane: rank=3;hue=Color(176,181,198);break;
                    case organic::WardCommons: if(kind>0) rank=1;break;
                    case organic::WardWarrens: rank=kind==0?2:0;break;
                    default: break;
                    }
                    const Color local=ground.spread(x,y,p.key,31);
                    const bool footpath=rank==0 && kind==2;
                    paving=roadsurf::tread(townCountry,rank,footpath,kind==0 && rank>=1,across,half,x,y,p.key,local,-1,
                                           rank>=2?&hue:nullptr);
                }
                // A rising street shows each step as a dressed stone edge.
                const int here=terraceAt(p,c.u,c.v);
                if(terraceAt(p,c.u+1,c.v)<here || terraceAt(p,c.u-1,c.v)<here ||
                   terraceAt(p,c.u,c.v+1)<here || terraceAt(p,c.u,c.v-1)<here)
                    paving=Color(166+tone/2,160+tone/2,146+tone/2);
            }
            if(c.householdPath) {
                const auto lane=householdLane(p,c.u,streetBay(c.v,p.spacing));
                const int wear=lane.distance(c.u,c.v);
                // A walk of flat flags with dirt feathering onto the actual
                // local verge. Carts still use the wider original streets.
                const unsigned cobble=landHash(p.key,(x+(y/3&1)*2)/4,y/3);
                const int tone=int(cobble%15)-7;
                const bool flags=wear==0 || (wear==1 && (cobble&3)!=0);
                const Color grey=p.workshopLand==DeadLands?Color(119,112,127):Color(151,146,132);
                paving=flags?Color(grey[0]+tone,grey[1]+tone,grey[2]+tone):ground.spread(x,y,p.key,62-wear*9);
                // Hamlets and villages walk to their doors on trodden earth, not flags.
                if(organic::active(p) && w.m_livingGeography && townTier<=settlement::VillageTier)
                    paving=roadsurf::tread(townCountry,0,true,false,wear==0?.2f:.8f,2.f,x,y,p.key,ground.spread(x,y,p.key,31));
            }
            if(organic::active(p) && w.m_livingGeography && c.plaza && !c.road && !c.crossing && !c.channel && !c.garden) {
                // The square by rank: a hamlet's trodden green, a village's gravel, a town's cobbles,
                // a city's dressed flags inside a kerb.
                static const int squareRank[]={0,1,2,3,3};
                const int au=magnitude(c.u),av=magnitude(c.v);
                const float in=float((std::min)(27-au,25-av));
                const float across=std::clamp(1.f-in/6.f,0.f,1.f);
                paving=roadsurf::tread(townCountry,squareRank[std::clamp(townTier,0,4)],false,townTier>=settlement::CityTier,
                                       across,6.f,x,y,p.key,ground.spread(x,y,p.key,31));
            }
            if(brightCity) for(int k=0;k<3;++k)
                paving[k]=static_cast<unsigned char>(int(paving[k])+(238-int(paving[k]))*11/20);     // pale tiles, each still its quarter's hue
            Color turf=grass;
            if(w.m_livingGeography && p.compact && (c.garden || verge)) {
                const int bank=(std::max)(magnitude(c.u+p.spacing/2)-11,magnitude(c.v-p.spacing/2)-13);
                turf=ground.spread(x,y,p.key,c.garden?std::clamp(53-bank*3,20,60):42,c.garden && bank<4);
            }
            if (overWater) {
                // The deck, two courses thick, with a kerb course along a street's edge.
                if (wanted > wildWater && (c.road || c.plaza || c.crossing)) {
                    solid(w,zone,x,y,wanted,paving,BlockRoad);
                    if (wanted - 1 > wildWater) solid(w,zone,x,y,wanted-1,stone,BlockBuilding);
                }
            } else
            if (!river)
            solid(w,zone,x,y,wanted, c.garden || verge ? turf : c.channel ? stone : paving,
                  c.garden || verge ? BlockGrass : c.channel ? BlockRock : BlockRoad);
            if(edge.active && !c.channel && !c.crossing && !lamp && !tower && !hall) {
                const int noise=int(landHash(p.key,(x+1)/2,(y+1)/2)%13)-6;
                Color color=paving;int type=BlockRoad;
                if(edge.bay)color=Color(154+noise,133+noise,100+noise);
                else if(edge.across>=edge.shoulder) {
                    color=ground.spread(x,y,p.key,31,edge.across==edge.shoulder);type=BlockGrass;
                } else if(edge.across>=6)color=ground.spread(x,y,p.key,72,edge.across+1==edge.shoulder);
                else if(edge.across==4 && (edge.along+int(p.key%9))%18<14)
                    color=Color(155+noise,141+noise,115+noise);
                solid(w,zone,x,y,wanted,color,type);
                dressStreetWork(w,zone,x,y,wanted,edge);
            }
            if (c.channel && !river) {
                for (int z = wanted + 1; z <= base - 2; ++z)
                    solid(w,zone,x,y,z,water,BlockWater);
            }
            if (c.basinRun>=0) {
                const int deck=base+bridgeLift(c);
                const int side=magnitude(c.u<0?c.v:c.v+p.spacing);
                const int width=c.u<0?7:3;
                const bool rail=side==width && c.basinRun>=5;
                const int bay=(magnitude(c.u)-24)%15;
                if (!c.channel) {
                    for(int z=floor;z<deck;++z)solid(w,zone,x,y,z,stone,BlockBuilding);
                } else if(rail && bay<=1) {
                    for(int z=base-5;z<deck;++z)solid(w,zone,x,y,z,stone,BlockBuilding);
                }
                const Color plank=bay==0?Color(111,84,58):(bay%3==0?Color(156,123,83):Color(145,110,75));
                solid(w,zone,x,y,deck,side==width?stone:plank,BlockRoad);
                if(rail) {
                    if(bay%5==0)solid(w,zone,x,y,deck+1,timber,BlockBuilding);
                    solid(w,zone,x,y,deck+2,timber,BlockBuilding);
                    if(bay==0) {
                        solid(w,zone,x,y,deck+3,iron,BlockBuilding);
                        addTownLantern(zone,x,y,deck+4,.08f);
                    }
                }
            } else if (c.crossing) {
                int distance = magnitude(c.waterOffset);
                int deck = base + bridgeLift(c);
                int lateral = magnitude(c.u - (c.bridge - 1) * p.spacing);
                const Color &material = c.bridge == 1 ? brick : stone;
                bool pier = distance >= c.waterRadius - 1 || distance % 12 <= 1;
                if (pier && (lateral >= 3 || distance >= c.waterRadius - 1)) {
                    // A river's bed lies up to eight blocks under its water; the piers stand on it.
                    for (int z = river ? base - 11 : base - 5; z < deck; ++z)
                        solid(w,zone,x,y,z,material,BlockBuilding);
                }
                solid(w,zone,x,y,deck,material,BlockRoad);
                if (c.bridge == 2 && lateral == 6 && distance < c.waterRadius + 6) {
                    if (distance % 5 == 0) solid(w,zone,x,y,deck + 1,timber,BlockBuilding);
                    solid(w,zone,x,y,deck + 2,timber,BlockBuilding);
                }
            }
            if (((c.wall && c.gate >= 9 && !c.channel) || tower) && !(entry && jamb<=8)) {
                int axis = c.wall == 1 ? c.u : c.v;
                // Patch 706: a grand capital's wall stands eighteen high and its towers thirty, under a cone.
                const bool grandWall = grandCapital(p);
                int height = tower ? (grandWall ? 30 : 20) : c.oldWall ? 12 : p.size == Capital ? (grandWall ? 18 : 12) : 8;
                // Patch 709: the old city's wall inside a wide capital opens in an arch over every street through it.
                const bool arch = c.oldWall && (c.road || c.crossing);
                if (river) for (int z = base - 11; z <= floor; ++z) solid(w,zone,x,y,z,stone,BlockBuilding);
                // (Patch 731: over a river of the country the wall springs five clear of the water; a tower
                // stands in it on its own footing.)
                if (overWater && tower) for (int z = field->m_baseZ; z <= floor; ++z) solid(w,zone,x,y,z,stone,BlockBuilding);
                const int spring = overWater && !tower ? (std::max)(1, wildWater + 6 - floor) : 1;
                const int foot = arch ? (std::max)(9, spring) : spring;   // the lowest course that is built here
                for (int z = foot; z <= height; ++z)
                    solid(w,zone,x,y,floor+z,z == height && tower ? accent : grandWall && z >= height - 1 ? white : chalk,BlockBuilding);
                if ((axis & 3) < 2 || tower)
                    solid(w,zone,x,y,floor+height+1,tower ? accent : grandWall ? white : chalk,BlockBuilding);
                if (grandWall && tower) {
                    const int cap = int((5.f - organic::towerDistance(p,c.u,c.v)) * 2.2f);
                    for (int z = 2; z <= 1 + cap; ++z) solid(w,zone,x,y,floor+height+z,accent,BlockBuilding);
                    solid(w,zone,x,y,floor+height-4,white,BlockBuilding);
                } else if (grandWall && height - 6 >= foot)
                    // The city's colour in a band under the battlement. (the player, 2026-12-10: "the color stripe on the
                    // inner wall doesn't get cut out by the entrances, so there's just floating blocks going
                    // across": the band is laid only where the wall itself stands, not across an arch.)
                    solid(w,zone,x,y,floor+height-6,accent,BlockBuilding);
            } else if (organicTown && w.m_livingGeography && c.wall && c.gate >= 9 && c.channel && !tower &&
                       !(entry && jamb<=8)) {
                // 2.2.9 (the player, FEEDBACK 61: "The river cut through the wall and broke it"): the
                // wall crosses its canal on a water gate. The wall runs on unbroken above an open
                // arch three blocks over the water (which tops out at base-2), with an iron grille
                // hanging in the arch on every other column, so the river flows on through.
                const int axis = c.wall == 1 ? c.u : c.v;
                const int height = c.oldWall ? 12 : p.size == Capital ? (grandCapital(p) ? 18 : 12) : 8;
                for (int z = base + 2; z <= floor + height; ++z)
                    solid(w,zone,x,y,z,z == base + 2 ? stone : brightCity && z >= floor + height - 1 ? white : brightCity && z == floor + height - 6 ? accent : chalk,BlockBuilding);
                if ((axis & 3) < 2)
                    solid(w,zone,x,y,floor+height+1,brightCity ? white : chalk,BlockBuilding);
                if ((axis & 1) == 0)
                    for (int z = base - 1; z <= base + 1; ++z) solid(w,zone,x,y,z,iron,BlockBuilding);
            }
            // A gatehouse spans each main avenue. The stepped soffit
            // leaves room for mounted travelers even beside its pillars.
            bool gatehouse = p.size == Capital && (organicTown ? (magnitude(along)<=3 && jamb<=8) :
                                                   ((magnitude(av-p.extent)<=3 && au<=8) ||
                                                   (magnitude(au-c.extent)<=3 && av<=8)));
            if (entry) {
                const bool timberGate=openMarketTown(p.size);
                const int spring=timberGate ? 7 : (p.size==City ? 9 : grandCapital(p) ? 16 : 12);
                const int halfDepth=timberGate ? 1 : 2;
                if (magnitude(along)<=halfDepth && jamb>=6 && jamb<=7)
                    for (int h=1;h<=spring+1;++h)
                        solid(w,zone,x,y,floor+h,h<=2 ? stone : timberGate ? timber : chalk,BlockBuilding);
                if (jamb<=7 && magnitude(along)<=halfDepth) {
                    const int lintel=spring+(jamb<4 ? 1 : 0);
                    for (int h=lintel;h<=spring+2;++h)
                        solid(w,zone,x,y,floor+h,timberGate ? timber : brick,BlockBuilding);
                }
                // Stepped shingle courses and a projecting drip edge over the gateway.
                if (jamb<=8 && magnitude(along)<=halfDepth+1) {
                    const int ridge=spring+3+halfDepth+1-magnitude(along);
                    for (int h=spring+3;h<=ridge;++h)
                        solid(w,zone,x,y,floor+h,h==ridge ? accent : timber,BlockBuilding);
                }
                if (timberGate && along==0 && jamb>=8) {
                    if (jamb==9 || jamb==12)
                        for (int h=1;h<=3;++h) solid(w,zone,x,y,floor+h,timber,BlockBuilding);
                    else solid(w,zone,x,y,floor+2,timber,BlockBuilding);
                }
                if(magnitude(along)==halfDepth+1 && jamb<=7) {
                    const Color oak(142,106,67),bronze(114,95,67),slate(79,85,86);
                    if(jamb>=4 && jamb<=7)
                        solid(w,zone,x,y,floor+spring+4-(jamb-3),oak,BlockBuilding);
                    if(jamb==6) {
                        solid(w,zone,x,y,floor+spring-1,bronze,BlockBuilding);
                        solid(w,zone,x,y,floor+spring-3,slate,BlockBuilding);
                        addTownLantern(zone,x,y,floor+spring-2,0.09f);
                    }
                    if(jamb<=7 && (lateral+15)%3==0)
                        solid(w,zone,x,y,floor+spring+2,oak,BlockBuilding);
                }
            } else if (gatehouse) {
                int side = organicTown ? jamb : (av > au ? au : av);
                int clearance = side <= 4 ? 11 : 9 - (side-5);
                for (int dz=clearance+1; dz<=16; ++dz)
                    solid(w,zone,x,y,floor+dz,dz==15 ? stone : chalk,BlockBuilding);
                if (side%4<2) solid(w,zone,x,y,floor+17,chalk,BlockBuilding);
            }
            if (hall && c.v>=17 && !grandCapital(p)) {   // patch 705: a revision-7 capital's precincts take no hall shell
                int du=magnitude(c.u+48),dv=magnitude(c.v-36);
                // Public hall opens south onto Fountain Square. The windows,
                // recessed doorway and four roofed corner towers break up its facade.
                bool corner=du>=13 && dv>=14;
                bool outer=du==18 || c.v==17 || c.v==54;
                bool door=c.v==17 && du<=4;
                int roof=corner ? 25 : 15;
                for (int dz=1; dz<roof; ++dz) {
                    bool window=outer && !corner && dz>=7 && dz<=9 &&
                                ((du==18 ? dv : du)%9<=1);
                    // Taller windows between dressed uprights admit light at seated height.
                    if(w.m_livingGeography && outer && !corner && dz>=3 && dz<=10 &&
                       (du==18?dv:du)%9>=3 && (du==18?dv:du)%9<=6 && dz!=7) window=true;
                    if ((outer || corner) && !(door && dz<=9) && !window)
                        solid(w,zone,x,y,floor+dz,dz==12 ? stone : chalk,BlockBuilding);
                }
                int rise=corner ? (std::min)(18-du,18-(std::min)(18,dv)) : (18-du)/4;
                for(int dz=roof; dz<=roof+rise; ++dz) solid(w,zone,x,y,floor+dz,accent,BlockBuilding);
                if(w.m_livingGeography && du==10 && (c.v==27 || c.v==44)) {
                    for(int z=8;z<roof;++z) solid(w,zone,x,y,floor+z,timber,BlockBuilding);
                    addTownLantern(zone,x,y,floor+7,.085f,true);
                }
            }
            // Fountain stands off the main street, which continues through the plaza.
            if (organic::active(p) && w.m_livingGeography) {
                if (c.plaza) organicFountain(w,zone,p,x,y,floor,c.u-20,c.v+18);
            } else {
            int fountainRadius = largest(magnitude(c.u - (p.compact ? 20 : 15)), magnitude(c.v - (p.compact ? -18 : 13)));
            if (c.plaza && fountainRadius <= 6) {
                if(!p.compact && fountainRadius<6) {
                    solid(w,zone,x,y,floor-2,stone,BlockBuilding);
                    solid(w,zone,x,y,floor-1,water,BlockWater);
                    solid(w,zone,x,y,floor,water,BlockWater);
                }
                solid(w,zone,x,y,floor+1,fountainRadius == 6 ? stone : water,
                      fountainRadius == 6 ? BlockBuilding : BlockWater);
                if (fountainRadius <= 1) {
                    solid(w,zone,x,y,floor+2,stone,BlockBuilding);
                    solid(w,zone,x,y,floor+3,water,BlockWater);
                }
            }
            }
            if (w.m_livingGeography && (canalLamp || lamp)) {
                const int foot=canalLamp ? base : floor;
                solid(w,zone,x,y,foot+1,stone,BlockBuilding);
                solid(w,zone,x,y,foot+2,canalLamp ? timber : iron,BlockBuilding);
                solid(w,zone,x,y,foot+3,canalLamp ? timber : iron,BlockBuilding);
                solid(w,zone,x,y,foot+4,Color(113,93,64),BlockBuilding);
                addTownLantern(zone,x,y,foot+5,0.13f);
            } else if (canalLamp) {
                for(int z=1;z<5;++z) solid(w,zone,x,y,base+z,timber,BlockBuilding);
                solid(w,zone,x,y,base+5,Color(255,222,132),13);
            } else if (lamp) {
                for (int z = 1; z < 6; ++z) solid(w,zone,x,y,floor+z,iron,BlockBuilding);
                solid(w,zone,x,y,floor+6,Color(255,232,144),13);
            }
            if (pennant) {
                solid(w,zone,x,y,floor+9,timber,BlockBuilding);
                if (au % 4 < 3) solid(w,zone,x,y,floor+8,au % 8 < 4 ? accent : brick,BlockBuilding);
                if (au == 11) {
                    for (int z=1;z<=8;++z) solid(w,zone,x,y,floor+z,timber,BlockBuilding);
                }
            }
        }
    }
    int parkX = p.cx + (p.turn ? p.spacing/2 : -p.spacing/2);
    int parkY = p.cy + (p.turn ? -p.spacing/2 : p.spacing/2);
    if (parkX / 256 == zone.m_position[0] && parkY / 256 == zone.m_position[1])
        w.buildTree(parkX,parkY,base+terraceAt(p,-p.spacing/2,p.spacing/2)+1,angling::pond::parkTreeRadius,15,0,&zone);
    if(organic::active(p) && w.m_livingGeography)organicStreetLamps(w,zone,p,base);
    // Local residents actually follow a path over each crossing. A midpoint on the
    // deck keeps each leg within Alpha's fifty-block path search.
    if (openMarketTown(p.size)) return;
    for (int bridge=0; bridge<3; ++bridge) {
        // Revision 7: only the main arm crosses the canal (the middle bridge).
        if (organic::active(p) && bridge!=1) continue;
        int u = (bridge-1)*p.spacing, v = -p.spacing/2;
        int px = p.cx + (p.turn ? v : u), py = p.cy + (p.turn ? u : v);
        if (px/256 != zone.m_position[0] || py/256 != zone.m_position[1]) continue;
        int bank = streetAt(p,px,py).waterRadius + 10;
        WalkPathBehavior *walk = new WalkPathBehavior(1.5f);
        walk->m_timer = 0;
        const int offsets[] = {-bank,0,bank,0};
        for (int offset : offsets) {
            int wx=px+(p.turn ? offset : 0), wy=py+(p.turn ? 0 : offset);
            walk->m_path.push_back(plasma::Vector<3,Fixed>(Fixed(wx)+0.5f,Fixed(wy)+0.5f,
                                   Fixed(base + bridgeLift(streetAt(p,wx,wy))+1)));
        }
        Spawn *resident = new Spawn;
        resident->position = walk->m_path[1];
        resident->race = bridge & 1 ? RaceDwarfMale : RaceHumanFemale;
        resident->hostilityType = HostilityFriendlyNpc;
        resident->level = r.level;
        resident->m_behavior = walk;
        // 2.2.17 (the player: "one is just walking back and forth over and over"): this nameless walker paces
        // the canal bridge end to end all day. A revision-7 town has its census instead (households and
        // the ward); the spawn stays for saved ordinals but is never made (as the 2.2.11 townsfolk walkers).
        if (organic::active(p)) resident->spawnRadius = 0;
        zone.m_spawns.push_back(resident);
    }
}

void buildCivicWorks(World &w, Zone &zone, const Region::Record &r)
{
    buildTownStreets(w,zone,r);
    if (w.m_hasMarketWard)
        buildMarketWard(w,zone,r);
    guild::build(w,zone,r);
}

// Great falls (Waterfalls.h): this zone's part of a site in its own 2048-block cell. The low side
// is carved into a gorge bowl at the plunge floor with a deep pool under the sheet and an outlet
// down the valley; the high side becomes a ledge at the plateau's height carrying the stream
// from a spring to the lip; the sheet is a curtain of water from the lip to the pool; two sites
// in five have a cave behind the sheet with a stocked chest. Rock faces are banded and darker
// where wet. Called after the furnishings, so the chest is the zone's last object.
// A great cascade (Waterfalls.h, 2.2.222e): the river spreads over a long slope as a sheet of water
// 50 to 100 blocks wide, a slant of one-block falls or broad terraces, and gathers into the river
// again at the foot. The slope is reshaped to the water's surface; its banks rise a little over the
// water and blend back into the hill within fourteen blocks, dressed in the country's own ground.
static void buildCascade(World &w, Zone &zone, const falls::Site &s)
{
    const int ox = zone.m_position[0] * 256, oy = zone.m_position[1] * 256;
    const int span = s.length + s.width + 40;
    if (s.x + span < ox || s.x - span > ox + 255 || s.y + span < oy || s.y - span > oy + 255) return;
    // Patch 700 (the player: "there's a hole in the bridge"): the falls' works are cut after the roads are
    // built, so a cart road or a bridge that crosses them keeps its deck, rails and piers.
    auto set = [&](int x, int y, int z, const Block &b) {
        if (z < 0) return;
        const int standing = w.getBlock(x, y, z, &zone).blockType();
        if (standing == BlockRoad || standing == BlockBuilding) return;
        w.setBlock(x, y, z, b, &zone);
    };
    auto rock = [&](int x, int y, int z) {
        const int band = int(landHash(s.key, z / 3, (x + y) / 9) % 12) - 6;
        return Block(Color((unsigned char)(86 + band), (unsigned char)(90 + band), (unsigned char)(96 + band)), BlockRock);
    };
    const Block air;
    const Color water(60, 110, 200);
    constexpr float Bank = 14.f, Feed = 22.f;
    for (int y = (std::max)(oy, s.y - span); y <= (std::min)(oy + 255, s.y + span); ++y)
    for (int x = (std::max)(ox, s.x - span); x <= (std::min)(ox + 255, s.x + span); ++x) {
        float u, v;
        falls::local(s, x, y, u, v);
        if (u > Feed + Bank || u < -float(s.length) - Feed - Bank) continue;
        // Past the lip and the foot the sheet narrows into the river's own channel.
        const float uc = std::clamp(u, -float(s.length), 0.f);
        float half = falls::cascadeHalfWidth(s, uc);
        if (u > 0.f) half *= std::clamp(1.f - u / Feed, 0.f, 1.f);
        if (u < -float(s.length)) half *= std::clamp(1.f - (-float(s.length) - u) / Feed, 0.f, 1.f);
        const float edge = std::fabs(v) - half;
        // Bank fade: across the breadth and past both ends.
        const float endFade = u > Feed ? (u - Feed) / Bank : (u < -float(s.length) - Feed ? (-float(s.length) - Feed - u) / Bank : 0.f);
        const float fade = (std::max)(edge > 0.f ? edge / Bank : 0.f, endFade);
        if (fade >= 1.f) continue;
        Field *f = w.getField(x, y, &zone);
        if (!f) continue;
        int top = f->m_baseZ + f->m_size - 1;
        while (top > 0 && !w.getBlock(x, y, top, &zone).isSolid()) --top;
        int ground = top;
        while (ground > 0 && (w.getBlock(x, y, ground, &zone).blockType() == BlockLeaves ||
                              w.getBlock(x, y, ground, &zone).blockType() == BlockTree ||
                              !w.getBlock(x, y, ground, &zone).isSolid())) --ground;
        const Block soil = w.getBlock(x, y, ground, &zone);
        const bool soilOk = soil.isSolid() && soil.blockType() != BlockWater;
        const int surface = falls::cascadeSurface(s, uc, v);
        if (edge <= 0.f && u >= -float(s.length) - Feed && u <= Feed) {
            // The water: two deep over a rock bed, the land above cleared.
            for (int z = surface + 1; z <= (std::max)(top, surface) + 30; ++z) set(x, y, z, air);
            for (int z = ground + 1; z <= surface - 2; ++z) set(x, y, z, rock(x, y, z));
            set(x, y, surface - 2, rock(x, y, surface - 2));
            set(x, y, surface - 1, Block(water, BlockWater));
            set(x, y, surface, Block(water, BlockWater));
            zone.markRiverWater(x, y);
            // Each terrace's lip pours over its riser: water down the face to the terrace below.
            if (s.terraced && u < 0.f) {
                const int below = falls::cascadeSurface(s, uc - 1.5f, v);
                for (int z = below; z < surface; ++z) set(x, y, z, Block(water, BlockWater));
            }
            continue;
        }
        // The banks: a little over the water at the edge, back to the hill's own height by the fade's end.
        const float e = fade * fade * (3.f - 2.f * fade);
        const int target = int(std::lround(float(surface + 2) + float(ground - surface - 2) * e));
        if (ground > target) {
            for (int z = target + 1; z <= top + 30; ++z) set(x, y, z, air);
            set(x, y, target, soilOk ? soil : rock(x, y, target));
        } else if (ground < target) {
            for (int z = ground + 1; z <= target; ++z)
                set(x, y, z, soilOk && z > target - 3 ? soil : rock(x, y, z));
            for (int z = target + 1; z <= top + 30 && top > ground; ++z) set(x, y, z, air);
        }
    }
}

void buildWaterfall(World &w, Zone &zone)
{
    if (!falls::active(w)) return;
    const int ox = zone.m_position[0] * 256, oy = zone.m_position[1] * 256;
    const falls::Site &s = falls::siteOf(w, ox / falls::Cell, oy / falls::Cell);
    if (!s.valid) return;
    if (s.cascade) { buildCascade(w, zone, s); return; }
    const int R = 44 + s.width; // the tall falls' reach (the sheet's breadth widens the bowl and ledge)
    if (s.x + R + 8 < ox || s.x - R - 8 > ox + 255 ||
        s.y + R + 8 < oy || s.y - R - 8 > oy + 255) return;
    const int L = s.low, T = s.top;
    auto rock = [&](int x, int y, int z, bool wet) {
        const int band = int(landHash(s.key, z / 3, (x + y) / 9) % 14) - 7 + ((z / 5) & 1) * 6;
        const int dark = wet ? -26 : 0;
        return Color((unsigned char)std::clamp(112 + band + dark, 20, 240), (unsigned char)std::clamp(108 + band + dark, 20, 240),
                     (unsigned char)std::clamp(104 + band + dark / 2, 20, 240));
    };
    // Patch 700 (the player: "there's a hole in the bridge"): the falls' works are cut after the roads are
    // built, so a cart road or a bridge that crosses them keeps its deck, rails and piers.
    auto set = [&](int x, int y, int z, const Block &b) {
        if (z < 0) return;
        const int standing = w.getBlock(x, y, z, &zone).blockType();
        if (standing == BlockRoad || standing == BlockBuilding) return;
        w.setBlock(x, y, z, b, &zone);
    };
    const Block air;
    const Color water(60, 110, 200);
    const float hw = float(s.width); // half the sheet
    for (int y = (std::max)(oy, s.y - R - 8); y <= (std::min)(oy + 255, s.y + R + 8); ++y)
    for (int x = (std::max)(ox, s.x - R - 8); x <= (std::min)(ox + 255, s.x + R + 8); ++x) {
        float u, v;
        falls::local(s, x, y, u, v);
        const float wob = 3.f * biome_country::valueNoise(s.key, x, y, 9);
        Field *f = w.getField(x, y, &zone);
        if (!f) continue;
        int top = f->m_baseZ + f->m_size - 1;
        while (top > 0 && !w.getBlock(x, y, top, &zone).isSolid()) --top;
        const float bowl = (u + 13.f) * (u + 13.f) * .55f + v * v;
        const float bowlR = 16.f + hw + wob;
        const bool inBowl = u < .5f && bowl < bowlR * bowlR;
        // 2.2.222d: the outlet runs on until it meets the river below (Waterfalls.h: the river is
        // there 62 blocks out), so the water never ends in a dry gully.
        const bool outlet = u < -20.f && u > -72.f && std::fabs(v) < 4.5f + hw * .3f + wob * .5f;
        // 2.2.222d (the player: "It's just a pillar out of the ground", "doesn't even have the winter biome
        // block colors"): the ledge was a box of grey rock raised to the lip's height with sheer sides
        // wherever the hill fell away. It now rises to the lip only round the stream and slopes back
        // down into the hill over the next seven blocks, dressed in the country's own ground.
        // 2.2.222e (the player: "they just stick up out of the ground. They don't blend into the environment"):
        // the slope back to the hill is three times as long.
        const float ledgeFade = std::clamp((hw + 26.f + wob - std::fabs(v)) / 20.f, 0.f, 1.f) *
                                std::clamp((40.f + wob - u) / 22.f, 0.f, 1.f);
        const bool ledge = u >= .5f && ledgeFade > 0.f;
        if (inBowl || outlet) {
            // Carve to the plunge floor and clear everything above it (rock, soil, trees).
            for (int z = L + 1; z <= (std::max)(top, L) + 40; ++z) set(x, y, z, air);
            for (int z = top + 1; z <= L; ++z) set(x, y, z, Block(rock(x, y, z, true), BlockRock));
            set(x, y, L, Block(rock(x, y, L, true), BlockRock));
            const float pool = (u + 8.f) * (u + 8.f) + v * v * .8f;
            const float r = 5.f + hw + wob * .5f;
            if (pool < r * r || (u<0 && u>=-26.f && std::abs(v)<hw)) {
                if(std::abs(v)<hw)zone.markRiverWater(x,y);
                const int depth = 2 + int(4.f * std::max(0.f,1.f - pool / (r * r)));
                for (int z = L - depth; z <= L; ++z) set(x, y, z, Block(water, BlockWater));
                set(x, y, L - depth - 1, Block(rock(x, y, L - depth - 1, true), BlockRock));
            } else if (outlet && std::fabs(v)<3.5f + hw * .3f) {
                zone.markRiverWater(x,y);
                for(int h=L-2;h<=L;++h)set(x,y,h,Block(water,BlockWater));
                set(x,y,L-3,Block(rock(x,y,L-3,true),BlockRock));
            }
            // The sheet: a curtain of water from the lip to the pool.
            if (u > -2.5f && std::fabs(v)<=hw+.4f*wob) {
                zone.markRiverWater(x,y);
                for (int z=L+1;z<=T;++z)set(x,y,z,Block(water,BlockWater));
            }
            continue;
        }
        if (ledge) {
            const bool nearFace = u < 3.f;
            // 2.2.9: the ledge stands on the ground, not on a canopy (filling from the top of a
            // tree left a rock slab resting on leaves over open air).
            int ground = top;
            while (ground > 0 && (w.getBlock(x, y, ground, &zone).blockType() == BlockLeaves ||
                                  w.getBlock(x, y, ground, &zone).blockType() == BlockTree ||
                                  !w.getBlock(x, y, ground, &zone).isSolid())) --ground;
            const Block soil = w.getBlock(x, y, ground, &zone);
            const bool core = ledgeFade >= .999f;
            const bool cliff = nearFace && std::fabs(v) < hw + 3.f + wob;
            const int rise = core ? T : ground + int(std::lround(float(T - ground) * ledgeFade));
            // Where the hill already stands this high it is left as it is.
            for (int z = ground + 1; z <= rise; ++z) {
                const bool face = cliff || !soil.isSolid() || z < rise - 3;
                set(x, y, z, face ? Block(rock(x, y, z, cliff && std::fabs(v) < hw), BlockRock) : soil);
            }
            if (core) {
                for (int z = T + 1; z <= (std::max)(top, T) + 30; ++z) set(x, y, z, air);
                set(x, y, T, cliff || !soil.isSolid() ? Block(rock(x, y, T, false), BlockRock) : soil);
            }
            // The stream from its spring to the lip.
            const float spring = (u - 15.f) * (u - 15.f) + v * v;
            const float half=hw*(1.f-.5f*std::clamp(u/30.f,0.f,1.f))+.4f*wob;
            if (core && (std::fabs(v)<=half || spring<25.f)) {
                zone.markRiverWater(x,y);
                const int depth=1+int(3.f*std::max(0.f,1.f-std::abs(v)/std::max(2.f,half)));
                for(int z=T-depth+1;z<=T;++z)set(x,y,z,Block(water,BlockWater));
                set(x,y,T-depth,Block(rock(x,y,T-depth,true),BlockRock));
            }
        }
        // The cave behind the sheet (2.2.222d, the player: "a secret cave dungeon behind waterfalls"): a
        // passage from behind the water into a hall in the rock under the ledge and the plateau.
        if (s.cave && u >= .5f) {
            const bool passage = u < 16.f && std::fabs(v) <= 2.5f;
            const float hall = (u - 22.f) * (u - 22.f) * .8f + v * v;
            if (passage || hall < 49.f) {
                const int roof = passage ? L + 5 : L + 8 - int(hall / 14.f);
                for (int z = L + 1; z <= roof; ++z) set(x, y, z, air);
                set(x, y, L, Block(rock(x, y, L, true), BlockRock));
            }
        }
    }
    if (s.cave) {
        // The hall's keepers: a few of the country's foes, waiting in the dark.
        const int hx = s.x + int(std::lround(s.du * 21.f)), hy = s.y + int(std::lround(s.dv * 21.f));
        if (hx >= ox && hx < ox + 256 && hy >= oy && hy < oy + 256) {
            const auto land = landAt(w.m_generationSeed, hx, hy, w.m_compactSettlements, true);
            const int count = 2 + int((s.key >> 5) % 2u);
            for (int n = 0; n < count; ++n) {
                Spawn *keeper = new Spawn;
                const float side = float(n) - float(count - 1) * .5f;
                keeper->position = plasma::Vector<3, Fixed>(Fixed(float(hx) + .5f - s.dv * side * 3.f),
                                                             Fixed(float(hy) + .5f + s.du * side * 3.f), Fixed(L + 1));
                keeper->race = regionalAnimal(land.biome == Native ? DeadLands : land.biome, (s.key >> (8 + n * 3)) & 0xffu);
                keeper->hostilityType = HostilityEnemy;
                keeper->level = (std::max)(1, land.power);
                zone.m_spawns.push_back(keeper);
            }
        }
        // A stocked chest at the back of the hall, if this zone holds that spot.
        const int cx = s.x + int(std::lround(s.du * 26.f)), cy = s.y + int(std::lround(s.dv * 26.f));
        if (cx >= ox && cx < ox + 256 && cy >= oy && cy < oy + 256) {
            Zone::Object chest;
            chest.type = StaticObjectChest;
            chest.rotation = int(s.key % 4);
            chest.position = plasma::Vector<3, Fixed>(Fixed(cx) + 0.5f, Fixed(cy) + 0.5f, Fixed(L + 1));
            chest.size = plasma::Vector<3, float>(3.f, 2.f, 2.f);
            chest.active = StaticObjectStockedChest;
            chest.inventory.m_inventoryTabs.resize(5);
            const int level = (std::max)(1, landAt(w.m_generationSeed, cx, cy, w.m_compactSettlements, true).power);
            chest.inventory.add(w.randomItem(level, (s.key >> 9) % 2 == 0 ? ItemRarityBlue : ItemRarityGreen));
            zone.m_objects.push_back(chest);
        }
    }
}

void buildBiomeLandmark(World &w, Zone &zone, const Region::Record &record)
{
    guild::wildHarvest(w,zone,record);
    if (record.kind == Region::Record::SceneryCity || record.kind == Region::Record::SceneryCastle ||
        zone.cell.kind != Region::Cell::StructureNone) return;
    int zx = zone.m_position[0], zy = zone.m_position[1];
    unsigned key = landHash(w.m_generationSeed,zx/4,zy/4);
    if ((zx&3) != int(key&3) || (zy&3) != int((key>>2)&3)) return;
    int px = zx*256 + 80 + int((key >> 6) % 90);
    int py = zy*256 + 80 + int((key >> 15) % 90);
    Land land = landAt(w.m_generationSeed,px,py,w.m_compactSettlements,w.m_livingGeography);
    if (land.biome == Native) return;
    Field *center = w.getField(px,py,&zone);
    int floor = center->m_baseZ + center->m_size - 1;
    if (floor < 6 || center->firelands > 0.4f) return;
    for (int x=-7;x<=7;++x) for (int y=-7;y<=7;++y) {
        Field *field = w.getField(px+x,py+y,&zone);
        int top = field->m_baseZ+field->m_size-1;
        const Block &surface = w.getBlock(px+x,py+y,top,&zone);
        if (magnitude(top-floor)>3 || surface.isInterior() ||
            (surface.blockType()!=BlockGrass && surface.blockType()!=BlockRock &&
             surface.blockType()!=BlockGround && surface.blockType()!=BlockSand)) return;
    }
    const Color plinth[] = {Color(0,0,0), Color(184,137,71), Color(75,61,82),
                            Color(95,76,44), Color(174,125,77)};
    const Color &stone = plinth[land.biome];
    for (int x=-5;x<=5;++x) for (int y=-5;y<=5;++y) {
        if (x*x+y*y>29) continue;
        for (int z=floor-3;z<=floor+1;++z) solid(w,zone,px+x,py+y,z,stone,BlockBuilding);
        if (land.biome == DeadLands && (magnitude(x)==3 && magnitude(y)==3))
            for (int z=2;z<=8;++z) solid(w,zone,px+x,py+y,floor+z,
                z==7 ? Color(43,216,170):stone,BlockBuilding);
        if (land.biome == Savanna && y==3 && (magnitude(x)==3 || x==0))
            for (int z=2;z<=5-magnitude(x)/2;++z)
                solid(w,zone,px+x,py+y,floor+z,stone,BlockRock);
        if (land.biome == Swamp && magnitude(x)==4 && magnitude(y)<=2)
            solid(w,zone,px+x,py+y,floor+2,Color(145,118,78),BlockTree);
        if (land.biome == Mushroom && x*x + y*y > 15 && ((x+y)&3)==0)
            solid(w,zone,px+x,py+y,floor+2,Color(254,165,62),BlockLeaves);
    }
    Zone::Object chest;
    chest.type = StaticObjectChest;
    chest.rotation = key % 4;
    chest.position = plasma::Vector<3,Fixed>(Fixed(px)+0.5f,Fixed(py)+0.5f,Fixed(floor+2));
    chest.size = plasma::Vector<3,float>(3.f,2.f,2.f);
    chest.active = StaticObjectStockedChest;
    chest.inventory.m_inventoryTabs.resize(5); // Alpha's stocked-chest layout.
    chest.inventory.add(w.randomItem((std::max)(1,record.level), ItemRarityGreen));
    Item fragment;
    fragment.category = ItemCategoryMaterial;
    fragment.id = (unsigned char)(MaterialArtifactSeal + key % 3);
    chest.inventory.add(fragment);
    zone.m_objects.push_back(chest);
}

int regionalAnimal(Biome biome, unsigned pick)
{
    const int animals[][4] = {
        {0,0,0,0},
        {RacePlainRunner,RaceHorse,RacePeacock,RaceCamel},
        {RaceSkeleton,RaceZombie,RaceBat,RaceScarecrow},
        {RaceCrocodile,RaceTurtle,RaceMosquito,RaceSpitter},
        {RaceInsectGuard,RaceHornet,RaceBarkBeetle,RaceBumblebee}
    };
    // Weighted by rarity tier: bats and zombies outnumber skeletons, turtles
    // and mosquitoes outnumber crocodiles.
    return rarity::pickRace(animals[biome],4,pick);
}

#include "AshGroves.inl"

// Revision 7 mushroom country (2.2.9): many giant species instead of one orange cap. Each
// mushroom country (BiomeCountries.inl key) favours three of nine species and shifts their hues,
// so two mushroom lands differ. Sizes run from knee-high to towering, with a rare colossal elder,
// fairy rings and spore chimneys, and undergrowth of small caps, moss, spore ferns and glowing
// patches. Every stem column rises from its own ground (the lowest ground under the stem sets
// the cap height), root flares reach down the slope, and big mushrooms keep off steep ground.
// Deterministic (landHash only, no rand), bounded (the elder is the largest, about 9k voxels).
namespace mushroom_flora {
enum Species { Parasol, Shelf, Puffball, Cluster, Spotted, Glowcap, Bell, Willow, Ember, SpeciesCount };
inline Color shift(Color c, unsigned scheme, int amount)
{
    for (int k = 0; k < 3; ++k) {
        const int d = int((scheme >> (4 + 5 * k)) % unsigned(2 * amount + 1)) - amount;
        c[k] = (unsigned char)std::clamp(int(c[k]) + d, 8, 250);
    }
    return c;
}
struct Look { Color cap, under, stem, accent; };
inline Look look(Species s, unsigned scheme)
{
    static const Look base[SpeciesCount] = {
        {Color(196,170,128), Color(232,220,196), Color(226,214,186), Color(150,110,80)},  // parasol
        {Color(176,112,60),  Color(214,170,110), Color(160,120,80),  Color(120,80,50)},   // shelf
        {Color(236,228,206), Color(210,198,170), Color(220,210,186), Color(190,176,150)}, // puffball
        {Color(214,148,72),  Color(236,200,140), Color(230,214,180), Color(180,90,50)},   // cluster
        {Color(196,40,36),   Color(236,226,210), Color(240,234,220), Color(248,246,240)}, // spotted
        {Color(60,190,196),  Color(40,120,150),  Color(170,220,220), Color(150,250,240)}, // glowcap
        {Color(122,70,160),  Color(170,130,200), Color(200,186,214), Color(230,170,250)}, // bell
        {Color(150,118,170), Color(110,90,130),  Color(190,176,190), Color(200,150,220)}, // willow
        {Color(226,121,41),  Color(219,177,103), Color(205,171,119), Color(255,195,95)},  // ember (the old cap)
    };
    Look l = base[s];
    l.cap = shift(l.cap, scheme, 18); l.under = shift(l.under, scheme >> 3, 10);
    l.accent = shift(l.accent, scheme >> 6, 10);
    return l;
}
inline Species pick(unsigned scheme, unsigned key)
{
    int weight[SpeciesCount], total = 0;
    for (int i = 0; i < SpeciesCount; ++i) weight[i] = 2;
    for (int f = 0; f < 3; ++f) weight[(scheme >> (3 * f + 2)) % SpeciesCount] += 5;
    for (int i = 0; i < SpeciesCount; ++i) total += weight[i];
    int r = int(key % unsigned(total));
    for (int i = 0; i < SpeciesCount; ++i) { if (r < weight[i]) return Species(i); r -= weight[i]; }
    return Ember;
}
struct Grow {
    World &w; Zone &zone;
    // The top solid ground block of a column nearZ height `nearZ` (trees and caps skipped).
    int ground(int x, int y, int nearZ) const
    {
        if (x / 256 != zone.m_position[0] || y / 256 != zone.m_position[1]) return nearZ - 1;
        for (int z = nearZ + 14; z >= nearZ - 40; --z) {
            const Block &b = w.getBlock(x, y, z, &zone);
            const int t = b.blockType();
            if (b.isSolid() && t != BlockTree && t != BlockLeaves) return z;
        }
        return nearZ - 41;
    }
    void put(int x, int y, int z, const Color &c, int type) const { solid(w, zone, x, y, z, c, type | 32); }
    // A stem of radius r from every column's own ground to `top`, with root flares.
    void stem(int cx, int cy, int r, int nearZ, int top, const Color &c, int flare) const
    {
        for (int i = -r; i <= r; ++i) for (int j = -r; j <= r; ++j) {
            if (i * i + j * j > r * r + r) continue;
            for (int k = ground(cx + i, cy + j, nearZ) + 1; k <= top; ++k) put(cx + i, cy + j, k, c, BlockTree);
        }
        static const int dir[8][2] = {{1,0},{-1,0},{0,1},{0,-1},{1,1},{-1,1},{1,-1},{-1,-1}};
        for (int d = 0; d < 8 && flare > 0; ++d) for (int s = 1; s <= flare; ++s) {
            const int fx = cx + dir[d][0] * (r + s), fy = cy + dir[d][1] * (r + s);
            const int g = ground(fx, fy, nearZ);
            const int rise = (flare - s + 1) + (nearZ - 1 - g > 0 ? (std::min)(nearZ - 1 - g, 6) : 0);
            for (int k = g + 1; k <= g + rise && k <= top; ++k) put(fx, fy, k, c, BlockTree);
        }
    }
    // A cap: domed (lift > 0) or flat (0), drooping at the rim.
    void cap(int cx, int cy, int z, int R, int lift, int droop, const Look &l, bool spots, unsigned key) const
    {
        for (int i = -R; i <= R; ++i) for (int j = -R; j <= R; ++j) {
            const int d = i * i + j * j;
            if (d > R * R + R) continue;
            const int top = z + (R ? (R * R - d) * lift / (R * R) : 0) - (d * 4 > R * R * 3 ? droop : 0);
            Color c = l.cap;
            if (spots && landHash(key, (i + 64) / 2, (j + 64) / 2) % 6 == 0) c = l.accent;
            put(cx + i, cy + j, top, c, BlockLeaves);
            put(cx + i, cy + j, top - 1, d * 2 > R * R ? l.under : c, BlockLeaves);
        }
    }
};

bool grow(World &w, Zone &zone, int x, int y, int z, unsigned key)
{
    const Grow g{w, zone};
    const Land land = landAt(w.m_generationSeed, x, y, w.m_compactSettlements, true);
    const unsigned scheme = land.country * 2654435761u + 0x6d757368u;
    auto undergrowth = [&](int count, int reach) {
        for (int n = 0; n < count; ++n) {
            const unsigned h = landHash(key, n, 911);
            const int ux = x + int(h % unsigned(2 * reach + 1)) - reach, uy = y + int((h >> 8) % unsigned(2 * reach + 1)) - reach;
            const int base = g.ground(ux, uy, z);
            if (base < z - 8 || base > z + 8) continue;
            switch ((h >> 16) % 5) {
            case 0: case 1: { // a small mushroom
                const Look l = look(Species((h >> 20) % SpeciesCount), scheme);
                const int tall = 1 + int((h >> 24) % 3);
                for (int k = 1; k <= tall; ++k) g.put(ux, uy, base + k, l.stem, BlockTree);
                g.put(ux, uy, base + tall + 1, l.cap, BlockLeaves);
                if ((h >> 27) & 1)
                    for (int d = -1; d <= 1; d += 2) {
                        g.put(ux + d, uy, base + tall + 1, l.cap, BlockLeaves);
                        g.put(ux, uy + d, base + tall + 1, l.cap, BlockLeaves);
                    }
                break; }
            case 2: { // moss and mycelium on the ground itself
                const Color moss = (h >> 21) & 1 ? Color(92, 132, 70) : Color(186, 150, 196);
                for (int i = -2; i <= 2; ++i) for (int j = -2; j <= 2; ++j)
                    if (i * i + j * j <= 5 && landHash(h, i + 8, j + 8) % 3)
                        if (g.ground(ux + i, uy + j, base) == base) g.put(ux + i, uy + j, base, moss, BlockGrass);
                break; }
            case 3: { // a spore fern
                const Color frond = shift(Color(74, 140, 120), scheme >> 9, 20);
                for (int k = 1; k <= 3; ++k) g.put(ux, uy, base + k, frond, BlockLeaves);
                g.put(ux + 1, uy, base + 3, frond, BlockLeaves);
                g.put(ux - 1, uy, base + 2, frond, BlockLeaves);
                break; }
            default: { // a patch of glowing fungi
                const Color glow = shift(Color(120, 250, 220), scheme >> 13, 30);
                for (int i = -1; i <= 1; ++i) for (int j = -1; j <= 1; ++j)
                    if (landHash(h, i + 5, j + 5) % 2 && g.ground(ux + i, uy + j, base) == base)
                        g.put(ux + i, uy + j, base + 1, glow, BlockLeaves);
                break; }
            }
        }
    };
    // Slope under the footprint: big ones keep off steep ground.
    int lo = z - 1, hi = z - 1;
    static const int probe[8][2] = {{7,0},{-7,0},{0,7},{0,-7},{5,5},{-5,5},{5,-5},{-5,-5}};
    for (int a = 0; a < 8; ++a) {
        const int gz = g.ground(x + probe[a][0], y + probe[a][1], z);
        lo = (std::min)(lo, gz); hi = (std::max)(hi, gz);
    }
    const int relief = hi - lo;
    if (relief > 14) { undergrowth(3, 3); return true; }
    const unsigned rare = landHash(key, 31, 7);
    if (rare % 97 == 0 && relief <= 3) {
        // A fairy ring: a dozen small pale caps on level ground.
        const Look l = look((scheme >> 5) % 2 ? Spotted : Puffball, scheme);
        const int R = 6 + int(rare % 4);
        static const int ring[14][2] = {{1000,0},{901,434},{623,782},{223,975},{-223,975},{-623,782},{-901,434},
                                        {-1000,0},{-901,-434},{-623,-782},{-223,-975},{223,-975},{623,-782},{901,-434}};
        for (int n = 0; n < 14; ++n) {
            const int rx = x + ring[n][0] * R / 1000, ry = y + ring[n][1] * R / 1000;
            const int base = g.ground(rx, ry, z);
            g.put(rx, ry, base + 1, l.stem, BlockTree);
            g.put(rx, ry, base + 2, l.cap, BlockLeaves);
            if (n % 3 == 0) g.put(rx, ry, base + 3, l.cap, BlockLeaves);
        }
        undergrowth(4, 3);
        return true;
    }
    if (rare % 163 == 5 && relief <= 6) {
        // A spore chimney: a mycelium cone with a glowing vent.
        const Color crust = shift(Color(176, 146, 188), scheme, 16), glow = shift(Color(150, 255, 200), scheme >> 7, 30);
        for (int i = -5; i <= 5; ++i) for (int j = -5; j <= 5; ++j) {
            const int d2 = i * i + j * j;
            if (d2 > 26) continue;
            const int top = lo + 1 + (26 - d2) * 9 / 26;
            for (int k = g.ground(x + i, y + j, z) + 1; k <= top; ++k)
                if (d2 > 1 || k < top - 3) g.put(x + i, y + j, k, d2 <= 4 && k >= top - 1 ? glow : crust, BlockTree);
        }
        undergrowth(6, 6);
        return true;
    }
    // 2.2.14 (the player: cave mushrooms "so unbelievably overwhelming ... impossible to walk around"; the
    // woods checked too): one tree slot in three of a mushroom wood is a glade with a sprout or two, so
    // the woods have room to walk and see between the caps. landHash only: no rand() draw moves.
    if (rare % 211 != 17 && landHash(key, 53, 11) % 3 == 0) { undergrowth(2, 4); return true; }
    Species s = pick(scheme, key);
    // Size from knee-high to towering; a colossal elder now and then.
    float scale = .55f + float((key >> 9) % 100) / 100.f;
    if ((key >> 17) % 4 == 0) scale *= .6f;
    const bool elder = rare % 211 == 17 && relief <= 5;
    if (elder) { scale = 3.f; s = (scheme & 1) ? Parasol : Ember; }
    if (!elder && relief > 6 + int(scale * 2.f)) { scale = (std::min)(scale, .7f); if (s == Shelf || s == Willow) s = Cluster; }
    const Look l = look(s, scheme);
    const int lowest = lo + 1; // caps are measured from the lowest ground under the footprint
    auto sz = [&](float v) { return (std::max)(1, int(v * scale + .5f)); };
    switch (s) {
    case Parasol: {
        const int top = lowest + sz(18.f), R = sz(7.f);
        g.stem(x, y, elder ? 4 : (std::max)(1, sz(1.f) - 1), z, top, l.stem, elder ? 4 : 1);
        if (scale > .9f) g.cap(x, y, top - sz(5.f), sz(2.f), 0, 0, Look{l.under, l.under, l.stem, l.under}, false, key);
        g.cap(x, y, top + 1, R, 1, 1, l, true, key);
        break; }
    case Shelf: {
        const int top = lowest + sz(10.f);
        g.stem(x, y, sz(1.5f), z, top, l.stem, 2);
        g.cap(x, y, top + 1, sz(10.f), 0, 1, l, false, key);
        if (scale > .8f) g.cap(x + sz(3.f), y - sz(2.f), top - sz(4.f), sz(5.f), 0, 0, l, false, key ^ 7u);
        break; }
    case Puffball: {
        const int R = sz(4.5f), cz = lowest + R - 1;
        for (int i = -R; i <= R; ++i) for (int j = -R; j <= R; ++j) {
            if (i * i + j * j > R * R) continue;
            const int gz = g.ground(x + i, y + j, z);
            for (int k = -R; k <= R; ++k) {
                if (i * i + j * j + k * k * 5 / 4 > R * R) continue;
                const Color c = landHash(key, i + 40, j + k * 3 + 40) % 9 == 0 ? l.accent : l.cap;
                if (cz + k > gz) g.put(x + i, y + j, cz + k, c, BlockLeaves);
            }
            // The ball rests on its ground: fill under it down the slope.
            if (i * i + j * j <= R * R / 2) for (int k = gz + 1; k < cz - R / 2; ++k) g.put(x + i, y + j, k, l.under, BlockLeaves);
        }
        break; }
    case Cluster: {
        const int n = 3 + int(key % 3);
        for (int c = 0; c < n; ++c) {
            const unsigned h = landHash(key, c, 3);
            const int ox = c ? int(h % 7) - 3 : 0, oy = c ? int((h >> 4) % 7) - 3 : 0;
            const int top = g.ground(x + ox, y + oy, z) + sz(4.f + float(h % 6));
            g.stem(x + ox, y + oy, 0, z, top, l.stem, 0);
            g.cap(x + ox, y + oy, top + 1, sz(2.f + float((h >> 8) % 3)), 1, 0, l, false, h);
        }
        break; }
    case Spotted: {
        const int top = lowest + sz(10.f);
        g.stem(x, y, sz(1.2f), z, top, l.stem, 1);
        g.cap(x, y, top + 1, sz(6.5f), sz(3.f), 1, l, true, key);
        break; }
    case Glowcap: {
        const int n = 1 + int(key % 3);
        for (int c = 0; c < n; ++c) {
            const unsigned h = landHash(key, c, 5);
            const int ox = c ? int(h % 9) - 4 : 0, oy = c ? int((h >> 4) % 9) - 4 : 0;
            const int top = g.ground(x + ox, y + oy, z) + sz(6.f + float(h % 7));
            g.stem(x + ox, y + oy, c ? 0 : sz(.8f), z, top, l.stem, c ? 0 : 1);
            g.cap(x + ox, y + oy, top + 1, sz(3.5f), sz(1.5f), 1, l, true, h);
        }
        break; }
    case Bell: {
        const int top = lowest + sz(12.f), R = sz(5.f), H = sz(6.f);
        g.stem(x, y, (std::max)(1, sz(1.f) - 1), z, top + H - 1, l.stem, 1);
        for (int k = 0; k <= H; ++k) {
            const float t = float(k) / float(H);
            const float rk = float(R) * std::sqrt((std::max)(0.f, 1.f - t * t)) + .5f;
            const int ri = int(rk);
            for (int i = -ri; i <= ri; ++i) for (int j = -ri; j <= ri; ++j) {
                const float d = std::sqrt(float(i * i + j * j));
                if (d > rk) continue;
                if (k < H && d < rk - 1.6f) continue; // hollow under the bell
                g.put(x + i, y + j, top - 2 + k, k == 0 ? l.accent : l.cap, BlockLeaves);
            }
        }
        break; }
    case Willow: {
        const int top = lowest + sz(13.f), R = sz(7.f);
        g.stem(x, y, sz(1.f), z, top, l.stem, 2);
        g.cap(x, y, top + 1, R, sz(3.f), 0, l, false, key);
        for (int i = -R; i <= R; ++i) for (int j = -R; j <= R; ++j) {
            const int d = i * i + j * j;
            if (d > R * R + R || d < (R - 1) * (R - 1) || landHash(key, i + 50, j + 50) % 3) continue;
            const int len = 3 + int(landHash(key, j + 50, i + 50) % unsigned(sz(6.f) + 1));
            const int gz = g.ground(x + i, y + j, z);
            for (int k = top; k > top - len && k > gz + 1; --k) g.put(x + i, y + j, k, l.accent, BlockLeaves);
        }
        break; }
    default: { // Ember: the old wide orange cap, now in many sizes
        const int trunk = elder ? 5 : (std::max)(1, sz(2.f + float(key % 3)) - 1);
        const int crown = sz(9.f + float(key % 8)), top = lowest + sz(13.f + float(key % 10));
        g.stem(x, y, trunk, z, top, l.stem, elder ? 5 : 2);
        for (int i = -crown; i <= crown; ++i) for (int j = -crown; j <= crown; ++j) {
            const int d = i * i + j * j;
            if (d > crown * crown) continue;
            const int c = top + (crown * crown - d) * 6 / (crown * crown);
            for (int k = c - 2; k <= c; ++k) {
                Color col = l.cap;
                if (k == c - 2) col = l.under;
                if (k == c && landHash(key, (i + 60) / 3, (j + 60) / 3) % 12 == 0) col = l.accent;
                g.put(x + i, y + j, k, col, BlockLeaves);
            }
        }
        break; }
    }
    // 2.2.14: 1-3 pieces of undergrowth round a cap (was 3-7), 8 round an elder (was 14).
    undergrowth(elder ? 8 : 1 + int(key % 3), elder ? 14 : 6);
    return true;
}
}

bool placeBiomeTree(World &w, Zone &zone, Biome biome, int x, int y, int z, int radius, int height)
{
    if (biome == Native) return false;
    unsigned key = landHash(unsigned(w.m_generationSeed),x,y);
    if (biome == DeadLands) {growAshGrove(w,zone,x,y,z,key);return true;}
    const bool rooted = townRevision() >= 7 && w.m_livingGeography;
    if (biome == Mushroom && rooted) return mushroom_flora::grow(w, zone, x, y, z, key);
    if (biome == Savanna && key % 3 != 0) return true;
    Color bark(101,72,44), foliage(89,141,47);
    if (biome == Mushroom) { bark = Color(205,171,119); foliage = Color(226,121,41); }
    if (biome == Swamp) { bark = Color(67,75,49); foliage = Color(51,108,66); }
    int trunk = biome == Mushroom ? 2 + int(key % 3) : 1;
    int crown = biome == Mushroom ? 9 + int(key % 8) : (std::max)(6,radius);
    height = biome == Mushroom ? 13 + int(key % 10) : (std::max)(8,height-2);
    for (int i=-crown;i<=crown;++i) for (int j=-crown;j<=crown;++j) {
        int d = i*i+j*j;
        if (d > crown*crown) continue;
        if (d <= trunk*trunk) {
            // Revision 7: each trunk column reaches down to its own ground (no stem over a slope).
            int from=0;
            if (rooted) while (from>-12 && !w.getBlock(x+i,y+j,z+from-1,&zone).isSolid()) --from;
            for (int k=from;k<=height;++k) solid(w,zone,x+i,y+j,z+k,bark,BlockTree|32);
        }
        int lift = biome == Mushroom ? (crown*crown-d)*6/(crown*crown) : (crown*crown-d)*2/(crown*crown);
        int top = z+height+lift;
        for (int k=top-2;k<=top;++k) {
            Color color = foliage;
            if (biome == Mushroom && k == top-2) color = Color(219,177,103);
            if (biome == Mushroom && k == top && landHash(key,(i+30)/3,(j+30)/3)%12 == 0)
                color = Color(255,195,95);
            solid(w,zone,x+i,y+j,k,color,BlockLeaves|32);
        }
        if (biome == Swamp && (d > crown*crown*2/3) && landHash(key,i,j)%8 == 0)
            for (int k=top-6;k<top-2;++k) solid(w,zone,x+i,y+j,k,foliage,BlockLeaves|32);
        if (biome == Savanna && (i == j || i == -j) && d < crown*crown/2)
            solid(w,zone,x+i,y+j,z+height-3+magnitude(i)/2,bark,BlockTree|32);
    }
    return true;
}


// Revision 7: after every builder and furnisher of a town zone has run, every standing prop on
// open ground (barrels, crates, tables, benches, anvils, market stands and so on) and every
// ground plant (flowers, herbs, crops) is seated on the finished surface of its own column:
// lifted out of a bank it was placed into, or lowered onto ground that was cut away below it.
// Only through open ground (grass, earth, rock, sand, snow, paving) and by at most three
// blocks, so house interiors, wall fittings and anything on a building stay as built. Ground
// plants left standing on a street or path are taken up. Deterministic: it reads only the
// zone's freshly generated blocks, before saved edits are applied.
void seatTownProps(World &w,Zone &zone,const Region::Record &r)
{
    if(r.kind!=Region::Record::SceneryCity || !w.m_livingGeography) return;
    const TownPlan p=townPlan(r.seed,int(r.center[0]),int(r.center[1]),r.radius,w.m_livingGeography);
    if(!organic::active(p)) return;
    const int baseX=zone.m_position[0]*256,baseY=zone.m_position[1]*256;
    if(magnitude(baseX+128-p.cx)>p.extent+145 || magnitude(baseY+128-p.cy)>p.extent+145) return;
    auto open=[&](int t) {
        return t==BlockGrass || t==BlockGround || t==BlockRock || t==BlockSand || t==BlockSnow || t==BlockRoad;
    };
    auto type=[&](int x,int y,int z) { return w.getBlock(x,y,z,&zone).blockType(); };
    // The seated foot height for something standing at (x,y,z0), or z0 when it stays put.
    auto seat=[&](int x,int y,int z0,int &rest) {
        rest=BlockAir;
        if(x/256!=zone.m_position[0] || y/256!=zone.m_position[1] || z0<2) return z0;
        if(!streetAt(p,x,y).within && !wardApproach(p,wardLocal(p,x,y))) return z0;
        int z=z0;
        if(type(x,y,z)!=BlockAir) {
            if(!open(type(x,y,z))) return z0;
            int k=0;
            while(k<3 && open(type(x,y,z))) {++z;++k;}
            if(type(x,y,z)!=BlockAir || type(x,y,z+1)!=BlockAir) return z0;
        } else if(type(x,y,z-1)==BlockAir) {
            int k=0;
            while(k<3 && type(x,y,z-1)==BlockAir) {--z;++k;}
            if(!open(type(x,y,z-1))) return z0;
        }
        rest=type(x,y,z-1);
        return z;
    };
    for(auto &o:zone.m_objects) {
        const int x=int(o.position[0]),y=int(o.position[1]),z0=int(std::floor(float(o.position[2])+.001f));
        int rest;const int z=seat(x,y,z0,rest);
        if(z!=z0) o.position[2]=o.position[2]+Fixed(z-z0);
    }
    zone.m_plants.remove_if([&](Zone::Plant &plant) {
        if(!(plant.flags&(1u<<PlantFlagNeedsSupport)) || (plant.flags&(1u<<PlantFlagEmissive)) || plant.type>=PlantInnSign)
            return false;
        const int x=int(plant.position[0]),y=int(plant.position[1]),z0=int(std::floor(float(plant.position[2])+.001f));
        int rest;const int z=seat(x,y,z0,rest);
        if(z!=z0) plant.position[2]=plant.position[2]+Fixed(z-z0);
        return rest==BlockRoad && streetAt(p,x,y).road;
    });
}

}
}
