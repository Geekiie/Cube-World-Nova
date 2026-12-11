#pragma once
// Patch 732 (the player, 2026-12-10: "the 'windows' for all buildings are just holes in the wall. You should make actual
// windows for buildings so I can't just jump through the walls"): a window opening in a building's wall holds a
// lattice window in the style of Alpha's own window.cub (a dark wooden frame with a cross of glazing bars).
//
// The cells of such an opening stay air: light, sight, the mesh and the minimap read them exactly as before. They
// carry one mark, the destructible bit on an air block (nothing else sets it on air), and a marked cell stops
// bodies, path searches and shots as a wall block does. WindowPanes.inl finds the openings (host and guest alike,
// from the finished blocks); WindowFrames.inl draws the frames.
#include "cube/Block.h"

namespace cube { namespace window_panes {
constexpr unsigned char PaneBit = 1 << BlockFlagDestructible;
inline bool pane(const Block &b) { return (b.type & (BlockTypeMask | PaneBit)) == PaneBit; }
// A body's box that already held the cell before this step is let out of it (never caught inside a frame).
inline bool entering(int cell, int beforeLow, int beforeHigh) { return cell < beforeLow || cell > beforeHigh; }
}}
