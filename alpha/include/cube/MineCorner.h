#pragma once
#include <algorithm>

namespace cube::wollay {
struct MineCorner {
    int left,top,right,bottom,captionRight,captionTop,compassRadius;
    float compassX,compassY,scale;
    int centerX()const{return (left+right)/2;}
    int centerY()const{return (top+bottom)/2;}
    // Keep the close-up head/land in the frame as the viewport grows. The
    // extent curve and the terrain distance still follow the shared wheel.
    float zoomFactor(int height)const {
        return (std::min)(float(right-left),1.48f*(bottom-top)) / (.31f*(std::max)(1,height));
    }
    float compassScale(int height)const {
        // Bounding sphere of Alpha's 29 x 29 x 15 compass at drawSpriteModel's 45 degree FOV.
        return compassRadius/(9.f*(1.207107f*(std::max)(1,height)+compassRadius));
    }
};
inline MineCorner mineCorner(int width,int height) {
    const bool compact=width<820 || height<500;
    const int margin=compact?8:14;
    const int right=(std::max)(2,width-margin);
    const int w=(std::min)(right-1,(std::clamp)(width/(compact?3:5),96,330));
    const int top=(std::min)(compact?88:104,(std::max)(2,height*37/100));
    const int bottom=(std::max)(top+1,(std::min)(height-1,top+(std::clamp)(height/4,56,220)));
    const int captionTop=(std::min)(compact?26:30,top/2);
    const int radius=(std::max)(1,(std::min)(compact?15:23,(top-captionTop)/2-3));
    const int compassWidth=(radius*17+9)/10;
    return {right-w,top,right,bottom,right-2*compassWidth-8,captionTop,radius,
            float(right-compassWidth-1),float(captionTop+radius+2),compact?.80f:1.f};
}
// Patch 722: the place label under a roof, as it stood before patch 487 boxed the minimap in.
struct RoofLabel { int left,top,right; float labelX,labelY,scale; };
inline RoofLabel roofLabel(int width,int height) {
    const bool compact=width<820 || height<500;
    const int margin=compact?8:14;
    const int right=(std::max)(2,width-margin);
    const int w=(std::min)(right-1,(std::clamp)(width/(compact?3:5),96,268));
    const int top=(std::min)(compact?122:147,(std::max)(1,height*43/100));
    const float baseline=float((std::clamp)(top-30,1,compact?91:108));
    return {right-w,top,right,float(right)-w*.5f,baseline,compact?.74f:1.f};
}
}
