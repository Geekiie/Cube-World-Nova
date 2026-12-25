#pragma once
#include "cube/WickCombat.h"

// The small score for each combatant is authored independently of its race.
// Each instruction is one committed action, including its recovery. In particular,
// following up a block does not skip a second attack's tell.
namespace cube::wick::fight {
enum Move {
    Wait, Rise, Molt, Stagger, Brace, Slip,
    Slash, Backcut, Pierce, Rush, Wheel, Crush, Bite, Pounce, Reprisal,
    Arrow, Draw, Volley, Hex, Fog, Torrent, Grave, Coin, Seams, Dive,
    Hook, Fork, Rime, Halo, Inward, Cell, Hammerfall, Bell, Choir, Flame, Eclipse,
    MoveCount
};
struct Timing {
    Pose pose;
    int wind,rest;
    float range; // start distance, before body-size allowance
    float power; // relative to the uncharged cut
};
constexpr Timing motion[]={
    {Pose::Idle,0,0,0,0},
    {Pose::Waken,2300,0,0,0},
    {Pose::Transform,1450,0,0,0},
    {Pose::Recoil,580,0,0,0},
    {Pose::Guard,1180,0,8,0},
    {Pose::Displace,620,0,34,0},
    {Pose::Cut,430,270,3.7f,1},
    {Pose::Reverse,360,410,4,1},
    {Pose::Lunge,550,380,6,1.12f},
    {Pose::Charge,770,660,13,1.44f},
    {Pose::Sweep,740,560,6,1.32f},
    {Pose::Slam,1060,930,6,1.82f},
    {Pose::Cut,390,365,4,1},
    {Pose::Leap,820,570,11,1.3f},
    {Pose::Reverse,420,690,6,1.34f},
    {Pose::Shoot,540,530,27,.94f},
    {Pose::Shoot,1060,780,33,1.45f},
    {Pose::Shoot,840,830,27,.76f},
    {Pose::Cast,720,550,25,1.03f},
    {Pose::Cast,1050,780,24,1.23f},
    {Pose::Breath,910,700,14,1.44f},
    {Pose::Slam,1180,980,20,1.65f},
    {Pose::Slam,880,710,12,1.34f},
    {Pose::Reverse,960,620,25,1.41f},
    {Pose::Leap,1150,880,17,1.72f},
    {Pose::Lunge,830,410,17,.83f},
    {Pose::Sweep,990,780,23,1.51f},
    {Pose::Cast,1030,600,29,1.19f},
    {Pose::Cast,950,680,19,1.32f},
    {Pose::Cast,1190,1210,22,1.11f},
    {Pose::Slam,1220,850,28,1.61f},
    {Pose::Slam,1000,1050,21,1.28f},
    {Pose::Cast,1120,740,30,1.52f},
    {Pose::Cast,1290,1080,31,1.49f},
    {Pose::Breath,1190,820,20,1.64f},
    {Pose::Cast,1510,1320,29,1.97f}
};
static_assert(sizeof motion / sizeof *motion==MoveCount);
struct Pattern {
    Move open[8], late[8];
    int threshold; // percentage remaining when the second phase starts
};
constexpr Pattern patterns[]={
    {{Slash,Crush,Backcut,Wheel,Crush},{Grave,Slash,Backcut,Crush,Grave,Wheel},56},                   // Vale
    {},
    {{Brace,Slash,Pierce,Coin,Wheel},{Seams,Brace,Wheel,Coin,Rush,Slash,Backcut},57},                // Regent
    {{Pierce,Rush,Dive,Wheel},{Dive,Pierce,Pierce,Slip,Rush,Dive,Wheel},61},                         // Osprey
    {{Slash,Backcut,Slip,Pierce,Slash},{Seams,Slip,Slash,Backcut,Pierce,Backcut,Seams},55},           // Nell
    {{Pounce,Bite,Torrent,Bite},{Fog,Pounce,Bite,Bite,Torrent,Dive},64},                            // Maw
    {{Wheel,Hook,Crush,Pierce},{Fork,Hook,Wheel,Backcut,Fork,Crush},58},                           // Toll
    {{Rime,Hex,Slip,Torrent,Halo},{Inward,Hex,Rime,Torrent,Slip,Inward,Rime},60},                   // Winterglass
    {{Hook,Crush,Wheel,Hook,Pierce},{Cell,Hook,Crush,Coin,Cell,Wheel},54},                          // Jude
    {{Brace,Crush,Rush,Slash},{Hammerfall,Brace,Wheel,Crush,Hammerfall,Rush},59},                    // Anvil
    {{Bell,Hex,Halo,Slip,Bell},{Choir,Bell,Slip,Halo,Hex,Choir,Inward},60},                         // Rain
    {{Wheel,Dive,Flame,Bite},{Flame,Fork,Dive,Wheel,Flame,Backcut,Flame},65},                       // Plume
    {{Slash,Backcut,Grave,Pierce,Wheel},{Inward,Rush,Slash,Slip,Seams,Backcut,Dive},70},             // Witness
    {},
    {{Pierce,Rush,Slash},{},0},                                                                  // Root Lancer
    {{Slip,Slash,Backcut},{Pierce,Backcut,Slip,Rush},42},                                          // Mourner
    {{Brace,Slash,Wheel},{},0},                                                                  // Die Warden
    {{Arrow,Draw,Slip},{},0},                                                                    // Assayer
    {{Rush,Wheel,Pierce},{},0},                                                                  // Wind Pike
    {{Crush,Coin,Slash},{},0},                                                                   // Keep Breaker
    {{Slash,Backcut,Pierce},{},0},                                                               // Rag Cutter
    {{Volley,Slip,Arrow},{},0},                                                                  // Stringer
    {{Pounce,Bite},{Bite,Bite,Pounce,Torrent},44},                                                // Reed Toad
    {{Fog,Hex,Slip},{},0},                                                                       // Fen Doctor
    {{Brace,Pierce,Wheel},{},0},                                                                 // Keel Walker
    {{Pierce,Hook,Slip,Backcut},{},0},                                                           // Drowned Page
    {{Rime,Slip,Hex},{},0},                                                                      // Ice Scribe
    {{Draw,Arrow,Slip},{},0},                                                                    // Glaze Scout
    {{Hook,Crush,Wheel},{},0},                                                                   // Bolt Giant
    {{Slash,Slip,Backcut,Slash},{},0},                                                           // Razor Bailiff
    {{Brace,Rush,Slash},{},0},                                                                   // Coal Bearer
    {{Hammerfall,Crush,Coin},{},0},                                                              // Ingotsmith
    {{Pierce,Wheel,Hook},{},0},                                                                  // Font Lancer
    {{Bell,Slip,Hex},{},0},                                                                      // Rain Cantor
    {{Bite,Flame,Pounce},{},0},                                                                  // Cliff Whelp
    {{Slip,Volley,Draw},{},0},                                                                   // Quill Archer
    {{Backcut,Slash,Slip},{Rush,Slip,Backcut,Wheel},48},                                           // Far Shadow
    {{Pierce,Backcut,Slip,Slash},{},0},                                                          // Half Light
    {{Brace,Crush,Rush},{},0},                                                                   // Sluice Guard
    {{Hex,Halo,Bell,Slip},{},0}                                                                  // Well Diviner
};
constexpr Move lastSea[]={Choir,Rush,Slash,Backcut,Eclipse,Slip,Grave,Inward};
constexpr int castSize=sizeof patterns / sizeof *patterns;
#ifdef CUBE_SERVER
// Read-only inspection in the offline server survey. This is never put on the wire.
struct Sample {
    Move move=Wait;
    int elapsed=0,wind=0;
    long long focus=0;
};
bool sample(const Creature &,Sample &);
#endif

inline Move instruction(int id,int phase,unsigned step) {
    const Move *sequence=phase==3?lastSea:phase==2?patterns[id].late:patterns[id].open;
    unsigned n=0;
    while(n<8 && sequence[n]!=Wait)++n;
    return n?sequence[step%n]:Wait;
}
inline int boundary(int id, int phase) {
    return phase==1?patterns[id].threshold:(id==12 && phase==2?33:0);
}
struct Gauge {int total,left;float fill;};
// Split the native gauge on the actual health cuts used by wound(), even
// when scaling for a new attacker changes the pool during the encounter.
inline Gauge health(int id,float hp,float full) {
    if(id<0 || id>=Count || !patterns[id].threshold || !(hp>0) || !(full>0))return {};
    const int total=id==12?3:2;
    float high=full;
    for(int current=1;current<=total;++current) {
        const float low=full*boundary(id,current)*.01f;
        if(hp>low+.001f || current==total) {
            const float fill=(hp-low)/(high-low);
            return {total,1+total-current,fill<0?0:fill>1?1:fill};
        }
        high=low;
    }
    return {};
}
inline bool ambush(int id) {
    return id==15 || id==22 || id==25 || id==29 || id==36;
}
inline bool elusive(int id) {
    return id==4 || id==12 || id==20 || id==29 || id==36 || id==37;
}
inline bool arrow(Move m) {return m==Arrow || m==Draw || m==Volley;}
inline bool travel(Move m) {return m==Rush || m==Dive || m==Pounce;}
inline bool spell(Move m) {
    return m==Hex || m==Fog || m==Torrent || m==Rime || m==Halo || m==Inward ||
           m==Bell || m==Choir || m==Flame || m==Eclipse || m==Hammerfall;
}
}
