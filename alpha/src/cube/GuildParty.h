#pragma once
#include <algorithm>
#include <array>
#include <vector>

namespace cube::guild::party {
using Id = std::array<unsigned char,16>;
struct Link {Id member, leader;};
static_assert(sizeof(Link)==32, "saved guild party links");
using Roster = std::vector<Link>;
inline Id group(const Roster &r, const Id &id) {
    for(const auto &entry:r) if(entry.member==id)return entry.leader;
    return {};
}
inline void join(Roster &r, const Id &id, const Id &leader) {
    for(auto &entry:r) if(entry.member==id){entry.leader=leader;return;}
    r.push_back({id,leader});
}
inline std::vector<Id> others(const Roster &r,const Id &owner,const std::vector<Id> &online) {
    const Id lead=group(r,owner);
    std::vector<Id> result;
    if(lead==Id{}) {
        // Contracts from before party records existed. Only match connected
        // allies with an unrecorded copy of this exact posting.
        for(const auto &id:online)
            if(id!=owner && group(r,id)==Id{})result.push_back(id);
    } else {
        for(const auto &entry:r)
            if(entry.member!=owner && entry.leader==lead)result.push_back(entry.member);
    }
    return result;
}
}
