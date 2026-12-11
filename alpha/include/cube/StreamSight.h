#pragma once
#include <algorithm>
#include <cmath>

namespace cube::stream_sight {
// A chunk has an entire vertical column of geometry. Project the four camera
// corner rays onto the ground, and conservatively widen their horizontal cone.
// Looking nearly straight up or down therefore needs the entire near surround.
struct View {
    float forwardX, forwardY, slope, edgePad;
    bool allDirections;

    static View camera(float yaw, float pitch, float roll, float aspect, float halfChunk) {
        constexpr float radians = .01745329252f;
        constexpr float vertical = .46630766f; // tan(25 degrees), the wider field mode
        const float elevation = pitch * radians;
        const float horizontal = std::sin(elevation);
        const float nearestRay = horizontal - vertical * std::abs(std::cos(elevation));
        const float slope = nearestRay > .12f ? vertical * aspect / nearestRay : 0.f;
        // Enclose an extra eight degrees at either side. When the cone would
        // span the rear half-plane, using full coverage is the safe choice.
        constexpr float margin = .14054083f;
        const bool all = std::abs(roll) > 1.f || nearestRay <= .12f || slope * margin >= .95f;
        const float wide = all ? 0.f : (slope + margin) / (1.f - slope * margin);
        return {std::sin(yaw * radians), -std::cos(yaw * radians), wide,
                halfChunk * 1.414214f * std::sqrt(1.f + wide * wide), all};
    }
    bool sees(float x, float y, float edgeDistanceSquared) const {
        if (allDirections || edgeDistanceSquared <= 64.f*64.f) return true;
        const float ahead = x*forwardX + y*forwardY;
        const float side = x*forwardY - y*forwardX;
        return std::abs(side) <= ahead*slope + edgePad;
    }
};

inline int wrappedSlot(int value, int side) {
    const int slot=value%side;
    return slot<0 ? slot+side : slot;
}

inline float nearEdgeSquared(float x, float y, float halfChunk) {
    const float dx = (std::max)(0.f, std::abs(x) - halfChunk);
    const float dy = (std::max)(0.f, std::abs(y) - halfChunk);
    return dx*dx + dy*dy;
}

// Published under the same lock as the streaming origin. Only the short
// approach assigned to a first-time traveler gets extra worker turns.
struct Street {
    int x=0, y=0, dx=0, dy=0;
    float sight=0.f;

    static Street from(int x, int y, int dx, int dy) {
        if (!dx && !dy) return {};
        const bool eastWest=std::abs(dx)>std::abs(dy);
        const int reach=eastWest?std::abs(dx):std::abs(dy);
        if (reach>512) return {};
        return {x,y,eastWest?(dx>0?1:-1):0,eastWest?0:(dy>0?1:-1),
                (std::clamp)(reach*2.9f+100.f,272.f,484.f)};
    }
    // The world pixel shader applies fog twice. A roof halfway to the
    // streaming boundary already loses over half its material contrast.
    // Reserve the loaded country behind the gate as well as the street.
    float opticalRange(float available) const {
        return (std::min)(sight,(std::max)(8.f,available*.91f));
    }
    bool covers(int centerX, int centerY, int halfSide) const {
        if (!sight) return false;
        const int xOffset=centerX-x, yOffset=centerY-y;
        const int ahead=xOffset*dx+yOffset*dy;
        const int across=std::abs(xOffset*dy-yOffset*dx);
        return ahead+halfSide>=-32 && ahead-halfSide<=sight+32 &&
               across-halfSide<=32+(std::max)(0,ahead+halfSide);
    }
};
}
