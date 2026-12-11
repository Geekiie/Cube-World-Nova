// 2.2.18 (the player: "I've found this thing a lot and I cant tell what it is or how to interact with it"):
// the slate hut with the teal-and-gold frieze is the Blue Barrow, the star vault of the sky sites
// (WollaySky.cpp seedSite / starBarrow, StarVault.h; about one wild zone in 22). Its frieze is the
// meridian lintel (WollayLegendDraw.cpp drawStarVault), its bronze door opens on an aurora night,
// to the one reed-pipe song its stones hum after dark (sky::songOpens, WonderNights.inl vaultHum)
// or to a worn Meridian Pendulum (sky::pendulum), and its chamber keeps an Aurora Prism. Nothing of
// that showed at the door: no name, no prompt, R did nothing. The fallen-star barrow (FallVault, the
// low shale barrow with three empty settings, open on a night of falling stars) had the same silence.
// Like a signpost (RoadSignReading.inl), the traveler at the door who looks at it now sees its name
// in the prompt; R reads what is to be seen there in a bubble at the lintel, and after dark the door
// hums its phrase at once for the one who knocked. Text describes; it never instructs.
// Included by GameController.cpp inside namespace cube.
namespace barrow {

struct Reading {
    bool active = false;
    int x = 0, y = 0, z = 0;
    std::wstring text;
    unsigned long long until = 0;
    unsigned long long humStart = 0; // the knock's hum: four notes from here (0: none)
    int song = 0, played = 0;
};

// The barrow door the traveler stands at and looks toward, or null: a star vault or a fallen-star
// vault of the traveler's zone or a neighbour's, the door's middle within 7 blocks.
inline const sky::Feature *facing(World &w, const plasma::Vector<3, Fixed> &at, const plasma::Vector<3, float> &look)
{
    constexpr float Reach = 7.f;
    const int x = int(at[0]), y = int(at[1]);
    if (x < 0 || y < 0) return nullptr;
    const sky::Feature *best = nullptr;
    float bestDistance = Reach * Reach;
    for (int i = -1; i <= 1; ++i) for (int j = -1; j <= 1; ++j) {
        Zone *zone = w.zone(x / 256 + i, y / 256 + j);
        if (!zone) continue;
        const auto &f = zone->m_skyFeature;
        if (f.kind != sky::Site::StarVault && f.kind != sky::Site::FallVault) continue;
        if (f.kind==sky::Site::StarVault && sky::stars::chamber(x-f.x,y-f.y,int(at[2])-f.z)) continue;
        const float dx = float(f.x) + .5f - float(at[0]), dy = float(f.y) - 3.5f - float(at[1]);
        const float dz = float(f.z) + 2.f - float(at[2]);
        const float d2 = dx * dx + dy * dy;
        if (d2 > bestDistance || std::abs(dz) > 5.f) continue;
        if (d2 > 4.f) {
            const float flat = std::sqrt(look[0] * look[0] + look[1] * look[1]);
            if (flat < .05f || (look[0] * dx + look[1] * dy) / (flat * std::sqrt(d2)) < .45f) continue;
        }
        best = &f;
        bestDistance = d2;
    }
    return best;
}

inline bool open(World &w, const sky::Feature &f)
{
    // The door's middle cell (StarVault.h Door / WollaySky.cpp vault gate): air while open.
    return w.getBlock(f.x, f.y - 3, f.z + 2, nullptr).blockType() == BlockAir;
}

inline bool night(const World &w)
{
    const int minute = w.m_time / 60000; // the hours vaultHum and songOpens keep
    return minute >= 18 * 60 || minute < 5 * 60;
}

inline const wchar_t *name(const sky::Feature &f)
{
    return f.kind == sky::Site::StarVault ? L"the Blue Barrow" : L"the Fallen-Star Barrow";
}

inline std::wstring prompt(World &w, const sky::Feature &f)
{
    return (open(w, f) ? std::wstring(L"Look into ") : std::wstring(L"Examine ")) + name(f);
}

// The same song names and countries the keepers use (WonderNights.inl songNames / songCountry).
inline std::wstring words(World &w, const sky::Feature &f)
{
    static const wchar_t *const songs[] = {L"woodland", L"savanna", L"emberroot", L"marsh"};
    static const wchar_t *const countries[] = {L"the green woods", L"the dry grass country", L"the dead lands", L"the marshes"};
    const int song = sky::vaultSong(unsigned(w.m_generationSeed), f) & 3;
    const bool after = night(w);
    if (f.kind == sky::Site::FallVault) {
        if (open(w, f))
            return L"The Fallen-Star Barrow stands open. Warm light moves in the cleft below it, where the "
                   L"stars came down.";
        return std::wstring(L"The Fallen-Star Barrow. Low shale under turf, a sealed door, and three empty "
                            L"settings over it: ember, pale blue glass and gold.") +
               (after ? L" The stones are cold and quiet tonight." :
                        L" Herders say it opens on the night the stars fall, and after dark to anyone "
                        L"wearing a Meridian Pendulum.");
    }
    if (open(w, f))
        return L"The Blue Barrow stands open. Blue light turns slowly over the star chart on the back wall, "
               L"and the chamber smells of frost.";
    std::wstring text = L"The Blue Barrow. Blue stone under turf, a sealed bronze door, and over it a frieze "
                        L"of gold bars around a compass star.";
    if (after)
        text += std::wstring(L" Behind the door the stones hum four slow notes, the ") + songs[song] +
                L" song, and wait for an answer.";
    else
        text += std::wstring(L" By day the stones are silent. Keepers say it hums after dark and opens to the ") +
                songs[song] + L" song, the one taught in " + countries[song] +
                L", and that it stood open the last night the sky burned green.";
    return text;
}

// The vault's phrase (WonderNights.inl melodies, the hum's pitch .84 of it).
inline float humPitch(int song, int beat)
{
    static const float melodies[][4] = {{.75f, .94f, 1.12f, .94f}, {.8f, 1.f, .9f, 1.2f},
                                        {.7f, .84f, .94f, .7f}, {.88f, 1.05f, .93f, 1.18f}};
    return melodies[song & 3][beat & 3] * .84f;
}

} // namespace barrow
