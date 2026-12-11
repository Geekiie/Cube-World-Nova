#include "cube/NovaDialogMenu.h"
#include <cstdio>
#include <cstdlib>
using namespace cube;
namespace menu=cube::dialog_menu;
static void check(bool ok,const char *why) {
    if(!ok){std::fprintf(stderr,"Failed: %s\n",why);std::exit(1);}
}
int main() {
    menu::Menu m;m.open=true;
    for(int i=0;i<17;++i){menu::Choice c;c.id=100+i;c.label=L"Ask";m.choices.push_back(c);}
    m.choices.front().enabled=false;m.choices[6].enabled=false;m.choices.back().enabled=false;
    check(menu::rowsThatFit(17,200.f,32.f,22.f)==5 && menu::rowsThatFit(4,160.f,32.f,22.f)==4 &&
          menu::rowsThatFit(0,0.f,32.f,22.f)==0,"short and full layouts");
    menu::reveal(m,5);menu::key(m,VK_HOME,'R');
    check(m.hovered==1 && menu::numbered(m,1)==-1 && menu::numbered(m,6)==-1,"disabled first and offscreen number");
    check(!menu::movedPointer(m,38.5f,50.f) && !menu::movedPointer(m,38.5f,50.f),"stationary pointer keeps choice");
    menu::key(m,VK_DOWN,'R');check(m.hovered==2 && !menu::movedPointer(m,38.5f,50.f),"keyboard holds focus across draw");
    check(menu::movedPointer(m,39.f,50.f),"actual pointer motion");
    menu::key(m,VK_NEXT,'R');menu::reveal(m,5);
    check(m.first==5 && m.hovered==7 && menu::key(m,'3','R')==107 && menu::key(m,'2','R')==-1,"visible number and unavailable row");
    menu::key(m,VK_END,'R');menu::reveal(m,5);
    check(m.hovered==15 && m.first+m.shown>m.hovered && menu::key(m,'R','R')==115,"end skips disabled last");
    menu::key(m,VK_PRIOR,'R');menu::reveal(m,3);
    check(m.first<=m.hovered && m.first+m.shown>m.hovered,"resize keeps focus");
    m.choices.resize(2);menu::reveal(m,9);
    check(m.first==0 && m.shown==2 && m.hovered==1 && menu::key(m,'2','R')==101,"shorter topic and original numbering");
    check(menu::key(m,VK_ESCAPE,'R')==-2,"escape");
    auto width=[](const std::wstring &s){return float(s.size()*5);};
    check(menu::fitLine(L"Life draught",200,width)==L"Life draught" && menu::fitLine(L"Life draught",35,width)==L"Life..." &&
          menu::fitLine(L"Life draught",10,width).empty(),"fitted labels and narrow notes");
    std::puts("PASS: compact and full cards, stable fractional pointer, keyboard focus, visible shortcuts, disabled rows, paging, resize, new topics and fitted labels.");
    return 0;
}
