#pragma once

#include <algorithm>
#include <cmath>

// Integer courses measured above the street. The streamed columns and distant
// models sample this same solid, independent of generation order or camera.
namespace cube::architecture {
enum class Material {
    Air, Stone, Pale, Ivory, Shadow, Slate, Beam, Roof, Copper, Tile,
    Gilt, Bronze, Glass, Sky, Amber, Glow, Pennant, Bark, Wood, Honey,
    Grass, Leaf, Sprout, Teal, Ice, Ocean, Hem
};
inline unsigned rgb(Material m) {
    // A quiet family of warm stone, dark walnut and moss. Only the
    // crystal faces lift out of the greens into pale jade.
    constexpr unsigned palette[]={
        0,0x938c7e,0xbab19e,0xccc2ad,0x6e6d65,0x514e49,0x4f4034,0x50574e,0x5b6554,0x717861,
        0xac9979,0x75624d,0x364740,0x91b8a5,0xb69769,0xd6d2ae,0x71604a,0x554338,0x79624c,0x948068,
        0x718353,0x475b3e,0x98a771,0x658c7e,0xc5ddc8,0x446f63,0x82664d
    };
    return palette[static_cast<int>(m)];
}
struct Town { int floors,difficulty,rank,top; bool grand; };
inline Town town(int floors,int difficulty,bool grand) {
    floors=std::clamp(floors,3,14);
    difficulty=std::clamp(difficulty,0,4);
    const int weight=floors-3+difficulty+(grand?3:0);
    return {floors,difficulty,weight>=6?3:weight>=3?2:weight>=1?1:0,
            41+5*(floors-3)+4*difficulty+(grand?13:0),grand};
}

namespace detail {
using M=Material;
inline int axisMax(int x,int y) {return std::max(std::abs(x),std::abs(y));}
inline int axisMin(int x,int y) {return std::min(std::abs(x),std::abs(y));}
// Stacks of grass, basalt and rootstone. The lip overhangs the shadows on
// the underside. Individual roots and square leaves hang past the edge.
inline M meadow(int x,int y,int h,int wide,int deep,int drop) {
    if(h>0 || h< -drop || std::abs(x)>wide || std::abs(y)>deep)return M::Air;
    const int a=std::abs(x),b=std::abs(y);
    const int edge=std::min({wide-a,deep-b,wide+deep-(std::min(wide,deep)+1)/2-a-b});
    if(edge<0)return M::Air;
    int seed=std::abs(x*11+y*37+x*y);
    if(h==0)return edge==0 || seed%17==4?M::Sprout:M::Grass;
    if(h==-1)return M::Leaf;
    if(edge==0 && seed%5==2 && -h<=4+seed%9)return h%4?M::Leaf:M::Grass;
    const int tooth=((x+64)/3*13+(y+64)/3*5)%7;
    if(-h>2+edge+tooth/2)return M::Air;
    if(h>=-3)return M::Bark;
    if(h<=-drop+1)return tooth<2?M::Tile:M::Slate;
    return tooth<2?M::Shadow:tooth==4?M::Roof:M::Slate;
}

// Chunky fruit trees with offset crowns. Branches start inside the trunk,
// and the lower lobes lift clear of the deck.
inline M tree(int x,int y,int h,int size,bool blue) {
    if(h<=0 || h>size*3+1 || axisMax(x,y)>size+3)return M::Air;
    if(h<=size*2 && axisMax(x,y)<=1)return x==1?M::Wood:M::Bark;
    if(h<=size+1)return M::Air;
    if(h<=size+3 && std::abs(y)<=1 && std::abs(x)<=size-1)return M::Bark;
    int a=axisMax(x,y),b=axisMin(x,y);
    int step=h-(2*size);
    bool lobe=(axisMax(std::abs(x)-size+1,y)<=3 && step>=-2 && step<=2);
    int radius=size-(std::abs(step)*2)/(size-1);
    if(!lobe && (a>radius || a+b>=radius*2 || step< -size/2))return M::Air;
    if(step>=size-1 || (lobe && step==2))return blue?M::Sky:M::Sprout;
    if(!blue && step==0 && (x*3+y*5)%13==1)return M::Amber;
    return blue?(step<0?M::Copper:M::Teal):(step<1?M::Leaf:M::Grass);
}

inline M island(int x,int y,int h,int size,bool blue) {
    if(h>0)return tree(x,y,h,size-2,blue);
    return meadow(x,y,h,size,size-1,size+3);
}

// The upper workrooms use the villages' plaster panels, cross timbers,
// inset lit windows and thick, stepped bands of glazed tiles.
inline M loft(int x,int y,int h,int w) {
    const int r=axisMax(x,y),s=axisMin(x,y);
    if(r>w+3 || h<1 || h>20)return M::Air;
    if(h>=16) {
        if(r>w+3-(h-16))return M::Air;
        if(h==16)return s>w?M::Honey:M::Beam;
        if(h==17)return M::Copper;
        return r==w+3-(h-16)?M::Tile:M::Roof;
    }
    if(r>w)return M::Air;
    if(h<=2 || h>=14)return h==2?M::Wood:M::Beam;
    if(s>=w-1 || s<=1 || s==w-2)return h==4 || h==13?M::Bronze:M::Beam;
    if(h==6 && s>=2 && s<=6)return M::Honey;
    if(h>=7 && h<=11 && s>=3 && s<=6) {
        if(s==4 || h==9)return M::Wood;
        return r==w?M::Air:h>=10?M::Glow:M::Amber;
    }
    return r==w?M::Air:M::Pale;
}

// A jewel poised on a corner. Three orthogonal axes through the solid
// let the facets and the gold sockets wrap over its edges without texture maps.
inline M prism(int x,int y,int z) {
    if(axisMax(x,y)>23 || std::abs(z)>25)return M::Air;
    float u= .707107f*x+.408248f*y+.577350f*z;
    float v=-.707107f*x+.408248f*y+.577350f*z;
    float w=-.816497f*y+.577350f*z;
    float a=std::abs(u),b=std::abs(v),c=std::abs(w);
    const float outer=std::max({a,b,c}),inner=std::min({a,b,c}),mid=a+b+c-outer-inner;
    if(outer>15.f)return M::Air;
    if(inner>10.f)return inner>13?M::Glow:M::Gilt;
    if(mid>13.2f)return outer>14.35f?M::Ice:M::Teal;
    if(mid>11.6f)return M::Ocean;
    if(mid>10.f)return M::Sky;
    if(mid+inner<5.f)return mid<=2?M::Glow:M::Ice;
    if(mid+inner<7.f)return M::Teal;
    return outer==a?M::Sky:outer==b?M::Tile:M::Ocean;
}

// Tilted octagonal fragments in a broken orbit, with four brass settings.
inline M orbit(int x,int y,int h) {
    int a=std::abs(x),b=std::abs(y),s=std::min(a,b),r=std::max(a,b);
    int z=std::abs(h-166-(3*x-y)/7);
    if(z>4)return M::Air;
    if(s<=4 && r>=32 && r<=40) {
        if(s<=2 && z<=2)return r==40?M::Glow:M::Sky;
        return s==4 || z==4?M::Gilt:M::Bronze;
    }
    int d=std::max(r,a+b-15);
    if(d<34 || d>37 || (s>=9 && s<=14) || z>2)return M::Air;
    if(s==8 || s==15 || z==2)return M::Gilt;
    if(d==37 && z<=1)return M::Teal;
    return M::Bronze;
}
} // namespace detail

inline Material townVoxel(const Town &p,int x,int y,int h) {
    using namespace detail;
    const int r=axisMax(x,y),s=axisMin(x,y);
    if(r>12 || h<20 || h>p.top)return M::Air;
    const M tile=p.grand?M::Tile:p.difficulty==1?M::Bark:p.difficulty==2?M::Honey:
                 p.difficulty==3?M::Slate:p.difficulty==4?M::Pale:M::Copper;
    if(h==20)return r==12?M::Bark:r==11?tile:M::Wood;

    // Each timber loft steps around the shared stair core. The opposite
    // half of its deck holds a little orchard growing out over the street.
    const int deck=p.top-11-2*p.rank, rise=deck-21, count=std::max(1,rise/10);
    const int level=h>=deck?count:(h-21)*count/rise;
    const int turn=(p.floors+p.difficulty+level+(p.grand?1:0))&3;
    const int u=turn==0?x:turn==1?y:turn==2?-x:-y;
    const int v=turn==0?y:turn==1?-x:turn==2?-y:x;
    const int z=h-21-(level*rise+count-1)/count;
    const int a=axisMax(u-8,v+4),b=axisMax(u-9,v+3);
    if(z==0) {
        if(a<=3)return a==3?M::Honey:M::Grass;
        if(u>=-11 && u<=5 && std::abs(v)<=8)
            return u==-11 || u==5 || std::abs(v)==8?tile:M::Roof;
        if(h==21)return r==12?tile:M::Roof;
        return M::Air;
    }
    if(z<=6) {
        if(z>=3 && z<=5 && a<=2)return z==5?M::Grass:M::Leaf;
        if(z>=4 && b<=1)return z==6?M::Sprout:M::Grass;
        if(z<=2 && u>=8 && u<=9 && v>=-5 && v<=-4)return M::Bark;
        if(z==1 && a==2 && (u==10 || v==-6))return M::Grass;
        if(z==2 && v==-6 && (u==8 || u==10))return M::Amber;
    }

    if(h>=deck) {
        // A suspended block of jade with a stepped, refracting rim.
        // The little orbiting blocks climb independently of the roof.
        const int w=2+(p.rank+1)/2,d=std::abs(p.top-h-w);
        if(r<=w && d<=w) {
            const int edges=(std::abs(x)==w)+(std::abs(y)==w)+(d==w);
            if(edges>=2)return edges==3?M::Ice:M::Teal;
            const int face=d==w?r:std::max(s,d);
            if(face<=w-2)return face==0?M::Glow:M::Ice;
            return x+y+h-p.top>0?M::Sky:M::Ocean;
        }
        if(axisMax(u+7,v-4)<=1 && z>=5 && z<=7)return z==7?M::Ice:M::Teal;
        if(p.rank>=1 && axisMax(u-5,v-7)<=1 && z>=7 && z<=9)return z==9?M::Glow:tile;
        if(p.rank>=2 && axisMax(u+4,v+8)<=1 && z>=9 && z<=11)return z==9?M::Ocean:M::Sky;
        if(p.rank==3 && axisMax(u-9,v+3)<=2 && z>=10 && z<=14)
            return z==14?M::Ice:z==11?M::Ocean:M::Teal;
        if(z==1 && r<=4)return r==4?M::Honey:M::Gilt;
        if(z==2 && r<=2)return r==2?M::Teal:M::Glow;
        return M::Air;
    }

    // Oversized joists with exposed cut ends support the next shifted slab.
    const int up=((level+1)*rise+count-1)/count-(h-21);
    if(up==1) {
        if(r<=10 || (r<=11 && (s==4 || s==5)))return r>=10?M::Bark:M::Wood;
        return M::Air;
    }
    if(up==2 && r<=11 && (s==4 || s==5))return r==11?M::Honey:M::Bark;
    if(up==2 && r<=9)return r>=8?tile:M::Roof;
    if(up==3 && r<=9 && (s==4 || s==5))return M::Wood;
    const int q=axisMax(u+3,v), t=axisMin(u+3,v);
    const int width=p.grand?6:5;
    if(q>width+1)return M::Air;
    if(t>=width-1)return z==1 || up==3?M::Honey:M::Bark;
    if(q==width+1) {
        if(z==2 || up==4)return M::Wood;
        return t==0?M::Bark:M::Air;
    }
    if(q!=width)return M::Air;
    if(z<=2 || up<=4 || t>=width-2)return p.grand?M::Ivory:M::Pale;
    return z==3?M::Glass:up==5?M::Glow:t==1?M::Amber:M::Sky;
}

constexpr int CrownTop=202, CrownRadius=47;
inline Material crownVoxel(int x,int y,int h) {
    using namespace detail;
    const int r=axisMax(x,y),s=axisMin(x,y);
    if(r>CrownRadius || h<1 || h>CrownTop)return M::Air;
    if(h<=36) {
        // Four timber stacks on the original footings. Lap the giant end
        // beams above the winding house, with the road clear in both axes.
        if(r>17)return M::Air;
        if(h>=34)return h==35?M::Wood:M::Bark;
        if(s>=11) {
            if(h<=4 || h==12 || h==13 || h==23 || h==24)return h==4?M::Shadow:M::Stone;
            if(h==5 || h==11 || h==22 || h==25 || h>=31)return M::Bark;
            if(r==14 || s==14)return h>=16 && h<=19?M::Sky:M::Wood;
            if(h>=7 && h<=9 && s>=13 && s<=15 && r==17)return M::Glow;
            return r==17 || s==11?M::Beam:M::Pale;
        }
        if(h<26 || r<11)return M::Air;
        if(s>=8 && h>=28)return h==28?M::Wood:M::Beam;
        if(s>=5 && h>=30 && r>=12)return M::Bark;
        if(h>=32)return h==32?M::Wood:M::Beam;
        return M::Air;
    }
    if(h>=146) {
        // A luminous cube floats well clear of the last island. Its skew
        // broken ring is stone with a thin silver-green seam.
        if(h>=152) {
            const M gem=prism(x,y,h-177);
            if(gem!=M::Air)return gem;
        }
        if(r>=23)return orbit(x,y,h);
        return M::Air;
    }
    if(h>=61) {
        // Fragments peel away at different heights in a loose spiral.
        M m=island(x+34,y+9,h-77,10,false);
        if(m!=M::Air)return m;
        m=island(x-29,y-23,h-86,7,false);
        if(m!=M::Air)return m;
        m=island(x-33,y+4,h-113,11,false);
        if(m!=M::Air)return m;
        m=island(x+22,y-27,h-123,7,true);
        if(m!=M::Air)return m;
        if((axisMax(x-42,y+15)<=2 && std::abs(h-126)<=2) ||
           (axisMax(x+24,y+21)<=2 && std::abs(h-97)<=2) ||
           (axisMax(x-14,y-27)<=2 && std::abs(h-107)<=2))return M::Tile;
    }

    // Overhanging turf, house and growing ledges at the top of the shaft.
    if(h<61) {
        if(h<=40) {
            if(r>18+2*(h-37))return M::Air;
            if(h==40)return r==24?M::Bark:M::Grass;
            return h==39?M::Wood:h==38?M::Stone:M::Shadow;
        }
        M m=tree(x-17,y+15,h-40,6,false);
        if(m!=M::Air)return m;
        m=tree(x+17,y-14,h-40,7,false);
        if(m!=M::Air)return m;
        return loft(x+2,y-1,h-40,12);
    }

    // Broad, offset shelves. The projection of each successive timber
    // room moves around the axis of the winch below.
    if(h<=66) {
        if(r>19 || (r>13 && h<=62 && s>6))return M::Air;
        if(h==61 || h==62)return s>=4 && s<=6?M::Wood:M::Beam;
        if(h==66)return M::Grass;
        if(h==65)return M::Leaf;
        return h==64?M::Stone:M::Shadow;
    }
    if(h<=93) {
        M m=tree(x-13,y-11,h-66,5,false);
        if(m!=M::Air)return m;
        if(h>=87) {
            m=meadow(x+5,y-2,h-93,20,19,7);
            if(m!=M::Air)return m;
        }
        // Open-sided shaft with inlaid bands and a levitating counterweight.
        if(r<=5 && std::abs(h-78)<=5)return r==5 || std::abs(h-78)==5?M::Sky:M::Teal;
        if(h<=69 && r<=8)return h==69?M::Tile:M::Stone;
        if(s>=8 && r<=11)return h==71 || h>=86?M::Stone:r==11?M::Bark:M::Wood;
        if(h>=86 && r<=14 && (h>=88 || s>=7))return h==87?M::Wood:M::Beam;
        return M::Air;
    }
    if(h<=113) {
        M m=tree(x+17,y+10,h-93,6,false);
        if(m!=M::Air)return m;
        return loft(x+1,y-4,h-93,9);
    }
    if(h<=134) {
        M m=meadow(x-3,y+1,h-134,20,19,14);
        if(m!=M::Air)return m;
        int d=axisMax(x+1,y-4);
        if(h<=116 && d<=10)return h==116?M::Stone:M::Beam;
        if(d<=4)return d==4?M::Teal:M::Sky;
        if(d>=7 && d<=9 && axisMin(x+1,y-4)<=2 && h<=126)return M::Slate;
        return M::Air;
    }
    // Squared stone sockets around the prism. Keep daylight between these
    // and the tip of the jewel so its weightlessness reads at a distance.
    if(r<=12 && h<=137)return h==135?M::Shadow:h==136?M::Stone:M::Pale;
    if(r<=8 && h<=139)return h==138?M::Copper:M::Sky;
    if(r>=9 && r<=12 && s>=8)return h>=144?M::Tile:h>=142?M::Pale:M::Shadow;
    return M::Air;
}
} // namespace cube::architecture

namespace cube {
class Field;
class World;
namespace town_depths {
architecture::Town skylineProfile(World &w,int cx,int cy,bool grand);
void surfaceTowerColumn(Field &column,int x,int y,unsigned style,const architecture::Town &profile,
                        unsigned cityColor,int backY);
}
}
