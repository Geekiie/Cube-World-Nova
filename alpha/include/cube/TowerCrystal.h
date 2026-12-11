#pragma once
#include "cube/EndlessTower.h"
#include <array>
#include <vector>
#include <cstring>
namespace cube { namespace endless_tower {
constexpr int ChooseFloor=0x54434431;
struct Attunements {
    // Four words replace the four unused words in the existing tower book.
    std::array<unsigned,4> words{};
    bool has(int floor)const {
        if(floor<=0 || floor>Floors || floor%Every)return false;
        const int index=floor/Every-1;
        return (words[index/32]&(1u<<(index%32)))!=0;
    }
    bool remember(int floor) {
        if(floor<=0 || floor>Floors || floor%Every || has(floor))return false;
        const int index=floor/Every-1;
        words[index/32]|=1u<<(index%32);return true;
    }
    bool fits(int highest)const {
        for(int i=0;i<128;++i)
            if((words[i/32]&(1u<<(i%32))) && (i+1)*Every>highest)return false;
        return true;
    }
    std::vector<int> floors()const {
        std::vector<int> found;
        for(int n=Floors;n>=Every;n-=Every)if(has(n))found.push_back(n);
        return found;
    }
    void pack(long long &low,long long &high)const {
        static_assert(sizeof(words)==2*sizeof(long long),"tower mask on the existing page");
        std::memcpy(&low,words.data(),8);std::memcpy(&high,words.data()+2,8);
    }
    static Attunements unpack(long long low,long long high) {
        Attunements result;
        std::memcpy(result.words.data(),&low,8);std::memcpy(result.words.data()+2,&high,8);return result;
    }
};
static_assert(sizeof(Attunements)==16,"existing tower book footprint");
void forgetWall();
void shapeUse(GameController &,int tag,const plasma::Vector<3,int> &,Interaction &);
}}
