#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace cube::underway {
constexpr int north=111;
struct Point {int x,y;};
struct Ground {bool open=false; int grade=0,roof=0,water=-99,trail=99;};
enum Material {Empty, Bedrock, Quartz, Clay, Moss, Silt, Timber, Copper, Calcite, Cap, Gill, Ember, Wick, Slate};
struct Place {Point p;int height;};
inline int wave(int t,int period) {
    const int k=(t%period+period)%period;
    return std::abs(k-period/2)-period/4;
}
inline int squared(int a,int b){return a*a+b*b;}
inline bool oval(int x,int y,Point p,int rx,int ry) {
    return std::int64_t(squared(x-p.x,0))*ry*ry+std::int64_t(squared(y-p.y,0))*rx*rx<=std::int64_t(rx)*rx*ry*ry;
}
struct Section {float distance,along;};
inline Section segment(Point a,Point b,int x,int y) {
    int dx=b.x-a.x,dy=b.y-a.y;
    float along=std::clamp(float((x-a.x)*dx+(y-a.y)*dy)/std::max(1,squared(dx,dy)),0.f,1.f);
    return {std::hypot(x-a.x-along*dx,y-a.y-along*dy),along};
}
// The two paths meet beyond the watershed. Each has its own continuous tread
// height, measured from the live original floor at the mouth.
struct Survey {
    int theme;unsigned seed;
    Point entry[2],bench[2],head;
    int entryHeight[2],shelfHeight[2];
};
inline Survey survey(int theme,unsigned seed,Point a,int az,Point b,int bz) {
    if(a.x>b.x){std::swap(a,b);std::swap(az,bz);}
    int bias=int(seed%9)-4;
    constexpr int shelves[6][4]={{-40,83,32,78},{-35,82,36,83},{-37,87,24,78},
        {-37,80,31,88},{-40,85,27,76},{-33,78,40,86}};
    return {theme,seed,{a,b},{{shelves[theme][0]+bias,shelves[theme][1]},
            {shelves[theme][2]+bias,shelves[theme][3]}},{bias,101+int((seed>>6)%4)},
            {az,bz},{4+theme%3,1+int((seed>>12)%3)}};
}
inline int stream(unsigned seed,int y) {
    return int((seed>>9)%7)-3+wave(y+int(seed%17),47)/2+wave(y+5,23)/3;
}
inline Ground shape(const Survey &s,int x,int y) {
    const int beginning=std::min(s.entry[0].y,s.entry[1].y)-3;
    if(y<beginning || y>north || std::abs(x)>61)return {};
    const int t=s.theme;
    const int river=std::abs(x-stream(s.seed,y));
    const int crestA=std::max(0,9-(std::abs(x-s.bench[0].x+5)+std::abs(y-s.bench[0].y-6))/4);
    const int crestB=std::max(0,8-(std::abs(x-s.bench[1].x-3)+std::abs(y-s.bench[1].y+4))/4);
    const int shelf=std::max(crestA,crestB);
    const int rib=wave(x+2*y+int(s.seed&15),37)/5;
    int grade=0,water=-99,roof=0;
    switch(t) {
    case 0:grade=shelf+rib-1;roof=23+wave(2*x-y,51)/6;break;
    case 1:grade=(river<8?-3:1+std::min(3,(river-8)/7))+crestA/2;roof=21+wave(y+3,46)/5;break;
    case 2:grade=std::clamp((river-11)/2,-5,4)+shelf/2;water=0;roof=25-std::abs(rib);break;
    case 3:grade=std::clamp((river-8)/2,-4,2)+shelf;water=0;roof=24+wave(x-y,41)/5;break;
    case 4:grade=shelf-std::max(0,5-river/2)+rib;roof=21+wave(x+y,49)/5;break;
    default:grade=(river<6?-3:river/8)+shelf/2+rib;roof=22+wave(2*x+y,53)/5;break;
    }
    float nearest=1000.f;
    int roadGrade=0;
    for(int i=0;i<2;++i) {
        auto trail=[&](Point a,int ah,Point b,int bh) {
            const auto leg=segment(a,b,x,y);
            if(leg.distance<nearest){nearest=leg.distance;roadGrade=int(std::lround(ah+(bh-ah)*leg.along));}
        };
        trail(s.entry[i],s.entryHeight[i],s.bench[i],s.shelfHeight[i]);
        trail(s.bench[i],s.shelfHeight[i],s.head,2);
    }
    const int rough=wave(y+int(s.seed%9),31)/4;
    bool open=nearest<4.5f || oval(x+rough,y,s.bench[0],17+t%3,18) ||
        oval(x-rough,y,s.bench[1],17+(t+1)%4,17) || oval(x,y,s.head,21,8);
    // Continuous water meanders between irregular low foothills. Rock noses
    // interrupt the direct horizon and open again at each bend.
    if(y>=69 && y<=101 && oval(x,y,{stream(s.seed,85),86},41,17))open=true;
    if(!open)return {};
    int edge=std::clamp(int(std::floor(nearest))-2,0,23);
    grade=std::clamp(grade,roadGrade-edge,roadGrade+edge);
    if(nearest<3.5f || grade>=water)water=-99;
    return {true,std::clamp(grade,-6,11),std::clamp(roof,grade+10,26),water,int(std::floor(nearest))};
}
inline Place fittedMarker(const Survey &s,int i) {
    constexpr int x[6][3]={{-23,13,34},{-24,12,40},{-23,5,33},
        {-23,7,41},{-26,7,37},{-23,8,38}};
    constexpr int y[3]={78,93,85}, heights[6][3]={{9,6,9},{8,8,7},{5,6,4},
        {8,5,11},{7,5,9},{7,7,7}};
    Point base={x[s.theme][i]+int(s.seed%7)-3,y[i]};
    for(int radius=0;radius<=9;++radius)for(int dy=-radius;dy<=radius;++dy)
        for(int dx=-radius;dx<=radius;++dx) {
            if(std::max(std::abs(dx),std::abs(dy))!=radius || base.y+dy<=73)continue;
            auto c=shape(s,base.x+dx,base.y+dy);
            if(c.open && c.trail>=6 && c.grade>=c.water && c.roof>=c.grade+heights[s.theme][i]+4)
                return {{base.x+dx,base.y+dy},heights[s.theme][i]};
        }
    return {base,std::max(7,heights[s.theme][i])};
}
inline Place marker(const Survey &s,int i) {
    struct Fit {bool valid=false;unsigned seed=0;int theme=-1;Place fitted[3]{};};
    thread_local Fit cache[32];
    auto &fit=cache[(s.seed^(s.seed>>11)^unsigned(s.theme*11))&31u];
    if(!fit.valid || fit.seed!=s.seed || fit.theme!=s.theme) {
        for(int k=0;k<3;++k)fit.fitted[k]=fittedMarker(s,k);
        fit.seed=s.seed;fit.theme=s.theme;fit.valid=true;
    }
    return fit.fitted[i];
}
struct Feature {int index,dx,dy,root,top;};
inline Feature feature(const Survey &s,int x,int y) {
    for(int i=0;i<3;++i) {
        const auto m=marker(s,i);
        int dx=x-m.p.x,dy=y-m.p.y;
        if(std::abs(dx)>8 || std::abs(dy)>7)continue;
        auto c=shape(s,m.p.x,m.p.y);
        if(c.open)return {i,dx,dy,c.grade,m.height};
    }
    return {-1,0,0,0,0};
}
inline Material structure(int theme,const Feature &f,int height,int ground,int trail) {
    if(f.index<0)return Empty;
    int x=f.dx,y=f.dy,h=height-f.root,top=f.top;
    int r=squared(x,y);
    if(height<=ground || h< -2 || h>top+5 || (trail<3 && height<ground+6))return Empty;
    if(!x && !y && h==top)return Wick;
    switch(theme) {
    case 0:{ // A splintered crystal fan, with its brightest fracture inside.
        int stem=std::min({std::abs(x)+std::abs(y),std::abs(x-h/3)+std::abs(y-2),std::abs(x+h/3)+std::abs(y+1)});
        if(h<=top && stem<=std::max(0,(top+1-h)/3))return h>=top-2?Calcite:Quartz;
        break;}
    case 1:{ // A counterweighted drum and two masonry axle sockets.
        int wheel=x*x+(h-5)*(h-5);
        if(std::abs(y)==2 && ((wheel>=13 && wheel<=24) || (wheel<20 && (!x || h==5))))return Copper;
        if(y*y<=16 && !x && h==5)return Timber;
        if(std::abs(y)==4 && std::abs(x)<=1 && h<=6)return Bedrock;
        if(x==0 && y==0 && h<=top)return Copper;
        break;}
    case 2: // Springs deposit offset curtains of calcite at the waterline.
        if(std::abs(x-wave(h,12)/3)<=1 && std::abs(y)<=3 && h<=top)return Calcite;
        if(std::abs(y+2)<=1 && h<=top-2 && std::abs(x)<=4-h/3)return Silt;
        break;
    case 3:{ // Tall stems, scalloped undersides, pale radial gills and crown.
        int rim=top>8?6:top>5?5:3;
        if(r<=3 && h<top)return Calcite;
        if(h==top && r<=rim*rim)return (x*y==0 || std::abs(x)==std::abs(y))?Gill:Cap;
        if(h>=top+1 && h<=top+3 && r<=(rim+1-(h-top))*(rim+1-(h-top)))return Cap;
        break;}
    case 4: // Riven scoria chimney with a slit of exposed ember.
        if(h<=top && std::max(std::abs(x),std::abs(y))<=std::max(1,(top+3-h)/3))
            return y<=0 && x==0 && h>2?Ember:Clay;
        break;
    default: // Three tilted folios of shale, keyed with silver mineral letters.
        if(h<=top && std::abs(x-h/4)<=1 && std::abs(y)<=3)return h==top-2 && (y&1)?Calcite:Slate;
        break;
    }
    return Empty;
}
inline Material soil(int theme,int x,int y,int grade,int water,int trail) {
    if(water>grade)return Silt;
    if(trail<=2)return theme==3?Clay:theme==2?Calcite:theme==5?Slate:Bedrock;
    switch(theme) {
    case 0:return wave(x+y,21)>3?Quartz:Slate;
    case 1:return wave(x-y,19)>3?Copper:Bedrock;
    case 2:return grade<2?Silt:Calcite;
    case 3:return grade>1?Moss:Clay;
    case 4:return grade<0?Slate:Clay;
    default:return wave(y+grade,22)>2?Calcite:Slate;
    }
}
// The bridge remains one voxel thick. Water flows freely under the arch
// and both feet rise out of the banks, where the deck meets the dry tread.
inline int bridge(unsigned seed,int x,int y) {
    int offset=x-stream(seed,87);
    if(std::abs(offset)>17 || std::abs(y-87-wave(offset+18,38)/5)>1)return -99;
    return 2+(17-std::abs(offset))/5;
}
inline Material floorLife(const Survey &s,int x,int y,int h,int grade,int trail) {
    if(trail<4 || y<73 || h<=grade || h>grade+6)return Empty;
    const int d=h-grade,cellX=(x+72)/13,cellY=y/13;
    unsigned key=s.seed^(unsigned(cellX)*0x9e3779b9u)^(unsigned(cellY)*0x85ebca6bu);
    key^=key>>15;
    int dx=x+72-(13*cellX+3+int(key%7)),dy=y-(13*cellY+3+int((key>>8)%7));
    int radius=squared(dx,dy);
    if(s.theme==3 && (key&3)!=0) {
        int stalk=2+int((key>>4)%4);
        if(!radius && d<stalk)return Calcite;
        if(d==stalk && radius<=5)return (dx+dy)%3?Cap:Gill;
        if(d==stalk+1 && radius<=1)return Cap;
    } else if(s.theme==0 && radius<=2 && d<=4-radius)return Quartz;
    else if(s.theme==2 && radius<=2 && d<=2 && grade<3)return Moss;
    else if(s.theme==4 && radius<=1 && d<=2)return Clay;
    else if(s.theme==5 && std::abs(dx)<=2 && !dy && d<=2)return Slate;
    return Empty;
}
// Each ancient trade occupies a different part of its southern relief.
// The works keep their original entrances, guardian yards and inscriptions.
struct Reach {Ground ground;int street=99;};
inline Reach oldRiver(unsigned seed,int district,int x,int y) {
    if(y> -34 || y< -87 || std::abs(x)>99)return {};
    constexpr int cut[10][4]={{-63,68,58,5},{-79,62,68,2},{-61,70,53,6},{-67,59,76,2},
        {-76,54,67,8},{-58,77,55,4},{-75,64,71,3},{-68,72,61,5},{-56,82,65,6},{-79,70,64,7}};
    auto &a=cut[district];int turn=int(seed%9)-4;
    const int depth=-y;
    Point home[2]={{-29+turn,36},{37+turn,37}},wall[2]={{a[0],a[2]},{a[1],a[2]-3}},head={turn,79};
    float nearest=100.f;int roadHeight=0;
    for(int i=0;i<2;++i) {
        int camp=i?1:a[3];
        auto take=[&](Point p,int z,Point q,int end) {
            auto path=segment(p,q,x,depth);
            if(path.distance<nearest){nearest=path.distance;roadHeight=int(std::lround(z+(end-z)*path.along));}
        };
        take(home[i],0,wall[i],camp);take(wall[i],camp,head,2);
    }
    int river=std::abs(x-stream(seed,depth)*2);
    bool bank=oval(x,depth,wall[0],19,15) || oval(x,depth,wall[1],19,16) ||
        oval(x,depth,head,29,8) || oval(x,depth,{turn,64},55,14);
    if(nearest>4.5f && !bank)return {};
    int ground=std::clamp((river-9)/3,-5,5)+wave(x+3*depth+district,43)/4;
    if(district==3 || district==4 || district==8)ground+=std::max(0,6-std::abs(x-wall[0].x)/4);
    int edge=std::max(0,int(nearest)-2);
    // At both mouths, meet the unmodified cave gently. Existing high terraces
    // remain intact and no running grade exceeds a block on either new tread.
    ground=std::clamp(ground,roadHeight-edge,roadHeight+edge);
    int water=(district==1 || district==2 || district==5 || district==7) && river<11 && nearest>3.5f && ground<0?0:-99;
    return {{true,ground,30+wave(x-depth+district*5,51)/4,water,int(nearest)},int(nearest)};
}
// Surviving infrastructure tells a different story at the far bend of each
// worked district. A trail clear for three standing travelers passes beside it.
inline Material remnant(unsigned seed,int district,int x,int y,int h,int trail) {
    if(y> -48 || trail<=3 || h<=0 || h>15)return Empty;
    int side=(seed&32u)?1:-1;
    int dx=x-side*(24+int(seed%9)),dy=y+65+int((seed>>6)%5);
    if(std::abs(dx)>18 || std::abs(dy)>7)return Empty;
    const int a=std::abs(dx),b=std::abs(dy);
    switch(district) {
    case 0: // An abandoned high cartway with timber bents and open space below.
        if(a<=17 && b<=2 && h==8)return Timber;
        if(a%8<=1 && b==2 && h<=8)return h<3?Bedrock:Timber;
        if(a<=17 && b==2 && h==9)return Copper;
        break;
    case 1: // Pairs of mooring piles and the landward rim of a silted slip.
        if((dx+18)%7==0 && b==4 && h<=6-a/8)return h==3?Copper:Timber;
        if(b==5 && h<=2 && a<13)return Silt;
        break;
    case 2: // A three-arched aqueduct. The open voussoirs reveal another bank.
        if(a<=17 && b<=2 && h>=9 && h<=10)return h==10?Calcite:Bedrock;
        if(a<=17 && b<=2 && h<9 && std::abs((dx+18)%12-6)>=std::min(4,9-h))return Calcite;
        break;
    case 3:
        if(a<=12 && a>=5 && b<=3 && (a==5 || a==12 || b==3) && h<15-a/4)
            return h%6==2 && dy<0?Ember:Clay;
        break;
    case 4: // Curved, fractured vertebrae, high enough to walk under.
        if(a<=15 && (dx+18)%7<=1 && std::abs(b-(7-h/2))<=1 && h<13)return Calcite;
        break;
    case 5: // A vane of dark stone pierced by three lenses at different heights.
        if(a<=13 && b<=1 && h<=9+a/5 && squared((dx+16)%9-4,h-6)>6)
            return h==7?Quartz:Slate;
        break;
    case 6:
        if(a<15 && b<4 && h==2+a/6)return Moss;
        if(a<15 && (dx+15)%6<=1 && std::abs(dy-h/3)<=1 && h<9)return Timber;
        break;
    case 7: // Conductors hang from bent uprights. Copper, porcelain and open air.
        if(a<=14 && (a==12 || a==1) && b<=1 && h<=12)return h%5==0?Calcite:Copper;
        if(a<12 && b==0 && h==9+a/5)return Copper;
        break;
    case 8:
        if(a<=14 && (b==4 || a>=13) && h<=3)return Bedrock;
        if(a<=13 && (dx+15)%5<=1 && b==2 && h<=7)return Copper;
        break;
    case 9:
        if(a<=14 && b<=3 && (a%9<2 || h>=8) && h<=10)return h==9?Copper:Clay;
        if(a%9==4 && b<2 && h<=4)return h==4?Ember:Slate;
        break;
    }
    return Empty;
}
}
