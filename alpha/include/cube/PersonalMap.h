#pragma once
#include "cube/TravelerCredential.h"
#include <set>
#include <utility>

namespace cube {
// Only discoveries use these keys. Native terrain sprites remain cached once per map database.
struct PersonalMap {
    std::string prefix;
    bool inherit=false;
    std::set<std::pair<int,int>> changedRegions;
    static std::string realm(int seed,const std::string &endpoint) {
        return std::to_string(seed)+"/"+(endpoint.empty()?"local":"server-"+endpoint);
    }
    static std::string key(const std::string &owner,const std::string &realm) {
        return traveler::validCredential(owner) ? "nova/charts/v1/"+owner+"/"+realm+"/" : std::string{};
    }
    static std::string ownerSeed(const std::string &owner,int seed) {
        return traveler::validCredential(owner) ? "nova/charts/v1/"+owner+"/"+std::to_string(seed)+"/" : std::string{};
    }
    bool owns(const std::string &owner,int seed) const {
        auto root=ownerSeed(owner,seed);
        return !root.empty() && prefix.compare(0,root.size(),root)==0;
    }
    static bool readPreview(Database &db,const std::string &owner,int seed,BytesIO &value) {
        const auto root=ownerSeed(owner,seed);
        BytesIO last; bool found=false;
        if (root.empty() || !db.readOptional(root+"last-preview",last,found) || !found) return false;
        std::string scope(last.m_data.begin(),last.m_data.end());
        return scope.size()>root.size() && scope.compare(0,root.size(),root)==0 &&
            db.readOptional(scope+"preview",value,found) && found;
    }
    bool writePreview(Database &db,const std::string &owner,int seed,BytesIO &value) const {
        if (!owns(owner,seed)) return false;
        BytesIO last;last.write(prefix.data(),int(prefix.size()));
        return db.writePair(prefix+"preview",value,ownerSeed(owner,seed)+"last-preview",last);
    }
    bool bind(Database &db,const std::string &owner,int seed,const std::string &endpoint,bool returning) {
        prefix.clear(); inherit=false; changedRegions.clear();
        const auto authority=realm(seed,endpoint), scope=key(owner,authority);
        if (scope.empty() || !db.isOpen()) return false;
        BytesIO setting; bool found=false;
        if (!db.readOptional(scope+"legacy",setting,found)) return false;
        if (!found) {
            char allow=0;
            if (returning) {
                // Old map_<name> files do not identify their seed or server. Bind each file's
                // old rows to the first proven returning authority, including online_<seed>.
                const std::string origin="nova/charts/v1/legacy-authority";
                if (!db.insertIfMissing(origin,authority.data(),int(authority.size()))) return false;
                BytesIO first;
                if (!db.readOptional(origin,first,found) || !found) return false;
                allow=std::string(first.m_data.begin(),first.m_data.end())==authority;
            }
            if (!db.insertIfMissing(scope+"legacy",&allow,1) || !db.readOptional(scope+"legacy",setting,found) || !found) return false;
        }
        if (setting.size()!=1 || (setting.m_data[0]!=0 && setting.m_data[0]!=1)) return false;
        prefix=scope; inherit=setting.m_data[0]!=0;
        return true;
    }
    bool read(Database &db,const std::string &name,BytesIO &out) const {
        if (prefix.empty() || !db.isOpen()) return false;
        bool found=false;
        if (!db.readOptional(prefix+name,out,found)) return false;
        if (!found && inherit && !db.readOptional(name,out,found)) return false;
        return found;
    }
    bool write(Database &db,const std::string &name,BytesIO &value) const {
        return !prefix.empty() && db.isOpen() && db.write(prefix+name,value);
    }
    // 2.2.17 (freezes): a list the game thread writes (a lead's place reached, a told rumour) is queued for
    // the chart file's writer thread (Database::writeLater) instead of waiting for it beside the map thread.
    bool writeLater(Database &db,const std::string &name,BytesIO &value) const {
        if (prefix.empty() || !db.isOpen()) return false;
        db.writeLater(prefix+name,value);
        return true;
    }
};
}
