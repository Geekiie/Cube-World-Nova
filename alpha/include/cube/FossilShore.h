#pragma once
#include "cube/WollayLands.h"
#include "cube/Block.h"
#include <algorithm>
#include <cmath>

namespace cube::fossil_shore {
enum Layer { Turf, Silt, Broad, Small, Ripple };
constexpr int West=-58,East=-16,South=-47,North=10;
inline bool ground(int type) {
    return type==BlockGrass || type==BlockSand || type==BlockGround || type==BlockRock;
}
// A step has a heel and three separate toes. The two gaits face the same way.
inline bool toe(int x,int y,bool little) {
    static constexpr const char *large[]={"..xx...","..xxx..",".xxxxx.","xx.x.xx","x..x..x","...x..."};
    static constexpr const char *small[]={".x.","xxx","x.x"};
    int col=x+(little?1:3),row=y+(little?1:2);
    return row>=0 && col>=0 && row<(little?3:6) && col<(little?3:7) &&
           (little?small[row][col]:large[row][col])=='x';
}
inline Layer layer(unsigned key,int u,int v) {
    if(u<West || u>East || v<South || v>North)return Turf;
    const int shift=(key&1u)?2:-2;
    const int along=(key&2u)?-36-v:v;
    for(int i=0;i<5;++i) {
        const int center=-28+shift+(i&1?2:-2)+(i>2?1:0);
        if(toe(u-center,along-(-37+9*i),false))return Broad;
    }
    for(int i=0;i<9;++i) {
        const int center=-38+shift+(i&1?1:-1)-(i>4?1:0);
        if(toe(u-center,along-(-37+5*i),true))return Small;
    }
    const float rx=float(u+49),ry=float(along+21);
    if(rx*rx/35.f+ry*ry/96.f<=1.f) {
        const int crest=along+int(std::floor(rx*.36f+.025f*rx*rx));
        if((crest%4+4)%4==0)return Ripple;
        return Silt;
    }
    const float x=(u+33-shift)/12.f,y=(along+18)/30.f;
    const int rough=int(wollay::landHash(key^0x73696c74u,u/3,v/3)%15u);
    return x*x+y*y<.93f+.018f*rough?Silt:Turf;
}
inline Block stone(Layer kind,unsigned key,int x,int y) {
    constexpr unsigned char tones[][3]={{0,0,0},{147,131,111},{150,109,71},{130,103,79},{164,145,115}};
    const int n=int(wollay::landHash(key,x,y)%9u)-4;
    return Block({static_cast<unsigned char>(tones[kind][0]+n),static_cast<unsigned char>(tones[kind][1]+n),
                  static_cast<unsigned char>(tones[kind][2]+n)},BlockRock);
}
inline Layer identify(const Block &b) {
    if(b.blockType()!=BlockRock)return Turf;
    for(Layer kind:{Broad,Small,Ripple}) {
        auto tint=stone(kind,0,0,0);
        if(int(b.color[0])-b.color[1]==int(tint.color[0])-tint.color[1] &&
           int(b.color[1])-b.color[2]==int(tint.color[1])-tint.color[2] &&
           std::abs(int(b.color[0])-int(tint.color[0]))<=8)return kind;
    }
    return Turf;
}
}
