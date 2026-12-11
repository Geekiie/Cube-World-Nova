#include "cube/Sprite.h"
#include "cube/Database.h"
#include "cube/VoxelPayload.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>
using namespace cube;
using Voxel=plasma::Vector<3,unsigned char>;
static void check(bool ok,const char *why){if(!ok){std::fprintf(stderr,"Failed: %s\n",why);std::exit(1);}}
static void file(const char *path,int x,int y,int z,const std::vector<unsigned char> &bytes){
    std::ofstream out(path,std::ios::binary);const int dims[]={x,y,z};
    out.write(reinterpret_cast<const char*>(dims),12);
    if(!bytes.empty())out.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());
}
int main(){
    Sprite sprite(nullptr,false);sprite.m_deferMesh=true;
    file("hand.cub",2,2,1,{255,0,0, 0,0,255, 55,66,77, 0,255,0});
    sprite.load("hand.cub",nullptr,false);
    check(sprite.sizeX()==2 && sprite.m_markers[SpriteMarkerRed].size()==1 &&
          sprite.m_markers[SpriteMarkerGreen].front()==plasma::Vector<3,int>(1,1,0) &&
          sprite.voxel(0,1,0)==Voxel(55,66,77) && !sprite.m_showMarkers,"native attachment colours and voxel order");
    file("hand.cub",2,2,1,{1,2,3});sprite.load("hand.cub",nullptr,true);
    check(sprite.voxel(0,1,0)==Voxel(55,66,77) && !sprite.m_showMarkers,"incomplete replacement keeps model and marker visibility");
    sprite.load("missing.cub",nullptr,true);check(!sprite.m_showMarkers && sprite.sizeY()==2,"missing model stays intact");
    sprite.setVoxels(2,2,1,sprite.m_voxels,true);
    check(sprite.m_showMarkers && sprite.m_markers[SpriteMarkerRed].empty() && sprite.voxel(0,1,0)==Voxel(55,66,77),"self-sourced replacement");
    file("hand.cub",2,1,1,{5,6,7,8,9,10});sprite.load("hand.cub",nullptr,false);
    check(sprite.sizeY()==1 && sprite.voxel(1,0,0)==Voxel(8,9,10),"fresh whole mesh");
    check(voxel_payload::matches(2,3,4,84) && !voxel_payload::matches(2,3,4,85) &&
          !voxel_payload::count(50000,2,1) && !voxel_payload::count(32767,32767,32767),"shape and payload agree");
    Database db;check(db.open("models.db"),"scratch copy of the owned archive");
    auto audit=[&](const char *list,Database *archive) {
        std::ifstream lines(list,std::ios::binary);std::string name;int count=0;unsigned long long total=0;
        while(std::getline(lines,name)) {
            if(name.empty())continue;
            Sprite sample(nullptr,false);sample.m_deferMesh=true;sample.load(name,archive,true);
            const auto n=voxel_payload::count(sample.sizeX(),sample.sizeY(),sample.sizeZ());
            if(!n || !sample.m_voxels){std::fprintf(stderr,"Unreadable model: %s\n",name.c_str());std::exit(1);}
            total+=n;++count;
        }
        check(count>0,"indexed models");std::printf("%s: %d models, %llu voxels.\n",list,count,total);return count;
    };
    audit("alpha-models.txt",&db);audit("loose-models.txt",nullptr);db.close();
    std::puts("PASS: owned and loose voxel models, native marker order, file replacement and deferred loading without a graphics device.");
}
