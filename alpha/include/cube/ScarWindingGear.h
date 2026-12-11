#pragma once
#include "cube/UnderwayCountry.h"
#include <array>

namespace cube::scar_gear {
constexpr int gateX=81,stationX=84,rise=6;
struct Step {underway::Point place;int height;};
using Road=std::array<Step,6>;
inline Road northern(int district,unsigned seed) {
    // The old west return and east guardian remain on the original grade.
    // Broad and narrow plateaux reach the rim at different elevations.
    const int cut=int((seed>>7)%11)-5;
    const int crest=7+(district*3+int(seed%5))%7;
    return {{{{-68,41},0},{{-62+cut,63},3},{{-35+cut,73+district%5},crest-2},
             {{9+cut,80-district%4},crest},{{54+cut,61},crest/2},{{67,32},0}}};
}
struct Shelf {bool open=false;int ground=0,roof=0;bool tread=false;};
inline Shelf shelf(const Road &road,int x,int y) {
    if(y<28 || y>88 || x< -83 || x>82)return {};
    float best=1000;int grade=0;
    for(int i=1;i<int(road.size());++i){
        auto a=road[i-1],b=road[i];
        const auto reach=underway::segment(a.place,b.place,x,y);
        if(reach.distance>=best)continue;
        best=reach.distance;grade=int(std::lround(a.height+(b.height-a.height)*reach.along));
    }
    // A traveler stays on a seven-block-wide continuous running tread. Scree
    // below it leaves the lower gallery in view between stone buttresses.
    if(best>9.f)return {};
    const int edge=std::max(0,int(best)-3);
    return {true,grade-edge/2,24+grade+std::max(0,4-edge),best<4.f};
}
enum Part {Air,Timber,Iron,Bronze,Stone,Lamp,Weight,Stripe};
inline bool chamber(int x,int y){return x>=gateX-2 && x<=stationX+6 && std::abs(y)<=8;}
inline bool machinery(int x,int y){return x==gateX && std::abs(y)<=3 || x==gateX && y>=5 && y<=6;}
inline Part moving(int x,int y,int h,int frame){
    if(x!=gateX)return Air;
    if(std::abs(y)<=3){
        const int tooth=h-frame;
        if(tooth==2 || tooth==5)return Bronze;
        if((std::abs(y)%2==0 && tooth>=1 && tooth<=5) ||
           (std::abs(y)==3 && h>5+frame && h<=13))return Iron;
    } else if(y==5 || y==6) {
        const int weight=h-(8-frame);
        if(weight>=0 && weight<3)return weight==1?Stripe:Weight;
        if(weight>=3 && h<=13 && y==5)return Iron;
    }
    return Air;
}
inline Part frame(int x,int y,int h) {
    if(!chamber(x,y) || h<1 || h>15)return Air;
    const int a=std::abs(y);
    if(x==gateX && (a==4 || y==7) && h<=13)return h<3?Stone:h%6==0?Bronze:Timber;
    if(x==gateX && y>=-4 && y<=7 && h==14)return Timber;
    if(std::abs(x-gateX)<=1 && a<=3 && h>=12 && h<=13)return (y%2?Iron:Bronze);
    if(x==gateX-1 && a==4 && h==4)return Lamp;
    if(x==gateX+2 && a==4 && h<=3)return h==3?Bronze:Stone;
    if(x>=gateX+1 && x<=stationX+4 && a==4 && (h==2 || h==5))return Timber;
    if(x==stationX+4 && a==4 && h<=6)return h<3?Stone:Timber;
    return Air;
}
}
