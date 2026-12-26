// 2.2.18 enemy telegraphs, host side (FoeTelegraph.h). Included by WorldUpdate.cpp inside namespace cube.
// tell::native runs once a tick for each hostile creature of a living world, just before its ability runs:
//  - the pending telegraphed strikes of its own (tell::strike): their filling marks, the flash and the blow;
//  - the stun window's bookkeeping (2.2.18b: no poise and no bar; the player wanted longer stuns, not a meter);
//  - the wind-up of Alpha's native attacks: 2.2.20 only a boss's or a heavy body's heavy area attack marks its
//    ground (for the last markWindow of the wind-up) and flashes it at the hit; ordinary blows, shots and
//    abilities draw nothing (their pose, and the outline flash before a charged release, rimPulse, are the tell).
// No rand() draw; a few particle packets per winding creature, about nine a second.

namespace tell {
static_assert(ScarBossTag == wollay::ScarBoss && ScarGuardianTag == wollay::ScarGuardian, "scar tags");

namespace {
struct Pending {
    long long owner = 0;
    Strike s;
    int ms = 0, len = 0, drawn = -1000;
    int stamp = 0; // the world clock of its last tick (an owner that stopped ticking drops it)
    // 2.2.20: a big special shows its ground for the last `window` ms only (markWindow); any other strike none.
    int window = 0;
    bool flown = false; // patch 701: what it delivers has left (one tell::hurl, flown by the client)
    // 2.2.222 (polish): restored 2.2.20's rule, which 2.2.21 had dropped: a strike's ground shows only when it is
    // a big special (bigStrike); an ordinary ability winds up and lands with its pose, flash and a puff.
    bool shown = false;
};
std::vector<Pending> &pendingStrikes()
{
    static std::vector<Pending> list;
    return list;
}

// The facing of a creature: Alpha's forward is (-sin yaw, cos yaw) (World's strike, rotateZ).
inline void facing(const Creature &c, float &fx, float &fy)
{
    const float yaw = c.m_entityData.rotation[2] * .017453293f;
    fx = -std::sin(yaw);
    fy = std::cos(yaw);
}
inline Pos feetOf(const Creature &c)
{
    Pos p = c.m_entityData.position;
    p[2] -= Fixed(c.m_entityData.appearance.size[2] * .5f - .05f);
    return p;
}
// The ground footprint of a native strike, as WorldUpdate's strike shapes it: its centre and radius (with the
// share of a man-sized target that still counts).
void strikeArea(const Creature &c, int a, Pos &centre, float &radius)
{
    const auto &e = c.m_entityData;
    const float width = e.appearance.size[0];
    float share = 1.5f, reach = width * 1.5f;
    switch (a) {
    case AbilityLeftSweep: case AbilityRightSweep: case AbilityLeftSlash: case AbilityRightSlash:
    case AbilityShieldAttack: case Ability4: case Ability3: case AbilityLeftStab: case AbilityRightStab:
    case AbilityLeftDaggerPierce: case AbilityRightDaggerPierce:
        share = 1.f;
        reach = width * 2.f;
        break;
    default: break;
    }
    { const float trim = foe_strike::trim(e.hostilityType, width); reach *= trim; share *= trim; }   // patch 712, as WorldUpdate's strike
    switch (a) {
    case AbilityKick: case AbilityRangerKick: reach *= 2.f; break;
    case AbilityHeadbutt: case AbilityTailStrike: share = 0.f; break;
    case AbilityCyclone: case Ability93: case AbilityBlockStrike: reach *= 2.f; share = 0.f; break;
    case AbilityExplosion: case AbilityFireExplosion: reach = 8.f; share = 0.f; break;
    case AbilityFireSwirl: case AbilityWaterSwirl: reach = 3.f; share = 0.f; break;
    case AbilityFireVortex: case AbilityWaterVortex: reach = 5.f; share = 0.f; break;
    case AbilityQuake: case AbilityStomp: reach = 20.f; share = 0.f; break;
    case AbilityShellSpin: case AbilityDashRight: case AbilityDashLeft: case AbilityDashForward:
        reach *= 1.2f;
        share = 0.f;
        break;
    case AbilityLava: case AbilityWaterCloud: reach = 4.f; share = 0.f; break;
    case AbilitySwirlStrike: case AbilityGuardianCrushStrike: case AbilitySmash: case AbilitySwirl:
        reach *= 3.f;
        share = 0.f;
        break;
    default: break;
    }
    float fx, fy;
    facing(c, fx, fy);
    centre = feetOf(c);
    if (crab_strike::large(e) && crab_strike::jab(a)) {
        const auto claw=crab_strike::contact(e,a);
        centre[0]+=Fixed(claw.dx(fx,fy));
        centre[1]+=Fixed(claw.dy(fx,fy));
        radius=claw.radius+.7f;
        return;
    }
    if (a == AbilitySmash) {
        // It comes down where it aimed (its quarry, CombatBehavior's attackRotation).
        centre[0] = e.position[0] + Fixed(e.attackRotation[0]);
        centre[1] = e.position[1] + Fixed(e.attackRotation[1]);
        centre[2] = e.position[2] + Fixed(e.attackRotation[2] - .85f);
        radius = reach + .7f;
        return;
    }
    centre[0] += Fixed(fx * width * share);
    centre[1] += Fixed(fy * width * share);
    if (a == AbilityFireSwirl || a == AbilityFireVortex || a == AbilityWaterSwirl || a == AbilityWaterVortex) {
        centre[0] = e.position[0] + Fixed(e.attackRotation[0]);
        centre[1] = e.position[1] + Fixed(e.attackRotation[1]);
    }
    radius = reach + .7f;
}
// The colour of a shot's or a cast's charge glow.
void elementOf(const Creature &c, int a, float &r, float &g, float &b)
{
    const bool water = c.m_entityData.specialization == SpecializationWater || a == AbilityWaterDrop ||
                       a == AbilityBraceletWaterDrop || a == AbilityWandWaterDrop || a == AbilityWaterSalvo ||
                       a == AbilityWaterSwirl || a == AbilityWaterVortex || a == AbilityWaterSplash ||
                       a == AbilityWaterCloud;
    switch (a) {
    case AbilityShoot: case AbilityChargedShot: case AbilitySalvo: r = 1.f; g = .94f; b = .72f; return;
    case AbilityThrowBoomerang: case AbilityChargeBoomerang: r = 1.f; g = .86f; b = .55f; return;
    case AbilityThrowRock: r = .72f; g = .6f; b = .45f; return;
    default: break;
    }
    if (water) {
        r = .32f; g = .62f; b = 1.f;
    } else {
        r = 1.f; g = .46f; b = .12f;
    }
}
inline bool crossed(int clock, int ms, int period) { return clock / period != (clock - ms) / period; }

// Whether o stands inside a strike's shape (its feet near the shape's ground).
bool inside(const Strike &s, const Creature &o)
{
    const auto &v = o.m_entityData;
    const float x = float(v.position[0] - s.at[0]), y = float(v.position[1] - s.at[1]);
    const float feet = float(v.position[2]) - v.appearance.size[2] * .5f;
    if (std::fabs(feet - float(s.at[2])) > 3.5f)
        return false;
    const float half = v.appearance.size[0] * .5f;
    const float d = std::sqrt(x * x + y * y);
    switch (s.shape) {
    case Ring:
        return d <= s.size + half && d >= s.extra - half;
    case Arc: {
        if (d > s.size + half)
            return false;
        if (d < .8f)
            return true;
        float diff = std::atan2(y, x) - s.heading;
        while (diff > 3.14159265f)
            diff -= 6.2831853f;
        while (diff < -3.14159265f)
            diff += 6.2831853f;
        return std::fabs(diff) <= s.extra + half / (std::max)(1.f, d);
    }
    case Line: {
        const float cx = std::cos(s.heading), cy = std::sin(s.heading);
        const float along = x * cx + y * cy, side = -x * cy + y * cx;
        return along >= -half && along <= s.size + half && std::fabs(side) <= s.extra + half;
    }
    default:
        return d <= s.size + half;
    }
}
void land(World &w, Creature &owner, const Pending &p, ServerUpdates *out)
{
    const Strike &s = p.s;
    // Patch 701: every blow that is made of something lands as that thing (the client bursts its shape open in
    // it), shown beforehand or not. A blow of the body itself (NoStuff) has its pose and its hit.
    if (s.stuff != NoStuff)
        flash(out, s.shape, s.at, s.size, s.heading, s.extra, s.r, s.g, s.b, clarity(owner), s.stuff, s.holdMs,
              s.surface ? SurfaceOnly : 0);
    if (out) {
        ServerUpdates::SoundPacket crash;
        crash.position = plasma::Vector<3, float>(s.at);
        crash.sound = s.sound;
        crash.pitch = s.pitch;
        out->sounds.push_back(crash);
    }
    // 2.2.19: the impact, sized to the blow (a heavy slam shakes the ground, a light one puffs).
    if (s.markGround || s.weight > 0.f) {
        float wgt = s.weight >= 0.f ? s.weight : impactWeight(s.damage, s.shape == Line ? s.extra * 2.f : s.size);
        if (!p.shown && wgt < .55f)
            wgt = (std::min)(wgt, .24f); // 2.2.20: an ordinary ability's landing puffs; no rings on the ground
        if (s.shape == Line) {
            Pos mid = s.at;
            mid[0] += Fixed(std::cos(s.heading) * s.size * .5f);
            mid[1] += Fixed(std::sin(s.heading) * s.size * .5f);
            impact(out, mid, (std::max)(1.f, s.extra * 2.f), wgt * .6f);
        } else {
            impact(out, s.at, s.shape == Ring ? s.size * .8f : s.size, wgt);
        }
    }
    if (s.linger)
        artsLinger(w, owner, s, out);
    const float power = owner.attackPower() * s.damage;
    static std::set<Zone *> changed; // the victims are travelers, companions and townsfolk: nothing drops
    std::vector<Creature *> struck;
    for (auto &entry : w.m_creatures) {
        Creature *o = entry.second;
        if (!o || o == &owner || o->m_entityData.hp <= 0.f || o->m_downState != 0 || !w.isHostile(&owner, o))
            continue;
        const auto &v = o->m_entityData;
        if (v.rollTime > 0 || v.binaryToggles.dodge)
            continue;
        if (s.groundOnly && !(v.flags & (1 << CreatureFlagOnGround)))
            continue;
        if (!inside(s, *o))
            continue;
        if (s.sight) {
            Pos eye = s.at;
            eye[2] += Fixed(1.2f);
            if (!w.inRange(eye, v.position, true, s.size + 6.f))
                continue;
        }
        struck.push_back(o);
        if (struck.size() >= 12)
            break;
    }
    for (Creature *o : struck) {
        const auto &v = o->m_entityData;
        float x = float(v.position[0] - s.at[0]), y = float(v.position[1] - s.at[1]);
        if (s.shape == Line) {
            x = std::cos(s.heading);
            y = std::sin(s.heading);
        }
        if (s.pull) {
            x = -x;
            y = -y;
        }
        const float l = std::sqrt(x * x + y * y);
        const plasma::Vector<3, float> push = l > .05f ? plasma::Vector<3, float>(x / l * s.push, y / l * s.push, s.lift)
                                                       : plasma::Vector<3, float>(0.f, 0.f, s.lift);
        foe::pendingStagger() = s.staggerMs;
        elixir::blowStuff() = s.stuff; // patch 748: a ward potion knows a fire or frost strike (Elixirs.h)
        const bool hit = w.attackCreature(o, &owner, power, false, true, 0.f, v.position, push, out, &changed, false,
                                          s.ability ? s.ability : GroundBlow, nullptr, true);
        elixir::blowStuff() = -1;
        foe::pendingStagger() = 0;
        if (hit && s.effect)
            afflict(w, *o, s.effect, s.effectMs, out);
    }
    changed.clear();
}
// Patch 701 (the player: "a lot of enemy attacks where they throw stuff aren't smooth animations. They're all choppy"):
// what a strike delivers used to be sampled by the host every 60 ms over its last 200 ms. It now leaves once, this
// long before the blow lands, as one packet, and the client flies it every frame to the committed hit geometry (so
// moving the quarry still cannot bend a web or a quill fan).
inline int travelOf(const Strike &s)
{
    switch (s.flight) {
    case StraightShot: return s.body == BodyBeam ? 260 : 200;
    case DescendingShot: return s.body == BodyStinger ? 260 : 440;
    case GroundSpikes: return 240;
    case FanShot: return 180;
    case LobShot: return 350;
    default: return 0;
    }
}
void launch(const Creature &c, const Strike &s, int left, ServerUpdates *out)
{
    const auto &e = c.m_entityData;
    const float dx = std::cos(s.heading), dy = std::sin(s.heading);
    switch (s.flight) {
    case StraightShot: {
        // out of the body's front, down its lane to the far end
        Pos from = s.at;
        from[0] += Fixed(dx * e.appearance.size[0] * .35f);
        from[1] += Fixed(dy * e.appearance.size[0] * .35f);
        from[2] += Fixed(.2f + e.appearance.size[2] * .62f);
        Pos to = s.at;
        to[0] += Fixed(dx * s.size);
        to[1] += Fixed(dy * s.size);
        to[2] += Fixed(.4f);
        const int body = s.body ? s.body : s.flightModel == PropChain ? BodyLash : BodyGlob;
        const int made = s.flightModel == PropChain ? int(Stone) : s.stuff; // a chain is iron whatever it does
        const float thick = body == BodyLash ? .1f : body == BodyBeam ? std::clamp(s.extra * .9f, .25f, .9f) :
                            body == BodyNet ? std::clamp(s.extra, .6f, 1.5f) : body == BodyBone ? .55f : .3f;
        hurl(out, body, made, from, to, left, thick, 0.f, s.r, s.g, s.b);
        break;
    }
    case LobShot: {
        // out of the hand, over in an arc
        float fx, fy;
        facing(c, fx, fy);
        Pos from = e.position;
        from[0] += Fixed(fx * e.appearance.size[0] * .55f);
        from[1] += Fixed(fy * e.appearance.size[0] * .55f);
        from[2] += Fixed(e.appearance.size[2] * .15f);
        Pos to = s.at;
        to[2] += Fixed(.2f);
        const int body = s.body ? s.body : BodyGlob;
        const float size = body == BodyBoulder ? .9f : body == BodyNet ? (std::max)(.9f, s.size * .6f) : .42f;
        hurl(out, body, s.stuff, from, to, left, size, 2.5f, s.r, s.g, s.b);
        break;
    }
    case DescendingShot: {
        Pos to = s.at;
        to[2] += Fixed(.15f);
        Pos from = to;
        const int body = s.body ? s.body : s.flightModel == PropArrowFlight ? BodyArrow :
                         s.flightModel == PropFallingStone ? BodyBoulder : BodyGlob;
        if (body == BodyStinger) {
            // shot from the body itself
            from = e.position;
            from[2] += Fixed(e.appearance.size[2] * .2f);
        } else {
            // down out of the air, from a little toward whoever sent it
            const float bx = float(e.position[0] - to[0]), by = float(e.position[1] - to[1]);
            const float l = std::sqrt(bx * bx + by * by);
            if (l > .5f && body != BodyBoulder) {
                from[0] += Fixed(bx / l * 3.f);
                from[1] += Fixed(by / l * 3.f);
            }
            from[2] += Fixed(body == BodyBoulder ? 8.f : 10.f);
        }
        hurl(out, body, s.stuff, from, to, left, body == BodyBoulder ? .5f : body == BodyArrow ? 1.2f : .34f, 0.f, s.r, s.g, s.b);
        break;
    }
    case FanShot: {
        // out of the mouth across its wedge
        Pos mouth = s.at;
        mouth[0] += Fixed(dx * e.appearance.size[0] * .35f);
        mouth[1] += Fixed(dy * e.appearance.size[0] * .35f);
        mouth[2] += Fixed(.2f + e.appearance.size[2] * .58f);
        spray(out, s.stuff, mouth, s.size, s.shape == Arc ? s.extra : .5f, s.heading, left + 80, s.r, s.g, s.b);
        break;
    }
    default:
        break;
    }
}

// The owner's pending strikes, once a tick (native).
void tickStrikes(World &w, Creature &c, int ms, ServerUpdates *out)
{
    auto &list = pendingStrikes();
    if (list.empty())
        return;
    const int clock = w.getClock();
    std::vector<Pending> due;
    for (auto it = list.begin(); it != list.end();) {
        if (it->owner != c.m_id) {
            if (clock - it->stamp > 3000 || clock < it->stamp)
                it = list.erase(it); // an owner that is gone or no longer simulated
            else
                ++it;
            continue;
        }
        if (c.m_entityData.stunTime > 0 || c.m_entityData.hp <= 0.f) {
            it = list.erase(it); // a stun window breaks the mechanic off
            continue;
        }
        it->stamp = clock;
        const int before = it->ms;
        it->ms += ms;
        // 2.2.20: the owner's body flashes just before the release (once for the strikes it lets go together;
        // flashBody dedupes per creature). 2.2.222: restored, 2.2.21 had left only this comment.
        if (before < it->len - FlashLeadMs && it->ms >= it->len - FlashLeadMs)
            flashBody(out, c, clock);
        if (it->ms >= it->len) {
            due.push_back(*it);
            it = list.erase(it);
            continue;
        }
        const int left = it->len - it->ms;
        if (!it->flown && left <= travelOf(it->s)) {
            it->flown = true;
            launch(c, it->s, left, out);
        }
        const Strike &s = it->s;
        if (s.stuff != NoStuff && left <= it->window && it->ms - it->drawn >= 100) {
            it->drawn = it->ms;
            // 2.2.20: a big special shows its ground over its own (short at high level / difficulty) window.
            // Patch 701: as the ground itself stirring in the blow's own stuff (no outline, no fill).
            const float fill = 1.f - float(left) / float((std::max)(1, it->window));
            mark(out, s.shape, s.at, s.size, std::clamp(fill, 0.f, 1.f), s.heading, s.extra, s.r, s.g, s.b, clarity(c),
                 s.stuff, s.surface ? SurfaceOnly : 0);
        } else if (const int stir = s.stirMs ? s.stirMs : s.flight == GroundSpikes ? 240 : 0;
                   !it->shown && stir > 0 && s.stuff != NoStuff && left <= stir && it->ms - it->drawn >= 100) {
            // what bursts out of the ground breaks it first, whoever sends it
            it->drawn = it->ms;
            mark(out, s.shape, s.at, s.size, std::clamp(1.f - float(left) / float((std::min)(stir, it->len)), 0.f, 1.f),
                 s.heading, s.extra, s.r, s.g, s.b, clarity(c), s.stuff);
        }
        ++it;
    }
    for (const auto &p : due)
        land(w, c, p, out);
}

}

int strike(World &w, Creature &owner, const Strike &s, ServerUpdates *out)
{
    if (w.m_client || owner.m_entityData.hp <= 0.f || !(s.size > 0.f))
        return 0;
    auto &list = pendingStrikes();
    int mine = 0;
    for (const auto &p : list)
        mine += p.owner == owner.m_id;
    if (mine >= 6 || list.size() >= 96)
        return 0;
    Pending p;
    p.owner = owner.m_id;
    p.s = s;
    p.len = (std::max)(120, s.exact ? s.windupMs : scaleTell(owner, s.windupMs));
    p.stamp = w.getClock();
    p.drawn = -1000;
    p.shown = s.markGround && bigStrike(owner, s.shape, s.size, s.damage, s.weight);
    p.window = p.shown ? markWindow(owner, p.len) : 0;
    if (p.shown && p.window >= p.len && s.stuff != NoStuff) {
        p.drawn = 0;
        mark(out, s.shape, s.at, s.size, 0.f, s.heading, s.extra, s.r, s.g, s.b, clarity(owner), s.stuff,
             s.surface ? SurfaceOnly : 0);
    }
    list.push_back(p);
    return p.len;
}
void cancelStrikes(const Creature &owner)
{
    auto &list = pendingStrikes();
    list.erase(std::remove_if(list.begin(), list.end(), [&](const Pending &p) { return p.owner == owner.m_id; }),
               list.end());
}

// 2.2.19: a status on a creature. The traveler's movement and camera run on its own client, so it gets a Status
// packet at its feet (FoeTelegraphFx.h receive: the client whose player stands there applies it); the host's
// companions and townsfolk take the slow here.
void afflict(World &w, Creature &victim, int status, int ms, ServerUpdates *out)
{
    if (w.m_client || ms <= 0 || status <= 0)
        return;
    auto &v = victim.m_entityData;
    ms = (std::min)(ms, 6000);
    if (status == StatusSlow)
        v.slowedTime = (std::max)(v.slowedTime, ms);
    if (out && v.hostilityType == HostilityPlayer) {
        mark(out, Status, v.position, 1.f, float(status), float(ms), 1.f, 1.f, 1.f, 1.f, 1.f);
        tagActor(out->particles.back(), victim.m_id);
    }
}

void native(World &w, Creature &c, int ms, ServerUpdates *out)
{
    if (w.m_client || !w.m_livingGeography || !out)
        return;
    auto &e = c.m_entityData;
    if (e.hostilityType != HostilityEnemy || e.hp <= 0.f)
        return;
    foe::Mind &m = c.m_foe;
    m.tellMs += ms;
    if (m.tellMs > 1 << 29)
        m.tellMs = 0;
    tickStrikes(w, c, ms, out);
    artsTick(w, c, ms, out); // 2.2.19: its curated abilities' props and zones (FoeArts.inl)
    if (m.staggerRecentMs > 0)
        m.staggerRecentMs -= ms;
    if (e.stunTime <= 0)
        m.staggerTotal = 0;
    if (e.stunTime > 0)
        return;
    const int a = e.currentAbility, t = e.timeSinceAbility;
    if (a == AbilityNone || t < 0)
        return;
    const float k = clarity(c);
    const bool start = t <= 0;
    // A charged weapon announces release as its charge approaches the mana it will spend.
    // Measure actual gain, including tempo/buffs, and send once, even if the AI holds maximum charge.
    const bool charging = a == AbilitySwirl || a == AbilityCrush || a == AbilityChargeBoomerang ||
                          a == AbilityChargedShot || a == AbilitySalvo || a == AbilityChargeFireball;
    if (charging) {
        if (a != m.chargeAbility || t < m.chargeTime) m.chargeFlashed = false;
        const float gain = e.charge - m.lastCharge;
        if (m.chargeAbility == a && !m.chargeFlashed && gain > 0.f &&
            e.charge + gain * (float(FlashLeadMs)/(std::max)(1,ms)) >= e.mp) {
            flashBody(out,c,w.getClock());
            m.chargeFlashed = true;
        }
        m.chargeAbility = a; m.chargeTime = t; m.lastCharge = e.charge;
        return;
    }
    m.chargeAbility = 0; m.chargeFlashed = false;
    const bool explosion = a == AbilityExplosion || a == AbilityFireExplosion;
    // Vortices/clouds at the quarry and ground quakes need a footprint. A native jaw, wing,
    // charge, beam, weapon sweep or leaping smash is already communicated by its Alpha rig.
    if (!(a == AbilityQuake || a == AbilityWaterCloud || a == AbilityLava ||
          a == AbilityFireVortex || a == AbilityWaterVortex || a == AbilityFireSwirl ||
          a == AbilityWaterSwirl || explosion)) return;
    const int moment = strikeMoment(c, a);
    if (moment <= 0)
        return;
    const float s = strength(c, a);
    // a big special: a boss's area attack, or a heavy body's heavy one (2.2.222: the gate 2.2.21 dropped is back;
    // anyone else's quake, vortex or blast lands with its Alpha pose, the release flash and a puff)
    const bool footprint = bossLike(c) || (heavyBody(c) && s >= .8f);
    float r = 1.f, g = .3f, b = .12f;
    int stuff = Earth; // a quake breaks the ground
    if (a == AbilityFireSwirl || a == AbilityWaterSwirl || a == AbilityFireVortex || a == AbilityWaterVortex ||
        a == AbilityLava || a == AbilityWaterCloud || explosion) {
        elementOf(c, a, r, g, b);
        stuff = b > r ? Water : Fire;
    }
    if (t <= moment && t + ms > moment) {
        // The damage moment: the flash of its mark, and an impact sized to it (a stomp or quake shakes the ground).
        Pos centre;
        float radius;
        strikeArea(c, a, centre, radius);
        if (footprint)
            flash(out, Circle, centre, radius, 0.f, 0.f, r, g, b, k, stuff);
        const float weight = std::clamp(s * (.75f + .25f * (radius / 8.f)), 0.f, 1.f);
        impact(out, centre, (std::min)(radius, 12.f), footprint ? weight : (std::min)(weight, .24f));
        return;
    }
    if (!footprint)
        return;
    if (t >= moment) {
        // A pulsing area attack (a quake, a spin, a vortex) keeps its mark hot until the strike is over.
        if (pulsed(a) && t < c.anticipationTime(a) + c.strikeTime(a) && crossed(m.tellMs, ms, 150)) {
            Pos centre;
            float radius;
            strikeArea(c, a, centre, radius);
            mark(out, Circle, centre, radius, 1.f, 0.f, 0.f, r, g, b, k, stuff);
        }
        return;
    }
    // The mark shows for the last markWindow of the wind-up only (a reaction test at high level and difficulty).
    const int window = markWindow(c, moment);
    const int left = moment - t;
    if (left > window)
        return;
    const bool appears = start || left + ms > window;
    if (!appears && !crossed(m.tellMs, ms, 110))
        return;
    if (appears) {
        // A low rumble as the ground attack's mark appears.
        ServerUpdates::SoundPacket rumble;
        rumble.position = plasma::Vector<3, float>(e.position);
        rumble.sound = SoundSlamGround;
        rumble.pitch = .55f;
        rumble.volume = .35f + .3f * s;
        out->sounds.push_back(rumble);
    }
    Pos centre;
    float radius;
    strikeArea(c, a, centre, radius);
    mark(out, Circle, centre, radius, std::clamp(1.f - float(left) / float((std::max)(1, window)), 0.f, 1.f), 0.f, 0.f, r,
         g, b, k, stuff);
}

}
