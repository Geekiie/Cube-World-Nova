#include "cube/Zone.h"
#include "../overrides/wollay-quests/landmark_details.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>

using namespace cube;
namespace sh=cube::landmarks::shape;
using Vec=plasma::Vector<3,float>;
struct Grid {
    static constexpr int R=124,H=180;
    std::vector<unsigned char> cells;
    Grid():cells((2*R+1)*(2*R+1)*H) {}
    size_t ix(int u,int v,int h) const { return ((u+R)*(2*R+1)+v+R)*H+h; }
    void put(int u,int v,int h,int m) {
        if(std::abs(u)<=R && std::abs(v)<=R && h>=0 && h<H && m!=sh::Keep)
            cells[ix(u,v,h)]=m==sh::Clear?0:m;
    }
    void feature(int,int,int,int,int) {}
    int get(int u,int v,int h) const {
        return std::abs(u)<=R && std::abs(v)<=R && h>=0 && h<H ? cells[ix(u,v,h)] : 0;
    }
};
static void check(bool ok,const char *why){if(!ok){puts(why);std::exit(1);}}
int main() {
    auto zone=std::make_unique<Zone>();
    for(int kind=0;kind<5;++kind) {
        Grid g;sh::Site s;s.base=kind==2?75:kind==3?66:25;s.a=kind==2?55:80;
        s.b=s.base+25;s.key=0x31415926;
        auto ground=[&](int,int v){return kind==3?70-int(std::lround(48.*std::exp(-double(v*v)/2600.))):20;};
        switch(kind){
            case 0: sh::tree(s,ground,g);break;
            case 1: sh::stair(s,ground,g);break;
            case 2: sh::keep(s,ground,g);break;
            case 3: check(sh::span(s,ground,g),"bridge must span this valley");break;
            case 4: sh::bones(s,ground,g);break;
        }
        auto get=[&](int u,int v,int h){
            const int m=g.get(u,v,h); if(!m)return Block(plasma::Vector<3,unsigned char>(0,0,0),BlockAir);
            auto c=sh::color(m,sh::hash3(s.key,u,v,h));
            return Block(plasma::Vector<3,unsigned char>(c.r,c.g,c.b),BlockBuilding);
        };
        int hits=0,tu=0,tv=0,th=0;
        for(int u=-86;u<=86;++u)for(int v=-90;v<=90;++v)for(int h=0;h<Grid::H-1;++h){
            if(!g.get(u,v,h) || g.get(u,v,h+1) || g.get(u,v,h+2))continue;
            if(landmark_details::detail(kind,u,v,h-s.base,s.a,get(u,v,h))){++hits;tu=u;tv=v;th=h;}
        }
        check(hits>0,"generator produced no exposed study surface");
        zone->m_landmark=kind;zone->m_landmarkX=8400000;zone->m_landmarkY=8400000;
        zone->m_landmarkA=s.a;zone->m_landmarkBase=s.base;
        for(int turn=0;turn<4;++turn){
            zone->m_landmarkTurn=turn;
            int dx=tu,dy=tv;
            if(turn==1){dx=tv;dy=-tu;}if(turn==2){dx=-tu;dy=-tv;}if(turn==3){dx=-tv;dy=tu;}
            const int x=zone->m_landmarkX+dx,y=zone->m_landmarkY+dy;
            bool cover=false;
            auto ray=[&](int wx,int wy,int wz){
                if(wx!=x || wy!=y) return get(0,0,-1);
                if(cover && wz==th+1) return Block(plasma::Vector<3,unsigned char>(0,0,0),BlockRock);
                return get(tu,tv,wz);
            };
            auto see=[&](int z,float dz){return landmark_details::study(*zone,x,y,z,Vec(.5f,.5f,.5f),Vec(0,0,dz),ray);};
            check(see(th+2,-1),"visible detail");check(!see(th+15,-1),"too far");cover=true;
            check(!see(th+2,-1),"occluded");
        }
        printf("Landmark %d: %d exposed detail voxels, four rotations, range and occlusion passed.\n",kind,hits);
    }
}
