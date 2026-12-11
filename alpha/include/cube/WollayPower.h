#pragma once

namespace cube {
namespace wollay {
// Alpha stores levels in character, spawn and equipment records. Display and
// equip a twenty-band projection of those levels without changing saved stats.
inline int powerForLevel(int level)
{
    if (level < 2)
        return 1;
    long long offset = static_cast<long long>(level) - 1;
    return 1 + static_cast<int>(20 * offset / (20 + offset));
}

inline int firstLevelForPower(int power)
{
    if (power <= 1)
        return 1;
    if (power > 20)
        power = 20;
    int divisor = 21 - power;
    return 1 + (20 * (power - 1) + divisor - 1) / divisor;
}
}
}
