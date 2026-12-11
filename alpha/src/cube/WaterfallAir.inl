// Great falls on the client (2.2.9): spray and mist rising from the plunge pool and the roar
// of the water, for the site of the 2048-block cell the camera is in or one beside it
// (Waterfalls.h). Included by GameControllerRender.cpp inside namespace cube.
// Cost: the sites of the 3 x 3 cells around the camera are read from the shared site cache
// (Waterfalls.h; 2.2.17: the zone thread evaluates any the frame lacks); per frame it is a
// distance test and, near a site, a few particles.
namespace waterfall_air {
inline void tick(GameController &g)
{
    World &w = g.m_world;
    if (!wollay::falls::active(w)) return;
    const int px = int(g.m_cameraPosition[0]), py = int(g.m_cameraPosition[1]);
    if (px < 0 || py < 0) return;
    static int cellX = -1, cellY = -1;
    static unsigned seed = 0;
    static wollay::falls::Site sites[9];
    static bool missing = false;
    static int lastLook = 0;
    const int cx = px / wollay::falls::Cell, cy = py / wollay::falls::Cell;
    // 2.2.17 (freezes): the frame never evaluates a site. It reads the shared cache (filled by zone
    // generation) and asks the zone thread for the cells it lacks, looking again twice a second.
    const bool moved = cx != cellX || cy != cellY || seed != unsigned(w.m_generationSeed);
    if (moved || (missing && unsigned(w.getClock() - lastLook) > 500u)) {
        missing = false;
        lastLook = w.getClock();
        for (int i = 0; i < 9; ++i) {
            const int sx = cx + i % 3 - 1, sy = cy + i / 3 - 1;
            if (wollay::falls::known(w, sx, sy, sites[i])) continue;
            sites[i] = {};
            missing = true;
            wollay::falls::request(sx, sy);
        }
        cellX = cx; cellY = cy; seed = unsigned(w.m_generationSeed);
    }
    using Clock = std::chrono::steady_clock;
    static Clock::time_point lastSpray{};
    const auto now = Clock::now();
    const bool spray = now - lastSpray > std::chrono::milliseconds(60);
    if (!spray) return;
    if (spray) lastSpray = now;
    for (const auto &s : sites) {
        if (!s.valid) continue;
        if (s.cascade) {
            // 2.2.222e: a great cascade churns white all down its breadth: spray off random points
            // of the slope (a terrace's lip, or anywhere on a slant), thrown downhill.
            const float mx = float(s.x) - s.du * float(s.length) * .5f, my = float(s.y) - s.dv * float(s.length) * .5f;
            const float cdx = mx - float(g.m_cameraPosition[0]), cdy = my - float(g.m_cameraPosition[1]);
            if (cdx * cdx + cdy * cdy > 420.f * 420.f) continue;
            for (int n = 0; n < 6; ++n) {
                float u = -float(rand() % (std::max)(1, s.length));
                if (s.terraced) u = -float(s.stepLength) * std::ceil(-u / float(s.stepLength)) + .5f;
                const float half = wollay::falls::cascadeHalfWidth(s, u);
                const float v = (float(rand()) / float(RAND_MAX) * 2.f - 1.f) * half;
                const float z = float(wollay::falls::cascadeSurface(s, u, v)) + 1.f;
                Particle m;
                m.type = ParticleLitCube;
                m.position = plasma::Vector<3, Fixed>(Fixed(float(s.x) + .5f + s.du * u - s.dv * v),
                                                      Fixed(float(s.y) + .5f + s.dv * u + s.du * v), Fixed(z));
                m.velocity = plasma::Vector<3, float>(-s.du * 4.f, -s.dv * 4.f, 2.f + float(rand() % 20) * .1f);
                m.spin = plasma::Vector<3, float>(0.f, 0.f, 0.f);
                m.color = plasma::Vector<4, float>(.95f, .97f, 1.f, .75f);
                m.size = .4f + float(rand() % 5) * .1f;
                m.lifetime = 600 + rand() % 500;
                m.collidesWithBlocks = false;
                g.m_particles.push_front(m);
            }
            continue;
        }
        // The plunge: just off the lip on the low side.
        const float fx = float(s.x) - s.du * 3.f, fy = float(s.y) - s.dv * 3.f;
        const float dx = fx - float(g.m_cameraPosition[0]), dy = fy - float(g.m_cameraPosition[1]);
        const float d = std::sqrt(dx * dx + dy * dy);
        if (d > 700.f) continue;
        if (spray && d < 360.f) {
            const int count = d < 120.f ? 4 : 2;
            for (int n = 0; n < count; ++n) {
                Particle p;
                p.type = ParticleLitCube;
                const float a = float(rand()) / float(RAND_MAX) * 6.2832f, r = float(rand()) / float(RAND_MAX) * float(6 + s.width);
                p.position = plasma::Vector<3, Fixed>(Fixed(fx + std::cos(a) * r), Fixed(fy + std::sin(a) * r),
                                                      Fixed(float(s.low) + 1.f + float(rand() % 4)));
                p.velocity = plasma::Vector<3, float>(std::cos(a) * 1.6f, std::sin(a) * 1.6f, 3.f + float(rand() % 40) * .1f);
                p.spin = plasma::Vector<3, float>(0.f, 0.f, 0.f);
                const float white = .86f + float(rand() % 10) * .012f;
                p.color = plasma::Vector<4, float>(white, white, 1.f, .55f);
                p.size = .5f + float(rand() % 6) * .12f;
                p.lifetime = 1600 + rand() % 900;
                p.collidesWithBlocks = false;
                g.m_particles.push_front(p);
            }
            // 2.2.222d (the player: "big brown blocks spawning in the middle of it randomly and falling"):
            // the mist was drawn inside the water of the sheet, where a lit cube shows dark. White
            // foam now runs down the open face of the sheet, outside the water, and ends at the pool.
            for (int n = 0; n < 2 + s.width / 5; ++n) {
                Particle m;
                m.type = ParticleLitCube;
                const float across = (float(rand()) / float(RAND_MAX) - .5f) * 2.f * float((std::max)(4, s.width));
                const float z = float(s.low) + 2.f + float(rand() % (std::max)(1, s.top - s.low - 2));
                m.position = plasma::Vector<3, Fixed>(Fixed(float(s.x) + .5f - s.du * 3.3f - s.dv * across),
                                                      Fixed(float(s.y) + .5f - s.dv * 3.3f + s.du * across), Fixed(z));
                m.velocity = plasma::Vector<3, float>(-s.du * .4f, -s.dv * .4f, -14.f);
                m.spin = plasma::Vector<3, float>(0.f, 0.f, 0.f);
                m.color = plasma::Vector<4, float>(.95f, .97f, 1.f, .7f);
                m.size = .35f + float(rand() % 4) * .08f;
                m.lifetime = (std::max)(150, int((z - float(s.low) - 1.f) / 14.f * 1000.f));
                m.collidesWithBlocks = false;
                g.m_particles.push_front(m);
            }
        }

    }
}
}
