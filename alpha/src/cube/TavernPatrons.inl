// In the large public inn. The ward still owns its work shifts, stools and
// deliveries. These are standing places, on either side of the long table.
namespace tavern_life {
constexpr int ServerTag=0x54565000, WatcherTag=ServerTag+1;
inline bool large(const TownPlan &p) {
    return organic::active(p) && settlement::tierOf(p)>=settlement::TownTier;
}

inline bool breakTime(WardRole role,int hour,int decision) {
    switch(role) {
    case Scout:case Wayfarer:return hour==9 || hour==13;
    case PitPorter:case Lampwright:return hour==7 || (hour==16 && decision<0);
    case Mender:case Apprentice:return hour==11 || hour==18;
    default:return false;
    }
}

inline bool atTable(WardRole role,WardPoint target) {
    if(!same(target,wardSeatA) && !same(target,wardSeatB))return false;
    return role==Scout || role==Wayfarer || role==Lampwright || role==PitPorter ||
           role==Mender || role==Apprentice;
}

// Opposite places are close enough for the host's StreetPairs to arrange an
// exchange, including directions to verified nearby sights. Occasionally one
// partner moves to the short end of the table to face their neighbour.
inline WardPoint standing(const TownPlan &p,WardRole role,int time,WardPoint &look) {
    const int y=role==Scout || role==Wayfarer?3:-3;
    const bool right=role==Wayfarer || role==Lampwright || role==Apprentice;
    const unsigned turn=unsigned(time/(Hour/2))+((p.key>>7)&7u)+(y>0?2u:0u);
    if((turn%5u)==(right?1u:3u)) {
        look=inns::at(right?4:8,y);
        return inns::at(6,y>0?6:-6);
    }
    look=inns::at(right?4:8,y);
    return inns::at(right?8:4,y);
}

void face(Creature &c,const Point &to) {
    const auto d=to-c.m_entityData.position;
    if(std::abs(float(d[0]))+std::abs(float(d[1]))>.15f)
        c.m_entityData.rotation[2]=std::atan2(-float(d[0]),float(d[1]))*57.29578f;
}

// Only the host touches actionItem. Ordinary food sprites and the native
// hand-to-mouth clips are replicated. Never spend a patron's shop inventory.
struct Serving {
    int wait=0,remaining=0,food=-1;
    bool nextBite=false;
    void clear(Creature &c) {
        auto &e=c.m_entityData;
        if(food>=0 && e.actionItem.category==ItemCategoryConsumable && e.actionItem.id==food &&
           (e.currentAbility==AbilityDrink || e.currentAbility==AbilityEat || e.currentAbility==AbilityNone)) {
            e.currentAbility=AbilityNone;
            e.actionItem=Item();
        }
        remaining=0;food=-1;
    }
    void update(Creature &c,World &w,bool ready) {
        auto &e=c.m_entityData;
        if(!ready || c.m_opponentId || !c.m_aggro.empty() || e.hp<=0 || e.stunTime ||
           c.m_shopServiceMs || c.m_talkHoldMs || c.m_streetActive) {
            if(food>=0)clear(c);
            wait=0;
            return;
        }
        if(remaining>0) {
            remaining-=200;
            if(remaining<=0)clear(c);
            return;
        }
        if(e.currentAbility!=AbilityNone || onTheMove(c))return;
        if(wait>0 && (wait-=200)>0)return;
        const unsigned hash=landHash(unsigned(c.m_id)^unsigned(c.m_id>>32),w.m_day,w.m_clock/4000);
        if(wait==0 && food<0 && !started) {
            started=true;
            nextBite=(hash&1u)!=0;
            wait=1200+int(hash%5600u);
            return;
        }
        static constexpr int bites[]={ConsumableCookie,ConsumablePumpkinMuffin,ConsumablePineappleSlice};
        food=nextBite?bites[(hash>>9)%3u]:((hash&2u)?ConsumableGinsengSoup:ConsumableSnowBerryMash);
        e.actionItem=Item();e.actionItem.category=ItemCategoryConsumable;
        e.actionItem.id=static_cast<unsigned char>(food);
        e.currentAbility=nextBite?AbilityEat:AbilityDrink;
        e.timeSinceAbility=0;
        remaining=nextBite?2200:1600;
        nextBite=!nextBite;
        wait=11600+int(hash%12600u);
    }
    bool started=false;
};

// Each employee owns a small loop with pauses at the occupied tables. Both
// loops avoid the guild runner, the dice player's space and the stair opening.
struct Stop {int x,y,watchX,watchY,ms;};
constexpr Stop service[]={
    {2,6,0,9,2100},{3,3,6,3,3700},{3,-3,6,-3,3200},{2,-7,-6,-7,0},
    {-6,-7,-9,-5,5800},{2,-7,6,-3,0},{11,-7,11,-2,0},{11,-2,8,-3,4300},
    {10,6,6,3,3000},{2,6,0,10,0}
};
constexpr Stop loft[]={
    {6,-4,6,-1,12300},{11,-4,6,-1,1800},{11,2,6,-1,0},{6,2,6,-1,9700},
    {1,2,6,-1,2400},{1,-4,6,-1,0}
};
class Staff final : public Behavior {
    TownPlan town;
    int base;
    bool upstairs;
    int index=0,elapsed=0,pause=-1;
    Serving serving;
    const Stop &current() const {return upstairs?loft[index]:service[index];}
    void advance(Creature &c) {
        index=(index+1)%(upstairs?int(std::size(loft)):int(std::size(service)));
        pause=-1;
        c.clearPath();
        c.m_entityData.acceleration={0,0,0};
        serving.clear(c);
    }
public:
    Staff(const TownPlan &p,int level,bool up):town(p),base(level),upstairs(up){}
    Behavior *clone() override {return new Staff(town,base,upstairs);}
    Point feet(int x,int y) const {
        Point at=place(town,base,inns::at(x,y));
        if(upstairs)at[2]+=Fixed(16);
        return at;
    }
    Point home() const {return feet(current().x,current().y);}
    bool Update(Creature *c,World *w,int ms,ServerUpdates *out) override {
        if(!c || !w || w->m_client || !out)return true;
        auto &e=c->m_entityData;
        e.appearance.appearanceFlags|=1<<AppearanceFlagHasDialog;
        elapsed+=ms;
        if(elapsed<200)return true;
        elapsed=0;
        if(c->m_opponentId || !c->m_aggro.empty() || e.stunTime || e.hp<=0) {
            serving.clear(*c);
            return true;
        }
        const auto &stop=current();
        const Point at=home();
        if(!beside(e.position,at,1.15f)) {
            serving.clear(*c);
            if(WalkPathBehavior::blocked(c,w,at)) {
                advance(*c);
            } else {
                int next=0,timer=0;
                WalkPathBehavior::advance(c,w,200,&at,1,next,timer,1.25f);
            }
            return true;
        }
        c->clearPath();e.acceleration={0,0,0};
        if(pause<0)pause=stop.ms+(stop.ms?int(landHash(town.key,index,w->m_clock/1000)%1700u):0);
        if(pause<=0) {advance(*c);return true;}
        pause-=200;
        face(*c,feet(stop.watchX,stop.watchY));
        serving.update(*c,*w,upstairs && stop.ms>=9000);
        return true;
    }
};

// Keep both the saved ordinal and its original zone. Choose the two closest
// dormant walker slots globally, before the zone test, even for a large seat.
struct StaffSlots {
    int chosen[2]={-1,-1},scores[2]={100000000,100000000};
    Spawn *owned[6]={};
    void consider(const TownPlan &town,int k,const Point &old) {
        if(!large(town))return;
        const int x=wardX(town,wardInn),y=wardY(town,wardInn);
        const int dx=int(old[0])-x,dy=int(old[1])-y;
        const int score=dx*dx+dy*dy;
        if(score<scores[0]) {
            scores[1]=scores[0];chosen[1]=chosen[0];
            scores[0]=score;chosen[0]=k;
        } else if(score<scores[1]) {scores[1]=score;chosen[1]=k;}
    }
    void assign(const TownPlan &town,int base) const {
        for(int i=0;i<2;++i) {
            if(chosen[i]<0 || !owned[chosen[i]])continue;
            auto &s=*owned[chosen[i]];
            delete static_cast<WalkPathBehavior *>(s.m_behavior);
            auto *staff=new Staff(town,base,i==1);
            s.m_behavior=staff;
            s.position=staff->home();
            s.questZone={town.cx,town.cy,i==0?ServerTag:WatcherTag};
            s.spawnRadius=CensusSpawnRadius;
        }
    }
};

const wchar_t *greeting(int tag,int hour) {
    if(tag==ServerTag) {
        if(hour<6)return L"I keep a pot warm for the night watch. The guild runner's by the long table.";
        if(hour<12)return L"Ask the guild runner by the long table. New jobs every morning.";
        if(hour<18)return L"The guild runner's at the far side of the long table if you're looking for work.";
        return L"Those cheers upstairs? Lantern Dice. First to twenty wins.";
    }
    if(tag==WatcherTag)
        return hour%2 ? L"Lantern Dice. First to twenty wins. Pull up a seat." :
                        L"I've seen people lose a good lead on one roll. Know when to stop.";
    return nullptr;
}
} // namespace tavern_life
