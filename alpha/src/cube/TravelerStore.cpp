#include "cube/Database.h"
#include "cube/BytesIO.h"
#include "sqlite3.h"
#include <cstring>
#include <map>
#include <sstream>
#include <vector>

namespace cube {
namespace {
struct Statement {
    sqlite3_stmt *s=nullptr;
    Statement(sqlite3 *db,const char *sql){sqlite3_prepare_v2(db,sql,-1,&s,nullptr);}
    ~Statement(){sqlite3_finalize(s);}
    bool text(int i,const std::string &v){return s && sqlite3_bind_text(s,i,v.data(),int(v.size()),SQLITE_TRANSIENT)==SQLITE_OK;}
    bool done(){return sqlite3_step(s)==SQLITE_DONE;}
};
struct Transaction {
    sqlite3 *db;sqlite3_mutex *mutex;bool open;
    explicit Transaction(sqlite3 *connection):db(connection),mutex(sqlite3_db_mutex(db)),open(false) {
        sqlite3_mutex_enter(mutex);open=sqlite3_exec(db,"BEGIN IMMEDIATE",nullptr,nullptr,nullptr)==SQLITE_OK;
    }
    bool finish(){
        if(!open || sqlite3_exec(db,"COMMIT",nullptr,nullptr,nullptr)!=SQLITE_OK)return false;open=false;return true;
    }
    ~Transaction(){if(open)sqlite3_exec(db,"ROLLBACK",nullptr,nullptr,nullptr);sqlite3_mutex_leave(mutex);}
};
bool removeKey(sqlite3 *db,const std::string &key){
    Statement erase(db,"DELETE FROM blobs WHERE key=?");return erase.text(1,key) && erase.done();
}
}
bool Database::adoptTraveler(const std::string &prefix,const std::string &suffix,const std::string &canonical,
                            bool (*merge)(BytesIO &,const BytesIO &))
{
    if(!m_db || prefix.empty() || canonical.empty())return false;
    // 2.2.17 (freezes): aliases come only from earlier builds' saves, so once a path has none left this
    // session the scan (a range query, and a transaction when it found some) is not run again on each
    // load (local::talk, the Scar ledger, every traveler record read on the frame).
    const std::string memo=prefix+''+suffix+''+canonical;
    if(adoptedBefore(memo))return true;
    const bool adoptedNow=adoptAliases(prefix,suffix,canonical,merge);
    if(adoptedNow)adopted(memo);
    return adoptedNow;
}
bool Database::adoptAliases(const std::string &prefix,const std::string &suffix,const std::string &canonical,
                            bool (*merge)(BytesIO &,const BytesIO &))
{
    // The half-open index range confines scans to this feature's records.
    std::string end=prefix; ++end.back();
    auto bind=[&](Statement &q){return q.text(1,prefix) && q.text(2,end) && q.text(3,canonical) && q.text(4,suffix);};
    const char *where=" FROM blobs WHERE key>=?1 AND key<?2 AND key!=?3 AND (?4='' OR substr(key,-length(?4))=?4)";
    const std::string exists=std::string("SELECT 1")+where+" LIMIT 1";
    {
        Statement q(m_db,exists.c_str());if(!bind(q))return false;
        int rc=sqlite3_step(q.s);if(rc==SQLITE_DONE)return true;if(rc!=SQLITE_ROW)return false;
    }
    Transaction transaction(m_db);if(!transaction.open)return false;
    std::vector<std::string> keys;BytesIO merged;
    const std::string select=std::string("SELECT key,value")+where+" OR key=?3 ORDER BY rowid";
    {
        Statement q(m_db,select.c_str());if(!bind(q))return false;
        int rc;
        while((rc=sqlite3_step(q.s))==SQLITE_ROW){
            auto k=reinterpret_cast<const char*>(sqlite3_column_text(q.s,0));
            auto bytes=static_cast<const char*>(sqlite3_column_blob(q.s,1));int n=sqlite3_column_bytes(q.s,1);
            if(!k || !bytes || n<=0)return false;
            BytesIO b;b.m_data.assign(bytes,bytes+n);if(!merge(merged,b))return false;
            if(canonical!=k)keys.emplace_back(k);
        }
        if(rc!=SQLITE_DONE)return false;
    }
    // 2.2.17: raw deletes and a possible rollback below; the kept rows are read again.
    forgetReads();
    if(!keys.empty()){
        if(!write(canonical,merged))return false;
        for(const auto &k:keys)if(!removeKey(m_db,k))return false;
    }
    const bool committed=transaction.finish();
    forgetReads();
    return committed;
}
bool Database::deleteWorldSlot(int slot,int oldCount)
{
    if (!m_db || slot<0 || slot>=oldCount) return false;
    // 2.2.18 (FREEZE K): the world catalog is written through writeLater (GameController::addWorldInfo);
    // its rows are on the file before these raw key moves.
    flushLater();
    Transaction transaction(m_db);
    if (!transaction.open) return false;
    BytesIO count; bool found=false;
    if (!readOptional("num",count,found) || !found || count.size()!=4) return false;
    int stored=0;count.read(&stored,4);
    if (stored!=oldCount || !removeKey(m_db,std::to_string(slot)) || sqlite3_changes(m_db)!=1) return false;
    for (int i=slot+1;i<oldCount;++i) {
        Statement move(m_db,"UPDATE blobs SET key=? WHERE key=?");
        if (!move.text(1,std::to_string(i-1)) || !move.text(2,std::to_string(i)) || !move.done() || sqlite3_changes(m_db)!=1) return false;
    }
    --stored;
    forgetReads(); // 2.2.17: raw key moves
    return write("num",reinterpret_cast<const char*>(&stored),4) && transaction.finish();
}
bool Database::characterSlot(int slot,int oldCount,BytesIO *newCharacter)
{
    if(!m_db || slot<0 || oldCount<0 || (newCharacter?slot!=oldCount:slot>=oldCount))return false;
    flushLater(); // 2.2.18: rows queued by writeLater land before the raw key moves below
    Transaction transaction(m_db);if(!transaction.open)return false;
    BytesIO count;bool found=false;if(!readOptional("num",count,found))return false;
    int stored=0;
    if(found){if(count.size()!=sizeof(stored))return false;count.read(&stored,sizeof(stored));}
    if(stored!=oldCount)return false;
    const char *fields[]={"","nova/wollay-quests/traveler/","nova/wollay-home/owner/","nova/charts/v1/new-slot/"};
    for(auto field:fields){
        std::string pre=field;if(!removeKey(m_db,pre+std::to_string(slot)))return false;
        if(!newCharacter)for(int i=slot+1;i<oldCount;++i){
            Statement move(m_db,"UPDATE blobs SET key=? WHERE key=?");
            if(!move.text(1,pre+std::to_string(i-1)) || !move.text(2,pre+std::to_string(i)) || !move.done())return false;
        }
    }
    if (newCharacter && (!write(std::to_string(slot),*newCharacter) ||
        !write("nova/charts/v1/new-slot/"+std::to_string(slot),"1",1))) return false;
    int total=oldCount+(newCharacter?1:-1);
    forgetReads(); // 2.2.17: raw key moves
    return write("num",reinterpret_cast<char*>(&total),sizeof(total)) && transaction.finish();
}
namespace traveler {
bool mergeQuest(BytesIO &merged,const BytesIO &next)
{
    struct Row {long long stage,reward;std::string line;};
    std::map<std::string,Row> rows;
    for(const BytesIO *source:{static_cast<const BytesIO*>(&merged),&next}){
        if(source->size()==0){if(source==&next)return false;continue;}
        std::istringstream in(std::string(source->m_data.begin(),source->m_data.end()));
        std::string line;if(!std::getline(in,line) || line!="WQ1")return false;
        while(std::getline(in,line)){
            if(line.empty() || line.find_first_not_of("0123456789:-")!=std::string::npos)return false;
            std::vector<long long> fields;std::istringstream split(line);std::string part;
            while(std::getline(split,part,':')){
                std::istringstream num(part);long long value;if(!(num>>value) || !num.eof())return false;fields.push_back(value);
            }
            if((fields.size()!=5 && fields.size()!=8) || fields[0]<=0 || fields[3]<1 || fields[4]<0 || fields[4]>1000000)return false;
            auto id=std::to_string(fields[0])+":"+std::to_string(fields[1])+":"+std::to_string(fields[2]);
            auto old=rows.find(id);
            if(old==rows.end() || fields[3]>old->second.stage || (fields[3]==old->second.stage && fields[4]>=old->second.reward))
                rows[id]={fields[3],fields[4],line};
        }
    }
    std::string result="WQ1";for(const auto &entry:rows)result+="\n"+entry.second.line;
    merged.m_data.assign(result.begin(),result.end());merged.m_offset=0;return true;
}
} }
