#pragma once
#include <algorithm>

namespace cube::alpha_layout {
// Alpha menu artwork and text use native pixels. Only the logo follows
// display resolution. Fit smaller windows down, without enlarging the UI.
inline float logoScale(float w, float h)
{
    return std::clamp((std::min)((w-24.f)/936.f,(h-24.f)/628.f), .25f, 3.f);
}
inline float menuScale(float w, float h)
{
    return std::clamp((std::min)((w-16.f)/660.f,(h-16.f)/616.f), .25f, 1.f);
}
constexpr float BagWidth=400.f, BagHeight=285.f, SlotPitch=56.f;
constexpr float BookWidth=660.f, BookHeight=460.f;
struct Spread {
    float scale, top, bagX, left, right, gearScale, gearTop;
};
inline Spread spread(float w,float h,float leftWidth,float rightWidth,bool bag,bool fixedRight)
{
    const float mid = float(int(h)/2);
    // Reserve the category tabs over the bag and the bottom of the recipe
    // below it. Snap only the small-window fallback to whole cells.
    const float fit = (std::min)({1.f,(mid-48.f)/BagHeight,(h-mid-6.f)/340.f,
        (w-16.f-(fixedRight?rightWidth:0.f))/(BagWidth+leftWidth+(fixedRight?0.f:rightWidth)+(leftWidth && rightWidth?20.f:10.f))});
    const float k = (std::max)(1,int(fit*40.f))/40.f;
    const float x = float(int(w)/2)-200.f*k;
    const float minX = bag && leftWidth ? 8.f+(leftWidth+10.f)*k : 8.f;
    const float maxX = w-8.f-400.f*k-(rightWidth ? 10.f*k+(fixedRight?rightWidth:rightWidth*k) : 0.f);
    const float bagX = std::clamp(x,minX,(std::max)(minX,maxX));
    const float left = (std::max)(8.f,bagX-(leftWidth+10.f)*k);
    // Keep the pivot of the first pair at half-height + 10. Only shrink
    // the equipment columns on short windows, independently of the bag.
    const float gear = std::clamp((h-mid-10.f-(std::min)(96.f,.10f*h))/(6.f*SlotPitch+52.f),.25f,1.f);
    return {k,mid-BagHeight*k,bagX,left,bagX+410.f*k,gear,mid+10.f};
}
struct BookLayout {
    float x,y,k,treeX;
    float nodeX(int col) const { return treeX+(70.f+56.f*col)*k; }
    float nodeY(int row) const { return y+(56.f+42.f*row)*k; }
};
inline BookLayout book(float w,float h,const Spread &layout,bool besideBag,bool split)
{
    // With the inventory open, leave its slots clickable between the pages.
    // When a merchant owns the right side, keep both pages together on the left.
    if (besideBag)
        return {layout.left,layout.top,layout.scale,split?layout.right:layout.left+310.f*layout.scale};
    const float k=(std::min)({1.f,(w-16.f)/BookWidth,(h-16.f)/BookHeight});
    const float x=std::clamp(float(int(w)/2)-510.f*k,8.f,(std::max)(8.f,w-8.f-BookWidth*k));
    return {x,std::clamp(float(int(h)/2)-285.f*k,8.f,(std::max)(8.f,h-8.f-BookHeight*k)),k,x+310.f*k};
}
struct Journal {
    float width, height, detailInset;
};
inline Journal journal(float w, float h, float k, int count, bool compact)
{
    const bool empty = compact && !count;
    const float width = (std::min)((empty ? 460.f : 720.f)*k, w - 24.f);
    const float height = empty ? 208.f*k : 112.f*k + (std::max)(350.f*k, count*52.f*k);
    const float list = (std::min)(250.f*k, width*.38f);
    return {width, (std::min)(h-24.f,height), empty ? 14.f*k : 28.f*k+list};
}
}
