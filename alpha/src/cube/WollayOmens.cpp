#include "cube/StillwaterFerry.h"
#include "cube/SeaShips.h"
#include "cube/TravelerIdentity.h"
#include "cube/WollayOmens.h"
#include "cube/SpriteIds.h"
#include "Nova.h"
#include "cube/WollayOldVoices.h"
#include "cube/World.h"
#include "cube/Zone.h"
#include "cube/Spawn.h"
#include "cube/ServerUpdates.h"
#include "cube/RaceIds.h"
#include "cube/SoundIds.h"

namespace cube { namespace omen {
namespace {
using Color=plasma::Vector<3,unsigned char>;
using Point=plasma::Vector<3,Fixed>;
const Block air(Color(0,0,0),BlockAir);
const Block miststone(Color(140,192,196),BlockBuilding);
const Block basalt(Color(67,55,71),BlockRock);
int ground(Zone &zone,int x,int y)
{
    auto &f=zone.m_fields[(y%256)*256+(x%256)];
    for (int i=f.m_size-1;i>=0;i--) if (f.m_blocks[i].isSolid()) return f.m_baseZ+i;
    return -3000;
}
bool natural(int);
// A living grove can grow a solid canopy over an otherwise excellent stair.
// Follow a neighboring opening from the ground to the crown instead of
// carving away part of a tree or pushing a traveler into its branches.
int openWindLane(World &w,Zone &zone,int x,int y,int h)
{
    for(int lane:{6,-7,10,-11,14,-15,18,-19,22,-23}) {
        bool open=true;
        for(int dx=9;dx<=21 && open;++dx)for(int side=-2;side<=2;++side) {
            int bx=x+dx,by=y+lane+side;
            int top=ground(zone,bx,by);
            if(top<h-1 || top>h+5 || !natural(w.getBlock(bx,by,top,&zone).blockType()) ||
               w.getBlock(bx,by,top+1,&zone).blockType()!=BlockAir) {open=false;break;}
        }
        if(open)return lane;
    }
    return 0;
}
int passage(World &w,Zone &zone,int x,int y,int dx,int dy)
{
    const int zx=zone.m_position[0],zy=zone.m_position[1];
    auto local=[&](int bx,int by){return bx/256==zx && by/256==zy;};
    const int ax=x-3*dx,ay=y-3*dy;
    if(!local(ax,ay))return 0;
    const int bank=ground(zone,ax,ay);
    if(bank<0 || bank>3)return 0;
    for(int i=-3;i<=6;++i)for(int j=-1;j<=1;++j) {
        int bx=x+i*dx-j*dy,by=y+i*dy+j*dx;
        if(!local(bx,by) || ground(zone,bx,by)>2)return 0;
    }
    int length=0;
    // Inspect the complete swept hull, including its bow at the outer stop.
    for(int i=6;i<=72;++i) {
        for(int j=-5;j<=5;++j) {
            int bx=x+i*dx-j*dy,by=y+i*dy+j*dx;
            if(!local(bx,by) || w.getBlock(bx,by,0,&zone).blockType()!=BlockWater ||
               ground(zone,bx,by)>=0)return length;
        }
        length=(std::max)(0,i-27);
    }
    return length;
}
// Find soil and enough breathing space beneath a canopy, measured from the tree's
// roots. Rendering leaves as solid is correct, but a blossom must not spawn on the crown.
int orchardBed(World &w,Zone &zone,int x,int y,int rootHeight) {
    const Field &column=zone.m_fields[(x&255)+(y&255)*256];
    int top=(std::min)(rootHeight+5,column.m_baseZ+column.m_size-1);
    for(int h=top;h>=(std::max)(column.m_baseZ,rootHeight-6);--h) {
        const auto soil=w.getBlock(x,y,h,&zone);
        if(soil.isInterior() || (soil.blockType()!=BlockGrass && soil.blockType()!=BlockGround &&
            soil.blockType()!=BlockSnow && soil.blockType()!=BlockSand && soil.blockType()!=BlockRock))continue;
        bool open=true;
        for(int clear=1;clear<=3;++clear)open&=w.getBlock(x,y,h+clear,&zone).blockType()==BlockAir;
        if(open)return h+1;
    }
    return -1;
}
bool natural(int type) {
    return type==BlockGrass || type==BlockSand || type==BlockSnow || type==BlockRock || type==BlockGround;
}
void replace(World &w,Zone &z,int x,int y,int h,const Block &then)
{
    auto was=w.getBlock(x,y,h,&z);
    auto &feature=z.m_omen;
    // A deterministic stone high in the stair is replicated to late guests by
    // the ordinary cube snapshots. Its colour distinguishes it from a placed cube.
    if(feature.kind==Fracture && feature.windSign<0 && h>=feature.z+16 &&
       was.blockType()==BlockAir && then.blockType()==BlockRock)feature.windSign=int(feature.cells.size());
    z.m_omen.cells.push_back({x,y,h,was,then,false});
}
// The World Tree is an old giant of the woods: a flared five-block bole on
// spreading roots, a trunk that leans as it climbs, and eight great limbs
// each carrying a broad flattened crown. A blossom changes the exposed tip
// of an existing leaf instead of resting on bare air. Every voxel is a pure
// function of the site key, so host and guests grow the same tree.
void growOrchard(World &w,Zone &zone,int x,int y,int h,unsigned key)
{
    auto wood=[&](int u,int v,int height) {
        const unsigned ridge=wollay::landHash(key,u*17+height/5,v)%4;
        const Color bark[]={Color(88,66,52),Color(103,76,59),Color(120,91,68),Color(98,72,57)};
        w.setBlock(x+u,y+v,h+height,Block(bark[ridge],BlockTree),&zone);
    };
    // Bole: radius 2.3 at the foot, 1.6 by mid height, a single core near the top.
    // The trunk drifts one block east and one north as it climbs.
    constexpr int Top=26;
    for(int height=0;height<=Top;++height) {
        const int driftX=(height>=9)+(height>=19),driftY=-(height>=14);
        const int reach=height<=8?5:height<=17?2:1;
        for(int u=-2;u<=2;++u)for(int v=-2;v<=2;++v) {
            if(u*u+v*v>reach)continue;
            wood(u+driftX,v+driftY,height);
        }
    }
    // Buttress roots flare out over the ground in six directions.
    const int roots[][2]={{-1,0},{0,-1},{1,0},{0,1},{-1,1},{1,-1}};
    for(const auto &dir:roots)for(int reach=2;reach<=6;++reach) {
        const int u=dir[0]*reach,v=dir[1]*reach;
        const int foot=orchardBed(w,zone,x+u,y+v,h);
        if(foot<1 || foot>h+2 || foot<h-3)continue;
        for(int z=foot;z<=h+6-reach;++z)wood(u,v,z-h);
    }
    // Eight limbs leave the trunk between heights 15 and 24 and rise to their crowns.
    struct Crown { int x,y,base,top,reach; };
    constexpr Crown crowns[]={{-9,-3,15,22,5},{9,-2,16,24,5},{-4,8,17,23,4},{5,8,15,25,4},
                              {1,-9,18,26,5},{-7,5,20,28,4},{7,-7,19,27,4},{1,0,24,32,5}};
    for(const auto &c:crowns) {
        const int rise=c.top-c.base;
        for(int i=0;i<=rise;++i) {
            const int bx=(c.x*i)/rise+1,by=(c.y*i)/rise;
            wood(bx,by,c.base+i);
            if(i>0) {
                const int px=c.x*(i-1)/rise+1,py=c.y*(i-1)/rise;
                wood(bx,py,c.base+i-1);
                if(i<=rise/2) wood(px,py,c.base+i);
            }
        }
    }
    // Broad crowns, flattened to read as layered boughs from the ground.
    for(const auto &c:crowns)for(int u=-c.reach;u<=c.reach;++u)for(int v=-c.reach;v<=c.reach;++v) {
        const int across=u*u+v*v, radius=c.reach*c.reach;
        if(across>radius+1)continue;
        const int bx=x+c.x+1+u,by=y+c.y+v;
        const unsigned grain=wollay::landHash(key,bx,by);
        const int top=h+c.top+(across<=radius/2?1:0)+(across<=2?1:0);
        const int depth=across<radius/3?-3:across<radius*2/3?-2:-1;
        for(int dz=depth;dz<=0;++dz) {
            const int bz=top+dz;
            if(w.getBlock(bx,by,bz,&zone).blockType()!=BlockAir)continue;
            const int tone=grain%14;
            const Color leaf=dz<0?Color(51+tone,91+tone,66+tone):Color(73+tone,116+tone,78+tone);
            w.setBlock(bx,by,bz,Block(leaf,BlockLeaves),&zone);
        }
    }
    // Terminal pink and ivory clusters replace only the tips open to the sky.
    for(int u=-15;u<=15;++u)for(int v=-15;v<=14;++v) {
        const unsigned grain=wollay::landHash(key,x+u,y+v);
        if(grain%9>3)continue;
        for(int bz=h+35;bz>=h+12;--bz) {
            const auto block=w.getBlock(x+u,y+v,bz,&zone);
            if(block.blockType()==BlockAir)continue;
            if(block.blockType()==BlockLeaves) {
                const Color flower[]={Color(230,171,160),Color(239,200,178),Color(210,150,155)};
                replace(w,zone,x+u,y+v,bz,Block(flower[(grain/9)%3],BlockLeaves));
            }
            break;
        }
    }
}
void addActor(Zone &z,int x,int y,int h,int race,int role,int level,const char *name)
{
    auto *s=new Spawn;
    s->race=race;s->level=(std::max)(1,level);s->spawnRadius=85;
    s->hostilityType=(role==Pollen || role==TideQuartz)?HostilityAttackableObject:HostilityFriendlyNpc;
    s->position={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(h)};s->questZone={x,y,role};
    s->setName(name);z.m_spawns.push_back(s);
}
// Water and interior air accumulate different skylight on each peer.
bool tideWater(const Block &b) {
    return b.isInterior() && b.blockType()==BlockWater;
}
bool matches(const Block &a,const Block &b) {
    return a.type==b.type && (a.blockType()==BlockAir || tideWater(a) || a.color==b.color);
}
}
int shipSprite(unsigned char type)
{
    if(type==stillwater::hull) {
        static const int punt=nova::modelSlot("zz-nova-fieldcraft","zzzzzzzzzzzzzzzzzzzzzzz-stillwater-haul.cub",-1);
        return punt;
    }
    if(sea_ships::hull(type)) {
        // 2.2.12 sailing ships (SeaShips.h): -1 (no model) leaves the hull undrawn and unwalkable.
        static const int ships[3]={nova::modelSlot("zz-nova-fieldcraft",sea_ships::spec(0).model,-1),
            nova::modelSlot("zz-nova-fieldcraft",sea_ships::spec(1).model,-1),
            nova::modelSlot("zz-nova-fieldcraft",sea_ships::spec(2).model,-1)};
        return ships[sea_ships::kindOf(type)];
    }
    if(type!=SpectralHull)return SpriteAirship;
    static const int ferry=nova::modelSlot("zz-nova-fieldcraft","zzzzzzzzzzzzzzz-soundings-ferry.cub",-1);
    return ferry;
}
void seed(World &w,Zone &z,bool settled,int level)
{
    if (!w.m_hasMarketWard || settled || z.m_position[0]<0 || z.m_position[1]<0) return;
    int zx=z.m_position[0],zy=z.m_position[1];
    unsigned sector=wollay::landHash(w.m_generationSeed^0x736561u,zx/4,zy/4);
    if (sector%5!=0) return;
    Kind k=Kind(1+((sector>>8)%6));
    if (k!=Flowers && ((zx&3)!=int((sector>>14)&3) || (zy&3)!=int((sector>>16)&3))) return;
    unsigned key=wollay::landHash(sector,zx,zy);
    // A bridge can face either bank. Tidal chambers need an actual shallow
    // coast; search its sector more carefully than an inland flower clearing.
    const bool mappedCoast=w.m_marketTerritories>=2;
    const int probes=k==Phantom?184:(mappedCoast && (k==Hollow || k==Veil)?144:36);
    for (int probe=0;probe<probes;probe++) {
        unsigned r=wollay::landHash(key,probe,42);
        int x=zx*256+34+int(r%188),y=zy*256+34+int((r>>15)%188);
        int h=ground(z,x,y);
        if(h < -14 || h>1300)continue;
        const int groundType=w.getBlock(x,y,h,&z).blockType();
        const bool wetBed=(k==Phantom || (mappedCoast && k==Hollow)) && h<0 && (groundType==BlockWet || groundType==BlockSolid);
        if(!natural(groundType) && !wetBed)continue;
        if(k==Bloom && orchardBed(w,z,x,y+7,h)<1 && orchardBed(w,z,x+4,y+7,h)<1 &&
           orchardBed(w,z,x-4,y+7,h)<1 && orchardBed(w,z,x+6,y+3,h)<1)continue;
        if(mappedCoast && voices::occupiesProcession(wollay::crownPlan(w.m_generationSeed,true),x,y))continue;
        int sx=1,sy=0,span=16,rise=0;
        if (k==Hollow) {
            if(h>=0 || h<(mappedCoast?-6:-3) || w.getBlock(x,y,0,&z).blockType()!=BlockWater)continue;
            bool bank=ground(z,x+11,y)>=1 || ground(z,x-11,y)>=1;
            if(mappedCoast)bank=bank || ground(z,x,y+13)>=1 || ground(z,x,y-13)>=1;
            if(!bank)continue;
        } else if (k==Phantom) {
            if(std::abs(h)>2)continue;
            span=0;
            constexpr int directions[][2]={{1,0},{0,1},{-1,0},{0,-1}};
            for(const auto &d:directions) {
                int length=passage(w,z,x,y,d[0],d[1]);
                if(length>span){span=length;sx=d[0];sy=d[1];}
            }
            if(span<22)continue;
        } else if (h<=1) continue;
        if (k==Veil) {
            bool crossing=false;
            for(int dir=0;dir<(mappedCoast?4:1) && !crossing;++dir) {
                constexpr int X[]={1,0,-1,0},Y[]={0,1,0,-1};
                sx=X[dir];sy=Y[dir];
                for(int length:{16,12,20,24}) {
                    if(!mappedCoast && length!=16)continue;
                    int bx=x+sx*length,by=y+sy*length,bankHeight=ground(z,bx,by);
                    if(std::abs(bankHeight-h)>2 || ground(z,x+sx*(length/2),y+sy*(length/2))>h-3 ||
                       !natural(w.getBlock(bx,by,bankHeight,&z).blockType()) ||
                       (mappedCoast && voices::occupiesProcession(wollay::crownPlan(w.m_generationSeed,true),bx,by)))continue;
                    bool clear=true;
                    if(mappedCoast)for(int i=1;i<length && clear;++i)for(int v=-1;v<=1 && clear;++v) {
                        int deck=h+(bankHeight-h)*i/length;
                        for(int j=1;j<=4;++j)if(w.getBlock(x+i*sx-v*sy,y+i*sy+v*sx,deck+j,&z).isSolid()){clear=false;break;}
                    }
                    if(clear){span=length;rise=bankHeight-h;crossing=true;break;}
                }
            }
            if(!crossing)continue;
        }
        int windLane=k==Fracture?openWindLane(w,z,x,y,h):6;
        if(k==Fracture && !windLane)continue;
        Spot &f=z.m_omen;f.kind=k;f.x=x;f.y=y;f.z=h;f.windLane=windLane;
        if (k==Veil) {
            f.stepX=sx;f.stepY=sy;f.span=span;f.bankRise=rise;
            for(int u=1;u<span;++u)for(int v=-1;v<=1;++v) {
                int deck=h+rise*u/span,bx=x+u*sx-v*sy,by=y+u*sy+v*sx;
                if(!w.getBlock(bx,by,deck,&z).isSolid())replace(w,z,bx,by,deck,miststone);
            }
            addActor(z,x,y,h+1,RaceElfFemale,Spirit,level,"Veiled Traveler");
        } else if (k==Fracture) {
            // Keep the original twelve landing cores and their saved approach.
            // Broken edges, slate keels and lower toe holds grow into open sky.
            auto chip=[&](int bx,int by,int bz,const Color &tint) {
                if(w.getBlock(bx,by,bz,&z).blockType()==BlockAir)
                    replace(w,z,bx,by,bz,Block(tint,BlockRock));
            };
            for(int i=0;i<12;++i) {
                const int bx=x+i*2,by=y+(i/3)%3,bz=h+2+i*2;
                const unsigned seam=wollay::landHash(key,i,119);
                const int fleck=seam%12;
                const Color shoulder(108+fleck,125+fleck,143+fleck);
                const Color underside(76+fleck,84+fleck,105+fleck);
                for(int v=0;v<2;++v)for(int u=0;u<2;++u) {
                    const int grain=(u*5+v*7+fleck)%13;
                    replace(w,z,bx+u,by+v,bz,Block(Color(129+grain,143+grain,157+grain),BlockRock));
                }
                chip(bx+(seam&1),by,bz-1,underside);
                chip(bx+1,by+1,bz-1,underside);
                // The broken southern face has a continuous climbable edge.
                // Each one-block riser leaves its entire approach open above.
                for(int side=-3;side<=-2;++side) {
                    chip(bx,y+side,bz-1,shoulder);
                    chip(bx+1,y+side,bz,shoulder);
                }
                chip(bx,by-1,bz-1,shoulder);
                chip(bx+1,by-1,bz,shoulder);
                if(i%3==2)
                    for(int cross=-1;cross<by-y-1;++cross)chip(bx+1,y+cross,bz,shoulder);
                if(i%3!=1)chip(bx+(seam&1),by+2,bz,shoulder);
                if(i%3==2)chip(bx+1,by+1,bz-2,underside);
            }
            // Travelers climbing the fractured southern edge can coast onto
            // a broad final shelf. The broken rim leaves the lee side open.
            for(int dx=22;dx<=27;++dx)for(int dy=-3;dy<=2;++dy) {
                if((dx==27 && (dy==-3 || dy==2)) || (dx==22 && dy==2))continue;
                unsigned grain=wollay::landHash(key,dx,dy)%11;
                chip(x+dx,y+dy,h+24,Color(126+grain,142+grain,153+grain));
                if(dx==26 || (dx==24 && dy>=0))chip(x+dx,y+dy,h+23,Color(87,98,119));
                if(dx==27 && dy>=-2 && dy<=1)chip(x+dx,y+dy,h+25,Color(104,117,129));
            }
            chip(x+27,y,h+26,Color(153,155,139));
        } else if (k==Bloom) {
            growOrchard(w,z,x,y,h,key);
            // Keep the flower and both orchard hares reachable on the forest floor.
            // Place a small sloping sucker beside the bloom, below the flowering canopy.
            const int offsets[][2]={{0,7},{4,7},{-4,7},{6,3},{-6,3},{0,-6},{3,-5},{-4,-5},{4,1},{-3,0},{1,3},{2,0}};
            int plants=0,blossomX=x,blossomY=y,blossomZ=h+1;
            for(const auto &offset:offsets) {
                const int bx=x+offset[0],by=y+offset[1],foot=orchardBed(w,z,bx,by,h);
                if(foot<1)continue;
                if(!plants) {
                    const int rootX=bx+(offset[0]>0?-1:1);
                    const int rootFoot=orchardBed(w,z,rootX,by,h);
                    if(rootFoot>0 && std::abs(rootFoot-foot)<=1) {
                        w.setBlock(rootX,by,rootFoot,Block(Color(104,77,61),BlockTree),&z);
                        // Keep the lip at shin height so the character can
                        // circle a harvested drop with the normal pickup key.
                        replace(w,z,rootX,by,rootFoot+1,Block(Color(224,166,162),BlockLeaves));
                    }
                    blossomX=bx;blossomY=by;blossomZ=foot;
                } else addActor(z,bx,by,foot,RaceBunny,OrchardGuest,level,"Orchard Hare");
                if(++plants==3)break;
            }
            // The native spawn list uses persistent ordinals. Keep the two hare slots
            // in front of the pollen slot, even on an exceptionally sheer old site.
            const bool foundBlossom=plants>0;
            for(int missing=(std::max)(0,plants-1);missing<2;++missing) {
                addActor(z,x,y,h+1,RaceBunny,OrchardGuest,level,"Orchard Hare");
                z.m_spawns.back()->spawnRadius=0;
            }
            addActor(z,blossomX,blossomY,blossomZ,RaceBush,Pollen,level,"Moonblossom");
            if(!foundBlossom)z.m_spawns.back()->spawnRadius=0;
        } else if (k==Hollow) {
            // Orient the stair toward the nearest walkable beach. The seals of
            // the back chamber, tide lines and pale seam share this alignment.
            constexpr int landward[][2]={{0,-1},{-1,0},{1,0},{0,1}};
            bool foundBank=false;
            for(int distance=3;distance<=18 && !foundBank;++distance)for(const auto &d:landward) {
                const int bank=ground(z,x+distance*d[0],y+distance*d[1]);
                if(bank>=1 && bank<=5){sx=-d[0];sy=-d[1];foundBank=true;break;}
            }
            f.stepX=sx;f.stepY=sy;
            const Block flood(Color(84,125,144),BlockWater|(1<<BlockFlagInterior)|(1<<BlockFlagUnderwater));
            const Block drained(Color(102,143,149),BlockAir|(1<<BlockFlagInterior));
            for(int v=-7;v<=12;++v) {
                const int width=v<2?3:v<6?4:5;
                const int floor=(std::max)(-4,3-(v+7)/2);
                for(int u=-width;u<=width;++u) {
                    const int bx=x+v*sx-u*sy,by=y+v*sy+u*sx,side=std::abs(u);
                    const int vault=4+(v>=5 && side<3?1:0)-(side>=width-1?1:0);
                    const bool rib=v==2 || v==6 || v==11;
                    const int top=v>=2?vault+1+(rib && side<width?1:0):4;
                    int toe=(std::min)(floor,ground(z,bx,by));
                    for(int dz=toe;dz<=top;++dz) {
                        const bool wall=v>=2 && (side==width || v==12 || (rib && side==width-1 && dz>=vault-2));
                        const bool stone=dz<=floor || wall || (v>=2 && dz>=vault);
                        if(stone) {
                            const unsigned grain=wollay::landHash(key,bx+dz*13,by)%18;
                            const bool mark=wall && (dz==-1 || (dz==1 && (u+v)%4)) && side>=width-1;
                            const bool nacre=v==12 && dz>=-2 && dz<=1 && (u*u+(dz+1)*(dz+1)<=5) && (u+dz)%3;
                            const auto tint=nacre?Color(119+grain,161+grain,160+grain):
                                mark?Color(77+grain,112+grain,102+grain):
                                dz<=floor?Color(77+grain,80+grain,83+grain):
                                Color(70+grain,66+grain,81+grain);
                            w.setBlock(bx,by,dz,Block(tint,BlockRock),&z);
                        } else if(dz<=0) {
                            w.setBlock(bx,by,dz,flood,&z);
                            replace(w,z,bx,by,dz,drained);
                        } else {
                            w.setBlock(bx,by,dz,v>=2?drained:Block(Color(228,238,238),BlockAir|(1<<BlockFlagInterior)),&z);
                        }
                    }
                }
            }
            // These pearly colonies anchor on the two ledges inside the vault.
            // They illuminate the old high-water lines and the mineral face.
            for(int side:{-1,1}) {
                int along=side<0?5:9;
                int bx=x+along*sx-side*3*sy,by=y+along*sy+side*3*sx;
                w.setBlock(bx,by,-1,Block(Color(85,101,99),BlockRock),&z);
                Zone::Plant shell;
                shell.type=PlantMoonShell;shell.position={Fixed(bx)+.5f,Fixed(by)+.5f,Fixed(0)};
                shell.scale=.10f;shell.rotation=side<0?35.f:205.f;shell.daylight=255;
                shell.color={.48f,.74f,.71f};shell.flags=1u<<PlantFlagEmissive;
                z.m_plants.push_back(shell);
                f.cells.erase(std::remove_if(f.cells.begin(),f.cells.end(),[&](const sky::Cell &c) {
                    return c.x==bx && c.y==by && c.z==-1;
                }),f.cells.end());
            }
            addActor(z,x+9*sx+2*sy,y+9*sy-2*sx,-3,RaceIceCrystalDeposit,TideQuartz,level,"Moonwash Crystal");
        } else if (k==Flowers) {
            for(int i=0;i<44;i++) {
                unsigned a=wollay::landHash(key,i,47);
                int bx=zx*256+2+int(a%251),by=zy*256+int((sector>>18)%99)+60+int((a>>15)%25);
                // Each flower sets roots in its own soil on the slope. A flush
                // change of turf follows the front, leaving the meadow walkable.
                const int spread[][2]={{0,0},{1,0},{0,1},{-1,0},{0,-1},{1,-1},{-1,1},{1,1},{-1,-1}};
                const int clump=1+int((a>>9)%4);
                for(int stalk=0;stalk<clump;++stalk) {
                    const unsigned shape=wollay::landHash(a,stalk,bx);
                    const auto &offset=spread[stalk?1+(shape%8):0];
                    const int px=bx+offset[0],py=by+offset[1];
                    int bz=ground(z,px,py);
                    const auto soil=w.getBlock(px,py,bz,&z);
                    if(bz<1 || soil.blockType()!=BlockGrass || w.getBlock(px,py,bz+1,&z).blockType()!=BlockAir) continue;
                    if(std::any_of(f.cells.begin(),f.cells.end(),[&](const sky::Cell &c){return c.x==px && c.y==py;}))continue;
                    // The local grass stays beneath its own wildflowers. A slight
                    // warmth at the roots avoids paving a green slope in grey tiles.
                    auto moss=soil;
                    const int warm[]={143,162,87};
                    for(int channel=0;channel<3;++channel)
                        moss.color[channel]=(15*int(soil.color[channel])+warm[channel]+8)/16;
                    replace(w,z,px,py,bz,moss);
                    Zone::Plant plant;plant.type=(a+stalk)%3?PlantMeadowBell:PlantMeadowPoppy;
                    plant.position={Fixed(px)+.5f,Fixed(py)+.5f,Fixed(bz+1)};
                    plant.position[0]+=Fixed((int((shape>>8)%11)-5)*.045f);
                    plant.position[1]+=Fixed((int((shape>>15)%11)-5)*.045f);
                    plant.scale=.047f+.002f*((shape>>20)%10);
                    plant.rotation=float(shape%360);
                    plant.flags=(1u<<PlantFlagNeedsSupport)|(1u<<PlantFlagSway);plant.daylight=255;
                    z.m_plants.push_back(plant);
                }
            }
        } else if (k==Phantom) {
            f.hull=0x6a00000000000000ll|(static_cast<long long>(zx&0xffffff)<<24)|(zy&0xffffff);
            f.stepX=sx;f.stepY=sy;f.span=span;
            for(int u=-3;u<=6;++u)for(int v=-1;v<=1;++v) {
                int bx=x+u*sx-v*sy,by=y+u*sy+v*sx;
                w.setBlock(bx,by,1,Block(u%3?Color(109,91,72):Color(126,105,80),BlockBuilding),&z);
                if((u==0 || u==5) && v) {
                    for(int dz=-1;dz<=2;++dz)w.setBlock(bx,by,dz,Block(Color(79,72,62),BlockBuilding),&z);
                    if(u==5)w.setBlock(bx,by,3,Block(Color(170,203,172),BlockBuilding),&z);
                }
            }
        }
        return;
    }
}
bool inside(const Spot &f,const Point &p)
{
    int dx=int(p[0])-f.x,dy=int(p[1])-f.y,dz=int(p[2])-f.z;
    if(f.kind==Veil) {
        int along=dx*f.stepX+dy*f.stepY,across=dy*f.stepX-dx*f.stepY;
        return along>=0 && along<=f.span && std::abs(across)<=2 && std::abs(dz-f.bankRise*along/f.span)<=4;
    }
    if (f.kind==Fracture) {
        bool lee=dx>=9 && dy>=(std::min)(-4,f.windLane-3) && dy<=(std::max)(3,f.windLane+3);
        return dx>=-2 && dx<=28 && ((dy>=-5 && dy<=4) || std::abs(dy-f.windLane)<=4 || lee) && dz>=1 && dz<=33;
    }
    if(f.kind==Hollow) {
        const int along=dx*f.stepX+dy*f.stepY,across=dy*f.stepX-dx*f.stepY;
        return along>=0 && along<12 && std::abs(across)<5 && float(p[2])<2.5f;
    }
    return false;
}
bool heldCell(const Zone &z,int x,int y,int h)
{
    const auto &f=z.m_omen;
    if (f.cells.empty()) return false;
    if(f.kind==Veil) {
        if(std::abs(f.x-x)>f.span+2 || std::abs(f.y-y)>f.span+2)return false;
    } else if(f.kind==Hollow) {
        if(std::abs(f.x-x)>13 || std::abs(f.y-y)>13)return false;
    } else if(f.kind!=Flowers && (std::abs(f.x-x)>(f.kind==Fracture?28:26) || std::abs(f.y-y)>9))return false;
    for (const auto &c:f.cells) if (c.x==x && c.y==y && c.z==h) return true;
    return false;
}
void lightHollow(const Zone &zone,Field &field,int x,int y)
{
    const auto &f=zone.m_omen;
    int dx=x-f.x,dy=y-f.y,along=dx*f.stepX+dy*f.stepY,side=std::abs(dy*f.stepX-dx*f.stepY);
    if(along<0 || along>12 || side>5)return;
    for(int h=-3;h<=5;++h) {
        int i=h-field.m_baseZ;
        if(i<0 || i>=field.m_size)continue;
        auto &block=field.m_blocks[i];
        if(!block.isInterior() || block.isSolid())continue;
        int glow=(std::max)(0,36-4*std::abs(along-10)-side*3-4*std::abs(h+1));
        block.color[0]=(std::max)(int(block.color[0]),35+glow);
        block.color[1]=(std::max)(int(block.color[1]),55+glow);
        block.color[2]=(std::max)(int(block.color[2]),67+glow);
    }
}
void snapshot(World &w,Zone &z,ServerUpdates &out)
{
    // A traveler streaming a zone can arrive after a moon has changed or
    // while someone on the bridge or in the sea cave holds the exit open.
    for(const auto &cell:z.m_omen.cells) {
        Zone::CubeChange change;
        change.day=w.m_day;change.position={cell.x,cell.y,cell.z};
        change.block=w.getBlock(cell.x,cell.y,cell.z,&z);out.blocks.push_back(change);
    }
}
bool keepWindglassExit(World &world,const Spot &site,const Window &sky,Creature &visitor)
{
    if(world.m_client || site.kind!=Fracture || !world.m_database.isOpen())return false;
    const auto &body=visitor.m_entityData;
    const bool insideAir=body.hp>0 && inside(site,body.position);
    const bool raised=insideAir && body.position[2]-Fixed(body.appearance.size[2]*.5f)>Fixed(site.z+2);
    const auto key=[&]{return traveler::key("nova/living-world/windglass-flight/",visitor.m_legacySeal.data());};
    if(!visitor.m_windReturnRead) {
        if(!insideAir)return false;
        const auto name=key();if(name.empty())return false;
        BytesIO saved;bool found=false;
        if(!world.m_database.readOptional(name,saved,found))return false;
        if(found && saved.size()==int(2*sizeof(int))) {
            int place[2];saved.read(place,sizeof(place));visitor.m_windReturnX=place[0];visitor.m_windReturnY=place[1];
        }
        visitor.m_windReturnRead=true;
    }
    const bool marked=visitor.m_windReturnX==site.x && visitor.m_windReturnY==site.y;
    if(marked && !raised) {
        const auto name=key();
        if(!name.empty() && world.m_database.erase(name)) {visitor.m_windReturnX=-1;visitor.m_windReturnY=-1;}
        return false;
    }
    if(!raised)return false;
    if(marked)return true;
    if(site.revision>0 && sky.kind==Fracture && sky.strength>=.18f) {
        const auto name=key();const int place[]={site.x,site.y};
        if(!name.empty() && world.m_database.write(name,reinterpret_cast<const char*>(place),sizeof(place))) {
            visitor.m_windReturnX=site.x;visitor.m_windReturnY=site.y;
        }
    }
    return false;
}
void tick(World &w,Zone &z,const Window &win,bool occupied,ServerUpdates *out,bool returning)
{
    auto &f=z.m_omen;
    if (f.cells.empty()) return;
    bool active=win.kind==f.kind && win.strength>=.18f;
    if(occupied && ((f.revision>0 && (f.kind==Veil || f.kind==Fracture)) ||
       (f.kind==Fracture && returning)))active=true;
    int revision=active ? (f.kind==Flowers?2+win.minute:1) : 0;
    if(f.kind==Hollow) {
        // One contour emerges at a time. People already inside keep their
        // exposed stair until they leave. Entering a flooded bay at any
        // other time does not move the tide.
        revision=win.kind==Hollow ? std::clamp(int(win.strength*4.5f),0,4) : 0;
        if(occupied && f.revision>0)revision=(std::max)(revision,f.revision);
    }
    if (revision==f.revision) return;
    f.revision=revision;
    int wave=flowerFront(win,z.m_position[0]/4);
    for (const auto &c:f.cells) {
        bool on=active && (f.kind!=Flowers || std::abs(c.x-wave)<65);
        if(f.kind==Hollow)on=c.z > -revision;
        const auto &desired=on?c.changed:c.ordinary;
        auto old=w.getBlock(c.x,c.y,c.z,&z);
        if (matches(old,desired) || (!matches(old,c.ordinary) && !matches(old,c.changed))) continue;
        w.setBlock(c.x,c.y,c.z,desired,&z);
        if (out) {
            Zone::CubeChange change;change.position={c.x,c.y,c.z};change.block=desired;change.day=w.m_day;
            out->blocks.push_back(change);
        }
    }
}
float draft(World &w,const Creature &c,const Window &win)
{
    const auto &p=c.m_entityData.position;
    auto *zone=w.zone(int(p[0])/256,int(p[1])/256);
    if(!zone || zone->m_omen.kind!=Fracture || !inside(zone->m_omen,p))return 0.f;
    const auto &site=zone->m_omen;
    const bool open=win.kind==Fracture && win.strength>=.18f;
    bool standing=site.revision>0;
    // The guest may have loaded under a different sky. Its terrain changes
    // arrive through cube packets, while the authority owns the site revision.
    if(w.m_client && site.windSign>=0 && site.windSign<int(site.cells.size())) {
        const auto &mark=site.cells[site.windSign];
        standing=matches(w.getBlock(mark.x,mark.y,mark.z,zone),mark.changed);
    }
    if(!open && !standing)return 0.f;
    const float x=float(p[0]-Fixed(site.x)),y=float(p[1]-Fixed(site.y)),h=float(p[2]-Fixed(site.z));
    const bool raised=h-c.m_entityData.appearance.size[2]*.5f>1.05f;
    // When the sky changes every sheltered flight lane becomes a settling
    // current until the traveler reaches the lower stones or the ground.
    if(!open)return remainingAir(0.f,false,standing,raised);
    if(y>=-3.75f && y<=-.55f)return windglassCurrent(x,y,h,win.strength);
    const float rise=windglassCurrent(x,6.f+y-site.windLane,h,win.strength);
    if(rise>0.f)return rise;
    if(x>=9.f && x<=27.8f && y>=(std::min)(-3.75f,site.windLane-1.4f) &&
       y<=(std::max)(.5f,site.windLane+1.4f))return -4.5f;
    return 0.f;
}
void board(World &w,Zone &z,const Window &win,bool nearby)
{
    const auto &f=z.m_omen;
    if (f.kind!=Phantom) return;
    auto it=w.m_airships.find(f.hull);
    if (win.kind!=Phantom && it==w.m_airships.end()) return;
    if (it==w.m_airships.end()) {
        if (!nearby) return;
        auto *ship=new Zone::Airship;
        ship->unused08=SpectralHull;ship->id=f.hull;
        ship->home={Fixed(f.x+16*f.stepX)+.5f,Fixed(f.y+16*f.stepY)+.5f,Fixed(6)};
        ship->destination=ship->home+Point(f.span*f.stepX,f.span*f.stepY,0);
        ship->position=ship->currentPosition=ship->home+(ship->destination-ship->home)*Fixed(shipRun(win));
        ship->currentRotation=ship->rotation=f.stepX>0?-90.f:f.stepX<0?90.f:f.stepY>0?0.f:180.f;
        w.m_airships[f.hull]=ship;
    } else if (win.kind!=Phantom && it->second && it->second->riders.empty() &&
        plasma::Vector<3,float>(it->second->currentPosition-it->second->home).squaredLength()<1.f) {
        delete it->second;w.m_airships.erase(it);
    }
}
void particles(Zone &z,const Window &win,int clock,ServerUpdates &out)
{
    const auto &f=z.m_omen;
    if(f.kind==Fracture && f.revision>0 && (win.kind!=Fracture || win.strength<.18f)) {
        const unsigned phase=unsigned(clock)/500;
        if(phase%3==0) {
            ServerUpdates::ParticlePacket mote;mote.type=ParticleGlow;mote.count=2;mote.size=.09f;mote.spread=.21f;
            const int drop=5+int(phase%18);
            mote.position=Point(f.x+14,f.y+f.windLane,f.z+drop);
            mote.acceleration={.08f,-.08f,-.65f};mote.color={.52f,.66f,.77f,.65f};
            out.particles.push_back(mote);
        }
        return;
    }
    if (win.kind==Quiet || win.kind!=f.kind || win.strength<.12f) return;
    ServerUpdates::ParticlePacket p;
    p.type=ParticleGlow;p.count=2;p.size=.17f;p.spread=.17f;p.acceleration={.1f,0,.15f};
    int frame=unsigned(clock)/500;
    if (f.kind==Fracture) {
        // Spindrift traces the two currents; the crane and split sky have
        // their own persistent silhouettes independent of particle lifetime.
        for(int i=0;i<4;++i) {
            const int height=2+(frame+7*i)%27;
            const float turn=(frame%36+i*7)*.17453f;
            p.position={Fixed(f.x)+12.f+.19f*height+std::sin(turn)*.9f,
                        Fixed(f.y+f.windLane)+std::cos(turn)*.8f,Fixed(f.z+height)};
            p.color={.57f,.78f,.91f,.78f};p.size=.095f;p.count=1;p.spread=.15f;
            p.acceleration={.1f,0,.9f};out.particles.push_back(p);
            if(i==0) {
                const float travel=(frame%20)/19.f;
                p.position={Fixed(f.x)+19.f+2.f*travel,Fixed(f.y)+f.windLane+(-2.f-f.windLane)*travel,
                            Fixed(f.z)+26.f-18.f*travel};
                p.acceleration={.14f,(-2.f-f.windLane)*.08f,-.9f};
                p.color={.84f,.77f,.61f,.64f};out.particles.push_back(p);
            }
            const int along=(frame/3+i*7)%24;
            p.position={Fixed(f.x+along)+.5f,Fixed(f.y)-2.25f,Fixed(f.z+along)+1.5f};
            p.acceleration={-.16f,0,-.85f};p.color={.82f,.73f,.59f,.72f};
            out.particles.push_back(p);
        }
        if((win.minute-650)%23==9 && z.m_omen.lastPeal!=win.minute) {
            z.m_omen.lastPeal=win.minute;
            ServerUpdates::SoundPacket note;
            note.position={Fixed(f.x+19),Fixed(f.y+4),Fixed(f.z+23)};
            note.sound=WindglassChord;note.pitch=.98f+.01f*((win.minute/23)%5);note.volume=.58f;
            out.sounds.push_back(note);
        }
    } else if (f.kind==Phantom) {
        const float along=16.f+f.span*shipRun(win);
        const float minute=float((win.minute+1440-1150)%1440%75)+win.fraction;
        const int sailing=minute>4.f && minute<33.f?1:minute>42.f && minute<71.f?-1:0;
        // The ferry backs down its course. Foam follows the moving end and dies at rest.
        for(int side:{-1,1}) {
            if(!sailing)break;
            const float stern=along-8.f*sailing,port=side*2.f;
            p.position={Fixed(f.x)+(.5f+stern*f.stepX-port*f.stepY),
                        Fixed(f.y)+(.5f+stern*f.stepY+port*f.stepX),Fixed(1.05f)};
            p.acceleration={-.25f*sailing*f.stepX-.09f*side*f.stepY,
                            -.25f*sailing*f.stepY+.09f*side*f.stepX,-.13f};
            p.color={.42f,.81f,.77f,.65f};p.size=.12f;p.spread=.34f;p.count=3;
            out.particles.push_back(p);
        }
        const int phase=(win.minute+1440-1150)%1440;
        if((phase%75==4 || phase%75==35 || phase%75==70) && z.m_omen.lastPeal!=win.minute) {
            z.m_omen.lastPeal=win.minute;
            ServerUpdates::SoundPacket bell;
            bell.position={Fixed(f.x)+along*f.stepX,Fixed(f.y)+along*f.stepY,Fixed(5)};
            bell.sound=FerryBell;bell.pitch=phase%75==35?.87f:1.f;bell.volume=.68f;
            out.sounds.push_back(bell);
        }
    } else if(f.kind==Flowers && !f.cells.empty()) {
        const int leading=flowerFront(win,z.m_position[0]/4);
        for(int i=0;i<3;++i) {
            const auto &bed=f.cells[(unsigned(frame)*7+i*19)%f.cells.size()];
            if(std::abs(bed.x-leading)>=62)continue;
            p.position={Fixed(bed.x)+.5f,Fixed(bed.y)+.5f,Fixed(bed.z)+1.65f};
            p.acceleration={.21f,-.05f,.18f};
            p.color={.96f,.79f,.57f,.73f};p.size=.085f;p.spread=.21f;p.count=2;
            out.particles.push_back(p);
        }
    } else if(f.kind==Bloom && !f.cells.empty()) {
        const auto &flower=f.cells[(unsigned(frame)*7)%f.cells.size()];
        p.position={Fixed(flower.x)+.5f,Fixed(flower.y)+.5f,Fixed(flower.z)+.4f};
        p.color={1.f,.74f,.69f,.72f};p.size=.115f;p.spread=.32f;p.count=2;
        p.acceleration={.13f,-.06f,-.18f};out.particles.push_back(p);
    } else if (f.kind==Veil) {
        p.position={Fixed(f.x+int((frame*3u)%11)-5),Fixed(f.y+int((frame*7u)%9)-4),Fixed(f.z+2)};
        p.color={.48f,.83f,.88f,.78f};
        out.particles.push_back(p);
    }
}
}}
#include "WonderNights.inl"
