// 2.2.225: a helped adventurer's thanks over their head (GratefulAdventurers.h). Included by
// GameController.cpp inside namespace cube, answered from the host's grateful::Reply.
namespace grateful {
inline void hear(GameController &g, const ServerUpdates::ScarPassage &e)
{
    Creature *speaker = g.m_world.creatureByID(e.anchor);
    if (!speaker || !g.m_player)
        return;
    static const wchar_t *const coins[] = {
        L"That was close. Here, take this for your trouble.",
        L"I'd not have walked away from that alone. Take these coins.",
        L"You came just in time. It's not much, but it's yours.",
        L"Thank you, traveler! Drinks are on me, so to speak.",
        L"Whew! I owe you. Here, for the road.",
        L"I thought that was the end of me. Please, take this.",
    };
    static const wchar_t *const gear[] = {
        L"That was close. Take this; it'll serve you better than me.",
        L"I owe you my life. Have this, I insist.",
        L"You fight well. This should suit you.",
        L"Thank you, traveler! I found this out here; it's yours.",
        L"I'd have fallen without you. Take it, please.",
        L"Not many would have stepped in. Here, a little something.",
    };
    const int line = ((e.layer % 6) + 6) % 6;
    g.speakNearby(speaker->m_id, std::wstring(e.move == Gear ? gear[line] : coins[line]), true);
}
}
