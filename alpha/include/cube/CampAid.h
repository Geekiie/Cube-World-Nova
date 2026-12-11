#pragma once
// Patch 755 (the player: "Friendly npc's in the dungeon feel very useless. They sit at the campsites and don't do
// anything at all. If I'm fighting near them, they should come help"): an expedition camp's healthy adventurers
// answer a fight near their fire (Underfolk.inl, Expedition::lend), then walk back to it. The host tells the
// travelers beside them what they call out; the words are the client's (DeepwayVoices.h, deepway_voices::call).
namespace cube { namespace camp_aid {
constexpr int Reply = 0x44494143; // CAID
// Joined: they reached the traveler's fight. Done: nothing is left on the traveler; they go back to the fire.
// Spent: they are worn down and go back before the fight is over.
enum Cue { Joined = 1, Done, Spent };
} }
