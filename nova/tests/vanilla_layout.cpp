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
                              {1550,865},{1600,900},{1781,977},{1904,995},{1920,1080},{1920,1200},{2560,1440},{3440,1440},{3840,2160}};
    int count=0;
    const auto *all=catalog(count);
    for (auto &screen : screens) {
        const float w=float(screen[0]), h=float(screen[1]);
        const float k=alpha_layout::menuScale(w,h);
        check(k>0 && k<=1 && 460*k<=w-15 && 616*k<=h-15,"settings",w,h);
        if (h>=850) check(k==1 && alpha_layout::logoScale(w,h)>1.f,"enlarged title text",w,h);
        for (float left : {0.f,350.f,430.f}) {
            auto layout=alpha_layout::spread(w,h,left,0.f,true,false);
            const float s=layout.scale;
            if (left) check(layout.left>=7.99f && layout.left+(left+9.f)*s<=layout.bagX,"side page",w,h);
            check(layout.bagX+alpha_layout::BagWidth*s<=w-7.99f && layout.top>=47*s,"bag or tabs",w,h);
            check(layout.gearTop+388*layout.gearScale<=h-(std::min)(96.f,.10f*h)+1,"gear hits HUD",w,h);
            check(layout.top+625*s<=h-5 && std::fabs(layout.top+285*s-screen[1]/2)<.01f,"recipe or midpoint",w,h);
            if (screen[0]/2>=200+left+10+8 && h>=720)
                check(s==1 && layout.bagX==screen[0]/2-200 && layout.top==screen[1]/2-285 &&
                      layout.left==layout.bagX-left-10 && layout.right==layout.bagX+410 &&
                      layout.gearTop==screen[1]/2+10,"Alpha layout",w,h);
            const float pitch=std::round(40.f*s)+5.f*s;
            check(int((285*s-40*s-20*s+.01f)/pitch)==5,"five full rows",w,h);
            check(int((alpha_layout::BagWidth-10)*s/pitch)==8,"eight columns",w,h);
            check(10*s+7*pitch+std::round(40*s)<=(alpha_layout::BagWidth-30)*s,"scroll overlap",w,h);
        }
        const auto adapter=alpha_layout::spread(w,h,0,350.f,true,true);
        check(adapter.bagX>=7.99f && adapter.right+350<=w-7.99f && adapter.bagX+400*adapter.scale<adapter.right,
              "fixed identifier or adapter panel",w,h);
        for (int jobs : {0,1,4,18}) {
            const auto page=alpha_layout::journal(w,h,k,jobs,true);
            check(page.width<=w-23 && page.height<=h-23,"journal edges",w,h);
            if (jobs==0) {
                check(std::fabs(page.detailInset-14*k)<.01f && page.height<210*k,"empty journal",w,h);
                check((58+32+34)*k<page.height-56*k,"empty message hits footer",w,h);
            } else check(page.width-page.detailInset-14*k>400*k,"journal details",w,h);
        }
        for(int mode:{0,1,2,3}) {
            const bool beside=mode!=0, split=mode==1, fixed=mode==3;
            const auto layout=alpha_layout::spread(w,h,split?300.f:660.f,beside?350.f:0.f,beside,fixed);
            const auto page=alpha_layout::book(w,h,layout,beside,split);
            const float scale=page.k;
            check(page.x>=7.99f && page.y>=7.99f && page.treeX+350*scale<=w-7.99f &&
                  page.y+460*scale<=h-7.99f,"skill pages",w,h);
            check(page.x+300*scale<page.treeX,"sheets overlap",w,h);
            if (!beside && w>=1200 && h>=720)
                check(page.x==screen[0]/2-510 && page.y==layout.top && scale==1,"native skill panel",w,h);
            if (beside) {
                check(page.x+300*scale<layout.bagX && page.y==layout.top,"skills cover bag",w,h);
                if(split) {
                    check(page.treeX>layout.bagX+400*scale,"branches cover bag",w,h);
                    if (w>=1200 && h>=720)
                        check(layout.bagX==screen[0]/2-200 && scale==1,"native centered inventory",w,h);
                } else {
                    check(page.treeX+350*scale<layout.bagX,"branches cover bag at shop",w,h);
                    check(layout.right+(fixed?350:350*scale)<=w-7.99f,"shop off screen",w,h);
                }
            }
            for(int i=0;i<count;++i) {
                const auto &n=all[i];
                const float x=page.nodeX(n.col), y=page.nodeY(n.row);
                check(x>=page.treeX+66*scale && x+35*scale<=page.treeX+346*scale,"tier labels or edge",w,h,n.id);
                check(y>=page.y+50*scale && y+35*scale<=page.y+390*scale,"heading or footer",w,h,n.id);
            }
        }
    }
    std::printf("Vanilla menu geometry passed at %zu sizes for %d skills with and without the inventory.\n",
                sizeof(screens)/sizeof(screens[0]),count);
}
