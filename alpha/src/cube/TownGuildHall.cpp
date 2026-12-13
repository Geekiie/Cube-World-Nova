#include "cube/GuildContracts.h"
#include "cube/GuildHearth.h"
#include "cube/TownGuildGoods.h"
#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include "cube/WollayLands.h"
#include "cube/WollayLandGeneration.h"
#include "cube/Spawn.h"
#include "cube/RaceIds.h"
#include "cube/CreatureIds.h"
#include "cube/WalkPathBehavior.h"
#include "cube/CombatBehavior.h"
#include "cube/SequentialBehavior.h"
#include "cube/LookAtPlayerBehavior.h"
#include "cube/ItemIds.h"
#include "cube/SoundIds.h"
#include <cstdio>
#include <algorithm>
#include <cstdlib>
#include <map>
#include "cube/WollayWard.h"
#include "cube/BytesIO.h"
#include "cube/Interaction.h"
#include "cube/RoadSignPost.h"
#include "cube/CustomizationBench.h"
#include "cube/SettlementTier.h"
#include <cmath>

namespace cube { namespace guild {
bool withinReach(const Point &a,const Point &b,float r) {
    return plasma::Vector<3,float>(a-b).squaredLength()<=r*r;
}
long long residentId(int x,int y,int role) {
    return 0x4b00000000000000ll|(static_cast<long long>(unsigned(x)&0xffffff)<<28)|
           (static_cast<long long>(unsigned(y)&0xffffff)<<4)|role;
}
namespace {
const char *const names[]={"","Nell Pike","Hadrin Ash","Vera Tansy","Oren Slate","Dag Flint","Linn Grey","Esme Reed"};
const int races[]={0,RaceHumanFemale,RaceDwarfMale,RaceElfFemale,RaceHumanMale,RaceDwarfMale,RaceElfFemale,RaceHumanFemale};
#include "GuildHomes.inl"
// A stable member of the messenger's household. Creation takes place only on the
// authority, outside the generated spawn table so older saved slot numbers remain valid.
void tendFamily(World &w,const Creature &herbalist,const Point &desk,bool turned,int state,ServerUpdates &out,int west=0) {
    if(state<1)return;
    const auto &q=herbalist.m_entityData.questZone;
    const auto identity=residentId(q[0],q[1],FamilyPatient);
    Point cot=desk;
    // 2.2.9 (revision-7 halls, west wall at i west): the herbalist keeps the desk at (3,-10) and
    // the cot stands under the loft in the south-west corner, at (west+3.0,-10.9) in the hall's frame.
    const bool nova=west!=0;
    if(nova){cot[turned?1:0]+=Fixed(float(west)-.5f);cot[turned?0:1]-=Fixed(1.4f);}
    else {cot[turned?1:0]-=Fixed(5);cot[turned?0:1]-=Fixed(9);}
    // In a ward town she lies in the cottage by the square (GuildHomes.inl).
    Point homeSeat;
    const bool atHome=cottageBeds(w,q[0],q[1],cot,homeSeat);
    if(nova && !atHome)return; // The patient is at home. The hall no longer has a sickbed.
    auto *patient=w.creatureByID(identity);
    if(!patient) {
        Spawn outfit;
        localName(outfit,q[0],q[1],Messenger,w.m_generationSeed);
        const unsigned seed=wollay::landHash(w.m_generationSeed,q[0],q[1]);
        const char *given[]={"Maren","Alma","Elsa","Una","Mara","Kira","Nessa","Sanna"};
        const std::string messenger=outfit.name;
        const auto surname=messenger.find(' ');
        const std::string name=std::string(given[(seed>>11)&7])+(surname==std::string::npos?"":messenger.substr(surname));
        outfit.race=RaceHumanFemale;outfit.classType=ClassMage;outfit.level=1;
        fillAppearance(outfit.race,outfit.appearance,nullptr);
        patient=new Creature(identity);patient->reset();
        auto &body=patient->m_entityData;
        body.race=outfit.race;body.appearance=outfit.appearance;body.classType=outfit.classType;
        body.level=1;body.hostilityType=HostilityFriendlyNpc;body.questZone={q[0],q[1],Actor|FamilyPatient};
        body.origin=cot;body.position=cot;body.position[2]+=Fixed(body.appearance.size[2]*.5f);
        body.spawnSlot={int(cot[0])/256,int(cot[1])/256,-2-static_cast<int>((identity^(identity>>30))&0x3fffffff)};
        strncpy_s(body.name,name.c_str(),_TRUNCATE);body.hp=patient->maxHP();
        patient->m_despawnDistance=75;patient->m_guildActive=0;w.m_creatures[identity]=patient;
    }
    auto &d=patient->m_entityData;
    if(state==1) {
        d.currentAbility=AbilitySleep;d.timeSinceAbility=1500;d.acceleration={0,0,0};d.hp=patient->maxHP()*.46f;
    } else {
        if(patient->m_guildActive==1) {
            ServerUpdates::SoundPacket sound;sound.position=plasma::Vector<3,float>(d.position);sound.sound=SoundDrink2;sound.pitch=.86f;sound.volume=.40f;out.sounds.push_back(sound);
            d.currentAbility=AbilityDrink;d.timeSinceAbility=0;
        } else if(d.currentAbility==AbilitySleep) {d.currentAbility=AbilitySit;d.timeSinceAbility=900;}
        d.hp=patient->maxHP();
        const auto stepTo=[&](const Point &where) {
            WalkPathBehavior walk(1.25f);
            walk.m_timer=0;walk.m_path.push_back(where);walk.Update(patient,&w,360,&out);
        };
        const int stage=(w.m_time/1000/60+12)%1440;
        Point seat=cot;
        if(stage>=390 && stage<1190) {
            if(atHome)seat=homeSeat;
            else if(nova){seat[turned?1:0]-=Fixed(.6f);seat[turned?0:1]+=Fixed(7.7f);} // by the hearth
            else {seat[turned?1:0]+=Fixed(1);seat[turned?0:1]+=Fixed(4);}
            if(!withinReach(d.position,seat,2.f))stepTo(seat);
            else if(d.currentAbility==AbilityNone) {d.currentAbility=AbilitySit;d.timeSinceAbility=1100;}
        } else if(!withinReach(d.position,cot,2.f))stepTo(cot);
        else {d.currentAbility=AbilitySleep;d.timeSinceAbility=1400;}
    }
    patient->m_guildActive=state;
}
#include "GuildRavenFlight.inl"
// 2.2.8: the front-desk clerk's rounds, once a second. A traveler near the notice board (or the
// desk) is sent this hall's board on their first visit of the day, again every half minute while
// they stay, and after anything they take or hand in (TownGuild.cpp). A traveler stepping up to
// the desk is greeted once a day. Bounded: one pass over the creatures per hall per second.
std::map<long long,std::pair<int,long long>> boardSent;
std::map<long long,int> greeted;
void clerkRounds(World &w,Creature &clerk,const Point &home,bool throughY,int west,int step,int &timer,ServerUpdates &out) {
    timer-=step;if(timer>0)return;
    timer=1000;
    const auto &q=clerk.m_entityData.questZone;
    // 2.2.9: the board hangs inside on the north wall (build), eleven blocks west of the front desk.
    Point board=home;board[throughY?1:0]+=Fixed(-11.f);board[throughY?0:1]+=Fixed(2.4f);
    if(boardSent.size()>4096)boardSent.clear();
    if(greeted.size()>4096)greeted.clear();
    const long long now=w.m_clock;
    bool watched=false;
    for(auto &entry:w.m_creatures) {
        Creature *p=entry.second;
        if(!p || p->m_entityData.hostilityType!=HostilityPlayer || p->m_entityData.hp<=0)continue;
        watched=watched || withinReach(p->m_entityData.position,home,72.f);
        const bool atBoard=withinReach(p->m_entityData.position,board,18.f),atDesk=withinReach(p->m_entityData.position,home,7.f);
        if(!atBoard && !atDesk)continue;
        const long long key=p->m_id*1000003ll^clerk.m_id;
        auto &sent=boardSent[key];
        if(sent.first!=w.m_day || now<sent.second || now-sent.second>30000) {
            postBoard(w,*p,q[0],q[1],out);
            sent={w.m_day,now};
        }
        if(atDesk && withinReach(p->m_entityData.position,home,4.5f)) {
            int &day=greeted[key];
            if(day!=w.m_day+1) {
                day=w.m_day+1;
                greet(w,*p,clerk.m_id,q[0],q[1],out); // 2.2.11: knows whether you've been here before
            }
        }
    }
    // 2.2.9: the hall's hearth (west wall, build) burns while anyone is about: embers lift from the
    // fire and the chimney smokes. One packet a second at most, only with a traveler in sight.
    if(!watched)return;
    Point fire=home;fire[throughY?1:0]+=Fixed(float(west)-5.5f);fire[throughY?0:1]+=Fixed(-5.5f);
    ServerUpdates::ParticlePacket ember;ember.position=fire;ember.position[2]+=Fixed(.6f);
    ember.type=ParticleFire;ember.acceleration={0,0,1.2f};ember.spread=.32f;ember.count=5;ember.size=.11f;
    ember.color=plasma::Vector<4,float>(1.f,.58f,.20f,1.f);
    out.particles.push_back(ember);
    if((now/1000)%4==0) {
        ServerUpdates::ParticlePacket smoke;smoke.position=fire;smoke.position[throughY?1:0]+=Fixed(-1.5f);smoke.position[2]+=Fixed(24.1f);
        smoke.type=ParticleLeaf;smoke.acceleration={.15f,0,2.1f};smoke.spread=.25f;smoke.count=2;smoke.size=.14f;
        smoke.color=plasma::Vector<4,float>(.58f,.57f,.55f,.6f);
        out.particles.push_back(smoke);
    }
}
class HallRoutine final : public Behavior {
public:
    HallRoutine(int r,Point p,bool turned,int westWall=0):role(r),home(p),throughY(turned),nova(westWall!=0),west(westWall){}
    Behavior *clone() override {return new HallRoutine(role,home,throughY,west);}
    bool Update(Creature *c,World *w,int elapsed,ServerUpdates *out) override {
        timer+=elapsed;if(timer<360)return true;
        int step=timer;timer=0;Point target=home;
        auto &citizen=c->m_entityData;
        auto &q=citizen.questZone;
        if(w->m_livingGeography && !w->m_client && !readCommon) {
            int view=civicView(*w,q[0],q[1]);
            if(view>=0) {
                readCommon=true; q[2]=Actor|(view<<8)|role;
                if(view && role==Warden) dressHall(*w,q[0],q[1],view,*out);
            }
        }
        if(role==Clerk && w->m_livingGeography && !w->m_client && out)
            clerkRounds(*w,*c,home,throughY,west,step,boardTimer,*out);
        if(role==Messenger && w->m_livingGeography && !w->m_client)
            tendDispatch(*w,*c,home,throughY,step,dispatchTimer,letter);
        if(role==Herbalist && w->m_livingGeography && !w->m_client && out) {
            familyTimer-=step;
            if(familyTimer<=0) {
                familyTimer=1800;
                Point cot=home,stool;
                const bool cottage=cottageBeds(*w,q[0],q[1],cot,stool);
                const bool visiting=std::any_of(w->m_creatures.begin(),w->m_creatures.end(),[&](const auto &entry) {
                    return entry.second && entry.second->m_entityData.hostilityType==HostilityPlayer &&
                           (withinReach(entry.second->m_entityData.position,home,32.f) ||
                            (cottage && withinReach(entry.second->m_entityData.position,cot,32.f)));
                });
                if(visiting)tendFamily(*w,*c,home,throughY,familyHealth(*w,q[0],q[1]),*out,west);
                // Rescued scouts at the inn in the evenings after they came home (GuildHomes.inl).
                const bool inTown=std::any_of(w->m_creatures.begin(),w->m_creatures.end(),[&](const auto &entry) {
                    return entry.second && entry.second->m_entityData.hostilityType==HostilityPlayer &&
                           withinReach(entry.second->m_entityData.position,home,110.f);
                });
                if(inTown)crewEvening(*w,q[0],q[1]);
            }
        }
        int view=(q[2]>>8)&63;
        if(w->m_livingGeography && !w->m_client && (role==Guard || role==Scout)) {
            auto *intruder=w->creatureByID(c->maxAggroTarget());
            if(intruder && (!withinReach(home,intruder->m_entityData.position,23.f) || intruder->m_entityData.hp<=0))
                c->m_aggro.erase(intruder->m_id);
            if(withinReach(home,citizen.position,25.f) && defense.Update(c,w,step,out))return true;
        }
        if(role==Guard && (view&Watch)) {
            auto *r=w->getRecord(q[0]/2048,q[1]/2048);
            if (r) {
                auto t=wollay::townPlan(r->seed,q[0],q[1],r->radius);
                // Walk through the east-facing opening before turning along
                // the road. This patrol belongs to the local hall.
                int u=wollay::townGuildU+12,v=wollay::townGuildV;
                if((w->m_time/900000)&1) v+=8;
                target={Fixed(q[0]+(t.turn?v:u))+.5f,Fixed(q[1]+(t.turn?u:v))+.5f,home[2]};
            }
        }else if(role==Herbalist && (view&Aid)) {
            if (w->m_clock/4200!=(w->m_clock-step)/4200) for(auto &entry:w->m_creatures) {
                auto *guest=entry.second;
                if(!guest || guest->m_entityData.hostilityType!=HostilityPlayer || guest->m_entityData.hp<=0 ||
                   guest->m_entityData.hp>=guest->maxHP() || !guest->m_aggro.empty() ||
                   !w->inRange(citizen.position,guest->m_entityData.position,false,3.2f)) continue;
                HitPacket heal; heal.attackerId=c->m_id; heal.targetId=guest->m_id;
                heal.position=guest->m_entityData.position; heal.damage=-guest->maxHP()*.08f;
                std::set<Zone*> changes; w->applyHit(heal,out,&changes);
                citizen.currentAbility=AbilityDrink;citizen.timeSinceAbility=0;
                ServerUpdates::ParticlePacket leaf;leaf.position=guest->m_entityData.position;leaf.type=ParticleLeaf;
                leaf.acceleration={0,0,.48f};leaf.spread=.38f;leaf.count=4;leaf.size=.12f;leaf.color={.61f,.79f,.43f,1};
                out->particles.push_back(leaf);
            }
        }else if(role==Messenger){
            float shortest=24*24.f;
            for(auto &entry:w->m_creatures){
                Creature *p=entry.second;if(!p||p->m_entityData.hostilityType!=HostilityPlayer||p->m_entityData.hp<=0)continue;
                if(!withinReach(home,p->m_entityData.position,25))continue;
                if(w->m_livingGeography) {
                    if(p->m_guildInviteDay==w->m_day && p->m_guildVisitor==c->m_id)continue;
                    // Hail arrivals from the street. A runner stationed outside
                    // may not follow a buyer behind the four work counters.
                    const int along=throughY?1:0,across=1-along;
                    const auto delta=p->m_entityData.position-home;
                    if(float(delta[along]) < -1.5f || float(delta[along]) > 10.f ||
                       std::abs(float(delta[across])) > 9.f)continue;
                }
                float d=plasma::Vector<3,float>(c->m_entityData.position-p->m_entityData.position).squaredLength();
                if(d>=shortest)continue;
                shortest=d;target=p->m_entityData.position;
                if(w->m_livingGeography) {
                    const int along=throughY?1:0;
                    if(target[along]<home[along])target[along]=home[along];
                }
                if(d<16 && (p->m_guildInviteDay!=w->m_day || p->m_guildVisitor!=c->m_id)){
                    Job invite; const auto &q=c->m_entityData.questZone;
                    unsigned h=wollay::landHash(w->m_generationSeed+w->m_day,q[0],q[1]);
                    // In living worlds a runner has news worth pleading on one
                    // town-day in three, and a traveler hailed by one hall is
                    // left alone by every other hall for the next two days.
                    if(w->m_livingGeography?h%3!=0:h%4==0)continue;
                    if(w->m_livingGeography && p->m_guildInviteDay>=0 && p->m_guildVisitor!=c->m_id &&
                       w->m_day-p->m_guildInviteDay<2)continue;
                    // Plead only for the job the desk actually posts today. A
                    // messenger with no posting (rest day, a recovered family,
                    // or no floor reachable below the tower) would otherwise
                    // beg for help and then answer "my party came back".
                    invite=posting(*w,*c,Messenger);
                    p->m_guildInviteDay=w->m_day;p->m_guildVisitor=c->m_id;
                    if(invite.kind!=Rescue && invite.kind!=Remedy)continue;
                    // 2.2.16: speaking to the messenger opens their own paper as a quest card
                    // (GuildMenuView.inl); a scenario on that paper would not be the help pleaded for.
                    if(w->m_livingGeography && scenarioPosted(*w,q[0],q[1],4))continue;
                    say(*w,*p,c->m_id,Distress,invite,*out);
                }
            }
        }else if(w->m_livingGeography && (role==Guard || role==Scout)) {
            const int side=role==Guard?1:-1, along=throughY?1:0, across=1-along;
            const unsigned shift=wollay::landHash(w->m_generationSeed,q[0],q[1])%19000u;
            const int watch=int((unsigned(w->m_clock)+shift+(role==Guard?11000u:0u))/19000u%3u);
            constexpr int stations[][2]={{0,0},{4,0},{1,2}};
            if(nova) {
                // 2.2.9: the guard keeps the east door (a step out onto the square, back by the
                // front desk), the scout the street door (out on the step, back by the tables).
                constexpr float doors[2][3][2]={{{0,0},{3,-1},{-1,1.5f}},{{0,0},{0,3.5f},{-1.5f,-.3f}}};
                const auto &s=doors[role==Guard?0:1][watch];
                target[along]+=Fixed(s[0]);target[across]+=Fixed(s[1]);
            } else {
                target[along]+=Fixed(stations[watch][0]);target[across]+=Fixed(side*stations[watch][1]);
            }
            for(const auto &entry:w->m_creatures) {
                const auto *visitor=entry.second;
                if(!visitor || visitor->m_entityData.hostilityType!=HostilityPlayer || visitor->m_entityData.hp<=0 ||
                    !w->inRange(citizen.position,visitor->m_entityData.position,false,3.8f))continue;
                const auto delta=visitor->m_entityData.position-citizen.position;
                citizen.rotation[2]=std::atan2(-float(delta[0]),float(delta[1]))*57.2957795f;
                target=citizen.position;
                break;
            }
        }else if(w->m_livingGeography && ((role>=Warden && role<=Cartographer) || (role>=Clerk && role<=LastIdler))) {
            // Keep the station staffed, with small changes in facing when
            // a visitor steps up to the work. Each clerk keeps their own space.
            bool attending=false;
            for(auto &entry:w->m_creatures) {
                Creature *visitor=entry.second;
                if(!visitor || visitor->m_entityData.hostilityType!=HostilityPlayer ||
                   visitor->m_entityData.hp<=0 || !withinReach(home,visitor->m_entityData.position,4.f))continue;
                const auto delta=visitor->m_entityData.position-citizen.position;
                if(std::abs(float(delta[0]))+std::abs(float(delta[1]))>.3f)
                    citizen.rotation[2]=std::atan2(-float(delta[0]),float(delta[1]))*57.2957795f;
                attending=true;
                break;
            }
            // 2.2.9 (the player: "NPCs stand around doing nothing"): with nobody at the counter, the desk
            // keepers and the clerk work it: they face their counter (desk keepers north into the
            // hall, the clerk south over the front desk) and write in the ledger for a few seconds
            // in every nine (the client draws the hand; HouseholdOrders.h talkPose).
            if(nova && !attending && !w->m_client && (role<=Cartographer || role==Clerk)) {
                const bool south=role==Clerk;
                citizen.rotation[2]=throughY?(south?90.f:-90.f):(south?180.f:0.f);
                // 2.2.21 (the player: every receptionist cleaned the desk at the same moment): each keeper
                // keeps their own rhythm: a hashed phase, a 7-13 s round of their own, and in each
                // round a 2.5-5 s spell of writing at a point of its own.
                const unsigned id=unsigned(c->m_id)^unsigned(c->m_id>>32);
                const unsigned own=wollay::landHash(id^0x6c656467u,role,0x5752);
                const unsigned period=7000u+own%6000u,local=unsigned(w->m_clock)+(own>>8);
                const unsigned spell=wollay::landHash(own,int(local/period),0x5753);
                const unsigned span=2500u+spell%2500u,start=(spell>>12)%(period-span),beat=local%period;
                // 2.2.20: only standing at the desk itself (never writing in the air on the way back).
                if(beat>=start && beat<start+span && withinReach(citizen.position,home,1.6f))pose=PoseWrite;
            }
        }else {
            int t=w->m_time/900000;
            target[0]+=Fixed(float((t+role)%3-1));target[1]+=Fixed(float((t/2+role)%3-1));
        }
        if(nova && readCommon && !w->m_client)q[2]=(q[2]&~(PoseTalk|PoseWrite))|pose;
        pose=0;
        if(!withinReach(c->m_entityData.position,target,role==Messenger?2.6f:1.4f)){
            WalkPathBehavior walk(1.25f);walk.m_timer=0;walk.m_path.push_back(target);walk.Update(c,w,step,out);
        }else{c->clearPath();c->m_entityData.acceleration={0,0,0};}
        return true;
    }
private:CombatBehavior defense{13.f};int role,timer=0,familyTimer=0,dispatchTimer=0,boardTimer=0,pose=0,west=0;Dispatch letter;Point home;bool throughY,nova=false,readCommon=false;
};
// 2.2.9 (the player: "NPCs stand around doing nothing ... doesn't feel active"): the adventurers who
// use a revision-7 hall (the three once loitering on the street front, roles FirstIdler..
// LastIdler, and in towns of trading-village size and up three more appended after them) spend
// their day inside it, in beats of 42-77 s: sitting at the tables or the reading table (Alpha's
// own seats: they use the bench objects, so they sit as a traveler does), drinking by the tables
// or at the front desk, reading the notice board, warming at the hearth, stepping out of the
// street door to look up the street, and two pairs meeting to talk face to face (the speaker
// gestures; HouseholdOrders.h talkPose). Nights they doze on the benches or by the fire. Walks
// follow a small fixed net of aisle points between the tables, so nobody walks through
// furniture. Host only; one short step every 0.4 s, no scans but one seat lookup a beat.
class PatronRoutine final : public Behavior {
public:
    PatronRoutine(int r,int n,int x,int y,bool t,int b,int wall,unsigned s):role(r),k(n),cx(x),cy(y),base(b),west(wall),turn(t),seed(s){}
    Behavior *clone() override {return new PatronRoutine(role,k,cx,cy,turn,base,west,seed);}
    bool Update(Creature *c,World *w,int elapsed,ServerUpdates *out) override;
private:
    enum Act { Sit, Drink, Board, Hearth, Out, Chat };
    struct Place { float i,j,fi,fj; int node; };
    int role,k,cx,cy,base,west; bool turn; unsigned seed;
    int timer=0,act=-1,which=-1,next=0,length=0,path[13]={},seatZoneX=0,seatZoneY=0,seatIndex=-1,view=0;
    long long drinkAt=0; bool readCommon=false; Place goal{};
    unsigned seatTry=0; // 2.2.20: when a free bench was last looked for (a taken seat is looked again for)
    // 2.2.20: the patron who meets this one for a chat (pairs 0-1 and 3-4; FirstIdler+k%3, bit 53 from k 3).
    long long partnerId(int q0,int q1) const {
        const int other=k==0?1:k==1?0:k==3?4:k==4?3:-1;
        if(other<0)return 0;
        return residentId(q0,q1,FirstIdler+other%3)|(other>=3?(1ll<<53):0ll);
    }
    // 2.2.20 (the player: "the npc's thatre supposed to sit at the tables in the guild keep walking around
    // outside of where they're supposed to stay"): the bench of the seat chosen, or, when someone else
    // sits there (a traveler, another patron: the seat choices overlap) or the hall's benches stand
    // elsewhere (a hall furnished before 2.2.16 still has the old east table by the street door), the
    // nearest free bench in the hall. True with the bench's zone, index and place.
    bool findSeat(World *w,const Point &want,long long self,int &zx,int &zy,int &index,Point &at) const {
        const Point hub=world(0.f,0.f);
        float best=1e9f;bool found=false;
        int seen[4][2];int zones=0;
        for(int dx=-1;dx<=1;dx+=2)for(int dy=-1;dy<=1;dy+=2) {
            const int gx=(int(want[0])+dx*24)/256,gy=(int(want[1])+dy*24)/256;
            bool dup=false;for(int n=0;n<zones;++n)dup=dup||(seen[n][0]==gx && seen[n][1]==gy);
            if(dup)continue;
            seen[zones][0]=gx;seen[zones][1]=gy;++zones;
            Zone *z=w->zone(gx,gy);if(!z)continue;
            for(size_t n=0;n<z->m_objects.size();++n) {
                const auto &o=z->m_objects[n];
                if(o.type!=StaticObjectBench || o.unused38!=0)continue;
                if(o.occupantId!=0 && o.occupantId!=self)continue;
                const float ox=float(o.position[0]-want[0]),oy=float(o.position[1]-want[1]);
                const float d=ox*ox+oy*oy;
                // The bench of the seat itself, else a free one within 9 blocks of it, inside the hall.
                if(d>1.3f*1.3f && (d>9.f*9.f || !flatNear(o.position,hub,22.f)))continue;
                const float score=d>1.3f*1.3f?d+100.f:d;
                if(score<best){best=score;found=true;zx=gx;zy=gy;index=int(n);at=o.position;}
            }
        }
        return found;
    }
    int nearestNode(const Point &p) const {
        float i,j;hall(p,i,j);
        int start=0;float best=1e9f;
        for(int n=0;n<13;++n) {
            if(n>=9 && n<=11 && !wing())continue;
            const float di=node(n)[0]-i,dj=node(n)[1]-j,d=di*di+dj*dj;
            if(d<best){best=d;start=n;}
        }
        return start;
    }
    bool wing() const { return west<=-18; } // the west wing with its two more tables
    static const float *node(int n) {
        // hub, table gap, west aisle, board front, street door in, north gap, street door out, east
        // aisle, south aisle, west wing, west tables north, west tables south; 2.2.16: the queue lane
        // south of the east table (its south bench is reached from there).
        static const float nodes[13][2]={{1.5f,.6f},{1.5f,3.6f},{-3.6f,.5f},{-3.6f,4.6f},{3.5f,6.6f},{1.5f,6.3f},
                                         {3.5f,9.6f},{5.4f,.6f},{-3.6f,-3.f},{-12.f,-1.f},{-12.6f,3.6f},{-12.6f,-4.4f},
                                         {4.5f,-7.3f}};
        return nodes[n];
    }
    Point world(float i,float j) const {
        const double u=wollay::townGuildU+double(i),v=wollay::townGuildV+double(j);
        const double x=cx+(turn?v:u),y=cy+(turn?u:v),fx=std::floor(x),fy=std::floor(y);
        return Point(Fixed(int(fx))+float(x-fx),Fixed(int(fy))+float(y-fy),Fixed(base+1));
    }
    void hall(const Point &p,float &i,float &j) const {
        const float dx=float(int(p[0])-cx)+float(p[0]-Fixed(int(p[0]))),dy=float(int(p[1])-cy)+float(p[1]-Fixed(int(p[1])));
        i=(turn?dy:dx)-float(wollay::townGuildU);j=(turn?dx:dy)-float(wollay::townGuildV);
    }
    float heading(float fi,float fj) const {
        const float dx=turn?fj:fi,dy=turn?fi:fj;
        return std::atan2(-dx,dy)*57.2957795f;
    }
    static bool flatNear(const Point &a,const Point &b,float r) {
        const float dx=float(a[0]-b[0]),dy=float(a[1]-b[1]);
        return dx*dx+dy*dy<=r*r;
    }
    int seatChoice(int n) const {
        static const int choices[6][3]={{0,1,6},{2,3,7},{4,5,8},{1,9,6},{3,8,7},{5,9,2}};
        const int s=choices[k%6][n%3];
        return s>=6 && !wing()?s-6:s;
    }
    Place place(int a,int n) const {
        // 2.2.16 (the player: "theres always a table and chair that spawn in front of one of the guild entrances and
        // it blocks the way"): the east table stood square in the street door's lane (door i 2..4, table i
        // 2.3..4.7, its north bench 1.5 blocks inside the door). It now stands in the open floor south of the
        // east aisle (furnishHall), and its seats with it.
        static const Place seats[10]={{-.5f,5.1f,0,-1,1},{-.5f,2.1f,0,1,1},{4.5f,-2.9f,0,-1,7},{4.5f,-5.9f,0,1,12},
                                      {-5.5f,1.9f,0,-1,2},{-5.5f,-.9f,0,1,2},{-14.5f,5.1f,0,-1,10},{-14.5f,2.1f,0,1,10},
                                      {-14.5f,-2.9f,0,-1,11},{-14.5f,-5.9f,0,1,11}};
        switch(a) {
        case Sit: return seats[n%10];
        case Drink: {
            static const Place wide[6]={{1.5f,3.6f,-1,0,1},{5.3f,3.2f,-1,0,7},{5.3f,4.3f,1,0,7},
                                        {-12.6f,2.8f,-1,0,10},{-12.6f,-4.4f,-1,0,11},{-1.f,-5.5f,0,-1,0}};
            static const Place narrow[6]={{1.5f,3.6f,-1,0,1},{5.3f,3.2f,-1,0,7},{5.3f,4.3f,1,0,7},
                                          {1.5f,-1.8f,0,1,0},{5.3f,-1.8f,0,1,7},{-1.f,-5.5f,0,-1,0}};
            return (wing()?wide:narrow)[k%6];
        }
        case Board: return {-5.2f+1.3f*float(k%4),5.7f,0,1,3};
        case Hearth: return {float(west)+3.4f+(wing()?1.2f*float(k/3):0.f),-2.4f+1.f*float(k%3),-1,0,wing()?9:8};
        case Out: return {2.2f+1.4f*float(k%3),12.2f+1.3f*float(k/3),0,1,6};
        default: {
            static const Place talk[4][2]={{{-4.4f,3.9f,1,0,3},{-2.9f,3.9f,-1,0,3}},{{6.2f,.9f,0,-1,7},{6.2f,-.8f,0,1,7}},
                                           {{1.5f,-4.4f,0,-1,0},{1.5f,-6.f,0,1,0}},{{-1.f,-2.6f,-1,0,8},{-2.5f,-2.6f,1,0,8}}};
            return talk[n&3][k==1 || k==4?1:0];
        }
        }
    }
    void plan(const Point &from,int target) {
        static const int links[13][3]={{1,2,7},{0,5,-1},{0,3,8},{2,-1,-1},{5,6,-1},{1,4,-1},{4,-1,-1},{0,-1,-1},
                                       {2,9,12},{8,10,11},{9,-1,-1},{9,-1,-1},{8,-1,-1}};
        float i,j;hall(from,i,j);
        int start=0;float best=1e9f;
        for(int n=0;n<13;++n) {
            if(n>=9 && n<=11 && !wing())continue;
            const float di=node(n)[0]-i,dj=node(n)[1]-j,d=di*di+dj*dj;
            if(d<best){best=d;start=n;}
        }
        int previous[13];for(int &p:previous)p=-2;
        int queue[13],head=0,tail=0;queue[tail++]=start;previous[start]=-1;
        while(head<tail) {
            const int n=queue[head++];
            for(int l:links[n])if(l>=0 && previous[l]==-2){previous[l]=n;queue[tail++]=l;}
        }
        int reversed[13],count=0;
        for(int n=target;n>=0 && count<13;n=previous[n])reversed[count++]=n;
        length=0;
        for(int m=count-1;m>=0;--m)path[length++]=reversed[m];
        next=0;
    }
};
bool PatronRoutine::Update(Creature *c,World *w,int elapsed,ServerUpdates *out) {
    if(w->m_client || !out || !w->m_livingGeography || c->m_entityData.hp<=0)return true;
    timer+=elapsed;if(timer<400)return true;
    const int step=timer;timer=0;
    auto &e=c->m_entityData;auto &q=e.questZone;
    if(!readCommon) {
        const int found=civicView(*w,q[0],q[1]);
        if(found>=0){readCommon=true;view=found;}
    }
    const int hour=w->m_time/(60*60*1000);
    const unsigned clock=unsigned(w->m_clock);
    int want=Sit,pick=seatChoice(0);
    if(hour<6 || hour>=22) {
        // Nights: the first three doze on their own bench, the others on the west benches or by the fire.
        if(k>=3 && !wing())want=Hearth;
        else if(k>=3)pick=6+(k-3);
    } else {
        const unsigned span=42000u+unsigned(k)*7000u;
        const int pairOf=k<2?0:(k==3 || k==4)?1:-1;
        const unsigned shared=(clock+seed%42000u)/42000u;
        const unsigned mine=(clock+(seed>>8)%span)/span;
        const unsigned pair=pairOf<0?1u:wollay::landHash(seed^(0x63686174u+unsigned(pairOf)),int(shared),17);
        if(pairOf>=0 && pair%4u==0u){want=Chat;pick=pairOf*2+int((pair>>3)&1u);}
        else {
            const unsigned h=wollay::landHash(seed^0x70617472u,int(mine),k);
            const unsigned r=h%20u;
            // 2.2.20: the tables first: sitting 11 beats in 20 (was 7), the rest drinking, the board,
            // the hearth and a look out of the street door.
            want=r<11u?Sit:r<13u?Drink:r<15u?Board:r<16u?Out:Hearth;
            pick=want==Sit?seatChoice(int((h>>6)%3u)):0;
        }
    }
    // 2.2.20: someone seated stays on their bench while the next beat is to sit again (whichever
    // bench it names) or to meet for a chat (they talk across the table instead, StreetTalk.h): they
    // stand up only to go and do something else.
    const bool onBench=e.currentAbility==AbilitySit && act==Sit && seatIndex>=0;
    if(onBench && (want==Sit || want==Chat)) {want=act;pick=which;}
    else if(want==Chat) {
        // A partner sitting at a table is not stood up for a chat: this one takes a bench too.
        const Creature *other=w->creatureByID(partnerId(q[0],q[1]));
        if(other && other->m_entityData.currentAbility==AbilitySit){want=Sit;pick=seatChoice(0);}
    }
    if(want!=act || pick!=which) {
        // A new beat: stand up from a seat, and plan the walk to the new place.
        if(e.currentAbility==AbilitySit || e.currentAbility==AbilityDrink)e.currentAbility=AbilityNone;
        act=want;which=pick;goal=place(act,which);seatIndex=-1;seatTry=clock;
        if(act==Sit) {
            Point bench;
            if(findSeat(w,world(goal.i,goal.j),c->m_id,seatZoneX,seatZoneY,seatIndex,bench)) {
                hall(bench,goal.i,goal.j);
                goal.node=nearestNode(bench);
            }
        }
        plan(e.position,goal.node);
    }
    int pose=0;
    const Point spot=world(goal.i,goal.j);
    Point target=spot;
    if(next<length)target=world(node(path[next])[0],node(path[next])[1]);
    const bool seated=e.currentAbility==AbilitySit;
    if(!seated && next<length && flatNear(e.position,target,1.2f)){++next;target=next<length?world(node(path[next])[0],node(path[next])[1]):spot;}
    bool there=seated || (next>=length && flatNear(e.position,spot,act==Sit?2.6f:.8f));
    // 2.2.20: an aisle point the walk gave up on (no headway: a traveler or a patron in the way) is
    // passed over; the place itself, given up on, is where they stop (set down there when nobody sees).
    if(!there && WalkPathBehavior::blocked(c,w,target)) {
        if(next<length){++next;target=next<length?world(node(path[next])[0],node(path[next])[1]):spot;}
        else {
            if(act!=Sit && WalkPathBehavior::unseen(w,spot,24.f)) {
                e.position=spot;e.position[2]+=Fixed(e.appearance.size[2]*.5f);e.velocity={0,0,0};
            }
            there=true;
        }
    }
    if(!there) {
        if(e.currentAbility==AbilityDrink)e.currentAbility=AbilityNone;
        WalkPathBehavior walk(1.1f);walk.m_timer=0;walk.m_path.push_back(target);walk.Update(c,w,step,out);
    } else if(act==Sit && !seated) {
        c->clearPath();e.acceleration={0,0,0};
        Zone *z=w->zone(seatZoneX,seatZoneY);
        const bool free=z && seatIndex>=0 && seatIndex<int(z->m_objects.size()) &&
                        z->m_objects[size_t(seatIndex)].type==StaticObjectBench &&
                        z->m_objects[size_t(seatIndex)].occupantId==0;
        if(free && flatNear(e.position,z->m_objects[size_t(seatIndex)].position,4.f)) {
            Interaction use;use.position={seatZoneX,seatZoneY,seatIndex};use.type=InteractionUseObject;
            c->m_interactions.push_back(use);
        } else {
            e.rotation[2]=heading(goal.fi,goal.fj);
            // Taken (or never found): another free bench nearby, looked for every few seconds.
            if(clock-seatTry>3000u) {
                seatTry=clock;
                Point bench;int zx=0,zy=0,index=-1;
                if(findSeat(w,spot,c->m_id,zx,zy,index,bench) && !(zx==seatZoneX && zy==seatZoneY && index==seatIndex)) {
                    seatZoneX=zx;seatZoneY=zy;seatIndex=index;
                    hall(bench,goal.i,goal.j);goal.node=nearestNode(bench);
                    plan(e.position,goal.node);
                }
            }
        }
    } else if(!seated) {
        c->clearPath();e.acceleration={0,0,0};
        e.rotation[2]=heading(goal.fi,goal.fj);
        if(act==Drink) {
            const long long now=w->m_clock;
            if(e.currentAbility==AbilityDrink && now-drinkAt>1500)e.currentAbility=AbilityNone;
            else if(e.currentAbility==AbilityNone && now-drinkAt>5500+int((seed>>4)%2500u)) {
                e.currentAbility=AbilityDrink;e.timeSinceAbility=0;drinkAt=now;
                ServerUpdates::SoundPacket sip;sip.position=plasma::Vector<3,float>(e.position);sip.sound=SoundDrink2;
                sip.pitch=.9f+.05f*float(k%3);sip.volume=.18f;out->sounds.push_back(sip);
            }
        }
        // 2.2.20: the talk gesture only with the partner there, standing beside them; they face them.
        if(act==Chat) {
            const Creature *other=w->creatureByID(partnerId(q[0],q[1]));
            if(other && other->m_entityData.hp>0 && other->m_entityData.currentAbility==AbilityNone &&
               flatNear(other->m_entityData.position,e.position,3.2f)) {
                const auto gap=other->m_entityData.position-e.position;
                if(std::abs(float(gap[0]))+std::abs(float(gap[1]))>.2f)
                    e.rotation[2]=std::atan2(-float(gap[0]),float(gap[1]))*57.2957795f;
                // 2.2.21: each pair (both partners hash the same hall and pair) takes 2.6-4.6 s turns
                // from an offset of its own, so the two pairs and every hall do not switch together.
                const unsigned talk=wollay::landHash(0x7475726eu^unsigned(k>=3?1:0),cx,cy);
                const unsigned turnMs=2600u+talk%2000u;
                if((((clock+(talk>>11))/turnMs)+unsigned(k==1 || k==4?1:0))%2u==0u)pose=PoseTalk;
            }
        }
    }
    q[2]=Actor|(view<<8)|role|pose;
    return true;
}
}
void gear(World &w,Spawn &s,int role,int level) {
    s.level=level;s.race=races[role];s.classType=role==Guard?ClassWarrior:role==Scout?ClassRanger:ClassRogue;
    s.setName(names[role]);fillAppearance(s.race,s.appearance,nullptr);
    w.equip(&s,false);
}
void localName(Spawn &s,int x,int y,int role,int seed) {
    constexpr const char *first[]={"Nell","Hadrin","Vera","Oren","Dag","Linn","Esme","Wren","Tor","Iva","Fen","Sel","Rin","Arda","Cor","Mira"};
    constexpr const char *last[]={"Pike","Ash","Tansy","Slate","Flint","Grey","Reed","Alder","Rowan","Wick","Peat","Orr","Moss","Thorn","Elm","Vale"};
    unsigned h=wollay::landHash(seed,x,y),p=wollay::landHash(h,role,147);
    s.setName((std::string(first[((h+role)&15)])+" "+last[(p>>8)&15]).c_str());
}
void dressHall(World &w,int x,int y,int view,ServerUpdates &out) {
    auto *r=w.getRecord(x/2048,y/2048);
    if(!r || !w.m_livingGeography || r->kind!=Region::Record::SceneryCity) return;
    auto t=wollay::townPlan(r->seed,x,y,r->radius); int base=wollay::townPublicFloor(t,int(r->height));
    using Color=plasma::Vector<3,unsigned char>;
    auto paint=[&](int i,int j,int above,Color color) {
        int u=wollay::townGuildU+i,v=wollay::townGuildV+j,gx=x+(t.turn?v:u),gy=y+(t.turn?u:v);
        auto *zone=w.zone(gx/256,gy/256); if(!zone) return;
        int gz=base+above;
        const auto &old=w.getBlock(gx,gy,gz,zone);
        if(old.blockType()==BlockBuilding && old.color==color) return;
        Zone::CubeChange change;change.position={gx,gy,gz};change.day=w.m_day;change.block=Block(color,BlockBuilding);
        w.setBlock(gx,gy,gz,change.block,zone);
        auto &prior=zone->m_blockChanges;
        auto at=std::find_if(prior.begin(),prior.end(),[&](const Zone::CubeChange &p){return p.position==change.position;});
        if(at==prior.end()) prior.push_back(change); else *at=change;
        zone->m_modified=true;out.blocks.push_back(change);
    };
    const Color timber(112,78,48),iron(76,81,84),canvas(189,165,108);
    const Color dye[]={Color(82,135,118),Color(148,83,70),Color(81,109,151),Color(127,104,143)};
    // 2.2.9: in the revision-7 hall the stores stand on the loft's east end, the herbalist's
    // planters under the street windows outside, and the map on the south wall above the loft.
    const bool nova=w.m_livingGeography && wollay::organic::active(t);
    if(view&Stores && nova) for(int i=8;i<=9;++i) for(int j=-12;j<=-11;++j)
        for(int h=9;h<=(i==8?10:9);++h) paint(i,j,h,i==9?iron:timber);
    if(view&Stores && !nova) for(int i=-8;i<=-5;++i) for(int j=-7;j<=-6;++j)
        for(int h=1;h<=(i<-6?2:1);++h) paint(i,j,h,(i==-8 || i==-5)?iron:timber);
    if(view&Watch) for(int h=2;h<=5;++h) {
        paint(10,-4,h,timber);paint(10,-5,h,h==4?canvas:iron);
    }
    if(view&Aid) for(int i=2;i<=5;++i) {
        const int at=nova?i-9:i,row=nova?9:7;
        paint(at,row,1,timber);paint(at,row,2,Color(103,120,91));
        if(i!=3) paint(at,row,3,i==4?Color(170,102,73):Color(104,151,100));
    }
    if(view&Maps) for(int i=-2;i<=2;++i) for(int h=2;h<=4;++h) {
        bool stream=i==(4-h);
        paint(i,nova?wollay::guildHallSouth-3:-8,nova?h+8:h,stream?Color(102,131,147):Color(201,186,143));
    }
    if((view&3)>=2) for(int i=3;i<=6;++i) for(int h=4;h<=6;++h)
        if(h>4 || i%2) paint(10,i,h,h==6 || i==5?canvas:dye[t.key%4]);
    if((view&3)==3) for(int j=-2;j<=2;++j) paint(10,j,6,j==0?Color(217,183,101):dye[t.key%4]);
}
namespace {
using Color=plasma::Vector<3,unsigned char>;
const Color GuildBlue(48,84,150),GuildGold(222,180,72),Blade(200,206,214),Grip(92,62,40),DarkWood(66,46,32),
            Cream(228,214,178),Plank(150,112,74),Stone(128,124,116),Iron(58,60,64);
// A point in the hall's frame (i along the hall, j across it; see build) in continuous blocks.
Point hallSpot(const wollay::TownPlan &t,double i,double j,double h) {
    // 2.2.9: whole blocks and the fraction kept apart. A town centre lies near 8.4 million, where a
    // float has no fraction left, so the old float sum put every paper and fitting on a whole block
    // (and rounded half-blocks to the even one).
    const double u=wollay::townGuildU+i,v=wollay::townGuildV+j;
    const double x=t.cx+(t.turn?v:u),y=t.cy+(t.turn?u:v),fx=std::floor(x),fy=std::floor(y);
    return Point(Fixed(int(fx))+float(x-fx),Fixed(int(fy))+float(y-fy),Fixed(float(h)));
}
// 2.2.8 (the player: "I can't find the town guild in any of the villages"). The hall stood in the
// square's south-west corner with its only door facing the flank of the 34-block town tower nine
// blocks away, and looked like any plastered house. Revision-7 halls now also open on the west
// street (the adventurers' quarter) with a street front nobody can miss: a framed crest of
// sword and shield over a street door, guild banners at the corners, lanterns at the door and a
// tall flag that shows above the rooftops.
// 2.2.9 (the player: "posters stuck low in the ground", "the signpost is really big and weird
// looking"): the notice board moved inside onto the north wall at eye height (build), so its
// papers are placed here on that board; the gallows post with its 5 x 5 sign became a small
// board hung from a bracket on the wall; the flag pole stands on the verge's own ground.
void dressStreetFront(World &w,Zone &z,const wollay::TownPlan &t,int base,int faceRoom,int west) {
    auto column=[&](int i,int j,int &x,int &y) {
        const auto p=hallSpot(t,i+.5,j+.5,0);
        x=int(p[0]);y=int(p[1]);
        return x/256==z.m_position[0] && y/256==z.m_position[1];
    };
    auto block=[&](int i,int j,int h,const Color &c) {
        int x,y;
        if(column(i,j,x,y))w.setBlock(x,y,base+h,Block(c,BlockBuilding),&z);
    };
    auto lantern=[&](int i,int j,int h) {
        int x,y;
        if(column(i,j,x,y))wollay::addTownLantern(z,x,y,base+h,.070f,true);
    };
    auto paint=[&](const char *const rows[],int count,int width,int i0,int j0,bool alongI,int top,const Color &field) {
        for(int r=0;r<count;++r)for(int c=0;c<width;++c) {
            Color colour=field;
            switch(rows[r][c]) {
                case 'B':colour=GuildBlue;break; case 'G':case 'Y':colour=GuildGold;break;
                case 'S':colour=Blade;break; case 'H':colour=Grip;break; case 'D':colour=DarkWood;break;
                default:break;
            }
            block(alongI?i0+c:i0,alongI?j0:j0+c,top-r,colour);
        }
    };
    // The crest: a 9 x 11 framed board on the street wall (j 9), above the street door (i 2..4).
    static const char *const crest[]={"...Y...","...H...",".YYYYY.","GGGSGGG","GBBSBBG","GBBSBBG",".GBSBG.","..GSG..","...S..."};
    for(int i=-1;i<=7;++i)for(int h=5;h<=15;++h)
        if(i==-1 || i==7 || h==5 || h==15)block(i,9,h,DarkWood);
    paint(crest,9,7,0,9,true,14,Cream);
    for(int h=8;h<=15;++h){block(-1,8,h,DarkWood);block(7,8,h,DarkWood);}
    // Lanterns either side of the street door, hung under the crest's foot.
    block(1,10,5,Iron);block(5,10,5,Iron);lantern(1,10,4);lantern(5,10,4);
    // 2.2.226 (the player: a second sign "on the side of the guild building that has the side entrance"): the same
    // framed crest on the east wall (i 11) over the east door onto the square (j -2..2), with its lanterns, so
    // the hall reads as the guild from the square as well as from the street.
    for(int j=-4;j<=4;++j)for(int h=5;h<=15;++h)
        if(j==-4 || j==4 || h==5 || h==15)block(11,j,h,DarkWood);
    paint(crest,9,7,11,-3,false,14,Cream);
    for(int h=8;h<=15;++h){block(10,-4,h,DarkWood);block(10,4,h,DarkWood);}
    block(12,-3,5,Iron);block(12,3,5,Iron);lantern(12,-3,4);lantern(12,3,4);
    // Guild banners at both corners of the street wall.
    for(int side=0;side<2;++side) {
        const int i0=side?8:west+1;
        for(int c=0;c<2;++c)for(int h=2;h<=6;++h)block(i0+c,9,h,h==2 || h==5?GuildGold:GuildBlue);
        for(int c=-1;c<=2;++c)block(i0+c,9,7,DarkWood);
    }
    // The hanging sign: an arm out of the wall at i -3 with a knee brace, and a 3 x 3 board under
    // its end, edge-on to the wall so it reads walking either way along the street.
    static const char *const hanging[]={"BSB","GGG","BHB"};
    block(-3,9,8,Iron);
    for(int j=9;j<=12;++j)block(-3,j,8,DarkWood);
    block(-3,9,7,DarkWood);
    paint(hanging,3,3,-3,10,false,7,DarkWood);
    // A flag on a tall pole at the west end, above the rooftops, footed on the verge's ground.
    static const char *const flag[]={"BBYBB","BYYYB","BBYBB","BBYBB","BBBBB"};
    {
        int x,y;
        if(column(west+1,13,x,y)) {
            int ground=base;
            if(auto *f=w.getField(x,y,&z)) {
                ground=f->m_baseZ+f->m_size-1;
                while(ground>f->m_baseZ && !w.getBlock(x,y,ground,&z).isSolid())--ground;
            }
            for(int h=ground+1;h<=base;++h)w.setBlock(x,y,h,Block(DarkWood,BlockBuilding),&z);
        }
    }
    block(west+1,13,1,Stone);
    for(int h=2;h<=20;++h)block(west+1,13,h,h>=19?Iron:DarkWood);
    block(west+1,13,21,GuildGold);
    paint(flag,5,5,west+2,13,true,19,GuildBlue);
    // One paper per job desk, three over two, pinned to the board inside the north wall (build:
    // planks at j 7, i -6..-2, 2..5 above the floor), facing into the hall at eye height: the lower
    // row 1.5-2.8 blocks above the floor, the upper 3.0-4.3.
    static const double at[NoticeCount][2]={{-4.95,4.0},{-3.5,4.0},{-2.05,4.0},{-4.25,2.5},{-2.75,2.5}};
    for(int n=0;n<NoticeCount;++n) {
        Zone::Object paper;
        paper.type=StaticObjectTable;paper.unused38=NoticeTag+n;
        paper.position=hallSpot(t,at[n][0],7.08,base+at[n][1]);
        paper.rotation=faceRoom;paper.size={1.15f,.3f,1.3f};
        paper.occupantId=(static_cast<long long>(t.cx)<<32)|static_cast<long long>(unsigned(t.cy));
        if(int(paper.position[0])/256==z.m_position[0] && int(paper.position[1])/256==z.m_position[1])
            z.m_objects.push_back(paper);
    }
}
// Fingerposts: ten blocks inside each of the town's gates, on the kerb of the incoming street, a
// post with a guild-blue arm pointing toward the hall. Reading it (client) gives the way.
// 2.2.9 (the player: "really big and weird looking ... too bulky"): no longer a five-block timber
// column with a 2 x 2 block arm. The post is drawn like the road signposts (RoadSignModel.inl): a
// slim post a little taller than a traveler with one small guild-blue arm lettered GUILD and the
// steps to the hall, turned to point straight at the street door. The GuildPost object stays
// (same index) and is still what R reads.
void plantGuildPosts(World &w,Zone &z,const wollay::TownPlan &t) {
    const auto &outline=wollay::organic::outline(t);
    const auto door=hallSpot(t,3.5,9.5,0);
    for(const auto &g:outline.gates) {
        if(!g.valid)continue;
        const double inU=-g.du,inV=-g.dv;
        for(int k=g.half+1;k>=g.half-2 && k>=1;--k) {
            const double u=g.u+inU*10-inV*k,v=g.v+inV*10+inU*k;
            const int iu=int(std::lround(u)),iv=int(std::lround(v));
            const int x=t.cx+(t.turn?iv:iu),y=t.cy+(t.turn?iu:iv);
            if(x/256!=z.m_position[0] || y/256!=z.m_position[1])break;
            const auto c=wollay::streetAt(t,x,y);
            if(!c.road || c.wall || c.crossing || c.channel)continue;
            auto *f=w.getField(x,y,&z);if(!f)break;
            int top=f->m_baseZ+f->m_size-1;
            while(top>f->m_baseZ && !w.getBlock(x,y,top,&z).isSolid())--top;
            if(top<=f->m_baseZ)break;
            const float dx=float(door[0])-(float(x)+.5f),dy=float(door[1])-(float(y)+.5f);
            const float length=(std::max)(1.f,std::sqrt(dx*dx+dy*dy));
            roadsign::Post sign;
            sign.x=x;sign.y=y;sign.z=top;sign.count=1;sign.guild=true;
            auto &arm=sign.arms[0];
            arm.dx=dx/length;arm.dy=dy/length;arm.distance=int(length);
            arm.direction=int(std::lround(std::atan2(double(dx),double(-dy))*4./3.14159265358979)+8)&7;
            z.m_roadSigns.push_back(sign);
            Zone::Object post;
            post.type=StaticObjectTable;post.unused38=GuildPost;
            post.position=Point(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(top+1));
            post.rotation=0;post.size={.45f,.45f,2.8f};
            post.occupantId=(static_cast<long long>(t.cx)<<32)|static_cast<long long>(unsigned(t.cy));
            z.m_objects.push_back(post);
            break;
        }
    }
}
// 2.2.9 (the player: "The guild hall is SUPER small ... things thrown in the building, many facing the
// wrong way"). The revision-7 hall is a 32 x 22 two-storey adventurers' hall (21 x 22 in a
// trading village, whose trading yard lies west), on a lot widened to match (WollayLands.h
// guildHall*, townPublicPlot; OrganicStreets.inl civicLot; WorldGeneration.cpp parcel claim and
// townInterior): east wall i 10 and street wall j 8 where they always stood, the west wall at i
// -21 and the south wall at j -13. A stone ground storey with a timber-framed upper storey (walls
// ten blocks high), a steep guild-blue roof up to 21 blocks with a hearth chimney, an open hall
// to the rafters with tie beams and hanging lanterns, and a loft along the south side reached by
// a stair at the west wall. Each fitting has its place:
// - the street door (north) and the east door onto the square, the red runner between them;
// - the front desk inside the east door (the clerk behind it, facing the hall);
// - the four job desks in a row under the loft, each keeper behind a counter with the desk's
//   exhibit on a plinth behind them, travellers queueing at the counters;
// - the notice board on the north wall at eye height, the reading table with its benches, two
//   long tables in the main room, the hearth on the west wall and two more tables in the west wing;
// - the shield rack (trophies) by the front desk, the guild shield over the east door;
// - the loft: the class masters with the anvil, the fletching bench and the loom, and the
//   herbalist's cot below it in the corner by the stair.
// Facing: Alpha furniture fronts model -y at rotation 0 (+x 1, +y 2, -x 3); turned() maps the
// hall's frame into a turned town (point() transposes i and j, a mirror, so r -> (3-r)&3).
namespace hall29 {
// The hall frame's continuous spots of the fittings that other code also reads.
constexpr int DeskCentre[4]={-5,-1,3,7};
}
}
void build(World &w,Zone &z,const Region::Record &r) {
    if(w.m_layoutSource==LayoutSource::LegacyHost||(!w.m_client&&!w.shownWorld())||r.kind!=Region::Record::SceneryCity)return;
    auto town=wollay::townPlan(r.seed,int(r.center[0]),int(r.center[1]),r.radius);
    if(!town.compact)return;
    int base=wollay::townPublicFloor(town,int(r.height));
    auto point=[&](int i,int j){
        int u=wollay::townGuildU+i,v=wollay::townGuildV+j;
        return Point(Fixed(town.cx+(town.turn?v:u))+.5f,Fixed(town.cy+(town.turn?u:v))+.5f,Fixed(base+1));
    };
    auto inside=[&](const Point &p){return int(p[0])/256==z.m_position[0]&&int(p[1])/256==z.m_position[1];};
    const auto center=point(0,0);
    // 2.2.8: revision-7 halls get the street front, front desk, notice board and signposts.
    const bool nova=w.m_livingGeography && wollay::organic::active(town);
    // 2.2.9: the revision-7 hall's west and south walls (WollayLands.h guildHall*); the east wall
    // (i 10) and the street wall (j 8) stand where they always did.
    const int west=nova?wollay::guildHallWest(town.size):-10,south=nova?wollay::guildHallSouth:-8;
    if(nova)plantGuildPosts(w,z,town);
    // The hall's fittings reach 31 blocks from its centre (the dispatch stand, the west wall), so
    // every zone they can fall in builds its share (was 141, which could drop a fitting at a zone edge).
    if(std::abs(int(center[0])-z.m_position[0]*256-128)>160||std::abs(int(center[1])-z.m_position[1]*256-128)>160)return;
    using Color=plasma::Vector<3,unsigned char>;
    const Color beam(91,64,45), plaster(215,199,162), roof(67,92,103), floor(157,132,102),stone(145,142,131);
    const Color loftWood(138,104,70);
    // Patch 731 (the player, 2026-12-09, of a grand capital: the "guild building ... look[s] the same as like a basic
    // ass level 1 town"): a wide capital's hall is the guild's great house. Both storeys are the city's cream
    // stone with pale piers and bands; a turret hangs on each corner under a blue spire; a lantern tower
    // stands on the roof, lit by night, under a dome and a gilded spire forty-four blocks over the street;
    // the ridge is gilded and the guild's long banners hang down the street front. The rooms are as they were.
    const bool grandHall=nova && town.size==wollay::Capital && town.extent>=wollay::GrandExtent;
    const Color hallCream(228,216,188),hallCourse(214,202,174),hallChalk(244,236,216),hallFoot(190,178,152);
    // The roof's height over column j: 11 at both eaves, rising one a block to the ridge.
    auto roofAt=[&](int j){ return 19+((8-south)-std::abs(2*j-(8+south)))/2; };
    for(int i=west;i<=10;++i)for(int j=south;j<=8;++j){
        auto p=point(i,j);if(!inside(p))continue;
        int x=int(p[0]),y=int(p[1]);auto *f=w.getField(x,y,&z);if(!f)continue;
        auto put=[&](int h,Color c,int type){
            Block b(c,static_cast<unsigned char>(type));w.setBlock(x,y,h,b,&z);
            f->getMutableBlock(h-f->m_baseZ)=b;
        };
        int top=f->m_baseZ+f->m_size-1;
        for(int h=top;h>base;--h)put(h,{0,0,0},BlockAir);
        for(int h=top+1;h<base;++h)put(h,stone,BlockRock);
        if(nova) {
            // 2.2.9: the two-storey hall (see above).
            const int aj=std::abs(j);
            const bool wallI=i==west || i==10,wallJ=j==south || j==8;
            Color boards=((i+j)&1)?Color(150,124,94):Color(162,136,104);
            if(aj<=1 && i>=-4 && i<=9)boards=aj==1?Color(146,70,52):Color(122,50,42); // the runner
            put(base,boards,BlockBuilding);
            const int peak=roofAt(j);
            if(wallI || wallJ) {
                const int along=((i%5)+5)%5,across=((j%4)+4)%4;
                for(int h=1;h<=18;++h) {
                    if(i==10 && aj<=2 && h<=4)continue;            // the east door, onto the square
                    if(j==8 && i>=2 && i<=4 && h<=4)continue;       // the street door
                    const bool corner=wallI && wallJ;
                    const bool post=corner || (wallI?across==0:along==0);
                    const bool low=h==3 || h==4,high=h==10 || h==11;
                    bool window=!post && (wallI?across==2:(along==2 || along==3));
                    if(j==8 && i>=-7 && i<=-1 && low)window=false;  // behind the notice board
                    if(i==west && j>=-3 && j<=1)window=false;       // the hearth's wall
                    if(window && (low || high))continue;
                    Color c;
                    if(h<=8)c=h==8?Color(116,112,103):(post?Color(158,154,142):(((i+j+h)&1)?Color(140,136,126):Color(131,127,118)));
                    else c=(post || h==18)?beam:plaster;
                    if(grandHall) c=h==1?hallFoot:(post || h==8 || h==18)?hallChalk:h==17?GuildGold:h%3==0?hallCourse:hallCream;
                    put(base+h,c,BlockBuilding);
                }
                if(wallI)for(int h=19;h<peak-1;++h)
                    put(base+h,grandHall?(across==0?hallChalk:h%3==0?hallCourse:hallCream):across==0?beam:plaster,BlockBuilding); // the gables
            } else {
                // A three-wide flight approaches along the open hall, with room to
                // walk around its foot. The balcony clears the four counters below.
                const bool flight=i>=west+7 && i<=west+9 && j>=south+5 && j<=south+12;
                const bool stairwell=i>=west+7 && i<=west+9 && j>=south+6 && j<=south+12;
                const bool gallery=(j<=south+7 && !stairwell) || (i>=6 && j<=2);
                if(gallery) {
                    put(base+8,(i%4==0)?Plank:loftWood,BlockBuilding);
                    const bool rail=(j==south+7 && i<6 && !flight) || (i==6 && j>south+7) || j==2;
                    if(rail) {
                        put(base+10,beam,BlockBuilding);
                        if(i==6 || (i+j)%3==0)put(base+9,beam,BlockBuilding);
                    }
                }
                if(flight) {
                    const int rise=south+13-j;
                    put(base+rise,loftWood,BlockBuilding);
                    if(rise>1)put(base+rise-1,beam,BlockBuilding);
                }
                if(i%5==0)put(base+18,beam,BlockBuilding);
            }
            const bool ridge=std::abs(2*j-(8+south))<=1;
            put(base+peak,ridge?(grandHall?GuildGold:DarkWood):(aj&1)?Color(52,76,122):Color(60,86,134),BlockBuilding);
            if(peak-1>18)put(base+peak-1,Color(44,64,104),BlockBuilding);
            continue;
        }
        put(base,floor,BlockBuilding);
        bool wall=std::abs(i)==10 || std::abs(j)==8;
        int ridge=7+(8-std::abs(j))/2;
        for(int h=1;wall && h<ridge;++h){
            if(i==10&&std::abs(j)<=2&&h<=4)continue;
            bool timber=h==5||((std::abs(i)==10)?j%4==0:i%5==0);
            if(!timber&&(h==3||h==4))continue;
            put(base+h,h==1?stone:timber?beam:plaster,BlockBuilding);
        }
        const bool clerestory=w.m_livingGeography && std::abs(i)<=7 && std::abs(j)<=3;
        if(clerestory) {
            // A raised ridge cap keeps the rain out and daylight enters above both eaves.
            put(base+ridge+3,roof,BlockBuilding);
            if((std::abs(j)==3 && (i%4==0 || std::abs(i)==7)) || (std::abs(i)==7 && j==0))
                for(int z=0;z<3;++z) put(base+ridge+z,beam,BlockBuilding);
            if(std::abs(j)==3) put(base+ridge+2,beam,BlockBuilding);
        } else put(base+ridge,roof,BlockBuilding);
        // Brackets project one block from the side walls. The central aisle
        // and the line from the benches to a speaking guide stay open.
        if(w.m_livingGeography && (i==-2 || i==2)) {
            const int side=i==-2?-1:1;
            if(j==side*8)put(base+5,beam,BlockBuilding);
            if(j==side*7) {
                put(base+5,Color(108,90,65),BlockBuilding);
                wollay::addTownLantern(z,x,y,base+4,.060f,true);
            }
        }
    }
    // 2.2.6: rotation r as laid out unturned (Alpha furniture faces -y at 0, +x 1, +y 2, -x 3,
    // i.e. -j at 0 and +j at 2). point() transposes i/j in a turned town, which maps a facing r to
    // (3-r)&3; it used to add 1, so every prop and display faced the opposite way there.
    auto turned=[&](int r){ return town.turn?(3-r)&3:r; };
    // 2.2.9: the hall's own fittings of the new hall, in blocks (cell) and at continuous spots.
    auto cell=[&](int i,int j,int h,const Color &c,int type=BlockBuilding) {
        const auto p=point(i,j);if(!inside(p))return;
        w.setBlock(int(p[0]),int(p[1]),base+h,Block(c,static_cast<unsigned char>(type)),&z);
    };
    auto spot=[&](double i,double j,double h){return hallSpot(town,i,j,base+h);};
    if(grandHall) {
        const Color night(40,46,70),lamp(255,226,150);
        // The corner turrets, corbelled out at the upper floor.
        for(int ci:{west,10}) for(int cj:{south,8}) {
            for(int di=-1;di<=1;++di) for(int dj=-1;dj<=1;++dj) {
                const bool outer=(ci==west?di<=0:di>=0) && (cj==south?dj<=0:dj>=0);
                if(std::abs(di)+std::abs(dj)<=1 || outer) cell(ci+di,cj+dj,12,hallChalk);
                for(int h=13;h<=21;++h) {
                    const bool slit=h>=16 && h<=17 && ((di==0)!=(dj==0)) && outer;
                    cell(ci+di,cj+dj,h,slit?night:h==13 || h==21?hallChalk:h%3==0?hallCourse:hallCream);
                }
                cell(ci+di,cj+dj,23,GuildBlue);
            }
            for(int di=-2;di<=2;++di) for(int dj=-2;dj<=2;++dj) if(std::abs(di)+std::abs(dj)<4) cell(ci+di,cj+dj,22,Color(44,64,104));
            cell(ci,cj,24,GuildBlue);cell(ci,cj,25,GuildBlue);cell(ci,cj,26,GuildGold);cell(ci,cj,27,GuildGold);
        }
        // The lantern tower on the ridge.
        const int ci=(west+10)/2,cj=(8+south)/2-((8+south)%2?1:0),foot=roofAt(cj);
        for(int di=-2;di<=2;++di) for(int dj=-2;dj<=2;++dj) {
            const bool edge=std::abs(di)==2 || std::abs(dj)==2,post=std::abs(di)==2 && std::abs(dj)==2;
            for(int h=foot-2;h<=foot+7;++h) {
                if(!edge) { if(h==foot+7) cell(ci+di,cj+dj,h,hallChalk); continue; }
                const bool pane=!post && h>=foot+3 && h<=foot+5;
                cell(ci+di,cj+dj,h,pane?lamp:post || h==foot+2 || h>=foot+6?hallChalk:h%3==0?hallCourse:hallCream,pane?13:BlockBuilding);
            }
        }
        for(int di=-3;di<=3;++di) for(int dj=-3;dj<=3;++dj) {
            const int s=di*di+dj*dj;
            if(std::abs(di)<=3 && std::abs(dj)<=3 && s<=13) cell(ci+di,cj+dj,foot+8,GuildGold);
            if(s<=10) cell(ci+di,cj+dj,foot+9,GuildBlue);
            if(s<=8) cell(ci+di,cj+dj,foot+10,Color(52,76,122));
            if(s<=5) cell(ci+di,cj+dj,foot+11,GuildBlue);
            if(s<=2) cell(ci+di,cj+dj,foot+12,Color(52,76,122));
        }
        for(int h=foot+13;h<=foot+17;++h) cell(ci,cj,h,GuildGold);
        if(const auto lantern=point(ci,cj);inside(lantern))
            wollay::addTownLantern(z,int(lantern[0]),int(lantern[1]),base+foot+4,.22f,true);
        // The guild's banners down the street front, between the windows of the upper floor.
        for(int i=-15;i<=5;i+=5) {
            if(i<=west) continue;
            for(int h=9;h<=16;++h) cell(i,9,h,h==9 || h==13?GuildGold:GuildBlue);
            cell(i,9,17,DarkWood);
        }
    }
    if(nova) {
        // Against the west wall, a five-course-wide masonry surround, a soot-black fireback,
        // recessed fire dogs, projecting mantel and stepped chimney. The three opening
        // cells run from -2 through 0. Center the grate and its embers on -0.5.
        const Color hearthStone(121,115,104),cutStone(156,146,127),soot(48,43,40);
        const int hearth=west+1;
        for(int j=-3;j<=1;++j) {
            for(int i=west+1;i<=west+2;++i)cell(i,j,0,(i+j)%2?hearthStone:cutStone);
            for(int h=1;h<=4;++h) {
                cell(west,j,h,soot);
                if(j==-3 || j==1 || h==4)cell(hearth,j,h,h==4?cutStone:hearthStone);
            }
            cell(hearth,j,5,hearthStone);
        }
        for(int j=-3;j<=1;++j)cell(hearth+1,j,4,DarkWood);
        for(int h=6;h<=9;++h)for(int j=-2;j<=0;++j)cell(hearth,j,h,h==6?cutStone:hearthStone);
        for(int h=5;h<=roofAt(-1)+3;++h)for(int j=-2;j<=0;++j)
            cell(west,j,h,h==roofAt(-1)+3?soot:((j+h)%3?hearthStone:cutStone));
        const auto fire=spot(west+1.98,-.5,1.01);
        if(inside(fire)) {
            Zone::ObjectState logs;logs.type=StaticObjectCampfire;logs.unused38=guild_hearth::Tag;logs.position=fire;
            logs.size={2.56f,1.44f,1.12f};logs.rotation=town.turn?2:1;
            z.m_guildDisplays.push_back(logs);
        }
        // The survey room cantilevers three courses past the original south wall on
        // the upper floor only. The map table faces its windows and chart shelves.
        for(int i=-6;i<=6;++i)for(int j=south-3;j<=south;++j) {
            const bool outer=j==south-3 || std::abs(i)==6;
            cell(i,j,8,(i%3==0)?DarkWood:Plank);
            if(j<south && (i==-5 || i==0 || i==5) && j>=south-2)
                cell(i,j,7,beam);
            for(int h=9;h<=13;++h) {
                const bool window=outer && h>=10 && h<=12 && i%3!=0 && std::abs(i)!=6;
                cell(i,j,h,outer && !window?(h==9 || h==13 || i%3==0?beam:plaster):Color(0,0,0),
                     outer && !window?BlockBuilding:BlockAir);
            }
            const int roofHeight=14+(6-std::abs(i))/2;
            if(outer)for(int h=14;h<roofHeight;++h)cell(i,j,h,i%3==0?beam:plaster);
            cell(i,j,roofHeight,GuildBlue);
        }
        for(int i=-3;i<=2;++i)for(int j=south-2;j<=south-1;++j) {
            if((i==-3 || i==2) && j==south-2)cell(i,j,9,DarkWood);
            cell(i,j,10,(i==0 || j==south-2)?Cream:i==2?GuildGold:Plank);
        }
        // Bundled charts and writing materials fill the east survey bay.
        for(int j=-5;j<=-2;++j) {
            cell(9,j,9,DarkWood);cell(9,j,10,Plank);cell(9,j,11,j%2?Cream:GuildBlue);
        }
        // The notice board on the north wall, its planks 2..5 above the floor (dressStreetFront
        // pins the papers on it), framed in dark wood with a gold pennant.
        for(int h=1;h<=6;++h){cell(-7,7,h,DarkWood);cell(-1,7,h,DarkWood);}
        for(int i=-6;i<=-2;++i) {
            cell(i,7,1,DarkWood);cell(i,7,6,DarkWood);
            for(int h=2;h<=5;++h)cell(i,7,h,Plank);
        }
        cell(-4,7,7,GuildGold);
        // The guild's shield over the east door, inside.
        static const char *const shield[]={"GGGGG","GBSBG",".GSG."};
        for(int r2=0;r2<3;++r2)for(int c=0;c<5;++c) {
            const char m=shield[r2][c];
            if(m!='.')cell(9,c-2,8-r2,m=='G'?GuildGold:m=='S'?Blade:GuildBlue);
        }
        // The job desks' counters (travellers stand north of them) and their exhibits' plinths.
        for(int n=0;n<4;++n)for(int edge=-1;edge<=1;++edge) {
            const Color wood=edge==0?Color(139,101,66):Color(104,73,50);
            cell(hall29::DeskCentre[n]+edge,south+4,1,wood);
            cell(hall29::DeskCentre[n]+edge,south+1,1,wood);
        }
        // Lanterns hang under the tie beams, and one over the loft.
        for(int i=-15;i<=5;i+=5) {
            if(i<=west+1)continue;
            for(int j:{1,-4}) {
                const auto p=point(i,j);
                if(inside(p))wollay::addTownLantern(z,int(p[0]),int(p[1]),base+12,.060f,true);
            }
        }
        if(inside(point(0,south+2)))wollay::addTownLantern(z,int(point(0,south+2)[0]),int(point(0,south+2)[1]),base+12,.055f,true);
    }
    auto prop=[&](int i,int j,int model,float a,float b,float h,int r=0){
        auto p=point(i,j);if(!inside(p))return;
        Zone::Object o;o.type=model;o.position=p;o.rotation=turned(r);o.size={a,b,h};z.m_objects.push_back(o);
    };
    // A prop at a continuous spot of the new hall (same order in the zone's objects as before).
    auto placed=[&](double i,double j,double h,int model,float a,float b,float c,int r){
        const auto p=spot(i,j,h);if(!inside(p))return;
        Zone::Object o;o.type=model;o.position=p;o.rotation=turned(r);o.size={a,b,c};z.m_objects.push_back(o);
    };
    prop(-6,0,StaticObjectTable,2.4f,1.4f,1.2f);
    // The reading table keeps its historical object index and both benches.
    // Patch 725 (the player, of the Guild Trail Atlas card at this table: "Told you to remove this as well. Why is it
    // back."): the table is a plain table. It is no longer the guild's atlas desk: no prompt, no card, no register
    // model. A table tagged by an older build in a saved zone is treated the same way (GameController.cpp,
    // GameControllerRender.cpp, WorldUpdate.cpp).
    if(nova) {
        // 2.2.9: the reading table's benches close to it, each facing it; the anvil and the loom on
        // the loft, facing the hall over the rail.
        placed(-5.5,1.9,1,StaticObjectBench,2.f,1.f,1.f,0);placed(-5.5,-.9,1,StaticObjectBench,2.f,1.f,1.f,2);
        placed(-4.5,south+1.6,9,StaticObjectAnvil,1.3f,1.3f,1.4f,2);placed(4.5,south+1.5,9,StaticObjectLoom,1.4f,1.f,1.6f,2);
    } else {
        prop(-6,3,StaticObjectBench,2.f,1.f,1.f);prop(-6,-3,StaticObjectBench,2.f,1.f,1.f);
        prop(0,-6,StaticObjectAnvil,1.3f,1.3f,1.4f,2);prop(-8,6,StaticObjectLoom,1.4f,1.f,1.6f,0);
    }
    if(w.m_livingGeography) {
        // The east door and central aisle stay clear. Each shoulder-height
        // exhibit sits behind its clerk, clear of the benches and stations.
        const int desks[][2]={{5,-7},{-4,-7},{-4,7},{6,6}};
        for(int n=0;n<4;++n) {
            const int i=nova?hall29::DeskCentre[n]:desks[n][0],j=nova?south+1:desks[n][1];
            if(!nova)for(int edge=-1;edge<=1;++edge) {
                const auto foot=point(i+edge,j);
                if(!inside(foot))continue;
                const Color wood=edge==0?Color(139,101,66):Color(104,73,50);
                w.setBlock(int(foot[0]),int(foot[1]),base+1,Block(wood,BlockBuilding),&z);
            }
            auto middle=point(i,j);
            if(!inside(middle))continue;
            Zone::ObjectState display;
            display.type=StaticObjectTable;display.unused38=DeskDisplay+n;
            display.position=middle;display.position[2]=Fixed(base+2);
            display.rotation=turned(j<0?0:2);
            display.size={2.98f,1.24f,1.36f};
            z.m_guildDisplays.push_back(display);
        }
    }
    if(w.m_livingGeography && !nova) {
        const Point foot=point(-8,-4);
        if(inside(foot)) {
            Zone::ObjectState roll;
            roll.type=StaticObjectTable;roll.unused38=DeskDisplay+4;
            roll.position=foot;roll.rotation=turned(0);roll.size={1.42f,2.74f,.56f};
            z.m_guildDisplays.push_back(roll);
        }
    }
    if(w.m_livingGeography) {
        // Render-only furnishings use the existing display list, preserving every serialized object index.
        auto fixture=[&](const Point &p,int kind,const plasma::Vector<3,float> &size){
            if(!inside(p))return;
            Zone::ObjectState display;display.type=StaticObjectTable;display.unused38=kind;
            display.position=p;display.rotation=turned(0);display.size=size;
            z.m_guildDisplays.push_back(display);
        };
        // Both new fittings stand against the eaves, across from the guides' rounds. In the new
        // hall the shield rack (its front at model -y) stands by the front desk against the north
        // wall facing the hall, and the fletching bench on the loft facing the rail.
        const auto shields=nova?spot(7.5,6.6,1):point(0,7),arrows=nova?spot(.5,south+1.6,9):point(2,-7);
        fixture(shields,ShieldHorse,{3.25f,1.37f,2.65f});
        // Patch 725: in the new hall the fletching bench is a real object, the hall's customization bench
        // (furnishHall), so it is solid and can be used. The older hall keeps the picture of one.
        if(!nova) {
            fixture(arrows,FletchingBench,{3.1f,1.47f,2.2f});
            if(inside(arrows))z.m_guildDisplays.back().rotation=turned(2); // into the hall from the south wall
        }
        auto receiver=point(12,5);
        receiver[town.turn?0:1]+=Fixed(.67f);receiver[2]+=Fixed(2.02f);
        fixture(receiver,DispatchCradle,{1.1f,.64f,.48f});
        // Leave the dungeon arch clear. The dispatch bird still has its wall cradle.
        // A timber peg beside the east wall catches the messenger's bird.
        for(int i=10;i<=12;++i) {
            const auto at=point(i,5);if(!inside(at))continue;
            for(int h=1;h<=4;++h)if(i==11 || h==3 || (i==10 && h<3)) {
                const Color color=h==1?stone:h==3?Color(148,106,71):beam;
                w.setBlock(int(at[0]),int(at[1]),base+h,Block(color,BlockBuilding),&z);
            }
        }
    }
    if(nova) {
        dressStreetFront(w,z,town,base,turned(0),west);
        // The front desk inside the east door: the clerk keeps the roll behind this counter. 2.2.9:
        // along the hall north of the door's aisle, its front (model -y) to the south where
        // travellers step up from the aisle; the clerk stands north of it.
        prop(7,3,StaticObjectCounter,3.f,1.f,1.1f,0);
        if(inside(point(7,3))) z.m_objects.back().unused38=FrontDeskCounter;
    }
    const int spots[][2]={{0,0},{4,-4},{-3,-5},{-3,5},{4,4},{0,2},{1,-2},{11,1}};
    // 2.2.9: each desk keeper behind their counter under the loft, the guard by the east door, the
    // scout by the street door; the messenger keeps the street outside the east door.
    const int novaSpots[][2]={{0,0},{-5,south+3},{-1,south+3},{3,south+3},{7,south+3},{8,-1},{3,6},{11,1}};
    for(int role=Warden;role<=Messenger;++role){
        auto p=point(nova?novaSpots[role][0]:spots[role][0],nova?novaSpots[role][1]:spots[role][1]);if(!inside(p))continue;
        auto *s=new Spawn;int level=(std::max)(1,r.level)+int(wollay::landHash(town.key,role,3)%7);
        gear(w,*s,role,level);
        if(w.m_livingGeography) localName(*s,town.cx,town.cy,role,w.m_generationSeed);
        s->hostilityType=HostilityFriendlyNpc;s->position=p;s->spawnRadius=76;
        s->questZone={town.cx,town.cy,Actor|role};s->creatureId=residentId(town.cx,town.cy,role);
        s->m_behavior=new HallRoutine(role,p,town.turn,nova?west:0);z.m_spawns.push_back(s);
    }
    // 2.2.8 (revision 7, the player: the class trainers stood in Alpha halls outside the walls): the
    // organic town builds no native outskirts (House.cpp), and the four class masters keep the
    // adventurers' guild hall instead, at its four quiet corners. Appended after every older spawn.
    // 2.2.9: on the loft, each by the gear of their craft, facing the hall over the rail.
    if(w.m_livingGeography && wollay::organic::active(town) && town.size!=wollay::Village) {
        struct Master { int i,j,classType,race,weapon,material; };
        const Master masters[]={
            {-4,south+3,ClassWarrior,RaceHumanMale,WeaponGreatsword,ItemMaterialIron},
            {0,south+3,ClassRanger,RaceElfFemale,WeaponBow,ItemMaterialWood},
            {4,south+3,ClassMage,RaceHumanFemale,WeaponStaff,ItemMaterialWood},
            {7,south+3,ClassRogue,RaceGoblinMale,WeaponDagger,ItemMaterialIron}};
        for(int k=0;k<4;++k) {
            const auto &m=masters[k];
            auto p=point(m.i,m.j);if(!inside(p))continue;
            p[2]=Fixed(base+9);
            auto *s=new Spawn;
            s->appearance.appearanceFlags=(1<<AppearanceFlagClassMaster);
            s->level=20;s->race=m.race;s->classType=static_cast<unsigned char>(m.classType);
            s->equipment.weaponRight.category=ItemCategoryWeapon;s->equipment.weaponRight.id=static_cast<unsigned char>(m.weapon);
            s->equipment.weaponRight.material=static_cast<unsigned char>(m.material);s->equipment.weaponRight.level=20;
            s->hostilityType=HostilityFriendlyNpc;s->position=p;s->spawnRadius=76;
            s->rotation=town.turn?270.f:0.f; // toward +j, over the rail
            // Bit 52 keeps these apart from the hall's own residents (role 11 is the dispatch raven,
            // 12..15 the clerk and the loiterers).
            s->questZone={town.cx,town.cy,0};s->creatureId=residentId(town.cx,town.cy,11+k)|(1ll<<52);
            auto *look=new SequentialBehavior;
            look->m_behaviors.push_back(new CombatBehavior(20.0f));
            look->m_behaviors.push_back(new LookAtPlayerBehavior);
            WalkPathBehavior *stay=new WalkPathBehavior(2.0f);stay->m_path.push_back(p);
            look->m_behaviors.push_back(stay);
            s->m_behavior=look;z.m_spawns.push_back(s);
        }
    }
    if(!nova)return;
    // 2.2.8: the front-desk clerk and the hall's three adventurers (appended after every older
    // hall spawn, so their slots keep their places). 2.2.9: the clerk behind the front desk; the
    // adventurers spend their day in the hall (PatronRoutine) and start out in its aisle. Towns of
    // trading-village size and up get three more, appended after these (bit 53 keeps their ids
    // apart; they speak as the hall's idlers).
    const int extra[][2]={{7,4},{0,0},{2,0},{4,0},{-1,-4},{1,-4},{3,-4}};
    const int last=town.size==wollay::Village?LastIdler:LastIdler+3;
    for(int slot=Clerk;slot<=last;++slot) {
        const int role=slot<=LastIdler?slot:FirstIdler+(slot-LastIdler-1);
        const auto p=point(extra[slot-Clerk][0],extra[slot-Clerk][1]);if(!inside(p))continue;
        auto *s=new Spawn;
        const unsigned h=wollay::landHash(town.key,slot,41);
        static const int clerkRaces[]={RaceHumanFemale,RaceHumanMale,RaceDwarfFemale,RaceElfFemale};
        static const int roamers[]={RaceElfMale,RaceDwarfMale,RaceHumanMale,RaceOrcMale,RaceHumanFemale,RaceGoblinMale,RaceElfFemale,RaceDwarfFemale};
        static const int classes[]={ClassWarrior,ClassRanger,ClassMage,ClassRogue};
        s->level=(std::max)(1,r.level)+int(h%5);
        s->race=role==Clerk?clerkRaces[h&3]:roamers[(h>>3)&7];
        s->classType=static_cast<unsigned char>(role==Clerk?ClassRogue:classes[(h>>7)&3]);
        fillAppearance(s->race,s->appearance,nullptr);
        w.equip(s,false);
        localName(*s,town.cx,town.cy,slot,w.m_generationSeed);
        s->hostilityType=HostilityFriendlyNpc;s->position=p;s->spawnRadius=76;
        s->questZone={town.cx,town.cy,Actor|role};
        s->creatureId=residentId(town.cx,town.cy,role)|(slot>LastIdler?(1ll<<53):0ll);
        if(role==Clerk)s->m_behavior=new HallRoutine(role,p,town.turn,west);
        else s->m_behavior=new PatronRoutine(role,slot-FirstIdler,town.cx,town.cy,town.turn,base,west,
                                             wollay::landHash(town.key,slot,59));
        z.m_spawns.push_back(s);
    }
}
// 2.2.9: the hall's long tables with their benches (each bench facing its table), two in the main
// room and two more in the west wing, appended after every other object of the zone so no saved
// object index moves (WorldGeneration.cpp). The adventurers sit on these benches through Alpha's
// own seat use (PatronRoutine).
void furnishHall(World &w,Zone &z,const Region::Record &r) {
    if(w.m_layoutSource==LayoutSource::LegacyHost||(!w.m_client&&!w.shownWorld())||r.kind!=Region::Record::SceneryCity)return;
    const auto town=wollay::townPlan(r.seed,int(r.center[0]),int(r.center[1]),r.radius);
    if(!town.compact || !w.m_livingGeography || !wollay::organic::active(town))return;
    const int base=wollay::townPublicFloor(town,int(r.height));
    auto turned=[&](int rr){ return town.turn?(3-rr)&3:rr; };
    auto add=[&](double i,double j,int model,float a,float b,float h,int rr) {
        const auto p=hallSpot(town,i,j,base+1);
        if(int(p[0])/256!=z.m_position[0] || int(p[1])/256!=z.m_position[1])return;
        Zone::Object o;o.type=model;o.position=p;o.rotation=turned(rr);o.size={a,b,h};
        z.m_objects.push_back(o);
    };
    auto table=[&](double i,double j) {
        add(i,j,StaticObjectTable,2.4f,1.4f,1.2f,0);
        add(i,j+1.5,StaticObjectBench,2.f,1.f,1.f,0);   // north of the table, facing it (-j)
        add(i,j-1.5,StaticObjectBench,2.f,1.f,1.f,2);   // south of it, facing it (+j)
    };
    // 2.2.16: the second main-room table stands south of the east aisle, clear of the street door's lane
    // (it was at (3.5,3.6), square in front of the door); PatronRoutine seats 2 and 3 follow it.
    table(-.5,3.6);table(4.5,-4.4);
    if(wollay::guildHallWest(town.size)<=-18){table(-14.5,3.6);table(-14.5,-4.4);}
    // Patch 725 (CustomizationBench.h HallFlag): the loft's fletching bench, where the picture of it stood, is the
    // hall's customization bench: cubes and spirit cubes are set onto a weapon here, and in a market town or larger
    // gear is adapted too, as at the ward forge. It is the hall's last object, after the tables.
    {
        const auto p=hallSpot(town,.5,wollay::guildHallSouth+1.6,base+9);
        if(int(p[0])/256==z.m_position[0] && int(p[1])/256==z.m_position[1]) {
            Zone::Object o;o.type=StaticObjectCustomizationBench;o.position=p;o.rotation=turned(2);
            o.size={3.1f,1.47f,2.2f};
            o.unused38=bench::Tag|bench::HallFlag|(wollay::settlement::tierOf(town)>=wollay::settlement::TownTier?bench::AdaptFlag:0);
            z.m_objects.push_back(o);
        }
    }
}
} }

