#pragma once
#include "cube/BytesIO.h"
#include "plasma/Vector.h"
#include <limits>
#include <utility>
#include <cstring>
#include <list>

namespace cube { namespace chart_cache {
using Point=plasma::Vector<3,int>;
struct Model {Point size{0,0,0};std::vector<char> voxels;};
inline bool model(BytesIO &b,Model &out) {
    Model next;
    if(!b.take(next.size))return false;
    const auto &s=next.size;
    if(s[0]==0 && s[1]==0 && s[2]==0){out=std::move(next);return true;}
    size_t bytes=3;
    for(int axis=0;axis<3;++axis) {
        if(s[axis]<=0 || size_t(s[axis])>size_t((std::numeric_limits<int>::max)())/bytes)return false;
        bytes*=size_t(s[axis]);
    }
    int length=0;
    if(!b.take(length) || length<=0 || !b.available(size_t(length)))return false;
    const auto start=b.m_data.begin()+b.m_offset;
    const std::vector<char> compressed(start,start+length);
    b.skip(length);
    if(!decompress(compressed,next.voxels,bytes) || next.voxels.size()!=bytes)return false;
    out=std::move(next);return true;
}
struct Sheet {
    int datum=0;
    Model shape;
    std::list<Point> marks;
};
inline bool sheet(BytesIO &b,int format,Sheet &out) {
    Sheet next;
    int version=0,marks=0;
    if(!b.take(version) || version!=format || !b.take(next.datum) || !model(b,next.shape))return false;
    // Historical cache rows can end after a complete model.
    if(!b.atEnd() && (!b.take(marks) || marks<0 || unsigned(marks)>unsigned(b.size()-b.m_offset)/sizeof(Point)))return false;
    for(int i=0;i<marks;++i){Point mark;b.read(&mark,sizeof(mark));next.marks.push_back(mark);}
    out=std::move(next);return true;
}
} }
