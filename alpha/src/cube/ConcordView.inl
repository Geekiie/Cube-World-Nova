// 2.2.40 co-op concords: the clients' side (CoopConcord.h, notes2240/coop.md). Included in GameController.cpp
// inside namespace cube, after AbyssView.inl. The host sends one SigilPacket as a concord begins; every client in
// the host's particle reach lays the same pieces from that packet and its own clock: the flat glowing pieces of the
// telegraph decals (FoeTelegraphFx.h piece / arcAt / runAt) in the pair's colours, and a few rising motes. The
// damage, the sounds, the dust and the sparks are the host's own packets. Nothing flashes white, nothing stays
// behind, no rand().
namespace concord_view {
using Pos = plasma::Vector<3, Fixed>;
using Tone = plasma::Vector<4, float>;
struct Sigil {
    Pos at;
    int kind = 0;
    float yaw = 0.f, radius = 1.f, width = 1.f;
    Tone tone;
    ULONGLONG start = 0;
    int life = 0;
};
inline std::vector<Sigil> &sigils()
{
    static std::vector<Sigil> list;
    return list;
}
// The particle intake (GameController's frame): true when the packet was a sigil (taken or dropped).
inline bool receive(GameController &g, const ServerUpdates::ParticlePacket &p)
{
    if (p.type != concord::SigilPacket)
        return false;
    if (!g.m_player || p.count != 1)
        return true;
    const auto &a = p.acceleration;
    if (!std::isfinite(a[0]) || !std::isfinite(a[1]) || !std::isfinite(a[2]) || !std::isfinite(p.spread) ||
        !std::isfinite(p.size) || !(a[2] > .1f && a[2] < 12.f) || !(p.spread > 0.f && p.spread <= 4.f))
        return true;
    if (plasma::Vector<3, float>(p.position - g.m_player->m_entityData.position).squaredLength() > 140.f * 140.f)
        return true;
    auto &list = sigils();
    if (list.size() >= 12)
        list.erase(list.begin());
    Sigil s;
    s.at = p.position;
    s.kind = int(a[0] + .5f);
    s.yaw = a[1];
    s.radius = a[2];
    s.width = std::clamp(p.size, .3f, 6.f);
    s.tone = Tone(std::clamp(p.color[0], 0.f, 1.f), std::clamp(p.color[1], 0.f, 1.f), std::clamp(p.color[2], 0.f, 1.f),
                  std::clamp(p.color[3], 0.f, .9f));
    s.start = GetTickCount64();
    s.life = int(p.spread * 1000.f);
    list.push_back(s);
    return true;
}

inline float smooth(float t)
{
    t = std::clamp(t, 0.f, 1.f);
    return t * t * (3.f - 2.f * t);
}
inline tell::Brush brush(const Tone &tone, float alpha, float bright = 1.f)
{
    tell::Brush b;
    b.rgb = plasma::Vector<3, float>((std::min)(1.f, tone[0] * bright), (std::min)(1.f, tone[1] * bright),
                                     (std::min)(1.f, tone[2] * bright));
    b.alpha = std::clamp(alpha, 0.f, .8f);
    b.life = 95; // laid again every ~45 ms while the sigil lasts
    return b;
}
inline void mote(GameController &g, const Pos &at, const plasma::Vector<3, float> &velocity, const Tone &tone,
                 float size, int life)
{
    Particle m;
    m.type = ecology::Firefly;
    m.age = 0;
    m.position = m.startPosition = at;
    m.velocity = velocity;
    m.color = Tone(tone[0], tone[1], tone[2], .35f);
    m.size = size;
    m.lifetime = life;
    m.collidesWithBlocks = false;
    m.motionDisabled = 0;
    m.matrix.identity();
    g.m_particles.push_front(m);
}
// A cut in the air: a thin flat piece through `centre`, turned to yaw (degrees) and tilted by `tilt` (degrees)
// in its own upright plane.
inline void blade(GameController &g, const Pos &centre, float yaw, float tilt, float length, float width,
                  const tell::Brush &b)
{
    if (length < .05f)
        return;
    Particle p;
    p.type = tell::DecalPart;
    p.age = 0;
    p.lifetime = b.life;
    p.motionDisabled = 1;
    p.position = p.startPosition = centre;
    p.rotation = plasma::Vector<3, float>(0.f, 0.f, yaw);
    p.velocity = p.spin = plasma::Vector<3, float>(0.f, 0.f, 0.f);
    p.color = Tone(b.rgb[0], b.rgb[1], b.rgb[2], b.alpha);
    p.size = (std::max)(length, width);
    p.matrix.identity();
    p.matrix.rotateY(tilt);
    p.matrix.scale(length / p.size, width / p.size, width * .5f / p.size);
    g.m_particles.push_front(p);
}

inline void lay(GameController &g, const Sigil &s, int age)
{
    const float u = float(age) / float((std::max)(1, s.life));
    const float envelope = (std::min)(1.f, float(age) / 180.f) * (std::min)(1.f, float(s.life - age) / 300.f);
    const float turn = s.yaw * .0174533f;
    const Tone steel(.72f, .88f, 1.f, 1.f);
    switch (s.kind) {
    case concord::CircleOpen: {
        // The circle opens around the foe, turns slowly, and brightens at each of the host's four pulses.
        const float R = s.radius;
        float pulse = 0.f;
        for (int beat = 0; beat < 4; ++beat) {
            const float d = (float(age) - float(350 + 600 * beat)) / 130.f;
            pulse = (std::max)(pulse, std::exp(-d * d));
        }
        const float open = smooth(float(age) / 420.f);
        const float a0 = turn + float(age) * .00035f;
        tell::arcAt(g, s.at, R, a0, a0 + 6.2831853f * open, .17f + .06f * pulse,
                    brush(s.tone, (.50f + .25f * pulse) * envelope, 1.f + .2f * pulse), .5f, 64);
        tell::arcAt(g, s.at, R * .82f, a0, a0 + 6.2831853f * open, .07f, brush(s.tone, .38f * envelope), .45f, 56);
        if (open < .98f)
            break;
        // Eight runes between the rings, turning against them.
        for (int i = 0; i < 8; ++i) {
            const float a = turn - float(age) * .0006f + .7853982f * float(i);
            const Pos at = tell::offset(s.at, std::cos(a) * R * .91f, std::sin(a) * R * .91f);
            const float deg = a * 57.29578f;
            const tell::Brush b = brush(s.tone, (.55f + .2f * pulse) * envelope, 1.1f);
            tell::piece(g, at, deg + 90.f, .34f, .10f, .03f, b);
            tell::piece(g, at, deg, .10f, .26f, .03f, b);
        }
        // A star of two triangles, turning the other way.
        for (int t = 0; t < 2; ++t)
            for (int k = 0; k < 3; ++k) {
                const float r = R * .55f;
                const float a1 = turn + float(age) * .0004f + 3.1415927f * float(t) / 3.f * 1.f + 2.0943951f * float(k);
                const float a2 = a1 + 2.0943951f;
                const float mid = (a1 + a2) * .5f, half = (a2 - a1) * .5f;
                const float d = r * std::cos(half), length = 2.f * r * std::sin(half);
                tell::runAt(g, s.at, mid + 1.5707963f, -length * .5f, length * .5f, -d, .06f,
                            brush(s.tone, (.30f + .25f * pulse) * envelope), .45f, 16);
            }
        // Motes rising off the ring.
        const float a = turn + float(age) * .0071f;
        mote(g, tell::offset(s.at, std::cos(a) * R, std::sin(a) * R) + Pos(Fixed(0), Fixed(0), Fixed(.2f)),
             {0.f, 0.f, 1.4f + 1.2f * pulse}, s.tone, .14f, 900);
        break;
    }
    case concord::Launch: {
        // A column of light lifts the foe; a ring at its feet draws in.
        const float R = s.radius * (1.f - .6f * smooth(u));
        tell::arcAt(g, s.at, R, turn, turn + 6.2831853f, .15f, brush(s.tone, .55f * envelope), .45f, 40);
        for (int i = 0; i < 3; ++i) {
            const float a = turn + float(age) * .011f + 2.0943951f * float(i);
            const float r = .25f + .35f * s.width * .5f;
            mote(g, tell::offset(s.at, std::cos(a) * r, std::sin(a) * r) + Pos(Fixed(0), Fixed(0), Fixed(.3f)),
                 {0.f, 0.f, 10.f + 3.f * float(i)}, s.tone, .20f, 520);
        }
        break;
    }
    case concord::Slam: {
        // The ring rolls out from under the foe and thins as it goes.
        const float roll = smooth(u * 1.15f);
        const float r = s.radius * (.15f + .85f * roll);
        tell::arcAt(g, s.at, r, 0.f, 6.2831853f, .08f + .22f * (1.f - u), brush(s.tone, .70f * (1.f - u) * envelope), .5f, 72);
        if (r > 1.2f)
            tell::arcAt(g, s.at, r * .68f, 0.f, 6.2831853f, .07f, brush(s.tone, .35f * (1.f - u) * envelope), .5f, 48);
        break;
    }
    case concord::AirCatch: {
        const float r=.24f+.48f*smooth(u);
        const auto ink=brush(s.tone,.78f*(1.f-u),1.12f);
        for(int i=0;i<4;++i) {
            const float angle=turn+i*1.5707963f;
            const auto at=tell::offset(s.at,std::cos(angle)*r,std::sin(angle)*r);
            blade(g,at,angle*57.29578f,18.f,.44f*(1.f-u),.11f,ink);
        }
        break;
    }
    case concord::Cross: {
        // Two cuts sweep through the foe's chest, crossing; the second a beat behind the first.
        const float reach = s.radius * 2.f;
        const float across = s.yaw + 90.f;
        const float first = reach * smooth(float(age) / 110.f);
        const float second = reach * smooth(float(age - 60) / 110.f);
        const float fade = (std::min)(1.f, float(s.life - age) / 220.f);
        blade(g, s.at, across, 38.f, first, .16f, brush(s.tone, .75f * fade, 1.1f));
        blade(g, s.at, across, -38.f, second, .16f, brush(steel, .70f * fade));
        if (age < 140) {
            const float a = float(age) * .045f;
            mote(g, s.at, {std::cos(a) * 3.f, std::sin(a) * 3.f, 2.f}, s.tone, .12f, 420);
        }
        break;
    }
    case concord::Riposte: {
        // Sparks thrown out in a ring around the foe as the pair's turned blows meet.
        const float spread = smooth(u * 1.3f);
        const float r = s.radius * (.7f + .5f * spread);
        const float length = .12f + .40f * (1.f - u);
        for (int i = 0; i < 10; ++i) {
            const float a = turn + .6283185f * float(i);
            const Pos at = tell::offset(s.at, std::cos(a) * r, std::sin(a) * r);
            tell::piece(g, at, a * 57.29578f, length, .07f, .07f, brush(s.tone, .70f * (1.f - u)), false);
        }
        if (age < 120)
            for (int i = 0; i < 4; ++i) {
                const float a = turn + .7853982f + 1.5707963f * float(i);
                mote(g, s.at, {std::cos(a) * 4.f, std::sin(a) * 4.f, 1.5f}, steel, .13f, 380);
            }
        break;
    }
    default:
        break;
    }
}
// Once a frame (GameController, beside tell::frame): each live sigil is laid again about every 45 ms.
inline void frame(GameController &g)
{
    auto &list = sigils();
    if (list.empty())
        return;
    static ULONGLONG last = 0;
    const ULONGLONG now = GetTickCount64();
    if (now - last < 45)
        return;
    last = now;
    for (size_t i = 0; i < list.size();) {
        const int age = int(now - list[i].start);
        if (age >= list[i].life || !g.m_player) {
            list.erase(list.begin() + i);
            continue;
        }
        lay(g, list[i], age);
        ++i;
    }
}
} // namespace concord_view
