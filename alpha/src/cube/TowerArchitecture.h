#pragma once

#include <algorithm>
#include <cmath>

// Integer courses measured above the street. The streamed columns and distant
// models sample this same solid, independent of generation order or camera.
namespace cube::architecture {
enum class Material {
    Air, Stone, Pale, Ivory, Shadow, Slate, Beam, Roof, Copper, Tile,
    Gilt, Bronze, Glass, Sky, Amber, Glow, Pennant, Bark, Wood, Honey,
    Grass, Leaf, Sprout, Teal, Ice, Ocean, Hem,
    Chalk, Shell, Marble, Linen, Pearl, Dusk, Silt, Mist, Groove, Joint
};
inline unsigned rgb(Material m) {
    // The town's warm stone, walnut beams and blue slate share one palette at every distance.
    constexpr unsigned palette[]={
        0,0x938c7e,0xbab19e,0xccc2ad,0x6e6d65,0x34404d,0x4f4034,0x50574e,0x586979,0x455462,
        0xac9979,0x75624d,0x3e4950,0x91b8a5,0xc38d4d,0xf8c879,0x9e4d34,0x554338,0x79624c,0x948068,
        0x718353,0x475b3e,0x98a771,0x658c7e,0xc5ddc8,0x446f63,0x773f32,
        0xeae2cb,0xd9d2bc,0xc9c4b4,0xb7b5a7,0xf2e9d1,0x898d88,0x767e7c,0x9fa5a1,0x525e60,0x686f6d
    };
    static_assert(sizeof(palette)/sizeof(*palette)==int(Material::Joint)+1);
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
// Inn-sized timber rooms built around the winding shaft. The observation
// porch turns a quarter turn at each landing. Keep all four orientations
// on whole blocks, including the braces that run up from the room below.
struct Storey {
    int u,v;                  // u points out onto this landing's porch
    int w,d,shift;            // room half spans and setback from the porch
    int lip,side;             // outer rail and half-width of the porch
    int edge() const {return w-shift;}
};
inline Storey room(const Town &p,int level,int count,int x,int y) {
    const int turn=(p.floors+2*p.difficulty+(p.grand?1:0)+level)&3;
    const int u=turn==0?x:turn==1?y:turn==2?-x:-y;
    const int v=turn==0?y:turn==1?-x:turn==2?-y:x;
    const bool lower=level*2+1<count;
    const bool watch=level==count-1 || ((level+p.difficulty)&1)==0;
    const int w=6+int(p.grand)+int(lower);
    return {u,v,w,w-1,watch?2:1,watch?12:10,watch?4:3};
}

inline M deck(const Storey &s,bool first) {
    const int u=s.u,v=std::abs(s.v),r=axisMax(u,v);
    if(first)return r==12?M::Beam:r==11?M::Wood:M::Bark;
    const int a=std::abs(u+s.shift);
    const bool porch=u>=s.edge() && u<=s.lip && v<=s.side;
    if(!porch && (a>s.w+2 || v>s.d+2))return M::Air;
    if(porch) {
        if(u==s.lip || v==s.side)return M::Bark;
        return v==2?M::Wood:M::Honey;
    }
    if(a==s.w+2 || v==s.d+2)return M::Bark;
    return (v&3)==0?M::Bronze:M::Wood;
}

// Dark projecting studs frame a recessed warm wall. Planks kick up from
// the sill at each corner and stop at the window head. The two windows
// have their own lower shutters, narrow mullion and raised wooden lintel.
inline M wall(const Storey &s,int z,int up,bool lower) {
    const int a=std::abs(s.u+s.shift),b=std::abs(s.v);
    const int e=std::max(a-s.w,b-s.d);
    if(e<-1 || e>0)return M::Air;
    const bool shortFace=a-s.w>=b-s.d;
    const int span=shortFace?s.d:s.w;
    const int along=shortFace?s.v:s.u+s.shift,t=std::abs(along);
    const bool door=s.u>=s.edge()-1 && b<=1;
    if(door && z<=5 && up>=4)return M::Air;
    if(z==1 || up==3)return z==1?M::Bark:M::Wood;
    const bool post=t>=span-1 || t==0 || (door && t==1);
    if(post)return z==2 || up==4?M::Wood:M::Beam;
    if(t==span-2)return z<=3 || up<=5?M::Bark:M::Wood;
    if(z==2)return lower?M::Stone:M::Honey;
    if(t<=2 && up>=5 && z<=7) {
        if(e==0)return z==3 || z==7?M::Wood:t==1?M::Bark:M::Air;
        if(z==3 || z==7)return M::Honey;
        if(z==5)return M::Bronze;
        return along<0 || z==4?M::Glass:M::Amber;
    }
    if(e==0)return z+t==span+1 || up+t==span+3?M::Wood:M::Air;
    if(lower && z<=4)return (t+z)%4==0?M::Pale:M::Stone;
    return (shortFace || along<0)?M::Ivory:M::Pale;
}

// The porch has a low open rail, a pair of through-posts, and a lean-to
// over the walk. Courses overlap one row on each step of the little roof.
inline M porch(const Storey &s,int z,int up,bool lamps) {
    const int u=s.u,v=std::abs(s.v);
    if(u<=s.edge() || u>s.lip || v>s.side+1)return M::Air;
    if(up<=4) {
        const int pitch=(s.lip-u)*3/(s.lip-s.edge());
        if(up==4-pitch || up==3-pitch)
            return v==s.side+1 || u==s.lip?M::Slate:up==4-pitch?M::Bark:M::Tile;
    }
    if(v>s.side)return M::Air;
    if(u==s.lip-1 && v==s.side)return z==2 || up==5?M::Honey:M::Bark;
    if(v==s.side && u==s.lip && lamps && z>=3 && z<=5)
        return z==4?M::Glow:M::Bronze;
    if(v==s.side || u==s.lip) {
        if(z==2)return M::Wood;
        if(z==1 && ((u==s.lip && v%2==0) || (v==s.side && (s.lip-u)%3==0)))return M::Beam;
    }
    return M::Air;
}

inline M cap(const Storey &s,int z) {
    const int u=s.u+s.shift,v=s.v;
    const int a=std::abs(u),b=std::abs(v);
    // One cloth pennant on a short dowelled mast at the ridge.
    if(z>=7) {
        if(u==0 && v==0)return z==10?M::Gilt:M::Beam;
        if(v || u<1 || z==10)return M::Air;
        const int tip=z==9?5:z==8?4:2;
        return u>tip?M::Air:u==tip || z==7?M::Hem:M::Pennant;
    }

    // A square brick flue emerges through one slope and ends below the
    // ridge. The flue is built from the first full course of rafters.
    if(u>=-s.w+1 && u<=-s.w+2 && v>=s.d-2 && v<=s.d-1 && z<=5)
        return z==5?M::Shadow:z==4?M::Pale:M::Stone;
    if(z==6)return a<=3 && b<=1?b==0?M::Copper:M::Slate:M::Air;
    const int w=s.w+3-z*(s.w+1)/5,d=s.d+3-z*(s.d+2)/5;
    if(a>w || b>d)return M::Air;
    if(!z)return a==w || b==d?M::Beam:M::Wood;
    if(a==w && b==d)return M::Copper;
    if(a==w || b==d)return M::Slate;
    return w-a==d-b || (z==2 && (a==w-1 || b==d-1))?M::Copper:M::Tile;
}
} // namespace detail

inline Material townVoxel(const Town &p,int x,int y,int h) {
    using namespace detail;
    const int r=axisMax(x,y);
    if(r>12 || h<20 || h>p.top)return M::Air;
    const int roof=p.top-10,rise=roof-20,count=std::max(1,(rise+5)/12);
    if(h>=roof)return cap(room(p,count-1,count,x,y),h-roof);

    // Partition the rise into whole rooms. Integer division rounds the
    // number of landings, never the heights of the street, shaft or roof.
    const int level=(h-20)*count/rise;
    const int bottom=20+(level*rise+count-1)/count;
    const int high=20+((level+1)*rise+count-1)/count;
    const int z=h-bottom,up=high-h;
    const Storey s=room(p,level,count,x,y);
    if(z==0)return deck(s,level==0);

    // Two pairs of exposed beams carry the *next* walk. Their successive
    // ends rise in a stair from the current wall to the outer rail.
    if(level+1<count && up<=4) {
        const Storey above=room(p,level+1,count,x,y);
        const int across=std::abs(above.v);
        if(above.u>=0 && above.u<=above.lip-2*(up-1) &&
           (across==above.side || across==2))
            return up==1?M::Bark:M::Wood;
    }
    const M walk=porch(s,z,up,level==count-1 || level%3==0);
    if(walk!=M::Air)return walk;

    const int edge=std::max(std::abs(s.u+s.shift)-s.w,std::abs(s.v)-s.d);
    if(up<=2) {
        if(edge>up+1)return M::Air;
        if(up==2)return edge==3?M::Slate:edge>=1?M::Tile:M::Bark;
        return edge==2?M::Copper:M::Beam;
    }
    if(up==3 && edge>=1 && edge<=2 && (s.v%4==0 || (s.u+s.shift)%4==0))
        return M::Wood;
    if(level==0 && z==1 && r>=10)return r==12?M::Slate:M::Tile;
    return wall(s,z,up,level==0);
}

constexpr int CrownTop=1152, CrownRadius=86;

namespace spindle {
using M=Material;
// Cross sections of the ivory shaft and the three unequal sweeps around it.
// A section is precomputed once per course, shared by the four centre zones.
struct Sweep {
    float u,v,r,thickness,span;
    void set(float angle,float reach,float width,float depth) {
        u=std::cos(angle);v=std::sin(angle);
        r=reach;span=width;thickness=depth;
    }
    M slice(float x,float y) const {
        float a=(y*u-x*v)/span;
        if(std::abs(a)>1.f)return M::Air;
        // A convex outside face with a raised hem, a shadow under the lip
        // and the inner trailing edge turned back toward the tower.
        float b=(x*u+y*v-r)/thickness + .58f*a*a-.18f*a;
        const float cut=(std::max)(0.f,std::abs(a)-.65f)*1.68f;
        if(b>1.f-cut || b< -1.f+cut)return M::Air;
        if(b<-.58f)return M::Mist;
        if(a<-.82f)return M::Marble;
        if(a>.68f)return M::Pearl;
        if(a>.52f)return M::Shell;
        if(a<-.49f)return M::Shell;
        return M::Chalk;
    }
};
struct Course {
    float x,y,r,ca,sa,root,spread;
    Sweep rib,lip,returning;
};
// The load-bearing shoulders and the final point keep their original
// proportions. Stretch whole stone courses in between, so every pair of
// adjacent cross sections still interlocks with the course below it.
constexpr int stoneCourse(int h) {
    constexpr int shoulder=75, original=416, point=14;
    return h<=shoulder?h:h>=CrownTop-point?original-(CrownTop-h):
        shoulder+(h-shoulder)*(original-shoulder-point)/(CrownTop-shoulder-point);
}
struct Spindle {
    Course course[CrownTop+1];
    int last[CrownRadius+1]{};
    Spindle() {
        for(int h=0;h<=CrownTop;++h) {
            auto &f=course[h];
            const float t=float(stoneCourse(h))/416.f, k=1.f-t;
            float fade=(std::min)(1.f,9.f*k);
            // Slow the turn at the street. The same folds along the trunk
            // sweep further out towards the soil and grow into stone roots.
            const float low=(std::max)(0.f,1.f-h/75.f);
            const float toe=(std::max)(0.f,1.f-h/22.f);
            const float skirt=low*low;
            const float cut=std::clamp((h-26)/42.f,0.f,1.f);
            f.root=(66.5f-h*.14f)*(1.f-cut*cut*(3.f-2.f*cut));
            f.spread=14.f*skirt+8.f*toe*toe;
            const float phi=t*(6.9f+7.1f*t)+.46f*skirt;
            f.x=fade*(6.f*std::sin(phi-.5f)+3.f*std::sin(2.f*phi));
            f.y=fade*5.f*std::sin(phi+1.4f);
            f.r=1.65f+51.f*k+4.f*k*k;
            f.ca=std::cos(phi+1.1f);f.sa=std::sin(phi+1.1f);
            float size=(std::min)(1.f,k*8.f);
            const float width=(7.f+13.f*k)*size;
            // The great band turns slowly around the broad base and
            // more tightly around the narrow neck. It grows out of the
            // widest root. The narrower second band crosses behind.
            float twist=.785398f+phi-.65f;
            float gap=4.f+9.f*k+4.f*std::sin(t*14.f);
            float flare=(std::max)(0.f,1.f-stoneCourse(h)/134.f);
            f.rib.set(twist,f.r+size*(gap+9.f*flare),1.f+width,1.f+(3.3f+4.8f*k)*size);
            f.lip.set(twist-.39f,f.r+size*(gap*.52f+4.f*flare),1.f+width*.55f,1.f+size*3.6f);
            f.returning.set(3.92699f-(phi-.65f)*.72f,f.r+size*(3.f+13.f*flare+6.f*std::sin(8.f*t)),
                            1.5f+width*.75f,1.f+size*(3.f+4.f*k));
            // Bring each ribbon back into the trunk, so its hem becomes
            // a raised vein in the trunk flare before it reaches the ground.
            const float bind=(std::max)(0.f,1.f-h/68.f);
            f.rib.r-=13.f*bind;f.lip.r-=6.f*bind;f.returning.r-=9.f*bind;
            f.rib.span+=5.f*skirt;f.returning.span+=3.f*skirt;
            // Bound the ribbons as well as the fluted shaft. Descending a
            // column through hundreds of empty courses costs more than
            // writing the new masonry, particularly around the outer rim.
            auto limit=[](const Sweep &s) {
                const float face=s.r+1.02f*s.thickness;
                return std::sqrt(face*face+s.span*s.span);
            };
            float reach=(std::max)(f.r,(std::max)(limit(f.rib),(std::max)(limit(f.lip),limit(f.returning))));
            const int edge=h<=75?CrownRadius:(std::min)(CrownRadius,
                2+int(reach+(std::max)(std::abs(f.x),std::abs(f.y))));
            for(int a=0;a<=edge;++a)last[a]=h;
        }
    }
};
inline const Spindle &spindleData() {
    static const Spindle shaft;
    return shaft;
}
inline const Course &course(int h) {
    return spindleData().course[h];
}
inline int ceiling(int edge) {
    return spindleData().last[edge];
}
// Vaults are excavated inside a single continuous trunk. Keep exactly
// the old lift datum, covered market addresses and two public crossings.
inline M crossing(int a,int b,int h) {
    const int r=(std::max)(a,b),s=(std::min)(a,b);
    if(s>=11) {
        if(h<=3 || h==12 || h==21)return h==3?M::Marble:M::Dusk;
        if(((a==11 && b==14) || (b==11 && a==14)) && h>=7 && h<=10)return M::Glow;
        return s==11 || r==17 ? M::Shell : M::Linen;
    }
    if(h<24)return M::Air;
    const int arch=11-(h-23)*(h-23)/7;
    return s>=arch? (s==arch?M::Marble:M::Linen) : M::Air;
}
inline int vault(int a,int b,bool gate) {
    const int s=(std::min)(a,b);
    // The distant gates have a bell chamber below the shaft. Its own
    // arch, bell and smaller side arches are built by the landmark pass.
    if(gate) {
        const int rr=a*a+b*b;
        if(rr<=43*43)return 36;
        if(s<=6)return 27-s*s/6;
        if(s>=14 && s<=18)return 14-std::abs(s-16);
        if(rr<=55*55)return 14;
        return 0;
    }
    // The east-west courier crosses at y=8. The two service roads to
    // the exchange have their own smaller passages at x=+/-36.
    int roof=s<=10?24-s*s/9:0;
    if(a>=32 && a<=40)roof=(std::max)(roof,16-(a-36)*(a-36)/4);
    if(a<=54 && b<=35)roof=(std::max)(roof,24-std::abs(b-20)/4);
    if(a>=11 && a<=31 && b>=36 && b<=58)roof=(std::max)(roof,26);
    return roof;
}
}
inline Material crownVoxel(int x,int y,int h,bool gate=false) {
    using M=Material;
    const int a=std::abs(x),b=std::abs(y),edge=(std::max)(a,b);
    if(edge>CrownRadius || h<1 || h>CrownTop)return M::Air;
    if(h<=36 && !gate && edge<=17)return spindle::crossing(a,b,h);
    const auto &c=spindle::course(h);
    if(h<=36) {
        const int roof=spindle::vault(a,b,gate);
        if(h<=roof)return M::Air;
        // An ivory soffit borders a recessed line of amber lamplight.
        if(roof && h==roof+1 && edge<=46)
            return edge%12==0 && (a+b)%4==0?M::Glow:M::Shell;
    }
    // Bend the outer hem back before it reaches neighbouring streets.
    // A cubic roll-off has zero slope at its inner edge, preserving the
    // long diagonal roots while curling the return towards each portal.
    const int turn=edge-58-(std::max)(0,h-37);
    const float fold=turn>0 ? 1.f+.00027f*turn*turn*turn : 1.f;
    const float u=x*fold-c.x,v=y*fold-c.y;
    if(std::abs(u)>c.r+36.f || std::abs(v)>c.r+36.f)return M::Air;
    const float d2=u*u+v*v;
    if((c.r<7.f || d2>(c.r-7.f)*(c.r-7.f)) && h<=CrownTop-3) {
        if(auto m=c.rib.slice(u,v);m!=M::Air)return m;
        if(auto m=c.returning.slice(u,v);m!=M::Air)return m==M::Chalk?M::Shell:m;
        if(auto m=c.lip.slice(u,v);m!=M::Air)return m==M::Chalk?M::Marble:m;
    }
    // Twelve twisted limestone folds in the shaft. Reflect into a single
    // 30 degree sector instead of evaluating trigonometry for each block.
    const float p=std::abs(c.ca*u+c.sa*v),q=std::abs(c.ca*v-c.sa*u);
    float longAxis=(std::max)(p,q), shortAxis=(std::min)(p,q);
    if(shortAxis>.267949f*longAxis) {
        float side=std::abs(.8660254f*shortAxis-.5f*longAxis);
        longAxis=.8660254f*longAxis+.5f*shortAxis;
        shortAxis=side;
    }
    const float relief=longAxis+shortAxis*.44f;
    float radius=c.r;
    float ridge=0.f;
    if(h<75) {
        ridge=(std::max)(0.f,1.f-4.25f*shortAxis/(1.f+longAxis));
        const float corner=std::clamp(((std::min)(a,b)-20.f)/34.f,0.f,1.f);
        // Start with a nearly round bole. Let the twelve flutes fan
        // outward where they meet the soil in the corners of the square.
        const float fan=c.spread*corner*(.49f+.51f*ridge*ridge);
        radius+=fan+.30f*c.spread;
        if(relief>radius) {
            const float root=c.root+fan;
            if(float(x*x+y*y)*fold*fold>root*root)return M::Air;
            radius=root;
        }
    } else if(relief>radius)return M::Air;
    const float k=shortAxis/radius;
    if(h<=36) {
        const int minor=(std::min)(a,b);
        if(minor==(gate?7:11) && edge%9==0 && h>=5 && h<=8)return M::Glow;
        if(h<=3 && relief>=radius-4.f)return h==1?M::Silt:M::Mist;
        if(relief>=radius-3.f && ridge>.72f)return M::Pearl;
    }
    if(k<.047f)return M::Shell;
    if(k<.118f)return M::Marble;
    if(k<.17f)return M::Linen;
    if(k<.204f)return M::Mist;
    if(h>68 && spindle::stoneCourse(h)<300 && (h+2)%18<7 && k>.222f)
        return h%18<4 && h%54<18?M::Amber:M::Groove;
    return k>.231f?M::Silt:M::Dusk;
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
