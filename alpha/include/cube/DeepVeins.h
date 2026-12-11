#pragma once
// 2.2.8 mining: ore and gem veins in the rock faces of the town lands (revision-7 worlds,
// Zone::m_cavernLandscape). Each floor's grid is divided into 26-block cells; about one cell
// in five (one in four below the first floor) holds a vein at the foot of a wall or cliff,
// away from the settlement, camps, trails, water and the keeper's den. A vein is a seam of
// coloured stone in the face (drawn by CavernLandscapeRender.inl) and one of Alpha's own
// deposits standing against it (TownDepths addPopulation). The habitat decides whether a vein
// is metal or gem; the floor's depth decides which metal or stone the deposit is. Everything
// is a pure function of the grid, so the client and the host draw and place the same veins.
#include "cube/CavernRelief.h"
#include "cube/RaceIds.h"
#include <array>
#include <memory>
#include <vector>

namespace cube { namespace deep_veins {
namespace L=caverns::landscape;
constexpr int Cell=26, Reach=3;
enum Kind : unsigned char { Metal, Gem };
// 2.2.15: rich, a lode a pocket of the land was given (L::Lode spots, CavernLandscape.inl): a denser seam,
// more ore at its foot and a richer deposit.
struct Site { short x=0,y=0; signed char ground=0; unsigned char kind=Metal,biome=0; bool valid=false,rich=false; };
struct Veins {
    const L::Grid *grid=nullptr; unsigned seed=0; int theme=-1,form=-1,look=-1; bool top=false; int x0=0,y0=0,w=0,h=0;
    int cw=0,ch=0; std::vector<Site> cells;
};
inline bool quiet(const L::Cell &c) {
    if(!(c.flags&L::Open) || (c.flags&(L::Kept|L::Pad|L::Lair|L::Wet|L::Shore|L::Tunnel)))return false;
    if(c.more&(L::Town|L::Street|L::Rail|L::Camp|L::Trail))return false;
    // 2.2.12: never on a deck, an ice sheet or a lava bed (CavernLayouts.inl).
    if(c.under!=-128 || (c.deco&L::DecoMaterial)==L::DecoLava || (c.deco&L::DecoMaterial)>=L::DecoIceSheet)return false;
    return c.water==-128 || c.water<=c.ground;
}
// The share of the habitat's veins that are gem rather than metal (crystal quarry most).
inline int gemShare(int biome) {
    constexpr int share[6]={58,14,30,16,24,36};
    return share[biome<0||biome>5?0:biome];
}
inline Site find(const L::Grid &G,int ci,int cj,bool top) {
    Site s;
    const unsigned h=caverns::hash(G.seed^0xd1e9a5u,ci,cj);
    const bool landscaped=!G.landCover.empty();
    if(int(h%100u)>=(landscaped?(top?27:31):(top?20:26)))return s;
    const int cx=G.x0+ci*Cell+4+int((h>>8)%unsigned(Cell-8)),cy=G.y0+cj*Cell+4+int((h>>16)%unsigned(Cell-8));
    for(int r=0;r<=8 && !s.valid;++r)
        for(int dy=-r;dy<=r && !s.valid;++dy)for(int dx=-r;dx<=r;++dx) {
            if(std::max(std::abs(dx),std::abs(dy))!=r)continue;
            const int x=cx+dx,y=cy+dy;
            const auto &c=G.at(x,y);
            if(!quiet(c) || c.roof-c.ground<5)continue;
            bool face=false,busy=false;
            for(int ny=-1;ny<=1;++ny)for(int nx=-1;nx<=1;++nx) {
                const auto &n=G.at(x+nx,y+ny);
                if(n.more&(L::Town|L::Street|L::Camp))busy=true;
                if((nx==0)!=(ny==0) && (!(n.flags&L::Open) || n.ground>=c.ground+4))face=true;
            }
            if(!face && landscaped && !busy){
                // Low outcrops on the shoulder of an explored way can expose the same ore
                // as a sheer wall. Leave the actual tread clear.
                bool shoulder=false,rise=false;
                for(const auto &step:{std::array<int,2>{1,0},{-1,0},{0,1},{0,-1}}){
                    const auto &adj=G.at(x+step[0]*2,y+step[1]*2);
                    rise|=(adj.flags&L::Open) && std::abs(adj.ground-c.ground)>=1;
                    for(int d:{3,6,9}){
                        const int xx=x+step[0]*d,yy=y+step[1]*d;
                        if(G.inside(xx,yy) && !G.lanes.empty() && G.lanes[(yy-G.y0)*G.w+xx-G.x0])shoulder=true;
                    }
                }
                face=rise && shoulder;
            }
            if(!face || busy)continue;
            bool clear=L::distanceToLair(G,x,y)>G.lairR+10;
            for(int k=0;k<G.camps && clear;++k)
                if(std::abs(x-G.camp[k].x)<=14 && std::abs(y-G.camp[k].y)<=14)clear=false;
            if(!clear)continue;
            s.valid=true;s.x=short(x);s.y=short(y);s.ground=c.ground;
            s.biome=static_cast<unsigned char>(std::clamp(int(c.biome),0,5));
            s.kind=int((h>>24)%100u)<gemShare(s.biome)+(top?0:10)?Gem:Metal;
            break;
        }
    return s;
}
// The veins of one grid, built once and kept per thread (a few grids, the floors of a town).
inline const Veins &of(const L::Grid &G) {
    struct Held {std::array<std::shared_ptr<Veins>,16> slot;int next=0;};
    thread_local Held held;
    for(auto &v:held.slot)
        if(v && v->grid==&G && v->seed==G.seed && v->theme==G.theme && v->form==G.form && v->look==G.look && v->top==G.top &&
           v->x0==G.x0 && v->y0==G.y0 && v->w==G.w && v->h==G.h)return *v;
    auto v=std::make_shared<Veins>();
    v->grid=&G;v->seed=G.seed;v->theme=G.theme;v->form=G.form;v->look=G.look;v->top=G.top;v->x0=G.x0;v->y0=G.y0;v->w=G.w;v->h=G.h;
    v->cw=(G.w+Cell-1)/Cell;v->ch=(G.h+Cell-1)/Cell;
    v->cells.resize(std::size_t(v->cw*v->ch));
    if(!G.scar)
        for(int j=0;j<v->ch;++j)for(int i=0;i<v->cw;++i)v->cells[std::size_t(j*v->cw+i)]=find(G,i,j,G.top);
    // 2.2.15: the lodes of the land's pockets take their cell's place (one vein a cell, as before).
    if(!G.scar)for(const auto &q:G.spots) {
        if(q.kind!=L::Lode || !G.inside(q.x,q.y))continue;
        const int i=(q.x-G.x0)/Cell,j=(q.y-G.y0)/Cell;
        if(i<0 || j<0 || i>=v->cw || j>=v->ch)continue;
        Site s;s.valid=true;s.rich=true;s.x=q.x;s.y=q.y;s.ground=G.at(q.x,q.y).ground;
        s.biome=static_cast<unsigned char>(std::clamp(int(G.at(q.x,q.y).biome),0,5));
        s.kind=q.owner?Gem:Metal;
        v->cells[std::size_t(j*v->cw+i)]=s;
    }
    held.slot[std::size_t(held.next)]=v;held.next=(held.next+1)%int(held.slot.size());
    return *v;
}
// The vein whose seam may reach the column (x,y), if any.
inline const Site *veinNear(const Veins &v,int x,int y) {
    if(v.cells.empty())return nullptr;
    const int i0=(x-Reach-v.x0)/Cell,i1=(x+Reach-v.x0)/Cell,j0=(y-Reach-v.y0)/Cell,j1=(y+Reach-v.y0)/Cell;
    for(int j=std::max(0,j0);j<=std::min(v.ch-1,j1);++j)for(int i=std::max(0,i0);i<=std::min(v.cw-1,i1);++i) {
        const auto &s=v.cells[std::size_t(j*v.cw+i)];
        if(s.valid && std::abs(x-s.x)<=Reach && std::abs(y-s.y)<=Reach)return &s;
    }
    return nullptr;
}
// The seam drawn in the rock at (x,y,h): 0 none, 1 metal body, 2 metal fleck, 3 gem body, 4 gem glint.
// Only the face of the wall or cliff the deposit stands against, from one to five blocks over
// the deposit's ground, thinning out three blocks away.
inline int seam(const Site &s,const L::Grid &G,int x,int y,int h) {
    const int d=std::max(std::abs(x-s.x),std::abs(y-s.y));
    if(d>Reach || h<=s.ground || h>s.ground+5)return 0;
    const auto &c=G.at(x,y);
    if((c.flags&L::Open) && c.ground<s.ground+3)return 0;   // the open floor itself stays plain
    const unsigned k=caverns::hash(G.seed^0x5ea4u,x*7+h,y*5-h);
    const int density=s.rich?(d<=1?90:d==2?70:40):(d<=1?72:d==2?46:22);
    if(int(k%100u)>=density)return 0;
    if(s.kind==Gem)return (k>>8)%4u==0?4:3;
    return (k>>8)%5u==0?2:1;
}
// Which deposit stands at a vein on floor f: shallow floors mostly iron and a little silver,
// deeper ones silver and gold; gems climb from emerald and sapphire to ruby and diamond.
// The Stillwater habitat leans to sapphire and ice crystal, the cinder country to gold, the
// vault to silver.
inline int deposit(const Site &s,int floor,unsigned seed) {
    const unsigned r=caverns::hash(seed^0x0de5u,s.x,s.y)%100u;
    const int f=std::max(0,floor);
    if(s.kind==Metal) {
        int silver=f==0?18:f<=2?34:36,gold=f==0?2:f<=2?14:f<=4?28:36;
        if(s.biome==4)gold+=12;
        if(s.biome==5)silver+=12;
        if(s.rich){gold+=16;silver+=10;}   // 2.2.15: a pocket's lode
        if(int(r)<gold)return RaceGoldDeposit;
        if(int(r)<gold+silver)return RaceSilverDeposit;
        return (s.biome==1 && r%7u==0)?RaceSandstoneDeposit:RaceIronDeposit;
    }
    if(s.biome==2 && r<22)return RaceIceCrystalDeposit;
    const int tier=f==0?0:f<=2?1:f<=4?2:3;
    constexpr int table[4][4]={ // emerald, sapphire, ruby, diamond (cumulative percent)
        {64,100,100,100},{36,72,98,100},{14,46,86,100},{0,24,68,100}};
    const int roll=int(caverns::hash(seed^0x6e3u,s.y,s.x)%100u)+(s.biome==2?-12:0)+(s.rich?22:0);
    if(roll<table[tier][0])return RaceEmeraldDeposit;
    if(roll<table[tier][1])return RaceSapphireDeposit;
    if(roll<table[tier][2])return RaceRubyDeposit;
    return RaceDiamondDeposit;
}
}} // namespace cube::deep_veins
