#pragma once
#include "cube/SkillTree.h"
#include "cube/TravelerIdentity.h"
#include <tuple>

namespace cube::skill_tree::book_nav {
struct Reader {
    const Creature *body=nullptr;
    int slot=-1;
    traveler::Seal seal{};
    bool matches(const Creature &me,int selected) const {
        return body==&me && slot==selected && (seal==traveler::Seal{} || seal==me.m_legacySeal);
    }
    void remember(const Creature &me,int selected) {body=&me;slot=selected;seal=me.m_legacySeal;}
};
inline int next(int cls,int tab,int current,bool reverse) {
    auto order=[](const Node &n){return std::make_tuple(n.row,n.col,n.id);};
    int count=0;const Node *all=catalog(count),*here=node(current),*edge=nullptr,*step=nullptr;
    if(here && (here->tree!=tab || !shown(*here,cls)))here=nullptr;
    for(int i=0;i<count;++i) {
        const Node &n=all[i];
        if(n.tree!=tab || !shown(n,cls))continue;
        if(!edge || (reverse?order(n)>order(*edge):order(n)<order(*edge)))edge=&n;
        if(!here || (reverse?order(n)>=order(*here):order(n)<=order(*here)))continue;
        if(!step || (reverse?order(n)>order(*step):order(n)<order(*step)))step=&n;
    }
    return step?step->id:edge?edge->id:0;
}
inline float reveal(float center,float half,float lo,float hi) {
    if(hi-lo<2.f*half)return (lo+hi)*.5f-center;
    if(center-half<lo)return lo-(center-half);
    if(center+half>hi)return hi-(center+half);
    return 0.f;
}
}
