#include "cube/VigilLand.h"
#include "cube/WollayAtlas.h"
#include "cube/WollayCaves.h"
#include "cube/WorldBlocks.h"
#include "cube/BytesIO.h"
#include <algorithm>
#include <cmath>
#include <climits>

namespace cube {
namespace wollay {
bool underRoof(World &world,int x,int y,int z)
{
    auto *zone=world.zone(x/256,y/256);
    if (!zone) return false;
    auto *field=world.getField(x,y,zone);
    if (z >= field->m_baseZ+field->m_size) return false;
    bool dungeon=zone->cell.kind==Region::Cell::StructureDungeon;
    if (!dungeon && z>field->m_groundZ+6) return false;
    int high=(std::min)(field->m_baseZ+field->m_size-1,z+110);
    for(int h=z+2;h<=high;++h) {
        const auto &b=world.getBlock(x,y,h,zone);
        if (b.isSolid() && b.blockType()!=BlockTree && b.blockType()!=BlockLeaves) return true;
    }
    return false;
}

static bool visible(World &w,int x,int y,int z,int dx,int dy,int dz)
{
    using P=plasma::Vector<3,Fixed>;
    const P eye{Fixed(x)+.5f,Fixed(y)+.5f,Fixed(z)+.35f};
    const P target{Fixed(x+dx)+.5f,Fixed(y+dy)+.5f,Fixed(z+dz)+.35f};
    return w.interactionLine(eye,target,64.f);
}
namespace {
// The floor tread a few blocks over in x or y stands one to three blocks higher or lower:
// the tile is on a stair (tower spiral, lift sleeve, cut steps).
bool stairTread(World &w,int px,int py,int h) {
    const int around[4][2]={{2,0},{-2,0},{0,2},{0,-2}};
    for(const auto &d:around)
        for(int k=1;k<=3;++k)
            for(int s=-1;s<=1;s+=2) {
                const int q=h+s*k;
                if(w.getBlock(px+d[0],py+d[1],q,nullptr).blockType()==BlockRoad &&
                   !w.getBlock(px+d[0],py+d[1],q+1,nullptr).isSolid())return true;
            }
    return false;
}
unsigned char floorCode(World &w,int px,int py,int h,const Block &block); // below
}
void recordVisible(World &w,Survey &survey,int x,int y,int z,int pass)
{
    // 2.2.8: a 32-block reveal (was 16) in four interleaved passes, so a tall open cavern
    // charts at walking pace for about the same cost per call as the old 16-block sweep.
    // Columns already charted in the new colours skip the sight line.
    const int reach=pass<0?16:32;
    const bool campaign=(w.m_vigil && vigil::district(x/256,y/256)>=0)||(w.m_wick && wick::district(x/256,y/256)>=0);
    const int eye=campaign ? (w.getBlock(x,y,z+1,nullptr).isSolid()?z:z+1) : z+2;
    for(int px=(x&~1)-reach;px<=(x&~1)+reach;px+=2) {
        for(int py=(y&~1)-reach;py<=(y&~1)+reach;py+=2) {
            if(pass>=0 && (((px>>1)+2*(py>>1))&3)!=pass) continue;
            const int dx=px-x, dy=py-y;
            if (dx*dx+dy*dy>reach*reach || !w.zone(px/256,py/256)) continue;
            for(int h=z+6;h>=z-14;--h) {
                const Block &block=w.getBlock(px,py,h,nullptr);
                if (!block.isSolid() && block.blockType()!=BlockWater) continue;
                if (w.getBlock(px,py,h+1,nullptr).blockType()!=BlockAir ||
                    w.getBlock(px,py,h+2,nullptr).isSolid()) continue;
                auto known=survey.tiles.find({px,py,h});
                // 2.2.226: the code first (a few block reads); the sight line only for a tile that would
                // change, so a tile charted in the old palette is charted again when it is seen.
                const unsigned char code=floorCode(w,px,py,h,block);
                if (known!=survey.tiles.end() && known->second==code) {
                    // A known walkway overhead must not prevent drawing
                    // the first sight of the lower aisle underneath it.
                    if(campaign && h>=eye)continue;
                    break;
                }
                if (!visible(w,x,y,eye,dx,dy,h+1-eye)) continue;
                if (known==survey.tiles.end() || known->second!=code) {
                    survey.tiles[{px,py,h}]=code;
                    ++survey.revision;
                }
                break;
            }
        }
    }
}
namespace {
unsigned char floorCode(World &w,int px,int py,int h,const Block &block) {
    if (isCaveLava(block)) return OrangeLava;
    if (block.blockType()==BlockWater) return BlueWater;
    if (block.blockType()==13) return litCode(block.color[0],block.color[1],block.color[2]);
    if (block.blockType()==BlockRoad && stairTread(w,px,py,h)) return StairMark;
    // 2.2.226 (the player: map squares in colours the ground does not have; the dark roads missing): a tile is the
    // mean of its 2 x 2 columns' top blocks at its height, not its one corner block (a single odd-coloured
    // speck coloured the whole square), and a road or path among them gives the tile its own colour.
    int sum[3]={0,0,0},roads[3]={0,0,0},n=0,nr=0;
    for(int dy=0;dy<2;++dy)for(int dx=0;dx<2;++dx) {
        const Block &top=w.getBlock(px+dx,py+dy,h,nullptr);
        if(!top.isSolid() || w.getBlock(px+dx,py+dy,h+1,nullptr).isSolid())continue;
        for(int c=0;c<3;++c)sum[c]+=top.color[c];
        ++n;
        if(top.blockType()==BlockRoad){for(int c=0;c<3;++c)roads[c]+=top.color[c];++nr;}
    }
    int rgb[3]={block.color[0],block.color[1],block.color[2]};
    if(nr){for(int c=0;c<3;++c)rgb[c]=roads[c]/nr;}
    else if(n){for(int c=0;c<3;++c)rgb[c]=sum[c]/n;}
    int wall=0;
    const int around[4][2]={{2,0},{-2,0},{0,2},{0,-2}};
    for(const auto &d:around)
        if(w.getBlock(px+d[0],py+d[1],h+2,nullptr).isSolid())++wall;
    const int shade=wall?(wall>=2?60:74):100;
    return paletteCode(rgb[0]*shade/100,rgb[1]*shade/100,rgb[2]*shade/100);
}
}
bool recordCell(World &w,Survey &survey,int cellX,int cellY,int z)
{
    if (cellX<0 || cellY<0) return true;
    const int x0=cellX*CaveCell,y0=cellY*CaveCell;
    if (!w.zone(x0/256,y0/256)) return false; // a cell lies inside one zone (256 = 8 cells)
    for(int px=x0;px<x0+CaveCell;px+=2) {
        for(int py=y0;py<y0+CaveCell;py+=2) {
            // The same floor window as the sight sweep: this floor's ground, not the one above or below.
            for(int h=z+6;h>=z-14;--h) {
                const Block &block=w.getBlock(px,py,h,nullptr);
                if (!block.isSolid() && block.blockType()!=BlockWater) continue;
                if (w.getBlock(px,py,h+1,nullptr).blockType()!=BlockAir ||
                    w.getBlock(px,py,h+2,nullptr).isSolid()) continue;
                auto known=survey.tiles.find({px,py,h});
                const unsigned char code=floorCode(w,px,py,h,block);
                if (known!=survey.tiles.end() && known->second==code) break;
                if (known==survey.tiles.end() || known->second!=code) {
                    survey.tiles[{px,py,h}]=code;
                    ++survey.revision;
                }
                break;
            }
        }
    }
    return true;
}
void recordSighting(World &w,Survey &survey,int x,int y,int z,int tx,int ty,int tz,unsigned char code)
{
    tx&=~1; ty&=~1;
    if (!visible(w,x,y,z+2,tx-x,ty-y,tz+3-(z+2))) return;
    if (survey.tiles.count({tx,ty,tz})) {
        auto it=survey.tiles.find({tx,ty,tz});
        if (it->second==code) return;
    }
    // One mark per keeper: drop an older one nearby (bounded range walk by x).
    for(auto it=survey.tiles.lower_bound({tx-64,INT_MIN,INT_MIN});it!=survey.tiles.end() && std::get<0>(it->first)<=tx+64;) {
        const auto &k=it->first;
        if (it->second==code && std::abs(std::get<1>(k)-ty)<=64 && std::abs(std::get<2>(k)-tz)<=40) it=survey.tiles.erase(it);
        else ++it;
    }
    survey.tiles[{tx,ty,tz}]=code;
    ++survey.revision;
}

namespace {
void put(BytesIO &out,int v) { out.write(&v,sizeof(v)); }
bool take(BytesIO &in,int &v) {
    if(in.size()-in.m_offset<4) return false;
    in.read(&v,4); return true;
}
}
bool pencilFooting(World &world,int x,int y,double feet,Survey::Tile &place) {
    if(!world.getField(x,y))return false;
    // The standing surface is the top face of a block. Round-off at contact is harmless.
    const int ground=int(std::floor(feet+.2))-1;
    if(std::abs(feet-ground-1.)>.65 || !world.getBlock(x,y,ground,nullptr).isSolid() ||
       world.getBlock(x,y,ground+1,nullptr).isSolid())return false;
    place={x&~1,y&~1,ground};return true;
}
int compassBearing(float yaw) {
    return int(std::floor(std::remainder(yaw,360.f)/45.f+.5f)+8)&7;
}
PencilResult pencil(Survey &s,const Survey::Tile &at,int bearing) {
    auto mark=s.arrows.find(at);
    if(mark==s.arrows.end()) {
        if(s.arrows.size()>=PencilLimit)return PencilResult::Full;
        s.arrows.emplace(at,static_cast<unsigned char>(bearing));
        return PencilResult::Drawn;
    }
    if(mark->second==bearing) {s.arrows.erase(mark);return PencilResult::Erased;}
    mark->second=static_cast<unsigned char>(bearing);
    return PencilResult::Turned;
}
void recordFall(Survey &s,int x,int y,int z) {
    if(s.fallMarked)return;
    s.hasDeath=s.fallMarked=true;s.graveArmed=false;
    s.deathX=x;s.deathY=y;s.deathZ=z;++s.revision;
}
void revisitGrave(Survey &s,double x,double y,double z) {
    s.fallMarked=false;
    if(!s.hasDeath)return;
    const double dx=x-s.deathX,dy=y-s.deathY,dz=std::abs(z-s.deathZ);
    const double square=dx*dx+dy*dy;
    if(!s.graveArmed)s.graveArmed=square>144. || dz>12.;
    else if(square<=36. && dz<=8.){s.hasDeath=false;++s.revision;}
}
bool hasPencil(const Atlas &atlas) {
    for(const auto &realm:atlas)if(!realm.second.arrows.empty())return true;
    return false;
}
namespace { constexpr int PencilTag=0x314E4550; } // PEN1, followed by a byte count.
void writePencil(BytesIO &out,const Atlas &atlas) {
    BytesIO body;
    int index=0;
    for(const auto &realm:atlas) {
        const auto &arrows=realm.second.arrows;
        if(!arrows.empty()){
            put(body,index);put(body,int(arrows.size()));
            for(const auto &entry:arrows) {
                const auto &[x,y,z]=entry.first;
                put(body,x);put(body,y);put(body,z);body.write(&entry.second,1);
            }
        }
        ++index;
    }
    put(out,PencilTag);put(out,body.size());
    if(body.size())out.write(body.data(),body.size());
}
void readPencil(BytesIO &in,Atlas &atlas) {
    const int start=in.m_offset;
    int tag=0,length=0;
    if(!take(in,tag) || tag!=PencilTag){in.m_offset=start;return;}
    if(!take(in,length) || length<0 || length>in.size()-in.m_offset){in.m_offset=in.size();return;}
    const int end=in.m_offset+length;
    std::map<int,decltype(Survey::arrows)> parsed;
    int previous=-1;
    while(in.m_offset<end) {
        int index=0,count=0;
        if(end-in.m_offset<8){in.m_offset=end;return;}
        take(in,index);take(in,count);
        if(index<=previous || index>=int(atlas.size()) || count<=0 || count>PencilLimit || count>(end-in.m_offset)/13){
            in.m_offset=end;return;
        }
        previous=index;
        auto &marks=parsed[index];
        for(int i=0;i<count;++i){
            int x,y,z;unsigned char direction=0;
            take(in,x);take(in,y);take(in,z);in.read(&direction,1);
            if(x<0 || y<0 || x>=BlocksPerWorld || y>=BlocksPerWorld ||
               z< -32768 || z>32767 || direction>=8 || !marks.emplace(Survey::Tile{x,y,z},direction).second){
                in.m_offset=end;return;
            }
        }
    }
    auto realm=atlas.begin();int index=0;
    for(auto &group:parsed) {
        std::advance(realm,group.first-index);index=group.first;
        realm->second.arrows.swap(group.second);
    }
}
void saveAtlas(BytesIO &out,const Atlas &atlas)
{
    put(out,0x32534157); // WAS2 (2.2.226: hue palette tiles), after the unmodified Alpha character payload.
    put(out,int(atlas.size()));
    for(const auto &entry:atlas) {
        put(out,entry.first.first);
        const std::string &name=entry.first.second;
        put(out,int(name.size()));
        if(!name.empty()) out.write(name.data(),int(name.size()));
        const Survey &s=entry.second;
        put(out,s.hasDeath?1:0); put(out,s.deathX); put(out,s.deathY); put(out,s.deathZ);
        put(out,int(s.tiles.size()));
        for(const auto &tile:s.tiles) {
            put(out,std::get<0>(tile.first)); put(out,std::get<1>(tile.first)); put(out,std::get<2>(tile.first));
            out.write(&tile.second,1);
        }
    }
}
void loadAtlas(BytesIO &in,Atlas &atlas)
{
    int signature,count;
    if(!take(in,signature) || (signature!=0x31534157 && signature!=0x32534157) || !take(in,count) ||
       count<0 || count>(in.size()-in.m_offset)/28) return;
    Atlas loaded;
    for(int i=0;i<count;++i) {
        int seed,length,death,n;
        if(!take(in,seed)||!take(in,length)||length<0||length>in.size()-in.m_offset) return;
        std::string name(length,'\0');
        if(length) in.read(name.data(),length);
        Survey &s=loaded[{seed,name}];
        if(!take(in,death)||!take(in,s.deathX)||!take(in,s.deathY)||!take(in,s.deathZ)||!take(in,n)||
            n<0 || n>(in.size()-in.m_offset)/13) return;
        s.hasDeath=death==1;
        for(int j=0;j<n;++j) {
            int x,y,z; unsigned char color;
            take(in,x); take(in,y); take(in,z); in.read(&color,1);
            if(signature==0x31534157 && paletteTile(color)) {   // a WAS1 tile in the old 6x6x6 RGB cube
                const int k=color-PaletteFirst;
                color=paletteCode(24+(k/36)*40,24+(k/6%6)*40,24+(k%6)*40);
            }
            if(color>=StoneFloor && color<=KeeperMark) s.tiles[{x,y,z}]=color;
        }
    }
    atlas.swap(loaded);
}
}
}
