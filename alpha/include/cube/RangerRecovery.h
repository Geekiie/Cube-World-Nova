#pragma once
#include "cube/Database.h"
#include "cube/BytesIO.h"
#include <algorithm>
#include <string>

namespace cube::wollay::ranger {
inline bool bandageDay(Database &db,const std::string &site,int &day) {
    BytesIO value;bool found=false;day=-1;
    if(site.empty() || !db.readOptional("nova/wollay-quests/bandage/"+site,value,found))return false;
    if(!found)return true;
    if(value.size()!=sizeof(day))return false;
    value.read(&day,sizeof(day));return day>=0;
}
inline bool keepBandage(Database &db,const std::string &owner,const std::string &site,const std::string &journal,int flags,int today) {
    if(owner.empty() || site.empty() || journal.empty() || journal.size()>4194304 || flags<0 || (flags&3)!=3 || today<0)return false;
    const std::string shared="1:"+std::to_string(flags);
    return db.writeAtomically([&] {
        int first=-1;
        if(!bandageDay(db,site,first))return false;
        return (first>=0 || db.write("nova/wollay-quests/bandage/"+site,reinterpret_cast<const char*>(&today),sizeof(today))) &&
            db.write("nova/wollay-quests/traveler/"+owner,journal.data(),int(journal.size())) &&
            db.write("nova/wollay-quests/site/"+site,shared.data(),int(shared.size()));
    });
}
}
