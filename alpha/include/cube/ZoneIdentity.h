#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <utility>
#include <map>
#include <vector>

namespace cube::zone_identity {
using Word=std::uint32_t;
using Key=std::array<Word,8>;
using Status=std::array<Word,2>;
using Table=std::map<Key,std::vector<Status>>;
constexpr Word Stamp=0x3144495au; // ZID1
struct Saved {Table spawns,objects;};
inline Word checksum(const void *p,size_t n) {
    auto *bytes=static_cast<const unsigned char*>(p);Word h=2166136261u;
    for(size_t i=0;i<n;++i)h=(h^bytes[i])*16777619u;
    return h;
}
inline Word word(const char *p){Word v;std::memcpy(&v,p,sizeof v);return v;}
inline bool decode(const char *bytes,size_t n,const std::array<Word,4> &location,Word bank,Saved &out) {
    if(n>=12 && word(bytes+n-12)==bank && word(bytes+n-8)>0 && word(bytes+n-4)==~bank)n-=12;
    if(n<36 || word(bytes+n-4)!=~Stamp || word(bytes+n-16)!=Stamp)return false;
    const size_t length=word(bytes+n-12);
    if(length>n-16 || length<24 || length%4)return false;
    const char *p=bytes+n-16-length;
    if(checksum(p,length)!=word(bytes+n-8))return false;
    for(auto v:location){if(word(p)!=v)return false;p+=4;}
    const size_t ns=word(p),no=word(p+4);p+=8;
    const size_t records=(length-24)/40;
    if((length-24)%40 || ns>records || no!=records-ns)return false;
    Saved pending;
    for(size_t i=0;i<records;++i) {
        Key key;for(auto &v:key){v=word(p);p+=4;}
        Status state{word(p),word(p+4)};p+=8;
        if(i>=ns && (state[0]>255 || state[1]))return false;
        (i<ns?pending.spawns:pending.objects)[key].push_back(state);
    }
    for(auto *table:{&pending.spawns,&pending.objects})
        for(auto &entry:*table)std::reverse(entry.second.begin(),entry.second.end());
    out=std::move(pending);return true;
}
inline bool take(Table &t,const Key &key,Status &s) {
    auto it=t.find(key);if(it==t.end())return false;
    s=it->second.back();it->second.pop_back();if(it->second.empty())t.erase(it);
    return true;
}
struct VaultSlots {bool chest=false;int following=0;};
constexpr int Floors=16;
struct Legacy {
    int prefix=-1; // Earliest plausible start of the old expedition suffix.
    bool exactPrefix=false;
    std::array<int,Floors> chest{};
};
inline bool signal(unsigned char v){return (v>=32 && v<=53) || (v>=96 && v<=117);}
// Parse the old floor grammar backwards. Each floor had up to thirteen identical
// signal/kit bytes, its optional loot byte, then its two optional exit markers.
inline Legacy legacy(const unsigned char *raw,int size,int expected,const std::array<VaultSlots,Floors> &vaults,int count) {
    Legacy result;result.chest.fill(-1);
    if(count<1 || count>Floors || size<1)return result;
    const int limit=std::max(0,size-count*16);
    bool hasSignal=false;
    for(int j=limit;j<size;++j)if(signal(raw[j])){hasSignal=true;break;}
    if(!hasSignal) {
        // A zone boundary may leave a vault chest on its own. A complete unchanged prefix
        // and exactly the known chest slots identify its byte even with both exits elsewhere.
        int n=0;
        for(int f=0;f<count;++f){if(vaults[f].following)return result;n+=vaults[f].chest;}
        if(!n || expected<0 || size!=expected+n)return result;
        for(int i=expected;i<size;++i)if(raw[i]>2)return result;
        int i=expected;
        for(int f=0;f<count;++f)if(vaults[f].chest)result.chest[f]=raw[i++];
        result.prefix=expected;result.exactPrefix=true;return result;
    }
    using Claims=std::array<int,Floors>;
    std::map<int,Claims> states{{size,result.chest}};
    auto combine=[](Claims &a,const Claims &b){for(int f=0;f<Floors;++f)if(a[f]!=b[f])a[f]=-2;};
    for(int f=count-1;f>=0;--f) {
        std::map<int,Claims> next;
        for(const auto &state:states){
            int pos=state.first,stamp=-1;auto claims=state.second;
            auto marker=[&](){if(pos<=limit || !signal(raw[pos-1]) || (stamp>=0 && raw[pos-1]!=stamp))return false;
                stamp=raw[--pos];return true;};
            bool valid=true;for(int i=0;i<vaults[f].following;++i)if(!marker()){valid=false;break;}
            if(!valid)continue;
            if(vaults[f].chest){
                if(pos<=limit || raw[pos-1]>2)continue;
                claims[f]=raw[--pos];
            }
            for(int i=0;;++i){
                auto [it,added]=next.emplace(pos,claims);if(!added)combine(it->second,claims);
                if(i==13 || !marker())break;
            }
        }
        states.swap(next);
    }
    for(const auto &p:states) {
        // The ordinary prefix cannot end in one of the distinct route marker bytes.
        if(p.first==size || (p.first>0 && signal(raw[p.first-1])))continue;
        if(result.prefix<0){result.prefix=p.first;result.chest=p.second;}
        else combine(result.chest,p.second);
        if(p.first==expected)result.exactPrefix=true;
    }
    return result;
}
}
