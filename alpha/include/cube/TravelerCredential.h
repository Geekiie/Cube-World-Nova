#pragma once
#include "cube/BytesIO.h"
#include "cube/Database.h"
#include <random>
#include <string>

namespace cube::traveler {
// Shared by the journal and surface chart. INSERT OR IGNORE + reread elects one
// identity if the script callback and streaming thread first meet the traveler together.
inline bool validCredential(const std::string &value)
{
    return value.size()==32 && value.find_first_not_of("0123456789abcdef")==std::string::npos;
}
inline bool preChartSlot(Database &db,int slot)
{
    if (!db.isOpen() || slot<0) return false;
    BytesIO value; bool found=false;
    return db.readOptional("nova/charts/v1/new-slot/"+std::to_string(slot),value,found) && !found;
}
inline std::string credential(Database &db,int slot)
{
    if (slot<0 || !db.isOpen()) return {};
    const std::string key="nova/wollay-quests/traveler/"+std::to_string(slot);
    BytesIO value; bool found=false;
    if (!db.readOptional(key,value,found)) return {};
    if (!found) {
        static constexpr char digits[]="0123456789abcdef";
        std::string token;
        try {
            std::random_device entropy;
            for (int part=0;part<4;++part) {
                unsigned bits=entropy();
                for (int digit=0;digit<8;++digit,bits>>=4) token.push_back(digits[bits&15u]);
            }
        } catch (...) { return {}; }
        if (!db.insertIfMissing(key,token.data(),32) || !db.readOptional(key,value,found) || !found) return {};
    }
    std::string token(value.m_data.begin(),value.m_data.end());
    return validCredential(token)?token:std::string{};
}
}
