#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace cube { namespace angling {
constexpr int CatchReceipt = 0x43415443;
enum Species { Storm, Lantern, Abyss, Sky, Leviathan, SpeciesCount, Perch=SpeciesCount, Deep, SchoolCount };
struct RunStroke {float pull,side;};
// Tension falls to zero between strokes. Side is continuous through a turn.
inline RunStroke runStroke(int kind,float phase) {
    const float wave=std::sin(phase),doubleBeat=std::sin(2.f*phase);
    auto positive=[](float value){return (std::max)(0.f,(std::min)(1.f,value));};
    switch(kind) {
    case Perch: return {positive(wave)*std::abs(doubleBeat),std::sin(1.4f*phase)};
    case Deep: return {positive(.23f+.77f*wave),std::sin(.48f*phase)};
    case Storm: return {positive(wave)*(.18f+.82f*doubleBeat*doubleBeat),std::cos(1.7f*phase)};
    case Lantern: return {positive(.1f+.9f*std::cos(phase)),std::sin(2.f*phase)};
    case Abyss: return {positive(.32f+1.2f*wave),.52f*std::sin(.55f*phase)};
    case Leviathan: return {positive(1.45f*wave-.15f),std::sin(.38f*phase)};
    default: return {0.f,0.f};
    }
}
enum Command { Pull, Feed, Cut, MeasureRelease, KeepLanding };
constexpr int LiveMeasure=0x4d454153;
constexpr int ReedRod = 28, GlowPaste = 198, FirstDish = 170;
inline bool dishId(int id) { return id >= FirstDish && id < FirstDish + SchoolCount; }
constexpr int FirstCatch = 82;
constexpr int FirstOrdinaryCatch=94;
inline int catchId(int kind) { return kind<SpeciesCount?FirstCatch+kind:FirstOrdinaryCatch+kind-Perch; }
inline int caughtSpecies(int id) {
    if (id >= FirstCatch && id < FirstCatch + SpeciesCount) return id - FirstCatch;
    if (id >= FirstOrdinaryCatch && id <= catchId(Deep)) return Perch + id - FirstOrdinaryCatch;
    return -1;
}
inline unsigned releaseMark(int kind) {
    constexpr unsigned bits[SchoolCount]={1,2,4,0,8,16,32};
    return kind>=0 && kind<SchoolCount?bits[kind]:0;
}
inline const wchar_t *dishName(int kind) {
    static const wchar_t *names[] = {L"Thunderfin skewers", L"Lantern koi broth", L"Deep-lake chowder",
        L"Cloudfin rolls", L"Mariner's stew", L"Perch on a reed", L"Slow-smoked char"};
    return names[kind];
}
enum WaterHome { Shore, IceHole, HighTarn, LitFountain, CaveLake, SkyIsle, Offshore, RiverFord };
struct WaterConditions {
    WaterHome home=Shore;
    bool thunder=false,afterDark=false,ice=false,gliderNet=false,driftingBoat=false,luminous=false;
    float depth=0;
};
inline bool drifting(float vx,float vy) { const float speed=vx*vx+vy*vy; return speed>=.01f && speed<=16.f; }
inline bool tarnEligible(int height,bool wild,unsigned key) {return wild && height>=38 && ((key>>19)&7u)==0;}
constexpr int FishTag = 0x46495300;
// Patch 723: questZone[1] of a fish of an open-water shoal (WollayFishing.cpp openWaterShoals); the low byte is
// the shoal's breed.
constexpr int ShoalRun = 0x53484c00;

// Tension at or above this is drawn red on the line gauge; held there it parts the line.
constexpr float StrainLimit = 1.f;
constexpr float LineHoldSeconds = 1.2f, BraidHoldSeconds = 1.9f;  // red tension a line survives
// A strike counts from this long after the float dips until the fish lets go (2.2.3: 160..2100).
constexpr int StrikeAfterMs = 120, StrikeWindowMs = 2600;
struct Fight {
    float line = 0, strain = 0, stamina = 1;
    float overload = 0; // seconds at or above StrainLimit; recovers twice as fast below it
    void advance(float seconds, float separation, float counter, float surge,
                 bool pulling, bool feeding, bool giant)
    {
        if (feeding) line = (std::min)(44.f, line + 7.f * seconds);
        else if (pulling) {
            line = (std::max)(1.5f, line - (giant ? 2.8f : 4.f) * seconds);
            // The reel's drag slips rather than winding the line far shorter than the fish has
            // come in. Before 2.2.4 a held reel took 4 blocks a second while a fresh fish came
            // about 1.8, so the stretch alone parted the line within about two seconds.
            line = (std::max)(line, (std::min)(44.f, separation - 2.5f));
        }
        const float stretch = (std::max)(0.f, separation - line);
        const float pressure = stretch * .12f + surge * (pulling ? 1.2f : .55f) - counter * .36f;
        strain += (pressure - strain) * (std::min)(1.f, seconds * 2.5f);
        overload = strain >= StrainLimit ? overload + seconds : (std::max)(0.f, overload - seconds * 2.f);
        // At the tip, a tired fish still has to swim against a held short line.
        // Without this, a resting surge could leave it balanced forever at 20%.
        if (pulling && line<=2.f && separation<4.f && stamina<.40f && strain<.13f)
            stamina=(std::max)(0.f,stamina-seconds*(giant?.018f:.044f));
        if (strain > .13f && strain < .96f)
            stamina = (std::max)(0.f, stamina - seconds * (giant ? .039f : .15f) * (.55f + counter));
    }
};

constexpr int minLengthCm[SchoolCount]={25,17,70,30,420,18,48};
inline int lengthCm(Species kind, unsigned seed) {
    return minLengthCm[kind]+int(seed%unsigned(minLengthCm[kind]));
}
#define WOLLAY_PERSONAL_CATCHES 1
using PersonalBests=std::array<unsigned short,SchoolCount>;
constexpr unsigned CatchBookTag=0x31485346; // FSH1, character-wide.
inline bool validLength(int kind,long long cm) {
    return kind>=0 && kind<SchoolCount && cm>=minLengthCm[kind] && cm<2*minLengthCm[kind];
}
inline int recordSpecimen(PersonalBests &bests,int kind,int cm) {
    if(!validLength(kind,cm) || cm<=bests[kind]) return 0;
    const bool first=bests[kind]==0;
    bests[kind]=static_cast<unsigned short>(cm);
    // A rare habitat is worth a distinct discovery. Repeat landings still
    // improve length records and have their ordinary trade and cooking value.
    constexpr int experience[SchoolCount]={28,22,30,34,46,12,24};
    // 2.2.19: x .4, the experience pace of every source (KillExperience.h kill_xp::Pace): 5-18 xp.
    // 2.2.20: x .2 (kill_xp::Pace halved again): 2-9 xp, before the world's difficulty (GameController.cpp).
    return first?(experience[kind]+2)/5:0;
}

inline bool takesLure(Species k,const WaterConditions &c) {
    switch(k) {
    case Storm: return c.home==HighTarn && c.thunder;
    case Lantern: return c.home==LitFountain && c.afterDark;
    case Abyss: return c.home==CaveLake && c.luminous && c.depth>=1.25f;
    case Sky: return c.home==SkyIsle && c.gliderNet;
    case Leviathan: return c.home==Offshore && c.driftingBoat && c.depth>=5;
    // Revision 7 river char take a line sunk two blocks or more from the bank.
    case Deep: return (c.home==Offshore && c.driftingBoat && c.depth>=3) || (c.home==RiverFord && c.depth>=2.f);
    case Perch: return c.home==Shore || c.home==RiverFord || (c.home==IceHole && c.ice);
    default: return false;
    }
}
} }

