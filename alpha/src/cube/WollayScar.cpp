#include "cube/Fieldcraft.h"
#include "cube/ScarWorks.h"
#include "cube/ScarStrata.h"
#include "cube/ScarMouth.h"
#include "cube/WollayLandGeneration.h"
#include "cube/WollayDifficulty.h"
#include <array>
#include "cube/ScarThreshold.h"
#include "cube/WollayScar.h"
#include "RealmLand.h"
#include "cube/RoadSurface.h"
#include "TowerArchitecture.h"
#include "cube/DepthEncounter.h"
#include "cube/DeepFloors.h"
#include "cube/CustomizationBench.h"
#include "cube/WollayResidents.h"
#include "cube/SettlementTier.h"
#include "cube/WalkPathBehavior.h"
#include "cube/WardFamilies.h"
#include "cube/CombatBehavior.h"
#include "cube/SequentialBehavior.h"
#include <vector>
#include "cube/Abyss.h"
#include "cube/LivingCompanions.h"
#include "cube/DropIdentity.h"
#include "cube/TownDepths.h"
#include "cube/CavernRelief.h"
#include "cube/CavernGuard.h"
#include "cube/TravelerIdentity.h"
#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include "cube/HitPacket.h"
#include "cube/ParticleIds.h"
#include "cube/ServerUpdates.h"
#include "cube/Interaction.h"
#include "cube/Spawn.h"
#include "cube/CreatureIds.h"
#include "cube/SoundIds.h"
#include "cube/RaceIds.h"
#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include "cube/BytesIO.h"
#include "cube/ItemIds.h"

namespace cube { namespace wollay {
namespace {
using Color=plasma::Vector<3,unsigned char>;
using Point=plasma::Vector<3,Fixed>;
using S=ScarStation;
using R=ScarReply;
bool belongs(const Zone &z,WardPoint p) { return p.u/256==z.m_position[0] && p.v/256==z.m_position[1]; }
Point at(WardPoint p,int z) { return {Fixed(p.u)+.5f,Fixed(p.v)+.5f,Fixed(z)}; }
void station(Zone &z,WardPoint p,int floor,S role,int sprite)
{
    if (!belongs(z,p)) return;
    Zone::Object o;
    o.type=sprite; o.position=at(p,floor+1); o.rotation=0;
    o.size={1.5f,1.5f,2.f}; o.unused38=ScarMark|int(role);
    z.m_objects.push_back(o);
}
int chamberBase(const Zone &zone)
{
    // Independent from depth. Every streamed chamber occupies at most 16 vertical levels.
    return zone.m_fields[128*256+128].m_groundZ-20;
}
void placeScarBlock(World &w,Zone &z,int x,int y,int h,const Block &block)
{
    w.setBlock(x,y,h,block,&z);
    // The general setter keeps old water. These carved pockets have their own dry stratigraphy.
    Field *field=w.getField(x,y,&z);
    if(field)field->getMutableBlock(h-field->m_baseZ)=block;
}
void voxel(World &w,Zone &z,int x,int y,int h,ScarBlock material,int layer)
{
    static const Color walls[]={{99,84,82},{107,90,130},{63,95,103},{84,78,74}};
    static const Color accents[]={{158,104,67},{110,155,166},{140,115,66},{181,100,65}};
    static const Color lights[]={{240,156,76},{157,206,230},{127,215,194},{239,121,54}};
    Color color=walls[layer];
    if (material==ScarBlock::Air) color={0,0,0};
    if (material==ScarBlock::Accent || material==ScarBlock::Gate) color=accents[layer];
    if (material==ScarBlock::Glow) color=lights[layer];
    if (material==ScarBlock::Vein) color=Color(150,133,102);
    if (material==ScarBlock::Foundation && (x/4+y/3)%3==0)
        for (int j=0;j<3;++j) color[j]=static_cast<unsigned char>(color[j]+13);
    Block block(color,static_cast<unsigned char>((material==ScarBlock::Air ? BlockAir : BlockBuilding) |
                                                 (1<<BlockFlagInterior)));
    placeScarBlock(w,z,x,y,h,block);
}
void chamber(World &w,Zone &z,const CrownPlan &p,int slot)
{
    WardPoint center{z.m_position[0]*256+128,z.m_position[1]*256+128};
    const auto f=scarFloor(p,slot);
    int base=chamberBase(z),phase=scarPhase(w.m_day,w.m_time);
    for (int x=-46;x<=46;++x) for (int y=-23;y<=23;++y) {
        // Allocate the lower shell once, before carving the dry interior.
        voxel(w,z,center.u+x,center.v+y,base,ScarBlock::Foundation,f.layer);
        for(int h=1;h<=f.height;++h)
            voxel(w,z,center.u+x,center.v+y,base+h,scarVoxel(f,x,y,h,phase),f.layer);
    }
    auto object=[&](int x,int y,S role,int model) { station(z,{center.u+x,center.v+y},base,role,model); };
    object(-38,-5,S::Exit,StaticObjectLever);
    object(-37,7,S::Back,StaticObjectStatue);
    object(40,0,S::Deeper,StaticObjectLever);
    object(-23,-18,S::Inscription,StaticObjectStoneTable);
    object(29,21,S::Hidden,StaticObjectOpenCrate);
    for (int x : {-38,-13,13,38}) for (int y : {-12,12}) {
        Zone::Plant lamp;
        lamp.position=at({center.u+x,center.v+y},base+5);
        lamp.type=PlantLantern02; lamp.rotation=0; lamp.scale=.08f;
        lamp.flags=1<<PlantFlagEmissive; lamp.daylight=255.f;
        lamp.color=f.layer==1 ? plasma::Vector<3,float>(.46f,.60f,.82f) :
                                plasma::Vector<3,float>(.71f,.45f,.26f);
        z.m_plants.push_back(lamp);
    }
    z.m_scarPhase=phase;
    auto enemy=[&](int x,int y,int race,const char *name,bool boss) {
        auto *s=new Spawn;
        s->position=at({center.u+x,center.v+y},base+1);
        s->race=race; s->level=1+(magnitude(slot)-1)%15;
        s->hostilityType=HostilityEnemy; s->rarity=boss?2:0;
        s->spawnRadius=86.f;
        if (boss) s->questZone={z.m_position[0],z.m_position[1],ScarBoss};
        s->setName(name);
        z.m_spawns.push_back(s);
    };
    constexpr int guard[]={RaceSkeleton,RaceCrab,RaceGolem,RaceSkeleton};
    enemy(-8,-10,guard[f.layer],"Silt Watcher",false);
    if (f.boss) {
        constexpr int races[]={RaceTroll,RaceGolem,RaceRuneGiant,RaceLich};
        const char *names[]={"Bell Warden","Glass Mason","Drowned Surveyor","Kiln Sovereign"};
        enemy(25,-8,races[f.layer],names[f.layer],true);
    }
}
const Color caveColors[][4]={
    {{73,65,94},{105,100,128},{89,147,172},{148,230,243}},
    {{78,68,53},{108,90,65},{153,108,58},{243,186,91}},
    {{50,67,81},{74,104,114},{75,141,146},{139,227,207}},
    {{58,71,57},{85,99,65},{86,128,76},{189,226,130}},
    {{76,54,58},{98,71,66},{158,88,57},{243,151,83}},
    {{52,52,71},{81,78,100},{108,105,149},{167,185,239}}
};
std::string scarClearKey(const Zone &z) {
    return "nova/scar/guardian/"+std::to_string(z.m_scarInstance?z.m_scarInstance:z.m_scarBasin);
}
void syncGuardian(World &w,Zone &z) {
    if(w.m_client || !z.m_scarBasin || z.m_scarGate==1 || z.m_scarGate==2) return;
    unsigned now=unsigned(w.getClock());
    if(z.m_scarRetry && now-z.m_scarRetry<1500u) return;
    z.m_scarRetry=now;
    const unsigned char done=1;
    if(z.m_scarGate==3) {
        if(w.m_database.write(scarClearKey(z),reinterpret_cast<const char*>(&done),1)) z.m_scarGate=2;
    } else {
        BytesIO data; bool exists=false;
        if(!w.m_database.readOptional(scarClearKey(z),data,exists)) return;
        if(!exists) { z.m_scarGate=1; return; }
        if(data.size()!=1) return;
        unsigned char saved=0;
        data.read(&saved,1);
        if(saved==1) z.m_scarGate=2;
    }
}
#include "AshArchiveRoom.inl"
// The visual works and their sound share the excavated native voxels. A cut,
// missing face or flooded cavity cannot emit an underground wooden knock.
void fitVoice(World &w,Zone &z,const caverns::ScarBasin &area,int centerX,int centerY) {
    const int ox=17+area.rock.offset,oy=-13+area.rock.bend;
    const auto &p=scar_strata::Fitting[area.district];
    int best=100000;
    z.m_scarVoiceFitted=false;z.m_scarVoiceNear=false;
    z.m_scarVoiceChecked=false;z.m_scarVoicePlayed=false;
    for(int y=oy+p[1]-7;y<=oy+p[1]+7;++y)for(int x=ox+p[0]-7;x<=ox+p[0]+7;++x) {
        const auto c=caverns::scarColumn(area,x,y);
        if(!c.open)continue;
        for(int h=(std::max)(1,p[2]-5);h<=(std::min)(20,p[2]+5);++h) {
            if(caverns::scarRelic(area,x,y,h)==caverns::Fixture::None)continue;
            const int ground=z.m_scarBed+c.ground;
            const int wx=centerX+x,wy=centerY+y;
            const auto &wall=w.getBlock(wx,wy,ground+h,&z);
            if(!wall.isSolid())continue;
            for(const auto &side : {WardPoint{-1,0},WardPoint{1,0},WardPoint{0,-1},WardPoint{0,1}}) {
                const int dx=x-ox-p[0],dy=y-oy-p[1],dh=h-p[2];
                int score=dx*dx+dy*dy+dh*dh;
                if(score>=best || w.getBlock(wx+side.u,wy+side.v,ground+h,&z).blockType()!=BlockAir)continue;
                best=score;
                z.m_scarVoiceFace={wx,wy,ground+h};
                z.m_scarVoiceAir={wx+side.u,wy+side.v,ground+h};
                z.m_scarVoiceFitted=true;
            }
        }
    }
}

#include "RealmVault.inl"
#include "ScarLift.inl"
// The groves, forests, ruins and tombs of an open (polish-revision) Scar floor.
Block scarPart(caverns::landscape::Part part,const Color *colors,int biome,unsigned hue) {
    using P=caverns::landscape::Part;
    Color c=colors[2];int type=BlockBuilding;
    switch(part) {
    case P::Rock:c=colors[0];type=BlockRock;break;
    case P::Crystal:c={136,123,166};type=BlockRock;break;
    case P::Glow:case P::Lamp:c=colors[3];type=13;break;
    case P::Wood:c={118,87,64};break;
    case P::Leaf:c={76,120,80};break;
    case P::LeafGlow:c={189,229,127};type=13;break;
    case P::Stalk:c={199,187,162};break;
    case P::CapRust:c={164,72,61};break;
    case P::CapOchre:c={186,137,72};break;
    case P::CapViolet:c={106,90,152};break;
    case P::Gill:c={229,205,146};break;
    case P::GillGlow:c=biome==4?Color(253,170,96):colors[3];type=13;break;
    case P::Iron:c={92,100,104};break;
    case P::Brass:c={169,138,75};break;
    case P::Stone:c=biome==5?Color(98,100,122):Color(120,118,124);break;
    case P::Bone:c={214,206,184};break;
    case P::Calcite:c={162,165,137};type=BlockRock;break;
    case P::Moss:c={86,128,76};break;
    default:break;
    }
    if(type!=13)for(int k=0;k<3;++k)c[k]=static_cast<unsigned char>(std::clamp(int(c[k])+int(hue%11u)-5,0,255));
    return Block(c,static_cast<unsigned char>(type|(1<<BlockFlagInterior)));
}
#include "AbyssVaults.inl"
void basin(World &w,Zone &z,const CrownPlan &crown,int slot) {
    const auto fault=scar_atlas::stratigraphy(crown.key,z.m_scarInstance);
    const unsigned rock=z.m_scarInstance?fault.terrain:crown.key;
    // New (polish-revision) worlds carve each floor as an open landscape.
    z.m_scarLandscape=w.m_livingGeography && w.m_marketTerritories>=7;
    const auto area=caverns::scar(rock,slot,z.m_scarLandscape);
    const auto depth=z.m_scarInstance?z.m_scarInstance:slot;
    const int guild=scarworks::index(depth,area.district);
    const int biome=guild>=0?scarworks::works[guild].habitat:area.rock.theme;
    // 2.2.39 the Abyss: below the Hush each layer turns the habitat's palette (AbyssVaults.inl).
    const auto vault=abyss_vaults::of(z,depth);
    Color colors[4];
    for(int k=0;k<4;++k) colors[k]=abyss::tint(caveColors[biome][k],vault.layer,depth);
    int centerX=z.m_position[0]*256+128, centerY=z.m_position[1]*256+128;
    // Sample all natural columns before carving. The roof has a bedrock cap
    // even beneath low riverbeds and previously hollow native terrain.
    int bed=z.m_fields[128*256+128].m_baseZ;
    for(int y=-89;y<=89;++y) for(int x=-105;x<=105;++x)
        bed=std::min(bed,z.m_fields[(128+y)*256+128+x].m_baseZ);
    bed-=42;
    if(const auto *r=w.getRecord(centerX/2048,centerY/2048)) {
        if(r->kind==Region::Record::SceneryCity && std::abs(centerX-int(r->center[0]))<176 &&
            std::abs(centerY-int(r->center[1]))<145)
            bed=std::min(bed,int(r->height)-caverns::pitch*16-50);
    }
    z.m_scarBasin=slot; z.m_scarBed=bed; z.m_scarBiome=biome; z.m_scarKey=rock;
    namespace land=caverns::landscape;
    const auto *open=area.rock.landscape?&land::grid(area.rock,true):nullptr;
    for(int y=-88;y<=88;++y) for(int x=-104;x<=104;++x) {
        const auto c=caverns::scarColumn(area,x,y);
        if(!c.open) {
            // The rock faces of the open country take the habitat's stone.
            if(open && !scar_gear::chamber(x,y)) {
                const auto span=land::span(*open,x,y);
                if(span.draw) {
                    Field &face=z.m_fields[(128+y)*256+128+x];
                    const int low=bed+span.low;
                    if(low<face.m_baseZ) {
                        const int old=face.m_baseZ;
                        face.resize(face.m_size+old-low,old-low);
                        std::fill(face.m_blocks,face.m_blocks+old-low,Block(colors[0],BlockRock|(1<<BlockFlagInterior)));
                    }
                    for(int h=span.low;h<=span.high;++h) {
                        const int i=bed+h-face.m_baseZ;
                        if(i<0 || i>=face.m_size)continue;
                        const unsigned grain=caverns::hash(area.rock.seed^0x7a11u,x/2+h*13,y/2);
                        const bool vein=((h+640)/3+int(caverns::hash(area.rock.seed,x/9,y/9)%3u))%5==0;
                        Color tint=vein?colors[2]:colors[0];
                        for(int k=0;k<3;++k)tint[k]=static_cast<unsigned char>(std::clamp(int(tint[k])+int(grain%11u)-5,0,255));
                        const bool shine=(biome==0 && grain%41u==0) || (biome==4 && grain%53u==0);
                        face.m_blocks[i]=shine?Block(colors[3],13|(1<<BlockFlagInterior)):
                                               Block(tint,BlockRock|(1<<BlockFlagInterior));
                    }
                }
            }
            continue;
        }
        if(z.m_scarInstance)z.m_scarCeiling=(std::max)(z.m_scarCeiling,c.roof);
        Field &field=z.m_fields[(128+y)*256+128+x];
        const auto rock=Block(colors[0],BlockRock|(1<<BlockFlagInterior));
        int old=field.m_baseZ;
        const auto span=open && !scar_gear::chamber(x,y)?land::span(*open,x,y):land::Span{};
        int low=bed+(span.draw?std::min(c.ground-1,span.low):c.ground-1);
        if(low<old) {
            field.resize(field.m_size+old-low,old-low);
            std::fill(field.m_blocks,field.m_blocks+old-low,rock);
        }
        field.m_blocks[bed+c.ground-field.m_baseZ]=Block(
            scar_strata::ground(area,c,x,y,colors[1],colors[0],colors[2]),BlockRock|(1<<BlockFlagInterior));
        if(guild>=0 && (scarworks::crest(guild,x+54,y-45) || scarworks::crest(guild,x-78,y+7))) {
            const auto &tint=scarworks::works[guild].color;
            field.m_blocks[bed+c.ground-field.m_baseZ]=Block({tint[0],tint[1],tint[2]},BlockBuilding|(1<<BlockFlagInterior));
        }
        auto growth=caverns::growth(area.rock,x/2,y/2);
        const auto river=open?underway::Reach{}:underway::oldRiver(area.rock.seed,area.district,x,y);
        const bool winding=scar_gear::chamber(x,y);
        const auto high=scar_gear::shelf(area.northern,x,y);
        if((river.ground.open && river.street<4) || high.tread || winding || open)growth.enabled=false;
        // Open country: themed cliff and vault faces, and a cave light that
        // gathers round the lit landmarks.
        land::Glow glow;
        if(span.draw) {
            glow=land::glowNear(*open,x,y);
            auto paint=[&](int h) {
                const int i=bed+h-field.m_baseZ;
                if(i<0 || i>=field.m_size)return;
                const unsigned grain=caverns::hash(area.rock.seed^0x7a11u,x/2+h*13,y/2);
                const bool vein=((h+640)/3+int(caverns::hash(area.rock.seed,x/9,y/9)%3u))%5==0;
                Color tint=vein?colors[2]:colors[0];
                for(int k=0;k<3;++k)tint[k]=static_cast<unsigned char>(std::clamp(int(tint[k])+int(grain%11u)-5,0,255));
                field.m_blocks[i]=Block(tint,BlockRock|(1<<BlockFlagInterior));
            };
            for(int h=span.floorBelow;h<c.ground;++h)paint(h);
            for(int h=c.roof;h<=span.roofAbove;++h)paint(h);
        }
        for(int h=c.ground+1;h<c.roof;++h) {
            const int pool=glow.value-4*std::abs(h-glow.z);
            Block b({static_cast<unsigned char>(open?std::min(232,124+std::max(0,pool)):107),0,0},BlockAir|(1<<BlockFlagInterior));
            if(h<=c.water) b=Block({73,132,150},BlockWater|(1<<BlockFlagInterior)|(1<<BlockFlagUnderwater));
            auto feature=caverns::scarRelic(area,x,y,h-c.ground);
            if(feature==caverns::Fixture::None) feature=caverns::fixture(area.rock.theme,growth,h-c.ground);
            if(feature!=caverns::Fixture::None) {
                Color color=colors[2];
                if(feature==caverns::Fixture::Wood) color={118,87,64};
                if(feature==caverns::Fixture::Leaf) color={76,120,80};
                if(feature==caverns::Fixture::Cap) color={173,97,92};
                if(feature==caverns::Fixture::Glow) color=colors[3];
                b=Block(color,(feature==caverns::Fixture::Glow ? 13 : BlockBuilding)|(1<<BlockFlagInterior));
            }
            if(open && feature==caverns::Fixture::None && !winding) {
                const auto part=land::piece(*open,x,y,h);
                if(part!=land::Part::None) b=scarPart(part,colors,biome,caverns::hash(area.rock.seed,x/3+h,y/3));
            }
            if(river.ground.open) {
                const auto piece=underway::remnant(area.rock.seed,area.district,x,y,h-c.ground,river.street);
                if(piece!=underway::Empty) {
                    Color tint=colors[2];
                    switch(piece) {
                    case underway::Timber:tint={117,86,61};break;
                    case underway::Calcite:tint={165,166,139};break;
                    case underway::Quartz:tint={132,132,174};break;
                    case underway::Moss:tint={82,119,75};break;
                    case underway::Ember:tint={216,112,66};break;
                    case underway::Copper:tint={151,116,73};break;
                    case underway::Slate:tint={82,87,107};break;
                    case underway::Clay:tint={117,82,67};break;
                    case underway::Silt:tint={84,111,109};break;
                    default:break;
                    }
                    b=Block(tint,BlockBuilding|(1<<BlockFlagInterior));
                }
            }
            if(winding) {
                auto piece=scar_gear::frame(x,y,h-c.ground);
                if(piece==scar_gear::Air)piece=scar_gear::moving(x,y,h-c.ground,0);
                if(piece!=scar_gear::Air)b=liftMaterial(piece,area.district,x,y,h-c.ground);
            }
            field.m_blocks[bed+h-field.m_baseZ]=b;
        }
        if(vault.layer>=5) abyss_vaults::ceiling(field,bed,c,x,y,area.rock.seed);
    }
    // 2.2.39: the Wrong Vaults hang their towers from the roof; the False Sky adds stairs into it; the
    // Unmade floats its stones (AbyssVaults.inl).
    if(vault.layer>=4) abyss_vaults::spires(z,area,bed,colors,area.rock.seed);
    if(vault.layer>=5) abyss_vaults::stairs(z,area,bed,colors,area.rock.seed);
    if(vault.layer>=6) abyss_vaults::drift(z,area,bed,colors,area.rock.seed);
    fitVoice(w,z,area,centerX,centerY);
    auto floorAt=[&](int x,int y) {
        if(vaultDoor(z) && x>=61 && x<=80 && std::abs(y)<=15)x=84,y=0;
        return bed+caverns::scarColumn(area,x,y).ground;
    };
    auto device=[&](int x,int y,S kind,int model) {
        station(z,{centerX+x,centerY+y},floorAt(x,y),kind,model);
    };
    device(-76,42,S::Exit,StaticObjectLever); device(-65,35,S::Back,StaticObjectStatue);
    if(vaultDoor(z)) {
        carveSanctum(z,area,colors);
        station(z,{centerX+realms::PortalX,centerY},floorAt(84,0),S(realms::Crossing),StaticObjectLever);
        z.m_objects.back().size={.01f,.01f,.01f};
    } else device(84,0,S::Deeper,StaticObjectLever);
    device(-54,51,S::Inscription,StaticObjectStoneTable);
    device(54,48,S::Hidden,StaticObjectOpenCrate);
    const int ruinX=17+area.rock.offset,ruinY=-13+area.rock.bend;
    const WardPoint sites[]={{-76,44},{-55,48},{76,3},{ruinX-13,ruinY},{ruinX+13,ruinY+2},
        {-40-int(area.rock.seed%12),-67},{40+int((area.rock.seed>>9)%12),-73},
        {scar_gear::gateX-1,-4},{area.northern[3].place.x,area.northern[3].place.y}};
    z.m_scarWickCount=0;
    for(int i=0;i<int(sizeof(sites)/sizeof(*sites));++i) {
        // 2.2.39 the Abyss: past the Lampless Reach the crews hung no lamps out on the far north shelves.
        if(vault.layer>=2 && (i==5 || i==6)) continue;
        int x=sites[i].u,y=sites[i].v,ledge=0;
        // The two salvaged lights prefer an existing ruin ledge. A dry shelf
        // beside the ruin takes the lamp if the old arches end in open water.
        bool grounded=false;
        for(int radius=0;radius<=(i<3?0:9) && !grounded;++radius) {
            for(int dy=-radius;dy<=radius && !grounded;++dy)for(int dx=-radius;dx<=radius;++dx) {
                if(std::max(std::abs(dx),std::abs(dy))!=radius)continue;
                const int sx=sites[i].u+dx,sy=sites[i].v+dy;
                const auto c=caverns::scarColumn(area,sx,sy);
                if(!c.open || c.ground<c.water)continue;
                const Field &field=z.m_fields[(128+sy)*256+128+sx];
                for(int h=(i<3?0:std::min(9,c.roof-c.ground-4));h>=0;--h) {
                    const int index=bed+c.ground+h-field.m_baseZ;
                    if(index<0 || index+3>=field.m_size || !field.m_blocks[index].isSolid() ||
                       field.m_blocks[index+1].blockType()!=BlockAir || field.m_blocks[index+2].blockType()!=BlockAir ||
                       field.m_blocks[index+3].blockType()!=BlockAir)continue;
                    x=sx;y=sy;ledge=c.ground+h+1;grounded=true;break;
                }
                if(grounded)break;
            }
        }
        if(!grounded)continue;
        Zone::Plant lamp;
        lamp.position=at({centerX+x,centerY+y},bed+ledge);
        lamp.type=PlantLantern02;lamp.rotation=(i*90+area.district*45)%360;lamp.scale=.105f;
        lamp.flags=(1<<PlantFlagEmissive)|(1<<PlantFlagUndergroundLamp);lamp.daylight=255.f;
        lamp.color=(i<3 || i==7)?plasma::Vector<3,float>(.91f,.68f,.39f):
            plasma::Vector<3,float>(colors[3][0]/255.f,colors[3][1]/255.f,colors[3][2]/255.f);
        z.m_plants.push_back(lamp);
        z.m_scarWicks[z.m_scarWickCount++]={x,y,ledge+1};
    }
    // The Scar opens below the Crown, whose own country already rolls about
    // level 22. Floor 1 starts at that country's level (never below the
    // level-22 wicket) and every floor adds one, so the descent is never
    // softer than the road that led to it.
    const int scarBase=(std::max)(21,encounterLevel(w.m_generationSeed,crown.cx,crown.cy,0,false,true)-1);
    auto enemy=[&](int x,int y,int race,const char *name,bool boss) {
        // A golem's full shoulder must clear the lintel, even when its
        // old stand was directly under the arch or beside a lamp pier.
        if(boss && vaultDoor(z)) {
            x=std::clamp(x,67,74);
            y=std::clamp(y,-3,3);
        }
        auto *spawn=new Spawn;
        spawn->position=at({centerX+x,centerY+y},floorAt(x,y)+1);
        spawn->hostilityType=HostilityEnemy; spawn->race=race;
        // Deep atlas recipes (slot 30001+) are layouts, not floor numbers; their
        // pressure comes from scarBudget. The shown level stops at three digits.
        spawn->level=(std::min)(999,scarBase+(slot>30000?999:slot)); spawn->rarity=boss?2:0;
        spawn->spawnRadius=boss?48.f:57.f;
        const int member=boss && guild>=0?scarworks::tag(guild,biome):biome;
        spawn->questZone={slot,member,boss?ScarGuardian:ScarDenizen};
        spawn->setName(name);
        if(!boss) fieldcraft::identify(*spawn,rarity::pickSpecies(biome,caverns::hash(area.rock.seed,x,y)));
        z.m_spawns.push_back(spawn);
    };
    constexpr int guards[]={RaceRockling,RaceInsectGuard,RaceCrab,RacePlantCreature,RaceFireBeetle,RaceFrightener};
    constexpr int escorts[]={RaceBarkBeetle,RaceSkeleton,RaceSpitter,RaceLeafRunner,RaceImp,RaceBat};
    constexpr int bosses[]={RaceGolem,RaceMinotaur,RaceSeaCrab,RaceDevourer,RaceEmberGolem,RaceLich};
    const char *names[]={"Choirmaster of Glass","Brass Seneschal","Brine Matriarch","Keeper of the Bough","The Ash Bellows","Lamplighter Revenant"};
    const int groups=7+std::min(8,(slot-1)/8);
    for(int i=0;i<groups;++i) for(int probe=0;probe<64;++probe) {
        unsigned roll=caverns::hash(z.m_scarInstance?fault.habitat:area.rock.seed,i,probe);
        int x=int(roll%146)-66,y=int((roll>>10)%129)-64;
        auto c=caverns::scarColumn(area,x,y);
        if(vaultDoor(z) && x>=58 && std::abs(y)<=18)continue;
        if(!c.open || c.ground<c.water || caverns::station(x/2,y/2) || x*x+(y-42)*(y-42)<145) continue;
        const auto &field=z.m_fields[(128+y)*256+128+x];
        int h=bed+c.ground+1-field.m_baseZ;
        if(field.m_blocks[h].isSolid() || field.m_blocks[h+1].isSolid()) continue;
        enemy(x,y,i%3?guards[biome]:escorts[biome],i%3?"Deep Sentinel":"Scar Stalker",false);
        // Move one enrolled animal onto the upper bench while preserving its
        // original species, ordinal and saved respawn slot.
        if(i==groups-1){
            auto &walker=*z.m_spawns.back();
            const auto top=area.northern[2+int((roll>>5)%2)].place;
            for(int step=0;step<9;++step){
                const int sx=top.x+step%3-1,sy=top.y+step/3-1;
                const auto bench=caverns::scarColumn(area,sx,sy);
                const auto &tiles=z.m_fields[(128+sy)*256+128+sx];
                const int shoe=bed+bench.ground-tiles.m_baseZ;
                if(!bench.open || bench.water>bench.ground || shoe<0 || shoe+3>=tiles.m_size)continue;
                if(!tiles.m_blocks[shoe].isSolid() || tiles.m_blocks[shoe+1].isSolid() ||
                   tiles.m_blocks[shoe+2].isSolid() || tiles.m_blocks[shoe+3].isSolid())continue;
                walker.position=at({centerX+sx,centerY+sy},bed+bench.ground+1);
                break;
            }
        }
        break;
    }
    if(guild>=0) {
        const bool grandfather=guild==9 && depth%300==0;
        enemy(78,0,grandfather?RaceRuneGiant:scarworks::works[guild].race,
              grandfather?"Cairn Colossus":scarworks::works[guild].name,true);
    } else {
        // Nine floors in ten have a habitat guardian. Six names over ninety
        // floors read as the same boss again, so each habitat keeps a small
        // roster of its own keepers, chosen once per floor from its rock seed.
        struct Keeper { int race; const char *name; };
        static constexpr Keeper roster[6][3]={
            {{RaceSnowGolem,"The Facet Warden"},{RaceCyclops,"One-Eyed Lapidary"},{RaceTroll,"Quartzback Troll"}},
            {{RaceGolem,"Gearbound Custodian"},{RaceOgre,"The Rivet Foreman"},{RaceCyclops,"Furnace-Eye"}},
            {{RaceDevourer,"The Undertow"},{RaceOgre,"Drowned Ferrier"},{RaceTroll,"Silt Troll"}},
            {{RaceTroll,"Mossjaw"},{RaceWerewolf,"The Rootbound Hound"},{RaceMinotaur,"Thornhorn"}},
            {{RaceCyclops,"Cinder-Eye"},{RaceOgre,"The Slag Warden"},{RaceMinotaur,"Kiln Bull"}},
            {{RaceVampire,"The Pale Steward"},{RaceUndeadMale,"Ossuary Keeper"},{RaceWerewolf,"Midnight Hound"}}};
        const unsigned pick=caverns::hash(area.rock.seed,int(depth),0x6b65)%4u;
        // The keeper holds a different stand of the eastern bay on each floor,
        // so the walk from the lift does not end at the same point every time.
        constexpr int stands[][2]={{78,0},{72,12},{72,-12},{64,6},{64,-6}};
        int gx=78,gy=0;
        const unsigned first=caverns::hash(area.rock.seed,int(depth),0x7374)%5u;
        for(unsigned k=0;k<5;++k) {
            const auto &s=stands[(first+k)%5u];
            const auto c=caverns::scarColumn(area,s[0],s[1]);
            if(!c.open || c.ground<c.water || caverns::station(s[0]/2,s[1]/2))continue;
            gx=s[0];gy=s[1];break;
        }
        if(pick==0 || biome<0 || biome>=6) enemy(gx,gy,bosses[biome],names[biome],true);
        else enemy(gx,gy,roster[biome][pick-1].race,roster[biome][pick-1].name,true);
    }
    // 2.2.39 the Abyss (Abyss.h): a sealed rest shrine, or a lift crew's supply cache, on a rare landing
    // below the Hush. Append it after all existing stations so old atlas pages retain their indices.
    if(vault.on && depth>=abyss::Start) {
        constexpr int wickRoom=int(sizeof(z.m_scarWicks)/sizeof(*z.m_scarWicks));
        int sx=0,sy=0;
        if(abyss::shrine(crown.key,depth) && abyss_vaults::find(z,area,bed,area.rock.seed,0x53485249,sx,sy)) {
            abyss_vaults::shrineStones(z,area,bed,sx,sy);
            device(sx,sy,S::Shrine,StaticObjectRuneStone);
            if(z.m_scarWickCount<wickRoom) z.m_scarWicks[z.m_scarWickCount++]={sx,sy,caverns::scarColumn(area,sx,sy).ground+3};
        } else if(abyss::cache(crown.key,depth) && abyss_vaults::find(z,area,bed,area.rock.seed,0x43414348,sx,sy)) {
            device(sx,sy,S::Cache,StaticObjectSack);
            Zone::Plant lamp;
            lamp.position=at({centerX+sx+1,centerY+sy},floorAt(sx+1,sy)+1);
            lamp.type=PlantLantern02;lamp.rotation=float(area.rock.seed%360u);lamp.scale=.09f;
            lamp.flags=(1<<PlantFlagEmissive)|(1<<PlantFlagUndergroundLamp);lamp.daylight=255.f;
            lamp.color=plasma::Vector<3,float>(.86f,.62f,.34f);
            z.m_plants.push_back(lamp);
            if(z.m_scarWickCount<wickRoom) z.m_scarWicks[z.m_scarWickCount++]={sx+1,sy,caverns::scarColumn(area,sx,sy).ground+2};
        }
    }
    syncGuardian(w,z);
}
WardPoint mouthAt(const CrownPlan &p,bool living) { return living ? crownWorld(p,0,0) : scarMouth(p); }
void brokenStreet(World &w,Zone &z,const CrownPlan &p,WardPoint mouth)
{
    using Surface=scar_mouth::Surface;
    const int bx=z.m_position[0]*256,by=z.m_position[1]*256,r=scar_mouth::Radius;
    const int left=(std::max)(bx,mouth.u-r),right=(std::min)(bx+255,mouth.u+r);
    const int bottom=(std::max)(by,mouth.v-r),top=(std::min)(by+255,mouth.v+r);
    if(left>right || bottom>top)return;
    for(int y=bottom;y<=top;++y)for(int x=left;x<=right;++x){
        const auto cut=scar_mouth::column(x-mouth.u,y-mouth.v,crownLocal(p,x,y));
        if(cut.surface==Surface::Street)continue;
        const int grade=crownGrade(p,x,y);
        for(int zed=grade;zed>grade-cut.depth;--zed)
            placeScarBlock(w,z,x,y,zed,Block(Color(0,0,0),BlockAir));
        const unsigned grain=landHash(p.key,x,y);
        for(int seam=0;seam<=2;++seam){
            Color c;
            if(seam==0) {
                switch(cut.surface){
                case Surface::Schist:c=Color(94,91,85);break;
                case Surface::Split:c=Color(86,73,69);break;
                case Surface::Bed:c=Color(55,55,62);break;
                case Surface::Timber:c=Color(107,77,54);break;
                case Surface::Bronze:c=Color(154,108,69);break;
                case Surface::Bolt:c=Color(133,135,128);break;
                default:continue;
                }
            } else if((cut.depth+seam)%3==1) c=Color(81,72,71);
            else if((cut.depth+seam)%3==2) c=Color(113,84,68);
            else c=Color(63,64,68);
            const int tint=(cut.surface==Surface::Timber && !seam)?
                (x%3==0?-10:3):int((grain>>(seam*3))&7)-3;
            for(int channel=0;channel<3;++channel)c[channel]=static_cast<unsigned char>(int(c[channel])+tint);
            placeScarBlock(w,z,x,y,grade-cut.depth-seam,Block(c,BlockBuilding));
        }
    }
}
#include "SpireRoof.inl"
void surface(World &w,Zone &z,const CrownPlan &p)
{
    auto mouth=mouthAt(p,w.m_livingGeography);
    const int bx=z.m_position[0]*256,by=z.m_position[1]*256;
    if (mouth.u>=bx-18 && mouth.u<bx+274 && mouth.v>=by-18 && mouth.v<by+274) {
        for(int dx=-14;dx<=14;++dx) for(int dy=-7;dy<=7;++dy) {
            WardPoint q{mouth.u+dx,mouth.v+dy};
            if (!belongs(z,q)) continue;
            int depth=nearer(7-magnitude(dy),14-magnitude(dx));
            int grade=crownGrade(p,q.u,q.v);
            for(int h=grade-depth+1;h<=grade;++h) voxel(w,z,q.u,q.v,h,ScarBlock::Air,0);
            voxel(w,z,q.u,q.v,grade-depth,depth==6?ScarBlock::Glow:ScarBlock::Wall,0);
        }
        if(w.m_livingGeography) {
            // Two open winding bents are visible from the alleys and from the roofs.
            // The drum and crosspiece sit off the lever axis. The four treads across
            // the centre and the public register on the east retain their clear access.
            for(int dx=-10;dx<=10;++dx)for(int dy=-6;dy<=6;++dy) {
                int x=mouth.u+dx,y=mouth.v+dy;
                if(!belongs(z,{x,y}))continue;
                int grade=crownGrade(p,x,y);
                int tread=grade-nearer(7-magnitude(dy),14-magnitude(dx));
                if(std::abs(dx)<=2 && std::abs(dy)>1 && std::abs(dy)%2==0)
                    placeScarBlock(w,z,x,y,tread,Block(Color(151,122,78),BlockRoad));
                if(std::abs(dx)==7 && std::abs(dy)<=4) {
                    int span=std::abs(dy);
                    for(int h=tread+1;h<=grade+6;++h) {
                        const bool upright=span==4;
                        const bool knee=h>=grade+3 && span>=grade+6-h;
                        if(!upright && !knee)continue;
                        bool iron=h==tread+1 || h==grade+2 || h==grade+6;
                        bool lamp=h==grade+4 && span==4;
                        placeScarBlock(w,z,x,y,h,Block(lamp?Color(231,166,76):iron?Color(114,117,114):Color(104,76,55),
                                                   lamp?13:BlockBuilding));
                    }
                }
                if(std::abs(dy)==4 && std::abs(dx)<7)
                    placeScarBlock(w,z,x,y,grade+6,Block(Color(103,80,59),BlockBuilding));
                int ax=dx+7,az=grade+5;
                if(dy==-5 && std::abs(ax)<=2)for(int h=az-2;h<=az+2;++h) {
                    int r=ax*ax+(h-az)*(h-az);
                    if((r>=2 && r<=5) || r==0)placeScarBlock(w,z,x,y,h,Block(Color(155,123,78),BlockBuilding));
                }
            }
        }
        station(z,mouth,crownGrade(p,mouth.u,mouth.v)-7,S::Mouth,StaticObjectLever);
        WardPoint ledger{mouth.u+11,mouth.v};
        station(z,ledger,crownGrade(p,ledger.u,ledger.v)-3,S::Record,StaticObjectStoneTable);
    }
    if (w.m_livingGeography) {
        brokenStreet(w,z,p,mouth);
        roofTheWindingCourt(w,z,p,mouth);
        // The expedition exchange occupies the open-front house beside the west spire.
        struct Desk { int x,y; S kind; int model; };
        for (auto d : {Desk{-50,23,S::SurveyOrder,StaticObjectDesktop},
                       Desk{-40,23,S::FreightOrder,StaticObjectOpenCrate},
                       Desk{-50,29,S::GuardOrder,StaticObjectStoneTable},
                       Desk{-40,29,S::RopeOrder,StaticObjectBarrel}}) {
            auto q=crownWorld(p,d.x,d.y);
            station(z,q,crownGrade(p,q.u,q.v),d.kind,d.model);
        }
    }
    auto door=archiveDoor(p);
    station(z,door,crownGrade(p,door.u,door.v),S::Seal,StaticObjectGate);
    auto leaf=crownWorld(p,ForgottenFork+ForgottenLength-7,forgottenV(ForgottenLength)+ForgottenInnSetback-4);
    auto bell=crownWorld(p,ForgottenFork+ForgottenLength+5,forgottenV(ForgottenLength)+ForgottenInnSetback-6);
    station(z,leaf,crownGrade(p,leaf.u,leaf.v),S::Leaf,StaticObjectStoneTable);
    station(z,bell,crownGrade(p,bell.u,bell.v),S::Bell,StaticObjectLever);
    if(w.m_livingGeography) {
        auto desk=crownWorld(p,ForgottenFork+ForgottenLength-4,forgottenV(ForgottenLength)+ForgottenInnSetback+5);
        station(z,desk,crownGrade(p,desk.u,desk.v),S::ReadingRoom,StaticObjectDesktop);
    }
}
bool defeated(World &world,const Zone &zone)
{
    if(zone.m_scarBasin) return zone.m_scarGate==2;
    for (const auto *s:zone.m_spawns) if (s && s->questZone[2]==ScarBoss) {
        auto *guard=world.creatureByID(s->creatureId);
        if (guard) return guard->m_entityData.hp<=0;
        return s->respawnTimeRemaining>0;
    }
    return true;
}
#include "ScarAtlasIO.inl"
bool landing(World &w,const CrownPlan &p,int64_t room,bool archive,Point &dest,Creature *traveler=nullptr,bool *pending=nullptr)
{
    WardPoint zone;
    S marker;
    if (room>ScarSlots && w.m_livingGeography) {
        if(!deepPosition(w,p,room,zone))return false;
        marker=S::Exit;
    } else if(room) { zone=scarZoneAt(p,scarSlot(room)); marker=S::Exit; }
    else {
        auto surfaceSite=archive?archiveDoor(p):mouthAt(p,w.m_livingGeography);
        zone={surfaceSite.u/256,surfaceSite.v/256}; marker=archive?S::Seal:S::Mouth;
    }
    Zone *loaded=w.zone(zone.u,zone.v);
    // 2.2.17 (freezes): a lift's destination is made by the zone generation thread (pending); the old
    // callers without it (revival, a resumed login) still generate it here.
    if (!loaded && pending) { w.wantZone(zone.u,zone.v); *pending=true; return false; }
    if (!loaded) { w.generateZone(zone.u,zone.v); loaded=w.zone(zone.u,zone.v); }
    if (!loaded || (room>ScarSlots && w.m_livingGeography && (!loaded->m_scarPageLoaded || loaded->m_scarInstance!=room))) return false;
    for (const auto &o:loaded->m_objects) if (o.unused38==(ScarMark|int(marker))) {
        if(traveler)return scar_threshold::landing(w,o,*traveler,room?3:-2,dest,pending);
        dest=o.position; dest[0]+=Fixed(room?3:-2); dest[2]+=Fixed(3);
        return true;
    }
    return false;
}
}
#include "RealmWorld.inl"
namespace realms {
bool moor(World &w,int f,bool gate,Point &dest,Creature &traveler,bool &pending) {
    if(f<1 || f>Count || centre(f).x<0)return false;
    const auto end=Plan(w.m_generationSeed,f).site(gate?4:0,2);
    auto *place=w.zone(end.x,end.y);
    if(!place) {
        w.wantZone(end.x,end.y);
        pending=true;
        return false;
    }
    for(const auto &o:place->m_objects)if(o.unused38==(ScarMark|(gate?Gate:Home)))
        return scar_threshold::landing(w,o,traveler,3,dest,&pending);
    return false;
}
}

#include "ScarDepths.inl"
#include "AbyssRules.inl" // 2.2.39 the Abyss: the weight, the shrines, the caches, the falls (Abyss.h)
bool reviveOnLanding(World &w,const Zone &zone,Point &position)
{
    const auto crown=crownPlan(w.m_generationSeed,true);
    Point entry;
    if (!zone.m_scarBasin || !landing(w,crown,zone.m_scarInstance?zone.m_scarInstance:zone.m_scarBasin,zone.m_scarBasin<0,entry)) return false;
    Zone *floor=w.zone(zone.m_position[0],zone.m_position[1]);
    if (!floor) return false;
    // Check the actual threshold after the floor, furnishings and shutters have been built.
    for (int radius=0;radius<=3;++radius) {
        for (int dx=-radius;dx<=radius;++dx) for (int dy=-radius;dy<=radius;++dy) {
            if (std::max(std::abs(dx),std::abs(dy))!=radius) continue;
            const int x=int(entry[0])+dx,y=int(entry[1])+dy;
            for (int z=int(entry[2])+1;z>=int(entry[2])-8;--z) {
                if (!w.getBlock(x,y,z,floor).isSolid()) continue;
                if (w.getBlock(x,y,z+1,floor).blockType()!=BlockAir ||
                    w.getBlock(x,y,z+2,floor).blockType()!=BlockAir ||
                    w.getBlock(x,y,z+3,floor).blockType()!=BlockAir) continue;
                position={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(z+2)+.125f};
                return true;
            }
        }
    }
    return false;
}

bool restoreAbsoluteScar(World &w,Database &characters,int characterSlot,Point &position) {
    if(!w.m_livingGeography || characterSlot<0)return false;
    const auto crown=crownPlan(w.m_generationSeed,true);const auto base=scarZoneAt(crown,1);
    const int x=int(position[0])/256,y=int(position[1])/256;
    const int berth=scar_atlas::berthAt(base.u,base.v,x,y),oldSlot=scarZoneSlot(crown,x,y,true);
    if(berth<0 && oldSlot<=0)return false;
    BytesIO owner;bool found=false;
    if(!characters.readOptional("nova/wollay-home/owner/"+std::to_string(characterSlot),owner,found) ||
       !found || owner.size()!=16)return false;
    const auto path=traveler::key("nova/living-world/scar/",reinterpret_cast<unsigned char*>(owner.data()));
    ScarLedger book;
    if(!traveler::load(w.m_database,path,book) || book.active<=ScarSlots)return false;
    if(berth<0) {
        if(oldSlot!=scarSlot(book.active))return false;
        if(!w.zone(x,y))w.generateZone(x,y);
        if(town_depths::canChartSurface(w,position))return false;
    }
    WardPoint target;
    if(!deepPosition(w,crown,book.active,target) || (x==target.u && y==target.v))return false;
    return landing(w,crown,book.active,false,position);
}

bool restoreFloodedScarStatue(World &w,Database &characters,int characterSlot,Point &position)
{
    if (!w.m_livingGeography || characterSlot<0 || int(position[2])>=0) return false;
    const int zx=int(position[0])/BlocksPerZone,zy=int(position[1])/BlocksPerZone;
    const int slot=scarZoneSlot(crownPlan(w.m_generationSeed,true),zx,zy,true);
    if (!slot) return false;
    BytesIO owner,record;
    bool found=false;
    if (!characters.readOptional("nova/wollay-home/owner/"+std::to_string(characterSlot),owner,found) ||
        !found || owner.size()!=16) return false;
    const auto key=traveler::key("nova/living-world/scar/",reinterpret_cast<const unsigned char *>(owner.data()));
    ScarLedger ledger;
    if (key.empty() || !w.m_database.readOptional(key,record,found) || !found ||
        record.size()!=sizeof(ledger)) return false;
    record.read(&ledger,sizeof(ledger));
    if (!validScarLedger(ledger) || scarSlot(ledger.active)!=slot) return false;
    Zone *zone=w.zone(zx,zy);
    if (!zone) { w.generateZone(zx,zy); zone=w.zone(zx,zy); }
    if (!zone || zone->m_scarBasin!=slot || !town_depths::canChartSurface(w,position) ||
        w.getBlock(position[0],position[1],position[2],zone).blockType()!=BlockWater) return false;
    // A pre-fix revival leaves the traveler on the exact center of a submerged surface statue.
    for (const auto &object:zone->m_objects) {
        if (object.type==StaticObjectStatue && !scarTagged(object.unused38) &&
            std::abs(float(object.position[0]-position[0]))<.05f &&
            std::abs(float(object.position[1]-position[1]))<.05f)
            return reviveOnLanding(w,*zone,position);
    }
    return false;
}

#include "Typefoundry.inl"
#include "PitchCourt.inl"
#include "BellCasting.inl"
#include "WitnessRegister.inl"
void buildScar(World &w,Zone &zone)
{
    if (!w.m_hasMarketWard || (!w.m_client && !w.shownWorld())) return;
    auto p=crownPlan(w.m_generationSeed,w.m_livingGeography);
    int slot=scarZoneSlot(p,zone.m_position[0],zone.m_position[1],w.m_livingGeography);
    if (slot>0 && w.m_livingGeography) basin(w,zone,p,slot);
    else if (slot<0 && w.m_livingGeography) archiveSector(w,zone,p,slot);
    else if (slot) chamber(w,zone,p,slot);
    else surface(w,zone,p);
}
void turnScarShutters(World &w,Zone &zone,ServerUpdates *out)
{
    if(zone.m_scarBasin) {
        syncGuardian(w,zone);
        if(zone.m_scarBasin<0) archiveShutter(w,zone);
        else raiseLift(w,zone,out);
        return;
    }
    if (zone.m_scarPhase<0) return;
    int phase=scarPhase(w.m_day,w.m_time);
    if (zone.m_scarPhase==phase) return;
    auto p=crownPlan(w.m_generationSeed,w.m_livingGeography);
    auto f=scarFloor(p,scarZoneSlot(p,zone.m_position[0],zone.m_position[1],w.m_livingGeography));
    int x=zone.m_position[0]*256+128,y=zone.m_position[1]*256+128,base=chamberBase(zone);
    // Leave the moving shutter open until its threshold is clear.
    if (phase) for (const auto &entry:w.m_creatures) {
        auto *c=entry.second;
        if (!c || c->m_entityData.hp<=0) continue;
        const auto &pos=c->m_entityData.position;
        if (magnitude(int(pos[0])-x)<=2 && magnitude(int(pos[1])-y)<=3 && magnitude(int(pos[2])-base)<=8) return;
    }
    for (int across=-2;across<=2;++across) for (int h=1;h<=6;++h)
        voxel(w,zone,x,y+across,base+h,scarVoxel(f,0,across,h,phase),f.layer);
    zone.m_scarPhase=phase;
}

void clearScarBoss(World &w,const Creature &boss) {
    if(w.m_client || boss.m_entityData.questZone[2]!=ScarGuardian) return;
    const auto home=boss.m_entityData.spawnSlot;
    auto *zone=w.zone(home[0],home[1]);
    if(!zone || zone->m_scarBasin!=boss.m_entityData.questZone[0] || zone->m_scarGate!=1) return;
    zone->m_scarGate=3; zone->m_scarRetry=0;
    syncGuardian(w,*zone);
    abyssKeeperFell(w,*zone,boss); // 2.2.39: the keeper's fall eases the weight of the travelers on its landing
}
std::int64_t scarCombatDepth(World &w,const Creature &c) {
    const int local=c.m_entityData.questZone[0];
    if(local<30001 || local>30100)return local;
    const auto &slot=c.m_entityData.spawnSlot;
    const auto *area=w.zone(slot[0],slot[1]);
    return area && area->m_scarInstance && area->m_scarBasin==local?area->m_scarInstance:local;
}
void dressScar(Spawn &s) {dressScar(s,s.questZone[0]);}
void dressScar(Spawn &s,std::int64_t combatDepth) {
    if(!scarCombat(s.questZone[2])) return;
    bool boss=s.questZone[2]==ScarGuardian;
    s.appearance.appearanceFlags&=~(1<<AppearanceFlagMissionLevel);
    const int depth=s.questZone[0];
    if(depth<0) {
        int wing=(-depth-1)/ash::Sectors;
        s.multipliers.hp=(boss?950.f:135.f)*(1.f+wing*.16f);
        s.multipliers.damage=(boss?8.f:4.4f)*(1.f+wing*.08f);
        s.multipliers.armor=(boss?2.8f:1.4f)+wing*.14f;
        s.multipliers.resistance=s.multipliers.armor;
        if(boss) {
            constexpr int arts[]={AbilityQuake,AbilityWaterSplash,AbilityTeleport,AbilityStomp,AbilityScream,
                AbilityHornCharge,AbilityWaterSplash,AbilityFireRay,AbilityQuake};
            s.specialSkills.push_back(arts[wing]);s.appearance.size*=1.18f;
        }
        return;
    }
    auto budget=guard::scarBudget(combatDepth,boss);
    s.multipliers.hp=budget.hp;
    s.multipliers.damage=budget.damage;
    s.multipliers.armor=budget.defense;
    s.multipliers.resistance=s.multipliers.armor;
    constexpr int arts[]={AbilityQuake,AbilityHornCharge,AbilityWaterSplash,AbilityScream,AbilityFireRay,AbilityTeleport};
    if(boss) {
        const int work=scarworks::read(s.questZone[1]);
        if(work>=0) {
            const auto &family=scarworks::works[work];
            const bool giant=work==9 && s.race==RaceRuneGiant;
            s.specialSkills.push_back(giant?AbilityStomp:family.attack);
            s.specialSkills.push_back(giant?AbilityRockFist:family.answer);
            if(work==4)s.appearance.tailScale*=1.21f;
            if(work==0 || work==3 || work==7)s.appearance.handsScale*=1.10f;
            if(work==1 || work==8)s.appearance.chestScale*=1.10f;
        } else s.specialSkills.push_back(arts[s.questZone[1]]);
        s.appearance.size*=1.24f;
    }
    // 2.2.39 the Abyss (Abyss.h): from the Unmade down the creatures have not agreed on their shapes. A
    // head rides above its shoulders, hands drift out from the body, a body stretches tall and thin, or a
    // small body carries a great head. Two in three below the Unmade, every one at the Bottomless, two
    // of them on a keeper; fixed by the landing and the creature's own stand.
    const int layer=abyss::layerOf(combatDepth);
    if(layer>=6) {
        const unsigned h=abyss::mix(unsigned(combatDepth),int(s.position[0]),int(s.position[1]));
        const int forms=boss?2:(layer>=8 || h%3u)?1:0;
        for(int f=0;f<forms;++f) switch(((h>>4)%4u+unsigned(f)*(1u+(h>>9)%3u))%4u) {
        case 0: s.appearance.headPosition[2]+=3.5f; s.appearance.headScale*=1.2f; break;
        case 1: s.appearance.handsPosition[0]*=2.1f; s.appearance.handsScale*=1.45f; break;
        case 2: s.appearance.size[2]*=1.4f; s.appearance.size[0]*=.78f; s.appearance.size[1]*=.78f; break;
        default: s.appearance.chestScale*=.62f; s.appearance.headScale*=1.7f; break;
        }
    }
}
void soundScarWork(World &w,Zone &z,int elapsed,ServerUpdates &out) {
    if(w.m_client || z.m_scarBasin<=0 || !z.m_scarVoiceFitted || elapsed<=0)return;
    const int district=((z.m_scarBasin-1)/10)%10;
    const unsigned interval=scar_strata::interval(z.m_scarKey,district);
    const auto time=static_cast<unsigned>(w.getClock());
    if(z.m_scarVoiceChecked && time-z.m_scarVoiceCheck<320u)return;
    z.m_scarVoiceChecked=true;z.m_scarVoiceCheck=time;
    const auto &face=z.m_scarVoiceFace,&air=z.m_scarVoiceAir;
    if(!w.getBlock(face[0],face[1],face[2],&z).isSolid() ||
       w.getBlock(air[0],air[1],air[2],&z).blockType()!=BlockAir) {
        z.m_scarVoiceNear=false;return;
    }
    const Point source{Fixed(air[0])+.5f,Fixed(air[1])+.5f,Fixed(air[2])+.5f};
    for(const auto &entry:w.m_creatures) {
        auto *c=entry.second;
        if(!c || c->m_entityData.hostilityType!=HostilityPlayer || c->m_entityData.hp<=0 ||
           !w.interactionLine(c->sightPosition(),source,scar_strata::Hearing))continue;
        if(!z.m_scarVoiceNear) {
            z.m_scarVoiceNear=true;z.m_scarVoiceEntered=time;
        }
        // A passerby hears a single fitting settle after approaching it. A
        // lingering listener hears it at its slower natural interval.
        if(time-z.m_scarVoiceEntered<1400u+scar_strata::offset(z.m_scarKey,district)%900u ||
           (z.m_scarVoicePlayed && time-z.m_scarVoiceLast<interval))return;
        z.m_scarVoicePlayed=true;z.m_scarVoiceLast=time;
        ServerUpdates::SoundPacket s{};s.position=plasma::Vector<3,float>(source);
        s.sound=scar_strata::FirstVoice+district;
        s.volume=.37f;s.pitch=.91f+.025f*((z.m_scarKey>>7)%7);
        out.sounds.push_back(s);return;
    }
    z.m_scarVoiceNear=false;
}

void lightScar(const Zone &z,Field &field,int wx,int wy) {
    int x=wx%256-128,y=wy%256-128;
    // A rebuild of the door mesh must not re-light the dark passage
    // from the lamps that used to flank the old lift.
    if(vaultDoor(z) && x>realms::Portcullis && x<=realms::PortalX+3 && std::abs(y)<=6) {
        const int base=z.m_scarBed+caverns::scarColumn(caverns::scar(z.m_scarKey,z.m_scarBasin,true),scar_gear::stationX,0).ground;
        const int step=x-realms::Portcullis-23;
        for(int h=1;h<=13;++h) {
            const int i=base+h-field.m_baseZ;
            if(i>=0 && i<field.m_size && field.m_blocks[i].blockType()==BlockAir)
                field.m_blocks[i].color[0]=static_cast<unsigned char>(step<0?2:12+step*19);
        }
        return;
    }
    if(z.m_scarBasin<0) {
        const auto p=ash::plan(z.m_scarKey,-z.m_scarBasin);
        const auto c=ash::column(p,x,y);
        if(!c.open) return;
        int distance=std::min(std::abs(x+91)+std::abs(y),std::abs(x-91)+std::abs(y));
        for(int i=1;i<5;++i) {
            int u=ash::nodes[i]+3;
            distance=std::min(distance,std::abs(x-u)+std::min(std::abs(y-p.flip*p.upper[i]),std::abs(y-p.flip*p.lower[i])));
        }
        for(int col : {-70,-35,35,70})
            distance=std::min(distance,std::abs(x-col)+std::abs(std::abs(y)-5));
        if(ash::keeperCourt(p,x,y))
            distance=std::min(distance,std::abs(x-ash::CounterweightX)+std::abs(std::abs(y)-12));
        if(z.m_scarBasin==bellcasting::Sector)
            for(int i=0;i<3;++i)
                distance=std::min(distance,std::abs(x-bellcasting::x(i))+std::abs(y-bellcasting::y(i)));
        if(z.m_scarBasin==-ash::Rooms)
            for(int i=0;i<3;++i) {
                const auto stand=ash::nameStand(i);
                distance=std::min(distance,std::abs(x-stand.u)+std::abs(y-stand.v));
            }
        int glow=122+std::max(0,91-distance*4);
        int begin=std::max(0,z.m_scarBed+c.floor+1-field.m_baseZ);
        int end=std::min(field.m_size,z.m_scarBed+c.roof-field.m_baseZ);
        for(int i=begin;i<end;++i) if(field.m_blocks[i].blockType()==BlockAir)
            field.m_blocks[i].color[0]=static_cast<unsigned char>(std::max(int(field.m_blocks[i].color[0]),glow));
        return;
    }
    const auto area=caverns::scar(z.m_scarKey,z.m_scarBasin,z.m_scarLandscape);
    const auto c=caverns::scarColumn(area,x,y);
    if(!c.open) return;
    const int baseGlow=c.ground<c.water?151:117;
    int strength[sizeof(z.m_scarWicks)/sizeof(*z.m_scarWicks)]{};
    for(int k=0;k<z.m_scarWickCount;++k) {
        const auto &source=z.m_scarWicks[k];
        strength[k]=221-4*(std::abs(x-source[0])+std::abs(y-source[1]));
    }
    int lo=std::max(0,z.m_scarBed+c.ground+1-field.m_baseZ);
    int hi=std::min(field.m_size,z.m_scarBed+c.roof-field.m_baseZ);
    for(int i=lo;i<hi;++i) if(field.m_blocks[i].blockType()==BlockAir) {
        int glow=baseGlow,h=field.m_baseZ+i-z.m_scarBed;
        for(int k=0;k<z.m_scarWickCount;++k)if(strength[k]>glow)
            glow=std::max(glow,strength[k]-5*std::abs(h-z.m_scarWicks[k][2]));
        field.m_blocks[i].color[0]=static_cast<unsigned char>(std::max(int(field.m_blocks[i].color[0]),glow));
    }
}
namespace {
struct Commission {
    int day=-1, floor=1, state=0;
};
struct CrownBook {
    unsigned format=0x43524f31;
    Commission jobs[4]{};
};
bool royalOrder(World &w,Zone &zone,Creature &player,const Interaction &use,ServerUpdates &out,
                S station,int slot,const ScarLedger &ledger)
{
    const int desk=int(station)-int(S::SurveyOrder);
    const bool atDesk=desk>=0 && desk<4;
    const S targets[]={S::Inscription,S::Hidden,S::Deeper,S::Exit};
    if (!atDesk && (slot<=0 || slot!=scarSlot(ledger.active))) return false;
    int kind=0;
    while (kind<4 && station!=targets[kind]) ++kind;
    if (!atDesk && kind==4) return false;
    auto key=traveler::key("nova/crown/exchange/v1/",use.homeOwner);
    if (key.empty()) return atDesk;
    BytesIO data;bool found=false;
    if (!w.m_database.readOptional(key,data,found)) return atDesk;
    CrownBook book;
    if (found) {
        if (data.size()!=sizeof(book)) return atDesk;
        data.read(&book,sizeof(book));
        if (book.format!=0x43524f31) return atDesk;
        for (const auto &job:book.jobs)
            if (job.state<0 || job.state>3 || job.floor<1 || job.day< -1) return atDesk;
    }
    auto &job=book.jobs[atDesk?desk:kind];
    R report=R::Quiet;
    int silver=0;
    if (atDesk) {
        if (player.m_entityData.level<22 || slot!=0) return true;
        if (job.state==3 && job.day==w.m_day) report=R::OrderTomorrow;
        else if (job.state==2) {
            silver=2+desk+std::min(15,job.floor/3);
            job.state=3;job.day=w.m_day;report=R::OrderPaid;
        } else if (job.state==1) report=R::OrderOpen;
        else {
            const unsigned pick=landHash(w.m_generationSeed,w.m_day,desk);
            int reach=int(std::clamp<int64_t>(ledger.deepest,0,29999)+1);
            job.day=w.m_day;job.floor=std::max(1,reach-int(pick%std::min(4,reach)));
            job.state=1;report=R::OrderTaken;
        }
    } else if (job.state==1 && ledger.active==job.floor && (station!=S::Deeper || defeated(w,zone))) {
        job.state=2;report=R::OrderStamped;
    }
    if (report==R::Quiet) return atDesk;
    if (report!=R::OrderOpen && report!=R::OrderTomorrow &&
        !w.m_database.write(key,reinterpret_cast<const char *>(&book),sizeof(book))) return atDesk;
    if (silver) {
        // Payment is recorded before the purse becomes an owner-reserved world drop.
        Item purse;purse.category=ItemCategoryCoin;purse.id=CoinCoin;
        purse.material=ItemMaterialSilver;purse.level=short(silver);
        std::set<Zone*> changed;
        w.dropReservedItem(purse,player.m_entityData.position,0.f,.8f,&changed,&player);
        for (auto *z:changed) out.items.emplace_back(*z);
    }
    ServerUpdates::ScarPassage event{};
    event.player=player.m_id;event.position=player.m_entityData.position;event.worldSeed=w.getSeed();
    event.reply=int(report);event.depth=job.floor;event.layer=atDesk?desk:kind;event.anchor=silver;
    out.scarPassages.push_back(event);
    return atDesk;
}
}
// 2.2.17 (FREEZES F): lifts waiting for their destination zone (host). One per traveler.
namespace {
struct ScarPassageWait {
    const World *world=nullptr;
    long long player=0;
    int zoneX=0,zoneY=0;
    Interaction use;
    Point at;
    unsigned long long since=0,next=0;
};
std::vector<ScarPassageWait> &scarWaits() { static std::vector<ScarPassageWait> waits; return waits; }
bool retryingScar=false;
unsigned long long retrySince=0; // the wait being retried: when it began, and where the traveler stands
Point retryPoint;
}
void holdScarPassage(World &w,Zone &zone,Creature &player,const Interaction &use,ServerUpdates &out)
{
    const unsigned long long now=GetTickCount64();
    auto &waits=scarWaits();
    for(auto &wait:waits)
        if(wait.world==&w && wait.player==player.m_id) {
            return;
        }
    ScarPassageWait wait;
    wait.world=&w;wait.player=player.m_id;wait.zoneX=zone.m_position[0];wait.zoneY=zone.m_position[1];
    wait.use=use;wait.at=player.m_entityData.position;wait.since=now;wait.next=now+250;
    if(retryingScar){wait.since=retrySince;wait.at=retryPoint;}
    waits.push_back(wait);
    if(!retryingScar) {
        // The lever answers at once, so the pull is felt while the floor is being made.
        ServerUpdates::SoundPacket sound{};sound.position=plasma::Vector<3,float>(player.m_entityData.position);
        sound.sound=SoundLever;sound.volume=.5f;sound.pitch=.78f;out.sounds.push_back(sound);
    }
}
void serviceScarPassages(World &w,ServerUpdates &out)
{
    auto &waits=scarWaits();
    if(waits.empty() || w.m_client)return;
    const unsigned long long now=GetTickCount64();
    for(size_t i=0;i<waits.size();) {
        if(waits[i].world!=&w){++i;continue;}
        ScarPassageWait wait=waits[i];
        Creature *player=w.creatureByID(wait.player);
        Zone *zone=w.zone(wait.zoneX,wait.zoneY);
        if(!player || player->m_entityData.hp<=0 || !zone ||
           std::memcmp(wait.use.homeOwner,player->m_legacySeal.data(),player->m_legacySeal.size()) || now-wait.since>25000) {
            if(player && now-wait.since>25000) {
                ServerUpdates::ScarPassage warning{};
                warning.player=player->m_id;warning.worldSeed=w.getSeed();
                warning.position=player->m_entityData.position;warning.reply=int(R::LandingBlocked);
                out.scarPassages.push_back(warning);
            }
            waits.erase(waits.begin()+std::ptrdiff_t(i));
            continue;
        }
        // Held at the lever while the lift waits.
        player->m_entityData.position=wait.at;
        player->m_entityData.velocity={0,0,0};player->m_entityData.acceleration={0,0,0};
        if(now<wait.next){++i;continue;}
        waits.erase(waits.begin()+std::ptrdiff_t(i));
        retryingScar=true;retrySince=wait.since;retryPoint=wait.at;
        operateScar(w,*zone,*player,wait.use,out); // holds again (holdScarPassage) if still not there
        retryingScar=false;
        // operateScar may have added or kept an entry; the list changed, so start over next step.
        return;
    }
}
void operateScar(World &w,Zone &zone,Creature &player,const Interaction &use,ServerUpdates &out)
{
    if (w.m_client || !w.m_hasMarketWard || player.m_entityData.hostilityType!=HostilityPlayer ||
        player.m_entityData.hp<=0 || use.position[2]<0 || use.position[2]>=int(zone.m_objects.size())) return;
    // Only the queued request can commit a cold lift. The service removes
    // its request before retrying, so a second key press cannot overtake it.
    for(const auto &queued:scarWaits())if(queued.world==&w && queued.player==player.m_id)return;
    auto &object=zone.m_objects[use.position[2]];
    if(!scarTagged(object.unused38))return;
    const bool through=object.unused38==(ScarMark|realms::Crossing);
    if(through) {
        // The whole end of the passage is a threshold, including the
        // shoulders. No reticle, proximity to a lever or line of sight.
        const auto step=player.m_entityData.position-object.position;
        if(!vaultDoor(zone) || zone.m_scarGate!=2 || zone.m_scarLiftFrame<realms::PortHeight ||
           std::abs(float(step[0]))>4.5f || std::abs(float(step[1]))>5.5f ||
           float(step[2])<-.5f || float(step[2])>9.5f)return;
    } else if(!w.canTouch(player.sightPosition(),object,5.f))return;
    auto key=traveler::key("nova/living-world/scar/",use.homeOwner);
    ScarLedger old;
    if (!traveler::load(w.m_database,key,old)) return;
    auto p=crownPlan(w.m_generationSeed,w.m_livingGeography);
    const int country=realms::atZone(w,zone.m_position[0],zone.m_position[1]);
    const int slot=country?country:zone.m_scarInstance?zone.m_scarBasin:scarZoneSlot(p,zone.m_position[0],zone.m_position[1],w.m_livingGeography);
    const bool mapped=realms::enabled(w) && slot>0 && slot<=realms::Count &&
        !zone.m_scarInstance && realms::centre(slot).x>=0;
    // A guest may reconnect at the pre-transfer location after the host
    // committed their trip. The local windlass can always take them home,
    // without opening a route or touching the newer ledger.
    const bool recover=country && (old.active!=country || !mapped);
    if(zone.m_scarInstance && old.active!=zone.m_scarInstance)return;
    S stationRole=through?S::Deeper:static_cast<S>(object.unused38&255);
    if(w.m_livingGeography && slot==-ash::Rooms && old.active==slot && nameInRegister(w,zone,player,use,out,stationRole,old))return;
    if(w.m_livingGeography && slot==bellcasting::Sector && old.active==slot && workCasting(w,zone,player,use,out,stationRole))return;
    if(w.m_livingGeography && slot==pitchcourt::Sector && drawStop(w,zone,player,use,out,stationRole))return;
    if(w.m_livingGeography && stationRole==S::Mouth && player.m_entityData.level<22) {
        ServerUpdates::ScarPassage plate{};
        plate.player=player.m_id;plate.worldSeed=w.getSeed();plate.reply=int(R::RankPlate);
        plate.position=player.m_entityData.position;
        out.scarPassages.push_back(plate);
        return;
    }
    // 2.2.39 the Abyss: the sealed rest shrines and the lift crews' caches below the Hush (AbyssRules.inl).
    if (stationRole==S::Shrine || stationRole==S::Cache) {
        if (abyss::world(w)) abyssStation(w,zone,player,use,out,object,stationRole,slot,old,p);
        return;
    }
    if (!country && w.m_livingGeography && royalOrder(w,zone,player,use,out,stationRole,slot,old)) return;
    ScarLedger next=old;
    const int role=int(stationRole);
    const bool enter=country && role==realms::Gate;
    const bool backToGate=mapped && !country && old.active==slot && stationRole==S::Back;
    const bool ferry=country && role==realms::Ferry;
    const bool guide=country && role==realms::Guide;
    const bool home=country && role==realms::Home;
    const bool stone=country && role==realms::Stone;
    if(country && !(enter || ferry || guide || home || stone || stationRole==S::Back))return;
    if(stone && !recover && use.homeRevision!=realms::WayfinderTravel) {
        ServerUpdates::ScarPassage sheet{};
        sheet.reply=realms::WayfinderPage;
        sheet.player=player.m_id;sheet.worldSeed=w.getSeed();sheet.position=object.position;
        sheet.layer=slot;sheet.depth=(std::min)(old.deepest,int64_t(realms::Count));
        sheet.anchor=(int64_t(zone.m_position[0])<<32)|unsigned(zone.m_position[1]);
        sheet.move=use.position[2];
        out.scarPassages.push_back(sheet);
        return;
    }
    // The former return statue takes you back outside the keep. Each
    // market has its own up-stair and surface chain. The cross-country
    // shortcut only becomes available to someone who entered that keep.
    int open=0;
    std::string routeKey;
    if(!recover && (guide || enter)) {
        const std::string prefix="nova/scar/road/"+std::to_string(slot)+"/";
        routeKey=traveler::key(prefix.c_str(),use.homeOwner);
        bool found=false;
        BytesIO item;
        if(routeKey.empty() || !w.m_database.readOptional(routeKey,item,found))return;
        if(found) {
            if(item.size()!=sizeof(open))return;
            std::memcpy(&open,item.data(),sizeof(open));
            if(open!=1)return;
        }
    }
    auto action=useScarStation(next,home?S::Exit:stationRole,slot,stationRole!=S::Deeper || defeated(w,zone),w.m_livingGeography,zone.m_scarInstance);
    if(stone && !recover) {
        // The submitted page/selection is never an authority for progress.
        // Reach is contiguous, so old characters retain all prior stops.
        if(use.pickupKey>unsigned(realms::Count) || use.pickupKey>old.deepest ||
           use.pickupKey==unsigned(slot))return;
        next=old;next.active=use.pickupKey;
        action={next.active?R::Anchor:R::Surface,true,false};
    }
    if(enter || backToGate || ferry || guide) {
        next=old;
        action={R::Anchor,!guide || open==1,false};
    }
    if(recover) {
        next=old;
        action={R::Surface,true,false};
    }
    if (action.reply==R::Quiet) return;
    if(through && action.move && next.active<=realms::Count && next.anchor<next.active)
        next.anchor=next.active;
    // 2.2.39: below the Hush the lift no longer makes every fifth landing fast. Only a sealed shrine does.
    if (abyss::world(w) && stationRole==S::Deeper && next.anchor>old.anchor && next.anchor>abyss::Start)
        next.anchor=old.anchor;
    Point target=player.m_entityData.position;
    bool pending=false;
    const bool outdoor=!recover && action.move && !enter && realms::enabled(w) && next.active>=1 &&
        next.active<=realms::Count && realms::centre(int(next.active)).x>=0;
    if(action.move && !(outdoor?realms::moor(w,int(next.active),backToGate || guide,target,player,pending):
                      landing(w,p,recover?0:next.active,action.toArchive,target,&player,&pending))) {
        // 2.2.17 (FREEZES F): the floor below (or above) is not built yet. The zone generation thread
        // makes it first (World::wantZone); the traveler is held at the lever and the lift is pulled again
        // each quarter second until it is there (serviceScarPassages). Nothing is written before then.
        if(pending) {
            holdScarPassage(w,zone,player,use,out);
            return;
        }
        ServerUpdates::ScarPassage warning{};
        warning.player=player.m_id;warning.worldSeed=w.getSeed();
        warning.position=player.m_entityData.position;warning.reply=int(R::LandingBlocked);
        out.scarPassages.push_back(warning);
        return;
    }
    if(!recover && enter && open!=1) {
        open=1;
        if(!w.m_database.write(routeKey,reinterpret_cast<const char*>(&open),sizeof(open)))return;
    }
    if (std::memcmp(&old,&next,sizeof(next)) &&
        !w.m_database.write(key,reinterpret_cast<const char*>(&next),sizeof(next))) return;
    if(w.m_livingGeography && (action.reply==R::Impression || action.reply==R::Finished)) {
        ServerUpdates::SoundPacket sound{};sound.position=plasma::Vector<3,float>(object.position);
        sound.sound=action.reply==R::Finished?SoundMagic02:stationRole==S::Emboss?SoundLever:SoundCraft;
        sound.volume=.62f;sound.pitch=.82f+.15f*(magnitude(slot)%3);out.sounds.push_back(sound);
        if(next.archiveDone && !old.archiveDone) {
            ServerUpdates::ItemPickupPacket gift{};gift.creatureId=player.m_id;
            gift.item.category=ItemCategoryLamp;gift.item.id=LampLamp;gift.item.material=ItemMaterialIron;
            gift.item.modifier=ash::Lamp;gift.item.rarity=3;gift.item.level=1;
            out.pickedUpItems.push_back(gift);
            if(&player==w.m_localPlayer) player.m_inventory.add(gift.item);
        }
    }
    if (action.reply==R::Archive && stationRole==S::Seal) {
        w.setObjectActive(&object,&out,true);
        out.objects.emplace_back(use.position,object);
        zone.m_modified=true;
    }
    if (action.move) {
        player.m_entityData.position=target;
        player.m_entityData.acceleration={0,0,0}; player.m_entityData.velocity={0,0,0};
    }
    ServerUpdates::ScarPassage event{};
    event.player=player.m_id; event.position=target; event.move=action.move;
    event.reply=int(action.reply); event.depth=recover?0:next.active; event.deepest=next.deepest;
    event.anchor=next.anchor; event.discoveries=next.discoveries;
    event.worldSeed=w.getSeed(); event.archiveDone=next.archiveDone;
    event.layer=scarFloor(p,action.move && next.active ? scarSlot(next.active) : slot?slot:1).layer;
    const auto described=next.active>ScarSlots?next.active:!next.active?zone.m_scarInstance:0;
    if(w.m_livingGeography && described>ScarSlots)
        event.layer=scar_atlas::stratigraphy(p.key,described).stratum%4;
    if(w.m_livingGeography && action.reply==R::Lore && old.active>0) {
        const auto district=((zone.m_scarBasin-1)/10)%10;
        const int work=scarworks::index(old.active,district);
        if(work>=0)event.layer=64+work;
    }
    if(w.m_livingGeography && (next.active<0 || slot<0))
        event.layer=16+int((magnitude(next.active<0?int(next.active):slot)-1)/ash::Sectors);
    if(w.m_livingGeography && slot==0 &&
       (stationRole==S::Record || (stationRole==S::Mouth && next.active==1 && action.reply==R::Descent)))
        event.layer=scar_mouth::StreetTally+(event.layer&3);
    if(abyss::world(w) && action.reply==R::Descent && next.active>=abyss::Start)event.layer|=abyss::Marked;
    if(stone && action.move && !next.active)event.layer=realms::Landed+16;
    if(!recover && (outdoor || guide || enter)) {
        const realms::Plan destination(w.m_generationSeed,int(next.active));
        const int compass=destination.dx>0?0:destination.dx<0?1:destination.dy>0?2:3;
        event.layer=realms::Landed+compass+(enter?4:backToGate || (guide && open)?8:guide?12:0);
    }
    out.scarPassages.push_back(event);
}

std::wstring scarLabel(int tag) {return scarLabel(tag,22);}
std::wstring scarLabel(int tag,int rank)
{
    switch(tag&255) {
    case realms::Stone:return L"Teleport";
    case realms::Crossing:return L"";
    case realms::Gate:return L"Enter the keep";
    case realms::Ferry:return L"Return to market";
    case realms::Home:return L"Return to the capital";
    case realms::Guide:return L"Read the road chart";
    }
    if(S(tag&255)==S::Mouth && rank<22)return L"Read the windlass admission plate";
    switch (S(tag&255)) {
    case S::SurveyOrder: return L"Read the survey commission";
    case S::FreightOrder: return L"Read the salvage manifest";
    case S::GuardOrder: return L"Read the lift patrol orders";
    case S::RopeOrder: return L"Read the return-chain inspection";
    case S::Watermark:return L"Lift a watermark from the basin";
    case S::WaterLedger:return L"Read the water-bearer's tally";
    case S::TypeLedger:return L"Read the compositor's proof";
    case S::ThreadLedger:return L"Read the porter's binding";
    case S::TenorMould:return L"Strike the low bell mould";
    case S::AltoMould:return L"Strike the high bell mould";
    case S::QuenchWheel:return L"Draw water from the cooling trough";
    case S::BassStop:return L"Pull the bass reed stop";
    case S::TrebleStop:return L"Pull the treble reed stop";
    case S::Counterweight:return L"Read the counterweight casting";
    case S::Emboss:return L"Draw an impression from the press";
    case S::Bind:return L"Bind the surviving leaves";
    case S::ReadingRoom:return L"Consult the returned register";
    case S::Shrine: return L"Rest at the sealed shrine";
    case S::Cache: return L"Open the lift crew's supply cache";
    case S::Leaf: return L"Trace the carved leaf";
    case S::Bell: return L"Ring the small bronze bell";
    case S::Seal: return L"Examine the Ash Archive seal";
    case S::Mouth: return L"Take the World's Scar winding lift";
    case S::Exit: return L"Pull the surface return chain";
    case S::Back: return L"Return";
    case S::Deeper: return L"Release the lower lift";
    case S::Hidden: return L"Inspect the hidden survey case";
    case S::Record: return L"Read your descent ledger";
    default: return L"Read the survey inscription";
    }
}
std::wstring scarMessage(R reply,int64_t depth,int64_t deepest,int64_t anchor,unsigned discoveries,int layer,bool archiveDone)
{
    if((reply==R::Descent || reply==R::Anchor) && layer>=realms::Landed && layer<realms::Landed+16 &&
       depth>=1 && depth<=realms::Count) {
        const wchar_t *ways[]={L"east",L"west",L"north",L"south"};
        const int path=(layer-realms::Landed)/4;
        const std::wstring title=L"Floor "+std::to_wstring(depth)+L". "+realms::name(int(depth))+L". ";
        if(path==1)return title+L"The keeper holds the lower lift. The statue returns to the Bell Gate.";
        if(path==2)return title+L"Bell Gate. Pull the windlass between the bells to enter the keep.";
        if(path==3)return std::wstring(L"The ochre road runs ")+ways[layer&3]+L". Enter the keep to open a return route from this chart.";
        return title+L"Follow the ochre road "+ways[layer&3]+L" to the Bell Gate.";
    }
    if(reply==R::LandingBlocked)return L"The landing is blocked. The windlass stays here until there is room below or above.";
    static const wchar_t *strata[]={L"Bell Masonry",L"Glass Galleries",L"Drowned Foundry",L"Ash Kilns"};
    if(layer>=16 && layer<16+ash::Wings) {
        int wing=layer-16;
        switch(reply) {
        case R::Archive:return std::wstring(ash::wingName(wing))+L", gallery "+std::to_wstring((-depth-1)%ash::Sectors+1)+L".";
        case R::NameRule:return L"Three names survived. When a leaf lifts from its stand, read it aloud. The Witness must listen.";
        case R::NameWaiting:return L"These leaves are still. Follow the flutter of paper across the court.";
        case R::NameWater:return L"Enna carried rain up the well stair. Her watermark spreads through the last page.";
        case R::NameInk:return L"Oren set the letters by hand. His ink runs clear when the Witness hears his name.";
        case R::NameThread:return L"Little Mae carried the last bundle. Her thread draws the broken register together.";
        case R::BellTrade:return L"Strike a wax mould to draw the Caster's fire. Leave the glowing rim. When the bronze runs gold, pull the trough wheel.";
        case R::BellLit:return L"The mould answers. A lick of fire crosses the floor toward its wax face.";
        case R::BellRings:return L"Cold water hisses over the bronze. A new bell rings through the Caster's stone.";
        case R::BellCold:return L"The water runs clear. Strike a mould and wait for the gold to show.";
        case R::BellMends:return L"The last casting is still cooling. Let the water settle, then try the other mould.";
        case R::PipeRule:return L"When a pipe sings, its wind chest shines. Pull that stop while the breath is rising.";
        case R::SoundReturns:return L"The wind runs back down the pipes. The Keeper reels.";
        case R::FoundryRule:return L"Four irons, four hanging weights. Draw the Typefounder toward a plinth. When the brass rings twice, step out of its line.";
        case R::Impression: {
            if(depth==bellcasting::Sector)return L"A founder's hand marks the wax, a tongue of fire and a blue wheel. Sound the mould, then quench it when it shines gold.";
            if(depth==pitchcourt::Sector)return L"Two rows of pipes feed this court. Close the singing stop, low or high, to turn its breath on the Keeper.";
            if(depth==foundry::sector)return L"The binding shows four plinths. Bait a charge beside one. The second brass note is your cue to dodge sideways.";
            int sector=(int(-depth)-1)%ash::Sectors;
            return sector<2?L"The wet sheet lifts clean. Its watermark can still be read.":sector<4?
                L"The ink takes. A line of names appears in the impression.":L"The cord draws tight around the rescued leaves.";
        }
        case R::Incomplete:return L"The docket calls for a watermark from the first galleries, ink from the middle press and a binding from the last stacks.";
        case R::Lore:case R::Secret:
            if(depth==-ash::Rooms)return L"Somebody has left three slips in the last ledger. When a page lifts across the court, stand at the lectern and read its name aloud.";
            if(depth==bellcasting::Sector)return L"The bearer of this wax face never came home. Ring either mould. Draw water when the rim shines gold and the foundry will hear her name.";
            return ash::history(wing);
        case R::ReadingRoom:return L"The returned register opens to the Chamber of Names.";
        case R::Finished:return L"A last lamp burns above the bound register. You carry both home. The reading desk at the inn remembers the way.";
        default:break;
        }
    }
    switch(reply) {
    case R::Leaf: return L"The leaf was worn smooth first. The bronze bell fits the second socket.";
    case R::Bell: return L"Bronze answers the leaf. A bolt slides beneath the inn.";
    case R::Wrong: case R::Locked: return L"The lintel shows a leaf beneath a bell. Its two sockets have been handled in that order.";
    case R::RankPlate:return L"The brass plate reads: Only travelers of the twenty-second rank or higher may take the winding lift.";
    case R::Guardian: return L"The winding gear is held by the guardian's counterweight.";
    case R::Secret: return L"A surveyor once hid here. The back of the case bears the old crew's mark.";
    case R::OrderTaken: case R::OrderOpen: {
        const wchar_t *tasks[]={L"Copy the survey inscription",L"Recover the hidden survey case",
            L"Defeat the guardian and release the lower lift",L"Test the surface return chain"};
        return std::wstring(tasks[layer&3])+L" on landing "+std::to_wstring(depth)+L". Bring your tally to the exchange.";
    }
    case R::OrderStamped: return L"Your crew's tally carries the field seal. Present it at the Crown exchange.";
    case R::OrderPaid: return L"The exchange sets aside a purse of "+std::to_wstring(anchor)+L" silver for you.";
    case R::OrderTomorrow: return L"This shift's commission is paid. A new docket arrives tomorrow.";
    case R::Ledger: {
        int marks=0; for (;discoveries;discoveries>>=1) marks+=discoveries&1;
        std::wstring inscription;
        if(layer>=scar_mouth::StreetTally && layer<scar_mouth::StreetTally+4)
            inscription=L"The street fell at second bell. Four wards set these braces. ";
        return inscription+L"Deepest landing "+std::to_wstring(deepest)+L". Return anchor "+std::to_wstring(anchor)+
            L". Survey marks "+std::to_wstring(marks)+(archiveDone?L". Ash Archive recovered.":L".");
    }
    case R::Lore: {
        if(layer>=64 && layer<74)return scarworks::works[layer-64].reading;
        static const wchar_t *lore[]={L"The four spires were built to bear the bells after the street fell.",
            L"The masons glazed each gallery to see the flood coming around the corners.",
            L"The old pumps rang twice before the foundry drowned. Only the high galleries stayed dry.",
            L"The kiln crew cut a second way around the shutters. The lift chain still runs to daylight."};
        return lore[layer&3];
    }
    case R::Finished: return L"The last archive bell rings. The rescue chain brings its record back to the Ash Inn.";
    case R::Archive: return L"Ash Archive, landing "+std::to_wstring(-depth)+L". The side galleries meet behind the old shutters.";
    case R::Descent:
        if(depth==1 && layer>=scar_mouth::StreetTally && layer<scar_mouth::StreetTally+4)
            return std::wstring(L"The chain drops past the broken street. World's Scar, landing 1. ")+strata[layer&3]+L".";
        if(layer&abyss::Marked) {
            // 2.2.39: a landing in the Abyss names its layer; the first arrival on a layer says what is new.
            const auto &deep=abyss::layers[abyss::layerOf(depth)];
            std::wstring line=L"The Abyss, landing "+std::to_wstring(depth)+L". "+deep.name+L".";
            if(depth==deep.first && depth==deepest) line+=std::wstring(L" ")+deep.arrival;
            return line;
        }
        return L"World's Scar, landing "+std::to_wstring(depth)+L". "+strata[layer&3]+L".";
    default: return L"The winding chain reaches daylight.";
    }
}
} }
