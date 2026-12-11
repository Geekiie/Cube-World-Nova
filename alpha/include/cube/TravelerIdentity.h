#pragma once
#include "cube/BytesIO.h"
#include "cube/Database.h"
#include "cube/WollayScar.h"
#include "cube/WollayOldVoices.h"
#include "cube/WollayLocal.h"
#include <algorithm>
#include <array>
#include <cstring>

namespace cube {namespace traveler {
using Seal=std::array<unsigned char,16>;
inline std::string hex(const unsigned char *owner) {
    static constexpr char digit[]="0123456789abcdef";
    bool any=false;std::string result;
    for(int i=0;i<16;++i){any|=owner[i]!=0;result+=digit[owner[i]>>4];result+=digit[owner[i]&15];}
    return any?result:std::string();
}
inline std::string key(const char *family,const unsigned char *seal) {
    auto token=hex(seal);return token.empty()?std::string():family+token;
}
inline unsigned stamp(const unsigned char *owner) {
    unsigned n=2166136261u;for(int i=0;i<16;++i)n=(n^owner[i])*16777619u;return n?n:1;
}
inline bool combine(wollay::ScarLedger &a,const wollay::ScarLedger &b) {
    if(!wollay::validScarLedger(b))return false;
    a.ritual=(std::max)(a.ritual,b.ritual);a.archiveAnchor=(std::max)(a.archiveAnchor,b.archiveAnchor);
    a.reserved|=b.reserved;a.archiveDone|=b.archiveDone;a.deepest=(std::max)(a.deepest,b.deepest);
    a.anchor=(std::max)(a.anchor,b.anchor);a.discoveries|=b.discoveries;a.active=b.active;return true;
}
inline bool combine(voices::Memory &a,const voices::Memory &b) {
    if(!voices::valid(b))return false;
    a.words|=b.words;a.seen|=b.seen;a.heard|=b.heard;a.step=b.step;return true;
}
inline bool combine(local::Memory &a,const local::Memory &b) {
    if(!local::valid(b))return false;
    a.bits|=b.bits;a.lastFeast=(std::max)(a.lastFeast,b.lastFeast);return true;
}
template<class Record>
bool load(Database &db,const std::string &path,Record &out) {
    if(path.empty())return false;
    auto merge=[](BytesIO &merged,const BytesIO &item) {
        if(item.size()!=sizeof(Record))return false;
        Record next,prior;
        std::memcpy(&next,item.m_data.data(),sizeof(next));
        if(merged.size())std::memcpy(&prior,merged.data(),sizeof(prior));
        if(!combine(prior,next))return false;
        merged.m_data.clear();merged.m_offset=0;merged.write(&prior,sizeof(prior));return true;
    };
    // Earlier native keys were family/seal/displayName. The seal owns every alias.
    return db.adoptTraveler(path+"/","",path,merge) && [&](){
        BytesIO b;bool found=false;if(!db.readOptional(path,b,found))return false;
        if(!found)return true;
        BytesIO checked;if(!merge(checked,b))return false;std::memcpy(&out,checked.data(),sizeof(out));return true;
    }();
}
bool mergeQuest(BytesIO &merged,const BytesIO &next);
} }
