#pragma once
// Patch 731 (the player, 2026-12-10: the king and queen "are basic NPCs named lvl 1 human", they should be
// "King X/Queen X"): the names of a grand capital's king and queen. A pure function of the world's seed and
// the capital's own column, so the host that names the two on their thrones and a guest that reads a royal
// messenger's summons agree. At most nine letters, so "Queen " and the name fit a creature's name field.
#include <string>

namespace cube::royal_names {
inline unsigned mix(unsigned seed, int cx, int cy, unsigned salt) {
    unsigned h = seed * 0x9e3779b1u ^ unsigned(cx / 256) * 0x85ebca6bu ^ unsigned(cy / 256) * 0xc2b2ae35u ^ salt;
    h ^= h >> 15; h *= 0x2c1b3c6du; h ^= h >> 12; h *= 0x297a2d39u; h ^= h >> 15;
    return h;
}
inline std::string king(unsigned seed, int cx, int cy) {
    static constexpr const char *first[] = {"Ald", "Ber", "Cor", "Ed", "Gar", "Hal", "Leo", "Mar", "Os", "Rod", "Tor", "Val",
                                            "Wil", "Bran", "Ced", "Theo"};
    static constexpr const char *last[] = {"ric", "win", "mund", "bert", "wald", "gar", "dred", "fred"};
    const unsigned h = mix(seed, cx, cy, 0x6b696e67u);
    return std::string(first[h & 15u]) + last[(h >> 4) & 7u];
}
inline std::string queen(unsigned seed, int cx, int cy) {
    static constexpr const char *first[] = {"Ael", "Bry", "Cel", "El", "Gwen", "Is", "Lin", "Mir", "Ro", "Syl", "Thea", "Ys",
                                            "Ad", "Mar", "Ev", "Ser"};
    static constexpr const char *last[] = {"ia", "wen", "ara", "eth", "ina", "elle", "ora", "ith"};
    const unsigned h = mix(seed, cx, cy, 0x7175656eu);
    return std::string(first[h & 15u]) + last[(h >> 4) & 7u];
}
inline std::string kingTitle(unsigned seed, int cx, int cy) { return "King " + king(seed, cx, cy); }
inline std::string queenTitle(unsigned seed, int cx, int cy) { return "Queen " + queen(seed, cx, cy); }
} // namespace cube::royal_names
