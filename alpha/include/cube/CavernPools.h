#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

namespace cube::cavern_pools {
// Lighting is a view of the existing floor. All placement coordinates stay in
// the small, signed grid frame until TownDepths converts them to Fixed.
enum Role { Flame, Lantern, Primary, Secondary, Water, Lava, Shaft, Keeper, Fixture };
struct Source { int x,y,z; Role role; unsigned rgb=0; int priority=0; };
struct Pool { Source at; float radius; float r,g,b; };
constexpr int Limit=40;
enum Motion { Still, Leaf, Tide, Cinder, Spore, Prism };
struct Style {
    int look;
    unsigned main,accent;
    float key,haze,reach;
    Motion motion;
    int azimuth; // horizontal direction of the dominant light, degrees
};

// The two lamps are chosen for how they mix with the local stone. A bright
// mineral highlight and reflected water, for example, have different spectra.
inline const Style &style(int look,int theme) {
    static constexpr Style rooms[]={
        { 0,0xc8fa64,0x47dcb7,1.04f,.134f,1.06f,Leaf,   34}, // Overgrown
        { 4,0x98dfff,0xffba70,1.12f,.127f,1.03f,Tide,  142}, // Dripstone
        { 8,0xffdb52,0x57d9ef, .93f,.081f, .87f,Spore,  68}, // Firefly
        { 9,0xff9776,0xb9ff9c,1.09f,.141f, .99f,Spore, -62}, // Mushroom
        {10,0xffeda8,0x86deff,1.19f,.174f,1.09f,Still, 118}, // Limestone
        {11,0x44ffcb,0x77b6ff, .98f,.085f, .94f,Spore,  22}, // Glowworm
        {12,0xffaa54,0xb5dd66, .97f,.097f, .90f,Leaf, -144}, // Mudroot
        {13,0xff9c30,0xffed91,1.04f,.133f,1.02f,Prism,  46}, // Amberstone
        {17,0xff641e,0x8ecae9,1.01f,.124f, .96f,Cinder,-35}, // Brass
        {18,0x55eee7,0xffcd86,1.04f,.154f,1.08f,Tide,  133}, // Stillwater
        {24,0xff852d,0xffcf6d,1.02f,.103f, .91f,Cinder, 72}, // Warren
        {25,0x9693ff,0x74d7e1, .92f,.078f, .85f,Still, 167}, // Roost
        {26,0xffb323,0xc8ff55,1.03f,.112f, .94f,Spore, -50}, // Hive
        {27,0xfff8c8,0x7cf1e7,1.16f,.189f,1.15f,Still,  27}, // Salt
        {28,0x37caff,0x837cff, .95f,.092f,1.11f,Tide, -126}, // Sunless River
        {33,0xc3f54e,0xffaf56,1.03f,.105f, .91f,Leaf,   58}, // Thornroot
        {34,0xd974ff,0x6aeaff,1.05f,.123f, .99f,Prism, -32}, // Geodes
        {35,0x76e2d6,0xffab53, .96f,.094f, .92f,Tide,  115}, // Catacombs
        {44,0xff5719,0xffad3a,1.00f,.144f,1.06f,Cinder, 19}, // Magma
        {45,0x87edff,0xbfa5ff,1.17f,.179f,1.10f,Prism,-132}, // Frozen
        {47,0x47edc8,0x70b5ff,1.05f,.133f,1.01f,Tide, -67}, // Sunken City
        {49,0xf770d8,0x7df2cb, .95f,.124f,1.12f,Spore,  74}, // Fungal
        {52,0x71ffbd,0xf6954c, .95f,.098f, .88f,Spore,-115}, // Haunted
        {53,0xffda8d,0xeb94ff,1.15f,.171f,1.03f,Prism, 153}, // Glass
        {64,0xff5699,0x32f6fc,1.12f,.151f,1.04f,Tide,  -37}, // Coral
        {65,0x87ff65,0xb981ff, .91f,.083f, .90f,Spore, 124}, // Witchlight
        {67,0xffbb68,0x8dd5b5,1.06f,.113f,1.08f,Cinder,-27}, // Troll
        {68,0xff7933,0xffde83, .99f,.102f, .85f,Cinder, 43}, // Labyrinth
        {71,0xb9acff,0xa8eeed,1.01f,.116f, .92f,Still,-148}, // Silkweb
        {72,0xa65aff,0x39eecf, .90f,.071f, .89f,Spore, 157}, // Void
        {76,0x86dfff,0xf394ff,1.09f,.151f,1.16f,Prism,  58}, // Crystal
        {77,0xff3916,0xffc235,1.03f,.154f,1.13f,Cinder,-74}, // Heart
        {78,0x78c5fc,0x97efa6, .94f,.098f,1.06f,Still, 117}, // Necropolis
        {81,0xffde9a,0x89b8d4,1.08f,.139f,1.18f,Still, -24}, // Titans
        {85,0xff3657,0xffad6b, .92f,.084f, .92f,Cinder, 66}, // Vampire
        {87,0x62e3ff,0xd186ff, .99f,.097f, .93f,Prism,-155}, // Library
        {95,0x8df9ff,0xaabaff,1.22f,.197f,1.12f,Prism,  31}, // Glacial
        {96,0x5e71ff,0x29e4ee, .93f,.084f,1.09f,Tide, 141}, // Kraken
        {98,0x8da3ff,0xff9556,1.03f,.125f,1.07f,Prism, -48}, // Starfall
        {99,0xffdc61,0x68ffad,1.11f,.155f,1.13f,Leaf,  127}  // Worldroot
    };
    static constexpr Style galleries[]={
        {-1,0x97beff,0xd989ff,1.09f,.128f,1.04f,Prism,53},
        {-1,0xffab52,0x9bd3ff,1.06f,.115f, .97f,Cinder,-31},
        {-1,0x60ddf5,0x74ffd7,1.11f,.136f,1.08f,Tide,147},
        {-1,0xb4ed72,0x62e4b6,1.04f,.112f, .96f,Leaf,-125},
        {-1,0xff6829,0xffbd54,1.02f,.138f,1.04f,Cinder,65},
        {-1,0x94c4f7,0xffb672,1.00f,.096f, .94f,Still,119}
    };
    for(const auto &v:rooms)if(v.look==look)return v;
    return galleries[theme>=0 && theme<6?theme:0];
}

inline float channel(unsigned rgb,int k) {return float((rgb>>(16-k*8))&255u)/255.f;}
inline unsigned phase(int x,int y) {
    const unsigned h=unsigned(x)*0x9e3779b9u+unsigned(y)*0x85ebca77u;
    return (h^(h>>16))*0x7feb352du;
}
inline float fade(float square) {
    if(square<=48.f*48.f)return 1.f;
    if(square>=84.f*84.f)return 0.f;
    const float t=(std::sqrt(square)-48.f)/36.f;
    return 1.f-t*t*(3.f-2.f*t);
}
inline float pulse(const Style &s,unsigned seed,int clock) {
    // Whole cycles on wrap. Local clocks can be large on a long co-op visit.
    const float t=float(unsigned(clock)%64000u)*.00009817477f;
    const float p=float(seed&1023u)*.006135923f;
    switch(s.motion) {
    case Leaf:   return .96f+.04f*std::sin(7*t+p);
    case Tide:   return .94f+.042f*std::sin(11*t+p)+.018f*std::cos(19*t-p);
    case Cinder: return .95f+.031f*std::sin(53*t+p)+.019f*std::sin(97*t+p);
    case Spore:  return .93f+.07f*std::cos(9*t+p);
    case Prism:  return .97f+.03f*std::sin(16*t+p);
    default:     return 1.f;
    }
}
inline Pool radiance(const Style &s,const Source &a) {
    const unsigned key=phase(a.x,a.y);
    unsigned color=s.main;
    float radius=18.f,power=1.30f;
    switch(a.role) {
    case Flame:   color=0xff8a38;radius=18.f;power=1.38f;break;
    case Lantern: color=0xffce83;radius=15.f;power=1.19f;break;
    case Secondary: color=s.accent;radius=17.f;power=1.16f;break;
    case Water:   color=s.motion==Tide?s.accent:0x50cfea;radius=17.f;power=1.02f;break;
    case Lava:    color=0xff4e12;radius=19.f;power=1.43f;break;
    case Shaft:   color=key%4u==0?s.main:s.accent;radius=22.f;power=.88f;break;
    case Keeper:  color=(key&1)?s.main:s.accent;radius=23.f;power=1.13f;break;
    case Fixture: color=a.rgb?a.rgb:s.main;radius=16.f;power=1.28f;break;
    default: break;
    }
    const float size=radius*s.reach*(.94f+.012f*float(key%11u));
    const float r=channel(color,0),g=channel(color,1),b=channel(color,2);
    const float gain=power/(std::max)({r,g,b,.001f});
    return {a,std::clamp(size,12.f,26.f),r*gain,g*gain,b*gain};
}

// Stable selection takes place once on a floor change. Choose a whole
// cluster's strongest source before looking at the camera, so moving from
// one chunk to the next cannot move the centre of a pool.
inline void arrange(const Style &s,std::vector<Source> &seeds,std::vector<Pool> &out) {
    out.clear();
    if(seeds.empty())return;
    std::stable_sort(seeds.begin(),seeds.end(),[](const Source &a,const Source &b) {
        if(a.priority!=b.priority)return a.priority>b.priority;
        return phase(a.x,a.y)<phase(b.x,b.y);
    });
    int left=seeds[0].x,right=left,bottom=seeds[0].y,top=bottom;
    for(const auto &a:seeds) {
        left=(std::min)(left,a.x);right=(std::max)(right,a.x);
        bottom=(std::min)(bottom,a.y);top=(std::max)(top,a.y);
    }
    constexpr int tile=24;
    const int nx=(right-left)/tile+1,ny=(top-bottom)/tile+1;
    std::vector<int> heads(size_t(nx)*ny,-1),next;
    next.reserve(seeds.size());
    for(const auto &a:seeds) {
        const int i=(a.x-left)/tile,j=(a.y-bottom)/tile;
        const Pool pool=radiance(s,a);
        bool free=true;
        for(int y=(std::max)(0,j-1);free && y<=(std::min)(ny-1,j+1);++y)
            for(int x=(std::max)(0,i-1);free && x<=(std::min)(nx-1,i+1);++x)
                for(int k=heads[y*nx+x];k>=0;k=next[k]) {
                    const auto &b=out[k];
                    const int dx=b.at.x-a.x,dy=b.at.y-a.y;
                    const float gap=std::clamp(.54f*(pool.radius+b.radius),18.f,24.f);
                    if(dx*dx+dy*dy<gap*gap) {free=false;break;}
                }
        if(!free)continue;
        next.push_back(heads[j*nx+i]);
        heads[j*nx+i]=int(out.size());
        out.push_back(pool);
    }
}
} // namespace cube::cavern_pools
