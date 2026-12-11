#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
namespace cube { namespace wave_file {
constexpr uint32_t riff=0x46464952u,wave=0x45564157u,format=0x20746d66u,data=0x61746164u;
struct Chunk {uint32_t offset=0,size=0;};
inline uint32_t word(const unsigned char *p) {
    return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);
}
// Both archive blobs and loose file handles use the RIFF-declared extent. An odd
// chunk has one pad byte before the next ID. A final odd payload can end at EOF.
template<class Read> bool find(uint64_t length,Read read,uint32_t id,Chunk &out) {
    out={};unsigned char header[12];
    if(length<12 || !read(0,header,12) || word(header)!=riff || word(header+8)!=wave)return false;
    const uint64_t end=8ull+word(header+4);
    if(end<12 || end>length)return false;
    if(id==riff){out={8,4};return true;}
    for(uint64_t at=12;at+8<=end;) {
        if(!read(at,header,8))return false;
        const uint32_t key=word(header),size=word(header+4);
        const uint64_t next=at+8+size;
        if(next>end)return false;
        if(key==id && at+8<=UINT32_MAX){out={uint32_t(at+8),size};return true;}
        at=next+(size&1u);
    }
    return false;
}
}}
