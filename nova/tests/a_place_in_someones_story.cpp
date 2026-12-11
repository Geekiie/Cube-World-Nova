#include "cube/QuestCheckpoint.h"
#include "sqlite3.h"
#include <cstdio>
#include <cstdlib>
using namespace cube;
static void check(bool ok,const char *message){if(!ok){std::fprintf(stderr,"%s\n",message);std::exit(1);}}
int main(){
    Database db;check(db.open("witness.db"),"scratch book");
    const std::string owner="by-seal/"+std::string(32,'a'),guest="by-seal/"+std::string(32,'f');
    const std::string rooted="WQ1\n5:9:11:4:0:400:500:21",witness="WQ1\n5:9:11:7:0:400:500:21";
    check(quest_checkpoint::personal(db,owner,rooted) && quest_checkpoint::personal(db,guest,rooted),"two site records");
    sqlite3 *sql=nullptr;check(sqlite3_open("witness.db",&sql)==SQLITE_OK,"scratch storage");
    check(sqlite3_exec(sql,"CREATE TRIGGER stuck BEFORE INSERT ON blobs BEGIN SELECT RAISE(ABORT,'hold'); END",nullptr,nullptr,nullptr)==SQLITE_OK,"interruption");
    check(!quest_checkpoint::personal(db,guest,witness),"failed witness remains available");
    check(sqlite3_exec(sql,"DROP TRIGGER stuck",nullptr,nullptr,nullptr)==SQLITE_OK,"release");sqlite3_close(sql);
    check(!quest_checkpoint::personal(db,guest,"damaged") && quest_checkpoint::personal(db,guest,witness),"retry");
    db.close();check(db.open("witness.db"),"cold storage");
    for(const auto &profile:{owner,guest}){BytesIO value;bool found=false;
        check(db.readOptional("nova/wollay-quests/traveler/"+profile,value,found) && found &&
            std::string(value.m_data.begin(),value.m_data.end())==(profile==owner?rooted:witness),"personal visit survives");}
    std::puts("PASS failed witness write, preserved anchor, two independent visitors and cold journal.");
}