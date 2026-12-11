#include "cube/Creature.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
using namespace cube;
static void check(bool v,const char *m){if(!v){std::fprintf(stderr,"%s\n",m);std::exit(1);}}
int main(){
    Creature c(8);auto &bag=c.m_inventory;const int max=(std::numeric_limits<int>::max)();
    Item coins;coins.category=ItemCategoryCoin;coins.material=ItemMaterialGold;coins.level=2;
    bag.m_copperBalance=max-20000;
    check(c.canTakeItem(coins) && !c.canTakeItem(coins,2),"two gold coins or two piles");
    bag.add(coins);check(bag.m_copperBalance==max && !c.canTakeItem(coins),"exactly full");
    bag.add(coins);check(bag.m_copperBalance==max,"forced award bounded");coins.material=ItemMaterialSilver;coins.level=0;
    check(!c.canTakeItem(coins),"empty pile");coins.level=-6;bag.add(coins);check(bag.m_copperBalance==max,"negative pile");
    coins.category=ItemCategoryPlatinumCoin;coins.level=2;bag.m_platinumCoins=max-3;
    check(c.canTakeItem(coins) && !c.canTakeItem(coins,2),"separate platinum purse");bag.add(coins);
    check(bag.m_platinumCoins==max-1 && bag.m_copperBalance==max,"separate balances");
    check(!Inventory::creditFits(max-5,6) && Inventory::creditFits(max-5,5) && !Inventory::creditFits(max,-1) &&
        !Inventory::creditFits(max,(std::numeric_limits<long long>::max)()),"unpayable sale");
    std::puts("PASS: exact mixed-denomination purse room, multiple piles, separate platinum, invalid amounts and capped forced credit.");
}
