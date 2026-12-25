// 2.2.39 the deep floors' mimics and every unmasked mimic's hoard. Included at the end of
// WollayEcology.cpp, so it shares the wayside maws' tells, fight and Chronicle tag.
//
// On a designed town floor of a living world (territory revision 7) a side cave whose expedition
// chest was retired still has its lamp burning over bare ground (TownDepths mimicLair). Very rarely
// something has moved into one:
//  - the Gilded Hoard (VaultJaw), a false treasure room: a great coffer on a heap of coin. Its coins
//    lie as evenly as scales and never slide; it breathes; its shadow has feet; a sour haze creeps
//    off it along the floor. Unmasked, the Hoard Maw spills its heap outward (a ring on the ground
//    that leaves coins to stumble on).
//  - the Worn Stairway (StairJaw), a false way down: a stair-head arch whose steps sink into a dark
//    that is only painted on its face (walk round it). The floor's dust drifts in toward it, where a
//    true way down breathes out. Unmasked, the Stair Maw draws a long breath that pulls a traveler
//    along a lane back into its jaws.
// One floor in seven of a town keeps a hoard, one in nine (of the rest) a stair. Each is a runtime
// actor raised only while a traveler stands on its floor near the cave; its waking and its death
// are kept in a small record of its own ("nova/ecology/v1/deep/..."), so older saves are untouched
// and a slain one leaves the cave empty for twelve days.
namespace cube { namespace ecology {
namespace {
constexpr long long DeepIdBase=0x4d44000000000000ll;
struct DeepRecord { int magic=0x3150444d,revealed=0,slain=-1000,spare=0; };
long long deepId(int townX,int townY,int floor,Role r) {
    return DeepIdBase|(static_cast<long long>(unsigned(townX/8)&0xfffffu)<<25)|
           (static_cast<long long>(unsigned(townY/8)&0xfffffu)<<5)|(static_cast<long long>(floor&15)<<1)|(r==StairJaw?1:0);
}
bool deepActor(long long id) { return (id&static_cast<long long>(0xffff000000000000ull))==DeepIdBase; }
std::string deepKey(int townX,int townY,int floor,Role r) {
    return "nova/ecology/v1/deep/"+std::to_string(townX)+"_"+std::to_string(townY)+"/"+std::to_string(floor)+
           (r==StairJaw?"/stair":"/hoard");
}
struct DeepLair { Pos foot; float yaw=0.f; int townX=0,townY=0,floor=0; Role form=VaultJaw; };
struct DeepVisit {
    Local behavior;
    unsigned heardAt=0;
    int voice=0;
    float pitch=1.f;
    bool heard=false,pending=false;
};
}
struct DeepMemory {
    std::unordered_map<std::string,std::pair<int,DeepRecord>> records;
    std::map<long long,DeepLair> lairs;
    std::map<long long,int> retry;
    std::map<long long,DeepVisit> sites;
};
namespace {
DeepMemory &deepMemory(World &w) {
    auto &memory=ambush::roads(w).deepMimics;
    if(!memory)memory=std::make_shared<DeepMemory>();
    return *memory;
}
DeepRecord readDeep(World &w,const std::string &k) {
    auto &cache=deepMemory(w).records;
    auto found=cache.find(k);
    if(found!=cache.end() && found->second.first==w.m_day)return found->second.second;
    DeepRecord d;BytesIO data;bool exists=false;
    if(!w.m_database.isOpen() || !w.m_database.readOptional(k,data,exists))return d;
    if(exists && data.size()==int(sizeof(d))) {
        data.read(&d,sizeof(d));
        if(d.magic!=DeepRecord().magic || d.revealed<0 || d.revealed>1)d=DeepRecord();
    }
    if(cache.size()>256)cache.clear();
    cache[k]={w.m_day,d};
    return d;
}
bool writeDeep(World &w,const std::string &k,const DeepRecord &d) {
    if(!w.m_database.write(k,reinterpret_cast<const char*>(&d),sizeof(d)))return false;
    deepMemory(w).records[k]={w.m_day,d};
    return true;
}
// The floors of a town that keep one: a pure function of the world and the town.
Role deepTenant(unsigned seed,int townX,int townY,int floor) {
    const unsigned h=wollay::landHash(seed^0x64656570u,townX/8+floor*7919,townY/8);
    if(h%7u==3u)return VaultJaw;
    if((h/7u)%9u==4u)return StairJaw;
    return None;
}
bool openFoot(World &w,Zone &home,const Pos &foot) {
    const int x=int(foot[0]),y=int(foot[1]),z=voxelFloor(foot[2]);
    return w.getBlock(x,y,z-1,&home).isSolid() && w.getBlock(x,y,z,&home).blockType()==BlockAir &&
           w.getBlock(x,y,z+1,&home).blockType()==BlockAir && w.getBlock(x,y,z+2,&home).blockType()==BlockAir;
}
// Keep the answer at its source. Singing cannot reveal a mimic or reach through a closed door.
bool hearDeepPhrase(World &w,const Creature &singer,const Creature &maw,Role role,DeepVisit &visit,int voice,float pitch) {
    const auto &e=maw.m_entityData;
    if(!deepMaw(role) || state(e.questZone[2])!=Quiet || e.hp<=0 || singer.m_entityData.hp<=0)return false;
    const unsigned now=static_cast<unsigned>(w.getClock());
    if(visit.heard && now-visit.heardAt<1800u)return false;
    if(!w.interactionLine(singer.m_entityData.position,e.position,18.f))return false;
    visit.heard=true;visit.pending=true;visit.heardAt=now;visit.voice=voice;visit.pitch=pitch;
    return true;
}
void answerDeepPhrase(World &w,const Creature &maw,Role role,bool revealed,DeepVisit &visit,ServerUpdates &out) {
    if(!visit.pending)return;
    const unsigned age=static_cast<unsigned>(w.getClock())-visit.heardAt;
    if(age<360u && !revealed)return;
    visit.pending=false;
    const auto &e=maw.m_entityData;
    if(age>1600u || revealed || e.hp<=0 || state(e.questZone[2])!=Quiet)return;
    const bool stair=role==StairJaw;
    const float yaw=e.rotation[2]*.017453293f,sideX=std::cos(yaw),sideY=std::sin(yaw);
    const Pos lip=e.position+Pos(Vec(-sideY*.9f,sideX*.9f,.42f-e.appearance.size[2]*.5f));
    mawNoise(out,lip,stair?visit.voice:SoundPickup,stair?visit.pitch*.75f:1.17f,stair?.32f:.26f);
    for(float side:{-1.f,1.f}) {
        ServerUpdates::ParticlePacket grain;
        grain.position=lip+Pos(Vec(sideX*side*(stair?.45f:.95f),sideY*side*(stair?.45f:.95f),0.f));
        grain.type=ParticleLitCube;grain.color=mawVoice(role).flecks;
        grain.count=stair?3:2;grain.size=stair?.09f:.14f;grain.spread=.10f;
        grain.acceleration=stair?Vec(-sideY*1.5f,sideX*1.5f,.32f):Vec(-sideX*side*1.8f,-sideY*side*1.8f,.10f);
        out.particles.push_back(grain);
    }
}
}
void soundDeepPhrase(World &w,const Creature &singer,int voice,float pitch) {
    if(w.m_client || !w.m_livingGeography || w.m_marketTerritories<7 || !w.m_roadAmbushes ||
       !w.m_roadAmbushes->deepMimics)return;
    int x=0,y=0,floor=-1;
    if(!town_depths::locate(w,singer.m_entityData.position,x,y,floor) || floor<0)return;
    const Role form=deepTenant(unsigned(w.m_generationSeed),x,y,floor);
    if(!deepMaw(form))return;
    const auto id=deepId(x,y,floor,form);
    const auto *maw=w.creatureByID(id);
    if(!maw)return;
    auto &sites=w.m_roadAmbushes->deepMimics->sites;
    hearDeepPhrase(w,singer,*maw,form,sites[id],voice,pitch);
}
void deepHit(World &w,Creature &c,bool killed) {
    if(!deepActor(c.m_id) || !w.m_database.isOpen())return;
    const Role r=role(c.m_entityData.questZone[2]);
    const int floor=int((c.m_id>>1)&15);
    const auto k=deepKey(c.m_entityData.questZone[0],c.m_entityData.questZone[1],floor,r);
    const DeepRecord prior=readDeep(w,k);
    DeepRecord d=prior;
    if(!prior.revealed && !killed)signalMaw(w,c,r,MawOpens);
    if(killed) {d.revealed=0;d.slain=w.m_day;}
    else d.revealed=1;
    if(std::memcmp(&prior,&d,sizeof(d))!=0)writeDeep(w,k,d);
}
// A real use has the same hand reach on the client and the host. Always
// check the actual creature and its current position, never a packet's aim.
bool canOpenMaw(World &w,Creature &traveler,Creature &maw) {
    const auto &e=maw.m_entityData,&p=traveler.m_entityData;
    if(!dormant(e.questZone[2]) || p.hostilityType!=HostilityPlayer || !(p.hp>0.f && e.hp>0.f) ||
       traveler.m_awaitingField || traveler.m_downState || p.stunTime>0 || p.actionLockTime>0 || p.rollTime>0)return false;
    Vec gap(p.position-e.position);
    const auto &size=e.appearance.size;
    if(std::abs(gap[2])>(p.appearance.size[2]+size[2])*.5f+1.f)return false;
    const float reach=3.4f+.5f*(std::max)(size[0],size[1]);
    return gap.squaredLength()<=reach*reach && !w.ceilingBetween(p.position,e.position) &&
           w.interactionLine(traveler.sightPosition(),e.position,reach+.75f);
}
void wakeMaw(World &w,Creature &c,Creature &p,bool opened,ServerUpdates &out,std::set<Zone *> &changed) {
    auto &e=c.m_entityData;
    const Role r=role(e.questZone[2]);
    if(w.m_client || c.m_entityData.hp<=0 || !dormant(e.questZone[2]) || p.m_entityData.hostilityType!=HostilityPlayer ||
       (opened && !canOpenMaw(w,p,c)))return;
    Local *site=nullptr;
    if(deepMaw(r)) {
        if(!deepActor(c.m_id))return;
        auto &memory=deepMemory(w);
        const auto found=memory.lairs.find(c.m_id);
        if(found==memory.lairs.end())return;
        site=&memory.sites[c.m_id].behavior;
        const auto &lair=found->second;
        const auto key=deepKey(lair.townX,lair.townY,lair.floor,r);
        auto prior=readDeep(w,key);
        if(prior.revealed)opened=false;
        else {prior.revealed=1;if(!writeDeep(w,key,prior))return;}
    } else {
        const auto &slot=e.spawnSlot;
        auto *z=w.zone(slot[0],slot[1]);
        if(!z || !readSite(w,*z))return;
        site=&z->m_ecology;
        auto prior=site->book;
        if(prior.revealed)opened=false;
        else {prior.revealed=1;if(!writeSite(w,*z,prior))return;}
    }
    // Claim the site before publishing either event. A second simultaneous
    // user sees Revealed and cannot begin another grab or spawn new loot.
    change(c,r,Revealed);
    halt(c);
    c.clearPath();
    c.m_aggro[p.m_id]=1.f;
    out.aggro.push_back({c.m_id,p.m_id,1.f,0});
    site->caster=c.m_id;site->opener=opened?p.m_id:0;site->beat=0;
    site->toldAt=site->grabbedAt=unsigned(w.getClock());
    Vec dir(p.m_entityData.position-e.position);dir[2]=0;
    const float length=dir.length();
    if(length>.01f) {
        dir/=length;
        e.rotation[2]=std::atan2(-dir[0],dir[1])*57.2957795f;
    }
    signalMaw(w,c,r,opened?MawGrabs:MawOpens);
    unseatMaw(c,r,true,out);
    if(!opened)return;
    // A short non-damaging tug seats the opener in the jaws. No teleports,
    // no constant attachment and no state to transfer to a different world.
    HitPacket grab;
    grab.attackerId=c.m_id;grab.targetId=p.m_id;grab.position=p.m_entityData.position;
    grab.damage=0.f;grab.stunTime=710;grab.actionLockTime=800;
    grab.direction=-dir*std::clamp((length-1.32f)*5.3f,0.f,12.f)+Vec(0,0,2.3f);
    if(&p==w.m_localPlayer)out.hits.push_back(grab);
    w.applyHit(grab,&out,&changed);
}

void depthMimics(World &w,const std::list<Creature *> &players,const sky::Sky &sky,ServerUpdates &out) {
    if(w.m_client || !w.m_livingGeography || w.m_marketTerritories<7 || !w.m_database.isOpen())return;
    auto &memory=deepMemory(w);
    auto &lairs=memory.lairs;
    auto &retry=memory.retry;
    auto &sites=memory.sites;
    const int clock=w.getClock();
    for(auto *p:players) {
        const auto &at=p->m_entityData.position;
        if(p->m_entityData.hp<=0)continue;
        int townX=0,townY=0,floor=-1;
        if(!town_depths::locate(w,at,townX,townY,floor) || floor<0 || townX<0)continue;
        auto *z=w.zone(int(at[0])/256,int(at[1])/256);
        if(!z || z->m_depthTownX!=townX || z->m_depthTownY!=townY)continue;
        const Role r=deepTenant(unsigned(w.m_generationSeed),townX,townY,floor);
        if(r==None)continue;
        const long long id=deepId(townX,townY,floor,r);
        auto found=lairs.find(id);
        if(found==lairs.end()) {
            auto again=retry.find(id);
            if(again!=retry.end() && clock-again->second>=0 && clock-again->second<5000)continue;
            DeepLair lair;lair.townX=townX;lair.townY=townY;lair.floor=floor;lair.form=r;
            if(!town_depths::mimicLair(w,*z,floor,r==StairJaw?1:0,lair.foot,lair.yaw)) {retry[id]=clock;continue;}
            found=lairs.emplace(id,lair).first;
        }
        const auto &lair=found->second;
        if(distance(at,lair.foot)>80.f*80.f || w.creatureByID(id))continue;
        auto *home=w.zone(int(lair.foot[0])/256,int(lair.foot[1])/256);
        if(!home || !openFoot(w,*home,lair.foot))continue;
        const auto record=readDeep(w,deepKey(townX,townY,floor,r));
        if(record.slain>=0 && w.m_day<record.slain+12)continue;
        // Raise the waiting thing in its cave, still in its disguise.
        Spawn s;s.race=races[r];
        s.level=(std::max)(1,int(home->cell.level))+floor*3+3;
        fillAppearance(s.race,s.appearance,nullptr);w.equip(&s,false);
        guise(s.appearance,r);
        auto *c=new Creature(id);c->reset();
        auto &d=c->m_entityData;
        d.race=s.race;d.classType=s.classType;d.appearance=s.appearance;d.equipment=s.equipment;d.multipliers=s.multipliers;
        d.level=s.level;d.hostilityType=HostilityFriendlyNpc;
        d.questZone={townX,townY,tag(r,Quiet)};
        d.position=lair.foot;d.position[2]+=Fixed(d.appearance.size[2]*.5f);d.origin=d.position;
        d.rotation[2]=lair.yaw;
        d.spawnSlot={int(lair.foot[0])/256,int(lair.foot[1])/256,-2-static_cast<int>((id^(id>>30))&0x3fffffff)};
        strncpy_s(d.name,names[r],_TRUNCATE);
        d.hp=c->maxHP();c->m_despawnDistance=100.f;
        c->m_behavior=new Stay;
        w.m_creatures[id]=c;
        sites.erase(id);
    }
    // Each standing one: the same tells and the same fight as the wayside maws.
    std::set<Zone *> changed;
    for(auto it=lairs.begin();it!=lairs.end();++it) {
        auto *c=w.creatureByID(it->first);
        if(!c) {sites.erase(it->first);continue;}
        if(c->m_entityData.hp<=0)continue;
        const auto &lair=it->second;
        Creature *traveler=nullptr;float best=52.f*52.f;
        for(auto *p:players)if(p->m_entityData.hp>0) {
            const float d=distance(c->m_entityData.position,p->m_entityData.position);
            if(d<best){best=d;traveler=p;}
        }
        const auto k=deepKey(lair.townX,lair.townY,lair.floor,lair.form);
        const auto record=readDeep(w,k);
        auto &visit=sites[it->first];
        tendMaw(w,*c,lair.form,visit.behavior,record.revealed!=0,traveler,best,players,out,changed);
        answerDeepPhrase(w,*c,lair.form,record.revealed!=0,visit,out);
    }
    for(auto *zone:changed){zone->m_modified=true;out.items.emplace_back(*zone);}
}
// The hoard an unmasked mimic carried: the chime on any (it hums near another waiting one), and in
// living worlds a piece of gear for whoever brought it down (blue by the road, one in three purple;
// purple below, one in four legendary) and a heavy purse, gold for the coffers and the toll collector.
void spoils(World &w,Creature &c,Creature *owner,std::set<Zone *> *changed) {
    const int t=c.m_entityData.questZone[2];
    const Role r=role(t);
    if(w.m_client || !owner || !mimic(r) || state(t)!=Revealed)return;
    const auto &e=c.m_entityData;
    Item chime;chime.category=ItemCategoryNeck;chime.material=ItemMaterialGold;chime.modifier=ChimeMark;
    chime.level=1;chime.rarity=1;
    w.dropReservedItem(chime,e.position,0,1.f,changed,owner);
    if(!w.m_livingGeography || w.m_marketTerritories<7)return;
    const unsigned key=wollay::landHash(unsigned(c.m_id)^unsigned(w.m_generationSeed),w.m_day,int(r));
    const int level=(std::max)(1,int(e.level));
    int rarity=deepMaw(r)?ItemRarityPurple:ItemRarityBlue;
    if(deepMaw(r)?key%4u==1u:key%3u==1u)++rarity;
    const int kind=owner->m_entityData.hostilityType==HostilityPlayer?int(owner->m_entityData.classType):int(ClassWarrior);
    Item piece=(key>>4)&1u?w.randomWeapon(level,rarity,kind):w.randomArmor(level,rarity,kind);
    piece.rarity=static_cast<unsigned char>(rarity);
    const float a=float((key>>8)%360u)*.0174533f;
    w.dropReservedItem(piece,e.position+Pos(Vec(std::cos(a)*.8f,std::sin(a)*.8f,0.f)),float((key>>8)%360u),1.f,changed,owner);
    const bool gilded=r==HoardJaw || r==VaultJaw || r==PeddlerJaw;
    int coins=int(itemPowerScale(float(level),ItemRarityBlue)*(deepMaw(r)?220.f:gilded?150.f:80.f));
    for(int metal:{ItemMaterialGold,ItemMaterialSilver}) {
        const int stack=metal==ItemMaterialGold?coins/10000:coins/100%100;
        if(stack<=0)continue;
        Item coin;coin.category=ItemCategoryCoin;coin.id=CoinCoin;coin.material=static_cast<unsigned char>(metal);
        coin.level=static_cast<short>(stack);
        const float b=a+(metal==ItemMaterialGold?2.1f:4.2f);
        w.dropReservedItem(coin,e.position+Pos(Vec(std::cos(b)*.9f,std::sin(b)*.9f,0.f)),0.f,.75f,changed,owner);
    }
}
} }
