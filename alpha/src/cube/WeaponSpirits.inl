// 2.2.39 weapon spirits, the host's part (WeaponSpirits.h). Included at the end of WollayJourney.cpp,
// inside namespace cube, so it shares the journey's effect helpers (chips, noise, fordSurface, the cues).
// No rand(): every decision is a hash of the world seed, the clock and the creatures involved.
namespace spirits {
namespace {
using SPoint = plasma::Vector<3, Fixed>;
using STint = plasma::Vector<4, float>;
using SVec = plasma::Vector<3, float>;

unsigned mix(unsigned h)
{
    h ^= h >> 16; h *= 0x7feb352du; h ^= h >> 15; h *= 0x846ca68bu; h ^= h >> 16;
    return h;
}
bool night(const World &w) { return w.m_time >= 20 * 3600000 || w.m_time < 5 * 3600000; }

// The slow part of a spirit's waking, per traveler and weapon (the world database; fixed size).
struct Memory {
    int version = 1, points = 0, bosses = 0, places = 0, deeds = 0, stageDay = -1, deepDay = -1, stage = 0;
    unsigned long long regions = 0;
};
static_assert(sizeof(Memory) == 40, "the saved record is 40 bytes");
enum Deed { DeedLegend = 1, DeedKeeper = 2, DeedAbyss = 4, DeedScar = 8, DeedTitan = 16, DeedVault = 32 };
struct Entry {
    Memory m;
    int lastX=-1,lastY=-1;
    std::set<unsigned> sessionCountries;
};
} // namespace
struct Ledger {
    std::map<std::string,Entry> entries;
    std::map<long long,int> lastFind;
};
namespace {
Ledger &ledger(World &w) {
    if(!w.m_spiritLedger) w.m_spiritLedger=std::make_shared<Ledger>();
    return *w.m_spiritLedger;
}
// The record's key: the traveler's seal and the weapon's signature. A world without traveler seals keeps
// the record for the session only.
std::string keyOf(World &w, Creature &bearer, const Item &blade)
{
    const std::string root = traveler::key("nova/weapon-spirit/v1/", bearer.m_legacySeal.data());
    if (root.empty() || !w.m_database.isOpen())
        return "session/" + std::to_string(bearer.m_id) + "/" + std::to_string(signature(blade));
    return root + "/" + std::to_string(signature(blade));
}
bool persistent(const std::string &key) { return key.compare(0, 8, "session/") != 0; }
Entry *recall(World &w, const std::string &key)
{
    auto &l = ledger(w);
    auto found = l.entries.find(key);
    if (found != l.entries.end()) return &found->second;
    if(l.entries.size()>=256 && persistent(key)) {
        for(auto it=l.entries.begin();it!=l.entries.end();) {
            if(persistent(it->first)) it=l.entries.erase(it); else ++it;
        }
    }
    Entry entry;
    if (persistent(key)) {
        BytesIO bytes; bool present = false;
        if (!w.m_database.readOptional(key, bytes, present)) return nullptr;
        if (present) {
            if (bytes.size() != int(sizeof(Memory))) return nullptr;
            bytes.read(&entry.m, sizeof(Memory));
            if (entry.m.version != 1 || entry.m.stage<0 || entry.m.stage>MaxStage ||
                entry.m.points<0 || entry.m.bosses<0 || entry.m.places<0) return nullptr;
        }
    }
    return &l.entries.emplace(key, entry).first->second;
}
// A great foe or new country is saved immediately. Ordinary kills share the database write queue.
void keep(World &w, const std::string &key, Entry &e, bool now)
{
    if (!persistent(key)) return;
    if (!now) {
        w.m_database.writeLater(key,reinterpret_cast<const char*>(&e.m),sizeof(e.m));
        return;
    }
    if (!w.m_database.write(key,reinterpret_cast<const char*>(&e.m),sizeof(e.m)))
        w.m_database.writeLater(key,reinterpret_cast<const char*>(&e.m),sizeof(e.m));
}

// The old 64 marks preserved total progress but could not distinguish countries that hashed
// to the same mark. A sheet now covers 32 by 32 actual countries, one bit per country.
bool visitCountry(World &w,Entry &e,const std::string &key,int x,int y,bool &fresh)
{
    fresh=false;
    if(x<0 || y<0 || x>=BlocksPerWorld/1024 || y>=BlocksPerWorld/1024)return false;
    if(e.lastX==x && e.lastY==y)return true;
    const unsigned long long oldBit=1ull<<(mix(unsigned(x)*0x9e3779b1u^unsigned(y)*0x85ebca6bu)&63u);
    Memory next=e.m;
    auto credit=[&]{
        if(next.places<INT32_MAX)++next.places;
        next.points=(std::min)(next.points,INT32_MAX-6)+6;
        next.regions|=oldBit;fresh=true;
    };
    if(!persistent(key)) {
        if(e.sessionCountries.insert((unsigned(x)<<16)|unsigned(y)).second)credit();
    } else {
        const auto root=key+"/countries/v2/";
        const auto sheet=root+std::to_string(x/32)+"_"+std::to_string(y/32);
        const int cell=(y%32)*32+x%32;const unsigned char bit=static_cast<unsigned char>(1u<<(cell%8));
        unsigned char seen[128]{};BytesIO blob;bool found=false;
        if(!w.m_database.readOptional(sheet,blob,found))return false;
        if(found){if(blob.size()!=sizeof(seen))return false;blob.read(seen,sizeof(seen));}
        if(!(seen[cell/8]&bit)) {
            unsigned long long inherited=next.regions;BytesIO previous;bool adopted=false;
            const auto migration=root+"unplaced";
            if(!w.m_database.readOptional(migration,previous,adopted))return false;
            if(adopted){if(previous.size()!=sizeof(inherited))return false;previous.read(&inherited,sizeof(inherited));}
            const bool historical=(inherited&oldBit)!=0;
            if(historical)inherited&=~oldBit;else credit();
            seen[cell/8]|=bit;
            if(!w.m_database.writeAtomically([&]{
                return w.m_database.write(sheet,reinterpret_cast<const char*>(seen),sizeof(seen)) &&
                    ((adopted && !historical) || w.m_database.write(migration,reinterpret_cast<const char*>(&inherited),sizeof(inherited))) &&
                    (!fresh || w.m_database.write(key,reinterpret_cast<const char*>(&next),sizeof(next)));
            })){fresh=false;return false;}
        }
    }
    e.m=next;e.lastX=x;e.lastY=y;return true;
}

// What the next stage asks of the spirit's memory.
bool due(const Memory &m, int stage)
{
    switch (stage) {
    case 0: return m.points >= 40;
    case 1: return m.points >= 150 && m.bosses >= 1;
    case 2: return m.points >= 360 && m.bosses >= 3 && m.places >= 5;
    case 3: return m.points >= 720 && m.bosses >= 6 && m.places >= 10 && m.deeds != 0;
    default: return false;
    }
}

void speak(World &w, Creature &bearer, int id, int line, ServerUpdates &out)
{
    journey::Cue cue{};
    cue.actor = bearer.m_id; cue.worldSeed = w.getSeed(); cue.art = journey::SpiritSpeechCue;
    cue.before = speech(id, line);
    out.journeyCues.push_back(cue);
    ServerUpdates::SoundPacket words;
    words.position = bearer.sightPosition();
    words.sound = spirit(id).shape == Wave ? journey::DawnWhisper : journey::NightWhisper;
    words.volume = .55f;
    out.sounds.push_back(words);
    bearer.m_journey.spiritTalkMs = 20 * 60000;
    const auto *blade=wielded(bearer.m_entityData.equipment);
    if(blade && identity(*blade)==id)spirit_folio::hear(w,bearer,id,stage(*blade)>=MaxStage || line==Unfold,out);
}
// An event line (a great foe, a new country, a deep place) waits at least six minutes after the last line.
bool mayRemark(const Creature &bearer) { return bearer.m_journey.spiritTalkMs <= 14 * 60000; }

void send(World &w, Creature &bearer, const Item &blade, unsigned char flags, ServerUpdates &out)
{
    journey::Cue cue{};
    cue.actor = bearer.m_id; cue.worldSeed = w.getSeed(); cue.art = journey::SpiritStageCue;
    cue.gear = signature(blade); cue.before = blade.flags & Bits; cue.after = flags & Bits;
    journey::receiveWorldCue(w, bearer, cue, true);
    out.journeyCues.push_back(cue);
}

// Perhaps the next stage: at most one a day (the first comes as soon as it is due), each seen as the
// spirit's own light rising round its bearer and, from the second, heard in its own words.
void advance(World &w, Creature &bearer, Item &blade, const std::string &key, Entry &e, ServerUpdates &out)
{
    Memory &m = e.m;
    const int now = stage(blade);
    if (now < 0 || now < m.stage) return; // the recorded stage is restored by the next synchronization
    if (m.stage < now) { m.stage = now; keep(w, key, e, true); }
    if (now >= MaxStage || !due(m, now) || (now > 0 && m.stageDay >= w.m_day)) return;
    const int next = now + 1;
    const int id = identity(blade);
    const Spirit &sp = spirit(id);
    Memory awakened=m;
    awakened.stage=next; awakened.stageDay=w.m_day;
    if(persistent(key) && !w.m_database.write(key,reinterpret_cast<const char*>(&awakened),sizeof(awakened))) return;
    m=awakened;
    send(w, bearer, blade, staged(blade.flags, next), out);
    const STint tone(sp.r, sp.g, sp.b, .9f);
    const SPoint feet = bearer.m_entityData.position;
    for (int i = 0; i < 4 + 2 * next; ++i) {
        const float a = float(i) * 1.7f;
        journey::chips(out, feet + SPoint(std::cos(a) * .7f, std::sin(a) * .7f, .3f + .25f * float(i)),
                       SVec(0, 0, 1.3f), tone, .08f + .02f * float(next), 1, ParticleGlow);
    }
    ServerUpdates::SoundPacket chime;
    chime.position = bearer.sightPosition();
    chime.sound = next == 1 ? SoundMagic0256 : SoundUpgrade2;
    chime.pitch = next == 1 ? 1.3f : .78f + .06f * float(next);
    chime.volume = next == 1 ? .22f : .4f;
    out.sounds.push_back(chime);
    if (next == 2) speak(w, bearer, id, Wake, out);
    else if (next == 3) speak(w, bearer, id, Signature, out);
    else if (next == 4) speak(w, bearer, id, Unfold, out);
}

// Is this traveler underground in a deep place: a town's carved depths or the Scar, with rock overhead?
bool deep(World &w, Creature &c)
{
    const auto &p = c.m_entityData.position;
    Zone *z = w.zone(int(p[0]) / 256, int(p[1]) / 256);
    if (!z || !(z->m_cavernLandscape || z->m_scarInstance || z->m_deepFloor)) return false;
    return w.rayLength(c.sightPosition(), SVec(0, 0, 1), 24.f, false, true) < 23.5f;
}

// Search the fallen creature's footing first. Flying creatures and blocked ledges can
// leave a find on the slayer's side. Never spend the finding date on an unloaded cell.
bool fallingPlace(World &w,Creature &victim,Creature &owner,SPoint &rest)
{
    for(Creature *anchor:{&victim,&owner}) {
        const SPoint feet=anchor->m_entityData.position-SPoint(0,0,Fixed(anchor->m_entityData.appearance.size[2]*.5f));
        for(const auto &offset:{SVec(0,0,0),SVec(.8f,0,0),SVec(-.8f,0,0),SVec(0,.8f,0),SVec(0,-.8f,0)}) {
            const SPoint column=feet+SPoint(offset);
            const int x=int(column[0]),y=int(column[1]);
            Zone *z=w.zone(x/256,y/256);if(!z || x<0 || y<0)continue;
            const int h=int(feet[2]+Fixed(.08f));
            for(int step:{0,1,-1,-2,-3,-4}) {
                SPoint trial(column[0],column[1],Fixed(h+step));
                if(!reachable_drops::openFloor(w,trial) || reachable_drops::inChest(w,trial,.2f) ||
                   !w.interactionLine(anchor->sightPosition(),trial+SPoint(0,0,.3f),8.f))continue;
                if(anchor==&victim && plasma::Vector<3,float>(owner.m_entityData.position-trial).squaredLength()<100.f &&
                   !w.interactionLine(owner.sightPosition(),trial+SPoint(0,0,.3f),12.f))continue;
                rest=trial;return true;
            }
        }
    }
    return false;
}
int originOf(int source)
{
    switch (source) {
    case SourceLegend: return FromLegend;
    case SourceTitan: return FromLegend | FromAny;
    case SourceAbyss: return FromAbyss;
    case SourceScar: return FromScar;
    case SourceKeeper: return FromDeep;
    case SourceVault: return FromStar;
    default: return FromAny;
    }
}
// A star vault's chamber on its open night: the first traveler to stand inside finds what it kept (half of
// the vaults keep a kindred weapon), once for each vault in the world.
void vault(World &w, Creature &c, std::set<Zone *> &changed)
{
    if (!w.m_livingGeography) return;
    const auto &p = c.m_entityData.position;
    Zone *z = w.zone(int(p[0]) / 256, int(p[1]) / 256);
    if (!z || z->m_skyFeature.kind != sky::Site::StarVault) return;
    const auto &f = z->m_skyFeature;
    const int dx = int(std::floor(float(p[0]))) - f.x, dy = int(std::floor(float(p[1]))) - f.y,
              dz = int(std::floor(float(p[2]))) - f.z;
    if (!sky::stars::chamber(dx, dy, dz) || w.getBlock(f.x, f.y - 3, f.z + 2, z).blockType() != BlockAir) return;
    const unsigned h = mix(unsigned(w.getSeed()) ^ unsigned(z->m_position[0]) * 73856093u ^ unsigned(z->m_position[1]) * 19349663u ^ 0x5653u);
    if (h % 2u) return;
    const std::string key = "nova/weapon-spirit/vault/v1/" + std::to_string(z->m_position[0]) + "_" + std::to_string(z->m_position[1]);
    if (!w.m_database.isOpen()) return;
    BytesIO bytes; bool present = false;
    if (!w.m_database.readOptional(key, bytes, present) || present) return;
    Item found = forge((std::max)(1, int(c.m_entityData.level)), c.m_entityData.classType, FromStar, h);
    const SPoint rest(Fixed(f.x) + .5f, Fixed(f.y + 1) + .5f, Fixed(f.z + 1) + .2f);
    bool claimed=false;
    leaveClaimedDrop(w,key,found,rest,0.f,&c,false,claimed,changed);
}
}

Item forge(int level, int classType, int originMask, unsigned seed)
{
    Item item;
    item.category = ItemCategoryWeapon;
    item.rarity = ItemRarityYellow;
    item.level = short(std::clamp(level, 1, 32000));
    struct Form { unsigned char id, material; };
    static const Form warrior[] = {{WeaponSword, ItemMaterialIron}, {WeaponAxe, ItemMaterialIron}, {WeaponMace, ItemMaterialIron},
                                   {WeaponGreatsword, ItemMaterialIron}, {WeaponGreataxe, ItemMaterialIron}, {WeaponGreatmace, ItemMaterialIron}};
    static const Form rogue[] = {{WeaponDagger, ItemMaterialIron}, {WeaponLongsword, ItemMaterialIron}, {WeaponFist, ItemMaterialIron}};
    static const Form ranger[] = {{WeaponBow, ItemMaterialWood}, {WeaponCrossbow, ItemMaterialWood}, {WeaponBoomerang, ItemMaterialWood}};
    static const Form mage[] = {{WeaponStaff, ItemMaterialWood}, {WeaponWand, ItemMaterialWood}, {WeaponBracelet, ItemMaterialSilver}};
    static const Form keeper[] = {{WeaponMace, ItemMaterialIron}, {WeaponStaff, ItemMaterialWood}};
    const Form *forms = warrior; int count = 6;
    if (classType == ClassRogue) { forms = rogue; count = 3; }
    else if (classType == ClassRanger) { forms = ranger; count = 3; }
    else if (classType == ClassMage) { forms = mage; count = 3; }
    else if (classType == ClassRunekeeper) { forms = keeper; count = 2; }
    const Form &form = forms[mix(seed ^ 0x464fu) % unsigned(count)];
    item.id = form.id; item.material = form.material;
    if (item.id == WeaponBracelet && (mix(seed ^ 0x42u) & 1u)) item.material = ItemMaterialGold;
    // The spirit: one of those whose origin this find shares, then the modifier (the weapon's look and
    // name) that carries it.
    int choices[Count], n = 0;
    for (int i = 0; i < Count; ++i) if (spirit(i).origin & originMask) choices[n++] = i;
    const int wanted = n ? choices[mix(seed ^ 0x5350u) % unsigned(n)] : 0;
    const unsigned start = mix(seed ^ 0x4d4fu);
    // Keep the native appearance field. Searching a full ordinary modifier band leaves
    // independent finds room for separate histories, even when both have the same voice.
    for(unsigned k=0;k<0x01000000u;++k) {
        item.modifier=0x01000000u|((start+k)&0x00ffffffu);
        if(identity(item)==wanted)break;
    }
    item.flags = staged(0, 0);
    return item;
}

void bestow(World &w, Creature &victim, Creature *owner, int source, std::set<Zone *> *changed)
{
    if (w.m_client || !owner || source == SourceNone || owner->m_entityData.hostilityType != HostilityPlayer) return;
    // One find in this many of these deaths, hashed on the world and the creature (a respawned keeper is
    // a new creature, and the three-day rest below still holds).
    int odds = 10;
    switch (source) {
    case SourceTitan: odds = 1; break;
    case SourceLegend: case SourceAbyss: odds = 2; break;
    case SourceScar: odds = 3; break;
    case SourceKeeper: odds = 5; break;
    default: odds = 10; break;
    }
    const unsigned h = mix(unsigned(w.getSeed()) ^ unsigned(victim.m_id) ^ unsigned(victim.m_id >> 32) ^ 0x4b494eu);
    if (h % unsigned(odds)) return;
    SPoint rest;
    if(!fallingPlace(w,victim,*owner,rest))return;
    const int level = (std::max)(int(victim.m_entityData.level), int(owner->m_entityData.level));
    const unsigned travelerSalt=owner->m_legacySeal==traveler::Seal{}?unsigned(owner->m_id):traveler::stamp(owner->m_legacySeal.data());
    const unsigned findSeed=mix(h^mix(unsigned(w.m_day)+0x9e3779b9u)^travelerSalt);
    const Item found = forge(level, owner->m_entityData.classType, originOf(source), findSeed);
    std::set<Zone*> placed;
    const auto key=traveler::key("nova/weapon-spirit/found/v1/",owner->m_legacySeal.data());
    if(w.m_database.isOpen() && !key.empty()) {
        bool claimed=false;
        leaveClaimedDrop(w,key,found,rest,0.f,owner,false,claimed,placed,3);
    } else {
        auto &finds=ledger(w).lastFind;const auto old=finds.find(owner->m_id);
        if(old!=finds.end() && static_cast<long long>(w.m_day)-old->second<3)return;
        w.dropReservedItem(found,rest,0.f,1.f,&placed,owner,false);
        if(!placed.empty())finds[owner->m_id]=w.m_day;
    }
    if(changed)changed->insert(placed.begin(),placed.end());
}

void witness(World &w, Creature &bearer, Creature &victim, int source, ServerUpdates &out)
{
    if (w.m_client || bearer.m_entityData.hostilityType != HostilityPlayer ||
        victim.m_entityData.hostilityType != HostilityEnemy) return;
    Item *blade = wielded(bearer.m_entityData.equipment);
    if (!blade) return;
    const std::string key = keyOf(w, bearer, *blade);
    Entry *e = recall(w, key);
    if (!e) return;
    Memory &m = e->m;
    const bool tinted = (victim.m_entityData.appearance.appearanceFlags & (1 << AppearanceFlagTinted)) != 0;
    const bool great = victim.isBoss() || source != SourceNone;
    int gain = victim.m_entityData.level + 4 >= bearer.m_entityData.level ? 1 : 0;
    if (tinted) gain = 3;
    if (victim.isBoss()) gain = 8;
    if (source == SourceKeeper || source == SourceElite) gain = 15;
    if (source == SourceLegend || source == SourceTitan || source == SourceAbyss || source == SourceScar) gain = 30;
    if (!gain) return;
    m.points = (std::min)(m.points,INT32_MAX-gain)+gain;
    if (great && m.bosses<INT32_MAX) ++m.bosses;
    if (source == SourceLegend) m.deeds |= DeedLegend;
    if (source == SourceKeeper) m.deeds |= DeedKeeper;
    if (source == SourceAbyss) m.deeds |= DeedAbyss;
    if (source == SourceScar) m.deeds |= DeedScar;
    if (source == SourceTitan) m.deeds |= DeedTitan;
    keep(w, key, *e, great);
    const int before = stage(*blade);
    advance(w, bearer, *blade, key, *e, out);
    if (great && before >= 2 && stage(*blade) == before && mayRemark(bearer) &&
        mix(unsigned(victim.m_id) ^ unsigned(w.getClock())) % 2u == 0)
        speak(w, bearer, identity(*blade), Boss, out);
}

void tick(World &w, Creature &bearer, int ms, ServerUpdates &out, std::set<Zone *> &changed)
{
    auto &s = bearer.m_journey;
    if (bearer.m_entityData.hp<=0) { s.spiritBeat=0; return; }
    s.spiritBeat += ms;
    if (s.spiritBeat < 1000) return;
    s.spiritBeat %= 1000;
    vault(w, bearer, changed);
    Item *blade = wielded(bearer.m_entityData.equipment);
    if (!blade) return;
    const std::string key = keyOf(w, bearer, *blade);
    Entry *e = recall(w, key);
    if (!e) return;
    Memory &m = e->m;
    const int id = identity(*blade);
    // A stage the record holds but the weapon lost (a cue missed in a disconnect) is given back.
    if (m.stage > stage(*blade) && w.getClock() / 1000 % 5 == 0) send(w, bearer, *blade, staged(blade->flags, m.stage), out);
    const auto &p = bearer.m_entityData.position;
    bool newPlace = false;
    visitCountry(w,*e,key,int(p[0])/1024,int(p[1])/1024,newPlace);
    bool newDeep = false;
    if (m.deepDay < w.m_day && deep(w, bearer)) {
        m.deepDay = w.m_day; m.points=(std::min)(m.points,INT32_MAX-10)+10; newDeep = true;
        keep(w, key, *e, true);
    }
    const int before = stage(*blade);
    advance(w, bearer, *blade, key, *e, out);
    if (before < 2 || stage(*blade) != before) return;
    const unsigned roll = mix(unsigned(bearer.m_id) ^ unsigned(w.getClock() / 1000) * 0x27d4eb2du);
    if (newPlace && mayRemark(bearer) && roll % 3u == 0) { speak(w, bearer, id, Place, out); return; }
    if (newDeep && mayRemark(bearer) && roll % 2u == 0) { speak(w, bearer, id, Deep, out); return; }
    // Otherwise, rarely, a word on its own: about once in half an hour of play once twenty minutes have
    // passed, and never in a fight (no foe nearby has the bearer in its sights).
    if (s.spiritTalkMs > 0 || roll % 600u != 0) return;
    for (const auto &entry : w.m_creatures) {
        Creature *foe = entry.second;
        if (foe && foe->m_entityData.hp > 0 && foe->m_entityData.hostilityType == HostilityEnemy &&
            foe->m_opponentId == bearer.m_id && w.inRange(foe->sightPosition(), bearer.sightPosition(), true, 24.f))
            return;
    }
    speak(w, bearer, id, night(w) ? Night : Idle, out);
}
}
