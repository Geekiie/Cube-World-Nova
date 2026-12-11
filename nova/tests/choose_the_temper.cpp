#include "WollayCrown.cpp"
#include <cstdlib>
#include <cstdio>
using namespace cube;
static void check(bool v,const char *s){if(!v){std::fprintf(stderr,"Failed: %s\n",s);std::exit(1);}}
int main(){
    using namespace smithy;
    Equipment e;auto &r=e.weaponRight;r.category=ItemCategoryWeapon;r.id=WeaponDagger;setTemper(r,Prospect,1);e.weaponLeft=r;
    check(separateLeft(e) && worn(e,Prospect)==2,"matching one-handed weapons both count");
    r.id=WeaponGreatsword;e.weaponLeft=r;check(!separateLeft(e) && worn(e,Prospect)==1,"mirrored two-handed gear");
    Item wornItem=r;offers.clear();
    for(int t:{Bulwark,Stride,Prospect}){Offer o;o.kind=KindTemper;o.worn=&wornItem;o.original=wornItem;o.preview=wornItem;setTemper(o.preview,t,1);offers.push_back(o);}
    for(int grade=1;grade<=3;++grade){Offer o;o.kind=KindCommission;o.preview.category=ItemCategoryFeet;setTemper(o.preview,Stride,grade);offers.push_back(o);}
    Offer other;other.kind=KindTemper;other.worn=&e.weaponLeft;other.preview=e.weaponLeft;offers.push_back(other);
    groupVariants();check(offers.size()==3 && variants.size()==3 && variants[0].size()==3 && variants[1].size()==3 && variants[2].size()==1,"one row per slot or pattern");
    for(int i=0;i<3;++i)check(grade(variants[1][i].preview)==i+1,"three distinct strengths");
    check(temper(variants[0][0].preview)==Bulwark && temper(variants[0][2].preview)==Prospect,"kept optional tempers");
    std::puts("PASS: identical independent hands, mirrored weapon, three alternative tempers, three grades on one commission card, independent worn slots.");
}
