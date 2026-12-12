// 2.2.40 travel, the traveler's side (TravelWays.h, notes2240\travel.md). Included by GameController.cpp
// inside its anonymous namespace, just before InnRental.inl, so LocalConversation.inl can offer the wagon.
// Client only: no packets, its own xorshift (never rand()).
//   - the towns this traveler has stood in (per character and world, <bookmark>/travel/towns/v1);
//   - the carter's wagons: where they go from here (real roads, roads::routeBook), the fare, the booking;
//   - the ride: the wagon waiting outside the gate, boarding, the carter's few words and the odd stop on
//     the road, hopping down and climbing back, the arrival;
//   - the river boat's spray and knocks (travelways::riverRun), and each traveler's portage note.
namespace travel_ui {
using travelways::Knot;
struct Ledger {
    std::string owner;
    std::vector<std::pair<int,int>> towns;
    int checkMs=0;
    unsigned long long retryAt=0;
    bool ready=false;
};
struct Offer { int toX=0,toY=0,toSeed=0; float length=0.f; int fare=0; std::wstring name; };
struct Words { std::wstring text; int ms=0; };
struct State {
    unsigned rng=0x6d2b79f5u;
    long long carter=0;
    int fromX=0,fromY=0, fareDue=0;
    std::vector<Offer> offers;
    std::wstring toName;
    Words words;
    int splashes=0,bumps=0,capsized=0,foamMs=0;
    unsigned long long bumpHeardAt=0; // 2.2.222: the bank scrape's own cooldown
    float lastHp=-1.f;
    bool lampSaid=false,lampWasOut=false,nearSaid=false,midSaid=false;
    float unit() { rng^=rng<<13; rng^=rng>>17; rng^=rng<<5; return float(rng>>8)*(1.f/16777216.f); }
    float range(float a,float b) { return a+(b-a)*unit(); }
};
State &state() { static State s; return s; }
void reset() { state()=State(); travelways::clearLocalTravel(); }
void placeVoice(GameController &g) {
    const auto &r=travelways::ride();
    g.m_livingFindAnchor={Fixed(r.x+r.hx),Fixed(r.y+r.hy),Fixed(r.z+travelways::BenchTop+1.2f)};g.m_livingSpeechAtFind=true;
}
void carterSays(GameController &g,const std::wstring &line,int ms=4600) {
    auto &words=state().words;words.text=L"Carter: \""+line+L"\"";words.ms=ms;
    if(g.m_player && g.speakNearby(g.m_player->m_id,words.text,true))placeVoice(g);
}

// ---- The towns this traveler has stood in ---------------------------------------------------------
Ledger &ledger(GameController &g) {
    static Ledger l;
    if(l.owner!=g.m_cameraBookmarkKey) { l=Ledger(); l.owner=g.m_cameraBookmarkKey; }
    const auto now=GetTickCount64();
    if(!l.ready && !l.owner.empty() && now>=l.retryAt) {
        BytesIO bytes; bool found=false;
        if(g.m_charactersDatabase.readOptional(l.owner+"/travel/towns/v1",bytes,found)) {
            // A record that will not read starts afresh (the next town overwrites it) rather than
            // retrying forever and never learning another town.
            if(found && !wagon_ledger::read(bytes,l.towns)) l.towns.clear();
            l.ready=true;
        }
        l.retryAt=now+10000;
    }
    return l;
}
bool visited(GameController &g,int x,int y) {
    for(const auto &t:ledger(g).towns) if(std::abs(t.first-x)<=96 && std::abs(t.second-y)<=96) return true;
    return false;
}
Region::Record *townRecordAt(World &w,int x,int y,float margin) {
    if(x<0 || y<0) return nullptr;
    const int rx=x/BlocksPerSceneryRecord,ry=y/BlocksPerSceneryRecord;
    for(int dx=-1;dx<=1;++dx) for(int dy=-1;dy<=1;++dy) {
        auto *r=w.getRecord(rx+dx,ry+dy);
        if(!r || r->kind!=Region::Record::SceneryCity) continue;
        const float ex=float(x-int(r->center[0])),ey=float(y-int(r->center[1])),reach=r->radius+margin;
        if(ex*ex+ey*ey<reach*reach) return r;
    }
    return nullptr;
}
void remember(GameController &g,int x,int y) {
    auto &l=ledger(g);
    if(!l.ready || visited(g,x,y)) return;
    auto next=l.towns;
    if(next.size()>=wagon_ledger::Capacity) next.erase(next.begin());
    next.emplace_back(x,y);
    // Patch 765: the record is queued (Database::writeLater) instead of written with a whole character
    // save on the frame: on a slow drive that save held the game for seconds as a town came into reach.
    // The ledger is this traveler's own row; the character itself is saved as before, on its own schedule.
    if(!g.m_player || g.m_selectedCharacter<0 || g.m_selectedCharacter!=g.m_loadedCharacterSlot.load() ||
       g.m_arrivalUnavailable.load()) return;
    BytesIO bytes; wagon_ledger::write(next,bytes);
    g.m_charactersDatabase.writeLater(l.owner+"/travel/towns/v1",bytes);
    l.towns.swap(next);
}
void noteTown(GameController &g,int ms) {
    auto &l=ledger(g);
    l.checkMs-=ms;
    if(l.checkMs>0 || !g.m_player || g.m_player->m_entityData.hp<=0.f) return;
    l.checkMs=2000;
    const auto &p=g.m_player->m_entityData.position;
    if(auto *r=townRecordAt(g.m_world,int(p[0]),int(p[1]),6.f)) remember(g,int(r->center[0]),int(r->center[1]));
}

// ---- The carter and the roads out of town -----------------------------------------------------------
// A wagon yard's keeper: a household's ostler at the stable, or the ward's hauler at the depot.
bool carter(World &w,const Creature &c) {
    if(!travelways::active(w) || c.m_entityData.hostilityType!=HostilityFriendlyNpc || c.m_entityData.hp<=0.f) return false;
    const int tag=c.m_entityData.questZone[2];
    if((tag&0xffff0000)==wollay::orders::FamilyTag && (tag&255)==wollay::orders::StableTrade) return true;
    return wollay::wardRole(c)==wollay::Hauler;
}
bool nearTown(int a,int b) { return std::abs(a-b)<=96; }
// The roads from the town at (x, y) to towns this traveler knows, nearest first (at most four).
std::vector<Offer> roadsFrom(GameController &g,int x,int y,bool unvisited=false) {
    World &w=g.m_world;
    std::vector<Offer> out;
    const auto owner=std::uintptr_t(static_cast<const void *>(&w));
    {
        std::lock_guard<std::mutex> hold(roads::routeLock());
        for(const auto &entry:roads::routeBook()) {
            if(entry.first.owner!=owner) continue;
            const auto &r=entry.second;
            if(r.points.size()<3u) continue;
            const roads::Town *other=nullptr;
            if(nearTown(r.a.plan.cx,x) && nearTown(r.a.plan.cy,y)) other=&r.b;
            else if(nearTown(r.b.plan.cx,x) && nearTown(r.b.plan.cy,y)) other=&r.a;
            if(!other || !other->nameSeed) continue;
            bool known=false;
            for(const auto &o:out) if(o.toX==other->plan.cx && o.toY==other->plan.cy) known=true;
            if(known) continue;
            float length=0.f;
            for(size_t i=1;i<r.points.size();++i) length+=float(roads::length(r.points[i-1],r.points[i]));
            if(length<=60.f) continue; // laneBetween's own test: too short a road for a wagon
            out.push_back({other->plan.cx,other->plan.cy,other->nameSeed,length,0,L""});
        }
    }
    std::vector<Offer> kept;
    for(auto &o:out) {
        if(!unvisited && !visited(g,o.toX,o.toY)) continue;
        o.fare=std::clamp(int(o.length/40.f),25,240);
        o.name=w.randomName(unsigned(o.toSeed),-1);
        kept.push_back(o);
    }
    std::sort(kept.begin(),kept.end(),[](const Offer &a,const Offer &b){return a.length<b.length;});
    if(kept.size()>4u) kept.resize(4u);
    return kept;
}
bool laneBetween(World &w,int ax,int ay,int bx,int by,std::vector<Knot> &lane) {
    const auto owner=std::uintptr_t(static_cast<const void *>(&w));
    std::vector<roads::Point> points;
    // Patch 725 (a hidden look: the wagon rode a hundred and forty blocks under the road, through the
    // Deepway). The book keeps one survey of a road for each pair of grades its two towns have had, and a
    // town's grade is not settled until its own ground is made: the first survey in the book could be one
    // run between two guessed floors, far under the hills the road really climbs. The survey taken is the
    // one whose ends stand on the floors the two towns have now.
    auto townFloor=[&](int x,int y,int &grade) {
        if(auto *rec=townRecordAt(w,x,y,60.f)) {
            const auto plan=wollay::townPlan(rec->seed,int(rec->center[0]),int(rec->center[1]),rec->radius);
            grade=wollay::townPublicFloor(plan,int(rec->height));
            return true;
        }
        return false;
    };
    int gradeA=0,gradeB=0;
    const bool knownA=townFloor(ax,ay,gradeA),knownB=townFloor(bx,by,gradeB);
    {
        std::lock_guard<std::mutex> hold(roads::routeLock());
        int best=-1;
        for(const auto &entry:roads::routeBook()) {
            if(entry.first.owner!=owner) continue;
            const auto &r=entry.second;
            const bool forward=nearTown(r.a.plan.cx,ax) && nearTown(r.a.plan.cy,ay) && nearTown(r.b.plan.cx,bx) && nearTown(r.b.plan.cy,by);
            const bool back=nearTown(r.b.plan.cx,ax) && nearTown(r.b.plan.cy,ay) && nearTown(r.a.plan.cx,bx) && nearTown(r.a.plan.cy,by);
            if(!forward && !back) continue;
            const int here=forward?r.a.grade:r.b.grade,there=forward?r.b.grade:r.a.grade;
            const int off=(knownA?std::abs(here-gradeA):0)+(knownB?std::abs(there-gradeB):0);
            if(best>=0 && off>=best) continue;
            best=off;
            points=r.points;
            if(back) std::reverse(points.begin(),points.end());
        }
    }
    if(points.size()<3u) return false;
    lane.clear(); float mile=0.f;
    for(size_t i=0;i<points.size();++i) {
        if(i) mile+=float(roads::length(points[i-1],points[i]));
        Knot k; k.x=points[i].x; k.y=points[i].y; k.z=float(points[i].z); k.mile=mile;
        lane.push_back(k);
    }
    return mile>60.f;
}
const wchar_t *bearing(double dx,double dy) {
    // Patch 725 (the player: "It said enemies were northwest of me, so I looked at the compass and headed northwest, but it was the opposite direction"): Alpha's compass on the screen reads north at +y and east at +x (measured: looking along +y it shows N, along +x it shows E), so these words had north and south the wrong way round. The words follow the compass now; the sector index is unchanged.
    static const wchar_t *const names[]={L"east",L"southeast",L"south",L"southwest",L"west",L"northwest",L"north",L"northeast"};
    const double a=std::atan2(-dy,dx);
    int sector=int(std::floor(a/0.7853982+.5));
    sector=((sector%8)+8)%8;
    return names[sector];
}
std::wstring fareText(int copper) { return death_toll::coinText(copper); }
std::wstring townOf(World &w,const Creature &c,int &x,int &y) {
    const auto &p=c.m_entityData.position;
    auto *r=townRecordAt(w,int(p[0]),int(p[1]),60.f);
    if(!r) return L"";
    x=int(r->center[0]); y=int(r->center[1]);
    return w.randomName(unsigned(r->seed),-1);
}

// The carter's answer to "Is a wagon going out?"; fills the offers (empty when there is no ride to offer).
std::wstring offers(GameController &g,const Creature &c,std::vector<std::wstring> &labels) {
    auto &s=state();
    labels.clear(); s.offers.clear(); s.carter=c.m_id;
    const auto &r=travelways::ride();
    if(r.state==travelways::Waiting || r.state==travelways::Halted)
        return L"Your wagon's waiting. Climb up whenever you're ready.";
    if(r.state==travelways::Riding) return L"";
    int x=0,y=0;
    const std::wstring here=townOf(g.m_world,c,x,y);
    if(here.empty()) return L"No wagons go out from here, I'm afraid.";
    s.fromX=x; s.fromY=y;
    s.offers=roadsFrom(g,x,y);
    if(s.offers.empty())
        return L"I only send folk where they've been before. See a town or two down the road first.";
    for(const auto &o:s.offers) labels.push_back(L"Ride to "+o.name+L" ("+fareText(o.fare)+L")");
    std::wstring line=s.offers.size()==1?L"There's a wagon going to "+s.offers[0].name+L" today.":
        L"Wagons go to "+s.offers[0].name+(s.offers.size()==2?L" and ":L", ")+s.offers[1].name+
        (s.offers.size()>2?std::wstring(L" and further"):std::wstring())+L". Where are you bound?";
    return line;
}
// Pays and books the ride; the carter's words.
std::wstring book(GameController &g,const Creature &c,int index,bool &booked) {
    booked=false;
    auto &s=state();
    World &w=g.m_world;
    if(!g.m_player || s.carter!=c.m_id || index<0 || index>=int(s.offers.size())) return L"Hm? Ask me again.";
    const Offer o=s.offers[size_t(index)];
    if(g.m_player->m_inventory.m_copperBalance<o.fare)
        return L"It's "+fareText(o.fare)+L" to "+o.name+L". Come back when your purse is heavier.";
    auto &r=travelways::ride();
    std::vector<Knot> lane;
    if(!laneBetween(w,s.fromX,s.fromY,o.toX,o.toY,lane)) return L"The road's out to "+o.name+L" this week. Washed out, they say.";
    if(r.state!=travelways::Idle) return L"Your wagon is already on the road.";
    s.fareDue=o.fare;
    r=travelways::Ride();
    // Patch 725 (the player: "have the big wagon next to the building ... That would be the wagon you ride in"):
    // the ride starts at the office's own kerb, drives the town's streets out through the gate, and ends at
    // the far town's office. A town whose streets cannot be read keeps the wagon outside its gate.
    travelways::Leg out,in;
    const bool fromYard=travelways::townLeg(w,s.fromX,s.fromY,o.toX,o.toY,out);
    const bool toYard=travelways::townLeg(w,o.toX,o.toY,s.fromX,s.fromY,in);
    {
        std::vector<Knot> whole;
        if(fromYard) whole=out.knots;
        const size_t roadFirst=whole.size();
        whole.insert(whole.end(),lane.begin(),lane.end());
        const size_t roadLast=whole.size()-1u;
        if(toYard) {
            // Back along the far town's leg, and on two blocks past its door path: the wagon pulls up short
            // of its last knot, on the gate side of the path.
            for(size_t i=in.knots.size();i-->1u;) whole.push_back(in.knots[i]);
            Knot last=in.knots.front();
            last.x=in.kerbX-double(in.hx)*2.; last.y=in.kerbY-double(in.hy)*2.;
            whole.push_back(last);
        }
        float mile=0.f;
        for(size_t i=0;i<whole.size();++i) {
            if(i) mile+=float(std::hypot(whole[i].x-whole[i-1].x,whole[i].y-whole[i-1].y));
            whole[i].mile=mile;
        }
        r.townMile=fromYard?whole[roadFirst].mile:0.f;
        r.farMile=toYard?whole[roadLast].mile:1e9f;
        lane.swap(whole);
    }
    r.lane=lane; r.length=lane.back().mile;
    r.mile=fromYard?0.f:(std::min)(10.f,r.length*.1f);
    r.state=travelways::Waiting;
    r.fromX=s.fromX; r.fromY=s.fromY; r.toX=o.toX; r.toY=o.toY; r.toSeed=o.toSeed;
    r.salt=wollay::landHash(unsigned(w.m_generationSeed)^0x77676e,o.toX^w.m_day,o.toY+s.fromX);
    float hx,hy;
    const Knot k=travelways::laneAt(r.lane,r.mile,hx,hy);
    r.x=k.x; r.y=k.y; r.hx=hx; r.hy=hy;
    if(fromYard) { r.hx=out.hx; r.hy=out.hy; r.z=travelways::streetTop(w,k.x,k.y,k.z+1.f); }
    else r.z=travelways::roadTop(w,k.x,k.y,k.z);
    r.zKnown=true;
    // One small happening on one road in three: a loose wheel pin, a balking ox, or a word about who
    // walks the road.
    const unsigned roll=r.salt%9u;
    r.eventKind=roll<1?1:roll<2?2:roll<3?3:0;
    r.eventMile=r.eventKind?r.length*(.28f+float((r.salt>>8)%40u)*.01f):-1.f;
    s.toName=o.name; s.lampSaid=s.lampWasOut=s.nearSaid=s.midSaid=false; s.lastHp=-1.f;
    booked=true;
    const double dx=r.x-double(s.fromX),dy=r.y-double(s.fromY);
    if(fromYard) return L"Pay "+fareText(o.fare)+L" when you board. The wagon for "+o.name+L" is the one standing at my door. I'll keep your seat.";
    return L"Pay "+fareText(o.fare)+L" when you board. The wagon for "+o.name+L" is just outside the "+
           bearing(dx,dy)+L" gate. I'll keep your seat.";
}

// ---- The ride ------------------------------------------------------------------------------------------
void placeAt(Creature &me,double x,double y,float z) {
    auto &e=me.m_entityData;
    e.position[0]=Fixed(x); e.position[1]=Fixed(y); e.position[2]=Fixed(double(z));
    me.m_drawnPosition=e.position;
    e.velocity=plasma::Vector<3,float>(0.f,0.f,0.f);
    me.m_fallStartHeight=z;
}
bool getDown(GameController &g,travelways::Ride &r) {
    Creature &me=*g.m_player;
    double x,y; float z;
    if(!travelways::dismount(g.m_world,r,me,x,y,z)) return false;
    placeAt(me,x,y,z);
    me.m_entityData.flags&=~travelways::WagonPassenger;
    me.m_entityData.currentAbility=AbilityNone; me.m_entityData.timeSinceAbility=0;
    return true;
}
// A road-story wanderer near the road just ahead (RoadStories.h), for the carter to name.
std::wstring wandererAhead(World &w,const travelways::Ride &r) {
    for(const auto &entry:w.m_creatures) {
        const Creature *c=entry.second;
        if(!c || c->m_entityData.hp<=0.f) continue;
        const int tag=c->m_entityData.questZone[2];
        if(!roadstory::actor(tag) || roadstory::kindOf(tag)!=roadstory::Wanderer) continue;
        const double dx=double(c->m_entityData.position[0].raw)/65536.0-r.x,dy=double(c->m_entityData.position[1].raw)/65536.0-r.y;
        if(dx*dx+dy*dy>70.0*70.0) continue;
        const std::string name(c->m_entityData.name,strnlen(c->m_entityData.name,sizeof(c->m_entityData.name)));
        if(name.empty()) continue;
        return widenString(name);
    }
    return L"";
}
bool board(GameController &g) {
    auto &r=travelways::ride();auto &s=state();Creature &me=*g.m_player;auto &e=me.m_entityData;
    if(wagon_ticket::offered(g.m_world,me,r)!=wagon_ticket::Board)return false;
    const bool first=r.state==travelways::Waiting;
    const auto charge=wagon_ledger::board(me.m_inventory.m_copperBalance,s.fareDue,[&]{
        return g.persistCharacter(g.m_selectedCharacter,&me,false);
    });
    if(charge!=wagon_ledger::Charge::Paid) {
        carterSays(g,charge==wagon_ledger::Charge::Short?L"You're short of the fare. I'll wait here.":
                                                       L"Hold on. Let me check the fare book.");
        return false;
    }
    r.state=travelways::Riding; r.stateMs=0; r.speed=0.f; r.stopMs=first?1400:900;
    s.lastHp=e.hp;
    e.currentAbility=AbilitySit; e.timeSinceAbility=0; e.flags|=travelways::WagonPassenger;
    g.playSound(SoundStep2,e.position,.4f,.7f);
    static const wchar_t *const off[]={L"Sit tight. It's a fair road.",L"Comfortable? Good. Walk on, then.",
                                      L"Mind your elbows on the turns.",L"Off we go."};
    carterSays(g,first?(std::wstring(off[r.salt%4u])+(s.toName.empty()?L"":L" "+s.toName+L" by and by.")):
                     std::wstring(L"Back aboard? On we go."));
    return true;
}
void rideFrame(GameController &g,int ms) {
    auto &r=travelways::ride();
    auto &s=state();
    if(r.state==travelways::Idle) return;
    Creature &me=*g.m_player;
    auto &e=me.m_entityData;
    World &w=g.m_world;
    const bool night=w.m_time<5*World::MillisecondsPerHour+30*60000 || w.m_time>=19*World::MillisecondsPerHour+30*60000;
    r.lamp=night;
    r.stateMs+=ms;
    const double dx=double(e.position[0].raw)/65536.0-r.x,dy=double(e.position[1].raw)/65536.0-r.y;
    const double far2=dx*dx+dy*dy;
    switch(r.state) {
    case travelways::Waiting: case travelways::Halted: {
        r.waitMs+=ms;
        const bool waiting=r.state==travelways::Waiting;
        if(e.hp<=0.f || far2>(waiting?260.0*260.0:180.0*180.0) || r.waitMs>(waiting?9*60000:5*60000)) {
            r.state=travelways::Idle;
            return;
        }
        return;
    }
    case travelways::Riding: {
        // Getting off is Interact's card (WagonTicketView.inl); a blow on the bench stops the wagon too.
        const bool struck=s.lastHp>=0.f && e.hp<s.lastHp-.5f;
        s.lastHp=e.hp;
        if(e.hp<=0.f) { e.flags&=~travelways::WagonPassenger; r.state=travelways::Idle; return; }
        if(struck) {
            if(!getDown(g,r)) return;
            r.state=travelways::Halted; r.waitMs=0; r.stateMs=0; r.speed=0.f;
            carterSays(g,L"Whoa! Trouble on the road! I'll hold the wagon here.");
            return;
        }
        // The odd happening on the road.
        if(r.eventKind && !r.eventDone && r.mile>=r.eventMile) {
            r.eventDone=true;
            if(r.eventKind==1) { r.stopMs=5200; carterSays(g,L"Hold up. Wheel pin's working loose."); g.playSound(SoundLever,e.position,.45f,.8f); }
            else if(r.eventKind==2) { r.stopMs=3600; carterSays(g,L"Easy, easy. Something in the hedge spooked him."); }
            else {
                const std::wstring who=wandererAhead(w,r);
                carterSays(g,who.empty()?std::wstring(L"Quiet road today. That's how I like it."):
                                       L"That's "+who+L". Walks these roads all year round.");
            }
        }
        if(r.eventKind==1 && r.eventDone && r.stopMs>0 && r.stopMs<1400 && s.words.ms<300) {
            carterSays(g,L"There. That'll hold to "+(s.toName.empty()?std::wstring(L"town"):s.toName)+L".",3400);
            g.playSound(SoundLever,e.position,.4f,1.1f);
        }
        // The lamp line only when dusk falls during the ride, not on a ride that set out in the dark.
        if(!r.lamp) s.lampSaid=false;
        else if(!s.lampSaid && s.lampWasOut) { s.lampSaid=true; carterSays(g,L"Getting dark. I'll light the lamp."); }
        else s.lampSaid=true;
        s.lampWasOut=!r.lamp;
        // A quiet ride: the halfway word on one road in three, and never beside a stop's own words.
        if(!s.midSaid && r.mile>r.length*.5f && r.eventKind==0 && (r.salt>>12)%3u==0) {
            s.midSaid=true;
            static const wchar_t *const mid[]={L"Halfway, near enough.",L"Ox knows this road better than I do.",
                                              L"My cousin walked this road once. Took him three days.",L"Not far now. Not near, either."};
            if(s.words.ms<=0) carterSays(g,mid[(r.salt>>4)%4u]);
        }
        if(!s.nearSaid && r.length-r.mile<140.f) {
            s.nearSaid=true;
            carterSays(g,(s.toName.empty()?std::wstring(L"Town"):s.toName)+L" ahead. Gather your things.");
        }
        return;
    }
    case travelways::Arrived: {
        if(!getDown(g,r)) return;
        {
            // Patch 725: the wagon stands where it pulled up until its passenger has walked away.
            auto &st=travelways::stand();
            st.on=true; st.x=r.x; st.y=r.y; st.z=r.z; st.hx=r.hx; st.hy=r.hy; st.townX=r.toX; st.townY=r.toY;
        }
        r.state=travelways::Idle;
        carterSays(g,(s.toName.empty()?std::wstring(L"Here we are"):s.toName)+L". Mind the step, and safe roads.");
        g.playSound(SoundStep2,e.position,.4f,.8f);
        remember(g,r.toX,r.toY);
        return;
    }
    default: return;
    }
}

// ---- The river boat's spray, and the portage notes -------------------------------------------------------
void spray(GameController &g,const Creature &me,int count,float lift) {
    auto &s=state();
    const auto &rr=travelways::riverRun();
    for(int i=0;i<count;++i) {
        Particle p;
        p.type=ParticleLitCube; p.age=0; p.lifetime=int(s.range(420.f,700.f));
        p.position=me.m_entityData.position+plasma::Vector<3,Fixed>(plasma::Vector<3,float>(s.range(-.9f,.9f),s.range(-.9f,.9f),
                                                                     -me.m_entityData.appearance.size[2]*.45f));
        if(rr.top!=-100000 && std::abs(double(p.position[2])-rr.top)<3.)
            p.position[2]=Fixed(rr.top)+.05f;
        p.velocity=plasma::Vector<3,float>(rr.cx*s.range(.5f,2.f)+s.range(-1.f,1.f),rr.cy*s.range(.5f,2.f)+s.range(-1.f,1.f),s.range(lift*.6f,lift));
        const float b=s.range(.84f,.96f);
        p.color={b*.9f,b*.96f,b,1.f}; p.size=s.range(.07f,.12f); p.matrix.identity();
        g.m_particles.push_front(p);
    }
}
void riverFrame(GameController &g,int ms) {
    auto &s=state();
    const auto &rr=travelways::riverRun();
    Creature &me=*g.m_player;
    const auto &pos=me.m_entityData.position;
    s.foamMs=(std::max)(0,s.foamMs-ms);
    if(rr.river && rr.falls && !s.foamMs) {
        s.foamMs=145;
        for(int i=-1;i<=1;++i) {
            const float across=i*.54f+s.range(-.16f,.16f);
            const double x=rr.lipX-rr.cx*.56f-rr.cy*across,y=rr.lipY-rr.cy*.56f+rr.cx*across;
            if(open_water::surface(g.m_world.getField(int(std::floor(x)),int(std::floor(y))))!=rr.lipTop-1)continue;
            Particle p;
            p.type=ParticleLitCube;p.age=0;p.lifetime=int(s.range(240.f,410.f));
            p.position={Fixed(x),Fixed(y),Fixed(rr.lipTop)+.04f};
            p.velocity={rr.cx*.7f,rr.cy*.7f,s.range(.1f,.4f)};
            p.color={.73f,.87f,.94f,.85f};p.size=s.range(.09f,.15f);p.matrix.identity();
            g.m_particles.push_front(p);
        }
    }
    if(rr.splashes!=s.splashes) {
        s.splashes=rr.splashes;
        spray(g,me,3+int(rr.rapid*4.f),3.f+rr.rapid*2.f);
        // The sustained river bed carries these ordinary crests. Impacts have their own sounds.
    }
    if(rr.bumps!=s.bumps) {
        // 2.2.222 (polish, sound): block.wav at pitch .62 rings for about 11 s; a boat dragging along a bank
        // bumps every half second, so the scrape is heard at most every 1.4 s (the spray still shows each).
        s.bumps=rr.bumps;
        const unsigned long long now=GetTickCount64();
        if(now-s.bumpHeardAt>=1400) { s.bumpHeardAt=now; g.playSound(SoundBlock,pos,.42f,.62f); }
        spray(g,me,4,3.5f);
    }
    if(rr.capsized!=s.capsized) {
        s.capsized=rr.capsized;
        g.playSound(SoundWatersplash,pos,.8f,.85f); spray(g,me,10,5.5f);
    }

}

inline void frame(GameController &g,int ms) {
    if(!g.m_player || !travelways::active(g.m_world)) return;
    auto &s=state();
    if(s.words.ms>0){s.words.ms-=ms;if(g.m_livingSpeechAtFind && g.m_livingLastLine==s.words.text)placeVoice(g);}
    noteTown(g,ms);
    for(const auto &entry:g.m_world.m_creatures) {
        const Creature *c=entry.second;
        if(!c || c->m_entityData.hostilityType!=HostilityPlayer) continue;
        if(plasma::Vector<3,float>(c->m_entityData.position-g.m_cameraPosition).squaredLength()>110.f*110.f) continue;
        travelways::notePortage(g.m_world,*c,ms);
    }
    riverFrame(g,ms);
    rideFrame(g,ms);
}

}
