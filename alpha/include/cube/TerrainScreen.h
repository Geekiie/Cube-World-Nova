// Conservative visibility from the same opaque unit faces submitted to the GPU.
// A window, missing voxel or missing mesh can never complete a wall.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace cube::terrain_screen {
struct Panel {
    unsigned char normal,plane,u,v,endU,endV;
    int area() const { return (endU-u)*(endV-v); }
};
struct Bounds {
    int lo=256,hi=-1;
    void extend(int z) { lo=(std::min)(lo,z);hi=(std::max)(hi,z); }
};
// Each orientation is a stack of 32-bit scan lines. Scratch belongs to the
// meshing thread. A cell is set only for a complete face on this exact plane.
class Builder {
    struct Strip { uint32_t rows[250];int first,last; };
    Strip strips[4*33+2*251]{};
    int touched[4*33+2*251], count=0;
public:
    void face(int normal,int plane,int u,int v) {
        if(unsigned(normal)>=6 || unsigned(u)>=32 ||
           unsigned(v)>=(normal<4?250u:32u) || unsigned(plane)>(normal<4?32u:250u))return;
        int key=normal<4 ? normal*33+plane : 132+(normal-4)*251+plane;
        auto &s=strips[key];
        if(!s.last) { touched[count++]=key; s.first=v; }
        s.first=(std::min)(s.first,v);
        s.last=(std::max)(s.last,v+1);
        s.rows[v]|=1u<<u;
    }
    void finish(std::vector<Panel> &out) {
        // Greedy merging only loses culling opportunities, never fills a hole.
        while(count) {
            const int key=touched[--count];
            auto &s=strips[key];
            const int normal=key<132?key/33:4+(key-132)/251;
            const int plane=key<132?key%33:(key-132)%251;
            for(int v=s.first;v+3<=s.last;++v) {
                uint32_t run=s.rows[v]&s.rows[v+1]&s.rows[v+2];
                if(!(run&(run>>1)&(run>>2)))continue;
                for(int u=0;u<30;) {
                    if(!(run&(1u<<u))) { ++u;continue; }
                    int end=u+1;
                    while(end<32 && (run&(1u<<end)))++end;
                    if(end-u>=3) {
                        const uint32_t bits=(~0u<<u)&(~0u>>(32-end));
                        int bottom=v+3;
                        while(bottom<s.last && (s.rows[bottom]&bits)==bits)++bottom;
                        if((end-u)*(bottom-v)>=16) {
                            for(int i=v;i<bottom;++i)s.rows[i]&=~bits;
                            out.push_back({uint8_t(normal),uint8_t(plane),uint8_t(u),uint8_t(v),uint8_t(end),uint8_t(bottom)});
                        }
                    }
                    u=end;
                }
            }
            std::fill(s.rows+s.first,s.rows+s.last,0u);s.last=0;
        }
        if(out.size()>32) {
            std::partial_sort(out.begin(),out.begin()+32,out.end(),
                              [](const Panel &a,const Panel &b){return a.area()>b.area();});
            out.resize(32);
        }
    }
};
class View {
    struct Edge { float slope,pad; };
    struct Cone {
        int axis,u,v;
        float sign,depth;
        Edge left,right,low,high;
        bool contains(const float *p,float r) const {
            const float t=p[axis]*sign;
            // Support of the whole padded box against all four side planes.
            return t>depth+r && p[u]>left.slope*t+left.pad*r && p[u]<right.slope*t-right.pad*r &&
                   p[v]>low.slope*t+low.pad*r && p[v]<high.slope*t-high.pad*r;
        }
    };
    static constexpr int Limit=40;
    Cone cones[Limit];
    float scores[Limit]{};
    int count=0,weakest=0;
public:
    void offer(const Panel &wall,const float *origin) {
        const int a=wall.normal/2, u=a==0?1:0, v=a==2?1:2;
        const float sign=(wall.normal&1)?1.f:-1.f;
        const float depth=(origin[a]+wall.plane)*sign;
        if(depth<2.f || depth>88.f)return;
        const float x=origin[u]+.5f*(wall.u+wall.endU), y=origin[v]+.5f*(wall.v+wall.endV);
        const float d2=x*x+y*y+depth*depth;
        const float score=float(wall.area())*depth/(d2*std::sqrt(d2));
        if(score<.007f || (count==Limit && score<=scores[weakest]))return;
        auto edge=[&](float value){const float k=value/depth;return Edge{k,1.f+std::abs(k)};};
        const int index=count<Limit?count++:weakest;
        scores[index]=score;
        cones[index]={a,u,v,sign,depth,edge(origin[u]+wall.u+.07f),edge(origin[u]+wall.endU-.07f),
                        edge(origin[v]+wall.v+.07f),edge(origin[v]+wall.endV-.07f)};
        if(count==Limit)weakest=int(std::min_element(scores,scores+Limit)-scores);
    }
    bool hidden(float x,float y,float z,float radius) const {
        if(!count || radius<=0.f || x*x+y*y+z*z<100.f)return false;
        const float p[]={x,y,z};
        for(int i=0;i<count;++i)if(cones[i].contains(p,radius))return true;
        return false;
    }
};
}
