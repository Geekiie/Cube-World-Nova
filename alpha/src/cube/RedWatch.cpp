#include "cube/RedWatch.h"
#include "cube/World.h"
#include "cube/Spawn.h"
#include "cube/ServerUpdates.h"
#include "cube/CreatureIds.h"
#include "cube/RaceIds.h"
#include "cube/ItemIds.h"
#include "cube/ParticleIds.h"
#include "cube/WalkPathBehavior.h"
#include "cube/CombatBehavior.h"
#include "cube/SequentialBehavior.h"
#include "cube/BytesIO.h"
#include "Nova.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

namespace cube { namespace redwatch {
namespace {
using Point=plasma::Vector<3,Fixed>;
using Vec=plasma::Vector<3,float>;
using Color=plasma::Vector<3,unsigned char>;
const Color ember{251,176,83}, cold{75,72,80}, iron{66,67,75}, brass{162,119,71};
const char *const names[]={"Cinder Warder","Ash Fletch","Knell Keeper"};
std::string key(int cx,int cy) {return "nova/red-watch/v1/"+std::to_string(cx)+"_"+std::to_string(cy);}
bool load(World &w,Watch &a) {
    if (a.loaded || !a.available) return a.loaded;
    BytesIO raw; bool found=false;
    if (!w.m_database.readOptional(key(a.cx,a.cy),raw,found)) return false;
    Memory m;
    if (found) {
        if (raw.size()!=sizeof(m)) {a.available=false;return false;}
        std::memcpy(&m,raw.data(),sizeof(m));
        if (!valid(m)) {a.available=false;return false;}
    }
    a.book=m;a.loaded=true;
    return true;
}
bool save(World &w,Watch &a,const Memory &m) {
    if (!w.m_database.write(key(a.cx,a.cy),reinterpret_cast<const char*>(&m),sizeof(m))) return false;
    a.book=m;
    return true;
}
// A point of the watched road: out blocks beyond the town's frame and lateral across it.
// Older towns keep their watch on the east or west axis gate (gate -1 or 1). Revision 7
// gates face the town's roads (organic::Gate); gate g+1 names the g-th of them.
wollay::WardPoint watchPoint(const wollay::TownPlan &p,int gate,int out,int lateral) {
    if(!wollay::organic::active(p)) return {gate*(p.extent+out),lateral};
    const auto &gates=wollay::organic::net(p).gates;
    const auto q=wollay::organic::gateFrame(p,gates[size_t(gate-1)%gates.size()],out,lateral);
    return {q.u,q.v};
}
// Choose the same viable gate for all four approaching zones. Never cross a
// zone edge when generating a cohort or reading its street furniture.
int gateSide(const wollay::TownPlan &p) {
    std::vector<int> order;
    if(wollay::organic::active(p)) {
        const int count=int(wollay::organic::net(p).gates.size());
        const int first=(p.key&4)?count-1:0;
        for(int k=0;k<count;++k) order.push_back((first+k)%count+1);
    } else {
        const int first=(p.key&4)?-1:1;
        order={first,-first};
    }
    for (int sign:order) {
        int zx=-1,zy=-1;bool fits=true;
        for (int u:{6,25}) for (int v:{-5,7}) {
            const auto q=watchPoint(p,sign,u,v);
            int x=wollay::wardX(p,q)/256,y=wollay::wardY(p,q)/256;
            if (zx<0) {zx=x;zy=y;}
            if(x!=zx || y!=zy)fits=false;
        }
        if(fits)return sign;
    }
    return 0;
}
int floor(World &w,Zone &z,int x,int y) {
    if (x/256!=z.m_position[0] || y/256!=z.m_position[1])return -1;
    const auto &f=z.m_fields[(x&255)+256*(y&255)];
    for (int h=f.m_baseZ+f.m_size-1;h>=f.m_baseZ;--h) {
        const auto b=w.getBlock(x,y,h,&z);
        if (b.blockType()==BlockAir) continue;
        if (!b.isSolid() || b.blockType()==BlockLeaves || b.blockType()==BlockTree || b.isInterior())return -1;
        return h+1;
    }
    return -1;
}
Point point(int x,int y,int z) {return {Fixed(x)+.5f,Fixed(y)+.5f,Fixed(z)};}
void sound(ServerUpdates &out,const Point &position,float pitch,float gain) {
    ServerUpdates::SoundPacket note;note.sound=Horn;note.position=Vec(position);note.pitch=pitch;note.volume=gain;
    out.sounds.push_back(note);
}
void sparks(ServerUpdates &out,const Point &position,bool victory) {
    ServerUpdates::ParticlePacket p;p.position=position;p.type=ParticleGlow;p.acceleration={0,0,1.1f};
    p.color=victory?plasma::Vector<4,float>{1.f,.67f,.27f,.86f}:plasma::Vector<4,float>{.82f,.17f,.09f,.71f};
    p.count=victory?16:4;p.spread=victory?.9f:.34f;p.size=.13f;
    out.particles.push_back(p);
}
void lamp(World &w,Zone &z,ServerUpdates &out) {
    auto &a=z.m_redWatch;
    const auto &target=a.book.defenses>0 && !a.open?ember:cold;
    Block b(target,BlockBuilding);
    if(w.getBlock(a.x,a.y,a.z+3,&z).color==target)return;
    w.setBlock(a.x,a.y,a.z+3,b,&z);
    // Materialize from the settlement ledger on every reload. The network
    // block carries the exact same color as the host, including to late joiners.
    Zone::CubeChange change;change.position={a.x,a.y,a.z+3};change.block=b;change.day=-1;
    auto &all=z.m_blockChanges;
    auto it=std::find_if(all.begin(),all.end(),[&](const auto &c){return c.position==change.position;});
    if(it==all.end())z.recordBlock(change);else *it=change;
    z.m_modified=true;out.blocks.push_back(change);
}
Item weapon(int shape,int material,int level) {
    Item i;i.category=ItemCategoryWeapon;i.id=static_cast<unsigned char>(shape);i.level=static_cast<short>(level);i.material=static_cast<char>(material);return i;
}
}
bool lit(World &w,Zone &z) {
    const auto &a=z.m_redWatch;
    return a.count && w.getBlock(a.x,a.y,a.z+3,&z).color==ember;
}
void furnish(World &w,Zone &z,const wollay::TownPlan &p,int level) {
    if(!p.compact || (p.size!=wollay::City && p.size!=wollay::Capital))return;
    if(std::abs(p.cx-int(w.m_spawnPoint[0]))<750 && std::abs(p.cy-int(w.m_spawnPoint[1]))<750)return;
    // The global seat has its own guard and tower. This watch belongs to
    // ordinary regional strongholds spaced along the long roads.
    if(std::abs(p.cx-8388608)<1200 && std::abs(p.cy-8388608)<1200)return;
    const int sign=gateSide(p);
    if(!sign)return;
    const wollay::WardPoint gate=watchPoint(p,sign,8,6);
    const int x=wollay::wardX(p,gate),y=wollay::wardY(p,gate);
    if(x/256!=z.m_position[0] || y/256!=z.m_position[1])return;
    const int z0=floor(w,z,x,y);
    if(z0<2)return;
    Point places[3];
    const int distances[]={13,20,24},lanes[]={0,-3,2};
    for(int i=0;i<3;++i) {
        const wollay::WardPoint q=watchPoint(p,sign,distances[i],lanes[i]);
        int px=wollay::wardX(p,q),py=wollay::wardY(p,q),h=floor(w,z,px,py);
        if(h<1 || std::abs(h-z0)>6)return;
        places[i]=point(px,py,h);
    }
    auto &a=z.m_redWatch;a.first=z.m_baseSpawnCount;a.count=3;a.cx=p.cx;a.cy=p.cy;a.x=x;a.y=y;a.z=z0;
    // A forked iron beacon marks this particular road through every season.
    for(int dz=0;dz<5;++dz)w.setBlock(x,y,z0+dz,Block(dz==3?cold:dz==2?brass:iron,BlockBuilding),&z);
    for(int side:{-1,1}) {
        int sx=x+(p.turn?side:0),sy=y+(p.turn?0:side);
        for(int dz=2;dz<=3;++dz)w.setBlock(sx,sy,z0+dz,Block(dz==2?brass:iron,BlockBuilding),&z);
    }
    const size_t old=z.m_spawns.size();
    const int races[]={RaceSkeleton,RaceUndeadFemale,RaceLich},jobs[]={ClassWarrior,ClassRanger,ClassMage};
    const int weapons[]={WeaponSword,WeaponBow,WeaponStaff};
    const char *pieces[]={"pike","fletch","knell"};
    for(int i=0;i<3;++i) {
        auto *s=new Spawn;s->position=places[i];s->race=races[i];s->hostilityType=HostilityEnemy;
        s->level=(std::max)(2,level+1+i);s->classType=static_cast<unsigned char>(jobs[i]);
        s->specialization=i==0?SpecializationGuardian:SpecializationFirst;s->setName(names[i]);s->spawnRadius=90;
        s->questZone={z.m_position[0],z.m_position[1],FirstTag+i};
        s->creatureId=0x5257000000000000LL+(static_cast<long long>(z.m_position[1])*65536+z.m_position[0])*8+i;
        fillAppearance(s->race,s->appearance,nullptr);
        s->appearance.shoulderModel=nova::modelSlot("zz-nova-fieldcraft",std::string(46,'z')+"-watch-"+pieces[i]+".cub",s->appearance.shoulderModel);
        s->equipment.weaponRight=weapon(weapons[i],i==0?ItemMaterialIron:i==1?ItemMaterialWood:ItemMaterialBone,s->level);
        if(i==0)s->equipment.weaponLeft=weapon(WeaponShield,ItemMaterialIron,s->level);
        s->multipliers.hp=i==2?265.f:i==0?160.f:110.f;s->multipliers.damage=i==2?1.18f:1.05f;
        s->multipliers.armor=i==0?1.35f:1.f;s->rarity=i==2?1:0;
        if(i==2)s->specialSkills.push_back(AbilityFireVortex);
        auto *advance=new WalkPathBehavior(1.3f);advance->m_timer=0;
        const wollay::WardPoint stop=watchPoint(p,sign,6+i,-2+i*2);
        int gx=wollay::wardX(p,stop),gy=wollay::wardY(p,stop),gz=floor(w,z,gx,gy);
        if(gz>0)advance->m_path.push_back(point(gx,gy,gz));
        // March up the road until a traveler engages. A warder then closes
        // behind a shield, the fletcher fights at bow range and the keeper
        // uses its staff and fire vortex. Resume the patrol after combat.
        auto *patrol=new SequentialBehavior;
        patrol->m_behaviors.push_back(new CombatBehavior(i==2?28.f:i==1?25.f:17.f));
        patrol->m_behaviors.push_back(advance);
        s->m_behavior=patrol;
        z.m_spawns.push_back(s);
    }
    std::rotate(z.m_spawns.begin()+a.first,z.m_spawns.begin()+old,z.m_spawns.end());
    z.m_baseSpawnCount+=a.count;
}
void tick(World &w,Zone &z,const std::list<Creature*> &walkers,const sky::Sky &sky,ServerUpdates &out) {
    auto &a=z.m_redWatch;
    if(!a.count || !load(w,a))return;
    const auto signal=point(a.x,a.y,a.z+3);
    bool travelersNearby=false;
    for(auto *walker:walkers)if(walker && walker->m_entityData.hp>0 && Vec(walker->m_entityData.position-signal).squaredLength()<95.f*95.f){travelersNearby=true;break;}
    const int night=sky.minute<240?sky.day-1:sky.day;
    const bool red=sky.weather==sky::Weather::RedMoon && sky.intensity>.12f;
    if(red && travelersNearby && night!=a.book.night) {
        auto m=a.book;m.night=night;m.defeated=0;
        if(!save(w,a,m))return;
        sound(out,signal,.82f,.85f);
    }
    bool fighting=false;
    if(!red && a.open && travelersNearby)for(int i=0;i<3;++i) {
        auto *actor=w.creatureByID(z.m_spawns[a.first+i]->creatureId);
        if(actor && actor->m_entityData.hp>0 && !actor->m_aggro.empty())fighting=true;
    }
    a.open=a.book.defeated!=7 && ((red && a.book.night==night) || fighting);
    lamp(w,z,out);
    if(travelersNearby && a.open && w.m_clock/1800!=(w.m_clock-500)/1800)sparks(out,signal,false);
}
bool finish(World &w,Creature &c,ServerUpdates &out) {
    int i=role(c.m_entityData.questZone[2]);
    if(i<0)return true;
    auto *z=w.zone(c.m_entityData.questZone[0],c.m_entityData.questZone[1]);
    if(!z || !z->m_redWatch.count)return false;
    auto &a=z->m_redWatch;
    if(!called(a,i) || c.m_id!=z->m_spawns[a.first+i]->creatureId)return false;
    auto m=a.book;m.defeated|=1<<i;
    if(m.defeated==7)++m.defenses;
    if(!save(w,a,m))return false;
    auto signal=point(a.x,a.y,a.z+3);
    if(m.defeated==3)sound(out,signal,.68f,.78f);
    if(m.defeated==7){
        a.open=false;lamp(w,*z,out);sound(out,signal,1.24f,.72f);sparks(out,signal,true);
    }
    return true;
}
int news(World &w,const wollay::TownPlan &p) {
    int sign=gateSide(p);
    if(!sign)return 0;
    wollay::WardPoint q=watchPoint(p,sign,8,6);
    auto *z=w.zone(wollay::wardX(p,q)/256,wollay::wardY(p,q)/256);
    if(!z || !z->m_redWatch.count) {
        // The keeper's defeat is local history even when their gate is beyond the loaded street.
        // An unloaded gate cannot announce a current assault. A guest receives authority-marked speech.
        if(w.m_client)return 0;
        const unsigned tick=unsigned(w.m_clock);const auto place=std::make_pair(p.cx,p.cy);
        auto it=w.m_heardWatch.find(place);
        if(it!=w.m_heardWatch.end() && int(it->second.first-tick)>0)return it->second.second;
        BytesIO b;bool found=false;Memory memory;int report=0;
        if(w.m_database.readOptional(key(p.cx,p.cy),b,found) && found && b.size()==sizeof(memory)) {
            b.read(&memory,sizeof(memory));if(valid(memory) && memory.defenses>0)report=2;
        }
        if(w.m_heardWatch.size()>=32 && it==w.m_heardWatch.end())w.m_heardWatch.erase(w.m_heardWatch.begin());
        w.m_heardWatch[place]={tick+18000,report};return report;
    }
    auto &a=z->m_redWatch;
    if(!load(w,a))return 0;
    return a.open?1:a.book.defenses?2:0;
}
} }
