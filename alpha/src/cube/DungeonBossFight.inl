// 2.2.18 (FEEDBACK DUNGEONS J; the player: "completely new unique bosses based on their biome"): the fights of the
// dungeon bosses (DungeonBosses.h). Included by CombatBehavior.cpp right after FoeTactics.inl, inside namespace cube.
// Host only; the state is a side table by creature id (never saved, never sent). No rand(): the moves' scatter comes
// from the creature's own Mind::rng (FoeTactics next/unit).
//
// Each boss has two to four signature moves (Kind) and turns at half and at a quarter of its health. Every move is
// telegraphed through combat-enemy's tell::strike (FoeTelegraph.h): a filling ground mark (circle, ring, arc or line)
// for the clarity-scaled wind-up, then the flash and the damage to whoever is still inside. Between moves the boss
// fights with its race's own style (FoeTactics: strings, sweeps, leaps), so a fight mixes its signature moves with
// ordinary blows. After a big move it stands open for a moment (the punish window); combat-enemy's poise and stagger
// (tell::stagger) cut a move short and cancel its pending marks.
//   Wave      rings rolling out from its feet, one after another (jump each front)
//   Slam      it marks where you stand, crouches, leaps and lands on the mark
//   Charge    a lane marked toward you, then it runs it
//   Volley    globs thrown at you and around you, landing one after another
//   Erupt     the ground breaks open at marks all over the arena (and under you)
//   Summon    marks round it, then its biome's creatures climb out of them
//   Beam      a long narrow lane toward you (it cannot be jumped: leave the lane)
//   Breath    a cone in front, in pulses (get behind it)
//   Quake     a wide ring round it with a calm eye at its feet (come close or go far)
//   Whirl     it spins and drags the spinning ring along toward you
//   Snare     a circle on you that roots you if you are still in it
//   Vortex    it pulls everyone in while its own circle fills (run out against the pull)
//   Nova      a huge circle round it on a long wind-up (run)
//   Drain     a circle round it; what it hits heals it
//   Rockfall  stones on everyone near and round you (not jumpable)
//   Spikes    spikes running along the ground from it to you, one after another
// Phases: below half health it roars, calls its allies and gains its phase-1 moves; below a quarter it enrages
// (faster, harder: FoeTactics enrage), gains its phase-2 moves and opens with one at once.

namespace foe {
namespace dungeon_fight {

using dungeon_bosses::Boss;
using dungeon_bosses::Move;

struct Fight {
    const Boss *boss = nullptr;
    int phase = 0;
    int gcd = 4000;
    int cd[4] = {0, 0, 0, 0};
    int busy = 0;       // ms the running move still holds the body
    Move activeMove{};
    int move = -1;      // running move index
    int ms = 0;         // time into the running move
    int windup = 0;     // the move's main (scaled) wind-up
    int stage = 0;      // a move's own counter (whirl strikes, vortex pulls)
    Pos mark{0, 0, 0};
    std::vector<long long> contacted;
    float dirX = 0.f, dirY = 1.f;
    int next = 0;       // where the rotation picks up
    int seen = 0;       // world clock last driven (stale entries are dropped)
    int since = 0;      // 2.2.222: Mind::sinceEngage last driven (it falls back to 0 when the fight is over)
};
inline std::unordered_map<long long, Fight> &fights()
{
    static std::unordered_map<long long, Fight> table;
    return table;
}

inline bool owns(const Creature &c) { return dungeon_bosses::bossOf(c) != nullptr; }

inline float healthOf(Creature &c) { return c.m_entityData.hp / (std::max)(1.f, c.maxHP()); }

inline Pos ground(const Creature &c) { return feet(c); }

inline void colourOf(const Boss &b, float &r, float &g, float &bl)
{
    r = b.colour[0] / 255.f;
    g = b.colour[1] / 255.f;
    bl = b.colour[2] / 255.f;
    // a dark or pale glow still has to read as a danger mark: lean it toward the warning orange
    const float lum = .3f * r + .59f * g + .11f * bl;
    if (lum < .35f || (r > .85f && g > .85f && bl > .85f)) {
        r = r * .4f + .6f;
        g = g * .4f + .2f;
        bl = bl * .4f + .06f;
    }
}

// Patch 701: what a boss's move is made of, so the blow is drawn as that (FoeAttackFx.h) and not as a tinted
// overlay. Its own name says most ("Stalagmite Colossus" quakes stone, "The Lantern Eel" breathes sparks); where the
// name says nothing its race and the move do.
inline int ownStuff(const Boss &b)
{
    int byRace = tell::NoStuff;
    switch (b.body.foe.race) {
    case RaceGolem: byRace = tell::Stone; break;
    case RacePlantCreature: byRace = tell::Thorn; break;
    case RaceHornet: byRace = tell::Sting; break;
    case RaceSkeleton: byRace = tell::Bone; break;
    default: break;
    }
    return tell::stuffByName(b.body.foe.name, byRace);
}
inline bool anyOf(int stuff, std::initializer_list<int> set)
{
    for (int s : set)
        if (s == stuff)
            return true;
    return false;
}
inline int stuffOf(const Boss &b, int kind)
{
    const int own = ownStuff(b);
    // by the glow it was given: warm burns, cold freezes, the rest is its own magic
    const int byGlow = b.colour[0] > b.colour[2] + 60 && b.colour[0] >= b.colour[1] ? tell::Fire :
                       b.colour[2] > b.colour[0] + 40 && b.colour[1] > b.colour[0] + 20 ? tell::Frost : tell::Arcane;
    switch (kind) {
    case dungeon_bosses::Wave:
    case dungeon_bosses::Erupt:
        return own == tell::NoStuff || anyOf(own, {tell::Wind, tell::Sound, tell::Sting, tell::Web, tell::Ink, tell::Smoke}) ? tell::Earth : own;
    case dungeon_bosses::Slam:
    case dungeon_bosses::Quake:
        return anyOf(own, {tell::Stone, tell::Crystal, tell::Frost, tell::Mud, tell::Bone, tell::Dust}) ? own : tell::Earth;
    case dungeon_bosses::Volley:
        if (own != tell::NoStuff && own != tell::Wind && own != tell::Sound)
            return own;
        return b.body.foe.race == RaceOgre || b.body.foe.race == RaceTroll ? tell::Stone :
               b.body.kit == dungeon_bosses::KitArcher || b.body.kit == dungeon_bosses::KitCrossbow ? tell::Dust :
               b.body.foe.race == RaceInsectoid ? tell::Sting : tell::Slime;
    case dungeon_bosses::Beam:
    case dungeon_bosses::Nova:
        return anyOf(own, {tell::Fire, tell::Frost, tell::Spark, tell::Arcane, tell::Shadow, tell::Water, tell::Crystal, tell::Spore}) ? own : byGlow;
    case dungeon_bosses::Breath:
        return anyOf(own, {tell::NoStuff, tell::Stone, tell::Bone, tell::Thorn, tell::Crystal, tell::Sting, tell::Web, tell::Earth}) ?
               (own == tell::Thorn ? tell::Spore : own == tell::Stone || own == tell::Bone || own == tell::Crystal ? tell::Dust : byGlow) : own;
    case dungeon_bosses::Whirl:
        return anyOf(own, {tell::Fire, tell::Frost, tell::Water, tell::Dust, tell::Spark, tell::Shadow, tell::Spore}) ? own : tell::Wind;
    case dungeon_bosses::Snare:
        return anyOf(own, {tell::Web, tell::Thorn, tell::Mud, tell::Slime, tell::Frost, tell::Shadow, tell::Water}) ? own :
               b.body.foe.race == RacePlantCreature ? tell::Thorn : tell::Web;
    case dungeon_bosses::Vortex:
        return anyOf(own, {tell::Water, tell::Shadow, tell::Arcane, tell::Fire, tell::Frost, tell::Dust, tell::Spore, tell::Spark}) ? own : tell::Wind;
    case dungeon_bosses::Drain:
        return tell::Shadow;
    case dungeon_bosses::Rockfall:
        return own == tell::Crystal || own == tell::Frost || own == tell::Bone ? own : tell::Stone;
    case dungeon_bosses::Spikes:
        return anyOf(own, {tell::Crystal, tell::Thorn, tell::Frost, tell::Bone, tell::Stone, tell::Fire, tell::Shadow}) ? own : tell::Earth;
    case dungeon_bosses::Summon:
        return own == tell::NoStuff ? byGlow : own;
    default:
        return own == tell::NoStuff ? tell::Earth : own;
    }
}

// One telegraphed mark through combat-enemy's strike queue; returns its wind-up (ms).
inline int mark(World &w, Creature &c, const Boss &b, int kind, int shape, const Pos &at, float size, float extra, float heading,
                int windup, bool exact, float power, int stagger, bool groundOnly, int sound, float pitch,
                ServerUpdates *out, float push = 10.f, float lift = 6.f)
{
    tell::Strike s;
    s.shape = shape;
    s.markGround = kind == dungeon_bosses::Wave || kind == dungeon_bosses::Erupt || kind == dungeon_bosses::Snare ||
                   kind == dungeon_bosses::Rockfall || kind == dungeon_bosses::Spikes || kind == dungeon_bosses::Quake ||
                   kind == dungeon_bosses::Volley;
    s.at = at;
    s.size = size;
    s.extra = extra;
    s.heading = heading;
    s.windupMs = windup;
    s.exact = exact;
    s.damage = power;
    s.staggerMs = stagger;
    s.groundOnly = groundOnly;
    s.push = push;
    s.lift = lift;
    s.sound = sound;
    s.pitch = pitch;
    s.stuff = stuffOf(b, kind);
    if (kind == dungeon_bosses::Rockfall || kind == dungeon_bosses::Volley) {
        // one body through the air per mark, drawn every frame by whoever sees it
        s.flight = tell::DescendingShot;
        if (kind == dungeon_bosses::Rockfall || b.body.foe.race == RaceGolem || b.body.foe.race == RaceOgre ||
            b.body.foe.race == RaceTroll) s.body = s.stuff == tell::Crystal || s.stuff == tell::Frost ? tell::BodyShard : tell::BodyBoulder;
        else if ((b.body.kit == dungeon_bosses::KitArcher || b.body.kit == dungeon_bosses::KitCrossbow)) s.body = tell::BodyArrow;
        else if (b.body.foe.race == RacePlantCreature) s.body = tell::BodySeed;
        else if (b.body.foe.race == RaceHornet || b.body.foe.race == RaceInsectoid) s.body = tell::BodyStinger;
        else s.body = s.stuff == tell::Crystal || s.stuff == tell::Frost ? tell::BodyShard : s.stuff == tell::Bone ? tell::BodyBone :
                      s.stuff == tell::Stone ? tell::BodyBoulder : tell::BodyGlob;
    } else if (shape == tell::Line && sound == SoundMagic02) {
        s.flight = tell::StraightShot;
        s.body = tell::BodyBeam;
        s.surface = true;
    } else if (shape == tell::Arc) {
        s.flight = tell::FanShot;
        s.surface = true;
    } else if (sound == SoundSpikeTrap) {
        s.flight = tell::GroundSpikes;
        s.holdMs = 350;
    } else if (kind == dungeon_bosses::Erupt) {
        // comes up out of the floor: the ground works a moment before it goes
        s.flight = tell::GroundSpikes;
        s.stirMs = 380;
    } else if (kind == dungeon_bosses::Snare) {
        // what holds the feet stays as long as it holds them
        s.stirMs = s.stuff == tell::Thorn ? 420 : 0;
        s.holdMs = stagger;
        if (s.stuff == tell::Thorn)
            s.flight = tell::GroundSpikes;
        else
            s.surface = s.stuff != tell::Frost;
    } else if (kind == dungeon_bosses::Whirl || kind == dungeon_bosses::Vortex || kind == dungeon_bosses::Drain ||
               kind == dungeon_bosses::Slam) {
        s.surface = true; // thrown up and around, nothing standing afterwards
    }
    colourOf(b, s.r, s.g, s.b);
    return tell::strike(w, c, s, out);
}

inline void pose(Creature &c, bool on)
{
    auto &e = c.m_entityData;
    if (biteRig(c))
        return;
    if (on) {
        e.currentAbility = AbilityMonsterCharge;
        e.timeSinceAbility = 0;
        e.charge = 0.f;
    } else if (e.currentAbility == AbilityMonsterCharge) {
        dropPose(e);
    }
}

inline int liveSummons(World &w, const Creature &c)
{
    int n = 0;
    for (auto &entry : w.m_creatures) {
        const Creature *o = entry.second;
        if (o && entry.first < 0 && (o->m_entityData.questZone[2] & ~0xff) == dungeon_bosses::SummonTag &&
            o->m_entityData.questZone[0] == c.m_entityData.questZone[0] &&
            o->m_entityData.questZone[1] == c.m_entityData.questZone[1] && o->m_entityData.hp > 0.f)
            ++n;
    }
    return n;
}

// Its biome's creatures climb out round it: a boss's summons have no loot, no keeper or clear tag and fade
// 60 blocks from every traveler (the split slimes' rules).
inline void summon(World &w, Creature &c, Creature &t, const Boss &b, const Move &mv, const Pos *spots, int count,
                   ServerUpdates *out)
{
    // The king calls his court even as an Endless Tower guest. Use the
    // rat's roster identity and its replicated name, never the wolf rig's
    // race as an identity. Other summons use their biome's relative slot.
    const bool court=pack_hunt::rat(b.body.foe.name)==pack_hunt::King;
    const dungeon_bosses::Body *body=court?dungeon_bosses::bodyNamed("Warren Rat"):nullptr;
    if (!court) for (const auto &bi : dungeon_bosses::biomes) {
        if (&b >= &dungeon_bosses::bosses[bi.bossFirst] && &b < &dungeon_bosses::bosses[bi.bossFirst] + 5) {
            body = &dungeon_bosses::foes[bi.foeFirst + (std::min)(int(mv.arg), bi.foeCount - 1)];
            break;
        }
    }
    if (!body)
        return;
    long long id = 0;
    for (auto &entry : w.m_creatures)
        if (entry.first < id)
            id = entry.first;
    auto &e = c.m_entityData;
    for (int i = 0; i < count; ++i) {
        --id;
        Creature *bit = new Creature(id);
        auto &d = bit->m_entityData;
        d.hostilityType = HostilityEnemy;
        d.race = dungeon_bosses::spawnRace(*body);
        d.level = (std::max)(1, int(e.level) - 2);
        fillAppearance(d.race, d.appearance, nullptr);
        dungeon_bosses::shape(*body, d.appearance, &d.equipment);
        d.appearance.appearanceFlags |= (1 << AppearanceFlagSummoned);
        d.questZone = plasma::Vector<3, int>(e.questZone[0], e.questZone[1], dungeon_bosses::SummonTag);
        std::memset(d.name, 0, sizeof(d.name));
        std::strncpy(d.name, body->foe.name, sizeof(d.name) - 1);
        d.multipliers.hp *= .6f;
        d.multipliers.damage *= .7f;
        d.position = spots[i];
        d.position[2] += Fixed(d.appearance.size[2] * .5f + .2f);
        d.origin = d.position;
        d.velocity = Vec(0.f, 0.f, 7.f);
        d.hp = bit->maxHP();
        auto *behavior = new SequentialBehavior();
        behavior->m_behaviors.push_back(new CombatBehavior(24.0f));
        behavior->m_behaviors.push_back(new RandomWalkBehavior());
        bit->m_behavior = behavior;
        bit->m_despawnDistance = 60.f;
        bit->m_aggro[t.m_id] = 1.f;
        w.m_creatures[id] = bit;
        dust(out, spots[i], 8, 1.2f);
        motes(out, spots[i], b.colour[0] / 255.f, b.colour[1] / 255.f, b.colour[2] / 255.f, 10, .2f, 1.f, 1.6f);
    }
    cue(out, e.position, SoundSlamGround, .9f, .8f);
}

inline Pos around(const Pos &centre, float radius, float angle)
{
    Pos p = centre;
    p[0] += Fixed(std::cos(angle) * radius);
    p[1] += Fixed(std::sin(angle) * radius);
    return p;
}

// Whether a move may start now, at this distance.
inline bool fits(World &w, Creature &c, const Move &mv, const Scene &s)
{
    const float d = s.d;
    switch (mv.kind) {
    case dungeon_bosses::Charge: return d > 5.f && d < mv.radius + 4.f && onGround(c);
    case dungeon_bosses::Slam: return d > 3.5f && d < 20.f && onGround(c);
    case dungeon_bosses::Beam: return d < mv.radius + 2.f;
    case dungeon_bosses::Breath: return d < mv.radius + 1.f;
    case dungeon_bosses::Whirl: return d < mv.radius * 3.f + 4.f;
    case dungeon_bosses::Quake: case dungeon_bosses::Vortex: case dungeon_bosses::Drain: return d < mv.radius + 6.f;
    case dungeon_bosses::Nova: return d < mv.radius + 8.f;
    case dungeon_bosses::Summon: return liveSummons(w, c) + mv.count <= 6;
    default: return d < 30.f;
    }
}

enum class BodyPlan { Other, Antlers, Hound, Tusks, Claws, Wings, Tendrils, Jaws, Stinger, Silk, Cap };
inline BodyPlan bodyPlan(const Boss &boss)
{
    // The complete roster name survives network truncation and distinguishes two creatures on the same Alpha rig.
    const std::string name = boss.body.base ? boss.body.base : "";
    auto has = [&](const char *word) { return name.find(word) != std::string::npos; };
    if (has("stag") || has("-ram") || has("-bull") || has("minotaur") || has("gorgon")) return BodyPlan::Antlers;
    if (has("alpha") || has("hound") || has("rat-king")) return BodyPlan::Hound;
    if (has("mammoth") || has("wallow") || has("scarab") || has("-beetle")) return BodyPlan::Tusks;
    if (has("scorpion") || has("hive-queen") || has("swarm-mother")) return BodyPlan::Stinger;
    if (has("matron") && boss.body.foe.race == RaceInsectoid) return BodyPlan::Silk;
    if (has("widow") || has("weaver") || has("silk-matriarch")) return BodyPlan::Silk;
    if (has("kraken") || has("jelly") || has("anemone")) return BodyPlan::Tendrils;
    if (has("moth") || has("bat-") || has("-bat") || has("wing") || has("shriek")) return BodyPlan::Wings;
    if (has("crab") || has("pearlback") || has("mantis") || boss.body.foe.race==RaceSeaCrab)
        return BodyPlan::Claws;
    if (has("cap") || has("puffball") || has("mushgut") || has("spore")) return BodyPlan::Cap;
    if (has("wyrm") || has("jaw") || has("maw") || has("mimic") || has("leviathan") || has("angler"))
        return BodyPlan::Jaws;
    return BodyPlan::Other;
}

inline Move moveOf(const Boss &boss, int index)
{
    Move move = boss.moves[index];
    const auto body = bodyPlan(boss);
    // Hunting packs, rams and stags perform four distinct anatomical attacks. Existing phases, cooldowns,
    // summon choices and encounter seeds stay authored by the floor. None can cast a free-standing poison nova.
    if (body == BodyPlan::Antlers || body == BodyPlan::Hound) {
        const unsigned char horn[] = {dungeon_bosses::Charge,dungeon_bosses::Slam,dungeon_bosses::Whirl,dungeon_bosses::Quake};
        const unsigned char pack[] = {dungeon_bosses::Charge,dungeon_bosses::Summon,dungeon_bosses::Slam,dungeon_bosses::Whirl};
        move.kind = body == BodyPlan::Antlers ? horn[index] : pack[index];
        if (move.kind == dungeon_bosses::Summon) move.count = (std::min)(2,int(move.count));
        else if (move.kind == dungeon_bosses::Charge) { move.radius=20.f; move.count=1; }
        else if (move.kind == dungeon_bosses::Quake) { move.radius=9.f; move.count=1; }
        else { move.radius=3.8f; move.count=move.kind == dungeon_bosses::Whirl ? 2 : 1; }
    }
    return move;
}

// Starts move k: lays its marks and returns how long it holds the body.
inline int start(World &w, Creature &c, Creature &t, Mind &m, Fight &f, int k, const Scene &s, ServerUpdates *out)
{
    const Boss &b = *f.boss;
    const Move mv = moveOf(b,k);
    auto &e = c.m_entityData;
    const auto &v = t.m_entityData;
    const float heading = std::atan2(s.uy, s.ux);
    const Pos at = ground(c);
    Pos onT = v.position;
    onT[2] -= Fixed(v.appearance.size[2] * .5f);
    f.move = k;
    f.activeMove = mv;
    f.ms = 0;
    f.stage = 0;
    f.contacted.clear();
    f.dirX = s.ux;
    f.dirY = s.uy;
    halt(e);
    face(e, v);
    const float pw = mv.power;
    int busy = 600;
    switch (mv.kind) {
    case dungeon_bosses::Wave: {
        const int n = (std::max)(1, int(mv.count));
        for (int i = 0; i < n; ++i) {
            const float r = mv.radius * float(i + 1) / float(n) + 1.f;
            const int wnd = mark(w, c, b, mv.kind, tell::Ring, at, r, (std::max)(0.f, r - 2.4f), 0.f, mv.tell + i * 320, false, pw,
                                 600, true, SoundSlamGround, .7f + .1f * i, out, 11.f, 8.f);
            if (i == 0)
                f.windup = wnd;
            busy = (std::max)(busy, wnd + 300);
        }
        pose(c, true);
        break;
    }
    case dungeon_bosses::Slam: {
        Pos to = onT;
        to[0] += Fixed(v.velocity[0] * .3f);
        to[1] += Fixed(v.velocity[1] * .3f);
        f.mark = to;
        f.windup = mark(w, c, b, mv.kind, tell::Circle, to, mv.radius + e.appearance.size[0] * .2f, 0.f, 0.f, mv.tell + 750,
                        false, pw, 800, true, SoundSlamGround, .7f, out, 13.f, 9.f);
        busy = f.windup + 450;
        pose(c, true);
        break;
    }
    case dungeon_bosses::Charge: {
        f.windup = tell::scaleTell(c,mv.tell);
        f.mark = e.position;
        busy = f.windup + 700;
        pose(c, true);
        break;
    }
    case dungeon_bosses::Volley: {
        const int n = (std::max)(1, int(mv.count));
        for (int i = 0; i < n; ++i) {
            Pos p = onT;
            if (i) {
                const float a = unit(m) * 6.2831853f, r = 1.5f + unit(m) * 4.5f;
                p = around(onT, r, a);
            }
            const int wnd = mark(w, c, b, mv.kind, tell::Circle, p, mv.radius, 0.f, 0.f, mv.tell + i * 200, false, pw, 300, false,
                                 SoundWatersplashHit, 1.2f, out, 6.f, 3.f);
            if (i == 0)
                f.windup = wnd;
        }
        motes(out, head(c), b.colour[0] / 255.f, b.colour[1] / 255.f, b.colour[2] / 255.f, 3, .13f, .38f, 1.2f);
        cue(out, e.position, SoundSwingSlow2, 1.3f, .9f);
        busy = 900;
        break;
    }
    case dungeon_bosses::Erupt: {
        const int n = (std::max)(1, int(mv.count));
        for (int i = 0; i < n; ++i) {
            Pos p = i == 0 ? onT : around(at, 4.f + unit(m) * 14.f, unit(m) * 6.2831853f);
            const int wnd = mark(w, c, b, mv.kind, tell::Circle, p, mv.radius, 0.f, 0.f, mv.tell + i * 140, false, pw, 500, false,
                                 SoundSlamGround, 1.1f, out, 4.f, 12.f);
            if (i == 0)
                f.windup = wnd;
        }
        pose(c, true);
        busy = 1100;
        break;
    }
    case dungeon_bosses::Summon: {
        f.windup = tell::scaleTell(c, mv.tell);
        f.mark = at;
        f.stage = (std::min)(int(mv.count), 6 - liveSummons(w, c));
        for (int i = 0; i < f.stage; ++i)
            tell::mark(out, tell::Circle, around(at, 4.f + e.appearance.size[0] * .4f, 6.2831853f * i / f.stage + heading),
                       1.4f, 0.f, 0.f, 0.f, b.colour[0] / 255.f, b.colour[1] / 255.f, b.colour[2] / 255.f,
                       tell::clarity(c), stuffOf(b, dungeon_bosses::Summon), tell::SurfaceOnly);
        float pitch = 1.f;
        const int voice=cries::callOf(c,pitch);
        if(voice!=cries::WolfHowl || pack_hunt::call(w,c,t,out))cue(out,e.position,voice,pitch,1.f);
        busy = f.windup + 400;
        pose(c, true);
        break;
    }
    case dungeon_bosses::Beam:
        f.windup = mark(w, c, b, mv.kind, tell::Line, at, mv.radius, 1.4f, heading, mv.tell, false, pw, 700, false, SoundMagic02,
                        .6f, out, 12.f, 4.f);
        motes(out, head(c), b.colour[0] / 255.f, b.colour[1] / 255.f, b.colour[2] / 255.f, 3, .13f, .28f, .3f);
        busy = f.windup + 450;
        break;
    case dungeon_bosses::Breath: {
        const int n = (std::max)(1, int(mv.count));
        for (int i = 0; i < n; ++i) {
            const int wnd = mark(w, c, b, mv.kind, tell::Arc, at, mv.radius, .6f, heading, mv.tell + i * 450, i > 0, pw * (i ? .6f : 1.f),
                                 300, false, SoundFireball, .8f, out, 8.f, 2.f);
            if (i == 0)
                f.windup = wnd;
            busy = (std::max)(busy, (i ? f.windup + i * 450 : wnd) + 350);
        }
        break;
    }
    case dungeon_bosses::Quake:
        f.windup = mark(w, c, b, mv.kind, tell::Ring, at, mv.radius, 4.5f + e.appearance.size[0] * .3f, 0.f, mv.tell, false, pw,
                        900, true, SoundSlamGround, .55f, out, 12.f, 10.f);
        pose(c, true);
        busy = f.windup + 600;
        break;
    case dungeon_bosses::Whirl:
        f.windup = mark(w, c, b, mv.kind, tell::Circle, at, mv.radius + e.appearance.size[0] * .3f, 0.f, 0.f, mv.tell, false, pw,
                        400, false, SoundSwingSlow, .6f, out, 12.f, 5.f);
        f.stage = 1;
        busy = f.windup + int(mv.count) * 450 + 300;
        break;
    case dungeon_bosses::Snare:
        f.windup = mark(w, c, b, mv.kind, tell::Circle, onT, mv.radius, 0.f, 0.f, mv.tell, false, pw, 2200, false, SoundWatersplashHit,
                        .6f, out, 0.f, 0.f);
        busy = 500;
        break;
    case dungeon_bosses::Vortex:
        f.windup = mark(w, c, b, mv.kind, tell::Circle, at, mv.radius + e.appearance.size[0] * .3f, 0.f, 0.f, mv.tell, false, pw,
                        900, false, SoundMagic02, .45f, out, 14.f, 6.f);
        busy = f.windup + 300;
        pose(c, true);
        break;
    case dungeon_bosses::Nova:
        f.windup = mark(w, c, b, mv.kind, tell::Circle, at, mv.radius + e.appearance.size[0] * .4f, 0.f, 0.f, mv.tell, false, pw,
                        1100, false, SoundSlamGround, .45f, out, 16.f, 10.f);
        motes(out, head(c), b.colour[0] / 255.f, b.colour[1] / 255.f, b.colour[2] / 255.f, 4, .15f, .62f, 1.f);
        {
            float pitch = 1.f;
            const int voice=cries::roarOf(c,pitch);
            if(voice!=cries::WolfHowl || pack_hunt::call(w,c,t,out))cue(out,e.position,voice,pitch,1.f);
        }
        pose(c, true);
        busy = f.windup + 800;
        break;
    case dungeon_bosses::Drain:
        f.windup = mark(w, c, b, mv.kind, tell::Circle, at, mv.radius + e.appearance.size[0] * .3f, 0.f, 0.f, mv.tell, false, pw,
                        500, false, SoundMagic02, .8f, out, 4.f, 2.f);
        busy = f.windup + 400;
        break;
    case dungeon_bosses::Rockfall: {
        int i = 0;
        foesAround(w, c, t, [&](Creature &o) {
            if (i >= int(mv.count))
                return;
            Pos p = o.m_entityData.position;
            p[2] -= Fixed(o.m_entityData.appearance.size[2] * .5f);
            const int wnd = mark(w, c, b, mv.kind, tell::Circle, p, mv.radius, 0.f, 0.f, mv.tell + i * 150, false, pw, 700, false,
                                 SoundSlamGround, 1.3f, out, 3.f, 2.f);
            if (i == 0)
                f.windup = wnd;
            ++i;
        });
        for (; i < int(mv.count); ++i)
            mark(w, c, b, mv.kind, tell::Circle, around(onT, 3.f + unit(m) * 7.f, unit(m) * 6.2831853f), mv.radius, 0.f, 0.f,
                 mv.tell + i * 150, false, pw, 700, false, SoundSlamGround, 1.3f, out, 3.f, 2.f);
        float pitch = 1.f;
        const int voice=cries::roarOf(c,pitch);
        if(voice!=cries::WolfHowl || pack_hunt::call(w,c,t,out))cue(out,e.position,voice,pitch,.9f);
        busy = 900;
        break;
    }
    case dungeon_bosses::Spikes: {
        const int n = (std::max)(1, int(mv.count));
        for (int i = 0; i < n; ++i) {
            const float r = 2.f + e.appearance.size[0] * .4f + i * mv.radius * 1.6f;
            Pos p = at;
            p[0] += Fixed(s.ux * r);
            p[1] += Fixed(s.uy * r);
            const int wnd = mark(w, c, b, mv.kind, tell::Circle, p, mv.radius, 0.f, 0.f, mv.tell + i * 120, false, pw, 500, true,
                                 SoundSpikeTrap, 1.f, out, 4.f, 11.f);
            if (i == 0)
                f.windup = wnd;
        }
        pose(c, true);
        busy = 900;
        break;
    }
    default:
        break;
    }
    static constexpr tell::Gesture gestures[] = {
        tell::Stamp, tell::LeapBody, tell::Rush, tell::Draw, tell::CastDown, tell::Raise, tell::Channel,
        tell::Breathe, tell::Stamp, tell::SweepBody, tell::Sow, tell::DrainBody, tell::Discharge,
        tell::DrainBody, tell::HurlStone, tell::Plant
    };
    static_assert(sizeof(gestures) / sizeof(*gestures) == dungeon_bosses::KindCount, "one gesture per boss move");
    tell::Gesture poseKind = gestures[mv.kind];
    const int race = b.body.foe.race;
    if (mv.kind == dungeon_bosses::Volley) {
        if (race == RaceHornet || race == RaceBat) poseKind = tell::Beat;
        else if (race == RaceGolem || race == RaceOgre || race == RaceTroll) poseKind = tell::HurlStone;
        else if (!b.body.kit) poseKind = tell::SpitGlob;
    } else if (mv.kind == dungeon_bosses::Charge) {
        if (race == RaceWolf || race == RaceCrocodile || race == RaceDevourer) poseKind = tell::JawSnap;
        else if (race == RaceMammoth || race == RaceMinotaur) poseKind = tell::Scoop;
        else if (race == RaceSeaCrab || race == RaceGolem) poseKind = tell::ShoulderDrive;
    } else if (mv.kind == dungeon_bosses::Whirl && (b.body.shape.parts & dungeon_bosses::PTail)) {
        poseKind = tell::TailLash;
    } else if (mv.kind == dungeon_bosses::Snare && race == RaceInsectoid) {
        poseKind = tell::SpinSilk;
    } else if (mv.kind == dungeon_bosses::Slam && race == RaceGreenSlime) {
        poseKind = tell::SlimeDrop;
    }
    const auto body = bodyPlan(b);
    if (mv.kind == dungeon_bosses::Charge) {
        if (body == BodyPlan::Antlers || body == BodyPlan::Tusks) poseKind = tell::Scoop;
        else if (body == BodyPlan::Jaws || body == BodyPlan::Hound) poseKind = tell::JawSnap;
        else if (body == BodyPlan::Claws) poseKind = tell::Claw;
        else if (body == BodyPlan::Stinger) poseKind = tell::Stab;
    } else if (mv.kind == dungeon_bosses::Summon && body == BodyPlan::Hound) poseKind = tell::Cry;
    else if (mv.kind == dungeon_bosses::Volley && body == BodyPlan::Cap) poseKind = tell::Puff;
    else if (mv.kind == dungeon_bosses::Volley && body == BodyPlan::Wings) poseKind = tell::Beat;
    else if (mv.kind == dungeon_bosses::Snare && body == BodyPlan::Silk) poseKind = tell::SpinSilk;
    else if (mv.kind == dungeon_bosses::Whirl && body == BodyPlan::Claws) poseKind = tell::Claw;
    else if (mv.kind == dungeon_bosses::Drain && body == BodyPlan::Tendrils) poseKind = tell::Gulp;
    tell::bodyMotion(out,c,poseKind,f.windup,1.25f);
    return (std::max)(busy,f.windup+180);
}

// The running move after it started: movement, jumps, pulls, the summons and the heal.
inline void run(World &w, Creature &c, Creature &t, Mind &m, Fight &f, const Scene &s, int elapsed, ServerUpdates *out)
{
    const Boss &b = *f.boss;
    const Move &mv = f.activeMove;
    auto &e = c.m_entityData;
    const int before = f.ms;
    f.ms += elapsed;
    auto crossed = [&](int at) { return before < at && f.ms >= at; };
    if (crossed(f.windup - tell::FlashLeadMs)) tell::flashBody(out,c,w.getClock());
    switch (mv.kind) {
    case dungeon_bosses::Slam:
        if (crossed(f.windup - 750)) {
            pose(c, false);
            // a leap that lands on the mark as it flashes (about 750 ms of flight)
            float hx = float(f.mark[0] - e.position[0]), hy = float(f.mark[1] - e.position[1]);
            const float l = std::sqrt(hx * hx + hy * hy);
            e.velocity[2] = 11.f;
            if (l > .01f) {
                e.retreat[0] = hx / l * (l / .75f);
                e.retreat[1] = hy / l * (l / .75f);
            }
            cue(out, e.position, SoundSmashJump, .8f, 1.f);
        } else if (f.ms < f.windup - 750) {
            halt(e);
            face(e, t.m_entityData);
        }
        if (crossed(f.windup + 50)) {
            e.retreat = Vec(0.f, 0.f, 0.f);
            dust(out, feet(c), 12, 2.f);
        }
        break;
    case dungeon_bosses::Charge:
        if (f.ms < f.windup) {
            halt(e);
            e.binaryToggles.faceAim = true;
            e.attackRotation = Vec(f.dirX, f.dirY, 0.f);
        } else if (f.ms < f.windup + 650) {
            if (crossed(f.windup))
                pose(c, false);
            e.binaryToggles.fastMovement = true;
            e.acceleration = Vec(f.dirX * 90.f, f.dirY * 90.f, 0.f);
            e.retreat[0] = f.dirX * 22.f;
            e.retreat[1] = f.dirY * 22.f;
            // Sweep only the distance this body actually covered since its last sample.
            if (f.ms/60 != before/60) {
                const Vec segment(e.position-f.mark);
                const float length2 = segment.squaredLength();
                std::vector<Creature *> struck;
                for (auto &entry : w.m_creatures) {
                    Creature *o = entry.second;
                    if (!o || o == &c || !targetable(*o) || !w.isHostile(&c,o) ||
                        std::find(f.contacted.begin(),f.contacted.end(),o->m_id) != f.contacted.end()) continue;
                    const Vec delta(o->m_entityData.position-f.mark);
                    const float portion = length2 > .001f ? std::clamp((delta[0]*segment[0]+delta[1]*segment[1]+delta[2]*segment[2])/length2,0.f,1.f) : 1.f;
                    const Vec gap = delta-segment*portion;
                    const float width = (e.appearance.size[0]+o->m_entityData.appearance.size[0])*.52f;
                    if (gap[0]*gap[0]+gap[1]*gap[1] <= width*width &&
                        std::fabs(gap[2]) < (e.appearance.size[2]+o->m_entityData.appearance.size[2])*.5f &&
                        w.inRange(e.position,o->m_entityData.position,true,width+7.f)) struck.push_back(o);
                }
                for (auto *o : struck) {
                    f.contacted.push_back(o->m_id);
                    blow(w,c,*o,c.attackPower()*mv.power,1000,{f.dirX*16.f,f.dirY*16.f,8.f},out);
                }
                f.mark = e.position;
            }
            if (f.ms / 120 != before / 120) dust(out,feet(c),1,.4f);
            if ((e.flags & (1 << CreatureFlagMovementBlocked)) && f.ms > f.windup + 120) {
                // into a wall or a pillar: it staggers itself (the punish window)
                halt(e);
                e.retreat = Vec(0.f, 0.f, 0.f);
                tell::stagger(c, 3000, out);
                cue(out, e.position, SoundSlamGround, .6f, 1.f);
                f.busy = 0;
            }
        } else {
            halt(e);
            e.retreat = Vec(0.f, 0.f, 0.f);
        }
        break;
    case dungeon_bosses::Summon:
        if (crossed(f.windup)) {
            pose(c, false);
            Pos spots[6];
            const float heading = std::atan2(s.uy, s.ux);
            const int n = (std::max)(0, (std::min)(f.stage, 6));
            for (int i = 0; i < n; ++i)
                spots[i] = around(f.mark, 4.f + e.appearance.size[0] * .4f, 6.2831853f * i / (std::max)(1, n) + heading);
            if (n)
                summon(w, c, t, b, mv, spots, n, out);
        } else if (f.ms < f.windup && f.ms / 150 != before / 150) {
            for (int i = 0; i < f.stage; ++i)
                tell::mark(out, tell::Circle,
                           around(f.mark, 4.f + e.appearance.size[0] * .4f, 6.2831853f * i / (std::max)(1, f.stage) + std::atan2(f.dirY, f.dirX)),
                           1.4f, float(f.ms) / float((std::max)(1, f.windup)), 0.f, 0.f, b.colour[0] / 255.f,
                           b.colour[1] / 255.f, b.colour[2] / 255.f, tell::clarity(c),
                           stuffOf(b, dungeon_bosses::Summon), tell::SurfaceOnly);
        }
        break;
    case dungeon_bosses::Whirl:
        if (f.ms >= f.windup) {
            if (crossed(f.windup))
                pose(c, false);
            // spinning toward the target, a fresh ring under it every 450 ms
            e.binaryToggles.fastMovement = false;
            steer(e, s.dx, s.dy, s.d > 2.f ? 40.f : 0.f);
            e.currentAbility = AbilityShellSpin;
            const int k = (f.ms - f.windup) / 450;
            if (k >= f.stage && f.stage <= int(mv.count)) {
                ++f.stage;
                mark(w, c, b, mv.kind, tell::Circle, ground(c), mv.radius + e.appearance.size[0] * .3f, 0.f, 0.f, 450, true,
                     mv.power * .8f, 400, false, SoundSwingSlow, .7f, out, 12.f, 5.f);
            }
        } else {
            halt(e);
        }
        break;
    case dungeon_bosses::Vortex:
        if (f.ms < f.windup && f.ms / 300 != before / 300) {
            // the pull: a light tug toward it every 300 ms on whoever is within twice its circle
            const float reach = (mv.radius + e.appearance.size[0] * .3f) * 2.2f;
            foesAround(w, c, t, [&](Creature &o) {
                const auto &ov = o.m_entityData;
                const float x = float(e.position[0] - ov.position[0]), y = float(e.position[1] - ov.position[1]);
                const float d = std::sqrt(x * x + y * y);
                if (d > reach || d < 1.5f)
                    return;
                blow(w, c, o, c.attackPower() * .03f, 0, Vec(x / d * 9.f, y / d * 9.f, 1.f), out, tell::GroundBlow);
            });
            motes(out, head(c), b.colour[0] / 255.f, b.colour[1] / 255.f, b.colour[2] / 255.f, 10, .18f, 3.f, -.6f);
        }
        if (crossed(f.windup))
            pose(c, false);
        halt(e);
        break;
    case dungeon_bosses::Drain:
        if (crossed(f.windup)) {
            // what the circle catches heals it
            const float reach = mv.radius + e.appearance.size[0] * .3f;
            int caught = 0;
            foesAround(w, c, t, [&](Creature &o) {
                const auto &ov = o.m_entityData;
                const float x = float(ov.position[0] - e.position[0]), y = float(ov.position[1] - e.position[1]);
                if (std::sqrt(x * x + y * y) <= reach + ov.appearance.size[0] * .5f && ov.rollTime <= 0)
                    ++caught;
            });
            if (caught) {
                e.hp = (std::min)(c.maxHP(), e.hp + c.maxHP() * .04f * float(caught));
                motes(out, head(c), .9f, .1f, .15f, 4, .15f, .6f, 1.4f);
            }
        }
        halt(e);
        break;
    default:
        if (f.ms >= f.windup)
            pose(c, false);
        if (mv.kind != dungeon_bosses::Volley && mv.kind != dungeon_bosses::Rockfall)
            halt(e);
        break;
    }
}

inline void turn(World &w, Creature &c, Creature &t, Mind &m, Fight &f, ServerUpdates *out)
{
    auto &e = c.m_entityData;
    ++f.phase;
    float pitch = 1.f;
    const int voice=cries::roarOf(c,pitch);
    if(voice!=cries::WolfHowl || pack_hunt::call(w,c,t,out))cue(out,e.position,voice,pitch,1.f);
    motes(out, head(c), f.boss->colour[0] / 255.f, f.boss->colour[1] / 255.f, f.boss->colour[2] / 255.f, 6, .16f,
          2.f, 1.6f);
    tell::bodyMotion(out,c,tell::Cry,420,.85f);
    rally(w, c, t);
    if (f.phase >= 2)
        enrage(w, c, t, m, out);
    // its new moves are ready; a quarter-health turn opens with one of them at once
    for (int i = 0; i < f.boss->moveCount; ++i)
        if (f.boss->moves[i].phase == f.phase)
            f.cd[i] = 0;
    f.gcd = f.phase >= 2 ? 600 : 1500;
    for (int i = 0; i < f.boss->moveCount; ++i)
        if (f.boss->moves[i].phase == f.phase) {
            f.next = i;
            break;
        }
}

Verdict drive(World &w, Creature &c, Creature &t, Mind &m, const Scene &s, int elapsed, ServerUpdates *out)
{
    auto &table = fights();
    const int clock = w.getClock();
    static int sweep = 0;
    if (++sweep >= 600) {
        sweep = 0;
        for (auto it = table.begin(); it != table.end();)
            it = (!w.creatureByID(it->first) || clock - it->second.seen > 120000) ? table.erase(it) : std::next(it);
    }
    Fight &f = table[c.m_id];
    // 2.2.222: a fight that ended (foe::calm; the boss mends) starts over from phase one with its opening
    // cooldowns, rather than resuming phase two/three with the enrage already undone.
    if (f.boss && m.sinceEngage < f.since)
        f = Fight{};
    f.since = m.sinceEngage;
    if (!f.boss) {
        f.boss = dungeon_bosses::bossOf(c);
        if (!f.boss)
            return Pass;
        // the first move a few seconds into the fight, the others staggered after it
        for (int i = 0; i < 4; ++i)
            f.cd[i] = 1500 * i;
        f.gcd = 3500;
    }
    f.seen = clock;
    auto &e = c.m_entityData;
    for (int i = 0; i < 4; ++i)
        f.cd[i] -= elapsed;
    f.gcd -= elapsed;
    // A stagger or stun cuts the running move short (combat-enemy cancels its marks with it).
    if (e.stunTime > 0 || m.staggered) {
        if (f.busy > 0) {
            f.busy = 0;
            pose(c, false);
            e.retreat = Vec(0.f, 0.f, 0.f);
        }
        return Pass;
    }
    const float health = healthOf(c);
    if (f.busy <= 0 && m.phase != Special && ((f.phase == 0 && health < .5f) || (f.phase == 1 && health < .25f))) {
        dropPose(e);
        turn(w, c, t, m, f, out);
        enter(m, Recover, 1200);
        f.busy = 1100;
        f.move = -1;
        return Hold;
    }
    if (f.busy > 0) {
        f.busy -= elapsed;
        if (f.move >= 0)
            run(w, c, t, m, f, s, elapsed, out);
        else
            halt(e);
        if (f.busy <= 0) {
            pose(c, false);
            e.binaryToggles.fastMovement = false;
            // after a big move it stands open a moment (the punish window), then fights on in its own style
            const int last = f.move >= 0 ? int(f.activeMove.kind) : -1;
            const int open = f.move >= 0 && (last == dungeon_bosses::Nova ||
                                             last == dungeon_bosses::Slam ||
                                             last == dungeon_bosses::Quake ||
                                             last == dungeon_bosses::Charge)
                                 ? 1400 : 700;
            enter(m, Recover, open);
            f.move = -1;
        }
        return Hold;
    }
    if (f.gcd > 0 || std::fabs(s.dz) > 6.f || s.d > 34.f)
        return Pass;
    if (m.phase == Special || m.phase == Windup || m.phase == String || m.phase == Evade || m.phase == Guard)
        return Pass;
    const int n = f.boss->moveCount;
    for (int j = 0; j < n; ++j) {
        const int k = (f.next + j) % n;
        const Move mv = moveOf(*f.boss,k);
        if (mv.phase > f.phase || f.cd[k] > 0 || !fits(w, c, mv, s))
            continue;
        dropPose(e);
        f.busy = start(w, c, t, m, f, k, s, out);
        // 2.2.222: a signature area move takes the shared area clock, so FoeTactics does not follow a quake or a
        // nova at once with its own leap slam or sweep.
        switch (mv.kind) {
        case dungeon_bosses::Wave: case dungeon_bosses::Quake: case dungeon_bosses::Nova: case dungeon_bosses::Erupt:
        case dungeon_bosses::Whirl: case dungeon_bosses::Vortex: case dungeon_bosses::Spikes: case dungeon_bosses::Rockfall:
            m.aoeCd = (std::max)(m.aoeCd, f.busy + 4500);
            break;
        default:
            break;
        }
        const float quick = f.phase >= 2 ? .75f : f.phase == 1 ? .88f : 1.f;
        f.cd[k] = int(float(mv.cool) * quick);
        f.gcd = f.busy + int((f.phase >= 2 ? 2200.f : f.phase == 1 ? 2800.f : 3500.f));
        f.next = k + 1;
        enter(m, Recover, f.busy + 200);
        return Hold;
    }
    return Pass;
}

}
}
