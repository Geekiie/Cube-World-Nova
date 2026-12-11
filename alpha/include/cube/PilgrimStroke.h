#pragma once
namespace cube::wollay {
// The existing quest-zone field carries the pose to other clients, including
// observers who come into sight halfway through a job.
constexpr int BuilderCue = 0x574b7000;
enum WorkPose { RestingHand=0, RaiseTool=1, StrikeJoint=2, WithdrawTool=3 };
inline int workPose(int cue) { return (cue & ~3)==BuilderCue ? cue & 3 : RestingHand; }
inline int strokeAt(unsigned long long elapsed) {
    const int t=int(elapsed%1540);
    return t<510?RaiseTool:t<830?StrikeJoint:t<1190?WithdrawTool:RestingHand;
}
}
