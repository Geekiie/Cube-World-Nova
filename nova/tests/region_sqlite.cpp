#include "sqlite3.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

using Rows=std::vector<std::pair<std::string,std::vector<unsigned char>>>;

static Rows rows(sqlite3 *db) {
    sqlite3_stmt *s=nullptr;
    assert(sqlite3_prepare_v2(db,"SELECT key,value FROM blobs WHERE key GLOB 'mission*' OR key GLOB 'monster*' ORDER BY key",-1,&s,nullptr)==SQLITE_OK);
    Rows result;
    int step;
    while((step=sqlite3_step(s))==SQLITE_ROW) {
        auto *value=static_cast<const unsigned char*>(sqlite3_column_blob(s,1));
        int size=sqlite3_column_bytes(s,1);
        assert(value && size>0);
        result.emplace_back(reinterpret_cast<const char*>(sqlite3_column_text(s,0)),std::vector<unsigned char>(value,value+size));
    }
    assert(step==SQLITE_DONE && sqlite3_finalize(s)==SQLITE_OK);
    return result;
}

static void command(sqlite3 *db,const char *sql) {
    assert(sqlite3_exec(db,sql,nullptr,nullptr,nullptr)==SQLITE_OK);
}

static int save(sqlite3 *db,const std::string &sql,const Rows &records) {
    command(db,"SAVEPOINT nova_write_group");
    sqlite3_stmt *s=nullptr;
    int code=sqlite3_prepare_v2(db,sql.c_str(),-1,&s,nullptr);
    if(code==SQLITE_OK) for(const auto &r:records) {
        assert(sqlite3_bind_text(s,1,r.first.c_str(),-1,SQLITE_STATIC)==SQLITE_OK);
        assert(sqlite3_bind_blob(s,2,r.second.data(),static_cast<int>(r.second.size()),SQLITE_STATIC)==SQLITE_OK);
        code=sqlite3_step(s);
        if(code!=SQLITE_DONE) break;
        assert(sqlite3_reset(s)==SQLITE_OK);
    }
    sqlite3_finalize(s);
    if(code!=SQLITE_DONE) command(db,"ROLLBACK TO nova_write_group");
    command(db,"RELEASE nova_write_group");
    return code;
}

struct Database {
    sqlite3 *m_db;
    bool erase(const std::string &key);
    bool rename(const std::string &oldKey,const std::string &newKey);
};
#include "blob_key_operations.inc"

#ifdef CHECK_BLOB_KEY_OPERATIONS
static int countKey(sqlite3 *db,const char *key) {
    sqlite3_stmt *stmt=nullptr;
    assert(sqlite3_prepare_v2(db,"SELECT count(*) FROM blobs WHERE key=?",-1,&stmt,nullptr)==SQLITE_OK);
    assert(sqlite3_bind_text(stmt,1,key,-1,SQLITE_STATIC)==SQLITE_OK && sqlite3_step(stmt)==SQLITE_ROW);
    int count=sqlite3_column_int(stmt,0);
    assert(sqlite3_finalize(stmt)==SQLITE_OK);
    return count;
}
static void deliver(sqlite3 *writer,sqlite3 *reader) {
    Database db{writer},closed{nullptr};
    const char *bill="nova/regional-freight/v1/waybill/2046816254_2126123197";
    const char *paid="nova/regional-freight/v1/arrivals/4096_4094";
    assert(!closed.erase(bill) && !closed.rename(bill,paid));
    assert(db.erase(bill));
    command(writer,"INSERT INTO blobs VALUES('nova/regional-freight/v1/waybill/2046816254_2126123197',X'01')");
    command(writer,"CREATE TEMP TRIGGER holdcargo BEFORE DELETE ON blobs BEGIN SELECT RAISE(ABORT,'dock closed'); END");
    assert(!db.erase(bill) && countKey(reader,bill)==1);
    command(writer,"DROP TRIGGER holdcargo");
    command(writer,"SAVEPOINT ship");
    assert(db.erase(bill) && countKey(writer,bill)==0 && countKey(reader,bill)==1);
    command(writer,"ROLLBACK TO ship");command(writer,"RELEASE ship");
    assert(countKey(reader,bill)==1);
    command(writer,"BEGIN");
    assert(db.erase(bill));
    command(writer,"INSERT INTO blobs VALUES('nova/regional-freight/v1/arrivals/4096_4094',X'01')");
    assert(countKey(reader,bill)==1 && countKey(reader,paid)==0);
    command(writer,"COMMIT");
    assert(countKey(reader,bill)==0 && countKey(reader,paid)==1);
    command(writer,"INSERT INTO blobs VALUES('key-in-use',X'02')");
    assert(!db.rename(paid,"key-in-use") && countKey(reader,paid)==1);
    assert(db.rename(paid,"native-freight-receipt") && countKey(reader,paid)==0 &&
           countKey(reader,"native-freight-receipt")==1);
    puts("PASS native key changes, real bill salt, failed delete and collision, rollback, once-only delivery.");
}
#endif

int main(int argc,char **argv) {
    assert(argc==3 && sqlite3_libversion_number()==SQLITE_VERSION_NUMBER);
    std::ifstream f(argv[2]);
    const std::string sql{std::istreambuf_iterator<char>(f),std::istreambuf_iterator<char>()};
    sqlite3 *w=nullptr,*r=nullptr;
    assert(sqlite3_open(argv[1],&w)==SQLITE_OK && sqlite3_open(argv[1],&r)==SQLITE_OK);
#ifdef CHECK_BLOB_KEY_OPERATIONS
    deliver(w,r);
#endif
    auto original=rows(w),changed=original;
    assert(original.size()==128);
    for(auto &v:changed) v.second.back()^=11;
    auto before=sqlite3_total_changes(w);
    assert(save(w,sql,original)==SQLITE_DONE && sqlite3_total_changes(w)==before);
    const auto trigger="CREATE TRIGGER stop BEFORE INSERT ON blobs WHEN NEW.key='"+changed[64].first+"' BEGIN SELECT RAISE(ABORT,'test fault'); END";
    command(w,trigger.c_str());
    command(w,"BEGIN");
    command(w,"INSERT INTO blobs VALUES('outer/native-test',X'01')");
    assert(save(w,sql,changed)==SQLITE_CONSTRAINT && !sqlite3_get_autocommit(w));
    assert(rows(w)==original && rows(r)==original);
    command(w,"COMMIT");command(w,"DROP TRIGGER stop");
    command(r,"BEGIN IMMEDIATE");
    assert(save(w,sql,changed)==SQLITE_BUSY && sqlite3_get_autocommit(w));
    command(r,"ROLLBACK");
    command(w,"ALTER TABLE blobs RENAME TO presave");
    assert(save(w,sql,changed)==SQLITE_ERROR && sqlite3_get_autocommit(w));
    command(w,"ALTER TABLE presave RENAME TO blobs");
    assert(rows(r)==original && save(w,sql,changed)==SQLITE_DONE);
    assert(sqlite3_close(w)==SQLITE_OK && sqlite3_close(r)==SQLITE_OK);
    assert(sqlite3_open(argv[1],&r)==SQLITE_OK && rows(r)==changed && sqlite3_close(r)==SQLITE_OK);
    std::printf("PASS embedded SQLite %s; 128 real rows, no-op, nested partial rollback, reserved lock, missing table, retry, close/reopen.\n",sqlite3_libversion());
}
