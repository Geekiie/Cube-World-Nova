#pragma once
// 2.2.39 (the player's vision: "fantasy notifications (ravens deliver messages, runes appear, spirit wisps
// guide discoveries) instead of generic text"; "low HP changes screen atmosphere"): the client's
// small notices and the low-life atmosphere. Client only; the bodies are NovaUiFeel.inl, included at
// the end of GameControllerRender.cpp.
//
// Rules they keep (the player's past notes): nothing covers the middle of the screen, nothing flashes
// (every glow is a small low-alpha halo; the low-life veil darkens and greys, it never brightens),
// text stays readable (Alpha's stroked lettering at the menus' scale), no constant cadence (each
// notice is tied to one event, repeats are dropped) and the cost is a few hundred coloured quads.
#include <string>

namespace cube {
class GameController;
namespace ui_feel {
enum Tone { ToneDiscovery = 0, ToneLevel = 1, ToneGuild = 2 };
// Glowing runes write themselves at the top centre, then resolve into the title and the line.
void runes(const std::wstring &title, const std::wstring &line = L"", int tone = ToneDiscovery);
// A line under runes queued in the last two seconds, or runes of its own.
void runesLine(const std::wstring &line, int tone = ToneDiscovery);
// A raven flies in at the right and drops a rolled letter that opens into a short note.
void raven(const std::wstring &from, const std::wstring &words);
bool addressedRaven(GameController &,const std::string &receipt,const std::wstring &from,const std::wstring &words);
void leaveLetters();
// A spirit wisp drifts from the traveler toward world block x, y for a moment, then is gone.
void wisp(int x, int y);
// Once a frame: after the world, before the interface (the low-life veil and the wisp).
void atmosphere(GameController &g);
// Once a frame: over the interface (the runes and the raven), the heartbeat and the muffle.
void draw(GameController &g);
// The low-life edge desaturation, 0..1, for the bloom composite.
float edgeGrey();
}
}
