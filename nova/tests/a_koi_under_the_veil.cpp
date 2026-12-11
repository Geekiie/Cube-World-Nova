#include "cube/AnglersBook.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
static void check(bool v,const char *m){if(!v){std::fprintf(stderr,"%s\n",m);std::exit(1);}}
int main(){
    Database db;check(db.open("koi.db"),"open");auto bank=std::make_unique<Zone>();bank->m_position={2,3};
    auto fresh=[&](unsigned id,int grade){Zone::ZoneItem d;d.position={520,800,20};d.rotation=45;d.spawnKey=id;d.dropDay=4;
        d.item.category=ItemCategoryMaterial;d.item.id=angling::catchId(angling::Lantern);d.item.rarity=grade;d.item.modifier=31;d.flags=bank_catch::CatchFlag;return d;};
    const auto a=fresh(12,ItemRarityWhite),b=fresh(18,ItemRarityYellow);int rev=0;
    const auto name=bank_catch::key(*bank);
    for(const auto &piece:{a,b}){const int previous=rev;check(bank_catch::append(db,*bank,bank_catch::at(piece,bank_catch::LandFish),previous,rev),"land");}
    check(bank_catch::restore(db,*bank,5) && bank->m_items.size()==2 && bank->m_items.back().item==b.item,"true cold spectral grade");
    check(bank_catch::collect(db,*bank,b),"collect second");bank=std::make_unique<Zone>();bank->m_position={2,3};
    check(bank_catch::restore(db,*bank,5) && bank->m_items.size()==1 && bank->m_items.front().spawnKey==12,"same centimeter leaves ordinary sibling");
    const auto packed=angler_book::datedGrade(400,ItemRarityYellow);
    check(int(packed)==400 && angler_book::catchGrade(packed)==ItemRarityYellow && angler_book::catchGrade(400)==0,"old and new signed dates");
    std::puts("PASS: measured spectral grade, keyed collection of same-size siblings and compatible dated book receipt.");
}
