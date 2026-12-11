// Patch 732 (WindowPane.h): draws the lattice windows WindowPanes.inl found. Included by GameControllerRender.cpp
// inside namespace cube. One sprite for each column of an opening, in the manner of Alpha's window.cub (a 7 x 7
// frame of dark wood, 77 42 18, with a cross of glazing bars, 66 36 16): six voxels to the block, one voxel thick
// in the middle of the wall, a bar at every block's foot, the frame's own colour round the opening's edge. The
// columns of one opening join into one window; the models are built once for each height and edge and kept.
namespace window_frames {
constexpr int Fine = 6;            // voxels to the block
constexpr float Far = 120.f;       // beyond this a frame is not drawn

inline Sprite *model(IDirect3DDevice9 *device, int height, int axis, bool leftEdge, bool rightEdge) {
    static std::map<int, std::unique_ptr<Sprite>> kept;
    const int key = height * 8 + axis * 4 + (leftEdge ? 2 : 0) + (rightEdge ? 1 : 0);
    auto found = kept.find(key);
    if (found != kept.end()) return found->second.get();
    using Color = plasma::Vector<3, unsigned char>;
    const Color frame(77, 42, 18), bar(66, 36, 16);
    auto sprite = std::make_unique<Sprite>(device, false);
    const int tall = Fine * height;
    if (axis) sprite->resize(1, Fine, tall); else sprite->resize(Fine, 1, tall);
    for (int a = 0; a < Fine; ++a) for (int z = 0; z < tall; ++z) {
        const bool left = a == 0, right = rightEdge && a == Fine - 1, foot = z % Fine == 0, head = z == tall - 1;
        if (!left && !right && !foot && !head) continue;
        const bool edge = (left && leftEdge) || right || z == 0 || head;
        (axis ? sprite->voxel(0, a, z) : sprite->voxel(a, 0, z)) = edge ? frame : bar;
    }
    sprite->updateMesh();
    return kept.emplace(key, std::move(sprite)).first->second.get();
}

inline void draw(GameController &g, Zone &zone, float fadeStart, float fadeEnd, const plasma::Matrix<float> &view,
                 const plasma::Matrix<float> &projection, const plasma::Vector<4, float> &tint) {
    if (zone.m_windowFrames.empty()) return;
    const float reach = (std::min)(fadeEnd, Far), start = (std::min)(fadeStart, reach * .9f);
    const int cx = int(g.m_cameraPosition[0]), cy = int(g.m_cameraPosition[1]), span = int(reach) + 1;   // not "near": windows.h makes that an empty macro
    const float voxel = 1.f / float(Fine), inset = .5f - .5f * voxel;
    for (const auto &f : zone.m_windowFrames) {
        if (std::abs(f.x - cx) > span || std::abs(f.y - cy) > span) continue;
        const plasma::Vector<3, Fixed> middle{Fixed(f.x) + .5f, Fixed(f.y) + .5f, Fixed(f.z) + .5f * float(f.height)};
        if (!g.isSphereVisible(middle, .5f * float(f.height) + .8f, reach)) continue;
        // Broken out since (a block edit took the cell): nothing to draw.
        if (!window_panes::pane(g.m_world.getBlock(f.x, f.y, f.z, &zone))) continue;
        const int lx = f.axis ? 0 : 1, ly = f.axis ? 1 : 0, mid = f.z + f.height / 2;
        const bool leftEdge = !window_panes::pane(g.m_world.getBlock(f.x - lx, f.y - ly, mid, nullptr));
        const bool rightEdge = !window_panes::pane(g.m_world.getBlock(f.x + lx, f.y + ly, mid, nullptr));
        Sprite *sprite = model(g.m_device, f.height, f.axis, leftEdge, rightEdge);
        if (!sprite) continue;
        const float distanceSquared = plasma::Vector<3, float>(middle - g.m_cameraPosition).squaredLength();
        const int light = g.m_world.cubeLight(f.x, f.y, mid, nullptr, 0);
        plasma::Matrix<float> pose;
        pose.identity();
        pose.translate(float(g.m_drawOriginX + Fixed(f.x)) + (f.axis ? inset : 0.f),
                       float(g.m_drawOriginY + Fixed(f.y)) + (f.axis ? 0.f : inset), float(f.z));
        pose.scale(voxel, voxel, voxel);
        g.m_shader->setAlpha(distanceSquared > start * start ? (std::max)(0.f, 1.f - (std::sqrt(distanceSquared) - start) / (reach - start)) : 1.f);
        g.m_shader->setMaterialColor({tint[0], tint[1], tint[2], float((std::max)(70, light)) / 255.f * tint[3]});
        g.m_shader->setMatrices(pose, view, projection);
        sprite->draw();
    }
}
}
