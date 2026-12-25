// The cart-road signpost as a prop (revision 7 worlds), included by GameControllerRender.cpp
// inside namespace cube. generateZone only chooses the spot (RoadSignPlanting.inl); the client
// builds a small voxel model per post on first sight: a post a little taller than a traveler
// (14 voxels a block) and one painted board per destination, turned to point along the road,
// with the town's name and its distance lettered on both faces in a 3 x 5 pixel hand so the
// sign reads from either side. Models are built at most one per frame for posts within 64
// blocks and dropped when far; drawing walks only the posts of the 3 x 3 zones around the camera.
namespace roadsign_model {
// Included inside an unnamed namespace: take the shared record types by name.
using ::cube::roadsign::Arm;
using ::cube::roadsign::Post;
using ::cube::roadsign::MaximumArms;
using ::cube::roadsign::Revision;
using ::cube::roadsign::blocks;

constexpr float Voxel = 1.f / 14.f; // blocks per model voxel
constexpr int PostHeight = 38, PostWidth = 3, BoardHeight = 7, BoardStep = 9, BoardTop = 36;

// 3 x 5 glyphs, rows top first, bit 14 = top-left.
inline unsigned glyph(wchar_t c) {
    static const unsigned letters[26] = {
        0x2BED, 0x6BAE, 0x3923, 0x6B6E, 0x79A7, 0x79A4, 0x396B, 0x5BED, 0x7497, 0x126A, 0x5BAD, 0x4927, 0x5FED,
        0x6B6D, 0x2B6A, 0x6BA4, 0x2B73, 0x6BAD, 0x388E, 0x7492, 0x5B6F, 0x5B6A, 0x5BFD, 0x5AAD, 0x5A92, 0x72A7};
    static const unsigned digits[10] = {0x7B6F, 0x2C97, 0x62A7, 0x628E, 0x5BC9, 0x798E, 0x39EF, 0x7292, 0x7BEF, 0x7BCE};
    if (c >= L'a' && c <= L'z') c = wchar_t(c - L'a' + L'A');
    if (c >= L'A' && c <= L'Z') return letters[c - L'A'];
    if (c >= L'0' && c <= L'9') return digits[c - L'0'];
    if (c == L',') return 0x0014;
    if (c == L'.') return 0x0002;
    if (c == L'-') return 0x01C0;
    if (c == L'\'') return 0x2400;
    return 0;
}

inline std::wstring armText(World &w, const Arm &arm) {
    std::wstring name = w.randomName(arm.seed, -1);
    std::wstring out;
    for (wchar_t c : name) {
        if (out.size() >= 12) break;
        if (glyph(c) || c == L' ') out += c;
    }
    return out + L" " + blocks(arm.distance);
}

struct Model {
    int x = 0, y = 0, z = 0;
    std::unique_ptr<Sprite> post;
    std::unique_ptr<Sprite> swallow;
    float bearing = 0;
    std::unique_ptr<Sprite> pennant;
    float direction = 0;
    int cap = PostHeight;
    std::unique_ptr<Sprite> boards[MaximumArms];
    float dx[MaximumArms] = {}, dy[MaximumArms] = {};
    int count = 0;
};

inline std::unique_ptr<Sprite> board(IDirect3DDevice9 *device, const std::wstring &text, unsigned grain, bool guild = false) {
    using Color = plasma::Vector<3, unsigned char>;
    const int textWidth = (std::max)(1, int(text.size()) * 4 - 1);
    const int length = 2 + textWidth + 2 + 3; // margin, letters, margin, pointed end
    auto sprite = std::make_unique<Sprite>(device, false);
    sprite->resize(length, 2, BoardHeight);
    const int tone = int(grain % 9) - 4;
    for (int x = 0; x < length; ++x) for (int z = 0; z < BoardHeight; ++z) {
        // The last three columns narrow to a point.
        const int fromTip = length - 1 - x;
        if (fromTip < 3 && std::abs(z - BoardHeight / 2) > fromTip) continue;
        const int streak = int((grain >> ((x * 3 + z) % 24)) & 3);
        // 2.2.9: a guild fingerpost's arm is painted guild blue (TownGuildHall.cpp plantGuildPosts).
        const Color wood = guild ? Color(48 + tone + streak * 2, 82 + tone + streak * 2, 146 + streak * 3)
                                 : Color(152 + tone + streak * 3, 114 + tone + streak * 2, 70 + streak);
        for (int y = 0; y < 2; ++y) sprite->voxel(x, y, z) = wood;
    }
    // Lettering: the front face (y = 0) reads with x, the back face (y = 1) against it.
    const Color paint = guild ? Color(236, 214, 150) : Color(46, 32, 22);
    for (size_t i = 0; i < text.size(); ++i) {
        const unsigned bits = glyph(text[i]);
        for (int row = 0; row < 5; ++row) for (int col = 0; col < 3; ++col) {
            if (!(bits & (1u << (14 - row * 3 - col)))) continue;
            const int u = 2 + int(i) * 4 + col, z = BoardHeight - 2 - row;
            sprite->voxel(u, 0, z) = paint;
            sprite->voxel(length - 4 - u, 1, z) = paint; // mirrored, ending before the point
        }
    }
    sprite->updateMesh();
    return sprite;
}

// The pin and the bird turn together. The forked tail trails behind -X.
inline std::unique_ptr<Sprite> swallow(IDirect3DDevice9 *device) {
    using Color = plasma::Vector<3, unsigned char>;
    const Color brass(182, 128, 56), polish(237, 192, 93), dark(96, 66, 39), green(74, 127, 113);
    auto bird = std::make_unique<Sprite>(device, false);
    bird->resize(17, 11, 9);
    for (int z = 0; z <= 3; ++z) bird->voxel(8, 5, z) = dark;
    for (int y = 4; y <= 6; ++y) for (int x = 7; x <= 9; ++x)
        bird->voxel(x, y, 0) = brass;
    for (int x = 4; x <= 13; ++x) {
        const int width = x < 6 ? 0 : 1;
        for (int y = 5-width; y <= 5+width; ++y) {
            bird->voxel(x, y, 4) = brass;
            if (width) bird->voxel(x, y, 5) = y == 5 ? polish : brass;
            if (x >= 11) bird->voxel(x, y, 6) = brass;
        }
    }
    for (int side : {-1, 1}) {
        for (int x = 0; x <= 6; ++x) {
            const int y = 5 + side * (1 + (6-x)/3);
            bird->voxel(x, y, 4) = x ? brass : polish;
            if (x % 3 == 0) bird->voxel(x, y-side, 4) = brass;
        }
        for (int i = 1; i <= 5; ++i) {
            const int y = 5 + side*i;
            for (int x = 6-i; x <= 12-2*i; ++x) {
                bird->voxel(x, y, 4+i/2) = x == 12-2*i ? polish : green;
                if (i % 2 == 0) bird->voxel(x, y, 3+i/2) = brass;
            }
        }
        bird->voxel(13, 5+side, 6) = dark;
        // A stamped three-point crown below the wing.
        for (int x = 9; x <= 13; ++x) {
            bird->voxel(x, 5+side, 3) = dark;
            bird->voxel(x, 5+side, 4) = x%2 ? polish : dark;
        }
    }
    for (int x = 11; x <= 14; ++x) bird->voxel(x, 5, 7) = polish;
    for (int x = 14; x <= 16; ++x) bird->voxel(x, 5, 6) = polish;
    bird->updateMesh();
    return bird;
}

// A short iron stay holds the silk taut over the town arms, keeping
// their lettering and the sightline of the carter below clear.
inline std::unique_ptr<Sprite> pennant(IDirect3DDevice9 *device) {
    using Color = plasma::Vector<3, unsigned char>;
    auto flag = std::make_unique<Sprite>(device, false);
    flag->resize(17, 2, 7);
    for (int y = 0; y < 2; ++y) for (int z = 0; z < 7; ++z) {
        const int side = std::abs(z - 3);
        for (int x = 0; x < 17 - side*3; ++x) {
            const bool diamond = std::abs(x - 5) + side == 2;
            flag->voxel(x, y, z) = x == 0 ? Color(95, 76, 59) :
                diamond ? Color(244, 210, 140) : z == 0 || z == 6 ? Color(135, 40, 28) :
                Color(185 + x%4*4, 61 + y*6, 44);
        }
    }
    flag->updateMesh();
    return flag;
}

inline std::unique_ptr<Model> build(World &w, IDirect3DDevice9 *device, const Post &p) {
    using Color = plasma::Vector<3, unsigned char>;
    auto model = std::make_unique<Model>();
    model->x = p.x; model->y = p.y; model->z = p.z; model->count = p.count;
    const unsigned grain = wollay::landHash(unsigned(w.m_generationSeed) ^ 0x5349474eu, p.x, p.y);
    const auto nearby = ::cube::roadsign::landmark(w, p);
    if (nearby.site >= 0) {
        model->pennant = pennant(device);
        model->direction = nearby.angle;
        model->cap += BoardStep;
    }
    model->post = std::make_unique<Sprite>(device, false);
    model->post->resize(PostWidth + 2, PostWidth + 2, model->cap + 2);
    for (int z = 0; z < model->cap; ++z) for (int x = 1; x <= PostWidth; ++x) for (int y = 1; y <= PostWidth; ++y)
        model->post->voxel(x, y, z) = Color(92 + (z / 5 % 2) * 6, 66 + (z / 7 % 2) * 4, 40);
    for (int x = 0; x < PostWidth + 2; ++x) for (int y = 0; y < PostWidth + 2; ++y)
        for (int z = model->cap; z < model->cap + 2; ++z) model->post->voxel(x, y, z) = Color(72, 52, 33);
    model->post->updateMesh();
    if (!p.guild && crown_trail::marked(unsigned(w.m_generationSeed), p.x, p.y)) {
        model->swallow = swallow(device);
        model->bearing = float(crown_trail::heading(p.x, p.y));
    }
    for (int i = 0; i < p.count && i < MaximumArms; ++i) {
        model->boards[i] = p.guild ? board(device, L"GUILD " + blocks(p.arms[i].distance), grain * 2654435761u + unsigned(i), true)
                                   : board(device, armText(w, p.arms[i]), grain * 2654435761u + unsigned(i));
        model->dx[i] = p.arms[i].dx; model->dy[i] = p.arms[i].dy;
    }
    return model;
}

inline std::map<std::pair<int, int>, std::unique_ptr<Model>> &models() {
    static std::map<std::pair<int, int>, std::unique_ptr<Model>> all;
    return all;
}

// plasma's rotateZ sense, measured once: +1 when rotateZ(90) takes +x to +y.
inline float turnSense() {
    static const float sense = [] {
        plasma::Matrix<float> m;
        m.identity();
        m.rotateZ(90.f);
        return (m * plasma::Vector<3, float>(1.f, 0.f, 0.f))[1] >= 0.f ? 1.f : -1.f;
    }();
    return sense;
}

inline void draw(GameController &g, const plasma::Matrix<float> &view, const plasma::Matrix<float> &projection,
                 const plasma::Vector<4, float> &tint) {
    World &w = g.m_world;
    auto &cache = models();
    if (!w.m_livingGeography || w.m_marketTerritories < Revision || !g.m_player) {
        cache.clear();
        return;
    }
    static int seed = 0;
    static std::string name;
    static unsigned revision = 0;
    const unsigned current = frontier::epoch();
    if (seed != w.m_generationSeed || name != w.getName() || revision != current) {
        cache.clear(); seed = w.m_generationSeed; name = w.getName(); revision = current;
    }
    const auto &eye = g.m_cameraPosition;
    const int cx = int(eye[0]) / 256, cy = int(eye[1]) / 256;
    bool built = false;
    for (int i = -1; i <= 1; ++i) for (int j = -1; j <= 1; ++j) {
        Zone *zone = w.zone(cx + i, cy + j);
        if (!zone) continue;
        for (const auto &post : zone->m_roadSigns) {
            const float dx = float(post.x) + .5f - float(eye[0]), dy = float(post.y) + .5f - float(eye[1]);
            const float d2 = dx * dx + dy * dy;
            if (d2 > 64.f * 64.f) continue;
            auto found = cache.find({post.x, post.y});
            if (found == cache.end() || found->second->z != post.z) {
                if (built) continue;
                built = true;
                cache[{post.x, post.y}] = build(w, g.m_device, post);
                found = cache.find({post.x, post.y});
            }
            const Model &m = *found->second;
            const float light = w.cubeLight(post.x, post.y, post.z + 2, nullptr, 0) / 255.f;
            g.m_shader->setAlpha(1.f);
            g.m_shader->setMaterialColor({tint[0], tint[1], tint[2], light * tint[3]});
            const float baseX = float(g.m_drawOriginX + Fixed(post.x)) + .5f, baseY = float(g.m_drawOriginY + Fixed(post.y)) + .5f;
            const float baseZ = float(post.z + 1);
            plasma::Matrix<float> pose;
            pose.identity();
            pose.translate(baseX, baseY, baseZ);
            pose.scale(Voxel, Voxel, Voxel);
            pose.translate(-(PostWidth + 2) * .5f, -(PostWidth + 2) * .5f, 0.f);
            g.m_shader->setMatrices(pose, view, projection);
            m.post->draw();
            if (m.pennant) {
                plasma::Matrix<float> flag;
                flag.identity();
                flag.translate(baseX, baseY, baseZ);
                flag.rotateZ(m.direction * 57.29578f * turnSense());
                flag.scale(Voxel, Voxel, Voxel);
                flag.translate(PostWidth * .5f, -1.f, float(PostHeight));
                g.m_shader->setMatrices(flag, view, projection);
                m.pennant->draw();
            }
            if (m.swallow) {
                plasma::Matrix<float> vane;
                vane.identity();
                vane.translate(baseX, baseY, baseZ);
                vane.rotateZ(m.bearing * 57.29578f * turnSense());
                vane.scale(Voxel, Voxel, Voxel);
                vane.translate(-8.5f, -5.5f, float(m.cap + 2));
                g.m_shader->setMatrices(vane, view, projection);
                m.swallow->draw();
            }
            for (int a = 0; a < m.count; ++a) {
                if (!m.boards[a]) continue;
                const float degrees = std::atan2(m.dy[a], m.dx[a]) * 57.29578f * turnSense();
                plasma::Matrix<float> arm;
                arm.identity();
                arm.translate(baseX, baseY, baseZ);
                arm.rotateZ(degrees);
                arm.scale(Voxel, Voxel, Voxel);
                arm.translate(PostWidth * .5f, -1.f, float(BoardTop - BoardHeight - a * BoardStep));
                g.m_shader->setMatrices(arm, view, projection);
                m.boards[a]->draw();
            }
        }
    }
    // Forget models of posts left far behind.
    if (cache.size() > 24)
        for (auto it = cache.begin(); it != cache.end();) {
            const float dx = float(it->first.first) - float(eye[0]), dy = float(it->first.second) - float(eye[1]);
            if (dx * dx + dy * dy > 160.f * 160.f) it = cache.erase(it); else ++it;
        }
    g.m_shader->setMaterialColor({1.f, 1.f, 1.f, 1.f});
}
}
