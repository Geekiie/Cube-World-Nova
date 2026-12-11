// Patch 723 (the player: "There's no way to add manual markers on the big map. Make it so I can right click a spot
// to open a small wheel and let me click different kinds of markers. Also, make it so wherever I mouse, it
// shows the coordinates next to my mouse in smaller text"): the traveler's own map pins.
//
// On the big map a right click opens a small wheel at the pointer: six kinds of pin round a centre. A left
// click on a kind sets that pin at the place that was clicked; the centre closes the wheel, or, when the
// right click was on a pin, takes that pin off. The coordinates under the pointer (the chart's own signed
// blocks, east and north of the world's midpoint) follow it in small text. Pins are kept with the
// character's map (WorldMap::addPin, "pins") and stand on the big map and the minimap.
//
// This header is the shared state between the map frame that draws the wheel (NovaSkin.h mapFrame) and the
// mouse handlers (GameController.cpp); nothing here is saved.
#pragma once

namespace cube { namespace map_pins {
struct Kind { const wchar_t *name; float r, g, b; };
inline constexpr Kind kinds[] = {
    {L"Flag", .96f, .96f, .98f}, {L"Danger", 1.f, .34f, .30f}, {L"Treasure", 1.f, .82f, .30f},
    {L"Camp", .48f, .90f, .46f}, {L"Resource", .42f, .72f, 1.f}, {L"Note", .80f, .58f, 1.f}};
constexpr int KindCount = 6, Centre = 6;
struct State {
    unsigned long long seenMs = 0;                 // when the map frame last looked (GetTickCount64)
    bool hoverValid = false;                       // the ground under the pointer, world blocks
    int hoverX = 0, hoverY = 0, hoverZ = 0;
    bool hoverPin = false;                         // a pin's sign under the pointer
    int hoverPinX = 0, hoverPinY = 0;
    bool wheel = false;                            // the wheel, its centre in window pixels and its place
    float wheelX = 0.f, wheelY = 0.f;
    int placeX = 0, placeY = 0, placeZ = 0;
    bool onPin = false;                            // opened on a pin: the centre takes it off
    int hot = -1;                                  // the wheel's part under the pointer: a kind, or Centre
    bool rightDown = false;                        // a right press on the map, and where
    float pressX = 0.f, pressY = 0.f;
};
inline State &state() { static State s; return s; }
} }
