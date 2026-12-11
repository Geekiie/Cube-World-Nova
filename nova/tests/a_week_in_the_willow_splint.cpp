#include "cube/RangerRecovery.h"
#include "sqlite3.h"
#include <cstdio>
#include <cstdlib>
using namespace cube;namespace ranger=cube::wollay::ranger;
static void check(bool b,const char*s){if(!b){std::fprintf(stderr,"%s\n",s);std::exit(1);}}
static void sql(const char *q){sqlite3 *d{};check(sqlite3_open("splint.db",&d)==SQLITE_OK,"db");check(sqlite3_exec(d,q,nullptr,nullptr,nullptr)==SQLITE_OK,"trigger");sqlite3_close(d);}
int main(){
    Database db;check(db.open("splint.db"),"database");int day=500;
    check(ranger::bandageDay(db,"5:22:18",day) && day<0,"unknown historic date");
    sql("CREATE TRIGGER busy BEFORE INSERT ON blobs WHEN NEW.key LIKE 'nova/wollay-quests/site/%' BEGIN SELECT RAISE(ABORT,'busy'); END");
    const std::string site="5:22:18",who="by-seal/fern",key="nova/wollay-quests/";
    check(!ranger::keepBandage(db,who,site,"new quest leaf",3,12),"second write fails");
    BytesIO bytes;bool found=false;check(ranger::bandageDay(db,site,day) && day<0 && db.readOptional(key+"traveler/"+who,bytes,found) && !found,"no incomplete rescue");
    sql("DROP TRIGGER busy");check(ranger::keepBandage(db,who,site,"new quest leaf",3,12) && ranger::bandageDay(db,site,day) && day==12,"first care");
    check(ranger::keepBandage(db,who,site,"new quest leaf",3,26) && ranger::bandageDay(db,site,day) && day==12,"date is not renewed");
    check(db.read(key+"site/"+site,bytes) && bytes.size()==3 && std::string(bytes.m_data.begin(),bytes.m_data.end())=="1:3","existing shared-site format");
    check(ranger::bandageDay(db,"5:23:18",day) && day<0,"different ranger camp");
    std::puts("PASS: older undated rescue, failed and retried care, original date, existing flags and separate sites.");
}
