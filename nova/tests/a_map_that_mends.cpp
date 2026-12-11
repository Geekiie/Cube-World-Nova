// File-format fixture. Uses real zlib and the shipped map parser without starting the application.
#include "cube/ChartTileCache.h"
#include "cube/WorldMap.h"
#include <cstdio>
#include <cstdlib>
using namespace cube;
static void check(bool ok,const char *name){if(!ok){std::fprintf(stderr,"Failed: %s\n",name);std::exit(1);}}
static void word(BytesIO &b,int val){b.write(&val,4);}
int main(){
    using namespace chart_cache;
    const Point size(3,2,1),marker(8345678,8345001,-13);
    std::vector<char> raw(18);for(int i=0;i<18;++i)raw[i]=char(i*7);
    std::vector<char> zipped;compress(raw,zipped);
    BytesIO old;word(old,1);word(old,-3);old.write(&size,sizeof(size));word(old,int(zipped.size()));old.write(zipped.data(),int(zipped.size()));
    auto good=old;word(good,1);good.write(&marker,sizeof(marker));
    good.m_offset=0;Sheet saved;
    check(sheet(good,1,saved) && saved.datum==-3 && saved.shape.voxels==raw && saved.marks.front()==marker,"complete terrain and precise markers");
    old.m_offset=0;check(sheet(old,1,saved) && saved.marks.empty() && saved.shape.voxels==raw,"old tile without marker section");
    good.m_offset=0;good.m_data.pop_back();check(!sheet(good,1,saved) && saved.marks.empty() && saved.shape.voxels==raw,"short marker tail preserves previous result");
    auto shortStream=zipped;shortStream.pop_back();
    std::vector<char> keep={'k'};check(!decompress(shortStream,keep) && keep.size()==1 && keep[0]=='k',"interrupted compressed stream leaves no partial model");
    check(!decompress(zipped,keep,raw.size()-1) && keep.size()==1,"dimensions limit expanded colors");
    check(decompress(zipped,keep,raw.size()) && keep.size()==19 && keep.back()==raw.back(),"valid append after failure");
    BytesIO blank;word(blank,1);word(blank,0);const Point noShape(0,0,0);blank.write(&noShape,sizeof(noShape));word(blank,0);blank.m_offset=0;
    check(sheet(blank,1,saved) && saved.shape.voxels.empty() && saved.marks.empty(),"empty discovery sheet");
    BytesIO clipped;clipped.m_data=shortStream;check(!clipped.tryDecompress() && clipped.size()==0 && clipped.m_offset==0,"buffer does not publish partial bytes");
    ZoneTile tile;tile.m_flags=(1<<ZoneTileVisited)|(1<<ZoneTileBuilt);
    check(tile.needsTerrain(false),"first cache attempt");
    tile.m_cacheUnavailable=true;tile.m_needsRebuild=true;
    check(!tile.needsTerrain(false) && tile.needsTerrain(true) && tile.wasVisited(),"bad distant tile yields its turn and retries on arrival");
    std::puts("PASS original and current tiles, stored elevations, markers, interrupted color streams, exact voxel length, empty chart and rollback.");
    return 0;
}
