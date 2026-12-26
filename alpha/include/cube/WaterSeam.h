#pragma once

// A river's integer water table can change by a voxel where a new low
// sample enters the channel survey. Meet at shared corners instead of
// rendering a vertical wall across the pool. Heights are in quarters,
// relative to the current column's top. No block or physics data changes.
namespace cube::water_seam {
struct Surface {
    int q[4]{}; // (0,0), (1,0), (1,1), (0,1), matching the chunk's two triangles
    int corner(int x,int y) const {return q[y?3-x:x];}
    bool level() const {return !(q[0]|q[1]|q[2]|q[3]);}
    double offset(double x,double y) const {
        return .25*(x>=y ? (1.-x)*q[0]+(x-y)*q[1]+y*q[2] :
                            (1.-y)*q[0]+(y-x)*q[3]+x*q[2]);
    }
    unsigned faces(unsigned mask) const {
        if(q[0]<0 && q[3]<0)mask&=~1u;
        if(q[1]<0 && q[2]<0)mask&=~2u;
        if(q[0]<0 && q[1]<0)mask&=~4u;
        if(q[2]<0 && q[3]<0)mask&=~8u;
        return mask;
    }
    // At a bank a transition face can still have one vertical edge.
    // Pin its other end to the shared corner on both top and bottom.
    unsigned char tag(int normal,int x,int y,bool top) const {
        int d=corner(x,y);
        if(!top) {
            if(normal>=4 || d>=0)return static_cast<unsigned char>(normal);
            d+=4;
        }
        return static_cast<unsigned char>(d ? normal+8*(5+d) : normal);
    }
};

template<class Read>
inline Surface sample(int x,int y,int top,Read at) {
    if(at(x,y)!=top)return {};
    const int l=at(x-1,y)-top,r=at(x+1,y)-top,u=at(x,y-1)-top,d=at(x,y+1)-top;
    // All four touching columns must be water, and their full span
    // must fit one block. This leaves real waterfalls and dry banks intact.
    auto join=[](int a,int b,int c) {
        const bool rises=a>0 || b>0 || c>0;
        const bool falls=a<0 || b<0 || c<0;
        if(rises==falls || a>1 || b>1 || c>1 || a<-1 || b<-1 || c<-1)return 0;
        return a+b+c;
    };
    return {{join(l,u,at(x-1,y-1)-top),join(r,u,at(x+1,y-1)-top),
             join(r,d,at(x+1,y+1)-top),join(l,d,at(x-1,y+1)-top)}};
}
}
