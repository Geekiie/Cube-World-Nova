#include "WollayJourney.cpp"
#include "sqlite3.h"
#include <memory>
#include <cstdio>
#include <cstdlib>
using namespace cube;
static void check(bool v,const char *why){if(!v){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
static void sql(const char *cmd){sqlite3 *db=nullptr;check(sqlite3_open("travel.db",&db)==SQLITE_OK,"db");check(sqlite3_exec(db,cmd,nullptr,nullptr,nullptr)==SQLITE_OK,"trigger");sqlite3_close(db);}
int main(){
    auto w=std::make_unique<World>(nullptr,false);check(w->m_database.open("travel.db"),"open");
    const std::string key="nova/weapon-spirit/v1/fernsword";spirits::Entry old;int x1=12,x2=13,y=15;
    auto bit=[&](int x){return 1ull<<(spirits::mix(unsigned(x)*0x9e3779b1u^unsigned(y)*0x85ebca6bu)&63u);};
    while(bit(x2)!=bit(x1))++x2;
    old.m.regions=bit(x1);old.m.places=1;old.m.points=6;
    check(w->m_database.write(key,reinterpret_cast<const char*>(&old.m),sizeof(old.m)),"old record");
    bool fresh=true;check(spirits::visitCountry(*w,old,key,x1,y,fresh) && !fresh && old.m.places==1,"original traversal remains credited");
    sql("CREATE TRIGGER fail_trip BEFORE INSERT ON blobs WHEN NEW.key='nova/weapon-spirit/v1/fernsword' BEGIN SELECT RAISE(ABORT,'travel'); END");
    check(!spirits::visitCountry(*w,old,key,x2,y,fresh) && !fresh && old.m.points==6,"failed chart write rolls back");
    sql("DROP TRIGGER fail_trip");check(spirits::visitCountry(*w,old,key,x2,y,fresh) && fresh && old.m.places==2 && old.m.points==12,"second actual country in same old bucket");
    w->m_database.close();check(w->m_database.open("travel.db"),"cold");auto *record=spirits::recall(*w,key);check(record && record->m.places==2,"remembered total");
    check(spirits::visitCountry(*w,*record,key,x1,y,fresh) && !fresh && spirits::visitCountry(*w,*record,key,x2,y,fresh) && !fresh,"both actual visits remembered");
    for(int i=0;i<80;++i)check(spirits::visitCountry(*w,*record,key,i,300,fresh) && fresh,"new country");
    check(record->m.places==82 && !spirits::visitCountry(*w,*record,key,20000,0,fresh),"beyond old cap, valid extent");
    spirits::Entry traveling;check(spirits::visitCountry(*w,traveling,"session/4/blade",x1,y,fresh) && fresh &&
      spirits::visitCountry(*w,traveling,"session/4/blade",x2,y,fresh) && fresh,"unsigned session retains both");
    std::puts("PASS: original travel memory, two real places with the same old bit, cold return, rollback, eighty distinct road stretches and session-only travel.");
}
