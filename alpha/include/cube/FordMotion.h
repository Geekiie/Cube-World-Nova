#pragma once
namespace cube::journey {
enum FordPart { BladeFront=0x4af0, SodPlate, ShalePlate, FrostPlate, SandPlate,
                WaterWing, HammerFlash, BladeFlash, StuckArrow, StuckSpear, TurfFault, ShaleFault, SnowFault, SandstoneFault };
enum FordSound { CutRush=0x5a60, HammerWeight, BarkSplit, SkippingShaft, RiftingStone, KnifeTurn };
inline bool fordPart(int type){return type>=BladeFront && type<=SandstoneFault;}
constexpr int TurnDuration=465;
inline int arcStart(int band){return band?160:18;}
inline int arcEnd(int band){return band?403:259;}
inline float arcAngle(int band,float t){
    const float progress=t*t*(3.f-2.f*t);
    return band?157.f-301.f*progress:-142.f+306.f*progress;
}
inline float arcProgress(int band,int ms) {
    const float value=float(ms-arcStart(band))/float(arcEnd(band)-arcStart(band));
    return value<0.f?0.f:value>1.f?1.f:value;
}
inline bool risingFault(int type){return type>=TurfFault && type<=SandstoneFault;}
inline bool brokenPlate(int type){return type>=SodPlate && type<=SandPlate;}
}
