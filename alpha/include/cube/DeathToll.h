#pragma once
// 2.2.9 (the player: "add some kind of penalty for death. Losing items is too much, but maybe losing
// some money each death"): a true death costs a tenth of the coin carried, never items.
//   - charged once, when the fallen traveler gets up again at the respawn point (R on the
//     Revive prompt, GameController.cpp); a living-legacy player downed and treated by an ally
//     never reaches that prompt (legacy::immobilized), so a rescue costs nothing;
//   - a purse under one silver is left alone; otherwise 10%, rounded, at least 10 copper and at
//     most 25 silver per character level (25s at level 1, 2g 50s at 10, 10g at 40, 20g at 80);
//   - platinum coins (mission tokens) are not money and are never taken.
#include "cube/Inventory.h"
#include <algorithm>
#include <string>

namespace cube { namespace death_toll {

inline int toll(int balance, int level)
{
    if (balance < CopperPerSilver) return 0;
    const int cap = 25 * CopperPerSilver * (std::max)(1, level);
    const int share = int(((long long)balance + 5) / 10);
    return (std::min)(balance, (std::min)(cap, (std::max)(10, share)));
}

// "1g 5s 40c", leaving out the empty denominations.
inline std::wstring coinText(int copper)
{
    std::wstring s;
    const int gold = copper / CopperPerGold, silver = copper % CopperPerGold / CopperPerSilver,
              rest = copper % CopperPerSilver;
    if (gold) s += std::to_wstring(gold) + L"g";
    if (silver) s += (s.empty() ? L"" : L" ") + std::to_wstring(silver) + L"s";
    if (rest || s.empty()) s += (s.empty() ? L"" : L" ") + std::to_wstring(rest) + L"c";
    return s;
}

}}
