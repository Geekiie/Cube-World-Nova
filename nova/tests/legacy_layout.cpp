// check_legacy_layout.py supplies the production database methods and a fresh
// working directory. The fixture uses the x86 SQLite library that ships with the build.
#include "cube/Database.h"
#include "cube/WollayMarket.h"
#if __has_include("cube/CelestialFarewell.h")
#include "cube/CelestialFarewell.h"
#endif
#include "sqlite3.h"
#include <cassert>
#include <chrono>
#include <thread>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <string>

#ifdef NOVA_JOURNAL_COMPANION_STUDY
static void checkCompanionPages() {
    using namespace cube::legacy;
    NamedPlace watch{"Clover", 8340449, 8389573, 91, 7};
    assert(validCompanyDetails(31) && companySpecies(31)==-1);
    assert(!validCompanyDetails(JourneyUnnamed) && !validCompanyDetails(1u<<14));
    int pets=0;
    for(int species=0;species<255;++species) {
        for(bool anonymous : {false,true}) {
            const auto details=companyDetails(10,species,anonymous);
            assert(validCompanyDetails(details)==cube::isPet(species));
            if(!cube::isPet(species))continue;
            auto sent=namedPlacePage(watch,301,2015,JourneyCompanionPage);
            sent.discoveries=details;
            cube::BytesIO wire;
            wire.write(&sent,sizeof(sent));
            wire.m_offset=0;
            cube::ServerUpdates::ScarPassage received{};
            wire.read(&received,sizeof(received));
            const auto leaf=namedPlaceFromPage(received);
            assert(leaf.valid() && std::strcmp(leaf.name,watch.name)==0);
            assert(leaf.day==watch.day && leaf.x==watch.x && leaf.y==watch.y && leaf.z==watch.z);
            assert(received.player==301 && received.worldSeed==2015 && received.reply==JourneyCompanionPage);
            assert((received.discoveries&31)==10 && companySpecies(received.discoveries)==species);
            assert(bool(received.discoveries&JourneyUnnamed)==anonymous);
        }
        if(cube::isPet(species))++pets;
    }
    assert(pets==36);
}
#endif

#ifdef NOVA_CHARACTER_SAVE_WAIT
static void checkCharacterSaveReader() {
    cube::Database writer;
    assert(writer.open("character-pages.db",200));
    assert(writer.write("region","old",3));
    sqlite3 *reader=nullptr;
    assert(sqlite3_open("character-pages.db",&reader)==SQLITE_OK);
    assert(sqlite3_exec(reader,"BEGIN; SELECT value FROM blobs;",nullptr,nullptr,nullptr)==SQLITE_OK);
    std::thread finish([&] {
        std::this_thread::sleep_for(std::chrono::milliseconds(45));
        assert(sqlite3_exec(reader,"COMMIT",nullptr,nullptr,nullptr)==SQLITE_OK);
    });
    assert(writer.write("region","new",3));
    finish.join();
    assert(sqlite3_close(reader)==SQLITE_OK);
    cube::BytesIO page;
    assert(writer.read("region",page) && page.size()==3 && std::memcmp(page.data(),"new",3)==0);
}
#endif

static void checkMarketWriteFailure(cube::Database &db) {
    using namespace cube::wollay;
    cube::BytesIO delivery, sale, nextDelivery;
    saveMarketStock(delivery,{10,MarketBatch});
    saveMarketStock(sale,{10,MarketBatch-1});
    saveMarketStock(nextDelivery,{11,MarketBatch});
    assert(db.write("zone1_2",delivery));
    assert(db.write("zone1_2",sale));

    sqlite3 *raw = nullptr;
    assert(sqlite3_open("fresh.db",&raw)==SQLITE_OK);
    assert(sqlite3_exec(raw,
        "CREATE TRIGGER deny_insert BEFORE INSERT ON blobs BEGIN SELECT RAISE(ABORT,'fixture'); END;"
        "CREATE TRIGGER deny_update BEFORE UPDATE ON blobs BEGIN SELECT RAISE(ABORT,'fixture'); END;",
        nullptr,nullptr,nullptr)==SQLITE_OK);
    assert(sqlite3_close(raw)==SQLITE_OK);
    if (db.write("zone1_2",nextDelivery) || db.write("zone3_4",nextDelivery)) {
        std::cerr << "Database::write acknowledged a rejected market save." << std::endl;
        std::exit(1);
    }
    db.close();

    assert(sqlite3_open("fresh.db",&raw)==SQLITE_OK);
    sqlite3_stmt *row = nullptr;
    assert(sqlite3_prepare_v2(raw,"SELECT key,value FROM blobs WHERE key LIKE 'zone%'",-1,&row,nullptr)==SQLITE_OK);
    assert(sqlite3_step(row)==SQLITE_ROW);
    assert(std::string(reinterpret_cast<const char*>(sqlite3_column_text(row,0)))=="zone1_2");
    assert(sqlite3_column_bytes(row,1)==sale.size());
    assert(std::memcmp(sqlite3_column_blob(row,1),sale.data(),sale.size())==0);
    assert(sqlite3_step(row)==SQLITE_DONE);
    assert(sqlite3_finalize(row)==SQLITE_OK);
    assert(sqlite3_close(raw)==SQLITE_OK);
}

int main() {
    if (std::filesystem::exists("fresh.db") || std::filesystem::exists("historical.db")) {
        std::cerr << "Use an empty scratch folder for the world layout fixture." << std::endl;
        return 2;
    }
#ifdef NOVA_JOURNAL_COMPANION_STUDY
    checkCompanionPages();
    std::cout << "PASS named and unnamed shared pages for all 36 pet species, with names, coordinates, dates, deeds and reader intact." << std::endl;
#endif
#ifdef NOVA_CHARACTER_SAVE_WAIT
    checkCharacterSaveReader();
#endif
    cube::Database db;
    bool ward = false, compact = false, geography = false;
    assert(db.openWorld("fresh.db",ward,compact,geography) && ward && compact && geography);
    checkMarketWriteFailure(db);
    assert(db.openWorld("fresh.db",ward,compact,geography) && ward && compact && geography);
    db.close();
    sqlite3 *raw = nullptr;
    assert(sqlite3_open("historical.db",&raw)==SQLITE_OK);
    assert(sqlite3_exec(raw,"CREATE TABLE blobs(key TEXT PRIMARY KEY,value BLOB);",nullptr,nullptr,nullptr)==SQLITE_OK);
    sqlite3_close(raw);
    assert(db.openWorld("historical.db",ward,compact,geography) && !ward && !compact && !geography);
    db.close();
    assert(sqlite3_open("historical.db",&raw)==SQLITE_OK);
    assert(sqlite3_exec(raw,"INSERT INTO blobs VALUES('zone.123.456', X'030100');",nullptr,nullptr,nullptr)==SQLITE_OK);
    sqlite3_close(raw);
    assert(db.openWorld("historical.db",ward,compact,geography) && !ward && !compact && !geography);
    db.close();
    assert(sqlite3_open("historical.db",&raw)==SQLITE_OK);
    sqlite3_stmt *q = nullptr;
    assert(sqlite3_prepare_v2(raw,"SELECT key, hex(value) FROM blobs",-1,&q,nullptr)==SQLITE_OK);
    assert(sqlite3_step(q)==SQLITE_ROW);
    assert(std::string((const char*)sqlite3_column_text(q,0))=="zone.123.456");
    assert(std::string((const char*)sqlite3_column_text(q,1))=="030100");
    assert(sqlite3_step(q)==SQLITE_DONE);
    sqlite3_finalize(q);
    assert(sqlite3_exec(raw,"INSERT INTO blobs VALUES('nova/living-world/layout',X'02')",nullptr,nullptr,nullptr)==SQLITE_OK);
    sqlite3_close(raw);
    assert(db.openWorld("historical.db",ward,compact,geography) && ward && !compact && !geography);
    db.close();
    assert(sqlite3_open("historical.db",&raw)==SQLITE_OK);
    assert(sqlite3_exec(raw,"UPDATE blobs SET value=X'03' WHERE key='nova/living-world/layout'",nullptr,nullptr,nullptr)==SQLITE_OK);
    sqlite3_close(raw);
    assert(db.openWorld("historical.db",ward,compact,geography) && ward && compact && !geography);
    db.close();
    assert(sqlite3_open("historical.db",&raw)==SQLITE_OK);
    assert(sqlite3_exec(raw,"UPDATE blobs SET value=X'ff' WHERE key='nova/living-world/layout'",nullptr,nullptr,nullptr)==SQLITE_OK);
    sqlite3_close(raw);
    assert(!db.openWorld("historical.db",ward,compact,geography));
    assert(!ward && !compact && !geography);
    std::cout << "PASS native layout fixture: fresh and reopened 04, unmarked historical empty and populated saves, profiles 02 and 03, unknown profile refused." << std::endl;
    std::cout << "PASS rejected market writes leave saved stock bytes intact and new rows absent after reopen." << std::endl;
}
