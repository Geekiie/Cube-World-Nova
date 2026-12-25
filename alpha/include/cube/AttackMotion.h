#pragma once
#include "cube/SkillTree.h"
#include "cube/ElementArtIds.h"

// Animation keys live only on the renderer and the book's transient pose clock.
// Alpha's animation ids end below the six Nova class arts. No packet or save changes.
namespace cube::attack_motion {
enum class Action {
    None, Chop, LowCut, Sweep, Rush, Stab, Bash, Guard, Stamp, Leap, Spin, Cross,
    Scatter, Pitch, Draw, Volley, Strafe, Recoil, Falcon, Bolt, Orb, Open, Clap,
    Lift, Drop, Pull, Push, Breath, Orbit, Seal, Sky, Flurry, Shout
};
enum class Accent { Steel, Stone, Shield, Arrow, Ember, Water, Spark, Rune, Shadow, Thorn, Arcane };
// Shared clocks for collision-resolved travel, poses and the practice view.
constexpr int ChargeStart=210, ChargeEnd=590;
inline float chargeFraction(int ms) {
    const float u=std::clamp(float(ms-ChargeStart)/(ChargeEnd-ChargeStart),0.f,1.f);
    return u*u*(3.f-2.f*u);
}
struct Profile {
    Action action = Action::None;
    Accent accent = Accent::Steel;
    int release = 0, length = 0; // milliseconds, including recovery
    int period = 0, beats = 1;   // only repeated physical strokes, not autonomous fields
    explicit operator bool() const { return action != Action::None; }
    int commit() const { return (std::min)(length, release + (beats-1)*period + 110); }
};
inline Profile profile(int key)
{
    using namespace skill_tree;
    using A = Action;
    using E = Accent;
    switch (key) {
    case AbilityAssassinate: return {A::Flurry,E::Shadow,220,1180,240,4};
    case AbilityHeroicShout: return {A::Shout,E::Shield,180,700};
    case AbilityRockFist: return {A::Rush,E::Stone,140,580};
    case AbilityEntangle: return {A::Draw,E::Thorn,320,700};
    case AbilityArcaneBind: return {A::Seal,E::Arcane,320,700};
    case AbilityShadowBind: return {A::Cross,E::Shadow,320,700};
    case element_arts::BoulderToss: return {A::Pitch,E::Stone,290,825};
    case element_arts::Tremor: return {A::Stamp,E::Stone,290,830};
    case element_arts::StoneSpikes: return {A::Lift,E::Stone,290,835};
    case element_arts::Rockfall: return {A::Drop,E::Stone,290,1015};
    case element_arts::FaultLine: return {A::Chop,E::Stone,290,840};
    case element_arts::ChainLightning: return {A::Bolt,E::Spark,290,710};
    case element_arts::Thunderclap: return {A::Clap,E::Spark,210,705};
    case element_arts::StormCall: return {A::Sky,E::Spark,290,950};
    case element_arts::Overcharge: return {A::Open,E::Spark,170,635};
    case element_arts::BallLightning: return {A::Orb,E::Spark,290,880};
    case element_arts::StaticField: return {A::Orbit,E::Spark,455,965};

    case tid(TkShockwave): return {A::Stamp,E::Stone,380,890};
    case tid(TkCharge): return {A::Rush,E::Steel,590,980};
    case tid(TkSunder): return {A::Chop,E::Stone,290,860};
    case tid(TkHamstring): return {A::LowCut,E::Steel,355,865};
    case tid(TkRampage): return {A::Open,E::Stone,290,885};
    case tid(TkReave): return {A::Sweep,E::Steel,425,990};
    case tid(TkBloodLeap): return {A::Leap,E::Stone,520,830};
    case tid(TkShieldBash): return {A::Bash,E::Shield,245,630};
    case tid(TkBastion): return {A::Guard,E::Shield,290,1050};

    case tid(TkCaltrops): return {A::Scatter,E::Steel,290,760};
    case tid(TkVolley): return {A::Volley,E::Arrow,530,1000};
    case tid(TkSnareTrap): return {A::Pitch,E::Thorn,290,725};
    case tid(TkPiercingArrow): return {A::Draw,E::Arrow,365,805};
    case tid(TkConcussive): return {A::Recoil,E::Arrow,290,810};
    case tid(TkHeadshot): return {A::Draw,E::Arrow,560,1040};
    case tid(TkExplosiveShot): return {A::Draw,E::Ember,415,925};
    case tid(TkBarrage): return {A::Strafe,E::Arrow,305,1450,250,4};
    case tid(TkSweepingShot): return {A::Strafe,E::Arrow,320,850};
    case tid(TkFalconStrike): return {A::Falcon,E::Thorn,335,900};
    case tid(TkTumbleShot): return {A::Recoil,E::Arrow,345,870};

    case tid(TkArcaneMissiles): return {A::Bolt,E::Arcane,270,1220,280,3};
    case tid(TkFrostNova): return {A::Open,E::Water,255,765};
    case tid(TkArcaneOrb): return {A::Orb,E::Arcane,445,830};
    case tid(TkFlameWave): return {A::Push,E::Ember,290,865};
    case tid(TkMeteor): return {A::Drop,E::Ember,780,1220};
    case tid(TkFlamePillar): return {A::Lift,E::Ember,375,860};
    case tid(TkDragonBreath): return {A::Breath,E::Ember,335,1570,220,5};
    case tid(TkRingOfFire): return {A::Orbit,E::Ember,460,1050};
    case tid(TkUndertow): return {A::Pull,E::Water,345,820};
    case tid(TkTidalWave): return {A::Push,E::Water,405,995};
    case tid(TkWhirlpool): return {A::Orbit,E::Water,400,1040};
    case tid(TkStoneSpikes): return {A::Lift,E::Stone,290,850};
    case tid(TkBoulderToss): return {A::Pitch,E::Stone,350,755};
    case tid(TkEarthquake): return {A::Stamp,E::Stone,290,1035};
    case tid(TkEarthenWall): return {A::Guard,E::Stone,460,975};
    case tid(TkPetrify): return {A::Seal,E::Stone,290,865};
    case tid(TkLandslide): return {A::Drop,E::Stone,290,910};
    case tid(TkChainLightning): return {A::Bolt,E::Spark,290,760};
    case tid(TkThunderclap): return {A::Clap,E::Spark,210,725};
    case tid(TkStaticField): return {A::Orbit,E::Spark,455,965};
    case tid(TkLightningStrike): return {A::Sky,E::Spark,500,860};
    case tid(TkBallLightning): return {A::Orb,E::Spark,310,725};
    case tid(TkSparkDash): return {A::Rush,E::Spark,235,640};

    case tid(TkSmokeBomb): return {A::Stamp,E::Shadow,290,785};
    case tid(TkFanOfKnives): return {A::Scatter,E::Steel,290,775};
    case tid(TkGouge): return {A::Stab,E::Steel,255,680};
    case tid(TkEviscerate): return {A::Cross,E::Steel,290,805};
    case tid(TkToxicCloud): return {A::Pitch,E::Thorn,290,795};
    case tid(TkAmbushStrike): return {A::Stab,E::Shadow,210,705};
    case tid(TkIronCaltrops): return {A::Scatter,E::Shadow,290,795};
    case tid(TkBladeStorm): return {A::Spin,E::Steel,280,2390,350,6};
    case tid(TkKunaiVolley): return {A::Bolt,E::Steel,215,890,180,3};
    case tid(TkShadowLeap): return {A::Leap,E::Shadow,600,865};

    case tid(TkGlyphBurst): return {A::Open,E::Rune,290,880};
    case tid(TkRuneTrap): return {A::Seal,E::Rune,515,1030};
    case tid(TkRunicChains): return {A::Pull,E::Rune,290,875};
    case tid(TkSigilPower): return {A::Orbit,E::Rune,290,1035};
    case tid(TkRuneBlade): return {A::Sweep,E::Rune,330,845};
    case tid(TkEarthGrasp): return {A::Lift,E::Thorn,290,890};
    case tid(TkBastionRune): return {A::Guard,E::Rune,290,1045};
    case tid(TkStarfall): return {A::Sky,E::Arcane,455,925};

    case tid(TkUltEarthsplitter): return {A::Chop,E::Stone,950,1360};
    case tid(TkUltAftershock): return {A::Stamp,E::Stone,90,560};
    case tid(TkUltRampage): return {A::Leap,E::Stone,800,1130};
    case tid(TkUltRampageFinale): return {A::Chop,E::Stone,100,610};
    case tid(TkUltBulwark): return {A::Guard,E::Shield,600,1210};
    case tid(TkUltBulwarkBreak): return {A::Open,E::Shield,85,550};
    case tid(TkUltWildHunt): return {A::Falcon,E::Thorn,500,1980,550,3};
    case tid(TkUltComet): return {A::Volley,E::Arrow,900,1530};
    case tid(TkUltCometShards): return {A::Scatter,E::Arrow,95,610};
    case tid(TkUltPhantom): return {A::Sweep,E::Shadow,90,330};
    case tid(TkUltSingularity): return {A::Orbit,E::Arcane,600,1390};
    case tid(TkUltCollapse): return {A::Clap,E::Arcane,100,600};
    case tid(TkUltMeteorFall): return {A::Drop,E::Ember,1280,1740};
    case tid(TkUltFirestorm): return {A::Open,E::Ember,100,630};
    case tid(TkUltTide): return {A::Push,E::Water,700,1180};
    case tid(TkUltEbb): return {A::Pull,E::Water,115,700};
    case tid(TkUltMountain): return {A::Lift,E::Stone,1000,1430};
    case tid(TkUltTitanFist): return {A::Bash,E::Stone,90,560};
    case tid(TkUltStormCrown): return {A::Sky,E::Spark,500,1130};
    case tid(TkUltThunderfall): return {A::Drop,E::Spark,95,590};
    case tid(TkUltLotus): return {A::Spin,E::Shadow,350,1480,300,4};
    case tid(TkUltLotusBloom): return {A::Scatter,E::Shadow,85,520};
    case tid(TkUltExecution): return {A::Cross,E::Shadow,900,1220};
    case tid(TkUltShadowBloom): return {A::Flurry,E::Shadow,75,715,160,4};
    case tid(TkUltTempest): return {A::Spin,E::Steel,200,3660,250,14};
    case tid(TkUltKunaiBurst): return {A::Scatter,E::Steel,90,570};
    case tid(TkUltSigil): return {A::Seal,E::Rune,900,1270};
    case tid(TkUltSigilSecond): return {A::Pull,E::Rune,105,485};
    case tid(TkUltSigilThird): return {A::Open,E::Rune,85,670};
    case tid(TkUltGrasp): return {A::Pull,E::Stone,700,1170};
    case tid(TkUltGraspCrush): return {A::Clap,E::Stone,95,560};
    case tid(TkUltProphecy): return {A::Sky,E::Arcane,500,2260,280,6};
    case tid(TkUltGreatStar): return {A::Drop,E::Arcane,105,670};
    default: return {};
    }
}
} // namespace cube::attack_motion
