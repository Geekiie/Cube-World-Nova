#pragma once
#include "cube/WollayJourneyRules.h"
#include "cube/FordMotion.h"
#include "cube/BulletPacket.h"
#include <set>
namespace cube { class Creature; class World; class Zone; struct Interaction; struct ServerUpdates;
namespace journey {
using Vec=plasma::Vector<3,float>;
constexpr int SpiritSpeechCue=0x417301,CompanyArtPage=0x4a504152;
// 2.2.39: ArtCostCue (the owner pays a committed art's stamina and mana: time = stamina x1000, before =
// mana x1000) and SpiritStageCue (a kindred weapon's stage changes: gear = WeaponSpirits.h signature,
// before/after = the spirit bits of its flags). Old builds ignore both (their receive drops unknown arts).
constexpr int ArtCostCue=0x417302,SpiritStageCue=0x417303;
constexpr int DawnWhisper=0x4e57, NightWhisper=0x4e58;
// 2.2.39: InteractionJourneyArt pickupKey bit: the client's own Shift dash already spent this jump's air
// dash (AirArts.inl). Old hosts ignore it.
constexpr int SpentDashBit=16;
constexpr int SpearMark=0x4e565350, SpearLifeMs=980;
inline bool thrownSpear(const BulletPacket &shot) {
    return shot.projectileType==ProjectileArrow && shot.unused30==SpearMark;
}
inline BulletPacket castSpear(long long actor,const plasma::Vector<3,Fixed> &from,const Vec &aim,int held,
                              float power,unsigned gear) {
    BulletPacket shot;
    // 2.2.39: the giant throw. A full charge hurls it faster and the drawn spear grows to nearly twice
    // its size (the hit box a little).
    const float t=chargeShare(held);
    shot.ownerId=actor; shot.position=from; shot.velocity=aim*(24.f+14.f*t);
    shot.damage=power; shot.knockback=1.4f+1.2f*t; shot.sizeInBlocks=.26f+.16f*t; shot.visualSize=1.6f+1.3f*t;
    shot.unused30=SpearMark; shot.unused34=int(gear); shot.unused38=held;
    return shot;
}
struct Firestorm {
    plasma::Vector<3,Fixed> centre{0,0,0};
    int time=0, beats=0;
    void start(const plasma::Vector<3,Fixed> &where) { centre=where; time=0; beats=3; }
    int advance(int ms) {
        if (!beats) return 0;
        time+=ms;
        int count=(std::min)(time/400,beats);
        time-=count*400; beats-=count;
        return count;
    }
};
struct State {
    struct MovingWave {
        Art art=None;
        plasma::Vector<3,Fixed> origin{0,0,0};
        Vec direction{0,1,0};
        float distance=0, nextCrest=0, reach=0, power=0;
        unsigned weapon=0;
        int charge=0, count=0;
        long long struck[6]{};
        // 2.2.39: how fast it travels (blocks a second), how wide it cuts, and for a SpiritArt the spirit.
        float speed=32.f, radius=.9f;
        int spirit=-1;
    } wave;
    plasma::Vector<3,Fixed> hookPoint{0,0,0};
    Vec hookNormal{0,0,1};
    int hookTime=0, hookBeat=0, diveTime=0;
    // 2.2.39 (AirArts.inl): one air dash and one wing surge a jump; the cliff hook's rest after a grapple
    // and the ledge it caught (the standing spot on top and the way out of the face).
    // Patch 726: wingAgain, the second surge of a traveler who has heard the choir bird's whole song (it sits
    // in the padding before hookRest, so Creature's layout is unchanged).
    bool airDashSpent=false, wingSpent=false, hookLedge=false, wingAgain=false;
    int hookRest=0;
    plasma::Vector<3,Fixed> ledgeTop{0,0,0};
    Vec ledgeOut{0,0,0};
    Fixed diveStart{0};
    plasma::Vector<3,Fixed> divePrevious{0,0,0};
    bool diveSample=false;
    // Presentation only; collision and pull continue to use the authority's hookPoint.
    plasma::Vector<3,Fixed> visibleHook{0,0,0};
    int hookViewMs=0, landingMs=0, airBeat=1;
    bool companyReply=false;
    int wardViewMs=0,wardHitMs=0;
    float wardLastStrength=0;
    bool charging=false, shift=false, control=false, paired=false;
    int held=0,recover=0,limit=0,combo=0,comboTimer=0,pose=0,poseMs=0,poseLength=0,lastClock=0,linkMs=0;
    Art last=None, windupArt=None;
    struct TwinCut {
        bool turning=false;
        int elapsed=0,charge=0;
        unsigned serial=0,weapon=0;
        long long struck[2][5]{};
        int counts[2]{};
    } twinCut;
    float twinYaw=0;
    int hammerDelay=0;
    unsigned hammerWeapon=0,formGear=0;
    Firestorm storm;
    int whisperCooldown=0;
    // 2.2.39 charge attacks: the commit after a release (the art goes off when it runs out unless a stun
    // or a hard blow breaks it), the build-up beats while charging, and the health the charge began with.
    Art commitArt=None;
    int commitMs=0, commitHeld=0, chargeBeat=0, chargeStep=0;
    unsigned long long gripLeft=0,gripRight=0;
    float commitRange=0, chargeHP=0;
    bool commitRadial=false, chargeSigned=false;
    // 2.2.39 weapon spirits (WeaponSpirits.inl): the host's per-traveler pacing.
    int spiritBeat=0, spiritTalkMs=0, signatureRest=0, regionX=1<<30, regionY=1<<30;
    struct SpiritRain {
        plasma::Vector<3,Fixed> centre{0,0,0},castFrom{0,0,0};
        Vec aim{0,1,0};
        int time=0, beats=0, spirit=-1;
        float power=0;
    } rain;
    int forbiddenRest=0; // In-session rest for a world without a traveler seal.
    long long victim=0,partner=0,witness=0;
    Vec direction{0,1,0};
};
inline bool beginCharge(State &s,bool shift,bool control,const Vec &aim) {
    if(s.charging || s.recover) return false;
    s.held=0; s.charging=true; s.shift=shift; s.control=control; s.direction=aim; return true;
}
inline bool releaseCharge(State &s) {
    if(!s.charging) return false;
    s.charging=false; s.recover=260; return true;
}
struct Cue {
    long long actor=0; int worldSeed=0,art=0,time=0;
    Vec impulse{0,0,0};
    unsigned gear=0,before=0,after=0;
};
void input(World &,Creature &,const Interaction &,ServerUpdates &,std::set<Zone*> &);
void tick(World &,Creature &,int,ServerUpdates &,std::set<Zone*> &);
void fordArrowContact(World &,const BulletPacket &,const plasma::Vector<3,Fixed> &,int,ServerUpdates &);
void spearContact(World &,Creature &,Creature &,const BulletPacket &,ServerUpdates &,std::set<Zone*> &);
void receive(Creature &,const Cue &,bool owner);
void receiveWorldCue(World &,Creature &,const Cue &,bool owner);
void furnish(World &,Zone &);
bool restoreHollowHook(World &,Zone &);
int animation(int art);
} }

