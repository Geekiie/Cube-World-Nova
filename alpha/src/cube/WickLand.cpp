// Fourteen hand-built precincts. All coordinates in the builders are relative
// to the site's standing plane. Use absolute integer blocks only at the boundary:
// a float at this distance from (0,0) cannot name the centre of a voxel.
#include "cube/WickLand.h"
#include "cube/VigilLand.h"
#include "cube/WollayDifficulty.h"
#include "cube/SeaCountry.h"
#include "cube/World.h"
#include "cube/Field.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace cube::wick {
// Move the entire kingdom as a single unit. The first eligible stretch
// of dry upland in a rare country wins, with ordinary dry land as a backup.
// Query only immutable fields, never streamed areas or the zone RNG.
void placeSites(int seed) {
    if(standalone()){valley.store(fixedAnchor);return;}
    valley.store(0);
    if(seed<0 || wollay::townRevision()<7)return;
    unsigned best=0;
    int bestScore=-1;
    constexpr int side=BlocksPerSceneryRecord;
    const int sx=wollay::StarterX/side,sy=wollay::StarterY/side;
    for(int t=0;t<3072;++t) {
        // Exhaust the usual ring before extending the search around an
        // unusually large existing atlas. Stay in one region for levels.
        if(t==2048 && best)break;
        const int lo=t<2048?28:43,hi=t<2048?42:96;
        const int radius=(hi+1)*SceneryRecordsPerRegionAxis;
        auto pick=[&](int axis) {
            return int(wollay::landHash(unsigned(seed)^0x5749434bu,t,axis)%unsigned(radius*2+1))-radius;
        };
        const int cx=sx+pick(0),cy=sy+pick(1);
        if(!(cx%SceneryRecordsPerRegionAxis) || !(cy%SceneryRecordsPerRegionAxis))continue;
        // Scenery corners leave the town, vault and marker centres free.
        const int x=cx*side+128,y=cy*side+128;
        const int d=frontier::distance(x,y);
        if(d<lo || d>hi || !frontier::available(x,y,1536))continue;
        const auto country=wollay::landAt(seed,x,y,true,true);
        const bool rare=wollay::wildBiome(country)!=wollay::NoWildBiome;
        if(!rare && bestScore>=2)continue;
        auto dry=[&](int u,int v) {
            auto c=sea::column(seed,u,v);
            float height=0.f,share=sea::alphaLandShare(seed,u,v);
            sea::home(c,height,share);
            return c.c>sea::Line+.04f;
        };
        if(!dry(x,y) || !dry(x-76,y+384))continue;
        int score=rare?4:0;
        if(dry(x-529,y-384)&&dry(x+529,y-384))++score;
        if(dry(x,y-872))++score;
        if(score<=bestScore)continue;
        const int zx=x/256,zy=y/256;
        bool clear=true;
        for(int a=-3;a<=3&&clear;++a)for(int b=-4;b<=2;++b)
            if(vigil::district(zx+a,zy+b)>=0){clear=false;break;}
        if(!clear)continue;
        best=unsigned(zx)|(unsigned(zy)<<16);
        bestScore=score;
        if(score==6)break;
    }
    valley.store(best);
}

int district(int zx,int zy) {
    const unsigned center=anchor();
    if(!center)return -1;
    const int dx=zx-int(center&65535u),dy=zy-int(center>>16);
    if(unsigned(dx+2)>=5u || unsigned(dy+3)>=5u)return -1;
    static constexpr auto lookup=[]() constexpr {
        std::array<int,25> ids{};
        for(int i=0;i<Count;++i)ids[sites[i].col+2+5*(sites[i].row+3)]=i+1;
        return ids;
    }();
    return lookup[dx+2+5*(dy+3)]-1;
}
int siteLevel(int i) {
    if(unsigned(i)>=Count || !placed())return 1;
    return standalone()?sites[i].level:wollay::encounterLevel(0,sites[i].x(),sites[i].y(),i+1,true,true);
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
    {0x393948,0x68724e,0x786f70,0xb8aaa4,0xecc380,0x792f41},
    {0x443a47,0x896651,0x926f69,0xe6bea2,0xffd584,0x78445a},
    {0x45404b,0x96805d,0x756b65,0xccb693,0xebb14e,0x256767},
    {0x303443,0x66616b,0x655e64,0xa69a92,0xe9ad52,0x962e39},
    {0x423440,0x80644f,0x956856,0xd6aa85,0xffc480,0x497486},
    {0x333735,0x677845,0x6f7054,0xc1ae77,0xf6ac33,0x6b4247},
    {0x38303b,0x69595c,0x7f6c66,0xcaaa8a,0xace2db,0x497584},
    {0x404562,0xa2bcd6,0x637898,0xe7f6ff,0x77eafa,0x364575},
    {0x2a2b38,0x605967,0x595563,0x908894,0xf2a14a,0x663644},
    {0x392533,0x594347,0x70514c,0xb5735b,0xff713c,0x843339},
    {0x393946,0x797482,0x847c8e,0xd5c7bd,0x88e2ec,0x405284},
    {0x54424b,0xa27853,0x8d6258,0xe2b991,0xffbb70,0x942937},
    {0x222033,0x3e3b59,0x55506b,0xa096bc,0xffdb97,0x853851},
    {0x36424b,0x766b5c,0x7b716c,0xc5b49e,0x76d1c2,0x31656a}};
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
bool scars(int i,int x,int y) {
    if (i!=5 && i!=7 && i!=8 && i!=9) return false;
    if(abs(x)>51 || abs(y)>80) return false;
    if(sq(abs(x)-25)+sq(y-34)<sq(16) && (i!=8 || (abs(x)<=36 && y%9!=0))) return true;
    const int u=y+48;
    switch(i) {
        case 5: return sq(abs(x)-15)*7+sq(u+(x<0?4:-4))<360;
        case 7: return abs(u)<23 && abs(abs(x)-(15+(u+24)%10/2-2))<=2;
        case 8: return abs(abs(x)-16)<4 && abs(u)<20 && (u+20)%13<10;
        case 9: return abs(abs(x)-14)<4 && abs(u+(x<0?5:-5))<18;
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
            const Link &l=links[i];
            const int j=index==l.a ? l.b : index==l.b ? l.a : -1;
            if(j<0) continue;
            int x=sites[j].col-sites[index].col, y=sites[j].row-sites[index].row;
            d[x?x>0:2+(y>0)]={j,i,x,y};
        }
    }
    const Road &at(int x,int y) const {return d[abs(x)>abs(y)?(x>0):2+(y>0)];}
};
bool lift(const Road &r) { return r.number==6 || r.number==7; }
bool bent(const Road &r,int z) { return lift(r) || abs(sites[r.id].z-z)>48; }
// Short crossings use straight steps. The long ones make two right-angle
// returns, so even the 65-block descent never asks for a two-block jump.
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
bool court(int x,int y) {return sq(x)+sq(y+48)<=sq(32);}
bool street(int x,int y) {
    return abs(x)<=5 || abs(y)<=5 || abs(abs(x)-60)<=4 ||
        (abs(abs(y)-32)<=3 && abs(x)>=32) || (abs(y-56)<=4 && abs(x)<28);
}
constexpr int pads[][2]={{0,90},{-44,74},{46,78},{-52,16},{55,12},{-85,-13},{79,-23},
    {-60,-58},{60,-77},{0,-92},{94,6},{-94,6},{-12,56},{12,56},{60,-32},{-60,32},{60,32}};
bool reserved(int x,int y) {
    for(const auto &p:pads) if(abs(x-p[0])<5 && abs(y-p[1])<5) return true;
    return false;
}
// An eroded escarpment rising from black water. The water plane outside
// the occupied islands is kept shallow in memory, even at maximum sight.
int height(int i,const Ways &ways,int x,int y) {
    const int z=sites[i].z;
    const int f=max(abs(x),abs(y)), s=min(abs(x),abs(y));
    if(f>97) {
        const Road &r=ways.at(x,y);
        if(walk(z,r,f,s)) return stair(z,r,f,s);
        if(r.id>=0 && s<=20 && bent(r,z) && f>107) {
            // A missed turn falls onto the maintenance bed. From anywhere
            // underneath the cable, three risers lead back to either return.
            return stair(z,r,f,14)-clamp(13-s,0,3);
        }
        if(f>=124) return 1;
        // Shoulders break into shelves and stacks. The flat ends and landings
        // above take precedence even where two zones differ by 65 blocks.
        const int toe=int(grain((x+128)/9,(y+128)/7,i)%13);
        const int erosion=int(grain((x+128)/4,(y+128)/3,i)%6);
        const int depth=max(0,f-98-toe/2+max(0,s-67)/4);
        const bool shoulder=r.id>=0 && f>=100 && s>(bent(r,z)?21:8);
        const int fall=max(0,depth+erosion/2-1)+(shoulder?min(4,f-99):0);
        return max(1,z-(fall/3)*(z/6+2)-min(3,fall)*2);
    }
    if(scars(i,x,y)) return z-((i==5 || i==9)?1:0);
    if(street(x,y) || court(x,y) || reserved(x,y)) return z;
    if(i==5 && abs(x)>12 && abs(y)>12) return z-1;
    if(i==13 && abs(x)>9 && abs(x)<49 && y>12 && y<46) return z-min(8,min(abs(x)-9,min(49-abs(x),min(y-12,46-y))));
    if(i==12 && f>79 && s>22) return z-(f-79)*2;
    if((i==0 || i==11 || i==7) && f>80 && s>28) {
        const int h=(f-80)/3;
        return z+min(h,int(grain((x+128)/7,(y+128)/9)%5));
    }
    return z;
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
    void tree(int x,int y,int height,bool pale);
    void boat(int x,int y,bool crypt);
    void roads();
    void landmarks();
    void sanctum();
    void march();
    void vault();
    void shore();
    void approach();
    void backdrop();
    void crypt();
    void choir();
    void stalls();
    void margin();
    void reliquary(int x,int y,int h,bool tended);
    void pennants(int x,int y,int x2,int y2,int h);
    void lamp(int x,int y,int h,bool cold=false);
    void fixtures();
    void draw(World &world);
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
#include "WickLandArchitecture.inl"
#include "WickLandSites.inl"
#include "WickLandRelief.inl"

Block Plan::floor(int x,int y,int z) const {
    const int a=abs(x),b=abs(y),f=max(a,b),s=min(a,b);
    const int coarse=int(grain((x+128)/4,(y+128)/3,i)%13)-6;
    const int fine=int(grain(x,y,i)%7)-3;
    const int k=y+48, r=sq(x)+sq(k);
    if(scars(i,x,y)) {
        switch(i) {
            case 5: {
                // Wet blocks pass through the blue water shader. Spoiled
                // lye has a mineral skin instead, just under path level.
                const bool lip=!scars(i,x-1,y)||!scars(i,x+1,y)||!scars(i,x,y-1)||!scars(i,x,y+1);
                RGB hue=lip?0xd8ce59:grain(x/2,y/3)%6==0?0xbfda42:
                    grain(x,y)%9==0?0xe4ed77:0x87a337;
                return tint(hue,fine+coarse,BlockBuilding);
            }
            case 7: return tint(((x+y+128)%8<2)?0xebffff:0x50e6fc,coarse,BlockBuilding);
            case 8: return tint(x%3 && y%4?iron:brass,coarse,BlockBuilding);
            default:return tint((x+y)%6==0?0xffcf57:0xef5426,fine,BlockBuilding);
        }
    }
    if(f>97) {
        if(walk(site.z,ways.at(x,y),f,s))
            return tint(s==6?p.edge:(f%9==0?p.inlay:p.wall),fine,BlockRoad);
        if(z==1) return tint(0x273248,0,BlockWater);
        return tint(p.rock,coarse,BlockRock);
    }
    if(r<=sq(32)) {
        // Each arena carries the craft of its district in the paving. Keep
        // the inlay low contrast inside the combat ring, except for hazards.
        const int l=abs(k);
        bool mark=false;
        switch(i) {
            case 0: mark=(a%8==0 && (l<9 || (a>9 && l<17))) || (l==5 && a<=17); break;
            case 1: mark=a<=2+l/4 && a>l/4 && l<21; break;
            case 2: mark=(r>=sq(16) && r<sq(18)) || ((a==l || a+l==10) && r<sq(16)); break;
            case 3: mark=(abs(2*l-a)<2 && k<0) || (l==a && a<12) || (a==0 && k>0); break;
            case 4: mark=(sq(a-5)+sq(k-8)<21 || (abs(k+2*x)<2 || abs(k-2*x)<2) && l<15); break;
            case 5: mark=(a==5 && l<22) || ((x+k+48)%7==0 && r<100); break;
            case 6: mark=(abs(a*2-l)<2 && l<22) || (a==0 && l<17); break;
            case 7: mark=(a==l || a==0 || l==0 || a+l==18); break;
            case 8: mark=(a<=1 && k>0) || (r<121 && r>81 && k<2) || (k>=14 && a<6); break;
            case 9: mark=(a<=16 && k==-7) || (l==7 && a<11) || (a==5 && l<=7); break;
            case 10: mark=abs(a-l)<2 || abs(a*a+l*l-13*13)<16 || a==0 || l==0; break;
            case 11: mark=(abs(a*3-l-8)<2 && k<12) || (a+l==16 && k>0); break;
            case 12: mark=(r>sq(18) && r<sq(20) && (k>0 || x>0)) || r<7; break;
            case 13: mark=(a+l)%13==0; break;
        }
        // Slate seams step across the older design in broken stretches.
        // Only the actual danger zones have full saturation.
        const int course=(k+40)/(i==3?5:3);
        const int tile=(x+40+(course%2)*3)/6;
        const auto chip=grain(tile,course,i);
        const bool joint=(x+40+(course%2)*3)%6==0 || (k+40)%(i==3?5:3)==0;
        RGB flag=i==7?0x586984:i==6?0x86736a:p.ground;
        flag=glaze(flag,(chip%6==0?p.rock:chip%5==0?p.edge:flag));
        if(i==0 || i==5 || i==11) {
            if(r>sq(20+int(chip%12)))flag=glaze(flag,i==0?0x5b6a3e:i==5?0x605f36:0x805543,3);
        } else if(i==12) {
            const int wave=(y+200+int(grain(x/11,y/5)%3))%14;
            if(wave<=1)flag=glaze(flag,0x735566);
        }
        if(joint && grain(x,y)%4)flag=glaze(flag,p.rock);
        if(mark && chip%9>0)flag=glaze(flag,i==7?p.rock:p.inlay,i==2||i==12?2:1);
        if(r>sq(29) && r<sq(31) && chip%4>0)flag=glaze(flag,p.edge);
        return tint(flag,coarse+fine,BlockRoad);
    }
    if(street(x,y) || reserved(x,y)) {
        if(i==5) return tint(x%7==0 || y%7==0?timber:oak,coarse,BlockRoad);
        const int row=(y+100)/4,cell=(x+100+row%2*2)/6;
        const auto chisel=grain(cell,row,i);
        RGB flag=glaze(p.ground,chisel%5==0?p.edge:chisel%4?p.wall:p.rock);
        if((x+100+row%2*2)%6==0 || y%4==0)flag=glaze(flag,p.rock);
        if(s>=4 && chisel%8<3)flag=glaze(flag,p.rock);
        return tint(flag,coarse+fine,BlockRoad);
    }
    if(i==5 && z<site.z) return tint(grain(x/4,y/3)%4?0x535d42:0x665845,coarse,BlockGround);
    if(i==7) return tint(p.ground,fine,BlockSnow);
    if(i==9 && grain(x/4,y/3)%19==0) return tint(p.rock,fine,BlockRock);
    if(i==12 && (int(std::sqrt(double(x*x+y*y)))%11==0)) return tint(p.edge,coarse,BlockRock);
    return tint(p.ground,fine+coarse,(i==0 || i==5)?BlockGrass:BlockGround);
}

// The public road enters the orchard from the south. Give the rise two
// returns across the old escarpment, with level landings at the turns.
// Nearest segment and distance along it define the same grade on both
// sides of the trail. Its centre stays clear of all masonry and lanterns.
struct Track { int side=1000,step=0; };
Track approachTrack(int x,int y) {
    constexpr int turns[][2]={{0,97},{0,105},{89,105},{89,118},{-76,118},{-76,127}};
    Track result;
    int along=0;
    for(int j=1;j<6;++j) {
        const auto &a=turns[j-1],&b=turns[j];
        const int u=clamp(x,min(a[0],b[0]),max(a[0],b[0]));
        const int v=clamp(y,min(a[1],b[1]),max(a[1],b[1]));
        const int side=abs(u-x)+abs(v-y);
        if(side<result.side)result={side,along+abs(u-a[0])+abs(v-a[1])};
        along+=abs(b[0]-a[0])+abs(b[1]-a[1]);
    }
    return result;
}
// Flatten three blocks on either side of each right-angle turn. The
// Orchard's original posts and paths all end before the stair begins.
int grade(int step,int from,int to) {
    int t=clamp(step-8,0,267);
    for(int bend:{89,102})t-=clamp(step-8-bend+3,0,6);
    return from+(to-from)*t/255;
}
void Plan::draw(World &world) {
    landmarks();
    approach();
    backdrop();
    margin();
    roads();
    fixtures();
    // Allocate each Field once. A tall roof costs space only for columns it
    // crosses, while exposed sides extend down to their lowest neighbour.
    struct Limits { int floor,base,top; bool track; };
    std::vector<Limits> limits(256*256);
    auto cell=[](int x,int y){return x+128+(y+128)*256;};
    // Only outer sides meet the mainland. A shared gate, cable, moat or
    // stair keeps both of its original halves. Sample the native column
    // just across each exposed edge, including its hills and vegetation
    // relief. No neighbouring zone has to exist when this pass runs.
    const bool mainland=!standalone();
    bool coast[4]{};
    int rim[4][256]{};
    if(mainland)for(int side=0;side<4;++side) {
        const int dx=side<2?(side?1:-1):0,dy=side<2?0:(side==3?1:-1);
        if(district(site.x()/256+dx,site.y()/256+dy)>=0)continue;
        coast[side]=true;
        for(int n=-128;n<128;++n) {
            const int x=site.x()+(dx?dx*128-(dx<0):n);
            const int y=site.y()+(dy?dy*128-(dy<0):n);
            rim[side][n+128]=max(1,1+int(world.wildSurfaceAt(x,y)));
        }
    }
    for(int y=-128;y<=127;++y) for(int x=-128;x<=127;++x) {
        int h=height(i,ways,x,y);
        bool track=false;
        if(mainland && max(abs(x),abs(y))>97) {
            const int east=coast[x>0]?abs(x+(x<0)):0;
            const int south=coast[2+(y>0)]?abs(y+(y<0)):0;
            const int edge=max(east,south);
            if(edge>=98) {
                const int side=east>south?int(x>0):2+int(y>0);
                const int across=side<2?y:x;
                const int target=rim[side][across+128];
                // Outward-facing ruins stand on a rocky sill. At a corner
                // adjoining an interior chasm the sill recedes into the moat.
                const bool corner=coast[side<2?2+(y>0):int(x>0)];
                const float fade=corner?0.f:sea::ease((abs(across)-93)/29.f);
                const float ledge=site.z+(h-site.z)*fade;
                const float weight=sea::ease((edge-103)/24.f);
                const float crag=float(int(grain((x+128)/5,(y+128)/5,i)%7)-3);
                h=max(1,int(ledge+(target-ledge)*weight+crag*weight*(1.f-weight)*2.f+.5f));
            }
            if(i==0 && y>=98) {
                const Track path=approachTrack(x,y);
                if(path.side<7) {
                    const int stair=grade(path.step,site.z,rim[3][128-76]);
                    h=stair+int((h-stair)*sea::ease((path.side-3)/4.f));
                    track=path.side<=3;
                }
            }
        }
        limits[cell(x,y)]={h,h-2,h,track};
    }
    if(mainland && i==0) {
        arch(0,96,0,10,12);
        constexpr int guides[][2]={{16,108},{66,108},{58,121},{-36,121}};
        for(const auto &at:guides) {
            const int x=at[0],y=at[1],foot=limits[cell(x,y)].floor-site.z;
            post(x,y,foot,foot+3,oak);
            dot(x,y,foot+4,brass);
            light(x,y,foot+5);
        }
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
        f.humidity=i==5?.92f:i==9?.04f:.47f;
        f.temperature=i==7?.08f:i==9?.97f:.49f;
        f.firelands=i==9?1.f:0.f;
        f.m_groundZ=b.floor-1;
        f.m_baseZ=b.base;
        f.resize(b.top-b.base,0);
        for(int h=b.base;h<b.floor-1;++h)
            f.m_blocks[h-b.base]=tint(p.rock,int(grain(x/3,y/4,h/4)%15)-7,BlockRock);
        f.m_blocks[b.floor-1-b.base]=b.track?
            tint(grain(x/3,y/2,i)%5?p.wall:p.edge,int(grain(x,y)%9)-4,BlockRoad):floor(x,y,b.floor);
    }
    for(auto &r:runs) {
        Field &f=zone.m_fields[cell(r.x,r.y)];
        const int base=site.z-f.m_baseZ;
        for(int h=r.lo;h<=r.hi;++h) {
            const int texture=int(grain((int(r.x)+128)/3,(int(r.y)+128)/4,h/3)%11)-5;
            f.m_blocks[h+base]=tint(r.rgb,texture,r.type);
        }
    }
    // All combat posts have space for a patrol to start and a returning
    // traveler can always pass beneath a rib, cable, or projecting roof.
    for(int y=-97;y<=97;++y) for(int x=-97;x<=97;++x) {
        const bool ring=court(x,y), safe=reserved(x,y);
        // The inner routes fork around masonry and relics. Keep the hub,
        // open exits and the arrival camera free, without slicing through
        // the stage behind a guardian on a side that has no exit.
        const bool store=(i==1 || i==13) && y>=47 && y<=52;
        const bool axial=abs(x)<=4 && (y<=6 || y>=39) && !store &&
            (y>=-80 || ways.at(0,-1).id>=0 || y<=-90);
        const bool side=abs(y)<=4 && (abs(x)<=83 || ways.at(x,0).id>=0);
        const bool through=axial || side || (abs(y-56)<=3 && abs(x)<=21) ||
            (abs(x)<=15 && y>=59 && y<=73) || (i==0 && abs(x)<=7 && y>=18);
        if(!safe && !ring && !through) continue;
        Field &f=zone.m_fields[cell(x,y)];
        const int limit=min(f.m_baseZ+f.m_size,site.z+(ring?14:7));
        for(int k=site.z;k<limit;++k) f.m_blocks[k-f.m_baseZ]=Block();
    }
}
} // namespace

void landscape(World &world,Zone &zone) {
    int i=district(zone.m_position[0],zone.m_position[1]);
    if(i>=0) {
        Plan(zone,i).draw(world);
        return;
    }
    if(!standalone())return;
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
} // namespace cube::wick
