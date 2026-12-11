// 2.2.39 mid-air traversal: the glide air and the old ways (AirWays.h, notes2239\air-traversal.md).
#include "cube/AirWays.h"
#include "cube/CliffHook.h"
#include "cube/World.h"
#include "cube/Zone.h"
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/WollayLands.h"
#include "cube/WollayEcology.h"
#include "cube/WollayJourney.h"
#include <algorithm>
#include <cmath>

namespace cube { namespace airways {
namespace {
using Color=plasma::Vector<3,unsigned char>;
constexpr unsigned WaySeed=0x41575953u, ThermalSeed=0x7468726du;

// --- Columns -------------------------------------------------------------------------------
// The ground of a column: its highest block that is neither air, foliage nor a trunk.
struct Column { int top=-1000; int type=BlockAir; };
Column column(const Zone &z,int u,int v) {
    Column c;
    if(u<0 || v<0 || u>255 || v>255) return c;
    const Field &f=z.m_fields[u+v*256];
    for(int i=f.m_size-1;i>=0;--i) {
        const int t=f.m_blocks[i].blockType();
        if(t==BlockAir || t==BlockLeaves || t==BlockTree) continue;
        c.top=f.m_baseZ+i; c.type=t; return c;
    }
    return c;
}
int blockAt(const Zone &z,int u,int v,int h) {
    const Field &f=z.m_fields[u+v*256];
    const int i=h-f.m_baseZ;
    if(i<0) return BlockSolid;
    if(i>=f.m_size) return BlockAir;
    return f.m_blocks[i].blockType();
}
bool dry(int type) {
    return type==BlockGrass || type==BlockGround || type==BlockRock || type==BlockSand || type==BlockSnow;
}
// Nothing but air or foliage over (u, v) from `from` to `to`; a trunk refuses.
bool open(const Zone &z,int u,int v,int from,int to) {
    for(int h=from;h<=to;++h) {
        const int t=blockAt(z,u,v,h);
        if(t!=BlockAir && t!=BlockLeaves) return false;
    }
    return true;
}
struct Builder {
    World &w; Zone &z;
    int wx(int u) const { return z.m_position[0]*256+u; }
    int wy(int v) const { return z.m_position[1]*256+v; }
    void put(int u,int v,int h,Color c,int type) { w.setBlock(wx(u),wy(v),h,Block(c,static_cast<unsigned char>(type)),&z); }
    void clear(int u,int v,int from,int to) {
        for(int h=from;h<=to;++h) if(blockAt(z,u,v,h)!=BlockAir) put(u,v,h,{255,255,255},BlockAir);
    }
    // Weathered stone of the old builders, a little moss on the upper faces.
    Color stone(int u,int v,int h,bool top) const {
        const unsigned g=wollay::landHash(unsigned(w.m_generationSeed)^WaySeed,wx(u)*7+h,wy(v));
        const int s=int(g%11)-5;
        if(top && g%3u==0) return Color(static_cast<unsigned char>(104+s),static_cast<unsigned char>(121+s),static_cast<unsigned char>(86+s));
        return Color(static_cast<unsigned char>(129+s),static_cast<unsigned char>(126+s),static_cast<unsigned char>(116+s));
    }
    Color timber(int h) const {
        const int s=(h&1)*6;
        return Color(static_cast<unsigned char>(104+s),static_cast<unsigned char>(78+s),static_cast<unsigned char>(52+s/2));
    }
};

// A cliff seen from the high column (u, v) looking along (dx, dy).
struct Cliff { int face=0, lip=0, foot=0; };
bool cliff(const Zone &z,int u,int v,int dx,int dy,int depth,int minDrop,int maxDrop,Cliff &out) {
    const Column high=column(z,u,v);
    if(!dry(high.type)) return false;
    int face=0;
    for(int k=1;k<=4;++k) {
        const int cu=u+dx*k,cv=v+dy*k;
        if(cu<3 || cv<3 || cu>252 || cv>252) return false;
        if(column(z,cu,cv).top<=high.top-4) { face=k; break; }
    }
    if(!face) return false;
    const Column lip=column(z,u+dx*(face-1),v+dy*(face-1));
    const Column foot=column(z,u+dx*face,v+dy*face);
    if(!dry(lip.type) || !dry(foot.type) || foot.top<2) return false;
    const int drop=lip.top-foot.top;
    if(drop<minDrop || drop>maxDrop) return false;
    // A sheer face: the foot stays level for `depth` columns out.
    for(int k=1;k<depth;++k) {
        const int cu=u+dx*(face+k),cv=v+dy*(face+k);
        if(cu<3 || cv<3 || cu>252 || cv>252) return false;
        const Column c=column(z,cu,cv);
        if(c.top<foot.top-2 || c.top>foot.top+1 || c.type==BlockWater) return false;
    }
    out.face=face; out.lip=lip.top; out.foot=foot.top;
    return true;
}
void store(Zone &z,const Way &w) {
    const int v[WayInts]={w.kind,w.x,w.y,w.z,w.x1,w.y1,w.z1,w.ox,w.oy,w.salt};
    z.m_airWays.insert(z.m_airWays.end(),v,v+WayInts);
}
const int axes[4][2]={{1,0},{0,1},{-1,0},{0,-1}};

// --- Rope ladder -----------------------------------------------------------------------------
bool ladder(Builder &b,unsigned key) {
    Zone &z=b.z;
    const int start=int(key%6u);
    for(int gu=8+start;gu<248;gu+=6) for(int gv=8+int((key>>3)%6u);gv<248;gv+=6) {
        for(int a=0;a<4;++a) {
            const int dx=axes[(a+int(key>>7))&3][0],dy=axes[(a+int(key>>7))&3][1];
            Cliff c;
            if(!cliff(z,gu,gv,dx,dy,2,8,30,c)) continue;
            const int fu=gu+dx*c.face,fv=gv+dy*c.face;           // the ladder's open column
            const int lu=fu-dx,lv=fv-dy;                          // the lip
            if(!open(z,fu,fv,c.foot+1,c.lip+2) || !open(z,lu,lv,c.lip+1,c.lip+2)) continue;
            // The face must be stone or turf all the way up, no cave mouth behind the rungs.
            bool sheer=true;
            for(int h=c.foot+1;h<=c.lip && sheer;++h) sheer=blockAt(z,lu,lv,h)!=BlockAir && blockAt(z,lu,lv,h)!=BlockWater;
            if(!sheer) continue;
            b.clear(fu,fv,c.foot+1,c.lip+2);
            b.clear(lu,lv,c.lip+1,c.lip+2);
            // Two stakes either side of the landing hold the ropes.
            const int su=-dy,sv=dx;
            for(int s:{-1,1}) {
                const int pu=lu+su*s,pv=lv+sv*s;
                if(column(z,pu,pv).top==c.lip && open(z,pu,pv,c.lip+1,c.lip+1)) b.put(pu,pv,c.lip+1,b.timber(0),BlockTree);
            }
            Way w; w.kind=Ladder; w.x=b.wx(fu); w.y=b.wy(fv); w.z=c.foot+1; w.z1=c.lip+1; w.ox=dx; w.oy=dy;
            w.salt=int(key>>8);
            store(z,w);
            return true;
        }
    }
    return false;
}

// --- Old stone lift --------------------------------------------------------------------------
bool lift(Builder &b,unsigned key) {
    Zone &z=b.z;
    for(int gu=10+int(key%8u);gu<246;gu+=8) for(int gv=10+int((key>>4)%8u);gv<246;gv+=8) {
        for(int a=0;a<4;++a) {
            const int dx=axes[(a+int(key>>9))&3][0],dy=axes[(a+int(key>>9))&3][1];
            Cliff c;
            if(!cliff(z,gu,gv,dx,dy,4,14,44,c)) continue;
            const int su=-dy,sv=dx;                               // across the face
            const int fu=gu+dx*c.face,fv=gv+dy*c.face;
            auto cell=[&](int depth,int side,int &u,int &v){u=fu+dx*depth+su*side;v=fv+dy*depth+sv*side;};
            bool fits=true;
            for(int depth=-1;depth<=2 && fits;++depth) for(int side=-2;side<=2 && fits;++side) {
                int u,v;cell(depth,side,u,v);
                if(u<3 || v<3 || u>252 || v>252) {fits=false;break;}
                const Column col=column(z,u,v);
                if(depth<0) { if(std::abs(side)<=1 && (col.top<c.lip-1 || col.top>c.lip || !dry(col.type))) fits=false; continue; }
                if(std::abs(side)<=1) {
                    if(col.top<c.foot-2 || col.top>c.foot+1 || col.type==BlockWater || col.type==BlockRoad ||
                       !open(z,u,v,col.top+1,c.lip+4)) fits=false;
                } else if(depth==2) {
                    if(col.top<c.foot-3 || col.top>c.foot+2 || col.type==BlockWater || !open(z,u,v,col.top+1,c.lip+4)) fits=false;
                }
            }
            if(!fits) continue;
            // The shaft: a flagstone floor at the foot, open to the frame's lintel.
            int minU=256,minV=256;
            for(int depth=0;depth<=2;++depth) for(int side=-1;side<=1;++side) {
                int u,v;cell(depth,side,u,v);
                minU=(std::min)(minU,u);minV=(std::min)(minV,v);
                const int top=column(z,u,v).top;
                for(int h=top+1;h<c.foot;++h) b.put(u,v,h,b.stone(u,v,h,false),BlockBuilding);
                b.put(u,v,c.foot,b.stone(u,v,c.foot,true),BlockBuilding);
                b.clear(u,v,c.foot+1,c.lip+4);
            }
            // The landing at the lip is level with the platform's top stop.
            for(int side=-1;side<=1;++side) {
                int u,v;cell(-1,side,u,v);
                if(column(z,u,v).top<c.lip) b.put(u,v,c.lip,b.stone(u,v,c.lip,true),BlockBuilding);
                b.clear(u,v,c.lip+1,c.lip+3);
            }
            // Two stone pillars at the outer corners carry the lintel and its drum.
            for(int side:{-2,2}) {
                int u,v;cell(2,side,u,v);
                const int top=column(z,u,v).top;
                for(int h=top+1;h<=c.lip+3;++h) b.put(u,v,h,b.stone(u,v,h,false),BlockBuilding);
            }
            for(int side=-2;side<=2;++side) {
                int u,v;cell(2,side,u,v);
                b.put(u,v,c.lip+4,b.stone(u,v,c.lip+4,true),BlockBuilding);
            }
            Way w; w.kind=Lift; w.x=b.wx(minU); w.y=b.wy(minV); w.z=c.foot+1; w.z1=c.lip+1; w.ox=dx; w.oy=dy;
            w.salt=int(key>>5);
            store(z,w);
            return true;
        }
    }
    return false;
}

// --- Zipline between two ruined posts --------------------------------------------------------
bool flat(const Zone &z,int u,int v,int radius,int top) {
    for(int a=-radius;a<=radius;++a) for(int c=-radius;c<=radius;++c) {
        const Column col=column(z,u+a,v+c);
        if(col.top<top-1 || col.top>top || !dry(col.type)) return false;
    }
    return true;
}
bool line(Builder &b,unsigned key) {
    Zone &z=b.z;
    static const int dirs[8][2]={{1,0},{1,1},{0,1},{-1,1},{-1,0},{-1,-1},{0,-1},{1,-1}};
    for(int gu=12+int(key%16u);gu<244;gu+=16) for(int gv=12+int((key>>4)%16u);gv<244;gv+=16) {
        const Column high=column(z,gu,gv);
        if(!dry(high.type) || high.top<4 || !flat(z,gu,gv,1,high.top)) continue;
        for(int a=0;a<8;++a) {
            const int *d=dirs[(a+int(key>>11))&7];
            const float length=std::sqrt(float(d[0]*d[0]+d[1]*d[1]));
            const float nx=d[0]/length,ny=d[1]/length;
            for(int reach=44;reach<=92;reach+=8) {
                const int lu=gu+int(std::lround(nx*reach)),lv=gv+int(std::lround(ny*reach));
                if(lu<8 || lv<8 || lu>247 || lv>247) break;
                const Column low=column(z,lu,lv);
                const int drop=high.top-low.top;
                const float slope=float(drop)/float(reach);
                if(!dry(low.type) || drop<14 || drop>42 || slope<.16f || slope>.48f || !flat(z,lu,lv,1,low.top)) continue;
                // The masts stand behind each plinth, so the line runs clear over both.
                const int hu=gu-int(std::lround(nx)),hv=gv-int(std::lround(ny));
                const int mu=lu+int(std::lround(nx)),mv=lv+int(std::lround(ny));
                if(!open(z,hu,hv,high.top+1,high.top+6) || !open(z,mu,mv,low.top+1,low.top+5)) continue;
                Way w; w.kind=Line;
                w.x=b.wx(hu)*10+int(std::lround((.5f+nx*.62f)*10.f)); w.y=b.wy(hv)*10+int(std::lround((.5f+ny*.62f)*10.f));
                w.z=(high.top+5)*10+6;
                w.x1=b.wx(mu)*10+int(std::lround((.5f-nx*.62f)*10.f)); w.y1=b.wy(mv)*10+int(std::lround((.5f-ny*.62f)*10.f));
                w.z1=(low.top+5)*10+6;
                w.salt=int(key>>6);
                // The rider hangs about 2.3 blocks below the line. Rock or a trunk on the way refuses the
                // site; foliage is cut back, as a line kept clear for generations would be.
                std::vector<int> cut;
                bool clear=true;
                const float span=std::sqrt(float((w.x1-w.x)*(w.x1-w.x)+(w.y1-w.y)*(w.y1-w.y)))*.1f;
                const int samples=int(span*2.f);
                for(int i=2;i<=samples-3 && clear;++i) {
                    const Vec3 p=linePoint(w,float(i)/float(samples),b.wx(0),b.wy(0));
                    const int cu=int(std::floor(p[0])),cv=int(std::floor(p[1]));
                    if(cu<1 || cv<1 || cu>254 || cv>254) {clear=false;break;}
                    for(int h=int(std::floor(p[2]-2.7f));h<=int(std::floor(p[2]+.3f));++h) {
                        const int t=blockAt(z,cu,cv,h);
                        if(t==BlockAir) continue;
                        if(t!=BlockLeaves || cut.size()>=180) {clear=false;break;}
                        cut.push_back(cu);cut.push_back(cv);cut.push_back(h);
                    }
                }
                if(!clear) continue;
                for(size_t i=0;i+2<cut.size();i+=3) b.put(cut[i],cut[i+1],cut[i+2],{255,255,255},BlockAir);
                // The high plinth (a step up from the meadow) and its mast; the low stump and its mast.
                for(int a2=-1;a2<=1;++a2) for(int c2=-1;c2<=1;++c2) {
                    const int u=gu+a2,v=gv+c2;
                    if(column(z,u,v).top<high.top) b.put(u,v,high.top,b.stone(u,v,high.top,false),BlockBuilding);
                    b.put(u,v,high.top+1,b.stone(u,v,high.top+1,true),BlockBuilding);
                    b.clear(u,v,high.top+2,high.top+4);
                }
                for(int h=high.top+2;h<=high.top+5;++h) b.put(hu,hv,h,b.timber(h),BlockTree);
                if(column(z,lu,lv).top<low.top) b.put(lu,lv,low.top,b.stone(lu,lv,low.top,false),BlockBuilding);
                b.put(lu,lv,low.top+1,b.stone(lu,lv,low.top+1,true),BlockBuilding);
                for(int h=column(z,mu,mv).top+1;h<=low.top;++h) b.put(mu,mv,h,b.stone(mu,mv,h,false),BlockBuilding);
                for(int h=low.top+1;h<=low.top+5;++h) b.put(mu,mv,h,h==low.top+1?b.stone(mu,mv,h,false):b.timber(h),
                                                           h==low.top+1?BlockBuilding:BlockTree);
                // A few fallen stones about each post: the ruin it was.
                for(int k=0;k<4;++k) {
                    const unsigned r=wollay::landHash(key,k,0x7275);
                    const bool upper=k<2;
                    const int cu=(upper?gu:lu)+int(r%9u)-4,cv=(upper?gv:lv)+int((r>>4)%9u)-4;
                    if(std::abs(cu-(upper?gu:lu))<2 && std::abs(cv-(upper?gv:lv))<2) continue;
                    const Column col=column(z,cu,cv);
                    if((col.type==BlockGrass || col.type==BlockGround) && open(z,cu,cv,col.top+1,col.top+1))
                        b.put(cu,cv,col.top+1,b.stone(cu,cv,col.top+1,true),BlockBuilding);
                }
                store(z,w);
                return true;
            }
        }
    }
    return false;
}

// --- The local rider -----------------------------------------------------------------------
struct RideState : Ride { const Creature *who=nullptr; int graceMs=0; int seed=0; bool upHeld=false; };
RideState &state() { static RideState r; return r; }
bool flag(const Creature &c,int bit) { return (c.m_entityData.flags&(1u<<bit))!=0; }
float dot2(float ax,float ay,float bx,float by) { return ax*bx+ay*by; }
}

bool active(const World &w) { return w.m_hasMarketWard && w.m_livingGeography && w.m_marketTerritories>=7; }

void build(World &w,Zone &z) {
    if(!active(w) || z.cell.kind!=Region::Cell::StructureNone || z.m_skyFloor || z.m_scarBasin>0 || z.m_ancientSite>=0 || z.m_landmark>=0) return; // 2.2.39: no ways inside ancient ruins/gates; 2.2.40: or landmarks
    const unsigned key=wollay::landHash(unsigned(w.m_generationSeed)^WaySeed,z.m_position[0],z.m_position[1]);
    Builder b{w,z};
    // A lift is the rarest; a zone keeps at most one way of each kind.
    if((key>>13)%60u==7u) lift(b,key);
    if((key>>19)%40u==3u) line(b,key*2654435761u);
    if(key%16u==5u) ladder(b,key>>2);
}

Vec3 linePoint(const Way &l,float t,int ox,int oy) {
    const Vec3 a(float(l.x-ox*10)*.1f,float(l.y-oy*10)*.1f,l.z*.1f),b(float(l.x1-ox*10)*.1f,float(l.y1-oy*10)*.1f,l.z1*.1f);
    const float span=std::sqrt((b[0]-a[0])*(b[0]-a[0])+(b[1]-a[1])*(b[1]-a[1]));
    Vec3 p=a+(b-a)*t;
    p[2]-=.018f*span*4.f*t*(1.f-t);
    return p;
}

// --- Glide air -------------------------------------------------------------------------------
float warmth(int time) {
    const float hours=float(time)/3600000.f;
    if(hours<8.5f || hours>18.5f) return 0.f;
    if(hours<11.f) return (hours-8.5f)/2.5f;
    if(hours>16.f) return (18.5f-hours)/2.5f;
    return 1.f;
}
bool thermalColumn(World &w,int cx,int cy,int &x,int &y,int &ground,int &radius) {
    if(cx<0 || cy<0) return false;
    const unsigned h=wollay::landHash(unsigned(w.m_generationSeed)^ThermalSeed,cx,cy);
    if(h%5u) return false;
    x=cx*80+12+int((h>>4)%56u); y=cy*80+12+int((h>>10)%56u); radius=6+int((h>>16)%4u);
    const Zone *z=w.zone(x/256,y/256);
    if(!z || z->m_skyFloor) return false;
    const int u=x%256,v=y%256;
    const Column centre=column(*z,u,v);
    // Sun-warmed open ground: grass, bare earth or sand, level, with no canopy over it.
    if(centre.type!=BlockGrass && centre.type!=BlockGround && centre.type!=BlockSand) return false;
    const Field &f=z->m_fields[u+v*256];
    if(f.m_baseZ+f.m_size-1>centre.top+1) return false;
    for(int k=0;k<4;++k) {
        const int pu=u+axes[k][0]*(radius+4),pv=v+axes[k][1]*(radius+4);
        if(pu<0 || pv<0 || pu>255 || pv>255) return false;
        const Column c=column(*z,pu,pv);
        if(std::abs(c.top-centre.top)>3 || c.type==BlockWater) return false;
    }
    ground=centre.top;
    return true;
}
namespace {
// The highest standing surface at or under `limit` in world column (x, y): solid with air over it.
int surface(World &w,int x,int y,int limit) {
    const Zone *z=w.zone(x/256,y/256);
    if(!z) return -1000;
    const Field &f=z->m_fields[(x%256)+(y%256)*256];
    int i=(std::min)(limit-f.m_baseZ,f.m_size-1);
    if(i<0) return f.m_baseZ-1;
    bool above=i>=f.m_size-1 || !f.m_blocks[i+1].isSolid();
    for(;i>=0;--i) {
        const int type=f.m_blocks[i].blockType();
        const bool solid=f.m_blocks[i].isSolid() && type!=BlockLeaves && type!=BlockTree; // a tree is no cliff
        if(solid && above) return f.m_baseZ+i;
        above=!solid;
    }
    return f.m_baseZ-1;
}
// What rises beside a glider in column (x, y): a face standing at its height reaches up to its top (counted
// at most `reach` over the feet); otherwise the highest surface under the feet plus `reach` (a lip below,
// an island's rim; an island's keel overhead is passed through to the ground under it).
int wallTop(World &w,int x,int y,int feet,int reach) {
    const Zone *z=w.zone(x/256,y/256);
    if(!z) return -1000;
    const Field &f=z->m_fields[(x%256)+(y%256)*256];
    auto solid=[&](int h){ const int i=h-f.m_baseZ; return i<0 || (i<f.m_size && f.m_blocks[i].isSolid() &&
                                                                     f.m_blocks[i].blockType()!=BlockLeaves &&
                                                                     f.m_blocks[i].blockType()!=BlockTree); };
    if(solid(feet)) {
        int h=feet;
        while(h<feet+reach && solid(h+1)) ++h;
        return h;
    }
    return surface(w,x,y,feet+reach);
}
}
Air glideAir(World &w,Creature &c) {
    Air best;
    if(!active(w)) return best;
    const auto &p=c.m_entityData.position;
    const int x=int(p[0]),y=int(p[1]);
    const float feet=float(p[2])-c.m_entityData.appearance.size[2]*.5f;
    if(x<8 || y<8) return best;
    // Thermals over warm open ground by day.
    const float warm=warmth(w.m_time);
    if(warm>.05f) {
        for(int cx=x/80-1;cx<=x/80+1;++cx) for(int cy=y/80-1;cy<=y/80+1;++cy) {
            int tx,ty,ground,radius;
            if(!thermalColumn(w,cx,cy,tx,ty,ground,radius)) continue;
            const float dx=float(p[0]-Fixed(tx))-.5f,dy=float(p[1]-Fixed(ty))-.5f;
            const float d=std::sqrt(dx*dx+dy*dy);
            const float altitude=feet-float(ground);
            if(d>=radius || altitude<1.f || altitude>64.f) continue;
            const float core=std::sqrt(1.f-d/radius)*warm;
            const float fade=std::clamp((64.f-altitude)/14.f,0.f,1.f);
            const float lift=16.f*core*fade;
            if(lift<=best.lift) continue;
            best.kind=Thermal; best.lift=lift; best.ceiling=.4f+3.2f*core*fade;
            best.pushX=best.pushY=0.f;
            best.source=Point(Fixed(tx)+.5f,Fixed(ty)+.5f,Fixed(ground+1));
        }
    }
    // Ridge lift where a cliff face or an island's rim drops away below the glider.
    const int under=surface(w,x,y,int(feet));
    int bestFace=0; int faceX=0,faceY=0,faceTop=0,faceDistance=0;
    for(int k=0;k<8;++k) {
        static const int d8[8][2]={{1,0},{1,1},{0,1},{-1,1},{-1,0},{-1,-1},{0,-1},{1,-1}};
        for(int distance:{3,6}) {
            const int sx=x+d8[k][0]*distance,sy=y+d8[k][1]*distance;
            const int top=wallTop(w,sx,sy,int(feet),10);
            const int face=top-under;
            if(face>bestFace) {bestFace=face;faceX=d8[k][0];faceY=d8[k][1];faceTop=top;faceDistance=distance;}
        }
    }
    if(bestFace>=7) {
        const float over=feet-float(faceTop);
        if(over>=2.f-bestFace && over<=10.f) {
            const float strength=std::clamp(bestFace/18.f,.45f,1.f);
            const float fade=over<=0.f?1.f:1.f-over/10.f;
            float lift=13.f*strength*fade;
            const float n=std::sqrt(float(faceX*faceX+faceY*faceY));
            const float wx=faceX/n,wy=faceY/n;
            const auto breeze=ecology::prevailing(unsigned(w.m_generationSeed),x,y);
            const float into=dot2(breeze.x,breeze.y,wx,wy);
            // The windward face lifts best; the lee side still holds a glider along it.
            lift*=into>.3f?1.25f:into<-.3f?.7f:1.f;
            if(lift>best.lift) {
                best.kind=Ridge; best.lift=lift;
                best.ceiling=over<0.f?2.2f:.3f+2.3f*fade;
                const float along=dot2(breeze.x,breeze.y,-wy,wx)>=0.f?1.f:-1.f;
                best.pushX=-wy*along*1.1f; best.pushY=wx*along*1.1f;
                best.source=Point(Fixed(x)+Fixed(.5f+wx*float(faceDistance-1)),Fixed(y)+Fixed(.5f+wy*float(faceDistance-1)),
                                  Fixed((std::min)(feet-1.f,float(faceTop))));
            }
        }
    }
    return best;
}
void glide(World &w,Creature &c,Vec3 &motion,float seconds) {
    static Air air; static int last=-100000; static const Creature *who=nullptr;
    if(&c!=w.m_localPlayer) return; // the local glider's own client reads its air (AirWays.h)
    const int now=w.getClock();
    if(who!=&c || now-last>90 || now<last) { air=glideAir(w,c); last=now; who=&c; }
    if(air.lift<=0.f) return;
    float &fall=motion[2];
    fall=(std::max)(fall,(std::min)(air.ceiling,fall+seconds*air.lift));
    motion[0]+=seconds*air.pushX; motion[1]+=seconds*air.pushY;
}

// --- Lifts -----------------------------------------------------------------------------------
int liftPhase(const World &w,const Way &l,float &height,float &speed,float *waitMs) {
    if(waitMs)*waitMs=0.f;
    const double now=(double(w.m_day)*24.0*3600000.0+double(w.m_time))/24.0; // real milliseconds
    const float drop=float(l.z1-l.z);
    const double travel=(std::max)(3000.0,double(drop)/2.2*1000.0), rest=6500.0;
    const double period=2.0*(rest+travel);
    double phase=std::fmod(now+double(unsigned(l.salt)%100000u),period);
    height=float(l.z); speed=0.f;
    if(phase<rest) {if(waitMs)*waitMs=float(rest-phase);return 0;}
    phase-=rest;
    if(phase<travel) {
        const float s=float(phase/travel);
        height=float(l.z)+drop*s*s*(3.f-2.f*s);
        speed=drop*6.f*s*(1.f-s)/float(travel)*1000.f;
        return 1;
    }
    phase-=travel;
    height=float(l.z1);
    if(phase<rest) {if(waitMs)*waitMs=float(rest-phase);return 2;}
    phase-=rest;
    const float s=float(phase/travel);
    height=float(l.z1)-drop*s*s*(3.f-2.f*s);
    speed=-drop*6.f*s*(1.f-s)/float(travel)*1000.f;
    return 3;
}

// --- Riding ----------------------------------------------------------------------------------
Intent &intent() { static Intent in; return in; }
const Ride &ride() { return state(); }
void clearRide() {state()=RideState{};intent()=Intent{};}

namespace {
// Check a swept body in zone-local coordinates. Integer world columns remain exact at the far edge.
bool bodyClear(World &w,int bx,int by,const Vec3 &size,float x0,float y0,float x1,float y1,float feet,float head) {
    const float hx=size[0]*.5f,hy=size[1]*.5f;
    const int left=int(std::floor((std::min)(x0,x1)-hx+.012f)),right=int(std::floor((std::max)(x0,x1)+hx-.012f));
    const int back=int(std::floor((std::min)(y0,y1)-hy+.012f)),front=int(std::floor((std::max)(y0,y1)+hy-.012f));
    for(int x=left;x<=right;++x)for(int y=back;y<=front;++y)
        for(int z=int(std::floor(feet+.012f));z<=int(std::floor(head-.012f));++z)
            if(w.getBlock(bx+x,by+y,z,nullptr).isSolid())return false;
    return true;
}
}

bool clearRim(World &w,Creature &c,const plasma::Vector<3,Fixed> &top,const Vec3 &outside) {
    const auto &size=c.m_entityData.appearance.size;
    for(int axis=0;axis<3;++axis)if(!(size[axis]>0.f && size[axis]<=12.f))return false;
    const int bx=int(top[0]),by=int(top[1]);const float z=float(top[2]);
    const float x=float(top[0]-Fixed(bx)),y=float(top[1]-Fixed(by));
    const float rimX=x+outside[0]*(.52f+size[0]*.5f),rimY=y+outside[1]*(.52f+size[1]*.5f);
    if(!bodyClear(w,bx,by,size,x,y,rimX,rimY,z,z+size[2]+.8f))return false;
    const float height=size[2]+.8f;
    const Point a(Fixed(bx)+Fixed(x),Fixed(by)+Fixed(y),top[2]+Fixed(height*.5f+.015f));
    const Point b(Fixed(bx)+Fixed(rimX),Fixed(by)+Fixed(rimY),a[2]);
    const auto half=Vec3(size[0]*.5f,size[1]*.5f,height*.5f);
    for(const auto &centre:{a,b})for(int i:{-1,1})for(int k:{-1,1}) {
        const auto cell=toBlock(centre+Point(i*half[0],k*half[1],0));
        if(cell[0]<0 || cell[1]<0 || !w.zone(cell[0]/256,cell[1]/256))return false;
    }
    return cliff_hook::clearObjects(w,a,b,half);
}
bool topRung(World &w,Creature &c,const Vec3 &aim,bool take) {
    auto &r=state();auto &e=c.m_entityData;
    if(&c!=w.m_localPlayer || !active(w) || r.kind!=None || r.graceMs>0 || !flag(c,CreatureFlagOnGround) ||
       flag(c,CreatureFlagInWater) || e.hp<=0.f || e.stunTime>0 || e.binaryToggles.gliding ||
       e.currentAbility!=AbilityNone || c.m_petId!=0)return false;
    const int zx=int(e.position[0])/256,zy=int(e.position[1])/256,bx=zx*256,by=zy*256;
    const auto *zone=w.zone(zx,zy);
    if(!zone)return false;
    const float x=float(e.position[0]-Fixed(bx)),y=float(e.position[1]-Fixed(by));
    const auto &size=e.appearance.size;
    const float feet=float(e.position[2])-size[2]*.5f;
    for(size_t i=0;i<count(zone->m_airWays);++i) {
        const Way l=way(zone->m_airWays,i);
        if(l.kind!=Ladder || std::abs(feet-l.z1)>.26f || aim[2]>.45f ||
           (aim[0]*l.ox+aim[1]*l.oy<.15f && aim[2]>-.78f))continue;
        const float fx=float(l.x-bx)+.5f-l.ox*.5f,fy=float(l.y-by)+.5f-l.oy*.5f;
        const float out=(x-fx)*l.ox+(y-fy)*l.oy,side=-(x-fx)*l.oy+(y-fy)*l.ox;
        if(out<-.95f || out>.12f || std::abs(side)>.52f ||
           !w.getBlock(l.x-l.ox,l.y-l.oy,l.z1-1,nullptr).isSolid())continue;
        const float hold=(l.ox?size[0]:size[1])*.5f+.16f;
        const float tx=fx+l.ox*hold,ty=fy+l.oy*hold;
        const float rung=float(l.z1)-.72f;
        if(!bodyClear(w,bx,by,size,x,y,tx,ty,float(l.z1),float(l.z1)+size[2]) ||
           !bodyClear(w,bx,by,size,tx,ty,tx,ty,rung,float(l.z1)+size[2]))continue;
        if(take) {
            e.position={Fixed(bx)+Fixed(tx),Fixed(by)+Fixed(ty),Fixed(rung+size[2]*.5f)};
            e.velocity=e.acceleration=Vec3(0,0,0);
            e.rotation[2]=std::atan2(float(l.ox),float(-l.oy))*57.29578f;
            e.flags&=~(1u<<CreatureFlagOnGround);
            r.who=&c;r.seed=w.getSeed();r.kind=Ladder;r.zx=zx;r.zy=zy;r.index=i;r.heldMs=0;r.jumpHeld=intent().jump;
            r.upHeld=intent().up; // the forward key that walked to the edge must not climb straight back out
            c.m_fallStartHeight=float(e.position[2]);
        }
        return true;
    }
    return false;
}

void carry(World &w,Creature &c,Vec3 &motion,int ms) {
    auto &r=state();
    if(&c!=w.m_localPlayer) return;
    if(r.who!=&c || r.seed!=w.getSeed()){r=RideState{};r.seed=w.getSeed();r.who=&c;}
    r.lifted=false;
    if(r.graceMs>0) r.graceMs-=ms;
    auto &e=c.m_entityData;
    const bool free=active(w) && e.hp>0.f && e.stunTime<=0 && !e.binaryToggles.gliding && !flag(c,CreatureFlagInWater) &&
                    c.m_petId==0 && e.currentAbility!=AbilityRidePet && e.currentAbility!=AbilitySailBoat;
    const auto &in=intent();
    if(!free) { if(r.kind!=None) {r.kind=None;r.graceMs=350;} return; }
    const float seconds=ms*.001f;
    // Zone-local coordinates (blocks from the zone's corner): floats far from the world origin lose
    // whole blocks, these never do.
    const int zx=r.kind!=None?r.zx:int(e.position[0])/256,zy=r.kind!=None?r.zy:int(e.position[1])/256;
    const int bx=zx*256,by=zy*256;
    const Vec3 pos(float(e.position[0]-Fixed(bx)),float(e.position[1]-Fixed(by)),float(e.position[2]));
    const float height=e.appearance.size[2];
    const float feet=pos[2]-height*.5f;
    const float hang=height*.5f+.32f;
    const bool pressed=in.jump && !r.jumpHeld;
    r.jumpHeld=in.jump;
    auto end=[&](const Vec3 &leave){ r.kind=None; r.graceMs=450; r.heldMs=0; motion=leave; c.m_fallStartHeight=pos[2]; };
    if(r.kind!=None) {
        const Zone *z=w.zone(r.zx,r.zy);
        const Way way=z?airways::way(z->m_airWays,r.index):Way{};
        if(way.kind!=r.kind) { r.kind=None; return; }
        r.heldMs+=ms;
        c.m_fallStartHeight=pos[2];
        if(r.kind==Ladder) {
            const float ox=float(way.ox),oy=float(way.oy),sx=-oy,sy=ox;
            const float fx=float(way.x-bx)+.5f-ox*.5f,fy=float(way.y-by)+.5f-oy*.5f;
            const float hold=(way.ox?e.appearance.size[0]:e.appearance.size[1])*.5f+.16f;
            const float side=std::clamp(dot2(pos[0]-fx,pos[1]-fy,sx,sy),-.25f,.25f);
            const float tx=fx+ox*hold+sx*side,ty=fy+oy*hold+sy*side;
            // Moved off the ladder by anything but the climb (a waypoint, a host correction): let go.
            if(std::hypot(tx-pos[0],ty-pos[1])>1.5f || feet<float(way.z)-1.f || feet>float(way.z1)+1.f) { r.kind=None; r.graceMs=300; return; }
            if(!in.up) r.upHeld=false;
            const float climb=(in.up && !r.upHeld?1.f:0.f)-(in.down?1.f:0.f);
            motion[0]=std::clamp((tx-pos[0])*9.f,-4.f,4.f);
            motion[1]=std::clamp((ty-pos[1])*9.f,-4.f,4.f);
            motion[2]=climb*3.3f;
            if(climb>0.f && feet>=float(way.z1)-1.05f) {
                // Over the top: step onto the lip (the step-up does the last block).
                motion[0]=-ox*3.4f; motion[1]=-oy*3.4f; motion[2]=(std::max)(motion[2],2.6f);
            }
            if((flag(c,CreatureFlagOnGround) && feet>=float(way.z1)-.08f) || feet>=float(way.z1)+.45f) { r.kind=None; r.graceMs=500; return; }
            if(climb<0.f && feet<=float(way.z)+.05f) { r.kind=None; r.graceMs=600; return; }
            if(pressed) { end(Vec3(ox*4.2f,oy*4.2f,5.5f)); return; }
            return;
        }
        if(r.kind==Line) {
            const Vec3 a=linePoint(way,0.f,bx,by),b=linePoint(way,1.f,bx,by);
            const float chord=(std::max)(1.f,(b-a).length());
            const float t=r.t;
            Vec3 dir=linePoint(way,(std::min)(1.f,t+.01f),bx,by)-linePoint(way,(std::max)(0.f,t-.01f),bx,by);
            const float dl=dir.length();
            if(dl<1e-4f) { r.kind=None; return; }
            dir*=1.f/dl;
            r.speed+=seconds*(-dir[2]*30.f*.62f-.012f*r.speed*r.speed);
            r.speed=std::clamp(r.speed,3.2f,16.5f);
            // The runner brakes over the last stretch, so the rider comes off by the low mast, not into it.
            if(r.t>.8f) r.speed=(std::min)(r.speed,4.f+(1.f-r.t)*60.f);
            r.t+=r.speed*seconds/(chord*1.01f);
            if(r.t>=.955f) { end(dir*(std::min)(r.speed,5.f)+Vec3(0,0,2.5f)); return; }
            const Vec3 target=linePoint(way,r.t,bx,by)-Vec3(0,0,hang);
            const Vec3 off=target-pos;
            if(off.length()>1.9f) { end(dir*(r.speed*.5f)); return; }
            motion=dir*r.speed+Vec3(std::clamp(off[0]*10.f,-6.f,6.f),std::clamp(off[1]*10.f,-6.f,6.f),std::clamp(off[2]*10.f,-6.f,6.f));
            e.rotation[2]=std::atan2(-dir[0],dir[1])*57.29578f;
            if(pressed && r.heldMs>150) { end(dir*(r.speed*.8f)+Vec3(0,0,4.f)); return; }
            return;
        }
        r.kind=None;
        return;
    }
    const Zone *z=w.zone(zx,zy);
    if(!z || z->m_airWays.empty()) return;
    const bool ground=flag(c,CreatureFlagOnGround);
    for(size_t i=0;i<count(z->m_airWays);++i) {
        const Way way=airways::way(z->m_airWays,i);
        if(way.kind==Lift) {
            const float lx=float(way.x-bx),ly=float(way.y-by);
            if(pos[0]<lx+.05f || pos[0]>lx+2.95f || pos[1]<ly+.05f || pos[1]>ly+2.95f) continue;
            float h,v;
            liftPhase(w,way,h,v);
            // Under a sinking slab: step the traveler out of the shaft (away from the cliff) rather than
            // let the slab pass down through them.
            if(v<-.01f && feet<h-.7f && h<feet+height+.1f) { motion[0]=float(way.ox)*4.5f; motion[1]=float(way.oy)*4.5f; return; }
            if(feet<h-.7f || feet>h+.45f || motion[2]>v+3.f) continue;
            // The slab is not a block: never carry the rider into one (a block built or left in the shaft).
            if(!bodyClear(w,bx,by,e.appearance.size,pos[0],pos[1],pos[0],pos[1],
                          h,(std::max)(feet,h)+height))continue;
            e.position[2]=Fixed(h+height*.5f+.002f);
            motion[2]=0.f;
            // The slab is ground: it brakes a traveler as the ground does (WorldUpdate's friction only
            // reads the ground flag the collision found, and the slab is not a block).
            const float push=e.acceleration[0]*e.acceleration[0]+e.acceleration[1]*e.acceleration[1];
            const float keep=std::pow(1.f-(push>0.f?.0025f:.005f),float(ms));
            motion[0]*=keep; motion[1]*=keep;
            r.lifted=true; r.who=&c;
            c.m_fallStartHeight=float(e.position[2]);
            return;
        }
        if(r.graceMs>0) continue;
        if(way.kind==Ladder) {
            const float ox=float(way.ox),oy=float(way.oy),sx=-oy,sy=ox;
            const float fx=float(way.x-bx)+.5f-ox*.5f,fy=float(way.y-by)+.5f-oy*.5f;
            const float out=dot2(pos[0]-fx,pos[1]-fy,ox,oy),side=dot2(pos[0]-fx,pos[1]-fy,sx,sy);
            if(out<0.f || out>1.35f || std::abs(side)>.7f || feet<float(way.z)-.3f || feet>float(way.z1)-.6f) continue;
            const float px=e.acceleration[0],py=e.acceleration[1];
            const float push=std::sqrt(px*px+py*py);
            const bool toward=push>.1f && dot2(px,py,-ox,-oy)>.35f*push;
            if(!toward && !(!ground && in.up && out<1.f)) continue;
            r.kind=Ladder; r.zx=zx; r.zy=zy; r.index=i; r.heldMs=0; r.jumpHeld=in.jump;
            return;
        }
        if(way.kind==Line && !ground && motion[2]<6.f) {
            const Vec3 grip=pos+Vec3(0,0,hang);
            const Vec3 a=linePoint(way,0.f,bx,by),b=linePoint(way,1.f,bx,by);
            const Vec3 ab=b-a, ag=grip-a;
            const float t0=std::clamp((ag[0]*ab[0]+ag[1]*ab[1]+ag[2]*ab[2])/(std::max)(1.f,ab.squaredLength()),0.f,1.f);
            if(t0>.9f || (grip-linePoint(way,t0,bx,by)).length()>1.05f) continue;
            const Vec3 dir=ab*(1.f/(std::max)(1.f,ab.length()));
            // Caught right at the mast, the runner starts a little out so the body clears it.
            r.kind=Line; r.zx=zx; r.zy=zy; r.index=i; r.t=(std::max)(t0,.03f); r.heldMs=0; r.jumpHeld=in.jump;
            r.speed=std::clamp(motion[0]*dir[0]+motion[1]*dir[1]+motion[2]*dir[2],3.5f,9.f);
            c.m_fallStartHeight=pos[2];
            return;
        }
    }
}
void settle(World &w,Creature &c) {
    auto &r=state();
    if(&c!=w.m_localPlayer || r.who!=&c) return;
    auto &e=c.m_entityData;
    if(r.lifted) {
        e.flags|=(1u<<CreatureFlagOnGround);
        c.m_fallStartHeight=float(e.position[2]);
        return;
    }
    if(r.kind!=Ladder && r.kind!=Line) return;
    const Zone *z=w.zone(r.zx,r.zy);
    if(!z) return;
    const Way way=airways::way(z->m_airWays,r.index);
    // The climbing pose: hands up on the rungs or the line's handle.
    e.setToggles(1<<CreatureToggleClimbing,true);
    e.flags|=(1u<<CreatureFlagAtWall);
    if(r.kind==Ladder) c.m_wallNormal=Vec3(float(way.ox),float(way.oy),0.f);
    else {
        Vec3 dir=linePoint(way,1.f,r.zx*256,r.zy*256)-linePoint(way,0.f,r.zx*256,r.zy*256); dir[2]=0.f;
        if(dir.squaredLength()>.01f) dir.normalize();
        c.m_wallNormal=-1.f*dir;
    }
}
bool hanging(const Creature &c) {
    const auto &r=state();
    return r.who==&c && (r.kind==Ladder || r.kind==Line);
}
bool travelling(const Creature &c) {
    const auto &r=state();
    if(r.who==&c && (r.kind!=None || r.lifted)) return true;
    return c.m_journey.pose==journey::GliderDive && c.m_journey.poseMs>0 &&
           !(c.m_entityData.flags&(1u<<CreatureFlagOnGround));
}
} }
