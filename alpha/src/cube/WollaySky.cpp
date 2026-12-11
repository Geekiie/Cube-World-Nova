#include "cube/FallingStars.h"
#include "cube/WonderNights.h"
#include "cube/WollayEcology.h"
#include "cube/FishingIce.h"
#include "cube/MorningMist.h"
#include "cube/StarVault.h"
#include "cube/WollayOldVoices.h"
#include "cube/ImpactGallery.h"
#include "cube/WorldBlocks.h"
#include "cube/World.h"
#include "cube/RiverChannel.h"
#include "cube/Zone.h"
#include "cube/Spawn.h"
#include "cube/RaceIds.h"
#include "cube/ServerUpdates.h"
#include "cube/SoundIds.h"
#include "cube/SpriteIds.h"
#include "cube/Formula.h"
#include "cube/Serializer.h"
#include "Nova.h"
#include "cube/StormWeather.h"
#include <cmath>

namespace cube { namespace sky {
namespace {
using Color=plasma::Vector<3,unsigned char>;
using Point=plasma::Vector<3,Fixed>;
const Block air(Color(0,0,0),BlockAir);
const Block snow(Color(218,233,241),BlockSnow);
const Block shale(Color(54,62,76),BlockRock);
const Block rim(Color(83,91,104),BlockRock);

int surface(Zone &zone,int x,int y)
{
    const auto &col=zone.m_fields[(y%256)*256+x%256];
    for (int i=col.m_size-1;i>=0;--i)
        if (col.m_blocks[i].isSolid()) return col.m_baseZ+i;
    return -20000;
}
bool wildGround(int type)
{
    return type==BlockGrass || type==BlockSand || type==BlockRock || type==BlockSnow || type==BlockGround;
}
void spawn(Zone &zone,int x,int y,int z,int race,int tag,const char *name,int level,int hostility)
{
    auto *s=new Spawn;
    s->race=race;s->position=Point(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(z));
    s->hostilityType=hostility;s->spawnRadius=96.f;s->level=(std::max)(1,level);
    s->questZone={x,y,tag};
    s->setName(name);
    zone.m_spawns.push_back(s);
}
void addCell(World &w,Zone &zone,int x,int y,int z,const Block &ordinary,const Block &changed,bool lintel=false)
{
    zone.m_skyCells.push_back(Cell{x,y,z,ordinary,changed,lintel});
    w.setBlock(x,y,z,ordinary,&zone);
}
void starBarrow(World &w,Zone &zone,const Feature &f)
{
    // The old gate, its standing room and the pendant's approach retain their original feet.
    const Block patina(Color(84,119,109),BlockBuilding);
    const Block opal(Color(117,212,182),13);
    const Block bronze(Color(151,117,71),BlockBuilding);
    const unsigned wind=wollay::landHash(unsigned(w.m_generationSeed)^0x6b27u,f.x,f.y);
    for(int dy=-4;dy<=3;++dy) for(int dx=-4;dx<=4;++dx) for(int h=0;h<=6;++h) {
        const int x=f.x+dx,y=f.y+dy,z=f.z+h;
        const auto course=stars::course(dx,dy,h);
        int speck=((dx+9)*17+(dy+6)*23+h*11)%9;
        Block block=air;
        switch(course) {
        case stars::Door:
            addCell(w,zone,x,y,z,(dx==0 && h==2)?bronze:shale,air);
            continue;
        case stars::Bezel:
            addCell(w,zone,x,y,z,patina,opal);
            continue;
        case stars::Lamp:
            addCell(w,zone,x,y,z,Block(Color(151,121,79),BlockBuilding),Block(Color(224,175,108),13));
            continue;
        case stars::Frost:
            addCell(w,zone,x,y,z,Block(Color(110,127,110),BlockRock),snow,true);
            continue;
        case stars::Foundation: block=Block(Color(94+speck,96+speck,91+speck),BlockRock);break;
        case stars::Shale: block=Block(Color(68+speck,77+speck,85+speck),BlockRock);break;
        case stars::Dressed: block=Block(Color(116+speck,120+speck,109+speck),BlockBuilding);break;
        case stars::Slate: block=Block(Color(76+speck,88+speck,99+speck),BlockRock);break;
        case stars::Bronze: block=bronze;break;
        case stars::Moss: block=Block(Color(91+speck,112+speck,83+speck),BlockRock);break;
        case stars::Turf: block=Block(Color(77+speck,104+speck,65+speck),BlockGrass);break;
        case stars::Air: break;
        }
        const int cover=stars::winterCap(dx,dy,h,wind);
        if(cover>=0) {
            static const Color powder[]={{218,231,235},{197,215,221},{183,203,211},{165,189,194}};
            addCell(w,zone,x,y,z,block,Block(powder[cover],BlockSnow),true);
        } else w.setBlock(x,y,z,block,&zone);
    }
}
void vault(World &w,Zone &zone,const Feature &f)
{
    if(w.m_livingGeography && f.kind==Site::StarVault) {
        starBarrow(w,zone,f);
        return;
    }
    // A low walk-in barrow. Two seats, a mineral vein or an inscribed rear wall sit below its sod.
    for (int dx=-4;dx<=4;++dx) for (int dy=-3;dy<=3;++dy) {
        const int x=f.x+dx,y=f.y+dy;
        for (int h=0;h<=5;++h) {
            int z=f.z+h;
            bool wall=std::abs(dx)==4 || std::abs(dy)==3;
            bool gate=dy==-3 && std::abs(dx)<=1 && h>=1 && h<=3;
            if (gate) {addCell(w,zone,x,y,z,shale,air);continue;}
            bool glyph=dy==3 && ((std::abs(dx)==2 && h==2) || (dx==0 && h==3));
            if (glyph && f.kind==Site::StarVault) {
                addCell(w,zone,x,y,z,rim,Block(Color(89,232,191),BlockBuilding));continue;
            }
            if (dy==-3 && std::abs(dx)<=2 && h==5) {
                addCell(w,zone,x,y,z,air,snow,true);continue;
            }
            Block b=air;
            if (h==0 || h==4 || (wall && h<4)) b=(h==1 || h==4)?rim:shale;
            else if (h==5 && !wall) b=Block(Color(67,99,55),BlockGrass);
            else if (h==1 && std::abs(dx)==3 && std::abs(dy)<=1) b=rim;
            if (w.m_livingGeography && f.kind==Site::FallVault && dy==-3 && h==4 && (dx==-2 || dx==0 || dx==2)) {
                const Color settings[]={Color(183,104,64),Color(114,161,181),Color(190,164,96)};
                b=Block(settings[(dx+2)/2],BlockBuilding);
            }
            w.setBlock(x,y,z,b,&zone);
        }
    }
}
void cutFall(Zone &zone,Feature &f) {
    f.fracture=true;
    const unsigned char inside=1<<BlockFlagInterior;
    const Block open(Color(46,54,67),BlockAir|inside);
    const Block blackGlass(Color(48,51,69),BlockRock|inside);
    const Block warmSeam(Color(252,114,7),13|inside);
    const int sx=fracture::sign(f.x),sy=fracture::sign(f.y);
    for(int v=-5;v<=37;++v)for(int u=1;u<=39;++u) {

        const int x=f.x+u*sx,y=f.y+v*sy;
        auto room=fracture::section(u,v);
        bool wall=!room.open();
        if(wall) {
            if(u<=4 && std::abs(v)<=3)continue;
            int bottom=100,top=-100;
            for(const auto d:{std::pair<int,int>{1,0},{-1,0},{0,1},{0,-1}}) {
                auto side=fracture::section(u+d.first,v+d.second);
                if(side.open()){bottom=(std::min)(bottom,side.floor);top=(std::max)(top,side.roof);}
            }
            if(top<=bottom)continue;
            room={bottom,top};
        }
        auto &col=zone.m_fields[(y&255)*256+(x&255)];
        const int floor=f.z+room.floor,roof=f.z+room.roof;
        // Make a continuous floor and collar even where a ravine cuts the hillside.
        int surfaceZ=surface(zone,x,y);if(surfaceZ==-20000)surfaceZ=col.m_baseZ-1;
        const int low=(std::min)(floor-1,surfaceZ+1),high=roof+1;
        const int oldBase=col.m_baseZ,oldEnd=oldBase+col.m_size;
        int lower=(std::min)(oldBase,low);
        if(lower<oldBase || high>=oldEnd) {
            col.resize((std::max)(oldEnd,high+1)-lower,oldBase-lower);
            for(int z=lower;z<oldBase;++z)col.m_blocks[z-lower]=blackGlass;
        }
        auto put=[&](int z,const Block &b){col.m_blocks[z-col.m_baseZ]=b;};
        unsigned grain=wollay::landHash(179,x/2,y/2)%13;
        Block breccia(Color(76+grain,69+grain,84+grain),BlockRock|inside);
        if(surfaceZ<floor)for(int z=surfaceZ+1;z<floor;++z)put(z,breccia);
        if(wall) {
            for(int z=floor-1;z<=roof;++z) {
                const int vein=(u*3+v*2+z+64)%13;
                put(z,vein==0?Block(Color(84,133,156),13|inside):breccia);
            }
            continue;
        }
        put(floor-1,blackGlass);put(floor,fracture::hot(u,v)?warmSeam:breccia);
        for(int z=floor+1;z<roof;++z) {
            const int h=z-floor;
            if(fracture::glassRib(u,v,h)) {
                bool face=(u+2*v+h)%5==0;
                put(z,Block(face?Color(124,180,187):Color(79,116,145),(face?13:BlockRock)|inside));
            } else put(z,open);
        }
        put(roof,blackGlass);
        if(roof>=surfaceZ && u>4)put(roof+1,Block(Color(92+grain,88+grain,94+grain),BlockRock));
    }
    for(const auto &lamp:fracture::lamps) {
        if(lamp.faceU==lamp.u && lamp.faceV==lamp.v)continue; // The existing amber seam remains hot.
        const int x=f.x+sx*lamp.faceU,y=f.y+sy*lamp.faceV;
        auto &col=zone.m_fields[(y&255)*256+(x&255)];
        const int index=f.z+fracture::lampHeight(lamp)-col.m_baseZ;
        if(index>=0 && index<col.m_size && col.m_blocks[index].isSolid())
            col.m_blocks[index]=Block(Color(lamp.red,lamp.green,lamp.blue),13|inside);
    }
}
bool flat(World &w,Zone &zone,int x,int y,int base)
{
    for (int dx=-4;dx<=4;dx++) for (int dy=-4;dy<=3;dy++) {
        int height=surface(zone,x+dx,y+dy);
        if (std::abs(height-base)>1 || !wildGround(w.getBlock(x+dx,y+dy,height,&zone).blockType())) return false;
    }
    return true;
}
constexpr unsigned RelicMark=0x4d520000u;
Item relic(int part)
{
    Item item;
    item.category=part==Meridian?ItemCategoryNeck:ItemCategoryMaterial;
    item.id=part==Meridian?0:static_cast<unsigned char>(195+part);
    item.modifier=RelicMark+part;
    item.material=part==Meridian?ItemMaterialSilver:0;
    item.rarity=part==Meridian?3:1;
    return item;
}
const wchar_t *const relicNames[]={L"Emberglass Cinder",L"Vesper Glass",L"Meridian Crescent",L"Meridian Pendulum"};
const char *const relicFiles[]={"zzzzzzzz-meteor-cinder.cub","zzzzzzzz-meteor-glass.cub",
    "zzzzzzzz-meteor-crescent.cub","zzzzzzzz-meteor-pendulum.cub"};
bool landing(World &w,Zone &zone,int part,Point &target)
{
    const auto &f=zone.m_skyFeature;
    constexpr int arms[][2]={{-8,-5},{7,-7},{8,5}};
    int cx=f.x+arms[part][0],cy=f.y+arms[part][1];
    for (int radius=0;radius<=3;++radius) for(int dy=-radius;dy<=radius;++dy) for(int dx=-radius;dx<=radius;++dx) {
        if ((std::max)(std::abs(dx),std::abs(dy))!=radius) continue;
        int x=cx+dx,y=cy+dy,z=surface(zone,x,y);
        if (z<1 || std::abs(z-f.z)>9 || !wildGround(w.getBlock(x,y,z,&zone).blockType()) ||
            w.getBlock(x,y,z+1,&zone).blockType()!=BlockAir || w.getBlock(x,y,z+2,&zone).blockType()!=BlockAir) continue;
        target=Point(x,y,z)+Point(.5f,.5f,1.15f);
        return true;
    }
    // A tree or a later structure can cover the original landing shoulder.
    // The three entrance stones have separate seats for displaced shards.
    int x=f.x+part-1,y=f.y-4,z=f.z;
    for(int offset=1;offset>=-1;--offset) {
        int h=z+offset;
        if (!w.getBlock(x,y,h,&zone).isSolid() || w.getBlock(x,y,h+1,&zone).blockType()!=BlockAir ||
            w.getBlock(x,y,h+2,&zone).blockType()!=BlockAir) continue;
        target=Point(x,y,h)+Point(.5f,.5f,1.15f);
        return true;
    }
    return false;
}
bool deposit(World &w,Zone &zone,int day,int part,const Point &target)
{
    auto &f=zone.m_skyFeature;
    std::string zoneName="zone"+std::to_string(zone.m_position[0])+"_"+std::to_string(zone.m_position[1]);
    std::string key="nova/meteor/v1/"+zoneName;
    if (!f.showerLoaded) {
        BytesIO saved; bool found=false;
        if (!w.m_database.readOptional(key,saved,found)) return false;
        if (found) {
            if (saved.size()!=2*sizeof(int)) return false;
            int night,mask; saved.read(&night,sizeof(night));saved.read(&mask,sizeof(mask));
            if (mask<0 || mask>7 || night< -1) return false;
            f.showerNight=night;f.landed=mask;
        }
        f.showerLoaded=true;
    }
    if (day<f.showerNight || (day==f.showerNight && (f.landed&(1<<part)))) return false;
    bool alreadyThere=false;
    for (const auto &previous:zone.m_items)
        if(relicIndex(previous.item)==part && previous.position==target) {alreadyThere=true;break;}
    const bool priorModified=zone.m_modified;
    if (!alreadyThere) {
        Zone::ZoneItem found;
        found.item=relic(part);found.position=target;found.rotation=float(part*93+17);
        found.scale=1.f/12.f;found.dropDay=-1;
        zone.m_items.push_back(found);
    }
    zone.m_modified=true;
    const int mask=(day==f.showerNight?f.landed:0)|(1<<part);
    BytesIO record,terrain;
    record.write(&day,sizeof(day));record.write(&mask,sizeof(mask));
    Serializer(&terrain).saveZone(&zone);
    if (!w.m_database.writePair(key,record,zoneName,terrain)) {
        if (!alreadyThere) zone.m_items.pop_back();
        zone.m_modified=priorModified;
        return false;
    }
    f.showerNight=day;f.landed=mask;
    return !alreadyThere;
}
void fallingRelics(World &w,Zone &zone,const Sky &s,int time,ServerUpdates &out)
{
    auto &f=zone.m_skyFeature;
    if(s.weather!=Weather::Meteor) return;
    int day=showerDay(s);
    for(int part=Cinder;part<Meridian;++part) {
        const int left=untilImpact(s,time,impactMinute(part));
        if (left>3*60000 || (left<=0 && f.showerLoaded && day==f.showerNight && (f.landed&(1<<part)))) continue;
        Point impact;
        if (!fragmentSeat(w,zone,part,impact)) continue;
        const auto &hue=shardColors[part];
        ServerUpdates::ParticlePacket p;
        p.color={hue[0],hue[1],hue[2],.94f};p.type=ParticleGlow;p.acceleration={0,0,.9f};p.count=3;p.spread=.12f;
        if (left>0) {
            for(int i=0;i<6;++i) {
                p.position=fragmentPath(impact,part,left,i);
                p.size=.68f-.09f*i;out.particles.push_back(p);
            }
            continue;
        }
        if (!deposit(w,zone,day,part,impact)) continue;
        out.items.emplace_back(zone);
        // A late arrival finds cool relics. Only a witnessed fall gives off a flash and report.
        if (left>=-60000) {
            p.position=impact;p.count=25;p.spread=1.35f;p.size=.35f;out.particles.push_back(p);
            ServerUpdates::SoundPacket sound;sound.sound=SoundSmashHit2;sound.pitch=.65f+part*.17f;
            sound.position=plasma::Vector<3,float>(impact);sound.volume=.75f;out.sounds.push_back(sound);
        }
    }
}
bool same(const Block &a,const Block &b)
{
    return a.type==b.type && (a.blockType()==BlockAir || a.color==b.color);
}
}

bool fragmentSeat(World &w,Zone &zone,int part,StarPoint &out)
{
    return part>=Cinder && part<Meridian && zone.m_skyFeature.kind==Site::FallVault &&
           landing(w,zone,part,out);
}
bool craterGlow(World &w,Zone &zone,int x,int y,int &rim)
{
    if(x<0 || y<0 || x/256!=zone.m_position[0] || y/256!=zone.m_position[1] ||
       (x&255)==255 || (y&255)==255)return false;
    // Look for the four lit floor stones at the foot of this crater's shaft.
    const auto &field=zone.m_fields[(y&255)*256+(x&255)];
    const int top=surface(zone,x,y);
    for(int z=top;z>=top-14 && z>=field.m_baseZ;--z) {
        bool allFour=true;
        for(int dy=0;dy<2 && allFour;++dy)for(int dx=0;dx<2;++dx) {
            const auto tile=w.getBlock(x+dx,y+dy,z,&zone);
            if(tile.type!=(13|(1<<BlockFlagInterior)) || tile.color!=Color(255,224,148)) {
                allFour=false;break;
            }
        }
        if(allFour){rim=z+10;return true;}
    }
    return false;
}
int relicIndex(const Item &item)
{
    if (item.modifier<RelicMark || item.modifier>=RelicMark+RelicCount) return -1;
    int part=int(item.modifier-RelicMark);
    Item pattern=relic(part);
    return pattern.category==item.category && pattern.id==item.id && pattern.material==item.material?part:-1;
}
const wchar_t *relicName(const Item &item)
{
    int part=relicIndex(item);return part<0?wonders::keepsakeName(item):relicNames[part];
}
int relicSprite(const Item &item)
{
    int part=relicIndex(item);
    if(part<0)return wonders::keepsakeSprite(item);
    return nova::modelSlot("zz-nova-fieldcraft",relicFiles[part],part==Meridian?SpriteQuestItemAmulet02:SpriteRubyNugget);
}
bool relicFormula(const Item &item,Formula &formula)
{
    if (relicIndex(item)!=Meridian) return false;
    formula.workstationRequired=WorkstationWorkbench;
    for (int part=Cinder;part<Meridian;++part) formula.ingredients.push_back({relic(part),1});
    return true;
}
Item meteorRelic(int part)
{
    return relic((std::max)(int(Cinder),(std::min)(int(Crescent),part)));
}
// 2.2.39: a great fall opens its crater only in plain open country: natural
// ground within three blocks of level for nine blocks round, nothing standing
// on it, solid under the middle for twelve blocks, no town, no older wonder.
bool craterGround(World &w,Zone &zone,int x,int y,int &z)
{
    if(x<0 || y<0 || x/256!=zone.m_position[0] || y/256!=zone.m_position[1])return false;
    if((x&255)<12 || (x&255)>243 || (y&255)<12 || (y&255)>243)return false;
    const int h=surface(zone,x,y);
    if(h<6 || h>1600)return false;
    if(auto *r=w.getRecord(x/BlocksPerSceneryRecord,y/BlocksPerSceneryRecord)) {
        if(r->kind==Region::Record::SceneryCity) {
            const float dx=float(x-int(r->center[0])),dy=float(y-int(r->center[1]));
            if(dx*dx+dy*dy<(r->radius+128.f)*(r->radius+128.f))return false;
        }
    }
    const auto &site=zone.m_skyFeature;
    if(site.kind!=Site::None && std::abs(site.x-x)<48 && std::abs(site.y-y)<48)return false;
    if(zone.m_omen.kind!=omen::Quiet && std::abs(zone.m_omen.x-x)<56 && std::abs(zone.m_omen.y-y)<56)return false;
    if(!zone.m_buildings.empty() || !zone.m_houses.empty())return false;
    for(int dy=-9;dy<=9;++dy)for(int dx=-9;dx<=9;++dx) {
        if(dx*dx+dy*dy>81)continue;
        const int top=surface(zone,x+dx,y+dy);
        if(std::abs(top-h)>3 || !wildGround(w.getBlock(x+dx,y+dy,top,&zone).blockType()))return false;
        for(int up=1;up<=3;++up)if(w.getBlock(x+dx,y+dy,top+up,&zone).blockType()!=BlockAir)return false;
        if(dx*dx+dy*dy<=25)for(int down=1;down<=12;++down)
            if(!w.getBlock(x+dx,y+dy,top-down,&zone).isSolid())return false;
    }
    z=h;
    return true;
}
void learnMeridian(Creature &c)
{
    if (!c.m_playerData) return;
    Item pendulum=relic(Meridian);
    if (c.knowsFormula(pendulum)) return;
    for (const auto &tab:c.m_inventory.m_inventoryTabs) for (const auto &stack:tab) {
        int part=relicIndex(stack.item);
        if (stack.quantity>0 && part>=0 && part<Meridian) {
            c.m_playerData->knownFormulas.push_back(pendulum);
            return;
        }
    }
}
bool pendulum(World &w,const Feature &f,const Sky &s,const Creature &c,ServerUpdates &out)
{
    if (!w.m_livingGeography || (f.kind!=Site::FallVault && f.kind!=Site::StarVault) ||
        (s.minute<18*60 && s.minute>=5*60) || c.m_entityData.hp<=0 || relicIndex(c.m_entityData.equipment.neck)!=Meridian) return false;
    auto target=Point(f.x,f.y-4,f.z+2);
    auto delta=plasma::Vector<3,float>(target-c.m_entityData.position);
    float distance=delta.length();
    if (distance>80.f) return false;
    if (distance>1.f && w.m_clock/5000!=(w.m_clock-500)/5000) {
        ServerUpdates::ParticlePacket p;
        p.type=ParticleGlow;p.color={.74f,.88f,1.f,.82f};p.count=2;p.spread=.11f;p.size=.13f;p.acceleration={0,0,.5f};
        for(int i=1;i<=4;++i) {
            p.position=c.m_entityData.position+Point(delta*(i*.9f/distance))+Point(0,0,1.45f);
            out.particles.push_back(p);
        }
        ServerUpdates::SoundPacket sound;sound.sound=SoundMagic0256;sound.pitch=f.kind==Site::FallVault?.87f:1.14f;
        sound.volume=.24f;sound.position=plasma::Vector<3,float>(p.position);out.sounds.push_back(sound);
    }
    return distance<6.f;
}
int vaultSong(unsigned seed,const Feature &f)
{
    if(f.kind==Site::Seedbed)return 3; // The marsh song carries rain.
    return int(wollay::landHash(seed^0x534f4e47u,f.x/256,f.y/256)%4u);
}
bool seedbedSky(World &w,Zone &zone,int x,int y,int flowerZ) {
    auto *field=w.getField(x,y,&zone);
    if(!field || w.getBlock(x,y,flowerZ-1,&zone).blockType()!=BlockSand)return false;
    const auto &root=w.getBlock(x,y,flowerZ,&zone);
    if(root.blockType()!=BlockAir) {
        bool ownBud=false;
        for(const auto &cell:zone.m_skyCells)
            if(cell.x==x && cell.y==y && cell.z==flowerZ && same(root,cell.changed)){ownBud=true;break;}
        if(!ownBud)return false;
    }
    for(int i=(std::max)(0,flowerZ+1-field->m_baseZ);i<field->m_size;++i)
        if(field->m_blocks[i].isSolid() || field->m_blocks[i].blockType()==BlockWater)return false;
    return true;
}
bool songOpens(World &w,const Feature &f,const Sky &s,const Creature &c,ServerUpdates &out)
{
    constexpr int UntaughtCall=4; // travel::FirstBreath: a fresh pipe's plain call
    if(!w.m_livingGeography || (f.kind!=Site::StarVault && f.kind!=Site::Seedbed) || c.m_entityData.hp<=0 ||
       !c.m_travelHasPlayed || c.m_travelMelody<0 || c.m_travelMelody>=UntaughtCall)return false;
    if(f.kind==Site::StarVault && s.minute<18*60 && s.minute>=5*60)return false;
    if(f.kind==Site::Seedbed) {
        auto *z=w.zone(f.x/256,f.y/256);
        if(!z || s.season==Season::Winter || f.seedbedWet ||
           !seedbedSky(w,*z,f.x,f.y+1,f.cactusFloor+1))return false;
    }
    const int since=w.getClock()-c.m_travelSongStart;
    if(since<0 || since>300000)return false;
    const auto target=Point(f.x,f.y-(f.kind==Site::StarVault?4:0),f.z+2);
    if(plasma::Vector<3,float>(target-c.m_entityData.position).squaredLength()>12.f*12.f)return false;
    if(f.kind==Site::Seedbed && !w.interactionLine(c.m_entityData.position+Point(0,0,.3f*c.m_entityData.appearance.size[2]),target,13.f))return false;
    const bool answered=c.m_travelMelody==vaultSong(w.m_generationSeed,f);
    // The stones (or the sand) answer the phrase once, low for a wrong tune.
    if(since>=500 && since<1000 && w.m_clock/500!=(w.m_clock-500)/500) {
        ServerUpdates::SoundPacket note;note.position=plasma::Vector<3,float>(target);
        note.sound=SoundMagic0256;note.pitch=answered?1.26f:.62f;note.volume=answered?.34f:.18f;
        out.sounds.push_back(note);
    }
    if(!answered)return false;
    if(f.kind==Site::Seedbed && w.m_clock/500!=(w.m_clock-500)/500) {
        ServerUpdates::ParticlePacket shower;
        shower.type=ParticleRain;shower.count=6;shower.spread=2.6f;shower.size=.06f;
        shower.position=Point(f.x,f.y,f.z+9);shower.acceleration={0,0,-9.f};
        shower.color={.62f,.70f,.82f,.75f};out.particles.push_back(shower);
    }
    return true;
}
#include "RiverIce.inl"

void seedSite(World &w,Zone &zone,bool settled,int level)
{
    if (settled || !w.m_hasMarketWard) return;
    int zx=zone.m_position[0],zy=zone.m_position[1];
    unsigned key=wollay::landHash(unsigned(w.m_generationSeed)^0x515ad3u,zx,zy);
    if (key%11>2) return;
    Site kind=Site(1+(key/11)%6);
    const bool wildMargins=w.m_marketTerritories>=2;
    const int probes=wildMargins && (kind==Site::Ford || kind==Site::Seedbed)?96:24;
    for (int i=0;i<probes;i++) {
        unsigned k=wollay::landHash(key,i,15);
        int x=zx*256+16+int(k%224),y=zy*256+16+int((k>>12)%224);
        if (x<0 || y<0) continue;
        int z=surface(zone,x,y);
        if (z<-32 || z>1800) continue;
        int type=w.getBlock(x,y,z,&zone).blockType();
        bool tidalBed=wildMargins && kind==Site::Ford && z<0 && (type==BlockWet || type==BlockSolid);
        if(!wildGround(type) && !tidalBed)continue;
        if(wildMargins && voices::occupiesProcession(wollay::crownPlan(w.m_generationSeed,true),x,y))continue;
        if (kind==Site::Ford) {
            if (z < -5 || z >= 0 || w.getBlock(x,y,0,&zone).blockType()!=BlockWater) continue;
            // A shoal beside actual land can freeze. Open ocean never becomes an ice shelf.
            bool bank=false;
            for (int d:{-10,10}) if (surface(zone,x+d,y)>0 || surface(zone,x,y+d)>0) bank=true;
            if (!bank) continue;
            for (int dx=-4;dx<=4;dx++) for (int dy=-2;dy<=2;dy++) {
                auto water=w.getBlock(x+dx,y+dy,0,&zone);
                if (water.blockType()!=BlockWater) continue;
                auto ice=Block(w.m_livingGeography?angling::floeColor(dx,dy,key):Color(152,201,218),BlockSnow);
                ice.type|=water.type & BlockFlagMask;
                addCell(w,zone,x+dx,y+dy,0,water,ice);
            }
        } else {
            if (z<1) continue;
            if(kind==Site::Seedbed) {
                if(type!=BlockSand)continue;
                if(w.m_livingGeography) {
                    const int root=surface(zone,x,y+1);
                    if(root<1 || std::abs(root-z)>2 || !seedbedSky(w,zone,x,y+1,root+1))continue;
                }
            }
            if ((kind==Site::StarVault || kind==Site::FallVault) && !flat(w,zone,x,y,z)) continue;
        }
        Feature &f=zone.m_skyFeature;
        f.kind=kind;f.x=x;f.y=y;f.z=z;
        if (kind==Site::StarVault || kind==Site::FallVault) vault(w,zone,f);
        if (kind==Site::FallVault) {
            int oreX=x,oreY=y+1,oreZ=z+1;
            if(w.m_livingGeography) {
                cutFall(zone,f);
                oreX=x+fracture::OreU*fracture::sign(x);oreY=y+fracture::OreV*fracture::sign(y);
                oreZ=z+fracture::section(fracture::OreU,fracture::OreV).floor+1;
            }
            spawn(zone,oreX,oreY,oreZ,RaceRubyDeposit,SkyMineral,"Fallen star vein",level,HostilityAttackableObject);
        }
        if (kind==Site::Thunderglass) {
            spawn(zone,x,y,z+1,RaceDjinn,StormActor,"Lightning Elemental",level,HostilityEnemy);
            const int perch=surface(zone,x+1,y);
            const bool onBank=std::abs(perch-z)<=2 && wildGround(w.getBlock(x+1,y,perch,&zone).blockType());
            spawn(zone,onBank?x+1:x,y,(onBank?perch:z)+1,RaceOwl,MistWalker,"Mist Owl",level,HostilityFriendlyNpc);
        }
        if (kind==Site::Migrants) {
            // The same species occupies low feeding grounds in spring and high roosts in autumn.
            int tag=z>=48 ? AutumnBird : SpringBird;
            // 2.2.9: wild crows are Alpha's peaceful wildlife (hostility "enemy", peaceful race), so
            // they can be struck like any vanilla crow; as friendly NPCs no blow could land on them.
            for (int d:{-2,0,2}) spawn(zone,x+d,y,surface(zone,x+d,y)+1,RaceCrow,tag,"Wayfaring Crow",level,HostilityEnemy);
        }
        if (kind==Site::Seedbed) {
            for (int d:{-2,0,2}) {
                int h=surface(zone,x+d,y);
                if (h<1 || w.getBlock(x+d,y,h,&zone).blockType()!=BlockSand) continue;
                if(w.m_livingGeography && !seedbedSky(w,zone,x+d,y,h+1))continue;
                auto bud=Block(Color(203,104+unsigned(d+2)*9,141),BlockLeaves);
                addCell(w,zone,x+d,y,h+1,air,bud);
            }
            f.cactusFloor=surface(zone,x,y+1);
            spawn(zone,x,y+1,f.cactusFloor+1,RaceCactus,SandFlower,"Desert Bloom",level,HostilityAttackableObject);
        }
        return;
    }
    if (kind==Site::Ford && w.m_livingGeography) findInlandFord(w,zone,key);
}

void lightFracture(const Zone &zone,Field &col,int x,int y) {
    const auto &f=zone.m_skyFeature;
    const int u=(x-f.x)*fracture::sign(f.x),v=(y-f.y)*fracture::sign(f.y);
    const auto c=fracture::section(u,v);
    if(!c.open())return;
    const int frost=(std::max)(0,127-4*(std::abs(u-29)+std::abs(v-6)));
    const int heat=(std::max)(0,146-6*(std::abs(u-20)+std::abs(v-27)));
    for(int z=f.z+c.floor+1;z<f.z+c.roof;++z){
        int i=z-col.m_baseZ;if(i<0 || i>=col.m_size)continue;
        auto &b=col.m_blocks[i];if(b.isSolid() || !b.isInterior())continue;
        b.color[0]=(std::max)(int(b.color[0]),fracture::brightness(u,v,z-f.z));
        b.color[1]=(std::max)(int(b.color[1]),60+frost/3+heat/7);
        b.color[2]=(std::max)(int(b.color[2]),70+frost/2);
    }
}
bool mineralPresent(World &w,int tag,int x,int y,const Sky &s) {
    // 2.2.39: the charged storm's elementals and the fog's walkers keep to
    // their own seeded clocks (WonderNights.h), not to the weather enum.
    if(wonders::actor(tag) && (wonders::kindOf(tag)==wonders::Storm || wonders::kindOf(tag)==wonders::Fog))
        return wonders::lingering(unsigned(w.m_generationSeed),wonders::kindOf(tag),s,w.m_day,w.m_time);
    // Only one afternoon storm in three carries lightning elementals to the
    // thunderglass fields. The choice belongs to the whole world's storm, not
    // to a zone, so a pursuing elemental cannot vanish at a boundary.
    if(tag==StormActor && w.m_livingGeography && present(tag,s))
        return wollay::landHash(unsigned(w.m_generationSeed)^0x73746f72u,s.day,41)%3u==0;
    if(tag==SandFlower && w.m_livingGeography) {
        auto *z=w.zone(x/256,y/256);if(!z)return false;
        const auto &f=z->m_skyFeature;
        return f.kind==Site::Seedbed && f.last>=0 && (f.last&1) && std::abs(x-f.x)<=3 &&
               std::abs(y-f.y)<=3 && seedbedSky(w,*z,f.x,f.y+1,f.cactusFloor+1);
    }
    if(present(tag,s))return true;
    if(tag!=SkyMineral || !w.m_livingGeography)return false;
    auto *z=w.zone(x/256,y/256);
    return z && z->m_skyFeature.fracture && z->m_skyFeature.last>=0 && (z->m_skyFeature.last&1);
}
void mineGlass(World &w,Creature &ore,Creature *owner,std::set<Zone*> *changed) {
    wonders::fallen(w,ore,owner,changed);
    if(ecology::campFallen(w,ore,owner))return;
    if(w.m_client || !w.m_livingGeography || ore.m_entityData.questZone[2]!=SkyMineral)return;
    const auto &p=ore.m_entityData.position;auto *z=w.zone(int(p[0])/256,int(p[1])/256);
    if(!z || !z->m_skyFeature.fracture || !fracture::occupies(z->m_skyFeature,int(p[0]),int(p[1]),int(p[2])))return;
    w.dropReservedItem(relic(Glass),p,0.f,1.f,changed,owner);
}
void snapshotSkyGate(World &w,Zone &zone,ServerUpdates &out) {
    if(!zone.m_skyFeature.fracture && !(w.m_livingGeography && (zone.m_skyFeature.kind==Site::StarVault || zone.m_skyFeature.kind==Site::Ford || zone.m_skyFeature.kind==Site::Seedbed)))return;
    for(const auto &cell:zone.m_skyCells) {
        Zone::CubeChange change;change.day=w.m_day;change.position={cell.x,cell.y,cell.z};
        change.block=w.getBlock(cell.x,cell.y,cell.z,&zone);out.blocks.push_back(change);
    }
}
bool belongs(const Zone &zone,int x,int y,int z)
{
    const auto &s=zone.m_skyFeature;
    if (std::abs(x-s.x)>4 || y<s.y-4 || y>s.y+3) return false;
    for (auto &c:zone.m_skyCells) if (c.x==x && c.y==y && c.z==z) return true;
    return false;
}
void moveWeather(World &w,Zone &zone,const Sky &sky,ServerUpdates *out,bool occupied)
{
    auto &f=zone.m_skyFeature;
    if (zone.m_skyCells.empty()) return;
    bool active=shifted(f.kind,sky);
    bool vault=f.kind==Site::FallVault || f.kind==Site::StarVault;
    if (occupied && vault) active=true; // A traveler can finish leaving after the sky recedes.
    const bool seedbed=w.m_livingGeography && f.kind==Site::Seedbed;
    unsigned petals=0;
    if(seedbed) {
        if(f.seedbedDay!=sky.day || f.seedbedQuarter!=sky.minute/15) {
            f.seedbedDay=sky.day;f.seedbedQuarter=sky.minute/15;
            f.seedbedWet=sandRain(unsigned(w.m_generationSeed),sky,f.x,f.y);
        }
        active=sky.season!=Season::Winter && (f.seedbedWet || occupied) &&
               seedbedSky(w,zone,f.x,f.y+1,f.cactusFloor+1);
        if(active)for(size_t i=0;i<zone.m_skyCells.size() && i<3;++i) {
            const auto &c=zone.m_skyCells[i];
            if(seedbedSky(w,zone,c.x,c.y,c.z))petals|=1u<<i;
        }
        active=active && petals!=0;
    } else if(occupied && f.kind==Site::Seedbed)active=true;
    int state=int(active) | (int(sky.season==Season::Winter)<<1) | int(petals<<2);
    if (f.last==state) return;
    const bool waking=out && w.m_livingGeography && f.kind==Site::StarVault && f.last>=0 && !(f.last&1) && active;
    f.last=state;
    for (auto &c:zone.m_skyCells) {
        const auto current=w.getBlock(c.x,c.y,c.z,&zone);
        const auto index=&c-zone.m_skyCells.data();
        const bool opens=seedbed?(index<3 && (petals&(1u<<index))!=0):
                         c.lintel?sky.season==Season::Winter:active;
        const Block &desired=opens?c.changed:c.ordinary;
        if (same(current,desired) || (!same(current,c.ordinary) && !same(current,c.changed))) continue;
        w.setBlock(c.x,c.y,c.z,desired,&zone);
        if (out) {
            Zone::CubeChange change;
            change.position={c.x,c.y,c.z};change.block=desired;change.day=w.m_day;
            out->blocks.push_back(change);
        }
    }
    if(waking && w.getBlock(f.x,f.y-3,f.z+2,&zone).blockType()==BlockAir) {
        ServerUpdates::SoundPacket sound;
        sound.position={float(f.x),float(f.y-3),float(f.z+3)};
        sound.sound=stars::Chime;sound.pitch=1.f;sound.volume=.50f;out->sounds.push_back(sound);
    }
}
void weatherParticles(World &w,Zone &zone,const Sky &s,int time,int clock,ServerUpdates &out)
{
    const auto &f=zone.m_skyFeature;
    if (f.kind==Site::None) return;
    unsigned tick=unsigned(clock)/500;
    ServerUpdates::ParticlePacket p;
    p.position=Point(f.x,f.y,f.z+2);
    p.type=ParticleGlow;p.size=.32f;p.count=4;p.spread=.5f;p.acceleration={0,0,1};
    if(f.kind==Site::Seedbed && w.m_livingGeography && f.last>=0 && (f.last&1) && tick%5==0 && !zone.m_skyCells.empty()) {
        const auto &c=zone.m_skyCells[(tick/5)%zone.m_skyCells.size()];
        if(!same(w.getBlock(c.x,c.y,c.z,&zone),c.changed))return;
        const unsigned puff=wollay::landHash(w.m_generationSeed,tick/5,c.x+c.y);
        p.type=ParticleLitCube;p.count=2;p.spread=.18f;p.size=.045f;
        p.position=Point(c.x,c.y,c.z)+Point(.5f,.5f,1.04f);
        p.acceleration={.5f+float(puff&7)*.03f,float(int((puff>>4)&7)-3)*.08f,.24f};
        p.color={.93f,.74f,.41f,.68f};out.particles.push_back(p);
    } else if (f.kind==Site::FallVault && w.m_livingGeography) {
        fallingRelics(w,zone,s,time,out);
        if(f.fracture && (f.last&1) && tick%5==0) {
            int x=f.x+19*fracture::sign(f.x),y=f.y+27*fracture::sign(f.y);
            p.position=Point(x,y,f.z-22)+Point(.5f,.5f,.1f);p.color={1.f,.50f,.16f,.65f};
            p.count=3;p.size=.16f;p.spread=.75f;p.acceleration={0,0,.65f};out.particles.push_back(p);
            if(tick%45==0) {
                ServerUpdates::SoundPacket note;note.sound=SoundFireHit;note.volume=.20f;note.pitch=.60f;
                note.position=plasma::Vector<3,float>(p.position);out.sounds.push_back(note);
            }
        }
        if(tick%8==0) for(const auto &stone:zone.m_items) {
            int part=relicIndex(stone.item);
            if(part<0 || part>=Meridian || std::abs(int(stone.position[0])-f.x)>16 || std::abs(int(stone.position[1])-f.y)>16) continue;
            const auto &hue=shardColors[part];
            p.position=stone.position+Point(0,0,.5f);p.size=.16f;p.count=2;p.spread=.24f;
            p.color={hue[0],hue[1],hue[2],.65f};out.particles.push_back(p);
        }
    } else if (f.kind==Site::FallVault && s.weather==Weather::Meteor) {
        int before=20*Hour+60000-time;
        if (before<0 || before>60000) return;
        float t=before/60000.f;
        for (int i=0;i<5;i++) {
            float tail=t+i*.018f;
            p.position={Fixed(f.x+tail*43),Fixed(f.y-tail*12),Fixed(f.z+4+tail*64)};
            p.color={1.f,.57f+i*.045f,.25f,.95f};p.size=.75f-i*.09f;
            out.particles.push_back(p);
        }
        if (before<6000) {
            ServerUpdates::SoundPacket snd;snd.position={float(f.x),float(f.y),float(f.z)};
            snd.sound=SoundSmashHit2;snd.pitch=.55f;snd.volume=.83f;out.sounds.push_back(snd);
        }
    } else if(f.kind==Site::Thunderglass && present(MistWalker,s) &&
              (tick+wollay::landHash(w.m_generationSeed,f.x,f.y)%47u)%47u==0) {
        for(const auto *nest:zone.m_spawns) {
            if(!nest || nest->questZone[2]!=MistWalker)continue;
            auto *owl=w.creatureByID(nest->creatureId);
            if(!owl || owl->m_entityData.hp<=0)break;
            const auto &perch=owl->m_entityData.position;
            float cover=morningMist(s,w.m_generationSeed,time,perch[0].raw/65536.,perch[1].raw/65536.);
            if(cover>.36f) {
                ServerUpdates::SoundPacket call;
                call.position=plasma::Vector<3,float>(perch);call.position[2]+=.8f;
                call.sound=tick/47%2?SoundOwl1:SoundOwl2;call.volume=.33f;call.pitch=.87f;
                out.sounds.push_back(call);
            }
            break;
        }
    } else if (f.kind==Site::Thunderglass && present(StormActor,s) && tick%13==0) {
        for (int i=0;i<7;i++) {
            p.position={Fixed(f.x+int(wollay::landHash(tick,i,f.y)%3)-1),Fixed(f.y),Fixed(f.z+1+i*2)};
            p.color={.59f,.78f,1.f,.96f};out.particles.push_back(p);
        }
        ServerUpdates::SoundPacket snd;snd.position={float(f.x),float(f.y),float(f.z)};
        snd.sound=SoundMagic0256;snd.pitch=.56f;snd.volume=.64f;out.sounds.push_back(snd);
    } else if (f.kind==Site::StarVault && f.last>=0 && (f.last&1) && tick%4==0) {
        p.position=Point(f.x+int((tick/4)%5)-2,f.y+2,f.z+2)+Point(.5f,.71f,.8f);
        p.color={.35f,.94f,.8f,.8f};out.particles.push_back(p);
    }
}

void light(const Sky &s,plasma::Vector<4,float>& low,plasma::Vector<4,float>& mid,
           plasma::Vector<4,float>& high,plasma::Vector<4,float>& fog,plasma::Vector<4,float>& sun)
{
    if (!s.intensity) return;
    const float hues[][3]={{1,1,1},{.14f,.18f,.28f},{.58f,.09f,.08f},{.67f,.71f,.70f},{.14f,.75f,.56f},{.21f,.21f,.45f}};
    const auto &h=hues[int(s.weather)];
    for (int ch=0;ch<3;ch++) {
        float t=s.intensity;
        low[ch]+=(h[ch]-low[ch])*.44f*t;
        mid[ch]+=(h[ch]-mid[ch])*(s.weather==Weather::Aurora?.57f:.26f)*t;
        high[ch]+=(h[ch]-high[ch])*.14f*t;
        fog[ch]+=(h[ch]-fog[ch])*(s.weather==Weather::Mist?.8f:.27f)*t;
        sun[ch]+=(h[ch]-sun[ch])*.20f*t;
    }
}
} // namespace sky
namespace storm {
// Kept in WollaySky.cpp because client and server both compile it.
bool strikePoint(World &w,const Bolt &b,int &x,int &y,int &z)
{
    auto recordAt=[&](int col,int row){return w.getRecord(col,row);};
    if(inTownShelter(b.x,b.y,recordAt)) return false;
    int best=-100000;
    unsigned h=b.hash;
    for (int i=0;i<10;++i) {
        h=wollay::landHash(h,i,b.x^b.y);
        const int cx=b.x+int(h%97u)-48,cy=b.y+int((h>>8)%97u)-48;
        if (cx<0 || cy<0) continue;
        auto *zone=w.zone(cx/BlocksPerZone,cy/BlocksPerZone);
        auto *field=zone?w.getField(cx,cy,zone):nullptr;
        if (!field || !field->m_size) continue;
        if (snowShare(field->temperature)>.5f || inTownShelter(cx,cy,recordAt)) continue;
        int top=field->m_size-1;
        while (top>=0 && !field->m_blocks[top].isSolid()) --top;
        if (top<0) continue;
        const int ground=field->m_baseZ+top+1;
        if (ground>best) {best=ground;x=cx;y=cy;}
    }
    if (best<=-100000) return false;
    z=best;
    return true;
}
} // namespace storm
namespace sky {

namespace {
using StrikePoint=plasma::Vector<3,Fixed>;
bool exposedToBolt(World &w,const StrikePoint &top,const Creature &actor) {
    const auto &pos=actor.m_entityData.position;
    const plasma::Vector<3,float> gap(pos-top);
    if(gap[2]<-3.f || gap[2]>6.f || gap[0]*gap[0]+gap[1]*gap[1]>storm::StrikeRadius*storm::StrikeRadius)return false;
    if(ecology::sheltered(w,int(pos[0]),int(pos[1]),int(pos[2])) ||
       storm::inTownShelter(int(pos[0]),int(pos[1]),[&](int x,int y){return w.getRecord(x,y);}))return false;
    return w.interactionLine(top+StrikePoint(0,0,Fixed(.55f)),pos,8.f);
}
void stirStrikeGround(World &w,int x,int y,int z,bool warning,bool charged,ServerUpdates &out) {
    const Block surface=w.getBlock(x,y,z-1,nullptr);
    const int type=surface.blockType();
    ServerUpdates::ParticlePacket grains;
    grains.position={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(z)+.12f};
    grains.type=ParticleLitCube;
    if(warning) {
        grains.color=charged?plasma::Vector<4,float>(.71f,.58f,.94f,.83f):plasma::Vector<4,float>(.58f,.75f,.90f,.82f);
        grains.count=4;grains.size=.13f;grains.spread=.32f;grains.acceleration={0,0,1.6f};
        ServerUpdates::SoundPacket snap;
        snap.sound=SoundArrowDestroy;snap.pitch=1.48f;snap.volume=.21f;snap.position=plasma::Vector<3,float>(grains.position);
        out.sounds.push_back(snap);
    } else {
        const bool crown=type==BlockLeaves || type==BlockTree;
        const bool hard=type==BlockRock || type==BlockRoad || type==BlockBuilding;
        grains.count=crown?8:hard?4:6;grains.size=crown?.18f:hard?.17f:.10f;
        grains.spread=crown?.82f:hard?.40f:.65f;grains.acceleration={0,0,crown?.65f:hard?1.8f:.95f};
        grains.color={surface.color[0]/255.f,surface.color[1]/255.f,surface.color[2]/255.f,.90f};
    }
    out.particles.push_back(grains);
}
bool witnessStrike(World &w,const std::list<Creature*> &players,const StrikePoint &top) {
    for(const auto *p:players)
        if(p && p->m_entityData.hp>0.f && w.interactionLine(top+StrikePoint(0,0,Fixed(.55f)),p->m_entityData.position,38.f))return true;
    return false;
}
}
// Thunderstorm lightning on the authority (2.2.6). For each 1,024-block cell
// around a traveler, the shared schedule (StormWeather.h) names rare strikes;
// one lands on the most exposed column near its centre and hurts whatever
// stands within four blocks in the open: travelers lose up to 30% of their
// health, other creatures up to 60%. Nobody under a roof or canopy, in a
// town, or in snow country is struck. Clients draw the bolt from the same
// schedule, so they need no packet.
void lightning(World &w,int dayBefore,int timeBefore,const std::list<Creature*> &players,std::set<Zone*> *changedZones,ServerUpdates &out)
{
    if(!w.m_hasMarketWard || players.empty() || !storm::continuousClock(dayBefore,timeBefore,w.m_day,w.m_time) ||
       (dayBefore==w.m_day && timeBefore/1000==w.m_time/1000))return;
    const auto skyNow=at(w.m_generationSeed,w.m_day,w.m_time);
    if (skyNow.weather!=Weather::Thunder) return;
    std::set<std::pair<int,int>> cells;
    for (const auto *p:players) {
        const int col=wollay::floorLand(int(p->m_entityData.position[0]),storm::Cell);
        const int row=wollay::floorLand(int(p->m_entityData.position[1]),storm::Cell);
        for (int dx=-1;dx<=1;++dx) for (int dy=-1;dy<=1;++dy) cells.insert({col+dx,row+dy});
    }
    for (const auto &cell:cells) {
        storm::Bolt bolt;
        auto due=[&](int lead){return storm::due(w.m_generationSeed,cell.first,cell.second,dayBefore,timeBefore,w.m_day,w.m_time,bolt,lead);};
        if(due(storm::WarningLead)) {
            int x=0,y=0,z=0;
            if(storm::strikePoint(w,bolt,x,y,z) && witnessStrike(w,players,StrikePoint(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(z))))
                stirStrikeGround(w,x,y,z,true,w.m_livingGeography && charged(w.m_generationSeed,w.m_day),out);
        }
        if(!due(0))continue;
        int x=0,y=0,z=0;
        if (!storm::strikePoint(w,bolt,x,y,z)) continue;
        const StrikePoint top(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(z));
        if(witnessStrike(w,players,top))stirStrikeGround(w,x,y,z,false,false,out);
        std::vector<long long> struck;
        for(const auto &entry:w.m_creatures) {
            const auto *c=entry.second;
            if(!c || c->m_entityData.hp<=0.f || !exposedToBolt(w,top,*c))continue;
            struck.push_back(entry.first);
        }
        for (long long id:struck) {
            Creature *c=w.creatureByID(id);
            if (!c || c->m_entityData.hp<=0.f) continue;
            const plasma::Vector<3,float> gap(c->m_entityData.position-top);
            const float closeness=1.f-.6f*(std::min)(1.f,std::sqrt(gap[0]*gap[0]+gap[1]*gap[1])/storm::StrikeRadius);
            const bool traveler=c->m_entityData.hostilityType==HostilityPlayer;
            HitPacket hit;
            hit.attackerId=0;
            hit.targetId=id;
            hit.position=c->m_entityData.position;
            hit.damage=c->maxHP()*(traveler?.30f:.60f)*closeness;
            hit.stunTime=traveler?600:900;
            w.applyHit(hit,&out,changedZones);
        }
    }
}
}}
