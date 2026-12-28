// 2.2.39 the Abyss: the host's rules below the Hush (Abyss.h, notes2239/abyss.md). Included in
// WollayScar.cpp after ScarDepths.inl, inside cube::wollay: the lift's landing search, a keeper's state and
// the descent ledger are this file's. Revision-7 living worlds only.
//
// Each traveler has an Abyss book in the world file (nova/living-world/abyss/v1/<seal>): the weight, the
// relics given, the shrines rested at, the falls. Rest and revival commit with the descent ledger.
// Ordinary weight changes are checkpointed periodically and flushed when the world closes.
namespace abyss {
namespace {
struct Book {
    unsigned format=0x41425931u;
    int weight=0;            // 0..Most
    unsigned relics=0;       // bit per layer: that layer's relic was given
    unsigned rests=0, falls=0;
    int lastShrine=0;        // the landing of the last shrine rested at
    unsigned seen=0;         // bit per layer: reached
    unsigned reserved=0;     // bit FellBelow (review 2.2.39); older builds wrote 0 and ignore it
};
// The traveler fell below the Hush and has not woken yet: kept in the book so that a relog before the
// revival still wakes them at the last shrine's landing (the ledger's anchor), as in the same session.
constexpr unsigned FellBelow=1u;
bool valid(const Book &b)
{
    return b.format==0x41425931u && b.weight>=0 && b.weight<=Most && !(b.relics>>Layers) && !(b.seen>>Layers) &&
        b.lastShrine>=0;
}
std::string bookKey(const unsigned char *seal) { return traveler::key("nova/living-world/abyss/v1/",seal); }
std::string cacheKey(std::int64_t floor,const unsigned char *seal)
{
    const std::string family="nova/living-world/abyss/cache/"+std::to_string(floor)+"/";
    return traveler::key(family.c_str(),seal);
}
struct HearthRest {
    Point fire{}, seat{};
    unsigned began=0, last=0;
    float health=0.f;
    bool sitting=false;
};
float hearthRelief(World &w,Creature &p,HearthRest &rest,unsigned now) {
    const auto &e=p.m_entityData;
    Point fire;
    if(p.m_awaitingField || e.hp<=0 || (e.currentAbility!=AbilitySit && e.currentAbility!=AbilitySleep) ||
       e.velocity.squaredLength()>.16f || p.m_hitFlash>.5f ||
       !fireWithin(w,p.sightPosition(),e.currentAbility==AbilitySleep?8.f:5.f,&fire)) {
        rest={};
        return 0.f;
    }
    if(!rest.sitting || fire!=rest.fire || now-rest.last>2000u || e.hp<rest.health ||
       plasma::Vector<3,float>(e.position-rest.seat).squaredLength()>.25f) {
        rest.fire=fire;rest.seat=e.position;rest.began=now;rest.sitting=true;
    }
    rest.last=now;rest.health=e.hp;
    return now-rest.began>=3000u?3.f:0.f;
}
struct Session {
    HearthRest hearth;
    const World *world=nullptr;
    int seed=0;                // the world's seed (a world loaded later at the same address is another)
    traveler::Seal seal{};
    bool loaded=false;
    Book book, saved;
    float carry=0.f;           // the fraction of a weight point not yet counted
    int sentStage=-1, sentWeight=-1;
    unsigned sentAt=0, savedAt=0;
    std::int64_t fallen=0;     // the Abyss landing a traveler fell on, until they wake
};
}
struct Party { std::map<traveler::Seal,Session> travelers; };
namespace {
Session *session(World &w,const Creature &p)
{
    if(p.m_legacySeal==traveler::Seal{} || !w.m_database.isOpen()) return nullptr;
    if(!w.m_abyssParty) w.m_abyssParty=std::make_shared<Party>();
    auto &s=w.m_abyssParty->travelers[p.m_legacySeal];
    if(s.world!=&w || s.seed!=w.getSeed() || s.seal!=p.m_legacySeal) { s=Session{}; s.world=&w; s.seed=w.getSeed(); s.seal=p.m_legacySeal; }
    if(!s.loaded) {
        const auto key=bookKey(p.m_legacySeal.data());
        BytesIO data; bool found=false;
        if(key.empty() || !w.m_database.readOptional(key,data,found)) return nullptr;
        s.book=Book{};
        if(found) {
            if(data.size()!=sizeof(Book)) return nullptr;
            Book read; data.read(&read,sizeof(read));
            if(!valid(read)) return nullptr;
            s.book=read;
        }
        s.saved=s.book;
        if(s.book.reserved&FellBelow) {
            // A fall from an earlier session: the landing it happened on is the ledger's active one.
            ScarLedger fell;
            if(!traveler::load(w.m_database,traveler::key("nova/living-world/scar/",p.m_legacySeal.data()),fell)) return nullptr;
            if(fell.active>=Start) s.fallen=fell.active;
        }
        s.loaded=true;
    }
    return &s;
}
bool save(World &w,const Creature &p,Session &s)
{
    const auto key=bookKey(p.m_legacySeal.data());
    if(key.empty() || !w.m_database.write(key,reinterpret_cast<const char *>(&s.book),sizeof(s.book))) return false;
    s.saved=s.book; s.savedAt=unsigned(w.getClock());
    return true;
}
// The numbered Scar landing a traveler stands in (0 anywhere else, the Ash Archive included).
std::int64_t landingOf(World &w,const Creature &p)
{
    const auto &pos=p.m_entityData.position;
    const Zone *z=w.zone(int(pos[0])/BlocksPerZone,int(pos[1])/BlocksPerZone);
    if(!z || z->m_scarBasin<=0 || !town_depths::inScarChamber(z,pos)) return 0;
    return z->m_scarInstance?z->m_scarInstance:z->m_scarBasin;
}
// quiet: the traveler has just been told why (a shrine's rest, a waking), so no words come with it.
void tell(World &w,Creature &p,Session &s,std::int64_t landing,ServerUpdates &out,bool quiet=false)
{
    const int stage=stageOf(s.book.weight);
    ServerUpdates::ScarPassage e{};
    e.player=p.m_id; e.worldSeed=w.getSeed(); e.reply=WeightPage; e.position=p.m_entityData.position;
    e.depth=landing; e.discoveries=unsigned(s.book.weight); e.layer=stage;
    e.move=!quiet && s.sentStage>=0 && stage!=s.sentStage ? 1 : 0;
    e.anchor=s.sentStage; // the stage before, for the traveler's words
    out.scarPassages.push_back(e);
    p.m_abyssStage=static_cast<unsigned char>(stage);
    s.sentStage=stage; s.sentWeight=s.book.weight; s.sentAt=unsigned(w.getClock());
}
void lighten(Session &s,int to) { if(s.book.weight>to) { s.book.weight=(std::max)(0,to); s.carry=0.f; } }
// A landing can move to another physical zone. Store its drops and the personal receipt together.
template<class Receipt>
bool leaveAtFeet(World &w,Creature &p,const std::vector<Item> &items,ServerUpdates &out,Receipt receipt) {
    std::map<Zone *,std::pair<size_t,bool>> original;
    const bool saved=w.m_database.writeAtomically([&] {
        for(const Item &item:items) {
            std::set<Zone *> placed;
            w.dropReservedItem(item,p.m_entityData.position,0.f,1.f,&placed,&p,true);
            if(placed.size()!=1)return false;
            Zone *z=*placed.begin();
            original.emplace(z,std::make_pair(z->m_items.size()-1,z->m_modified));
            z->m_items.back().dropDay=-1;
            z->m_modified=true;
        }
        for(const auto &entry:original)if(!w.saveZone(entry.first))return false;
        return receipt();
    });
    for(const auto &entry:original) {
        Zone &z=*entry.first;
        if(saved)out.items.push_back(ServerUpdates::ItemListPacket(z));
        else { z.m_items.resize(entry.second.first);z.m_modified=entry.second.second; }
    }
    return saved;
}
void chime(const plasma::Vector<3,Fixed> &at,int sound,float pitch,ServerUpdates &out)
{
    ServerUpdates::SoundPacket s{};
    s.position=plasma::Vector<3,float>(at); s.sound=sound; s.volume=.6f; s.pitch=pitch;
    out.sounds.push_back(s);
}
enum class Wake { Done, Again };
// A traveler who fell below the Hush wakes at the last landing a shrine made fast (the ledger's anchor).
Wake wake(World &w,Creature &p,Session &s,ServerUpdates &out)
{
    const auto key=traveler::key("nova/living-world/scar/",p.m_legacySeal.data());
    ScarLedger old;
    if(!traveler::load(w.m_database,key,old)) return Wake::Again;
    if(old.active!=s.fallen || old.anchor<=0 || old.anchor>old.active)
        return Wake::Done;
    const auto crown=crownPlan(w.m_generationSeed,true);
    ScarLedger next=old;
    next.active=old.anchor;
    Point target;
    bool pending=false;
    if(!landing(w,crown,next.active,false,target,&p,&pending)) return pending?Wake::Again:Wake::Done;
    Session rested=s;
    ++rested.book.falls;
    rested.book.reserved&=~FellBelow;
    lighten(rested,residual(layerOf(next.active)));
    if(!w.m_database.writeAtomically([&] {
        return w.m_database.write(key,reinterpret_cast<const char *>(&next),sizeof(next)) && save(w,p,rested);
    })) return Wake::Again;
    s=rested;
    auto &body=p.m_entityData;
    body.position=target; body.velocity={0,0,0}; body.acceleration={0,0,0};
    p.m_fallStartHeight=float(target[2]);
    ServerUpdates::ScarPassage e{};
    e.player=p.m_id; e.worldSeed=w.getSeed(); e.reply=WokePage; e.move=1; e.position=target;
    e.depth=next.active; e.anchor=next.anchor; e.deepest=next.deepest; e.layer=layerOf(next.active);
    e.discoveries=unsigned(s.book.weight);
    out.scarPassages.push_back(e);
    tell(w,p,s,next.active,out,true);
    return Wake::Done;
}
}

void forget(World &w)
{
    if(!w.m_abyssParty) return;
    for(auto &entry:w.m_abyssParty->travelers) {
        const Session &s=entry.second;
        if(s.loaded && std::memcmp(&s.book,&s.saved,sizeof(Book)) && w.m_database.isOpen())
            w.m_database.writeLater(bookKey(entry.first.data()),reinterpret_cast<const char*>(&s.book),sizeof(Book));
    }
    w.m_abyssParty.reset();
}
float skyRelief(World &w,const Creature &p) {
    if(p.m_awaitingField)return 0.f;
    const auto &e=p.m_entityData;const int x=toBlock(e.position[0]),y=toBlock(e.position[1]);
    const int head=toBlock(e.position[2]+Fixed((std::max)(0.f,e.appearance.size[2]*.4f)));
    if(x<0 || y<0 || x>=BlocksPerWorld || y>=BlocksPerWorld)return 0.f;
    auto *zone=w.zone(x/BlocksPerZone,y/BlocksPerZone);if(!zone)return 0.f;
    const auto *column=w.getField(x,y,zone);
    if(!column || w.getBlock(x,y,head,zone).blockType()!=BlockAir)return 0.f;
    bool foliage=false;
    for(int h=(std::max)(head+1,column->m_baseZ);h<column->m_baseZ+column->m_size;++h) {
        const auto &b=column->m_blocks[h-column->m_baseZ];
        if(b.blockType()==BlockLeaves)foliage=true;
        else if(b.isSolid() || b.blockType()==BlockWater)return 0.f;
    }
    const float hour=std::clamp(w.m_time/3600000.f,0.f,24.f);
    const float sun=std::clamp((std::min)((hour-5.f)*.5f,(20.f-hour)*.5f),0.f,1.f);
    return (1.5f+(SurfaceRelief-1.5f)*sun)*(foliage?.5f:1.f);
}
void step(World &w,const std::list<Creature *> &players,ServerUpdates &out)
{
    if(w.m_client || !world(w) || !w.m_hasMarketWard) return;
    const unsigned now=unsigned(w.getClock());
    for(Creature *p:players) {
        if(!p || p->m_entityData.hostilityType!=HostilityPlayer) continue;
        // The wind on the crater rim carries an outbound glider back to
        // the last village. Only the traveler recorded for this floor can
        // trigger the return. Ask the streaming queue for a cold refuge.
        auto &body=p->m_entityData;
        const int bx=int(body.position[0]),by=int(body.position[1]);
        if(const int realm=realms::atZone(w,bx/256,by/256)) {
            const realms::Plan plan(w.m_generationSeed,realm);
            const int x=bx-plan.origin.x*256-128,y=by-plan.origin.y*256-128;
            if((std::max)(std::abs(x),std::abs(y))>=3030 && body.hp>0) {
                ScarLedger book;
                if(traveler::load(w.m_database,traveler::key("nova/living-world/scar/",p->m_legacySeal.data()),book) &&
                   book.active==realm) {
                    Point landingPoint;
                    bool pending=false;
                    if(realms::moor(w,realm,false,landingPoint,*p,pending)) {
                        body.position=landingPoint;
                        ServerUpdates::ScarPassage e{};
                        e.player=p->m_id;e.move=1;e.reply=int(ScarReply::Anchor);e.worldSeed=w.getSeed();
                        e.depth=realm;e.anchor=book.anchor;e.deepest=book.deepest;
                        e.position=landingPoint;e.layer=realms::Landed+(plan.dx>0?0:plan.dx<0?1:plan.dy>0?2:3);
                        out.scarPassages.push_back(e);
                    }
                    body.velocity={0,0,0};body.acceleration={0,0,0};
                }
            }
        }
        Session *s=session(w,*p);
        if(!s) continue;
        const auto here=landingOf(w,*p);
        const int layer=here>=Start?layerOf(here):0;
        if(p->m_entityData.hp<=0) {
            s->hearth={};
            if(layer>0) {
                s->fallen=here;
                s->book.reserved|=FellBelow;
                if(!(s->saved.reserved&FellBelow)) save(w,*p,*s); // survives a relog
            }
            continue;
        }
        if(s->fallen) {
            const auto &pos=p->m_entityData.position;
            if(!w.zone(int(pos[0])/BlocksPerZone,int(pos[1])/BlocksPerZone)) continue;
            // Woken on the landing they fell on (World::respawnPosition's reviveOnLanding): carried up to
            // the last shrine instead. A traveler who woke anywhere else is left where they are.
            if(here==s->fallen) {
                if(wake(w,*p,*s,out)==Wake::Again) continue;
            }
            s->fallen=0;
        }
        if(s->book.reserved&FellBelow) { s->book.reserved&=~FellBelow; save(w,*p,*s); }
        float delta=layer>0?layers[layer].gain*shelter(p->m_entityData.equipment):-UpperRelief;
        if(here==0 && s->book.weight>0) {
            const float sky=skyRelief(w,*p);
            const float warmth=hearthRelief(w,*p,s->hearth,now);
            delta=-(std::max)(sky,warmth);
        } else {
            s->hearth={};
            if(here==0)delta=0.f;
        }
        s->carry+=delta;
        const int whole=int(s->carry);
        s->carry-=float(whole);
        if(whole) s->book.weight=std::clamp(s->book.weight+whole,0,Most);
        if((s->book.weight==0 && s->carry<0.f) || (s->book.weight==Most && s->carry>0.f)) s->carry=0.f;
        if(layer>0 && !(s->book.seen&(1u<<layer))) s->book.seen|=1u<<layer;
        const int stage=stageOf(s->book.weight);
        p->m_abyssStage=static_cast<unsigned char>(stage);
        if(stage!=s->sentStage || (s->book.weight!=s->sentWeight && now-s->sentAt>=10000u)) tell(w,*p,*s,here,out);
        const bool unsaved=std::memcmp(&s->book,&s->saved,sizeof(Book))!=0;
        if(unsaved && (stage!=stageOf(s->saved.weight) || s->book.seen!=s->saved.seen || now-s->savedAt>=20000u))
            save(w,*p,*s);
    }
}
}

// Close enough to hear the chain, in sight of its fall, or part of the fight.
bool witnessedKeeper(World &w,Creature &p,const Creature &keeper) {
    const auto &where=keeper.m_entityData.position;
    const float distance=plasma::Vector<3,float>(where-p.m_entityData.position).squaredLength();
    if(distance<=12.f*12.f || p.m_hitCounts.count(keeper.m_id) || keeper.m_opponentId==p.m_id)return true;
    const Creature *pet=w.creatureByID(p.m_companionId);
    if(pet && pet->m_entityData.ownerId==p.m_id && pet->m_hitCounts.count(keeper.m_id))return true;
    Point center=where;center[2]+=Fixed((std::max)(.5f,keeper.m_entityData.appearance.size[2]*.4f));
    return distance<=45.f*45.f && w.interactionLine(p.sightPosition(),center,46.f);
}
void abyssKeeperFell(World &w,const Zone &zone,const Creature &keeper)
{
    if(w.m_client || !abyss::world(w)) return;
    for(const auto &actor:w.m_creatures) {
        Creature *p=actor.second;
        if(!p || p->m_entityData.hostilityType!=HostilityPlayer || p->m_entityData.hp<=0) continue;
        const auto &pos=p->m_entityData.position;
        if(int(pos[0])/BlocksPerZone!=zone.m_position[0] || int(pos[1])/BlocksPerZone!=zone.m_position[1] ||
           !town_depths::inScarChamber(&zone,pos) || !witnessedKeeper(w,*p,keeper))continue;
        auto *s=abyss::session(w,*p);
        if(!s || s->book.weight<=0)continue;
        abyss::lighten(*s,s->book.weight-abyss::KeeperRelief);
        abyss::save(w,*p,*s); // A failed write remains dirty for the regular checkpoint.
        s->sentAt=unsigned(w.getClock())-10000u;
    }
}

// The sealed rest shrine and the lift crew's supply cache (operateScar).
void abyssStation(World &w,Zone &zone,Creature &player,const Interaction &use,ServerUpdates &out,
                  const Zone::Object &object,ScarStation role,int slot,const ScarLedger &old,const CrownPlan &crown)
{
    using namespace abyss;
    (void)crown;
    if(std::memcmp(use.homeOwner,player.m_legacySeal.data(),player.m_legacySeal.size())) return;
    auto *s=session(w,player);
    if(!s) return;
    const std::int64_t floor=zone.m_scarInstance?zone.m_scarInstance:slot;
    // The traveler's own descent must stand on this landing (a stranger's ledger cannot rest here).
    const bool here=old.active==floor && floor>=Start && (!zone.m_scarInstance || zone.m_scarPageLoaded);
    ServerUpdates::ScarPassage e{};
    e.player=player.m_id; e.worldSeed=w.getSeed(); e.position=object.position; e.depth=floor;
    e.layer=layerOf(floor); e.anchor=old.anchor;
    auto show=[&](int stock) {
        e.reply=StationPage;e.move=int(role);e.archiveDone=use.position[2];
        e.deepest=s->book.lastShrine;
        e.discoveries=role==ScarStation::Cache?unsigned(stock):unsigned(s->book.weight);
        out.scarPassages.push_back(e);
    };
    if(role==ScarStation::Shrine) {
        e.reply=ShrinePage;
        if(!here) e.move=2;
        else if(!defeated(w,zone)) e.move=1;
        else if(use.homeRevision!=StationMark+RestHere ||
                use.pickupKey!=stationStamp(floor,RestHere,0)){show(0);return;}
        else {
            ScarLedger next=old;
            if(next.active>next.anchor) next.anchor=next.active;
            const auto key=traveler::key("nova/living-world/scar/",use.homeOwner);
            if(key.empty()) return;
            Session rested=*s;
            lighten(rested,residual(e.layer));
            ++rested.book.rests;
            rested.book.lastShrine=int((std::min)(floor,std::int64_t(INT32_MAX)));
            const unsigned mark=1u<<e.layer;
            const bool firstRelic=e.layer>0 && layers[e.layer].first==floor && !(rested.book.relics&mark);
            if(!firstRelic && old.anchor==next.anchor && s->book.lastShrine==rested.book.lastShrine &&
               s->book.weight==rested.book.weight && player.m_entityData.hp>=player.maxHP()) {
                e.move=4;out.scarPassages.push_back(e);return;
            }
            std::vector<Item> offerings;
            if(firstRelic) {
                rested.book.relics|=mark;
                offerings.push_back(relic(e.layer,player.m_entityData.level));
            }
            if(!leaveAtFeet(w,player,offerings,out,[&] {
                return (next.anchor==old.anchor || w.m_database.write(key,reinterpret_cast<const char*>(&next),sizeof(next)))
                    && save(w,player,rested);
            })) { e.move=3;out.scarPassages.push_back(e);return; }
            *s=rested;
            player.m_abyssStage=static_cast<unsigned char>(stageOf(s->book.weight));
            player.m_entityData.hp=player.maxHP();
            if(firstRelic)e.archiveDone=e.layer;
            e.anchor=next.anchor; e.deepest=next.deepest; e.discoveries=unsigned(s->book.weight); e.move=0;
            chime(object.position,SoundMagic02,.62f,out);
            tell(w,player,*s,floor,out,true);
        }
    } else {
        e.reply=CachePage;
        if(!here) e.move=2;
        else {
            const auto key=cacheKey(floor,use.homeOwner);
            BytesIO data; bool found=false;
            int stock=FullStores;
            if(key.empty() || !w.m_database.readOptional(key,data,found))stock=-1;
            else if(found) {
                unsigned char stored=0;
                if(data.size()==1)data.read(&stored,1);
                stock=remainingStores(stored);
            }
            if(stock<0)e.move=3;
            else if(stock==0)e.move=1;
            else {
                const int choice=use.homeRevision>=StationMark+TakeDraught && use.homeRevision<=StationMark+PackStores?
                    use.homeRevision-StationMark:0;
                const int packed=takeStores(stock,choice);
                if(!packed || use.pickupKey!=stationStamp(floor,choice,stock)){show(stock);return;}
                const unsigned char kept=static_cast<unsigned char>(0xa0|(stock-packed));
                Item ration;ration.category=ItemCategoryConsumable;ration.id=ConsumableLifePotion;
                ration.level=static_cast<short>(std::clamp(int(player.m_entityData.level),1,32000));
                std::vector<Item> provisions(packed&3,ration);
                if(packed&4){ration.id=ConsumableGlowcapBroth;provisions.push_back(ration);}
                if(!leaveAtFeet(w,player,provisions,out,[&] {
                    return w.m_database.write(key,reinterpret_cast<const char*>(&kept),1);
                })){e.move=3;out.scarPassages.push_back(e);return;}
                e.discoveries=unsigned(packed);e.archiveDone=stock-packed;
                chime(object.position,SoundCraft,.74f,out);
            }
        }
    }
    out.scarPassages.push_back(e);
}
