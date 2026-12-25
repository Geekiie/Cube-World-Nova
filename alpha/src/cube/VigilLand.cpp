// Thirty independent landmarks. All coordinates in the builders are relative
// to the site's standing plane. Use absolute integer blocks only at the boundary:
// a float at this distance from (0,0) cannot name the centre of a voxel.
#include "cube/VigilLand.h"
#include "cube/VigilRules.h"
#include "cube/World.h"
#include "cube/WorldDimensions.h"
#include "cube/Field.h"
#include "cube/WollayDifficulty.h"
#include "cube/SeaCountry.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>
#include <memory>
#include <initializer_list>
#include "cube/VigilLandWatch.h"

namespace cube::vigil {
int siteLevel(int i) {
    if(!valid(i))return 1;
    const Site &s=sites[i];
    return wollay::encounterLevel(0,s.x(),s.y(),i+1,true,true);
}
namespace {
std::atomic<unsigned> placements{0};
bool drySite(int seed,int site,int x,int y);
}

// Shift both ends of a cable together. Freeze the whole placement map
// before streaming, so no bank can belong to a different placement pass.
void placeSites(int seed) {
    placements.store(0,std::memory_order_release);
    for(auto &d:detours)d.store(0);
    unsigned accepted=0;
    for(int i=0;i<Count;++i) {
        int other=i;
        for(int n=0;n<Roads;++n)if(elevator(n)) {
            if(links[n].a==i)other=links[n].b;
            if(links[n].b==i)other=links[n].a;
        }
        if(other<i)continue;
        unsigned h=unsigned(seed)^((i+1)*0x9e3779b9u);
        auto pick=[&](int span){h=h*1664525u+1013904223u;return int((h>>8)%(2*span+1))-span;};
        // Search locally first. A large historical atlas or deep ocean
        // can require a wider ring. Never default to an untested origin.
        for(int t=0;t<1024;++t) {
            const int span=t==0?2:6+t/6;
            const int dx=pick(span),dy=pick(span);
            bool free=true;
            for(int n=0;n<(i==other?1:2) && free;++n) {
                const int k=n?other:i;
                const Site &s=sites[k];
                const int x=wollay::StarterX-1024+256*s.east+2048*dx;
                const int y=wollay::StarterY-1024+256*s.south+2048*dy;
                if(!frontier::available(x,y)|| (std::abs(x-wollay::StarterX)<6500 && std::abs(y-wollay::StarterY)<6500)
                   || (std::abs(x-wollay::WorldMidpoint)<5500 && std::abs(y-wollay::WorldMidpoint)<5500)) {
                    free=false;break;
                }
                for(int j=0;j<Count;++j)if(j!=i && j!=other &&
                    std::abs(sites[j].x()-x)<2048 && std::abs(sites[j].y()-y)<2048){free=false;break;}
                if(free && !drySite(seed,k,x,y))free=false;
            }
            if(!free)continue;
            const unsigned chosen=(unsigned(dy)<<16)|(unsigned(dx)&65535u);
            for(int k:{i,other}) {
                detours[sites[k].col+5+16*(sites[k].row+5)].store(int(chosen));
                accepted|=1u<<k;
            }
            break;
        }
    }
    placements.store(accepted,std::memory_order_release);
}
int district(int zx,int zy) {
    const unsigned live=placements.load(std::memory_order_acquire);
    if(!live)return -1;
    for(int i=0;i<Count;++i) {
        if(!(live&(1u<<i)))continue;
        const Site &s=sites[i];
        if(unsigned(zx-s.x()/256+1)>2u || unsigned(zy-s.y()/256+1)>2u)continue;
        if(!frontier::available(s.x(),s.y()))return -1;
        for(int n:{3,10,14,27}) {
            int j=links[n].a==i?links[n].b:links[n].b==i?links[n].a:-1;
            if(j>=0&&!frontier::available(sites[j].x(),sites[j].y()))return -1;
        }
        return i;
    }
    return -1;
}

namespace {
using std::abs;
using std::clamp;
using std::max;
using std::min;
using RGB=unsigned;
constexpr RGB timber=0x674032, oak=0x94593d, iron=0x343541, bone=0xdfc899, brass=0xc9904e,
    candle=0xffd376, wax=0xffecc2, ruby=0xae4137, slate=0x383545, ash=0x948b8b;
struct Colors { RGB rock,ground,wall,edge,inlay,banner; };
constexpr Colors palettes[]={
// Ash cliffs, shrine, Rookwall, settlement, Stiltwood
    {0x414557,0x72737a,0x817e7b,0xc9beb1,0xe4ba80,0x82503e},
    {0x382f39,0x68574f,0x745b53,0xcdab86,0xffca65,0x883b34},
    {0x383d49,0x847d72,0x69696a,0xc1af90,0xeeb556,0x803737},
    {0x493e3d,0x826853,0x775548,0xd5ae7c,0xffaa43,0x983b25},
    {0x383d37,0x816344,0x727562,0xc9b68d,0xa997d7,0x704575},
// Abbey, Reedwatch, Chalk, lake, Shivergate
    {0x3c3236,0x766357,0x88776e,0xd7b590,0xffc775,0x762e38},
    {0x343730,0x65614a,0x696956,0xb29e75,0xf1954c,0x77342d},
    {0x403740,0x786861,0x70605a,0xcdad8e,0xffb965,0x6c4644},
    {0x381e24,0x6e4943,0x74443b,0xc87c53,0xff7f32,0x9f3b26},
    {0x404465,0x939db8,0x687697,0xe3f1ff,0x92eaff,0x37396d},
// Starwell, dungeon, capital, chapel, castle
    {0x444058,0x9aa4b4,0x828092,0xece6d6,0xf4b963,0x445476},
    {0x30343f,0x625c5a,0x5a5458,0xa99586,0xf0aa57,0x593c37},
    {0x3a343c,0x6b5b53,0x6f6159,0xcbb292,0xffae54,0x863734},
    {0x40333b,0x76574c,0x846152,0xe7bd94,0xffbf70,0x812537},
    {0x43363e,0x8d7461,0x756058,0xd6ac7e,0xffbe62,0x93342c},
// Archives, garden, graves, peak, belfry
    {0x332d34,0x705849,0x806654,0xd5af86,0xffd587,0x992b34},
    {0x343b40,0x636760,0x6d7569,0xb6c7ad,0x9ce2ef,0x396052},
    {0x221f31,0x4b4b5b,0x5f5664,0xa79b94,0xae97ce,0x57333d},
    {0x514646,0xab9473,0xa48c77,0xe7d1ae,0xffce79,0x8a4638},
    {0x58525b,0xbebfc0,0xa09278,0xe3d6be,0xe8c676,0x8f5138},
// Kiln, snowfield, depths, chapel, heap
    {0x27232e,0x686065,0x56494a,0x9f8d8c,0xff7245,0x932f2a},
    {0x464257,0xacc2dc,0x746563,0xe8f5ff,0xc6efff,0x6e3f41},
    {0x434d6b,0xa1c7e4,0x77869f,0xe0f5ff,0x92f2ff,0x6f80ab},
    {0x39353c,0x746059,0x806d63,0xddc5ae,0xe9c789,0x75404c},
    {0x443940,0xa29185,0x7e6b62,0xd4cabb,0xf39b69,0x834842},
// Earthen Peak, city, inner wall, chasm, rest
    {0x3a2a31,0x776456,0x715749,0xc69773,0xff7a42,0x9e4029},
    {0x373b40,0x7c7c68,0x827b6c,0xc7b891,0xe2ae68,0x516c54},
    {0x353337,0x746454,0x786b5d,0xd8c2a0,0xffe9ae,0xa6343b},
    {0x292a45,0x55577b,0x4e5075,0x8e97bd,0x7edfea,0x645395},
    {0x4d4242,0x99897d,0x706160,0xc2a995,0xe5a46c,0xa53d3c}};
static_assert(sizeof(palettes)/sizeof(*palettes)==Count);
int sq(int n) {return n*n;}
unsigned grain(int x,int y,int z=0) {
    unsigned n=unsigned(x)*0x9e3779b1u+unsigned(y)*0x94d049bbu+unsigned(z)*0x86ac7d15u;
    n=(n^(n>>16))*0x85ebca6bu;
    return n^(n>>13);
}
Block tint(RGB color,int value,int type) {
    auto channel=[&](int n){return static_cast<unsigned char>(clamp(int((color>>n)&255)+value,0,255));};
    return Block({channel(16),channel(8),channel(0)},static_cast<unsigned char>(type));
}
RGB glaze(RGB base,RGB accent,unsigned parts=1) {
    unsigned out=0;
    for(int s:{0,8,16}) {
        unsigned a=(base>>s)&255,b=(accent>>s)&255;
        out|=((a*(4-parts)+b*parts)/4)<<s;
    }
    return out;
}
bool ceremony(int x,int y) {return sq(x)+sq(y+18)<=sq(21)||sq(x-12)+sq(y+9)<=sq(21);}
bool court(int x,int y) {return sq(x)+sq(y+48)<=sq(31);}
// The east stair turns once below the paved court. Its upper outlet is
// independent of the through road, the riverside fire and the east hoist.
bool pit(int x,int y) {return sq(x)+sq(y+48)<=sq(33);}
bool stairwell(int x,int y) {
    return (x>=26 && x<=44 && y>=-67 && y<=-61) ||
           (x>=38 && x<=44 && y>=-61 && y< -25);
}
int vaultDepth(int x,int y) {
    if(pit(x,y))return OrchardDrop;
    return stairwell(x,y)?min(OrchardDrop,-25-y):0;
}
bool outlet(int x,int y) {
    return (x>=38 && x<=44 && y>=-32 && y<=-19) ||
           (x>=38 && x<=62 && y>=-25 && y<=-19);
}
bool deck(int i,int x,int y) {
    return i==18 && x>=10 && x<=35 && abs(y+48)<=2;
}
bool span(int i,int x,int y) {
    return i==27 && x>=-37 && x<=-27 && y>=-1 && y<=33;
}
int rootBranch(int x) {
    return 8+(x<0?(x+54)/8:(54-x)/8);
}
int gallery(int i,int x,int y) {
    if(i==1 && abs(x+41)<=4 && y>=18 && y<=49)return clamp(49-y,0,13);
    if(i==15 && abs(x-42)<=9 && y>=9 && y<=47)return clamp(47-y,0,16);
    if(i==25 && abs(x)<=54 && abs(y-rootBranch(x))<=3)return clamp(54-abs(x),0,13);
    return -1;
}

#include "VigilLandAtlas.inl"

// Guide the small clusters of grave markers, lamps, columns and posts
// around actual turns in the last approach rather than laying down a
// second, parallel pattern in the player path.
int trail(int i,int y) {
    int preferred=0,best=200;
    for(int x=-48;x<=48;++x) {
        int v=chart(i).read(x,y).edge;
        const int score=abs(x)+v*4;
        if(score<best) {preferred=x;best=score;}
    }
    return preferred;
}
struct Road {
    int id=-1;  // neighbour
    int number=-1;
    int dx=0,dy=0;
};
struct Ways {
    Road d[4]{};
    explicit Ways(int index) {
        for(int i=0;i<int(sizeof(links)/sizeof(*links));++i) {
            if(warp(i))continue;
            const Link &l=links[i];
            const int j=index==l.a ? l.b : index==l.b ? l.a : -1;
            if(j<0) continue;
            int x=sites[j].col-sites[index].col, y=sites[j].row-sites[index].row;
            d[x?x>0:2+(y>0)]={j,i,x,y};
        }
    }
    const Road &at(int x,int y) const {return d[abs(x)>abs(y)?(x>0):2+(y>0)];}
};
bool lift(const Road &r) { return elevator(r.number); }
// Use the same stair geometry for the seed survey and the final voxels.
// A dry centre alone says nothing about a route descending into a bay.
constexpr int StairRun=288;
struct Entrance { int side,edge,x,y; };
Entrance entrance(int i,int k,const Ways &roads) {
    const Road &r=roads.d[k];
    int side,edge=354;
    if(r.id>=0 && !lift(r))side=seam(r.number);
    else if(i==20 && k==3){side=-200;edge=284;}
    else if(i==3 && k==0){side=271;edge=313;}
    else return {};
    const int tip=side+(side<0?StairRun:-StairRun),rim=(k&1)?Reach:-Reach-1;
    return {side,edge,k<2?rim:tip,k<2?tip:rim};
}
bool drySite(int seed,int i,int x,int y) {
    auto dry=[&](int u,int v) {
        auto c=sea::column(seed,u,v);
        float height=0.f,share=sea::alphaLandShare(seed,u,v);
        sea::home(c,height,share);
        return c.c>sea::Line+.08f;
    };
    if(!dry(x,y))return false;
    const Ways roads(i);
    for(int k=0;k<4;++k) {
        const auto ramp=entrance(i,k,roads);
        if(!ramp.edge)continue;
        const int dx=k<2?((k&1)?1:-1):0,dy=k<2?0:((k&1)?1:-1);
        if(!dry(x+ramp.x,y+ramp.y) || !dry(x+ramp.x+dx*96,y+ramp.y+dy*96))return false;
    }
    return true;
}
bool bent(const Road &r,int z) { return lift(r) || abs(sites[r.id].z-z)>48; }
// Short crossings use straight steps. The long ones make two right-angle
// returns, so even the 59-block descent never asks for a two-block jump.
// Each half arrives on the same five-wide flat landing at the stream seam.
int stair(int z,const Road &r,int f,int side) {
    if(f<=102) return z;
    const int change=(sites[r.id].z+z)/2-z;
    // Keep both jambs at the host's activation datum. Even the largest
    // straight run rises at most 22 blocks from here to its seam.
    if(!bent(r,z)) return z+change*clamp(f-104,0,23)/23;
    const int a=abs(side);
    const int along=f<=107 ? clamp(a-4,0,10) :
                    f<=123 ? 10+f-107 : 26+clamp(13-a,0,7);
    return z+change*along/33;
}
bool walk(int z,const Road &r,int f,int s) {
    if(r.id<0) return false;
    if(!bent(r,z)) return s<=7;
    return s<=20 && (f<=107 || f>=124 || s>=14);
}
#include "VigilLandContour.inl"

struct Run {
    short x,y,lo,hi;
    RGB rgb;
    int type;
};
struct Plan {
    Zone &zone;
    const int i;
    const Site &site;
    const Colors &p;
    const Ways ways;
    const Chart &map;
    const int west,north;
    int bias=0;
    bool contains(int x,int y,int apron=0) const {
        return x>=west-apron && x<=west+255+apron && y>=north-apron && y<=north+255+apron;
    }
    int cell(int x,int y) const {return x-west+256*(y-north);}
    std::vector<Run> runs;
    explicit Plan(Zone &v,int area) :zone(v),i(area),site(sites[i]),p(palettes[i]),ways(i),
        map(chart(area)),west(v.m_position[0]*256-site.x()),north(v.m_position[1]*256-site.y()) {
        runs.reserve(28000);
    }
    void post(int x,int y,int a,int b,RGB color,int type=BlockBuilding) {
        if(!contains(x,y) || a>b) return;
        a+=bias;b+=bias;
        if(b+site.z<1)return;
        a=max(a,1-site.z);
        runs.push_back({short(x),short(y),short(a),short(b),color,type});
    }
    void dot(int x,int y,int z,RGB color,int type=BlockBuilding) {post(x,y,z,z,color,type);}
    void box(int x,int y,int z,int radiusX,int radiusY,int height,RGB color,int type=BlockBuilding) {
        for(int dx=-radiusX;dx<=radiusX;++dx)
            for(int dy=-radiusY;dy<=radiusY;++dy) post(x+dx,y+dy,z,z+height-1,color,type);
    }
    void disk(int x,int y,int z,int radius,int h,RGB color,int thickness=0,int type=BlockBuilding) {
        for(int u=-radius;u<=radius;++u) for(int v=-radius;v<=radius;++v) {
            const int d=u*u+v*v;
            if(d<=sq(radius) && (!thickness || d>=sq(max(0,radius-thickness))))
                post(x+u,y+v,z,z+h-1,color,type);
        }
    }
    void beam(int x,int y,int z,int x2,int y2,int z2,RGB color,int size=0,int type=BlockBuilding) {
        const int n=max(1,max(abs(x2-x),max(abs(y2-y),abs(z2-z))));
        for(int k=0;k<=n;++k) {
            const int bx=x+(x2-x)*k/n,by=y+(y2-y)*k/n,bz=z+(z2-z)*k/n;
            box(bx,by,bz-size,size,size,size*2+1,color,type);
        }
    }
    bool fitting=false;
    struct Wick {int x,y,z;bool cold;};
    std::vector<Wick> wicks;
    void light(int x,int y,int z,bool cold=false) {
        if(!contains(x,y))return;
        if(fitting && protectedWalk(x,y) && z<level(x,y)+12)return;
        wicks.push_back({x,y,z+bias,cold});
    }
    // Geometry is carved after the lights are specified. Attach only
    // to surviving surfaces on the actual floor or a bracket on a wall.
    void affix() {
        auto solid=[&](int x,int y,int z) {
            if(!contains(x,y))return false;
            const auto &f=zone.m_fields[cell(x,y)];
            int j=site.z+z-f.m_baseZ;
            return j>=0&&j<f.m_size&&f.m_blocks[j].isSolid();
        };
        std::vector<Wick> installed;
        for(auto a:wicks) {
            const int x=a.x,y=a.y;
            int z=a.z;
            // Seat a wick one step above a solid candle cap. Seek the
            // lower lip for lamps specified at the top of a short stand.
            if(solid(x,y,z))++z;
            if(solid(x,y,z)||solid(x,y,z+1))continue;
            if(!solid(x,y,z-1)&&!solid(x-1,y,z)&&!solid(x+1,y,z)&&
               !solid(x,y-1,z)&&!solid(x,y+1,z)) {
                if(!solid(x,y,z-2))continue;
                --z;
            }
            if(protectedWalk(x,y)&&z<=level(x,y)+2)continue;
            if(std::any_of(installed.begin(),installed.end(),[&](Wick w) {
                return x==w.x&&y==w.y&&abs(z-w.z)<=1;
            }))continue;
            installed.push_back({x,y,z,a.cold});
            emitWick(x,y,z,a.cold);
        }
    }
    void emitWick(int x,int y,int z,bool cold) {
        auto lamp=World::makeTorch(Region::Record::DungeonPyramid,
            {Fixed(site.x()+x)+.5f,Fixed(site.y()+y)+.5f,Fixed(site.z+z)},0.f);
        lamp.color=cold ? plasma::Vector<3,float>(.2f,.65f,.83f) :
                          plasma::Vector<3,float>(.98f,.55f,.22f);
        zone.m_plants.push_back(lamp);
    }
    void brace(int x,int y,int bottom,int top,int radius);
    void pillar(int x,int y,int z,int h,int r) {
        if(i>=11)brace(x,y,z,z+h-1,r);
        for(int k=0;k<h;++k) {
            bool band=k==1 || k==h-3 || k==h-1;
            const int w=r+(k<2 || k>=h-3);
            for(int u=-w;u<=w;++u) for(int v=-w;v<=w;++v) {
                if(w>1 && abs(u)+abs(v)>w+w/2) continue;
                dot(x+u,y+v,z+k,band?p.edge:((!u || !v) && k%6<5?p.wall:p.rock));
            }
        }
    }
    void arch(int x,int y,int z,int w,int h,bool acrossY=false,bool broken=false) {
        // The springers stay on either side of a road. Pointed voussoirs
        // carry a second, slimmer course and a contrasting keystone.
        for(int s:{-1,1}) {
            pillar(x+(acrossY?0:s*w),y+(acrossY?s*w:0),z,broken && s>0 ? h/2:h,1);
            for(int k=0;k<=w;++k) {
                if(broken && (s>0 || k>w*2/3)) break;
                int a=s*(w-k),b=h+k/2+k*k/(w*2);
                int u=x+(acrossY?0:a),v=y+(acrossY?a:0);
                box(u,v,z+b-1,int(acrossY),int(!acrossY),3,p.wall);
                box(u,v,z+b+2,int(acrossY),int(!acrossY),1,p.edge);
                if(!a) box(u,v,z+b-2,1,1,5,p.inlay);
            }
        }
    }
    void standard(int x,int y,int h,int side) {
        post(x,y,0,h,iron);
        beam(x,y,h,x+7*side,y,h,brass);
        for(int j=1;j<=6;++j) {
            const int low=h-10+(j%3)*2;
            post(x+j*side,y,low,h-1,p.banner);
            dot(x+j*side,y,h-2-abs(3-j),p.inlay);
            dot(x+j*side,y,low,brass);
        }
    }
    void tower(int x,int y,int r,int h,bool roof);
    void hall(int x,int y,int w,int l,int h,bool damaged,bool ice=false);
    int level(int x,int y) const{return height(i,ways,x,y)-site.z-bias;}
    void roads();
    void receivers();
    void shrineFurniture();
    void support();
    void fixtures();
    void horizons();
    void frontiers();
    void earlyDistricts();
    void earlyDetails();
    void ruins();
    void mountains();
    void lanterns();
    void verges();
    void handwork();
    void lateMasonry();
    void lateDetails();
    bool protectedWalk(int x,int y) const {
        if(i==5&&x>=-104&&x<=-90&&y>=309&&y<=321)return true;
        if(i==1&&x>=16&&x<=25&&y>=-18&&y<=-2)return true;
        if(i==1&&x>=21&&x<=28&&y>=21&&y<=33)return true;
        if(map.read(x,y).aisle||max(abs(x),abs(y))>=342)return true;
        if(hasBoss(i)&&sq(x)+sq(y+48)<=sq(i==3?39:33))return true;
        if((i==3&&(outlet(x,y)||stairwell(x,y)))||deck(i,x,y)||span(i,x,y))return true;
        if(i==9&&(causeway(x,y)||riverbed(x,y)))return true;
        if(i==18&&abs(y+48)<=6&&abs(x-42)<=11)return true;
        return gallery(i,x,y)>=0;
    }
    void ashBasin();
    void hearth();
    void sanctuary();
    void dragonWall();
    void curtain();
    void tundraHall();
    void ley(int x,int y,int s=1);
    void campDetails();
    void monument(int x,int y,int r,int h,int style=0);
    void ridge(int x,int y,int r,int h,int tilt=0);
    void chapel(int x,int y,int w,int d,int h,bool ice=false);
    void tenement(int x,int y,int w,int d,int h,bool snow=false);
    void fence(int x,int y,int u,int v,int h,bool stone=false);
    void oakTree(int x,int y,int h,int crown=0);
    void landmarks();
    void shrines();
    void undercroft();
    void pell();
    void farLands();
    void sideRoutes();
    void relics();
    void camps();
    void spire(int x,int y,int r,int h,int lean=0);
    void grave(int x,int y,int h,int tilt=0);
    void brazierCup(int x,int y,int z,int h=3);
    void rock(int x,int y,int r,int h,int lean=0,bool cold=false);
    void niche(int x,int y,int z,int h,bool lit);
    void nest(int x,int y,int z);
    void bell(int x,int y,int z,int r);
    void bridge(int x,int y,int z,int span,int w,bool rope);
    void foliage(int x,int y,int h,int color);
    void rib(int x,int y,int z,int w,int h,bool fractured=false);
    void galleryHall(int w,int length,int h,int aisles,int opening,bool ruin=false);
    void colonnade(int x,int y,int w,int count,int h,bool along,bool ruin=false);
    void facade(int x,int y,int z,int r,int h,bool open);
    void screen(int x,int y,int z,int w,int h,bool across,RGB color);
    void dais(int x,int y,int z,int r,int h,bool high);
    void ashlands(int x,int y,int r,int n,bool embers);
    void fissure(int x,int y,int h,int span,bool cold=false);
    void cages(int x,int y,int z,int count,bool dangling);
    void library(int x,int y,int z,int w,int h);
    void tapers(int x,int y,int z,int n,bool cool=false);
    void lamp(int x,int y,int h,bool cold=false);
    void pennants(int x,int y,int x2,int y2,int h);
    void undercourt();
    void dress();
    void draw();
    Block floor(int x,int y,int z) const;
};
} // namespace

int routeCount(int i){return valid(i)?int(chart(i).stops.size()):0;}
Pad routePoint(int i,int n) {
    return valid(i)&&unsigned(n)<chart(i).stops.size()?chart(i).stops[n]:Pad{};
}
bool onFootpath(int i,int x,int y) {return valid(i)&&alley(i,x,y);}
int ground(int x,int y) {
    const int i=district(x/256,y/256);
    if(i<0)return 1;
    return height(i,Ways(i),x-sites[i].x(),y-sites[i].y());
}
bool hazard(int i,int x,int y) {
    return i>=0 && i<Count && scars(i,x-sites[i].x(),y-sites[i].y());
}

namespace {
#include "VigilLandArchitecture.inl"
#include "VigilLandRelief.inl"
#include "VigilLandSites.inl"
#include "VigilLandVault.inl"
#include "VigilLandFinish.inl"

#include "VigilLandVistas.inl"
#include "VigilLandPilgrimage.inl"
#include "VigilLandSanctuary.inl"
#include "VigilLandWall.inl"
#include "VigilLandRegions.inl"
#include "VigilLandEarly.inl"
#include "VigilLandBanks.inl"
#include "VigilLandDetails.inl"
#include "VigilLandLate.inl"
Block Plan::floor(int x,int y,int z) const {
    const int a=abs(x),b=abs(y),f=max(a,b),k=y+48;
    const int grainy=int(grain((x+128)/4,(y+128)/3,i)%13)-6;
    const int fine=int(grain(x,y,i)%7)-3;
    if(f>=345) {
        auto &r=ways.at(x,y);
        int side=sideOf(r,x,y);
        if(walk(site.z,r,f-256,side))
        {
            const int rough=int(grain(x/4,y/5,i)%4);
            RGB edge=i==4||i==6||i==16?0x5d633f:
                i==9||i==10||i==21||i==22||i==23?0xbcc7d5:p.rock;
            RGB bed=glaze(p.ground,rough==2?p.wall:p.rock);
            if(side>=5+rough)bed=glaze(bed,edge,2);
            if(lift(r)&&abs(f-354)<4)bed=oak;
            return tint(bed,grainy+fine,BlockRoad);
        }
    }
    if(scars(i,x,y)) {
        const bool lip=!scars(i,x-1,y)||!scars(i,x+1,y)||!scars(i,x,y-1)||!scars(i,x,y+1);
        if(i==8)return tint(lip?0xb14429:(x+y)%5?0xec5622:0xffbf51,fine,BlockBuilding);
        if(i==22)return tint(lip?0xebffff:((x+2*y)%8?0x4db4d6:0xc8ffff),fine,BlockBuilding);
        const RGB hue=i==6?0x798132:i==12?0x777231:0x83993c;
        return tint(lip?glaze(0xe6c74b,hue):grain(x,y)%15==0?0xc6d94d:hue,fine+grainy,BlockBuilding);
    }
    const int flight=gallery(i,x,y);
    if(flight>=0) {
        if(i==1 || i==25)return tint(x%4?timber:oak,fine,BlockBuilding);
        if(i==15)return tint(y%4?slate:p.wall,grainy,BlockBuilding);
        return tint(a%6?p.wall:p.edge,fine,BlockBuilding);
    }
    const bool inCourt=abs(k)<34 && a<=35 && hasBoss(i);
    const auto tr=map.read(x,y);
    const bool road=tr.edge<=0;
    const int q=sq(x)+sq(k);
    const int row=(128+y)/4,tile=(128+x+3*(row%2))/6;
    const unsigned worn=grain(tile,row,i);
    const bool joint=y%4==0||(x+128+3*(row%2))%6==0;
    RGB stone=glaze(p.ground,worn%7==0?p.rock:worn%5==0?p.edge:p.wall);
    if(joint && worn%8)stone=glaze(stone,p.rock);
    auto rubble=[&](RGB base){return tint(base,grainy+fine,BlockRock);};
    auto flag=[&](RGB base){return tint(base,grainy+fine,BlockRoad);};
    auto sod=[&](RGB base){return tint(base,grainy+fine,BlockGround);};
    const auto chip=grain((x+130)/3,(y+130)/2,i);
    if(inCourt) {
        switch(i) {
        case 0:case 17:{ // a broken dais in the flooded ash basin
            const bool dry=q<sq(10) || q>sq(26) || (abs(k)>3 && abs(x+k/3)<4);
            if(dry)return flag(q>sq(8) && q<sq(10)?p.edge:stone);
            return flag(glaze(i?0x212336:0x37536d,chip%7?p.rock:p.edge));
        }
        case 1:return flag(abs(q-13*13)<17 || abs(q-23*23)<24?p.edge:stone);
        case 2: {
            const RGB ice=glaze(stone,chip%6?0x555d6d:0x9bacc0,2);
            if(a==15||a==17||(abs(y+48)%14==0&&a>=15))return flag(glaze(ice,p.edge));
            if((q<sq(8)&&abs(x+k)%4==0)||(y< -62&&chip%5==0))
                return flag(glaze(ice,0xb0c3d2));
            return flag(ice);
        }
        case 3:return settlementFlag(x,y);
        case 4:return flag(chip%7?stone:glaze(stone,0xa45325,2));
        case 13:
            return flag(glaze(stone,chip%9==0?0x8f543d:abs(q-17*17)<25?brass:0x51443f,2));
        case 27: {
            bool rim=abs(k)%10==0 || a==12 || abs(q-22*22)<23;
            return flag(glaze(stone,rim?0xbfa46e:chip%4?0x435049:0x65736e,2));
        }
        case 5:case 9:case 15:case 23:
            if(a<7 && k> -26) {
                if(i==23&&a>=5&&k%5<=int(chip%4))return flag(glaze(0x302729,stone));
                RGB cloth=i==9?0x76405a:i==23?0x823e38:p.banner;
                if(a==6 || (a==4 && k%5==0))cloth=glaze(cloth,p.inlay,2);
                if((i==15 || i==23) && chip%4==0)return flag(stone);
                return flag(glaze(cloth,p.ground));
            }
            if(i==23&&a>15+int(chip%6)&&grain(x,k)%5)
                return flag(glaze(stone,0xe3ddd6,chip%3+1));
            return flag(a==17 || (a>16 && x%8==0 && k%8==0)?glaze(stone,p.edge,2):stone);
        case 6:return flag(chip%11==0?glaze(stone,0x622c21,3):glaze(stone,0x2b2934,2));
        case 7:return rubble(glaze(0x423640,chip%12?p.rock:bone));
        case 8:return rubble(glaze(stone,chip%7?0x282333:0x734637,3));
        case 25:return rubble(chip%4?glaze(p.ground,p.rock):glaze(p.rock,p.banner));
        case 10: {
            if(k< -10+int(chip%9) || (abs(x-9)<5 && k<12) || chip%7==1)
                return rubble(glaze(joint?0x211b27:stone,chip%11?0x241b30:0x3b3443,3));
            return flag(stone);
        }
        case 12:return flag(glaze(stone,chip%7?p.rock:0x513434,2));
        case 14:return flag(a<=4?glaze(stone,p.rock):chip%9?stone:glaze(stone,p.edge));
        case 16:{
            const bool skim=(k*3+x+int(worn%4))%17==0 && chip%3==0;
            return rubble(glaze(stone,skim?0x798b80:chip%5?0x243834:0x47594d,3));}
        case 18:return flag(glaze(stone,0xcbb185));
        case 19:return sod(glaze(0xd4d9e0,chip%4?p.edge:p.wall));
        case 20:{
            int crest=(fold(x,k,18,20)/7+k+x/4+92)%17;
            if((crest==3||crest==5)&&chip%3&&grain(x,k)%4==1)
                return rubble(chip%2?0xb74739:0x802f37);
            return rubble(chip%19==0&&grain(x,y)%4==0?0xf39479:
                   glaze(p.ground,chip%11?(crest<3?ash:p.rock):0x945245));}
        case 22:
            if(q>410&&grain(x/6,k/5)%6==0&&grain(x,y)%5==0)
                return sod(chip%2?0xa99ac7:0xd5cde5);
            return flag(q>390 && chip%3==0 && grain(x,y)%4==0?
                            0xe5e4ef:glaze(0x95bad5,chip%5==0?p.edge:p.wall));
        case 28:{
            // A film of open water would mask the near-black bed with
            // Nova's blue water pass. Carry the glints in the rock itself.
            const bool ripple=(k+int(chip%3)+x/5)%7==0 && grain(x,k)%3;
            return rubble(glaze(0x202c43,ripple?0x7c93ab:chip%5?0x34415a:0x46526f,ripple?2:1));}
        case 29:{
            // Lines of buried paving showing through wind-blown ash.
            // Distinct short runs curl around the remains of the apse.
            const int wave=(x+k/3+fold(x,k,22,29)/5+sq(k)/110+168)%21;
            RGB dust=wave<2?0xbfb1a6:wave<5?0xac9f95:0x9e948f;
            if(worn%13==0 && joint)dust=glaze(dust,p.rock,2);
            return tint(glaze(dust,chip%9?p.edge:p.wall),fine+grainy/2,BlockSand);}
        default:break;
        }
    }
    if(i==1&&q<sq(30))return flag(stone);
    if(i==1&&abs(x)<36&&y>16&&y<80) {
        int d=sq(x+4)+sq(y-56);
        return flag(abs(d-9*9)<10||abs(d-19*19)<18?p.edge:d<65?glaze(ash,slate,2):stone);
    }
    if(road) {
        switch(tr.kind) {
        case Stone:case Hall:return flag(stone);
        case Wood:return flag(glaze((x+y)%4?oak:timber,p.rock));
        case Span:
            if(i==7||i==21||i==3)return flag((x+3*y)%4?oak:timber);
            return flag(tr.edge==-1&&chip%7<2?glaze(stone,p.edge):stone);
        case Risers:return flag(glaze(stone,(z/3+tile+row)%5==0?p.wall:p.rock));
        case Wall:return flag((x/7+y/9)%5?stone:glaze(stone,p.edge));
        case Roof:return flag(glaze(slate,chip%5?p.wall:p.rock));
        case Root:{
            int line=(x+2*y+fold(x,y,10,i)/9+2048)%9;
            if(i==22&&(line<2||chip%11==0))return rubble(glaze(p.edge,ash));
            return rubble(glaze(timber,line>3?oak:p.rock,line==3?3:1));}
        case Grave:return sod(glaze(i==17?0x464858:i==5?0x776452:0x727068,chip%5?p.ground:p.rock));
        case Crypt:return flag(glaze(stone,chip%9?p.rock:bone,2));
        case Silt:
            if(i==0||i==4||i==9||i==16||i==17||i==8||i==28) {
                // The channel is shallow enough to wade end to end.
                // Use pale, broken reflections over lapis, silt or jade.
                // A completely wet terrain pass saturates blue in Nova.
                int ripple=(2*y+x/4+fold(x,y,11,i)/6+2048)%19;
                RGB pool=i==0?0x6589a2:i==4?0x536c68:i==9?0x536d8a:i==16?0x4e827e:
                    i==8?0x425960:i==17?0x33394b:0x313b5a;
                if(tr.edge>=-int(chip%4))return rubble(glaze(pool,p.ground,3));
                if(ripple<2&&chip%4!=0)return rubble(glaze(pool,i==0?0xcde6e8:i==8?0x899e9b:p.edge,2));
                if(i==0&&ripple==4&&chip%13==0)return tint(glaze(pool,0x889f9f),fine,BlockBuilding);
                if(ripple<6||chip%6==0)pool=glaze(pool,i==0?0x93b3ba:p.rock);
                return rubble(pool);
            }
            if(i==6||i==12||i==25)return sod(glaze(p.ground,0x47432d,2));
            if(i==26)return rubble(glaze(p.rock,0x324239,2));
            if(i==8)return rubble(glaze(0x4b4145,chip%8?p.ground:p.rock));
            return rubble(glaze(i==17?0x222133:i==28?0x1c2b43:0x455465,chip%12?p.rock:p.edge));
        case Ice:return rubble(glaze(0xa0b5cf,chip%6?p.edge:p.rock));
        case Snow:return tint(glaze(p.edge,p.ground),fine,BlockSnow);
        case Ash:return tint(glaze(p.ground,chip%9?p.edge:p.rock),fine+grainy,BlockSand);
        case Cloud:return sod(glaze(0xd4d9e0,p.wall));
        case Ruin:return rubble(glaze(stone,p.rock));
        default:return sod(glaze(p.ground,i==4?0x89643e:0x5c6045,2));
        }
    }
    const int ledge=fold(x,y,19,i+131);
    if(i==9||i==10||i==21||i==22||i==23)
        return tint(glaze(p.edge,p.rock,ledge<-20?2:1),fine+grainy,BlockSnow);
    if(i==20||i==24||i==29)return tint(glaze(p.ground,ledge>12?p.edge:p.rock),fine+grainy,BlockSand);
    if(i==4||i==6||i==16||i==26||i==3)
        return sod(glaze(i==4?0x785933:0x58613d,ledge>6?p.ground:p.rock,2));
    if(i==0||i==17)return rubble(glaze(p.rock,ledge>2?p.ground:0x4a5044,2));
    return rubble(glaze(p.rock,ledge>2?p.wall:p.ground,ledge< -8?1:2));
}

void Plan::draw() {
    const bool middle=west==-128&&north==-128;
    if(middle) {
        landmarks();
        sideRoutes();
        dress();
    }
    // Every far landmark is clipped in site space, so spires, canopies
    // and cell vaults continue across zone edges with no duplicate lamps.
    horizons();
    if(i>=3&&i<=10)earlyDistricts();
    if(i>=11)lateMasonry();
    lanterns();
    roads();
    camps();
    fixtures();
    campDetails();
    // First cut the large architectural masses at the width of
    // the street. Small furniture and banks can overlap its shoulders.
    const auto masonry=runs.size();
    fitting=true;
    verges();
    handwork();
    if(i>=3&&i<=10)earlyDetails();
    if(i>=11)lateDetails();
    if(Shards&bit(i))relics();
    // These fit their own smaller clearance envelopes. Do not let a
    // street cut remove the rails from a gate, chair or anvil.
    const auto finish=runs.size();
    receivers();
    if(i==1&&middle)shrineFurniture();

    struct Limits {int floor,base,top;short open,roof;};
    std::vector<Limits> limits(65536);
    for(int y=north;y<north+256;++y)for(int x=west;x<west+256;++x) {
        const int h=height(i,ways,x,y);
        const Trace t=map.read(x,y);
        const int f=max(abs(x),abs(y));
        int base=h-2,open=0,roof=0;
        if(i==3 && (sq(x)+sq(y+48)<=sq(39) || (x>=25&&x<=46&&y>=-69&&y<=-24)))base=site.z-OrchardDrop-2;
        if(covered(t.kind)&&t.edge<=2 && f<342 && f>(i==11||i==7?48:74)) {
            int radius=t.kind==Crypt?12:17;
            const int clear=radius+clamp(-int(t.edge),0,8);
            roof=t.h-max(0,int(t.edge))+clear;
            if(t.edge>0&&t.kind==Crypt)roof=max(h,roof);
        }
        if(gallery(i,x,y)>6)base=min(base,site.z-2);
        if((spans(t.kind)&&t.edge<=0&&!court(x,y)&&f>54)||span(i,x,y)) {
            const int gap=span(i,x,y)?clamp(min(y+3,36-y),0,12):i==7||i==21||i==25?27:18;
            if(h>gap+2) {
                open=h-gap;
                base=min(base,open-2);
            }
        }
        if(i==9&&riverbed(x,y)) {
            base=min(base,site.z-32);
            open=0;
        }
        if(i==1 && abs(x+4)<53&&abs(y-48)<56&&h<=site.z+30)base=min(base,site.z-4);
        limits[cell(x,y)]={h,base,max(h,roof+3),short(open),short(roof)};
    }
    for(const auto &r:runs) {
        auto &b=limits[cell(r.x,r.y)];
        b.base=min(b.base,site.z+r.lo);
        b.top=max(b.top,site.z+r.hi+1);
    }
    const bool hot=i==8||i==25,ice=i==9||i==10||(i>=21&&i<=23);
    for(int y=north;y<north+256;++y)for(int x=west;x<west+256;++x) {
        const int n=cell(x,y);
        auto &b=limits[n];
        for(int d:{-256,-1,1,256}) {
            if((d==-1&&x==west)||(d==1&&x==west+255)||(n+d<0||n+d>=65536)) {
                const int u=x+(d==1)-(d==-1),v=y+(d==256)-(d==-256);
                b.base=min(b.base,ground(site.x()+u,site.y()+v)-1);
                continue;
            }
            b.base=min(b.base,limits[n+d].floor-1);
        }
        Field &f=zone.m_fields[n];
        f.humidity=i==6||i==26?.92f:hot?.04f:.47f;
        f.temperature=ice?.08f:hot?.97f:.49f;
        f.firelands=hot?1.f:0.f;
        f.m_groundZ=b.floor-1;f.m_baseZ=b.base;
        f.resize(b.top-b.base,0);
        for(int h=b.base;h<b.floor-1;++h) {
            if(b.open&&h>=b.open&&h<b.floor-2) {
                const bool pier=abs(x%17)<=1&&abs(y%17)<=1;
                if(!pier)continue;
            }
            f.m_blocks[h-b.base]=tint(p.rock,int(grain(x/3,y/4,h/4)%15)-7,BlockRock);
        }
        f.m_blocks[b.floor-1-b.base]=floor(x,y,b.floor);
        if(b.roof>0) {
            auto t=map.read(x,y);
            const bool buttress=t.edge>0&&t.kind==Crypt;
            for(int h=max(b.floor,buttress?b.floor:int(b.roof));h<=b.roof+2;++h) {
                const auto color=t.kind==Crypt?glaze(p.rock,p.wall):glaze(p.wall,p.ground);
                f.m_blocks[h-b.base]=tint(color,int(grain(x/3,y/4,h/3)%13)-6,BlockBuilding);
            }
        }
    }
    auto install=[&](const Run &r) {
        Field &f=zone.m_fields[cell(r.x,r.y)];
        const int base=site.z-f.m_baseZ;
        for(int h=r.lo;h<=r.hi;++h) {
            const int texture=int(grain((int(r.x)+384)/3,(int(r.y)+384)/4,h/3)%11)-5;
            f.m_blocks[h+base]=tint(r.rgb,texture,r.type);
        }
    };
    for(std::size_t n=0;n<masonry;++n)install(runs[n]);
    // Clear the actual walking surface. Open a vault through a supporting
    // wall rather than deleting a whole facade. Avoid erasing the upper
    // wyvern ledge and the return steps at the broken Orchard Blight floor.
    for(int y=north;y<north+256;++y)for(int x=west;x<west+256;++x) {
        int d=max(abs(x),abs(y));
        const auto t=map.read(x,y);
        bool ring=hasBoss(i)&&(i==3?pit(x,y):court(x,y));
        const Road &r=ways.at(x,y);
        int side=sideOf(r,x,y);
        bool passage=d>=345&&walk(site.z,r,d-256,side);
        const bool terrace=i==5&&x>=-104&&x<=-90&&y>=309&&y<=321;
        const bool counter=i==1&&((x>=16&&x<=25&&y>=-18&&y<=-2)||
            (x>=21&&x<=28&&y>=21&&y<=33)||(abs(x+4)<=5&&y>=34&&y<=38));
        if(!ring&&!passage&&!terrace&&!counter&&(t.edge>0||(t.room&&!t.aisle)))continue;
        // Preserve camera headroom at the inside corners of galleries.
        const bool landing=cameraPad(i,x,y);
        const bool shaft=passage&&lift(r)&&side<=4;
        int clearance=ring?25:shaft?39:landing?15:passage?9:t.edge< -3?12:10;
        if(passage&&side<=4&&abs(d-360)<=3&&door(r.number)&&links[r.number].a==i)
            clearance=lift(r)?46:26;
        if(i==2&&abs(y-tundraDoor().y)<=2&&abs(x)<=6)clearance=46;
        auto &f=zone.m_fields[cell(x,y)];
        const int start=f.m_groundZ+1;
        int limit=min(f.m_baseZ+f.m_size,start+clearance);
        for(int h=start;h<limit;++h) {
            if(deck(i,x,y)&&h==site.z+7)continue;
            if(i==0&&abs(y-320)<=4&&h<start+3) {
                int u=x+238;
                if(abs(u)==3 || (y==324&&abs(u)<=2&&h==start) ||
                   (u>=-10&&u<=-5))continue;
            }
            f.m_blocks[h-f.m_baseZ]=Block();
        }
        if(i==0&&abs(y-320)<=4&&abs(x+238)<=3)
            f.m_blocks[start-f.m_baseZ-1]=tint(glaze(p.ground,slate),int(grain(x,y)%7)-3,BlockRock);
        if(!f.m_blocks[start-f.m_baseZ-1].isSolid())
            f.m_blocks[start-f.m_baseZ-1]=floor(x,y,start);
        if(gallery(i,x,y)>6) {
            if(y%10||x%5)
                for(int k=max(f.m_baseZ,site.z);k<start-2;++k)f.m_blocks[k-f.m_baseZ]=Block();
            f.m_blocks[site.z-1-f.m_baseZ]=tint(p.wall,0,BlockBuilding);
        }
    }
    // A detail placed in several adjacent columns cannot protrude
    // sideways into a protected actor, prompt, camera, flight or step.
    for(std::size_t j=masonry;j<finish;++j) {
        auto r=runs[j];
        if(protectedWalk(r.x,r.y)) {
            if(max(abs(int(r.x)),abs(int(r.y)))>=342)continue;
            const auto &column=limits[cell(r.x,r.y)];
            int head=hasBoss(i)&&court(r.x,r.y)?25:cameraPad(i,r.x,r.y)?15:12;
            r.lo=short(max(int(r.lo),column.floor-site.z+head));
            if(r.lo>r.hi)continue;
        }
        install(r);
    }
    for(std::size_t j=finish;j<runs.size();++j)install(runs[j]);
    // Cut the old river channel last, including any diagonal struts
    // along the side of the span. The northern district and its shore
    // both remain reachable independently via the pilgrim's kitchen.
    if(i==9)for(int x=-68;x<=-34;++x)for(int y=estuary(x)-8;y<=estuary(x)+8;++y) {
        if(!contains(x,y))continue;
        auto &f=zone.m_fields[cell(x,y)];
        int lo=site.z-30-f.m_baseZ;
        if(lo<=0||lo>f.m_size)continue;
        int top=min(f.m_size,lo+23-abs(y-estuary(x)));
        for(int b=lo;b<top;++b)f.m_blocks[b]=Block();
        f.m_blocks[lo-1]=tint((y+x/3)%7?0x536d8a:0x889bb6,int(grain(x,y)%9)-4,BlockRock);
    }
    if(i==1&&middle) {
        // The low procession runs under the tallest seat. The chart
        // still names its upper floor for the ceremony and map.
        for(int y=6;y<=33;++y)for(int x=-9;x<=1;++x) {
            if(!shrinePass(x,y))continue;
            auto &field=zone.m_fields[cell(x,y)];
            const int datum=site.z-field.m_baseZ;
            const int low=clamp((19-y)/3,0,4);
            const int crown=12-abs(x+4)/2;
            for(int t=low;t<crown;++t)field.m_blocks[datum+t]=Block();
            field.m_blocks[datum+low-1]=tint(y%4?p.wall:p.rock,0,BlockBuilding);
            field.m_blocks[datum+crown]=tint((y%6==2)?p.edge:p.rock,0,BlockBuilding);
        }
    }
    if(i==3&&middle)undercourt();
    support();
    #include "VigilLandCover.inl"
    affix();
}
#include "VigilLandSupport.inl"
} // namespace

unsigned orchardRevision() {return vaultRevision.load(std::memory_order_acquire);}

bool setOrchardCourt(World &w,bool broken) {
    if(!active(w))return false;
    w.enterZones();
    struct Guard {World &w;~Guard(){w.leaveZones();}} guard{w};
    const auto &s=sites[3];
    Zone *z=w.zone(s.x()/256,s.y()/256);
    if(!z || !z->m_fields || z->m_fields[128+80*256].m_groundZ==s.z-1-(broken?OrchardDrop:0))
        return false;
    // Do not consume a pending change or publish a partial floor if the
    // loader has not yet installed a complete set of vault columns.
    for(int y=-81;y<=-15;++y)for(int x=-33;x<=44;++x) {
        const int depth=vaultDepth(x,y);
        if(!depth)continue;
        const auto &f=z->m_fields[x+128+(y+128)*256];
        const int cap=s.z-1-f.m_baseZ;
        if(!f.m_blocks || cap<depth || cap>=f.m_size)return false;
    }
    for(int y=-81;y<=-15;++y)for(int x=-33;x<=44;++x) {
        const int depth=vaultDepth(x,y);
        if(!depth)continue;
        auto &f=z->m_fields[x+128+(y+128)*256];
        // A spectator standing over the covered side vault keeps their
        // footing. Only the last seven treads open to the exterior.
        if(pit(x,y)||depth<=7)
            f.m_blocks[s.z-1-f.m_baseZ]=broken?Block():settlementFlag(x,y);
        f.m_groundZ=s.z-1-(broken?depth:0);
    }
#ifndef CUBE_SERVER
    // No per-cell block messages. The local updater batches this exact
    // footprint and the shading halo into one timestamped mesh publication.
    vaultRevision.fetch_add(1,std::memory_order_release);
    if(w.m_localPlayer || w.m_client) {
        const int a=(s.x()-33)/BlocksPerChunk,b=(s.x()+44)/BlocksPerChunk;
        const int c=(s.y()-81)/BlocksPerChunk,d=(s.y()-15)/BlocksPerChunk;
        for(int y=c-1;y<=d+1;++y)for(int x=a-1;x<=b+1;++x) {
            w.m_journey.renderChunks.emplace(x,y);
            if(x>=a&&x<=b&&y>=c&&y<=d)
                z->m_countryDirty.fetch_or(1ull<<((x%8)+8*(y%8)),std::memory_order_relaxed);
        }
    }
#endif
    return true;
}

// Feather the outskirts into the actual hills instead of continuing the
// old backdrop into the next land. The inner courts, paths, and post pads
// stay at their authored heights. A shared lift has no exterior bank.
static void verge(World &w, Zone &zone, int i) {
    const Site &s=sites[i];
    const int x0=zone.m_position[0]*256,y0=zone.m_position[1]*256;
    if(s.x()/256==zone.m_position[0] && s.y()/256==zone.m_position[1])return;
    const Ways roads(i);
    // A bridle stair runs along the face of each former through-road.
    // This gives the climb enough run even on a very high mountain.
    struct Landing {int side,edge,base,run,to;};
    Landing ways[4]{};
    for(int k=0;k<4;++k) {
        const auto ramp=entrance(i,k,roads);
        if(!ramp.edge)continue;
        const int side=ramp.side,edge=ramp.edge;
        const int dir=(k&1)?1:-1;
        const int cx=k<2?edge*dir:side,cy=k<2?side:edge*dir;
        const int base=ground(s.x()+cx,s.y()+cy)-1;
        const int wx=s.x()+ramp.x,wy=s.y()+ramp.y;
        int end=max(0,int(w.wildSurfaceAt(wx,wy)));
        ways[k]={side,edge,base,StairRun,end};
    }
    // The road survey includes the final native hill profile. Look it
    // up lazily every fourth voxel in the transition and at every voxel
    // on its outermost edge. Never fetch or generate a neighbouring zone.
    std::array<float,65*65> hills{};
    auto sample=[&](int a,int b) {
        float &z=hills[a+65*b];
        if(z==0)z=max(1.f,w.wildSurfaceAt(x0+4*a,y0+4*b)+1.f);
        return z-1;
    };
    const auto &p=palettes[i];
    for(int v=0;v<256;++v)for(int u=0;u<256;++u) {
        const int x=x0+u-s.x(),y=y0+v-s.y();
        const int wx=x0+u,wy=y0+v;
        int east=abs(x+(x<0)),south=abs(y+(y<0));
        if(lift(roads.d[x>0]))east=0;
        if(lift(roads.d[2+(y>0)]))south=0;
        const int edge=max(east,south);
        if(edge<315 && i!=3 && i!=20)continue;
        const int k=east>south?int(x>0):2+int(y>0);
        const auto &q=ways[k];
        const int across=(k<2?y:x),out=abs(k<2?x:y);
        const int along=(across-q.side)*(q.side<0?1:-1);
        int widthToPath=999,step=0;
        if(q.run) {
            // Preserve the old approach and the station at its end.
            if(out<=q.edge && abs(along)<=8)continue;
            const int in=max(abs(along),max(q.edge-out,out-364));
            const int turn=max(abs(out-364),max(-along,along-q.run));
            const int exit=max(abs(along-q.run),364-out);
            widthToPath=min(in,min(turn,exit));
            if(in==widthToPath)step=0;
            else if(exit==widthToPath)step=q.run;
            else step=clamp(along-4,0,q.run-8);
        }
        if(edge<315&&widthToPath>8)continue;
        // The last block meets the first native column on the other
        // side, including when the hill is steeper than a single step.
        int width=clamp(56+fold(wx,wy,55,31)/4,42,68);
        float t=clamp((edge+width-382.f)/width,0.f,1.f);
        if(t<=0&&widthToPath>8)continue;
        t=t*t*(3-2*t);
        float h;
        if(edge==383) {
            const int nx=wx+(k<2?(x>0?1:-1):0);
            const int ny=wy+(k<2?0:(y>0?1:-1));
            h=float(max(0,int(w.wildSurfaceAt(nx,ny))));
        } else {
            const int a=u/4,b=v/4;
            const float fx=(u%4)*.25f,fy=(v%4)*.25f;
            h=(1-fy)*((1-fx)*sample(a,b)+fx*sample(a+1,b))+
                  fy*((1-fx)*sample(a,b+1)+fx*sample(a+1,b+1));
        }
        Field &f=zone.m_fields[u+256*v];
        int z=int((1-t)*f.m_groundZ+t*h+.45f);
        if(widthToPath<=8) {
            const int mix=clamp(widthToPath-3,0,5);
            int level=q.base+(q.to-q.base)*min(step,q.run-8)/(q.run-8);
            z=(z*mix+(5-mix)*level)/5;
        } else if(t<.12f && z==f.m_groundZ)continue;
        f.m_baseZ=z-10;
        f.m_groundZ=z;
        f.resize(11,0);
        for(int j=0;j<10;++j)
            f.m_blocks[j]=tint(p.rock,int(grain(wx/3,wy/3,(z+j)/3)%15)-7,BlockRock);
        const auto rgb=w.groundColor(wx,wy,z,nullptr);
        unsigned native=0;
        for(int j=0;j<3;++j)native=(native<<8)|unsigned(clamp(int(rgb[j]),0,255));
        const int fleck=int(grain(wx,wy,3)%11)-5;
        if(widthToPath<=3) {
            const auto stone=widthToPath==3?p.edge:glaze(p.rock,p.ground,2);
            f.m_blocks[10]=tint(stone,fleck+((wx/3+wy/3)%2)*5,BlockRock);
        } else f.m_blocks[10]=tint(glaze(p.ground,native,unsigned(clamp(int(t*4.5f),0,4))),fleck,
            z>1&&t>.63f?BlockGrass:BlockRock);
    }
}

void landscape(World &w,Zone &zone) {
    int i=district(zone.m_position[0],zone.m_position[1]);
    if(i>=0) {
        Plan(zone,i).draw();
        verge(w,zone,i);
    }
}
} // namespace cube::vigil
