#include "cube/WeaponSpirits.h"
#include "cube/CreatureIds.h"
#include "cube/SmithTempers.h"
#include <set>
#include <cstdio>
#include <cstdlib>
using namespace cube;
static void check(bool v,const char *why){if(!v){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    std::set<unsigned> names;std::set<int> voices;
    for(unsigned seed=0;seed<2400;++seed) {
        Item gift=spirits::forge(17,ClassWarrior,spirits::FromLegend,seed);const int who=spirits::identity(gift);
        check(spirits::kindred(gift) && (spirits::spirit(who).origin&spirits::FromLegend)!=0,"authored origin and identity");
        names.insert(spirits::signature(gift));voices.insert(who);check(gift==spirits::forge(17,ClassWarrior,spirits::FromLegend,seed),"repeatable find");
        if(seed<24) {
            const unsigned key=spirits::signature(gift);gift.level=46;gift.flags=spirits::staged(gift.flags,3);
            gift.addSpirit(2,2,2,ItemMaterialWindSpirit,9);smithy::setTemper(gift,smithy::Grip,2);
            check(spirits::signature(gift)==key && spirits::identity(gift)==who,"same individual through working and awakening");
        }
    }
    check(names.size()>2370 && voices.size()>=3,"individual records across repeated personalities");
    Item old;old.category=ItemCategoryWeapon;old.id=WeaponSword;old.rarity=ItemRarityYellow;old.material=ItemMaterialIron;old.modifier=32;
    unsigned signature=spirits::signature(old);old.flags=spirits::staged(0,3);check(spirits::signature(old)==signature,"old modifier and save key preserved");
    std::puts("PASS: 2400 held finds, individual histories, intended origin roster, deterministic encounters, old blades, fitting and awakening.");
}
