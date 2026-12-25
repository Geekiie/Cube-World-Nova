#pragma once
#include <string>
#include <functional>
#include <initializer_list>
#include <vector>
#include "cube/WorldDimensions.h"

struct sqlite3;

namespace cube {
class BytesIO;

constexpr int TownRecordsPerAxis = BlocksPerWorld / BlocksPerSceneryRecord;
constexpr int TownRecordCount = TownRecordsPerAxis * TownRecordsPerAxis;
inline int townDepthRecord(int x, int y) {
    return x / BlocksPerSceneryRecord * TownRecordsPerAxis + y / BlocksPerSceneryRecord;
}

// SQLite blobs keyed by text.
class Database {
public:
    Database();
    virtual ~Database();
    void close();
    bool erase(const std::string &key);
    bool isOpen();
    bool open(const std::string &path);
    bool openArchive(const std::string &path);
#define NOVA_CHARACTER_SAVE_WAIT 1
    bool open(const std::string &path,int busyMilliseconds);
    // Independent read/write connection to the same existing file as a world.
    bool openClockPeer(const Database &source);
    bool openWorld(const std::string &path, bool &hasMarketWard, bool &compactSettlements, bool &livingGeography);
    bool openWorld(const std::string &path, bool &hasMarketWard, bool &compactSettlements) {
        bool livingGeography;
        return openWorld(path,hasMarketWard,compactSettlements,livingGeography);
    }
    bool openWorld(const std::string &path, bool &hasMarketWard) {
        bool compactSettlements;
        return openWorld(path,hasMarketWard,compactSettlements);
    }
    bool loadLegacyTownDepths(std::vector<int> &records);
    bool loadFrontierRegions(const std::string &chart,int seed,int generationSeed,std::vector<int> &regions);
    // Allocates a copy with new[]; the caller owns it.
    bool read(const std::string &key, unsigned char *&data, int &size);
    bool read(const std::string &key, BytesIO &value);
    // An absent row succeeds with found=false. Errors must not initialize existing saves.
    bool readOptional(const std::string &key, BytesIO &value, bool &found);
    bool rename(const std::string &oldKey, const std::string &newKey);
    bool write(const std::string &key, BytesIO &value);
    bool write(const std::string &key, const char *data, int size);
    bool insertIfMissing(const std::string &key, const char *value, int length);
    bool adoptTraveler(const std::string &prefix,const std::string &suffix,const std::string &canonical,
                      bool (*merge)(BytesIO &,const BytesIO &));
    bool deleteWorldSlot(int slot,int oldCount);
    bool characterSlot(int slot,int oldCount,BytesIO *newCharacter);
    // A failed group rolls back its own writes; an outer transaction retains ownership of its commit.
    bool writeAtomically(const std::function<bool()> &operation);
    // Region records are often identical on unload. Keep an existing equal row untouched.
    bool writeIfChanged(const std::string &key,BytesIO &value);
    bool writePair(const std::string &firstKey, BytesIO &first, const std::string &secondKey, BytesIO &second);
    // 2.2.17 (FREEZES F): a write the game thread need not wait for. The row is queued and written by
    // this database's own writer thread (in order); read/readOptional see a queued row at once, a later
    // write/erase of the same key supersedes it, and close() writes everything still queued. Use it for
    // records written from the frame whose write result is not needed (a conversation counted, a lead
    // saved): a commit on this slow, shared drive (rollback journal created and deleted, the connection
    // shared with the zone and map threads) could hold the frame for tens of milliseconds or more.
    void writeLater(const std::string &key, const char *data, int size);
    void writeLater(const std::string &key, BytesIO &value);
    // Waits until every queued write is on the file.
    void flushLater();
    // 2.2.17 (FREEZES F): rows whose key starts with one of these families are kept in memory once read
    // (found or absent) and kept current by every write/erase through this object (openWorld sets the
    // world file's). forgetReads drops them all (a rolled-back group, a raw multi-row change).
    void keepReads(std::initializer_list<const char *> families);
    void forgetReads();
    struct Later;

private:
    void forgetRead(const std::string &key);
    bool keptRead(const std::string &key, unsigned long long &generation);
    void keepRead(const std::string &key, unsigned long long generation, bool found, const char *data, size_t size);
    bool adoptedBefore(const std::string &canonical);
    bool adoptAliases(const std::string &prefix, const std::string &suffix, const std::string &canonical,
                      bool (*merge)(BytesIO &, const BytesIO &));
    void adopted(const std::string &canonical);

    sqlite3 *m_db;
    Later *m_later; // owned; the queue of writeLater
};
}
