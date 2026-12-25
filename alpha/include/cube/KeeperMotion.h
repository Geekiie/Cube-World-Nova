#pragma once
#include <algorithm>
#include <cmath>

namespace cube::town_depths::shutter {
// Normal solid, interior collision voxels. Only the render mesh treats these as
// air. The two leaves and their inlaid rings are drawn in the sprite pass.
constexpr int Panel=30, Wake=31;
// Negative days persist as usual. During travel these edits affect only
// collision. The last strip refreshes any baked shading at the threshold.
constexpr int CollisionOnly=-0x4b47;
constexpr bool movingPanel(int type) { return type==Panel || type==Wake; }
constexpr int Half=10, Height=28, Layers=3, Travel=Half+1;
constexpr unsigned HoldMs=1300, SlideMs=4400, FinishMs=HoldMs+SlideMs;

// A short ease at both ends of a continuous stroke. The collision edge
// follows the last fully cleared column, never the leading fractional gap.
inline float distance(unsigned elapsed) {
    if(elapsed<=HoldMs)return 0.f;
    if(elapsed>=FinishMs)return float(Travel);
    const float t=float(elapsed-HoldMs)/float(SlideMs);
    constexpr float ramp=.16f;
    const float edge=(std::min)(t,1.f-t);
    const float d=(edge<ramp?edge*edge/(2.f*ramp):edge-.5f*ramp)/(1.f-ramp);
    return float(Travel)*(t<.5f?d:1.f-d);
}
inline int cleared(unsigned elapsed) {
    return elapsed>=FinishMs?Travel:(std::min)(Travel-1,int(distance(elapsed)));
}
inline unsigned arrival(int columns) {
    if(columns<=0)return 0;
    unsigned low=0,high=FinishMs;
    while(low<high) {
        const unsigned mid=(low+high)/2;
        if(cleared(mid)<columns)low=mid+1;else high=mid;
    }
    return low;
}
// Guests time smooth sub-block travel from the first observed wake. A late
// snapshot starts at the current opening, and a stalled connection holds
// the leaf at the edge of the host-confirmed collision column.
struct Playback {
    bool started=false;
    unsigned origin=0;
    unsigned elapsed(unsigned now,bool awake,int columns) {
        if(!awake){started=false;return 0;}
        if(!started || now-origin>FinishMs+2000u) {
            origin=now-arrival(columns);
            started=true;
        }
        if(cleared(now-origin)<columns)origin=now-arrival(columns);
        if(cleared(now-origin)>columns)origin=now-arrival(columns+1)+1u;
        return now-origin;
    }
};
}
