// Standalone storage and world-card fixture. Runs in its own temporary directory.
#include "cube/WorldCard.h"
#include "cube/Database.h"
#include "cube/PersonalMap.h"
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <vector>

using namespace cube;
using namespace world_card;
static void check(bool condition,const char *name) {
    if(!condition){std::fprintf(stderr,"Failed: %s\n",name);std::exit(1);}
}
static BytesIO tile(bool withVoxels) {
    BytesIO b;
    int head[]={25,withVoxels?2:0,withVoxels?2:0,withVoxels?1:0};
    b.write(head,sizeof(head));
    if(withVoxels){int len=3;b.write(&len,sizeof(len));b.write("xyz",len);}
    return b;
}
int main() {
    const Visit stop{500,580,-12,8,18,Cavern,2,Living};
    for(bool voxels:{false,true}) {
        auto b=tile(voxels);
        check(!read(b).valid(),"old chart has no fabricated note");
        append(b,stop);auto v=read(b);
        check(v.matches(500,580,-12) && !v.matches(501,580,-12) && !v.matches(500,580,-13),"return position");
        check(v.place()==L"Town cavern, floor 3" && v.time()==L"Day 9, dusk" && v.layout==Living,"descriptive card");
        auto truncated=b;truncated.m_data.pop_back();
        check(!read(truncated).valid(),"truncated record");
        auto extra=b;extra.write("x",1);check(!read(extra).valid(),"trailing corruption");
        if(voxels){int invalid=2147483647;std::memcpy(b.data()+16,&invalid,4);check(!read(b).valid(),"oversized tile");}
    }
    Visit invalid=stop;invalid.hour=24;check(!invalid.valid(),"bad clock");
    invalid=stop;invalid.x=BlocksPerWorld;check(!invalid.valid(),"bad position");
    Layout layout=Seas;
    const std::string file="card-fixture.db";
    // Per-run temporary directory provided by the fixture harness.
    check(!std::filesystem::exists(file) && !savedLayout(file,layout) && !std::filesystem::exists(file),"browsing missing world creates no save");
    Database db;bool ward=false,compact=false,living=false;
    check(db.openWorld(file,ward,compact,living) && living,"scratch world");
    check(savedLayout(file,layout) && layout==Seas,"sea generation markers");
    char revision=6;check(db.write("nova/living-world/market-territories",&revision,1),"older revision");
    check(savedLayout(file,layout) && layout==Living,"older living geography");
    check(db.erase("nova/living-world/layout") && savedLayout(file,layout) && layout==Original,"Alpha generation");
    check(db.write("empty",nullptr,0),"empty blob");BytesIO empty;
    check(db.read("empty",empty) && empty.size()==0,"zero-byte copy");
    auto a=tile(false);append(a,stop);
    const std::string alice(32,'1'),bob(32,'2');PersonalMap chart;
    check(chart.bind(db,alice,4,"",false) && chart.writePreview(db,alice,4,a),"private chart written");
    BytesIO result;
    check(PersonalMap::readPreview(db,alice,4,result) && read(result).matches(500,580,-12),"saved chart returned");
    check(!PersonalMap::readPreview(db,bob,4,result) && !PersonalMap::readPreview(db,alice,5,result),"character and seed isolation");
    db.close();
    std::puts("PASS old, truncated and damaged chart records, signed elevations, exact saved position, private charts and read-only geography lookup.");
    return 0;
}
