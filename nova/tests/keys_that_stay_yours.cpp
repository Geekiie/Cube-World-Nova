#include "WollayControls.cpp"
#include <cstdio>
#include <cstdlib>
#include <set>
using namespace cube::controls;
static void check(bool ok,const char *why){if(!ok){std::fprintf(stderr,"Failed: %s\n",why);std::exit(1);}}
int main() {
    std::istringstream partial("interact 69\nattack 66\nunknown 81\nability1 nonsense\n");
    const auto swapped=readLayout(partial);
    check(swapped[index("interact")]=='E' && swapped[index("pickup")]=='R' && swapped[index("attack")]==VK_LBUTTON,
          "one saved swap survives other damaged bindings");
    std::istringstream cycle("forward 83\nback 65\nleft 87\npencil 80trailing\n");
    const auto triple=readLayout(cycle);check(triple[index("forward")]=='S' && triple[index("back")]=='A' &&
          triple[index("left")]=='W' && triple[index("pencil")]=='P',"three-cycle and damaged line");
    std::istringstream clash("interact 80\npickup 80\nability2 52 # allowed\n");
    auto recovered=readLayout(clash);
    check(recovered[index("interact")]=='P' && recovered[index("pencil")]=='R' &&
          recovered[index("pickup")]=='E' && recovered[index("ability2")]=='4' &&
          std::set<int>(recovered.begin(),recovered.end()).size()==recovered.size(),"partial pencil collision and separate choices");
    check(writeLayout(recovered) && load()==recovered,"cold controls and directory");
    HANDLE held=CreateFileW(L"nova/controls.cfg",GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
    check(held!=INVALID_HANDLE_VALUE && !writeLayout(swapped) && load()==recovered,"a failed replace keeps every old choice");
    CloseHandle(held);check(writeLayout(swapped) && load()==swapped,"successful retry");
    check(binding("interact")=='E' && interactionPrompt("interact")==L"Press (E) to Interact","short rebound prompt after cold load");
    const int n=shownRows();View page;
    page.fit(280,n,1);check(page.step>=16 && page.visible<n && page.first==0,"window starts with readable rows");
    page.fit(280,n,n-1);check(page.first+page.visible==n && page.clicked(0,12,400,n)==page.first &&
          page.clicked(page.visible*page.step,12,400,n)==-1,"last page maps visible row and spacer");
    check(page.clicked((page.visible+1)*page.step,205,400,n)==n+1 &&
          page.clicked(-1,0,400,n)==-1 && page.clicked(0,400,400,n)==-1,"fixed footer and outside");
    page.fit(950,n,2);check(!page.first && page.visible==n,"larger window shows every row");
    opened=true;waiting=false;selected=0;view.fit(280,n,0);wheelCarry=0;
    wheel(-60);check(!view.first,"half wheel");wheel(-60);check(view.first==3 && selected==3,"second half wheel");
    keyDown(VK_NEXT);check(selected==3+view.visible,"page down");keyDown(VK_END);keyDown(VK_LEFT);
    check(selected==n+1,"keyboard OK");keyDown(VK_HOME);check(selected==0,"first action");opened=false;
    std::puts("PASS: partial and complete key files, older swaps, duplicate and reserved inputs, private temporary save, locked destination retry, cold prompt, visible rows, footer, fractional wheel and keyboard pages.");
}
