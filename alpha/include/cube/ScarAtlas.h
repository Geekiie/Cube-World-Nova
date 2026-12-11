#pragma once

#include <array>
#include <cstdint>
#include <map>
#include <utility>

namespace cube { namespace wollay { namespace scar_atlas {

// The original grid, Archive row and their coordinate-keyed saves remain stable.
// A separate lattice gives a deep floor a temporary position in the streamed map.
constexpr int firstCount=512*256;
constexpr int berths=1024;
using Depth=std::int64_t;

inline std::uint64_t fault(std::uint64_t x)
{
    x+=UINT64_C(0x9e3779b97f4a7c15);
    x=(x^(x>>30))*UINT64_C(0xbf58476d1ce4e5b9);
    x=(x^(x>>27))*UINT64_C(0x94d049bb133111eb);
    return x^(x>>31);
}

inline std::pair<int,int> approach(int baseX,int baseY,int berth)
{
    // The four-zone separation from the existing rooms also exceeds the
    // audio, physics and local rendering area of the actual cave interior.
    return {baseX+4+8*(berth%32),baseY+4+8*(berth/32)};
}

inline int berthAt(int baseX,int baseY,int x,int y)
{
    x-=baseX+4;y-=baseY+4;
    return x>=0 && y>=0 && x<256 && y<256 && x%8==0 && y%8==0?32*(y/8)+x/8:-1;
}

struct Fault {
    unsigned terrain, habitat;
    int district, stratum;
};

inline Fault stratigraphy(unsigned crownSeed,Depth floor)
{
    const auto key=fault(static_cast<std::uint64_t>(floor)^
                         (static_cast<std::uint64_t>(crownSeed)<<32));
    // Preserve both halves. Vein/landform, architecture and resident seeds
    // follow independent parts of the same fault while climbing and returning.
    const unsigned lower=static_cast<unsigned>(key);
    const unsigned upper=static_cast<unsigned>(key>>32);
    return {lower,upper,int((upper>>16)%10),int((upper>>8)%10)};
}

struct Chart {
    std::array<std::int64_t,berths> depths{};
    std::map<std::int64_t,int> at;

    bool assign(int berth,std::int64_t depth)
    {
        if(berth<0 || berth>=berths || depth<=firstCount)return false;
        const auto prior=at.find(depth);
        if(prior!=at.end() && prior->second!=berth)return false;
        if(depths[berth])at.erase(depths[berth]);
        depths[berth]=depth;
        at.emplace(depth,berth);
        return true;
    }

    template<class InUse>
    int propose(std::int64_t depth,InUse inUse) const
    {
        if(depth<=firstCount)return -1;
        const auto found=at.find(depth);
        if(found!=at.end())return found->second;
        const int first=int(fault(static_cast<std::uint64_t>(depth))%berths);
        int replacement=-1;
        for(int n=0;n<berths;++n) {
            const int berth=(first+n)%berths;
            if(inUse(berth))continue;
            if(!depths[berth])return berth;
            if(replacement<0)replacement=berth;
        }
        return replacement;
    }
};
} } }
