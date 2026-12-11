#pragma once
#include "cube/TownRumors.h"
#include "cube/BytesIO.h"
#include <limits>

namespace cube::rumors::folio {
// Keep the original Windows folio row layout for outstanding leads.
struct Saved {
    int x,y,z,kind,detail,day;
    wchar_t title[48],from[48],told[280];
};
template<size_t N> void copy(wchar_t (&to)[N],const std::wstring &s) {
    const auto n=(std::min)(N-1,s.size());
    std::copy_n(s.data(),n,to);to[n]=0;
}
inline Saved pack(const Investigation &i) {
    Saved s{i.x,i.y,i.z,i.kind,i.detail,i.day};
    copy(s.title,i.title);copy(s.from,i.from);copy(s.told,i.told);return s;
}
inline bool unpack(Saved s,Investigation &i) {
    if(s.kind<0 || s.kind>=LeadKinds || s.x<0 || s.y<0 || s.x>=BlocksPerWorld || s.y>=BlocksPerWorld)return false;
    s.title[47]=s.from[47]=s.told[279]=0;
    i={s.x,s.y,s.z,s.kind,s.detail,s.day,s.title,s.told,s.from};return true;
}
inline BytesIO active(const std::vector<Investigation> &pages) {
    BytesIO bytes;const int n=int(pages.size());bytes.write(&n,sizeof(n));
    for(const auto &page:pages){const auto s=pack(page);bytes.write(&s,sizeof(s));}
    return bytes;
}
struct Entry { Saved original;int x,y,z,arrived; };
inline bool count(Database &db,const std::string &key,int &n) {
    if(key.empty())return false;
    BytesIO bytes;bool found=false;
    if(!db.readOptional(key+"/followed/count",bytes,found))return false;
    n=0;return !found || (bytes.size()==sizeof(n) && bytes.take(n) && n>=0);
}
inline bool read(Database &db,const std::string &key,int index,Followed &page) {
    if(key.empty() || index<0)return false;
    BytesIO b;Entry e{};
    if(!db.read(key+"/followed/page/"+std::to_string(index),b) || b.size()!=sizeof(e) || !b.take(e) ||
       e.x<0 || e.y<0 || e.x>=BlocksPerWorld || e.y>=BlocksPerWorld || !unpack(e.original,page.lead))return false;
    page.landmark={e.x,e.y,e.z};page.arrived=e.arrived;return true;
}
inline bool finish(Database &db,const std::string &key,const Followed &page,
                   const std::vector<Investigation> &remaining,bool &first) {
    first=false;if(key.empty())return false;
    const auto &i=page.lead;
    const auto unique=key+"/followed/seen/"+std::to_string(i.kind)+"/"+std::to_string(i.x)+"_"+std::to_string(i.y);
    bool added=false;
    const bool ok=db.writeAtomically([&]{
        BytesIO previous;bool found=false;int n=0;
        if(!db.readOptional(unique,previous,found) || !count(db,key,n))return false;
        if(found) {
            int idx=-1;Followed saved;
            if(previous.size()!=sizeof(idx) || !previous.take(idx) || idx<0 || idx>=n ||
               !read(db,key,idx,saved) || saved.lead.kind!=i.kind || saved.lead.x!=i.x || saved.lead.y!=i.y)return false;
        } else {
            if(n==(std::numeric_limits<int>::max)())return false;
            const Entry e{pack(i),page.landmark[0],page.landmark[1],page.landmark[2],page.arrived};
            const auto row=key+"/followed/page/"+std::to_string(n);
            BytesIO existing;bool occupied=false;
            if(!db.readOptional(row,existing,occupied) || occupied ||
               !db.write(row,reinterpret_cast<const char*>(&e),sizeof(e)) ||
               !db.write(unique,reinterpret_cast<const char*>(&n),sizeof(n)))return false;
            ++n;if(!db.write(key+"/followed/count",reinterpret_cast<const char*>(&n),sizeof(n)))return false;
            added=true;
        }
        auto bytes=active(remaining);return db.write(key,bytes);
    });
    first=ok && added;return ok;
}
}
