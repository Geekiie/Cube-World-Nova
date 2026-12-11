// 2.2.40 co-op concords, the host's side (CoopConcord.h; notes2240/coop.md). Included by WollayJourney.cpp
// inside its anonymous namespace, right after hit(): it uses that file's strike/hit, emit, noise, chips,
// groundBurst, companyContact, recordCompany and observeJourney. Its three entry points near the end step out
// of the anonymous namespace into cube::concord and back.
//
// A traveler's accent (a chain finisher, a caster's powered spell or burst, an archer's powered or critical
// shot, a parry) is noted against the foe it touched. When another traveler's accent on the same foe is still
// within the pair's window, the pair is worthy (partners, close together, the foe a real fight, both rested)
// and a concord is queued. concord::step starts it on the next step with the frame's own changed zones, so no
// strike is struck from inside World::applyHit, and runs its beats (the circle's pulses, the slam).
// No rand(): every choice is the travelers' equipment, the arts and the clock.
} // anonymous namespace
enum ConcordAccent { AccentNone, AccentChain, AccentSpell, AccentShot, AccentParry };
struct ConcordMark {
    long long player=0, target=0;
    unsigned at=0;
    int accent=AccentNone;
};
struct ConcordRun {
    int art=None;
    long long first=0, second=0, target=0;
    Point centre{0,0,0};
    int ms=-1, beat=0; // ms < 0: queued, not started
    float scale=1.f, power=0.f;
    bool caughtInFlight=false;
};
struct ConcordBook {
    std::vector<ConcordMark> marks;
    std::map<std::pair<long long,long long>,unsigned> pairRest;
    std::map<long long,unsigned> foeRest;
    std::vector<ConcordRun> running;
    bool resolving=false; // the concord's own strikes are not accents
};
namespace {
ConcordBook &concordBook(World &w) {
    if(!w.m_concordBook) w.m_concordBook=std::make_shared<ConcordBook>();
    return *w.m_concordBook;
}
std::pair<long long,long long> concordPair(long long a,long long b) {
    return std::minmax(a,b);
}
Point concordFeet(Creature &c) {
    auto p=c.m_entityData.position; p[2]-=Fixed(c.m_entityData.appearance.size[2]*.5f); return p;
}
Point concordChest(Creature &c) {
    auto p=c.m_entityData.position; p[2]+=Fixed(c.m_entityData.appearance.size[2]*.12f); return p;
}
// Too big or too grand to be thrown about: a boss, a giant.
bool concordHeavyBody(Creature &foe) {
    const auto &size=foe.m_entityData.appearance.size;
    return foe.isBoss() || size[2]>3.4f || size[0]>3.f;
}
float concordPower(Creature &c) { return combo::spell(combo::family(c))?c.spellPower():c.attackPower(); }
bool concordHeavyHand(Creature &c) {
    const int family=combo::family(c);
    if(family==combo::TwoHand || family==combo::Unarmed || family==combo::Shield) return true;
    const auto &weapon=c.m_entityData.equipment.weaponRight;
    return weapon.category==ItemCategoryWeapon && (weapon.id==WeaponMace || weapon.id==WeaponGreatmace);
}
// What a landed blow says: the end of a weapon chain, a caster's powered spell or close burst, an archer's
// powered or critical shot. Everything else is an ordinary blow and says nothing.
int concordAccent(Creature &a,const HitPacket &hit) {
    const auto &e=a.m_entityData;
    if(const auto *move=combo::find(e.currentAbility); move && (move->flags&combo::Finisher)) return AccentChain;
    const int family=combo::family(a);
    if(combo::spell(family)) {
        const int ability=e.currentAbility;
        if(hit.powered==1 || ability==AbilityFireSwirl || ability==AbilityWaterSwirl ||
           ability==AbilityFireVortex || ability==AbilityWaterVortex) return AccentSpell;
    } else if(family==combo::Bow || family==combo::Crossbow || family==combo::Boomerang) {
        if(hit.powered==1 || hit.critical) return AccentShot;
    }
    return AccentNone;
}
int concordWindow(int a,int b) {
    if(a==AccentParry && b==AccentParry) return concord::ParryMs;
    if(a==AccentParry || b==AccentParry) return concord::OpeningMs;
    if(a!=AccentChain || b!=AccentChain) return concord::ShotMs;
    return concord::ChainMs;
}
Art concordKind(Creature &a,int accentA,Creature &b,int accentB) {
    if(accentA==AccentParry || accentB==AccentParry) return ConcordRiposte;
    if(combo::spell(combo::family(a)) || combo::spell(combo::family(b))) return ConcordCircle;
    if(concordHeavyHand(a) || concordHeavyHand(b)) return ConcordSkyfall;
    return ConcordCross;
}
bool concordEncounter(World &w,Creature &a,Creature &b,Creature &foe) {
    if(&a==&b || !player(a) || !player(b) || !partners(w,a,b)) return false;
    const auto &f=foe.m_entityData;
    if(f.hp<=0 || f.hostilityType!=HostilityEnemy || !w.isHostile(&a,&foe) ||
       (f.appearance.appearanceFlags&(1<<AppearanceFlagSummoned))) return false;
    // A foe beneath the weaker traveler is no fight to share; a boss or an elite always is.
    if(int(f.level)+2<(std::min)(int(a.m_entityData.level),int(b.m_entityData.level)) && !foe.isBoss() && f.rarity<=0)
        return false;
    if(Vec(a.sightPosition()-b.sightPosition()).squaredLength()>26.f*26.f) return false;
    for(Creature *hand:{&a,&b})
        if(!w.interactionLine(hand->sightPosition(),concordChest(foe),40.f)) return false;
    return true;
}
bool concordWorthy(World &w,Creature &a,Creature &b,Creature &foe,unsigned now) {
    if(!concordEncounter(w,a,b,foe)) return false;
    auto &book=concordBook(w);
    const auto pair=book.pairRest.find(concordPair(a.m_id,b.m_id));
    if(pair!=book.pairRest.end() && now-pair->second<unsigned(concord::PairRestMs)) return false;
    const auto rest=book.foeRest.find(foe.m_id);
    return rest==book.foeRest.end() || now-rest->second>=unsigned(concord::RestMs);
}
bool concordQueue(World &w,Creature &first,Creature &second,Creature &foe,Art art,float scale,unsigned now) {
    auto &book=concordBook(w);
    if(book.running.size()>=8) return false;
    if(book.pairRest.size()>96)
        for(auto it=book.pairRest.begin();it!=book.pairRest.end();)
            it=now-it->second>=unsigned(concord::PairRestMs)?book.pairRest.erase(it):std::next(it);
    book.pairRest[concordPair(first.m_id,second.m_id)]=now;
    book.foeRest[foe.m_id]=now;
    if(book.foeRest.size()>96)
        for(auto it=book.foeRest.begin();it!=book.foeRest.end();)
            it=now-it->second>=unsigned(concord::RestMs)?book.foeRest.erase(it):std::next(it);
    ConcordRun run;
    run.art=art; run.first=first.m_id; run.second=second.m_id; run.target=foe.m_id; run.scale=scale;
    run.centre=concordFeet(foe);
    book.running.push_back(run);
    return true;
}
void concordNote(World &w,Creature &p,Creature &foe,int accent) {
    auto &book=concordBook(w);
    const unsigned now=unsigned(w.getClock());
    auto &marks=book.marks;
    marks.erase(std::remove_if(marks.begin(),marks.end(),[now](const ConcordMark &m){
        return now-m.at>unsigned(concord::ParryMs);
    }),marks.end());
    // One finisher that strikes three times, or sweeps three foes, is one accent on each foe.
    for(const auto &m:marks)
        if(m.player==p.m_id && m.target==foe.m_id && m.accent==accent && now-m.at<600u) return;
    for(auto it=marks.begin();it!=marks.end();++it) {
        if(it->player==p.m_id || it->target!=foe.m_id || now-it->at>unsigned(concordWindow(it->accent,accent))) continue;
        Creature *other=w.creatureByID(it->player);
        if(!other || !concordWorthy(w,*other,p,foe,now)) continue;
        const Art art=concordKind(*other,it->accent,p,accent);
        if(concordQueue(w,*other,p,foe,art,1.f,now)) marks.erase(it);
        return;
    }
    if(marks.size()>=48) marks.erase(marks.begin());
    marks.push_back({p.m_id,foe.m_id,now,accent});
}
// pairStrike's fallback: two charged arts on one foe that together() has no name for (WollayJourneyRules.h
// chargedConcord). A third stronger than the weapons' concords, and both travelers strike the art's pose.
bool concordCharged(World &w,Creature &c,Creature &ally,Creature &target,Art art,unsigned cast,unsigned now,
                    ServerUpdates &out) {
    if(!chargedArt(art) || concordBook(w).resolving) return false;
    auto &mine=c.m_partyStrikes;
    auto &theirs=ally.m_partyStrikes;
    for(auto it=theirs.recent.rbegin();it!=theirs.recent.rend();++it) {
        if(it->paired || it->target!=target.m_id) continue;
        const Art result=chargedConcord(it->art,art,int(now-it->time));
        if(result==None || !concordWorthy(w,ally,c,target,now)) continue;
        if(!concordQueue(w,ally,c,target,result,1.35f,now)) return false;
        mine.pair(cast); theirs.pair(it->cast);
        c.m_journey.paired=ally.m_journey.paired=true;
        emit(w,ally,result,420,Vec(0,0,0),out);
        emit(w,c,result,420,Vec(0,0,0),out);
        return true;
    }
    return false;
}
void concordSigil(ServerUpdates &out,int kind,const Point &at,float yaw,float radius,float width,float seconds,
                  const Tint &tone) {
    ServerUpdates::ParticlePacket p;
    p.type=concord::SigilPacket; p.position=at; p.acceleration=Vec(float(kind),yaw,radius);
    p.size=width; p.count=1; p.spread=seconds; p.color=tone;
    out.particles.push_back(p);
}
std::vector<Creature*> concordCaught(World &w,Creature &hand,const Point &at,float reach,Creature *spared,int most) {
    std::vector<std::pair<float,Creature*>> byDistance;
    for(const auto &[id,foe]:w.m_creatures) {
        if(!foe || foe==spared || foe->m_entityData.hp<=0 || !artOpponent(w,hand,*foe))continue;
        const float d2=Vec(concordChest(*foe)-at).squaredLength();
        if(d2<=reach*reach)byDistance.emplace_back(d2,foe);
    }
    std::stable_sort(byDistance.begin(),byDistance.end(),[](const auto &a,const auto &b){return a.first<b.first;});
    std::vector<Creature*> caught;
    for(const auto &[d2,foe]:byDistance) {
        if(!w.interactionLine(at,concordChest(*foe),reach))continue;
        caught.push_back(foe);
        if(int(caught.size())==most)break;
    }
    return caught;
}
bool concordLanding(World &w,const Point &feet,Point &ground) {
    const auto cell=toBlock(feet);
    const auto *column=w.getField(cell[0],cell[1]);
    EruptionFoot foot;
    if(!column || !column->m_size || !eruptionFoot(w,feet+Point(0,0,.25f),foot,9))return false;
    ground=foot.top;return true;
}
void catchSkyfall(World &w,Creature &hand,Creature &foe,ServerUpdates &out) {
    if(!w.m_concordBook || !player(hand) || concordHeavyBody(foe))return;
    const int ability=hand.m_entityData.currentAbility;
    const auto *move=combo::find(ability);
    const bool jumping=move && (move->flags&combo::Aerial) && !onGround(hand);
    const auto family=combo::family(hand);
    const bool arrow=(family==combo::Bow || family==combo::Crossbow) &&
        (ability==AbilityShoot || ability==AbilityChargedShotRelease || ability==AbilitySalvo || ability==AbilitySalvoRelease);
    if(!jumping && !arrow)return;
    for(auto &run:w.m_concordBook->running) {
        if(run.art!=ConcordSkyfall || run.target!=foe.m_id || run.caughtInFlight || run.ms<90 || run.ms>=650 ||
           (run.first!=hand.m_id && run.second!=hand.m_id))continue;
        const auto feet=concordFeet(foe);
        if(feet[2]-run.centre[2]<Fixed(.60f) || onGround(foe) ||
           Vec(feet-run.centre).squaredLength()>18.f*18.f ||
           !w.interactionLine(hand.sightPosition(),concordChest(foe),arrow?40.f:5.5f))continue;
        run.caughtInFlight=true;
        const auto chest=concordChest(foe);
        const Vec travel(chest-hand.sightPosition());
        const float yaw=std::atan2(travel[1],travel[0])*57.29578f;
        concordSigil(out,concord::AirCatch,chest,yaw,1.2f,1.f,.30f,Tint(1.f,.73f,.25f,.9f));
        noise(out,chest,arrow?SoundHitArrowCritical:SoundSwordHit03,1.22f);
        return;
    }
}
// The concord's first moment. True when it is over at once (the cut, the riposte).
bool concordStart(World &w,ConcordRun &run,Creature &hand,Creature *first,Creature *second,ServerUpdates &out,
                  std::set<Zone*> &changed) {
    Creature *foe=w.creatureByID(run.target);
    Creature &a=*first;
    Creature &b=*second;
    run.power=.5f*(concordPower(a)+concordPower(b))*run.scale;
    const float before=foe->m_entityData.hp;
    // The pair's bearing on the foe: the cut crosses it, the sigils turn to it.
    const Point middle=a.m_entityData.position+Point(Vec(b.m_entityData.position-a.m_entityData.position)*.5f);
    Vec toward(foe->m_entityData.position-middle);
    toward[2]=0;
    if(toward.squaredLength()<.01f) toward=Vec(0,1,0); else toward.normalize();
    const float yaw=std::atan2(toward[1],toward[0])*57.29578f;
    const float width=foe->m_entityData.appearance.size[0];
    const Point chest=concordChest(*foe);
    switch(run.art) {
    case ConcordCross:
        concordSigil(out,concord::Cross,chest,yaw,1.6f+width*.5f,width,.45f,Tint(1.f,.80f,.40f,.85f));
        strike(w,hand,*foe,run.power*2.4f,toward*4.f+Vec(0,0,2.f),false,out,changed);
        if(foe->m_entityData.hp>0 && !concordHeavyBody(*foe))
            foe->m_entityData.stunTime=(std::max)(foe->m_entityData.stunTime,600);
        companyContact(w,a,b,*foe,ConcordCross,out);
        noise(out,chest,SoundSmashHit2,.86f);
        break;
    case ConcordRiposte:
        concordSigil(out,concord::Riposte,chest,yaw,1.2f+width*.4f,width,.5f,Tint(.70f,.86f,1.f,.85f));
        foe->m_entityData.stunTime=(std::max)(foe->m_entityData.stunTime,tell::bossStun(*foe,1700));
        strike(w,hand,*foe,run.power*1.7f,toward*2.f,false,out,changed);
        noise(out,chest,SoundShieldSlam,.62f);
        noise(out,chest,SoundSmashHit2,1.05f);
        emit(w,a,ConcordRiposte,380,Vec(0,0,0),out);
        if(&b!=&a) emit(w,b,ConcordRiposte,380,Vec(0,0,0),out);
        break;
    case ConcordSkyfall: {
        const bool lift=!concordHeavyBody(*foe);
        run.centre=concordFeet(*foe);
        concordSigil(out,concord::Launch,run.centre,yaw,1.2f+width*.4f,width,.7f,Tint(1.f,.76f,.30f,.85f));
        strike(w,hand,*foe,run.power*.6f,Vec(0,0,lift?15.f:0.f),false,out,changed);
        if(foe->m_entityData.hp>0) foe->m_entityData.stunTime=(std::max)(foe->m_entityData.stunTime,lift?900:400);
        groundBurst(out,run.centre,1.6f,6,true);
        noise(out,run.centre,SoundSlamGround,1.25f);
        break;
    }
    default: // ConcordCircle
        run.centre=concordFeet(*foe);
        concordSigil(out,concord::CircleOpen,run.centre,yaw,4.6f,width,2.45f,Tint(.52f,.74f,1.f,.80f));
        noise(out,run.centre,SoundMagic0256,.55f);
        break;
    }
    recordCompany(w,a,b,*foe,Art(run.art),out);
    observeJourney(w,b,run.art,0,"concord",b.m_entityData.hp,a.m_id,foe,before);
    return run.art==ConcordCross || run.art==ConcordRiposte;
}
// One step of a running concord. True when it is over.
bool concordAdvance(World &w,ConcordRun &run,int ms,ServerUpdates &out,std::set<Zone*> &changed) {
    Creature *first=w.creatureByID(run.first),*second=w.creatureByID(run.second);
    if(first && !player(*first)) first=nullptr;
    if(second && !player(*second)) second=nullptr;
    Creature *hand=second?second:first;
    if(run.ms<0) {
        Creature *foe=w.creatureByID(run.target);
        if(!first || !second || !foe || !concordEncounter(w,*first,*second,*foe)) {
            auto &book=concordBook(w);
            book.pairRest.erase(concordPair(run.first,run.second));
            book.foeRest.erase(run.target);
            return true;
        }
        run.ms=0;
        return concordStart(w,run,*hand,first,second,out,changed);
    }
    if(!hand) return true;
    run.ms+=ms;
    Creature *foe=w.creatureByID(run.target);
    if(foe && foe->m_entityData.hp<=0) foe=nullptr;
    if(run.art==ConcordSkyfall) {
        // The slam: the foe brought down where it hangs, a ring rolling out from the ground under it.
        if(run.ms<650) return false;
        Point impactFeet=run.centre;
        if(foe && Vec(foe->m_entityData.position-run.centre).squaredLength()>18.f*18.f) foe=nullptr;
        if(foe)impactFeet=concordFeet(*foe);
        Point at;
        if(!concordLanding(w,impactFeet,at))return true;
        const auto caught=concordCaught(w,*hand,at+Point(0,0,1.f),4.5f,foe,4);
        if(foe) {
            strike(w,*hand,*foe,run.power*(run.caughtInFlight?2.6f:2.1f),Vec(0,0,-14.f),false,out,changed);
            if(foe->m_entityData.hp>0 && !concordHeavyBody(*foe))
                foe->m_entityData.stunTime=(std::max)(foe->m_entityData.stunTime,500);
        }
        for(auto *e:caught) {
            Vec away(e->m_entityData.position-at); away[2]=0;
            if(away.squaredLength()>.01f) away.normalize();
            strike(w,*hand,*e,run.power*.65f,away*5.f+Vec(0,0,3.f),false,out,changed);
        }
        tell::impact(&out,at,4.5f,.62f);
        concordSigil(out,concord::Slam,at,0.f,4.8f,1.f,.55f,run.caughtInFlight?Tint(1.f,.90f,.50f,.90f):Tint(1.f,.76f,.30f,.80f));
        for(int i=0;i<10;++i) {
            const float angle=.62831853f*i;
            const Vec edge(std::cos(angle),std::sin(angle),0);
            const Point sample=at+Point(edge*2.3f)+Point(0,0,1.15f);
            EruptionFoot foot;
            if(!eruptionFoot(w,sample,foot,3) || std::abs(float(foot.top[2]-at[2]))>1.1f ||
               !w.interactionLine(at+Point(0,0,1.25f),foot.top+Point(0,0,.4f),4.f))continue;
            chips(out,foot.top,edge*3.5f+Vec(0,0,3),foot.stone,.2f,2,ParticleLitCube);
            chips(out,foot.top,edge*1.7f+Vec(0,0,1),Tint(1.f,.8f,.32f,1),.1f,1,ParticleGlow);
        }
        return true;
    }
    if(run.art==ConcordCircle) {
        // Four pulses: whatever stands in the circle is struck and held a moment.
        while(run.beat<4 && run.ms>=350+600*run.beat) {
            for(auto *e:concordCaught(w,*hand,run.centre+Point(0,0,1.f),4.6f,nullptr,6)) {
                Vec in(run.centre-e->m_entityData.position); in[2]=0;
                if(in.squaredLength()>.01f) in.normalize();
                strike(w,*hand,*e,run.power*.6f,in*1.2f+Vec(0,0,.6f),true,out,changed);
                if(e->m_entityData.hp>0 && !concordHeavyBody(*e))
                    e->m_entityData.stunTime=(std::max)(e->m_entityData.stunTime,280);
            }
            for(int i=0;i<8;++i) {
                const float a=.7854f*i+.39f*run.beat;
                chips(out,run.centre+Point(std::cos(a)*4.4f,std::sin(a)*4.4f,.3f),Vec(0,0,2.4f),
                      Tint(.55f,.78f,1.f,.85f),.12f,1,ParticleGlow);
            }
            noise(out,run.centre,SoundMagic02,.55f+.07f*run.beat);
            ++run.beat;
        }
        return run.beat>=4;
    }
    return true;
}

} } // leave the anonymous namespace and cube::journey for the public entry points
namespace concord {
void contact(World &w,Creature &attacker,Creature &target,const HitPacket &hit,ServerUpdates *out,std::set<Zone*> *) {
    if(w.m_client || !out || (w.m_concordBook && w.m_concordBook->resolving)) return;
    if(attacker.m_entityData.hostilityType!=HostilityPlayer || target.m_entityData.hostilityType!=HostilityEnemy ||
       target.m_entityData.hp<=0 || hit.hitType!=HitTypeDamage || !(hit.damage>0.f)) return;
    journey::catchSkyfall(w,attacker,target,*out);
    const int accent=journey::concordAccent(attacker,hit);
    if(accent!=journey::AccentNone) journey::concordNote(w,attacker,target,accent);
}
void parried(World &w,Creature &parrier,Creature *foe,ServerUpdates *out) {
    if(w.m_client || !out || !foe || (w.m_concordBook && w.m_concordBook->resolving)) return;
    if(parrier.m_entityData.hostilityType!=HostilityPlayer || parrier.m_entityData.hp<=0 ||
       foe->m_entityData.hostilityType!=HostilityEnemy || foe->m_entityData.hp<=0) return;
    journey::concordNote(w,parrier,*foe,journey::AccentParry);
}
void step(World &w,int ms,ServerUpdates &out,std::set<Zone*> &changed) {
    if(w.m_client || !w.m_concordBook || w.m_concordBook->running.empty()) return;
    auto &book=*w.m_concordBook;
    book.resolving=true;
    for(size_t i=0;i<book.running.size();) {
        if(journey::concordAdvance(w,book.running[i],ms,out,changed)) book.running.erase(book.running.begin()+i);
        else ++i;
    }
    book.resolving=false;
}
} // namespace concord
namespace journey { namespace {
