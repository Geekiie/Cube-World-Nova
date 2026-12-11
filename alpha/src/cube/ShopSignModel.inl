// 2.2.9: a counter's hanging, lettered trade board (ShopWares.h signs), included by
// GameControllerRender.cpp after RoadSignModel.inl (whose 3 x 5 letter hand it shares). The board
// hangs from its bracket square to the facade: cream letters with a dark outline on a stained
// plank, on both faces, sized so a word reads from down the street. One model per trade is built
// on first sight and kept; drawing it is one sprite per sign within the zone's display range.
namespace shopsign_model {
constexpr int LineHeight = 7, Margin = 3;

inline std::unique_ptr<Sprite> build(IDirect3DDevice9 *device, int trade) {
    using Color = plasma::Vector<3, unsigned char>;
    const wchar_t *lines[2] = {nullptr, nullptr};
    const int count = wollay::signs::lines(trade, lines[0], lines[1]);
    if (!count) return nullptr;
    int longest = 1;
    for (int i = 0; i < count; ++i) longest = (std::max)(longest, int(std::wcslen(lines[i])) * 4 - 1);
    const int length = longest + 2 * Margin, height = count * LineHeight + 4;
    auto sprite = std::make_unique<Sprite>(device, false);
    sprite->resize(length, 2, height);
    const Color plank(84, 58, 36), rim(58, 40, 25), paint(238, 222, 176), outline(26, 18, 11);
    for (int x = 0; x < length; ++x) for (int z = 0; z < height; ++z) {
        const bool edge = x == 0 || x == length - 1 || z == 0 || z == height - 1;
        for (int y = 0; y < 2; ++y) sprite->voxel(x, y, z) = edge ? rim : plank;
    }
    // Two oak rings at the top where the chains meet the bracket.
    auto letter = [&](int face, int u, int z, const Color &c) {
        if (u < 1 || u >= length - 1 || z < 1 || z >= height - 1) return;
        sprite->voxel(face == 0 ? u : length - 1 - u, face, z) = c;
    };
    for (int face = 0; face < 2; ++face)
        for (int i = 0; i < count; ++i) {
            const int width = int(std::wcslen(lines[i])) * 4 - 1;
            const int left = (length - width) / 2, top = height - 3 - i * LineHeight;
            // Outline first, then the letters over it.
            for (int pass = 0; pass < 2; ++pass)
                for (size_t k = 0; lines[i][k]; ++k) {
                    const unsigned bits = roadsign_model::glyph(lines[i][k]);
                    for (int row = 0; row < 5; ++row) for (int col = 0; col < 3; ++col) {
                        if (!(bits & (1u << (14 - row * 3 - col)))) continue;
                        const int u = left + int(k) * 4 + col, z = top - row;
                        if (pass == 0) {
                            for (int du = -1; du <= 1; ++du) for (int dz = -1; dz <= 1; ++dz) letter(face, u + du, z + dz, outline);
                        } else letter(face, u, z, paint);
                    }
                }
        }
    sprite->updateMesh();
    return sprite;
}

inline std::map<int, std::unique_ptr<Sprite>> &models() {
    static std::map<int, std::unique_ptr<Sprite>> all;
    return all;
}

// Draws the board if the display is a trade sign; false for any other display.
inline bool draw(GameController &g, const Zone::ObjectState &e, float distanceSquared, float fadeEnd, float fadeStart,
                 const plasma::Matrix<float> &view, const plasma::Matrix<float> &projection, const plasma::Vector<4, float> &tint) {
    if (!wollay::signs::is(e.unused38)) return false;
    const int trade = wollay::signs::trade(e.unused38);
    if (e.unused38 == wollay::signs::Scarecrow) {
        // 2.2.11: Alpha's own scarecrow model, standing upright, e.size[0] blocks tall.
        Sprite *model = g.m_world.m_spriteManager.sprite(SpriteScarecrow);
        if (!model || model->sizeZ() <= 0) return true;
        const float fit = (e.size[0] > 0.f ? e.size[0] : 2.6f) / float(model->sizeZ());
        const int light = g.m_world.cubeLight(int(e.position[0]), int(e.position[1]), int(e.position[2]) + 1, nullptr, 0);
        plasma::Matrix<float> pose;
        pose.identity();
        pose.translate(float(g.m_drawOriginX + e.position[0]), float(g.m_drawOriginY + e.position[1]), float(e.position[2]));
        pose.rotateZ(float(e.rotation * 90));
        pose.scale(fit, fit, fit);
        pose.translate(-model->sizeX() * .5f, -model->sizeY() * .5f, 0.f);
        g.m_shader->setAlpha(distanceSquared > fadeStart * fadeStart ? 1.f - (std::sqrt(distanceSquared) - fadeStart) / (fadeEnd - fadeStart) : 1.f);
        g.m_shader->setMaterialColor({tint[0], tint[1], tint[2], (std::max)(90, light) / 255.f * tint[3]});
        g.m_shader->setMatrices(pose, view, projection);
        model->draw();
        return true;
    }
    auto &cache = models();
    auto found = cache.find(trade);
    if (found == cache.end()) found = cache.emplace(trade, build(g.m_device, trade)).first;
    Sprite *board = found->second.get();
    if (!board || board->sizeX() <= 0) return true;
    const float length = float(board->sizeX()), height = float(board->sizeZ());
    // About 3.4 blocks long at most, letters about two thirds of a block tall.
    // 2.2.11: size[2], when set, is the longest the board may be (a ward bracket or a room's door
    // plaque, which is smaller: its number about half a block tall).
    const float longest = e.size[2] > 0.f ? e.size[2] : 3.4f;
    const float voxel = (std::min)(wollay::signs::plaque(trade) ? 1.f / 14.f : 1.f / 9.f, longest / length);
    const float degrees = std::atan2(e.size[1], e.size[0]) * 57.29578f * roadsign_model::turnSense();
    const int light = g.m_world.cubeLight(int(e.position[0]), int(e.position[1]), int(e.position[2]) - 1, nullptr, 0);
    plasma::Matrix<float> pose;
    pose.identity();
    pose.translate(float(g.m_drawOriginX + e.position[0]), float(g.m_drawOriginY + e.position[1]), float(e.position[2]) - .15f);
    pose.rotateZ(degrees);
    pose.scale(voxel, voxel, voxel);
    pose.translate(-length * .5f, -1.f, -height);
    g.m_shader->setAlpha(distanceSquared > fadeStart * fadeStart ? 1.f - (std::sqrt(distanceSquared) - fadeStart) / (fadeEnd - fadeStart) : 1.f);
    g.m_shader->setMaterialColor({tint[0], tint[1], tint[2], (std::max)(90, light) / 255.f * tint[3]});
    g.m_shader->setMatrices(pose, view, projection);
    board->draw();
    return true;
}
}
