#include "cube/QuestCheckpoint.h"
#include "sqlite3.h"
#include <cstdio>
#include <cstdlib>
using namespace cube;
static void check(bool ok,const char *message){if(!ok){std::fprintf(stderr,"%s\n",message);std::exit(1);}}
int main(){
    Database db;check(db.open("encounters.db"),"open scratch book");
    const std::string a="by-seal/"+std::string(32,'a'),b="by-seal/"+std::string(32,'b'),site="7:16:32";
    const std::string first="WQ1\n7:16:32:1:0",last="WQ1\n7:16:32:6:42";
    const std::string place="nova/wollay-quests/site/"+site,book="nova/wollay-quests/traveler/";
    auto get=[&](const std::string &key){BytesIO v;bool found=false;check(db.readOptional(key,v,found),"query");return std::string(v.m_data.begin(),v.m_data.end());};
    check(quest_checkpoint::record(db,a,first,site,0,0),"first entry");
    sqlite3 *sql=nullptr;check(sqlite3_open("encounters.db",&sql)==SQLITE_OK,"second connection");
    check(sqlite3_exec(sql,"CREATE TRIGGER held BEFORE INSERT ON blobs WHEN NEW.key LIKE '%traveler/%' BEGIN SELECT RAISE(ABORT,'held'); END",nullptr,nullptr,nullptr)==SQLITE_OK,"interrupt");
    check(!quest_checkpoint::record(db,a,last,site,0,2) && get(place).empty() && get(book+a)==first,"both sides rolled back");
    check(sqlite3_exec(sql,"DROP TRIGGER held",nullptr,nullptr,nullptr)==SQLITE_OK,"retry");sqlite3_close(sql);
    check(quest_checkpoint::record(db,a,last,site,0,2) && get(place)=="1:2" && get(book+a)==last,"deed and reward");
    check(!quest_checkpoint::record(db,b,first,site,0,1) && get(book+b).empty(),"stale witness");
    check(quest_checkpoint::record(db,b,first,site,2,2) && get(book+a)==last,"separate traveler");
    db.close();check(db.open("encounters.db") && get(place)=="1:2" && get(book+b)==first,"cold return");
    check(!quest_checkpoint::record(db,"other",last,site,2,2) && !quest_checkpoint::record(db,b,last,site,2,0),"reject invalid owner and lost flags");
    std::puts("PASS shared change and private journal commit together, failed second write, exact retry, independent witness, cold return.");
}