#pragma once
#include <algorithm>
#include <cmath>

namespace cube::amber {
// Local +Z points away from the bedrock, even for pendants. The ochre
// cleavage plane, dark back and slivers of light rotate with each fan.
template<class F> void fan(unsigned q,int height,F &&put) {
    const int turn=(q>>5)&3;
    auto prism=[&](int dx,int dy,int len,int lean,int rake,int width,int phase) {
        for(int z=1;z<=len;++z) {
            // The tip rises vertically from the last cut face, even
            // when both horizontal components of the shaft step over.
            const int along=std::min(z-1,len-2);
            const int cx=dx+int(std::round(float(lean)*along/(len-1)));
            const int cy=dy+int(std::round(float(rake)*along/(len-1)));
            const int tip=len-z;
            // A long, cut termination and a narrow foot where the blade
            // breaks out of the matrix. Keep the bevels bright down the
            // blade, not just a single glowing cube on the end.
            const int r=std::min(width,tip==0?0:1+tip/3);
            for(int u=-r;u<=r;++u)for(int v=-r;v<=r;++v) {
                if(std::abs(u)+std::abs(v)>r+r/2)continue;
                int x=cx+u,y=cy+v;
                if(turn&1)std::swap(x,y);
                if(turn&2)x=-x;
                if(q&1)y=-y;
                const int a=(phase&1)?-u:u,b=(phase&2)?-v:v;
                const bool edge=(a==r && b==0 && r>0) || (a==-r && b==0 && r>1);
                const bool bright=(tip==1 && a+b>=1) ||
                    (edge && z>len/3 && (z+phase+int(q%7))%11<5);
                const int c=bright?(tip<3?0xffe6a0:0xffb43b):tip<=1?0xffe891:
                    tip<=width*2 && a>=0?0xffd767:
                    a==r?0xffb732:b==r?0xf39428:a==-r?0xc15923:b==-r?0xe87824:
                    a+b<0?0x993333:0xffcc47;
                put(x,y,z,c,bright);
            }
        }
    };
    const int r=height>=15?3:height>=10?2:1;
    const int side=(q&4)?-1:1;
    const int tilt=side*std::min(5,height/4+int((q>>9)%2));
    const int right=std::max(5,height*(5+int(q%4))/10);
    const int left=std::max(4,height*(4+int((q>>3)%4))/10);
    // The first blade leans across the fan. Side crystals grow on
    // different planes and split at different heights along the seam.
    prism(0,0,height,tilt,(q&2)?2:-1,r,0);
    prism(1,0,right,std::min(right-1,5),-2,right>=11?2:1,1);
    prism(-1,0,left,-std::min(left-1,5),2,left>=10?2:1,4);
    if(height>=9)prism(0,-1,3+height/3,-side*2,-4,1,2);
    if(height>=13)prism(0,1,height/2,side*2,5,(q&8)?2:1,3);
    if(height>=16 && (q&32))prism(-2,-1,6,-3,-3,1,5);
}
}
