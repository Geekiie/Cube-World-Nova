#pragma once
#include "cube/TravelLessons.h"
#include "cube/WollayLands.h"
#include <cstdlib>

namespace cube::country_walk {
constexpr int Receipt = 0x31474c52;
constexpr int MaxInteriors = 125;
constexpr int Side = BlocksPerWorld / BlocksPerSceneryRecord;
constexpr int Starter = (wollay::StarterX / BlocksPerSceneryRecord) * Side +
                         wollay::StarterY / BlocksPerSceneryRecord;

inline bool eligibleId(int id) { return id >= 0 && id < Side * Side && id != Starter; }

struct Trail {
    int id = -1;
    int startX = 0, startY = 0, lastX = 0, lastY = 0;
    unsigned sampledAt = 0;

    // Measure displacement, so pacing between the same two trees cannot chart a land.
    int advance(const wollay::Land &land, int x, int y, unsigned now) {
        if (land.x < 0 || land.y < 0 || land.x >= Side || land.y >= Side || land.boundary < 192) {
            id = -1;
            return -1;
        }
        const int next = land.x * Side + land.y;
        const unsigned elapsed = now - sampledAt;
        if (!eligibleId(next) || next != id || elapsed > 1200 ||
            lessons::interruptedWalk(x, y, lastX, lastY, int(elapsed))) {
            id = eligibleId(next) ? next : -1;
            startX = x;
            startY = y;
        }
        lastX = x;
        lastY = y;
        sampledAt = now;
        return id >= 0 && (std::abs(x - startX) >= 160 || std::abs(y - startY) >= 160) ? id : -1;
    }
};
}
