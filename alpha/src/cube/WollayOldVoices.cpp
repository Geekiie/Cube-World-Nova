#include "cube/WollayOldVoices.h"
#include "cube/OldCourtPlan.h"
#include "cube/TravelerIdentity.h"
#include "cube/WollaySky.h"
#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include "cube/Interaction.h"
#include "cube/Spawn.h"
#include "cube/ServerUpdates.h"
#include "cube/CreatureIds.h"
#include "cube/ItemIds.h"
#include "cube/RaceIds.h"
#include "cube/SoundIds.h"
#include "cube/BytesIO.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <set>

namespace cube { namespace voices {
namespace {
using Point=plasma::Vector<3,Fixed>;
using Color=plasma::Vector<3,unsigned char>;
const Color palette[][4]={
    {{50,76,81},{109,136,129},{173,147,78},{112,207,172}},
    {{120,103,87},{91,85,86},{176,135,93},{224,177,101}},
    {{193,203,196},{130,154,162},{216,189,129},{165,218,226}},
    {{103,96,90},{124,83,60},{174,125,66},{227,157,72}}
};
bool inside(const Zone &z,WardPoint q) { return q.u/256==z.m_position[0] && q.v/256==z.m_position[1]; }
Point point(WardPoint q,int z) { return {Fixed(q.u)+.5f,Fixed(q.v)+.5f,Fixed(z)}; }
int grade(World &w,const CrownPlan &p,int k)
{
    auto q=site(p,k,0,-96);
    return wollay::crownTravelGrade(w,p,q.u,q.v);
}
std::string alarmKey(int k) { return "nova/living-world/procession-alarm/"+std::to_string(k); }
void put(World &w,Zone &z,WardPoint q,int h,Color color,int kind,bool dry=false)
{
    Block b(color,static_cast<unsigned char>(kind|(dry?(1<<BlockFlagInterior):0)));
    w.setBlock(q.u,q.v,h,b,&z);
    if(dry) if(auto *f=w.getField(q.u,q.v,&z)) f->getMutableBlock(h-f->m_baseZ)=b;
}
void floorAt(World &w,Zone &z,WardPoint q,int h,Color color)
{
    auto *f=w.getField(q.u,q.v,&z);if(!f)return;
    int top=f->m_baseZ+f->m_size-1;
    for(int j=top;j>h;--j) put(w,z,q,j,{0,0,0},BlockAir,true);
    for(int j=top+1;j<h;++j) put(w,z,q,j,{114,106,95},BlockRock);
    put(w,z,q,h,color,BlockRoad);
}
void addStation(Zone &z,const CrownPlan &p,int k,int x,int y,int floor,int role,int model)
{
    auto q=site(p,k,x,y);if(!inside(z,q)) return;
    Zone::Object o;o.type=model;o.position=point(q,floor+1);o.rotation=0;o.size={2.0f,2.0f,2.5f};
    o.unused38=Mark|(k<<8)|role;z.m_objects.push_back(o);
}
void artifact(Zone &z,const CrownPlan &p,int k,int x,int y,int h)
{
    auto q=site(p,k,x,y); if(!inside(z,q)) return;
    Zone::ZoneItem drop;
    constexpr int models[]={MaterialItemYarn,MaterialItemHorn,MaterialItemOrb,MaterialItemNugget};
    drop.item.category=ItemCategoryMaterial;drop.item.id=static_cast<unsigned char>(models[k]);
    if (k == Dwarven)
        drop.item.material = ItemMaterialIron;
    drop.item.modifier=artifactCode(p,k);drop.item.level=1;drop.position=point(q,h+1);
    drop.rotation=float(k*70);drop.flags=1<<ZoneItemFlagGeneratedMaterial;
    z.m_items.push_back(drop);
}
// Floor marks are flush with the walking surface. The four builders used
// different tools: conduit channels, large slabs, star arcs and chisel courses.
Color paving(const OldCourtPlan &plan,int k,int x,int y,int excavation) {
    const int a=std::abs(x),b=std::abs(y),r=x*x+(y-7)*(y-7);
    const bool joint=k==Giants?((x+48+4*((y+40)/8%2))%12==0 || (y+40)%8==0):
                                ((x+39+3*((y+32)/5%2))%7==0 || (y+32)%5==0);
    Color c=palette[k][0];
    if(k==Engine && ((a==8 && b<=16) || (y==2 && a>=8 && a<=21)))c=palette[k][2];
    if(k==Giants && y>=-17 && y<=16 && ((x+23)%19==0 && (y+29)%5<3))c={150,125,101};
    if(k==Celestial && (std::abs(r-164)<11 || std::abs(r-49)<7 || (a==0 && y>-15 && y<14)))c=palette[k][2];
    if(k==Dwarven && ((a==5 && y>=-20) || ((a+std::abs(y+3))%16==0 && b<13)))c={160,119,78};
    if(excavation && !joint) {
        const Color buried[][2]={{{76,91,85},{101,111,96}},{{109,98,82},{124,111,89}},
                                 {{140,157,155},{163,172,166}},{{93,85,78},{112,97,78}}};
        c=buried[k][excavation-1];
    }
    if(courtInlay(plan,k,x,y))c=palette[k][k==Celestial?3:2];
    const int shade=(joint?-14:0)+int(wollay::landHash(plan.key,(x+48)/3,(y+32)/4)%7);
    for(int i=0;i<3;++i)c[i]=static_cast<unsigned char>(int(c[i])+shade);
    return c;
}
Stone dressedStone(int k,int x,int y,int z) {
    const int a=std::abs(x),b=std::abs(y);
    Stone inherited=architecture(k,x,y,z);
    if(k==Engine) {
        // A pair of winding drums, housed on stone bearings, frames the relay.
        const int drum=(b-4)*(b-4)+(z-5)*(z-5);
        if(a>=13 && a<=19 && b<=9 && drum<=16) {
            if(a==13 || a==19)return drum>=9?Gold:(drum<=2?Metal:Empty);
            return drum>=9?Metal:Empty;
        }
        if(a<=7 && y>=4 && y<=12 && z<=6) {
            if(a<=5 && y<=7 && z>=2 && z<=4)return (x+6)%3==0?Metal:Empty;
            return z==6?(x%3==0?Gold:Metal):(a==7 && z==3?Glow:Blockwork);
        }
    } else if(k==Giants) {
        const int dx=(std::min)(a,std::abs(a-19));
        if(dx<=2 && std::abs(b-10)<=2 && z<=22) {
            if(z==1 || z==2 || z==19 || z==20)return z==19?Gold:Blockwork;
            if(dx<=1 && std::abs(b-10)<=1)return (z%6==0 && b==9)?Gold:Blockwork;
        }
        if(dx<=1 && b<12 && z>=20 && z<=22)return z==20?Gold:Blockwork;
        if(a>=22 && b<=16 && (a+b/4)%9<4 && z<=1+(a+b)%3)return Blockwork;
    } else if(k==Celestial) {
        const int pier=(std::min)(std::abs(a-7),std::abs(a-21));
        if(pier<=1 && b>=11 && b<=14 && (z==1 || z==2 || z==10))return z==2?Gold:Blockwork;
        if(pier==0 && b==13 && z==11)return Glow;
        if(y==9 && a<=5 && z>=2 && z<=10) {
            const int ring=a*a+(z-6)*(z-6);
            if(ring>=14 && ring<=25)return ring<18?Glow:Gold;
        }
    } else if(k==Dwarven) {
        if((a==9 || a==17) && y%8==0 && b<=16 && z==1)return Metal;
        if((a==10 || a==16) && b%8==0 && b<=16 && z>=8 && z<=10)return Gold;
        if(a>=22 && a<=24 && b<=10 && z<=4 && (b<=8 || z<=2)) {
            if(a==22 && b%6==2 && z==2)return Glow;
            return z==4?Metal:Blockwork;
        }
    }
    return inherited;
}
void lamp(World &w,Zone &z,const CrownPlan &p,int k,int x,int y,int ground,Color brass,Color flame) {
    const auto q=site(p,k,x,y);
    if(!inside(z,q))return;
    put(w,z,q,ground+1,brass,BlockBuilding);
    put(w,z,q,ground+2,brass,BlockBuilding);
    Zone::Plant light;
    light.type=PlantLantern02;light.flags=1<<PlantFlagEmissive;
    light.rotation=0;light.scale=.10f;light.daylight=255.f;
    light.position=point(q,ground+3);
    light.color={flame[0]/255.f,flame[1]/255.f,flame[2]/255.f};
    z.m_plants.push_back(light);
}
void monument(World &w,Zone &z,const CrownPlan &p,int k,int h)
{
    const OldCourtPlan plan=oldCourtPlan(p,k);
    for(int x=-30;x<=30;++x) for(int y=-30;y<=24;++y) {
        int b=depth(k,y);auto q=site(p,k,x,y);if(!inside(z,q))continue;
        if(k==Dwarven && (wollay::magnitude(x)>27 || y>17 || (y<-16 && wollay::magnitude(x)>4))) continue;
        const int excavation=w.m_livingGeography?courtExcavation(plan,k,x,y):0;
        const int loweredRib=w.m_livingGeography?loweredMeridianRib(plan,k,x,y):0;
        floorAt(w,z,q,h+b-excavation,w.m_livingGeography?paving(plan,k,x,y,excavation):palette[k][0]);
        for(int j=1;j<=23;++j) {
            Stone s=w.m_livingGeography?dressedStone(k,x,y,j+(j>=8?loweredRib:0)):architecture(k,x,y,j);
            if(w.m_livingGeography) s=weatheredCourtStone(plan,k,x,y,j,s);
            if(s!=Empty) {
                Color c=palette[k][s-1];
                if(w.m_livingGeography && s==Blockwork) {
                    const int course=(j%4==0 || (x+y+72+3*(j/4))%9==0)?-12:int((j/4+x+42)%3)*3;
                    for(int i=0;i<3;++i)c[i]=static_cast<unsigned char>(int(c[i])+course);
                }
                put(w,z,q,h+b-excavation+j,c,w.m_livingGeography && s==Glow?13:BlockBuilding);
            }
        }
    }
    int low=h+depth(k,0);
    addStation(z,p,k,5,-6,low,Tablet,StaticObjectStoneTable);
    artifact(z,p,k,4,-10,low);
    if(w.m_livingGeography) {
        const int distance=k==Dwarven?12:19;
        for(int x:{-distance,distance})for(int y:{-12,10})
            lamp(w,z,p,k,x,y,h+depth(k,y),palette[k][1],palette[k][3]);
    }
    auto guard=site(p,k,-6,5);if(!inside(z,guard))return;
    auto *s=new Spawn;
    int races[]={RaceGolem,RaceRuneGiant,RaceOwl,RaceDwarfMale};
    const char *names[]={"Relay Custodian","Caern Bearer","Meridian Owl","Last Sealwright"};
    s->position=point(guard,low+1);s->race=races[k];s->level=3+k;
    s->hostilityType=k==Engine || k==Giants?HostilityEnemy:HostilityFriendlyNpc;
    if (w.m_livingGeography && k>=Celestial && w.m_database.isOpen()) {
        BytesIO record;
        if (w.m_database.read(alarmKey(k),record) && record.size()==1) s->hostilityType=HostilityEnemy;
    }
    s->classType=k==Dwarven?ClassWarrior:ClassNone;s->spawnRadius=70;
    s->questZone={p.cx,p.cy,Mark|0x8000|k};s->setName(names[k]);z.m_spawns.push_back(s);
}
#include "GroveFloor.inl"
#include "OutlyingRuins.inl"
// 2.2.6: the shrine below the grove is a place, not a dead end. Four culture
// niches name the courts whose tablets complete the bell, and a leaf-lit door
// in the south wall marks the way back up.
constexpr int NicheX[]={23,23,41,41},NicheY[]={28,32,28,32};
void shrineFittings(World &w,Zone &z,const CrownPlan &p,int h)
{
    for(int k=Engine;k<=Dwarven;++k) {
        const int wall=k<Celestial?21:43;
        for(int dy=-1;dy<=1;++dy)for(int j=-15;j<=-11;++j) {
            auto q=site(p,Grove,wall,NicheY[k]+dy);if(!inside(z,q))continue;
            const bool centre=dy==0 && j>=-14 && j<=-12;
            put(w,z,q,h+j,centre?(j==-13?palette[k][3]:palette[k][2]):palette[k][1],
                centre && j==-13?13:BlockBuilding,true);
        }
        auto q=site(p,Grove,NicheX[k],NicheY[k]);if(!inside(z,q))continue;
        Zone::Object o;o.type=StaticObjectStoneTable;o.position=point(q,h-15);o.rotation=k<Celestial?1:3;
        o.size={2.0f,2.0f,2.5f};o.unused38=Mark|(k<<8)|Offering;z.m_objects.push_back(o);
    }
    for(int x=29;x<=35;++x)for(int j=-15;j<=-9;++j) {
        auto q=site(p,Grove,x,23);if(!inside(z,q))continue;
        const int a=std::abs(x-32);
        if((a==3 && j<=-10) || (a<3 && j==-10))put(w,z,q,h+j,{82,66,48},BlockBuilding,true);
        else if(a<3 && j<=-11)put(w,z,q,h+j,{96,168,108},13,true);
        else if(a==0 && j==-9)put(w,z,q,h+j,{201,167,91},13,true);
    }
}
void grove(World &w,Zone &z,const CrownPlan &p,int h)
{
    for(int x=-48;x<=47;++x) for(int y=-29;y<=41;++y) {
        auto q=site(p,Grove,x,y);if(!inside(z,q))continue;
        if(w.m_livingGeography){woodlandFloor(w,z,p,q,x,y,h);continue;}
        floorAt(w,z,q,h,{92,112,73});
        bool trunk=(x+42)%16==0 && (y+24)%15==0 && (x<-12 || y<0) && wollay::magnitude(x)>3;
        if(trunk) for(int j=1;j<=10;++j) put(w,z,q,h+j,{82,66,48},BlockTree);

    }
    // Fill canopies after ground clearance in every neighboring column.
    if(w.m_livingGeography) {
        for(int gx=-34;gx<=38;gx+=14)for(int gy=-15;gy<=29;gy+=14)
            groveTree(w,z,p,gx,gy,h);
    } else for(int x=-42;x<=38;x+=16) for(int y=-24;y<=36;y+=15) {
        if((x>=-12 && y>=0) || wollay::magnitude(x)<=3)continue;
        for(int dx=-3;dx<=3;++dx) for(int dy=-3;dy<=3;++dy) {
            if(dx*dx+dy*dy>10)continue;auto q=site(p,Grove,x+dx,y+dy);
            if(inside(z,q))put(w,z,q,h+10+(dx==0 && dy==0),{68,102,67},BlockLeaves);
        }
    }
    for(int a=0;a<3;++a) {
        int cx=3+a*13;
        if(w.m_livingGeography)stoneArch(w,z,p,a,h);
        else for(int x=-4;x<=4;++x)for(int j=1;j<=7;++j) if(wollay::magnitude(x)==4 || j==7) {
            auto q=site(p,Grove,cx+x,18); if(inside(z,q))put(w,z,q,h+j,a==1?Color(194,168,110):Color(95,109,96),BlockBuilding);
        }
        addStation(z,p,Grove,cx,18,h,RootArch+a,StaticObjectLever);
    }
    const auto before=z.m_objects.size();
    addStation(z,p,Grove,-9,7,h,Watcher,StaticObjectStatue);
    if(z.m_objects.size()>before)z.m_voiceWatcher=int(before);
    addStation(z,p,Grove,16,7,h,Bough,StaticObjectStoneTable);
    // One keeper tends the grove path and can say, in a line, what the arches ask.
    const auto post=site(p,Grove,6,2);
    if(inside(z,post)) {
        auto *keeper=new Spawn;
        keeper->position=point(post,h+1);keeper->race=RaceElfFemale;keeper->level=4;
        keeper->hostilityType=HostilityFriendlyNpc;keeper->classType=ClassNone;keeper->spawnRadius=70;
        keeper->questZone={p.cx,p.cy,Mark|0x8000|Grove};keeper->setName("Keeper of the Grove");
        z.m_spawns.push_back(keeper);
    }
    // The drowned shrine is a sealed room below the surface grove. Its folded arches are the entrance.
    for(int x=21;x<=43;++x)for(int y=23;y<=39;++y){
        auto q=site(p,Grove,x,y); if(!inside(z,q))continue;
        for(int j=-16;j<=-6;++j){
            bool border=x==21 || x==43 || y==23 || y==39;
            bool idol=(wollay::magnitude(x-32)==4 && y>=35 && j<-9) || (wollay::magnitude(x-32)<=4 && y==36 && j==-9);
            bool stone=border || j==-16 || j==-6 || idol;
            Color c=idol?Color(176,178,142):Color(83,98,92);
            if(w.m_livingGeography && stone) {
                if(j==-16) {
                    const int ring=std::abs(x-32)+std::abs(y-33);
                    c=ring==4 || ring==8?Color(173,158,105):Color(96+((x+y)/3%3)*5,111,104);
                } else if(border) {
                    c=j==-11?Color(121,148,133):((x+y+j+48)%7==0?Color(72,94,87):Color(98,119,105));
                }
            }
            put(w,z,q,h+j,c,stone?BlockBuilding:BlockAir,true);
        }
    }
    if(w.m_livingGeography) {
        for(int x:{24,40})for(int y:{26,36})
            lamp(w,z,p,Grove,x,y,h-16,{118,130,105},{175,220,194});
        // The bell's crown and clapper hang from the transverse stone lintel.
        for(int x=30;x<=34;++x)for(int y=34;y<=36;++y) {
            auto q=site(p,Grove,x,y);if(!inside(z,q))continue;
            int distance=std::abs(x-32)+std::abs(y-35);
            if(distance<=2)put(w,z,q,h-10,{159,128,73},BlockBuilding,true);
            if(distance==2)put(w,z,q,h-11,{201,167,91},BlockBuilding,true);
            if(distance==0) {
                put(w,z,q,h-11,{141,121,74},BlockBuilding,true);
                put(w,z,q,h-12,{157,128,80},BlockBuilding,true);
            }
        }
    }
    addStation(z,p,Grove,32,34,h-16,Dais,StaticObjectStoneTable);
    shrineFittings(w,z,p,h);
    addStation(z,p,Grove,32,24,h-16,Return,StaticObjectLever);
    auto pit=site(p,Grove,-30,18);
    {
        for(int x=-3;x<=3;++x)for(int y=-3;y<=3;++y) {
            auto q=site(p,Grove,-30+x,18+y); if(!inside(z,q)) continue;
            int d=wollay::nearer(4-wollay::magnitude(x),4-wollay::magnitude(y));
            for(int j=0;j<d;++j)put(w,z,q,h-j,{34,46,43},BlockAir,true);
            put(w,z,q,h-d,{68,70,62},BlockRock);
        }
        if(!inside(z,pit)) return;
        Zone::Object spikes;spikes.type=StaticObjectSpikeTrap;spikes.size={3,3,1};spikes.rotation=0;
        spikes.position=point(pit,h-3);z.m_objects.push_back(spikes);
    }
}
void sound(ServerUpdates &out,const Point &at,int id,float pitch,float volume)
{
    ServerUpdates::SoundPacket s;s.position=plasma::Vector<3,float>(at);s.sound=id;s.pitch=pitch;s.volume=volume;
    out.sounds.push_back(s);
}
void light(ServerUpdates &out,const Point &at,plasma::Vector<3,float> drift,plasma::Vector<4,float> color,float size,int count)
{
    ServerUpdates::ParticlePacket fx;fx.position=at;fx.acceleration=drift;fx.type=ParticleLitCube;
    fx.size=size;fx.spread=.09f;fx.count=count;fx.color=color;out.particles.push_back(fx);
}
// What this process knows of the local traveler's grove progress. The host
// fills it from the save and from each answered station; a remote client
// fills it from the passages the host sends back.
struct GroveSight { unsigned who=0; int seed=0,step=0,heard=0,words=0; bool known=false; };
GroveSight &sight() { static GroveSight s; return s; }
// The lantern glass of the root, star and shade arches (GroveFloor.inl stoneArch).
const plasma::Vector<4,float> archFlame[3]={{.88f,.67f,.39f,.95f},{.97f,.83f,.53f,.95f},{.53f,.76f,.75f,.95f}};
plasma::Vector<4,float> glowOf(int k,float alpha)
{
    const auto &c=palette[k][3];return {c[0]/255.f,c[1]/255.f,c[2]/255.f,alpha};
}
// Just in front of the arch's carved keystone, on the approach side.
Point keystone(const CrownPlan &p,int arch,int h) { return point(site(p,Grove,3+13*arch,15),h+9); }
// The arches a traveler has already lit in this attempt: shade first, then star.
bool archLit(const GroveSight &s,int arch)
{
    return (arch==2 && s.step>=1) || (arch==1 && s.step>=2);
}
void burst(ServerUpdates &out,const Point &at,plasma::Vector<4,float> color,int count)
{
    for(int i=0;i<2;++i) {
        ServerUpdates::ParticlePacket fx;fx.position=at+Point(0,0,Fixed(i));fx.type=ParticleLitCube;
        fx.acceleration={0,0,i?.5f:1.2f};fx.size=i?.08f:.13f;fx.spread=i?.35f:.8f;
        fx.count=i?count/2+1:count;fx.color=color;out.particles.push_back(fx);
    }
}
}

void build(World &w,Zone &z)
{
    if(!w.m_hasMarketWard || (!w.m_client && w.getName().empty())) return;
    auto p=wollay::crownPlan(w.m_generationSeed,w.m_livingGeography);
    auto mid=wollay::crownLocal(p,z.m_position[0]*256+128,z.m_position[1]*256+128);
    for(int k=Engine;k<=Grove;++k) {
        const int u=processionU(p,k);
        if(wollay::magnitude(mid.u-u)>178 || mid.v<-130 || mid.v>268) continue;
        const int h=grade(w,p,k);
        z.m_plants.remove_if([&](const Zone::Plant &plant){
            auto q=wollay::crownLocal(p,int(plant.position[0]),int(plant.position[1]));
            return (wollay::magnitude(q.u-u)<=3 && q.v>=0 && q.v<=96) ||
                (wollay::magnitude(q.u-u)<=(k==Grove?49:30) && q.v>=65 && q.v<=(k==Grove?138:121));
        });
        for(int v=2;v<=83;++v)for(int x=-3;x<=3;++x) {
            auto q=wollay::crownWorld(p,u+x,v);
            if(inside(z,q))floorAt(w,z,q,h+depth(k,v-96),((v/4)%4==0)?Color(125,131,104):Color(139,131,112));
        }
        if(w.m_livingGeography) {
            // An anchored ruin often straddles the Crown road's zone seam.
            // Every builder already tests its individual voxel, actor and object.
            int width=k==Grove?49:30,height=k==Grove?42:30;
            if(std::abs(mid.u-u)>128+width || std::abs(mid.v-96)>128+height) continue;
        } else if(!inside(z,site(p,k)))continue;
        z.m_voiceSite=k;
        z.m_voiceFloor=h;
        if(k==Grove)grove(w,z,p,h);else monument(w,z,p,k,h);
    }
    // A rare wild fragment of the same four masonries, far from the procession.
    outlier(w,z);
}

void takeGuardedRelic(World &w,const Interaction &use,int x,int y,ServerUpdates &out)
{
    if (!w.m_livingGeography || !artifactName(use.item)) return;
    const int k=use.item.modifier&7;
    if (k!=Celestial && k!=Dwarven) return;
    auto p=wollay::crownPlan(w.m_generationSeed,true);
    const auto relic=site(p,k,4,-10);
    if (use.item.modifier!=artifactCode(p,k) || x!=relic.u || y!=relic.v) return;
    Memory history;
    const auto travelerKey=traveler::key("nova/living-world/old-voices/",use.homeOwner);
    if (!travelerKey.empty() && traveler::load(w.m_database,travelerKey,history) && (history.words&(1<<k))) return;
    // The monument remembers a forced taking. A traveler who has read its
    // inscription can carry the gift in peace while the watch is undisturbed.
    const char awake=1;
    if (!w.m_database.insertIfMissing(alarmKey(k),&awake,1)) return;
    const auto post=site(p,k,-6,5);
    Zone *ward=w.zone(post.u/256,post.v/256);
    if (!ward) return;
    for (auto *spawn:ward->m_spawns) {
        if (spawn->questZone[2]!=(Mark|0x8000|k)) continue;
        spawn->hostilityType=HostilityEnemy;
        if (auto *guard=w.creatureByID(spawn->creatureId)) {
            guard->m_entityData.hostilityType=HostilityEnemy;
            const auto at=guard->sightPosition();
            sound(out,at,k==Celestial?SoundMagic02:SoundShieldSlam,k==Celestial?1.22f:.74f,.7f);
            light(out,at,{0,0,1},k==Celestial?plasma::Vector<4,float>(.52f,.78f,1.f,.88f):
                plasma::Vector<4,float>(.94f,.56f,.16f,.88f),.17f,9);
        }
        break;
    }
}

void operate(World &w,Zone &z,Creature &player,const Interaction &use,ServerUpdates &out)
{
    if(w.m_client || player.m_entityData.hostilityType!=HostilityPlayer || player.m_entityData.hp<=0 ||
       use.position[2]<0 || use.position[2]>=int(z.m_objects.size()))return;
    const auto &o=z.m_objects[use.position[2]];if(!marked(o.unused38))return;
    if(plasma::Vector<3,float>(o.position-player.m_entityData.position).squaredLength()>36.f)return;
    int k=(o.unused38>>8)&7,role=o.unused38&255;if(k>Grove || role<Tablet || role>Offering)return;
    if(role==Offering?k>Dwarven:(role!=Tablet && k!=Grove))return;
    std::string name=traveler::key("nova/living-world/old-voices/",use.homeOwner);if(name.empty() || !w.m_database.isOpen())return;
    Memory mem;
    if(!traveler::load(w.m_database,name,mem))return;
    auto old=mem;auto answer=visit(mem,k,role);
    // The bell rings with all four voices once the traveler has read the
    // tablet of every court along the road.
    int gifts=0;
    if(role==Dais) {
        if(!(old.heard&1))gifts|=FirstGift;
        if(mem.words==15 && !(old.heard&2)) {mem.heard|=2;gifts|=CrownGift;}
        else if(old.heard&2)gifts|=CrownDone;
    }
    const auto p=wollay::crownPlan(w.m_generationSeed,w.m_livingGeography);
    const int floor=grade(w,p,Grove);
    auto dest=player.m_entityData.position;
    if(answer.move) {
        dest=answer.underground?point(site(p,Grove,31,29),floor-14):point(site(p,Grove,16,10),floor+2);
    }
    if(std::memcmp(&mem,&old,sizeof(mem)) && !w.m_database.write(name,reinterpret_cast<const char*>(&mem),sizeof(mem)))return;
    const auto from=player.m_entityData.position;
    if(answer.move){player.m_lastGroveStepValid=false;player.m_entityData.position=dest;player.m_entityData.velocity={0,0,0};player.m_entityData.acceleration={0,0,0};}
    if(&player==w.m_localPlayer) {
        auto &seen=sight();
        seen.who=traveler::stamp(use.homeOwner);seen.seed=w.getSeed();
        seen.step=mem.step;seen.heard=mem.heard;seen.words=mem.words;seen.known=true;
    }
    // Every grove station answers where it stands: the crossed arch flares in
    // its own lantern colour (or goes dark with a dull knock when crossed out
    // of turn), the place the grove returns the traveler to shimmers, and the
    // bell under the crown rings.
    if(k==Grove && role>=RootArch && role<=ShadeArch) {
        const int arch=role-RootArch;
        const auto key=keystone(p,arch,floor);
        if(answer.reply==Turn) {
            burst(out,key,{.42f,.43f,.38f,.8f},10);
            sound(out,key,SoundShieldSlam,.52f,.42f);
            burst(out,dest,{.42f,.43f,.38f,.7f},6);
        } else {
            burst(out,key,archFlame[arch],answer.reply==Chamber?22:14);
            sound(out,key,SoundMagic02,.82f+.14f*float(answer.reply==Chamber?3:mem.step),.55f);
            burst(out,dest,answer.reply==Chamber?plasma::Vector<4,float>(.70f,.82f,.66f,.95f):archFlame[arch],12);
            if(answer.reply==Chamber)sound(out,dest,SoundMagic0256,.62f,.6f);
        }
        burst(out,from,{.58f,.79f,.60f,.7f},6);
    } else if(k==Grove && role==Return) {
        burst(out,dest,{.58f,.79f,.60f,.9f},14);
        sound(out,dest,SoundSwirl,.8f,.45f);
    } else if(k==Grove && role==Dais) {
        const auto bell=point(site(p,Grove,32,35),floor-12);
        const int heardVoices=(mem.words&1)+(mem.words>>1&1)+(mem.words>>2&1)+(mem.words>>3&1);
        sound(out,bell,SoundMagic0256,.50f,.75f);
        if(heardVoices)sound(out,bell,SoundChannel2,.50f+.08f*heardVoices,.18f+.04f*heardVoices);
        burst(out,bell,{.86f,.72f,.42f,.95f},10+3*heardVoices);
        for(int c=Engine;c<=Dwarven;++c)if(mem.words&(1<<c))
            burst(out,point(site(p,Grove,c<Celestial?22:42,NicheY[c]),floor-13),glowOf(c,.95f),6);
        auto grant=[&](int kind) {
            Item gift;gift.category=kind==1?ItemCategoryRing:ItemCategoryNeck;gift.id=0;
            gift.material=ItemMaterialGold;gift.rarity=4;gift.level=short((std::max)(1,int(player.m_entityData.level)));
            gift.modifier=GiftMark|kind;
            std::set<Zone*> changed;
            w.dropReservedItem(gift,point(site(p,Grove,32,31),floor-14),0.f,1.f,&changed,&player);
            for(auto *zone:changed){zone->m_modified=true;out.items.emplace_back(*zone);}
        };
        if(gifts&FirstGift)grant(1);
        if(gifts&CrownGift)grant(2);
    } else if(role==Offering && (mem.words&(1<<k))) {
        const auto niche=point(site(p,Grove,k<Celestial?22:42,NicheY[k]),floor-13);
        burst(out,niche,glowOf(k,.95f),8);
        sound(out,niche,SoundChannel2,.62f+.08f*k,.2f);
    }
    // Owner-only passage transport already carries a destination and compact reply code.
    ServerUpdates::ScarPassage event{};event.player=player.m_id;event.position=dest;event.move=answer.move;
    event.reply=ReplyBase+answer.reply;event.layer=k;event.discoveries=mem.words;
    event.anchor=role==Dais?(gifts|mem.heard):mem.step;event.worldSeed=w.getSeed();
    out.scarPassages.push_back(event);
}
void remember(int reply,int anchor,unsigned words)
{
    auto &seen=sight();
    const int answer=reply-ReplyBase;
    seen.words=int(words&15);seen.known=true;
    if(answer==Prayer)seen.heard|=1|((anchor&(CrownGift|CrownDone))?2:0);
    else if(answer==Fold)seen.step=anchor>=0 && anchor<3?anchor:0;
    else if(answer==Turn || answer==Chamber || answer==Outside)seen.step=0;
}
bool place(World &w,const Point &position,std::wstring &title,std::wstring &detail)
{
    if(!w.m_livingGeography)return false;
    const int x=int(position[0]),y=int(position[1]);
    auto *z=w.zone(x/256,y/256);
    if(!z || z->m_voiceSite<Engine || z->m_voiceSite>Grove)return false;
    const int k=z->m_voiceSite;
    auto p=wollay::crownPlan(w.m_generationSeed,true);
    auto local=wollay::crownLocal(p,x,y);
    const int dx=local.u-processionU(p,k),dy=local.v-96,dz=int(position[2])-z->m_voiceFloor;
    if(k==Grove && dx>=21 && dx<=43 && dy>=23 && dy<=39 && dz>=-17 && dz<=-5) {
        title=L"The Knotted Grove";detail=L"Shrine of the Empty Crown";return true;
    }
    if(std::abs(dx)>(k==Grove?49:30) || dy<-22 || dy>(k==Grove?40:22) ||
        std::abs(dz-depth(k,dy))>12)return false;
    constexpr const wchar_t *sites[]={L"The Listening Relay",L"The Floodmark Caern",L"Meridian Court",
        L"The Sealwright's Hall",L"The Knotted Grove"};
    title=sites[k];detail.clear();return true;
}

float chamberLight(World &w,const Point &position,plasma::Vector<4,float> &front,
                   plasma::Vector<4,float> &back,plasma::Vector<4,float> &fog)
{
    if(!w.m_livingGeography)return 1.f;
    const int x=int(position[0]),y=int(position[1]),height=int(position[2]);
    auto *z=w.zone(x/256,y/256);
    if(!z || (z->m_voiceSite!=Dwarven && z->m_voiceSite!=Grove))return 1.f;
    const auto p=wollay::crownPlan(w.m_generationSeed,true);
    const auto local=wollay::crownLocal(p,x,y);
    const int k=z->m_voiceSite,dx=local.u-processionU(p,k),dy=local.v-96,dz=height-z->m_voiceFloor;
    const bool shrine=k==Grove && dx>=21 && dx<=43 && dy>=23 && dy<=39 && dz>=-17 && dz<=-5;
    const bool forge=k==Dwarven && std::abs(dx)<=26 && dy>=-16 && dy<=16 && dz>=-11 && dz<=1;
    if(!shrine && !forge)return 1.f;
    front=shrine?plasma::Vector<4,float>(.58f,.69f,.62f,1.f):plasma::Vector<4,float>(.78f,.57f,.42f,1.f);
    back=shrine?plasma::Vector<4,float>(.25f,.35f,.31f,1.f):plasma::Vector<4,float>(.36f,.28f,.25f,1.f);
    fog=shrine?plasma::Vector<4,float>(.08f,.13f,.12f,1.f):plasma::Vector<4,float>(.14f,.10f,.09f,1.f);
    return shrine?.51f:.64f;
}
const wchar_t *artifactName(const Item &item)
{
    if(item.category!=ItemCategoryMaterial || (item.modifier&0xffff0000)!=RelicMark || (item.modifier&7)>=Grove)return nullptr;
    const wchar_t *names[]={L"Listening coil",L"Caern-bearer's horn",L"Meridian prism",L"Sealwright's tuning wedge"};
    return names[item.modifier&7];
}
std::wstring describe(int reply,int k,int words,int step)
{
    const wchar_t *history[]={L"The relay crew wound this coil to hear failed engines through stone. In their tally, SHAD marks the shade.",
        L"The bearers hauled the flood-mark stones from a drowned coast. The long bone notch, ASTRA, marks a star.",
        L"The astronomers left their prism under the owl. Read RAD, the root, and she lets the reader carry it.",
        L"The sealwright guards the last stair. His wedge is for the reader of UNA, beneath."};
    // 2.2.6: each answer says, in one sentence, what just happened and what
    // the grove still asks. The bough is the one instruction; the arches,
    // the bell and the niches confirm it.
    const wchar_t *glyph[]={L"SHAD",L"ASTRA",L"RAD",L"UNA"};
    const wchar_t *meaning[]={L"shade",L"star",L"root",L"beneath"};
    auto word=[&](int i){return std::wstring((words&(1<<i))?meaning[i]:glyph[i]);};
    const wchar_t *courts[]={L"the Listening Relay",L"the Floodmark Caern",L"Meridian Court",L"the Sealwright's Hall"};
    const wchar_t *peoples[]={L"relay crew's",L"caern bearers'",L"astronomers'",L"sealwright's"};
    const int known=(words&1)+(words>>1&1)+(words>>2&1)+(words>>3&1);
    switch(reply-ReplyBase) {
    case History:return std::wstring(history[k&3])+L" The same mark is cut into a bough in the Knotted Grove.";
    case Gaze:return L"The owl on the plinth faces the knotted bough. Under its feet: read the bough before you cross.";
    case Leaves: {
        std::wstring text=L"Cut into the bough: walk through "+word(0)+L", then "+word(1)+L", then "+word(2)+
            L", and the grove opens "+word(3)+L".";
        if(words==0)text+=L" The same marks are cut on the tablets of the old courts along the road.";
        return text;
    }
    case Turn:return L"Out of turn. The arches go dark and the grove walks you back to the bough.";
    case Fold:return step==1?L"The shade arch holds its light, and the grove walks you back. Two arches remain.":
        L"The star arch lights beside the shade. One arch remains.";
    case Chamber:return L"The third arch opens beneath the grove. A bell hangs where its god once stood; the leaf-lit door leads back.";
    case Prayer: {
        if(step&CrownGift)return L"All four voices ring in the bell at once. The empty crown lets fall its last gift.";
        std::wstring text=(step&FirstGift)?L"The bell rings a fifth note, and something falls from the empty crown.":
            (step&CrownDone)?L"The bell rings with five voices. The grove is at rest.":L"The bell answers.";
        if(!(step&CrownDone) && known<4)
            text+=known?L" "+std::to_wstring(known)+L" of the four peoples' voices are in it; the niches name the rest.":
                L" Four niches around you stand dark, one for each people of the road.";
        return text;
    }
    case Niche: {
        const int c=k&3;
        if(words&(1<<c))return std::wstring(L"The ")+peoples[c]+L" niche glows. You have read their tablet at "+courts[c]+L".";
        return std::wstring(L"The ")+peoples[c]+L" niche is dark. Their tablet stands at "+courts[c]+L", farther along the road.";
    }
    default:return L"The leaf-lit door folds you back into the grove.";
    }
}
const wchar_t *label(int tag)
{
    const wchar_t *roles[]={L"",L"Trace the buried inscription",L"Examine the watching stone",L"Read the knotted bough",
        L"Cross the root arch",L"Cross the star arch",L"Cross the shade arch",L"Ring the bell under the empty crown",
        L"Return to the grove"};
    const wchar_t *niches[]={L"Read the relay crew's niche",L"Read the caern bearers' niche",
        L"Read the astronomers' niche",L"Read the sealwright's niche"};
    int role=tag&255;
    if(role==Offering)return niches[(tag>>8)&3];
    return role<=Return?roles[role]:L"Examine";
}
const wchar_t *giftName(const Item &item)
{
    if((item.modifier&0xffff0000)!=GiftMark)return nullptr;
    if(item.category==ItemCategoryRing && (item.modifier&0xffff)==1)return L"Bellwood Ring";
    if(item.category==ItemCategoryNeck && (item.modifier&0xffff)==2)return L"Pendant of the Empty Crown";
    return nullptr;
}
const wchar_t *keeperLine()
{
    const auto &s=sight();
    if(s.heard&2)return L"All four voices are in the bell now. The grove will remember you.";
    if(s.heard&1)return L"You heard the fifth note. Read the tablets of the four old courts along the road, then ring the bell again.";
    if(s.step>0)return L"Good. Keep to the bough's order, and do not turn back through the arches.";
    return L"Read the knotted bough, then walk through the arches in its order. Out of turn, the grove only walks you back.";
}
void turnWatcher(World &world,Zone &zone,const std::list<Creature *> &visitors,ServerUpdates &out)
{
    const int index=zone.m_voiceWatcher;
    if(world.m_client || index<0 || index>=int(zone.m_objects.size()))return;
    auto &stone=zone.m_objects[index];
    if(stone.unused38!=(Mark|(Grove<<8)|Watcher))return;
    const auto ledger=[&] {return "nova/living-world/watching-stone/"+std::to_string(zone.m_position[0])+"_"+std::to_string(zone.m_position[1]);};
    const int previous=stone.rotation;
    if(!zone.m_voiceGazeLoaded && world.m_database.isOpen()) {
        unsigned char *raw=nullptr;int size=0;
        if(world.m_database.read(ledger(),raw,size) && size==1 && raw[0]<4)stone.rotation=raw[0];
        delete[] raw;zone.m_voiceGazeLoaded=true;
    }
    const Point face=stone.position+Point(0,0,1.f);
    const Creature *nearest=nullptr;float distance=24.f*24.f;bool watched=false;
    for(auto *visitor:visitors) {
        const auto &person=visitor->m_entityData;
        if(person.hp<=0)continue;
        const Point eyes=person.position+Point(0,0,.27f*person.appearance.size[2]);
        const auto offset=plasma::Vector<3,float>(face-eyes);
        const float square=offset.squaredLength();
        if(square>24.f*24.f || std::abs(offset[2])>5.f ||
           !world.inRange(eyes,face,false,24.f))continue;
        const float yaw=person.rotation[2]*.01745329252f;
        const float forward=-std::sin(yaw)*offset[0]+std::cos(yaw)*offset[1];
        if(forward>=.40f*std::hypot(offset[0],offset[1])) {watched=true;break;}
        if(square<distance || (square==distance && nearest && visitor->m_id<nearest->m_id)) {nearest=visitor;distance=square;}
    }
    if(!watched && nearest) {
        const auto towards=plasma::Vector<3,float>(nearest->m_entityData.position-face);
        const int quarter=std::abs(towards[0])>std::abs(towards[1])?(towards[0]>0?1:3):(towards[1]>0?2:0);
        if(quarter!=stone.rotation) {
            const unsigned char value=static_cast<unsigned char>(quarter);
            if(!world.m_database.isOpen() || world.m_database.write(ledger(),reinterpret_cast<const char*>(&value),1))
                stone.rotation=quarter;
        }
    }
    if(stone.rotation!=previous)out.objects.emplace_back(plasma::Vector<3,int>(zone.m_position[0],zone.m_position[1],index),stone);
}

namespace {
void loadSight(World &w,const Creature &player)
{
    auto &s=sight();
    const unsigned who=traveler::stamp(player.m_legacySeal.data());
    if(s.known && s.seed==w.getSeed() && (s.who==who || (w.m_client && !s.who))) {s.who=who;return;}
    s=GroveSight();s.who=who;s.seed=w.getSeed();s.known=true;
    if(w.m_client || !w.m_database.isOpen())return;
    const auto key=traveler::key("nova/living-world/old-voices/",player.m_legacySeal.data());
    BytesIO data;bool found=false;
    if(key.empty() || !w.m_database.readOptional(key,data,found) || !found || data.size()!=int(sizeof(Memory)))return;
    Memory m;std::memcpy(&m,data.data(),sizeof(m));
    if(!valid(m))return;
    s.step=m.step;s.heard=m.heard;s.words=m.words;
}
// 2.2.6 visual language of the grove, every 0.4 s while the traveler is
// there. Dormant arches give one dim spark at the keystone; an arch lit in
// the bough's order streams its lantern colour round the inside of its curve
// and hums; once the bell has been rung all three glow softly. Below, the
// leaf-lit door breathes green, a niche glows for each court tablet read, and
// the crown sparkles while it still has a gift to give. At most a dozen
// one-particle packets per beat; no scans.
void groveSigns(World &w,const Creature &player,const CrownPlan &p,int h,int dx,int dy,const Point &pos,ServerUpdates &out)
{
    loadSight(w,player);
    const auto &s=sight();
    const int height=int(pos[2])-h;
    const unsigned tick=unsigned(w.m_clock/400);
    if(height>=-4) {
        if(std::abs(dx-16)>30 || dy<-10 || dy>34)return;
        const bool atArches=std::abs(dx-16)<=22 && std::abs(dy-18)<=14;
        static const int inner[]={7,7,6,4};
        for(int a=0;a<3;++a) {
            const int cx=3+13*a;
            const bool on=archLit(s,a),awake=(s.heard&1)!=0;
            if(on || awake) {
                for(int i=0;i<(on?2:1);++i) {
                    const int t=int((tick*3+unsigned(i*5+a*7))%11);
                    const int ox=t<7?t-3:(t<9?-3:3);
                    const int oz=t<7?inner[std::abs(ox)]:1+int((tick+unsigned(i))%4);
                    light(out,point(site(p,Grove,cx+ox,18),h+oz),{0,0,on?.45f:.25f},archFlame[a],on?.10f:.07f,1);
                }
                if(on && atArches && tick%6==unsigned(a))sound(out,keystone(p,a,h),SoundChannel2,a==2?.70f:.84f,.08f);
            } else if((tick+unsigned(a)*2)%5==0) {
                auto dim=archFlame[a];dim[3]=.45f;
                light(out,keystone(p,a,h),{0,0,.15f},dim,.05f,1);
            }
        }
        if(atArches && !s.step && !(s.heard&1) && tick%23==0) {
            const int a=(std::max)(0,(std::min)(2,(dx+3)/13));
            sound(out,keystone(p,a,h),SoundChannel2,.5f,.04f);
        }
        return;
    }
    if(dx<21 || dx>43 || dy<23 || dy>39 || height<-17)return;
    const plasma::Vector<3,float> inward{float(-p.uy)*.5f,float(p.ux)*.5f,.15f};
    light(out,point(site(p,Grove,30+int(tick%5),24),h-15+int(tick/5%4)),inward,{.58f,.86f,.62f,.9f},.07f,1);
    for(int c=Engine;c<=Dwarven;++c) {
        const bool read=(s.words&(1<<c))!=0;
        if(read || (tick+unsigned(c))%4==0)
            light(out,point(site(p,Grove,c<Celestial?22:42,NicheY[c]),h-13),{0,0,read?.35f:.1f},
                  glowOf(c,read?.95f:.4f),read?.08f:.05f,1);
    }
    if(!(s.heard&1) || (s.words==15 && !(s.heard&2)))
        light(out,point(site(p,Grove,32,34),h-13),{0,0,.4f},{.92f,.78f,.45f,.9f},.07f,1);
}
}

void soundsAndSigns(World &w,Creature &player,int ms,ServerUpdates &out)
{
    const auto &pos=player.m_entityData.position;
    int x=int(pos[0]),y=int(pos[1]);auto *z=w.zone(x/256,y/256);
    if(!z || z->m_voiceSite<0) {player.m_lastGroveStepValid=false;player.m_groveQuiet=0;return;}
    auto p=wollay::crownPlan(w.m_generationSeed,w.m_livingGeography);int k=z->m_voiceSite,h=z->m_voiceFloor;
    auto loc=wollay::crownLocal(p,x,y);int dx=loc.u-processionU(p,k),dy=loc.v-96;
    auto beat=[&](int n){return w.m_clock/n!=(w.m_clock-ms)/n;};
    if(k!=Grove) {
        player.m_lastGroveStepValid=false;player.m_groveQuiet=0;
        // A carried artifact of this culture brightens and hums as its bearer
        // nears the court that made it, not only in the grove.
        if(beat(320)) {
            bool carried=false;
            for(const auto &tab:player.m_inventory.m_inventoryTabs)for(const auto &stack:tab)
                if(stack.quantity>0 && artifactName(stack.item) && stack.item.modifier==artifactCode(p,k))carried=true;
            const float strength=carried?float(resonance(dx,dy)):0.f;
            if(strength>0) {
                auto hand=pos;hand[2]+=Fixed(1);light(out,hand,{0,0,.3f},{.47f,.80f,.74f,.9f},.05f+.045f*strength,1);
                if((w.m_clock/320)%(14-int(strength)*2)==0)sound(out,hand,SoundChannel2,.6f+.12f*strength,.06f+.03f*strength);
            }
        }
        if(!hearsMonument(k,dx,dy,int(pos[2])-h))return;
        // The courts no longer play their looping three-note figure (2.2.5):
        // nobody plays it, so it read as background music. The Giants' slow
        // stone knock is not a melody and stays.
        if(k==Giants && beat(19600))sound(out,point(site(p,k,-15,9),h+3),SoundShieldSlam,.62f,.18f);
        return;
    }
    if(w.m_livingGeography) {
        const auto origin=site(p,Grove);
        const float xx=float(pos[0]-Fixed(origin.u)),yy=float(pos[1]-Fixed(origin.v));
        const float u=xx*p.ux+yy*p.uy,v=yy*p.ux-xx*p.uy;
        const int arch=player.m_lastGroveStepValid?
            thresholdCrossed(player.m_lastGroveX,player.m_lastGroveY,u,v,float(pos[2])-h):-1;
        player.m_lastGroveX=u;player.m_lastGroveY=v;player.m_lastGroveStepValid=true;
        if(arch>=0) {
            const auto tread=site(p,Grove,3+13*arch,18);
            auto *owner=w.zone(tread.u/BlocksPerZone,tread.v/BlocksPerZone);
            if(owner)for(int i=0;i<int(owner->m_objects.size());++i) {
                if(owner->m_objects[i].unused38!=(Mark|(Grove<<8)|(RootArch+arch)))continue;
                Interaction passage;passage.type=InteractionUseObject;
                passage.position={owner->m_position[0],owner->m_position[1],i};
                std::copy(player.m_legacySeal.begin(),player.m_legacySeal.end(),passage.homeOwner);
                operate(w,*owner,player,passage,out);
                if(!player.m_lastGroveStepValid)return;
                break;
            }
        }
    }
    if(beat(400))groveSigns(w,player,p,h,dx,dy,pos,out);
    auto target=site(p,Grove,-9,7);
    bool moving=player.m_entityData.velocity.squaredLength()>.08f || player.m_entityData.acceleration.squaredLength()>.12f;
    const bool byTrees=wollay::magnitude(dx)<=48 && wollay::magnitude(dy)<=41 &&
                       int(pos[2])>h-3 && int(pos[2])<h+9;
    const unsigned now=unsigned(w.m_clock);
    if(!byTrees || now-player.m_lastGroveListen>unsigned((std::max)(ms,0)+350))player.m_groveQuiet=0;
    player.m_lastGroveListen=now;
    if(byTrees && listening(ms,player.m_groveQuiet,moving)) {
        float vx=float(target.u-x),vy=float(target.v-y),d=std::sqrt(vx*vx+vy*vy);
        if(d>1) {vx/=d;vy/=d;}
        Point ear=pos;ear[0]+=Fixed(vx*6);ear[1]+=Fixed(vy*6);ear[2]+=Fixed(2);
        sound(out,ear,GroveLeafTurn,.94f+float((p.key>>5)%9)*.012f,.26f);
        light(out,ear,{vx*4,vy*4,.1f},{.58f,.79f,.60f,.78f},.11f,3);
    }
    if(beat(320)) {
        float strength=0;
        for(const auto &tab:player.m_inventory.m_inventoryTabs)for(const auto &stack:tab) if(stack.quantity>0 &&
            artifactName(stack.item) && stack.item.modifier==artifactCode(p,stack.item.modifier&7))
            strength=float(resonance(dx-16,dy-10));
        if(strength>0) {
            auto hand=pos;hand[2]+=Fixed(1);light(out,hand,{0,0,.3f},{.47f,.80f,.74f,.9f},.05f+.045f*strength,1);
            if((w.m_clock/320)%(14-int(strength)*2)==0)sound(out,hand,SoundChannel2,.6f+.12f*strength,.06f+.03f*strength);
        }
        if((w.m_time>=18*3600000 || w.m_time<5*3600000) && int(pos[2])>h-4) {
            int t=(w.m_clock/640)%8;auto lantern=point(site(p,Grove,-12-2*t,5+2*t),h+3);
            light(out,lantern,{0,0,.3f},{.39f,.72f,.88f,.8f},.21f,2);
        }
    }
    if(beat(740)) {
        int stormDay=0;
        bool after=stormTracks(w.m_day,w.m_time,stormDay) &&
            sky::at(w.m_generationSeed,stormDay,15*3600000).weather==sky::Weather::Thunder;
        if(after && byTrees && (w.m_clock/740)%5==0) {
            const auto bough=site(p,Grove,16,7);
            for(int i=0;i<9;++i) {
                // A narrow pair of hoof tips leads from the wet verge to the
                // real knotted bough. Skip water, buried floors and obstructions.
                const auto pad=site(p,Grove,-4+2*i+(i%2),2+i);
                auto *field=w.getField(pad.u,pad.v);
                if(!field)continue;
                const int top=(std::min)(h+6,field->m_baseZ+field->m_size-1);
                for(int floor=top;floor>=h-4 && floor>=field->m_baseZ;--floor) {
                    const auto &block=w.getBlock(pad.u,pad.v,floor,nullptr);
                    if(block.blockType()==BlockAir || (floor>=h+2 && block.blockType()==BlockLeaves))continue;
                    if(!block.isSolid() || block.isInterior() || block.blockType()==BlockLeaves || block.blockType()==BlockTree ||
                       w.getBlock(pad.u,pad.v,floor+1,nullptr).blockType()!=BlockAir)break;
                    ServerUpdates::ParticlePacket print;print.type=GroveHoof;print.count=1;print.spread=0;
                    print.position=point(pad,floor+1);print.position[2]+=Fixed(.021f);
                    print.acceleration={float(std::atan2(float(pad.u-bough.u),float(bough.v-pad.v))*57.2957795),0,0};
                    print.size=.29f;print.color={.28f,.35f,.30f,1.f};out.particles.push_back(print);
                    break;
                }
            }
        }
        if(int(pos[2])<h-6 && sky::at(w.m_generationSeed,w.m_day,w.m_time).weather==sky::Weather::Thunder && (w.m_clock/740)%12<3)
            sound(out,point(site(p,Grove,32,36),h-9),SoundChannel2,.47f,.35f);
    }
}
} }
#include "AncientLayers.inl" // 2.2.39: the old peoples' ruins and sealed gates
