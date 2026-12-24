// Thirty connected precincts. All coordinates in the builders are relative
// to the site's standing plane. Use absolute integer blocks only at the boundary:
// a float at this distance from (0,0) cannot name the centre of a voxel.
#include "cube/VigilLand.h"
#include "cube/VigilRules.h"
#include "cube/World.h"
#include "cube/WorldDimensions.h"
#include "cube/Field.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>

namespace cube::vigil {
int district(int zx,int zy) {
    // Region snapshots ask about hundreds of empty sectors per district.
    // Keep the map allocation-free and independent of load order.
    static constexpr auto map=[]() constexpr {
        std::array<unsigned char,16*16> tab{};
        for(int i=0;i<Count;++i)tab[(5+sites[i].col)+16*(5+sites[i].row)]=static_cast<unsigned char>(i+1);
        return tab;
    }();
    const unsigned x=unsigned(zx-Origin/256+5),y=unsigned(zy-Origin/256+5);
    return x<16 && y<16?int(map[x+y*16])-1:-1;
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
// Ash cliffs, shrine, High Wall, settlement, Crucifixion Woods
    {0x414557,0x72737a,0x817e7b,0xc9beb1,0xe4ba80,0x82503e},
    {0x382f39,0x68574f,0x745b53,0xcdab86,0xffca65,0x883b34},
    {0x383d49,0x847d72,0x69696a,0xc1af90,0xeeb556,0x803737},
    {0x493e3d,0x826853,0x775548,0xd5ae7c,0xffaa43,0x983b25},
    {0x383d37,0x816344,0x727562,0xc9b68d,0xa997d7,0x704575},
// Cathedral, Farron, Carthus, lake, Irithyll
    {0x3c3236,0x766357,0x88776e,0xd7b590,0xffc775,0x762e38},
    {0x343730,0x65614a,0x696956,0xb29e75,0xf1954c,0x77342d},
    {0x403740,0x786861,0x70605a,0xcdad8e,0xffb965,0x6c4644},
    {0x381e24,0x6e4943,0x74443b,0xc87c53,0xff7f32,0x9f3b26},
    {0x404465,0x939db8,0x687697,0xe3f1ff,0x92eaff,0x37396d},
// Anor Londo, dungeon, capital, chapel, castle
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
// Plan the journey in section as well as in plan. The first three entries
// are the trail centre at the lip, dogleg and last turn (y=34, 14, 0).
// A negative rise cuts a ravine instead. Tangled shores and ridgelines have
// separate relief, so the camp and boss floor can remain exact save points.
struct Trail { int lip,turn,door,rise,west,east,width; };
constexpr Trail paths[Count]={
    {-11,-26,-12, 7, 14,-7,5}, {3,0,0,0, 8,14,8}, {17,28,9,-10,-12,14,5},
    {-18,-28,-18, 9,11,-14,4}, {12,26,22,-6,-7,8,5}, {-15,-20,0,14,11,16,6},
    {9,-7,-12,0,3,2,4}, {-18,-25,-4,-13,16,12,4}, {13,20,11,0,5,9,5},
    {0,-7,-16,10,-14,15,5}, {0,0,0,16,17,17,9}, {-18,-33,-22,-10,13,12,4},
    {12,18,10,0,6,10,4}, {-8,-7,0,5,12,16,7}, {9,23,15,13,18,-16,5},
    {-14,-26,-18,15,-15,14,6}, {12,20,1,-9,6,9,6}, {-11,-26,-12,7,14,-7,5},
    {17,28,27,7,21,-14,5}, {-12,-15,0,14,-21,17,5}, {14,9,-7,11,-11,9,5},
    {-13,-30,-22,12,16,-18,5}, {15,24,7,0,9,12,4}, {5,0,-4,8,18,13,6},
    {18,29,10,-12,-16,18,4}, {-14,-7,9,0,7,9,4}, {-12,-22,-14,-10,15,-12,6},
    {10,22,14,13,19,-14,6}, {-18,-24,-6,-15,17,15,4}, {-10,11,12,8,7,11,7}
};
int trail(int i,int y) {
    const auto &t=paths[i];
    if(y>=50 || y<=-14)return 0;
    if(y>=34)return t.lip*(50-y)/16;
    if(y>=14)return t.lip+(t.turn-t.lip)*(34-y)/20;
    if(y>=0)return t.turn+(t.door-t.turn)*(14-y)/14;
    return t.door*(14+y)/14;
}
bool court(int x,int y) {return sq(x)+sq(y+48)<=sq(31);}
// The east stair turns once below the paved court. Its upper outlet is
// independent of the through road, the riverside fire and the east hoist.
bool pit(int x,int y) {return sq(x)+sq(y+48)<=sq(33);}
bool stairwell(int x,int y) {
    return (x>=26 && x<=44 && y>=-67 && y<=-61) ||
           (x>=38 && x<=44 && y>=-61 && y< -25);
}
int vaultDepth(int x,int y) {
    if(pit(x,y))return GreatwoodDrop;
    return stairwell(x,y)?min(GreatwoodDrop,-25-y):0;
}
bool outlet(int x,int y) {
    return (x>=38 && x<=44 && y>=-32 && y<=-19) ||
           (x>=38 && x<=62 && y>=-25 && y<=-19);
}
bool protectedPad(int x,int y) {
    return (abs(y-56)<=6 && abs(x)<=27) ||
           (abs(abs(x)-60)<=5 && abs(abs(y)-32)<=5);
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
    // Walk up from the inner concourse onto a real overhanging floor.
    if(i==1 && abs(x+41)<=4 && y>=18 && y<=49)return clamp(49-y,0,13);
    if(i==15 && abs(x-42)<=9 && y>=8 && y<=49)return clamp(49-y,0,16);
    if(i==15 && abs(x-42)<=3 && y>=-8 && y<8)return y+8;
    if(i==16 && abs(x-42)<=6 && y>=8 && y<=49)return clamp(49-y,0,12);
    if(i==15 && abs(x+64)<=7 && y>=-66 && y<=-37)return clamp(-37-y,0,13);
    if(i==25 && abs(x)<=54 && abs(y-rootBranch(x))<=3)return clamp(54-abs(x),0,13);
    return -1;
}
bool passage(int i,int x,int y) {
    // Secondary paths have their own landings. The narrow return and the
    // blind turn behind a rock, screen or shelf distinguish these from roads.
    switch(i) {
    case 2:
        return abs(x-19)<=4 && y>=-88 && y<=-77;
    case 0:case 17:
        return (abs(x-60)<=4 && y>=-47 && y<=-31) ||
               (x>=57 && x<=74 && (abs(y+45)<=3 || abs(y+59)<=4)) ||
               (abs(x-72)<=3 && y>=-61 && y<=-43);
    case 8:
        // The lake is entered from behind the court. A ledge above the
        // first lava shelf lets the traveler reach the catacombs or the
        // interior fire without starting the king's fight.
        return (abs(y+93)<=3 && x>=-63 && x<=5) ||
               (abs(x+60)<=4 && y>=-95 && y<=-29);
    case 11:
        return (abs(x-60)<=3 && y>=-71 && y<=-29) ||
               (abs(y+69)<=3 && x>=9 && x<=62);
    case 15:
        return (x>=39 && x<=62 && abs(y+32)<=3) ||
               (abs(x-42)<=3 && y>=-34 && y<=-8);
    case 16:
        return (abs(x+78)<=3 && y>=-33 && y<=3) ||
               (x>=-81 && x<=-58 && abs(y+32)<=3);
    case 19:
        return x>=56 && x<=69 && y>=-62 && y<=-30;
    case 21:
        return (x>=-63 && x<=-22 && abs(y+36)<=3) ||
               (abs(x+25)<=3 && y>=-37 && y<=-16);
    case 23:case 24:
        return (x>=57 && x<=84 && abs(y-44)<=3) ||
               (abs(x-82)<=3 && y>=-3 && y<=46);
    case 25:
        return (abs(x)>=54 && abs(x)<=62 && abs(y-8)<=3) || (x>=-6 && x<=62 && abs(y)<=3);
    case 26:
        return (abs(y+59)<=4 && x>=4 && x<=63) ||
               (abs(x+49)<=3 && y>=-60 && y<=-29) ||
               (abs(y+58)<=3 && x>=-52 && x<=5);
    case 28:
        return abs(x+80)<=4 && y>=-33 && y<=4 ||
               abs(y+32)<=3 && x>=-83 && x<=-58;
    default:return false;
    }
}
bool shardAisle(int i,int x,int y) {
    if(i!=2&&i!=3&&i!=4&&i!=5&&i!=6&&i!=8&&i!=10&&i!=11&&i!=15&&i!=16)return false;
    const auto b=shard(i);
    // Keep the false wall intact. Both the ruin tunnel and the prison
    // chest room are entered from the side through their own doorways.
    if(i==8 || i==11) {
        int d=(i==8?1:-1)*(x-b.x);
        return abs(y-b.y)<=2 && d>=0 && d<=15;
    }
    return abs(x-b.x)<=2 && y>=b.y && y<=b.y+15;
}
bool detour(int i,int x,int y) {
    // Keep an ungated approach from a side court to each secondary fire.
    if(passage(i,x,y))return true;
    if(i==1)for(int n=0;n<4;++n) {
        const auto b=throne(n);
        if(abs(x-b.x)<=4 && y>=b.y-2 && y<=54)return true;
    }
    if(i==27 && abs(x+32)<=5 && y>=-19 && y<=56)return true;
    if(i==8 && x>=17 && x<=36 && abs(y-16)<=4)return true;
    if(i==6)for(int n=0;n<3;++n) {
        const auto b=brazier(n);
        const int u=b.x<0?-60:60;
        if(x>=min(u,b.x)-4 && x<=max(u,b.x)+4 && abs(y-b.y)<=4)return true;
    }
    for(int k=0;k<2;++k) {
        const auto b=outpost(i,k);
        if(!b.x)break;
        const int u=b.x<0?-60:60;
        if(abs(x-b.x)<=6 && abs(y-b.y)<=6)return true;
        if(x>=min(u,b.x)-3 && x<=max(u,b.x)+3 && abs(y-b.y)<=3)return true;
        if(b.y< -32 && abs(x-u)<=4 && y>=b.y-3 && y<=-29)return true;
    }
    if(i==1 || i==15 || i==16)return false;
    if(shardAisle(i,x,y))return true;
    const auto b=shard(i);
    const int u=b.x<0?-60:60;
    if(u==b.x && b.y==-32)return false;
    if(x>=min(u,b.x)-3 && x<=max(u,b.x)+3 && abs(y-b.y)<=3)return true;
    return b.y< -32 && abs(x-u)<=4 && y>=b.y-3 && y<=-29;
}
bool alley(int i,int x,int y) {
    const int a=abs(x);
    // Don't tunnel through a rear altar with no road on its far side.
    // Offset passages only need a walkable ledge in front of the apse.
    if(y<=-68 && y>=-82) {
        const auto pad=portal(i);
        if(a<=abs(pad.x)+4 && y>=pad.y-3) {
            for(int j=0;j<Roads;++j)
                if(warp(j)&&(links[j].a==i || (j==30 && links[j].b==i)))return true;
        }
        if(detour(i,x,y))return true;
    }
    if((max(a,abs(y))>85 || y<=-74) && min(a,abs(y))<=7) {
        const int edge=y<=-74?73:85;
        for(int road=0;road<Roads;++road) {
            if(warp(road))continue;
            int to=links[road].a==i?links[road].b:links[road].b==i?links[road].a:-1;
            if(to<0)continue;
            if(x*(sites[to].col-sites[i].col)+y*(sites[to].row-sites[i].row)>edge)return true;
        }
        return false;
    }
    if(!hasBoss(i) && y>=-77 && y<=-12 && a<=5)return true;
    if(y>48 && abs(y-56)<=4 && a<=64)return true;
    if(y>=-37 && y<=55 && abs(a-60)<=4)return true;
    if(abs(y)<=4 && a>=52)return true;
    if(y>=46 && a<=5)return true;
    if(detour(i,x,y) || gallery(i,x,y)>=0)return true;
    if(i==1 && a<38 && y<=37 && y>=-17)
        return y>=32 || y<=-11 || abs(a-33)<=3;
    if(i==18 && x>=35 && x<=64 && abs(y+48)<=4)return true;
    if(i==18 && abs(x-60)<=4 && y>=-52 && y<=-35)return true;
    // A side gate into a church transept, or a roof route to the approach.
    if(abs(y-18)<=3 && a<=60 && (i==2 || i==4 || i==5 || i==7 ||
       i==9 || i==11 || i==14 || i==15 || i==18 || i==21 || i==24 || i==27))return true;
    return y>=-18 && y<=55 && abs(x-trail(i,y))<=paths[i].width;
}
bool scars(int i,int x,int y) {
    if(i!=6 && i!=8 && i!=12 && i!=22 && i!=25)return false;
    if(abs(x)>80 || y< -75 || y>47 || court(x,y) || protectedPad(x,y) || alley(i,x,y))return false;
    const int a=abs(x),n=int(grain((x+130)/4,(y+130)/4,i)%5);
    switch(i) {
    case 6:return sq(a-32)+sq(y-20)<sq(23+n) || sq(a-47)*2+sq(y+32)<sq(17+n);
    case 8:return abs(a-(23+(y+13)/4))<5+n && y>=-10 && y<=37 ||
                  sq(a-45)+sq(y+24)<sq(12+n);
    case 12:return sq(a-34)+sq(y-15)<sq(19+n) || sq(x+51)*2+sq(y+41)<sq(18+n);
    case 22:return abs(a-37+(y+13)/4)<2+n && y>-6 && y<40 ||
                   sq(a-44)+sq(y+33)<sq(12+n);
    case 25:return sq(x-28)+sq(y-21)<sq(18+n) || sq(x+38)+sq(y-2)<sq(15+n);
    default:return false;
    }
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
bool bent(const Road &r,int z) { return lift(r) || abs(sites[r.id].z-z)>48; }
// Short crossings use straight steps. The long ones make two right-angle
// returns, so even the 59-block descent never asks for a two-block jump.
// Each half arrives on the same five-wide flat landing at the stream seam.
int stair(int z,const Road &r,int f,int side) {
    if(f<=102) return z;
    const int change=(sites[r.id].z+z)/2-z;
    if(!bent(r,z)) return z+change*min(24,f-102)/24;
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
// Seam heights use the same formula on both sides. Away from a crossing,
// eroded stacks and talus break the vertical edge well inside the sector.
int height(int i,const Ways &ways,int x,int y) {
    const int z=sites[i].z,a=abs(x),b=abs(y);
    const int f=max(a,b), s=min(a,b);
    const auto &t=paths[i];
    if(f>97) {
        const Road &r=ways.at(x,y);
        if(walk(z,r,f,s)) return stair(z,r,f,s);
        if(r.id>=0 && s<=20 && bent(r,z) && f>107)
            return stair(z,r,f,14)-clamp(13-s,0,3);
        if(f>=124)return 1;
    }
    if(court(x,y)||protectedPad(x,y))return z;
    if(i==3 && (pit(x,y)||stairwell(x,y)||outlet(x,y)))return z;
    // The director tracks the cinder at ground height from a wide arc.
    // Keep the front of the hollow clear, climb to the summit off camera.
    if(i==20 && a<=20 && y>=-21 && y<=25)
        return z+clamp((y-8)*11/16,0,11);
    const int level=gallery(i,x,y);
    if(level>=0)return z+level;
    if(detour(i,x,y))return z;
    if(scars(i,x,y))return z-1;
    if(i==18 && x>=35 && x<=50 && abs(y+48)<=4)
        return z+clamp(49-x,0,8);
    const bool path=alley(i,x,y);
    if(path && f<=97 && (a>=51 || y<=-12 || y>=48))return z;
    int step=clamp(min(51-a,min(48-y,12+y)),0,16);
    int h=t.rise*step/16;
    if(path && f<=97)return z+h;
    if(i==27 && x>=-53 && x<=-11 && y>=-3 && y<=36)
        return z-clamp(min(y+3,36-y),0,12);
    if(i==29 && f<82 && y< -18) {
        // Receding ridges skirt Gael's open running space. The ramp crests
        // stay low enough to survey the salt flats from the broken mausoleum.
        int d=min(abs(x+41)+abs(y+54),abs(x-44)+abs(y+42));
        int rise=clamp(18-d/2,0,13);
        return z+min(rise,clamp(a-31,0,15));
    }
    // Fanned cliff courses made from two independent broken contour lines.
    const int erosion=int(grain((x+128)/5,(y+128)/4,i)%5);
    const int toe=int(grain((x+128)/12,(y+128)/11,i)%10);
    const int lip=103+toe-erosion-(s>42?(s-42)*2/5:0);
    if(f>=lip-8) {
        const int distance=max(0,f-lip+8);
        return max(1,z-distance*distance*(z+45)/276);
    }
    if((i==6 || i==8 || i==12 || i==22 || i==25) && a<68 && y<47)return z;
    // Preserve a route beside each outlying tower. Ramps rise at most
    // one block per step and flatten out on the ledge around the post.
    if(a>=65) {
        int slope=clamp(min(a-65,b-5),0,16);
        if(y>44)slope=min(slope,clamp(abs(y-56)-4,0,16));
        h=(x>0?t.east:t.west)*slope/16;
    }
    if(y>66) {
        h=(x>0?t.west:t.east)*clamp(min(y-66,a-7),0,16)/16;
    }
    if(y<=-18 && a<54) {
        if(i==29 || i==20 || i==19 || i==28)return z;
        h=0;
    }
    return max(2,z+h);
}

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
    std::vector<Run> runs;
    explicit Plan(Zone &v,int area) :zone(v),i(area),site(sites[i]),p(palettes[i]),ways(i) {
        runs.reserve(28000);
    }
    void post(int x,int y,int a,int b,RGB color,int type=BlockBuilding) {
        if(x< -128 || x>127 || y< -128 || y>127 || a>b) return;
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
    void light(int x,int y,int z,bool cold=false) {
        auto lamp=World::makeTorch(Region::Record::DungeonPyramid,
            {Fixed(site.x()+x)+.5f,Fixed(site.y()+y)+.5f,Fixed(site.z+z)},0.f);
        lamp.color=cold ? plasma::Vector<3,float>(.2f,.65f,.83f) :
                          plasma::Vector<3,float>(.98f,.55f,.22f);
        zone.m_plants.push_back(lamp);
    }
    void pillar(int x,int y,int z,int h,int r) {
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
    int level(int x,int y) const{return height(i,ways,x,y)-site.z;}
    void roads();
    void fixtures();
    void margin();
    void landmarks();
    void shrines();
    void undercroft();
    void lothric();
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

int ground(int x,int y) {
    const int i=district(x/256,y/256);
    if(i<0) return 1;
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

Block Plan::floor(int x,int y,int z) const {
    const int a=abs(x),b=abs(y),f=max(a,b),s=min(a,b),k=y+48;
    const int grainy=int(grain((x+128)/4,(y+128)/3,i)%13)-6;
    const int fine=int(grain(x,y,i)%7)-3;
    if(f>97 && walk(site.z,ways.at(x,y),f,s))
        return tint(s==6?p.edge:(f%9==0?p.inlay:p.wall),fine,BlockRoad);
    if(z==1)return tint(0x273248,0,BlockWater);
    if(f>97 || site.z-z>19)return tint(p.rock,grainy,BlockRock);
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
    const bool inCourt=abs(k)<34 && a<=35;
    const bool road=alley(i,x,y)||protectedPad(x,y);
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
        case 2:return flag(glaze(stone,chip%6==0?0xaebdcd:p.rock));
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
                RGB cloth=i==9?0x76405a:i==23?0x7a5145:p.banner;
                if(a==6 || (a==4 && k%5==0))cloth=glaze(cloth,p.inlay,2);
                if((i==15 || i==23) && chip%4==0)return flag(stone);
                return flag(glaze(cloth,p.ground));
            }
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
        case 12:return flag(a==12 || abs(k)==18?glaze(stone,p.edge,2):glaze(stone,p.rock));
        case 14:return flag(a<=4?glaze(stone,p.rock):a==7 || abs(k)%14==0?glaze(stone,p.edge):stone);
        case 16:{
            const bool skim=(k*3+x+int(worn%4))%17==0 && chip%3==0;
            return rubble(glaze(stone,skim?0x798b80:chip%5?0x243834:0x47594d,3));}
        case 18:return flag(glaze(stone,0xcbb185));
        case 19:return sod(glaze(0xd4d9e0,chip%4?p.edge:p.wall));
        case 20:return rubble(chip%19==0 && grain(x,y)%4==0?0xf39479:glaze(p.ground,chip%11?p.rock:0x945245));
        case 22:return flag(q>390 && chip%3==0 && grain(x,y)%4==0?
                            0xe5e4ef:glaze(0x95bad5,chip%5==0?p.edge:p.wall));
        case 28:{
            // A film of open water would mask the near-black bed with
            // Nova's blue water pass. Carry the glints in the rock itself.
            const bool ripple=(k+int(chip%3)+x/5)%7==0 && grain(x,k)%3;
            return rubble(glaze(0x202c43,ripple?0x7c93ab:chip%5?0x34415a:0x46526f,ripple?2:1));}
        case 29:{
            // Lines of buried paving showing through wind-blown ash.
            // Distinct short runs curl around the remains of the apse.
            const int wave=(x+k/3+int(grain((x+128)/8,(k+48)/6)%3)+90)%14;
            RGB dust=wave<2?0xbfb1a6:wave<5?0xac9f95:0x9e948f;
            if(worn%13==0 && joint)dust=glaze(dust,p.rock,2);
            return tint(glaze(dust,chip%9?p.edge:p.wall),fine+grainy/2,BlockSand);}
        default:break;
        }
    }
    if((i==0 || i==17) && abs(x-trail(i,y))<4 && y>21 && y<47)
        return flag(glaze(0x38536a,i?p.rock:p.edge));
    if(i==21 || i==22 || (i==9 || i==10 || i==23) && !road)
        return tint(glaze(p.edge,p.ground),fine,BlockSnow);
    if(i==20 || i==24 || i==29)return sod(glaze(p.ground,chip%3?p.edge:p.rock));
    if(i==4 && (!road || chip%3==0))return sod(chip%4==0?0x975634:0x756142);
    if(road && (i==3 || i==6 || i==12 || i==25) && (a<46 || y>42))
        return flag(y%5 && x%5?oak:timber);
    if(i==26 && !road && (y< -33 || x>65))return flag(glaze(p.rock,0x3d5a55,2));
    if(road || i==2 || i==5 || i==13 || i==15)return flag(stone);
    if(i==0 || i==3 || i==6 || i==16 || i==26)return sod(glaze(p.ground,0x647146));
    return rubble(glaze(p.ground,p.rock));
}

void Plan::draw() {
    landmarks();
    sideRoutes();
    relics();
    camps();
    margin();
    roads();
    fixtures();
    dress();
    // Allocate each Field once. A tall roof costs space only for columns it
    // crosses, while exposed sides extend down to their lowest neighbour.
    struct Limits { int floor,base,top; };
    std::vector<Limits> limits(256*256);
    auto cell=[](int x,int y){return x+128+(y+128)*256;};
    for(int y=-128;y<=127;++y) for(int x=-128;x<=127;++x) {
        int h=height(i,ways,x,y);
        limits[cell(x,y)]={h,span(i,x,y)?site.z-14:gallery(i,x,y)>6?site.z-2:h-2,h};
        if(i==3 && (sq(x)+sq(y+48)<=sq(39) || (x>=25&&x<=46&&y>=-69&&y<=-24)))
            limits[cell(x,y)].base=site.z-GreatwoodDrop-2;
    }
    for(const auto &r:runs) {
        auto &b=limits[cell(r.x,r.y)];
        b.base=min(b.base,site.z+r.lo);
        b.top=max(b.top,site.z+r.hi+1);
    }
    for(int y=-128;y<=127;++y) for(int x=-128;x<=127;++x) {
        const int n=cell(x,y);
        auto &b=limits[n];
        for(int offset:{-256,-1,1,256}) {
            if((offset==-1 && x==-128) || (offset==1 && x==127)) continue;
            if(n+offset>=0 && n+offset<65536)
                b.base=min(b.base,limits[n+offset].floor-1);
        }
        Field &f=zone.m_fields[n];
        const bool hot=i==8 || i==25,ice=i==9 || i==10 || (i>=21 && i<=23);
        f.humidity=i==6 || i==26?.92f:hot?.04f:.47f;
        f.temperature=ice?.08f:hot?.97f:.49f;
        f.firelands=hot?1.f:0.f;
        f.m_groundZ=b.floor-1;
        f.m_baseZ=b.base;
        f.resize(b.top-b.base,0);
        for(int h=b.base;h<b.floor-1;++h)
            f.m_blocks[h-b.base]=tint(p.rock,int(grain(x/3,y/4,h/4)%15)-7,BlockRock);
        f.m_blocks[b.floor-1-b.base]=floor(x,y,b.floor);
    }
    for(auto &r:runs) {
        Field &f=zone.m_fields[cell(r.x,r.y)];
        const int base=site.z-f.m_baseZ;
        for(int h=r.lo;h<=r.hi;++h) {
            const int texture=int(grain((int(r.x)+128)/3,(int(r.y)+128)/4,h/3)%11)-5;
            f.m_blocks[h+base]=tint(r.rgb,texture,r.type);
        }
    }
    // All shoreline detail has landed. Clear even the outermost tiles of
    // the crossing, including both hairpins on steep roads. Keep the iron
    // cable piers, gate jambs and side walls outside the walking lanes.
    for(const auto &r:ways.d)if(r.id>=0) {
        const bool turn=bent(r,site.z);
        for(int f=98;f<=(r.dx+r.dy>0?127:128);++f) {
            const int width=f<=102?4:turn?19:6;
            for(int c=-width;c<=width;++c) {
                const int t=abs(c);
                if(!walk(site.z,r,f,t) || (turn && t==14 && f>=108 && f<124))continue;
                if(lift(r) && t==5 && f==116)continue;
                const int x=f*r.dx-c*r.dy,y=f*r.dy+c*r.dx;
                auto &field=zone.m_fields[cell(x,y)];
                const int base=field.m_groundZ+1-field.m_baseZ;
                for(int k=0;k<8 && base+k<field.m_size;++k)field.m_blocks[base+k]=Block();
            }
        }
    }
    // Carve arched passages after placing architecture. The cleared height
    // follows the local stair tread, including raised and descending routes.
    const auto pickupPad=shard(i);
    const int shelf=height(i,ways,pickupPad.x,pickupPad.y);
    for(int y=-97;y<=97;++y)for(int x=-97;x<=97;++x) {
        const bool ring=hasBoss(i) && (i==3?pit(x,y):court(x,y)),safe=protectedPad(x,y)||(i==3&&outlet(x,y));
        const bool rafters=i==1 && abs(x+41)<=4 && y>=24 && y<=47;
        const bool pickup=shardAisle(i,x,y);
        const bool camera=(abs(x)<=20 && y>=57 && y<=73) || pickup || rafters ||
            (i==2 && abs(x-19)<=4 && y>=-88 && y<=-78) ||
            (i==20 && abs(x)<=20 && y>=-21 && y<=9) ||
            (i==23 && abs(x-82)<=3 && y>=30 && y<=46) ||
            (abs(x-60)<=3 && y>=-32 && y<=-16) ||
            (abs(x+60)<=3 && y>=32 && y<=48);
        const bool shoulder=((abs(x)>=90 && abs(y)<=6) || (abs(y)>=90 && abs(x)<=6)) && ways.at(x,y).id>=0;
        if(!safe && !camera && !ring && !shoulder && !alley(i,x,y))continue;
        Field &f=zone.m_fields[cell(x,y)];
        int start=f.m_groundZ+1;
        const bool tunnel=pickup&&(i==8||i==11);
        const int clearTop=rafters?site.z+28:pickup&&!tunnel?shelf+11:0;
        const int limit=min(f.m_baseZ+f.m_size,max(clearTop,start+(ring?24:tunnel?9:camera?13:8)));
        for(int k=start;k<limit;++k) {
            if(deck(i,x,y) && k==site.z+7)continue;
            f.m_blocks[k-f.m_baseZ]=Block();
        }
        const int loft=gallery(i,x,y);
        if(span(i,x,y)) {
            int depth=clamp(min(y+3,36-y),0,12);
            for(int k=site.z-depth;k<site.z-2;++k)
                f.m_blocks[k-f.m_baseZ]=Block();
        }
        if(loft>6) {
            // An upper walk leaves a traversable bay underneath, except
            // the timber crosspieces bearing the rafters and thrust piers.
            const bool support=y%10==0 && abs(x)%5==0;
            for(int k=max(f.m_baseZ,site.z);k<start-2 && !support;++k)
                f.m_blocks[k-f.m_baseZ]=Block();
            f.m_blocks[site.z-1-f.m_baseZ]=tint(p.wall,0,BlockBuilding);
        }
    }
    if(i==3)undercourt();
}
} // namespace

unsigned greatwoodRevision() {return vaultRevision.load(std::memory_order_acquire);}

bool setGreatwoodCourt(World &w,bool broken) {
    if(!active(w))return false;
    w.enterZones();
    struct Guard {World &w;~Guard(){w.leaveZones();}} guard{w};
    const auto &s=sites[3];
    Zone *z=w.zone(s.x()/256,s.y()/256);
    if(!z || !z->m_fields || z->m_fields[128+80*256].m_groundZ==s.z-1-(broken?GreatwoodDrop:0))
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

void landscape(World &,Zone &zone) {
    int i=district(zone.m_position[0],zone.m_position[1]);
    if(i>=0) {
        Plan(zone,i).draw();
        return;
    }
    // The outer sea, with no standard mission, decoration or monster rolls.
    for(int n=0;n<65536;++n) {
        Field &f=zone.m_fields[n];
        f.humidity=.86f;
        f.temperature=.32f;
        f.m_groundZ=-1;
        f.m_baseZ=-1;
        f.resize(2,0);
        f.m_blocks[0]=tint(0x272438,0,BlockRock);
        f.m_blocks[1]=tint(0x273248,0,BlockWater);
    }
}
} // namespace cube::vigil
