#pragma once
#include <algorithm>
#include <string>

namespace cube::buff_tray {
constexpr int reserve=108;
inline int remaining(int ms,long long deadline,long long now) {
    return ms>0 && deadline>now ? int((std::min)(static_cast<long long>(ms),deadline-now)) : 0;
}
inline std::wstring clockLabel(int milliseconds) {
    if(milliseconds<=0)return {};
    const int sec=1+(milliseconds-1)/1000;
    return std::to_wstring(sec/60)+(sec%60<10?L":0":L":")+std::to_wstring(sec%60);
}
struct Cell {int x,y,w,h;};
inline Cell slot(int top,int width,int height,int count,int i) {
    // Grow down the left edge. When a large party consumes the column,
    // wrap into short rows clear of the action bar at bottom center.
    int size=height>=1300?46:36;
    const int space=height-12-top;
    const int left=(std::max)(100,width/2-255);
    if(space/size<(count+2)/3 || (left<300 && space/size<count))size=28;
    const int rows=(std::max)(1,space/size);
    const int pitch=size==46?122:size==36?101:87;
    int columns=(count+rows-1)/rows;
    const int safe=columns*pitch+12<=left?space:space-92;
    const int perColumn=(std::max)(1,safe/size);
    if(columns*pitch+12>left && ((count+perColumn-1)/perColumn)*pitch+12<=width)
        return {12+(i/perColumn)*pitch,top+(i%perColumn)*size,pitch-5,size-4};
    return {12+(i/rows)*pitch,top+(i%rows)*size,pitch-5,size-4};
}
}
