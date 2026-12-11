#include "cube/EscortChoice.h"
#include "cube/NovaDialogMenu.h"
#include <cstdio>
#include <cstdlib>
using namespace cube;
static void check(bool b,const char*s){if(!b){std::fprintf(stderr,"%s\n",s);std::exit(1);}}
int main(){
    auto menu=escort_choice::question();menu.openedAt=0;dialog_menu::reveal(menu,3);
    check(menu.choices.size()==3 && menu.title==L"Drizic" && menu.choices.front().label==L"Keep carrying","escort card");
    check(dialog_menu::key(menu,VK_RETURN,'E')==3,"safe default");
    dialog_menu::key(menu,VK_DOWN,'E');check(dialog_menu::key(menu,'E','E')==1,"set down on chosen binding");
    check(dialog_menu::key(menu,'3','R')==2,"explicit toss");
    check(dialog_menu::key(menu,VK_ESCAPE,'R')==-2,"leave card");
    std::puts("PASS: quiet default, named actions, numbered selection, rebound key and escape.");
}
