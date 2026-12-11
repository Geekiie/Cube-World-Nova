#pragma once
#include "cube/Item.h"
#include <string>
#include <vector>

namespace cube {class GameController;namespace forge_review {
struct Ingredient {Item item;int quantity=0;};
struct Quote {
    int kind=0,fee=0,slot=-1,variant=0;long long seller=0;
    Item preview,original;std::vector<Ingredient> materials;
    std::wstring terms,verb;
};
inline bool identical(const Item &a,const Item &b) {
    if(a!=b)return false;
    for(int i=0;i<a.spiritCount;++i)if(a.spirits[i].level!=b.spirits[i].level)return false;
    return true;
}
inline bool matches(const Quote &a,const Quote &b) {
    if(a.kind!=b.kind || a.fee!=b.fee || a.slot!=b.slot || a.variant!=b.variant || a.seller!=b.seller || a.terms!=b.terms ||
       !identical(a.preview,b.preview) || !identical(a.original,b.original) || a.materials.size()!=b.materials.size())return false;
    for(size_t i=0;i<a.materials.size();++i)if(a.materials[i].quantity!=b.materials[i].quantity ||
        !identical(a.materials[i].item,b.materials[i].item))return false;
    return true;
}
bool isOpen();
void close();
bool open(GameController &,const Item *);
bool key(GameController &,unsigned char);
void click(GameController &);
void draw(GameController &);
}
namespace smithy {
bool inspect(GameController &,const Item *,forge_review::Quote &,int variant=0);
std::vector<forge_review::Quote> alternatives(GameController &,const Item *);
bool settleQuote(GameController &,const forge_review::Quote &);
} }
