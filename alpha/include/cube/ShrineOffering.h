#pragma once
#include "cube/Sprite.h"
#include <algorithm>
#include <cmath>
namespace cube::shrine_stone {
// Alter only the little 4-cube purple offering on the installed goddess.
// Its body, wing, hand and base come from the owner's Alpha resource.
inline Sprite *votive(IDirect3DDevice9 *device,Sprite *original) {
    if(!original || original->sizeX()!=24 || original->sizeY()!=25 || original->sizeZ()!=50)return nullptr;
    using Color=plasma::Vector<3,unsigned char>;
    std::vector<Color> colors(original->m_voxels,original->m_voxels+24*25*50);
    for(int z=30;z<=35;++z)for(int y=0;y<=5;++y)for(int x=9;x<=14;++x) {
        Color &v=colors[(z*25+y)*24+x];
        bool violet=v[2]>210 && v[1]<143 && v[0]<200;
        if(!violet && (v[0] || v[1] || v[2]))continue;
        int d=std::abs(2*x-23)+std::abs(2*y-5);
        int width=z==30?2:z==31?6:z<=33?8:z==34?4:2;
        if(d>width){v={0,0,0};continue;}
        if(z>=34)v={208,169,249};
        else if(x<=11 && y<=2)v={176,127,221};
        else if(y<=2)v={153,104,202};
        else v={113,79,156};
    }
    auto *sculpture=new Sprite(device,false);
    sculpture->setVoxels(24,25,50,colors.data(),true);
    return sculpture;
}
}
