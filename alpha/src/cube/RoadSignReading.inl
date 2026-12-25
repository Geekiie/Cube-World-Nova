// Reading a cart-road signpost (RoadSignPlanting.inl plants them), included by
// GameController.cpp inside namespace cube. The traveler stands within a few blocks of the
// post and looks toward it; R shows its arms in a speech bubble at the post.
namespace roadsign {

// The post being read and how long its bubble is held (GameController::update).
struct Reading {
    bool active = false;
    int x = 0, y = 0, z = 0;
    std::wstring text;
    unsigned long long until = 0;
};

// The standing post the traveler is at and facing, or null. Looks only at the posts of the
// traveler's zone and of a neighbour when within a few blocks of its edge.
inline const Post *facing(World &w, const plasma::Vector<3, Fixed> &at, const plasma::Vector<3, float> &look)
{
    constexpr float Reach = 4.5f;
    const int x = int(at[0]), y = int(at[1]);
    const int zx = x / 256, zy = y / 256;
    const Post *best = nullptr;
    float bestDistance = Reach * Reach;
    for (int i = -1; i <= 1; ++i) for (int j = -1; j <= 1; ++j) {
        if ((i < 0 && x % 256 > 8) || (i > 0 && x % 256 < 247) || (j < 0 && y % 256 > 8) || (j > 0 && y % 256 < 247))
            continue;
        Zone *zone = w.zone(zx + i, zy + j);
        if (!zone) continue;
        for (const auto &post : zone->m_roadSigns) {
            if (post.guild) continue; // read through its GuildPost object (GuildBoardView.inl)
            const float dx = float(post.x) + .5f - float(at[0]), dy = float(post.y) + .5f - float(at[1]);
            const float dz = float(post.z) + 3.f - float(at[2]);
            const float d2 = dx * dx + dy * dy;
            if (d2 > bestDistance || std::abs(dz) > 5.f) continue;
            if (d2 > 4.f) {
                const float flat = std::sqrt(look[0] * look[0] + look[1] * look[1]);
                if (flat < .05f || (look[0] * dx + look[1] * dy) / (flat * std::sqrt(d2)) < .4f) continue;
            }
            best = &post;
            bestDistance = d2;
        }
    }
    return best;
}

// One sentence per arm, top arm first: "Thekor Village, 2,340 blocks northeast."
inline std::wstring words(World &w, const Post &post)
{
    static const wchar_t *const compass[] = {L"south", L"southeast", L"east", L"northeast",
                                             L"north", L"northwest", L"west", L"southwest"};
    std::wstring text;
    for (int i = 0; i < post.count && i < MaximumArms; ++i) {
        const auto &arm = post.arms[i];
        Region::Record *record = w.getRecord(arm.recordX, arm.recordY);
        std::wstring name = record && record->kind == Region::Record::SceneryCity
                                ? w.m_speech.regionName(&w, record)
                                : w.randomName(arm.seed, -1);
        if (name.empty()) name = L"A town";
        if (!text.empty()) text += L" ";
        text += name + L", " + blocks(arm.distance) + L" blocks " + compass[arm.direction & 7] + L".";
    }
    const Landmark nearby = landmark(w, post);
    if (nearby.site >= 0) {
        if (!text.empty()) text += L" ";
        text += L"Red pennant for " + nearby.name() + L", about " + blocks(nearby.distance) +
                L" blocks " + compass[nearby.compass] + L".";
    }
    if (!post.guild && crown_trail::marked(unsigned(w.m_generationSeed), post.x, post.y))
        text += crown_trail::inscription(post.x, post.y, w.m_time / World::MillisecondsPerHour);
    return text;
}
}
