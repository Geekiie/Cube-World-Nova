#pragma once
#include <cstdint>
#include <vector>
// 2.2.39: what a traveler's life has come to (Lifeways.h has the rules). One small record per
// character, kept in the character file as the LWY1 trailer (Serializer.cpp) and copied with the
// player data, so the character list can show the mortal oath and the earned epithet.
namespace cube {
namespace lifeway {
constexpr int LuteItem=214, DrumItem=215;   // ItemCategorySpecial ids (the reed pipe is wollay::ReedPipe, 203)
enum Oath : unsigned char { OathNone=0, OathWorld=1, OathSworn=2 };   // OathWorld: a pre-2.2.39 oath kept by one world
enum Ending : unsigned char { Living=0, Fallen=1, Settled=2 };
enum Title : unsigned char { NoTitle=0, Angler, Wayfinder, Delver, MythKeeper, Bard, TitleCount };
enum Song : unsigned char { Woodland=0, Savanna, Emberroot, Marsh, PlainCall, SongCount };
struct Record {
    unsigned char oath=OathNone;
    unsigned char ending=Living;
    unsigned char fromFirstDay=0;   // sworn on the character creation screen
    unsigned char title=NoTitle;    // the epithet last earned (lifeway::title keeps it current)
    int oathDay=-1, endDay=-1;
    char oathWorld[24]{}, endWorld[24]{};
    char heir[16]{};                // the elder whose keepsake this traveler carries
    unsigned fish=0, myths=0, sets=0, coins=0;
    unsigned songs=0;               // regional songs learned (bit per Song below PlainCall)
    unsigned char lastSong=PlainCall;
    std::vector<std::uint64_t> stories; // sorted identities of accounts already gathered
    // Not saved.
    bool dirty=false;

    unsigned char announce=0;       // 1: runes for an oath just sworn; 2: save the character now
};
}
}
