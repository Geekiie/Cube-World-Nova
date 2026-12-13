// Standalone check of release decisions and title layout. No client or installer launch.
#include "cube/TitleUpdate.h"
#include <cstdio>
using namespace cube::title_update;
#define CHECK(expr) do { if(!(expr)) { std::printf("Failed line %d: %s\n",__LINE__,#expr); return 1; } } while(false)
int main(int argc,char**) {
    const std::string fp(64,'a');
    const std::string manifest="{\n\"format\": 1,\n\"built\": \"2026-12-13 00:00:01\",\n\"fingerprint\": \""+fp+"\",\n\"files\":{";
    const char *old="Cube World Nova - Living World 2.2.221, built 2026-12-12 23:59:59";
    CHECK(newer(old,manifest));
    CHECK(newer("Cube World Nova 2.2.221 dev build 2026-12-13 00:00:00",manifest));
    CHECK(!newer("Cube World Nova 2.2.221 dev build 2026-12-13 00:00:02",manifest));
    CHECK(!newer("Cube World Nova - Living World 2.2.221, built 2026-12-13 00:00:01",manifest));
    CHECK(!newer("",manifest) && !newer(old,"") && !newer(old,manifest.substr(0,80)));
    CHECK(!newer(old,"<!DOCTYPE html>") && !newer("alpha, built 2026-11-31 00:00:00",manifest));
    CHECK(!timestamp("2026-12-13 24:00:01") && !timestamp("2026-02-29 00:00:00"));
    for(int width:{640,800,1024,1280,1366,1920,2560,3840}) {
        const int height=width*3/4;
        const float scale=(std::max)(1.f,(std::min)(3.f,width/1040.f));
        const auto p=place(width,height,scale);
        CHECK(p.x>0 && p.y>height*.65f && p.x+p.w<(width-256*scale)/2 && p.y+p.h<height);
        CHECK(p.contains(p.x+p.w/2,p.y+p.h/2));
        CHECK(!p.contains(p.x-1,p.y+1) && !p.contains(p.x+p.w,p.y+1));
        CHECK(!p.contains(p.x+1,p.y-1) && !p.contains(p.x+1,p.y+p.h));
    }
    std::puts("Passed date comparisons, malformed responses and eight button layouts.");
    if(argc>1) {
        // In an isolated directory with an old synthetic NOVA-VERSION.txt.
        CHECK(!available.load());
        start();
        for(int i=0;i<250 && !available.load();++i)Sleep(100);
        CHECK(available.load());
        std::puts("The live GitHub check offered an update for the old fixture.");
    }
}
