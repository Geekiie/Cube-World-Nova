#pragma once

namespace cube::frontier {
// Host-only assignment. An unassigned creature keeps its race's style.
// These are movement and combat jobs, independent of the creature's skin.
enum class Duty : unsigned char { Native, Lurk, Flank, Rally, Guard, Press, Duel, Kite, Hex };
}
