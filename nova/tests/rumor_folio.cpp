// Runs only as a console fixture with two independent scratch databases.
#include "Fieldcraft.cpp"
#include "cube/Lifeways.h"
#include "cube/ClaimedDrop.h"
#include <cstdio>
#include <cstdlib>

using namespace cube;
static void check(bool condition,const char *why) {
    if(!condition){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}
}
int main() {
    auto a=std::make_unique<World>(nullptr,false),b=std::make_unique<World>(nullptr,false);
    check(a->m_database.open("rumor-test.db") && b->m_database.open("rumor-other.db"),"open fixture worlds");
    Creature player(11);player.m_legacySeal[0]=11;
    auto *book=rumors::bookOf(*a,player);check(book && book->told.empty(),"new traveler");
    rumors::Book next=*book;
    next.told.push_back({51,80,rumors::Falls,4,821});
    check(rumors::save(*a,player,next),"save first story");*book=next;
    check(rumors::toldOn(*book,821,4)==1,"daily teller history");
    auto *other=rumors::bookOf(*b,player);
    check(other && other->told.empty(),"two worlds, same seal and seed, separate history");
    a->m_rumors=rumors::newArchive();
    book=rumors::bookOf(*a,player);check(book && rumors::told(*book,51,80),"cold teller history");
    next=*book;next.told.push_back({59,92,rumors::Sky,4,822});
    check(!rumors::save(*a,player,next),"second story refused by fixture store");
    a->m_rumors=rumors::newArchive();book=rumors::bookOf(*a,player);
    check(book && book->told.size()==1,"failed second story preserved old book");
    auto key=rumors::bookKey(player);
    check(a->m_database.write(key,"broken",6),"seed damaged book");a->m_rumors=rumors::newArchive();
    check(!rumors::bookOf(*a,player),"damaged history stays intact");
    rumors::prove(*a,386,25,true,82);a->m_database.flushLater();
    check(rumors::proofOf(*b,386,25).stands==-1,"unseen second world has no camp proof");
    a->m_rumors=rumors::newArchive();
    check(rumors::proofOf(*a,386,25).z==82,"camp proof reopens");
    std::puts("PASS two-world rumor history, daily telling, save failure and cold return, damaged book and separate camp proofs.");
    lifeway::Record r;r.myths=24;r.title=lifeway::Wayfinder;r.stories={12,64,107};
    BytesIO bytes;lifeway::write(bytes,r);bytes.m_offset=0;lifeway::Record copied;lifeway::read(bytes,copied);
    check(copied.myths==24 && copied.stories==r.stories,"story identities survive character trailer");
    const unsigned v1=1;bytes.m_data.resize(bytes.m_data.size()-4-r.stories.size()*8);
    unsigned length=unsigned(bytes.size()-8);std::memcpy(bytes.m_data.data()+4,&length,4);
    std::memcpy(bytes.m_data.data()+8,&v1,4);bytes.m_offset=0;copied=lifeway::Record{};
    lifeway::read(bytes,copied);check(copied.myths==24 && copied.stories.empty() && copied.title==lifeway::Wayfinder,"old character keeps count and title");
    BytesIO bad;r.stories={70,12};lifeway::write(bad,r);bad.m_offset=0;copied=lifeway::Record{};lifeway::read(bad,copied);
    check(copied.myths==0 && copied.stories.empty(),"malformed enumeration ignored");
    std::puts("PASS character lore round-trip, legacy titles and counters, malformed story enumeration.");
    auto *region=new Region;auto *bank=new Zone;
    b->m_regions[0][0]=region;region->m_zones[0][0]=bank;b->m_name="field-droptest";
    for(int y=57;y<72;++y)for(int x=57;x<72;++x) {
        auto &f=bank->m_fields[y*256+x];f.m_baseZ=2;f.resize(1,0);
        f.m_blocks[0]=Block(plasma::Vector<3,unsigned char>(30,40,50),BlockRock);
    }
    std::set<Zone*> dirty;bool claimed=false;Item gift;
    gift.category=ItemCategorySpecial;gift.id=lifeway::LuteItem;gift.level=1;
    plasma::Vector<3,Fixed> pos(Fixed(64),Fixed(64),Fixed(3000));
    check(!leaveClaimedDrop(*b,"blocked-instrument",gift,pos,0,&player,true,claimed,dirty),"reject instrument claim");
    check(!claimed && !bank->m_modified && bank->m_items.empty() && dirty.empty(),"rollback staged drop and notification");
    check(leaveClaimedDrop(*b,"house-instrument",gift,pos,0,&player,true,claimed,dirty),"save physical gift and receipt");
    check(bank->m_items.size()==1 && dirty.count(bank) && claimed,"announce gift after commit");
    check(!leaveClaimedDrop(*b,"house-instrument",gift,pos,0,&player,true,claimed,dirty) && bank->m_items.size()==1,"repeat claim issued no item");
    std::puts("PASS high-column item placement, failed drop rollback and one physical gift.");
}
