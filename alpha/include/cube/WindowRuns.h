#pragma once
#include "cube/WindowPane.h"
#include "cube/WindowRule.h"
#include "cube/Fixed.h"
#include <algorithm>
#include <cmath>
#include <tuple>

namespace cube::window_panes {
// Keep a wall's equal-height runs together irrespective of discovery order,
// including windows which cross a search strip or meet another zone.
template<class Frame> inline auto order(const Frame &f) {
    return std::make_tuple(f.axis,f.axis?f.x:f.y,f.z,f.height,f.axis?f.y:f.x);
}
template<class Frame> inline bool follows(const Frame &a,const Frame &b) {
    return a.axis==b.axis && a.z==b.z && a.height==b.height &&
           b.x==a.x+(a.axis?0:1) && b.y==a.y+(a.axis?1:0);
}
template<class Z,class F> bool mark(Z &zone,F &field,int x,int y,int za,int zb,int axis) {
    const int first=za-field.m_baseZ,last=zb-field.m_baseZ;
    if(!field.m_blocks || first<1 || last<first || last+1>=field.m_size ||
       last-first>=window_rule::MaxTall || !window_rule::wallBlock(field.m_blocks[first-1]) ||
       !window_rule::wallBlock(field.m_blocks[last+1]))return false;
    // Do not add collision to half a column if a later course is occupied.
    for(int k=first;k<=last;++k)if(field.m_blocks[k].blockType()!=BlockAir || pane(field.m_blocks[k]))return false;
    typename Z::WindowFrame frame{x,y,za,static_cast<unsigned char>(zb-za+1),static_cast<unsigned char>(axis)};
    auto &list=zone.m_windowFrames;
    const auto at=std::lower_bound(list.begin(),list.end(),frame,[](const auto &a,const auto &b){return order(a)<order(b);});
    if(at==list.end() || order(*at)!=order(frame))list.insert(at,frame);
    for(int k=first;k<=last;++k)field.m_blocks[k].type|=PaneBit;
    return true;
}
// A door can be just a single jamb away from a window. Subtract first, while
// positions still have fractional precision even at the starter latitude.
template<class Object> bool overlaps(const Object &o,int x,int y,int za,int zb,bool measured) {
    const float dx=std::fabs(float(o.position[0]-Fixed(x))-.5f);
    const float dy=std::fabs(float(o.position[1]-Fixed(y))-.5f);
    const float across=(o.rotation&1)?dy:dx,along=(o.rotation&1)?dx:dy;
    if(measured) {
        if(across>=.5f*o.size[0]+.5f || along>=.5f*o.size[1]+.5f)return false;
    } else if(dx>2.6f || dy>2.6f)return false;
    return float(o.position[2]-Fixed(zb))<=1.5f && float(o.position[2]-Fixed(za))+o.size[2]>=-1.5f;
}
}
