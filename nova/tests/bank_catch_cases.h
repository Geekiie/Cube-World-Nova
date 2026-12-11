#pragma once
#include "cube/AnglersBook.h"
#include <cassert>
#include <memory>

// Exercise the release's journal, actual zones and real database rollback.
inline void checkBankCatch() {
    using namespace cube;
    Database db;
    assert(db.open(":memory:"));
    auto water=std::make_unique<Zone>(), bank=std::make_unique<Zone>();
    water->m_position={12,13}; bank->m_position={13,13};
    auto *spawn=new Spawn();
    spawn->position={Fixed(3327),Fixed(3370),Fixed(2)};
    spawn->questZone[2]=angling::FishTag|angling::Perch;
    spawn->deathDay=5; spawn->respawnTimeRemaining=240000;
    water->m_spawns.push_back(spawn);
    Zone::ZoneItem drop;
    drop.item.category=ItemCategoryMaterial; drop.item.id=angling::catchId(angling::Perch);
    drop.item.modifier=23; drop.position={Fixed(3329),Fixed(3370),Fixed(4)};
    drop.flags=bank_catch::CatchFlag; drop.dropDay=5; drop.spawnKey=83; drop.rotation=14.f;
    auto angler=std::make_unique<Creature>(94);
    angler->m_legacySeal[5]=93;
    angler_book::Index book;
    assert(!bank_catch::commit(db,*water,*bank,*spawn,0,drop,[]{return false;}));
    assert(!water->m_bankRevision && !bank->m_bankRevision);
    bank_catch::Head header;
    assert(bank_catch::readHead(db,bank_catch::key(*water),header) && !header.latest);
    assert(bank_catch::commit(db,*water,*bank,*spawn,0,drop,[&] {
        return angler_book::record(db,*angler,drop,book);
    }));
    assert(book.latest==1 && book.realm && water->m_bankRevision==1 && bank->m_bankRevision==1);
    // Interrupt the host before either full zone has been saved.
    bank->m_bankRevision=water->m_bankRevision=0;
    spawn->respawnTimeRemaining=0;
    assert(bank_catch::restore(db,*water,5) && spawn->respawnTimeRemaining==240000);
    assert(bank_catch::restore(db,*bank,5) && bank->m_items.size()==1);
    assert(bank->m_items.front().position==drop.position && bank->m_items.front().item==drop.item);
    assert(bank_catch::restore(db,*bank,5) && bank->m_items.size()==1);
    assert(bank_catch::collect(db,*bank,bank->m_items.front()));
    // Start from an earlier complete snapshot containing the real pickup.
    bank->m_bankRevision=1;
    assert(bank_catch::restore(db,*bank,5) && bank->m_items.empty());
    assert(db.writeAtomically([&]{return bank_catch::checkpoint(db,*bank);}));
    BytesIO footer; bank_catch::writeFooter(footer,*bank);
    bank->m_bankRevision=0; bank_catch::readFooter(footer,*bank);
    assert(bank->m_bankRevision==2 && bank_catch::restore(db,*bank,5) && bank->m_items.empty());
    angler_book::Index restored;
    assert(angler_book::index(db,angler_book::ownerKey(*angler),restored));
    assert(restored.realm==book.realm && restored.latest==1);
    angler->m_legacySeal[5]=24;
    angler_book::Index guest;
    assert(angler_book::index(db,angler_book::ownerKey(*angler),guest) && !guest.latest);
    angler_book::Index next;
    assert(bank_catch::commit(db,*water,*water,*spawn,0,drop,[&]{
        return angler_book::record(db,*angler,drop,next);
    }));
    assert(water->m_bankRevision==3 && next.latest==1);
}
