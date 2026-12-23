#include "cube/InterfaceLayout.h"
#include "cube/SkillTreeWorld.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
using namespace cube;
using namespace cube::skill_tree;

static void check(bool pass, const char *message, int w, int h, int id=0)
{
    if (pass) return;
    std::fprintf(stderr,"FAIL %s at %dx%d (id %d)\n",message,w,h,id);
    std::exit(1);
}

int main()
{
    const int screens[][2] = {{640,480},{800,600},{803,525},{1024,768},{1280,720},{1366,768},
                              {1550,865},{1600,900},{1920,1080},{1920,1200},{2560,1440},{3440,1440},{3840,2160}};
    int count=0;
    const auto *all=catalog(count);
    for (auto &screen : screens) {
        const float w=float(screen[0]), h=float(screen[1]);
        const float k=alpha_layout::menuScale(w,h);
        check(k>0 && 460*k<=w-23 && 616*k<=h-23,"settings",w,h);
        if (h>=850) check(k>1.f,"fixed title scale",w,h);
        for (float left : {260.f,350.f,430.f}) {
            auto layout=alpha_layout::spread(w,h,left);
            const float s=layout.scale;
            check(layout.side>=10 && layout.side+(left+9.f)*s<=layout.bagX,"side page",w,h);
            check(layout.bagX+alpha_layout::BagWidth*s<=w-10 && layout.top>=47*s,"bag or tabs",w,h);
            check(layout.top+alpha_layout::SpreadHeight*s<=h-(std::min)(112.f,.18f*h)+1,"gear hits HUD",w,h);
            const float pitch=std::round(40.f*s)+5.f*s;
            check(int((alpha_layout::BagHeight-40-30)*s/pitch)==5,"five full rows",w,h);
            check(int((alpha_layout::BagWidth-10)*s/pitch)==8,"eight columns",w,h);
            check(10*s+7*pitch+std::round(40*s)<=(alpha_layout::BagWidth-30)*s,"scroll overlap",w,h);
        }
        const auto adapter=alpha_layout::spread(w,h,350.f,true);
        check(adapter.side>=10 && adapter.side+350<adapter.bagX && adapter.bagX+400*adapter.scale<=w-10,
              "fixed identifier or adapter panel",w,h);
        for (int jobs : {0,1,4,18}) {
            const auto page=alpha_layout::journal(w,h,k,jobs,true);
            check(page.width<=w-23 && page.height<=h-23,"journal edges",w,h);
            if (jobs==0) {
                check(std::fabs(page.detailInset-14*k)<.01f && page.height<210*k,"empty journal",w,h);
                check((58+32+34)*k<page.height-56*k,"empty message hits footer",w,h);
            } else check(page.width-page.detailInset-14*k>400*k,"journal details",w,h);
        }
        const float canvasW=(std::min)(1020*k,w-24)-238*k, canvasH=(std::min)(680*k,h-24)-150*k;
        for (bool notice : {false,true}) {
            for(int i=0;i<count;++i) {
                const auto &n=all[i];
                const float pitch=alpha_layout::tierPitch(canvasH,k,tierRows(n.tree),notice);
                const float size=44.f*pitch/70.f;
                const float radius=size*(ultimateNode(n)?.62f:n.kind==KindKeystone?.56f:.5f);
                const float sx=(std::min)(104*k,canvasW/5.4f);
                const float x=std::floor((canvasW+70*k-4*sx)*.5f)+n.col*sx;
                const float y=std::floor((notice?64:34)*k)+n.row*pitch+.5f*size;
                check(x-radius>70*k && x+radius<canvasW-2,"tier labels or edge",w,h,n.id);
                check(y-radius>(notice?34*k:2) && y+radius<canvasH-2,"banner or cropped skill",w,h,n.id);
            }
        }
    }
    std::printf("Vanilla menu geometry passed at %zu sizes for %d skills with and without notices.\n",
                sizeof(screens)/sizeof(screens[0]),count);
}
