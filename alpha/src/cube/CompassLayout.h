#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

namespace cube::compass {
constexpr float span = 150.f; // degrees visible across the strip
constexpr float half = span * .5f;

inline float wrap(float degrees) {
    return degrees - 360.f * std::floor((degrees + 180.f) / 360.f);
}
// The camera looks down -Y at yaw zero. Alpha names +Y north and +X east.
inline float heading(float yaw) { return wrap(180.f - yaw); }
inline float bearing(float east, float north) {
    return std::atan2(east, north) * 57.29577951f;
}
inline int width(int screen) {
    return (std::min)((std::max)(180, screen - 504), (std::clamp)(screen * 27 / 100, 284, 760)) & ~1;
}
struct Position { int x, y; };
// Bar positions are in the same HUD pixels as the portrait. The water
// strip uses its measured top edge, independent of the art's native pivot.
constexpr int PetLife=-17,PetXP=23,WaterTop=62,WaterHeight=23;
constexpr int PetBottom=WaterTop+WaterHeight+8;
inline Position petSeat(int screen) {
    if(screen<444)return {std::max(50,screen-188),193};
    return {264,(screen-width(screen))/2>=448?47:104};
}
struct Row {int x,y;float scale;};
inline Row party(int height,int index,int total,bool pet,int first) {
    const int step=std::clamp((height-first-36)/std::max(1,total-1),26,86);
    const float s=std::min(1.f,float(step)/76.f);
    return {int(12+(pet?252:38)*s),first+step*index,s};
}

// Use the actual pool after world difficulty and party scaling. Only the
// remaining color and fill depend on damage, never the number of pips.
constexpr float barThresholds[]={1500.f,3000.f,6000.f,12000.f};
struct Health { int total, left; float fill; };
inline Health layers(float hp,float maximum) {
    if(!(hp>0.f) || !(maximum>0.f) || !std::isfinite(hp) || !std::isfinite(maximum))return {};
    int total=1;
    for(float threshold:barThresholds)if(maximum>=threshold)++total;
    // Round each cut to the same precision as the creature's stored HP.
    // At exactly one third, for example, show a full red bar, not a sliver of orange.
    int left=1;
    float low=0.f, high=maximum/total;
    while(left<total && hp>high) {
        low=high;
        ++left;
        high=float(double(maximum)*left/total);
    }
    return {total,left,((std::min)(hp,high)-low)/(high-low)};
}

enum class Kind { Quest, Ready, Player, Ally, Down };
struct Pin {
    Kind kind;
    float angle, distance;
    int source;
    int group = 1;
    bool party() const {return kind != Kind::Quest && kind != Kind::Ready;}
    int edge() const {return angle < -half ? -1 : angle > half ? 1 : 0;}
    float offset(float reach) const {
        return edge() ? float(edge()) * reach : angle / half * (reach - 17.f);
    }
};
// Sort before merging so headings near the cursor and the closest targets
// are retained. Keep party and journal marks in separate vertical lanes.
inline void arrange(std::vector<Pin> &pins, float reach, float size) {
    std::stable_sort(pins.begin(),pins.end(),[](const Pin &a,const Pin &b) {
        if (a.edge() != 0 && b.edge() == 0) return false;
        if (b.edge() != 0 && a.edge() == 0) return true;
        if ((a.kind == Kind::Down) != (b.kind == Kind::Down)) return a.kind == Kind::Down;
        if (std::abs(a.angle) != std::abs(b.angle)) return std::abs(a.angle) < std::abs(b.angle);
        return a.distance < b.distance;
    });
    size_t n = 0;
    for (const Pin &pin : pins) {
        size_t i = 0;
        for (; i < n; ++i) {
            auto &prior = pins[i];
            if (prior.party() != pin.party() || prior.edge() != pin.edge()) continue;
            if (std::abs(prior.offset(reach) - pin.offset(reach)) >= size) continue;
            ++prior.group;
            break;
        }
        if (i == n) pins[n++] = pin;
    }
    pins.resize(n);
}
}
