#pragma once
#include <algorithm>
#include <cstdlib>

namespace cube::basin_craft {
// The higher old haul road comes out behind the workshop, swings past the
// mineral face and meets the ordinary north rim before the sealed survey wall.
inline int ledge(unsigned seed,int x) {
    const int rise=int((seed>>16)%3)-1;
    if(x< -43 || x>7)return -99;
    if(x< -28)return 18+(x+43)*14/15;
    if(x< -18)return 32+(x+28)*3/10;
    if(x< -8)return 35+rise*(x+18)/10;
    return 35+rise-(x+8)*(7+rise)/15;
}
inline int pathDistance(unsigned seed,int x,int y) {
    const int road=ledge(seed,x);
    // Outside the old haul road, -99 is a missing height. The southern
    // watershed actually reaches that coordinate.
    return road==-99 ? 1000 : std::abs(y-road);
}
struct Site { int x,y,variant; };
inline Site site(unsigned seed,int which) {
    if(which==0)return {-11+int((seed>>5)%3),42+int((seed>>11)%3),int(seed%3)};
    return {2+int((seed>>17)%5),-13+int((seed>>20)%5),int((seed>>8)%3)};
}
inline int squared(int x,int y) {return x*x+y*y;}
enum Part { Empty,Stone,Cut,Iron,Wood,Leaf,Gill,Copper,Light };
inline constexpr int wickHeight[]={6,8,0,10,7,8};
inline constexpr int firstSound=0x5068;
inline constexpr const char *sounds[]={"quarry-crystal-face.wav","brass-pump-axle.wav","",
    "hollow-root-drops.wav","cinder-gill-spores.wav","vault-chain-creak.wav"};
inline bool within(const Site &s,int x,int y) {
    return squared(x-s.x,y-s.y)<=10*10;
}
// Coordinates share a single floor datum at the center of the feature, so a
// leaning shard, axle or cap stays connected when the ground beside it rises.
inline Part material(int theme,int which,int variant,int x,int y,int h) {
    if(h<1 || h>16 || std::abs(x)>10 || std::abs(y)>9 || theme==2)return Empty;
    if(!x && !y && h==wickHeight[theme])return Light;
    switch(theme) {
    case 0: {
        // Adjacent, differently grown facets follow the same split in the rock.
        const int u=x-(h/3)*(which?1:-1);
        if(std::abs(u)+2*std::abs(y)<=std::max(1,5-h/2) && h<=7+variant)
            return h>=5?Light:Stone;
        if(std::abs(x+5+h/4)+std::abs(y-2)<=std::max(0,3-h/2) && h<=6)return h>=4?Light:Stone;
        if(std::abs(x-5)+std::abs(y+2-h/4)<=std::max(0,2-h/3) && h<=5)return Cut;
        break;
    }
    case 1: {
        // A broken axle survives on two high iron uprights. The lower
        // maintenance aisle passes between the feet and under the shaft.
        const int a=std::abs(x),b=std::abs(y),z=h-8;
        if((a==6 || a==7) && b<=1 && h<=10)return h==2 || h==9?Copper:Iron;
        if(a<=7 && b<=1 && std::abs(z)<=1)return Copper;
        int ring=y*y+z*z;
        if(a==3 && ring>=10 && ring<=18)return (y+z+12)%3?Iron:Copper;
        if(a==3 && ring<12 && (!y || !z))return Iron;
        if(!x && !y && h<=8)return h==7?Light:Copper;
        break;
    }
    case 3: {
        // Two revealed roots bend into the same crown. The damp underside
        // glows above the trail while its edge carries hanging fibrous tips.
        int dx=std::abs(x)-std::max(1,6-h/2);
        if(h<=10 && dx*dx+2*y*y<=3)return Wood;
        int canopy=x*x+2*y*y;
        if(h>=9 && h<=13 && canopy<=(14-h)*(12+variant))
            return h==9 && (x+2*y+32)%7==0?Light:Leaf;
        if(h>=6 && h<=10 && (x==-6 || x==5) && y==2)return Leaf;
        break;
    }
    case 4: {
        // Three generations grow over the same mycelial bed. Gills radiate
        // below the larger cap; the uncut rim retains its rusty red band.
        for(int i=0;i<3;++i) {
            const int sx=i==0?0:i==1?-6:5,sy=i==0?0:i==1?2:-2;
            const int a=x-sx,b=y-sy,r=squared(a,b),top=i==0?9:i==1?5:6+variant;
            if(h<top-1 && r<=(i==0?2:1))return Wood;
            const int d=h-top,spread=i==0?22:i==1?8:11;
            if(d>=-2 && d<=1 && r<=spread-2*(d+1)*(d+1)) {
                if(d==-2 && (a==0 || b==0 || std::abs(a)==std::abs(b)))return Light;
                return d==-2?Gill:Copper;
            }
        }
        break;
    }
    case 5: {
        // Recesses cut into a row of piers leave a sheltered colonnade.
        if(std::abs(y)>2)break;
        const bool post=x==-8 || x==-7 || x==-1 || x==0 || x==6 || x==7;
        if(h<=9 && post)return h==1 || h==7?Cut:Stone;
        if(x>=-8 && x<=7 && (h==9 || (h==8 && (x+10)%7<=3)))return Cut;
        if(which && x==3 && y==1 && h>=4 && h<=9)return h<=5?Iron:Copper;
        break;
    }
    }
    return Empty;
}
inline Part groundMark(int kind,int dx,int dy,int variant) {
    if(std::abs(dx)>11 || std::abs(dy)>8)return Empty;
    switch(kind) {
    case 0:return std::abs(2*dy-dx/2+variant)<=1?Cut:Empty;
    case 1:return std::abs(dy)==3 && std::abs(dx)<10?Iron:Empty;
    case 3:return std::abs(3*dy+dx/2+variant)<=2?Leaf:Empty;
    case 4:return std::abs(dx+2*dy+variant)%8==0 && squared(dx,dy)<68?Gill:Empty;
    case 5:return std::abs(dy)==4 && (dx+12)%4<3?Cut:Empty;
    default:return Empty;
    }
}
}
