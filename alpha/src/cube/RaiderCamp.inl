#include "cube/CombatBehavior.h"
#include "cube/RoadAmbush.h"
#include "cube/RaidPost.h"
#include <map>
#include <set>
// The raiders' camp outside a threatened town (2.2.5). Included at the end of
// WollayEcology.cpp so it shares the threat record.
//
// While a town is threatened (settlementThreat), the fen raiders who beat its
// border ranger make camp on its fields: three of them by a smoking fire a
// little outside the houses, on a bearing seeded by the town. The smoke can be
// seen from the gate. Killing all three lifts the threat at once and is
// recorded as relief, exactly like killing the border raider. The camp holds
// no saved spawn; its raiders are runtime actors that leave when it lifts.
namespace cube { namespace ecology {
namespace {
constexpr int CampTag=0x52430000;
long long campId(int townX,int townY,int i) {
    return 0x5243000000000000ll|(static_cast<long long>(unsigned(townX/8)&0xfffffu)<<28)|
           (static_cast<long long>(unsigned(townY/8)&0xfffffu)<<8)|(i&255);
}
bool campFloor(World &w,int x,int y,int &top) {
    if(x<0 || y<0)return false;
    auto *z=w.zone(x/256,y/256);if(!z)return false;
    const auto &f=z->m_fields[(y%256)*256+x%256];
    for(int i=f.m_size-1;i>=0;--i) {
        const auto &block=f.m_blocks[i];const auto type=block.blockType();
        if(type==BlockAir)continue;
        if(type!=BlockGrass && type!=BlockGround && type!=BlockSand && type!=BlockSnow)return false;
        top=f.m_baseZ+i;return top>0 && block.isAboveWater() && !block.isInterior();
    }
    return false;
}
bool campGround(World &w,int townX,int townY,float radius,Pos &out) {
    const unsigned h=wollay::landHash(unsigned(w.m_generationSeed)^0x63616d70u,townX/64,townY/64);
    for(int attempt=0;attempt<6;++attempt) {
        const float turn=float((h>>4)%360+attempt*41)*.0174533f,reach=radius+64.f+float(attempt*9);
        const int x=townX+int(std::lround(std::cos(turn)*reach)),y=townY+int(std::lround(std::sin(turn)*reach));
        int top=0;if(!campFloor(w,x,y,top))continue;
        out={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(top+1)};return true;
    }
    return false;
}
bool memberGround(World &w,const raids::CampRoll &roll,int member,Pos &at) {
    const int dx=member==0?-3:member==1?3:0,dy=member==2?3:-1;
    const int ring[][2]={{0,0},{1,0},{-1,0},{0,1},{0,-1}};
    for(const auto &step:ring) {
        const int x=roll.x+dx+step[0],y=roll.y+dy+step[1];int top=0;
        if(campFloor(w,x,y,top) && std::abs(static_cast<long long>(top)+1-roll.z)<=3) {
            at={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(top+1)};return true;
        }
    }
    return false;
}
Creature *approach(const std::list<Creature *> &travelers,const Pos &fire) {
    Creature *nearest=nullptr;float best=120.f*120.f;
    for(auto *p:travelers) {
        if(!p || p->m_entityData.hostilityType!=HostilityPlayer || p->m_entityData.hp<=0)continue;
        const float d=plasma::Vector<3,float>(fire-p->m_entityData.position).squaredLength();
        if(d<best || (nearest && d==best && p->m_id<nearest->m_id)){nearest=p;best=d;}
    }
    return nearest;
}
std::string rollKey(int x,int y){return "nova/towns/v2/camp/"+std::to_string(x)+"/"+std::to_string(y);}
raids::CampRoll *campRoll(World &w,const std::string &key) {
    auto &cache=raids::records(w).camps;auto it=cache.find(key);if(it!=cache.end())return &it->second;
    bool found=false;BytesIO b;raids::CampRoll roll;
    if(!w.m_database.readOptional(key,b,found) || (found && (b.size()!=sizeof(roll) || !b.take(roll) || !roll.valid())))return nullptr;
    if(cache.size()>=64)cache.clear();
    return &cache.emplace(key,roll).first->second;
}
bool strikeCamp(World &w,const std::string &key,raids::CampRoll &old,const raids::CampRoll &next) {
    if(!next.valid() || !w.m_database.write(key,reinterpret_cast<const char*>(&next),sizeof(next)))return false;
    old=next;return true;
}
bool markFallen(World &w,int townX,int townY,int member,const Creature *owner,int serial) {
    if(member<0 || member>=3)return false;
    const auto key=rollKey(townX,townY);auto *old=campRoll(w,key);
    auto threat=readThreat(w,townX,townY);
    if(!old || !old->valid() || old->start!=threat.started || threat.until<w.m_day ||
       serial!=(threat.started%8191+1) || (old->fallen&(1<<member)))return false;
    auto next=*old;next.fallen|=1<<member;
    if(owner && owner->m_entityData.hostilityType==HostilityPet)owner=w.creatureByID(owner->m_entityData.ownerId);
    if(owner && owner->m_entityData.hostilityType==HostilityPlayer)next.helped=1;
    if(next.fallen!=7 || !next.helped)return strikeCamp(w,key,*old,next);
    threat.until=-1;threat.relieved=w.m_day;
    BytesIO roll,peace;roll.write(&next,sizeof(next));peace.write(&threat,sizeof(threat));
    const auto town=threatKey(townX,townY);
    if(!w.m_database.writePair(key,roll,town,peace))return false;
    *old=next;raids::records(w).threats[town]={w.m_day,threat};return true;
}
// What the raid left at the town's edge facing the camp: a burnt cart, a
// broken charred fence and scattered ash and timber. Every piece stands on
// open (never road) ground in what was air, so mending it means taking it
// away again. Pieces are mended one by one over the days after the raid,
// the last on the sixth day. The pieces are a pure function of the town and
// the raid's first day, re-laid as zones stream in, so nothing is saved.
// 2.2.39 (TownRaids.h): from: the day (after started) a piece goes up; mend: the day it is taken away
// (Forever: it stays, the rebuilt fence and the cairn, recorded as a lasting change).
constexpr int Forever=1<<20;
struct Wreck { int x,y,z,mend; Block block; int from=0,bay=-1; };
using Tone=plasma::Vector<3,unsigned char>;
// Every colour a raid lays, so a column's own ground is found under pieces already standing on it.
constexpr unsigned char raidTones[][3]={{58,44,36},{38,33,30},{104,99,94},{92,66,46},
    {171,129,84},{150,112,72},{184,148,101},{128,124,116},{104,103,98},{150,146,136},{96,72,50}};
inline bool raidTone(const Block &b) {
    if(b.blockType()!=BlockBuilding) return false;
    for(const auto &t:raidTones) if(b.color==Tone(t[0],t[1],t[2])) return true;
    return false;
}
std::vector<Wreck> wreckage(World &w,int townX,int townY,float radius,int started) {
    std::vector<Wreck> pieces;
    const unsigned h=wollay::landHash(unsigned(w.m_generationSeed)^0x63616d70u,townX/64,townY/64);
    const float turn=float((h>>4)%360)*.0174533f,ax=std::cos(turn),ay=std::sin(turn);
    const Block charred(Tone(58,44,36),BlockBuilding),charcoal(Tone(38,33,30),BlockBuilding),
        ash(Tone(104,99,94),BlockBuilding),timber(Tone(92,66,46),BlockBuilding);
    // 2.2.39: the repairs, and the cairn.
    const Block fresh(Tone(171,129,84),BlockBuilding),post(Tone(150,112,72),BlockBuilding),
        plank(Tone(184,148,101),BlockBuilding),cairn(Tone(128,124,116),BlockBuilding),
        weathered(Tone(104,103,98),BlockBuilding),cap(Tone(150,146,136),BlockBuilding),marker(Tone(96,72,50),BlockBuilding);
    auto lay=[&](float along,float side,int lift,const Block &b,int mend,int from=0,int bay=-1) {
        const int x=townX+int(std::lround(ax*along-ay*side)),y=townY+int(std::lround(ay*along+ax*side));
        auto *z=x>=0 && y>=0?w.zone(x/256,y/256):nullptr;
        if(!z)return;
        const auto &f=z->m_fields[(y%256)*256+(x%256)];
        for(int i=f.m_size-1;i>=0;--i) {
            const auto &block=f.m_blocks[i];
            if(block.blockType()==BlockAir)continue;
            const int top=f.m_baseZ+i,type=block.blockType();
            if(raidTone(block)) {
                const auto *prior=z->m_blockIndex.last(z->m_blockChanges,{x,y,top});
                if(prior && prior->block.type==block.type && prior->block.color==block.color)continue;
            }
            if(top>=1 && block.isAboveWater() && !block.isInterior() &&
               (type==BlockGrass || type==BlockGround || type==BlockSand || type==BlockSnow))
                pieces.push_back({x,y,top+lift,mend,b,from,bay});
            break;
        }
    };
    const float edge=radius-6.f;
    // The cart, tipped on its side by the road, wheels burnt black.
    for(int u=0;u<4;++u)for(int v=0;v<2;++v)lay(edge-2.f+u,9.f+v,1+(v==1),u%3?charred:timber,4);
    lay(edge-2.f,8.f,1,charcoal,4);lay(edge+1.f,8.f,1,charcoal,4);
    // The fence on that side: posts with every third one gone, the rest charred stumps.
    for(int i=-6;i<=6;++i) {
        if((i+int(h&3))%3==0)continue;
        lay(edge+5.f,float(i*2),1,charred,3+((i+6)%3));
        if(i%2)lay(edge+5.f,float(i*2),2,charcoal,3);
    }
    // Ash and fallen timber about the gardens.
    for(int i=0;i<12;++i) {
        const unsigned k=wollay::landHash(h,i,0x61736831);
        lay(edge-8.f+float(k%14),float(int((k>>5)%25)-12),1,(k>>11)&1?ash:timber,3+int((k>>13)%4));
    }
    // 2.2.39: the fence rebuilt in new timber, each post the day its charred stump comes out (after it
    // in this list, so the stump is cleared first), the rails along the top once the posts are in.
    for(int i=-6;i<=6;++i) {
        lay(edge+5.f,float(i*2),1,post,Forever,3+((i+6)%3),i+6);
        lay(edge+5.f,float(i*2),2,post,Forever,3+((i+6)%3),i+6);
        if(i<6) lay(edge+5.f,float(i*2+1),2,fresh,Forever,6);
    }
    // The mending yard while the work goes on: a stack of new planks and a sawhorse with a beam on it.
    for(int u=0;u<3;++u) for(int v=0;v<2;++v) lay(edge+1.f+u,-10.f-v,1,plank,6,1);
    lay(edge+1.f,-8.f,1,plank,6,1);
    lay(edge-2.f,-9.f,1,post,6,1);lay(edge-2.f,-11.f,1,post,6,1);
    for(int v=-12;v<=-8;++v) lay(edge-2.f,float(v),2,fresh,6,1);
    // The ranger's cairn on the field edge past the fence's end, raised on the third day; a town keeps
    // up to five, one for each of the last raids.
    {
        const int slot=int(unsigned(started/7+int(h%5u))%5u);
        const float along=edge+2.f+float(slot%2)*4.f,side=16.f+float(slot)*4.f;
        const float s=(h&16u)?1.f:-1.f;   // the side of the fence the cairns stand on
        for(int du=-1;du<=1;++du) for(int dv=-1;dv<=1;++dv)
            lay(along+du,s*(side+dv),1,(du && dv)?weathered:cairn,Forever,3);
        lay(along,s*side,2,cairn,Forever,3);lay(along+1.f,s*side,2,weathered,Forever,3);lay(along,s*(side+1.f),2,cairn,Forever,3);
        lay(along,s*side,3,cap,Forever,3);
        // A timber marker behind it, a crossbar at its head.
        for(int z=1;z<=3;++z) lay(along-2.f,s*side,z,marker,Forever,3);
        lay(along-2.f,s*(side-1.f),3,marker,Forever,3);lay(along-2.f,s*(side+1.f),3,marker,Forever,3);
    }
    return pieces;
}
// One stage per loaded zone. The zone journal already travels to each arriving co-op guest.
void raidDamage(World &w,int townX,int townY,float radius,int started,ServerUpdates &out) {
    if(started<0 || w.m_day<started)return;
    const int stage=int((std::min)(6LL,static_cast<long long>(w.m_day)-started));
    const auto *workBook=raids::fence(w,townX,townY);
    const unsigned helped=workBook && workBook->start==started?workBook->posts:0u;
    const unsigned h=wollay::landHash(unsigned(w.m_generationSeed)^0x63616d70u,townX/64,townY/64);
    const float turn=float((h>>4)%360)*.0174533f;
    const int cx=townX+int(std::lround(std::cos(turn)*(radius-6.f)));
    const int cy=townY+int(std::lround(std::sin(turn)*(radius-6.f)));
    std::set<Zone*> work;
    for(int x=(std::max)(0,cx-48)/256;x<=(cx+48)/256;++x)
        for(int y=(std::max)(0,cy-48)/256;y<=(cy+48)/256;++y) {
            auto *zone=w.zone(x,y);if(!zone)continue;
            auto &yards=zone->m_raidYards;
            auto mark=std::find_if(yards.begin(),yards.end(),[&](const auto &v){return v[0]==townX && v[1]==townY;});
            const std::array<int,4> current={townX,townY,started,stage|int(helped<<3)};
            if(mark!=yards.end() && *mark==current)continue;
            if(mark!=yards.end())*mark=current;else yards.push_back(current);
            work.insert(zone);
        }
    if(work.empty())return;
    const auto pieces=wreckage(w,townX,townY,radius,started);
    std::map<std::array<int,3>,std::vector<const Wreck *>> cells;
    for(const auto &part:pieces)if(work.count(w.zone(part.x/256,part.y/256)))cells[{part.x,part.y,part.z}].push_back(&part);
    for(const auto &cell:cells) {
        const auto &at=cell.first;auto *zone=w.zone(at[0]/256,at[1]/256);
        const auto now=w.getBlock(at[0],at[1],at[2],zone);
        const auto *prior=zone->m_blockIndex.last(zone->m_blockChanges,at);
        const Wreck *want=nullptr;bool known=false;
        for(const auto *part:cell.second) {
            if(part->block.type==now.type && part->block.color==now.color)known=true;
            const bool braced=part->bay>=0 && (helped&(1u<<part->bay));
            if((part->from<=stage || braced) && stage<part->mend && (!want || want->from<=part->from))want=part;
        }
        if(prior && prior->day<0 && prior->block.blockType()==BlockAir)continue;
        const bool own=known && prior && prior->block.type==now.type && prior->block.color==now.color;
        if(now.blockType()!=BlockAir && !own)continue;
        if(!want && (!own || prior->day<0))continue;
        const Block next=want?want->block:Block();
        const int day=want && want->mend==Forever?-1:w.m_day;
        const bool already=now.type==next.type && now.color==next.color;
        if(already && prior && (day>=0 || prior->day<0))continue;
        if(!already)w.setBlock(at[0],at[1],at[2],next,zone);
        Zone::CubeChange change;change.position={at[0],at[1],at[2]};change.block=next;change.day=day;
        out.blocks.push_back(change);
    }
}
// 2.2.39: two of the town's watch on the field edge toward the raiders' camp while it is threatened.
long long watchId(int townX,int townY,int i) { return campId(townX,townY,8+i)^0x0057000000000000ll; }
void raiseWatch(World &w,const std::list<Creature *> &players,int townX,int townY,float radius,int level) {
    const unsigned h=wollay::landHash(unsigned(w.m_generationSeed)^0x63616d70u,townX/64,townY/64);
    const float turn=float((h>>4)%360)*.0174533f,ax=std::cos(turn),ay=std::sin(turn);
    for(int i=0;i<2;++i) {
        const long long id=watchId(townX,townY,i);
        if(w.creatureByID(id))continue;
        const float along=radius-12.f,side=i?6.f:-6.f;
        const int x=townX+int(std::lround(ax*along-ay*side)),y=townY+int(std::lround(ay*along+ax*side));
        // Only within sight of a traveler: the sweep takes a watchman 170 blocks from everyone
        // (m_despawnDistance 150), so raising him from further out re-made him every tick.
        bool seen=false;
        for(auto *p:players) {
            const float dx=float(int(p->m_entityData.position[0])-x),dy=float(int(p->m_entityData.position[1])-y);
            if(dx*dx+dy*dy<140.f*140.f){seen=true;break;}
        }
        if(!seen)continue;
        auto *z=x>=0 && y>=0?w.zone(x/256,y/256):nullptr;
        if(!z)continue;
        const auto &f=z->m_fields[(y%256)*256+(x%256)];
        int top=-3000;
        for(int k=f.m_size-1;k>=0;--k)if(f.m_blocks[k].isSolid()){top=f.m_baseZ+k;break;}
        if(top<1 || w.getBlock(x,y,top+1,z).isSolid() || w.getBlock(x,y,top+2,z).isSolid())continue;
        Spawn s;s.race=i?RaceElfFemale:RaceHumanMale;s.level=(std::max)(1,level);s.classType=i?ClassRanger:ClassWarrior;
        fillAppearance(s.race,s.appearance,nullptr);w.equip(&s,false);
        auto *c=new Creature(id);c->reset();
        auto &d=c->m_entityData;
        d.race=s.race;d.classType=s.classType;d.appearance=s.appearance;d.equipment=s.equipment;d.multipliers=s.multipliers;
        d.level=s.level;d.hostilityType=HostilityFriendlyNpc;
        const Pos at(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(top+1));
        d.questZone={townX,townY,raids::WatchTag|i};
        d.position=at;d.position[2]+=Fixed(d.appearance.size[2]*.5f);d.origin=d.position;
        d.spawnSlot={x/256,y/256,-2-static_cast<int>((id^(id>>30))&0x3fffffff)};
        d.rotation[2]=std::atan2(-ax,ay)*57.29578f;   // out over the fields, toward the camp
        strncpy_s(d.name,"Town Watch",_TRUNCATE);
        d.hp=c->maxHP();c->m_despawnDistance=150.f;
        auto *stand=new WalkPathBehavior(1.f);stand->m_timer=0;stand->m_path.push_back(d.position);
        c->m_behavior=stand;
        w.m_creatures[id]=c;
    }
}
raids::Visit visitOf(World &w,const Region::Record &r,const ThreatRecord &t) {
    const int x=int(r.center[0]),y=int(r.center[1]);
    const unsigned h=wollay::landHash(unsigned(w.m_generationSeed)^0x63616d70u,x/64,y/64);
    const float turn=float((h>>4)%360u)*.0174533f,reach=r.radius-1.f;
    return {x,y,int(r.seed),t.started,x+int(std::lround(std::cos(turn)*reach)),
            y+int(std::lround(std::sin(turn)*reach)),t.relieved,0};
}
}
void raiderCamps(World &w,const std::list<Creature *> &players,ServerUpdates &out) {
    if(w.m_client || !w.m_livingGeography || !w.m_database.isOpen())return;
    if(w.m_marketTerritories>=7 && (w.m_clock/500)%20==7)
        for(auto *p:players)if(p)raids::deliver(w,*p,out,[&](int x,int y){return readThreat(w,x,y);});
    std::set<long long> seen;
    for(auto *p:players) {
        const auto &q=p->m_entityData.position;
        const auto *r=w.getRecord(int(q[0])/BlocksPerSceneryRecord,int(q[1])/BlocksPerSceneryRecord);
        if(!r || r->kind!=Region::Record::SceneryCity)continue;
        const int townX=int(r->center[0]),townY=int(r->center[1]);
        const long long town=campId(townX,townY,0);
        const float dx=float(int(q[0])-townX),dy=float(int(q[1])-townY);
        if(dx*dx+dy*dy>(r->radius+420.f)*(r->radius+420.f))continue;
        auto t=readThreat(w,townX,townY);
        const bool threatened=t.until>=w.m_day;
        if(w.m_marketTerritories>=7 && t.started>=0)raids::witness(w,*p,visitOf(w,*r,t),r->radius);
        if(!seen.insert(town).second)continue;
        // 2.2.39 (TownRaids.h): the watch on the field edge while threatened, and the raid noted for
        // the town's word once it is mended.
        if(w.m_marketTerritories>=7) {
            if(threatened)raiseWatch(w,players,townX,townY,r->radius,int(r->level));
            else for(int i=0;i<2;++i)
                if(auto *guard=w.creatureByID(watchId(townX,townY,i)))guard->m_despawnDistance=1.f;
        }
        if(!threatened)for(int i=0;i<3;++i) {
            auto *c=w.creatureByID(campId(townX,townY,1+i));
            if(c && c->m_entityData.hp>0)c->m_despawnDistance=1.f;
        }
        // The raid's damage at the town's edge, mended day by day (re-sent every 20 s for late arrivals).
        if((w.m_clock/2500)%2==0 && (w.m_clock/500)%5==0)
            raidDamage(w,townX,townY,r->radius,t.started,out);
        if(!threatened || t.started<0)continue;
        const auto key=rollKey(townX,townY);auto *roll=campRoll(w,key);
        if(!roll || roll->start>t.started)continue;
        Pos fire;
        if(roll->start==t.started) {
            int top=0;if(!campFloor(w,roll->x,roll->y,top) || top+1!=roll->z)continue;
            fire={Fixed(roll->x)+.5f,Fixed(roll->y)+.5f,Fixed(roll->z)};
        } else if(!campGround(w,townX,townY,r->radius,fire))continue;
        // Smoke over the fields: a thin grey column and an ember glow at its foot.
        if((w.m_clock/500)%2==0) {
            ServerUpdates::ParticlePacket smoke;smoke.type=ParticleGlow;smoke.count=2;smoke.size=.55f;smoke.spread=.8f;
            smoke.position=fire+Pos(0,0,Fixed(2+int((w.m_clock/1000)%6)));
            smoke.color={.36f,.34f,.33f,.55f};smoke.acceleration={.2f,.1f,1.6f};out.particles.push_back(smoke);
            ServerUpdates::ParticlePacket ember;ember.type=ParticleFire;ember.count=3;ember.size=.22f;ember.spread=.35f;
            ember.position=fire+Pos(0,0,Fixed(.3f));ember.acceleration={0,0,.9f};ember.color={1.f,.5f,.2f,.9f};
            out.particles.push_back(ember);
        }
        auto *witness=approach(players,fire);if(!witness)continue;
        if(roll->start!=t.started) {
            raids::CampRoll fresh{t.started,int(fire[0]),int(fire[1]),int(fire[2]),
                (std::clamp)(int(witness->m_entityData.level),1,32765),0,0};
            if(!strikeCamp(w,key,*roll,fresh))continue;
        }
        for(int i=0;i<3;++i) {
            const long long id=campId(townX,townY,1+i);
            if((roll->fallen&(1<<i)) || w.creatureByID(id))continue;
            Pos at;if(!memberGround(w,*roll,i,at))continue;
            Spawn s;s.race=i==2?RaceTroll:RaceGnoll;s.level=roll->level+(i==2?2:0);
            s.classType=i==1?ClassRanger:ClassWarrior;
            fillAppearance(s.race,s.appearance,nullptr);w.equip(&s,false);
            auto *c=new Creature(id);c->reset();
            auto &d=c->m_entityData;
            d.race=s.race;d.classType=s.classType;d.appearance=s.appearance;d.equipment=s.equipment;d.multipliers=s.multipliers;
            d.level=s.level;d.hostilityType=HostilityEnemy;
            d.questZone={townX,townY,CampTag|((t.started%8191+1)<<2)|i};
            d.position=at;d.position[2]+=Fixed(d.appearance.size[2]*.5f);d.origin=d.position;
            d.spawnSlot={int(at[0])/256,int(at[1])/256,-2-static_cast<int>((id^(id>>30))&0x3fffffff)};
            strncpy_s(d.name,i==2?"Raider Chief":"Fen Raider",_TRUNCATE);
            if(i==2)d.multipliers.hp*=2.f;
            d.hp=c->maxHP();c->m_despawnDistance=150.f;
            c->m_behavior=new CombatBehavior(18.f);
            w.m_creatures[id]=c;
        }
    }
}
bool campFallen(World &w,Creature &c,Creature *owner) {
    ambush::fallen(w,c); // a roadside bandit camp counts its dead (RoadAmbush.inl)
    roadstory::fallen(w,c,owner); // 2.2.39: road kills, carcasses, hollows, story camps (RoadStories.inl)
    const int tag=c.m_entityData.questZone[2];
    if(w.m_client || (tag&0xffff0000)!=CampTag || !w.m_database.isOpen())return false;
    const int townX=c.m_entityData.questZone[0],townY=c.m_entityData.questZone[1];
    const int member=tag&3,serial=(tag&0xffff)>>2;
    if(member<3 && c.m_id==campId(townX,townY,1+member))
        markFallen(w,townX,townY,member,owner,serial);
    return true;
}
} }
