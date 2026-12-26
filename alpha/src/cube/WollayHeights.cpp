#include "cube/WollayHeights.h"
#include "cube/IslandRookery.h"
#include "cube/CavernRelief.h"
#include "cube/Fieldcraft.h"
#include "cube/WollayCaves.h"
#include "cube/WollayDifficulty.h"
#include "cube/WorldBlocks.h"
#include "cube/ServerUpdates.h"
#include "cube/RaceIds.h"
#include "cube/CreatureIds.h"
#include "cube/SoundIds.h"
#include "cube/Spawn.h"
#include "cube/Behavior.h"
#include "cube/OreBlocks.h"
#include "cube/WollayLegends.h"
#include "cube/ChoirBird.h"
#include "cube/TravelerIdentity.h"
#include "cube/BytesIO.h"
#include "cube/Interaction.h"
#include <cstring>
#include <algorithm>
#include <cmath>

namespace cube { namespace heights {
namespace {
using Color=plasma::Vector<3,unsigned char>;
void place(World &w,Zone &z,int u,int v,int h,Color color,unsigned char type) {
    w.setBlock(z.m_position[0]*256+u,z.m_position[1]*256+v,h,Block(color,type),&z);
}
int shelfTop(unsigned key,int island,int x,int y) {
    const int dist=std::abs(x)+std::abs(y);
    // Keep the approach, established netting cove and sanctuary door level.
    if(dist<7 || (island==3 && std::abs(x+10)<5 && std::abs(y-5)<5) ||
       (island==4 && std::abs(x)<=14 && std::abs(y)<=8)) return 0;
    int ridge=3+caverns::wave(x+2*y+int(key&15),28)/3;
    return std::clamp(std::min(ridge,(dist-6)/3),0,5);
}
#include "HighGardens.inl"
void shoulderIsles(World &w,Zone &z,unsigned key) {
    for(int channel=0;channel<4;++channel) {
        const auto &a=islands[channel]; const auto &b=islands[channel+1];
        int u=(a.u+b.u)/2,v=(a.v+b.v)/2+19+int((key>>(channel*5))&7);
        int height=z.m_skyFloor+(a.h+b.h)/2-3;
        // A lower, recoverable route also lets a tired glider rest between thermals.
        for(int x=-8;x<=8;++x) for(int y=-6;y<=6;++y) {
            int rim=42-x*x-y*y;
            if(rim<0 || (channel==2 && x<0 && y<0 && x+y<-5)) continue;
            int thick=2+rim/12;
            place(w,z,u+x,v+y,height,{141,157,116},BlockGrass);
            for(int k=1;k<=thick;++k) place(w,z,u+x,v+y,height-k,k==thick?Color(94,113,125):Color(125,135,122),BlockRock);
            if(channel%2==0 && std::abs(x)==4 && std::abs(y)<=1) {
                for(int k=1;k<=3;++k) place(w,z,u+x,v+y,height+k,{178,177,151},BlockBuilding);
                place(w,z,u+x,v+y,height+4,{203,199,165},BlockBuilding);
            }
        }
        if(channel==1 || channel==3) fieldcraft::harvest(z,z.m_position[0]*256+u,z.m_position[1]*256+v,height+1,7);
    }
}
void windBanks(World &w,Zone &z) {
    const Color sedge(144,164,119),limestone(157,163,145),shale(110,131,139);
    const Color marble(204,209,189),gold(217,187,117);
    for(int i=0;i<4;++i) {
        const auto b=bankFrom(i);
        for(int u=b.firstX;u<=b.lastX;++u) {
            const int axis=bankAxis(b,u),h=z.m_skyFloor+bankBed(b,u);
            const int width=4+(u-b.firstX<=3?2:0);
            for(int d=-width;d<=width;++d) {
                // The ridge of the main island stays above the root of this sloping ledge.
                const int v=axis+d;
                if(std::abs(d)<=2) {
                    // Cut five clean treads through the original raised lip. The
                    // old rock remains on either side, level with the launch where they join.
                    for(int clear=h+1;clear<=z.m_skyFloor+b.floor+6;++clear)
                        place(w,z,u,v,clear,{0,0,0},BlockAir);
                } else if(w.getBlock(z.m_position[0]*256+u,z.m_position[1]*256+v,h,&z).isSolid())continue;
                place(w,z,u,v,h,std::abs(d)==width?limestone:sedge,std::abs(d)==width?BlockRock:BlockGrass);
                const int thickness=2+(width-std::abs(d))/2;
                for(int j=1;j<=thickness;++j)place(w,z,u,v,h-j,j==thickness?shale:limestone,BlockRock);
            }
        }
        // Split feather vanes mark the current. Their open side faces the next island.
        // Landings, the old southern refuge and the center of the rising air stay clear.
        const int x=b.lastX-1,y=bankAxis(b,x),h=z.m_skyFloor+bankBed(b,x);
        for(int side:{-1,1}) {
            for(int j=1;j<=3;++j)place(w,z,x,y+side*4,h+j,marble,BlockBuilding);
            place(w,z,x+1,y+side*5,h+3,marble,BlockBuilding);
            place(w,z,x+2,y+side*5,h+4,gold,BlockBuilding);
        }
    }
}
// Patch 726 (ChoirBird.h): the Cloud Parrot away from its roost on a traveler's errand (ChoirBird.inl).
struct ChoirLead {
    long long leader=0;
    int phase=0,site=-1,step=0,ms=0,remarkMs=0,seen=-1;
    bool arrived=false;
};
bool choirFlight(ChoirLead &lead,int homeX,int homeY,int homeFloor,Creature &bird,World &w,int ms,ServerUpdates *out);
// Airborne residents stay with their own island. A ground RandomWalk can take
// a bird off the lip and spend the rest of its life following the ground below.
class RookeryFlight final : public Behavior {
    using Point=plasma::Vector<3,Fixed>;
    using Move=plasma::Vector<3,float>;
    int m_x,m_y,m_floor,perchMs=0;
    bool m_owl,hasPerch=false,started=false;
    Point perch;
    bool findPerch(World &w,const Move &size) {
        for(int radius=0;radius<=7;++radius) {
            for(int dx=-radius;dx<=radius;++dx)for(int dy=-radius;dy<=radius;++dy) {
                if((std::max)(std::abs(dx),std::abs(dy))!=radius)continue;
                const int x=m_x+dx,y=m_y+dy;
                if(!w.getField(x,y))continue;
                for(int floor=m_floor+7;floor>=m_floor-4;--floor) {
                    if(!w.getBlock(x,y,floor,nullptr).isSolid())continue;
                    const Point seat(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(floor+1)+size[2]*.5f+.06f);
                    if(!w.isBlocked(seat,size,true)){perch=seat;return true;}
                    break;
                }
            }
        }
        return false;
    }
public:
    ChoirLead lead; // patch 726: only the Cloud Parrot is ever led
    RookeryFlight(int x,int y,int h,bool owl):m_x(x),m_y(y),m_floor(h),m_owl(owl) {}
    Behavior *clone() override {return new RookeryFlight(m_x,m_y,m_floor,m_owl);}
    int homeX() const {return m_x;}
    int homeY() const {return m_y;}
    bool Update(Creature *bird,World *w,int ms,ServerUpdates *out) override {
        auto &e=bird->m_entityData;
        if(w->m_client || ms<=0 || e.hp<=0.f || e.hostilityType!=HostilityFriendlyNpc)return false;
        if(lead.phase) {
            if(choirFlight(lead,m_x,m_y,m_floor,*bird,*w,ms,out))return true;
            perchMs=0; // home again: find the roost afresh
        }
        const auto size=e.appearance.size;
        const Point before=e.position;
        const unsigned key=wollay::landHash(w->m_generationSeed,m_x,m_y);
        auto lap=rookery::route(key,unsigned(w->getClock()),m_owl,w->m_time/60000);
        perchMs-=ms;
        if(perchMs<=0) {
            perchMs=850+int(key%200);
            hasPerch=findPerch(*w,size);
        }
        e.velocity={0,0,0};e.acceleration={0,0,0};
        if(!hasPerch) {
            // A dismantled island has no safe landing. Circle the former roost while seeking a real one.
            if(!w->getField(m_x,m_y))return true;
            perch=Point(Fixed(m_x)+.5f,Fixed(m_y)+.5f,Fixed(m_floor)+size[2]*.5f);
            const float t=float((unsigned(w->getClock())%24000u+key%24000u)%24000u)*6.2831853f/24000.f;
            lap={3.f*std::cos(t),3.f*std::sin(t),4.f+.6f*std::sin(2.f*t),true,false};
        }
        const auto fromSeat=Move(before-perch);
        const float wide=std::hypot(fromSeat[0],fromSeat[1]);
        const float approach=lap.out?lap.rise:(std::min)(3.f,wide*.45f);
        const Point target=perch+Point(lap.x,lap.y,approach);
        const float seconds=(std::min)(ms,350)*.001f;
        float remaining=seconds*(m_owl?4.7f:5.3f);
        while(remaining>.001f) {
            const Move delta(target-e.position);
            const float length=delta.length();
            if(length<.025f)break;
            const float step=(std::min)({remaining,length,.32f});
            auto next=e.position+Point(delta*(step/length));
            if(w->isBlocked(next,size,true)) {
                // Clear a kerb or branch by actually climbing. Never skip through a blocked volume.
                next=e.position+Point(0,0,step);
                if(float(next[2]-perch[2])>13.f || w->isBlocked(next,size,true))break;
            }
            e.position=next;remaining-=step;
        }
        e.velocity=Move(e.position-before)*(1.f/(ms*.001f));
        if(e.velocity[0]*e.velocity[0]+e.velocity[1]*e.velocity[1]>.025f) {
            const float targetYaw=std::atan2(-e.velocity[0],e.velocity[1])*57.2957795f;
            const float turn=std::remainder(targetYaw-e.rotation[2],360.f);
            e.rotation[2]+=std::clamp(turn,-seconds*155.f,seconds*155.f);
        }
        const bool flying=!hasPerch || Move(e.position-perch).squaredLength()>.12f*.12f;
        const bool takeoff=e.questZone[2]==rookery::Perched && flying;
        e.questZone[2]=flying?rookery::Flying:rookery::Perched;
        if(started && takeoff && lap.out && lap.call && out) {
            ServerUpdates::SoundPacket call{};
            call.position=e.position;call.sound=m_owl?SoundOwl1:SoundBird1;
            call.pitch=m_owl?.85f:1.14f;call.volume=.25f;out->sounds.push_back(call);
        }
        started=true;
        return true;
    }
};

void actor(Zone &z,int u,int v,int h,int race,const char *name,bool enemy) {
    auto *s=new Spawn;
    s->position={Fixed(z.m_position[0]*256+u)+.5f,Fixed(z.m_position[1]*256+v)+.5f,Fixed(h)+.15f};
    s->race=race; s->level=enemy?5:1; s->hostilityType=enemy?HostilityEnemy:HostilityFriendlyNpc;
    s->setName(name);
    if(z.m_skyFloor && (race==RaceParrot || race==RaceOwl)) {
        s->questZone[2]=rookery::Perched;
        s->m_behavior=new RookeryFlight(z.m_position[0]*256+u,z.m_position[1]*256+v,h,race==RaceOwl);
        s->spawnRadius=165.f;
    }
    z.m_spawns.push_back(s);
}
void gather(Zone &z,int u,int v,int h,int material) {
    Zone::ZoneItem item;
    item.item.category=ItemCategoryMaterial; item.item.id=static_cast<unsigned char>(material); item.item.level=1;
    if (material == MaterialItemNugget)
        item.item.material = ItemMaterialIron;
    item.flags=1<<ZoneItemFlagGeneratedMaterial; item.rotation=float((u*v)%360);
    item.position={Fixed(z.m_position[0]*256+u)+.5f,Fixed(z.m_position[1]*256+v)+.5f,Fixed(h)+.25f};
    z.m_items.push_back(item);
}

// 2.2.9 (revision 7): the sky stair. A walker with no glider climbs a helix of small
// floating stones from the meadow to the first island, then chains of stones between
// the islands. Alpha movement (GameControllerMovement.cpp, WorldUpdate.cpp): gravity 30,
// a jump leaves at min(horizontal speed + 2, 10) = 8 walking / 10 running, an apex of
// 1.07 / 1.67 blocks, and a 1-block step-up on any blocked horizontal move. Every stone
// is 3 x 3 and at most 1 block above the one before; centres are 4.2-4.6 blocks apart
// (gaps of 1.2-1.6), well inside the 3-5 blocks a jump carries. Fall damage starts past
// a 20-block drop; the helix turns every 16.5 stones, so each gap has a stone 16 blocks
// below it, and airAt keeps any fall beneath a stone at the gentle lee rate.
bool stairWorld(const World &w) { return w.m_livingGeography && w.m_marketTerritories>=7; }
constexpr int StairRadius=11;
constexpr float StairTurn=16.5f;
bool groundType(int t) {
    return t==BlockGrass || t==BlockRock || t==BlockGround || t==BlockSand || t==BlockSnow ||
           t==BlockBuilding || t==BlockRoad;
}
// The terrain surface under the sky (trunks and foliage are not ground).
int terrainTop(World &w,Zone &z,int u,int v,int below,bool &wet) {
    wet=false;
    if(u<0 || v<0 || u>255 || v>255) return -100000;
    const auto &f=z.m_fields[u+v*256];
    const int x=z.m_position[0]*256+u,y=z.m_position[1]*256+v;
    for(int h=(std::min)(below,f.m_baseZ+f.m_size-1);h>f.m_baseZ;--h) {
        const Block b=w.getBlock(x,y,h,&z);
        const int t=b.blockType();
        if(t==BlockWater) {wet=true;return h;}
        if(!b.isSolid() || t==BlockTree || t==BlockLeaves) continue;
        return h;
    }
    return f.m_baseZ;
}
// The walking surface of island `i` at (u,v), or -100000 when that column is not island.
int islandTop(World &w,Zone &z,int i,int u,int v) {
    if(u<0 || v<0 || u>255 || v>255) return -100000;
    const int datum=z.m_skyFloor+islands[i].h;
    const int x=z.m_position[0]*256+u,y=z.m_position[1]*256+v;
    for(int h=datum+8;h>=datum-1;--h) {
        const Block b=w.getBlock(x,y,h,&z);
        if(!b.isSolid()) continue;
        if(!groundType(b.blockType())) return -100000;
        return w.getBlock(x,y,h+1,&z).isSolid() || w.getBlock(x,y,h+2,&z).isSolid() ? -100000 : h;
    }
    return -100000;
}
// The southernmost walkable column of island `i` at column u (its v), or -1.
int southRim(World &w,Zone &z,int i,int u,int &top) {
    const auto &s=islands[i];
    for(int v=(std::max)(0,s.v-s.r-6);v<=s.v;++v) {
        top=islandTop(w,z,i,u,v);
        if(top>-100000) return v;
    }
    return -1;
}
void stone(World &w,Zone &z,int cu,int cv,int top,unsigned salt) {
    const int cx=z.m_position[0]*256+cu,cy=z.m_position[1]*256+cv;
    bool wet=false;
    if(terrainTop(w,z,cu,cv,top+2,wet)>=top) return; // a hillside already carries the path
    for(int dx=-1;dx<=1;++dx) for(int dy=-1;dy<=1;++dy) {
        const int u=cu+dx,v=cv+dy;
        if(u<0 || v<0 || u>255 || v>255) continue;
        const int ground=terrainTop(w,z,u,v,top+2,wet);
        if(ground>=top) continue;
        const unsigned grain=wollay::landHash(salt,cx+dx,cy+dy);
        place(w,z,u,v,top,Color(136+grain%13,167+grain%14,114),BlockGrass);
        // A shallow drop is filled so that no low stone has a crawlway beneath it.
        const int keel=top-ground<=3 && !wet ? top-ground-1 : 1+(dx==0 || dy==0)+(dx==0 && dy==0);
        for(int k=1;k<=keel;++k)
            place(w,z,u,v,top-k,k==keel && keel<=3?Color(93,109,128):Color(129,137,140),BlockRock);
        // Headroom: a canopy reaching over a low stone is cut back.
        for(int k=1;k<=3;++k) {
            const int t=w.getBlock(cx+dx,cy+dy,top+k,&z).blockType();
            if(t==BlockLeaves || t==BlockTree) place(w,z,u,v,top+k,{0,0,0},BlockAir);
        }
    }
    z.m_skySteps.push_back(cx);z.m_skySteps.push_back(cy);z.m_skySteps.push_back(top);
}
// The lower meadow under the helix: dry and gentle enough to start from.
bool stairSite(World &w,Zone &z,int cu,int cv) {
    int lo=100000,hi=-100000;
    for(int a=0;a<24;++a) for(int r:{StairRadius-2,StairRadius+2}) {
        const float t=a*6.2831853f/24.f;
        const int u=cu+int(std::lround(r*std::cos(t))),v=cv+int(std::lround(r*std::sin(t)));
        bool wet=false;
        const int g=terrainTop(w,z,u,v,100000,wet);
        if(wet || g<2) return false;
        lo=(std::min)(lo,g);hi=(std::max)(hi,g);
    }
    return hi-lo<=8;
}
constexpr int HelixU=islands[0].u-8; // the helix ends west of the first chain's leg
void helix(World &w,Zone &z,unsigned key) {
    int top=0;
    const int rim=southRim(w,z,0,HelixU,top);
    if(rim<0) return;
    const int cu=HelixU,cv=rim-2-StairRadius;
    int ground=100000;
    for(int a=0;a<33;++a) {
        const float t=a*6.2831853f/33.f;
        bool wet=false;
        ground=(std::min)(ground,terrainTop(w,z,cu+int(std::lround(StairRadius*std::cos(t))),
                                             cv+int(std::lround(StairRadius*std::sin(t))),top-6,wet));
    }
    const int n=std::clamp(top-ground,1,150);
    const float step=6.2831853f/StairTurn;
    for(int k=0;k<n;++k) {
        const float t=1.5707963f-float(n-1-k)*step;
        const int u=cu+int(std::lround(StairRadius*std::cos(t))),v=cv+int(std::lround(StairRadius*std::sin(t)));
        stone(w,z,u,v,top-(n-1-k),key);
    }
}
void chain(World &w,Zone &z,int i,unsigned key) {
    const auto &a=islands[i],&b=islands[i+1];
    const int up=a.u+(i==0?6:a.r/3),uq=b.u-b.r/3;
    int tp=0,tq=0;
    const int vp=southRim(w,z,i,up,tp),vq=southRim(w,z,i+1,uq,tq);
    if(vp<0 || vq<0) return;
    // The run passes south of every island over its span.
    int vb=(std::min)(vp,vq)-6;
    for(int j=0;j<5;++j) for(int u=up-2;u<=uq+2;++u) {
        const auto &s=islands[j];
        const int du=u-s.u,reach=s.r+3;
        if(std::abs(du)<=reach)
            vb=(std::min)(vb,s.v-int(std::sqrt(float(reach*reach-du*du)))-5);
    }
    const int rise=std::abs(tq-tp);
    int m=0;float length=0;
    for(;;) {
        length=float((vp-2-vb)+(uq-up)+(vq-2-vb));
        m=int(length/4.2f);
        if(m>=rise || vb<4) break;
        vb-=2;
    }
    if(m<rise || m<1) return;
    const float leg=float(vp-2-vb),run=float(uq-up);
    for(int j=0;j<=m;++j) {
        const float s=length*j/m;
        int u=up,v=vp-2;
        if(s<=leg) v=vp-2-int(std::lround(s));
        else if(s<=leg+run) {v=vb;u=up+int(std::lround(s-leg));}
        else {u=uq;v=vb+int(std::lround(s-leg-run));}
        stone(w,z,u,v,tp+int(std::lround(float(tq-tp)*j/m)),key^unsigned(i*977));
    }
}
// Patch 723 (the player: "don't have these like stair-case things going up. near the lowest island, there should be
// like a hole in the ground that causes a big updraft from the floor. Like a BIG one. Big hole and big updraft,
// and then when you pull out a hang glider above it, it'll shoot you in the air high enough to get on the
// lowest island. And that's how you should access them."): the Great Vent. Where the first island's rising
// air always stood (west of the island, heights::thermal island 0) the ground is opened in a funnel twenty
// blocks across and eight deep, down to a grating of dark stone with pale light in its slots. The funnel's
// sides fall one block a column, so anybody who walks or falls in walks out again. The sky stair is no longer
// built. Dry ground only: over water the air still rises, with no funnel.
constexpr int VentRadius=10,VentDepth=8;
int ventRing(int dx,int dy) { return int(std::sqrt(float(dx*dx+dy*dy))+.5f); }
void ventDug(Zone &z,int u,int v,int h,bool open) {
    if(z.m_depthBase.empty()) return;
    const std::size_t i=std::size_t(v)*256+std::size_t(u);
    const short at=short(std::clamp(h,-32000,32000));
    if(i<z.m_depthBase.size() && at<z.m_depthBase[i]) z.m_depthBase[i]=at;
    if(open && i<z.m_depthOpening.size() && at<z.m_depthOpening[i]) z.m_depthOpening[i]=at;
}
// False where the ground is under water or too low to cut: the caller marks the column with posts instead.
bool greatVent(World &w,Zone &z,unsigned key) {
    const int cu=islands[0].u-islands[0].r-5,cv=islands[0].v;
    const int ceiling=z.m_skyFloor-24;   // nothing of the cluster itself is ever cut
    const int reach=VentRadius+6;
    if(cu-reach<1 || cv-reach<1 || cu+reach>254 || cv+reach>254) return false;
    int rim=100000;
    for(int dx=-reach;dx<=reach;++dx) for(int dy=-reach;dy<=reach;++dy) {
        const int d=ventRing(dx,dy);
        if(d>reach) continue;
        bool wet=false;
        const int g=terrainTop(w,z,cu+dx,cv+dy,ceiling,wet);
        if(wet || g<VentDepth+4) return false;
        if(d>=VentRadius-1 && d<=VentRadius+1) rim=(std::min)(rim,g);
    }
    if(rim>ceiling-20) return false;
    const Color grate(34,38,46),slot(176,226,236),scour(196,198,182),band(150,156,150),deep(104,112,122),dark(72,80,92);
    std::vector<std::pair<int,int>> trunks;
    for(int dx=-reach;dx<=reach;++dx) for(int dy=-reach;dy<=reach;++dy) {
        const int d=ventRing(dx,dy);
        if(d>reach) continue;
        const int u=cu+dx,v=cv+dy,x=z.m_position[0]*256+u,y=z.m_position[1]*256+v;
        bool wet=false;
        const int g=terrainTop(w,z,u,v,ceiling,wet);
        // Inside the mouth the funnel; outside it the ground is eased down to the rim, a block a column.
        const int target=d<VentRadius?rim-(std::min)(VentDepth,VentRadius-d):rim+(d-VentRadius);
        if(g<=target) continue;
        if(w.getBlock(x,y,g+1,&z).blockType()==BlockTree) trunks.push_back({u,v});
        const Block turf=w.getBlock(x,y,g,&z);
        for(int h=g;h>target;--h) place(w,z,u,v,h,{0,0,0},BlockAir);
        ventDug(z,u,v,target+1,true);
        const unsigned grain=wollay::landHash(key^0x76656e74u,x,y);
        if(d>=VentRadius) {
            place(w,z,u,v,target,turf.color,turf.blockType());
        } else if(d<=2) {
            // The grating: dark bars, and every other slot lit from below.
            place(w,z,u,v,target,((dx+dy)&1)?grate:slot,BlockBuilding);
        } else {
            const int down=rim-target;
            Color rock=down<=1?scour:down<=3?band:down<=5?deep:dark;
            for(int k=0;k<3;++k) rock[k]=static_cast<unsigned char>(std::clamp(int(rock[k])+int(grain%9)-4,0,255));
            // Pale streaks where the wind has scoured the rock, running down to the grating.
            if(((dx*3+dy*5)&7)==0) rock=scour;
            place(w,z,u,v,target,rock,BlockRock);
        }
        for(int k=1;k<=2;++k) place(w,z,u,v,target-k,d<=2?grate:dark,BlockRock);
        ventDug(z,u,v,target-2,false);
    }
    // A tree that stood where the funnel now opens goes with its ground.
    for(const auto &t:trunks) for(int dx=-7;dx<=7;++dx) for(int dy=-7;dy<=7;++dy) {
        const int u=t.first+dx,v=t.second+dy;
        if(u<0 || v<0 || u>255 || v>255) continue;
        const int x=z.m_position[0]*256+u,y=z.m_position[1]*256+v;
        const auto &f=z.m_fields[u+v*256];
        for(int h=(std::min)(ceiling,f.m_baseZ+f.m_size-1);h>f.m_baseZ;--h) {
            const int type=w.getBlock(x,y,h,&z).blockType();
            if(type==BlockLeaves || (type==BlockTree && std::abs(dx)<=1 && std::abs(dy)<=1)) place(w,z,u,v,h,{0,0,0},BlockAir);
            else if(type!=BlockAir && type!=BlockTree) break;
        }
    }
    // What stood on the old ground comes down with it.
    auto settle=[&](plasma::Vector<3,Fixed> &at) {
        const int u=int(at[0])-z.m_position[0]*256,v=int(at[1])-z.m_position[1]*256;
        if(ventRing(u-cu,v-cv)>reach || int(at[2])>=ceiling) return;
        bool wet=false;
        const int g=terrainTop(w,z,u,v,ceiling,wet);
        if(int(at[2])>g+1) at[2]=Fixed(g+1)+float(at[2]-Fixed(int(at[2])));
    };
    for(auto &o:z.m_objects) settle(o.position);
    for(auto &item:z.m_items) settle(item.position);
    for(auto *s:z.m_spawns) if(s) settle(s->position);
    // Four vanes stand round the mouth, as on the wind banks above.
    for(int sx:{-1,1}) for(int sy:{-1,1}) {
        const int u=cu+sx*8,v=cv+sy*8;
        bool wet=false;
        const int g=terrainTop(w,z,u,v,ceiling,wet);
        for(int k=1;k<=4;++k) place(w,z,u,v,g+k,{204,209,189},BlockBuilding);
        place(w,z,u-sx,v-sy,g+4,{204,209,189},BlockBuilding);
        place(w,z,u-sx,v-sy,g+5,{217,187,117},BlockBuilding);
    }
    return true;
}
// The Great Vent's grating (the column's top under the cluster), or -100000 where no funnel was cut.
int ventBed(World &w,Zone &z) {
    const int u=islands[0].u-islands[0].r-5,v=islands[0].v;
    const auto &f=z.m_fields[u+v*256];
    const int x=z.m_position[0]*256+u,y=z.m_position[1]*256+v;
    for(int h=(std::min)(z.m_skyFloor-24,f.m_baseZ+f.m_size-1);h>f.m_baseZ;--h) {
        const Block b=w.getBlock(x,y,h,&z);
        if(!b.isSolid()) continue;
        return b.blockType()==BlockBuilding && (b.color==Color(34,38,46) || b.color==Color(176,226,236)) ? h : -100000;
    }
    return -100000;
}
}
// 2.2.40: the upper reaches above the cluster (buildReaches, reachesStand, reachPlace, reachWords).
#include "SkyReaches.inl"
// Patch 726: the choir's bird (ChoirBird.h).
#include "ChoirBird.inl"

int landingColumn(World &w,Zone &z,int island,int u,int v) {
    if(island<0 || island>=5 || z.m_skyFloor<=0)return -100000;
    return islandTop(w,z,island,u,v);
}

void buildSky(World &w,Zone &z) {
    if(z.cell.kind!=Region::Cell::StructureNone || !skyZone(w.m_generationSeed,z.m_position[0],z.m_position[1])) return;
    unsigned shelfKey=caverns::hash(w.m_generationSeed,z.m_position[0],z.m_position[1]);
    if(w.m_livingGeography && shelfKey%4) return;
    // 2.2.9 (revision 7): one cluster in 96 sky cells (about two in a 16384-block region,
    // was 64), and only over a dry, gentle meadow where its stair can stand.
    const bool stair=stairWorld(w);
    if(stair && ((shelfKey>>12)%24 ||
                 !stairSite(w,z,HelixU,islands[0].v-islands[0].r-4-StairRadius))) return;
    int ground=0;
    for(const auto &s:islands) {
        const auto &col=z.m_fields[s.u+s.v*256];
        ground=(std::max)(ground,col.m_groundZ+9);
    }
    z.m_skyFloor=ground+52;
    for(int i=0;i<5;++i) {
        const auto &s=islands[i]; int datum=z.m_skyFloor+s.h;
        const int limit=s.r+(w.m_livingGeography?3:0);
        for(int dx=-limit;dx<=limit;++dx) for(int dy=-limit;dy<=limit;++dy) {
            int d=dx*dx+dy*dy, rim=s.r*s.r-d;
            if(w.m_livingGeography) {
                int scallop=caverns::wave(dx+2*dy+int((shelfKey>>(i*4))&15),18);
                rim=leewardRim(shelfKey,i,dx,dy,rim+scallop*s.r/2);
                // Retain the historic outline beside each approach current.
                if(std::abs(dy)<=7 && std::abs(dx)>s.r)rim=-1;
            }
            if(rim<0) continue;
            int floor=datum+(w.m_livingGeography?shelfTop(shelfKey,i,dx,dy):0);
            int u=s.u+dx,v=s.v+dy;
            unsigned grain=wollay::landHash(w.m_generationSeed,u,v);
            place(w,z,u,v,floor,Color(136+grain%13,167+grain%14,114),BlockGrass);
            int depth=2+rim*(i+6)/(s.r*s.r);
            if(w.m_livingGeography)depth+=shelfKeel(shelfKey,i,dx,dy,rim);
            for(int h=1;h<=depth;++h) {
                Color stone=h>depth-2?Color(93,109,128):Color(129,137,140);
                if(w.m_livingGeography) {
                    const int seam=2+(dx+dy+s.r*3)/9%3;
                    if(h==1)stone={159,170,142};
                    else if(h==seam || (i==4 && h==seam+1))stone={178,189,179};
                    else if(h<depth-2)stone={139,155,165};
                    else stone={108,130,150};
                }
                place(w,z,u,v,floor-h,stone,BlockRock);
            }
            if(i==2 && d<=22 && d>=13) {
                // A collapsed third-orchard kerb leaves the harvest and parrot
                // approachable from both the landing and the eastward bank.
                if(!w.m_livingGeography || (std::abs(dy)>=2 && (dx+dy+12)%7))
                    place(w,z,u,v,floor+1,Color(211,217,193),BlockBuilding);
            }
            if(i==4 && w.m_livingGeography)sanctuaryStone(w,z,shelfKey,dx,dy,u,v,floor);
            else if(i==4) {
                // A roofless nave. Paired marble ribs and swept stone feathers frame the open sky.
                const int ax=std::abs(dx),ay=std::abs(dy);
                if(ax<=12 && ay<=7) place(w,z,u,v,floor,Color(198,203,184),BlockBuilding);
                if((dx==-10 || dx==0 || dx==10) && ay>=4 && ay<=7) {
                    int top=ay>=6?8:11;
                    for(int h=1;h<=top;++h)
                        if(ay>=6 || h>=8) place(w,z,u,v,floor+h,Color(214,215,197),BlockBuilding);
                }
                if(dx==12 && ay<=5) {
                    int wing=3+ay;
                    place(w,z,u,v,floor+wing,Color(231,219,170),BlockBuilding);
                    if(ay<=1) for(int h=1;h<=5;++h) place(w,z,u,v,floor+h,Color(140,155,146),BlockBuilding);
                }
            }
        }
    }
    if(w.m_livingGeography) {
        shoulderIsles(w,z,shelfKey);
        windBanks(w,z);
        for(int i=0;i<5;++i)highSedges(w,z,shelfKey,i);
        windPrunedTree(w,z,shelfKey,0);
        windPrunedTree(w,z,shelfKey,2);
    }
    const auto &first=islands[0];
    int u=first.u-first.r-5,v=first.v;
    // Patch 723: the Great Vent under the first island is the way up; the stair of stones is gone. Where the
    // vent cannot be cut (water), two posts mark the rising air as they do in the older worlds.
    const bool vent=stair && greatVent(w,z,shelfKey);
    if(!vent) for(int sign:{-1,1}) {
        auto &f=z.m_fields[u+(v+sign*7)*256];
        int floor=f.m_baseZ+f.m_size;
        for(int h=0;h<4;++h) place(w,z,u,v+sign*7,floor+h,Color(166,176,155),BlockRock);
        place(w,z,u,v+sign*6,floor+3,Color(211,216,183),BlockBuilding);
    }
}

// 2.2.9 (revision 7): the sanctuary's offering chest, appended after every other object
// of the zone (generateZone calls this after the great falls) so earlier save slots hold.
void furnish(World &w,Zone &z) {
    if(!z.m_skyFloor || !stairWorld(w)) return;
    const auto &s=islands[4];
    const int datum=z.m_skyFloor+s.h;
    for(const int dv:{-4,-5,-3,-6,-2}) {
        const int u=s.u,v=s.v+dv;
        const int x=z.m_position[0]*256+u,y=z.m_position[1]*256+v;
        // Patch 723 (the player: "This chest didn't spawn on the ground on the floating island."): the search came
        // down from above and stopped on the first stone it met, which under the sanctuary's ribs is the top
        // of an arch. It goes up from the island's own floor now: the lowest standing place with headroom.
        int h=datum-1;
        while(h<=datum+6 && !(w.getBlock(x,y,h,&z).isSolid() && !w.getBlock(x,y,h+1,&z).isSolid() &&
                               !w.getBlock(x,y,h+2,&z).isSolid())) ++h;
        if(h>datum+6) continue;
        Zone::Object chest;
        chest.type=StaticObjectChest;
        chest.rotation=0;
        chest.position=plasma::Vector<3,Fixed>(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(h+1));
        chest.size=plasma::Vector<3,float>(3.f,2.f,2.f);
        chest.active=StaticObjectStockedChest;
        chest.inventory.m_inventoryTabs.resize(5);
        const int level=(std::max)(1,wollay::landAt(w.m_generationSeed,x,y,w.m_compactSettlements,true).power);
        chest.inventory.add(w.randomItem(level,ItemRarityBlue));
        chest.inventory.add(w.randomItem(level,ItemRarityGreen));
        z.m_objects.push_back(chest);
        return;
    }
}

void populate(World &w,Zone &z) {
    if(z.m_skyFloor) {
        const auto &garden=islands[2], &ruin=islands[4];
        if(w.m_livingGeography) {
            // 2.2.3: the edelweiss grows in the garden only (it was on all
            // five islands, seven stands with the two shoulder isles).
            for(int i=2;i<3;++i) {
                const auto &s=islands[i]; int wx=z.m_position[0]*256+s.u,wy=z.m_position[1]*256+s.v;
                fieldcraft::harvest(z,wx+2,wy+1,z.m_skyFloor+s.h+1,7);
            }
        }
        gather(z,garden.u,garden.v,z.m_skyFloor+garden.h+1,87);
        gather(z,ruin.u+6,ruin.v,z.m_skyFloor+ruin.h+1,88);
        actor(z,garden.u-3,garden.v,z.m_skyFloor+garden.h+1,RaceParrot,"Cloud Parrot",false);
        actor(z,ruin.u-4,ruin.v+4,z.m_skyFloor+ruin.h+1,RaceOwl,"Pale Watcher",false);
    }
    const auto s=wollay::caveSite(w,z);
    if(!s.valid) return;
    z.m_deepFloor=s.floorZ; z.m_deepLane=s.blastY+56;
    const int v=z.m_deepLane-z.m_position[1]*256;
    const int races[]={RaceBarkBeetle,RaceRockling,RaceFrog,RaceGolem};
    const char *names[]={"Spore Beetle","Facet Rockling","Blue Lake Frog","Foundry Warden"};
    for(int i=0;i<4;++i) {
        const int u=rooms[i],h=tunnelFloor(s.floorZ,u);
        // The old golem stood inside the raised crank platform. Leave all
        // four guards in their original slots, on the open side of the aisle.
        actor(z,u,v+(i==Machine?-2:1),h+1,races[i],names[i],true);
        z.m_spawns.back()->level=wollay::encounterLevel(w.m_generationSeed,z.m_position[0]*256+u,
            z.m_deepLane,unsigned(i),w.m_compactSettlements,w.m_livingGeography);
    }
    gather(z,rooms[Fungi],v+3,tunnelFloor(s.floorZ,rooms[Fungi])+1,MaterialItemShimmerMushroom);
    gather(z,rooms[Crystal],v-4,tunnelFloor(s.floorZ,rooms[Crystal])+1,MaterialItemCrystal);
    gather(z,rooms[Lake],v+9,tunnelFloor(s.floorZ,rooms[Lake])-5,MaterialItemWaterFlask);
    gather(z,rooms[Machine],v-4,tunnelFloor(s.floorZ,rooms[Machine])+1,MaterialItemNugget);
}

IslandAir airAt(World &w,const Creature &c) {
    const auto &p=c.m_entityData.position;
    const int x=int(p[0]),y=int(p[1]);
    auto *z=w.zone(x/256,y/256);
    IslandAir air;
    if(!z || !z->m_skyFloor)return air;
    const int u=x%256,v=y%256,h=int(p[2])-z->m_skyFloor;
    const int active=thermal(u,v,h);
    if(active>=0) {
        const auto &s=islands[active];
        air.lift=48.f;
        // Patch 723: the Great Vent throws a glider up to the first island, about 24 blocks a second.
        if(active==0 && stairWorld(w)) {air.lift=120.f;air.ceiling=24.f;}
        air.steady=w.m_livingGeography;
        air.toCenterX=float(Fixed(x-u+s.u-s.r-5)+.5f-p[0]);
        air.toCenterY=float(Fixed(y-v+s.v)+.5f-p[1]);
    }
    if(!w.m_livingGeography)return air;
    // 2.2.9: the air rising beneath the sky stair holds a fall from any of its stones.
    const auto &steps=z->m_skySteps;
    for(size_t k=0;k+2<steps.size();k+=3)
        if(std::abs(x-steps[k])<=3 && std::abs(y-steps[k+1])<=3 && int(p[2])<steps[k+2]) {air.lee=true;break;}
    for(int i=0;i<5;++i) {
        const auto &s=islands[i];
        if(int(p[2])<z->m_fields[u+v*256].m_groundZ-1 || h>s.h+10)continue;
        const int vent=s.u-s.r-5;
        // The first meadow also catches the downwind side of a missed ascent.
        if(u>=vent-11 && u<=s.u+4 && std::abs(v-s.v)<=15)air.lee=true;
        if(i>0) {
            const auto b=bankFrom(i-1);
            if(u>=b.firstX-4 && u<=b.lastX+9 &&
               std::abs(v-bankAxis(b,std::clamp(u,b.firstX,b.lastX)))<=11)air.lee=true;
        }
    }
    // 2.2.40: the upper reaches' draft columns lift a glider to the next island, and hold any fall inside them.
    for(const auto &d:drafts) {
        const int dx=u-d.u,dy=v-d.v;
        if(dx*dx+dy*dy>DraftRadius*DraftRadius || h<d.from || h>d.to || !reachesStand(w,*z)) continue;
        air.lee=true;
        if(air.lift<46.f) {
            air.lift=46.f; air.steady=true;
            air.toCenterX=float(Fixed(x-u+d.u)+.5f-p[0]);
            air.toCenterY=float(Fixed(y-v+d.v)+.5f-p[1]);
        }
        break;
    }
    // Patch 723 (the player: "keep the updraft, just only have it on the outsides of the floating islands, so I'm
    // not floating around when I'm standing on or jumping above them, just outside of them"): the air only
    // holds a fall in the open. Over any part of the cluster (an island, a bank, a shoulder isle), or within
    // five blocks of whatever is underfoot, a fall is an ordinary fall and hurts like one.
    if(air.lee) {
        const auto &f=z->m_fields[u+v*256];
        int under=-100000;
        for(int k=(std::min)(int(p[2])-1,f.m_baseZ+f.m_size-1);k>=f.m_baseZ;--k)
            if(w.getBlock(x,y,k,z).isSolid()) {under=k;break;}
        if(under>=z->m_skyFloor-16 || float(p[2])-float(under+1)<5.f) air.lee=false;
    }
    return air;
}

float lift(World &w,const Creature &c) { return airAt(w,c).lift; }

bool skullVent(World &w,Zone &z,plasma::Vector<3,Fixed> &opening) {
    if(!reachesStand(w,z))return false;
    const auto &r=reaches[WhaleRest];
    const int x=worldX(z,r.u+8),y=worldY(z,spineV(r.v,8)),floor=reachFloor(z,WhaleRest);
    for(const auto &edge:{std::pair<int,int>{-1,0},{1,0},{0,-1},{0,1}}) {
        const auto &b=w.getBlock(x+edge.first,y+edge.second,floor+5,&z);
        if(b.blockType()!=BlockBuilding || (b.color!=ReachBone && b.color!=ReachBoneShade))return false;
    }
    for(int h=2;h<=8;++h)if(w.getBlock(x,y,floor+h,&z).blockType()!=BlockAir)return false;
    opening={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(floor+5)+.65f};return true;
}
bool skullSigh(unsigned seed,int zx,int zy,unsigned clock,int elapsed) {
    constexpr unsigned period=65536u;
    if(elapsed<=0 || elapsed>2000)return false;
    const auto offset=9000u+wollay::landHash(seed^(clock/period),zx,zy)%26000u;
    const unsigned phase=clock%period;
    return phase>=offset && phase-offset<unsigned(elapsed);
}
void atmosphere(World &w,const Creature &c,int elapsed,ServerUpdates &out) {
    const auto &p=c.m_entityData.position;
    const int x=int(p[0]),y=int(p[1]),h=int(p[2]),u=x%256,v=y%256;
    Zone *z=w.zone(x/256,y/256);
    if(!z) return;
    if(z->m_skyFloor && w.m_clock/260!=(w.m_clock-elapsed)/260) {
        for(const auto &s:islands) {
            const int cx=s.u-s.r-5;
            if((u-cx)*(u-cx)+(v-s.v)*(v-s.v)>45*45 || h>z->m_skyFloor+s.h+22) continue;
            unsigned k=wollay::landHash(w.m_clock/260,s.u,s.v);
            ServerUpdates::ParticlePacket wind;
            wind.position={Fixed(x-u+cx+int(k%11)-5),Fixed(y-v+s.v+int((k>>5)%11)-5),Fixed(h+2+int((k>>12)%7))};
            if(w.m_livingGeography) {
                const int drift=int((k>>10)%7)-3;
                wind.position[0]=Fixed(x-u+cx+drift)+.5f;
                wind.position[1]=Fixed(y-v+s.v+int((k>>15)%7)-3)+.5f;
                wind.position[2]=Fixed((std::min)(z->m_skyFloor+s.h+8,h+2+int((k>>19)%9)));
            }
            wind.acceleration={.7f,.6f,5.6f}; wind.type=ParticleLeaf; wind.size=.10f;
            wind.spread=.29f; wind.count=3; wind.color={.69f,.77f,.56f,.75f};
            out.particles.push_back(wind);
            // Patch 723: the Great Vent blows hard enough to see from across the meadow: dust and leaves
            // thrown up off the grating and carried the whole height of the column.
            if(&s==&islands[0] && stairWorld(w)) {
                const int bed=ventBed(w,*z);
                if(bed>-100000) for(int n=0;n<4;++n) {
                    const unsigned g=wollay::landHash(k+unsigned(n)*0x9e37u,s.v,s.u);
                    ServerUpdates::ParticlePacket gust;
                    const int rise=n==0?1:1+int(g%unsigned((std::max)(2,z->m_skyFloor+s.h+6-bed)));
                    gust.position={Fixed(x-u+cx+int((g>>4)%9)-4)+.5f,Fixed(y-v+s.v+int((g>>9)%9)-4)+.5f,Fixed(bed+rise)};
                    gust.acceleration={.3f,.2f,n==0?16.f:12.f};gust.type=ParticleLeaf;gust.size=n==0?.16f:.12f;
                    gust.spread=n==0?2.6f:1.4f;gust.count=n==0?7:3;
                    gust.color=n%2?plasma::Vector<4,float>{.93f,.94f,.88f,.7f}:plasma::Vector<4,float>{.69f,.77f,.56f,.8f};
                    out.particles.push_back(gust);
                }
            }
        }
        // 2.2.9: the same rising air shows under a few of the stair's stones near the walker.
        const auto &steps=z->m_skySteps;
        const unsigned k=wollay::landHash(w.m_clock/260,x/8,y/8);
        for(size_t n=0,shown=0;n+2<steps.size() && shown<2;n+=3) {
            const int dx=steps[n]-x,dy=steps[n+1]-y,dz=steps[n+2]-h;
            if(dx*dx+dy*dy>40*40 || std::abs(dz)>24 || (k+unsigned(n))%5) continue;
            ServerUpdates::ParticlePacket lift;
            lift.position={Fixed(steps[n])+.5f,Fixed(steps[n+1])+.5f,Fixed(steps[n+2]-3)};
            lift.acceleration={.2f,.2f,4.8f};lift.type=ParticleLeaf;lift.size=.09f;
            lift.spread=.6f;lift.count=2;lift.color={.69f,.77f,.56f,.7f};
            out.particles.push_back(lift);++shown;
        }
        // 2.2.40: pale down rises through each draft column of the upper reaches near the traveler.
        if(reachesStand(w,*z)) for(int n=0;n<3;++n) {
            const auto &d=drafts[n];
            const int cx=x-u+d.u,cy=y-v+d.v;
            if((x-cx)*(x-cx)+(y-cy)*(y-cy)>72*72) continue;
            const unsigned k=wollay::landHash(w.m_clock/260+n*7,d.u,d.v);
            const int low=z->m_skyFloor+d.from+18,high=z->m_skyFloor+d.to;
            const int at=std::clamp(h-6+int(k%17),low,high);
            ServerUpdates::ParticlePacket down;
            down.position={Fixed(cx+int((k>>5)%7)-3)+.5f,Fixed(cy+int((k>>9)%7)-3)+.5f,Fixed(at)};
            down.acceleration={.15f,.1f,6.4f};down.type=ParticleLeaf;down.size=.085f;
            down.spread=.8f;down.count=2;down.color={.93f,.92f,.84f,.72f};
            out.particles.push_back(down);
        }
    }
    // 2.2.40: now and then the wind breathes through the whale's ribs, low and long, and a little mist
    // lifts from the skull's blowhole (irregular, only while the traveler is on the Whale's Rest).
    if(z->m_skyFloor) {
        const auto &r=reaches[WhaleRest];
        const int floor=z->m_skyFloor+r.h;
        const bool among=(u-r.u)*(u-r.u)+(v-r.v)*(v-r.v)<=(r.r+6)*(r.r+6) && h>=floor-4 && h<=floor+24;
        const unsigned now=static_cast<unsigned>(w.m_clock);
        plasma::Vector<3,Fixed> vent;
        const auto ear=p+plasma::Vector<3,Fixed>(0,0,Fixed(.35f*c.m_entityData.appearance.size[2]));
        if(among && skullSigh(w.m_generationSeed,z->m_position[0],z->m_position[1],now,elapsed) &&
           skullVent(w,*z,vent) && w.interactionLine(vent,ear,32.f)) {
            ServerUpdates::SoundPacket sigh;
            sigh.position=plasma::Vector<3,float>(vent);
            sigh.sound=legends::DragonExhale;sigh.pitch=.36f;sigh.volume=.15f;
            out.sounds.push_back(sigh);
            ServerUpdates::ParticlePacket mist;
            mist.position=vent;
            mist.type=ParticleGlow;mist.count=7;mist.spread=.7f;mist.size=.38f;
            mist.color={.86f,.90f,.95f,.24f};mist.acceleration={0.f,0.f,1.5f};
            out.particles.push_back(mist);
        }
    }
    if(!z->m_deepLane)return;
    const int b=roomAt(u);
    if(b<0 || std::abs(y-z->m_deepLane)>roomWidth(u) ||
       std::abs(h-tunnelFloor(z->m_deepFloor,u))>15) {
        z->m_listeningChamber=-1;
        return;
    }
    if(w.m_livingGeography) {
        struct RoomVoice { int x,y,z,period;float gain,range; };
        static constexpr RoomVoice voices[]={
            {4,8,3,15400,.32f,27.f},    // Water drops under the overhanging gill.
            {1,-11,7,18400,.255f,31.f}, // Air beside the tapering shoulder of the tallest local facet.
            {-3,11,1,13400,.31f,29.f},  // A ripple on the surface beside the limestone bank.
            {1,5,7,17100,.275f,27.f}};  // A drip on the near cheek of the stationary bearing.
        const auto &v=voices[b];
        const int sx=z->m_position[0]*256+rooms[b]+v.x,sy=z->m_deepLane+v.y;
        const int sz=tunnelFloor(z->m_deepFloor,rooms[b]+v.x)+v.z;
        const plasma::Vector<3,Fixed> from={Fixed(sx)+.5f,Fixed(sy)+.5f,Fixed(sz)+.25f};
        const auto ear=p+plasma::Vector<3,Fixed>(0,0,Fixed(.35f*c.m_entityData.appearance.size[2]));
        const auto toEar=plasma::Vector<3,float>(ear-from);
        const float distance=toEar.length();
        if(distance>=v.range) {z->m_listeningChamber=-1;return;}

        const unsigned now=static_cast<unsigned>(w.m_clock);
        const unsigned salt=wollay::landHash(unsigned(w.m_generationSeed),sx,sy);
        if(z->m_listeningChamber!=b) {
            z->m_listeningChamber=b;z->m_chamberEntered=now;
        }
        // Let a new arrival hear the room before walking out. Returning over
        // the same threshold still observes that chamber's own quiet interval.
        if(now-z->m_chamberEntered<1200u+salt%1100u)return;
        const unsigned delay=unsigned(v.period)+(salt>>8)%1900u;
        if(z->m_chamberHeard[b] && now-z->m_chamberHeardAt[b]<delay)return;
        if(b==Machine && z->m_pumpIndex>=0 && z->m_pumpIndex<int(z->m_objects.size())) {
            const auto &pump=z->m_objects[z->m_pumpIndex];
            if(pump.active==StaticObjectActive && pump.transitionTime<wollay::PumpRunMs)return;
        }
        const float t=std::clamp((distance-5.f)/(v.range-5.f),0.f,1.f);
        const float falloff=1.f-t*t*(3.f-2.f*t);
        // Only test a pending sound. A pillar softens it without silencing a
        // real cave around a corner. The regular mixer still places it by ear.
        const bool blocked=distance>1.f && w.rayLength(from,toEar*(1.f/distance),distance,false,false)<distance-.65f;
        ServerUpdates::SoundPacket cue{};
        cue.position=plasma::Vector<3,float>(from);cue.sound=FirstNaturalVoice+b;
        cue.volume=v.gain*falloff*(blocked?.48f:1.f);
        cue.pitch=.975f+.025f*float(((now/1000u)^salt)%3u);
        z->m_chamberHeard[b]=true;z->m_chamberHeardAt[b]=now;
        out.sounds.push_back(cue);
        return;
    }
    if(w.m_clock/13000==(w.m_clock-elapsed)/13000)return;
    const int sounds[]={SoundStepWater2,SoundMagic02,SoundWaterSplash01,SoundCraft};
    const float pitch[]={.65f,1.65f,.75f,.6f};
    ServerUpdates::SoundPacket sound;
    sound.position=plasma::Vector<3,float>(p+plasma::Vector<3,Fixed>(3,2,1));
    sound.sound=sounds[b]; sound.volume=.14f; sound.pitch=pitch[b]; out.sounds.push_back(sound);
}
} }

