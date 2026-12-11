#pragma once
#include "cube/EndlessTower.h"
#include "cube/TravelerIdentity.h"

namespace cube::endless_tower::rubbings {
constexpr int Count=Kinds*3,Request=0x54524231;
constexpr unsigned Listed=1u<<30;
inline int verse(const Floor &f){
    return f.inscription && f.n>0 && f.n<Floors && f.kind>=0 && f.kind<Kinds?
        f.kind*3+int(mix(f.key,0x574f5244,f.n)%3u):-1;
}
struct Sheet {
    unsigned format=0x52554231;
    struct Entry {int floor=0,day=0;};
    std::array<Entry,Count> entries{};
    unsigned mask() const {
        unsigned found=0;for(int i=0;i<Count;++i)if(entries[i].floor)found|=1u<<i;return found;
    }
};
inline bool read(Database &db,const traveler::Seal &seal,unsigned tower,Sheet &sheet) {
    const auto key=traveler::key("nova/tower/rubbings/v1/",seal.data());
    if(key.empty())return false;
    BytesIO bytes;bool found=false;
    if(!db.readOptional(key,bytes,found))return false;
    if(!found){sheet=Sheet{};return true;}
    Sheet s;
    if(bytes.size()!=int(sizeof(s)))return false;
    bytes.read(&s,sizeof(s));if(s.format!=Sheet{}.format)return false;
    // A sheet that no longer matches the tower loses only that line, so one stale
    // entry never leaves every inscription "smudged" for good.
    for(int i=0;i<Count;++i) {
        auto &e=s.entries[i];
        if(e.day<0 || e.floor<0 || e.floor>=Floors || (!e.floor && e.day) ||
           (e.floor && verse(floorPlan(tower,e.floor))!=i))e=Sheet::Entry{};
    }
    sheet=s;return true;
}
inline bool press(Database &db,const traveler::Seal &seal,unsigned tower,int floor,int day,Sheet::Entry &out) {
    if(day<0 || floor<1 || floor>=Floors)return false;
    const int i=verse(floorPlan(tower,floor));if(i<0)return false;
    return db.writeAtomically([&]{
        Sheet s;if(!read(db,seal,tower,s))return false;
        if(s.entries[i].floor){out=s.entries[i];return true;}
        s.entries[i]={floor,day};
        const auto key=traveler::key("nova/tower/rubbings/v1/",seal.data());
        if(!db.write(key,reinterpret_cast<const char*>(&s),sizeof(s)))return false;
        out=s.entries[i];return true;
    });
}
}
