#include "cube/WollayCaves.h"
#include "cube/ChamberBanks.h"
#include "cube/Reservoir.h"
#include "cube/CinderCrossing.h"
#include "cube/CavernRelief.h"
#include "cube/WollayHeights.h"
#include "cube/WollayDifficulty.h"
#include "cube/ServerUpdates.h"
#include "cube/TravelerIdentity.h"
#include "cube/WorldBlocks.h"
#include "cube/Spawn.h"
#include "cube/House.h"
#include "cube/RaceIds.h"
#include "cube/ItemIds.h"
#include "cube/OreBlocks.h"
#include <algorithm>
#include <map>

namespace cube {
namespace wollay {
namespace {
using Color = plasma::Vector<3, unsigned char>;
const unsigned char inside = 1 << BlockFlagInterior;
const Block dry(Color(42,44,52), BlockAir | inside);
const Block roof(Color(71,66,78), BlockRock | inside);
const Block bridge(Color(113,107,111), BlockBuilding | inside);
const Block lantern(Color(90,182,228), 13 | inside);
const Block pool(Color(45,97,173), BlockWater | inside);

Block stone(int x, int y, int z)
{
    int vein = int(landHash(271u, x / 3 + z / 2, y / 3) % 14);
    return Block(Color(73 + vein,72 + vein,82 + vein), BlockRock | inside);
}

// Expand the formerly implicit bedrock once for the whole column. Interior
// air below sea level is a first-class cave cell, even under an ocean tile.
struct Column {
    Field &f;
    int x, y;
    Column(Zone &zone, int bx, int by, int low, int high)
        : f(zone.m_fields[(by & 255) * 256 + (bx & 255)]), x(bx), y(by)
    {
        int oldBase = f.m_baseZ;
        int newBase = (std::min)(low, oldBase);
        int newTop = (std::max)(high + 1, oldBase + f.m_size);
        if (newBase != oldBase || newTop - newBase != f.m_size) {
            f.resize(newTop - newBase, oldBase - newBase);
            for (int z = newBase; z < oldBase; ++z) at(z) = stone(x,y,z);
        }
    }
    Block &at(int z) { return f.m_blocks[z - f.m_baseZ]; }
};

void room(Zone &zone, int wx, int wy, int floor, int height, bool edge)
{
    Column col(zone, wx, wy, floor, floor + height + 1);
    col.at(floor) = stone(wx,wy,floor);
    for (int z = 1; z <= height; ++z)
        col.at(floor+z) = edge ? stone(wx,wy,floor+z) : dry;
    col.at(floor + height + 1) = roof;
    if (edge && ((wx + wy) & 15) == 0) col.at(floor + 3) = lantern;
}

// Map the four sides of a square shaft to a continuous 32-step stair. Each
// tread is three voxels wide and each revolution leaves room for a character.
int stairPhase(int dx, int dy)
{
    int r = (std::max)(abs(dx),abs(dy));
    if (!r) return 0;
    int along = dy == -r ? dx+r : dx == r ? 3*r+dy : dy == r ? 5*r-dx : 7*r-dy;
    return along * 32 / (8*r);
}

enum Mouth { Sealed, HollowTree, Junction };
void shaft(Zone &zone, int cx, int cy, int floor, int top, Mouth mouth,bool living=false)
{
    for (int dy=-6; dy<=6; ++dy) for (int dx=-6; dx<=6; ++dx) {
        int r = (std::max)(abs(dx),abs(dy));
        if (r > 5 && mouth != HollowTree) continue;
        int x=cx+dx, y=cy+dy;
        Field &f=zone.m_fields[(y & 255)*256+(x & 255)];
        int highest = top;
        if (mouth != Junction && r<=5) highest=(std::max)(top+4, f.m_baseZ+f.m_size-1);
        if (mouth == HollowTree) highest=(std::max)(highest,top+15);
        Column col(zone,x,y,floor,highest);
        if (r <= 5) {
            col.at(floor)=stone(x,y,floor);
            for (int z=floor+1;z<=top;++z) col.at(z)=dry;
            const bool broad=living && mouth==HollowTree;
            if(broad && r<3) {
                for(int z=floor+1;z<=top;++z)col.at(z)=stone(x,y,z);
                if((dx==0 && std::abs(dy)==2) || (dy==0 && std::abs(dx)==2)) {
                    const int stop=dy==2?14:dx==2?2:dy==-2?6:10;
                    for(int h=top+1-stop;h>floor+1;h-=16)
                        col.at(h)=Block(Color(135,156,103),13|inside);
                }
            }
            if (r >= 3) {
                // Start at the south door. Project onto a common square flight, two
                // blocks per rise, with level corner landings and no open centre.
                const int run=dy==r?dx+r:dx==r?3*r-dy:dy==-r?5*r-dx:7*r+dy;
                const int phase=broad?((run*4/r+24)%32)/2:stairPhase(dx,dy);
                // Join the entrance bridge (x through +2) to the first turn.
                // The underlying return flight stays a full turn below it.
                if(broad && dy==r && dx>=3 && top>floor)col.at(top-1)=bridge;
                for (int z=top-1-phase; z>floor; z-=broad?16:32) {
                    col.at(z)=bridge;
                    if(living && mouth==HollowTree && z>=top-15) {
                        const int depth=top-z;
                        col.at(z)=Block(Color(151-depth*2,117-depth,72-depth),BlockTree|inside);
                        if(r==5 && (depth==5 || depth==12))
                            col.at(z)=Block(Color(115,157,135),13|inside);
                    }
                }
            }
            if (mouth != Junction) {
                for(int z=top+1;z<=highest;++z) col.at(z)=dry;
                if (mouth==Sealed) {
                    unsigned int tint=landHash(19,x,y)%12;
                    col.at(top)=Block(Color(143+tint,108+tint,61),BlockGround | (1<<BlockFlagDestructible));
                }
            }
        }
        if (mouth==HollowTree) {
            const Block bark(Color(85+((dx-dy)&7),59,38),BlockTree);
            if (r>=5 && !(dy>0 && abs(dx)<=2)) {
                // The stair fits the protected inner square. At its rim the old
                // trunk loses bark in slabs instead of running up as four walls.
                if(living && r==6 && std::abs(dx)+std::abs(dy)>=10)continue;
                for(int z=top;z<=top+10;++z) {
                    const bool lichen=living && z<top+6 && (std::abs(dx*3+dy*5+(z-top)/3)%11)<2;
                    col.at(z)=lichen?Block(Color(98,107,69),BlockTree):bark;
                }
            }
            if (r>=3 && r<=5 && dy>0 && abs(dx)<=2) col.at(top)=bridge;
            if(living && r>=3 && r<=5 && dy>0 && dx==-2)col.at(top+1)=bark;
            if (r<=5) for(int z=top+9;z<=top+14;++z) col.at(z)=bark;
        }
    }
    if (mouth!=HollowTree) return;
    if(living) {
        // The eastern bough is storm-broken. Two live branches turn and split
        // at different heights. Light enters between their separate crowns.
        const int limbs[][4]={{-1,-1,7,0},{1,-1,5,2},{-1,1,6,1}};
        for(const auto &b:limbs) {
            for(int k=0;k<b[2];++k) {
                const int bx=cx+b[0]*(4+k),by=cy+b[1]*(4+(k+b[3])/2);
                const int bz=top+7+k;
                for(int w=-1;w<=1;++w) {
                    Column col(zone,bx,by+w,bz,bz+2);
                    for(int az=0;az<=2;++az)
                        col.at(bz+az)=Block(az==2?Color(122,96,59):Color(92,70,45),BlockTree);
                }
            }
        }
        for(int j=-16;j<=15;++j)for(int i=-16;i<=15;++i) {
            const int west=95-(i+6)*(i+6)-(j-4)*(j-4);
            const int high=90-(i-1)*(i-1)-(j+5)*(j+5);
            const int east=53-(i-8)*(i-8)-(j+2)*(j+2);
            const int lobe=(std::max)({west,high,east});
            if(lobe<=0 || (j>=-1 && j<=9 && i>=-2 && i<=1+(j+1)/4))continue;
            const int crest=top+16+lobe/19+(high==lobe?2:0);
            Column crown(zone,cx+i,cy+j,crest-3,crest);
            const int grain=landHash(479u,(cx+i)/3,(cy+j)/3)%7;
            for(int h=crest-3;h<=crest;++h) {
                int shade=(h-crest+3)*6+grain;
                crown.at(h)=Block(Color(53+shade,92+shade,56+shade/2),BlockLeaves);
            }
        }
        return;
    }
    for(int dy=-12;dy<=12;++dy) for(int dx=-12;dx<=12;++dx) {
        int d=dx*dx+dy*dy;
        if (d>160) continue;
        int h=top+15+(160-d)/28;
        Column col(zone,cx+dx,cy+dy,h-3,h);
        for(int z=h-3;z<=h;++z)
            col.at(z)=Block(Color(45+(z-h+3)*7,95+(z-h+3)*8,49),BlockLeaves);
    }
}

// Heights meet exactly at a zone boundary because both halves sample the same
// centre and edge coordinates. The interior remains dry under sea crossings.
int trunkLevel(World &world, int x, int y)
{
    return int(world.terrainHeight(x,y,nullptr))-43;
}
void trunk(World &world, Zone &zone, bool east, int center)
{
    const int ox=zone.m_position[0]*256, oy=zone.m_position[1]*256;
    int first=trunkLevel(world,ox+(east?0:128),oy+(east?128:0));
    int last=trunkLevel(world,ox+(east?256:128),oy+(east?128:256));
    for (int i=0;i<256;++i) {
        int z = i<128 ? first+(center-first)*i/128 : center+(last-center)*(i-128)/128;
        for(int j=-4;j<=4;++j) {
            int x=ox+(east?i:128+j), y=oy+(east?128+j:i);
            bool wall=abs(j)==4;
            // Leave the perpendicular passage open through the crossing.
            if (abs(i-128)<=3 && (east ? northSouthGallery(world.m_generationSeed,zone.m_position[0]) :
                                          eastWestGallery(world.m_generationSeed,zone.m_position[1]))) wall=false;
            room(zone,x,y,z,6,wall);
        }
    }
}


void deepChambers(Zone &zone,const CaveSite &site,bool reclaimed)
{
    using namespace heights;
    const int ox=zone.m_position[0]*256, cy=site.blastY+56;
    // This descending turn branches off the existing lower gallery, beyond the lava crossing.
    for(int dx=-3;dx<=3;++dx) for(int d=0;d<=56;++d)
        room(zone,ox+212+dx,site.blastY+d,shaftFloor(site.floorZ,d),6,false);
    for(int u=50;u<=215;++u) {
        const int biome=roomAt(u), width=roomWidth(u), level=tunnelFloor(site.floorZ,u);
        for(int v=-width;v<=width;++v) {
            const int x=ox+u, y=cy+v, a=abs(v);
            const int dome=biome<0?6:biome==Machine?12:8+(width-a)/2;
            const bool lake=biome==Lake && a>=3;
            const int lakeBed=lake && reclaimed?chamber_banks::shore(u-rooms[Lake],v,width):(std::min)(9,a-2);
            const int bottom=level-(lake?lakeBed:0);
            Column col(zone,x,y,bottom,level+dome+1);
            col.at(bottom)=biome==Machine?bridge:stone(x,y,bottom);
            for(int h=bottom+1;h<=level+dome;++h)
                col.at(h)=lake && h<=level ? pool : dry;
            col.at(level+dome+1)=roof;
            if(reclaimed && biome==Crystal) {
                const int dx=u-rooms[Crystal],dist=std::abs(v-chamber_banks::fault(dx));
                if(dist<=1)col.at(level)=Block(dist?Color(88,98,132):Color(111,131,162),BlockRock|inside);
                for(int h=1;h<=dome;++h) {
                    const int shade=chamber_banks::facet(dx,v,h);
                    if(shade) {
                        const Color colors[]={{0,0,0},{72,81,126},{86,109,162},{119,139,180},{145,177,211}};
                        col.at(level+h)=Block(colors[shade],(shade==4?13:BlockRock)|inside);
                    } else if(chamber_banks::upperSeep(dx,v,width,h))
                        col.at(level+h)=Block(Color(106,128,162),((h+dx)%7==0?13:BlockRock)|inside);
                }
                continue;
            }
            if(reclaimed && lake && std::abs(v)>=width-5) {
                const int dx=u-rooms[Lake],bank=v<0?-1:1;
                if(lakeBed<=1) {
                    col.at(bottom)=Block(Color(89,107+std::abs(dx)%9,108),BlockRock|inside);
                    if(a==width-1 && (dx==bank*8 || dx==bank*8+1)) {
                        col.at(bottom+1)=Block(Color(75,105,98),BlockTree|inside);
                        col.at(bottom+2)=Block(Color(104,152,137),13|inside);
                    }
                }
            }
            if(a<3 || biome<0) continue;
            int dx=u-rooms[biome];
            if(biome==Fungi) {
                // A whole mushroom owns one ground datum. A grid boundary or
                // one step in the gallery can no longer detach its gills.
                // The living cave grows an uneven wood of tall and squat caps
                // on both banks; the aisle, the beetle's bed and the gill over
                // the dripping pool keep their places.
                struct Cap {int du,dv,stalk,rad;};
                static constexpr Cap wood[]={{-11,-7,5,4},{-4,-13,6,5},{5,-9,8,4},{10,-6,6,3},{0,-17,4,3},
                    {-8,9,7,4},{4,8,4,3},{9,13,4,3},{-1,15,5,4},{-12,5,6,3}};
                const int caps=reclaimed?int(sizeof(wood)/sizeof(*wood)):3;
                for(int i=0;i<caps;++i) {
                    int stemU=rooms[Fungi]+(i-1)*9;
                    int stemV=(v<0?-1:1)*(8+(i==1?3:0));
                    int stalk=3+(i+(v>0?1:0))%3,rad=i==1?3:2;
                    if(reclaimed){stemU=rooms[Fungi]+wood[i].du;stemV=wood[i].dv;stalk=wood[i].stalk;rad=wood[i].rad;}
                    int sx=u-stemU,sy=v-stemV,r=sx*sx+sy*sy;
                    if(r>rad*rad || a<=(reclaimed?2:4))continue;
                    int shoulder=tunnelFloor(site.floorZ,stemU)+stalk;
                    int crown=shoulder+1;
                    for(int z=level+1;z<=std::min(level+dome,shoulder+3);++z) {
                        if(r<=(rad>=4?2:1) && z<=crown)col.at(z)=Block(Color(105,87,140),BlockTree|inside);
                        if(z==crown && r<=rad*rad)
                            col.at(z)=Block(r<=1?Color(170,165,174):Color(113,157,177),
                                ((sx==0 || sy==0)?13:BlockTree)|inside);
                        if(z==crown+1 && r<rad*rad)col.at(z)=Block(Color(96,152,177),BlockTree|inside);
                        if(z==crown+2 && r<=std::max(1,rad*rad/4))col.at(z)=Block(Color(126,173,184),BlockTree|inside);
                    }
                }
            } else if(biome==Crystal) {
                int facet=abs((dx+25)%10-5)+abs((a+2)%9-4);
                int peak=8-2*facet;
                for(int h=1;h<=peak;++h) col.at(level+h)=Block(Color(84+h*6,103+h*8,172+h*7),
                                                                    (h==peak?13:BlockRock)|inside);
            } else if(biome==Lake) {
                if(!reclaimed && a==width-1 && dx%8==0) col.at(level+2)=Block(Color(57,128,168),13|inside);
            } else {
                // Copper-bearing ribs, suspended axles and a toothed, open flywheel flank the aisle.
                if((u%9==0 && a>=width-2) || (u%9==0 && a>=4 && v>0)) {
                    for(int h=1;h<=11;++h)
                        if(a>=width-2 || h>=10) col.at(level+h)=Block(Color(132,93,55),BlockBuilding|inside);
                }
                int r=dx*dx+(a-8)*(a-8);
                if(!reclaimed && r>=22 && r<=38) col.at(level+4)=Block(Color(114,143,135),BlockBuilding|inside);
                if(!reclaimed && dx%5==0 && a==7)col.at(level+2)=Block(Color(183,106,49),13|inside);
                if(reclaimed && (dx==-8 || dx==6) && v==-4) {
                    col.at(level+1)=Block(Color(88,68,58),BlockBuilding|inside);
                    col.at(level+2)=Block(Color(110,82,60),BlockBuilding|inside);
                    col.at(level+3)=Block(Color(225,159,81),13|inside);
                    col.at(level+4)=Block(Color(99,78,59),BlockBuilding|inside);
                }
            }
        }
    }
}


void floodedBypass(Zone &z,const CaveSite &s,unsigned seed) {
    // The old miners' gallery is the southern rim. Follow the stream inland
    // from the foundry, pass around the island, and climb back into the fungal wood.
    const int ox=z.m_position[0]*256,cy=s.blastY+56;
    const int bend=int(caverns::hash(seed,z.m_position[0],z.m_position[1])%9)-4;
    for(int u=65;u<=198;++u) for(int y=0;y<=62;++y) {
        const int east=std::min(u-65,198-u);
        int center=std::min(37,east*2)+bend*caverns::wave(u,64)/16;
        const int bank=std::abs(y-center);
        int width=5+std::max(0,18-std::abs(u-130)/3);
        if(bank>width || y<heights::roomWidth(u)-1) continue;
        int wx=ox+u,wy=cy+y;
        int datum=heights::tunnelFloor(s.floorZ,u);
        int stoneIsle=std::abs(u-129)+std::abs(y-center);
        int lake=std::max(0,std::min({8,width-bank-4,(26-std::abs(u-129))/2,stoneIsle-4}));
        int height=12+(width-bank)/2;
        int highest=z.m_fields[(wy%256)*256+u].m_groundZ-5;
        height=std::min(height,highest-datum);
        if(height<6) continue;
        Column col(z,wx,wy,datum-lake-1,datum+height+1);
        col.at(datum-lake)=Block(lake?Color(68,92,101):Color(106,103,109),BlockRock|inside);
        for(int h=-lake+1;h<=height;++h) col.at(datum+h)=h<=0?pool:dry;
        col.at(datum+height+1)=roof;
        // Broken ribs of the pump aqueduct cross one bank, with a freely
        // walkable space beneath the arch and lights following the old line.
        if(u>103 && u<164 && bank>=width-4 && (u%13<=1 || y==center+width-2)) {
            for(int h=1;h<=std::min(8,height);++h)
                if(u%13<=1 || h>=7) col.at(datum+h)=h==7 && u%13<3?lantern:bridge;
        }
        if(u<104 && bank==width-2 && u%7==0) {
            for(int h=1;h<=5;++h) col.at(datum+h)=h==5?lantern:Block(Color(88,129,140),BlockRock|inside);
        }
    }
}
// Work outward from a supported natural surface. The old aqueduct seal,
 // the tree's southern door, both spiral collars and all spawn anchors remain open.
int outsideFloor(Zone &z,int x,int y,int datum) {
    auto &f=z.m_fields[(y&255)*256+(x&255)];
    const int lo=(std::max)(f.m_baseZ,datum-8);
    for(int h=(std::min)(datum+7,f.m_baseZ+f.m_size-1);h>=lo;--h) {
        auto &b=f.getBlock(h-f.m_baseZ);
        const int type=b.blockType();
        if(type==BlockAir || type==BlockWater)continue;
        if(type!=BlockGrass && type!=BlockGround && type!=BlockRock && type!=BlockSnow)return -1000000;
        return h;
    }
    return -1000000;
}

void caveClues(Zone &zone,const CaveSite &site) {
    for(int i=0;i<2;++i) {
        const bool tree=i==1;
        if(tree && !site.hasTree)continue;
        const int cx=tree?site.treeX:site.blastX,cy=tree?site.treeY:site.blastY;
        const int datum=tree?site.treeZ:site.blastZ;
        for(int step=7;step<=34;++step) {
            const int center=tree?2+(step-7)/4:-(step-7)/3;
            for(int edge=-3;edge<=3;++edge) {
                const int x=tree?cx+step:cx-step,y=cy+center+edge;
                const unsigned grain=landHash(3959u,x,y);
                const int ground=outsideFloor(zone,x,y,datum);
                if(ground<=-1000000)continue;
                const int span=step<17?2:1;
                if(std::abs(edge)>span || (grain%5u==0 && step>12))continue;
                Column col(zone,x,y,ground,ground+3);
                if(col.at(ground+1).blockType()!=BlockAir)continue;
                if(tree) {
                    // A broken windward root and oyster shelves lead around the
                    // trunk. The dry center of the approach stays at ground level.
                    if(step<19 && edge==-span)
                        col.at(ground+1)=Block(Color(85+grain%9,71,46),BlockTree);
                    if((step==14 || step==21 || step==29) && edge==span) {
                        col.at(ground+1)=Block(Color(114,98,99),BlockTree);
                        col.at(ground+2)=Block(Color(124,159,143),13);
                    }
                } else {
                    // Paired bore chips and streaks of copper-bearing spoil trail
                    // away from the destructible face; never mark the seal itself.
                    const bool copper=step%9<2 && edge==-span;
                    col.at(ground)=Block(copper?Color(130,132,103):Color(128+grain%15,109+grain%9,88),BlockRock);
                    if((step==9 || step==17 || step==26) && edge==span)
                        col.at(ground+1)=Block(Color(137,119,101),BlockRock);
                }
            }
        }
    }
}

#include "FoundryPump.inl"

void pumpWheel(Zone &z,const CaveSite &site,bool operational) {
    // Cast-iron rim and open spokes in a vertical plane. The spindle passes
    // through to a bearing on each cheek. The old swim lane and center path
    // pass south of the foundation; the nugget remains on the opposite bank.
    const int u=heights::rooms[heights::Machine],v=site.blastY+56;
    const int ox=z.m_position[0]*256,bed=heights::tunnelFloor(site.floorZ,u);
    if(operational) {
        z.m_pumpAxisY=v+9;z.m_pumpBed=bed;
        pumpGallery(z,PumpBay::from(z));
    }
    for(int x=-6;x<=6;++x)for(int y=4;y<=14;++y) {
        const int floor=heights::tunnelFloor(site.floorZ,u+x);
        Column col(z,ox+u+x,v+y,floor,bed+12);
        for(int k=1;k<=12;++k) {
            const int dz=k-6,r=x*x+dz*dz;
            // Older layouts without the excavated machine room retain their original casting.
            const bool rim=!operational && y==9 && r>=20 && r<=30;
            const bool spoke=!operational && y==9 && r<21 && (x==0 || dz==0 || std::abs(x)==std::abs(dz));
            const bool guard=operational && y==11 && r>=25 && r<=34;
            const bool bearing=(y==5 || y==13) && std::abs(x)<=1 && k<=6;
            const bool axle=x==0 && k==6;
            if(!guard && !rim && !spoke && !bearing && !axle)continue;
            if(bed+k<=floor)continue;
            col.at(bed+k)=Block(axle?Color(167,119,68):guard?Color(79,89,84):rim?Color(122,143,133):bearing?
                Color(100,93,86):Color(129,99,71),BlockBuilding|inside);
        }
    }
}

void resident(World &world, Zone &zone, int x, int y, int z, int race, unsigned roll)
{
    Spawn *spawn=new Spawn;
    spawn->race=race;
    spawn->hostilityType=HostilityEnemy;
    spawn->position=plasma::Vector<3,Fixed>(Fixed(x)+0.5f,Fixed(y)+0.5f,Fixed(z+1));
    spawn->level=encounterLevel(world.m_generationSeed,x,y,roll,world.m_compactSettlements,world.m_livingGeography);
    zone.m_spawns.push_back(spawn);
}
}

#include "PumpOperation.inl"
#include "GalleryStops.inl"

// The entrance is flush with the existing mine aisle. The bulging seam
// gives way to a vaulted pocket on its north side. No stair, water crossing
// or adjacent low gallery is filled in to make the relief.
void carveTideSeam(Zone &zone,const CaveSite &site)
{
    const int floor=site.floorZ;
    for(int dx=6;dx<=38;++dx) {
        const int distance=std::abs(dx-22);
        const int depth=distance<12 ? 13-std::max(0,distance-4) : 3;
        for(int dy=-depth-1;dy<=4;++dy) {
            const int x=site.blastX+dx,y=site.blastY+dy;
            const bool wall=dy==-depth-1 || dy==4;
            const int edge=std::min(depth+dy,3-dy);
            const int height=4+std::max(0,std::min(edge,3))+(distance<=8 && dy < -3);
            Column column(zone,x,y,floor,floor+height+1);
            const int salt=landHash(1127u,x/2,y/2)%7;
            auto band=[&](int h) {
                const int layer=(h+(dx+2)/7+(dy+15)/8)%7;
                Color c=layer<=1 ? Color(87,77,70) : layer==2 ? Color(139,123,93) :
                        layer==3 ? Color(119,116,99) : Color(77,85,88);
                for(int k=0;k<3;++k)c[k]+=salt;
                return Block(c,BlockRock|inside);
            };
            if(wall) {
                for(int h=1;h<=height+1;++h)
                    if(column.at(floor+h).isSolid()) column.at(floor+h)=band(h);
                continue;
            }
            if(column.at(floor).isSolid()) column.at(floor)=band(0);
            for(int h=1;h<=height;++h) column.at(floor+h)=dry;
            if(column.at(floor+height+1).isSolid())column.at(floor+height+1)=band(height+1);
            // Pale calcite nodules follow a single fracture at the margins.
            // Their broken rhythm leads to the shell without lining the aisle.
            if(dy < -4 && edge<=1 && (dx==12 || dx==17 || dx==26 || dx==31))
                column.at(floor+1)=Block(Color(164+salt,145+salt,99+salt),BlockRock|inside);
        }
    }
}

// Patch 725 (the player: "Spawn the wall ores in overworld caves too like the ones in the town dungeon."): ore
// seams in the walls of the galleries and chambers under the hills, the same ore voxels the town's floors
// carry (OreBlocks.h), so the pick, the bombs, the glints and the mineral book all answer to them as they do
// below a town (OreMining.h works on any ore voxel). Run after everything here is carved: wherever a cave's
// floor meets a wall of plain stone, the eight-block square it lies in may hold one seam (about one square
// in four), on the wall face its own hash picks. A seam is a ragged patch of the wall, up to five blocks
// along it and one to four over the floor, a block deeper behind its middle, with a few ore voxels in the
// floor at its foot. Mostly iron, then silver and gold, a gem in three of ten; sandstone in the savanna.
// Nothing but plain cave stone is replaced, and only inside this zone, so every peer lays the same seams
// from the seed; a broken voxel is an ordinary recorded block edit, as it is under a town.
void oreSeams(World &world, Zone &zone)
{
    if (!world.m_livingGeography || world.m_marketTerritories < 7) return;
    if (!eastWestGallery(world.m_generationSeed, zone.m_position[1]) &&
        !northSouthGallery(world.m_generationSeed, zone.m_position[0])) return;   // no cave under this zone
    const int ox = zone.m_position[0] * 256, oy = zone.m_position[1] * 256;
    const unsigned seed = unsigned(world.m_generationSeed) ^ 0x6f726573u;
    auto plain = [](const Block &b) {
        if (b.type != (BlockRock | inside)) return false;
        const int v = int(b.color[0]) - 73;
        return (v >= 0 && v < 14 && int(b.color[1]) == 72 + v && int(b.color[2]) == 82 + v) ||
               (b.color[0] == roof.color[0] && b.color[1] == roof.color[1] && b.color[2] == roof.color[2]);
    };
    // 1 the cave's own air, 2 plain stone (or the rock under an unopened column), 0 anything else.
    auto cell = [&](int lx, int ly, int z) -> int {
        if (lx < 0 || ly < 0 || lx > 255 || ly > 255) return 0;
        const Field &f = zone.m_fields[ly * 256 + lx];
        const int i = z - f.m_baseZ;
        if (i < 0) return 2;
        if (i >= f.m_size) return 0;
        const Block &b = f.m_blocks[i];
        if (b.type == dry.type && b.color[0] == dry.color[0] && b.color[1] == dry.color[1] && b.color[2] == dry.color[2]) return 1;
        return plain(b) ? 2 : 0;
    };
    struct Face { unsigned rank; int x, y, floor, dir; };
    std::map<int, Face> best;   // one face for each eight-block square
    static const int step[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    for (int ly = 3; ly <= 252; ++ly) for (int lx = 3; lx <= 252; ++lx) {
        const Field &f = zone.m_fields[ly * 256 + lx];
        for (int i = 0; i + 2 < f.m_size; ++i) {
            const int z = f.m_baseZ + i;
            if (cell(lx, ly, z) != 2 || cell(lx, ly, z + 1) != 1 || cell(lx, ly, z + 2) != 1) continue;
            for (int d = 0; d < 4; ++d) {
                const int nx = lx + step[d][0], ny = ly + step[d][1];
                if (cell(nx, ny, z + 1) != 2 || cell(nx, ny, z + 2) != 2 || cell(nx, ny, z + 3) != 2) continue;
                const unsigned rank = landHash(seed ^ unsigned(d * 0x9e37 + z * 131), ox + lx, oy + ly);
                const int key = (lx >> 3) | ((ly >> 3) << 8);
                auto it = best.find(key);
                if (it == best.end() || rank < it->second.rank) best[key] = Face{rank, lx, ly, z, d};
            }
        }
    }
    const auto land = landAt(world.m_generationSeed, ox + 128, oy + 128, world.m_compactSettlements, world.m_livingGeography);
    // Test harness only (NOVA_PLAYTEST_UI): NOVA_CAVE_LOG names a file that lists each seam laid.
    static const std::wstring log = [] {
        const wchar_t *ui = _wgetenv(L"NOVA_PLAYTEST_UI"), *v = _wgetenv(L"NOVA_CAVE_LOG");
        return ui && *ui && v ? std::wstring(v) : std::wstring();
    }();
    for (const auto &entry : best) {
        const Face &s = entry.second;
        const unsigned roll = landHash(seed ^ 0x51u, ox + (s.x >> 3), oy + (s.y >> 3));
        if (roll % 4u) continue;
        if (!log.empty()) {
            FILE *out = nullptr;
            if (!_wfopen_s(&out, log.c_str(), L"a") && out) {
                std::fprintf(out, "seam %d %d %d dir %d faces %d\n", ox + s.x, oy + s.y, s.floor, s.dir, int(best.size()));
                std::fclose(out);
            }
        }
        const unsigned pick = (roll >> 8) % 100u;
        int ore = ore_blocks::Iron;
        if (pick >= 70) ore = pick < 82 ? ore_blocks::Emerald : pick < 91 ? ore_blocks::Sapphire : pick < 97 ? ore_blocks::Ruby : ore_blocks::Diamond;
        else if (pick >= 58) ore = ore_blocks::Gold;
        else if (pick >= 38) ore = ore_blocks::Silver;
        else if (land.biome == Savanna && pick % 2u) ore = ore_blocks::Sandstone;
        const int dx = step[s.dir][0], dy = step[s.dir][1], tx = -dy, ty = dx;
        auto lay = [&](int lx, int ly, int z, int shade) {
            if (cell(lx, ly, z) != 2) return;
            Column col(zone, ox + lx, oy + ly, z, z);
            col.at(z) = ore_blocks::block(ore, shade);
        };
        for (int a = -2; a <= 2; ++a) for (int b = 1; b <= 2; ++b) for (int h = 1; h <= 4; ++h) {
            const int lx = s.x + dx * b + tx * a, ly = s.y + dy * b + ty * a, z = s.floor + h;
            const unsigned grain = landHash(seed ^ unsigned(h * 77 + b * 5), ox + lx, oy + ly);
            const bool core = std::abs(a) <= 1 && h <= 3 && b == 1;
            if (!core && (grain % 100u >= (b == 2 ? (std::abs(a) <= 1 && h <= 2 ? 70u : 0u) : 45u))) continue;
            lay(lx, ly, z, (grain >> 8) % 5u == 0 ? 2 : int((grain >> 12) % 2u));
        }
        // The foot of the seam: ore in the floor before it.
        for (int a = -1; a <= 1; ++a) for (int back = 0; back <= 1; ++back) {
            const int lx = s.x - dx * back + tx * a, ly = s.y - dy * back + ty * a;
            const unsigned grain = landHash(seed ^ 0xf007u, ox + lx, oy + ly);
            if (cell(lx, ly, s.floor + 1) != 1 || grain % 100u >= (back ? 30u : 60u)) continue;
            lay(lx, ly, s.floor, (grain >> 8) % 4u == 0 ? 2 : int((grain >> 12) % 2u));
        }
    }
}

void carveCaves(World &world, Zone &zone);
void generateCaves(World &world, Zone &zone)
{
    carveCaves(world, zone);
    oreSeams(world, zone);
}
void carveCaves(World &world, Zone &zone)
{
    int zx=zone.m_position[0], zy=zone.m_position[1], ox=zx*256, oy=zy*256;
    bool east=eastWestGallery(world.m_generationSeed,zy);
    bool north=northSouthGallery(world.m_generationSeed,zx);
    if (!east && !north) return;
    int deep=trunkLevel(world,ox+128,oy+128);
    if (east) trunk(world,zone,true,deep);
    if (north) trunk(world,zone,false,deep);
    CaveSite s=caveSite(world,zone);
    if (!s.valid) return;
    int gy=s.blastY, f=s.floorZ;
    for(int x=55;x<=219;++x) for(int y=s.treeY-6;y<=oy+135;++y) {
        int wx=ox+x, dy=abs(y-gy);
        bool lavaRoom=x>=162 && x<=201 && dy<=12;
        bool alcove=abs(wx-s.chamberX)<=11 && abs(y-s.chamberY)<=9;
        bool water=abs(x-89)<=6 && abs(y-gy-13)<=5;
        bool poolLink=abs(x-89)<=3 && y>=gy && y<=gy+13;
        bool chamberLink=abs(wx-s.chamberX)<=3 && y>=gy && y<=s.chamberY;
        bool treeLink=s.hasTree && abs(wx-s.treeX)<=3 && y>=s.treeY && y<=gy;
        bool deepLink=abs(x-128)<=3 && y>=gy && y<=oy+128;
        bool aisle=dy<=3;
        if (!(lavaRoom || alcove || water || poolLink || chamberLink || treeLink || deepLink || aisle)) continue;
        bool crossing=dy<=2 && (x<180 || x>182);
        // The crumbling springers project into opposite banks of the molten bed.
        // At each broken end a low piece of basalt gives a fallen climber a first foothold.
        auto tread=cinder_crossing::at(x,y-gy);
        const bool worked=world.m_livingGeography && lavaRoom;
        int floor=worked?f+tread.relative:lavaRoom && !crossing?f-5:water && !poolLink?f-2:f;
        int height=lavaRoom ? 10 : alcove ? 8 : 5;
        int bed=worked?f-5:floor;
        room(zone,wx,y,bed,f+height-bed,false);
        Column col(zone,wx,y,bed,f+height+1);
        if (lavaRoom) {
            const auto melt=Block(Color(252,70+landHash(72,wx,y)%70,7),13|inside);
            if(!worked)col.at(floor)=crossing?bridge:melt;
            else {
                col.at(bed)=melt;
                for(int h=bed;h<=floor;++h) {
                    if(tread.face==cinder_crossing::Melt)continue;
                    if(tread.face==cinder_crossing::Deck && !cinder_crossing::pier(x,y-gy,h-f))continue;
                    int patina=int(landHash(71,wx/3,y/2)%9);
                    bool lip=h==floor;
                    Color tint=tread.face==cinder_crossing::Deck ?
                        (lip?Color(129+patina,113+patina,99):Color(87,78,76)):
                        lip?Color(115+patina,106+patina,104+patina):Color(78,71,76);
                    col.at(h)=Block(tint,((tread.face==cinder_crossing::Deck)?BlockBuilding:BlockRock)|inside);
                }
                if((x==178 || x==184) && dy==2) {
                    // A broken strake and its dangling lashing remain fixed
                    // to the old outside beam, clear of the dry steps below.
                    col.at(f)=Block(Color(151,114,71),BlockTree|inside);
                    col.at(f-1)=Block(Color(104,83,58),BlockTree|inside);
                    col.at(f-2)=Block(Color(118,100,74),BlockTree|inside);
                }
            }
        } else if (floor<f) {
            col.at(f-1)=pool; col.at(f)=pool;
        }
        if ((x%14==0 && dy==3) || (alcove && abs(wx-s.chamberX)==10 && (y&3)==0)) {
            if(!world.m_livingGeography)col.at(f+height)=lantern;
            else {
                col.at(f+height+1)=Block(Color(94,92,101),BlockRock|inside);
                col.at(f+height)=Block(Color(93,111,126),BlockRock|inside);
                col.at(f+height-1)=Block(Color(109,154,161),13|inside);
            }
        }
    }
    shaft(zone,s.blastX,s.blastY,f,s.blastZ,Sealed);
    if(s.hasTree)shaft(zone,s.treeX,s.treeY,f,s.treeZ,HollowTree,world.m_livingGeography);
    shaft(zone,ox+128,oy+128,(std::min)(deep,f),(std::max)(deep,f),Junction);
    resident(world,zone,ox+79,gy,f,RaceBat,0);
    resident(world,zone,ox+149,gy,f,RaceSkeleton,10);
    resident(world,zone,ox+212,gy,f,RaceZombie,17);
    Zone::Object chest;
    chest.type=StaticObjectChest;
    chest.position=plasma::Vector<3,Fixed>(Fixed(ox+216)+0.5f,Fixed(gy)+0.5f,Fixed(f+1));
    chest.size=plasma::Vector<3,float>(3.f,2.f,2.f);
    chest.rotation=1; chest.active=StaticObjectStockedChest;
    chest.inventory.m_inventoryTabs.resize(5);
    chest.inventory.add(world.randomItem(encounterLevel(world.m_generationSeed,ox+216,gy,17,world.m_compactSettlements,world.m_livingGeography),ItemRarityBlue));
    zone.m_objects.push_back(chest);
    if(world.m_hasMarketWard)deepChambers(zone,s,world.m_livingGeography);
    if(world.m_livingGeography) {
        floodedBypass(zone,s,unsigned(world.m_generationSeed));
        pumpWheel(zone,s,world.m_hasMarketWard);
        caveClues(zone,s);
    }
}
}
}
