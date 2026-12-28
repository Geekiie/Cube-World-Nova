#pragma once
#include "RealmPlan.h"
namespace cube::wollay::realms::country {
constexpr int Sea=60, Grade=74;
struct Ground {
    int top, road, parcel;
    float wet;
    bool causeway;
};
inline float ramp(float n) {n=std::clamp(n,0.f,1.f);return n*n*(3.f-2.f*n);}
inline float field(unsigned key,int x,int y,int size) {
    int i=(x+8192)/size,j=(y+8192)/size;
    const float u=ramp(float(x+8192-i*size)/size),v=ramp(float(y+8192-j*size)/size);
    auto sample=[&](int a,int b){return float(dice(key,a,b)>>16)/32767.f-1.f;};
    return (1-v)*((1-u)*sample(i,j)+u*sample(i+1,j))+v*((1-u)*sample(i,j+1)+u*sample(i+1,j+1));
}
inline int nearest(const int *grid,int x) {
    int k=0;
    while(k<4 && 2*x>(grid[k]+grid[k+1])*256)++k;
    return k;
}
// A bend ends in a straight run at each village. Number the span from
// its lower endpoint, even where a zone border passes through the curve.
inline int bend(const int *grid,int k,int x,unsigned salt) {
    if(x<grid[0]*256 || x>grid[4]*256)return 0;
    if(x<grid[k]*256)--k;
    if(k==4)return 0;
    const int span=(grid[k+1]-grid[k])*256;
    const float t=std::clamp(float(x-grid[k]*256-128)/(span-256),0.f,1.f);
    const unsigned h=dice(salt,k,118);
    const float belly=4.f*t*(1-t);
    return int(std::round(((h&1)?1.f:-1.f)*(41+int(h%69))*belly*belly*
        ((h&2)?(2.f*t-1.f)*2.6f:1.f)));
}
inline int plotSize(int site) {return site==0?102:site==1?74:site==2?56:site<10?62:0;}
inline Ground ground(const Plan &p,int a,int b) {
    auto q=p.local(a,b);
    int x=q.x,y=q.y;
    const int rim=(std::max)(std::abs(x),std::abs(y));
    const int i=nearest(p.rows,x),j=nearest(p.cols,y);
    const int u=x-p.rows[i]*256,v=y-p.cols[j]*256,r=(std::max)(std::abs(u),std::abs(v));
    const int site=p.kind(i,j),size=plotSize(site);
    int along=std::abs(v-bend(p.rows,i,x,p.key+j));
    int across=std::abs(u-bend(p.cols,j,y,p.key+71+i));
    // No straight tracks leading off the map. The outer loop links the
    // headlands and the inner highway visits two satellite settlements.
    along=(std::max)(along,std::abs(x)-2048);across=(std::max)(across,std::abs(y)-2048);
    const int dist=(std::min)(along,across);
    int road=j==2 && along<=5?2:dist<=3?1:0;
    unsigned seed=p.key;
    float hills=field(seed,a,b,360), valley=field(seed+1,a,b,179);
    float rough=field(seed+2,a,b,55),wet=field(seed+3,a,b,137);
    float broad=field(seed+4,a,b,728);
    float level=14.f;
    switch(p.style) {
    case 0: level=9+34*hills+31*broad-33*ramp(1-std::abs(valley)*6);break;
    case 1: level=80*std::abs(hills+.36f*broad)-14+10*valley;break;
    case 2: level=5+15*std::floor((hills+.35f*broad)*3+1.2f)+5*valley;break;
    case 3: level=-7+39*hills+26*valley+19*broad;break;
    case 4: level=44-65*std::abs(hills)+32*valley+30*broad;break;
    case 5: level=2+12*hills-9*valley+34*ramp((broad-.15f)*3);break;
    case 6: level=26+57*hills-40*ramp(1-std::abs(valley)*4)+13*rough;break;
    case 7: level=5+65*hills*hills+20*broad-18*wet;break;
    case 8: level=28+56*broad+45*std::abs(valley)-48*ramp(1-std::abs(hills)*6);break;
    default:level=18+32*broad-25*wet+11*valley;break;
    }
    level+=5*rough+1.9f*field(seed+5,a,b,19);
    // Outer waters, then a weathered rim above the sea. The ring is a
    // geographic boundary even at maximum glider height (see stayInside).
    level+=( -12.f-level)*ramp(float(rim-2370)/430);
    level+=(180+58*hills+31*rough)*ramp(float(rim-2830)/240);
    const float clear=size?ramp(float(r-size)/60):1.f;
    const float edge=ramp(float(dist-6)/74);
    const int ground=std::clamp(Sea+int(std::round(level)),36,310);
    // Every road, bridge and market runs at the same engineering grade.
    // The verges follow the local landscape and never force a jump.
    const bool bridge=ground<Sea-2 && dist<=6 && (size==0 || r>size+18);
    const int top=bridge?ground:int(std::round(Grade+(ground-Grade)*edge*clear));
    return {top,road,size && r<=size?site:10,wet,bridge};
}
}
