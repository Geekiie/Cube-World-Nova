#include "cube/WollayLocal.h"
#include "cube/ReedwakeCard.h"
#include "cube/TravelerIdentity.h"
#include "cube/WollayLocalTrade.h"
#include "cube/ReachableDrops.h"
#include "cube/WollaySky.h"
#include <cmath>
#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include "cube/Spawn.h"
#include "cube/RaceIds.h"
#include "cube/CreatureIds.h"
#include "cube/ItemIds.h"
#include "cube/Interaction.h"
#include "cube/ServerUpdates.h"
#include "cube/Serializer.h"
#include "cube/BytesIO.h"
#include "cube/WalkPathBehavior.h"
#include "cube/CombatBehavior.h"
#include "cube/SoundIds.h"
#include <cstring>

namespace cube {namespace local {
namespace {
using Point=plasma::Vector<3,Fixed>;
using Color=plasma::Vector<3,unsigned char>;
using wollay::CrownPlan;
constexpr long long residentsBase=SpringWolfId-SpringWolf;
bool within(const Point &a,const Point &b,float r){return plasma::Vector<3,float>(a-b).squaredLength()<=r*r;}
int floor(const CrownPlan &p){auto a=spot(p,0,-43);return wollay::crownGrade(p,a.u,a.v);}
Point at(const CrownPlan &p,int x,int y,int dz=1){auto q=spot(p,x,y);return {Fixed(q.u)+.5f,Fixed(q.v)+.5f,Fixed(floor(p)+dz)};}
bool inside(const Zone &z,wollay::WardPoint q){return q.u/256==z.m_position[0] && q.v/256==z.m_position[1];}
void put(World &w,Zone &z,wollay::WardPoint q,int h,Color color,int type){
    Block b(color,static_cast<unsigned char>(type));w.setBlock(q.u,q.v,h,b,&z);
    if(auto *f=w.getField(q.u,q.v,&z))f->getMutableBlock(h-f->m_baseZ)=b;
}
void post(Zone &z,const CrownPlan &p,int x,int y,int role,int model) {
    Zone::Object o;o.position=at(p,x,y);o.rotation=0;o.type=model;o.size={1.8f,1.8f,1.5f};o.unused38=Marker|role;
    z.m_objects.push_back(o);
}
bool underEaves(World &w,const CrownPlan &p) {
    const auto q=spot(p,3,-6);
    const auto weather=sky::at(w.m_generationSeed,w.m_day,w.m_time);
    return sky::rainfall(weather,w.m_generationSeed,q.u,q.v)>=.38f;
}
Point taskPoint(const CrownPlan &p,int role,bool fete,int time,bool dance,bool under=false){
    if (fete && under)
        return role==Cook?at(p,11,3):role==Minstrel?at(p,9,6):at(p,14,3);
    if(role==Cook)return fete?at(p,4,-6):at(p,11,3);
    if(role==Minstrel)return fete?at(p,dance?2:-2,-4):tavernSong(time)?at(p,9,7):at(p,6,1);
    return fete?at(p,8,-8):at(p,15,6);
}
class TownRoutine final : public Behavior {
public:
    explicit TownRoutine(int n):role(n){}
    Behavior *clone() override{return new TownRoutine(role);}
    bool Update(Creature *c,World *w,int elapsed,ServerUpdates *out) override {
        if((beat+=elapsed)<230)return true; beat=0;
        const auto p=wollay::crownPlan(w->m_generationSeed,w->m_livingGeography);
        bool active=festival(w->m_generationSeed,w->m_day,w->m_time);
        // Aven steps out for the dance and returns to the reeds for a complete verse.
        const bool dancing = dancingBar(w->m_clock);
        const auto phase=fairWork(w->m_generationSeed,w->m_day,w->m_time);
        const bool covered=active && underEaves(*w,p);
        auto target=taskPoint(p,role,active,w->m_time,dancing,covered);
        if (role==WeaverGuest && phase==FairWork::Winding) target=at(p,-3,-5);
        if (role==WeaverGuest && phase==FairWork::Clearing) target=at(p,11,-5);
        // Use the open porch when crossing the two side walls or the hearth.
        const auto here=wollay::crownLocal(p,int(c->m_entityData.position[0]),int(c->m_entityData.position[1]));
        const auto there=wollay::crownLocal(p,int(target[0]),int(target[1]));
        const int x=here.u+p.span-288,y=here.v-83;
        if (((y>0 && there.v<83) || (y<0 && there.v>83)) && (x<7 || x>17))
            target=at(p,10,y>0?2:-2);
        const bool arrived=within(c->m_entityData.position,target,1.8f);
        const bool playing=role==Minstrel && (active || tavernSong(w->m_time)) &&
            ((w->m_clock/520)%24)<6 && within(c->m_entityData.position,taskPoint(p,role,active,w->m_time,false,covered),3.5f);
        const bool work=arrived && (active && role==Cook ||
           role==WeaverGuest && phase!=FairWork::Rest);
        c->m_entityData.questZone[2]=Actor|role|(active?0x100:0)|(playing?0x200:0)|(work?0x400:0);
        if(!within(c->m_entityData.position,target,1.65f)){
            WalkPathBehavior walk(1.3f);walk.m_timer=0;walk.m_path.push_back(target);walk.Update(c,w,230,out);
        }else{c->clearPath();c->m_entityData.acceleration={0,0,0};}
        return true;
    }
private:int role,beat=0;
};
class BathWolf final : public Behavior {
public:
    BathWolf():combat(8.f){}
    Behavior *clone() override{return new BathWolf;}
    bool Update(Creature *c,World *w,int elapsed,ServerUpdates *out) override {
        const auto p=wollay::crownPlan(w->m_generationSeed,w->m_livingGeography);auto q=spot(p,0,0);
        auto *z=w->zone(q.u/256,q.v/256);
        if(z && z->m_alderWolfQuiet && unsigned(w->m_clock)-z->m_alderWolfStart<45000u){
            c->m_entityData.hostilityType=HostilityFriendlyNpc;
            c->m_entityData.currentAbility=AbilitySleep;c->m_entityData.acceleration={0,0,0};return true;
        }
        if(z)z->m_alderWolfQuiet=false;
        c->m_entityData.hostilityType=HostilityEnemy;
        if(c->m_entityData.currentAbility==AbilitySleep)c->m_entityData.currentAbility=AbilityNone;
        const auto home=at(p,-16,-7);
        Creature *target=w->creatureByID(c->maxAggroTarget());
        if(!target && c->m_opponentId)target=w->creatureByID(c->m_opponentId);
        // Bristle guards the far bank. Diners and the dancers are beyond his territory.
        const bool leavePatron=(target && !within(target->m_entityData.position,home,12.f)) ||
            !within(c->m_entityData.position,home,13.f);
        if(leavePatron) {
            c->m_aggro.clear();c->m_opponentId=0;c->clearPath();
            c->m_entityData.currentAbility=AbilityNone;
        } else if(combat.Update(c,w,elapsed,out))return true;
        if(!within(c->m_entityData.position,home,2)){
            WalkPathBehavior walk(1.2f);walk.m_timer=0;walk.m_path.push_back(home);walk.Update(c,w,elapsed,out);
        }
        return true;
    }
private:CombatBehavior combat;
};
void placeActor(Zone &z,const CrownPlan &p,int n) {
    auto *s=new Spawn; const int races[]={0,RaceDwarfFemale,RaceElfMale,RaceHumanFemale,RaceWolf};
    const char *names[]={"","Ro Candlepot","Aven Reed","Wen Moss","Bristle"};
    s->position=n==SpringWolf?at(p,-16,-7):taskPoint(p,n,false,12*3600000,false);
    s->race=races[n];s->creatureId=residentsBase+n;s->level=1;
    s->hostilityType=n==SpringWolf?HostilityEnemy:HostilityFriendlyNpc;s->questZone={0,0,Actor|n};
    s->spawnRadius=n==SpringWolf?36.f:70.f;
    if(n==SpringWolf)s->m_behavior=new BathWolf;else s->m_behavior=new TownRoutine(n);
    s->setName(names[n]);z.m_spawns.push_back(s);
}
void note(ServerUpdates &out,const Point &where,int index) {
    static constexpr float pitches[]={.78f,.98f,1.17f,.98f,.78f,1.31f};
    ServerUpdates::SoundPacket s;s.position=plasma::Vector<3,float>(where);s.sound=ReedVoice;
    s.volume=.17f;s.pitch=pitches[index];out.sounds.push_back(s);
}
Item product(const CrownPlan &p,int kind,int classType) {
    Item i;i.modifier=code(p,kind);
    if(kind==Shawl){
        i.category=ItemCategoryShoulder;
        i.material=classType==ClassWarrior?ItemMaterialIron:classType==ClassMage?ItemMaterialSilk:
                   classType==ClassRogue?ItemMaterialCotton:ItemMaterialLinen;
        i.rarity=1;
    }else if(kind==Stone){i.category=ItemCategoryMaterial;i.id=MaterialItemCrystal;}
    else {i.category=ItemCategoryConsumable;i.id=kind==FeastBowl?ConsumableMushroomSpit:ConsumableGinsengSoup;}
    return i;
}
struct IngredientSpot {Zone *zone=nullptr;int slot=-1;float distance=25.f;};
struct Board {IngredientSpot mushroom,water,fiber;};
Board offerings(World &w,Creature &p,const Point &counter,const Zone::Object *fitting=nullptr) {
    Board board;const auto hand=p.sightPosition(),top=counter+Point(0,0,1.f);
    const int x=int(counter[0]),y=int(counter[1]);
    for(int zx=(std::max)(0,x-5)/256;zx<=(x+5)/256;++zx)for(int zy=(std::max)(0,y-5)/256;zy<=(y+5)/256;++zy) {
        auto *z=w.zone(zx,zy);if(!z)continue;
        for(int i=0;i<int(z->m_items.size());++i) {
            const auto &d=z->m_items[i];
            if(d.dropDay<0 || d.hiddenTimeRemaining || d.flags || d.item.category!=ItemCategoryMaterial ||
               d.item.modifier || d.item.spiritCount || !d.availableTo(p.m_id,p.m_entityData.name) ||
               !within(d.position,p.m_entityData.position,4.f))continue;
            auto *spot=d.item.id==MaterialItemMushroom?&board.mushroom:d.item.id==MaterialItemWaterFlask?&board.water:
                d.item.id==MaterialItemFiber?&board.fiber:nullptr;
            const float distance=plasma::Vector<3,float>(d.position-counter).squaredLength();
            if(!spot || distance>=spot->distance)continue;
            const auto target=d.position+Point(0,0,.2f);
            if(w.interactionLine(hand,target,5.f,fitting) && w.interactionLine(top,target,6.f,fitting))
                *spot={z,i,distance};
        }
    }
    return board;
}
bool resolve(World &w,Creature &player,const std::string &key,const Memory &old,const Memory &next,
             Reply answer,const Board &f,long long speaker,ServerUpdates &out) {
    const int kind=answer==Dinner?Broth:answer==Thread?Shawl:answer==Bathstone?Stone:answer==FullBowl?FeastBowl:0;
    if(kind){
        std::map<Zone*,std::vector<int>> consumed;
        auto take=[&](const IngredientSpot &spot){if(!spot.zone || spot.slot<0 || spot.slot>=int(spot.zone->m_items.size()))return false;
            consumed[spot.zone].push_back(spot.slot);return true;};
        if(answer==Dinner && (!take(f.mushroom) || !take(f.water)))return false;
        if(answer==Thread && !take(f.fiber))return false;
        const auto feet=player.m_entityData.position-Point(0,0,Fixed(player.m_entityData.appearance.size[2]*.5f));
        auto plate=feet;reachable_drops::settle(w,plate);
        if(!within(plate,feet,3.3f) || !w.interactionLine(player.sightPosition(),plate+Point(0,0,.2f),5.f))plate=feet;
        Zone *dest=w.zone(int(plate[0])/256,int(plate[1])/256);if(!dest)return false;
        consumed[dest];
        std::map<Zone*,std::vector<Zone::ZoneItem>> previous;std::map<Zone*,bool> dirty;
        for(auto &entry:consumed) {
            previous.emplace(entry.first,entry.first->m_items);dirty.emplace(entry.first,entry.first->m_modified);
            std::sort(entry.second.begin(),entry.second.end(),std::greater<int>());
            if(std::adjacent_find(entry.second.begin(),entry.second.end())!=entry.second.end())return false;
        }
        auto rollback=[&]{for(auto &entry:previous){entry.first->m_items.swap(entry.second);entry.first->m_modified=dirty.at(entry.first);}};
        bool saved=false;
        try {
            saved=w.m_database.writeAtomically([&] {
                for(auto &entry:consumed) {
                    auto &items=entry.first->m_items;for(int index:entry.second)items.erase(items.begin()+index);
                    entry.first->m_modified=true;
                }
                Zone::ZoneItem drop;drop.item=product(wollay::crownPlan(w.m_generationSeed,w.m_livingGeography),kind,player.m_entityData.classType);
                drop.rotation=0;drop.position=plate;drop.dropDay=w.m_day;drop.reservedId=player.m_id;drop.reservationMs=5000;
                strncpy_s(drop.reservedName,player.m_entityData.name,_TRUNCATE);dest->m_items.push_back(drop);
                for(const auto &entry:consumed)if(!w.saveZone(entry.first))return false;
                return w.m_database.write(key,reinterpret_cast<const char*>(&next),sizeof(next));
            });
        }catch(...){rollback();throw;}
        if(!saved){rollback();return false;}
        for(const auto &entry:consumed)out.items.emplace_back(*entry.first);
    }else if(std::memcmp(&next,&old,sizeof(next)) && !w.m_database.write(key,reinterpret_cast<const char*>(&next),sizeof(next)))return false;
    ServerUpdates::ScarPassage e{};e.worldSeed=w.getSeed();e.player=player.m_id;e.reply=ReplyBase+answer;
    e.deepest=speaker;e.discoveries=next.bits;out.scarPassages.push_back(e);
    return true;
}
}
namespace {
void dipperInterior(World &w, Zone &z, const CrownPlan &p, int base, int x, int y) {
    const auto q = spot(p,x,y);
    auto timber = [&](int h, const Color &c) { put(w,z,q,base+h,c,BlockBuilding); };
    const Color frame(95,72,54), oak(133,94,65), plaster(187,170,137);
    const bool left = x==4, right = x==20, rear = y==12;
    const bool jamb = ((left || right) && (y==0 || y==6 || rear)) || (rear && (x==11 || x==15));
    const bool window = ((left || right) && y>=7 && y<=10) || (rear && ((x>=6 && x<=9) || (x>=16 && x<=18)));
    const bool sideDoor = left && y>=2 && y<=4;
    if (left || right || rear) {
        for (int h=1;h<=6;++h) {
            if ((window && h>=3 && h<=5) || (sideDoor && h<=5)) continue;
            const bool sill=window && (h==2 || h==6);
            timber(h,h==1 || h==6 || jamb || sill?frame:plaster);
        }
    }
    // The street porch and the side entrance both lead into the minstrel's aisle.
    if (y==0 && (left || right))
        for(int h=1;h<=6;++h) timber(h,frame);
    if (y==0) timber(6,oak);
    const int ridge=7+(6-wollay::magnitude(y-6))/3;
    const Color slate[]={{91,102,98},{103,112,104},{114,119,105}};
    timber(ridge,y==6?Color(110,92,70):slate[(x/2+y/3)%3]);
    // Trestle tables and low benches leave the cook's counter and the central aisle clear.
    const bool table=(x>=6 && x<=8 || x>=15 && x<=17) && y==9;
    if(table) {
        if(x==6 || x==8 || x==15 || x==17)timber(1,frame);
        timber(2,oak);
    }
    if((x>=6 && x<=8 || x>=15 && x<=17) && y==11)timber(1,oak);
    if(right && y>=3 && y<=5)timber(3,frame);
    if(x==19 && y>=3 && y<=5) {
        timber(1,frame);timber(2,oak);
        if(y==3)timber(3,{142,159,137});
    }
}
void dipperLamps(Zone &z,const CrownPlan &p) {
    for (const auto q : {wollay::WardPoint{5,0},wollay::WardPoint{19,0},wollay::WardPoint{13,11}}) {
        Zone::Plant lamp;
        lamp.type=PlantLantern02;lamp.position=at(p,q.u,q.v,5);
        lamp.scale=.075f;lamp.rotation=0;lamp.daylight=255.f;
        lamp.flags=1<<PlantFlagEmissive;lamp.color={.68f,.48f,.28f};
        z.m_plants.push_back(lamp);
    }
}
}
void build(World &w,Zone &z) {
    if(!w.m_hasMarketWard || w.getName().empty())return;
    auto p=wollay::crownPlan(w.m_generationSeed,w.m_livingGeography);if(!inside(z,spot(p,0,0)))return;
    z.m_alderBath=true;int base=floor(p);
    z.m_plants.remove_if([&](const Zone::Plant &a){
        auto q=wollay::crownLocal(p,int(a.position[0]),int(a.position[1]));
        int x=q.u+p.span-288,y=q.v-83;
        return (wollay::magnitude(x)<=22 && y>=-12 && y<=15) || (wollay::magnitude(x)<=2 && y>=-28 && y<-12);
    });
    for(int x=-22;x<=22;++x)for(int y=-28;y<=15;++y){
        if(y<-12 && wollay::magnitude(x)>2)continue;
        auto q=spot(p,x,y);auto *f=w.getField(q.u,q.v,&z);if(!f)continue;
        int top=f->m_baseZ+f->m_size-1;bool water=inPool(x,y);
        // A shallow shelf at the bath stone and another facing the side door
        // connect the deep water to dry ground in single-block steps.
        const int depth=poolDepth(x,y);
        int ground=base-depth;
        for(int j=top;j>ground;--j)put(w,z,q,j,{0,0,0},BlockAir);
        for(int j=top+1;j<ground;++j)put(w,z,q,j,{135,127,101},BlockRock);
        put(w,z,q,ground,water?Color(135,161,130):Color(142,129,101),water?BlockRock:BlockRoad);
        if(water) {
            if(depth==2)put(w,z,q,base-1,{93,154,149},BlockWater);
            put(w,z,q,base,{115,177,165},BlockWater);
        }
        if(x>=4 && x<=20 && y>=0 && y<=12)
            dipperInterior(w,z,p,base,x,y);
    }
    dipperLamps(z,p);
    post(z,p,12,1,Pot,StaticObjectCampfire);post(z,p,-9,-3,ReedPipe,StaticObjectLever);
    post(z,p,-11,-1,Bath,StaticObjectStoneStool);post(z,p,11,-9,Weaver,StaticObjectTable);
    for(int n=Cook;n<=SpringWolf;++n)placeActor(z,p,n);
}
void updateSite(World &w,Zone &z) {
    if(!z.m_alderBath)return;
    bool active=festival(w.m_generationSeed,w.m_day,w.m_time);
    if(z.m_alderFlags==int(active))return;
    z.m_alderFlags=int(active);auto p=wollay::crownPlan(w.m_generationSeed,w.m_livingGeography);int base=floor(p);
    for(int x=-4;x<=12;++x) {
        auto q=spot(p,x,-7);
        if(x==-4 || x==12)for(int h=1;h<=7;++h)put(w,z,q,base+h,{108,82,62},BlockBuilding);
        else if(x%3!=0) {
            // Old saved zones can retain the original head-high solid pennant.
            const int h=base+6+(x%2!=0);
            const auto b=w.getBlock(q.u,q.v,h,&z);
            const Color old=x%2?Color(207,137,76):Color(100,161,146);
            if(b.blockType()==BlockBuilding && b.color==old) put(w,z,q,h,{0,0,0},BlockAir);
        }
    }
}
void atmosphere(World &w,Creature &c,int ms,ServerUpdates &out) {
    auto &pos=c.m_entityData.position;auto *z=w.zone(int(pos[0])/256,int(pos[1])/256);
    if(!z || !z->m_alderBath)return;auto p=wollay::crownPlan(w.m_generationSeed,w.m_livingGeography);
    if(w.m_clock/280!=(w.m_clock-ms)/280 && within(pos,at(p,-12,5),32)) {
        unsigned v=wollay::landHash(w.m_clock/280,17,26);
        auto pt=at(p,-12+int(v%9)-4,5+int((v>>8)%5)-2);
        ServerUpdates::ParticlePacket mist{};mist.position=pt;mist.type=SpringVapor;
        mist.color={.79f,.85f,.81f,.74f};mist.size=.54f;mist.count=1;out.particles.push_back(mist);
    }
}
void readCard(World &w,Creature &p,const Interaction &a,int role,const Point &place,long long speaker,const Memory &m,
              const reedwake::Scene &s,ServerUpdates &out) {
    ServerUpdates::ScarPassage e{};e.reply=reedwake::Page;e.worldSeed=w.getSeed();e.player=p.m_id;e.position=place;
    e.discoveries=a.pickupKey;e.layer=role;e.deepest=speaker;e.depth=reedwake::options(role,m,s);
    e.archiveDone=m.bits;e.move=(s.holiday?1:0)|(s.under?2:0)|(s.singing?4:0)|(s.pool?8:0)|(s.food?16:0)|(s.fiber?32:0)|(s.busy?64:0);
    if(m.lastFeast==w.m_day)e.depth&=~(1u<<reedwake::Meal);
    out.scarPassages.push_back(e);
}
namespace {
void listen(Zone &z,const Creature &p) {
    if(p.m_legacySeal==traveler::Seal{})return;
    auto existing=std::find_if(z.m_alderListeners.begin(),z.m_alderListeners.end(),
        [&](const Zone::AlderListener &l){return l.player==p.m_id;});
    if(existing!=z.m_alderListeners.end()) {
        if(existing->seal!=p.m_legacySeal)*existing={p.m_id,p.m_legacySeal,0};
    } else z.m_alderListeners.push_back({p.m_id,p.m_legacySeal,0});
}
bool teach(World &w,Zone &z,Creature *aven,bool performing,bool holiday,ServerUpdates &out) {
    auto &audience=z.m_alderListeners;
    if(!aven || aven->m_entityData.hp<=0 || !performing)audience.clear();
    audience.erase(std::remove_if(audience.begin(),audience.end(),[&](const Zone::AlderListener &l){
        auto *p=w.creatureByID(l.player);
        return !p || p->m_entityData.hp<=0 || p->m_entityData.hostilityType!=HostilityPlayer || p->m_legacySeal!=l.seal ||
            !within(p->m_entityData.position,aven->m_entityData.position,5.f) ||
            !w.interactionLine(p->sightPosition(),aven->sightPosition(),6.f);
    }),audience.end());
    if(audience.empty()){z.m_alderLessonNote=0;z.m_alderLessonPlaying=false;return false;}
    const unsigned now=unsigned(w.getClock()),gap=now-z.m_alderLessonTick;
    if(z.m_alderLessonNote && gap>1300) {
        z.m_alderLessonNote=0;for(auto &l:audience)l.heard=0;
    }
    if(z.m_alderLessonPlaying && gap<410)return true;
    z.m_alderLessonPlaying=true;z.m_alderLessonTick=now;
    const int beat=z.m_alderLessonNote;note(out,aven->m_entityData.position,beat);
    for(auto it=audience.begin();it!=audience.end();) {
        if(it->heard!=beat || ++it->heard<6){++it;continue;}
        auto *p=w.creatureByID(it->player);
        const auto key=traveler::key("nova/living-world/alder-bath/",it->seal.data());
        Memory old;
        if(traveler::load(w.m_database,key,old)) {
            auto next=old;next.bits|=Song;if(holiday)next.bits|=Festival;
            resolve(w,*p,key,old,next,Learned,{},aven->m_id,out);
        }
        it=audience.erase(it);
    }
    z.m_alderLessonNote=(beat+1)%6;
    return true;
}
}
void talk(World &w,Creature &player,Creature &npc,const Interaction &use,ServerUpdates &out) {
    if(w.m_client || player.m_entityData.hp<=0 || player.m_entityData.hostilityType!=HostilityPlayer ||
       npc.m_entityData.hp<=0 || !within(player.m_entityData.position,npc.m_entityData.position,5) ||
       !w.interactionLine(player.sightPosition(),npc.sightPosition(),6.f))return;
    int who=npc.m_entityData.questZone[2]&255;if(who<Cook || who>WeaverGuest)return;
    auto key=traveler::key("nova/living-world/alder-bath/",use.homeOwner);
    Memory old;if(!traveler::load(w.m_database,key,old))return;
    auto p=wollay::crownPlan(w.m_generationSeed,w.m_livingGeography);
    auto q=spot(p,0,0);auto *z=w.zone(q.u/256,q.v/256);if(!z)return;
    const bool wet=underEaves(w,p);
    bool active=festival(w.m_generationSeed,w.m_day,w.m_time) &&
        within(npc.m_entityData.position,taskPoint(p,who,true,w.m_time,false,wet),8);
    const bool singing=tavernSong(w.m_time) && within(npc.m_entityData.position,taskPoint(p,who,false,w.m_time,false),5);
    if(use.homeRevision==reedwake::Read || use.homeRevision==reedwake::Confirm) {
        const int role=reedwake::Speaker+who;
        const auto f=offerings(w,player,npc.m_entityData.position);reedwake::Scene scene;
        scene.holiday=active;scene.singing=singing;scene.under=wet;scene.fiber=f.fiber.zone!=nullptr;
        if(use.homeRevision==reedwake::Read){readCard(w,player,use,role,npc.m_entityData.position,npc.m_id,old,scene,out);return;}
        if(who==Minstrel && use.unused12a==reedwake::Listen && (active || singing)){listen(*z,player);return;}
        Memory next=old;auto answer=reedwake::decide(role,use.unused12a,scene,w.m_day,next);
        if(answer!=Quiet)resolve(w,player,key,old,next,answer,f,npc.m_id,out);
        return;
    }
    if (active && wet && who==WeaverGuest) {
        const auto f=offerings(w,player,npc.m_entityData.position);
        Memory next=old;
        auto answer=service(next,Weaver,true,false,f.fiber.zone!=nullptr,false);
        resolve(w,player,key,old,next,answer,f,npc.m_id,out);
        return;
    }
    if(who==Minstrel && (active || singing)){listen(*z,player);return;}
    bool performing=singing;
    Memory next=old;auto answer=chat(next,who,active,performing,w.m_day);
    resolve(w,player,key,old,next,answer,{},npc.m_id,out);
}
namespace {
bool springWater(World &w,const Creature &p,const CrownPlan &plan) {
    const auto &pos=p.m_entityData.position;const int x=int(pos[0]),y=int(pos[1]);
    const auto local=wollay::crownLocal(plan,x,y);
    if(!inPool(local.u+plan.span-288,local.v-83))return false;
    auto *z=w.zone(x/256,y/256);if(!z)return false;
    const float half=(std::max)(.15f,p.m_entityData.appearance.size[2]*.5f);
    const auto ankle=pos[2]-Fixed(half)+Fixed(.14f);
    const int base=floor(plan),h=int(ankle);
    if(h<base-2 || h>base)return false;
    return w.getBlock(x,y,h,z).blockType()==BlockWater;
}
bool quietWater(World &w,Creature &p) {
    if(p.m_entityData.stunTime>0 || p.m_entityData.currentAbility!=AbilityNone)return false;
    auto *foe=w.creatureByID(p.m_opponentId);
    return !foe || foe->m_entityData.hp<=0 || foe->m_entityData.hostilityType!=HostilityEnemy ||
        !within(foe->m_entityData.position,p.m_entityData.position,16.f);
}
void beginBath(World &w,Zone &z,const Creature &p,int slot) {
    if(p.m_legacySeal==traveler::Seal{})return;
    auto old=std::find_if(z.m_alderBathers.begin(),z.m_alderBathers.end(),[&](const Zone::AlderBather &b){return b.player==p.m_id;});
    if(old!=z.m_alderBathers.end() && old->seal==p.m_legacySeal)return;
    Zone::AlderBather b;b.player=p.m_id;b.seal=p.m_legacySeal;b.slot=slot;b.stone=z.m_objects[slot].position;
    b.start=p.m_entityData.position;b.hp=p.m_entityData.hp;b.lastTick=unsigned(w.getClock());
    if(old==z.m_alderBathers.end())z.m_alderBathers.push_back(b);else *old=b;
}
void soak(World &w,Zone &z,const CrownPlan &plan,bool holiday,ServerUpdates &out) {
    const unsigned now=unsigned(w.getClock());
    for(auto it=z.m_alderBathers.begin();it!=z.m_alderBathers.end();) {
        auto *p=w.creatureByID(it->player);
        auto *stone=it->slot>=0 && it->slot<int(z.m_objects.size())?&z.m_objects[it->slot]:nullptr;
        const unsigned dt=now-it->lastTick;
        if(!p || p->m_legacySeal!=it->seal || p->m_entityData.hp<=0 || p->m_entityData.hp<it->hp ||
           p->m_entityData.hostilityType!=HostilityPlayer || !stone || stone->position!=it->stone || stone->unused38!=(Marker|Bath) ||
           !within(it->start,p->m_entityData.position,1.8f) || !within(it->stone,p->m_entityData.position,5.f) ||
           !springWater(w,*p,plan) || !quietWater(w,*p) || !w.canTouch(p->sightPosition(),*stone,5.f) || dt>1500u) {
            it=z.m_alderBathers.erase(it);continue;
        }
        const unsigned before=it->elapsed;it->elapsed+=dt;it->lastTick=now;it->hp=p->m_entityData.hp;
        if(before/740!=it->elapsed/740) {
            ServerUpdates::ParticlePacket puff{};puff.type=SpringVapor;puff.position=p->m_entityData.position;
            puff.color={.79f,.85f,.81f,.74f};puff.size=.35f;puff.count=1;out.particles.push_back(puff);
        }
        if(it->elapsed<3200u){++it;continue;}
        auto key=traveler::key("nova/living-world/alder-bath/",it->seal.data());
        Memory old;if(traveler::load(w.m_database,key,old)) {
            auto next=old;const auto answer=service(next,Bath,holiday,false,false,false);
            resolve(w,*p,key,old,next,answer,{},p->m_id,out);
        }
        it=z.m_alderBathers.erase(it);
    }
}
void beginPipe(Zone &z,const Creature &p,int slot) {
    if(z.m_alderTune>=0 || p.m_legacySeal==traveler::Seal{})return;
    z.m_alderTune=slot;z.m_alderRackPosition=z.m_objects[slot].position;
    z.m_alderPiper=p.m_id;z.m_alderPiperSeal=p.m_legacySeal;
    z.m_alderNote=0;z.m_alderWolfHeard=true;
}
void playPipe(World &w,Zone &z,bool holiday,ServerUpdates &out) {
    if(z.m_alderTune<0)return;
    const int slot=z.m_alderTune;
    auto *p=w.creatureByID(z.m_alderPiper);
    auto *rack=slot<int(z.m_objects.size())?&z.m_objects[slot]:nullptr;
    if(!p || p->m_legacySeal!=z.m_alderPiperSeal || p->m_entityData.hp<=0 || p->m_entityData.hostilityType!=HostilityPlayer ||
       !rack || rack->unused38!=(Marker|ReedPipe) || rack->position!=z.m_alderRackPosition ||
       !within(rack->position,p->m_entityData.position,5.f) || !w.canTouch(p->sightPosition(),*rack,5.f)) {
        z.m_alderTune=-1;return;
    }
    auto *wolf=w.creatureByID(SpringWolfId);
    const auto mouth=rack->position+Point(0,0,1.35f);
    z.m_alderWolfHeard=z.m_alderWolfHeard && wolf && wolf->m_entityData.hp>0 && wolf->m_entityData.hostilityType==HostilityEnemy &&
        within(rack->position,wolf->m_entityData.position,19.f) && w.interactionLine(mouth,wolf->sightPosition(),20.f,rack);
    const unsigned now=unsigned(w.getClock()),gap=now-z.m_alderPipeTick;
    if(z.m_alderNote && gap>1300u){z.m_alderTune=-1;return;}
    if(z.m_alderNote && gap<390u)return;
    z.m_alderPipeTick=now;const int beat=z.m_alderNote++;
    note(out,rack->position,beat);
    ServerUpdates::ParticlePacket breath{};breath.type=SpringVapor;breath.position=mouth;
    breath.position[0]+=Fixed(-.55f+beat*.23f);breath.position[2]-=Fixed(beat*.115f);
    breath.color={.84f,.91f,.75f,.84f};breath.size=.28f;breath.count=1;out.particles.push_back(breath);
    if(z.m_alderNote!=6)return;
    z.m_alderTune=-1;
    auto key=traveler::key("nova/living-world/alder-bath/",z.m_alderPiperSeal.data());
    Memory old;if(!traveler::load(w.m_database,key,old) || !(old.bits&Song))return;
    auto next=old;const auto answer=service(next,ReedPipe,holiday,false,false,z.m_alderWolfHeard);
    if(!resolve(w,*p,key,old,next,answer,{},p->m_id,out) || answer!=WolfListens)return;
    z.m_alderWolfQuiet=true;z.m_alderWolfStart=now;
    wolf->m_aggro.clear();wolf->m_opponentId=0;wolf->clearPath();
    wolf->m_entityData.hostilityType=HostilityFriendlyNpc;wolf->m_entityData.acceleration={0,0,0};
}
}
void use(World &w,Zone &z,Creature &player,const Interaction &use,ServerUpdates &out) {
    if(w.m_client || player.m_entityData.hostilityType!=HostilityPlayer || player.m_entityData.hp<=0)return;
    auto &o=z.m_objects[use.position[2]];
    if(!within(o.position,player.m_entityData.position,5) || !w.canTouch(player.sightPosition(),o,5.f))return;
    auto key=traveler::key("nova/living-world/alder-bath/",use.homeOwner);
    Memory old;if(!traveler::load(w.m_database,key,old))return;
    int role=o.unused38&255;auto f=offerings(w,player,o.position,&o);
    auto *wolf=w.creatureByID(SpringWolfId);
    bool restless=wolf && wolf->m_entityData.hp>0 && wolf->m_entityData.hostilityType==HostilityEnemy && within(o.position,wolf->m_entityData.position,19);
    auto p=wollay::crownPlan(w.m_generationSeed,w.m_livingGeography);
    const bool inBath=role==Bath && springWater(w,player,p) && quietWater(w,player);
    if(role==Bath && !inBath && use.homeRevision!=reedwake::Read)return;
    bool holiday=festival(w.m_generationSeed,w.m_day,w.m_time);
    const bool covered=holiday && underEaves(w,p);
    if(role==Weaver && holiday && covered && use.homeRevision!=reedwake::Read) {
        resolve(w,player,key,old,old,UnderTheEaves,{},player.m_id,out);
        return;
    }
    if(role==Weaver && holiday){auto *weaver=w.creatureByID(residentsBase+WeaverGuest);holiday=weaver && within(weaver->m_entityData.position,o.position,7);}
    reedwake::Scene scene;scene.holiday=holiday;scene.under=covered;scene.pool=inBath;scene.wolf=restless;scene.busy=role==ReedPipe && z.m_alderTune>=0;
    scene.food=f.mushroom.zone && f.water.zone;scene.fiber=f.fiber.zone!=nullptr;
    if(use.homeRevision==reedwake::Read){readCard(w,player,use,role,o.position,0,old,scene,out);return;}
    Memory next=old;auto answer=use.homeRevision==reedwake::Confirm?reedwake::decide(role,use.unused12a,scene,w.m_day,next):
        service(next,role,holiday,scene.food,scene.fiber,restless);
    if(answer==Quiet)return;
    if(answer==Bathstone || answer==Steam){beginBath(w,z,player,use.position[2]);return;}
    if(answer==Music || answer==WolfListens){beginPipe(z,player,use.position[2]);return;}
    resolve(w,player,key,old,next,answer,f,player.m_id,out);
}
void tune(World &w,Zone &z,ServerUpdates &out) {
    if(!z.m_alderBath || w.m_client)return;
    if(z.m_alderBathers.empty() && z.m_alderListeners.empty() && !z.m_alderLessonPlaying && z.m_alderTune<0 && z.m_alderVerseBeat==w.m_clock/520)return;
    auto p=wollay::crownPlan(w.m_generationSeed,w.m_livingGeography);
    const int beat=w.m_clock/520;
    const bool active=festival(w.m_generationSeed,w.m_day,w.m_time);
    const bool wet=active && underEaves(w,p);
    auto *singer=w.creatureByID(residentsBase+Minstrel);
    const bool onStage=singer && (active || tavernSong(w.m_time)) &&
        within(singer->m_entityData.position,taskPoint(p,Minstrel,active,w.m_time,false,wet),active?8.f:5.f);
    const bool teaching=teach(w,z,singer,onStage,active,out);
    if (beat!=z.m_alderVerseBeat) {
        z.m_alderVerseBeat=beat;
        if (!teaching && z.m_alderTune<0 && beat%24>=0 && beat%24<6 && singer && singer->m_entityData.hp>0 &&
            (active || tavernSong(w.m_time)) &&
            within(singer->m_entityData.position,taskPoint(p,Minstrel,active,w.m_time,false,wet),3.5f))
            note(out,singer->m_entityData.position,beat%24);
    }
    playPipe(w,z,active,out);
    soak(w,z,p,active,out);
}
const wchar_t *itemName(const Item &i) {
    if((i.modifier&0xffff0000)!=Gift)return nullptr;
    switch(i.modifier&15){case Broth:return L"Alder spring broth";case Shawl:return L"Reedwake mantle";
        case Stone:return L"Striped bathstone";case FeastBowl:return L"Reedwake mushroom bowl";default:return nullptr;}
}
const wchar_t *label(int tag) {
    switch(tag&255){case Pot:return L"Cook at Ro's broth fire";case Bath:return L"Soak beside the warm stones";
        case ReedPipe:return L"Play Aven's reed pipe";default:return L"Trade fiber at Wen's loom table";}
}
std::wstring invitation(World &w,const Creature &speaker,bool askingAtSpring) {
    const auto plan=wollay::crownPlan(w.m_generationSeed,w.m_livingGeography);
    const auto bath=spot(plan,0,0);
    const auto &pos=speaker.m_entityData.position;
    if (!nearDipper(bath,floor(plan),int(pos[0]),int(pos[1]),int(pos[2])))return {};
    const int days=daysToFair(w.m_generationSeed,w.m_day,w.m_time);
    if (!days && w.m_time>=9*3600000)
        return underEaves(w,plan)?L"Ro is serving under the Dipper's roof until eight.":
            L"Ro is serving by the spring until eight.";
    if (!days)return L"Ro opens the Reedwake table at nine this morning.";
    if (days==1)return L"Reedwake opens at the Dipper tomorrow at nine.";
    if (askingAtSpring)
        return L"Reedwake opens on Day "+std::to_wstring(static_cast<long long>(w.m_day)+days+1)+L", at nine.";
    return {};
}
std::wstring line(int answer) {
    switch(answer-ReplyBase){
    case UnderTheEaves:return L"The cloth is under cover. Take your fiber to Wen inside the Dipper.";
    case Steam:return L"Warm mineral water laps against the striped stones.";
    case Bathstone:return L"A smooth striped stone comes loose beneath your feet.";
    case Taught:return L"Set a mushroom and a water flask beside my hearth. One slow simmer makes Alder spring broth.";
    case MissingFood:return L"Ro knows the broth. Leave a mushroom and a water flask here once she has shown you.";
    case Dinner:return L"The water turns amber. Your Alder spring broth is ready.";
    case FullBowl:return L"One bowl for every visitor on Reedwake Day. Take yours while it's hot.";
    case AlreadyServed:return L"The tables stay open until dusk. Your Reedwake bowl is already served.";
    case WaitForSong:return L"I play inside the Dipper after five. On Reedwake Day we sing out by the bath.";
    case Learned:return L"Aven plays six notes, then lets you echo them. The pipe by the pool is tuned the same way.";
    case NeedSong:return L"The pipe has six worn finger holes. Someone at the Dipper knows their order.";
    case Music:return L"The six notes return across the water.";
    case WolfListens:return L"Bristle lowers his hackles and lies by the warm pool. The villagers call you Springfriend.";
    case OldStory:return L"They say Springfriend laid down a blade and sang a wolf to rest. That's how the little reed became our banner.";
    case Thread:return L"Wen folds the Reedwake mantle over your hands. Its alternating stitches follow the reeds.";
    case NeedFiber:return L"Bring one bundle of fiber to Wen at the open loom table.";
    case Invitation:return L"The Dipper's tables are out. Ro is serving the Reedwake meal and I trade fiber for a mantle.";
    default:return L"Wen hangs the green and amber cloth on Reedwake Day, once each autumn.";
    }
}
} }
