#include "Nova.h"
// Database wraps SQLite storage and compressed, scrambled binary values.
#include "cube/Database.h"
#include "cube/Frontier.h"
#include <filesystem>
#include "cube/WorldCard.h"
#include "cube/WorldCatalog.h"
#include <memory>
#include <limits>

#include <iostream>
#include <algorithm>
#include <charconv>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <cstring>
#include <set>
#include <string_view>
#include <windows.h>
#include "cube/GuildContracts.h"
#include <string.h>

#include "../../thirdparty/sqlite/sqlite3.h"
#include <zlib.h>
#undef compress

// Include WorldMap directly because this file does not use the world definition.
#include "cube/BytesIO.h"

namespace cube {

// The scrambling swaps byte i with byte (i + kScrambleOffsets[i % 44]) % size.
static const int kScrambleOffsets[44] = {4242, 9551,  840,   84800, 9242, 9846,  127,   9,     9483, 394,    123,
                                         4834, 32444, 24355, 2433,  17,   34234, 42342, 4243,  14,   184934, 1987,
                                         3094, 1901,  89409, 4813,  37,   143,   3490,  19483, 1343, 432,    84732,
                                         9184, 9612,  1233,  3434,  1839, 2984,  1993,  2984,  4895, 816583, 13};

// 2.2.17 (FREEZES F): the queue of writeLater, written in order by this database's own writer thread.
struct Database::Later {
    struct Op {
        std::string key, value;
        bool erase = false;
    };
    std::mutex lock;
    std::condition_variable wake, idle;
    std::deque<Op> queue;
    Op inflight;       // the op the writer is doing now (valid while busy)
    bool busy = false;
    bool stop = false;
    std::thread worker;
    std::string archiveName; // also identifies loose replacements when the original is absent
    // 2.2.17 (FREEZES F, second part): rows of the families the frame reads again and again (a guild's
    // book, member and roll on every talk, ecology sites, the ward's notes, the traveler records) are
    // kept in memory once read: found or absent. Every write or erase through this object updates or
    // forgets them; a rollback or a raw multi-row change forgets them all (forget()).
    struct Cached { bool found = false; std::string value; };
    std::mutex cacheLock;
    std::vector<std::string> cachedFamilies;          // key prefixes kept
    std::unordered_map<std::string, Cached> cache;
    size_t cacheBytes = 0;
    unsigned long long generation = 0;                // bumped by every change, so a slow read never stores a stale row
    std::unordered_set<std::string> adopted;          // adoptTraveler paths with no alias left this session
    bool keeps(const std::string &key) const
    {
        for (const auto &f : cachedFamilies)
            if (key.compare(0, f.size(), f) == 0) return true;
        return false;
    }
    void forget()
    {
        std::lock_guard<std::mutex> hold(cacheLock);
        cache.clear();
        adopted.clear();
        cacheBytes = 0;
        ++generation;
    }
    // A write (found) or erase (!found) of key went through: the cache holds what the file will hold.
    void changed(const std::string &key, bool found, const char *data, size_t size)
    {
        std::lock_guard<std::mutex> hold(cacheLock);
        ++generation;
        if (cachedFamilies.empty() || !keeps(key)) return;
        auto it = cache.find(key);
        if (it != cache.end()) { cacheBytes -= it->second.value.size(); cache.erase(it); }
        store(key, found, data, size);
    }
    // Under cacheLock.
    void store(const std::string &key, bool found, const char *data, size_t size)
    {
        if (size > 256 * 1024) return;
        if (cache.size() >= 16384 || cacheBytes + size > 24u * 1024 * 1024) { cache.clear(); cacheBytes = 0; }
        Cached c;
        c.found = found;
        if (found && data && size) c.value.assign(data, size);
        cacheBytes += c.value.size();
        cache[key] = std::move(c);
    }
    // The newest queued or in-flight op for key (the row as it will be), or null. Under lock.
    const Op *find(const std::string &key) const
    {
        for (auto it = queue.rbegin(); it != queue.rend(); ++it)
            if (it->key == key) return &*it;
        return busy && inflight.key == key ? &inflight : nullptr;
    }
    // An immediate write or erase of key supersedes its queued ops; true when one is being written right
    // now (its stale value would land after the immediate one, so the caller queues its own after it).
    // Never waits, so it is safe inside writeAtomically (which holds the connection's mutex).
    bool settle(const std::string &key)
    {
        std::lock_guard<std::mutex> hold(lock);
        queue.erase(std::remove_if(queue.begin(), queue.end(), [&](const Op &o) { return o.key == key; }), queue.end());
        return busy && inflight.key == key;
    }
    void push(Op op)
    {
        std::lock_guard<std::mutex> hold(lock);
        queue.push_back(std::move(op));
        wake.notify_all();
    }
};

Database::Database()
    : m_db(nullptr), m_later(new Later)
{}

Database::~Database()
{
    close();
    delete m_later;
    m_later = nullptr;
}

void Database::close()
{
    // 2.2.17: everything queued by writeLater is written first, then the writer thread ends.
    if (m_later) {
        {
            std::lock_guard<std::mutex> hold(m_later->lock);
            m_later->stop = true;
            m_later->wake.notify_all();
        }
        if (m_later->worker.joinable()) m_later->worker.join();
        std::lock_guard<std::mutex> hold(m_later->lock);
        m_later->stop = false;
        m_later->queue.clear();
        m_later->archiveName.clear();
    }
    if (m_later) {
        m_later->forget();
        std::lock_guard<std::mutex> hold(m_later->cacheLock);
        m_later->cachedFamilies.clear();
    }
    if (m_db) {
        sqlite3_close(m_db);
        m_db = nullptr;
    }
}

void BytesIO::compress()
{
    m_offset = 0;
    std::vector<char> compressed;
    cube::compress(m_data, compressed);
    m_data = compressed;
}

#ifdef CUBE_SERVER
// Sizes the compression buffer for the worst case, then shrinks it to the deflated size.
void compress(const std::vector<char> &data, std::vector<char> &result)
{
    uLong dataSize = data.size();
    uLongf size = (uLongf)(dataSize * 1.1) + 12;
    result.resize(size);
    ::z_compress((Bytef *)&result[0], &size, (const Bytef *)&data[0], dataSize);
    result.resize(size);
}
#endif

void BytesIO::decompress() {tryDecompress();}

bool BytesIO::tryDecompress()
{
    m_offset=0;
    std::vector<char> unpacked;
    if(!cube::decompress(m_data,unpacked)){m_data.clear();return false;}
    m_data.swap(unpacked);
    return true;
}

bool decompress(const std::vector<char> &data,std::vector<char> &result)
{
    return decompress(data,result,size_t((std::numeric_limits<int>::max)()));
}

bool decompress(const std::vector<char> &data,std::vector<char> &result,size_t limit)
{
    if(data.empty() || data.size()>(std::numeric_limits<uInt>::max)())return false;
    z_stream stream{};
    if(inflateInit(&stream)!=Z_OK)return false;
    struct End {z_stream &s;~End(){inflateEnd(&s);}} end{stream};
    stream.avail_in=static_cast<uInt>(data.size());
    stream.next_in=reinterpret_cast<Bytef *>(const_cast<char *>(data.data()));
    const size_t original=result.size();
    unsigned char chunk[65536];
    for(;;) {
        stream.next_out=chunk;stream.avail_out=sizeof(chunk);
        const int status=inflate(&stream,Z_NO_FLUSH);
        const size_t count=sizeof(chunk)-stream.avail_out;
        if((status!=Z_OK && status!=Z_STREAM_END) || count>limit || (status==Z_OK && !count && !stream.avail_in)) {
            result.resize(original);
            return false;
        }
        if(count)result.insert(result.end(),chunk,chunk+count);
        limit-=count;
        if(status==Z_STREAM_END)return true;
    }
}

void BytesIO::descramble()
{
    int offsetCount = sizeof(kScrambleOffsets) / sizeof(kScrambleOffsets[0]);
    for (int i = size() - 1; 0 <= i; i--) {
        size_t other = (i + kScrambleOffsets[i % offsetCount]) % m_data.size();
        std::swap(m_data[i], m_data[other]);
    }
    for (int i = 0; i < size(); i++) {
        m_data[i] = 255 - m_data[i];
    }
}

namespace {
// DELETE and UPDATE finish with SQLITE_DONE, including idempotent operations
// on absent keys. Preserve step/bind errors and failed statement finalization.
bool changeBlobKey(sqlite3 *db,const char *sql,const std::string &first,const std::string *second=nullptr)
{
    if (!db) return false;
    sqlite3_stmt *statement=nullptr;
    int rc=sqlite3_prepare_v2(db,sql,-1,&statement,nullptr);
    if (rc==SQLITE_OK) rc=sqlite3_bind_text(statement,1,first.data(),static_cast<int>(first.size()),SQLITE_STATIC);
    if (rc==SQLITE_OK && second) rc=sqlite3_bind_text(statement,2,second->data(),static_cast<int>(second->size()),SQLITE_STATIC);
    if (rc==SQLITE_OK) rc=sqlite3_step(statement);
    const int finished=sqlite3_finalize(statement);
    return rc==SQLITE_DONE && finished==SQLITE_OK;
}
}
bool Database::erase(const std::string &key)
{
    const bool writing = m_later && m_later->settle(key);
    const bool ok = changeBlobKey(m_db,"DELETE FROM blobs WHERE key=?",key);
    if (writing) m_later->push({key, std::string(), true}); // after the in-flight write of the old row
    if (m_later) { if (ok) m_later->changed(key, false, nullptr, 0); else m_later->forget(); }
    return ok;
}

bool Database::isOpen()
{
    return m_db != nullptr;
}

namespace {
// 2.2.15 (the player: freezes "still there"): the world, map and character files are written from the game
// thread (residents' orders, ecology sites, the host's records), and with SQLite's default
// synchronous=FULL every commit waited for two flushes to the disk; on this slow, shared drive a
// flush took 0.3-1.6 s (sampled: NtFlushBuffersFile under writeOrder<House>, ecology::readSite,
// wollay::commit). synchronous=OFF hands the pages to Windows and returns. A crash of the game still
// loses nothing written (the system has the pages); only a power cut or a system crash in the middle
// of a commit could damage a save. The rollback journal stays (no -wal files beside the saves).
void quick(sqlite3 *db)
{
    if (db) sqlite3_exec(db, "PRAGMA synchronous=OFF;", nullptr, nullptr, nullptr);
}
}

bool Database::openArchive(const std::string &path)
{
    namespace fs = std::filesystem;
    close();
    fs::path file = fs::u8path(path);
    if (file.empty()) return false;
    const auto name = file.filename().u8string();
    m_later->archiveName = name;
    const bool stock = name == "data1.db" || name == "data2.db" || name == "data3.db" || name == "data4.db";
    if (stock && !file.has_parent_path() && GetFileAttributesW(file.c_str()) == INVALID_FILE_ATTRIBUTES &&
        GetLastError() == ERROR_FILE_NOT_FOUND) {
        // Shortcuts can supply a different working directory. An explicitly selected file takes precedence.
        std::wstring exe(32768, L'\0');
        const auto length = GetModuleFileNameW(nullptr, exe.data(), static_cast<DWORD>(exe.size()));
        if (length && length < exe.size()) {
            exe.resize(length);
            file = fs::path(exe).parent_path() / file;
        }
    }
    sqlite3 *candidate = nullptr;
    sqlite3_stmt *schema = nullptr;
    const bool valid = sqlite3_open_v2(file.u8string().c_str(), &candidate, SQLITE_OPEN_READONLY, nullptr) == SQLITE_OK &&
        sqlite3_prepare_v2(candidate, "SELECT key,value FROM blobs LIMIT 0", -1, &schema, nullptr) == SQLITE_OK;
    sqlite3_finalize(schema);
    if (valid) m_db = candidate;
    else if (candidate) sqlite3_close(candidate);
    return valid;
}

bool Database::openClockPeer(const Database &source)
{
    close();
    const char *file=source.m_db?sqlite3_db_filename(source.m_db,"main"):nullptr;
    if(!file || !*file)return false;
    if(sqlite3_open_v2(file,&m_db,SQLITE_OPEN_READWRITE|SQLITE_OPEN_FULLMUTEX,nullptr)!=SQLITE_OK) {
        close();return false;
    }
    sqlite3_busy_timeout(m_db,2000);
    quick(m_db);
    return true;
}

bool Database::open(const std::string &path)
{
    return open(path,0);
}

bool Database::open(const std::string &path,int busyMilliseconds)
{
    close();
    if (sqlite3_open(path.c_str(), &m_db) != SQLITE_OK) {
        close();
        return false;
    }
    if (busyMilliseconds>0) sqlite3_busy_timeout(m_db,busyMilliseconds);
    quick(m_db);
    sqlite3_exec(m_db, "CREATE TABLE IF NOT EXISTS blobs(key TEXT PRIMARY KEY, value BLOB);", nullptr, nullptr, nullptr);
    return true;
}

// Check layout provenance before a host or a menu opens a legacy save.
// In particular no schema or journal is created while enumerating rows.
bool world_catalog::retiredFile(const std::string &path) {
    sqlite3 *db=nullptr;
    sqlite3_stmt *row=nullptr;
    bool closed=true;
    const char *sql="SELECT EXISTS(SELECT 1 FROM blobs WHERE key IN "
        "('nova/frontier/former-atlas/v1','nova/vigil/1','nova/wick/campaign/1')) OR "
        "(NOT EXISTS(SELECT 1 FROM blobs WHERE key IN ('nova/frontier/first-regions/v1','nova/ranges/1')) "
        "AND EXISTS(SELECT 1 FROM blobs WHERE key='nova/ash/2' OR key GLOB 'nova/ash/terrain3/arrived/?*' "
        "OR key GLOB 'nova/ash/terrain3/[0-9]*_[0-9]*' OR key GLOB 'nova/ash/2/visitors/?*'))";
    if(sqlite3_open_v2(path.c_str(),&db,SQLITE_OPEN_READONLY,nullptr)==SQLITE_OK &&
       sqlite3_prepare_v2(db,sql,-1,&row,nullptr)==SQLITE_OK && sqlite3_step(row)==SQLITE_ROW)
        closed=sqlite3_column_int(row,0)!=0;
    sqlite3_finalize(row);
    if(db)sqlite3_close(db);
    return closed;
}

// Historical saves already have a blobs table. Only a newly created schema receives the ward marker.
bool world_card::savedLayout(const std::string &path,Layout &layout)
{
    sqlite3 *db=nullptr;
    sqlite3_stmt *row=nullptr;
    bool found=false;
    if(sqlite3_open_v2(path.c_str(),&db,SQLITE_OPEN_READONLY,nullptr)==SQLITE_OK &&
       sqlite3_prepare_v2(db,"SELECT EXISTS(SELECT 1 FROM blobs WHERE key='nova/living-world/layout' AND value=X'04'),"
                             "EXISTS(SELECT 1 FROM blobs WHERE key='nova/living-world/market-territories' AND value=X'07')",
                          -1,&row,nullptr)==SQLITE_OK && sqlite3_step(row)==SQLITE_ROW) {
        layout=!sqlite3_column_int(row,0)?Original:sqlite3_column_int(row,1)?Seas:Living;
        found=true;
    }
    sqlite3_finalize(row);
    if(db)sqlite3_close(db);
    return found;
}

namespace {
// A session could end before the first pickup or boss kill. An arrival
// receipt or terrain edit may be the only evidence of the older geography.
// Ordinary districts share the terrain key family but carry their own
// generator marker. Freeze the choice even if a receipt is later cleared.
bool rememberFormerAtlas(sqlite3 *db)
{
    constexpr const char *sql=
        "SELECT CASE WHEN EXISTS(SELECT 1 FROM blobs WHERE key IN "
        "('nova/frontier/first-regions/v1','nova/frontier/former-atlas/v1','nova/ranges/1')) THEN 0 "
        "ELSE EXISTS(SELECT 1 FROM blobs WHERE key='nova/ash/2' OR key GLOB 'nova/ash/terrain3/arrived/?*' "
        "OR key GLOB 'nova/ash/terrain3/[0-9]*_[0-9]*' OR key GLOB 'nova/ash/2/visitors/?*') END";
    sqlite3_stmt *q=nullptr;
    if(sqlite3_prepare_v2(db,sql,-1,&q,nullptr)!=SQLITE_OK)return false;
    const bool ok=sqlite3_step(q)==SQLITE_ROW;
    const bool old=ok && sqlite3_column_int(q,0)!=0;
    if(sqlite3_finalize(q)!=SQLITE_OK || !ok)return false;
    if(!old)return true;
    return sqlite3_exec(db,"INSERT OR IGNORE INTO blobs SELECT 'nova/frontier/former-atlas/v1',X'01' "
        "WHERE NOT EXISTS(SELECT 1 FROM blobs WHERE key IN ('nova/frontier/first-regions/v1','nova/ranges/1'))",
        nullptr,nullptr,nullptr)==SQLITE_OK;
}
}

bool Database::openWorld(const std::string &path, bool &hasMarketWard, bool &compactSettlements, bool &livingGeography)
{
    close();
    hasMarketWard = false;
    compactSettlements = false;
    livingGeography = false;
    if (sqlite3_open(path.c_str(), &m_db) == SQLITE_OK) {
        sqlite3_busy_timeout(m_db, 5000);
        quick(m_db);
        // 2.2.17 (freezes): the families the host's frame reads on every talk and zone arrival.
        keepReads({"nova/guild/", "nova/ecology/", "nova/living-world/", "nova/rumors/", "nova/pilgrim/", "ward/"});
        auto readLayout = [&]() {
            sqlite3_stmt *query = nullptr;
            if (sqlite3_prepare_v2(m_db, "SELECT value IN (X'02',X'03',X'04'), value IN (X'03',X'04'), value = X'04' FROM blobs WHERE key = 'nova/living-world/layout'",
                                   -1, &query, nullptr) != SQLITE_OK)
                return false;
            int result = sqlite3_step(query);
            hasMarketWard = result == SQLITE_ROW && sqlite3_column_int(query, 0) == 1;
            compactSettlements = hasMarketWard && sqlite3_column_int(query, 1) == 1;
            livingGeography = compactSettlements && sqlite3_column_int(query, 2) == 1;
            sqlite3_finalize(query);
            return result == SQLITE_DONE || hasMarketWard;
        };
        if (readLayout()) {
            if(rememberFormerAtlas(m_db))return true;
            std::cerr << "Could not read saved geography in " << path << std::endl;
            close();
            return false;
        }
        // The schema and its generator marker must become visible together, including after an interrupted first run.
        if (sqlite3_exec(m_db, "BEGIN IMMEDIATE;"
                               "CREATE TABLE blobs(key TEXT PRIMARY KEY, value BLOB);"
                               "INSERT INTO blobs VALUES('nova/living-world/layout', X'04');"
                               "INSERT INTO blobs VALUES('nova/living-world/market-territories', X'07');"
                               "INSERT INTO blobs VALUES('nova/frontier/first-regions/v1', X'00000000ffffffff');"
                               "COMMIT;", nullptr, nullptr, nullptr) != SQLITE_OK)
            sqlite3_exec(m_db, "ROLLBACK", nullptr, nullptr, nullptr);
        if (readLayout())
            return true;
    }
    std::cerr << "Could not open world layout in " << path << std::endl;
    close();
    return false;
}

namespace {
bool readTownCoordinate(std::string_view &text, char separator, int &x, int &y)
{
    const char *start = text.data(), *end = start + text.size();
    auto first = std::from_chars(start, end, x);
    if (first.ec != std::errc{} || first.ptr == end || *first.ptr != separator) return false;
    auto second = std::from_chars(first.ptr + 1, end, y);
    if (second.ec != std::errc{}) return false;
    text.remove_prefix(second.ptr - start);
    return x >= 0 && y >= 0;
}

// Only coordinates leave this query. Never copy a character, map image,
// endpoint, mission payload, or point of interest into the migration list.
bool collectFrontier(sqlite3 *db,bool chart,int seed,int generationSeed,std::set<int> &reserved)
{
    const char *sql=chart?
        "SELECT key FROM blobs WHERE key GLOB 'land[0-9]*' OR key GLOB 'reg[0-9]*' OR "
        "key GLOB 'nova/charts/v1/*/local/land[0-9]*' OR key GLOB 'nova/charts/v1/*/local/reg[0-9]*' OR "
        "key GLOB 'nova/charts/v1/*/local/footsteps/[0-9]*' OR key GLOB 'novaSurvey2_*' OR "
        "key GLOB 'wollay1tile[0-9]*' OR key GLOB 'tile[0-9]*'":
        "SELECT key FROM blobs WHERE key GLOB 'zone[0-9]*' OR key GLOB 'mission[0-9]*' OR "
        "key GLOB 'monster[0-9]*' OR key GLOB 'nova/town-depths/v1/*' OR key GLOB 'nova/town-depths/cache/*' OR "
        "key GLOB 'ward/forge/*' OR key GLOB 'nova/living-world/watching-stone/*'";
    const std::string local="/"+std::to_string(seed)+"/local/";
    const std::string survey="novaSurvey2_"+std::to_string(generationSeed)+"_";
    sqlite3_stmt *stmt=nullptr;
    if(sqlite3_prepare_v2(db,sql,-1,&stmt,nullptr)!=SQLITE_OK)return false;
    int rc;
    while((rc=sqlite3_step(stmt))==SQLITE_ROW) {
        const char *name=reinterpret_cast<const char*>(sqlite3_column_text(stmt,0));
        if(!name)break;
        std::string_view key(name);
        int stride=1;
        char separator='_';
        if(chart) {
            if(key.substr(0,15)=="nova/charts/v1/") {
                const auto at=key.find(local);
                if(at==std::string_view::npos)continue;
                key.remove_prefix(at+local.size());
            }
            if(key.substr(0,4)=="land")key.remove_prefix(4);
            else if(key.substr(0,3)=="reg")key.remove_prefix(3);
            else {
                // Footsteps can be the only trace of a distant vista. The
                // older shared chart also falls back to unscoped tile keys.
                stride=ZonesPerRegion;
                if(key.substr(0,survey.size())==survey)key.remove_prefix(survey.size());
                else if(key.substr(0,sizeof("footsteps/")-1)=="footsteps/")key.remove_prefix(sizeof("footsteps/")-1);
                else if(key.substr(0,sizeof("wollay1tile")-1)=="wollay1tile")key.remove_prefix(sizeof("wollay1tile")-1);
                else if(key.substr(0,4)=="tile")key.remove_prefix(4);
                else continue;
            }
        } else if(key.substr(0,4)=="zone") {
            key.remove_prefix(4);stride=ZonesPerRegion;
        } else if(key.substr(0,7)=="mission" || key.substr(0,7)=="monster") {
            key.remove_prefix(7);stride=SceneryRecordsPerRegionAxis;
        } else if(key.substr(0,sizeof("nova/living-world/watching-stone/")-1)=="nova/living-world/watching-stone/") {
            key.remove_prefix(sizeof("nova/living-world/watching-stone/")-1);
            stride=ZonesPerRegion;
        } else {
            if(key.substr(0,sizeof("ward/forge/")-1)=="ward/forge/") {
                key.remove_prefix(sizeof("ward/forge/")-1);
                constexpr std::string_view suffix="/finished";
                if(key.size()>=suffix.size() && key.substr(key.size()-suffix.size())==suffix)
                    key.remove_suffix(suffix.size());
            } else if(key.substr(0,sizeof("nova/town-depths/cache/")-1)=="nova/town-depths/cache/") {
                key.remove_prefix(sizeof("nova/town-depths/cache/")-1);
            } else key.remove_prefix(sizeof("nova/town-depths/v1/")-1);
            separator='/';stride=BlocksPerRegion;
        }
        int x=0,y=0;
        if(!readTownCoordinate(key,separator,x,y) || !key.empty() ||
           x/stride>=RegionsPerWorld || y/stride>=RegionsPerWorld)break;
        reserved.insert(frontier::index(x/stride,y/stride));
    }
    const int finish=sqlite3_finalize(stmt);
    return rc==SQLITE_DONE && finish==SQLITE_OK;
}

bool collectOldTownDepths(sqlite3 *db, std::vector<int> &records)
{
    // A v3 zone was written only for a section with a town dungeon. One scenery
    // record owns its entire town, including staircases crossing zone boundaries.
    const char *sql =
        "SELECT key,CASE WHEN key GLOB 'nova/guild/v1/*' THEN value END FROM blobs WHERE "
        "(key GLOB 'zone[0-9]*' AND substr(value,1,4)=X'03000000') OR "
        "key GLOB 'nova/town-depths/v1/*' OR key GLOB 'nova/guild/v1/*'";
    sqlite3_stmt *rows = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &rows, nullptr) != SQLITE_OK) return false;
    std::set<int> old;
    auto remember = [&](int x, int y) {
        if (x >= 0 && y >= 0 && x < BlocksPerWorld && y < BlocksPerWorld) old.insert(townDepthRecord(x, y));
    };
    int result;
    while ((result = sqlite3_step(rows)) == SQLITE_ROW) {
        const char *name = reinterpret_cast<const char *>(sqlite3_column_text(rows, 0));
        if (!name) { sqlite3_finalize(rows); return false; }
        std::string_view key(name);
        int x, y;
        if (key.compare(0, 4, "zone") == 0) {
            key.remove_prefix(4);
            if (readTownCoordinate(key, '_', x, y) && key.empty() && x < ZonesPerWorld && y < ZonesPerWorld)
                remember(x * BlocksPerZone, y * BlocksPerZone);
        } else if (key.compare(0, sizeof("nova/town-depths/v1/") - 1, "nova/town-depths/v1/") == 0) {
            key.remove_prefix(sizeof("nova/town-depths/v1/") - 1);
            if (readTownCoordinate(key, '/', x, y) && key.empty()) remember(x, y);
        } else {
            key.remove_prefix(sizeof("nova/guild/v1/") - 1);
            auto slash = key.find('/');
            if (slash != std::string_view::npos) {
                key.remove_prefix(slash + 1);
                if (readTownCoordinate(key, '_', x, y) && !key.empty() && key.front() == '/') remember(x, y);
            } else if (sqlite3_column_bytes(rows, 1) == sizeof(guild::Book)) {
                guild::Book book;
                std::memcpy(&book, sqlite3_column_blob(rows, 1), sizeof(book));
                if (book.version != 1) continue;
                for (const auto &job : book.jobs)
                    if (job.kind > guild::Vacant && job.kind <= guild::Remedy) remember(job.x, job.y);
                if (book.hired) remember(book.hireX, book.hireY);
            }
        }
    }
    const int final = sqlite3_finalize(rows);
    if (result != SQLITE_DONE || final != SQLITE_OK) return false;
    records.assign(old.begin(), old.end());
    return true;
}
}

// One immutable list per save. New schemas have the empty record already.
// Older servers kept whole-region snapshots even for unmodified zones. Add
// independent edits and the matching local chart in case the host crashed
// before its next population checkpoint. Guests always take the host's list.
bool Database::loadFrontierRegions(const std::string &chart,int seed,int generationSeed,std::vector<int> &regions)
{
    static constexpr const char *key="nova/frontier/first-regions/v1";
    static constexpr const char *floors="nova/frontier/floor-regions/v1";
    auto check=[](const std::vector<int> &rows) {
        unsigned h=~unsigned(rows.size());
        for(int id:rows)h=(h^unsigned(id))*16777619u;
        return h;
    };
    std::vector<int> ids;
    const bool ok=writeAtomically([&] {
        BytesIO data;
        bool found=false;
        // Preserve the first survey. Between it and the arrival of the
        // floor worlds, a traveler may have charted a potential floor site.
        // Store only those additional reservations, using the same host
        // packet and guest continuation key as all other terrain guards.
        if(!readOptional(key,data,found))return false;
        auto decode=[&](BytesIO &data) {
            int n;
            if(!data.take(n) || n<0 || n>frontier::RegionCount || data.size()!=int(sizeof(int))*(n+2))return false;
            ids.resize(n);
            if(n)data.read(ids.data(),n*sizeof(int));
            unsigned checksum;
            return data.take(checksum) && checksum==check(ids) && frontier::valid(ids);
        };
        if(found && !decode(data))return false;
        if(found) {
            BytesIO combined;
            bool saved=false;
            if(!readOptional(floors,combined,saved))return false;
            if(saved)return decode(combined);
        }
        std::set<int> reserved;
        if(!collectFrontier(m_db,false,seed,generationSeed,reserved))return false;
        // Recover guild errands and hires recorded before their home region
        // had a chance to write a population snapshot.
        std::vector<int> towns;
        if(!collectOldTownDepths(m_db,towns))return false;
        for(int t:towns)reserved.insert(frontier::index(t/TownRecordsPerAxis/SceneryRecordsPerRegionAxis,
                                                        t%TownRecordsPerAxis/SceneryRecordsPerRegionAxis));
        std::error_code err;
        const bool exists=std::filesystem::exists(std::filesystem::u8path(chart),err);
        if(err)return false;
        if(exists) {
            sqlite3 *view=nullptr;
            const bool opened=sqlite3_open_v2(chart.c_str(),&view,SQLITE_OPEN_READONLY,nullptr)==SQLITE_OK;
            if(opened)sqlite3_busy_timeout(view,3000);
            const bool read=opened && collectFrontier(view,true,seed,generationSeed,reserved);
            if(view)sqlite3_close(view);
            if(!read)return false;
        }
        if(found) {
            for(int id:reserved) {
                const int x=id/RegionsPerWorld,y=id%RegionsPerWorld;
                if(y>=3 && y<13 && x>=4 && x<74 && (x-4)%20<10)ids.push_back(id);
            }
            std::sort(ids.begin(),ids.end());
            ids.erase(std::unique(ids.begin(),ids.end()),ids.end());
        } else ids.assign(reserved.begin(),reserved.end());
        const int n=int(ids.size());
        const unsigned checksum=check(ids);
        BytesIO combined;
        combined.write(&n,sizeof(n));
        if(n)combined.write(ids.data(),n*sizeof(int));
        combined.write(&checksum,sizeof(checksum));
        if(!found && !write(key,combined))return false;
        return write(floors,combined);
    });
    if(ok)regions.swap(ids);
    return ok;
}

// Freeze only once, before any variable-depth zone or guild changes can enter the save.
bool Database::loadLegacyTownDepths(std::vector<int> &records)
{
    constexpr const char *key = "nova/town-depths/legacy-records/v1";
    if (!m_db || sqlite3_exec(m_db, "BEGIN IMMEDIATE", nullptr, nullptr, nullptr) != SQLITE_OK) return false;
    BytesIO data;
    bool found = false;
    bool ok = readOptional(key, data, found);
    std::vector<int> staged;
    if (ok && found) {
        int count = -1;
        data.read(&count, sizeof(count));
        ok = count >= 0 && count <= TownRecordCount && data.size() == int(sizeof(int)) * (1 + count);
        if (ok && count) {
            staged.resize(count);
            data.read(staged.data(), count * sizeof(int));
            int previous = -1;
            for (int record : staged) {
                if (record <= previous || record >= TownRecordCount) { ok = false; break; }
                previous = record;
            }
        }
    } else if (ok) {
        ok = collectOldTownDepths(m_db, staged);
        if (ok) {
            int count = int(staged.size());
            data.write(&count, sizeof(count));
            if (count) data.write(staged.data(), count * sizeof(int));
            ok = write(key, data);
        }
    }
    if (!ok || sqlite3_exec(m_db, "COMMIT", nullptr, nullptr, nullptr) != SQLITE_OK) {
        sqlite3_exec(m_db, "ROLLBACK", nullptr, nullptr, nullptr);
        forgetReads();
        return false;
    }
    records.swap(staged);
    return true;
}

namespace {
// 2.2.17 (freezes): the world file is one connection shared by every thread (SQLITE_OPEN_FULLMUTEX),
// so a statement of the below-normal zone or map thread holds the connection's mutex that the frame's
// reads and writes then wait for; on a busy desktop such a thread can wait seconds for the CPU while
// holding it (priority inversion). A below-normal thread runs its statements at normal priority.
struct StatementPriority {
    HANDLE thread;
    int was;
    bool raised;
    StatementPriority() : thread(GetCurrentThread()), was(GetThreadPriority(GetCurrentThread())), raised(false)
    {
        if (was != THREAD_PRIORITY_ERROR_RETURN && was < THREAD_PRIORITY_NORMAL)
            raised = SetThreadPriority(thread, THREAD_PRIORITY_NORMAL) != FALSE;
    }
    ~StatementPriority()
    {
        if (raised)
            SetThreadPriority(thread, was);
    }
    StatementPriority(const StatementPriority &) = delete;
    StatementPriority &operator=(const StatementPriority &) = delete;
};
}

bool Database::read(const std::string &key, unsigned char *&data, int &size)
{
    data = nullptr;
    size = 0;
    const char *archive = m_later->archiveName.empty() ? nullptr : m_later->archiveName.c_str();
    if (nova::databaseAsset(archive ? archive : m_db ? sqlite3_db_filename(m_db,"main") : nullptr,key,data,size)) {
        // Vanilla resource readers descramble their input. Apply the inverse to loose assets.
        for (int i=0;i<size;++i) data[i]=255-data[i];
        for (int i=0;i<size;++i) std::swap(data[i],data[(i+kScrambleOffsets[i%44])%size]);
        return true;
    }
    if (!m_db) return false;
    if (m_later) { // 2.2.17: a row queued by writeLater is the row
        std::lock_guard<std::mutex> hold(m_later->lock);
        if (const Later::Op *op = m_later->find(key)) {
            if (op->erase) return false;
            size = int(op->value.size());
            data = new unsigned char[op->value.empty() ? 1 : op->value.size()];
            if (size) memcpy(data, op->value.data(), op->value.size());
            return true;
        }
    }
    unsigned long long generation = 0;
    const bool kept = m_later && keptRead(key, generation);
    if (kept) {
        std::lock_guard<std::mutex> hold(m_later->cacheLock);
        auto it = m_later->cache.find(key);
        if (it != m_later->cache.end()) {
            if (!it->second.found) return false;
            size = int(it->second.value.size());
            data = new unsigned char[it->second.value.empty() ? 1 : it->second.value.size()];
            if (size) memcpy(data, it->second.value.data(), it->second.value.size());
            return true;
        }
    }
    sqlite3_stmt *statement;
    int result;
    StatementPriority urgent;
    do {
        result = sqlite3_prepare(m_db, "SELECT value FROM blobs WHERE key = ?", -1, &statement, nullptr);
        if (result != SQLITE_OK)
            return false;
        sqlite3_bind_text(statement, 1, key.c_str(), -1, SQLITE_STATIC);
        result = sqlite3_step(statement);
        if (result == SQLITE_ROW) {
            size = sqlite3_column_bytes(statement, 0);
            data = new unsigned char[size];
            if(size)memcpy(data, sqlite3_column_blob(statement, 0), size);
            sqlite3_finalize(statement);
            if (kept) keepRead(key, generation, true, reinterpret_cast<const char *>(data), size_t(size));
            return true;
        }
        const int stepped = result;
        result = sqlite3_finalize(statement);
        if (kept && stepped == SQLITE_DONE && result == SQLITE_OK) keepRead(key, generation, false, nullptr, 0);
    } while (result == SQLITE_SCHEMA);
    return false;
}

bool Database::readOptional(const std::string &key, BytesIO &value, bool &found)
{
    found=false;
    if (!m_db) return false;
    if (m_later) { // 2.2.17: a row queued by writeLater is the row
        std::lock_guard<std::mutex> hold(m_later->lock);
        if (const Later::Op *op = m_later->find(key)) {
            value.m_data.clear(); value.m_offset=0;
            if (op->erase) return true;
            value.m_data.assign(op->value.begin(),op->value.end());
            found=true;
            return true;
        }
    }
    unsigned long long generation=0;
    const bool kept=m_later && keptRead(key,generation);
    if (kept) {
        std::lock_guard<std::mutex> hold(m_later->cacheLock);
        auto it=m_later->cache.find(key);
        if (it!=m_later->cache.end()) {
            value.m_data.clear(); value.m_offset=0;
            if (it->second.found) {value.m_data.assign(it->second.value.begin(),it->second.value.end());found=true;}
            return true;
        }
    }
    StatementPriority urgent;
    sqlite3_stmt *stmt=nullptr;
    if (sqlite3_prepare_v2(m_db,"SELECT value FROM blobs WHERE key=?",-1,&stmt,nullptr)!=SQLITE_OK) return false;
    int rc=sqlite3_bind_text(stmt,1,key.c_str(),-1,SQLITE_STATIC);
    if (rc==SQLITE_OK) rc=sqlite3_step(stmt);
    if (rc==SQLITE_ROW) {
        auto bytes=static_cast<const char*>(sqlite3_column_blob(stmt,0));
        int count=sqlite3_column_bytes(stmt,0);
        value.m_data.clear(); value.m_offset=0;
        if (count>0 && bytes) value.m_data.assign(bytes,bytes+count);
        found=true;
    }
    int final=sqlite3_finalize(stmt);
    const bool ok=(rc==SQLITE_DONE || rc==SQLITE_ROW) && final==SQLITE_OK;
    if (ok && kept) keepRead(key,generation,found,value.m_data.empty()?nullptr:&value.m_data[0],value.m_data.size());
    return ok;
}

bool Database::read(const std::string &key, BytesIO &value)
{
    unsigned char *data;
    int size;
    if (!read(key, data, size))
        return false;
    const std::unique_ptr<unsigned char[]> owned(data);
    value.m_offset = 0;
    value.m_data.resize(size);
    if(size)memcpy(value.m_data.data(),owned.get(),size);
    return true;
}

bool Database::rename(const std::string &oldKey,const std::string &newKey)
{
    flushLater(); // 2.2.17: the queued rows first
    forgetReads();
    return changeBlobKey(m_db,"UPDATE blobs SET key=? WHERE key=?",newKey,&oldKey);
}

bool Database::write(const std::string &key, BytesIO &value)
{
    size_t size = value.m_data.size();
    return write(key, value.m_data.empty() ? nullptr : &value.m_data[0], (int)size);
}

// A storage operation transfers existing items between the world and its cottage.
// Both blob rows become visible together, including after interruption.
bool Database::insertIfMissing(const std::string &key, const char *value, int length)
{
    if (m_later) { // 2.2.17: a row queued by writeLater already exists
        std::lock_guard<std::mutex> hold(m_later->lock);
        const Later::Op *op = m_later->find(key);
        if (op && !op->erase) return true;
    }
    sqlite3_stmt *statement = nullptr;
    if (!m_db || sqlite3_prepare_v2(m_db, "INSERT OR IGNORE INTO blobs(key,value) VALUES(?,?)",
                                    -1, &statement, nullptr) != SQLITE_OK) return false;
    bool ok = sqlite3_bind_text(statement, 1, key.c_str(), -1, SQLITE_TRANSIENT) == SQLITE_OK &&
              sqlite3_bind_blob(statement, 2, value, length, SQLITE_TRANSIENT) == SQLITE_OK &&
              sqlite3_step(statement) == SQLITE_DONE;
    sqlite3_finalize(statement);
    // 2.2.17: an existing row is left as it was, so the kept copy (if any) is dropped and read again.
    if (m_later) forgetRead(key);
    return ok;
}

bool Database::writeAtomically(const std::function<bool()> &operation)
{
    if (!m_db) return false;
    StatementPriority urgent; // before the connection mutex, released after it
    // This recursive connection mutex prevents an unrelated thread on the same handle
    // from joining or rolling back our transaction between individual sqlite3 calls.
    struct Savepoint {
        sqlite3 *db;
        sqlite3_mutex *mutex;
        bool active;
        explicit Savepoint(sqlite3 *connection):db(connection),mutex(sqlite3_db_mutex(db)),active(false) {
            sqlite3_mutex_enter(mutex);
            active=sqlite3_exec(db,"SAVEPOINT nova_write_group",nullptr,nullptr,nullptr)==SQLITE_OK;
        }
        bool release() {
            if (!active || sqlite3_exec(db,"RELEASE nova_write_group",nullptr,nullptr,nullptr)!=SQLITE_OK) return false;
            active=false;
            return true;
        }
        ~Savepoint() {
            if (active) {
                sqlite3_exec(db,"ROLLBACK TO nova_write_group",nullptr,nullptr,nullptr);
                sqlite3_exec(db,"RELEASE nova_write_group",nullptr,nullptr,nullptr);
            }
            sqlite3_mutex_leave(mutex);
        }
    } savepoint(m_db);
    const bool ok = savepoint.active && operation() && savepoint.release();
    if (!ok) forgetReads(); // 2.2.17: rows kept from inside the rolled-back group are not on the file
    return ok;
}

bool Database::writePair(const std::string &firstKey, BytesIO &first, const std::string &secondKey, BytesIO &second)
{
    return writeAtomically([&]{return write(firstKey,first) && write(secondKey,second);});
}

static bool writeBlob(sqlite3 *db,const char *sql,const std::string &key,const char *data,int size)
{
    if (!db)
        return false;
    StatementPriority urgent;
    sqlite3_stmt *statement = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &statement, nullptr) != SQLITE_OK)
        return false;

    const bool written = sqlite3_bind_text(statement, 1, key.c_str(), -1, SQLITE_STATIC) == SQLITE_OK &&
                         sqlite3_bind_blob(statement, 2, data, size, SQLITE_STATIC) == SQLITE_OK &&
                         sqlite3_step(statement) == SQLITE_DONE;
    const int result = sqlite3_finalize(statement);
    return written && result == SQLITE_OK;
}

static std::string bytesOf(const char *data, int size)
{
    return data && size > 0 ? std::string(data, size_t(size)) : std::string();
}

bool Database::write(const std::string &key,const char *data,int size)
{
    const bool writing = m_later && m_later->settle(key);
    const bool ok = writeBlob(m_db,"INSERT OR REPLACE INTO blobs(key,value) VALUES(?,?)",key,data,size);
    // 2.2.17: the writer is putting down an older queued value of this key just now; this one follows it.
    if (writing && ok) m_later->push({key, bytesOf(data, size), false});
    if (m_later) {
        if (ok) m_later->changed(key, true, data, data && size > 0 ? size_t(size) : 0);
        else forgetRead(key);
    }
    return ok;
}

// 2.2.17 (FREEZES F): see Database.h. The writer thread starts with the first queued row and ends in
// close() once the queue is written.
void Database::writeLater(const std::string &key,const char *data,int size)
{
    if (!m_db || !m_later || !m_later->archiveName.empty()) return;
    Later &l = *m_later;
    l.changed(key, true, data, data && size > 0 ? size_t(size) : 0);
    std::lock_guard<std::mutex> hold(l.lock);
    l.queue.erase(std::remove_if(l.queue.begin(), l.queue.end(), [&](const Later::Op &o) { return o.key == key; }), l.queue.end());
    l.queue.push_back({key, bytesOf(data, size), false});
    if (!l.worker.joinable()) {
        try {
            l.worker = std::thread([this] {
                Later &w = *m_later;
                // Below the frame, like the other workers; each statement still runs at normal priority
                // (StatementPriority), so the shared connection is never held by a starved thread.
                SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
                std::unique_lock<std::mutex> lock(w.lock);
                for (;;) {
                    w.wake.wait(lock, [&] { return w.stop || !w.queue.empty(); });
                    if (w.queue.empty()) break; // stopped, and nothing left to write
                    w.inflight = std::move(w.queue.front());
                    w.queue.pop_front();
                    w.busy = true;
                    lock.unlock();
                    const Later::Op &op = w.inflight; // only this thread changes it
                    if (op.erase) changeBlobKey(m_db, "DELETE FROM blobs WHERE key=?", op.key);
                    else writeBlob(m_db, "INSERT OR REPLACE INTO blobs(key,value) VALUES(?,?)", op.key,
                                   op.value.data(), int(op.value.size()));
                    lock.lock();
                    w.busy = false;
                    w.inflight = Later::Op{};
                    w.idle.notify_all();
                }
                w.idle.notify_all();
            });
        } catch (...) {
            // No thread could be started: write it now.
            const Later::Op op = l.queue.back();
            l.queue.pop_back();
            writeBlob(m_db, "INSERT OR REPLACE INTO blobs(key,value) VALUES(?,?)", op.key, op.value.data(), int(op.value.size()));
            return;
        }
    }
    l.wake.notify_all();
}

void Database::writeLater(const std::string &key, BytesIO &value)
{
    writeLater(key, value.m_data.empty() ? nullptr : &value.m_data[0], int(value.m_data.size()));
}

void Database::flushLater()
{
    if (!m_later) return;
    std::unique_lock<std::mutex> hold(m_later->lock);
    if (!m_later->worker.joinable()) return;
    m_later->idle.wait(hold, [&] { return m_later->queue.empty() && !m_later->busy; });
}

void Database::keepReads(std::initializer_list<const char *> families)
{
    if (!m_later) return;
    std::lock_guard<std::mutex> hold(m_later->cacheLock);
    for (const char *f : families) m_later->cachedFamilies.emplace_back(f);
}

void Database::forgetReads()
{
    if (m_later) m_later->forget();
}

void Database::forgetRead(const std::string &key)
{
    if (!m_later) return;
    std::lock_guard<std::mutex> hold(m_later->cacheLock);
    ++m_later->generation;
    auto it = m_later->cache.find(key);
    if (it != m_later->cache.end()) { m_later->cacheBytes -= it->second.value.size(); m_later->cache.erase(it); }
}

bool Database::keptRead(const std::string &key, unsigned long long &generation)
{
    if (!m_later) return false;
    std::lock_guard<std::mutex> hold(m_later->cacheLock);
    if (m_later->cachedFamilies.empty() || !m_later->keeps(key)) return false;
    generation = m_later->generation;
    return true;
}

void Database::keepRead(const std::string &key, unsigned long long generation, bool found, const char *data, size_t size)
{
    if (!m_later) return;
    std::lock_guard<std::mutex> hold(m_later->cacheLock);
    if (m_later->generation != generation) return; // something changed while the file was read
    m_later->store(key, found, data, size);
}

bool Database::adoptedBefore(const std::string &canonical)
{
    if (!m_later) return false;
    std::lock_guard<std::mutex> hold(m_later->cacheLock);
    return m_later->adopted.count(canonical) != 0;
}

void Database::adopted(const std::string &canonical)
{
    if (!m_later) return;
    std::lock_guard<std::mutex> hold(m_later->cacheLock);
    if (m_later->adopted.size() > 8192) m_later->adopted.clear();
    m_later->adopted.insert(canonical);
}

bool Database::writeIfChanged(const std::string &key,BytesIO &value)
{
    // The embedded SQLite is 3.7.15.2. When key and bytes already match, the
    // SELECT yields no row and the encompassing region savepoint stays clean.
    const char *sql="INSERT OR REPLACE INTO blobs(key,value) SELECT ?1,?2 WHERE NOT EXISTS "
                    "(SELECT 1 FROM blobs WHERE key=?1 AND value IS ?2)";
    const bool writing = m_later && m_later->settle(key);
    const bool ok = writeBlob(m_db,sql,key,value.data(),value.size());
    if (writing && ok) m_later->push({key, bytesOf(value.data(), value.size()), false});
    if (m_later) {
        if (ok) m_later->changed(key, true, value.data(), size_t((std::max)(0, value.size())));
        else forgetRead(key);
    }
    return ok;
}

}
