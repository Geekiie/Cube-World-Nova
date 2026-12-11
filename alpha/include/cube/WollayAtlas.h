#pragma once
#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <tuple>
#include <utility>

namespace cube {
class BytesIO;
class World;
class GameController;
namespace wollay {
enum FloorColor : unsigned char { StoneFloor=1, BlueWater, OrangeLava };
// 2.2.8 underground chart: the same one-byte tile value (save layout unchanged) carries the
// floor's own colour. 4..219: the top block's colour in a 6x6x6 palette (walls already
// darkened when recorded); 220..246: a lit block in a 3x3x3 palette; 252 a stair tread,
// 253 where the floor's keeper was seen. 1..3 are the old grey/water/lava tiles.
constexpr unsigned char PaletteFirst=4, LitFirst=220, StairMark=252, KeeperMark=253;
// 2.2.226 (the player: "maroon squares on the dungeon map that aren't maroon in game", the dark-brown roads did
// not show): the 216 palette tiles are 6 brightness steps x 12 hues x 3 saturations instead of a 6 x 6 x 6
// RGB cube, whose 40-step channels turned browns into maroon or olive and dark browns into grey. A tile keeps
// its hue to within 15 degrees; old tiles are re-charted as they are seen again (recordVisible).
// Patch 701: the palest step is .05, not .10: a hueless grey takes hue 0 (red), and at .10 grey stone drew as
// faint maroon again.
inline unsigned char paletteCode(int r,int g,int b) {
    static const float values[6]={.16f,.27f,.39f,.53f,.69f,.87f},sats[3]={.05f,.30f,.55f};
    const float R=r/255.f,G=g/255.f,B=b/255.f;
    const float mx=(std::max)({R,G,B}),mn=(std::min)({R,G,B}),d=mx-mn;
    float h=0.f;
    if(d>1e-4f) {
        if(mx==R)h=60.f*((G-B)/d);else if(mx==G)h=60.f*((B-R)/d+2.f);else h=60.f*((R-G)/d+4.f);
        if(h<0.f)h+=360.f;
    }
    const float s=mx>1e-4f?d/mx:0.f;
    int vi=0,si=0;
    for(int i=1;i<6;++i)if(std::fabs(values[i]-mx)<std::fabs(values[vi]-mx))vi=i;
    for(int i=1;i<3;++i)if(std::fabs(sats[i]-s)<std::fabs(sats[si]-s))si=i;
    const int hi=int(h/30.f+.5f)%12;
    return static_cast<unsigned char>(PaletteFirst+vi*36+hi*3+si);
}
// The colour of a palette tile (k = code - PaletteFirst).
inline void paletteRgb(int k,int &r,int &g,int &b) {
    static const float values[6]={.16f,.27f,.39f,.53f,.69f,.87f},sats[3]={.05f,.30f,.55f};
    const float v=values[(k/36)%6],s=sats[k%3],h=float((k/3)%12)*30.f;
    const float c=v*s,x=c*(1.f-std::fabs(std::fmod(h/60.f,2.f)-1.f)),m=v-c;
    float R=0,G=0,B=0;
    switch(int(h/60.f)%6){case 0:R=c;G=x;break;case 1:R=x;G=c;break;case 2:G=c;B=x;break;case 3:G=x;B=c;break;case 4:R=x;B=c;break;default:R=c;B=x;break;}
    r=int((R+m)*255.f+.5f);g=int((G+m)*255.f+.5f);b=int((B+m)*255.f+.5f);
}
inline unsigned char litCode(int r,int g,int b) {
    auto q=[](int c){return c<128?0:c<208?1:2;};
    return static_cast<unsigned char>(LitFirst+q(r)*9+q(g)*3+q(b));
}
inline bool paletteTile(unsigned char v) { return v>=PaletteFirst && v<LitFirst; }
inline bool litTile(unsigned char v) { return v>=LitFirst && v<LitFirst+27; }
struct Survey {
    // Sparse explored tiles use two-block horizontal spacing and the actual
    // floor height, so a corridor over another corridor remains distinguishable.
    using Tile=std::tuple<int,int,int>;
    std::map<Tile,unsigned char> tiles;
    unsigned revision=0; // in memory only: bumped whenever a tile changes (chart cache)
    std::map<Tile,unsigned char> arrows;
    bool graveArmed=true,fallMarked=false;
    bool hasDeath=false;
    int deathX=0,deathY=0,deathZ=0;
};
struct ChartBough {int x,y,ground,low,top;unsigned rgb;unsigned char floorCode;};
using Atlas=std::map<std::pair<int,std::string>,Survey>;
bool underRoof(World &world,int x,int y,int z);
// pass 0..3 covers an interleaved quarter of the columns round (x,y) (one per call).
void recordVisible(World &world,Survey &survey,int x,int y,int z,int pass=-1);
// 2.2.222 (the player: the underground map should reveal in chunks like the overworld one): charts every
// floor column of the 32-block chart cell (cellX,cellY), the overworld map's reveal unit, on the
// floor at height z, with no sight line. False while part of the cell's land is not loaded yet.
constexpr int CaveCell=32;
bool recordCell(World &world,Survey &survey,int cellX,int cellY,int z);
// Marks a sighting at (tx,ty,tz) when it is in the line of sight from (x,y,z); an older mark
// of the same code within 64 blocks is replaced.
void recordSighting(World &world,Survey &survey,int x,int y,int z,int tx,int ty,int tz,unsigned char code);
constexpr int PencilLimit=4096;
enum class PencilResult { Drawn, Turned, Erased, Full };
int compassBearing(float yaw);
bool pencilFooting(World &world,int x,int y,double feet,Survey::Tile &place);
PencilResult pencil(Survey &survey,const Survey::Tile &tile,int bearing);
void recordFall(Survey &survey,int x,int y,int z);
void revisitGrave(Survey &survey,double x,double y,double z);
bool hasPencil(const Atlas &atlas);
void writePencil(BytesIO &out,const Atlas &atlas);
void readPencil(BytesIO &in,Atlas &atlas);
void saveAtlas(BytesIO &out,const Atlas &atlas);
void loadAtlas(BytesIO &in,Atlas &atlas);
bool updateMap(GameController &game);
void paintMap(GameController &game,bool large);
void paintChartGround(GameController &game);
void markDeath(GameController &game);
// 2.2.15: a way the traveler has learned of (a fallen keeper's opened shaft, the last floor's archive):
// a stair mark on the chart at (x,y) on the floor whose ground is z, kept in the saved atlas.
void markWay(GameController &game,int x,int y,int z);
void paintGrave(GameController &game,bool fullMap);
}
}
