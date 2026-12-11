// 2.2.40: the Endless Tower (EndlessTower.h, notes2240/endless-tower.md): where it stands, the tower and its
// floors in their zones (generation), the stair, the crystals and the climb book (host).
#include "cube/TowerCrystal.h"
#include "cube/TowerTally.h"
#include "cube/TowerRubbings.h"
#include "cube/World.h"
#include "cube/Zone.h"
#include "cube/Creature.h"
#include "cube/Spawn.h"
#include "cube/ServerUpdates.h"
#include "cube/Interaction.h"
#include "cube/DefaultBlocks.h"
#include "cube/DeepFloors.h"
#include "cube/DungeonBossRuntime.h"
#include "cube/CavernGuard.h"
#include "cube/WollayDifficulty.h"
#include "cube/WollayLands.h"
#include "cube/TravelerIdentity.h"
#include "cube/BytesIO.h"
#include "cube/CreatureIds.h"
#include "cube/ItemIds.h"
#include "cube/SoundIds.h"
#include "cube/RaceIds.h"
#include <algorithm>
#include <climits>
#include <cmath>
#include <cstring>
#include <map>
#include <mutex>
#include <vector>

namespace cube { namespace endless_tower {
static_assert(FoeTag==(town_depths::SummonMark|0xE7),"a tower creature wears its roster body (DungeonBossRuntime.h bodyOf)");
namespace {
using Color=plasma::Vector<3,unsigned char>;

// ---- where it stands -------------------------------------------------------------------------------------------
struct SiteCache { int seed=INT_MIN; Site site; };
std::mutex &siteLock() { static std::mutex m; return m; }
SiteCache &siteCache() { static SiteCache c; return c; }

// ---- columns ---------------------------------------------------------------------------------------------------
// Grows a column to hold [low, high]: new blocks below are the column's own rock, new blocks above are open air
// (full light, so the land under a floor is not left dark).
void cover(Field &f,int low,int high)
{
    if(f.m_size<=0) { f.resize(high-low+1,0); f.m_baseZ=low; for(int i=0;i<f.m_size;++i) f.m_blocks[i]=airCube; return; }
    if(low<f.m_baseZ) {
        const int grow=f.m_baseZ-low;
        f.resize(f.m_size+grow,grow);
        const Block rock(Color(84,80,78),BlockRock);
        for(int i=0;i<grow;++i) f.m_blocks[i]=rock;
    }
    const int top=f.m_baseZ+f.m_size-1;
    if(high>top) {
        const int old=f.m_size;
        f.resize(high-f.m_baseZ+1,0);
        for(int i=old;i<f.m_size;++i) f.m_blocks[i]=airCube;
    }
}
void put(Field &f,int z,const Block &b) { const int at=z-f.m_baseZ; if(at>=0 && at<f.m_size) f.m_blocks[at]=b; } // Patch 704: never outside the column
// The highest block of a column that is not air (foliage counts: a floor must clear the trees).
int columnTop(const Field &f)
{
    for(int i=f.m_size-1;i>=0;--i) if(f.m_blocks[i].blockType()!=BlockAir) return f.m_baseZ+i;
    return f.m_baseZ-1;
}
Color shade(Color c,unsigned grain,int amount)
{
    const int d=int(grain%unsigned(amount*2+1))-amount;
    for(int i=0;i<3;++i) c[i]=static_cast<unsigned char>(std::clamp(int(c[i])+d,1,255));
    return c;
}
Color blend(Color a,const unsigned char *b,float t,float gain=1.f)
{
    for(int i=0;i<3;++i) a[i]=static_cast<unsigned char>(std::clamp(int(std::lround(a[i]+(std::min)(255.f,b[i]*gain)*t-a[i]*t)),1,255));
    return a;
}
Point at(int x,int y,int z) { return {Fixed(x)+.5f,Fixed(y)+.5f,Fixed(z)}; }

// ---- the tower ---------------------------------------------------------------------------------------------------
void buildTower(World &w,Zone &z,const Site &s)
{
    const int G=s.grade;
    const Color stone(172,170,184), trim(118,104,156), glow(255,214,140), dark(26,24,36), step(150,148,160);
    for(int y=-Apron;y<=Apron;++y) for(int x=-Apron;x<=Apron;++x) {
        const int o=octagon(x,y);
        if(o>Apron) continue;
        Field &f=z.m_fields[(128+y)*256+128+x];
        // Only the shaft's own columns go higher than the cut round its foot; only the crown's go past the shaft.
        const int top=o<=15?Crown+1:o<=35?Shaft+6:40;
        int low=INT_MAX,high=INT_MIN;
        static thread_local std::vector<unsigned char> parts;
        parts.assign(size_t(top+15),Keep);
        for(int h=-14;h<=top;++h) {
            const Part p=towerPart(x,y,h,s.key,s.door);
            parts[size_t(h+14)]=p;
            if(p==Keep) continue;
            low=(std::min)(low,G+h); high=(std::max)(high,G+h);
        }
        if(low>high) continue;
        cover(f,low,high);
        for(int h=-14;h<=top;++h) {
            const Part p=Part(parts[size_t(h+14)]);
            if(p==Keep) continue;
            const unsigned grain=mix(s.key^0x47524149u,x*7+h,y);
            Block b;
            switch(p) {
            case Air: b=airCube; break;
            case HallAir: b=Block(Color(196,188,176),BlockAir); break;
            case Stone: case Fill: b=Block(shade(stone,grain,7),BlockBuilding); break;
            case Trim: b=Block(shade(trim,grain,5),BlockBuilding); break;
            case Glow: b=Block(glow,13); break;
            case Dark: b=Block(dark,BlockBuilding); break;
            case Step: b=Block(shade(step,grain,5),BlockBuilding); break;
            default: continue;
            }
            put(f,G+h,b);
        }
    }
    // The hall's lamps, and its three fittings: the first stair, the crystal, the climbers' wall.
    auto worldOf=[&](int u,int v,int &wx,int &wy){ int lx=0,ly=0; fromUV(s.door,u,v,lx,ly); wx=s.x+lx; wy=s.y+ly; };
    auto station=[&](int u,int v,int h,Role role,int type) {
        int wx=0,wy=0; worldOf(u,v,wx,wy);
        Zone::Object o;
        o.type=type; o.position=at(wx,wy,G+h); o.rotation=0; o.size={1.5f,1.5f,2.f};
        o.unused38=StationMark|int(role);
        z.m_objects.push_back(o);
    };
    station(StairTop,0,StairFoot-StairTop+2,Door,StaticObjectLever);
    station(0,CrystalV,2,Crystal,StaticObjectRuneStone);
    station(0,TallyV,1,Tally,StaticObjectStoneTable);
    for(int i=0;i<8;++i) {
        static constexpr int spots[8][2]={{8,-17},{8,17},{-8,-17},{-8,17},{17,-8},{17,8},{-17,-8},{-17,8}};
        int wx=0,wy=0; worldOf(spots[i][0],spots[i][1],wx,wy);
        Zone::Plant lamp;
        lamp.position=at(wx,wy,G+1);
        lamp.type=PlantLantern02; lamp.rotation=float(i*45); lamp.scale=.1f;
        lamp.flags=1<<PlantFlagEmissive; lamp.daylight=255.f;
        lamp.color=plasma::Vector<3,float>(.92f,.74f,.46f);
        z.m_plants.push_back(lamp);
    }
}

// ---- a floor -----------------------------------------------------------------------------------------------------
enum M : unsigned char { K, A, Open, Tile, Tile2, Wall, Trim, Glow, Wood, Leaf, Soil, Grass, Water, Metal, Brass, Books,
                         Pane, Rail, Dark, Roof, Underside };
struct Palette { Color tile,tile2,wall,trim,glow,wood,leaf,soil,grass,metal,brass,pane,dark,roof,air; };
Palette palette(const Floor &f)
{
    Palette p;
    switch(f.dress) {
    case Garden: p={{152,142,114},{134,124,98},{178,166,134},{120,146,96},{240,236,160},{112,82,58},{78,132,72},{92,70,52},{96,150,74},
                    {90,92,96},{176,140,84},{200,220,210},{40,46,34},{160,150,124},{238,242,230}}; break;
    case Library: p={{98,74,56},{122,94,68},{120,106,96},{150,116,66},{255,214,140},{88,62,44},{70,110,66},{80,62,48},{90,120,70},
                     {80,78,84},{176,140,80},{200,200,210},{34,28,26},{106,92,84},{214,200,178}}; break;
    case Clockwork: p={{72,68,66},{98,90,82},{106,94,86},{186,140,74},{255,154,72},{96,70,50},{80,110,70},{70,60,50},{90,110,70},
                       {84,84,92},{198,152,82},{190,190,200},{30,28,30},{88,80,76},{222,206,186}}; break;
    case Wind: p={{208,206,198},{186,188,192},{216,212,202},{142,170,198},{196,232,255},{140,110,80},{110,150,100},{100,90,80},{120,160,100},
                  {150,154,164},{200,176,120},{230,236,244},{60,64,74},{200,198,192},{255,255,255}}; break;
    case Mirror: p={{222,226,234},{178,186,206},{202,206,218},{150,160,202},{184,222,255},{150,130,110},{120,160,140},{100,90,90},{140,170,150},
                    {170,176,190},{214,196,150},{226,238,250},{70,74,96},{190,194,208},{246,248,255}}; break;
    case Storm: p={{72,78,90},{90,96,110},{82,88,102},{124,106,82},{172,212,255},{90,74,60},{70,100,80},{60,58,60},{70,96,76},
                   {152,106,72},{168,124,80},{180,190,206},{26,30,40},{70,74,86},{192,202,218}}; break;
    default: break;
    }
    if(f.top) p={{204,200,190},{186,182,174},{196,192,184},{230,214,160},{255,240,200},{120,96,70},{100,140,90},{90,80,70},{110,150,90},
                 {160,160,170},{220,190,120},{230,236,244},{70,70,80},{200,196,188},{255,255,255}};
    // The biome's own stone and light run through the hall.
    if(f.look>=0 && f.look<deep_floors::Count) {
        const auto &t=deep_floors::themes[f.look];
        p.wall=blend(p.wall,t.wall,.22f,1.9f);
        p.tile2=blend(p.tile2,t.ground,.25f,1.7f);
        p.trim=blend(p.trim,t.vein,.35f,1.3f);
        p.glow=blend(p.glow,t.glow,.6f);
    }
    if(f.guardian) { const unsigned char dark[3]={p.dark[0],p.dark[1],p.dark[2]}; p.trim=blend(p.trim,dark,.25f); p.air=blend(p.air,dark,.08f); }
    return p;
}
inline bool hallAt(int ax,int ay) { return ax<=HalfX && ay<=HalfY; }
// The thousandth floor: a round platform under the open sky, a low parapet, one tall stone.
M topPart(const Floor &f,int x,int y,int h)
{
    (void)f;
    const int r2=x*x+y*y;
    if(r2>31*31) return K;
    const int r=int(std::sqrt(float(r2)));
    if(h<=0) {
        if(h==0) return (r==10 || r==20)?Trim:(r>=29?Trim:Tile);
        return r<=30+3*h?(h==-1?Underside:Wall):K;
    }
    if(x>=-1 && x<=1 && y>=-1 && y<=1 && h<=14) return h%3==0?Glow:(h==14?Trim:Wall);
    if(r>=29 && r<=30 && h==1) return Rail;
    return h<=20?Open:K;
}
// The round hall of a guardian floor.
M arenaPart(const Floor &f,int x,int y,int h)
{
    const int H=f.height, ax=std::abs(x), ay=std::abs(y), r2=x*x+y*y;
    const int r=int(std::sqrt(float(r2)));
    if(h==0) {
        if(r>=19 && r<=20) return Glow;
        return ((x+y)&1)?Tile:Tile2;
    }
    const bool west=x<-30 && ay<=6 && h<=12, east=x>30 && ay<=13 && h<=18;
    if(r>36 && !west && !east) return Wall;
    if(west && r>36) return h==12?Trim:A;
    if(r<=7 && h==1) return Tile2;
    // Twelve pillars ring the hall.
    if(r>=27 && r<=31) {
        const float a=std::atan2(float(y),float(x))*57.29578f+360.f;
        const float off=std::fmod(a+15.f,30.f)-15.f;
        if(std::fabs(off)*float(r)*.0174533f<=1.3f && !(x>25 && ay<=13) && !(x<-25 && ay<=6))
            return h==H-1?Trim:Wall;
    }
    // A cornice steps the roof down round the edge; an oculus opens the middle to the sky.
    if(h>=H-3 && r>=31) return Roof;
    if(h==H-1 && r>=26 && r<=27) return Trim;
    // The crystal's pedestal before the stair.
    if(x>=39 && x<=41 && y>=-10 && y<=-8 && h==1) return Trim;
    return A;
}
// What stands at (x, y, h) inside a hall of this kind (h 1..height-1, x and y inside the walls).
M fitting(const Floor &f,int x,int y,int h)
{
    const int H=f.height, ax=std::abs(x), ay=std::abs(y);
    // The landing and the stair keep their ends clear.
    if(x<-40 || x>36) return A;
    const unsigned key=f.key;
    switch(f.kind) {
    case Garden: {
        if(ay<=3) return A;   // the middle walk
        const int u=(x+600)%12, v=(y+600)%12, ci=(x+600)/12, cj=(y+600)/12;
        const unsigned cell=mix(key^0x47415244u,ci,cj);
        // Hanging vines from the roof along the walls.
        if((ax>=50 || ay>=35) && mix(key,x,y)%9u==0 && h>=H-1-int(mix(key,y,x)%6u)) return Leaf;
        if((ay==24 || ay==25) && h<=3) return A;   // the rills (cut into the floor)
        if(cell%7u==0 && ax<=36 && ay>=8 && ay<=30) {
            // A tree in the middle of its plot.
            const int dx=u-6,dy=v-6;
            if(dx>=-1 && dx<=0 && dy>=-1 && dy<=0 && h<=9) return Wood;
            const int ch=11,d2=dx*dx+dy*dy+(h-ch)*(h-ch)*2;
            if(h<=H-2 && d2<=20 && h>=7) return Leaf;
            return A;
        }
        // A bed only where its whole plot lies inside the hall's planted middle.
        if(u>=3 && u<=9 && v>=3 && v<=9 && cell%3u!=0 && ci*12-597>=-40 && ci*12-591<=36) {
            if(h==1) return (u==3 || u==9 || v==3 || v==9)?Trim:Soil;
            const unsigned leaf=mix(key^0x4c454146u,x,y);
            if(u==3 || u==9 || v==3 || v==9) return A;
            if(h==2) return leaf%23u==0?Glow:(leaf%4u!=0?Leaf:A);
            if(h==3) return leaf%5u==0?Leaf:A;
        }
        return A;
    }
    case Library: {
        // The reading gallery along the long walls, on wooden posts.
        if(ay>=35 && ay<=38) {
            if(h==9) return Wood;
            if(h==10 && ay==35) return Rail;
            if(ay==35 && (ax%12)==6 && h<9) return Wood;
            return A;
        }
        // Shelf rows, two deep, with a middle aisle and a cross aisle.
        const int row=(x+64)%8;
        if(ax<=38 && (row==0 || row==1) && ay>=6 && ay<=32 && !(ay>=18 && ay<=21)) {
            if(h>=1 && h<=7) {
                if(h==1 || h==7 || ay==6 || ay==32 || ay==17 || ay==22) return Wood;
                return Books;
            }
            if(h==8 && y%6==0) return Glow;   // a candle on the shelf
            return A;
        }
        return A;
    }
    case Clockwork: {
        // The engine in the middle, its core glowing through the casing.
        if(ax<=6 && ay<=6 && h<=10) return ((ax==6 || ay==6) && h>=4 && h<=6)?Glow:(h==10?Trim:Brass);
        // Pistons in two rows.
        static constexpr int px[]={-30,-10,10,30};
        for(int cx:px) for(int cy:{-24,24})
            if(std::abs(x-cx)<=1 && std::abs(y-cy)<=1) return h==12?Glow:(h%4==0?Trim:Metal);
        // Gears on the long walls, a hub of light in each.
        if(ay==38) {
            const bool doorSide=(y>0 && f.north) || (y<0 && f.south);
            for(int gx:{-30,0,30}) {
                if(gx==0 && doorSide) continue;
                const int dx=x-gx,dz=h-12,d2=dx*dx+dz*dz;
                if(d2<=2) return Glow;
                if(d2>=49 && d2<=81) {
                    const float a=std::atan2(float(dz),float(dx));
                    const bool tooth=d2>=72 && std::fmod(a*57.29578f+360.f,30.f)<15.f;
                    return d2<72 || tooth?Brass:A;
                }
                if(d2<49 && (dx==0 || dz==0)) return Metal;
            }
        }
        // Pipes under the roof.
        if(h==H-3 && (ay==8 || ay==16)) return Metal;
        return A;
    }
    case Wind: {
        // The arcade: paired columns and their beams, open to the sky.
        if((ay==30 || ay==31) && ax<=44) {
            if((x+64)%8<=1) return h<=15?Wall:(h<=17?Trim:A);
            return h>=16 && h<=17?Trim:A;
        }
        // Weathered figures on plinths, facing the way up.
        for(int sx:{-24,0,24}) for(int sy:{-18,18}) {
            if(std::abs(x-sx)<=1 && std::abs(y-sy)<=1 && h<=2) return Dark;
            if(x==sx && y==sy && h>=3 && h<=8) return h==8?Trim:Wall;
        }
        return A;
    }
    case Mirror: {
        if(ax<=3 || ay<=3) return A;
        // Panels of polished stone, laid out the same in all four quarters of the hall.
        const int u=ax%12,v=ay%12;
        const unsigned cell=mix(key^0x4d495252u,ax/12,ay/12)%3u;
        const bool panel=(cell==0 && v==6 && u>=2 && u<=9) || (cell==1 && u==6 && v>=2 && v<=9) ||
                         (cell==2 && u>=5 && u<=6 && v>=5 && v<=6);
        if(panel) return h<=12?Pane:(h==13?Trim:A);
        if(h==H-1 && u==0 && v==0) return Glow;
        return A;
    }
    case Storm: {
        // Lightning rods in two rows, glowing at the tip.
        static constexpr int rx[]={-30,-10,10,30};
        for(int cx:rx) for(int cy:{-22,22}) if(x==cx && y==cy) return h<=14?Metal:(h==15?Glow:A);
        // Heavy piers between the storm bays.
        if(ay>=29 && ay<=30 && (x+64)%16<=1) return Wall;
        return A;
    }
    default: return A;
    }
}
// The floor tile (h 0) of a kind, at (x, y).
M tileOf(const Floor &f,int x,int y)
{
    const int ax=std::abs(x),ay=std::abs(y);
    switch(f.dress) {
    case Garden:
        if((ay==24 || ay==25) && x>=-40 && x<=36 && ax%12!=5 && ax%12!=6) return Water;
        return ((x+600)%12<=1 || (y+600)%12<=1 || ay<=3)?Tile:Grass;
    case Library: return (y&1)?Tile:Tile2;
    case Clockwork: return (x%3==0 || y%3==0)?Metal:Tile;
    case Wind: return ((x+y+256)%8<2)?Tile2:Tile;
    case Mirror:
        if(f.kind==Mirror && x>=-40 && x<=36) {
            const int dx=ax-20,dy=ay-20;
            if(dx*dx+dy*dy<=9) return Water;
        }
        if(x==0 || y==0) return Glow;
        return (((x+256)/3+(y+256)/3)&1)?Tile:Tile2;
    case Storm:
        if(ay==12 && x>=-40 && x<=36) return Water;
        return ((x+256)/4+(y+256)/4)%3==0?Tile2:Tile;
    default: return Tile;
    }
}
M floorPart(const Floor &f,int x,int y,int h)
{
    if(f.top) return topPart(f,x,y,h);
    const int H=f.height, ax=std::abs(x), ay=std::abs(y);
    const bool hall=hallAt(ax,ay);
    const bool balcony=ax<=14 && ((f.north && y>HalfY && y<=Balcony) || (f.south && y<-HalfY && y>=-Balcony));
    if(!hall && !balcony) return K;
    if(h<-2 || h>H+1) return K;
    if(balcony) {
        if(h==0) return Tile2;
        if(h==-1) return Wall;
        if(h==-2) return (ay==Balcony || ax==14)?Trim:K;
        if(ay==Balcony || ax==14) return h<=2?(h==2?Trim:Rail):K;
        return K;
    }
    // The slab.
    if(h==0) {
        const bool rim=ax>=HalfX-1 || ay>=HalfY-1;
        if(rim) return Trim;
        if(f.kind==Arena) return arenaPart(f,x,y,0);
        return tileOf(f,x,y);
    }
    if(h==-1) return Wall;
    if(h==-2) return (ax>=HalfX-1 || ay>=HalfY-1)?Trim:Underside;
    // The roof.
    if(h>=H) {
        if(f.kind==Wind) return (ax>=HalfX-1 && h==H)?Trim:K;
        if(f.kind==Garden && ax<=24 && ay<=14) return h==H?(ax==24 || ay==14?Trim:K):K;
        if(f.kind==Arena && x*x+y*y<=36) return K;
        return h==H?Roof:(ax>=HalfX-1 || ay>=HalfY-1?Trim:Roof);
    }
    // The walls.
    if(ax>=HalfX-1 || ay>=HalfY-1) {
        const bool longWall=ay>=HalfY-1;
        // The arch of the stair down (west) and the way up (east).
        if(ax>=HalfX-1 && ay<=4) {
            if(x<0) { if(h<=11) return (ay==4 || h==11)?Trim:Dark; return Wall; }
            if(h>=8 && h<=18) return (ay==4 || h==8 || h==18)?Trim:Dark;
            return Wall;
        }
        if(longWall) {
            const bool door=((y>0 && f.north) || (y<0 && f.south)) && ax<=10 && h<=9;
            if(door) return (ax==10 || h==9)?Trim:Open;
            if(f.kind==Wind) return h<=2?(h==2?Trim:Wall):Open;
            if(f.kind==Storm && (x+64)%16>=4 && (x+64)%16<=11 && h>=3 && h<=12 && ax<=44) return h==3?Trim:Open;
            if(ax%12==0) return Trim;
            if(ax%10==5 && h>=6 && h<=10 && ax<=48) return Open;
            return h==H-1?Trim:Wall;
        }
        if(ay%12==0) return Trim;
        if(ay%10==5 && h>=6 && h<=10 && ay>=10) return Open;
        return h==H-1?Trim:Wall;
    }
    // The landing (west) and the stair up (east).
    if(x>=-54 && x<=-46 && ay<=6) return h==1?Tile2:A;
    if(x>=41 && x<=48 && ay<=4) return h<=x-40?Tile2:A;
    if(x>=49 && ay<=6) return h<=8?Tile2:A;
    if(f.kind==Arena) return arenaPart(f,x,y,h);
    return fitting(f,x,y,h);
}
bool solid(M m) { return m!=K && m!=A && m!=Open && m!=Water; }
Block blockOf(M m,const Palette &p,unsigned grain)
{
    switch(m) {
    case A: return Block(p.air,BlockAir);
    case Open: return airCube;
    case Tile: return Block(shade(p.tile,grain,5),BlockBuilding);
    case Tile2: return Block(shade(p.tile2,grain,5),BlockBuilding);
    case Wall: return Block(shade(p.wall,grain,6),BlockBuilding);
    case Trim: return Block(shade(p.trim,grain,4),BlockBuilding);
    case Glow: return Block(p.glow,13);
    case Wood: return Block(shade(p.wood,grain,6),BlockBuilding);
    case Leaf: return Block(shade(p.leaf,grain,10),BlockLeaves);
    case Soil: return Block(shade(p.soil,grain,6),BlockGround);
    case Grass: return Block(shade(p.grass,grain,8),BlockGrass);
    case Water: return Block(Color(70,132,160),BlockWater);
    case Metal: return Block(shade(p.metal,grain,5),BlockBuilding);
    case Brass: return Block(shade(p.brass,grain,7),BlockBuilding);
    case Books: {
        static const Color spines[]={{132,46,40},{46,70,124},{54,98,58},{120,92,50},{96,52,104},{150,120,70}};
        return Block(shade(spines[grain%6u],grain>>8,10),BlockBuilding);
    }
    case Pane: return Block(shade(p.pane,grain,3),BlockBuilding);
    case Rail: return Block(shade(p.trim,grain,4),BlockBuilding);
    case Dark: return Block(p.dark,BlockBuilding);
    case Roof: return Block(shade(p.roof,grain,5),BlockBuilding);
    case Underside: return Block(shade(p.wall,grain,4),BlockBuilding);
    default: return airCube;
    }
}
// Where a traveler stands at (x, y): above the highest solid part there (relative to the slab).
int standing(const Floor &f,int x,int y)
{
    const int high=f.top?20:f.height-2;
    for(int h=0;h<=high;++h)
        if(solid(floorPart(f,x,y,h)) && !solid(floorPart(f,x,y,h+1)) && !solid(floorPart(f,x,y,h+2))) return h+1;
    return 1;
}
bool walkable(const Floor &f,int x,int y)
{
    const M ground=floorPart(f,x,y,0);
    if(!solid(ground)) return false;
    for(int h=1;h<=3;++h) { const M m=floorPart(f,x,y,h); if(m!=A && m!=Open) return false; }
    return true;
}
long long creatureKey(const Zone &z,int k)
{
    const long long zoneId=(static_cast<long long>(z.m_position[1])*65536+z.m_position[0])*256;
    return 0x4554000000000000LL+zoneId+k;
}
const dungeon_bosses::Body *rosterFoe(int look,int slot,int n)
{
    return dungeon_bosses::foeFor(look,slot,n);
}
void buildFloor(World &w,Zone &z,int n)
{
    const Floor f=floorPlan(towerKey(w.m_generationSeed),n);
    const int cx=z.m_position[0]*256+128, cy=z.m_position[1]*256+128;
    // The land under this floor never wakes: nobody walks there.
    for(auto *s:z.m_spawns) if(s) s->spawnRadius=0.f;
    // High over whatever lies here, clear of its trees.
    int ground=0;
    for(int y=-Balcony-2;y<=Balcony+2;y+=2) for(int x=-HalfX-2;x<=HalfX+2;x+=2)
        ground=(std::max)(ground,columnTop(z.m_fields[(128+y)*256+128+x]));
    const int B=(std::max)(ground+60,112);
    const Palette pal=palette(f);
    const int low=f.top?-10:-2, high=f.top?20:f.height+1;
    std::vector<unsigned char> parts(size_t(high-low+1));
    for(int y=-Balcony;y<=Balcony;++y) for(int x=-HalfX;x<=HalfX;++x) {
        bool any=false;
        for(int h=low;h<=high;++h) { const M m=floorPart(f,x,y,h); parts[size_t(h-low)]=m; any|=m!=K; }
        if(!any) continue;
        Field &column=z.m_fields[(128+y)*256+128+x];
        cover(column,B+low,B+high);
        for(int h=low;h<=high;++h) {
            const M m=M(parts[size_t(h-low)]);
            if(m==K) continue;
            put(column,B+h,blockOf(m,pal,mix(f.key^0x5449u,x*5+h*31,y)));
        }
    }
    // The stations: the stair down at the landing, the stair up, a guardian floor's crystal, words carved into
    // a stone now and then, and the topmost stone.
    auto station=[&](int x,int y,Role role,int type) {
        Zone::Object o;
        o.type=type; o.position=at(cx+x,cy+y,B+standing(f,x,y)); o.rotation=0; o.size={1.5f,1.5f,2.f};
        o.unused38=StationMark|int(role);
        z.m_objects.push_back(o);
    };
    if(f.top) {
        station(-24,3,Leave,StaticObjectLever);
        station(0,-4,Summit,StaticObjectRuneStone);
    } else {
        station(-52,3,Leave,StaticObjectLever);
        station(52,0,Up,StaticObjectLever);
        if(f.guardian) station(40,-9,Attune,StaticObjectRuneStone);
        else if(f.inscription) station(-46,-30,Inscription,StaticObjectStoneTable);
    }
    // Lamps along the walls (the open galleries and the top keep to the daylight).
    const plasma::Vector<3,float> lampColor(pal.glow[0]/255.f,pal.glow[1]/255.f,pal.glow[2]/255.f);
    auto lamp=[&](int x,int y) {
        if(!walkable(f,x,y)) return;
        Zone::Plant p;
        p.position=at(cx+x,cy+y,B+standing(f,x,y));
        p.type=PlantLantern02; p.rotation=float(mix(f.key,x,y)%360u); p.scale=.1f;
        p.flags=1<<PlantFlagEmissive; p.daylight=255.f; p.color=lampColor;
        z.m_plants.push_back(p);
    };
    if(!f.top && f.kind!=Wind) {
        for(int x:{-36,-12,12,36}) { lamp(x,-36); lamp(x,36); }
        lamp(-50,-8); lamp(-50,8); lamp(44,-8); lamp(44,8);
    } else if(f.top) { lamp(-22,-6); lamp(-22,6); }
    // The creatures of the floor's biome: packs at posts across the hall, a guardian in the round hall's middle.
    const Site s=site(w);
    const int level=(std::min)(999,(std::max)(1,s.level)+n);
    int k=0;
    auto dress=[&](Spawn &sp,const dungeon_bosses::Body *body,bool boss) {
        sp.creatureId=creatureKey(z,k++);
        fillAppearance(sp.race,sp.appearance,nullptr);
        w.equip(&sp,true);
        sp.appearance.appearanceFlags&=~(1<<AppearanceFlagMissionLevel);
        const auto budget=guard::scarBudget(n,boss);
        sp.multipliers.hp=budget.hp*(boss?1.8f:1.f);
        sp.multipliers.damage=budget.damage;
        sp.multipliers.armor=budget.defense;
        sp.multipliers.resistance=budget.defense;
        if(body) {
            dungeon_bosses::shapeSpawn(*body,sp);
            if(!boss) { dungeon_bosses::kit(*body,sp); dungeon_bosses::temper(*body,sp); }
        }
    };
    auto add=[&](int x,int y,const dungeon_bosses::Body *body,const deep_floors::Foe *fallback,bool elite) {
        auto *sp=new Spawn;
        sp->position=at(cx+x,cy+y,B+standing(f,x,y));
        sp->hostilityType=HostilityEnemy;
        sp->race=body?body->foe.race:fallback->race;
        sp->level=level; sp->rarity=elite?1:0;
        sp->spawnRadius=84.f;
        sp->rotation=float(mix(f.key,x,y)%360u);
        sp->questZone={n,FoeMark,FoeTag};
        sp->setName(body?body->foe.name:fallback->name);
        z.m_spawns.push_back(sp);
        dress(*sp,body,false);
    };
    if(f.top) return;
    const auto &theme=deep_floors::themes[(std::max)(0,f.look)];
    if(f.guardian) {
        const auto *boss=dungeon_bosses::bossFor(f.look,towerKey(w.m_generationSeed),n);
        auto *sp=new Spawn;
        sp->position=at(cx,cy,B+standing(f,0,0));
        sp->hostilityType=HostilityEnemy;
        sp->race=boss?boss->body.foe.race:theme.keepers[n/Every%3].race;
        sp->level=(std::min)(999,level+2); sp->rarity=2;
        sp->spawnRadius=72.f; sp->rotation=270.f;
        sp->questZone={n,f.look,KeeperTag};
        sp->setName(boss?boss->body.foe.name:theme.keepers[n/Every%3].name);
        z.m_spawns.push_back(sp);
        dress(*sp,boss?&boss->body:nullptr,true);
        for(int i=0;i<2;++i) {
            const auto *body=rosterFoe(f.look,dungeon_bosses::Guard,n+i);
            add(-8,i?9:-9,body,&theme.foes[2],false);
        }
        return;
    }
    // Posts across the hall, never by the landing; more of them, and bigger packs, the higher the floor.
    const int posts=3+(std::min)(3,(n-1)/25), pack=2+(n>=40)+(n>=150);
    std::vector<std::pair<int,int>> chosen;
    for(int probe=0;probe<120 && int(chosen.size())<posts;++probe) {
        const unsigned roll=mix(f.key^0x504f5354u,probe,n);
        const int x=-30+int(roll%62u), y=-30+int((roll>>8)%61u);
        if(!walkable(f,x,y)) continue;
        bool spaced=true;
        for(const auto &c:chosen) if((c.first-x)*(c.first-x)+(c.second-y)*(c.second-y)<14*14) spaced=false;
        if(!spaced) continue;
        chosen.push_back({x,y});
    }
    const bool eliteFloor=n%Every>=7;
    for(size_t p=0;p<chosen.size();++p) {
        static constexpr int around[][2]={{0,0},{2,0},{0,2},{-2,0},{0,-2}};
        for(int m=0;m<pack;++m) {
            int x=chosen[p].first+around[m][0], y=chosen[p].second+around[m][1];
            if(!walkable(f,x,y)) { x=chosen[p].first; y=chosen[p].second; }
            const bool elite=eliteFloor && p==0 && m==0;
            static constexpr int duties[]={dungeon_bosses::Swarm,dungeon_bosses::Ranged,dungeon_bosses::Swarm,dungeon_bosses::Support};
            const int slot=elite?int(dungeon_bosses::Elite):m==0?(p%3==0?int(dungeon_bosses::Brute):int(dungeon_bosses::Hunter)):duties[(m+int(p))%4];
            const auto *body=rosterFoe(f.look,slot,n*7+int(p)*5+m);
            add(x,y,body,&theme.foes[(std::min)(2,slot)],elite);
        }
    }
}

// ---- the climb book (one per traveler, in the world file) -------------------------------------------------------
struct Book {
    unsigned format=0x45544231u;
    int highest=0, attuned=0;
    unsigned kinds=0, relics=0, guardians=0, climbs=0, falls=0;
    Attunements marks;
};
bool valid(const Book &b)
{
    return b.format==0x45544231u && b.highest>=0 && b.highest<=Floors && b.attuned>=0 && b.attuned<=b.highest &&
        b.attuned%Every==0 && b.marks.fits(b.attuned) && !(b.relics>>Relics);
}
std::string bookKey(const unsigned char *seal) { return traveler::key("nova/living-world/tower/v1/",seal); }
struct Session { const World *world=nullptr; int seed=0; std::string name; traveler::Seal seal{}; bool loaded=false; Book book; };
std::map<long long,Session> &sessions() { static std::map<long long,Session> s; return s; }
Session *session(World &w,const Creature &p)
{
    if(p.m_legacySeal==traveler::Seal{} || !w.m_database.isOpen()) return nullptr;
    auto &s=sessions()[p.m_id];
    if(s.world!=&w || s.seed!=w.getSeed() || s.name!=w.getName() || s.seal!=p.m_legacySeal) { s=Session{}; s.world=&w; s.seed=w.getSeed(); s.name=w.getName(); s.seal=p.m_legacySeal; }
    if(!s.loaded) {
        const auto key=bookKey(p.m_legacySeal.data());
        BytesIO data; bool found=false;
        if(key.empty() || !w.m_database.readOptional(key,data,found)) return nullptr;
        s.book=Book{};
        if(found) {
            if(data.size()!=int(sizeof(Book))) return nullptr;
            Book read; data.read(&read,sizeof(read));
            if(!valid(read)) return nullptr;
            // Older books only recorded the most recent crystal. That is the one
            // return the player already owned before the individual marks existed.
            read.marks.remember(read.attuned);
            s.book=read;
        }
        s.loaded=true;
    }
    return &s;
}
bool keep(World &w,const Creature &p,Session &s,const Book &next)
{
    const auto key=bookKey(p.m_legacySeal.data());
    if(key.empty() || !w.m_database.write(key,reinterpret_cast<const char *>(&next),int(sizeof(next)))) return false;
    s.book=next;
    return true;
}
bool keepWithRelic(World &w,Creature &p,Session &s,const Book &next,int index,std::set<Zone *> *changed)
{
    if(index<0)return keep(w,p,s,next);
    const auto key=bookKey(p.m_legacySeal.data());
    if(key.empty())return false;
    std::set<Zone *> placed;
    bool dirty=false;
    const bool saved=w.m_database.writeAtomically([&] {
        w.dropReservedItem(relic(index,p.m_entityData.level),p.m_entityData.position,0.f,1.f,&placed,&p,true);
        if(placed.empty())return false;
        auto *z=*placed.begin();dirty=z->m_modified;z->m_modified=true;
        z->m_items.back().dropDay=-1; // A once-only relic stays on its floor until collected.
        return w.saveZone(z) && w.m_database.write(key,reinterpret_cast<const char *>(&next),int(sizeof(next)));
    });
    if(!saved) {
        if(!placed.empty()){auto *z=*placed.begin();z->m_items.pop_back();z->m_modified=dirty;}
        return false;
    }
    if(changed)changed->insert(*placed.begin());
    s.book=next;
    return true;
}
void chime(const Point &where,int sound,float pitch,float volume,ServerUpdates &out)
{
    ServerUpdates::SoundPacket s{};
    s.position=plasma::Vector<3,float>(where); s.sound=sound; s.volume=volume; s.pitch=pitch;
    out.sounds.push_back(s);
}
ServerUpdates::ScarPassage pageFor(World &w,const Creature &p,int reply,const Point &where)
{
    ServerUpdates::ScarPassage e{};
    e.player=p.m_id; e.worldSeed=w.getSeed(); e.reply=reply; e.position=where;
    return e;
}
bool guardianDown(World &w,const Zone &z)
{
    for(const auto *s:z.m_spawns) if(s && s->questZone[2]==KeeperTag) {
        if(const auto *c=w.creatureByID(s->creatureId)) return c->m_entityData.hp<=0;
        return s->respawnTimeRemaining>0;
    }
    return false;
}
// Where the stair or the crystal sets a traveler down. how: 0 the landing, 1 beside the crystal, 2 the ground hall.
enum How { Landing, AtCrystal, Ground };
bool destination(World &w,int floor,int how,Point &dest,bool &pending)
{
    int zx=0,zy=0;
    Site s;
    if(how==Ground) { s=site(w); if(!s.on) return false; zx=s.zx; zy=s.zy; }
    else floorZone(floor,zx,zy);
    Zone *z=w.zone(zx,zy);
    if(!z) { w.wantZone(zx,zy); pending=true; return false; }
    if(how==Ground) {
        int x=0,y=0; fromUV(s.door,StairFoot+5,0,x,y);
        dest=at(s.x+x,s.y+y,s.grade+1);
        return true;
    }
    const int want=how==AtCrystal?(floor==Floors?Summit:Attune):Leave;
    for(const auto &o:z->m_objects) if(o.unused38==(StationMark|want)) {
        dest=o.position;
        if(how==AtCrystal) { dest[0]-=Fixed(4); dest[1]+=Fixed(4); }
        else { dest[0]+=Fixed(4); dest[1]-=Fixed(3); }
        dest[2]+=Fixed(.2f);
        return true;
    }
    return false;
}
// A streaming request belongs to the station where the traveler made the choice.
struct Station {
    plasma::Vector<3,int> address;
    Point position;
    int tag=0;
    bool same(const Station &o) const {return address==o.address && position==o.position && tag==o.tag;}
};
struct Wait { const World *world=nullptr; long long player=0; traveler::Seal seal{}; int seed=0, floor=0, how=0; Station source; unsigned long long since=0,next=0; };
bool besideStation(World &w,Creature &p,const Station &station) {
    const auto &a=station.address;auto *z=w.zone(a[0],a[1]);
    if(!z || a[2]<0 || a[2]>=int(z->m_objects.size()))return false;
    const auto &o=z->m_objects[size_t(a[2])];
    return o.unused38==station.tag && o.position==station.position && w.canTouch(p.sightPosition(),o,5.f);
}
std::vector<Wait> &waits() { static std::vector<Wait> list; return list; }
bool travel(World &w,Creature &p,int floor,int how,const Station &source,ServerUpdates &out,unsigned long long since=0);
void hold(World &w,Creature &p,int floor,int how,const Station &source,ServerUpdates &out,unsigned long long since)
{
    const unsigned long long now=GetTickCount64();
    Wait wait; wait.world=&w; wait.player=p.m_id; wait.seal=p.m_legacySeal; wait.seed=w.getSeed(); wait.floor=floor; wait.how=how; wait.source=source;
    wait.since=since?since:now; wait.next=now+250;
    waits().push_back(wait);
    if(!since) chime(p.m_entityData.position,SoundGate,.72f,.45f,out);
}
bool travel(World &w,Creature &p,int floor,int how,const Station &source,ServerUpdates &out,unsigned long long since)
{
    auto &queue=waits();
    for(auto it=queue.begin();it!=queue.end();) {
        if(it->world!=&w || it->player!=p.m_id){++it;continue;}
        if(it->seal==p.m_legacySeal && it->seed==w.getSeed() && it->source.same(source) && it->floor==floor && it->how==how)return false;
        it=queue.erase(it);
    }
    Point dest; bool pending=false;
    if(!destination(w,floor,how,dest,pending)) {
        if(pending) hold(w,p,floor,how,source,out,since);
        else out.scarPassages.push_back(pageFor(w,p,WaitingPage,p.m_entityData.position));
        return false;
    }
    Session *s=session(w,p);
    if(!s) return false;
    auto &body=p.m_entityData;
    const int from=floorOfZone(int(body.position[0])/BlocksPerZone,int(body.position[1])/BlocksPerZone);
    auto arrive=[&]() { body.position=dest; body.velocity={0,0,0}; body.acceleration={0,0,0}; p.m_fallStartHeight=float(dest[2]); };
    if(how==Ground) {
        arrive();
        auto e=pageFor(w,p,LeavePage,dest); e.move=1; e.depth=from;
        out.scarPassages.push_back(e);
        chime(dest,SoundGate,.62f,.5f,out);
        return true;
    }
    Book b=s->book;
    unsigned flags=how==AtCrystal?unsigned(ByCrystal):0u;
    if(floor==1 && !b.climbs) flags|=FirstClimb;
    if(floor==1) ++b.climbs;
    if(floor>b.highest) { b.highest=floor; flags|=NewHighest; }
    const Floor f=floorPlan(towerKey(w.m_generationSeed),floor);
    const unsigned bit=1u<<f.kind;
    if(!(b.kinds&bit)) { b.kinds|=bit; flags|=NewKind; }
    if((flags || floor==1) && !keep(w,p,*s,b)) {
        out.scarPassages.push_back(pageFor(w,p,WaitingPage,body.position));
        return false;
    }
    arrive();
    auto e=pageFor(w,p,ArrivePage,dest);
    e.move=1; e.depth=floor; e.deepest=b.highest; e.anchor=b.attuned; e.layer=f.kind; e.archiveDone=f.look;
    e.discoveries=flags;
    out.scarPassages.push_back(e);
    chime(dest,how==AtCrystal?SoundMagic02:SoundGate,how==AtCrystal?.7f:.84f,.5f,out);
    return true;
}
}

unsigned towerKey(int generationSeed) { return mix(unsigned(generationSeed)^0x544f5752u,11,7); }

// One tower per world, 7.6 to 10 km out from the first village, never toward the Crown's road, on dry,
// fairly level country a long way from any town's middle (a scenery record's far corner).
Site site(World &w)
{
    if(!world(w)) return Site{};
    std::lock_guard<std::mutex> hold(siteLock());
    auto &cache=siteCache();
    if(cache.seed==w.m_generationSeed) return cache.site;
    Site found, fallback;
    const unsigned key=towerKey(w.m_generationSeed);
    for(int k=0;k<48 && !found.on;++k) {
        const unsigned h=mix(key,k,0x53495445);
        const double angle=double(h%3600u)*.1*3.14159265358979/180.;
        const double reach=7600.+double((h>>12)%2400u);
        const int px=wollay::StarterX+int(std::cos(angle)*reach), py=wollay::StarterY+int(std::sin(angle)*reach);
        if(px<4096 || py<4096) continue;
        // The Crown's west road runs from the first village to the middle of the world.
        if(std::abs(py-wollay::WorldMidpoint)<3200 && px>wollay::StarterX-3000) continue;
        Site c;
        c.zx=(px/BlocksPerSceneryRecord)*8+1; c.zy=(py/BlocksPerSceneryRecord)*8+1;
        c.x=c.zx*256+128; c.y=c.zy*256+128; c.key=key;
        const float middle=w.terrainHeight(c.x,c.y,nullptr);
        if(middle<=10.f) continue;
        float lowest=middle,highest=middle;
        for(int i=0;i<8;++i) {
            const double a=double(i)*.785398;
            const float g=w.terrainHeight(c.x+int(std::cos(a)*70.),c.y+int(std::sin(a)*70.),nullptr);
            lowest=(std::min)(lowest,g); highest=(std::max)(highest,g);
        }
        c.grade=int(std::lround(middle))+2;
        const int dx=wollay::StarterX-c.x, dy=wollay::StarterY-c.y;
        c.door=std::abs(dx)>=std::abs(dy)?(dx>0?0:2):(dy>0?1:3);
        c.level=wollay::encounterLevel(w.m_generationSeed,c.x,c.y,0,false,true);
        c.on=true;
        if(!fallback.on) fallback=c;
        if(lowest>6.f && highest-lowest<=36.f) found=c;
    }
    cache.seed=w.m_generationSeed;
    cache.site=found.on?found:fallback;
    return cache.site;
}

void build(World &w,Zone &z)
{
    if(!world(w) || !w.m_hasMarketWard || (!w.m_client && !w.shownWorld())) return;
    const int n=floorOfZone(z.m_position[0],z.m_position[1]);
    if(n>0) { buildFloor(w,z,n); return; }
    // The tower's own zone (a scenery record's second zone in each axis: other zones need no site at all).
    if(z.m_position[0]%8!=1 || z.m_position[1]%8!=1) return;
    const Site s=site(w);
    if(s.on && z.m_position[0]==s.zx && z.m_position[1]==s.zy) buildTower(w,z,s);
}

void operate(World &w,Zone &zone,Creature &player,const Interaction &use,ServerUpdates &out,std::set<Zone *> *changed)
{
    if(w.m_client || !world(w) || player.m_entityData.hostilityType!=HostilityPlayer || player.m_entityData.hp<=0 ||
       use.position[2]<0 || use.position[2]>=int(zone.m_objects.size())) return;
    const auto &object=zone.m_objects[size_t(use.position[2])];
    if(!tagged(object.unused38) || !w.canTouch(player.sightPosition(),object,5.f)) return;
    // The use is signed with the traveler's seal (WollayHome signHomeAction), as the Scar's are.
    if(player.m_legacySeal==traveler::Seal{}) {
        traveler::Seal seal{};
        std::memcpy(seal.data(),use.homeOwner,seal.size());
        if(seal==traveler::Seal{}) return;
        std::memcpy(player.m_legacySeal.data(),use.homeOwner,seal.size());
    }
    if(std::memcmp(use.homeOwner,player.m_legacySeal.data(),player.m_legacySeal.size()) ||
       use.position[0]!=zone.m_position[0] || use.position[1]!=zone.m_position[1])return;
    const Station source{use.position,object.position,object.unused38};
    Session *s=session(w,player);
    if(!s) return;
    Book b=s->book;
    const int role=roleOf(object.unused38);
    const int here=floorOfZone(zone.m_position[0],zone.m_position[1]);
    const unsigned key=towerKey(w.m_generationSeed);
    switch(role) {
    case Door: travel(w,player,1,Landing,source,out); return;
    case Crystal:
        if(use.homeRevision==ChooseFloor) {
            if(std::memcmp(use.homeOwner,player.m_legacySeal.data(),player.m_legacySeal.size())!=0 ||
               use.pickupKey>unsigned(Floors) || !b.marks.has(int(use.pickupKey)))return;
            travel(w,player,int(use.pickupKey),AtCrystal,source,out);return;
        }
        if(b.attuned>0) {
            auto e=pageFor(w,player,FloorsPage,object.position);
            b.marks.pack(e.depth,e.deepest);
            e.layer=zone.m_position[0];e.archiveDone=zone.m_position[1];e.anchor=use.position[2];
            out.scarPassages.push_back(e);chime(object.position,SoundMagic02,.72f,.35f,out);return;
        }
        out.scarPassages.push_back(pageFor(w,player,CrystalPage,object.position));
        chime(object.position,SoundMagic02,.5f,.3f,out);
        return;
    case Tally: {
        rubbings::Sheet sheet;
        const bool available=rubbings::read(w.m_database,player.m_legacySeal,key,sheet);
        if(use.homeRevision==rubbings::Request) {
            if(!available || use.pickupKey>=unsigned(rubbings::Count))return;
            const auto &r=sheet.entries[use.pickupKey];
            if(!r.floor)return;
            auto page=pageFor(w,player,RubbingPage,object.position);
            page.depth=r.floor;page.deepest=r.day;page.layer=int(use.pickupKey);page.move=use.position[2]+1;
            out.scarPassages.push_back(page);return;
        }
        auto e=pageFor(w,player,TallyPage,object.position);
        const TallyRecord marks{b.highest,b.attuned,int(b.marks.floors().size()),b.climbs,b.kinds,b.relics};
        marks.write(e,use.position[2]);e.discoveries=available?rubbings::Listed|sheet.mask():0;
        out.scarPassages.push_back(e);
        return;
    }
    case Leave:
        if(here>0) travel(w,player,0,Ground,source,out);
        return;
    case Up: {
        if(here<=0 || here>=Floors) return;
        const Floor f=floorPlan(key,here);
        if(f.guardian && b.attuned<here && !guardianDown(w,zone)) {
            auto e=pageFor(w,player,SealedPage,object.position); e.depth=here;
            out.scarPassages.push_back(e);
            chime(object.position,SoundLever,.6f,.4f,out);
            return;
        }
        travel(w,player,here+1,Landing,source,out);
        return;
    }
    case Attune: {
        if(here<=0 || here%Every) return;
        auto e=pageFor(w,player,AttunePage,object.position); e.depth=here;
        if(b.attuned>=here) {
            e.move=2;
            if(b.marks.remember(here)) {
                if(!keep(w,player,*s,b)){
                    out.scarPassages.push_back(pageFor(w,player,WaitingPage,object.position));return;
                }
                e.move=3;
            }
        } else if(!guardianDown(w,zone)) e.move=1;
        else {
            b.attuned=here;b.marks.remember(here);++b.guardians;
            if(b.highest<here) b.highest=here;
            const int relicIndex=relicAt(here);
            if(relicIndex>=0 && !(b.relics&(1u<<relicIndex))) {
                b.relics|=1u<<relicIndex;
                e.archiveDone=relicIndex+1;
            }
            if(!keepWithRelic(w,player,*s,b,e.archiveDone?relicIndex:-1,changed)) {
                out.scarPassages.push_back(pageFor(w,player,WaitingPage,object.position)); return;
            }
            e.move=0;
            chime(object.position,SoundMagic02,.62f,.65f,out);
        }
        if(e.move!=1) player.m_entityData.hp=player.maxHP();
        e.anchor=b.attuned;
        out.scarPassages.push_back(e);
        return;
    }
    case Inscription: {
        auto e=pageFor(w,player,WordsPage,object.position);
        const Floor f=floorPlan(key,here);
        const int index=rubbings::verse(f);
        if(index<0)return;
        rubbings::Sheet::Entry first;
        e.archiveDone=rubbings::press(w.m_database,player.m_legacySeal,key,here,w.m_day,first)?1:-1;
        e.depth=here;e.layer=f.kind;e.discoveries=unsigned(index%3);
        out.scarPassages.push_back(e);
        return;
    }
    case Summit: {
        if(here!=Floors) return;
        auto e=pageFor(w,player,TopmostPage,object.position); e.depth=Floors;
        const int relicIndex=Relics-1;
        if(!(b.relics&(1u<<relicIndex))) {
            b.relics|=1u<<relicIndex;
            e.archiveDone=relicIndex+1;
        }
        // Earlier climbers already hold the stone. Visiting again binds their return without issuing a second relic.
        if(e.archiveDone || !b.marks.has(Floors) || b.attuned!=Floors) {
            b.highest=b.attuned=Floors;b.marks.remember(Floors);
            if(!keepWithRelic(w,player,*s,b,e.archiveDone?relicIndex:-1,changed)) {
                out.scarPassages.push_back(pageFor(w,player,WaitingPage,object.position)); return;
            }
        }
        chime(object.position,SoundMagic02,.45f,.6f,out);
        out.scarPassages.push_back(e);
        return;
    }
    default: return;
    }
}

void step(World &w,const std::list<Creature *> &players,ServerUpdates &out)
{
    (void)players;
    auto &list=waits();
    if(list.empty() || w.m_client) return;
    const unsigned long long now=GetTickCount64();
    // Process each original request once. A retry can append a new request at the end.
    size_t remaining=list.size();
    for(size_t i=0;remaining>0;--remaining) {
        if(list[i].world!=&w) { ++i; continue; }
        const Wait wait=list[i];
        Creature *p=w.creatureByID(wait.player);
        if(!p || p->m_legacySeal!=wait.seal || w.getSeed()!=wait.seed || p->m_entityData.hp<=0 || now-wait.since>25000) {
            if(p && p->m_legacySeal==wait.seal && w.getSeed()==wait.seed && now-wait.since>25000) out.scarPassages.push_back(pageFor(w,*p,WaitingPage,p->m_entityData.position));
            list.erase(list.begin()+std::ptrdiff_t(i));
            continue;
        }
        if(now<wait.next) { ++i; continue; }
        if(!besideStation(w,*p,wait.source)){list.erase(list.begin()+std::ptrdiff_t(i));continue;}
        list.erase(list.begin()+std::ptrdiff_t(i));
        travel(w,*p,wait.floor,wait.how,wait.source,out,wait.since);   // holds again if the floor is still not there
    }
}

void forget(World &w)
{
    auto &pending=waits();
    pending.erase(std::remove_if(pending.begin(),pending.end(),[&](const Wait &q){return q.world==&w;}),pending.end());
    auto &books=sessions();
    for(auto it=books.begin();it!=books.end();) {
        if(it->second.world==&w)it=books.erase(it);else ++it;
    }
}

void guardianFell(World &w,const Creature &dead,ServerUpdates &out)
{
    if(w.m_client || !world(w) || dead.m_entityData.questZone[2]!=KeeperTag) return;
    const int n=dead.m_entityData.questZone[0];
    if(n<=0 || n>Floors) return;
    int zx=0,zy=0;
    floorZone(n,zx,zy);
    for(auto &entry:w.m_creatures) {
        Creature *p=entry.second;
        if(!p || p->m_entityData.hostilityType!=HostilityPlayer || p->m_entityData.hp<=0) continue;
        const auto &pos=p->m_entityData.position;
        if(int(pos[0])/BlocksPerZone!=zx || int(pos[1])/BlocksPerZone!=zy) continue;
        auto e=pageFor(w,*p,GuardianPage,dead.m_entityData.position);
        e.depth=n; e.archiveDone=dead.m_entityData.questZone[1];
        out.scarPassages.push_back(e);
    }
    chime(dead.m_entityData.position,SoundMagic02,.4f,.8f,out);
}

bool revival(World &w,const Point &position,Point &out)
{
    if(!world(w) || !floorOfZone(int(position[0])/BlocksPerZone,int(position[1])/BlocksPerZone)) return false;
    const Site s=site(w);
    if(!s.on) return false;
    if(!w.zone(s.zx,s.zy)) w.generateZone(s.zx,s.zy);
    int x=0,y=0;
    fromUV(s.door,StairFoot+5,0,x,y);
    out=at(s.x+x,s.y+y,s.grade+1);
    return true;
}

Item relic(int index,int level)
{
    Item i;
    const int r=std::clamp(index,0,Relics-1);
    const bool ring=r%2==0;
    i.category=static_cast<unsigned char>(ring?ItemCategoryRing:ItemCategoryNeck);
    i.id=0;
    i.material=static_cast<unsigned char>(r%3==2?ItemMaterialGold:ItemMaterialSilver);
    i.modifier=RelicMark+unsigned(r);
    i.rarity=ItemRarityYellow;
    i.level=static_cast<short>(std::clamp(level,1,32000));
    return i;
}
const wchar_t *relicNameAt(int index)
{
    static constexpr const wchar_t *names[Relics]={L"Windstep Ring",L"Stairwarden's Locket",L"Ring of Climbing Ivy",
        L"The Quiet Page",L"Clockheart Ring",L"Gallery Wind Locket",L"Mirrorglass Ring",L"Stormcatch Locket",
        L"Cloudstep Ring",L"The Long Climb",L"Ring of Thin Air",L"Skyhook Pendant",L"Ring of No Ground",
        L"Starward Locket",L"Ring of the Far Floor",L"Last Window Pendant",L"Ring of the Count",L"The Topmost Stone"};
    return index>=0 && index<Relics?names[index]:nullptr;
}
const wchar_t *relicName(const Item &i)
{
    if(i.modifier<RelicMark || i.modifier>=RelicMark+unsigned(Relics)) return nullptr;
    const int index=int(i.modifier-RelicMark);
    const Item pattern=relic(index,1);
    if(i.category!=pattern.category || i.id!=pattern.id || i.material!=pattern.material) return nullptr;
    return relicNameAt(index);
}
const wchar_t *label(int tag)
{
    switch(roleOf(tag)) {
    case Door: return L"Climb the Tower's stair";
    case Crystal: return L"Touch the attunement crystal";
    case Tally: return L"Read the climbers' marks";
    case Up: return L"Climb to the next floor";
    case Leave: return L"Take the long stair down";
    case Attune: return L"Attune to this floor";
    case Inscription: return L"Read the carved words";
    case Summit: return L"Touch the topmost stone";
    default: return L"";
    }
}
const wchar_t *kindName(int kind)
{
    static constexpr const wchar_t *names[]={L"The Hanging Gardens",L"The Silent Stacks",L"The Clockwork Halls",
        L"The Wind Galleries",L"The Mirror Halls",L"The Storm Floors",L"The Round Hall",L"The Open Top"};
    return kind>=0 && kind<=Top?names[kind]:L"";
}
int onFloor(World &w,const Point &position)
{
    if(!world(w)) return 0;
    const int zx=int(position[0])/BlocksPerZone, zy=int(position[1])/BlocksPerZone;
    const int n=floorOfZone(zx,zy);
    if(!n) return 0;
    const int x=int(position[0])-zx*256-128, y=int(position[1])-zy*256-128;
    return std::abs(x)<=Reach && std::abs(y)<=Reach?n:0;
}
bool floorMusic(World &w,const Point &position,int &look,int &tier)
{
    const int n=onFloor(w,position);
    if(!n) return false;
    const Floor f=floorPlan(towerKey(w.m_generationSeed),n);
    look=f.look; tier=(n>=10)+(n>=50)+(n>=150);
    return true;
}
bool place(World &w,const Point &position,std::wstring &placeName,std::wstring &detail)
{
    if(!world(w)) return false;
    if(const int n=onFloor(w,position)) {
        const Floor f=floorPlan(towerKey(w.m_generationSeed),n);
        placeName=kindName(f.kind);
        detail=L"The Endless Tower  /  Floor "+std::to_wstring(n);
        return true;
    }
    const int zx=int(position[0])/BlocksPerZone, zy=int(position[1])/BlocksPerZone;
    if(zx%8!=1 || zy%8!=1) return false;
    const Site s=site(w);
    if(!s.on || zx!=s.zx || zy!=s.zy) return false;
    const int x=int(position[0])-s.x, y=int(position[1])-s.y, h=int(position[2])-s.grade;
    if(octagon(x,y)>Apron+10 || h<-4 || h>Crown) return false;
    placeName=octagon(x,y)<HallR && h>=0 && h<=HallH?L"The Hall of First Steps":L"The Endless Tower";
    detail=L"";
    return true;
}
}}
