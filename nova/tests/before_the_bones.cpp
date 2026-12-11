// Runs in a temporary directory with an independent SQLite database.
#include "WorldLandmarks.cpp"
#include "landmark_details.h"
#include <cstdlib>
#include <memory>
using namespace cube;
namespace {
using P=plasma::Vector<3,Fixed>;
using V=plasma::Vector<3,float>;
void expect(bool ok,const char *why){if(!ok){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}}
Zone &patch(World &w,int x,int y) {
    const int zx=x/256,zy=y/256;
    if(!w.getRegion(zx/64,zy/64))w.m_regions[zx/64][zy/64]=new Region;
    auto &slot=w.getRegion(zx/64,zy/64)->m_zones[zx%64][zy%64];
    if(!slot) {slot=new Zone;slot->m_position={zx,zy};}
    auto &f=slot->m_fields[(y%256)*256+x%256];
    f.m_groundZ=2;f.m_baseZ=2;f.resize(1,0);f.m_blocks[0]=Block({68,90,52},BlockGrass);
    return *slot;
}
void shore(World &w,int turn,unsigned key) {
    using namespace landmarks;
    namespace fs=fossil_shore;
    Frame frame{128,128,turn};auto &z=patch(w,128,128);
    z.m_landmark=BoneField;z.m_landmarkX=128;z.m_landmarkY=128;z.m_landmarkTurn=turn;z.m_landmarkBase=2;
    for(int u=fs::West-2;u<=fs::East+2;++u)for(int v=fs::South-2;v<=fs::North+2;++v) {
        auto q=frame.at(u,v);patch(w,q.u,q.v);
    }
    ZoneGround surface{w,z,frame};Footprint touched{z,frame};
    const auto keep=frame.at(-28, -34);
    Zone::Object camp;camp.size={4,4,2};camp.rotation=0;camp.type=StaticObjectCampfire;camp.position={Fixed(keep.u)+.5f,Fixed(keep.v)+.5f,Fixed(3)};
    auto *objects=w.getCellObjects(keep.u/8,keep.v/8);objects->emplace_back(&camp,plasma::Vector<3,int>(0,0,0));
    oldShore(w,z,frame,surface,touched,key);
    int count[5]{};int hits[5]{};
    for(int u=fs::West;u<=fs::East;++u)for(int v=fs::South;v<=fs::North;++v) {
        const auto q=frame.at(u,v);
        if(std::abs(q.u-keep.u)<=4 && std::abs(q.v-keep.v)<=4)continue;
        const auto mark=fs::layer(key,u,v);
        if(mark==fs::Turf)continue;
        const int depth=mark==fs::Small || mark==fs::Broad?1:0;
        const auto block=w.getBlock(q.u,q.v,2-depth,nullptr);
        expect(block.blockType()==BlockRock && w.getBlock(q.u,q.v,3-depth,nullptr).blockType()==BlockAir,"real one-step surface");
        ++count[mark];
        if(mark==fs::Silt)continue;
        int trace=0;
        auto sample=[&](int x,int y,int h){return w.getBlock(x,y,h,nullptr);};
        landmark_details::study(z,q.u,q.v,5,V(.5f,.5f,.3f),V(0,0,-1),sample,&trace);
        expect(trace==mark,"visible pigment at the physical tread");++hits[mark];
        auto covered=[&](int x,int y,int h){return h==4?Block({62,71,50},BlockGrass):sample(x,y,h);};
        landmark_details::study(z,q.u,q.v,6,V(.5f,.5f,.3f),V(0,0,-1),covered,&trace);
        expect(trace==0,"first solid occludes impression");
        landmark_details::study(z,q.u,q.v,22,V(.5f,.5f,.3f),V(0,0,-1),sample,&trace);
        expect(trace==0,"too far to read");
    }
    expect(touched.count>200 && hits[fs::Broad]>50 && hits[fs::Small]>24 && hits[fs::Ripple]>12,"two scales of tracks and a ripple bed");
    expect(w.getBlock(keep.u,keep.v,2,nullptr).blockType()==BlockGrass,"existing camp keeps its ground");
    objects->clear();
}
}
int main(){
    for(int t=0;t<4;++t){auto w=std::make_unique<World>(nullptr,false);shore(*w,t,unsigned(t));}
    int different=0;
    for(int u=-58;u<-16;++u)for(int v=-47;v<10;++v)different+=fossil_shore::layer(0,u,v)!=fossil_shore::layer(3,u,v);
    expect(different>120,"other shore has its own strides");
    std::puts("PASS four rotations and seed variations, real floors and object protection, visible traces at both scales, mineral color, opaque walls and range.");
}
