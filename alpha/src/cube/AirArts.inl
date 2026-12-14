// 2.2.39 mid-air combat and traversal (notes2239\air-traversal.md). Included by WollayJourney.cpp inside
// cube::journey's file namespace, after hit() and pairStrike(), ahead of advanceDive.
//
// - The cliff hook: a shorter reach (28 blocks), a short rest after each grapple, and a ledge. Aimed at a
//   wall whose top is within three blocks of the bite, the hook takes the lip, and when the pull brings
//   the traveler up under it the last beat throws them up and over onto the top (a mantle).
// - The glider dive: a foe met in the air on the way down is struck there (the dive ends with a small
//   bounce, so the glider can be opened again); a dive that reaches the ground lands with an impact sized
//   by the height it fell from (tell::impact: rings, debris, a thud, a shake for a long fall).
// - One air dash (the art key in the air) and one wing surge per jump; landing, water or a wall hold
//   recharges both. The client tells the host when its own Shift dash already spent the jump's dash
//   (InteractionJourneyArt pickupKey bit 16), and an air-dash cue spends the client's (receive).
bool aimHook(World &w,Creature &c,const Point &from,const Vec &aim,Vec &push,float &range) {
    auto &s=c.m_journey;cliff_hook::Seat seat{};
    if((s.hookTime<=0 && s.hookRest>0) || s.hookTime>0 || !cliff_hook::find(w,c,from,aim,seat))return false;
    s.hookLedge=seat.rim;s.ledgeOut=seat.out;s.ledgeTop=seat.top;
    s.hookPoint=seat.point;s.hookNormal=seat.normal;s.hookTime=20000;s.hookBeat=100;
    Vec direction=aim;direction.normalize();push=direction*2.5f;
    if(onGround(c))push[2]+=7.f;
    range=seat.distance;return true;
}
// Under the lip: one throw up and over onto the top, and the hook comes free.
bool mantle(World &w,Creature &c,ServerUpdates &out) {
    auto &s=c.m_journey;
    const Point sole=travelSole(c);
    const Vec to(s.ledgeTop-sole);
    const float across=std::sqrt(to[0]*to[0]+to[1]*to[1]);
    if(across>2.4f || to[2]>2.9f || to[2]<-.6f) return false;
    if(!airways::clearRim(w,c,s.ledgeTop,s.ledgeOut)){s.hookLedge=false;return false;}
    Vec over(to[0],to[1],0.f);
    if(over.squaredLength()>.01f) over.normalize(); else over=-1.f*s.ledgeOut;
    const float rise=(std::min)(12.5f,std::sqrt(60.f*((std::max)(0.f,to[2])+.75f)));
    const Vec want=over*3.6f+Vec(0,0,rise);
    emit(w,c,Grapple,120,want-c.m_entityData.velocity,out);
    noise(out,s.ledgeTop,SoundStep2,.9f);
    s.hookTime=0; s.hookLedge=false;
    aerialCue(w,c,HookSeatCue,0,out);
    return true;
}
// Intersect the traveler's swept body with actual creature bounds. Work in offsets from the
// previous sample to keep the impact exact near the far end of the world.
bool plausibleDive(const Point &from,const Point &to,int ms) {
    // A remote diver's samples reach the host in bursts (several ticks of one position, then a jump), so
    // the floor is wide enough for a lagged step at dive speed; a teleport is still far beyond it.
    const float limit=(std::clamp)(1.6f+.065f*(std::max)(0,ms),8.f,24.f);
    return Vec(to-from).squaredLength()<=limit*limit;
}
Vec diveHalf(const Creature &c) {
    const auto &s=c.m_entityData.appearance.size;
    return {(std::clamp)(s[0]*.5f,.15f,18.f),(std::clamp)(s[1]*.5f,.15f,18.f),(std::clamp)(s[2]*.5f,.2f,22.f)};
}
Point nearestBody(const Creature &c,const Point &to) {
    Vec r(to-c.m_entityData.position);const auto half=diveHalf(c);
    for(int i=0;i<3;++i)r[i]=(std::clamp)(r[i],-half[i],half[i]);
    return c.m_entityData.position+Point(r);
}
struct DiveTouch {Creature *foe=nullptr;Point at{0,0,0},body{0,0,0};float entry=0,offset=0;};
DiveTouch firstTouch(World &w,Creature &c,const Point &from,const Point &to,bool land) {
    const Vec path(to-from);const float length=path.length();
    if(path[2]>.10f || (land && length<.2f))return {};
    const Vec dir=length>.0001f?path/length:Vec(0,0,0);
    const auto diver=diveHalf(c)+Vec(.12f,.12f,.12f);
    DiveTouch best;
    for(const auto &entry:w.m_creatures) {
        auto *foe=entry.second;
        if(!foe || foe==&c || foe->m_entityData.hp<=0 || !artOpponent(w,c,*foe) || (land && onGround(*foe)))continue;
        const door_ray::Volume shape{foe->m_entityData.position,diveHalf(*foe)+diver};
        const float t=door_ray::intercept(shape,from,dir,length+.001f);if(t>length)continue;
        const Point body=from+Point(dir*t),at=nearestBody(*foe,body);
        if(land && float(body[2]-to[2])<1.f)continue;
        if(!w.interactionLine(from,body,length+.02f) || !w.interactionLine(body,at,diver.length()+.1f))continue;
        const float gap=Vec(foe->m_entityData.position-body).squaredLength();
        if(!best.foe || t<best.entry || (t==best.entry && (gap<best.offset ||
            (gap==best.offset && foe->m_id<best.foe->m_id))))best={foe,at,body,t,gap};
    }
    return best;
}
std::vector<std::pair<float,long long>> diveNeighbors(World &w,Creature &c,const DiveTouch &touch) {
    std::vector<std::pair<float,long long>> neighbors;
    for(const auto &entry:w.m_creatures) {
        auto *foe=entry.second;if(!foe || foe==&c || foe==touch.foe || foe->m_entityData.hp<=0 || !artOpponent(w,c,*foe))continue;
        const auto at=nearestBody(*foe,touch.at);const float d=Vec(at-touch.at).squaredLength();
        if(d<=4.f && w.interactionLine(touch.at,at,2.01f))neighbors.emplace_back(d,foe->m_id);
    }
    std::sort(neighbors.begin(),neighbors.end());if(neighbors.size()>2)neighbors.resize(2);return neighbors;
}
bool diveContact(World &w,Creature &c,const Point &from,bool land,ServerUpdates &out,std::set<Zone*> &changed) {
    auto &s=c.m_journey;const auto &d=c.m_entityData;
    const auto touch=firstTouch(w,c,from,d.position,land);if(!touch.foe)return false;
    const auto neighbors=diveNeighbors(w,c,touch);
    s.diveTime=0;
    const float descent=(std::max)(0.f,float(s.diveStart-touch.body[2]));
    const unsigned cast=++c.m_partyStrikes.serial;
    auto strikeFoe=[&](Creature &foe,float base,const Point &at) {
        Vec shove(foe.m_entityData.position-touch.body);shove[2]=0;
        if(shove.squaredLength()>.01f)shove.normalize();
        const float hp=foe.m_entityData.hp;
        if(hit(w,c,foe,base+(std::min)(1.4f,descent*.1f),shove*3.f+Vec(0,0,-5.f),false,out,changed,&at))
            pairStrike(w,c,foe,GliderDive,cast,hp,out,changed);
    };
    strikeFoe(*touch.foe,1.1f,touch.at);
    for(const auto &next:neighbors) {
        auto *foe=w.creatureByID(next.second);
        if(foe && foe->m_entityData.hp>0)strikeFoe(*foe,.7f,nearestBody(*foe,touch.at));
    }
    fordCue(out,BladeFlash,touch.at,airForward(s.direction),.62f,Tint(.96f,.82f,.60f,1));
    noise(out,touch.at,SoundSmashHit2,.86f);aerialCue(w,c,DiveLandingCue,270,out);
    emit(w,c,None,0,Vec(-d.velocity[0]*.5f,-d.velocity[1]*.5f,8.5f-d.velocity[2]),out);
    return true;
}
// A dive that reaches the ground lands with weight: the longer the fall, the heavier.
void diveImpact(ServerUpdates &out,const Point &where,float descent,float radius) {
    if(descent<4.f) return;
    tell::impact(&out,where,radius,std::clamp(.18f+descent*.028f,.18f,.82f));
}
// Every update: the jump's air dash and wing surge come back on landing, in water or at a wall hold;
// the hook rests from the end of its grapple.
void airTick(Creature &c,int ms) {
    auto &s=c.m_journey;
    const auto &e=c.m_entityData;
    if(onGround(c) || (e.flags&(1u<<CreatureFlagInWater)) ||
       (e.binaryToggles.climbing && (e.flags&(1u<<CreatureFlagAtWall)))) s.airDashSpent=s.wingSpent=s.wingAgain=false;
    if(s.hookTime>0) s.hookRest=cliff_hook::Rest;
    else if(s.hookRest>0) s.hookRest=(std::max)(0,s.hookRest-ms);
}
