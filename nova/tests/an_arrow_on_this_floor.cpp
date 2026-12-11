#include "cube/WollayAtlas.h"
#include "cube/BytesIO.h"
#include <cwchar>
#include <cstdio>
#include <cstdlib>
using namespace cube;using namespace wollay;
static void check(bool v,const char *m){if(!v){std::fprintf(stderr,"%s\n",m);std::exit(1);}}
int main(){
    Survey s;const Survey::Tile low={52,48,5},upper={52,48,12};
    check(editArrow(s,low,-1,2) && s.arrows[low]==2 && !editArrow(s,low,-1,0),"draw once");
    check(editArrow(s,upper,-1,6) && editArrow(s,low,2,0),"turn on selected floor");
    check(!editArrow(s,low,2,-1) && !editArrow(s,low,0,0),"stale erase or unchanged heading");
    check(editArrow(s,low,0,-1) && !s.arrows.count(low) && s.arrows[upper]==6,"explicit erase");
    for(int i=0;int(s.arrows.size())<PencilLimit;++i)s.arrows[{2*i,20,3}]=1;
    check(!editArrow(s,low,-1,3) && editArrow(s,upper,6,4),"full page still turns");
    check(std::wcscmp(arrowBearing(compassBearing(0)),L"south")==0 && std::wcscmp(arrowBearing(compassBearing(180)),L"north")==0,"native facing directions");
    std::puts("PASS: draw, turn, stale edit, separate floors, explicit erasure, full map and standing compass bearings.");
}
