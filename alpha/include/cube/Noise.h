// Value noise uses a pseudo-random grid, a row stride of 57 and cosine interpolation.
#pragma once
#include <math.h>
#include <cstdint>
#include <cstring>
#include <limits>
#include <memory>

namespace cube {

// Pseudo-random value from negative one to one for a grid point.
inline double gridValue(int x, int y)
{
    // UB: signed shifts and products retain 32-bit wraparound.
    int n = x + y * 57;
    n = (n << 13) ^ n;
    return 1.0 - ((n * (n * n * 60493 + 19990303) + 1376312589) & 0x7fffffff) / 1073741824.0;
}

// Between a (at 0) and b (at 1), eased by a cosine.
inline double cosineInterpolate(double a, double b, double x)
{
    double f = (1.0 - cos(x * 3.1415927)) * 0.5;
    return a * (1.0 - f) + b * f;
}

// cosineInterpolate's weight (1 - cos(t * 3.1415927)) / 2 for a fraction t, remembered per
// thread. The terrain asks for the same row and column fractions thousands of times per zone
// (every noise channel at every column), so most calls skip the cosine. A cached weight is the
// value of the identical expression for the identical t, so results are bit-identical.
struct CosineWeights {
    enum { Size = 1 << 15 };
    std::uint64_t key[Size];
    double weight[Size];
    CosineWeights()
    {
        for (int i = 0; i < Size; ++i) {
            key[i] = ~std::uint64_t(0); // a NaN pattern; its weight is NaN as cos(NaN) would give
            weight[i] = std::numeric_limits<double>::quiet_NaN();
        }
    }
};
inline double cosineWeight(double t)
{
    thread_local std::unique_ptr<CosineWeights> cache; // freed when the thread ends
    if (!cache)
        cache = std::make_unique<CosineWeights>();
    std::uint64_t bits;
    std::memcpy(&bits, &t, sizeof bits);
    const unsigned slot = unsigned((bits * 0x9E3779B97F4A7C15ull) >> 49);
    if (cache->key[slot] == bits)
        return cache->weight[slot];
    const double f = (1.0 - cos(t * 3.1415927)) * 0.5;
    cache->key[slot] = bits;
    cache->weight[slot] = f;
    return f;
}

// The noise at a point: the grid values of the four corners around it, interpolated (the
// coordinates are truncated toward zero).
inline float noise(double x, double y)
{
    double x0 = (int)x;
    double y0 = (int)y;
    double lowerLeftValue = gridValue((int)x0, (int)y0);
    double lowerRightValue = gridValue((int)(x0 + 1.0), (int)y0);
    double upperLeftValue = gridValue((int)x0, (int)(y0 + 1.0));
    double upperRightValue = gridValue((int)(x0 + 1.0), (int)(y0 + 1.0));
    // cosineInterpolate with the shared, cached weights (same expressions, same values).
    const double fx = cosineWeight(x - x0);
    double lowerRowValue = lowerLeftValue * (1.0 - fx) + lowerRightValue * fx;
    double upperRowValue = upperLeftValue * (1.0 - fx) + upperRightValue * fx;
    const double fy = cosineWeight(y - y0);
    return (float)(lowerRowValue * (1.0 - fy) + upperRowValue * fy);
}

// Fraction of the distance to a target covered by steps, each moving rate of the remaining
// distance.
inline float blendFactor(int steps, float rate)
{
    double value = 0.0;
    double fraction = rate;
    for (int i = 0; i < steps; i++)
        value += (1.0 - value) * fraction;
    return (float)value;
}
// Moves value towards target by blendFactor(steps, rate).
template<typename T> void blend(T &value, const T &target, int steps, float rate)
{
    float factor = blendFactor(steps, rate);
    value = value * (1.0f - factor) + target * factor;
}
template<> void blend(float &value, const float &target, int steps, float rate);

}
