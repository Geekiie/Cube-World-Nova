#include "cube/ForgeReview.h"
#include <cstdio>
#include <cstdlib>
using namespace cube;
static void check(bool v,const char *m){if(!v){std::fprintf(stderr,"Failed: %s\n",m);std::exit(1);}}
int main(){
    forge_review::Quote q;q.seller=220;q.kind=3;q.fee=75;q.slot=7;q.terms=L"Three pieces of lodestone.";
    q.preview.category=ItemCategoryWeapon;q.preview.id=WeaponIronPickaxe;q.preview.spiritCount=1;q.preview.spirits[0].level=7;
    q.original=q.preview;q.original.level=9;forge_review::Ingredient stone;stone.quantity=3;stone.item.category=ItemCategoryMaterial;stone.item.id=21;q.materials.push_back(stone);
    auto r=q;check(forge_review::matches(q,r),"unchanged order");
    ++r.fee;check(!forge_review::matches(q,r),"fee");r=q;++r.preview.spirits[0].level;check(!forge_review::matches(q,r),"spirit level");
    r=q;++r.materials[0].quantity;check(!forge_review::matches(q,r),"materials");r=q;r.slot=3;check(!forge_review::matches(q,r),"another offer");
    r=q;r.seller=112;check(!forge_review::matches(q,r),"different maker");r=q;r.original.modifier=37;check(!forge_review::matches(q,r),"previous worn gear");
    r=q;r.terms=L"Ready tomorrow.";check(!forge_review::matches(q,r),"changed terms");
    std::puts("PASS: accepted original quote, modified fee, different spirit, ingredients, maker, shelf service, worn item and terms.");
}
