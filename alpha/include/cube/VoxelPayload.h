#pragma once
#include <cstddef>
namespace cube::voxel_payload {
// Match the bounds used when Nova registers a model. Check the multiplication
// before allocating on the 32-bit client and dedicated host.
inline std::size_t count(int x,int y,int z) {
    if(x<=0 || y<=0 || z<=0 || x>32767 || y>32767 || z>32767)return 0;
    const auto xy=std::size_t(x)*std::size_t(y);
    return xy<=32000000u/std::size_t(z)?xy*std::size_t(z):0;
}
inline bool matches(int x,int y,int z,unsigned long long bytes) {
    const auto n=count(x,y,z);return n && bytes==12ull+3ull*n;
}
}
