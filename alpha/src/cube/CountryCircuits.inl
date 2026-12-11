// Included alongside the older named Crown-road travelers. A zone owns only
// the descriptions of actual surveyed roads that enter its neighborhood.
#include <map>
#include <cstdio>
namespace cube::country {
namespace {
using Point=plasma::Vector<3,Fixed>;
constexpr int Hour=3600000;
struct Target {float mile;int watch;};
bool fieldTrip(const Road &r){return ((r.salt>>11)%4)==0;}
float surveyMile(const Road &r){return r.length*(.39f+.19f*((r.salt>>17)&255)/255.f);}
Target timetable(const Road &r,int time,int role) {
    if(role!=Carrier) {
        const float goal=surveyMile(r);
        const int starts=(8+int((r.salt>>14)%2))*Hour+(role==Guide?45000:0);
        const int walk=std::clamp(int(goal*2900),16*60000,3*Hour);
        if(time<starts || time>=starts+2*walk+Hour)return {0,AtFirstGate};
        if(time<starts+walk)return {goal*float(time-starts)/walk,Outward};
        if(time<starts+walk+Hour)return {goal,AtRemains};
        return {goal*(1.f-float(time-starts-walk-Hour)/walk),Homeward};
    }
    const int opens=(6+int(r.salt%2))*Hour+int((r.salt>>8)%45)*60000;
    const int trip=std::clamp(int(r.length*2850.f),18*60000,4*Hour);
    const int leaves=opens+trip+Hour;
    if(time<opens || time>=leaves+trip)return {0,AtFirstGate};
    if(time<opens+trip)return {r.length*float(time-opens)/trip,Outward};
    if(time<leaves)return {r.length,AtSecondGate};
    return {r.length*(1.f-float(time-leaves)/trip),Homeward};
}
// A few surveyed roads also carry an independent adventuring party: two or
// three armed travelers on their own errand between the two gates. One road in
// five has a company, and it walks on one day in six, alternating direction,
// so most roads are empty and a party is met only now and then.
bool rivalRoad(const Road &r){return ((r.salt>>9)%5)==2;}
bool rivalDay(const Road &r,int day){return day>=3 && (unsigned(day)+(r.salt>>25))%6==0;}
int rivalSize(const Road &r){return 2+int((r.salt>>27)&1);}
bool rivalOutward(const Road &r,int day){return ((unsigned(day)+(r.salt>>25))/6)%2==0;}
Target rivalTimetable(const Road &r,int day,int time,int role) {
    const bool outward=rivalOutward(r,day);
    // The company leaves together; the second and third keep a few strides back.
    const int starts=(7+int((r.salt>>3)%4))*Hour+int((r.salt>>5)%40)*60000+(role-RivalLead)*20000;
    const int trip=std::clamp(int(r.length*3100.f),20*60000,5*Hour);
    float f=0.f;int watch=outward?AtFirstGate:AtSecondGate;
    if(time>=starts+trip){f=1.f;watch=outward?AtSecondGate:AtFirstGate;}
    else if(time>=starts){f=float(time-starts)/trip;watch=outward?Outward:Homeward;}
    return {outward?r.length*f:r.length*(1.f-f),watch};
}
// The day after a walk the company rests at the gate it reached: the town's
// people see them about, and a traveler can find them there.
bool rivalRest(const Road &r,int day){return !rivalDay(r,day) && rivalDay(r,day-1);}
Target plan(const Road &r,int day,int time,int role) {
    if(rival(role) && rivalRest(r,day))return rivalTimetable(r,day-1,24*Hour,role);
    return rival(role)?rivalTimetable(r,day,time,role):timetable(r,time,role);
}
struct Sample {int x,y,z;float sideX,sideY;};
Sample pointAt(const Road &r,float mile) {
    auto end=std::lower_bound(r.knots.begin()+1,r.knots.end(),mile,[](const Knot &a,float b){return a.mile<b;});
    if(end==r.knots.end())end=r.knots.end()-1;
    const auto &a=*(end-1),&b=*end;
    const float run=(std::max)(.01f,b.mile-a.mile),f=std::clamp((mile-a.mile)/run,0.f,1.f);
    return {a.x+int(std::lround((b.x-a.x)*f)),a.y+int(std::lround((b.y-a.y)*f)),
            a.z+int(std::lround((b.z-a.z)*f)),(a.y-b.y)/run,(b.x-a.x)/run};
}
bool foot(World &w,const Sample &s,int side,Point &out) {
    static constexpr int offsets[]={2,0,4,-2,6,-4,9,-8,13,-13,18,-18,24,-24};
    for(int offset:offsets) {
        int x=s.x+int(std::lround(s.sideX*offset*side)),y=s.y+int(std::lround(s.sideY*offset*side));
        auto *z=w.zone(x/256,y/256);
        if(!z)continue;
        for(int delta:{0,1,-1,2,-2,3,-3,4,-4,6,-6,8,-8}) {
            int ground=s.z+delta;
            if(w.getBlock(x,y,ground,z).blockType()!=BlockRoad)continue;
            if(w.getBlock(x,y,ground+1,z).blockType()!=BlockAir ||
               w.getBlock(x,y,ground+2,z).blockType()!=BlockAir ||
               w.getBlock(x,y,ground+3,z).blockType()!=BlockAir)continue;
            out={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(ground+1)+.08f};return true;
        }
    }
    return false;
}
std::string personName(unsigned salt,int role) {
    static constexpr const char *first[]={"Riva","Daro","Avel","Nima","Senn","Val","Kiri","Orla","Rusk","Alva","Tern","Mila","Jem","Una","Sila","Bram"};
    static constexpr const char *house[]={"Merrow","Flint","Reed","Venn","Larch","Dale","Cray","Yew","Dun","Moss","Brill","Atter","Vine","Orr","Vale","Sorrel"};
    return std::string(first[((salt>>5)+role*7)&15])+" "+house[((salt>>15)+role*9)&15];
}
}
#include "CountryReceivers.inl"
namespace {
#include "CountryCompanies.inl"
class LaneWalk:public Behavior {
public:
    LaneWalk(std::shared_ptr<const Road> road,int role,float first):road(std::move(road)),role(role),mile(first){}
    Behavior *clone()override{return new LaneWalk(*this);}
    bool Update(Creature *actor,World *w,int step,ServerUpdates *out)override {
        if(w->m_client || !out)return false;
        if(actor->m_entityData.hp<=0) {
            // A carrier who falls with the bundle on an ambushed road loses the load.
            if(role==Carrier && ambushed==w->m_day && deliveredDay!=w->m_day && lostWritten!=w->m_day) {
                lostWritten=w->m_day;loseLoad(*w,*road);
            }
            return false;
        }
        if((clock+=step)<350)return true;
        const int elapsed=clock;clock=0;
        auto &body=actor->m_entityData;
        Target target=plan(*road,w->m_day,w->m_time,role);
        int standingTag=0;
        if(rival(role)) {
            // Off their walking day the company keeps to where it stopped.
            if(!rivalDay(*road,w->m_day))target={mile,target.watch};
            const bool fighting=actor->m_opponentId || !actor->m_aggro.empty();
            if(fighting) {
                if(guard.Update(actor,w,elapsed,out))return true;
            }
            if((lookMs+=elapsed)>1250) {
                lookMs=0;
                // Armed travelers take on what attacks the road near them, and a
                // company that counts a traveler as a friend answers what attacks them.
                for(const auto &entry:w->m_creatures) {
                    auto *foe=entry.second;
                    if(!foe || foe->m_entityData.hostilityType!=HostilityEnemy || foe->m_entityData.hp<=0)continue;
                    const bool onRoad=plasma::Vector<3,float>(foe->m_entityData.position-body.position).squaredLength()<=10*10;
                    bool onFriend=false;
                    for(const auto &threat:foe->m_aggro) {
                        auto *guest=w->creatureByID(threat.first);
                        if(!guest || guest->m_entityData.hostilityType!=HostilityPlayer || guest->m_entityData.hp<=0 ||
                           plasma::Vector<3,float>(guest->m_entityData.position-body.position).squaredLength()>18*18 ||
                           plasma::Vector<3,float>(foe->m_entityData.position-guest->m_entityData.position).squaredLength()>14*14)continue;
                        auto *h=history(*w,*guest);if(!h)continue;
                        const auto &record=h->past.entry[page(*h,road->identity)];
                        if(record.road==road->identity && friends(record)){onFriend=true;break;}
                    }
                    if((!onRoad && !onFriend) || !w->inRange(actor->sightPosition(),foe->sightPosition(),false,onFriend?20.f:11.f))continue;
                    actor->m_aggro[foe->m_id]=2.f;foe->m_aggro[actor->m_id]=2.f;break;
                }
            }
        } else if(role!=Carrier) {
            if((unsigned(w->m_day)+(road->salt>>20))%3!=0)target={0,AtFirstGate};
            if(actor->m_opponentId || !actor->m_aggro.empty()) {
                if(guard.Update(actor,w,elapsed,out))return true;
            }
            const auto origin=pointAt(*road,surveyMile(*road));
            auto *field=w->zone(origin.x/256,origin.y/256);
            const auto *site=field?remains(*field,*road):nullptr;
            if(target.watch==AtRemains && site) {
                target.mile=site->mile;
                if(std::abs(mile-target.mile)<4) {
                    const auto &relic=field->m_objects[site->index];
                    const auto lane=pointAt(*road,target.mile);
                    const float dx=float(Fixed(lane.x)+.5f-relic.position[0]);
                    const float dy=float(Fixed(lane.y)+.5f-relic.position[1]);
                    const float len=(std::max)(1.f,std::hypot(dx,dy));
                    Point stand=relic.position;
                    const float setback=role==Reader?1.7f:3.6f;
                    const float side=role==Reader?0.f:1.4f;
                    stand[0]+=Fixed((dx*setback-dy*side)/len);stand[1]+=Fixed((dy*setback+dx*side)/len);
                    if(plasma::Vector<3,float>(body.position-stand).squaredLength()>1.4f*1.4f) {
                        WalkPathBehavior walk(1.f);walk.m_timer=0;walk.m_path.push_back(stand);walk.Update(actor,w,elapsed,out);
                    } else {
                        body.acceleration={0,0,0};body.questZone[2]=Tag|(AtRemains<<4)|role;
                        body.rotation[2]=float(std::atan2(role==Reader?dx:-dx,role==Reader?-dy:dy)*57.29578);
                        if(role==Reader) {
                            const int previous=surveyMs;surveyMs+=elapsed;
                            if(previous/1550!=surveyMs/1550 && surveyedDay!=w->m_day) {
                                ServerUpdates::ParticlePacket dust;dust.type=ParticleLitCube;dust.position=relic.position;
                                dust.position[0]+=Fixed(.65f*dx/len);dust.position[1]+=Fixed(.65f*dy/len);dust.position[2]+=.85f;
                                dust.color={.25f,.22f,.19f,.68f};dust.acceleration={0,0,-.45f};
                                dust.spread=.25f;dust.count=2;dust.size=.045f;out->particles.push_back(dust);
                                ServerUpdates::SoundPacket rub;rub.sound=SoundCraft;rub.pitch=.66f;rub.volume=.12f;
                                rub.position=dust.position;out->sounds.push_back(rub);
                            }
                            if(surveyMs>4600 && surveyedDay!=w->m_day && signSurvey(*w,*road,false))surveyedDay=w->m_day;
                        } else if((lookMs+=elapsed)>1250) {
                            lookMs=0;
                            for(const auto &entry:w->m_creatures) {
                                auto *foe=entry.second;
                                if(!foe || foe->m_entityData.hostilityType!=HostilityEnemy || foe->m_entityData.hp<=0 ||
                                   plasma::Vector<3,float>(foe->m_entityData.position-stand).squaredLength()>9*9 ||
                                   !w->inRange(actor->sightPosition(),foe->sightPosition(),false,10))continue;
                                actor->m_aggro[foe->m_id]=2.f;foe->m_aggro[actor->m_id]=2.f;break;
                            }
                        }
                    }
                    return true;
                }
            }
            if(role==Reader && target.watch==AtFirstGate && mile<4 && filedDay!=w->m_day &&
               w->m_time>=10*Hour && filingMinute!=w->m_time/60000) {
                filingMinute=w->m_time/60000;
                if(signSurvey(*w,*road,true))filedDay=w->m_day;
            }
        }
        if(role==Carrier)watchEscort(*w,*actor,target,elapsed);
        const auto approach=pointAt(*road,road->length-29.f);
        auto *destination=w->zone(approach.x/256,approach.y/256);
        auto *receiver=destination?station(*destination,*road,Receiver):nullptr;
        if(role==Carrier && receiver && target.watch!=Homeward && target.mile>=receiver->mile-1 &&
           std::abs(mile-receiver->mile)<5.f && deliveredDay!=w->m_day) {
            const auto &shelf=destination->m_objects[receiver->index].position;
            const auto rut=pointAt(*road,receiver->mile);
            const float dx=float(Fixed(rut.x)+.5f-shelf[0]),dy=float(Fixed(rut.y)+.5f-shelf[1]);
            const float len=(std::max)(1.f,std::hypot(dx,dy));
            const Point stand={shelf[0]+Fixed(2.3f*dx/len),shelf[1]+Fixed(2.3f*dy/len),shelf[2]};
            if(plasma::Vector<3,float>(stand-body.position).squaredLength()>2.3f*2.3f) {
                WalkPathBehavior walk(1.f);walk.m_timer=0;walk.m_path.push_back(stand);walk.Update(actor,w,elapsed,out);
            } else {
                body.acceleration={0,0,0};body.rotation[2]=std::atan2(-dx,dy)*57.29578f;
                if((unloading+=elapsed)>=1400 && deposit(*w,*destination,*receiver,*road,*actor,*out)) {
                    deliveredDay=w->m_day;
                    payEscort(*w,*actor,*out);
                }
            }
            return true;
        }
        // A hurt carrier stops on the verge to bind up and catch breath before
        // going on; an escort can stand over the bundle until it rises.
        if(role==Carrier && target.watch==Outward && deliveredDay!=w->m_day) {
            if(restMs>0 && actor->m_aggro.empty()) {
                restMs-=elapsed;body.acceleration={0,0,0};body.currentAbility=AbilitySit;
                body.hp=(std::min)(actor->maxHP(),body.hp+actor->maxHP()*.025f);
                return true;
            }
            if(rests<2 && body.hp<actor->maxHP()*.45f && actor->m_aggro.empty() && !actor->m_opponentId) {
                restMs=14000;++rests;return true;
            }
        }
        const float gap=target.mile-mile;
        float next=mile+std::clamp(gap,-3.8f,3.8f);
        Point place;
        const int side=target.watch==Homeward?-1:1;
        if(!foot(*w,pointAt(*road,next),side,place)) {
            // 2.2.17 (the player: travellers "just standing" on the road): no road block under the next
            // step (trees over the track, a cut, a bank) stopped the walker there for the rest of the
            // leg. A shorter or a longer step is tried, and failing those the line of the road itself.
            bool found=false;
            for(const float f:{.5f,.25f,1.6f,2.2f}) {
                const float m=std::clamp(mile+(next-mile)*f,0.f,road->length);
                if(foot(*w,pointAt(*road,m),side,place)){next=m;found=true;break;}
            }
            if(!found) {
                const auto line=pointAt(*road,next);
                place={Fixed(line.x)+.5f,Fixed(line.y)+.5f,Fixed(line.z+1)+.08f};
            }
        }
        // 2.2.17: a step the walk gave up on (WalkPathBehavior: no headway) is counted as made, so the
        // walker goes on along the road rather than standing at the obstacle.
        const bool passed=WalkPathBehavior::blocked(actor,w,place);
        const bool here=passed || plasma::Vector<3,float>(place-body.position).squaredLength()<=1.9f*1.9f;
        if(here)mile=next;
        if(!here || std::abs(gap)>2.f) {
            if(body.currentAbility==AbilitySit)body.currentAbility=AbilityNone;
            if(!passed){WalkPathBehavior walk(1.15f);walk.m_timer=0;walk.m_path.push_back(place);walk.Update(actor,w,elapsed,out);}
        } else {
            body.acceleration={0,0,0};
            if(target.watch==AtFirstGate && (w->m_time<6*Hour || w->m_time>=20*Hour))body.currentAbility=AbilitySit;
            // 2.2.17: waiting at a gate by day they sit about it for a spell, then stand and stretch,
            // in turns (about two game hours sitting to one standing), not a whole day on their feet.
            else if(target.watch==AtFirstGate || target.watch==AtSecondGate)
                body.currentAbility=(unsigned(w->m_time/(Hour/2))+unsigned(actor->m_id))%3u!=0u?AbilitySit:AbilityNone;
            // A resting company sits about its gate through the evening.
            if(rival(role) && rivalRest(*road,w->m_day) && w->m_time>=17*Hour)body.currentAbility=AbilitySit;
        }
        const int phase=role==Carrier && deliveredDay==w->m_day && gap>=0?AtSecondGate:mile<4 && here?AtFirstGate:mile>road->length-4 && here?AtSecondGate:gap<0?Homeward:Outward;
        if(role==Carrier && target.watch==AtFirstGate)rests=0;
        if(role==Carrier)standingTag=(ambushBeaten==w->m_day?AmbushBeaten:0)|(w->m_day-lostDay(*w,*road)<=3?LoadLost:0);
        body.questZone[2]=Tag|(phase<<4)|role|(role==Carrier && deliveredDay!=w->m_day && phase!=AtFirstGate?0x100:0)|
            (role==Carrier && escortedDay==w->m_day?0x200:0)|standingTag;
        return true;
    }
    // A traveler who walks beside a loaded carrier for most of the outward
    // trip is an escort. The road's own hostiles notice the pair and come for
    // the bundle; seeing it delivered earns a small purse from the far gate.
    void watchEscort(World &w,Creature &carrier,const Target &target,int elapsed) {
        if(target.watch!=Outward || deliveredDay==w.m_day) {
            if(target.watch==AtFirstGate){tripMs=escortMs=0;escortId=0;}
            return;
        }
        tripMs+=elapsed;
        const auto &body=carrier.m_entityData;
        long long nearest=0;float best=14.f*14.f;
        for(auto id:w.m_fieldTravelers) {
            auto *p=w.creatureByID(id);
            if(!p || p->m_entityData.hp<=0 || p->m_entityData.hostilityType!=HostilityPlayer)continue;
            const float d=plasma::Vector<3,float>(p->m_entityData.position-body.position).squaredLength();
            if(d<best){best=d;nearest=id;}
        }
        if(!nearest)return;
        if(escortId!=nearest){escortId=nearest;}
        escortMs+=elapsed;
        // On one escorted trip in two the road is watched: two or three bandits
        // wait a little way ahead on a seeded stretch and go for the bundle.
        const float stretch=road->length*(.3f+.35f*float((road->salt>>13)&63)/63.f);
        if(ambushed!=w.m_day && escortMs>20000 && mile>=stretch && mile<road->length-40.f &&
           wollay::landHash(road->salt,w.m_day,0x616d)%2u==0) {
            ambushed=w.m_day;
            const auto *escort=w.creatureByID(nearest);
            const int level=(std::max)(body.level,escort?int(escort->m_entityData.level):1);
            const int count=2+int((wollay::landHash(road->salt,w.m_day,0x616e)>>5)&1);
            for(int i=0;i<count;++i) {
                Point at;
                if(foot(w,pointAt(*road,(std::min)(road->length-8.f,mile+16.f+i*1.6f)),(i&1)?-1:1,at))
                    ambusher(w,*road,i,level,at,carrier.m_id,nearest);
            }
        }
        if((threatMs+=elapsed)<1500)return;
        threatMs=0;
        for(const auto &entry:w.m_creatures) {
            auto *foe=entry.second;
            if(!foe || foe->m_entityData.hostilityType!=HostilityEnemy || foe->m_entityData.hp<=0 ||
               !foe->m_aggro.empty() ||
               plasma::Vector<3,float>(foe->m_entityData.position-body.position).squaredLength()>11*11 ||
               !w.inRange(carrier.sightPosition(),foe->sightPosition(),false,12))continue;
            foe->m_aggro[carrier.m_id]=1.5f;break;
        }
    }
    void payEscort(World &w,Creature &carrier,ServerUpdates &out) {
        const int walked=tripMs;
        const bool kept=walked>=60000 && escortMs*2>=walked;
        tripMs=escortMs=0;
        auto *escort=escortId?w.creatureByID(escortId):nullptr;escortId=0;
        if(!kept || !escort || escort->m_entityData.hp<=0 ||
           plasma::Vector<3,float>(escort->m_entityData.position-carrier.m_entityData.position).squaredLength()>18*18)return;
        escortedDay=w.m_day;
        // A load brought through an ambush earns the far gate's whole thanks.
        int beaten=0;
        if(ambushed==w.m_day) {
            beaten=1;
            for(int i=0;i<3;++i)if(auto *b=w.creatureByID(banditId(*road,i)))if(b->m_entityData.hp>0)beaten=0;
            if(beaten)ambushBeaten=w.m_day;
        }
        Item purse;purse.category=ItemCategoryCoin;purse.id=CoinCoin;
        purse.material=ItemMaterialSilver;purse.level=short(1+int(road->length/400.f)+(beaten?3:0));
        std::set<Zone*> changed;
        w.dropReservedItem(purse,carrier.m_entityData.position,0.f,.8f,&changed,escort);
        for(auto *z:changed){z->m_modified=true;out.items.emplace_back(*z);}
    }
    std::shared_ptr<const Road> road;
    CombatBehavior guard{12.f};int surveyMs=0,surveyedDay=-1,filedDay=-1,filingMinute=-1,lookMs=0;
    int role,clock=0,deliveredDay=-1,unloading=0;float mile;
    int tripMs=0,escortMs=0,threatMs=0,escortedDay=-1;long long escortId=0;
    int ambushed=-1,ambushBeaten=-1,lostWritten=-1,restMs=0,rests=0;
};
void bring(World &w,const std::shared_ptr<const Road> &road,int role,const Target &target,const Point &p) {
    const auto id=road->identity+role;
    if(w.creatureByID(id))return;
    const unsigned face=road->salt^(0x85ebca6bu*unsigned(role));
    Creature::PlayerData style;
    style.race=(face&16)?CharacterRaceChoiceHuman:CharacterRaceChoiceDwarf;
    style.gender=(face>>3)&1;style.face=int((face>>7)%100);style.haircut=int((face>>16)%100);
    style.hairColor={static_cast<unsigned char>(65+((face>>8)&63)),static_cast<unsigned char>(45+((face>>15)&31)),
                     static_cast<unsigned char>(36+((face>>21)&31))};
    Spawn dress;
    dress.race=(style.race==CharacterRaceChoiceHuman?RaceHumanMale:RaceDwarfMale)+style.gender;
    dress.classType=ClassNone;dress.level=1;fillAppearance(dress.race,dress.appearance,&style);
    auto *actor=new Creature(id);actor->reset();
    auto &body=actor->m_entityData;
    body.race=dress.race;body.appearance=dress.appearance;body.classType=dress.classType;
    // A carrier is sturdy enough to survive a short ambush while an escort answers it.
    body.hostilityType=HostilityFriendlyNpc;body.level=role==Carrier?dress.level+1+int(road->salt%3):3+int((road->salt>>23)%5);
    if(role==Guide) {
        body.classType=ClassRanger;auto &bow=body.equipment.weaponRight;
        bow.category=ItemCategoryWeapon;bow.id=WeaponBow;bow.material=ItemMaterialWood;bow.level=body.level;
        bow.modifier=int(road->salt&0x7fff);
    }
    if(rival(role)) {
        // Each company has its own seeded make-up and kit: a front fighter, a
        // second of another calling and sometimes a third.
        body.level=4+int((road->salt>>23)%6);
        static constexpr int callings[]={ClassWarrior,ClassRanger,ClassMage,ClassRogue};
        const int calling=callings[(int((road->salt>>19)&3)+(role-RivalLead)*(1+int((road->salt>>21)&1)))&3];
        body.classType=calling;
        auto &right=body.equipment.weaponRight,&left=body.equipment.weaponLeft;
        right.category=left.category=ItemCategoryWeapon;right.level=left.level=body.level;
        right.modifier=left.modifier=int((road->salt>>role)&0x7fff);
        right.rarity=(road->salt>>29)&1?ItemRarityGreen:ItemRarityWhite;
        if(calling==ClassWarrior) {
            right.id=(face>>2)&1?WeaponSword:WeaponAxe;right.material=ItemMaterialIron;
            left.id=WeaponShield;left.material=ItemMaterialIron;
        } else if(calling==ClassRanger) {
            right.id=(face>>2)&1?WeaponBow:WeaponCrossbow;right.material=ItemMaterialWood;left=Item();
        } else if(calling==ClassMage) {
            right.id=(face>>2)&1?WeaponStaff:WeaponWand;right.material=ItemMaterialWood;left=Item();
        } else {
            right.id=left.id=WeaponDagger;right.material=left.material=ItemMaterialIron;
        }
        auto &coat=body.equipment.chest,&pads=body.equipment.shoulder;
        coat.category=ItemCategoryChest;pads.category=ItemCategoryShoulder;
        coat.level=pads.level=body.level;
        coat.material=pads.material=calling==ClassWarrior?ItemMaterialIron:calling==ClassMage?ItemMaterialSilk:
            calling==ClassRanger?ItemMaterialLinen:ItemMaterialCotton;
        if(!((face>>4)&1))pads=Item();
    }
    body.questZone={road->firstSeed,road->secondSeed,Tag|(target.watch<<4)|role};
    body.position=body.origin=p;body.hp=actor->maxHP();
    body.spawnSlot={int(p[0])/256,int(p[1])/256,-2-int((id^(id>>27))&0x3fffffff)};
    auto name=personName(road->salt,role);strncpy_s(body.name,name.c_str(),_TRUNCATE);
    actor->m_despawnDistance=110;
    auto *walk=new LaneWalk(road,role,target.mile);
    if(role==Carrier) {
        Loads state;
        if(readLoads(w,*road,state) && state.day==w.m_day)walk->deliveredDay=w.m_day;
        else if(target.watch!=AtFirstGate)body.questZone[2]|=0x100;
    }
    actor->m_behavior=walk;w.m_creatures[id]=actor;
}
}
void retain(Roads &out,const roads::Route &r,int seed,int zx,int zy) {
    const unsigned salt=wollay::landHash(seed^r.a.plan.key,r.b.plan.cx,r.b.plan.cy);
    if(salt%3!=0 || r.points.size()<7)return;
    if(wollay::crownCivicGround(r.a.plan.cx,r.a.plan.cy) || wollay::crownCivicGround(r.b.plan.cx,r.b.plan.cy))return;
    const int mx=zx+128,my=zy+128;
    bool present=false;
    for(size_t i=1;i<r.points.size() && !present;++i) {
        const auto &a=r.points[i-1],&b=r.points[i];
        present=(std::min)(a.x,b.x)<=mx+153 && (std::max)(a.x,b.x)>=mx-153 &&
                (std::min)(a.y,b.y)<=my+153 && (std::max)(a.y,b.y)>=my-153;
    }
    if(!present)return;
    const auto crown=wollay::crownPlan(seed,true);
    for(const auto &pt:r.points)
        if(wollay::pilgrimEdge(crown,wollay::crownLocal(crown,int(pt.x),int(pt.y)))<wollay::PilgrimCatchment+24)return;
    auto lane=std::make_shared<Road>();
    lane->ax=r.a.plan.cx;lane->ay=r.a.plan.cy;lane->bx=r.b.plan.cx;lane->by=r.b.plan.cy;
    lane->firstSeed=r.a.nameSeed;lane->secondSeed=r.b.nameSeed;
    lane->firstSize=r.a.plan.size;lane->secondSize=r.b.plan.size;lane->salt=salt;
    const int direction=(r.b.rx-r.a.rx+2)*5+r.b.ry-r.a.ry+2;
    lane->identity=0x4357000000000000ll|(static_cast<long long>(r.a.rx)<<24)|
                   (static_cast<long long>(r.a.ry)<<10)|(direction<<4);
    lane->length=0;
    for(const auto &p:r.points) {
        Knot here{int(std::lround(p.x)),int(std::lround(p.y)),int(std::lround(p.z)),0};
        if(!lane->knots.empty()) {
            const auto &old=lane->knots.back();const float d=std::hypot(float(here.x-old.x),float(here.y-old.y));
            if(d<.5f)continue;
            lane->length+=d;
        }
        here.mile=lane->length;lane->knots.push_back(here);
    }
    if(lane->length>=360 && lane->knots.size()>=3)out.push_back(lane);
}
namespace {
LaneWalk *member(Creature *c) {
    if(!c || c->m_entityData.hp<=0)return nullptr;
    const int tag=c->m_entityData.questZone[2];
    if(!traveller(tag) || !rival(job(tag)))return nullptr;
    return dynamic_cast<LaneWalk*>(c->m_behavior);
}
void answer(World &w,Creature &p,long long speaker,const Road &r,int state,int bits,ServerUpdates &out) {
    ServerUpdates::ScarPassage e{};e.reply=CompanyReply;e.player=p.m_id;e.anchor=speaker;
    e.layer=bits;e.move=state;e.depth=w.m_day;e.worldSeed=w.getSeed();
    e.deepest=rivalOutward(r,w.m_day)?r.secondSeed:r.firstSeed;
    out.scarPassages.push_back(e);
}
bool aheadOfCaptain(World &w,const Road &r,float margin) {
    if(!rivalRoad(r) || !rivalDay(r,w.m_day))return false;
    const float goal=rivalOutward(r,w.m_day)?r.length:0.f;
    auto *body=w.creatureByID(r.identity+RivalLead);
    if(body) {
        auto *walk=member(body);
        return walk && std::abs(goal-walk->mile)>margin;
    }
    return std::abs(goal-rivalTimetable(r,w.m_day,w.m_time,RivalLead).mile)>margin;
}
void gateVisitors(World &w,Zone &z,const Road &r,ServerUpdates &out) {
    if(!rivalRoad(r) || !rivalDay(r,w.m_day))return;
    const auto gate=pointAt(r,rivalOutward(r,w.m_day)?r.length:0.f);
    if(gate.x/256!=z.m_position[0] || gate.y/256!=z.m_position[1] || !aheadOfCaptain(w,r,14.f))return;
    for(auto id:w.m_fieldTravelers) {
        auto *p=w.creatureByID(id);
        if(!p || p->m_entityData.hostilityType!=HostilityPlayer || p->m_entityData.hp<=0 || p->isGliding())continue;
        const auto &at=p->m_entityData.position;
        if(std::hypot(int(at[0])-gate.x,int(at[1])-gate.y)>15.f || std::abs(int(at[2])-gate.z)>12)continue;
        auto *h=history(w,*p);if(!h)continue;
        const int i=page(*h,r.identity);const auto &s=h->past.entry[i];
        if(s.road!=r.identity || h->raceDay[i]!=w.m_day || s.lastBested>=w.m_day)continue;
        Point ground;
        if(!foot(w,gate,rivalOutward(r,w.m_day)?1:-1,ground) ||
           std::abs(float(at[2]-ground[2])-p->m_entityData.appearance.size[2]*.5f)>2.5f ||
           !w.interactionLine(p->sightPosition(),ground+Point(0,0,1),16.f))continue;
        if(remember(w,*p,r.identity,Arrive))answer(w,*p,0,r,Won,0,out);
    }
}
}
void sharedFoe(World &w,Creature &attacker,Creature &foe) {
    if(w.m_client || foe.m_entityData.hostilityType!=HostilityEnemy)return;
    auto *guest=&attacker;
    if(guest->m_entityData.hostilityType!=HostilityPlayer) {
        guest=w.creatureByID(attacker.m_entityData.ownerId);
        if(!guest || guest->m_entityData.hostilityType!=HostilityPlayer || guest->m_petId!=attacker.m_id)return;
    }
    if(guest->m_entityData.hp<=0 || plasma::Vector<3,float>(guest->m_entityData.position-foe.m_entityData.position).squaredLength()>50*50)return;
    auto witness=[&](long long id) {
        auto *body=w.creatureByID(id);auto *walk=member(body);
        if(!walk || (body->m_opponentId!=foe.m_id && !body->m_aggro.count(foe.m_id)) ||
           !w.interactionLine(body->sightPosition(),foe.sightPosition(),30.f))return;
        remember(w,*guest,walk->road->identity,Help);
    };
    witness(foe.m_opponentId);
    for(const auto &threat:foe.m_aggro)if(threat.first!=foe.m_opponentId)witness(threat.first);
}
void companyTalk(World &w,Creature &p,const Interaction &a,ServerUpdates &out) {
    if(w.m_client || p.m_entityData.hp<=0 || p.m_entityData.hostilityType!=HostilityPlayer ||
       std::memcmp(a.homeOwner,p.m_legacySeal.data(),16)!=0)return;
    const auto id=(static_cast<unsigned long long>(unsigned(a.position[1]))<<32)|unsigned(a.position[0]);
    auto *body=w.creatureByID(id);auto *walk=member(body);
    if(!walk || !w.interactionLine(p.sightPosition(),body->sightPosition(),6.f))return;
    const auto &r=*walk->road;
    auto *h=history(w,p);
    if(!h || !remember(w,p,r.identity,Meet)){answer(w,p,id,r,Unreadable,0,out);return;}
    const int i=page(*h,r.identity);
    const bool eligible=walk->role==RivalLead && aheadOfCaptain(w,r,42.f) && !body->m_opponentId && body->m_aggro.empty();
    int state=Greeting;
    if(a.homeRevision==CompanyAccept) {
        if(a.position[2]!=w.m_day || !eligible)state=TooLate;
        else if(h->raceDay[i]==w.m_day)state=AlreadyEntered;
        else state=remember(w,p,r.identity,Accept)?Started:Unreadable;
    } else if(eligible) state=h->raceDay[i]==w.m_day?AlreadyEntered:Invitation;
    answer(w,p,id,r,state,standingBits(h->past.entry[i],w.m_day),out);
}
void stream(World &w,Zone &z,ServerUpdates *out) {
    if(w.m_client || z.m_countryRoads.empty())return;
    for(const auto &road:z.m_countryRoads) {
        if(out)gateVisitors(w,z,*road,*out);
        for(int role:{int(Carrier),int(Reader),int(Guide),int(RivalLead),int(RivalSecond),int(RivalThird)}) {
        if(rival(role)) {
            if(!rivalRoad(*road) || (!rivalDay(*road,w.m_day) && !rivalRest(*road,w.m_day)) || (role==RivalThird && rivalSize(*road)<3))continue;
        } else if(role!=Carrier && (!fieldTrip(*road) || (unsigned(w.m_day)+(road->salt>>20))%3!=0))continue;
        else if(role==Carrier && lostDay(w,*road)==w.m_day)continue; // The carrier who lost today's load stays home.
        const auto target=plan(*road,w.m_day,w.m_time,role);const auto spot=pointAt(*road,target.mile);
        if(spot.x/256!=z.m_position[0] || spot.y/256!=z.m_position[1] || w.creatureByID(road->identity+role))continue;
        bool visitorInReach=false;
        for(auto id:w.m_fieldTravelers) {
            auto *p=w.creatureByID(id);if(!p || p->m_entityData.hp<=0)continue;
            const auto &q=p->m_entityData.position;
            if(std::hypot(int(q[0])-spot.x,int(q[1])-spot.y)<94 && std::abs(int(q[2])-spot.z)<28){visitorInReach=true;break;}
        }
        Point place;
        if(visitorInReach) {
            Target arrival=target;
            if(role==Carrier && target.watch==AtSecondGate) {
                const auto a=pointAt(*road,road->length-29.f);auto *gate=w.zone(a.x/256,a.y/256);
                const auto *rack=gate?station(*gate,*road,Receiver):nullptr;
                if(rack)arrival.mile=rack->mile;
            }
            if(foot(w,pointAt(*road,arrival.mile),target.watch==Homeward?-1:1,place))bring(w,road,role,arrival,place);
        }
        }
    }
}
std::wstring line(World &w,const Creature &speaker,int personalStanding) {
    const auto &q=speaker.m_entityData.questZone;
    if(!traveller(q[2]))return {};
    const auto first=w.randomName(unsigned(q[0]),-1),second=w.randomName(unsigned(q[1]),-1);
    if(job(q[2])==Carrier && (q[2]&AmbushBeaten) && watch(q[2])!=Outward)
        return L"They were waiting for us on the road to "+second+L", and you put them down. The gate paid well for a load that came through that.";
    if(job(q[2])==Carrier && (q[2]&0x200) && watch(q[2])!=Outward)
        return L"You kept the road clear the whole way to "+second+L". The purse was the gate's thanks, not mine.";
    if(job(q[2])==Carrier && (q[2]&LoadLost) && watch(q[2])==Outward)
        return L"Walk with me if you're going to "+second+L". The last time I came this way, bandits took the load and left me in the ditch.";
    if(job(q[2])==Carrier && (q[2]&LoadLost) && watch(q[2])==AtFirstGate)
        return L"I lost a whole bundle on the road to "+second+L" not long ago. I don't go out alone now if I can help it.";
    if(loaded(q[2]) && watch(q[2])==Homeward)
        return L"I still have the bundle. I will take it back to "+first+L" and try the scales again.";
    if(loaded(q[2]) && watch(q[2])==AtSecondGate)
        return L"The load for "+second+L" is still in my hands.";
    if(rival(job(q[2]))) {
        // Their own errand, told plainly. Which way they walk names the far gate.
        const bool back=watch(q[2])==Homeward;
        const auto &from=back?second:first,&to=back?first:second;
        const unsigned goal=wollay::landHash(unsigned(q[0]),q[1],0x72766c);
        const int meets=(personalStanding>>StandingShift)&7;
        const bool friendly=(personalStanding&FriendBit)!=0,beaten=(personalStanding&BestedBit)!=0,today=(personalStanding&BestedToday)!=0;
        const bool lead=job(q[2])==RivalLead;
        const wchar_t *errand[]={L"Someone there pays for old relics.",L"There's a beast in the hills past it with a trophy on its head.",
            L"We're charting the ground on the way."};
        if(watch(q[2])==AtFirstGate || watch(q[2])==AtSecondGate) {
            const auto &here=watch(q[2])==AtFirstGate?first:second;
            if(today)return lead?L"You were standing in "+here+L" before we got here. I don't like it, but I'll drink to it.":
                L"That's the one who beat us to "+here+L". Don't let the leader hear you laugh.";
            if(friendly)return lead?L"Sit with us a while. We'd have come off worse on the road without you.":
                L"You're the one who fought beside us. There's room by the fire.";
            if(lead && meets>=2)return L"You again. We rest at "+here+L" today. By the next light we'll be gone.";
            return lead?L"We rest at "+here+L" between errands. By the next light we'll be gone again.":
                L"Our company stops at "+here+L" tonight. Ask the leader if you want our business.";
        }
        if(lead && friendly)return L"Glad it's you. We're bound for "+to+L". "+errand[goal%3]+L" Walk with us if you like.";
        if(lead && beaten && !friendly)return L"Off to "+to+L" again. I haven't forgotten who got there first last time.";
        if(lead && meets>=3)return L"Our roads keep crossing. "+to+L" is ours this time. "+errand[goal%3];
        if(!lead && friendly)return L"Good to see you on the road. Stay close if anything comes out of the grass.";
        if(!lead && beaten)return L"That's the one who beat us to the gate. Walk faster.";
        if(lead) switch(goal%3) {
        case 0:return L"We're bound for "+to+L". Someone there pays for old relics, and we mean to bring the first.";
        case 1:return L"There's a beast in the hills past "+to+L". We'll have its trophy before anyone else does.";
        default:return L"We chart the ground between "+from+L" and "+to+L". What we map, we sell.";
        }
        return job(q[2])==RivalSecond?L"Keep up or keep clear. It's a long road to "+to+L".":
            L"Don't mind them. We've been walking since "+from+L".";
    }
    if(job(q[2])==Reader)return watch(q[2])==AtRemains?
        L"Hold the sheet flat. The cuts show up white if you rub across them.":
        watch(q[2])==Homeward?L"I am taking this rubbing back to "+first+L".":L"We left "+first+L" to look for the workings beside the old road.";
    if(job(q[2])==Guide)return watch(q[2])==AtRemains?
        L"I have this side of the road. Give my partner room against the stone.":
        L"We trade turns keeping watch. We meet back at "+first+L" before dark.";
    switch(watch(q[2])) {
    case AtFirstGate:return L"I pick up my load here at "+first+L". The gate at "+second+L" is the far end of my round.";
    case AtSecondGate:return L"This is "+second+L". I turn the wrapping inside out before I walk it back to "+first+L".";
    case Homeward:return L"The load is off. I'm going back to "+first+L" along the wheel ruts.";
    default:return L"I came out of "+first+L" this morning. This bundle is for "+second+L". Walk with me if you're bound that way.";
    }
}
}
