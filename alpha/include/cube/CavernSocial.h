#pragma once
#include <algorithm>
#include <array>
#include <cstring>
#include <cstdint>
#include <initializer_list>
#include <string_view>
#include <vector>

namespace cube::cavern_social {
struct Group {
    unsigned family;
    int size, spacing, idle, chase;
};
inline unsigned speciesKey(std::string_view name) {
    unsigned h=2166136261u;
    for(unsigned char c:name.substr(0,15))h=(h^c)*16777619u;
    return h;
}
inline Group classify(std::string_view name) {
    // EntityData sends fifteen name bytes. Use the same identity for server spawns and live actors.
    name=name.substr(0,15);
    auto has=[name](std::initializer_list<std::string_view> terms) {
        for(auto part:terms)if(name.find(part)!=name.npos)return true;
        return false;
    };
    // Only organized peoples and a few named conspecific variants actually share a den.
    for(auto banner:{"Goblin ","Lizardman","Drowned ","Skeleton","Minotaur","Merman","Mermaid","Gnoll","Troll ","Court Vampire","Orc "})
        if(name.find(banner)==0)return {speciesKey(banner),3,26,6,33};
    if(has({"Hollow Wolf","Glade Wolf","Moonfur Alpha"}))return {speciesKey("Glade Wolf"),3,28,7,37};
    if(has({"Worker Beetle","Soldier Beetle","Nurse Beetle"}))return {speciesKey("Hive Beetle"),3,25,5,25};
    const unsigned family=speciesKey(name);
    if(has({"Bear","Golem","Gargoyle","Prowler","Stalker","Lurker","Colossus","Matron","Ogre","Warden","Sabretooth",
            "Serpent","Panther","Minotaur","Mimic","Keeper","Alpha","Wyrm","Champion","Widow","Scorpion","Crocodile",
            "Shaman","Elder","Great ","Old ","The ","Guard Scarab","Treant","Gloam Bear"}))
        return {family,1,32,5,32};
    if(has({"Fly","fly","Moth","moth","Firefly"," Bat","Wasp","Hornet","Midge","Drone","Glowworm","Swarm","Rat","Grub","Mite"}))
        return {family,3,24,5,23};
    if(has({"Wolf","Hound","Boar","Goat","Ram","Hart","Deer","Stag"}))return {family,3,28,7,36};
    return {family,2,26,5,28};
}
inline Group group(std::string_view name) {
    struct Cached {char name[16]{};Group group{};};
    static thread_local std::array<Cached,256> cache{};
    name=name.substr(0,15);
    auto &entry=cache[speciesKey(name)%cache.size()];
    if(entry.group.size && std::string_view(entry.name)==name)return entry.group;
    if(!name.empty())std::memcpy(entry.name,name.data(),name.size());
    entry.name[name.size()]=0;entry.group=classify(name);
    return entry.group;
}
inline bool sharesFight(const Group &one,const Group &other,float homeGapSquared) {
    return one.size>1 && other.size>1 && one.family==other.family && homeGapSquared<=22.f*22.f;
}
inline bool insideHome(float gapSquared,int radius) {return gapSquared<=float(radius*radius);}
struct Neighbor {int x,y;Group social;};
// Use this same spacing rule when establishing territories and when placing a live body.
inline bool fits(const std::vector<Neighbor> &neighbors,int x,int y,const Group &who) {
    int company=0;
    for(const auto &n:neighbors) {
        const int dx=x-n.x,dy=y-n.y,dist=dx*dx+dy*dy;
        if(dist>42*42)continue;
        if(who.family!=n.social.family) {
            const int gap=std::max(who.spacing,n.social.spacing);
            if(dist<gap*gap)return false;
        } else {
            if(dist<25)return false;
            if(dist<22*22) {
                const int cap=std::min(who.size,n.social.size);
                if(++company>=cap)return false;
                int inDen=0;
                for(const auto &mate:neighbors)if(mate.social.family==who.family) {
                    const int mx=mate.x-n.x,my=mate.y-n.y;
                    if(mx*mx+my*my<22*22 && ++inDen>=cap)return false;
                }
            }
        }
    }
    return true;
}
}
