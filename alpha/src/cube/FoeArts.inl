// 2.2.19 curated enemy abilities (FoeArts.h): the host runtime. Included by CombatBehavior.cpp right after
// DungeonBossFight.inl, inside namespace cube. Host only; no rand() (each creature's own Mind::rng, FoeTactics
// next/unit). Nothing saved or sent except the usual packets: ground marks and impacts through tell::strike, the
// props and zones as Prop marks (FoeTelegraphFx.h draws them), statuses as Status marks (tell::afflict).
//
// An art runs as the tactics' Art phase: a clarity-scaled wind-up (its pose and a small glint at the hand; its
// ground mark if it has one, calm), then its action, then a recovery the player can punish. A heavy enough blow in
// the wind-up breaks it (FoeTactics interrupted). Props and zones live in one bounded list ticked with their owner
// (tell::artsTick from WorldUpdate's tell::native), and are dropped with it.

namespace foe {
namespace arts {

static_assert(ArtPhase == tell::TacticsArtPhase, "FoeTelegraph.inl reads the art phase");

// ---- props and zones -------------------------------------------------------------------------------------------
enum PropFlag : unsigned char { Armed = 1, Kicked = 2, Landed = 4, Doomed = 8 };
struct PropRec {
    long long owner = 0;
    unsigned char art = 0, kind = 0, flags = 0;
    Pos at{0, 0, 0}, from{0, 0, 0}, to{0, 0, 0};
    Vec vel{0.f, 0.f, 0.f};
    float size = 1.f, heading = 0.f;
    int ms = 0, life = 1000, fuse = -1, hp = 1, drawn = -1000, stamp = -1, tick = 0, aux = 0, hitMs = -1000;
    int index = 0;            // a drone's slot, a mine's order
    long long hit[4] = {0, 0, 0, 0}; // a rolling boulder strikes each victim once
    long long kicker = 0;     // who kicked a bomb back
};
inline std::vector<PropRec> &props()
{
    static std::vector<PropRec> list = [] {
        std::vector<PropRec> v;
        v.reserve(96);
        return v;
    }();
    return list;
}
constexpr int PropsPerOwner = 10, PropsInWorld = 64;
inline int ownCount(long long owner, int kind = -1)
{
    int n = 0;
    for (const auto &p : props())
        n += p.owner == owner && (kind < 0 || p.kind == kind);
    return n;
}
inline PropRec *addProp(Creature &owner, int art, int kind, const Pos &at, float size, int life)
{
    auto &list = props();
    if (int(list.size()) >= PropsInWorld || ownCount(owner.m_id) >= PropsPerOwner)
        return nullptr;
    PropRec p;
    p.owner = owner.m_id;
    p.art = (unsigned char)art;
    p.kind = (unsigned char)kind;
    p.at = p.from = p.to = at;
    p.size = size;
    p.life = life;
    list.push_back(p);
    return &list.back();
}

// The travelers, their companions and any townsfolk in a fight, this tick (one scan a tick shared by every owner;
// kept as ids and looked up again, so a creature gone in the same tick is never touched).
inline std::vector<Creature *> &victims(World &w)
{
    static std::vector<long long> ids;
    static std::vector<Creature *> list;
    static int seen = -1;
    static World *world = nullptr;
    if (seen != w.getClock() || world != &w) {
        seen = w.getClock();
        world = &w;
        ids.clear();
        for (auto &entry : w.m_creatures) {
            Creature *o = entry.second;
            if (!o || !targetable(*o))
                continue;
            const int h = o->m_entityData.hostilityType;
            if (h == HostilityPlayer || h == HostilityPet || (h == HostilityFriendlyNpc && !o->m_aggro.empty()))
                ids.push_back(entry.first);
        }
    }
    list.clear();
    for (long long id : ids)
        if (Creature *o = w.creatureByID(id))
            if (targetable(*o))
                list.push_back(o);
    return list;
}
// Each hostile victim within r (flat) of at, its feet within 2.5 blocks of at's height.
template <class F> void within(World &w, Creature &owner, const Pos &at, float r, F &&visit)
{
    for (Creature *o : victims(w)) {
        if (!w.isHostile(&owner, o))
            continue;
        const auto &v = o->m_entityData;
        const float x = float(v.position[0] - at[0]), y = float(v.position[1] - at[1]);
        const float feetZ = float(v.position[2]) - v.appearance.size[2] * .5f;
        if (std::fabs(feetZ - float(at[2])) > 2.5f + v.appearance.size[2] * .5f)
            continue;
        if (x * x + y * y > (r + v.appearance.size[0] * .5f) * (r + v.appearance.size[0] * .5f))
            continue;
        visit(*o);
    }
}
// A victim's swing landing on the spot this tick (its strike moment, within reach, facing it), or a shot passing
// through it: who struck (0: nobody).
inline long long struckAt(World &w, Creature &owner, const Pos &at, float r, int ms)
{
    for (Creature *o : victims(w)) {
        if (!w.isHostile(&owner, o))
            continue;
        const auto &v = o->m_entityData;
        if (!meleeSwing(v.currentAbility))
            continue;
        const int an = o->anticipationTime(v.currentAbility);
        if (v.timeSinceAbility < an || v.timeSinceAbility - ms >= an)
            continue;
        const float x = float(at[0] - v.position[0]), y = float(at[1] - v.position[1]);
        const float d = std::sqrt(x * x + y * y);
        if (d > r + 2.6f + v.appearance.size[0] * .5f || std::fabs(float(at[2] - v.position[2])) > 3.f)
            continue;
        const float yaw = v.rotation[2] * .017453293f;
        if (d > .5f && (x * -std::sin(yaw) + y * std::cos(yaw)) / d < .1f)
            continue;
        return o->m_id;
    }
    for (const auto &b : w.m_projectiles) {
        if (b.ownerId == owner.m_id)
            continue;
        if (plasma::Vector<3, float>(b.position - at).squaredLength() > (r + .9f) * (r + .9f))
            continue;
        Creature *shooter = w.creatureByID(b.ownerId);
        if (shooter && w.isHostile(&owner, shooter))
            return shooter->m_id;
    }
    return 0;
}
// Test each projectile substep on the host. Mark only, tickProps owns despawn and replication.
void eggShot(World &w, Creature &shooter, const BulletPacket &shot)
{
    if (shooter.m_entityData.hostilityType != HostilityPlayer) return;
    for (auto &p : props()) {
        if (p.kind != tell::PropEgg || p.ms < 0 || (p.flags & Doomed)) continue;
        Vec d(shot.position - p.at);
        d[2] -= p.size * .75f;
        const float reach = p.size + std::clamp(shot.sizeInBlocks, .15f, .65f);
        if (d.squaredLength() > reach * reach) continue;
        auto *mother = w.creatureByID(p.owner);
        if (mother && w.isHostile(&shooter, mother)) p.flags |= Doomed;
    }
}

inline bool eggSwing(World &w, Creature &owner, const PropRec &p, int ms)
{
    for (Creature *o : victims(w)) {
        const auto &v = o->m_entityData;
        if (v.hostilityType != HostilityPlayer || (!meleeSwing(v.currentAbility) && v.currentAbility != 230)) continue;
        const int since = v.timeSinceAbility - o->anticipationTime(v.currentAbility);
        if (since < 0 || since > p.ms + ms || since > std::clamp(o->strikeTime(v.currentAbility) + ms, 140, 350)) continue;
        const float x = float(p.at[0] - v.position[0]), y = float(p.at[1] - v.position[1]);
        const float d = std::sqrt(x*x + y*y), yaw = v.rotation[2] * .017453293f;
        if (d > p.size + 2.6f + v.appearance.size[0] * .5f || std::fabs(float(p.at[2] - v.position[2])) > 3.f) continue;
        if (d > p.size && -x * std::sin(yaw) + y * std::cos(yaw) < .1f * d) continue;
        Pos center = p.at;
        center[2] += Fixed(.75f * p.size);
        if (w.isHostile(o, &owner) && w.interactionLine(o->sightPosition(), center, 6.f)) return true;
    }
    return false;
}

inline bool solidAt(World &w, const Pos &p) { return w.getBlock(int(std::floor(double(p[0]))), int(std::floor(double(p[1]))), int(std::floor(double(p[2]))), nullptr).isSolid(); }
// A free spot for a body there (its feet at p: two blocks of air, ground within three blocks under).
inline bool openSpot(World &w, Pos p)
{
    if (solidAt(w, p))
        return false;
    Pos up = p;
    up[2] += Fixed(1.f);
    if (solidAt(w, up))
        return false;
    for (int i = 1; i <= 3; ++i) {
        Pos down = p;
        down[2] -= Fixed(float(i));
        if (solidAt(w, down))
            return true;
    }
    return false;
}

// ---- small helpers ----------------------------------------------------------------------------------------------
inline Pos around(const Pos &c, float r, float a)
{
    Pos p = c;
    p[0] += Fixed(std::cos(a) * r);
    p[1] += Fixed(std::sin(a) * r);
    return p;
}
inline Pos underOf(const Creature &t, float lead)
{
    const auto &v = t.m_entityData;
    Pos p = v.position;
    p[0] += Fixed(v.velocity[0] * lead);
    p[1] += Fixed(v.velocity[1] * lead);
    p[2] -= Fixed(v.appearance.size[2] * .5f);
    return p;
}
inline Pos handOf(const Creature &c)
{
    const auto &e = c.m_entityData;
    const float yaw = e.rotation[2] * .017453293f;
    Pos p = e.position;
    p[0] += Fixed(-std::sin(yaw) * e.appearance.size[0] * .55f);
    p[1] += Fixed(std::cos(yaw) * e.appearance.size[0] * .55f);
    p[2] += Fixed(e.appearance.size[2] * .15f);
    return p;
}
inline bool inWater(const Creature &c) { return (c.m_entityData.flags & (1 << CreatureFlagInWater)) != 0; }
inline float power(Creature &c) { return c.attackPower(); }

// Patch 701: what an art's blow, its flight and what it leaves are made of (tell::Stuff). An animal's own stuff
// follows its name where it can be more than one thing (a mud wallower's puddle is mud, a resin crawler's resin).
// NoStuff: a blow of the body itself (a claw, a tongue, a tail): nothing comes out of the ground for it.
inline bool slimeBody(int race);
inline int artStuff(const Creature &c, int art)
{
    const char *name = c.m_entityData.name;
    auto wet = [&](int fallback) {
        const int s = tell::stuffByName(name, fallback);
        return s == tell::Mud || s == tell::Slime || s == tell::Water ? s : fallback;
    };
    switch (art) {
    case StickyPuddle: return slimeBody(c.m_entityData.race) ? int(tell::Slime) : wet(tell::Mud);
    case ResinThread: case AcidPool: case VenomSpit: return tell::Slime;
    case Jet: case SprayCone: return wet(tell::Water);
    case Undertow: case Whirlpool: case BubbleBloom: return tell::Water;
    case Hurl: {
        const int s = tell::stuffByName(name, tell::Stone);
        return s == tell::Mud || s == tell::Slime || s == tell::Frost || s == tell::Fire || s == tell::Bone || s == tell::Crystal ? s : int(tell::Stone);
    }
    case BoulderToss: case Rockfall: case DungBoulder: return tell::Stone;
    case GroundPound: case TremorTrail: case ArrowRain: return tell::Earth;
    case BlindingDust: return tell::Dust;
    case ElectricPulse: case StingingTendrils: return tell::Spark;
    case FrostPatches: case FrostBreath: return tell::Frost;
    case FireLob: case LavaTrail: case MagmaVents: case FlameRing: case FireBomb: case DecoyFlare: return tell::Fire;
    case WebLine: case NetThrow: return tell::Web;
    case SmokeBomb: return tell::Smoke;
    case InkCloud: return tell::Ink;
    case DarkSigil: case DrainTether: case PhaseRush: case BatSwarm: return tell::Shadow;
    case HexOrb: case RuneMines: case SweepingBeam: case GravityDrag: case WardTotem: case LureGulp: return tell::Arcane;
    case Screech: case RallyHorn: case PackHowl: return tell::Sound;
    case GaleGust: case Whirl: return tell::Wind;
    case RootSnare: case ThornRing: return tell::Thorn;
    case CrystalLance: return tell::Crystal;
    case QuillFan: return tell::Bone;
    case StingerBurst: return tell::Sting;
    case SporeMines: case FungalCough: case PollenScatter: case SporeVigil: return tell::Spore;
    default: return tell::NoStuff;
    }
}
// The strike of an art (tell::strike with its own tint, status, linger and blow).
inline tell::Strike strikeOf(Creature &c, const Def &d, int art, int shape, const Pos &at, float size, float extra,
                             float heading, int windup)
{
    tell::Strike s;
    s.shape = shape;
    s.markGround = art == DarkSigil || art == RootSnare || art == CrystalLance || art == MagmaVents ||
                   art == Rockfall || art == ArrowRain || art == FrostPatches || art == TremorTrail ||
                   (art == GroundPound && shape == tell::Ring);
    // Patch 701: what the blow is made of, how it gets there and what it does to the ground where it lands (the
    // client flies it, stirs the ground and bursts it in that stuff: FoeAttackFx.h).
    s.stuff = artStuff(c, art);
    switch (art) {
    // out of the body, down its lane
    case WebLine: case ResinThread: s.flight = tell::StraightShot; s.body = tell::BodyLash; s.surface = true; break;
    case TongueLash: s.flight = tell::StraightShot; s.body = tell::BodyLash; break;
    case ChainHaul: s.flight = tell::StraightShot; s.body = tell::BodyLash; s.flightModel = tell::PropChain; break;
    case Jet: s.flight = tell::StraightShot; s.body = tell::BodyStream; s.surface = true; break;
    case VenomSpit: s.flight = tell::StraightShot; s.body = tell::BodyGlob; s.surface = true; break;
    case QuillFan: s.flight = tell::StraightShot; s.body = tell::BodyBone; s.surface = true; break;
    case SweepingBeam: s.flight = tell::StraightShot; s.body = tell::BodyBeam; s.surface = true; break;
    // thrown over in an arc
    case BoulderToss: s.flight = tell::LobShot; s.body = tell::BodyBoulder; s.surface = true; break;
    case Hurl:
        s.flight = tell::LobShot;
        s.body = s.stuff == tell::Stone || s.stuff == tell::Earth ? tell::BodyBoulder : tell::BodyGlob;
        s.surface = true;
        break;
    case StickyPuddle: case AcidPool: case BlindingDust: s.flight = tell::LobShot; s.body = tell::BodyGlob; s.surface = true; break;
    case FrostPatches: case FireLob: s.flight = tell::LobShot; s.body = tell::BodyGlob; break;
    case NetThrow: s.flight = tell::LobShot; s.body = tell::BodyNet; s.surface = true; break;
    // down out of the air
    case Rockfall: s.flight = tell::DescendingShot; s.body = tell::BodyBoulder; s.surface = true; break;
    case ArrowRain: s.flight = tell::DescendingShot; s.body = tell::BodyArrow; s.surface = true; break;
    case StingerBurst: s.flight = tell::DescendingShot; s.body = tell::BodyStinger; s.surface = true; break;
    // up out of the ground (it breaks the ground a moment first; a sigil shows for its whole wind-up, as a sigil is
    // a thing drawn on the ground)
    case CrystalLance: s.flight = tell::GroundSpikes; s.holdMs = 300; break;
    case RootSnare: s.flight = tell::GroundSpikes; s.stirMs = 420; s.holdMs = std::clamp(int(d.stagger), 300, 3000); break;
    case MagmaVents: s.flight = tell::GroundSpikes; s.stirMs = 380; break;
    case DarkSigil: s.flight = tell::GroundSpikes; s.stirMs = 60000; break;
    // out of the mouth across a wedge
    case FungalCough: case Undertow: case PollenScatter: case SprayCone: case FrostBreath: case GaleGust: case Screech:
        s.flight = tell::FanShot;
        s.surface = true;
        break;
    // round the body
    case ElectricPulse: case StingingTendrils: case Whirl: case Whirlpool: case PhaseRush: s.surface = true; break;
    default: break;
    }
    s.at = at;
    s.size = size;
    s.extra = extra;
    s.heading = heading;
    s.windupMs = windup;
    s.exact = true; // the art's wind-up is clarity-scaled once (begin)
    s.damage = d.damage;
    s.staggerMs = d.stagger;
    s.push = d.push;
    s.lift = d.lift;
    s.groundOnly = false;
    s.r = d.r;
    s.g = d.g;
    s.b = d.b;
    s.sound = d.sound;
    s.pitch = d.pitch;
    s.ability = d.poison ? AbilityAmbush : tell::GroundBlow;
    s.effect = d.status;
    s.effectMs = d.statusMs;
    s.art = art;
    (void)c;
    return s;
}
inline int lay(World &w, Creature &c, const tell::Strike &s, ServerUpdates *out) { return tell::strike(w, c, s, out); }
// What a prop or a zone is shown as, and what it is made of (the client draws it as that: FoeAttackFx.h Patch).
inline int shownKind(const PropRec &p)
{
    return p.art == SporeVigil && p.kind == tell::PropTotem ? tell::PropSporeCap :
           p.art == SporeMines && p.kind == tell::PropMine ? tell::PropSporePod :
           p.art == AcidPool && p.kind == tell::ZoneSpore ? tell::ZoneAcid : p.kind;
}
inline int propStuff(const Creature &c, const PropRec &p)
{
    switch (p.kind) {
    case tell::PropRubble: case tell::PropBoulder: return tell::Stone;
    case tell::ZoneBurn: case tell::PropFlame: case tell::PropBomb: return tell::Fire;
    case tell::ZoneSpore: return p.art == AcidPool ? tell::Slime : tell::Spore;
    case tell::PropBubble: return tell::Water;
    case tell::PropTotem: return p.art == SporeVigil ? tell::Spore : p.art == WardTotem ? tell::Arcane : tell::NoStuff;
    case tell::PropDrone: case tell::PropEgg: return tell::NoStuff;
    case tell::ZoneWeb: case tell::PropWeb: return tell::Web;
    case tell::ZoneCaltrop: return tell::Stone;
    default: return artStuff(c, p.art);
    }
}

inline int cooldownOf(Creature &c, Mind &m, const Def &d)
{
    float scale = veteran(c) ? .8f : 1.f;
    if (bossTier(c))
        scale *= .75f;
    return jitter(m, int(float(d.cooldown) * scale), .85f, 1.25f);
}
inline int aoeCooldown(Creature &c, Mind &m) { return bossTier(c) ? between(m, 9000, 14000) : between(m, 16000, 24000); }
inline float art_weight(const Def &d) { return tell::impactWeight(d.damage, d.radius); }

// ---- who carries what --------------------------------------------------------------------------------------------
// Materials expelled by an animal come from its hide, shell, or glands. An explicit
// spell (fire, frost, healing, silk) keeps its own element, even on a differently colored caster.
inline bool slimeBody(int race) // (declared above artStuff)
{
    return race == RaceGreenSlime || race == RacePinkSlime || race == RaceYellowSlime || race == RaceBlueSlime;
}
inline Def delivery(const Creature &c, int art)
{
    Def d = def(art);
    switch (art) {
    case StickyPuddle: case ResinThread: case FossilRake: case Jet: case SprayCone: case VenomSpit:
    case AcidPool: case BlindingDust: case Hurl: case BoulderToss: case CrystalLance: case QuillFan:
    case RootSnare: case ThornRing: case Rockfall: case TremorTrail: case RuneMines: case DungBoulder:
    case StingingTendrils: case LureGulp: case SweepingBeam: case DrainTether: case HexOrb: {
        Vec pigment = secretion(c, Vec(d.r,d.g,d.b));
        d.r = pigment[0]; d.g = pigment[1]; d.b = pigment[2];
        break;
    }
    default: break;
    }
    switch (art) {
    case PincerSnap: case FossilRake: case TuskHeave: case Hamstring: case StingerThrust:
        d.kind = KContact;
        d.minD = 0.f;
        d.count = 1;
        d.radius = art == StingerThrust ? 2.1f : 1.5f;
        d.width = art == FossilRake ? 1.6f : 1.f;
        break;
    default: break;
    }
    if (art == StickyPuddle && slimeBody(c.m_entityData.race)) {
        d.kind = KSlimeSlam;
        d.aoe = true;
        d.minD = 0.f;
        d.maxD = 4.6f;
        d.damage = .95f;
        d.push = 6.f;
        d.radius = 2.5f + c.m_entityData.appearance.size[0] * .45f;
    }
    return d;
}
void pickArt(Creature &c, Mind &m);
// A roster mender already heals its group (DungeonRoster.inl): it never also carries a healing art.
inline bool heals(unsigned char art) { return art == MendBeam || art == MendTotem; }
void pick(Creature &c, Mind &m)
{
    pickArt(c, m);
    if (m.style == SMender) {
        if (heals(m.artAlt))
            m.artAlt = None;
        if (heals(m.art)) {
            m.art = m.artAlt;
            m.artAlt = None;
        }
    }
}
// Guild contract bosses and wild camp chiefs have full names in their source records; resolve
// the quest tag before using the 15-byte synced display name (including duels activated from neutral).
bool surfaceArt(Creature &c, Mind &m)
{
    const auto &e = c.m_entityData;
    const int tag = e.questZone[2];
    const char *name = nullptr;
    if (quests::actor(tag) && quests::roleOf(tag) == quests::Boss) {
        if (const auto *sc = quests::scenario(quests::scenarioOf(tag))) name = sc->boss.name;
    } else if (wildcamps::actor(tag) && wildcamps::roleOf(tag) == wildcamps::Chief) {
        name = e.name;
    }
    if (!name || e.hostilityType != HostilityEnemy) return false;
    static const Named signatures[] = {
        {"Old Ketch", ClubSweep, DarkSigil},
        {"Hollow Mother", EggSacs, StingerBurst},
        {"Grey Widow", PackHowl, JawClamp},
        {"Tallow Golem", GroundPound, BoulderToss},
        {"Thornback", HornHook, ShoulderCheck},
        {"Sand Wyrm", TremorTrail, JawClamp},
        {"Whiteknuckle", FrostBreath, ForepawRake},
        {"Mire Lump", StickyPuddle, None},
        {"Spore Mother", SporeVigil, FungalCough},
        {"Morrow the Pale", DrainTether, DarkSigil},
        {"Cinderwight", MagmaVents, Hurl},
        {"Hob Gristle", ClubSweep, BoulderToss},
        {"One-Eye Grumm", SweepingBeam, ClubSweep},
        {"Horned Warden", HornHook, LabyrinthCharge},
        {"Turnip Ogre", ClubSweep, Hurl},
        {"Old Snapjaw", JawClamp, TailWhip},
        {"Stonewake", GroundPound, RuneMines},
        {"Ashwing", FireLob, GaleGust},
        {"Vharg", MagmaVents, FlameRing},
        {"Lord Ivel", BatSwarm, DrainTether},
        {"Mangeback", ForepawRake, PackHowl},
        {"Mother Nettle", RootSnare, ThornRing},
        {"Pell the Mad", HexOrb, RuneMines},
        {"Smokebound", GravityDrag, BlindingDust},
        {"Dune Sentinel", ClubSweep, ChainHaul},
        {"Tusker", TuskHeave, ShoulderCheck},
        {"Frostwarden", BoulderToss, FrostPatches},
        {"Fen Tyrant", TailWhip, JawClamp},
        {"Old Pincer", PincerSnap, ShellRam},
        {"Well Lurker", JawClamp, None},
        {"Warlord Rask", Hamstring, RallyHorn},
        {"Queen Mab", Caltrops, NetThrow},
        {"Sir Hollowmane", ClubSweep, ShoulderCheck},
        {"Hornet Queen", StingerBurst, EggSacs},
        {"Ember Matron", LavaTrail, ShellRam},
        {"Rimehide", ClubSweep, BoulderToss},
        {"Dune Colossus", Rockfall, GroundPound},
        {"Grinning Tam", DecoyFlare, Caltrops},
        {"The Moor Lady", PhaseRush, DrainTether},
        {"Chitin King", ForepawRake, ShellRam},
        {"Sun-Eyed Warden", SweepingBeam, GaleGust},
        {"The Sandmaw", TremorTrail, LureGulp},
        {"Hollow Face", PhaseRush, HexOrb},
        {"Chief Hoarfang", Hamstring, PackHowl},
        {"Silkpaw", ForepawRake, JawClamp},
        {"Black Ormund", HornHook, ShoulderCheck},
        {"Warband Boss", RallyHorn, FireBomb},
        {"Raid Leader", NetThrow, Hamstring},
        {"Hunt Leader", ClubSweep, NetThrow},
        {"Gutter Jack", Hamstring, SmokeBomb},
        {"Flock-Taker", NetThrow, Hamstring},
        {"Apron Thief", SmokeBomb, Caltrops},
        {"Barrel-Back", ShoulderCheck, BoulderToss},
        {"Reed Captain", NetThrow, Jet},
        {"Orc Gaoler", ChainHaul, ClubSweep},
        {"Ice Warden", NetThrow, Hamstring},
        {"Dune Raider", NetThrow, Caltrops},
        {"Mother Bramble", ThornRing, RootSnare},
        {"Stockade Boss", ClubSweep, RallyHorn},
        {"Mound Ogre", BoulderToss, ClubSweep},
        {"Lightfinger Ned", SmokeBomb, Hamstring},
        {"Bell Thief", Caltrops, SmokeBomb},
        {"Magpie King", BeakPeck, TalonRake},
        {"Smuggler Chief", NetThrow, SmokeBomb},
        {"Seal Imp", DecoyFlare, HexOrb},
        {"Rustler Boss", NetThrow, Hamstring},
        {"Hoard Keeper", RuneMines, Hurl},
        {"Thorn Hen", BeakPeck, ShoulderCheck},
        {"Clutch Mother", JawClamp, TailWhip},
        {"Gnoll Warchief", PackHowl, Hamstring},
        {"Ladder Boss", ChainHaul, FireBomb},
        {"Torch Chief", FireBomb, ClubSweep},
        {"Gate Boss", ChainHaul, ClubSweep},
        {"Brannoc", ClubSweep, ShoulderCheck},
        {"The Masked One", Hamstring, Caltrops},
        {"Hammerhand", ClubSweep, GroundPound},
        {"Croakus", TongueLash, ShoulderCheck},
        {"Gorruk", ClubSweep, ShoulderCheck},
        {"Dame Seraphine", ClubSweep, ShoulderCheck},
        {"The Pale Ooze", StickyPuddle, None},
        {"Mother Grell", NetThrow, SmokeBomb},
        {"Quick Tam", Hamstring, Caltrops},
        {"Brass Daw", ClubSweep, FireBomb},
        {"Goblin Chief", RallyHorn, FireBomb},
        {"Ogre Warlord", ClubSweep, GroundPound},
        {"Gnoll Packlord", PackHowl, Hamstring},
        {"Lizard Shaman", MendTotem, Jet},
        {"Barrow Lich", DrainTether, HexOrb},
        {"Troll Elder", Hurl, ClubSweep},
        {"Yeti Chieftain", FrostBreath, ForepawRake},
        {"Sand Khan", NetThrow, ClubSweep},
        {"Hive Warden", PincerSnap, EggSacs},
    };
    for (const auto &entry : signatures)
        if (std::strncmp(entry.name,name,15)==0) {
            m.art = entry.art; m.artAlt = entry.alt; m.surfaceSpecial = true;
            return true;
        }
    return false;
}

void pickArt(Creature &c, Mind &m)
{
    m.surfaceSpecial = false;
    m.art = m.artAlt = None;
    const auto &e = c.m_entityData;
    if (e.appearance.appearanceFlags & (1 << AppearanceFlagSummoned)) return;
    if (ecology::mimic(ecology::role(e.questZone[2]))) {
        m.surfaceSpecial = true;
        return; // the six wayside disguises animate and strike through their own fitted maws
    }
    if (pack_hunt::dungeonRat(c) && !dungeon_fight::owns(c)) {
        m.art=DoubleBite;
        return;
    }
    if (e.race == RaceBiter && e.hostilityType == HostilityEnemy) {
        m.art = !std::strncmp(e.name,"Comb Biter",10) || !std::strncmp(e.name,"Cog Rat",7) ||
                !std::strncmp(e.name,"Roost Rat",9) ? DoubleBite : JawClamp;
        return; // every Biter, including the ordinary Alpha body and each legacy/roster recolor
    }
    if (surfaceArt(c,m)) return;
    if (c.isPeaceful() && !dungeon_bosses::bodyOf(c)) return;
    if (dungeon_fight::owns(c))
        return; // a dungeon boss keeps its own moves
    const bool vet = veteran(c) || bossTier(c);
    // 1. a dungeon roster body: its ability key, or a special past BodyArtBase
    if (const auto *body = dungeon_bosses::bodyOf(c)) {
        if (body->special >= BodyArtBase && body->special - BodyArtBase < ArtCount) {
            m.art = (unsigned char)(body->special - BodyArtBase);
            return;
        }
        if (body->ability && body->ability[0]) {
            m.art = byKey(body->ability);
            if (m.art)
                return;
        }
    }
    // 2. a named creature
    {
        int count = 0;
        const Named *table = named(count);
        for (int i = 0; i < count; ++i)
            if (std::strncmp(table[i].name, e.name, 15) == 0) {
                m.art = table[i].art;
                m.artAlt = table[i].alt;
                return;
            }
    }
    // 3. its name's kind
    {
        const auto *body = dungeon_bosses::bodyOf(c);
        const Rule *r = body ? ruleFor(body->foe.name, 63) : ruleFor(e.name, 16);
        if (r) {
            if (carries(c, r->minWidth, vet)) {
                m.art = r->art;
                m.artAlt = vet || e.appearance.size[0] >= 2.2f ? r->alt : (unsigned char)None;
            }
            return;
        }
    }
    // 4. its race, for big, veteran or complex bodies
    unsigned char alt = None;
    float minWidth = 0.f;
    const unsigned char own = raceArt(c, alt, minWidth);
    if (own && carries(c, minWidth, vet)) {
        m.art = own;
        m.artAlt = vet || e.appearance.size[0] >= 2.4f ? alt : (unsigned char)None;
    }
}

// The tactics special an art replaces: the ranged and area ones (a spider's web, a beetle's spit, a slime's bounce, a
// giant's leap and sweep, a gnoll's roar); the moving ones stay (a charge, a pounce, a dive, a shield wall, a grab).
bool overlaps(unsigned char skill)
{
    return skill == Spit || skill == Web || skill == Bounce || skill == Leap || skill == Roar || skill == Sweep;
}

// ---- starting --------------------------------------------------------------------------------------------------
inline Creature *hurtAlly(World &w, Creature &c, float reach)
{
    Creature *best = nullptr;
    float worst = .85f;
    int seen = 0;
    for (auto &entry : w.m_creatures) {
        Creature *o = entry.second;
        if (!o || o == &c || o->m_entityData.hostilityType != HostilityEnemy || o->m_entityData.hp <= 0.f)
            continue;
        if (plasma::Vector<3, float>(o->m_entityData.position - c.m_entityData.position).squaredLength() > reach * reach)
            continue;
        if (++seen > 40)
            break;
        const float share = o->m_entityData.hp / (std::max)(1.f, o->maxHP());
        if (share < worst && !w.isHostile(&c, o)) {
            worst = share;
            best = o;
        }
    }
    return best;
}
// 2.2.222: an art that covers ground (pulses, wedges, sequences of marks, several lobs or a ring of props) shares
// the area clock (Mind::aoeCd) whatever its table flag says, so one creature never strings area moves together
// (the player: "too many enemies have aoe attacks, and they use them way too often").
inline bool areaArt(const Def &d)
{
    return d.aoe || d.kind == KPulse || d.kind == KCone || d.kind == KSeq ||
           ((d.kind == KLob || d.kind == KProps) && d.count > 1 && d.radius >= 2.f);
}
inline bool usable(World &w, Creature &c, Creature &t, Mind &m, const Scene &s, int art)
{
    if (!art || art >= ArtCount)
        return false;
    if (art==PackHowl && !pack_hunt::ready(unsigned(w.getClock())|1u,m.packCall))return false;
    const Def d = delivery(c, art);
    if (s.d < d.minD || s.d > d.maxD || std::fabs(s.dz) > 4.5f)
        return false;
    if (d.kind == KContact && s.d > 2.3f + (c.m_entityData.appearance.size[0]+t.m_entityData.appearance.size[0])*.5f) return false;
    if (areaArt(d) && m.aoeCd > 0)
        return false;
    switch (art) {
    case SporeVigil: case MendTotem: case WardTotem: return ownCount(c.m_id, tell::PropTotem) == 0;
    case ShieldDrones: return ownCount(c.m_id, tell::PropDrone) == 0;
    case EggSacs: return ownCount(c.m_id, tell::PropEgg) == 0;
    case BubbleBloom: return ownCount(c.m_id, tell::PropBubble) < 2;
    case SporeMines: case RuneMines: return ownCount(c.m_id, tell::PropMine) < 2;
    case MendBeam: return hurtAlly(w, c, d.radius) != nullptr;
    case DrainTether: case BoulderToss: case Hurl: case ArrowRain: case HexOrb: case VenomSpit: case Jet:
        return w.inRange(head(c), t.m_entityData.position, true, d.maxD + 4.f);
    case StickyPuddle: return d.kind != KSlimeSlam || onGround(c);
    case LabyrinthCharge: case DungBoulder: case TremorTrail: return onGround(c);
    case Whirlpool: return inWater(c) && inWater(t); // 2.2.225: water only
    default: return true;
    }
}
bool ready(World &w, Creature &c, Creature &t, Mind &m, const Scene &s)
{
    if (!m.art || m.artCd > 0 || m.sinceEngage < 4000)
        return false;
    return usable(w, c, t, m, s, m.art) || usable(w, c, t, m, s, m.artAlt);
}

inline void bracePose(Creature &c, bool on)
{
    auto &e = c.m_entityData;
    if (on) {
        if (biteRig(c) && !armed(c))
            return;
        e.currentAbility = AbilityMonsterCharge;
        e.timeSinceAbility = 0;
        e.charge = 0.f;
    } else if (e.currentAbility == AbilityMonsterCharge || e.currentAbility == AbilityShellBlock) {
        e.currentAbility = AbilityNone;
        e.timeSinceAbility = 100000;
    }
}

void begin(World &w, Creature &c, Creature &t, Mind &m, const Scene &s, ServerUpdates *out)
{
    auto &e = c.m_entityData;
    const bool a = usable(w, c, t, m, s, m.art), b = usable(w, c, t, m, s, m.artAlt);
    const int art = a && b ? (unit(m) < .5f ? m.art : m.artAlt) : a ? m.art : m.artAlt;
    const Def d = delivery(c, art);
    const int windup = tell::scaleTell(c, d.tell);
    m.artNow = (unsigned char)art;
    m.artStep = 0;
    m.artMs = 0;
    m.artAux = 0;
    m.artTarget = art == LabyrinthCharge ? 0 : t.m_id; // a charge counts its lanes there
    m.hurtWindup = 0.f;
    m.flags &= (unsigned char)~(Airborne | Struck);
    halt(e);
    face(e, t.m_entityData);
    e.binaryToggles.fastMovement = false;
    bracePose(c, true);
    if (d.kind != KSlimeSlam && biteRig(c) && !armed(c))
        shove(e, -s.ux, -s.uy, 2.5f, 0.f); // a coil back
    const float heading = std::atan2(s.uy, s.ux);
    m.artDirX = s.ux;
    m.artDirY = s.uy;
    int len = windup + 400;
    const Pos at = feet(c);
    switch (d.kind) {
    case KContact:
        m.artMark = at;
        len = windup + 220 + (d.count-1)*290 + 400;
        break;
    case KSlimeSlam:
        m.artMark = at;
        e.retreat[0] = e.retreat[1] = e.velocity[0] = e.velocity[1] = 0.f;
        len = windup + 1800; // maximum wait for an actual landing
        break;
    case KLob: {
        const Pos first = underOf(t, .4f);
        for (int i = 0; i < (std::max)(1, int(d.count)); ++i) {
            Pos spot = i == 0 ? first : around(first, d.width * (.6f + .4f * unit(m)), unit(m) * 6.2831853f);
            if (art == BoulderToss) {
                // rubble between it and you takes the throw (cover)
                for (auto &p : props()) {
                    if (p.owner != c.m_id || p.kind != tell::PropRubble)
                        continue;
                    const float sx = float(spot[0] - e.position[0]), sy = float(spot[1] - e.position[1]);
                    const float px = float(p.at[0] - e.position[0]), py = float(p.at[1] - e.position[1]);
                    const float l2 = sx * sx + sy * sy;
                    const float k = l2 > .01f ? std::clamp((px * sx + py * sy) / l2, 0.f, 1.f) : 0.f;
                    const float ox = px - sx * k, oy = py - sy * k;
                    if (k < .97f && ox * ox + oy * oy < (p.size + .9f) * (p.size + .9f)) {
                        spot = p.at;
                        break;
                    }
                }
            }
            tell::Strike st = strikeOf(c, d, art, tell::Circle, spot, d.radius, 0.f, 0.f, windup + 350 + i * 130);
            st.linger = d.prop;
            st.lingerMs = d.lingerMs;
            st.lingerR = d.radius;
            if (art == DarkSigil || art == RootSnare) {
                st.sight = false;
                st.windupMs -= 350; // rises from this spot instead of flying there
            }
            lay(w, c, st, out);
            if (i == 0)
                m.artMark = spot;
        }
        len = windup + 450 + (d.count - 1) * 130;
        break;
    }
    case KLine: {
        const float length = art == PincerSnap || art == Hamstring || art == StingerThrust
                                 ? (std::min)(d.radius, s.d + 2.f) + e.appearance.size[0] * .4f
                                 : d.radius;
        tell::Strike st = strikeOf(c, d, art, tell::Line, at, length, d.width + e.appearance.size[0] * .15f, heading, windup);
        if (st.flight == tell::StraightShot) st.windupMs += 200; // leaves the body on release, then crosses the lane
        st.pull = art == TongueLash || art == ChainHaul;
        st.linger = d.prop;
        st.lingerMs = d.lingerMs;
        st.lingerR = d.width * 1.4f;
        if (art == Jet || art == Hamstring || art == PincerSnap || art == StingerThrust)
            st.ability = d.poison ? AbilityAmbush : SpecialBlow; // a weapon-like blow: block or parry it
        lay(w, c, st, out);
        len = windup + 350;
        break;
    }
    case KCone: {
        const int n = (std::max)(1, int(d.count));
        for (int i = 0; i < n; ++i) {
            tell::Strike st = strikeOf(c, d, art, tell::Arc, at, d.radius + e.appearance.size[0] * .3f, d.width, heading,
                                       windup + i * 400);
            if (st.flight == tell::FanShot) st.windupMs += 180;
            if (i)
                st.damage *= .7f;
            if (art == Undertow) st.pull = true;
            if (art == GaleGust)
                st.ability = SpecialBlow; // block it
            lay(w, c, st, out);
        }
        len = windup + n * 400 + 150;
        break;
    }
    case KPulse: {
        const float wet = inWater(c) || inWater(t) ? 1.8f : 1.f;
        const int n = (std::max)(1, int(d.count));
        for (int i = 0; i < n; ++i) {
            tell::Strike st = strikeOf(c, d, art, tell::Circle, at, (d.radius + e.appearance.size[0] * .3f) * wet, 0.f, 0.f,
                                       windup + i * 650);
            if (i)
                st.damage *= .8f;
            if (art == Whirlpool) {
                // Each turn drags inward; only the last one dazes (the stun), so a swimmer caught by the first
                // can still kick out before the swirl closes.
                st.pull = true;
                st.staggerMs = i == n - 1 ? 1300 : 0;
                if (i == n - 1) st.push *= .3f;
            }
            lay(w, c, st, out);
        }
        len = windup + n * 650 + 200;
        break;
    }
    case KSeq: {
        const int n = (std::max)(1, int(d.count));
        if (art == CrystalLance) {
            for (int i = 0; i < n; ++i) {
                const float r = 2.f + e.appearance.size[0] * .4f + float(i) * d.radius * 1.7f;
                tell::Strike st = strikeOf(c, d, art, tell::Circle, around(at, r, heading), d.radius, 0.f, 0.f, windup + i * 140);
                st.linger = d.prop;
                st.lingerMs = d.lingerMs;
                st.lingerR = d.radius * .8f;
                lay(w, c, st, out);
            }
            len = windup + n * 140 + 300;
        } else if (art == QuillFan || art == SweepingBeam) {
            const float span = art == QuillFan ? d.width : .6f;
            for (int i = 0; i < n; ++i) {
                const float off = n > 1 ? (float(i) / float(n - 1) - .5f) * 2.f * span * (art == QuillFan ? 2.f : 1.f) : 0.f;
                tell::Strike st = strikeOf(c, d, art, tell::Line, at, d.radius, art == QuillFan ? .45f : .7f, heading + off,
                                           windup + (art == SweepingBeam ? i * 200 : 0));
                lay(w, c, st, out);
            }
            len = windup + (art == SweepingBeam ? n * 200 : 0) + 350;
        } else if (art == GroundPound) {
            const float base = e.appearance.size[0] * .45f;
            for (int i = 0; i < n; ++i) {
                const float inner = base + float(i) * d.radius, outer = inner + d.radius;
                tell::Strike st = strikeOf(c, d, art, tell::Ring, at, outer, inner, 0.f, windup + i * 380);
                st.groundOnly = true; // jump each ring
                if (i)
                    st.damage *= .75f;
                lay(w, c, st, out);
            }
            len = windup + n * 380 + 400;
        } else {
            // falling on and round you: arrows, stones, stings, vents
            const int spacing = art == ArrowRain ? 180 : art == StingerBurst ? 220 : art == MagmaVents ? 380 : 200;
            const Pos first = underOf(t, art == StingerBurst ? .6f : .45f);
            for (int i = 0; i < n; ++i) {
                Pos spot = first;
                if (i) {
                    if (art == StingerBurst)
                        spot = underOf(t, .6f + .35f * float(i));
                    else
                        spot = around(first, d.width * std::sqrt(unit(m)), unit(m) * 6.2831853f);
                }
                tell::Strike st = strikeOf(c, d, art, tell::Circle, spot, d.radius, 0.f, 0.f, windup + i * spacing);
                st.linger = d.prop;
                st.lingerMs = d.lingerMs;
                st.lingerR = d.radius;
                lay(w, c, st, out);
            }
            len = windup + n * spacing + 300;
        }
        break;
    }
    case KProps:
        len = windup + 500; // the props come out at the end of the wind-up (run)
        if (art == DecoyFlare) {
            tell::Strike st = strikeOf(c, d, art, tell::Circle, at, d.radius, 0.f, 0.f, windup + d.lingerMs);
            lay(w, c, st, out);
            m.artMark = at;
        }
        break;
    case KRoll:
        m.artMark = at;
        len = windup + 200;
        break;
    case KTrail:
        len = windup + 4000;
        break;
    case KSelf:
        if (art == ShellBrace) {
            if (e.race == RaceTurtle || e.race == RaceCrab || e.race == RaceSeaCrab) {
                e.currentAbility = AbilityShellBlock;
                e.timeSinceAbility = 0;
            }
            m.wardMs = windup + d.lingerMs;
            m.wardShare = .75f;
            len = windup + d.lingerMs + 450;
        } else {
            len = windup + 500;
        }
        break;
    case KTether:
        len = windup + d.lingerMs;
        if (art == MendBeam)
            if (Creature *ally = hurtAlly(w, c, d.radius))
                m.artTarget = ally->m_id;
        break;
    case KPull: {
        tell::Strike st = strikeOf(c, d, art, tell::Arc, at, (std::min)(4.f, d.radius * .4f) + e.appearance.size[0] * .6f,
                                   d.width, heading, windup);
        st.ability = SpecialBlow;
        st.stuff = tell::NoStuff; // the jaws themselves
        lay(w, c, st, out);
        len = windup + 450;
        break;
    }
    case KTravel:
        m.artMark = at;
        len = windup + 3200;
        break;
    case KDash:
        if (art == PhaseRush) {
            tell::Strike st = strikeOf(c, d, art, tell::Line, at, d.radius, d.width, heading, windup);
            lay(w, c, st, out);
            len = windup + 650;
        } else {
            m.artAux = 0; // lanes run
            len = windup + 6000;
        }
        break;
    case KBlink:
        len = windup + 1400;
        break;
    default:
        break;
    }
    static constexpr tell::Gesture motion[] = {
        tell::NoGesture, tell::Puff, tell::Claw, tell::Tuck, tell::SpinSilk, tell::Lay, tell::Roll,
        tell::Fan, tell::Discharge, tell::HurlStone, tell::SpitGlob, tell::Cry, tell::Sow, tell::Sprint,
        tell::CastDown, tell::Plant, tell::Raise, tell::Toss, tell::Draw, tell::Raise, tell::Bristle,
        tell::Burrow, tell::Gulp, tell::Puff, tell::Gulp, tell::Stab, tell::Bristle, tell::Plant,
        tell::Stamp, tell::CastDown, tell::Breathe, tell::Channel, tell::DrainBody, tell::Call, tell::Toss,
        tell::Scatter, tell::Toss, tell::Stamp, tell::Scoop, tell::Cry, tell::Rend, tell::SpitGlob,
        tell::Vanish, tell::Scatter, tell::Rush, tell::Beat, tell::Stab, tell::Rush, tell::SweepBody,
        tell::Discharge, tell::Sow, tell::Stamp, tell::HurlStone, tell::SpitGlob, tell::SpitGlob,
        tell::Breathe, tell::SweepBody, tell::Discharge, tell::Channel, tell::Sow, tell::Fan,
        tell::SpinSilk, tell::SweepBody, tell::JawSnap, tell::JawSnap, tell::TailLash, tell::Scoop,
        tell::ShoulderDrive, tell::Beat, tell::Claw, tell::SweepBody, tell::Peck, tell::Tuck, tell::Puff,
        tell::Fan, tell::DrainBody, tell::HurlStone, tell::Plant, tell::Bristle, tell::SweepBody
    };
    static_assert(sizeof(motion) / sizeof(*motion) == ArtCount, "one body motion per curated art");
    tell::bodyMotion(out, c, d.kind == KSlimeSlam ? tell::SlimeDrop : motion[art], windup,
                     std::clamp(.65f + .3f * d.damage, .6f, 1.5f), art);
    m.artLen = len;
    enter(m, ArtPhase, len);
    cue(out, e.position, SoundCharge2, d.kind == KSelf ? .45f : .6f, .5f);
    if (areaArt(d))
        m.aoeCd = (std::max)(m.aoeCd, aoeCooldown(c, m));
}

// ---- running -----------------------------------------------------------------------------------------------------
inline void finish(Creature &c, Mind &m, int recover)
{
    auto &e = c.m_entityData;
    bracePose(c, false);
    e.retreat[0] = e.retreat[1] = 0.f;
    const Def &d = def(m.artNow);
    m.artCd = cooldownOf(c, m, d);
    m.specialCd = (std::max)(m.specialCd, 2500);
    m.artNow = None;
    enter(m, Recover, recover);
}
inline void glint(ServerUpdates *out, Creature &c, const Def &d, float share)
{
    const float r = .75f * d.r + .25f, g = .75f * d.g + .25f, b = .75f * d.b + .22f;
    motes(out, handOf(c), r, g, b, 1 + int(share * 2.f), .06f + .05f * share, .08f, .15f);
}

// The props of an art, out at the end of its wind-up.
void putProps(World &w, Creature &c, Creature &t, Mind &m, const Def &d, int art, ServerUpdates *out)
{
    auto &e = c.m_entityData;
    const Pos at = feet(c);
    const float heading = std::atan2(m.artDirY, m.artDirX);
    switch (art) {
    case BubbleBloom: {
        const Pos centre = underOf(t, .3f);
        const float base = unit(m) * 6.2831853f;
        for (int i = 0; i < d.count; ++i) {
            Pos p = around(centre, d.width * (.65f + .45f * unit(m)), base + 6.2831853f * float(i) / float(d.count));
            p[2] += Fixed(1.1f + .5f * unit(m));
            if (PropRec *r = addProp(c, art, tell::PropBubble, p, d.radius * (.8f + .3f * unit(m)), d.lingerMs)) {
                r->from = handOf(c);
                r->to = p;
                r->at = r->from;
                r->fuse = 450 + i * 80; // its drift out from the jaws
            }
        }
        cue(out, e.position, SoundWatersplash, 1.5f, .8f);
        break;
    }
    case SporeMines: case RuneMines: {
        const Pos you = underOf(t, .2f);
        for (int i = 0; i < d.count; ++i) {
            const float k = .4f + .55f * unit(m);
            Pos p = at;
            p[0] += Fixed(float(you[0] - at[0]) * k);
            p[1] += Fixed(float(you[1] - at[1]) * k);
            p = around(p, d.width * unit(m), unit(m) * 6.2831853f);
            p[2] = you[2];
            // Height at the victim is only a starting point. The pod lands
            // on its own column, including across steps or below a flying moth.
            const int level = int(std::floor(double(p[2])));
            auto blocked = [&](int z) {
                Pos q = p;
                q[2] = Fixed(z);
                return solidAt(w, q);
            };
            int ground = level;
            if (blocked(ground)) {
                while (ground < level + 3 && blocked(ground + 1)) ++ground;
            } else {
                while (ground > level - 24 && !blocked(ground)) --ground;
            }
            if (!blocked(ground) || blocked(ground + 1) || blocked(ground + 2)) continue;
            p[2] = Fixed(ground + 1) + Fixed(.01f);
            if (PropRec *r = addProp(c, art, tell::PropMine, p, .7f, d.lingerMs)) {
                r->index = i;
                r->fuse = -1;
                // tossed out to its place (a pod, a glowing rune-stone); it is there when it lands
                r->ms = -(340 + i * 70);
                Pos land = p;
                land[2] += Fixed(.2f);
                tell::hurl(out, art == SporeMines ? tell::BodyPod : tell::BodyGlob, artStuff(c, art), handOf(c), land, -r->ms,
                           art == SporeMines ? .6f : .36f, 1.8f, d.r, d.g, d.b);
            }
        }
        cue(out, e.position, art == SporeMines ? SoundWatersplash : SoundMagic02, art == SporeMines ? .6f : 1.4f, .7f);
        break;
    }
    case EggSacs:
        for (int i = 0; i < d.count; ++i) {
            const float side = i % 2 ? 1.f : -1.f;
            Pos p = around(at, 1.6f + e.appearance.size[0] * .4f, heading + side * 1.9f);
            if (PropRec *r = addProp(c, art, tell::PropEgg, p, .8f, d.lingerMs))
                r->hp = 1;
        }
        cue(out, e.position, SoundSlimeGroan, 1.3f, .8f);
        break;
    case SporeVigil: case MendTotem: case WardTotem: {
        Pos p = around(at, 1.8f + e.appearance.size[0] * .4f, heading + 1.6f);
        if (PropRec *r = addProp(c, art, tell::PropTotem, p, d.radius, d.lingerMs))
            r->hp = 3;
        cue(out, p, SoundSmashHit2, 1.2f, .7f);
        break;
    }
    case ShieldDrones:
        for (int i = 0; i < d.count; ++i)
            if (PropRec *r = addProp(c, art, tell::PropDrone, e.position, .5f, d.lingerMs)) {
                r->hp = 2;
                r->index = i;
            }
        break;
    case ThornRing: case FlameRing:
        for (int i = 0; i < d.count; ++i) {
            const Pos p = around(at, d.width + e.appearance.size[0] * .3f, 6.2831853f * float(i) / float(d.count) + unit(m) * .4f);
            addProp(c, art, art == ThornRing ? tell::PropThorn : tell::ZoneBurn, p, d.radius, d.lingerMs);
        }
        break;
    case Caltrops: {
        for (int i = 0; i < d.count; ++i) {
            const float spread = (float(i) / float((std::max)(1, d.count - 1)) - .5f) * 1.6f;
            const Pos p = around(at, 1.4f + d.width * unit(m), heading + 3.14159f + spread);
            if (PropRec *r = addProp(c, art, tell::ZoneCaltrop, p, d.radius, d.lingerMs)) {
                // a handful thrown down behind it; they lie there once they land
                r->ms = -300;
                for (int k = 0; k < 3; ++k)
                    tell::hurl(out, tell::BodyCaltrop, tell::Stone, handOf(c), around(p, d.radius * .6f, float(k) * 2.1f + spread), 300, .22f, 1.1f,
                               .3f, .3f, .3f);
            }
        }
        shove(e, -m.artDirX, -m.artDirY, 9.f, 2.f);
        break;
    }
    case HexOrb: {
        Pos p = handOf(c);
        if (PropRec *r = addProp(c, art, tell::PropOrb, p, d.radius, d.lingerMs))
            r->vel = Vec(m.artDirX * 4.2f, m.artDirY * 4.2f, 0.f);
        break;
    }
    case FireBomb: {
        if (PropRec *r = addProp(c, art, tell::PropBomb, handOf(c), .55f, 700 + d.lingerMs)) {
            r->from = handOf(c);
            r->to = underOf(t, .5f);
            r->fuse = 700; // in the air
        }
        cue(out, e.position, SoundSwingSlow, 1.2f, .8f);
        break;
    }
    case DecoyFlare: {
        addProp(c, art, tell::PropFlame, m.artMark, .9f, d.lingerMs + 100);
        // it slips aside
        const float side = unit(m) < .5f ? 1.f : -1.f;
        dash(w, c, -m.artDirY * side - m.artDirX * .3f, m.artDirX * side - m.artDirY * .3f, 18.f, out);
        motes(out, e.position, 1.f, .55f, .2f, 10, .16f, .7f, 1.f);
        break;
    }
    default:
        break;
    }
}

inline tell::Gesture motionForContact(int art) { return art == BeakPeck ? tell::Peck : tell::JawSnap; }

Verdict run(World &w, Creature &c, Creature &t, Mind &m, const Profile &p, const Scene &s, int elapsed,
            ServerUpdates *out)
{
    (void)p;
    auto &e = c.m_entityData;
    const auto &v = t.m_entityData;
    const int art = m.artNow;
    const Def d = delivery(c, art);
    const int before = m.artMs;
    m.artMs += elapsed;
    const int windup = tell::scaleTell(c, d.tell);
    auto crossedAt = [&](int at) { return before < at && m.artMs >= at; };
    auto every = [&](int period) { return before / period != m.artMs / period; };
    token(w, t.m_id, c.m_id, 3);
    if (!art) {
        finish(c, m, 400);
        return Hold;
    }
    // The wind-up: the pose, a small glint, and a heavy blow breaks it.
    if (crossedAt(windup - tell::FlashLeadMs)) tell::flashBody(out,c,w.getClock());
    if (m.artMs < windup) {
        // Telegraphs for lines, cones and volleys are committed when they begin. Their muzzle
        // stays on that bearing if a player sidesteps during the wind-up.
        if (d.kind != KContact && d.kind != KLine && d.kind != KCone && d.kind != KSeq && d.kind != KRoll &&
            (d.kind != KTether || art != MendBeam))
            face(e, v);
        halt(e);
        if (interrupted(c, m, elapsed, out)) {
            m.artCd = cooldownOf(c, m, d) / 2;
            m.artNow = None;
            m.wardMs = 0;
            return Hold;
        }
        // 2.2.20 (the player: "Just have the enemy flash or something right before they release the attack they're
        // charging"): no glint and no ground mark for an art; its pose, and its outline flashing just before it lets
        // go. Its strikes mark the ground only when they are a heavy body's heavy area blow (tell::bigStrike).
        if (art == LureGulp && every(180)) {
            Pos lure = head(c);
            lure[0] += Fixed(m.artDirX * (e.appearance.size[0] * .6f + 1.2f));
            lure[1] += Fixed(m.artDirY * (e.appearance.size[0] * .6f + 1.2f));
            tell::prop(out, tell::PropLure, lure, .35f, float(m.artMs) * .001f, 0.f, d.r, d.g, d.b, 1.f, tell::Arcane);
        }
        if (art == LureGulp && every(300)) {
            // the pull: a light tug toward its jaws on whoever is within reach
            within(w, c, feet(c), d.radius, [&](Creature &o) {
                const auto &ov = o.m_entityData;
                const float x = float(e.position[0] - ov.position[0]), y = float(e.position[1] - ov.position[1]);
                const float l = std::sqrt(x * x + y * y);
                if (l < 2.f)
                    return;
                blow(w, c, o, power(c) * .02f, 0, Vec(x / l * 7.f, y / l * 7.f, .5f), out, tell::GroundBlow);
            });
        }
        if (art == Rockfall && every(300)) { // dust shaken loose overhead, sifting down round you
            Pos above = head(t);
            above[2] += Fixed(4.5f);
            tell::spray(out, tell::Dust, above, 2.6f, 3.2f, 0.f, 620, .62f, .58f, .5f);
        }
        if (art == ElectricPulse && every(160)) // it crackles as it charges
            tell::spray(out, tell::Spark, e.position, e.appearance.size[0] * .6f + .9f, 3.2f, 0.f, 220, d.r, d.g, d.b);
        return Hold;
    }
    const bool released = before < windup && m.artMs >= windup;
    switch (d.kind) {
    case KContact: {
        // The snout, feet, shoulder or club travels with the actor. A victim that stepped across
        // the committed bearing during the backswing is safe, even when still close to its origin.
        const bool second = d.count > 1 && crossedAt(windup + 290);
        if (released || second) {
            bracePose(c,false);
            const float lunge = art == ShellRam || art == ShoulderCheck ? 14.f :
                                art == TailWhip || art == ClubSweep ? 1.5f : 8.f;
            shove(e,m.artDirX,m.artDirY,lunge, art == TalonRake ? 3.f : 0.f);
            cue(out,head(c),d.sound,d.pitch,.55f);
            if (second) tell::bodyMotion(out,c,motionForContact(art),80,.85f,art);
        }
        const int contact = windup + 110 + int(m.artStep) * 290;
        if (m.artStep < d.count && crossedAt(contact)) {
            ++m.artStep;
            const Vec gap(t.m_entityData.position - e.position);
            const float along = gap[0]*m.artDirX + gap[1]*m.artDirY;
            const float cross = std::fabs(gap[0]*m.artDirY - gap[1]*m.artDirX);
            const float targetWidth = t.m_entityData.appearance.size[0]*.5f;
            const float reach = e.appearance.size[0]*.70f + d.radius + targetWidth;
            if (along >= -.1f && along <= reach && cross <= targetWidth + d.width*(.45f + .55f*along/reach) &&
                (art==PincerSnap && crab_strike::large(e)
                    ? crab_strike::clear(w,crab_strike::snap(e),e.position,v.position,v.appearance.size[2],reach+2.f)
                    : std::fabs(gap[2]) < (e.appearance.size[2]+v.appearance.size[2])*.52f &&
                      w.inRange(e.position,v.position,true,reach+2.f))) {
                const bool hit = blow(w,c,t,power(c)*d.damage,d.stagger,Vec(m.artDirX*d.push,m.artDirY*d.push,d.lift),
                                      out,d.poison ? AbilityAmbush : SpecialBlow);
                if (hit && d.status) tell::afflict(w,t,d.status,d.statusMs,out);
            }
        }
        break;
    }
    case KSlimeSlam: {
        halt(e);
        e.velocity[0] = e.velocity[1] = e.retreat[0] = e.retreat[1] = 0.f;
        if (released) {
            bracePose(c, false);
            e.velocity[2] = 11.f;
            e.flags &= ~(1 << CreatureFlagOnGround);
            m.artStep = 1;
        } else if (m.artStep == 1 && onGround(c) && e.velocity[2] <= .1f) {
            m.artStep = 2;
            const Pos impact = feet(c);
            tell::bodyMotion(out,c,tell::SlimeLanding,80);
            within(w, c, impact, d.radius, [&](Creature &victim) {
                if (!onGround(victim)) return;
                const Vec delta(victim.m_entityData.position - e.position);
                const float norm = (std::max)(.1f, std::sqrt(delta[0]*delta[0] + delta[1]*delta[1]));
                blow(w, c, victim, power(c) * d.damage, 140, Vec(delta[0]*d.push/norm, delta[1]*d.push/norm, 3.f),
                     out, tell::GroundBlow);
            });
            // it lands: its own stuff thrown out all round, and the puddle it leaves
            tell::flash(out, tell::Circle, impact, d.radius, 0.f, 0.f, d.r, d.g, d.b, 1.f, artStuff(c, art), 0, tell::SurfaceOnly);
            cue(out, impact, SoundWatersplashHit, .65f, .8f);
            addProp(c, art, tell::ZoneSticky, impact, d.radius, d.lingerMs);
            m.artLen = m.phaseLen = m.artMs + 380;
        }
        break;
    }
    case KLob: {
        // Patch 701: the glob, the stone, the net flies with its own strike (tell::LobShot: one packet as it
        // leaves the hand, 350 ms before it lands; the client flies it every frame). It was sampled here every
        // 65 ms, and only the first of several.
        if (released)
            bracePose(c, false);
        break;
    }
    case KLine: case KCone: case KPulse: case KSeq:
        if (released) {
            bracePose(c, false);
            if (art == Hamstring || art == PincerSnap || art == StingerThrust || art == FossilRake)
                shove(e, m.artDirX, m.artDirY, 10.f, 0.f); // the lunge with the blow
            if (art == Whirl) {
                e.currentAbility = AbilityMonsterChargeStrike;
                e.timeSinceAbility = c.anticipationTime(AbilityMonsterChargeStrike);
            }
        }
        break;
    case KProps:
        if (released) {
            bracePose(c, false);
            putProps(w, c, t, m, d, art, out);
        }
        break;
    case KRoll:
        if (released) {
            bracePose(c, false);
            Pos start = feet(c);
            start[0] += Fixed(m.artDirX * (e.appearance.size[0] * .6f + 1.2f));
            start[1] += Fixed(m.artDirY * (e.appearance.size[0] * .6f + 1.2f));
            start[2] += Fixed(1.2f);
            if (PropRec *r = addProp(c, art, tell::PropBoulder, start, 1.1f, 1900)) {
                r->vel = Vec(m.artDirX * 10.f, m.artDirY * 10.f, 0.f);
                r->heading = std::atan2(m.artDirY, m.artDirX);
            }
            cue(out, e.position, SoundSmashJump, .7f, .9f);
        }
        break;
    case KTrail: {
        // it runs round you, laying burning ground behind it
        e.binaryToggles.fastMovement = true;
        e.binaryToggles.faceAim = false;
        const float angle = std::atan2(-s.dy, -s.dx) + m.orbit * (.9f + float(m.artMs) * .0006f);
        const Pos goal = around(v.position, 4.5f, angle);
        steer(e, float(goal[0] - e.position[0]), float(goal[1] - e.position[1]), 90.f);
        if (every(450))
            addProp(c, art, tell::ZoneBurn, feet(c), d.radius, d.lingerMs);
        if (every(200))
            motes(out, feet(c), 1.f, .5f, .15f, 3, .14f, .4f, 1.2f);
        break;
    }
    case KSelf:
        if (art == ShellBrace) {
            halt(e);
            const int open = windup + d.lingerMs;
            if (crossedAt(open - tell::FlashLeadMs)) tell::flashBody(out,c,w.getClock());
            if (crossedAt(open)) {
                bracePose(c,false); m.wardMs = 0;
                tell::bodyMotion(out,c,tell::ShoulderDrive,80,.8f,ShellRam);
                shove(e,m.artDirX,m.artDirY,6.f,0.f);
                cue(out,e.position,SoundShieldSlam,.82f,.6f);
            }
            if (crossedAt(open+100)) {
                const Vec gap(v.position-e.position);
                const float width = (e.appearance.size[0]+v.appearance.size[0])*.5f+.55f;
                if (gap.squaredLength() < width*width && gap[0]*m.artDirX+gap[1]*m.artDirY >= 0.f &&
                    w.inRange(e.position,v.position,true,width+1.f))
                    blow(w,c,t,power(c)*d.damage,d.stagger,{m.artDirX*d.push,m.artDirY*d.push,d.lift},out);
            }
            break;
        }
        if (released) {
            bracePose(c, false);
            switch (art) {
            case RallyHorn: case PackHowl: {
                float pitch = 1.f;
                const int voice = cries::callOf(c, pitch);
                const bool howling=art==PackHowl || voice==cries::WolfHowl;
                if (howling && !pack_hunt::call(w,c,t,out,d.lingerMs))break;
                cue(out, e.position, voice, pitch, 1.f);
                tell::spray(out, tell::Sound, head(c), (std::min)(d.radius, 12.f), 3.2f, 0.f, 650, d.r, d.g, d.b); // the call rolls out
                int called = 0;
                for (auto &entry : w.m_creatures) {
                    Creature *o = entry.second;
                    if (!o || o->m_entityData.hostilityType != HostilityEnemy || o->m_entityData.hp <= 0.f || o->isPeaceful())
                        continue;
                    if (plasma::Vector<3, float>(o->m_entityData.position - e.position).squaredLength() > d.radius * d.radius)
                        continue;
                    if (w.isHostile(o, &c) || !w.isHostile(o, &t))
                        continue;
                    if (howling && o!=&c && (!o->m_aggro.count(t.m_id) ||
                        !pack_hunt::neighbors(e,o->m_entityData) ||
                        !w.inRange(e.position,o->m_entityData.position,true,d.radius)))continue;
                    Mind &om = o->m_foe;
                    om.hasteMs = d.lingerMs;
                    float &aggro = o->m_aggro[t.m_id];
                    aggro = (std::max)(aggro, 1.f);
                    if (howling && o!=&c && !om.focus) {
                        om.focus = t.m_id;
                        om.focusLockMs = d.lingerMs;
                    }
                    motes(out, head(*o), d.r, d.g, d.b, 5, .14f, .4f, 1.2f);
                    if (++called >= 10)
                        break;
                }
                if (art == PackHowl)
                    motes(out, head(t), 1.f, .3f, .2f, 8, .14f, .3f, .6f); // you are the prey
                break;
            }
            case SmokeBomb: case InkCloud: {
                addProp(c, art, art == SmokeBomb ? tell::ZoneSmoke : tell::ZoneInk, feet(c), d.radius, d.lingerMs);
                dust(out, feet(c), 12, d.radius * .6f);
                if (art == InkCloud) {
                    shove(e, -s.ux, -s.uy, 12.f, 3.f);
                    break;
                }
                // out of the smoke behind you: the backstab follows (step 1)
                const float yaw = v.rotation[2] * .017453293f;
                Pos behind = v.position;
                behind[0] += Fixed(std::sin(yaw) * 2.4f);
                behind[1] += Fixed(-std::cos(yaw) * 2.4f);
                Pos foot = behind;
                foot[2] -= Fixed(v.appearance.size[2] * .5f - .1f);
                if (openSpot(w, foot)) {
                    e.position = behind;
                    e.position[2] = v.position[2] + Fixed((e.appearance.size[2] - v.appearance.size[2]) * .5f);
                    e.velocity = Vec(0.f, 0.f, 0.f);
                    m.artStep = 1;
                    m.backstabMs = 900;
                    m.artLen = m.artMs + 900;
                    m.phaseLen = m.artLen;
                }
                break;
            }
            default:
                break;
            }
        }
        if (art == SmokeBomb && m.artStep == 1) {
            face(e, v);
            halt(e);
            if (crossedAt(m.artLen - 60 - tell::FlashLeadMs)) // 2.2.20: the flash before the backstab
                tell::flashBody(out, c, w.getClock());
            if (m.artMs >= m.artLen - 60 && m.artStep == 1) {
                m.artStep = 2;
                if (s.d < s.reach * 1.5f + 1.f) {
                    e.currentAbility = armed(c) ? (unsigned char)AbilityRightDaggerPierce : (unsigned char)AbilityRightStab;
                    e.timeSinceAbility = c.anticipationTime(e.currentAbility);
                    blow(w, c, t, power(c) * d.damage, d.stagger, Vec(s.ux * 6.f, s.uy * 6.f, 2.f), out);
                }
            }
        }
        break;
    case KTether: {
        Creature *other = w.creatureByID(m.artTarget);
        if (!other || other->m_entityData.hp <= 0.f) {
            finish(c, m, 500);
            return Hold;
        }
        face(e, other->m_entityData);
        halt(e);
        const float x = float(other->m_entityData.position[0] - e.position[0]);
        const float y = float(other->m_entityData.position[1] - e.position[1]);
        const bool sees = x * x + y * y < (d.radius + 2.f) * (d.radius + 2.f) &&
                          w.inRange(head(c), other->m_entityData.position, true, d.radius + 4.f);
        if (!sees) {
            cue(out, e.position, SoundDestroy2, 1.4f, .5f); // the thread snaps
            finish(c, m, 700);
            return Hold;
        }
        // Patch 701: the cord itself, drawn by the client between the two bodies every frame (it was five motes
        // re-laid every 120 ms). What runs along it goes to the caster for a drain or a pull, out for a mending.
        if (released || every(120))
            tell::cord(out, c, *other, artStuff(c, art), d.r, d.g, d.b);
        if (every(450)) {
            if (art == GravityDrag) {
                const Vec toward(e.position - other->m_entityData.position);
                if (toward.squaredLength() > .01f)
                    blow(w,c,*other,power(c)*d.damage,0,toward.normalized()*d.push,out,tell::GroundBlow);
            } else if (art == DrainTether) {
                if (blow(w, c, *other, power(c) * d.damage, 0, Vec(0.f, 0.f, 0.f), out, tell::GroundBlow))
                    e.hp = (std::min)(c.maxHP(), e.hp + power(c) * d.damage);
            } else {
                auto &oe = other->m_entityData;
                oe.hp = (std::min)(other->maxHP(), oe.hp + other->maxHP() * .016f);
                motes(out, head(*other), d.r, d.g, d.b, 4, .12f, .4f, 1.f);
            }
        }
        break;
    }
    case KPull:
        if (released)
            bracePose(c, false);
        break;
    case KTravel: {
        // the ridge under the ground runs at you, then erupts
        halt(e);
        face(e, v);
        if (m.artStep == 0) {
            const Pos goal = underOf(t, 0.f);
            const float x = float(goal[0] - m.artMark[0]), y = float(goal[1] - m.artMark[1]);
            const float l = std::sqrt(x * x + y * y);
            const float stepLen = 9.f * float(elapsed) * .001f;
            if (l > .05f) {
                m.artMark[0] += Fixed(x / l * (std::min)(l, stepLen));
                m.artMark[1] += Fixed(y / l * (std::min)(l, stepLen));
                m.artMark[2] = goal[2];
            }
            if (every(100)) {
                // 2.2.20 rule (2.2.222 restored): the dust ridge is the tell; only a boss's trail marks its ground.
                // Patch 701: the ridge is the ground itself heaving as it comes (pebbles, cracks), for anyone's trail.
                if (m.artMs >= windup)
                    tell::mark(out, tell::Circle, m.artMark, 1.1f, .4f, 0.f, 0.f, d.r, d.g, d.b, tell::clarity(c) * .6f, tell::Earth);
                dust(out, m.artMark, 3, .6f);
            }
            if (l < 1.3f || m.artMs > windup + 2600) {
                m.artStep = 1;
                // The player, 2026-12-06: "they do this weird special attack where they teleport ... he should be
                // jumping to the part that he's targeting." The brute now leaps: it springs from where it
                // stands and comes down beside the marked ground as the blow lands (it used to vanish and
                // appear there). artDirX/Y hold the landing spot from the mark; step 2 is a leap refused.
                // A longer leap takes longer and climbs higher, so it reads as one jump at any range
                // (a fixed 0.64 s over fifteen blocks was a blur): artAux is the moment it sprang.
                const Pos land = around(m.artMark, 1.6f + e.appearance.size[0] * .5f,
                                        std::atan2(float(e.position[1] - m.artMark[1]), float(e.position[0] - m.artMark[0])));
                const float farX = float(land[0] - e.position[0]), farY = float(land[1] - e.position[1]);
                const int leapMs = std::clamp(int(440.f + 42.f * std::sqrt(farX * farX + farY * farY)), 560, 1000);
                tell::Strike st = strikeOf(c, d, art, tell::Circle, m.artMark, d.radius, 0.f, 0.f, leapMs);
                lay(w, c, st, out);
                m.artLen = m.artMs + leapMs + 220;
                m.phaseLen = m.artLen;
                m.artAux = m.artMs;
                cue(out, e.position, SoundSmashJump, .9f, .9f);
                m.artStep = openSpot(w, land) ? 1 : 2;
                m.artDirX = float(land[0] - m.artMark[0]);
                m.artDirY = float(land[1] - m.artMark[1]);
                if (m.artStep == 1) dust(out, e.position, 6, .9f);
            }
        } else if (m.artStep == 1) {
            const int landing = m.artLen - 220, left = landing - m.artMs;
            Pos land = m.artMark;
            land[0] += Fixed(m.artDirX);
            land[1] += Fixed(m.artDirY);
            const float leapMs = float((std::max)(1, landing - m.artAux));
            const float share = left <= 0 ? 1.f : (std::min)(1.f, float(elapsed) / float(left + elapsed));
            const float along = std::clamp(1.f - float(left) / leapMs, 0.f, 1.f);
            const float before = std::clamp(1.f - float(left + elapsed) / leapMs, 0.f, 1.f);
            // The arc: 2.2 blocks high for a short hop, 4.4 for the longest; it rises from where the brute
            // stood (whatever height that was) and comes down on the landing spot's own ground.
            const float peak = 2.2f + 2.2f * (leapMs - 560.f) / 440.f;
            const float foot = float(e.position[2]) - peak * 4.f * before * (1.f - before);
            const float ground = float(land[2]) + e.appearance.size[2] * .5f + .1f;
            e.position[0] += Fixed(float(land[0] - e.position[0]) * share);
            e.position[1] += Fixed(float(land[1] - e.position[1]) * share);
            e.position[2] = Fixed(foot + (ground - foot) * share + peak * 4.f * along * (1.f - along));
            e.velocity = Vec(0.f, 0.f, 0.f);
            if (left <= 0) {
                m.artStep = 2;
                cue(out, land, SoundSlamGround, .9f, .8f);
                dust(out, land, 10, 1.2f);
            }
        }
        break;
    }
    case KDash:
        if (art == PhaseRush) {
            if (released) {
                bracePose(c, false);
                dash(w, c, m.artDirX, m.artDirY, 18.f, out);
                e.retreat[0] = m.artDirX * 26.f;
                e.retreat[1] = m.artDirY * 26.f;
                motes(out, e.position, d.r, d.g, d.b, 12, .16f, .8f, .2f);
            }
            break;
        }
        // Labyrinth charge: lanes; a wall turns it at you again; after the last it reels.
        if (released || m.artStep == 2) {
            bracePose(c, false);
            m.artDirX = s.ux;
            m.artDirY = s.uy;
            m.artStep = 1;
            m.artAux = m.artMs; // the run's start
            cue(out, e.position, SoundSmashJump, .8f, 1.f);
        }
        if (m.artStep == 1) {
            e.binaryToggles.fastMovement = true;
            e.binaryToggles.faceAim = true;
            e.attackRotation = Vec(m.artDirX, m.artDirY, 0.f);
            e.acceleration = Vec(m.artDirX * 80.f, m.artDirY * 80.f, 0.f);
            e.retreat[0] = m.artDirX * 13.f;
            e.retreat[1] = m.artDirY * 13.f;
            if (every(120))
                dust(out, feet(c), 3, .6f);
            bool struck = false;
            within(w, c, feet(c), e.appearance.size[0] * .5f + 1.f, [&](Creature &o) {
                if (!struck)
                    struck = blow(w, c, o, power(c) * d.damage, d.stagger, Vec(m.artDirX * d.push, m.artDirY * d.push, d.lift), out);
            });
            const float speed = std::sqrt(e.velocity[0] * e.velocity[0] + e.velocity[1] * e.velocity[1]);
            const bool wall = m.artMs - m.artAux > 180 && ((e.flags & (1 << CreatureFlagMovementBlocked)) || speed < 2.5f);
            if (struck || wall || m.artMs - m.artAux > 1300) {
                halt(e);
                e.retreat[0] = e.retreat[1] = 0.f;
                if (wall)
                    tell::impact(out, feet(c), 2.f, .4f);
                const int lanes = (std::max)(1, int(d.count));
                const int ran = int(++m.artTarget); // lanes run (artTarget holds no creature for this art)
                if (struck || ran >= lanes) {
                    if (wall) {
                        if (bossTier(c))
                            tell::stagger(c, 2500, out);
                        else
                            e.stunTime = (std::max)(e.stunTime, 1600);
                    }
                    finish(c, m, struck ? 700 : 900);
                    return Hold;
                }
                // a short turn, then the next lane at you
                m.artStep = 3;
                m.artAux = m.artMs;
                cue(out, e.position, SoundSlamGround, .8f, .7f);
            }
        } else if (m.artStep == 3) {
            halt(e);
            face(e, v);

            if (m.artMs - m.artAux >= 550)
                m.artStep = 2;
        }
        break;
    case KBlink:
        if (released) {
            // it bursts into bats and reforms behind you
            motes(out, e.position, d.r, d.g, d.b, 18, .16f, 1.2f, 1.5f);
            cue(out, e.position, SoundSwingSlow2, 1.8f, .9f);
            const float yaw = v.rotation[2] * .017453293f;
            Pos behind = v.position;
            behind[0] += Fixed(std::sin(yaw) * 2.6f);
            behind[1] += Fixed(-std::cos(yaw) * 2.6f);
            Pos foot = behind;
            foot[2] -= Fixed(v.appearance.size[2] * .5f - .1f);
            if (openSpot(w, foot)) {
                e.position = behind;
                e.position[2] = v.position[2] + Fixed((e.appearance.size[2] - v.appearance.size[2]) * .5f);
                e.velocity = Vec(0.f, 0.f, 0.f);
            }
            motes(out, e.position, d.r, d.g, d.b, 14, .16f, 1.f, -.5f);
            m.artStep = 1;
        }
        if (m.artStep == 1) {
            face(e, v);
            halt(e);
            if (crossedAt(windup + 550 - tell::FlashLeadMs)) // 2.2.20: the flash before it strikes
                tell::flashBody(out, c, w.getClock());
            if (m.artMs >= windup + 550) {
                m.artStep = 2;
                if (s.d < s.reach * 1.6f + 1.f) {
                    e.currentAbility = AbilityBite;
                    e.timeSinceAbility = c.anticipationTime(AbilityBite);
                    if (blow(w, c, t, power(c) * d.damage, d.stagger, Vec(s.ux * 6.f, s.uy * 6.f, 2.f), out))
                        e.hp = (std::min)(c.maxHP(), e.hp + power(c) * d.damage * .5f);
                }
                m.artLen = m.artMs + 400;
                m.phaseLen = m.artLen;
            }
        }
        break;
    default:
        break;
    }
    if (d.kind != KTrail && d.kind != KDash && d.kind != KSelf)
        halt(e);
    if (m.artMs >= m.artLen) {
        finish(c, m, d.aoe ? 1000 : 750);
        return Hold;
    }
    return Hold;
}

// ---- the young of an egg sac ----------------------------------------------------------------------------------
inline std::vector<long long> &young()
{
    static std::vector<long long> ids;
    return ids;
}
void hatch(World &w, Creature &owner, const Pos &at, ServerUpdates *out)
{
    auto &list = young();
    list.erase(std::remove_if(list.begin(), list.end(), [&](long long id) { return !w.creatureByID(id); }), list.end());
    if (list.size() >= 12)
        return;
    auto &e = owner.m_entityData;
    long long id = 0;
    for (auto &entry : w.m_creatures)
        if (entry.first < id)
            id = entry.first;
    Creature *t = nullptr;
    for (const auto &a : owner.m_aggro)
        if ((t = w.creatureByID(a.first)) != nullptr)
            break;
    for (int i = 0; i < 2; ++i) {
        --id;
        Creature *bit = new Creature(id);
        auto &b = bit->m_entityData;
        b.hostilityType = HostilityEnemy;
        b.race = e.race;
        b.level = e.level;
        b.appearance = e.appearance;
        b.appearance.size *= .45f;
        b.appearance.appearanceFlags = (b.appearance.appearanceFlags & ~(1 << AppearanceFlagTinted)) |
                                       (1 << AppearanceFlagSummoned);
        b.multipliers = e.multipliers;
        b.multipliers.hp *= .12f;
        b.multipliers.damage *= .3f;
        b.equipment = e.equipment;
        b.questZone = plasma::Vector<3, int>(-1, -1, 0);
        if (dungeon_bosses::bodyOf(owner)) {
            b.questZone = plasma::Vector<3, int>(e.questZone[0], e.questZone[1], dungeon_bosses::SummonTag);
            std::memcpy(b.name, e.name, sizeof(b.name));
            dressPuffling(owner, b);
        }
        b.position = at;
        b.position[0] += Fixed(i ? .6f : -.6f);
        b.position[2] += Fixed(b.appearance.size[2] * .5f + .2f);
        b.origin = b.position;
        b.velocity = Vec(i ? 3.f : -3.f, 0.f, 6.f);
        b.hp = bit->maxHP();
        auto *behavior = new SequentialBehavior();
        behavior->m_behaviors.push_back(new CombatBehavior(20.0f));
        behavior->m_behaviors.push_back(new RandomWalkBehavior());
        bit->m_behavior = behavior;
        bit->m_despawnDistance = 60.f;
        if (t)
            bit->m_aggro[t->m_id] = 1.f;
        w.m_creatures[id] = bit;
        list.push_back(id);
    }
    cue(out, at, SoundSlimeGroan, 1.5f, .9f);
    motes(out, at, .85f, .85f, .7f, 12, .16f, .8f, 1.2f);
}

// ---- zones and props, once a tick with their owner -----------------------------------------------------------
// The zone's effect on whoever stands in it, every `period` ms.
void zoneTick(World &w, Creature &c, PropRec &p, ServerUpdates *out)
{
    const float base = power(c);
    const int kind = p.kind;
    switch (kind) {
    case tell::ZoneSticky:
        within(w, c, p.at, p.size, [&](Creature &o) { tell::afflict(w, o, tell::StatusSlow, 900, out); });
        break;
    case tell::ZoneBurn:
        elixir::blowStuff() = tell::Fire; // patch 748: burning ground is fire to a Fireward Potion (Elixirs.h)
        within(w, c, p.at, p.size, [&](Creature &o) { blow(w, c, o, base * .25f, 0, Vec(0.f, 0.f, 1.f), out, tell::GroundBlow); });
        elixir::blowStuff() = -1;
        break;
    case tell::ZoneFrost: {
        bool someone = false;
        within(w, c, p.at, p.size, [&](Creature &o) {
            someone = true;
            tell::afflict(w, o, tell::StatusSlow, 900, out);
            if (p.aux >= 1600) {
                // stood too long: frozen in place
                elixir::blowStuff() = tell::Frost; // patch 748: and frost to a Frostward Potion
                blow(w, c, o, base * .5f, 1200, Vec(0.f, 0.f, 0.f), out, tell::GroundBlow);
                elixir::blowStuff() = -1;
                motes(out, o.m_entityData.position, .75f, .9f, 1.f, 12, .16f, .6f, .3f);
                cue(out, o.m_entityData.position, SoundSwordHit03, 1.6f, .7f);
            }
        });
        if (p.aux >= 1600)
            p.aux = -3000; // a breather before it can freeze again
        else if (someone)
            p.aux += 500;
        else if (p.aux > 0)
            p.aux = 0;
        else if (p.aux < 0)
            p.aux += 500;
        break;
    }
    case tell::ZoneSpore:
        within(w, c, p.at, p.size, [&](Creature &o) {
            blow(w, c, o, base * .15f, 0, Vec(0.f, 0.f, 0.f), out, AbilityAmbush);
            if (p.art == SporeMines)
                tell::afflict(w, o, tell::StatusDaze, 900, out);
        });
        break;
    case tell::ZoneSmoke: case tell::ZoneInk: case tell::ZoneDust:
        within(w, c, p.at, p.size, [&](Creature &o) { tell::afflict(w, o, tell::StatusBlind, 1100, out); });
        break;
    case tell::ZoneCaltrop:
        within(w, c, p.at, p.size, [&](Creature &o) {
            blow(w, c, o, base * .12f, 0, Vec(0.f, 0.f, 0.f), out, tell::GroundBlow);
            tell::afflict(w, o, tell::StatusSlow, 900, out);
        });
        break;
    case tell::ZoneWeb:
        within(w, c, p.at, p.size, [&](Creature &o) {
            if (onGround(o) && !o.m_entityData.rollTime && !o.m_entityData.binaryToggles.dodge)
                tell::afflict(w, o, tell::StatusSlow, 1200, out);
        });
        break;
    case tell::PropThorn:
        within(w, c, p.at, p.size, [&](Creature &o) {
            blow(w, c, o, base * .3f, 0, Vec(0.f, 0.f, 2.f), out, tell::GroundBlow);
            tell::afflict(w, o, tell::StatusSlow, 700, out);
        });
        break;
    case tell::PropCrystal:
        within(w, c, p.at, p.size, [&](Creature &o) { blow(w, c, o, base * .3f, 0, Vec(0.f, 0.f, 3.f), out, tell::GroundBlow); });
        break;
    default:
        break;
    }
}
inline bool zoneKind(int kind) { return kind >= tell::ZoneSticky || kind == tell::PropThorn || kind == tell::PropCrystal; }

void tickProps(World &w, Creature &c, int ms, ServerUpdates *out)
{
    auto &list = props();
    if (list.empty())
        return;
    const int clock = w.getClock();
    auto &e = c.m_entityData;
    Mind &m = c.m_foe;
    bool drones = false;
    for (std::size_t i = 0; i < list.size();) {
        PropRec &p = list[i];
        if (p.stamp < 0) p.stamp = clock; // another actor may tick first after this prop was laid
        if (p.owner != c.m_id) {
            if (clock - p.stamp > 1500 || clock < p.stamp) {
                list[i] = list.back();
                list.pop_back();
                continue;
            }
            ++i;
            continue;
        }
        p.stamp = clock;
        const int was = p.ms;
        p.ms += ms;
        if (p.ms <= 0) { // still in the air (thrown to its place: putProps)
            ++i;
            continue;
        }
        bool gone = p.ms >= p.life || (p.flags & Doomed);
        auto every = [&](int period) { return was / period != p.ms / period; };
        const Def d = delivery(c, p.art);
        const float k = tell::clarity(c);
        float fill = float(p.ms) * .001f;
        switch (p.kind) {
        case tell::PropBubble: {
            if (p.fuse > 0) {
                // drifting out of its jaws to its place
                const float f = 1.f - float(p.fuse) / 600.f;
                p.at = p.from;
                p.at[0] += Fixed(float(p.to[0] - p.from[0]) * f);
                p.at[1] += Fixed(float(p.to[1] - p.from[1]) * f);
                p.at[2] += Fixed(float(p.to[2] - p.from[2]) * f);
                p.fuse -= ms;
                if (p.fuse <= 0)
                    p.at = p.to;
                break;
            }
            // it hangs, bobbing, and drifts a little toward the nearest traveler
            p.at[2] = p.to[2] + Fixed(std::sin(float(p.ms) * .003f + float(p.index)) * .18f);
            Creature *nearest = nullptr;
            float best = 9.f * 9.f;
            for (Creature *o : victims(w)) {
                const float dd = plasma::Vector<3, float>(o->m_entityData.position - p.at).squaredLength();
                if (dd < best && w.isHostile(&c, o)) {
                    best = dd;
                    nearest = o;
                }
            }
            if (nearest) {
                const float x = float(nearest->m_entityData.position[0] - p.at[0]);
                const float y = float(nearest->m_entityData.position[1] - p.at[1]);
                const float l = std::sqrt(x * x + y * y);
                if (l > .3f) {
                    p.to[0] += Fixed(x / l * .45f * float(ms) * .001f);
                    p.to[1] += Fixed(y / l * .45f * float(ms) * .001f);
                    p.at[0] = p.to[0];
                    p.at[1] = p.to[1];
                }
                // touched: it pops on whoever touched it
                const auto &v = nearest->m_entityData;
                const float dz = float(v.position[2] - p.at[2]);
                if (std::sqrt(best) < p.size + v.appearance.size[0] * .5f + .2f && std::fabs(dz) < p.size + v.appearance.size[2] * .5f) {
                    blow(w, c, *nearest, power(c) * d.damage, d.stagger, Vec(0.f, 0.f, d.lift), out, tell::GroundBlow);
                    tell::impact(out, p.at, 1.4f, .2f);
                    cue(out, p.at, SoundWatersplashHit, 1.6f, .9f);
                    motes(out, p.at, .7f, .9f, 1.f, 14, .14f, .8f, .5f);
                    gone = true;
                    break;
                }
            }
            // popped safely by a swing or a shot
            if (struckAt(w, c, p.at, p.size, ms)) {
                cue(out, p.at, SoundWatersplash, 1.9f, .7f);
                motes(out, p.at, .7f, .9f, 1.f, 10, .12f, .7f, .4f);
                gone = true;
            }
            break;
        }
        case tell::PropMine: {
            fill = 0.f;
            if (!(p.flags & Armed)) {
                if (p.ms >= 1000)
                    p.flags |= Armed;
            } else if (p.fuse < 0) {
                bool close = false;
                within(w, c, p.at, 1.6f, [&](Creature &) { close = true; });
                if (close || struckAt(w, c, p.at, .6f, ms)) {
                    p.fuse = 500;
                    cue(out, p.at, SoundLever, 1.6f, .8f);
                }
            } else {
                fill = float(p.ms) * .001f + .01f;
                p.fuse -= ms;

                if (p.fuse <= 0) {
                    const float r = d.radius;
                    within(w, c, p.at, r, [&](Creature &o) {
                        blow(w, c, o, power(c) * d.damage, d.stagger, Vec(0.f, 0.f, d.lift), out,
                             d.poison ? AbilityAmbush : tell::GroundBlow);
                        if (d.status)
                            tell::afflict(w, o, d.status, d.statusMs, out);
                    });

                    tell::impact(out, p.at, r, (std::min)(art_weight(d), .24f));
                    cue(out, p.at, p.art == SporeMines ? SoundWatersplashHit : SoundMagic02, .6f, 1.f);
                    if (p.art == SporeMines)
                        addProp(c, p.art, tell::ZoneSpore, p.at, r * .9f, 3000);
                    gone = true;
                }
            }
            break;
        }
        case tell::PropEgg: {
            fill = float(p.ms) / float((std::max)(1, p.life));
            if ((p.flags & Doomed) || eggSwing(w, c, p, ms)) {
                cue(out, p.at, SoundSmashHit2, 1.5f, .7f);
                motes(out, p.at, .85f, .85f, .7f, 14, .14f, .6f, .6f);
                gone = true;
                break;
            }
            if (p.ms >= p.life) {
                hatch(w, c, p.at, out);
                gone = true;
            }
            break;
        }
        case tell::PropTotem: {
            if (every(500)) {
                const bool mend = p.art == MendTotem;
                int seen = 0;
                for (auto &entry : w.m_creatures) {
                    Creature *o = entry.second;
                    if (!o || o->m_entityData.hostilityType != HostilityEnemy || o->m_entityData.hp <= 0.f || w.isHostile(&c, o))
                        continue;
                    if (plasma::Vector<3, float>(o->m_entityData.position - p.at).squaredLength() > p.size * p.size)
                        continue;
                    if (++seen > 6) // 2.2.222: was 12 (a whole crowd near-immune for 12 s)
                        break;
                    if (mend)
                        o->m_entityData.hp = (std::min)(o->maxHP(), o->m_entityData.hp + o->maxHP() * .0125f);
                    else {
                        o->m_foe.wardMs = 700;
                        o->m_foe.wardShare = .4f;
                    }
                    if (seen <= 4)
                        motes(out, head(*o), d.r, d.g, d.b, 2, .1f, .3f, 1.f);
                }
            }
            if (struckAt(w, c, p.at, .8f, ms) && p.ms - p.hitMs > 350) {
                p.hitMs = p.ms;
                cue(out, p.at, SoundSmashHit2, .9f, .9f);
                dust(out, p.at, 4, .5f);
                if (--p.hp <= 0) {
                    tell::impact(out, p.at, 1.5f, .25f);
                    motes(out, p.at, d.r, d.g, d.b, 16, .16f, .8f, 1.5f);
                    gone = true;
                }
            }
            break;
        }
        case tell::PropDrone: {
            const int n = (std::max)(1, ownCount(c.m_id, tell::PropDrone));
            const float angle = float(p.ms) * .0026f + 6.2831853f * float(p.index) / float(n);
            const float r = d.radius + e.appearance.size[0] * .5f;
            p.at = e.position;
            p.at[0] += Fixed(std::cos(angle) * r);
            p.at[1] += Fixed(std::sin(angle) * r);
            p.at[2] += Fixed(e.appearance.size[2] * .2f + std::sin(angle * 2.f) * .25f);
            p.heading = angle;
            drones = true;
            if (e.stunTime > 0)
                p.hp = 0; // a stun breaks the shield
            else if (struckAt(w, c, p.at, .5f, ms) && p.ms - p.hitMs > 300) {
                p.hitMs = p.ms;
                --p.hp;
                cue(out, p.at, SoundSwordHit03, 1.5f, .7f);
                motes(out, p.at, .7f, .85f, 1.f, 6, .1f, .3f, .3f);
            }
            if (p.hp <= 0) {
                motes(out, p.at, .6f, .65f, .7f, 12, .12f, .5f, .8f);
                cue(out, p.at, SoundDestroy2, 1.3f, .8f);
                gone = true;
            }
            break;
        }
        case tell::PropBoulder: {
            const Pos old = p.at;
            p.at[0] += Fixed(p.vel[0] * float(ms) * .001f);
            p.at[1] += Fixed(p.vel[1] * float(ms) * .001f);
            p.size = (std::min)(1.6f, p.size + float(ms) * .0003f);
            p.heading += float(ms) * .006f;
            // follow the ground: drop off ledges, climb a single step, break on a wall
            Pos foot = p.at;
            foot[2] -= Fixed(p.size);
            Pos low = foot;
            low[2] -= Fixed(.6f);
            if (solidAt(w, foot)) {
                Pos up = foot;
                up[2] += Fixed(1.f);
                if (solidAt(w, up) || solidAt(w, p.at)) {
                    p.at = old;
                    gone = true;
                } else {
                    p.at[2] += Fixed(1.f);
                }
            } else if (!solidAt(w, low)) {
                p.at[2] -= Fixed((std::min)(1.f, float(ms) * .012f));
            }
            if (!gone) {
                within(w, c, p.at, p.size, [&](Creature &o) {
                    for (long long h : p.hit)
                        if (h == o.m_id)
                            return;
                    for (long long &h : p.hit)
                        if (!h) {
                            h = o.m_id;
                            break;
                        }
                    const float l = std::sqrt(p.vel[0] * p.vel[0] + p.vel[1] * p.vel[1]);
                    const Vec push = l > .1f ? Vec(p.vel[0] / l * d.push, p.vel[1] / l * d.push, d.lift) : Vec(0.f, 0.f, d.lift);
                    blow(w, c, o, power(c) * d.damage, d.stagger, push, out, tell::GroundBlow);
                });
                if (every(150))
                    dust(out, foot, 2, .4f);
            }
            if (gone || p.ms >= p.life) {
                tell::impact(out, p.at, 1.8f, .35f);
                cue(out, p.at, SoundSmashHit2, .7f, .9f);
                gone = true;
            }
            fill = p.heading;
            break;
        }
        case tell::PropOrb: {
            Creature *t = w.creatureByID(m.artTarget);
            if (!t || t->m_entityData.hp <= 0.f) {
                for (Creature *o : victims(w))
                    if (w.isHostile(&c, o)) {
                        t = o;
                        break;
                    }
            }
            if (t) {
                const Vec to(t->m_entityData.position - p.at);
                const float l = to.length();
                if (l > .1f) {
                    // a slow turn toward you
                    const Vec want = to * (4.2f / l);
                    p.vel = p.vel + (want - p.vel) * (std::min)(1.f, float(ms) * .0025f);
                }
            }
            p.at[0] += Fixed(p.vel[0] * float(ms) * .001f);
            p.at[1] += Fixed(p.vel[1] * float(ms) * .001f);
            p.at[2] += Fixed(p.vel[2] * float(ms) * .001f);
            bool hit = false;
            for (Creature *o : victims(w)) {
                if (!w.isHostile(&c, o))
                    continue;
                const auto &v = o->m_entityData;
                if (plasma::Vector<3, float>(v.position - p.at).squaredLength() <
                    (p.size + v.appearance.size[0] * .5f + .2f) * (p.size + v.appearance.size[0] * .5f + .2f)) {
                    blow(w, c, *o, power(c) * d.damage, d.stagger, Vec(p.vel[0], p.vel[1], 2.f), out, tell::GroundBlow);
                    tell::afflict(w, *o, d.status, d.statusMs, out);
                    hit = true;
                    break;
                }
            }
            if (hit || solidAt(w, p.at) || struckAt(w, c, p.at, p.size, ms)) {
                tell::impact(out, p.at, 1.2f, hit ? .2f : .1f);
                motes(out, p.at, d.r, d.g, d.b, 12, .14f, .6f, .4f);
                cue(out, p.at, SoundMagic02, 1.6f, .8f);
                gone = true;
            }
            break;
        }
        case tell::PropBomb: {
            // Follow the arc up to first contact, including low ceilings and rising ground.
            // underOf predicts a moving target's feet, which can be several blocks above a ledge.
            if (!(p.flags & Landed)) {
                const int flight = (p.flags & Kicked) ? 600 : 700;
                const int remaining = (std::max)(0, p.fuse - ms);
                const float f = 1.f - float(remaining) / float(flight);
                Pos next = p.from + Pos(Vec(p.to - p.from) * f);
                next[2] += Fixed(std::sin(f * 3.14159265f) * 3.f);
                const Vec travel(next - p.at);
                const int samples = std::clamp(int(travel.length()*4.f)+1, 1, 96);
                const Pos start = p.at;
                bool blocked = false;
                for (int j=1; j<=samples; ++j) {
                    Pos test = start + Pos(travel * (float(j)/samples));
                    if (solidAt(w, test)) { blocked = true; break; }
                    p.at = test;
                }
                p.fuse = remaining;
                if (!blocked && remaining) break;
                p.flags |= Landed;
                p.fuse = (p.flags & Kicked) ? 700 : d.lingerMs;
                p.life = p.ms + p.fuse;
                p.vel[2] = 0.f;
                gone = false;
                cue(out, p.at, SoundDrop, .8f, .8f);
            }
            // A missed throw or a broken floor keeps falling while the timer runs.
            p.vel[2] = (std::max)(-24.f, p.vel[2] - .032f*ms);
            float fall = -p.vel[2] * ms * .001f;
            while (fall > 0.f) {
                const float step = (std::min)(fall, .2f);
                Pos below = p.at;
                below[2] -= Fixed(step);
                if (solidAt(w, below)) {
                    p.at[2] = Fixed(std::floor(double(below[2])) + 1.02);
                    p.vel[2] = 0.f;
                    break;
                }
                p.at = below;
                fall -= step;
            }
            fill = float(p.ms) * .001f;
            p.fuse -= ms;
            if (every(140)) {
                Pos spark = p.at;
                spark[2] += Fixed(.6f);
                motes(out, spark, 1.f, .75f, .3f, 2, .08f, .1f, 1.4f);
            }

            if (!(p.flags & Kicked)) {
                if (long long kicker = struckAt(w, c, p.at, .6f, ms)) {
                    // kicked back at the thrower
                    p.flags = (unsigned char)((p.flags | Kicked) & ~Landed);
                    p.kicker = kicker;
                    p.from = p.at;
                    p.to = feet(c);
                    p.fuse = 600;
                    p.life = p.ms + 1300;
                    gone = false;
                    cue(out, p.at, SoundPunch1, 1.2f, .9f);
                    break;
                }
            }
            if (p.fuse <= 0) {
                const float r = d.radius;
                if (p.flags & Kicked) {
                    // it goes off among its own
                    Creature *kicker = w.creatureByID(p.kicker);
                    for (auto &entry : w.m_creatures) {
                        Creature *o = entry.second;
                        if (!o || o->m_entityData.hostilityType != HostilityEnemy || o->m_entityData.hp <= 0.f || !kicker ||
                            !w.isHostile(kicker, o))
                            continue;
                        if (plasma::Vector<3, float>(o->m_entityData.position - p.at).squaredLength() > (r + 1.f) * (r + 1.f))
                            continue;
                        static std::set<Zone *> changed;
                        foe::pendingStagger() = d.stagger;
                        w.attackCreature(o, kicker, kicker->attackPower() * 1.6f, false, true, 0.f, o->m_entityData.position,
                                         Vec(0.f, 0.f, d.lift), out, &changed, false, tell::GroundBlow, nullptr, true);
                        foe::pendingStagger() = 0;
                        changed.clear();
                    }
                } else {
                    within(w, c, p.at, r, [&](Creature &o) {
                        const Vec away(o.m_entityData.position - p.at);
                        const float l = away.length();
                        blow(w, c, o, power(c) * d.damage, d.stagger,
                             l > .1f ? Vec(away[0] / l * d.push, away[1] / l * d.push, d.lift) : Vec(0.f, 0.f, d.lift), out,
                             tell::GroundBlow);
                    });
                }

                tell::impact(out, p.at, r, .55f);
                cue(out, p.at, SoundFireHit, .6f, 1.f);
                bomb_burst::emit(out, p.at, r);
                gone = true;
            }
            break;
        }
        case tell::PropRubble:
            fill = 0.f;
            break;
        case tell::PropFlame:
            fill = float(p.ms) * .001f;
            if (every(160))
                motes(out, p.at, 1.f, .55f, .2f, 2, .12f, .3f, 1.2f);
            break;
        default:
            if (zoneKind(p.kind)) {
                const int period = p.kind == tell::ZoneWeb ? 150 : p.kind == tell::ZoneSticky || p.kind == tell::ZoneSmoke || p.kind == tell::ZoneInk ||
                                           p.kind == tell::ZoneDust || p.kind == tell::ZoneFrost
                                       ? 500
                                       : 600;
                if (every(period))
                    zoneTick(w, c, p, out);
                if ((p.kind == tell::ZoneSmoke || p.kind == tell::ZoneInk || p.kind == tell::ZoneDust ||
                     p.kind == tell::ZoneSpore) &&
                    every(300)) {
                    ServerUpdates::ParticlePacket puff;
                    puff.type = ParticleLitCube;
                    puff.position = p.at;
                    puff.position[2] += Fixed(.6f);
                    puff.color = plasma::Vector<4, float>(d.r * .8f, d.g * .8f, d.b * .8f, 1.f);
                    puff.count = 3;
                    puff.size = .4f;
                    puff.spread = p.size * .7f;
                    puff.acceleration = Vec(0.f, 0.f, .4f);
                    if (out)
                        out->particles.push_back(puff);
                }
                if (p.kind == tell::ZoneBurn && every(250))
                    motes(out, p.at, 1.f, .5f, .15f, 2, .1f, p.size * .6f, 1.4f);
                if (p.kind == tell::ZoneFrost && every(300))
                    motes(out, p.at, .8f, .92f, 1.f, 2, .08f, p.size * .6f, .3f);
            }
            break;
        }
        if (gone) {
            // taken away on the client at once (it burst, popped, hatched, was smashed or its time ran out)
            tell::prop(out, shownKind(p), p.at, p.size, 0.f, p.heading, d.r, d.g, d.b, 0.f);
            list[i] = list.back();
            list.pop_back();
            continue;
        }
        if (every(100) || was <= 0) {
            // fading as its life runs out (the last 20 %)
            const float left = float(p.life - p.ms) / float((std::max)(1, p.life));
            const float alpha = std::clamp(left / .2f, .25f, 1.f);
            const float spread = p.art == StickyPuddle && p.kind == tell::ZoneSticky
                                     ? std::clamp(float(p.ms) / 280.f, .2f, 1.f) : 1.f;
            tell::prop(out, shownKind(p), p.at, p.size * spread, fill, p.heading, d.r, d.g, d.b, alpha, propStuff(c, p));
        }
        ++i;
    }
    if (drones) {
        m.wardMs = (std::max)(m.wardMs, 250);
        m.wardShare = (std::max)(m.wardShare, .45f); // 2.2.222: was .6, uncapped for the drones' whole life
    }
}
}
}

namespace tell {
// The owner's curated-ability bookkeeping and props, once a tick (native).
void artsTick(World &w, Creature &c, int ms, ServerUpdates *out)
{
    if (w.m_client)
        return;
    foe::Mind &m = c.m_foe;
    auto &e = c.m_entityData;
    if (m.wardMs > 0) {
        m.wardMs -= ms;
        // a ward gives back a share of every blow it took since the last tick
        if (m.hpSeen > 0.f && e.hp > 0.f && e.hp < m.hpSeen) {
            e.hp = (std::min)(c.maxHP(), e.hp + (m.hpSeen - e.hp) * m.wardShare);
            foe::motes(out, foe::head(c), .65f, .8f, 1.f, 2, .12f, e.appearance.size[0] * .4f, .2f); // 2.2.222: 2, was 4
        }
        if (m.wardMs <= 0)
            m.wardShare = 0.f;
    }
    m.hpSeen = e.hp;
    if (m.hasteMs > 0)
        m.hasteMs -= ms;
    if (m.backstabMs > 0)
        m.backstabMs -= ms;
    foe::arts::tickProps(w, c, ms, out);
}
// What a curated ability's strike leaves where it lands (Strike::linger).
void artsLinger(World &w, Creature &owner, const Strike &s, ServerUpdates *out)
{
    (void)w;
    (void)out;
    using foe::arts::addProp;
    if (s.linger == PropRubble) {
        // the boulder lands as rubble (a pile it struck is crushed into the new one)
        for (auto &p : foe::arts::props())
            if (p.owner == owner.m_id && p.kind == PropRubble &&
                plasma::Vector<3, float>(p.at - s.at).squaredLength() < 2.4f * 2.4f)
                p.flags |= foe::arts::Doomed;
        addProp(owner, s.art, PropRubble, s.at, 1.f, s.lingerMs);
        return;
    }
    if (s.shape == Line) {
        // a web strip (or a trail) along the lane
        const int n = std::clamp(int(s.size / 3.f), 1, 5);
        for (int i = 0; i < n; ++i) {
            Pos at = s.at;
            const float along = s.size * (float(i) + .5f) / float(n);
            at[0] += Fixed(std::cos(s.heading) * along);
            at[1] += Fixed(std::sin(s.heading) * along);
            if (s.linger == ZoneWeb || s.linger == ZoneSticky) {
                bool surface = false;
                const int z = int(std::floor(float(at[2])));
                for (int dz = 1; dz >= -2; --dz) {
                    Pos sample = at;
                    sample[2] = Fixed(z + dz);
                    if (!foe::arts::solidAt(w, sample)) continue;
                    sample[2] += Fixed(1.f);
                    if (foe::arts::solidAt(w, sample)) continue;
                    at[2] = sample[2] + Fixed(.04f);
                    surface = true;
                    break;
                }
                if (!surface) continue;
            }
            addProp(owner, s.art, s.linger, at, (std::max)(.9f, s.lingerR), s.lingerMs);
        }
        return;
    }
    addProp(owner, s.art, s.linger, s.at, s.lingerR > 0.f ? s.lingerR : s.size, s.lingerMs);
}
}
