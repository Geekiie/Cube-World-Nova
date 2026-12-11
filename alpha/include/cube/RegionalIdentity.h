#pragma once
#include "cube/WollayLands.h"
#include "plasma/Vector.h"
#include <string>

// Regional identity. Every market territory (one regional seat and the lands
// that send their freight to it, see seatIndex) keeps a name, a banner colour
// and a roof hue of its own. The seat and its supporting towns share them, so
// a traveller can tell from the awnings and tiles which seat's country they
// are in, and the next territory along the band looks different. A pure
// function of the world seed and position: identical on host and guests.
namespace cube::wollay::identity {
using Color=plasma::Vector<3,unsigned char>;
struct Palette { unsigned key=0; Color banner{}, roof{}; };

inline unsigned territory(int seed,int x,int y) {
    const Land land=landAt(seed,x,y,true,true);
    int across=0;
    const int index=seatIndex(unsigned(seed),land,across);
    // Seats stand at index 3g; the lands either side of a seat are its own.
    const int group=floorLand(index+1,3);
    return landHash(unsigned(seed)^0x49444e54u,group,across)|1u;
}
inline Palette palette(unsigned key) {
    // Heraldic dyes and regional roofing: madder, woad, weld, oak gall, sloe,
    // verdigris, ochre, heather. The roof hues avoid the civic palette's extremes.
    static const Color banners[8]={{168,52,44},{52,78,140},{196,160,52},{92,64,44},
                                    {96,52,104},{58,128,112},{186,112,48},{140,84,122}};
    static const Color roofs[6]={{132,70,56},{78,92,112},{92,108,82},{120,96,70},{150,104,80},{96,84,98}};
    Palette r;r.key=key;
    r.banner=banners[(key>>5)%8u];
    r.roof=roofs[(key>>11)%6u];
    return r;
}
inline std::wstring name(unsigned key) {
    static const wchar_t *heads[]={L"Ash",L"Bram",L"Cor",L"Dun",L"Eld",L"Fen",L"Gar",L"Hal",L"Ivy",L"Kes",L"Lor",
        L"Mor",L"Nar",L"Orr",L"Pell",L"Quen",L"Ros",L"Sar",L"Tam",L"Ulm",L"Ver",L"Wyn"};
    static const wchar_t *tails[]={L"mark",L"vale",L"reach",L"hold",L"moor",L"wick",L"dale",L"fold",L"march",L"ley"};
    return std::wstring(L"the ")+heads[(key>>17)%22u]+tails[(key>>23)%10u];
}
inline Color blend(const Color &base,const Color &tint,int parts,int of) {
    Color out;
    for(int k=0;k<3;++k)out[k]=static_cast<unsigned char>((int(base[k])*(of-parts)+int(tint[k])*parts)/of);
    return out;
}
}
