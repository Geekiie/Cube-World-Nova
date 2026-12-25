#pragma once
#include "cube/Frontier.h"

namespace cube::wollay {
// Wild countries preserve the original five commerce families for town
// stock, network tickets and existing characters. Every visual consumer
// gets the same single-byte habitat for a country, even on distant tiles.
enum WildBiome : unsigned char { NoWildBiome, Frostbloom, Emberpine };
enum class WildForm : unsigned char {
    None, Vale, Willows, Winterberry, Sunveil, Starwake,
    Highlands, Copperfern, Redbraid, Saffron, Suncoal
};
enum class Aspect : unsigned char { Open, Basin, Steps, Ridge, Crags };
struct CountryLook {
    WildBiome kind;
    Aspect form;
    const wchar_t *name;
    // Root wood, canopy shadow, growing tips, flowering clusters, ground wash.
    unsigned bark, shade, tips, bloom, turf;
};
inline const CountryLook &wildLook(WildForm h)
{
    using A = Aspect;
    static constexpr CountryLook looks[] = {
        {NoWildBiome,A::Open,L"",                   0,0,0,0,0},
        {Frostbloom,A::Open, L"Frostbloom Vale",     0x837b94,0x668aa8,0xc8e9f2,0xf6b7d2,0xa9c8d5},
        {Frostbloom,A::Basin,L"Rimewillow Dell",     0x547581,0x497b88,0xa4e2df,0xd3f9f3,0x70a9ab},
        {Frostbloom,A::Steps,L"Winterberry Steps",   0x695370,0x686b97,0xcfceda,0xf05f77,0xad99b8},
        {Frostbloom,A::Ridge,L"Sunveil Slopes",      0x977876,0xa18bb4,0xf4cfcd,0xffe0a4,0xd8bbc0},
        {Frostbloom,A::Crags,L"Starwake Crags",      0x4a455c,0x4e5380,0x92c5ee,0xb3faef,0x888cb1},
        {Emberpine,A::Open,  L"Emberpine Highlands", 0x533b36,0x623c37,0xd77238,0xffbc43,0x8e6038},
        {Emberpine,A::Basin, L"Copperfern Basin",    0x603e34,0x365955,0x76a16d,0xe79a48,0x6f8547},
        {Emberpine,A::Steps, L"Redbraid Steps",      0x512e2b,0x75272a,0xc95538,0xff8962,0xa25847},
        {Emberpine,A::Ridge, L"Saffron Ridge",       0x775038,0x825333,0xe7a034,0xffdf77,0xb38543},
        {Emberpine,A::Crags, L"Suncoal Peaks",       0x392c38,0x522b3d,0xbd4832,0xffad5a,0x644452},
    };
    static_assert(sizeof(looks)/sizeof(*looks) == unsigned(WildForm::Suncoal)+1);
    return looks[unsigned(h)];
}
inline float wildChannel(unsigned rgb,int ch) { return float((rgb>>(16-8*ch))&255u); }

// Draw once, at the country site. A moving player, the age of a save and
// the order in which cell neighbours stream can never move a frontier.
inline WildForm wildHabitat(unsigned key,int x,int y,unsigned draw)
{
    const unsigned heat=(key>>14)%101u, wet=key%101u;
    const bool cold=heat>=9 && heat<=23 && wet>=47 && wet<=87;
    const bool pine=heat>=41 && heat<=56 && wet>=42 && wet<=80;
    if(!cold && !pine)return WildForm::None;
    const int d=frontier::distance(x,y);
    if(d<1)return WildForm::None;
    // Occupy about 3% of all countries near home, reaching about 6% far
    // away. Keep the original climate in the rest, including near villages.
    if(d<100 && int(draw%200u)>=100+d)return WildForm::None;
    const int unlocked=1+(d>=8)+(d>=24)+(d>=55)+(d>=100);
    const int form=int((draw>>12)%unsigned(unlocked));
    return WildForm(unsigned(cold?WildForm::Vale:WildForm::Highlands)+form);
}
}
