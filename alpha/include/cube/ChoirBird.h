#pragma once
// Patch 726 (the player, of the sky garden's Cloud Parrot: "it shouldn't talk, and if it does, then it should have a
// reason to talk, like being a special npc for a really cool quest, because it's already a cool adventure to
// climb on floating islands to find a talking bird, but having it just say something useless is lame").
//
// The Cloud Parrot is the meridian astronomers' choir bird. They taught it their song and never sang it
// (SkyReaches.inl: the Choir Court's three winged figures look west toward "the one that came down before
// them", the sky whale whose bones lie on the Whale's Rest). A traveler who answers it carries it up through
// the draft columns: it rides the shoulder, flies beside the glider, and sings one verse at the Choir Court,
// one at the Halo Crown and the last beside the whale's bones. There a sky whale answers, and the sky lends
// the traveler what it lent the astronomers: a votive wing surges twice in one leap from then on.
//
// The verses sung are kept per traveler and world (World::m_database, "nova/choir-bird/v1/"). The bird goes
// home when the traveler leaves the islands; the verses already sung stay sung. Every other parrot is an
// animal (GameController.cpp wildlife()), and so is this one to a traveler who has heard the whole song.
#include "cube/IslandRookery.h"
#include "cube/ServerUpdates.h"
#include <cstring>
#include <map>
#include <mutex>
#include <tuple>

namespace cube::choir {
// The verses a traveler has heard, kept beside the creature rather than in it (Creature's layout is shared
// with the content packs' native code). Host: realm = the character, world and save the record was read
// for. Client: what the host last said (realm 1), for the current world seed.
struct Memo { unsigned realm=0; int stage=0; bool told=false; };
inline std::mutex &memoLock() { static std::mutex m; return m; }
inline std::map<std::tuple<const void*,long long,int>,Memo> &memos() { static std::map<std::tuple<const void*,long long,int>,Memo> m; return m; }
inline Memo recall(const void *world,long long id,int seed) {
    std::lock_guard<std::mutex> hold(memoLock());
    const auto it=memos().find({world,id,seed});
    return it==memos().end()?Memo{}:it->second;
}
inline void keep(const void *world,long long id,int seed,const Memo &m) {
    std::lock_guard<std::mutex> hold(memoLock());
    if(memos().size()>512) memos().clear();
    memos()[{world,id,seed}]=m;
}
// Interaction::homeRevision of an InteractionTalk addressed to the bird's spawnSlot.
constexpr int Ask=0x43484201,Carry=0x43484202,Release=0x43484203;
// ServerUpdates::ScarPassage::reply. Stage: layer = verses sung (0..3). Say: layer = Line, anchor = the bird.
// Offer: layer = verses sung, depth = 1 when this traveler already carries it, anchor = the bird.
// Answer: position = the whale's bones; the whale rises there (WollayLegendDraw.cpp).
constexpr int Stage=0x43484210,Say=0x43484211,Offer=0x43484212,Answer=0x43484213;
constexpr int Verses=3;
// The whale's answer, heard on the Whale's Rest (cloud-whale-song.wav; the far passages' song stays retired).
constexpr int AnswerSong=0x4e7b;
inline bool request(int code) { return code>=Ask && code<=Release; }
inline bool notice(int code) { return code>=Stage && code<=Answer; }
inline bool bird(int race,int tag,int side,const char *name) {
    return race==RaceParrot && rookery::resident(race,tag,side) && name && !std::strcmp(name,"Cloud Parrot");
}
enum Line {
    Offer0, Offer1, Offer2,   // what it asks, by verses sung
    Go0, Go1, Go2,            // taken along: the way to the next verse
    Way0, Way1, Way2,         // asked again on the way
    Busy, TooLow, GoHome, NotYet, Sung,
    Near0, Near1, Near2,      // on the right island: where the verse is sung
    Verse0, Verse1=Verse0+3, Verse2=Verse1+3,
    Next0=Verse2+3, Next1, Heard, Gift, Farewell, LineCount
};
inline const wchar_t *line(int i) {
    static const wchar_t *const lines[LineCount]={
        L"I am the choir's bird. Three sang up here. They taught me their song and left it unsung. Carry me up and "
        L"I will sing it where it belongs: the pillars, the gold ring, the old bones.",
        L"One verse is sung. The gold ring waits above the pillars, and then the old bones. Carry me up.",
        L"Two verses are sung. Only the old bones are left, south-west of the gold ring. Carry me.",
        L"Up, then. Take a glider. North of the roofless sanctuary a warm wind climbs to the steps, and another to the ring of pillars.",
        L"Up, then. Past the ring of pillars a warm wind climbs north-west to the gold ring.",
        L"Up, then. From the gold ring, glide south-west and down to the old bones.",
        L"The ring of pillars first. The warm wind north of the roofless sanctuary lifts a glider toward it.",
        L"The gold ring next. The warm wind rises north-west of the pillars.",
        L"The old bones last. South-west of the gold ring, and lower.",
        L"Another traveler carries me now.",
        L"Too low for me. I will be in my garden.",
        L"Home, then. Ask me again in the garden.",
        L"Not this verse yet. The song goes in order.",
        L"This verse is sung.",
        L"Here. Bring me to the stone before the three figures.",
        L"Here. Bring me to the well under the gold ring.",
        L"Here. Bring me to the white cairn beside the skull.",
        L"First verse. We counted the turning sky from the low stones,",
        L"and the stones forgot which way was down, and rose, and we rose with them.",
        L"One went up before us, singing. We built our stair toward the song.",
        L"Second verse. At the ring of gold the ground let go of us.",
        L"The sky lent us wings for the last stair.",
        L"We looked west, to where the singer had come down to rest.",
        L"Last verse. Old one, you came down before us, and we kept your count in bone.",
        L"Your song we kept in a bird, for we had no more years.",
        L"It is all sung now. Answer, if you still hear.",
        L"The pillars have their verse. Now the gold ring: the warm wind rises north-west of here.",
        L"The ring has its verse. Now glide south-west and down, to the old bones.",
        L"It hears. It hears!",
        L"The sky lends you its wings, as it lent them theirs. A votive wing will surge twice in one leap for you now.",
        L"My song is done. I am going home to my garden."};
    return i>=0 && i<LineCount ? lines[i] : L"";
}
} // namespace cube::choir
#ifndef CUBE_SERVER
namespace cube { class GameController; class Creature; }
namespace cube::choir {
// Client (CloudParrotView.inl): whether the bird still has a verse for this traveler, the talk, the host's
// notices and the take-it-along strip.
bool callable(const Creature &bird);
void ask(GameController &,Creature &bird);
void receive(GameController &,const ServerUpdates::ScarPassage &);
void forget();
bool isOpen();
void close();
bool key(GameController &,unsigned char);
void click(GameController &);
void draw(GameController &);
}
namespace cube::legends {
// The sky whale rising beside the Whale's Rest when the last verse is sung (WollayLegendDraw.cpp).
void choirAnswer(const plasma::Vector<3,Fixed> &rest);
}
#endif
