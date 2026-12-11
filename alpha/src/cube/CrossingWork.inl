#include "cube/HouseholdOrders.h"
#include "cube/WalkPathBehavior.h"
#include "cube/Spawn.h"
#include "cube/RaceIds.h"
#include "cube/ItemIds.h"
#include "cube/SoundIds.h"
#include "cube/ParticleIds.h"
#include "cube/ServerUpdates.h"

namespace cube::wollay {
namespace crossings {
using Pos=plasma::Vector<3,Fixed>;
using Hue=plasma::Vector<3,unsigned char>;
enum Trade { Slate, Reeds, Grain, Caps, Timber };
struct Shop {
    const char *master,*mate;
    int item,meal;
    Hue roof,cloth,pile;
};
constexpr int WorkTag=CrossworkTag;
const Shop trades[]={
    {"Slater","Slate Carrier",MaterialItemNugget,ConsumableGinsengSoup,{72,81,85},{129,99,70},{104,116,123}},
    {"Reed Binder","Reed Gatherer",MaterialItemWaterFlask,ConsumableSnowBerryMash,{107,117,74},{142,156,112},{143,135,82}},
    {"Threshing Miller","Grain Porter",MaterialItemPumpkin,ConsumablePumpkinMuffin,{171,116,65},{176,116,75},{192,155,86}},
    {"Cap Dryer","Basket Carrier",MaterialItemMushroom,ConsumableMushroomSpit,{103,79,95},{151,109,120},{149,104,82}},
    // 2.2.9: a sawyer (the yard sells split logs and fibre; a "joiner" read as a workbench).
    {"Splitwood Sawyer","Board Carrier",MaterialItemLog,ConsumableGinsengSoup,{99,102,90},{106,137,130},{156,123,83}}
};
struct Pitch {
    int x,y,du,dv,front,floor,kind;unsigned key;
    Pos at(int along,int across)const {
        return {Fixed(x+du*along-dv*front*across)+.5f,Fixed(y+dv*along+du*front*across)+.5f,Fixed(floor+1)};
    }
};
inline int kind(Biome land,unsigned key) {
    if(land==DeadLands)return Slate;
    if(land==Swamp)return Reeds;
    if(land==Mushroom)return Caps;
    if(land==Savanna)return Grain;
    return key&1?Timber:Grain;
}
// A complete shop belongs to one zone. Test doors, earlier roofs, trees, slope
// and dry headroom BEFORE fitting any column. Earlier saved changes replay last.
bool available(World &w,Zone &zone,Pitch &p,const TownPlan &town) {
    int low=0,high=0;
    for(int a=-6;a<=7;++a)for(int b=-3;b<=4;++b) {
        auto t=p.at(a,b);const int x=int(t[0]),y=int(t[1]);
        if(x/256!=zone.m_position[0] || y/256!=zone.m_position[1] || zone.roadParcel(x,y))return false;
        const auto c=streetAt(town,x,y);const WardPoint pt{c.u,c.v};
        // Revision 7 streets can run at any angle past the square-set yard; keep it off them.
        if(organic::active(town) && c.road)return false;
        if(c.wall || c.garden || c.plaza || c.channel || c.crossing || townPublicPlot(c.u,c.v) ||
           civicHallPlot(town,c.u,c.v) || wardReserved(town,pt) || tradingYard(town,c.u,c.v))return false;
        auto *f=w.getField(x,y,&zone);if(!f || !f->m_size)return false;
        int h=f->m_baseZ+f->m_size-1;
        const int surface=w.getBlock(x,y,h,&zone).blockType();
        if(surface!=BlockGrass && surface!=BlockSand && surface!=BlockGround && surface!=BlockRock)return false;
        if(a==-6 && b==-3)low=high=h;
        low=(std::min)(low,h);high=(std::max)(high,h);
        if(high-low>2 || h<4)return false;
    }
    for(const auto &o:zone.m_objects)
        if(std::abs(int(o.position[0])-p.x)<9 && std::abs(int(o.position[1])-p.y)<9 &&
           std::abs(int(o.position[2])-high)<10)return false;
    p.floor=high;return true;
}
void frame(World &w,Zone &z,const Pitch &p) {
    const Shop &shop=trades[p.kind];
    auto cell=[&](int a,int b,int h,Hue color,int type=BlockBuilding) {
        const auto pt=p.at(a,b);const int x=int(pt[0]),y=int(pt[1]);
        const int fleck=int(landHash(p.key,x/2,y+3*h)%9)-4;
        for(int k=0;k<3;++k)color[k]=static_cast<unsigned char>(int(color[k])+fleck);
        w.setBlock(x,y,p.floor+h,Block(color,static_cast<unsigned char>(type)),&z);
    };
    const Hue wood{103,77,54},stone{117,117,104};
    // Sloped work yard, open door on its street side. Keep a full-height
    // sheltered passage between the goods at the back and the working bench.
    for(int a=-6;a<=7;++a)for(int b=-3;b<=4;++b) {
        const auto pt=p.at(a,b);auto *f=w.getField(int(pt[0]),int(pt[1]),&z);
        const int h=f->m_baseZ+f->m_size-1;
        if(b>2 && (a< -3 || a>3))continue;
        for(int dz=h-p.floor;dz<=0;++dz)
            cell(a,b,dz,dz<0?stone:b<0?wood:Hue{149,135,111},dz<0?BlockRock:b<0?BlockBuilding:BlockGround);
    }
    for(int a=-2;a<=2;++a)for(int b=4;b<=13;++b) {
        const auto at=p.at(a,b);const int x=int(at[0]),y=int(at[1]);
        if(x/256!=z.m_position[0] || y/256!=z.m_position[1] || z.roadParcel(x,y))continue;
        const auto *f=w.getField(x,y,&z);const int h=f->m_baseZ+f->m_size-1;
        if(std::abs(h-p.floor)>2)continue;
        const int type=w.getBlock(x,y,h,&z).blockType();
        if(type==BlockGrass || type==BlockGround || type==BlockRock || type==BlockSand) {
            const bool verge=std::abs(a)==2 && landHash(p.key,x/3,y/2)%3!=0;
            cell(a,b,h-p.floor,verge?Hue{133,127,102}:Hue{161,145,117},verge?BlockGround:BlockRoad);
        }
    }
    for(int a:{-4,3})for(int b:{-2,1})for(int h=1;h<=5;++h)cell(a,b,h,wood);
    for(int a=-5;a<=4;++a)for(int b=-3;b<=2;++b) {
        bool roof=p.kind==Slate || p.kind==Caps || (p.kind==Timber && a<2) ||
                  (p.kind==Reeds && (a>-3 || b<0)) || (p.kind==Grain && a<1);
        if(roof)cell(a,b,5+(b<0?1:0)+(p.kind==Caps && b==-1?1:0),
                     p.kind==Reeds && (a+5)%4==0?shop.cloth:shop.roof);
    }
    for(int a=-3;a<=0;++a) {
        cell(a,-2,1,wood);cell(a,-2,2,shop.pile);
        if(p.kind==Reeds || p.kind==Caps)cell(a,-2,3,a%2?shop.cloth:shop.pile);
    }
    for(int a=-3;a<=-1;++a){cell(a,0,1,p.kind==Slate?stone:wood);}
    cell(-2,0,2,shop.pile);
    for(int a=4;a<=6;++a) {
        if(p.kind==Slate)for(int h=1;h<=1+(a==5);++h)cell(a,-2,h,shop.pile);
        if(p.kind==Reeds || p.kind==Grain)for(int h=1;h<=2+(a==5);++h)cell(a,-2,h,h==2?wood:shop.pile);
        if(p.kind==Timber || p.kind==Caps){cell(a,-2,1,wood);cell(a,-1,1,shop.pile);}
    }
}
class Work final:public Behavior {
    Pitch p;bool helper;int step=0,since=0,beat=0,rest=0;
public:
    Work(const Pitch &pitch,bool second):p(pitch),helper(second){}
    Behavior *clone()override{return new Work(p,helper);}
    bool Update(Creature *c,World *w,int ms,ServerUpdates *out)override {
        if(!out || w->m_client)return true;
        // 2.2.9: dressed once on the host (see attend); the entity writer sends the new looks.
        if(c->m_entityData.appearance.chestModel<0 && c->m_entityData.appearance.headModel<0)
            fillAppearance(c->m_entityData.race,c->m_entityData.appearance,nullptr);
        since+=ms;if(since<200)return true;const int elapsed=since;since=0;
        const int hour=w->m_time/MarketHour;
        const bool open=hour>=6 && hour<19;
        const bool wet=wardRaining(w->m_generationSeed,w->m_day,w->m_time,p.x,p.y);
        const Pos stations[]={p.at(5,1),p.at(1,1),p.at(1,-1),p.at(5,1)};
        auto &e=c->m_entityData;
        const Pos target=!open?p.at(helper?0:2,-1):helper?stations[step]:wet?p.at(-2,-1):p.at(-2,1);
        const auto d=plasma::Vector<3,float>(e.position-target);
        int hand=0;
        if(d[0]*d[0]+d[1]*d[1]>1.5f || std::abs(d[2])>2.5f) {
            if(e.currentAbility==AbilitySit)e.currentAbility=AbilityNone;
            int i=0,timer=0;WalkPathBehavior::advance(c,w,elapsed,&target,1,i,timer,1.1f);
            e.classType=ClassNone;rest=0;
        }else {
            e.acceleration={0,0,0};
            e.classType=!helper && open?ClassItemVendor:ClassNone;
            if(!open)e.currentAbility=AbilitySit;
            if(open && e.currentAbility==AbilitySit)e.currentAbility=AbilityNone;
            if(helper && open && (rest+=elapsed)>2200+int(p.key%2300)) {
                step=(step+1)%4;rest=0;c->clearPath();
            }
            if(!helper && open) {
                const int cadence=6700+int(p.key%2300),previous=beat;
                beat=(beat+elapsed)%cadence;
                const auto contact=p.at(-2,0);
                e.rotation[2]=float(std::atan2(double(e.position[0]-contact[0]),double(contact[1]-e.position[1]))*57.2957795);
                if(beat<1100)hand=4|(int(beat/220)<<4);
                if(previous<660 && beat>=660) {
                    ServerUpdates::SoundPacket hit;hit.sound=p.kind==Slate?SoundBlock:SoundCraft;
                    hit.position=contact;hit.position[2]+=1.f;hit.pitch=p.kind==Slate?.75f:1.12f;
                    hit.volume=p.kind==Grain?.16f:.28f;out->sounds.push_back(hit);
                    ServerUpdates::ParticlePacket chips;chips.position=contact;chips.position[2]+=Fixed(.9f);
                    chips.type=p.kind==Caps || p.kind==Reeds?ParticleLeaf:ParticleLitCube;
                    const auto &hue=trades[p.kind].pile;chips.color={hue[0]/255.f,hue[1]/255.f,hue[2]/255.f,1.f};
                    chips.acceleration={float(-p.dv*p.front)*.55f,float(p.du*p.front)*.55f,.65f};
                    chips.count=p.kind==Slate?3:2;chips.size=p.kind==Grain?.045f:.085f;chips.spread=.15f;
                    out->particles.push_back(chips);
                }
            }
        }
        e.questZone[2]=WorkTag|(p.kind<<8)|(helper?1:0)|(helper && open && (step==1 || step==2)?2:0)|hand;
        return true;
    }
};
void attend(World &w,Zone &zone,const TownPlan &town,const Pitch &p,int level) {
    const auto &shop=trades[p.kind];
    const char *names[]={"Aren","Kivi","Marli","Fara","Tam","Auri","Olo","Pela","Nim","Gara","Veli","Ila"};
    for(int i=0;i<2;++i) {
        auto *s=new Spawn;const bool open=w.m_time/MarketHour>=6 && w.m_time/MarketHour<19;
        const auto foot=open?p.at(i?5:-2,1):p.at(i?0:2,-1);
        s->position=foot;s->spawnRadius=MarketSpawnRadius;
        s->creatureId=0x5343000000000000LL | (static_cast<long long>(p.x)<<25) |
                       (static_cast<long long>(p.y)<<1) | i;
        const int forms[]={RaceHumanFemale,RaceFrogmanMale,RaceGoblinFemale,RaceDwarfMale,RaceElfFemale};
        s->race=forms[(p.key%5+i)%5];s->level=(std::max)(1,level);s->hostilityType=HostilityFriendlyNpc;
        const std::string name=std::string(names[((p.key>>9)%12+i*5)%12])+" "+(i?shop.mate:shop.master);
        s->setName(name.c_str());s->questZone={town.cx,town.cy,WorkTag|(p.kind<<8)|i};
        s->classType=!i && open?ClassItemVendor:ClassNone;
        // 2.2.9 (the player: "a lvl 1 Kivi Splitwood joiner ... looks invisible or a single block", and
        // "an invisible something walking around it"): fitCrossingWork runs after the zone's
        // looks-and-gear pass (WorldGeneration.cpp), so these two spawns kept Alpha's empty
        // Appearance (every model slot -1): the master drew as a bare unit block, the mate as
        // nothing but its shadow. Their race's looks are filled on the host when the creature
        // first acts (Work::Update; fillAppearance draws rand(), which zone generation must not
        // do here), and work clothes are set by hand (World::equip would draw rand() too).
        s->equipment.chest.category=ItemCategoryChest;s->equipment.chest.id=0;
        s->equipment.chest.material=ItemMaterialClothing;
        s->multipliers.damage=.1f;s->multipliers.attackSpeed=.3f;
        s->multipliers.armor=10.f;s->multipliers.resistance=10.f;
        if(!i){Item item;item.category=ItemCategoryMaterial;item.id=static_cast<unsigned char>(shop.item);
            item.material=p.kind==Slate?ItemMaterialIron:p.kind==Timber?ItemMaterialWood:0;
            item.level=4;s->inventory.add(item,0);
            // 2.2.5: a crossing trade sells its own raw goods only (it used to add two cooked
            // meals). Each adds the second material of its craft.
            item.level=1;
            switch(p.kind) {
            case Slate:item.id=MaterialItemCube;item.material=ItemMaterialIron;break;
            case Reeds:case Timber:item.id=MaterialItemFiber;item.material=ItemMaterialPlant;break;
            case Grain:item.id=MaterialItemOnionSlice;item.material=0;break;
            default:item.id=MaterialItemShimmerMushroom;item.material=0;break;
            }
            for(int n=0;n<2;++n)s->inventory.add(item,0);}
        s->m_behavior=new Work(p,i!=0);zone.m_spawns.push_back(s);
    }
}
}
const wchar_t *crossworkLine(int tag,bool goods) {
    if((tag&0xffff0000)!=CrossworkTag)return nullptr;
    const int k=(tag>>8)&255;if(k>=5)return nullptr;
    if(tag&1)return (tag&2)?L"This load goes under the canopy. Leave me room to turn.":
                             L"I fetch the next bundle from the open end of the yard.";
    // 2.2.8: what each yard actually sells (attend): its own goods and its craft's second material.
    const wchar_t *wares[]={L"Copper nuggets and iron cubes for the smith. Nothing cooked here.",
        L"Fresh water from the ford in flasks, and bound plant fibre.",
        L"Pumpkins for the kitchens, and onions off the same field.",
        L"Dried mushrooms, and shimmer caps when the racks are good.",
        L"Split logs for the carpenters, and plant fibre for binding."};
    const wchar_t *work[]={L"The dark courses under the eaves are split slate. We grade by the break.",
        L"We bind the cut reeds beneath the sloping awning before the rain can spoil them.",
        L"Look at the bound sheaves under the short roof. We sort them on the threshing floor.",
        L"I turn the caps on a shaded rack so they dry evenly.",
        L"The short boards near the road are already split. Long timber stays at the back."};
    return goods?wares[k]:work[k];
}
void fitCrossingWork(World &w,Zone &zone,const Region::Record &r) {
    if(!w.m_livingGeography || !w.m_hasMarketWard || r.kind!=Region::Record::SceneryCity)return;
    const TownPlan town=townPlan(r.seed,int(r.center[0]),int(r.center[1]),r.radius);
    if(std::abs(zone.m_position[0]*256+128-town.cx)>town.extent+140 ||
       std::abs(zone.m_position[1]*256+128-town.cy)>town.extent+140)return;
    const auto soil=landAt(w.m_generationSeed,town.cx,town.cy,w.m_compactSettlements,w.m_livingGeography).biome;
    // Each incoming road gets its own real shop and named pair if a complete, dry
    // street-edge plot survives. Vary the first offered side and offset by town and road.
    const auto oldSize=zone.m_spawns.size();
    if(organic::active(town)) {
        // Revision 7: one yard for each gate (each gate carries its own roads), on the gate's
        // main street 22-75 blocks in from the gate, set square to the street's main direction.
        const auto &n=organic::net(town);
        const auto &shape=organic::outline(town);
        auto world=[&](double u,double v,int &x,int &y){
            x=town.cx+int(std::lround(town.turn?v:u));y=town.cy+int(std::lround(town.turn?u:v));
        };
        // 2.2.8: one yard of each trade (a city or seat may keep a second at a gate in another
        // quarter). Every gate in a country used to get the same trade, so a town could have four
        // slaters. Decided from the plan alone, so each gate zone agrees.
        int count[5]={0,0,0,0,0},firstDistrict[5]={-1,-1,-1,-1,-1};
        const bool city=settlement::tierOf(town)>=settlement::CityTier;
        for(size_t g=0;g<n.gates.size() && g<shape.gates.size();++g) {
            const auto &gate=shape.gates[g];
            if(!gate.valid || n.gates[g].way<0)continue;
            {
                const int kind=crossings::kind(soil,landHash(town.key,int(g),423));
                const int district=organic::wayDistrict(town,n,n.gates[g].way);
                const bool allowed=count[kind]==0 || (city && count[kind]==1 && district!=firstDistrict[kind]);
                if(!allowed)continue;
                if(!count[kind]++)firstDistrict[kind]=district;
            }
            const auto &pts=n.ways[size_t(n.gates[g].way)].pts;
            int zx,zy;world(gate.u-gate.du*16,gate.v-gate.dv*16,zx,zy);
            if(zone.m_position[0]!=zx/256 || zone.m_position[1]!=zy/256)continue;
            // The street point nearest the gate, then back toward the square along the street.
            size_t at=0;float best=1e9f;
            for(size_t i=0;i<pts.size();++i){const float d=std::hypot(pts[i].u-gate.u,pts[i].v-gate.v);if(d<best){best=d;at=i;}}
            auto back=[&](double length,double &u,double &v,double &tu,double &tv) {
                double run=0;size_t i=at;
                while(i>0) {
                    const double step=std::hypot(double(pts[i].u-pts[i-1].u),double(pts[i].v-pts[i-1].v));
                    if(run+step>=length && step>0) {
                        const double t=(length-run)/step;
                        u=pts[i].u+(pts[i-1].u-pts[i].u)*t;v=pts[i].v+(pts[i-1].v-pts[i].v)*t;
                        tu=(pts[i].u-pts[i-1].u)/step;tv=(pts[i].v-pts[i-1].v)/step;
                        return true;
                    }
                    run+=step;--i;
                }
                return false;
            };
            const unsigned key=landHash(town.key,int(g),423);
            bool fitted=false;
            for(int k=0;k<12 && !fitted;++k) {
                double u,v,tu,tv;
                if(!back(22+int(key%12)+(k/2)*9,u,v,tu,tv))break;
                if(std::hypot(u,v)<34)break;
                const int side=((key+k)&1u)?1:-1,across=side*(15+int((key>>8)%3));
                const double wx=town.turn?tv:tu,wy=town.turn?tu:tv;
                const int du=std::fabs(wx)>=std::fabs(wy)?1:0,dv=1-du;
                int x,y,rx,ry;world(u-tv*across,v+tu*across,x,y);world(u,v,rx,ry);
                const int facing=((x-rx)*(-dv)+(y-ry)*du)>0?-1:1;
                crossings::Pitch pitch{x,y,du,dv,facing,0,crossings::kind(soil,key),key};
                if(!crossings::available(w,zone,pitch,town))continue;
                crossings::frame(w,zone,pitch);crossings::attend(w,zone,town,pitch,r.level);fitted=true;
            }
        }
    }
    for(int road=0;road<4 && !organic::active(town);++road) {
        const unsigned key=landHash(town.key,road,423);
        const int sign=road&1?1:-1,du=(road<2)!=town.turn?1:0,dv=1-du;
        bool fitted=false;
        for(int n=0;n<12 && !fitted;++n) {
            int along=sign*(town.extent-22-int(key%12)-(n/2)*9);
            if(std::abs(along)<34)continue;
            const int side=((key+n)&1u)?1:-1,across=side*(15+int((key>>8)%3));
            crossings::Pitch p{town.cx+du*along-dv*across,town.cy+dv*along+du*across,
                du,dv,-side,0,crossings::kind(soil,key),key};
            // Decide the winner in its own contiguous gate zone. Do not let a different
            // streamed neighbour produce a second auction on this same street.
            const int gx=town.cx+du*sign*(town.extent-38),gy=town.cy+dv*sign*(town.extent-38);
            if(zone.m_position[0]!=gx/256 || zone.m_position[1]!=gy/256)break;
            if(!crossings::available(w,zone,p,town))continue;
            crossings::frame(w,zone,p);crossings::attend(w,zone,town,p,r.level);fitted=true;
        }
    }
    const int added=int(zone.m_spawns.size()-oldSize);
    if(added) {
        std::rotate(zone.m_spawns.begin()+zone.m_baseSpawnCount,zone.m_spawns.begin()+oldSize,zone.m_spawns.end());
        zone.m_baseSpawnCount+=added;
    }
}
}
