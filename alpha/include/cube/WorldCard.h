#pragma once
#include "cube/BytesIO.h"
#include "cube/WorldDimensions.h"
#include <cstring>
#include <string>

namespace cube { namespace world_card {
enum Layout { Original, Living, Seas };
enum Stop { Field, Campfire, Cavern, Sailing, Riding };
struct Visit {
    int x=-1, y=-1, z=0, day=0, hour=0, stop=Field, floor=0, layout=Seas;
    bool valid() const {
        return x>=0 && x<BlocksPerWorld && y>=0 && y<BlocksPerWorld && day>=0 &&
               hour>=0 && hour<24 && stop>=Field && stop<=Riding &&
               floor>=0 && floor<16 && (stop==Cavern || floor==0) && layout>=Original && layout<=Seas;
    }
    bool matches(int px,int py,int pz) const {return valid() && x==px && y==py && z==pz;}
    std::wstring place() const {
        switch(stop) {
        case Campfire:return L"By a campfire";
        case Cavern:return L"Town cavern, floor "+std::to_wstring(floor+1);
        case Sailing:return L"Aboard a boat";
        case Riding:return L"On the trail with your mount";
        default:return L"In the field";
        }
    }
    std::wstring time() const {
        const auto phase=hour<5?L"night":hour<8?L"dawn":hour<12?L"morning":hour<17?L"afternoon":hour<20?L"dusk":L"night";
        return L"Day "+std::to_wstring(1LL+day)+L", "+phase;
    }
};
// A footer after the original tile record. Old readers stop after the tile.
constexpr int Mark=0x3154534c;
inline void append(BytesIO &bytes,const Visit &v) {
    if(!v.valid())return;
    const int words[]={Mark,v.x,v.y,v.z,v.day,v.hour,v.stop,v.floor,v.layout};
    bytes.write(words,sizeof(words));
}
inline Visit read(const BytesIO &bytes) {
    constexpr size_t header=4*sizeof(int), footer=9*sizeof(int);
    const auto n=bytes.m_data.size();
    if(n<header+footer)return {};
    int dims[3];std::memcpy(dims,bytes.m_data.data()+sizeof(int),sizeof(dims));
    size_t offset=header;
    const bool empty=dims[0]==0 && dims[1]==0 && dims[2]==0;
    if(!empty) {
        if(dims[0]<=0 || dims[1]<=0 || dims[2]<=0 || n-header<footer+sizeof(int))return {};
        int length;std::memcpy(&length,bytes.m_data.data()+header,sizeof(length));
        if(length<0 || size_t(length)!=n-header-footer-sizeof(int))return {};
        offset+=sizeof(int)+size_t(length);
    }
    if(n-offset!=footer)return {};
    int w[9];std::memcpy(w,bytes.m_data.data()+offset,sizeof(w));
    if(w[0]!=Mark)return {};
    Visit v{w[1],w[2],w[3],w[4],w[5],w[6],w[7],w[8]};
    return v.valid()?v:Visit{};
}
// Opens only an existing file, without running the world's initialization or migrations.
bool savedLayout(const std::string &path,Layout &layout);
} }
