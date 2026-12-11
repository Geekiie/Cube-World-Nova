#include "cube/WollayPilgrims.h"
#include "cube/WollayWagonWitness.h"
#include "cube/TravelingCanvas.h"
#include "cube/WollayLegends.h"
#include "cube/WollayLandGeneration.h"
#include "cube/WollayEcology.h"
#include "cube/TravelerIdentity.h"
#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include "cube/Spawn.h"
#include "cube/CreatureIds.h"
#include "cube/RaceIds.h"
#include "cube/ItemIds.h"
#include "cube/SoundIds.h"
#include "cube/Interaction.h"
#include "cube/ServerUpdates.h"
#include "cube/Serializer.h"
#include "cube/BytesIO.h"
#include "cube/CombatBehavior.h"
#include "cube/WalkPathBehavior.h"
#include "cube/OrdinaryRoads.h"
#include "cube/TradingCargo.h"
#include "cube/CustomizationBench.h"   // patch 745: the port smithy's bench
#include <cmath>
#include <cstring>

namespace cube { namespace wollay {
namespace {
using Point=plasma::Vector<3,Fixed>;
using Color=plasma::Vector<3,unsigned char>;
constexpr long long roadID=0x5069000000000000LL;
const char *record="nova/living-world/pilgrim-road/v1";
const char *laborRecord="nova/living-world/pilgrim-handwork/v1";
const char *rivalMetRecord="nova/living-world/pilgrim-rival-met/v1";
bool inZone(const Zone &z,WardPoint q) { return z.m_position[0]==q.u/256 && z.m_position[1]==q.v/256; }
Point at(const CrownPlan &p,WardPoint q) { return {Fixed(q.u)+.5f,Fixed(q.v)+.5f,Fixed(pilgrimFloor(p,q.u,q.v)+1)}; }
bool withinReach(const Point &a,const Point &b,float r) { return plasma::Vector<3,float>(a-b).squaredLength()<=r*r; }
bool readyNow(World &w);
// 2.2.17 (freezes): a road record that cannot be read (or fails its checks) is not taken as an empty road,
// as before; but each spawn of each 20 ms step asked the world file again on the frame. It is asked again
// at most every 5 s.
bool ready(World &w)
{
    if (w.m_journey.loaded) return true;
    static const World *failedWorld=nullptr;
    static unsigned long long failedAt=0;
    const unsigned long long now=GetTickCount64();
    if (failedWorld==&w && now-failedAt<5000) return false;
    if (readyNow(w)) { if (failedWorld==&w) failedWorld=nullptr; return true; }
    if (!w.m_client && w.m_database.isOpen()) { failedWorld=&w; failedAt=now; }
    return false;
}
bool readyNow(World &w)
{
    auto &r=w.m_journey;
    if (r.loaded) return true;
    if (w.m_client || !w.m_database.isOpen()) return false;
    bool found=false; BytesIO b;
    if (!w.m_database.readOptional(record,b,found)) return false;
    RoadMemory next;
    bool migrating=false,withDatedRoad=false,olderCaravan=false;
    if (found) {
        if (b.size()==sizeof(RoadMemoryV1)) {
            b.read(static_cast<RoadMemoryV1*>(&next),sizeof(RoadMemoryV1));
            // A historical name hash alone cannot prove ownership. The survivor can accept another real supper.
            migrating=true;next.recruiter=0; next.recruiterSeal={};
            for (auto &visitor:next.lastVisitor) visitor=0;
        } else if(b.size()==sizeof(RoadMemoryV2)) {
            b.read(static_cast<RoadMemoryV2*>(&next),sizeof(RoadMemoryV2));migrating=true;
        } else if(b.size()==sizeof(RoadMemoryV3)) {
            b.read(static_cast<RoadMemoryV3*>(&next),sizeof(RoadMemoryV3));withDatedRoad=true;
        } else if (b.size()==sizeof(RoadMemoryV4)) {
            b.read(static_cast<RoadMemoryV4*>(&next),sizeof(RoadMemoryV4)); olderCaravan=true;
        } else {
            if (b.size()!=sizeof(next)) return false;
            b.read(&next,sizeof(next));
        }
        if (!validRoadMemory(next)) return false;
    }
    if(!found || migrating || withDatedRoad || olderCaravan) {
        const auto minute=roadMinute(w.m_day,w.m_time);
        if(!found || migrating)dateOldRoad(next,minute);
        // An existing resolved rescue already put Bram at home and supplied counter stock.
        // Preserve it on upgrade without granting a second consignment.
        if (found && next.rescued) {
            next.driverAlreadyHome=1;
            if (next.safe) next.convoyUnloaded=minute;
        }
        if(!olderCaravan && w.m_livingGeography)openCourtWorks(next,crownPlan(w.m_generationSeed,true),w.m_generationSeed,minute);
        // Establish missing dates once. A reload must not keep postponing the first return shipment.
        if(!w.m_database.write(record,reinterpret_cast<const char*>(&next),sizeof(next)))return false;
    }
    BytesIO labor;bool hasLabor=false;
    if(!w.m_database.readOptional(laborRecord,labor,hasLabor))return false;
    if(hasLabor) {
        if(labor.size()!=sizeof(r.handwork))return false;
        std::array<unsigned,2> stored{};labor.read(stored.data(),sizeof(stored));
        if((stored[0]|stored[1])>>30)return false;
        r.handwork=stored;
    } else r.handwork={};
    BytesIO met;bool hasMet=false;
    if(!w.m_database.readOptional(rivalMetRecord,met,hasMet))return false;
    r.rivalMet=-1;
    if(hasMet && met.size()==int(sizeof(r.rivalMet)))met.read(&r.rivalMet,sizeof(r.rivalMet));
    r.memory=next; r.loaded=true;
    return true;
}
bool save(World &w,const RoadMemory &s)
{
    if (!w.m_database.write(record,reinterpret_cast<const char*>(&s),sizeof(s))) return false;
    w.m_journey.memory=s;
    return true;
}
int politicalSeats(const RoadMemory &s)
{
    return (s.town[0].stage==5?1:0)|(s.town[1].stage==5?2:0);
}
std::string courierKey(const Creature &p)
{
    return traveler::key("nova/living-world/pilgrim-courier/",p.m_legacySeal.data());
}
bool readCourier(Database &db,const std::string &key,unsigned &marks)
{
    marks=0;
    if(key.empty())return true;
    BytesIO raw;bool found=false;
    if(!db.readOptional(key,raw,found))return false;
    if(!found)return true;
    if(raw.size()!=sizeof(marks))return false;
    raw.read(&marks,sizeof(marks));
    return (marks&~CourierMask)==0;
}
void sayAccord(World &w,const Creature &p,long long speaker,const Point &place,int message,
              int site,unsigned credit,ServerUpdates &out)
{
    ServerUpdates::ScarPassage speech{};
    speech.player=p.m_id;speech.deepest=speaker;speech.position=place;speech.worldSeed=w.getSeed();
    speech.reply=message;speech.move=site;speech.layer=politicalSeats(w.m_journey.memory);
    speech.discoveries=credit;out.scarPassages.push_back(speech);
}
bool exchange(World &w,Zone &z,const RoadMemory &s,std::vector<Zone::ZoneItem> items,ServerUpdates &out,
              const std::string &courier={},unsigned mark=0)
{
    BytesIO ledger,zone;
    ledger.write(&s,sizeof(s));
    const std::string key="zone"+std::to_string(z.m_position[0])+"_"+std::to_string(z.m_position[1]);
    items.swap(z.m_items);
    bool written=false;
    try {
        Serializer(&zone).saveZone(&z);
        auto &db=w.m_database;
        if(!mark || courier.empty())written=db.writePair(record,ledger,key,zone);
        else written=db.writeAtomically([&] {
            unsigned previous;
            if(!readCourier(db,courier,previous) || (previous&mark))return false;
            const unsigned next=previous|mark;
            return db.write(record,ledger) && db.write(key,zone) &&
                   db.write(courier,reinterpret_cast<const char*>(&next),sizeof(next));
        });
    } catch(...) {items.swap(z.m_items);throw;}
    if(!written) {items.swap(z.m_items);return false;}
    w.m_journey.memory=s; z.m_modified=true;
    out.items.emplace_back(z);
    return true;
}
int64_t now(const World &w) { return roadMinute(w.m_day,w.m_time); }
WardPoint routeTarget(const CrownPlan &p,int role,int64_t minute,const RoadMemory &s)
{
    int k=siteU(p,0);
    if (role==LostDriver || role==FreightHorse) {
        const auto stop=convoyRoute(s,minute,role==FreightHorse);
        return crownWorld(p,k+stop.u,stop.v);
    }
    if (role==Bandit) return crownWorld(p,k+525,14);
    if (role==WestBuilder || role==EastBuilder) {
        int site=role-WestBuilder;
        const auto &town=s.town[site];
        auto work=builderWorkplace(town.stage,constructionPhase(town,minute,s.works[site].duration),site!=0);
        return townPos(p,site,work.u,work.v);
    }
    if(role==RivalBlade && eddaFell(s.rival)) {
        const int turn=int(minute%28);
        return crownWorld(p,k+517+(turn<=14?turn:28-turn),30);
    }
    // The travelling company keeps a sparse seeded calendar (see onRoadCycle).
    minute=roadClock(p.key,role,minute,s);
    if (role==RivalBlade || role==RivalMedic) {
        auto stop=rivalRoute(minute,role);
        return crownWorld(p,k+stop.u,stop.v);
    }
    auto stop=local::wagonLeg(minute,role==WagonHost?-2:2,role==WagonHost?45:0);
    if(role==WagonHost && stop.v>8) {
        // The turning bays are at the outside edge of each council yard. The
        // host rolls off the shared freight approach before putting the awning out.
        const int progress=stop.v-8;
        const int flank=(stop.u==0?-1:1)*(3+int((p.key>>10)&1));
        stop.u+=flank*progress/26;stop.v=8+18*progress/26;
    }
    return crownWorld(p,k+stop.u,stop.v);
}
Point pilgrimPosition(const CrownPlan &p,int role,int64_t minute,const RoadMemory &s)
{
    auto q=routeTarget(p,role,minute,s);
    auto position=at(p,q);
    if (role==RivalBlade || role==RivalMedic) {
        const auto local=crownLocal(p,q.u,q.v);
        if (culvertWidth(local.v)) position[2]-=Fixed(culvertDepth(local.v));
    }
    return position;
}
int roleFlags(const RoadMemory &s,int role)
{
    const int basic=(s.rescued?1:0)|(s.safe?2:0)|(s.stock?4:0)|((s.visits&(1<<role))?8:0);
    if(role==LostDriver || role==FreightHorse || role==WagonHost || role==GlassTrader)
        return basic|(s.convoyBottles?64:0)|(s.convoyUnloaded>=0?128:0);
    return basic|(s.rival<<4);
}
void dressFallenBlade(Creature::Appearance &look,Equipment &kit) {
    // The cracked blade and charcoal hair identify the culvert claimant
    // before she closes to the native Warrior's greatsword range.
    look.hairColor={87,72,105};
    auto &blade=kit.weaponRight;
    blade.category=ItemCategoryWeapon;blade.id=WeaponGreatsword;blade.material=ItemMaterialObsidian;
    blade.level=2;blade.rarity=ItemRarityGreen;blade.modifier=0;
    kit.weaponLeft=Item();
    kit.shoulder.category=ItemCategoryShoulder;kit.shoulder.material=ItemMaterialObsidian;kit.shoulder.level=2;
}
int wagonSubject(const Creature &actor)
{
    if (actor.m_entityData.hp<=0) return roadwitness::NoSubject;
    const int kind=legends::kind(actor);
    if(kind==legends::Whale)return roadwitness::NoSubject;
    if(kind>=0 && kind<legends::Count)return roadwitness::SkyWhale+kind;
    if(actor.m_id==roadID+Bandit)return roadwitness::RedAxle;
    if(actor.m_id==roadID+RivalBlade)return roadwitness::VioletBlade;
    if(actor.m_id==roadID+LostDriver)return roadwitness::CartDriver;
    return roadwitness::NoSubject;
}
roadwitness::Sight seenFromWagon(World &world,const Creature &trader,const CrownPlan &plan,std::int64_t minute)
{
    auto eye=trader.m_entityData.position;
    eye[2]+=Fixed(1.7f);
    roadwitness::Sight best;
    float nearest=0;
    long long nearestId=0;
    for(const auto &entry:world.m_creatures) {
        const Creature *actor=entry.second;
        if(!actor || actor==&trader)continue;
        const int subject=wagonSubject(*actor),priority=roadwitness::importance(subject);
        if(!priority || priority<roadwitness::importance(best.subject))continue;
        auto seen=actor->m_entityData.position;
        seen[2]+=Fixed(subject==roadwitness::WalkingHill || subject==roadwitness::MovingCastle?4.f:1.4f);
        const float radius=subject<=roadwitness::SoundingCoil?68.f:42.f;
        const float distance=plasma::Vector<3,float>(seen-eye).squaredLength();
        if(distance>radius*radius || (priority==roadwitness::importance(best.subject) &&
           (distance>nearest || (distance==nearest && actor->m_id>=nearestId))))continue;
        if(!world.zone(int(seen[0])/256,int(seen[1])/256) || !world.inRange(eye,seen,true,radius))continue;
        const auto where=crownLocal(plan,int(seen[0]),int(seen[1]));
        best={minute,subject,roadwitness::reachAt(where.u-siteU(plan,0))};
        nearest=distance;nearestId=actor->m_id;
    }
    return best;
}
class RoadWalk final : public Behavior {
public:
    explicit RoadWalk(int r):role(r),fight(30.f) {}
    void greet(long long visitor) { service.greet(visitor); }
    Behavior *clone() override { return new RoadWalk(role); }
    bool Update(Creature *c,World *w,int ms,ServerUpdates *out) override {
        if (!ready(*w)) return true;
        auto &s=w->m_journey.memory; auto &e=c->m_entityData;
        auto p=crownPlan(w->m_generationSeed,w->m_livingGeography);
        e.questZone[0]=role==FreightHorse?0:int(s.lastVisitor[role]);
        e.questZone[2]=PilgrimTag|(roleFlags(s,role)<<8)|role;
        if(role==WagonHost || role==GlassTrader) {
            watchRoad(*w,*c,p);
            const auto *guest=service.customer?w->creatureByID(service.customer):nullptr;
            const bool nearby=guest && guest->m_entityData.hp>0 && !c->m_opponentId &&
                withinReach(e.position,guest->m_entityData.position,7);
            const bool customer=service.wait(ms,nearby);
            if(role==WagonHost) {
                const auto minute=now(*w);
                // Waiting at the west bay, the inn keeps its awning out all day.
                const bool inBay=(!travelling(p.key,role,minute,s) || roadLeg(minute,role).port>=0) &&
                    withinReach(e.position,at(p,routeTarget(p,role,minute,s)),2.35f);
                const bool packing=tendCarriage(*c,ms,customer || inBay,*out);
                if(packing && !customer) {
                    c->clearPath();e.acceleration[0]=e.acceleration[1]=e.velocity[0]=e.velocity[1]=0.f;
                    return true;
                }
            }
            if(customer) {
                c->clearPath();
                e.acceleration[0]=e.acceleration[1]=0;
                e.velocity[0]=e.velocity[1]=0;
                const auto delta=guest->m_entityData.position-e.position;
                if(delta[0]!=Fixed(0) || delta[1]!=Fixed(0))
                    e.rotation[2]=float(std::atan2(double(-delta[0]),double(delta[1]))*57.2957795);
                return true;
            }
        }
        bool rival=role==RivalBlade || role==RivalMedic;
        if (role==RivalBlade && eddaFell(s.rival)) {
            if(e.hostilityType!=HostilityEnemy) {
                dressFallenBlade(e.appearance,e.equipment);
                e.hostilityType=HostilityEnemy;
                ServerUpdates::SoundPacket crack;crack.position=e.position;crack.sound=SoundMagic02;crack.pitch=.61f;crack.volume=.44f;
                out->sounds.push_back(crack);
            }
        }
        if (rival || role==Bandit) {
            if (rival && e.hostilityType!=HostilityEnemy) {
                auto *foe=w->creatureByID(roadID+Bandit);
                if (foe && foe->m_entityData.hp>0 && withinReach(e.position,foe->m_entityData.position,28)) {
                    c->m_aggro[foe->m_id]=2.f; foe->m_aggro[c->m_id]=2.f;
                }
            }
            if (fight.Update(c,w,ms,out)) return true;
        }
        if ((timer+=ms)<220) return true;
        const int workStep=(std::min)(timer,350);
        timer=0;
        auto minute=now(*w);
        auto goal=pilgrimPosition(p,role,minute+1,s);
        if (role==LostDriver || role==FreightHorse) {
            const auto pad=townPos(p,0,4,-6);
            if (role==LostDriver) {
                const auto *horse=w->creatureByID(roadID+FreightHorse);
                const auto horsePad=townPos(p,0,8,-9);
                // 2.2.17 (the player: "the npc holding the cart just stands still"): the driver waited at the
                // pad for the horse to stand on its own pad, with no limit; a horse that could not
                // reach it left him standing loaded there for good. After a minute he unloads anyway.
                const bool atPad=withinReach(e.position,at(p,pad),2.75f);
                padWaitMs=atPad?padWaitMs+workStep:0;
                const bool arrived=horse && horse->m_entityData.hp>0 && atPad &&
                    (withinReach(horse->m_entityData.position,at(p,horsePad),3.25f) || padWaitMs>60000);
                const bool waiting=s.convoyUnloaded<0 && convoyReleased(s) && minute-convoyDeparture(s)>=ConvoyMinutes;
                if (!arrived || !waiting) unloadingMs=0;
                else {
                    unloadingMs=(std::min)(ConvoyWorkMs,unloadingMs+workStep);
                    c->clearPath();
                    e.acceleration[0]=e.acceleration[1]=e.velocity[0]=e.velocity[1]=0;
                    const auto delta=horse->m_entityData.position-e.position;
                    e.rotation[2]=float(std::atan2(double(-delta[0]),double(delta[1]))*57.2957795);
                    e.questZone[1]=ConvoyHandling|(unloadingMs*8/ConvoyWorkMs);
                    if(unloadingMs<ConvoyWorkMs)return true;
                    auto settled=s;
                    if(unloadRescuedConvoy(settled,minute) && save(*w,settled)) {
                        ServerUpdates::SoundPacket unload; unload.position=e.position; unload.sound=SoundDrop;
                        unload.volume=.7f; unload.pitch=.78f; out->sounds.push_back(unload);
                    }
                }
                e.questZone[1]=p.cy;
            }
            const auto here=crownLocal(p,int(e.position[0]),int(e.position[1]));
            const auto dest=crownLocal(p,int(goal[0]),int(goal[1]));
            const int turn=siteU(p,0)+(role==FreightHorse?4:0);
            if (here.u>turn+4 && dest.v>9) goal=at(p,crownWorld(p,turn,role==FreightHorse?5:6));
            else if (here.v<27 && dest.v>29 && std::abs(here.u-turn)>2)
                goal=at(p,crownWorld(p,turn,(std::max)(6,here.v)));
            if (role==FreightHorse && s.convoyUnloaded<0) {
                const auto *driver=w->creatureByID(roadID+LostDriver);
                if(driver && !withinReach(e.position,driver->m_entityData.position,11))
                    goal=driver->m_entityData.position;
            }
        }
        if (role==RivalMedic && pellJoined(s.rival) && s.recruiterSeal!=traveler::Seal{}) {
            auto *current=w->creatureByID(e.ownerId);
            if(!current || current->m_legacySeal!=s.recruiterSeal)e.ownerId=0;
            if(!e.ownerId) for(const auto &entry:w->m_creatures) {
                auto *person=entry.second;
                if(person && person->m_entityData.hostilityType==HostilityPlayer && person->m_legacySeal==s.recruiterSeal) {
                    e.ownerId=person->m_id; break;
                }
            }
            auto *leader=w->creatureByID(e.ownerId);
            if (leader && leader->m_entityData.hp>0) { goal=leader->m_entityData.position; goal[0]+=Fixed(2); }
        }
        if (role==GlassTrader && withinReach(e.position,at(p,routeTarget(p,role,minute,s)),4)) {
            RoadMemory next=s;
            if (moorTrader(next,scheduledLeg(p.key,role,minute,s),minute)) save(*w,next);
        }
        if (role==WestBuilder || role==EastBuilder) {
            const int site=role-WestBuilder;
            workJoint(*w,*c,*out,p,s.town[site],site,minute,goal);
            walkWorkyard(*w,*c,p,site,goal);
            return true;
        }
        // 2.2.17 (the player: the cart holder "just stands still. They dont do anything"): a trader resting
        // at the west call between journeys sits down by the cart, and gets up for a traveler who
        // comes near. Walking on, they stand.
        const bool resting=(role==GlassTrader || role==WagonHost) && !travelling(p.key,role,minute,s);
        if (withinReach(e.position,goal,1.5f)) {
            c->clearPath(); e.acceleration={0,0,0};
            if(resting) e.currentAbility=WalkPathBehavior::unseen(w,e.position,6.f)?AbilitySit:AbilityNone;
            return true;
        }
        if(e.currentAbility==AbilitySit) e.currentAbility=AbilityNone;
        auto delta=plasma::Vector<3,float>(goal-e.position);
        float range=delta.length(); if (range>18.f) goal=e.position+Point(delta*(18.f/range));
        // 2.2.17: a stretch of road the walk gave up on (WalkPathBehavior: no headway) is passed by
        // a set-down when nobody is near to see it; watched, the traveler rests by the road until the
        // refusal lapses and then tries again, instead of standing facing the obstacle.
        if (int(c->m_walkBlockedUntil-unsigned(w->getClock()))>0 && c->m_walkGiveUps>0) {
            if (WalkPathBehavior::unseen(w,goal,32.f)) {
                e.position=goal; e.velocity={0,0,0}; c->clearPath(); c->m_walkBlockedUntil=unsigned(w->getClock());
            } else {
                c->clearPath(); e.acceleration={0,0,0};
                if (role!=FreightHorse) e.currentAbility=AbilitySit;
                return true;
            }
        }
        WalkPathBehavior walk(1.25f); walk.m_timer=0; walk.m_path.push_back(goal); walk.Update(c,w,220,out);
        return true;
    }
private:
    void walkWorkyard(World &w,Creature &builder,const CrownPlan &p,int site,const Point &goal) {
        auto &e=builder.m_entityData;
        Point feet=e.position;feet[2]-=Fixed(.5f*e.appearance.size[2]);
        const auto origin=townPos(p,site,0,0);
        const int grade=pilgrimFloor(p,origin.u,origin.v);
        const auto here=crownLocal(p,int(e.position[0]),int(e.position[1]));
        const auto destination=crownLocal(p,int(goal[0]),int(goal[1]));
        const WardPoint target{destination.u-siteU(p,site),destination.v-40};
        const YardStep start{here.u-siteU(p,site),here.v-40,int(feet[2]+Fixed(.12f))-grade-1};
        const auto stopped=[&]{e.acceleration={0,0,0};};
        if(withinReach(feet,goal,.58f)) {stopped();workRoute.clear();return;}
        const bool changed=target.u!=lastWork.u || target.v!=lastWork.v;
        if(changed || workRoute.empty() || stalled>=14) {
            if(!changed && retry>0) {--retry;stopped();return;}
            auto *zone=w.zone(origin.u/256,origin.v/256);
            if(!zone) {stopped();return;}
            auto occupied=[&](int x,int y,int h) {
                auto q=townPos(p,site,x,y);
                return w.getBlock(q.u,q.v,grade+h,zone).isSolid();
            };
            workRoute=yardWalk(start,target,occupied);
            builder.clearPath();lastWork=target;workIndex=0;stalled=0;retry=workRoute.empty()?8:0;
            lastPosition=e.position;
            if(workRoute.empty()) {
                // Already in the right tile; finish centering on the joint.
                if(start.u!=target.u || start.v!=target.v || start.h) {stopped();return;}
                workRoute.push_back(start);
            }
        }
        auto point=[&](size_t n) {
            const auto &step=workRoute[n];auto q=townPos(p,site,step.u,step.v);
            return Point{Fixed(q.u)+.5f,Fixed(q.v)+.5f,Fixed(grade+step.h+1)};
        };
        while(workIndex+1<workRoute.size() && withinReach(feet,point(workIndex),.58f))++workIndex;
        // Only skip points on one completely clear straight run. Turn at the
        // middle of the preceding tile rather than cutting a solid corner.
        while(workIndex+1<workRoute.size()) {
            const auto thisPoint=point(workIndex),next=point(workIndex+1);
            if(int(next[2])!=int(thisPoint[2]) || !withinReach(feet,next,4.f))break;
            bool straight=(int(thisPoint[0])==int(next[0]) && std::abs(float(e.position[0]-thisPoint[0]))<.24f) ||
                          (int(thisPoint[1])==int(next[1]) && std::abs(float(e.position[1]-thisPoint[1]))<.24f);
            if(!straight)break;
            ++workIndex;
        }
        auto direction=plasma::Vector<3,float>(point(workIndex)-e.position);
        direction[2]=0;
        direction*=8.f;
        if(direction.squaredLength()>100.f) {direction.normalize();direction*=10.f;}
        e.binaryToggles.fastMovement=0;e.acceleration=direction;
        stalled=withinReach(e.position,lastPosition,.04f)?stalled+1:0;lastPosition=e.position;
    }
    std::vector<YardStep> workRoute;
    WardPoint lastWork{-1000,-1000};
    size_t workIndex=0;
    Point lastPosition{};
    int stalled=0,retry=0;
    void workJoint(World &w,Creature &builder,ServerUpdates &out,const CrownPlan &p,
                   const RoadTown &town,int site,int64_t minute,Point &goal) {
        auto &e=builder.m_entityData;
        e.questZone[1]=0;
        const int phase=constructionPhase(town,minute,w.m_journey.memory.works[site].duration);
        if(!phase || town.stage>=5)return;
        const auto &station=buildingStation(town.stage,phase,site!=0);
        const auto feet=townPos(p,site,station.feet.u,station.feet.v);
        goal=at(p,feet);
        if(!station.height || !withinReach(e.position,goal,1.55f))return;
        const int shift=masonryShift(town.stage,phase);
        const unsigned count=(w.m_journey.handwork[site]>>shift)&3u;
        const auto &course=masonryCourse(site,town.stage,phase);
        const bool setting=count<unsigned(course.count);
        const MasonryBlock target=setting?course.blocks[count]:MasonryBlock{station.face.u,station.face.v,station.height};
        const auto joint=townPos(p,site,target.u,target.v);
        const int h=pilgrimFloor(p,joint.u,joint.v)+target.h;
        auto *zone=w.zone(joint.u/256,joint.v/256);
        if(!zone || zone->m_roadSite!=site || (zone->m_roadView&7)!=town.stage || ((zone->m_roadView>>6)&3)!=phase)return;
        const auto &block=w.getBlock(joint.u,joint.v,h,zone);
        if(setting) {
            const bool replacing=completedPortVoxel(town.stage,false,target.u,target.v,target.h,site!=0)!=BuildMat::Air;
            if(block.blockType()!=(replacing?BlockBuilding:BlockAir) || !(zone->m_roadView&MasonryView) ||
               ((zone->m_roadView>>8)&3)!=int(count))return;
        } else if(block.blockType()!=BlockBuilding)return;
        const auto material=setting?plannedPortVoxel(zone->m_roadView,false,target.u,target.v,target.h,site!=0):station.material;
        const bool stone=material==BuildMat::Stone || material==BuildMat::Iron;
        auto &tool=e.equipment.weaponRight;
        tool.category=ItemCategoryWeapon;tool.id=stone?WeaponIronPickaxe:WeaponMace;
        tool.material=stone?ItemMaterialIron:ItemMaterialWood;tool.level=1;
        const int dx=joint.u-feet.u,dy=joint.v-feet.v;
        e.rotation[2]=float(std::atan2(double(-dx),double(dy))*57.2957795);
        const auto elapsed=static_cast<unsigned long long>(static_cast<unsigned>(w.m_clock))+site*440u;
        const auto period=elapsed/1540;
        const int pose=strokeAt(elapsed);
        e.questZone[1]=BuilderCue|pose;
        if(pose!=StrikeJoint || period==lastHammer)return;

        lastHammer=period;
        if(setting) {
            auto placed=w.m_journey.handwork;
            placed[site]+=1u<<shift;
            if(!w.m_database.write(laborRecord,reinterpret_cast<const char*>(placed.data()),sizeof(placed)))return;
            w.m_journey.handwork=placed;
        }
        const Point impact{Fixed(joint.u+.5-dx*.49),Fixed(joint.v+.5-dy*.49),Fixed(h+.45)};
        ServerUpdates::SoundPacket tap;tap.sound=SoundCraft;tap.position=impact;
        tap.volume=stone?.34f:.27f;tap.pitch=stone?1.12f:.85f;out.sounds.push_back(tap);
        ServerUpdates::ParticlePacket chips;chips.position=impact;chips.type=ParticleLitCube;
        chips.acceleration={-.65f*dx,-.65f*dy,1.45f};
        chips.color=setting?(stone?plasma::Vector<4,float>(.60f,.58f,.53f,.92f):plasma::Vector<4,float>(.48f,.34f,.21f,.92f)):
            plasma::Vector<4,float>(block.color[0]/255.f,block.color[1]/255.f,block.color[2]/255.f,.92f);
        chips.size=stone?.08f:.11f;chips.spread=.7f;chips.count=stone?4:3;
        out.particles.push_back(chips);
    }
    bool tendCarriage(Creature &keeper,int ms,bool serve,ServerUpdates &out)
    {
        auto &e=keeper.m_entityData;
        // The two bytes used by the player's building controls are available
        // to this civilian. They already travel in full and delta actor packets.
        // Looking at a customer must never swing the entire vehicle around them.
        if(!hasWheelPosition) {
            cartAngle=e.rotation[2];wheelPosition=e.position;hasWheelPosition=true;
        }
        const auto traveled=plasma::Vector<3,float>(e.position-wheelPosition);
        wheelPosition=e.position;
        const float distance=std::hypot(traveled[0],traveled[1]);
        if(distance>.001f && distance<5.f) {
            const float target=std::atan2(-traveled[0],traveled[1])*57.2957795f;
            const float arc=std::remainder(target-cartAngle,360.f);
            const float limit=(std::min)(24.f,ms*.10f);
            cartAngle=std::remainder(cartAngle+std::clamp(arc,-limit,limit),360.f);
            rimAngle=std::fmod(rimAngle+distance/canvas::WheelRadius*57.2957795f,360.f);
        }
        const float was=cloth;
        cloth=std::clamp(cloth+(serve?1.f:-1.f)*ms/1140.f,0.f,1.f);
        if((was>0.f && cloth==0.f) || (was<1.f && cloth==1.f)) {
            ServerUpdates::SoundPacket latch;latch.sound=canvas::CleatSound;latch.position=e.position;
            latch.pitch=serve?1.f:.85f;latch.volume=.27f;out.sounds.push_back(latch);
        }
        e.buildingModel=canvas::headingByte(cartAngle);
        e.interactionState=static_cast<unsigned char>((int(std::lround(cloth*7))<<5)|
            (int(std::lround(rimAngle*(32.f/360.f)))&31));
        return !serve && cloth>0.f;
    }
    void watchRoad(World &world,Creature &trader,const CrownPlan &plan)
    {
        const auto minute=now(world);
        const char *key=role==WagonHost?"nova/living-world/wagon-sighting/una-v1":"nova/living-world/wagon-sighting/lio-v1";
        if(!readSight) {
            BytesIO raw;bool found=false;
            if(!world.m_database.readOptional(key,raw,found))return;
            if(found && raw.size()==sizeof(sight)) {
                roadwitness::Sight saved;raw.read(&saved,sizeof(saved));
                if(roadwitness::valid(saved))sight=saved;
            }
            readSight=true;
        }
        if(scanMinute<0 || minute<scanMinute || minute-scanMinute>=4) {
            scanMinute=minute;
            const auto actual=seenFromWagon(world,trader,plan,minute);
            if(roadwitness::remember(sight,actual) &&
               world.m_database.write(key,reinterpret_cast<const char*>(&actual),sizeof(actual)))sight=actual;
        }
        trader.m_entityData.questZone[1]=roadwitness::tell(sight,minute);
    }
    roadwitness::Sight sight;
    std::int64_t scanMinute=-1;
    bool readSight=false;
    WagonService service;
    Point wheelPosition{0,0,0};
    float cartAngle=0.f,rimAngle=0.f,cloth=0.f;
    bool hasWheelPosition=false;
    int role,timer=0,unloadingMs=0,padWaitMs=0;
    unsigned long long lastHammer=~0ull;
    CombatBehavior fight;
};
void actor(Zone &z,const CrownPlan &p,int role,WardPoint home)
{
    auto *s=new Spawn;
    const char *names[]={"","Lio Glassfoot","Una Rollaway","Edda Flint","Pell Moss","Bram Vale","Red Axle","Nell Timber","Sori Slate","Sorrel"};
    int races[]={0,RaceElfMale,RaceDwarfFemale,RaceHumanFemale,RaceElfMale,RaceHumanMale,RaceOrcMale,RaceHumanFemale,RaceDwarfMale,RaceHorse};
    int jobs[]={0,ClassNone,ClassNone,ClassWarrior,ClassMage,ClassNone,ClassRogue,ClassNone,ClassNone,ClassNone};
    s->creatureId=roadID+role; s->questZone={p.cx,p.cy,PilgrimTag|role}; s->position=at(p,home);
    s->hostilityType=role==Bandit?HostilityEnemy:HostilityFriendlyNpc;
    s->classType=static_cast<unsigned char>(jobs[role]); s->race=races[role]; s->level=role==Bandit?3:2;
    s->rarity=role==RivalBlade?1:0; s->spawnRadius=105; s->setName(names[role]);
    s->m_behavior=new RoadWalk(role); z.m_spawns.push_back(s);
}
struct PortTrade {
    const char *name[2]; int race[2]; int x,y,dx,dy;
};
const PortTrade trades[]={
    {{"Ivo Cartwright","Mera Wayfarer"},{RaceHumanMale,RaceElfFemale},5,-11,3,0},
    {{"Mae Oatbaker","Ona Brothmaker"},{RaceDwarfFemale,RaceHumanFemale},-11,-2,2,2},
    {{"Uri Reedfactor","Nel Glasscutter"},{RaceElfMale,RaceDwarfMale},12,3,2,0},
    {{"Dara Axesmith","Rin Ironhand"},{RaceDwarfFemale,RaceHumanMale},58,12,1,2},
    {{"Toma Ledgerman","Ada Tallyhand"},{RaceHumanMale,RaceElfFemale},36,32,2,2},
    {{"Evin Roadreeve","Mira Highroad"},{RaceElfMale,RaceHumanFemale},58,56,2,2}
};
struct PortShift { int x,y,pose; };
PortShift portShift(int site,int job,int day,int hour) {
    const auto &t=trades[job];
    int x=t.x,y=t.y;
    if(job==5 && site) { x=8;y=49; }
    if(job==1 && bakehouseHeat(hour))return {bakehouseFlue.u,bakehouseFlue.v-2,AbilityNone};
    if(hour<6 || hour>=20)return {x+t.dx,y+t.dy,job==0?AbilitySit:AbilitySleep};
    const bool stocking=(hour+job+day)%6<2;
    return {x+(stocking?t.dx:0),y+(stocking?t.dy:0),AbilityNone};
}
class PortWork final : public Behavior {
public:
    PortWork(int s,int j):site(s),job(j){}
    Behavior *clone() override { return new PortWork(site,job); }
    bool Update(Creature *c,World *w,int ms,ServerUpdates *out) override {
        if((timer+=ms)<380)return true;
        const int step=timer;timer=0;
        auto &e=c->m_entityData;
        const int hour=w->m_time/World::MillisecondsPerHour;
        const auto shift=portShift(site,job,w->m_day,hour);
        const auto plan=crownPlan(w->m_generationSeed,w->m_livingGeography);
        const auto dest=at(plan,townPos(plan,site,shift.x,shift.y));
        const bool baking=job==1 && bakehouseHeat(hour);
        e.questZone[1]&=~TendingPortOven;
        Point feet=e.position;feet[2]-=Fixed(.5f*e.appearance.size[2]);
        if(!(baking?withinReach(feet,dest,.9f):withinReach(e.position,dest,1.65f))) {
            e.classType=ClassNone;
            if(e.currentAbility==AbilitySit || e.currentAbility==AbilitySleep)e.currentAbility=AbilityNone;
            WalkPathBehavior walk(baking?.76f:1.12f);walk.m_timer=0;walk.m_path.push_back(dest);walk.Update(c,w,step,out);
        } else {
            e.classType=portCounterHours(job,hour)?ClassItemVendor:ClassNone;
            c->clearPath();e.acceleration={0,0,0};
            if(baking && !c->m_opponentId && e.currentAbility!=AbilitySleep) {
                const auto mouth=at(plan,townPos(plan,site,bakehouseFlue.u,bakehouseFlue.v));
                const auto delta=mouth-e.position;
                e.rotation[2]=float(std::atan2(double(-delta[0]),double(delta[1]))*57.2957795);
                e.questZone[1]|=TendingPortOven;
            }
            if(e.currentAbility!=shift.pose) {
                e.currentAbility=static_cast<unsigned char>(shift.pose);e.timeSinceAbility=0;
            }
        }
        return true;
    }
private:
    int site,job,timer=0;
};
void holdPortTrades(World &w,Zone &z,int site,int stage,const RoadMemory &s,ServerUpdates &out) {
    if(z.m_roadWatch==w.m_clock/1400)return;
    z.m_roadWatch=w.m_clock/1400;
    const auto p=crownPlan(w.m_generationSeed,w.m_livingGeography);
    const auto origin=townPos(p,site,0,0);const auto *field=w.getField(origin.u,origin.v,&z);
    int facts=stage|(site<<3)|(s.convoyUnloaded>=0?16:0)|(field && field->humidity>.6f?32:0)|(field && field->temperature>.6f && field->humidity<.4f?64:0) |
              (s.works[site].craft<<7) | (s.works[site].finished<<10);
    for(int i=0;i<=stage;++i) {
        const long long id=roadID+0x100+site*16+i;
        if(auto *worker=w.creatureByID(id)) {
            worker->m_entityData.questZone[1]=facts|(worker->m_entityData.questZone[1]&TendingPortOven);
            continue;
        }
        const auto shift=portShift(site,i,w.m_day,w.m_time/World::MillisecondsPerHour);
        const Point position=at(p,townPos(p,site,shift.x,shift.y));
        bool nearby=false;
        for(const auto &entry:w.m_creatures) {
            auto *visitor=entry.second;
            if(visitor && visitor->m_entityData.hostilityType==HostilityPlayer && withinReach(visitor->m_entityData.position,position,115)) {nearby=true;break;}
        }
        if(!nearby)continue;
        auto *worker=new Creature(id);
        auto &e=worker->m_entityData;const auto &trade=trades[i];
        e.position=position;e.origin=position;e.race=trade.race[site];e.level=1+i;
        e.classType=portCounterHours(i,w.m_time/World::MillisecondsPerHour)?ClassItemVendor:ClassNone;
        e.currentAbility=static_cast<unsigned char>(shift.pose);e.hostilityType=HostilityFriendlyNpc;
        e.questZone={site,facts,PortResidentTag|i};
        fillAppearance(e.race,e.appearance,nullptr);e.hp=worker->maxHP();
        std::strncpy(e.name,trade.name[site],sizeof(e.name)-1);e.name[sizeof(e.name)-1]=0;
        worker->m_behavior=new PortWork(site,i);worker->m_despawnDistance=140.f;
        stockPortCounter(*worker,w.m_day);w.m_creatures.emplace(id,worker);
    }
    // Camp coals and the later masonry ovens live in the exact physical footprint.
    const int phase=z.m_roadWatch;
    if(phase%3==0) {
        const auto *baker=stage>=1?w.creatureByID(roadID+0x100+site*16+1):nullptr;
        const bool oven=baker && (baker->m_entityData.questZone[1]&TendingPortOven) && phase%2==0;
        // The fire's iron crossbar and suspended pot occupy the middle. The smoke
        // comes from the side embers or from the draft of an attended bakehouse.
        const auto q=townPos(p,site,oven?bakehouseFlue.u:-12,oven?bakehouseFlue.v:-11);
        ServerUpdates::ParticlePacket smoke;
        smoke.position={Fixed(q.u)+.5f,Fixed(q.v)+.5f,Fixed(pilgrimFloor(p,q.u,q.v)+(oven?bakehouseRim+1:2))};
        const auto flow=ecology::prevailing(w.m_generationSeed,q.u,q.v);
        const float gust=ecology::wind(w.m_generationSeed,q.u,q.v,w.m_clock);
        smoke.acceleration={flow.x*gust*.48f,flow.y*gust*.48f,oven?1.65f:1.05f};smoke.type=ParticleLeaf;
        smoke.color={.53f,.53f,.49f,.34f};smoke.size=.14f;smoke.spread=.24f;smoke.count=2;
        out.particles.push_back(smoke);
    }
}

#include "AccordSupper.inl"

void office(Zone &z,const CrownPlan &p,int site,int role,WardPoint q,int type)
{
    if (!inZone(z,q)) return;
    Zone::Object o; o.position=at(p,q); o.type=type; o.rotation=0; o.size={2.f,2.f,2.f};
    o.occupantId=0; o.unused38=RoadOfficeTag|(site<<8)|role;
    if (role==Wayhouse)z.m_accordBench=int(z.m_objects.size());
    if (site==0 && role==Supply) z.m_medicineBay=int(z.m_objects.size());
    if (role==Council || role==CargoCache) { z.m_roadSite=role==Council?site:2; z.m_roadMarker=int(z.m_objects.size()); }
    z.m_objects.push_back(o);
}
// Patch 745 (the player, 2026-12-11, asked whether the pilgrim port's smithy should get the weapon customizer station as
// the other forges did in patch 744: "Yes to both"): the port smithy (portHouse at 58,17, half 8 x 7, its door in
// the y=10 wall) keeps a customization bench front left, against the side wall beside the door: port (52,13), as
// drawn x 51.2..53.8, y 12.8..14.2, clear of the door aisle (x 56..60), the smith's two stands (58,12 and 59,14),
// the rear iron rack (y 22) and the stone block row (x 64). Cubes and spirits only, as a road smithy's.
// The smithy is raised at stage 3, so the bench waits out of sight under the ground until then (townView sets
// its height on both peers; the stage is the only thing that moves it). It is a new fixture among the zone's
// saved ones, so it takes no saved slot (TownFixtureSlots): a zone saved before it still reads slot for slot.
constexpr int PortBenchX=52,PortBenchY=13,PortBenchSunk=48;
void portBench(Zone &z,const CrownPlan &p,int site)
{
    const auto q=townPos(p,site,PortBenchX,PortBenchY);
    if (!inZone(z,q)) return;
    Zone::Object o; o.position=at(p,q); o.position[2]-=Fixed(PortBenchSunk);
    o.type=StaticObjectCustomizationBench; o.rotation=(1+(p.ux>0?0:p.uy>0?1:p.ux<0?2:3))&3;
    o.size={1.8f,1.8f,1.2f}; o.occupantId=0; o.unused38=::cube::bench::Tag;
    z.m_shopSlots.moved(int(z.m_objects.size()),false,true);
    z.m_objects.push_back(o);
}
void settlePortBench(Zone &z,const CrownPlan &p,int site,int stage)
{
    const auto q=townPos(p,site,PortBenchX,PortBenchY);
    if (!inZone(z,q)) return;
    const Point place=at(p,q);
    for(auto &o:z.m_objects) {
        if (o.type!=StaticObjectCustomizationBench || o.unused38!=::cube::bench::Tag) continue;
        const plasma::Vector<3,float> apart(o.position-place);
        if (std::fabs(apart[0])>.1f || std::fabs(apart[1])>.1f) continue;
        o.position=place;
        if (stage<3) o.position[2]-=Fixed(PortBenchSunk);
    }
}
void set(World &w,Zone &z,WardPoint q,int h,Color color,int kind) { w.setBlock(q.u,q.v,h,Block(color,static_cast<unsigned char>(kind)),&z); }
// Patch 746 (the player, of the wagon camp: "it made this really weird flat area ... and it looks really ugly"):
// a court's open ground is the country's own. Its lawn was one green of the court's choosing over the whole
// terrace, 101 blocks by 86, so the camp lay on a sheet that matched nothing round it. Each column now keeps
// the turf, sand or snow it had, in its own colour (or what the land would have grown at that height, where
// the column was something else), and the terrace reads as a level meadow of the land it lies in.
// The river that used to be buried under the terrace goes round it (CourtRiverBend.h).
static_assert(courtbend::West==PortWest && courtbend::East==PortEast && courtbend::Front==PortFront &&
              courtbend::Back==PortBack,"CourtRiverBend.h keeps the courts' own box");
bool ownGround(int kind) { return kind==BlockGrass || kind==BlockSand || kind==BlockSnow; }
Block countryGround(World &w,Zone &z,WardPoint q,int h)
{
    auto *f=w.getField(q.u,q.v,&z);
    if (f && f->m_blocks) for(int i=f->m_size-1;i>=0;--i) {
        const Block &b=f->m_blocks[i];
        const int kind=b.blockType();
        if (kind==BlockAir || kind==BlockLeaves || kind==BlockTree) continue;
        if (ownGround(kind) && !b.isInterior()) return Block(b.color,static_cast<unsigned char>(kind));
        break;
    }
    if (f) {
        const Block grown=w.terrainBlock(q.u,q.v,h-1,f->humidity,f->temperature,&z);
        if (ownGround(grown.blockType())) return Block(grown.color,static_cast<unsigned char>(grown.blockType()));
    }
    return Block(Color(108,149,87),BlockGrass);
}
void level(World &w,Zone &z,const CrownPlan &p,WardPoint q,Color c,int kind=BlockRoad)
{
    if (!inZone(z,q) || z.roadParcel(q.u,q.v)) return;
    auto *f=w.getField(q.u,q.v,&z); if (!f) return;
    int top=f->m_baseZ+f->m_size-1,h=pilgrimFloor(p,q.u,q.v);
    if (kind==BlockGrass) { const Block own=countryGround(w,z,q,h); c=own.color; kind=own.blockType(); }
    for(int j=top;j>h;--j) set(w,z,q,j,{0,0,0},BlockAir);
    for(int j=top+1;j<h;++j) set(w,z,q,j,{118,110,88},BlockRock);
    set(w,z,q,h,c,kind);
}
bool singleCourseChanged(int old,int view)
{
    return old>=0 && (view&MasonryView) && (view&8) && (view&7)<5 && (view&0xc0) &&
           old!=view && (old&~0x300)==(view&~0x300);
}
void townView(World &w,Zone &z,const CrownPlan &p,int site,int old,int view)
{
    auto centre=townPos(p,site,0,0);
    const auto *field=w.getField(centre.u,centre.v,&z);
    const bool marsh=field && field->humidity>.6f && field->temperature>.3f;
    const bool arid=field && field->humidity<.4f && field->temperature>.6f;
    using M=BuildMat;
    Color colors[]={{0,0,0},{94,65,45},{71,103,96},{146,150,139},{197,158,76},{191,138,64},{240,187,94},
        {210,196,154},{163,99,64},{209,195,165},{125,137,151},{115,174,164},{77,76,72},{148,103,65},{226,129,64},{108,143,83}};
    if (marsh) colors[int(M::Roof)]={62,96,85};
    else if (arid) colors[int(M::Roof)]={166,98,70};
    if(site) { colors[int(M::Stripe)]={78,137,143}; colors[int(M::Stone)]={152,150,143}; }
    if(old>=0 && (old&~48)==(view&~48))return;
    const int stage=view&7,prior=old<0?-1:old&7;
    int west=PortWest,east=PortEast,front=PortFront,back=PortBack,top=28;
    if(singleCourseChanged(old,view)) {
        const auto &joint=buildingStation(stage,(view>>6)&3,site!=0);
        west=joint.face.u-1;east=joint.face.u+1;front=joint.face.v-1;back=joint.face.v+1;top=3;
    }
    for(int x=west;x<=east;++x) for(int y=front;y<=back;++y) {
        // The spring bath and its feast, actual water, performers and kitchen belong to Alder Fold.
        if(!site && ((magnitude(x)<=22 && y>=31 && y<=58) || (magnitude(x)<=2 && y>=15 && y<=31)))continue;
        auto q=townPos(p,site,x,y); if (!inZone(z,q)) continue;
        if(!z.m_pilgrimStreets.empty() &&
            z.m_pilgrimStreets[(y-PortFront)*(PortEast-PortWest+1)+x-PortWest])continue;
        const int grade=pilgrimFloor(p,q.u,q.v);
        const unsigned grain=landHash(p.key,q.u/3,q.v/3);
        const int shade=int(grain%11)-5;
        if (prior!=stage) {
            // A busy central dirt lane becomes a sett-and-brick street as the long wards open.
            const bool yard=x>=-22 && x<=22 && y>=-14 && y<=12;
            const bool lane=(magnitude(x)<=3 && y<=22) || (stage>=2 && y>=-9 && y<=-4 && x>=-12 && x<=65) ||
                (stage>=3 && ((x>=23 && x<=27 && y>=-5 && y<=61) || (y>=22 && y<=26 && x>=-10 && x<=67))) ||
                (stage>=4 && y>=48 && y<=51 && x>=-13 && x<=70);
            const bool paved=lane || yard;
            Color ground=paved?(stage>=3?Color(160,151,129):site?Color(150,140,113):Color(154,135,99)):
                marsh?Color(100,137,94):arid?Color(151,154,91):Color(111,152,88);
            int tone=shade-(paved && stage>=3 && ((x+(y/3%2)*3)%7==0 || y%3==0)?10:0);
            for(int i=0;i<3;++i)ground[i]=static_cast<unsigned char>(int(ground[i])+tone);
            if (paved) set(w,z,q,grade,ground,BlockRoad);
            else if (!ownGround(w.getBlock(q.u,q.v,grade,&z).blockType())) {
                // Patch 746: open ground is the country's own turf (level() laid it and it stays);
                // only ground that a street or a floor has left is turfed again, in that turf.
                const Block own=countryGround(w,z,q,grade);
                set(w,z,q,grade,own.color,own.blockType());
            }
        }
        for(int h=1;h<=top;++h) {
            auto a=old<0?M::Air:portVoxel(old,marsh,x,y,h,site!=0);
            auto b=portVoxel(view,marsh,x,y,h,site!=0);
            // A returning older court may already contain the old hovering cap.
            // Resample just the two rim courses on its first settled view.
            const bool oldRim=old<0 && ((stage>=1 && magnitude(x-bakehouseFlue.u)<=1 &&
                magnitude(y-bakehouseFlue.v)<=1 && (h==bakehouseRim-1 || h==bakehouseRim)) ||
                (stage>=3 && magnitude(x-64)<=1 && magnitude(y-22)<=1 && (h==13 || h==14)));
            if (a==b && !oldRim) continue;
            Color pigment=colors[int(b)];
            if (b!=M::Air && b!=M::Lamp && b!=M::Ember) {
                int tone=shade-(b==M::Stone && (h%4==0 || (x+2*(h/4)+y)%8==0)?10:0);
                for(int i=0;i<3;++i)pigment[i]=static_cast<unsigned char>(int(pigment[i])+tone);
            }
            set(w,z,q,grade+h,pigment,b==M::Air?BlockAir:BlockBuilding);
        }
    }
    // Threshold lamps are permanent once a household is established. No new lamp
    // is emitted by the construction phases or a rebuilt, already-streamed street.
    struct Lamp { int stage,x,y,z; bool sheltered; };
    for(auto lamp:{Lamp{0,-3,-15,6,false},Lamp{0,3,-15,6,false},Lamp{1,-11,-2,6,true},
                   Lamp{2,7,2,6,true},Lamp{2,34,6,6,true},Lamp{3,58,12,6,true},
                   Lamp{4,36,30,8,true},Lamp{5,site?8:58,site?48:55,8,true}}) {
        if(lamp.stage<=prior || lamp.stage>stage)continue;
        auto q=townPos(p,site,lamp.x,lamp.y);
        if(inZone(z,q)) addTownLantern(z,q.u,q.v,pilgrimFloor(p,q.u,q.v)+lamp.z,.48f,lamp.sheltered);
    }
    settlePortBench(z,p,site,stage);   // patch 745: the smithy's bench stands once the smithy does
}
void refreshPortMeshes(World &w,WardPoint a,WardPoint b)
{
    if(!w.m_localPlayer && !w.m_client)return;
    const int left=(std::min)(a.u,b.u)/BlocksPerChunk,bottom=(std::min)(a.v,b.v)/BlocksPerChunk;
    const int right=(std::max)(a.u,b.u)/BlocksPerChunk,top=(std::max)(a.v,b.v)/BlocksPerChunk;
    for(int y=bottom-1;y<=top+1;++y) for(int x=left-1;x<=right+1;++x)
        w.m_journey.renderChunks.emplace(x,y);
}
void placeWreckFittings(Zone &z,const CrownPlan &p)
{
    const auto turn=p.ux==1?0:p.uy==1?1:p.ux==-1?2:3;
    for(int tag:{BrokenAxleDisplay,SpilledFreightDisplay}) {
        const bool cart=tag==BrokenAxleDisplay;
        const auto q=crownWorld(p,siteU(p,0)+(cart?501:506),cart?12:15);
        Zone::ObjectState display;
        display.type=StaticObjectOpenCrate;display.unused38=tag;
        display.position=at(p,q);display.rotation=turn;
        display.size=cart?plasma::Vector<3,float>(8.26f,4.06f,3.78f):plasma::Vector<3,float>(3.70f,2.40f,1.40f);
        z.m_guildDisplays.push_back(display);
    }
}
void wreckView(World &w,Zone &z,const CrownPlan &p,int previous,int view)
{
    const int stage=view&3,k=siteU(p,0);
    for(auto &f:z.m_guildDisplays) if(wreckFitting(f.unused38)) {
        f.occupantId=stage;
        if(f.unused38==SpilledFreightDisplay) {
            const auto q=crownWorld(p,k+(stage==WreckOnRoad?506:504),stage==WreckOnRoad?15:19);
            f.position=at(p,q);
        }
    }
    if(previous>=0 && (previous&3)==stage)return;
    // Native builds and returning players may have placed a block through the
    // old skid. Preserve their journal even when the convoy leaves off-screen.
    std::set<std::array<int,3>> edited;
    for(const auto &change:z.m_blockChanges) {
        const auto &pos=change.position;
        const auto q=crownLocal(p,pos[0],pos[1]);
        if(q.u>=k+483 && q.u<=k+529 && q.v>=4 && q.v<=20)
            edited.insert({pos[0],pos[1],pos[2]});
    }
    auto paint=[&](WardPoint q,int height,Color shade,int kind){
        if(!edited.count({q.u,q.v,height}))set(w,z,q,height,shade,kind);
    };
    // The wheel ruts enter together. A corner of the stolen case digs a single
    // line on the other side of the wreck and stops at the actual cache.
    for(int x=483;x<=529;++x) for(int y=4;y<=20;++y) {
        const int wheelY=7+(x>=489)+(x>=493)+(x>=495)+(x>=497)+(x>=499);
        const int dragY=15+(x>=510)+(x>=514)-(x>=520)-(x>=523)-(x>=527);
        const bool wheels=x<=501 && (y==wheelY-1 || y==wheelY+2);
        const bool scrape=x>=506 && y==dragY;
        const bool lip=x>=508 && x<527 && y==dragY+1 && (x%7)<4;
        const bool trace=x>=506 && x<=526 && y==dragY-1 && (x==508 || x==516 || x==525);
        const bool skid=x>=498 && x<=505 && y>=11 && y<=13 && (x+y)%5<2;
        if(!wheels && !scrape && !lip && !trace && !skid)continue;
        const auto q=crownWorld(p,k+x,y);
        if(!inZone(z,q) || z.roadParcel(q.u,q.v))continue;
        const int height=pilgrimFloor(p,q.u,q.v);
        int grain=(3*x+7*y)%9;
        Color shade;
        if(stage==OldSkid) {
            shade=(trace || (lip && x%3==0))?Color(113+grain,120+grain,81):Color(117+grain,109+grain,86);
        } else if(trace) {
            shade=stage==WreckOnRoad?Color(151,79+grain,56):Color(128,107+grain,78);
        } else if(lip) {
            shade=Color(151+grain,133+grain,96);
        } else {
            const int age=stage==CartMoved?13:0;
            shade=Color(88+grain+age,77+grain+age,59+grain+age);
        }
        paint(q,height,shade,BlockRoad);
    }
    // A solid keel and two chocks fit inside the carved deck and axles. Both
    // flanks remain open to the driver, culvert and packhorse during the fight.
    for(int x=-2;x<=2;++x) {
        auto q=crownWorld(p,k+501+x,12);
        if(!inZone(z,q) || z.roadParcel(q.u,q.v))continue;
        const int h=pilgrimFloor(p,q.u,q.v);
        if(stage==WreckOnRoad) {
            paint(q,h+2,{91,62,43},BlockBuilding);
            if(x==-2 || x==2)paint(q,h+1,{83,62,48},BlockBuilding);
        } else if(previous<0 || (previous&3)==WreckOnRoad) {
            // Air edits and later construction remain in the player journal.
            paint(q,h+2,{0,0,0},BlockAir);
            if(x==-2 || x==2)paint(q,h+1,{0,0,0},BlockAir);
        }
    }
}

}
void buildPilgrimRoad(World &w,Zone &z)
{
    if (!w.m_hasMarketWard || !w.shownWorld()) return;
    auto p=crownPlan(w.m_generationSeed,w.m_livingGeography);
    auto center=crownLocal(p,z.m_position[0]*256+128,z.m_position[1]*256+128);
    int k=siteU(p,0);
    if (center.u<k-160 || center.u>k+1184 || magnitude(center.v)>193) return;
    z.m_plants.remove_if([&](const Zone::Plant &plant){auto q=crownLocal(p,int(plant.position[0]),int(plant.position[1]));return pilgrimWorks(p,q.u,q.v);});
    for(int i:{0,1}) {
        auto origin=townPos(p,i,0,0);
        if (magnitude(center.u-siteU(p,i))>155) continue;
        if(inZone(z,origin)) {
            z.m_pilgrimStreets.resize((PortEast-PortWest+1)*(PortBack-PortFront+1));
            // Capture the independently surveyed public road before the council colors its yard.
            for(int x=PortWest;x<=PortEast;++x) for(int y=PortFront;y<=PortBack;++y) {
                const auto q=townPos(p,i,x,y);
                const int h=pilgrimFloor(p,q.u,q.v);
                const bool road=w.getBlock(q.u,q.v,h,&z).blockType()==BlockRoad;
                z.m_pilgrimStreets[(y-PortFront)*(PortEast-PortWest+1)+x-PortWest]=road?1:0;
            }
        }
        for(int x=PortWest;x<=PortEast;++x) for(int y=-40;y<=PortBack;++y) {
            if(y<PortFront && magnitude(x)>3)continue;
            if(y>=PortFront && !z.m_pilgrimStreets.empty() &&
                z.m_pilgrimStreets[(y-PortFront)*(PortEast-PortWest+1)+x-PortWest])continue;
            const bool track=y<PortFront;
            level(w,z,p,townPos(p,i,x,y),track?(i?Color(136,127,104):Color(144,130,99)):Color(108,149,87),
                  track?BlockRoad:BlockGrass);
        }
        office(z,p,i,Council,townPos(p,i,0,-4),StaticObjectStoneTable);
        office(z,p,i,Supply,townPos(p,i,8,-6),StaticObjectOpenCrate);
        office(z,p,i,Wayhouse,townPos(p,i,-5,-8),StaticObjectBench);
        if(inZone(z,origin)) {
            portBench(z,p,i);   // patch 745
            actor(z,p,WestBuilder+i,origin);
            townView(w,z,p,i,-1,0);
            z.m_roadView=0;
        }
    }
    // An old boundary lane leads the rivals to a stone culvert at the ambush.
    for(int u=(std::max)(k,center.u-128);u<=(std::min)(k+1024,center.u+128);++u) {
        int width=(magnitude(u-k-522)<56)?22:9;
        for(int v=3;v<=width;++v) level(w,z,p,crownWorld(p,u,v),Color(127,119,94));
    }
    // The ruined road culvert descends into a vaulted tollhouse. The two dry side
    // ledges keep the rivals reachable even while the bandit is fighting outside.
    for(int v=18;v<=40;++v) for(int x=-culvertWidth(v);x<=culvertWidth(v);++x) {
        auto q=crownWorld(p,k+522+x,v);
        if (!inZone(z,q)) continue;
        level(w,z,p,q,{108,111,98});
        const int grade=pilgrimFloor(p,q.u,q.v),floor=grade-culvertDepth(v);
        const int width=culvertWidth(v),ceiling=floor+5+(width-magnitude(x))/3;
        const bool wall=magnitude(x)==width || v==40;
        for (int h=floor;h<=ceiling;++h) {
            bool lamp=wall && v%8==4 && h==floor+3;
            bool stone=wall || h==floor || h==ceiling;
            Color tint=lamp?Color(230,174,74):h==floor?Color(119,116,98):Color(91,97,89);
            set(w,z,q,h,tint,stone?BlockBuilding:BlockAir);
        }
    }
    auto cache=crownWorld(p,k+529,14);
    office(z,p,0,CargoCache,cache,StaticObjectOpenCrate);
    if(inZone(z,cache)) {
        // The survey origin and all crown spans align to a native zone. The
        // complete skid is 288+[483,529] along it, 4..20 across, on every turn.
        placeWreckFittings(z,p);wreckView(w,z,p,-1,0);z.m_roadView=0;
        actor(z,p,Bandit,cache);
    }
    auto wreck=crownWorld(p,k+499,9);
    if(inZone(z,wreck) || inZone(z,townPos(p,0,4,-6))) actor(z,p,LostDriver,wreck);
    for(int role=GlassTrader;role<=RivalMedic;++role) {
        int lane=role==GlassTrader?2:role==WagonHost?-2:role==RivalBlade?5:8;
        auto q=crownWorld(p,(std::max)(k,(std::min)(k+1024,center.u)),lane);
        bool wharf=(role==GlassTrader || role==WagonHost) &&
            (inZone(z,crownWorld(p,k,34)) || inZone(z,crownWorld(p,k+1024,34)));
        bool vault=(role==RivalBlade || role==RivalMedic) && inZone(z,crownWorld(p,k+522,32));
        if(inZone(z,q) || wharf || vault) actor(z,p,role,q);
    }
    // Additional spawn anchors come after the older road actors. The native
    // stable ID selects just one live copy when adjacent zones overlap.
    const auto west=townPos(p,0,4,-6);
    const bool endpoint=inZone(z,wreck) || inZone(z,west);
    const auto road=crownWorld(p,(std::max)(k,(std::min)(k+503,center.u)),6);
    const bool onReturn=endpoint || inZone(z,road) || inZone(z,crownWorld(p,k,20));
    if (onReturn) {
        if (!endpoint) actor(z,p,LostDriver,road);
        actor(z,p,FreightHorse,road);
    }
}
bool preparePilgrimSpawn(World &w,Zone &z,Spawn &s)
{
    if (!ready(w)) return false;
    int role=s.questZone[2]&255; auto &m=w.m_journey.memory;
    if(role==Bandit && m.safe) return false;
    if(role==FreightHorse && !convoyReleased(m)) return false;
    // A driver downed during the rescue can get back on his feet once his recovered
    // shipment reaches a council. Genuine native woodland and dungeon timers keep their term.
    if(role==LostDriver && m.safe && !m.rescued && s.respawnTimeRemaining>20000)
        s.respawnTimeRemaining=20000;
    auto p=crownPlan(w.m_generationSeed,w.m_livingGeography); auto target=routeTarget(p,role,now(w),m);
    if (!inZone(z,target)) return false;
    s.position=pilgrimPosition(p,role,now(w),m); s.questZone[0]=role==FreightHorse?0:int(m.lastVisitor[role]);
    s.questZone[2]=PilgrimTag|(roleFlags(m,role)<<8)|role;
    if (role==RivalBlade && eddaFell(m.rival)) {
        s.hostilityType=HostilityEnemy;dressFallenBlade(s.appearance,s.equipment);
    }
    return true;
}
void greetRoadCompanion(World &w,Creature &player,int elapsed) {
    auto &body=player.m_entityData;
    if(w.m_client || !w.m_hasMarketWard || player.m_hasRoadCompanion || body.hostilityType!=HostilityPlayer ||
       body.hp<=0 || player.m_legacySeal==traveler::Seal{} || w.m_clock/1500==(w.m_clock-elapsed)/1500)return;
    if(!ready(w))return;
    const auto &s=w.m_journey.memory;
    if(!pellJoined(s.rival) || s.recruiterSeal!=player.m_legacySeal)return;
    const auto here=body.position;const int px=int(here[0]),py=int(here[1]);
    auto *zone=w.zone(px/256,py/256);if(!zone)return;
    const long long id=roadID+RivalMedic;
    Creature *medic=w.creatureByID(id);
    if(medic && (medic->m_entityData.hp<=0 || withinReach(here,medic->m_entityData.position,45))) {
        player.m_hasRoadCompanion=true;
        if(medic->m_entityData.hp>0)medic->m_entityData.ownerId=player.m_id;
        return;
    }
    Point safe;bool clear=false;
    for(WardPoint d: {WardPoint{2,0},{0,2},{-2,0},{0,-2},{0,0}}) {
        const int x=px+d.u,y=py+d.v;
        if(x/256!=zone->m_position[0] || y/256!=zone->m_position[1])continue;
        for(int z=int(here[2])+1;z>=int(here[2])-3;--z) {
            if(!w.getBlock(x,y,z-1,zone).isSolid() || w.getBlock(x,y,z,zone).blockType()!=BlockAir ||
               w.getBlock(x,y,z+1,zone).blockType()!=BlockAir || w.getBlock(x,y,z+2,zone).blockType()!=BlockAir)continue;
            safe={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(z)+.08f};clear=true;break;
        }
        if(clear)break;
    }
    if(!clear)return;
    if(!medic) {
        Spawn outfit;outfit.level=2;outfit.race=RaceElfMale;outfit.classType=ClassMage;
        fillAppearance(outfit.race,outfit.appearance,nullptr);w.equip(&outfit,false);
        medic=new Creature(id);medic->reset();auto &member=medic->m_entityData;
        member.race=outfit.race;member.classType=outfit.classType;member.level=outfit.level;
        member.appearance=outfit.appearance;member.equipment=outfit.equipment;
        member.hostilityType=HostilityFriendlyNpc;member.spawnSlot={-1,-1,-1};
        member.questZone={int(s.lastVisitor[RivalMedic]),0,PilgrimTag|(roleFlags(s,RivalMedic)<<8)|RivalMedic};
        strncpy_s(member.name,"Pell Moss",_TRUNCATE);member.hp=medic->maxHP();
        medic->m_behavior=new RoadWalk(RivalMedic);medic->m_despawnDistance=105.f;
        w.m_creatures[id]=medic;
    } else {
        medic->clearPath();medic->m_entityData.velocity={0,0,0};
    }
    medic->m_entityData.origin=medic->m_entityData.position=safe;
    medic->m_entityData.ownerId=player.m_id;player.m_hasRoadCompanion=true;
}
int courtCharters(World &w)
{
    if(!ready(w))return -1;
    return politicalSeats(w.m_journey.memory);
}
void updatePilgrimZone(World &w,Zone &z,ServerUpdates &out)
{
    bringSupper(w,z,out);
    if (z.m_roadMarker<0 || z.m_roadMarker>=int(z.m_objects.size())) return;
    auto &o=z.m_objects[z.m_roadMarker]; int site=z.m_roadSite;
    if (!w.m_client && ready(w)) {
        auto &r=w.m_journey; auto minute=now(w);
        if (r.checked!=minute || (site==2 && r.memory.firstWreck<0)) {
            auto next=r.memory;
            const auto p=crownPlan(w.m_generationSeed,w.m_livingGeography);
            bool watching[]={false,false};
            for(const auto &entry:w.m_creatures) {
                auto *person=entry.second;
                if(!person || person->m_entityData.hostilityType!=HostilityPlayer)continue;
                for(int i:{0,1})watching[i]|=withinReach(person->m_entityData.position,at(p,townPos(p,i,0,-6)),125);
            }
            bool change=carryUnseenNews(next,minute,watching[0],watching[1],w.creatureByID(roadID+GlassTrader)!=nullptr);
            if (!watching[0] && !w.creatureByID(roadID+LostDriver) && !w.creatureByID(roadID+FreightHorse))
                change|=unloadRescuedConvoy(next,minute);
            change|=advanceRoadMemory(next,minute,w.m_journey.rivalMet);
            if(site==2 && next.firstWreck<0) { next.firstWreck=minute; change=true; }
            if (!change || save(w,next)) r.checked=minute;
        }
        auto &s=r.memory;
        if (site==0 && z.m_medicineBay>=0 && z.m_medicineBay<int(z.m_objects.size())) {
            auto &bay=z.m_objects[z.m_medicineBay];
            const int received=s.convoyUnloaded<0?0:1+s.convoyBottles;
            if (bay.occupantId!=received) {
                bay.occupantId=received;
                out.objects.emplace_back(plasma::Vector<3,int>(z.m_position[0],z.m_position[1],z.m_medicineBay),bay);
            }
        }
        if(site<2)holdPortTrades(w,z,site,s.town[site].stage,s,out);
        int view=site==2?wreckState(s,minute):handworkView(portView(s,site,minute),r.handwork[site]);
        if (o.occupantId!=view) { o.occupantId=view; out.objects.emplace_back(plasma::Vector<3,int>(z.m_position[0],z.m_position[1],z.m_roadMarker),o); }
    }
    int view=int(o.occupantId);
    if (view==z.m_roadView) return;
    auto p=crownPlan(w.m_generationSeed,w.m_livingGeography);
    if(site==2) {
        wreckView(w,z,p,z.m_roadView,view);
        if(z.m_roadView<0 || (z.m_roadView&3)!=(view&3))
            refreshPortMeshes(w,crownWorld(p,siteU(p,0)+483,4),crownWorld(p,siteU(p,0)+529,20));
    } else {
        townView(w,z,p,site,z.m_roadView,view);
        if(singleCourseChanged(z.m_roadView,view)) {
            const auto q=buildingStation(view&7,(view>>6)&3,site!=0).face;
            refreshPortMeshes(w,townPos(p,site,q.u-1,q.v-1),townPos(p,site,q.u+1,q.v+1));
        } else refreshPortMeshes(w,townPos(p,site,PortWest,PortFront),townPos(p,site,PortEast,PortBack));
    }
    z.m_roadView=view;
}
namespace {
Item cargo(const CrownPlan &p,int site,Goods goods)
{
    Item i; i.category=ItemCategoryMaterial;
    i.id=static_cast<unsigned char>(roadParcels[goods-1].item); i.level=1; i.modifier=stampedCargo(p,site,goods);
    return i;
}
bool clearedAmbush(World &w)
{
    // The recovered freight permanently clears this road, including after the bandit spawn unloads.
    if (w.m_journey.memory.safe) return true;
    auto *foe=w.creatureByID(roadID+Bandit);
    if(foe) return foe->m_entityData.hp<=0;
    auto p=crownPlan(w.m_generationSeed,w.m_livingGeography); auto pt=routeTarget(p,Bandit,now(w),w.m_journey.memory);
    auto *z=w.zone(pt.u/256,pt.v/256); if(!z) return false;
    for(auto *spawn:z->m_spawns) if(spawn->creatureId==roadID+Bandit) return spawn->respawnTimeRemaining>0;
    return false;
}
}
void useRoadOffice(World &w,Zone &z,Creature &player,const Interaction &use,ServerUpdates &out)
{
    if(w.m_client || !ready(w) || player.m_entityData.hp<=0 || player.m_entityData.hostilityType!=HostilityPlayer) return;
    auto &o=z.m_objects[use.position[2]]; auto pos=player.m_entityData.position;
    if (!withinReach(o.position,pos,6)) return;
    int role=o.unused38&255,site=(o.unused38>>8)&1; auto s=w.m_journey.memory;
    auto p=crownPlan(w.m_generationSeed,w.m_livingGeography); auto minute=now(w);
    auto items=z.m_items;
    if(role==Supply || role==CargoCache) {
        auto &last=role==Supply?s.lastQuarry[site]:s.lastSalvage;
        if(last>=0 && minute<last+10) return;
        if(role==CargoCache && (s.safe || !clearedAmbush(w))) return;
        Goods good=role==Supply?exportGoods(s,site):Freight;
        auto putOut=[&](Goods goods,float along) {
            const auto item=cargo(p,site,goods);
            for(const auto &old:items)if(old.dropDay>=0 && old.item.modifier==item.modifier && withinReach(old.position,o.position,5))return false;
            Zone::ZoneItem drop;drop.item=item;drop.position=o.position;
            drop.position[0]+=Fixed(2);drop.position[1]+=Fixed(along);
            drop.rotation=0;drop.dropDay=w.m_day;items.push_back(drop);return true;
        };
        bool supplied=putOut(good,0.f);
        // The mature archive keeps supplying plans. A sealed counterpart rests beside them for a later courier.
        if(role==Supply && sendsWitnessCopy(s,site))supplied|=putOut(Seal,1.75f);
        if(!supplied)return;
        last=minute;
    } else if(role==Council) {
        // Price any existing pledge at its original date before accepting fresh material.
        const bool advanced=advanceRoadMemory(s,minute,w.m_journey.rivalMet);
        bool delivered=false;
        const auto courier=courierKey(player);
        unsigned marks=0,receipt=0;
        if(!readCourier(w.m_database,courier,marks))return;
        for(auto it=items.begin();it!=items.end();++it) {
            if(it->dropDay<0 || it->flags || !it->availableTo(player.m_id,player.m_entityData.name) ||
               !withinReach(it->position,pos,4) || !withinReach(it->position,o.position,5)) continue;
            int origin=(it->item.modifier>>4)&1,kind=it->item.modifier&15;
            if(!signedRoadParcel(it->item.category,it->item.id,it->item.modifier) ||
               it->item.modifier!=stampedCargo(p,origin,Goods(kind)))continue;
            if(receiveGoods(s,site,origin,Goods(kind),minute))receipt=courierMark(site,kind);
            else if(kind==Seal && origin!=site && s.town[site].stage==5 && s.town[origin].stage>=4 &&
                    !courier.empty() && !(marks&(courierMark(site,Seal)|courierMark(site,Seal,true)))) {
                // A later traveler can bring the other court's actual papers as a witness to the established accord.
                receipt=courierMark(site,Seal,true);
            } else continue;
            items.erase(it); delivered=true; break;
        }
        int workReply=-1;
        const auto &work=s.works[site];
        if(!delivered && work.craft && s.town[site].stage<5) {
            const int next=s.town[site].stage+(s.town[site].due!=0);
            workReply=next>=5?3:work.gifts[next]>=0?2:0;
            if(!workReply)for(auto it=items.begin();it!=items.end();++it) {
                if(it->dropDay<0 || it->flags || !it->availableTo(player.m_id,player.m_entityData.name) ||
                   !withinReach(it->position,pos,4) || !withinReach(it->position,o.position,5) ||
                   !yard::rawSupply(work.craft,it->item.category,it->item.id,it->item.material,it->item.modifier))continue;
                if(pledgeCourtMaterial(s,site,minute)){items.erase(it);delivered=true;workReply=1;}
                break;
            }
        }
        int before=s.town[site].deeds;
        if(s.rescued)grantRoadDeed(s,site,Rescue,minute);
        if(!delivered && before==s.town[site].deeds) {
            if(advanced && !save(w,s))return;
            if(workReply>=0)sayAccord(w,player,player.m_id,o.position,CourtWorksReply,site,(work.craft<<2)|workReply,out);
            else if(s.town[site].stage==5)sayAccord(w,player,player.m_id,o.position,ReadRoadAccord,site,marks,out);
            return;
        }
        advanceRoadMemory(s,minute,w.m_journey.rivalMet);
        if(exchange(w,z,s,items,out,courier,receipt) && workReply>=0)
            sayAccord(w,player,player.m_id,o.position,CourtWorksReply,site,(work.craft<<2)|workReply,out);
        return;
    } else {
        // Even the camp bench keeps a skewer over its fire, so the label's
        // mushroom trade always answers. Remedies arrive with later stages.
        for(auto &drop:items) if(drop.item.category==ItemCategoryMaterial && drop.item.id==MaterialItemMushroom &&
            drop.dropDay>=0 && !drop.flags && drop.availableTo(player.m_id,player.m_entityData.name) && withinReach(drop.position,pos,4) && withinReach(drop.position,o.position,5)) {
            int brew=s.town[site].stage==5?ConsumableManaPotion:s.town[site].stage>=3?ConsumableLifePotion:ConsumableMushroomSpit;
            if(brew!=ConsumableMushroomSpit) {
                // The council's still bottles one remedy for each traveler a day.
                // Further mushrooms are simply cooked on the skewer.
                const std::string receipt=traveler::key("nova/pilgrim/wayhouse-remedy/v1/",player.m_legacySeal.data());
                int previous=-1;BytesIO old;bool found=false;
                if(receipt.empty() || !w.m_database.readOptional(receipt,old,found))return;
                if(found && old.size()==int(sizeof(previous)))old.read(&previous,sizeof(previous));
                if(found && previous>=w.m_day)brew=ConsumableMushroomSpit;
                else if(!w.m_database.write(receipt,reinterpret_cast<const char*>(&w.m_day),sizeof(w.m_day)))return;
            }
            drop.item=Item(); drop.item.category=ItemCategoryConsumable;
            drop.item.id=brew; drop.item.level=1;
            exchange(w,z,s,items,out); return;
        }
        if(role==Wayhouse)acceptSupper(w,z,player,site,out);
        return;
    }
    exchange(w,z,s,items,out);
}
bool greetRoadGuard(World &w,Creature &player,Creature &guard,ServerUpdates &out)
{
    const auto &town=guard.m_entityData.questZone;
    if(w.m_client || !w.m_livingGeography || player.m_entityData.hp<=0 || guard.m_entityData.hp<=0 ||
       player.m_entityData.hostilityType!=HostilityPlayer ||
       !withinReach(player.m_entityData.position,guard.m_entityData.position,5) || !ready(w))return false;
    // The home gate keeps the full roll. Other ward towns within reach of the
    // home country hear of a courier's deeds from the carters; the seals' own
    // politics stay with the home gate.
    const bool home=town[0]==int(w.m_spawnPoint[0]) && town[1]==int(w.m_spawnPoint[1]);
    constexpr int NewsReach=12288;
    if(!home && (std::abs(town[0]-int(w.m_spawnPoint[0]))>NewsReach || std::abs(town[1]-int(w.m_spawnPoint[1]))>NewsReach ||
                 !w.m_marketTerritories))return false;
    unsigned marks;
    if(!readCourier(w.m_database,courierKey(player),marks) || (!marks && (!home || !politicalSeats(w.m_journey.memory))))return false;
    sayAccord(w,player,guard.m_id,guard.m_entityData.position,GateRoadNews,home?0:1,marks,out);
    return true;
}
bool knockPortCounter(World &w,Creature &visitor,Creature &keeper,ServerUpdates &out)
{
    auto &person=keeper.m_entityData;
    const int tag=person.questZone[2];
    if(w.m_client || !portResident(tag) || person.classType!=ClassNone || !keeper.m_behavior ||
       portCounterHours(tag&255,w.m_time/World::MillisecondsPerHour) || keeper.m_opponentId ||
       visitor.m_entityData.hostilityType!=HostilityPlayer || visitor.m_entityData.hp<=0 || person.hp<=0 ||
       !withinReach(person.position,visitor.m_entityData.position,5))return false;
    if(person.currentAbility==AbilitySleep) {
        person.currentAbility=AbilitySit;person.timeSinceAbility=0;
        ServerUpdates::SoundPacket tap;tap.sound=SoundCraft;tap.position=person.position;
        tap.volume=.19f;tap.pitch=.78f;out.sounds.push_back(tap);
    }
    keeper.m_shopServiceMs=3400;
    return true;
}
void meetPilgrim(World &w,Creature &player,Creature &npc,ServerUpdates &out)
{
    if(w.m_client || !ready(w) || player.m_entityData.hp<=0 || npc.m_entityData.hp<=0 ||
       player.m_entityData.hostilityType!=HostilityPlayer || !withinReach(player.m_entityData.position,npc.m_entityData.position,5)) return;
    auto s=w.m_journey.memory; int role=npc.m_entityData.questZone[2]&255,old=s.visits;
    if(role==FreightHorse) return;
    s.visits|=1<<role;
    if((role==RivalBlade || role==RivalMedic) && w.m_journey.rivalMet<0) {
        const int64_t metAt=roadMinute(w.m_day,w.m_time);
        if(w.m_database.write(rivalMetRecord,reinterpret_cast<const char*>(&metAt),sizeof(metAt)))
            w.m_journey.rivalMet=metAt;
    }
    if (player.m_legacySeal==traveler::Seal{}) return;
    unsigned visitor=traveler::stamp(player.m_legacySeal.data());
    if(role==WagonHost || role==GlassTrader)
        if(auto *walk=dynamic_cast<RoadWalk*>(npc.m_behavior))walk->greet(player.m_id);
    s.lastVisitor[role]=visitor;
    if(role==LostDriver && !s.rescued && clearedAmbush(w)) {
        s.rescued=1;s.rescuedAt=now(w);s.news|=Rescue;
    }
    if(role==RivalMedic && s.rival==Seeking && clearedAmbush(w)) s.rival=Rescued;
    auto pos=player.m_entityData.position;
    auto *z=w.zone(int(pos[0])/256,int(pos[1])/256);
    if (z && role==LostDriver && s.convoyUnloaded>=0 && s.convoyBottles>0) {
        auto goods=z->m_items;
        for (auto &offering:goods) {
            if (offering.dropDay<0 || offering.flags || offering.hiddenTimeRemaining ||
                offering.item.category!=ItemCategoryMaterial || offering.item.id!=MaterialItemMushroom ||
                !offering.availableTo(player.m_id,player.m_entityData.name) ||
                !withinReach(offering.position,pos,4) || !withinReach(offering.position,npc.m_entityData.position,5)) continue;
            offering.item=Item(); offering.item.category=ItemCategoryConsumable;
            offering.item.id=ConsumableLifePotion; offering.item.level=1;
            --s.convoyBottles;
            exchange(w,*z,s,goods,out);
            return;
        }
    }
    if(z && ((role==RivalMedic && (s.rival==Rescued || s.rival==Corrupted || (pellJoined(s.rival) && s.recruiterSeal==traveler::Seal{}))) ||
             ((role==GlassTrader || role==WagonHost) && s.stock>0))) {
        auto items=z->m_items;
        for(auto it=items.begin();it!=items.end();++it) {
            if(it->dropDay<0 || it->flags || !it->availableTo(player.m_id,player.m_entityData.name) || !withinReach(it->position,pos,4) ||
               !withinReach(it->position,npc.m_entityData.position,5)) continue;
            if(role==RivalMedic && it->item.category==ItemCategoryConsumable && it->item.id==ConsumableMushroomSpit) {
                if (s.recruiterSeal!=traveler::Seal{} && s.recruiterSeal!=player.m_legacySeal) return;
                items.erase(it); s.rival=acceptRivalSupper(s.rival); s.recruiter=visitor; s.recruiterSeal=player.m_legacySeal;
                if(exchange(w,*z,s,items,out)) {npc.m_entityData.ownerId=player.m_id;player.m_hasRoadCompanion=true;}
                return;
            }
            if(role!=RivalMedic && it->item.category==ItemCategoryMaterial && it->item.id==MaterialItemMushroom) {
                it->item=Item(); it->item.category=ItemCategoryConsumable;
                it->item.id=role==GlassTrader && s.convoyUnloaded>=0?ConsumableLifePotion:ConsumableMushroomSpit; it->item.level=1;
                --s.stock; exchange(w,*z,s,items,out); return;
            }
        }
    }
    if(w.m_journey.memory.lastVisitor[role]!=visitor || old!=s.visits || s.rescued!=w.m_journey.memory.rescued || s.rival!=w.m_journey.memory.rival) save(w,s);
}
Creature *nearWagon(World &w,const Point &point)
{
    auto *keeper=w.creatureByID(roadID+WagonHost);
    if(!keeper || keeper->m_entityData.hp<=0 || !withinReach(point,keeper->m_entityData.position,9.f))return nullptr;
    return keeper;
}
bool wagonCover(World &w,const Point &point)
{
    const auto *keeper=nearWagon(w,point);
    if(!keeper)return false;
    const auto &e=keeper->m_entityData;
    auto local=canvas::Frame(e).local(plasma::Vector<3,float>(point-e.position));
    local[2]+=.5f*e.appearance.size[2];
    const float ceiling=canvas::roof(local,canvas::unroll(e));
    return ceiling>0.f && local[2]>=-.3f && local[2]<ceiling;
}
bool wagonCover(World &w,int x,int y,int z)
{
    return wagonCover(w,Point(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(z)));
}
bool wagonBodyBlocks(const Creature &keeper,const Point &before,const Point &after,const plasma::Vector<3,float> &size)
{
    const auto &e=keeper.m_entityData;
    const canvas::Frame frame(e);
    const float width=(std::max)(size[0],size[1])*.5f;
    auto inside=[&](const Point &p) {
        auto local=frame.local(plasma::Vector<3,float>(p-e.position));
        local[2]+=.5f*e.appearance.size[2];
        return canvas::body(local,width,size[2]*.5f);
    };
    // A traveler overtaken by the wagon can always step out of its footprint.
    return inside(after) && !inside(before);
}
void stockPortCounter(Creature &vendor,int day)
{
    const auto &e=vendor.m_entityData;
    if(!portResident(e.questZone[2]))return;
    const int job=e.questZone[2]&255;
    if(job>5)return;
    const int facts=e.questZone[1],stage=facts&7,site=(facts>>3)&1;
    auto &inventory=vendor.m_inventory;
    inventory.m_inventoryTabs.resize(2);
    inventory.m_inventoryTabs[0].clear();
    auto offer=[&](int category,int id,int material=0,int rank=1,int rarity=0) {
        Item item;item.category=static_cast<unsigned char>(category);item.id=static_cast<unsigned char>(id);
        item.material=static_cast<unsigned char>(material);item.level=rank;item.rarity=static_cast<unsigned char>(rarity);
        inventory.add(item,0);
    };
    switch(job) {
    case 0: // The two itinerant suppliers never sell the signed load from the council's crate.
        offer(ItemCategoryMaterial,MaterialItemLog,ItemMaterialWood);
        offer(ItemCategoryMaterial,MaterialItemFiber,ItemMaterialLinen);
        offer(ItemCategoryConsumable,ConsumableMushroomSpit);
        if(facts&16)offer(ItemCategoryConsumable,ConsumableLifePotion);
        // Local timber and fiber already sit on the wagon. The quarry carrier brings loose ore or fresh cullet.
        if(int craft=(facts>>7)&7;craft==yard::IronCramp || craft==yard::FiredGlass)
            offer(ItemCategoryMaterial,yard::supplyID(craft),yard::supplyMaterial(craft));
        if((facts>>10)&yard::PublicScale)offer(ItemCategoryMaterial,site?MaterialItemCube:MaterialItemYarn,site?ItemMaterialIron:ItemMaterialLinen);
        if((facts>>10)&yard::FirstAid)offer(ItemCategoryConsumable,ConsumableGinsengSoup);
        break;
    case 1: {
        const int basket[]={ConsumableGinsengSoup,ConsumablePumpkinMuffin,ConsumableMushroomSpit};
        offer(ItemCategoryConsumable,basket[((std::max)(0,day)+site)%3]);
        offer(ItemCategoryConsumable,facts&32?ConsumableGlowcapBroth:facts&64?ConsumableSavannaHash:ConsumableSnowBerryMash);
        // 2.2.5: the bakehouse sells cooked food only; raw roots and pumpkins are farm goods.
        offer(ItemCategoryConsumable,site?ConsumablePineappleSlice:ConsumableCookie);
        break;
    }
    case 2:
        offer(ItemCategoryMaterial,site?MaterialItemCrystal:MaterialItemLog,site?ItemMaterialObsidian:ItemMaterialWood);
        offer(ItemCategoryMaterial,site?MaterialItemCube:MaterialItemYarn,site?ItemMaterialIron:ItemMaterialLinen);
        offer(ItemCategoryMaterial,site?MaterialItemHorn:MaterialItemFiber);
        break;
    case 3:
        offer(ItemCategoryWeapon,site?WeaponMace:WeaponAxe,ItemMaterialIron);
        offer(ItemCategoryWeapon,WeaponShield,site?ItemMaterialIron:ItemMaterialWood);
        offer(ItemCategoryWeapon,WeaponIronPickaxe,ItemMaterialIron);
        offer(ItemCategoryMaterial,MaterialItemCube,ItemMaterialIron);
        // 2.2.5: the port's fine blades sit with its smith, not the counting house or the reeve.
        offer(ItemCategoryWeapon,site?WeaponGreatmace:WeaponGreatsword,site?ItemMaterialObsidian:ItemMaterialSteel,5,ItemRarityGreen);
        offer(ItemCategoryWeapon,site?WeaponWand:WeaponBow,site?ItemMaterialSilver:ItemMaterialWood,4,ItemRarityGreen);
        break;
    case 4:
        // The counting house deals in coin metal: bars and nuggets of silver and gold.
        offer(ItemCategoryMaterial,MaterialItemCube,site?ItemMaterialSilver:ItemMaterialGold);
        offer(ItemCategoryMaterial,MaterialItemNugget,site?ItemMaterialGold:ItemMaterialSilver);
        offer(ItemCategoryMaterial,MaterialItemCube,ItemMaterialSilver);
        break;
    case 5:
        // The reeve keeps the road's remedies and the flasks a traveller fills on the way.
        offer(ItemCategoryConsumable,ConsumableVigorTonic);
        offer(ItemCategoryConsumable,ConsumableFocusDraught);
        offer(ItemCategoryConsumable,ConsumableLifePotion);
        offer(ItemCategoryMaterial,MaterialItemFlask,ItemMaterialGlass);
        break;
    }
    if (stage==5 && job==2)offer(ItemCategoryMaterial,MaterialItemYarn,ItemMaterialSilk);
}
const wchar_t *portLine(int tag,int facts)
{
    const bool east=(facts&8)!=0;
    switch(tag&255) {
    case 0: return (facts&16)?L"Bram and Sorrel brought the medicine in. The cart is by the Fold gate. I have red bottles on the counter.":
        east?L"Alder sent us rope. Our quarry glass rides back along the Crown track.":L"I keep the alder trunks dry. Nell needs straight ones when the driver comes home.";
    case 1: return (facts&32)?L"The marsh caps are good today. The broth's ready by the oven.":
        (facts&64)?L"The grain dries in a day here. Try a bowl of savanna hash before the road.":
        east?L"The stone oven holds heat all night. Sori keeps an extra bowl for the glass crew.":L"I kept the camp pot when we built the inn. Its handle fits the old hearth.";
    case 2: return east?L"The dark glass is local. The stamped crate at the council travels free; these cuts are for your workbench.":
        L"Our looms use the wagon yarn. Nell sets aside a signed load for Glass Reach.";
    case 3: return east?L"Tap the Ironhand mace against your shield. Hear that ring? That's glass-furnace iron.":
        L"Bram needs axe heads and iron tyres. I put the offcuts on the counter for travelers.";
    case 4: return east?L"The masons copied our hall doors. Take their plans west from the council crate.":
        L"The Fold sent builders east. The plan rolls travel on their own seal now.";
    default:return east?L"Both councils signed. Follow the brass-tipped fingers toward the Crown; our envoys carry the same charter.":
        L"Bram's old tracks still lead to the culvert. The charter road keeps going far past Glass Reach.";
    }
}

const wchar_t *pilgrimLine(int tag)
{
    int f=(tag>>8)&255;
    switch(tag&255) {
    case GlassTrader:
        if ((f&3)==3 && !(f&128)) return L"Bram has his axle back. The red bottles stay with his cart until Sorrel reaches the Fold.";
        return wagonFare(false,(f&4)!=0,(f&128)!=0);
    case WagonHost:
        if ((f&3)==3 && !(f&128) && (f&4)) return L"Bram's headed west. One raw mushroom buys a hot skewer here.";
        return wagonFare(true,(f&4)!=0,(f&128)!=0);
    case FreightHorse: return f&128?L"Sorrel noses an empty nosebag beside the unloaded cart.":L"Sorrel keeps pace with the red axle, the saddlebags bumping against her flanks.";
    case LostDriver:
        if (f&128) return f&64?L"Sorrel brought the medicine home. Drop a raw mushroom for her here and I'll trade you a red bottle.":L"We are home. The spare bottles are gone. Ivo keeps the rest on his counter.";
        if ((f&3)==3) return L"The tally reached the Fold. Follow the red axle and Sorrel west. The medicine is still aboard.";
        if (f&1) return L"I can mend the axle. Bring the stamped freight from the thieves' cache to either council and they'll clear my cart for the road.";
        // A traveler who has already stopped here is remembered.
        if (f&8) return L"You're back. The scrape past my wheel still leads to the stolen case.";
        return L"That scrape past my wheel leads to the stolen case. Clear the thieves and come back.";
    case RivalBlade:
        if(eddaFell(f>>4))return L"The violet seam is mine. Step back from my blade.";
        if((f>>4)==Seeking && (f&8))return L"You again. We still mean to reach the culvert first.";
        return (f>>4)==Seeking?L"Pell and I are racing the old culvert. We heard someone in its mouth.":
            L"Pell kept a light on my blade all the way out. I can guard the culvert now.";
    case RivalMedic:
        switch(f>>4) {
        case RecruitedAfterFall:return L"I kept Edda's lantern. If we pass the culvert again, look for the violet steel.";
        case Recruited:return L"Edda has the culvert watch. My staff travels with the one who shared that supper.";
        case Corrupted:return L"The violet seam took Edda. Her old blade is black. Leave me a roasted mushroom and I'll go with you.";
        case Rescued:return L"Edda made it out. Let her take the watch. Share a roasted mushroom and I'll carry my staff with you.";
        default:return f&8?L"We met on this road before. Edda still wants the culvert. Red Axle is in the way.":
                           L"Edda is taking us into the culvert. Get us past Red Axle.";
        }
    default: return L"We build when the council has news or supplies. Drop distant glass, freight, plans or a charter beside its table.";
    }
}
const wchar_t *officeLabel(int tag,long long view)
{
    int role=tag&255;
    if(role==Supply) return tag==(RoadOfficeTag|Supply) && view>1 ?
        L"Collect outgoing freight; trade a mushroom with Bram for a red bottle" : L"Collect the outgoing load for the other council";
    if(role==CargoCache) {
        if(view&FreightSigned)return L"The freight has reached the council";
        if(view&CargoTaken)return L"Check the thieves' freight cache";
        return L"Recover Bram's stolen freight";
    }
    if(role==Wayhouse) {
        if(view>1)return L"Take a traveler's supper from the signed wayhouse";
        if(view==1)return L"The covered shelf awaits the next glass cart";
        return L"Leave a mushroom at the wayhouse";
    }
    const wchar_t *titles[]={L"Camp council - bring Bram home",L"Hamlet council - bring distant glass",L"Trading village - recover caravan freight",L"Fortified town - bring distant plans",L"Castle city - exchange charters",L"Regional seat - read the charter"};
    return view&8?L"Construction in progress":titles[(std::min)(5,int(view)&7)];
}
const wchar_t *cargoName(const Item &item)
{
    const auto *parcel=signedRoadParcel(item.category,item.id,item.modifier);
    return parcel?parcel->label[(item.modifier>>4)&1]:nullptr;
}
} }

#include "CountryCircuits.inl"
