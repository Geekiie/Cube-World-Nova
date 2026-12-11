#include "cube/BenchPiece.h"
#include "cube/CustomizationBench.h"
#include <cstdio>
#include <cstdlib>
using namespace cube;
static void check(bool v,const char *why){if(!v){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    Item item;item.category=ItemCategoryWeapon;item.id=WeaponSword;item.level=12;item.rarity=2;
    item.addSpirit(2,-1,0,ItemMaterialFireSpirit,8);int cost=bench::adaptionCost(item,19);
    check(cost==7*int(std::pow(2.f,13*.25f)*2.f),"original affordable price");
    const auto original=item;int purse=cost-1;check(!bench::fit(item,19,purse) && item==original && purse==cost-1,"one platinum short");
    purse=cost+4;check(bench::fit(item,19,purse) && purse==4 && item.level==19 && item.spirits[0].level==8 &&
        (item.flags&(1<<ItemFlagAdapted)),"one paid fitting keeps cubes");check(!bench::fit(item,20,purse) && purse==4,"repeat fitting");
    item=original;check(!bench::fit(item,2,purse) && item==original,"no lower-level downgrade");
    item.level=2000;purse=INT_MAX;check(bench::adaptionCost(item,2001)<0 && !bench::fit(item,2001,purse) &&
        purse==INT_MAX && item.level==2000,"unrepresentable price");
    item.level=10;check(!bench::fit(item,40000,purse) && purse==INT_MAX,"owner beyond native item level");
    std::puts("PASS: original platinum prices, exact full payment, insufficient funds, repeat, downgrade, native bounds, extreme fee and active spirit.");
}
