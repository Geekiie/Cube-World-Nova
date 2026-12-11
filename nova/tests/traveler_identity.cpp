#include "cube/TravelerIdentity.h"
#include "cube/PersonalMap.h"
#if __has_include("cube/CountryLedger.h")
#include "cube/CountryLedger.h"
#include "cube/WollayDifficulty.h"
#endif
#include "sqlite3.h"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace cube;

int main(int argc,char **argv)
{
    assert(argc==2);
    Database db;assert(db.open(argv[1]));
    auto write=[&](const std::string &k,const std::string &v){assert(db.write(k,v.data(),int(v.size())));};
    auto read=[&](const std::string &k){BytesIO b;bool found;assert(db.readOptional(k,b,found));return std::string(b.m_data.begin(),b.m_data.end());};
    auto bytes=[](const char *s){BytesIO b;b.write(s,int(std::strlen(s)));return b;};
    auto sql=[&](const char *query){sqlite3 *conn=nullptr;assert(sqlite3_open(argv[1],&conn)==SQLITE_OK);
        assert(sqlite3_exec(conn,query,nullptr,nullptr,nullptr)==SQLITE_OK);assert(sqlite3_close(conn)==SQLITE_OK);};
    auto a=bytes("first character"),b=bytes("surviving character"),fresh=bytes("new character");
    assert(db.characterSlot(0,0,&a));assert(db.characterSlot(1,1,&b));
    const std::string h="nova/wollay-home/owner/",q="nova/wollay-quests/traveler/";
    write(h+"0","first-seal");write(q+"0","first-quest");write(h+"1","remaining-seal");write(q+"1","remaining-quest");
    sql("CREATE TRIGGER stop_shift BEFORE UPDATE OF key ON blobs WHEN old.key='nova/wollay-home/owner/1' BEGIN SELECT RAISE(ABORT,'fixture'); END;");
    assert(!db.characterSlot(0,2,nullptr));
    assert(read("0")=="first character" && read(q+"1")=="remaining-quest" && read(h+"0")=="first-seal");
    sql("DROP TRIGGER stop_shift");
    assert(db.characterSlot(0,2,nullptr));assert(read("0")=="surviving character");
    assert(read(h+"0")=="remaining-seal" && read(q+"0")=="remaining-quest" && read(h+"1").empty());
    write(h+"1","interrupted-old-seal");write(q+"1","interrupted-old-token");
    assert(db.characterSlot(1,1,&fresh));assert(read(h+"1").empty() && read(q+"1").empty());
    traveler::Seal one{},two{};one[0]=1;two[0]=2;
#if __has_include("cube/CountryLedger.h")
    {
        const int foldedSeed=6618, x=8340608, first=8388352;
        auto land=[&](int y){return wollay::landAt(foldedSeed,x,y,true,true);};
        const int interior=4072*country_walk::Side+4095;
        assert(land(8388543).boundary==1 && land(first).boundary==192);
        assert(wollay::encounterLevel(foldedSeed,x,8389760,3,true,true)==4);
        assert(wollay::encounterLevel(foldedSeed,x,first,3,true,true)==8);
        country_walk::Trail trail;
        unsigned clock=200;
        auto step=[&](int y){clock+=200;return trail.advance(land(y),x,y,clock);};
        assert(step(first+1)==-1);
        assert(step(first)==-1 && step(first-159)==-1); // a jump must start a fresh walk
        for(int i=0;i<160;++i)assert(step(first-159-i)==-1);
        assert(step(first-319)==interior);
        trail.id=-1; // down the mine and back outside
        assert(step(first-320)==-1);
        for(int i=1;i<=160;++i)assert(step(first-320-i)==(i==160?interior:-1));
        clock+=1800;
        assert(step(first-481)==-1);
        assert(step(8389760)==-1); // starter land, including settled roads
        const auto dead=wollay::landAt(18395,8340516,8387819,true,true);
        assert(dead.x==4072 && dead.y==4095 && dead.boundary==921 && dead.biome==wollay::DeadLands);

        auto ledgerKey=[&](const traveler::Seal &seal){return traveler::key("nova/country-walk/v1/",seal.data())+"/2015";};
        country_walk::Visit host;
        host.key=ledgerKey(one);host.pending.insert(interior);
        assert(country_walk::commit(db,host) && host.earned.size()==1);
        // Two connections under one credential may have read different snapshots.
        country_walk::Visit second;
        second.key=ledgerKey(one);second.pending.insert(interior+3);
        assert(country_walk::commit(db,second) && second.earned.size()==2);
        assert(country_walk::commit(db,host) && host.earned==second.earned);
        std::set<int> cold;
        assert(country_walk::readLedger(db,ledgerKey(two),cold) && cold.empty());
        assert(country_walk::readLedger(db,ledgerKey(one),cold) && cold==host.earned);
        const int invalid=country_walk::Starter;
        assert(db.write(ledgerKey(two),reinterpret_cast<const char*>(&invalid),sizeof(invalid)));
        assert(!country_walk::readLedger(db,ledgerKey(two),cold) && cold==host.earned);
    }
#endif
    auto native=[&](const char *family,const traveler::Seal &seal){return traveler::key(family,seal.data());};
    auto first=native("scar/",one),different=native("scar/",two);
    wollay::ScarLedger s1,s2,unrelated;
    s1.deepest=100;s1.anchor=100;s1.active=100;s1.discoveries=1;
    s2.deepest=9;s2.active=2;s2.discoveries=8;
    assert(db.write(first+"/First",reinterpret_cast<char*>(&s1),sizeof(s1)));
    assert(db.write(first+"/Renamed",reinterpret_cast<char*>(&s2),sizeof(s2)));
    assert(db.write(different+"/Renamed",reinterpret_cast<char*>(&unrelated),sizeof(unrelated)));
    wollay::ScarLedger scar;
    assert(traveler::load(db,first,scar) && scar.deepest==100 && scar.anchor==100 && scar.active==2 && scar.discoveries==9);
    assert(read(first+"/First").empty() && !read(different+"/Renamed").empty());
    auto alder=native("alder/",one);
    local::Memory left,right;
    left.bits=local::PickedStone|local::Title;left.lastFeast=50;right.bits=local::Song;right.lastFeast=18;
    assert(db.write(alder+"/Same",reinterpret_cast<char*>(&left),sizeof(left)));
    write(alder+"/Other","bad row");
    local::Memory m;assert(!traveler::load(db,alder,m));
    assert(read(alder).empty() && !read(alder+"/Same").empty());
    assert(db.write(alder+"/Other",reinterpret_cast<char*>(&right),sizeof(right)));
    assert(traveler::load(db,alder,m) && m.lastFeast==50 && (m.bits&local::PickedStone) && (m.bits&local::Song));
    assert(local::service(m,local::Bath,false,false,false,false)==local::Steam);
    voices::Memory v1,v2;v1.words=3;v2.words=4;v2.seen=4;v2.step=2;
    auto voicesKey=native("voices/",one);assert(db.write(voicesKey+"/A",reinterpret_cast<char*>(&v1),sizeof(v1)));
    assert(db.write(voicesKey+"/B",reinterpret_cast<char*>(&v2),sizeof(v2)));
    voices::Memory learned;assert(traveler::load(db,voicesKey,learned) && learned.words==7 && learned.step==2);
    std::string token(32,'a'),other(32,'b'),root="quests/",stable=root+"by-seal/"+token;
    write(root+"2-466961/"+token,"WQ1\n1:2:3:5:70");
    write(root+"4-72656e616d6564/"+token,"WQ1\n1:2:3:2:0\n2:5:6:1:0:11:12:13");
    write(root+"2-466961/"+other,"WQ1");
    assert(db.adoptTraveler(root,"/"+token,stable,traveler::mergeQuest));
    assert(read(stable)=="WQ1\n1:2:3:5:70\n2:5:6:1:0:11:12:13" && read(root+"2-466961/"+other)=="WQ1");
    db.close();assert(db.open(argv[1]));
    assert(db.adoptTraveler(root,"/"+token,stable,traveler::mergeQuest));
    assert(read(h+"0")=="remaining-seal" && read(h+"1").empty() && read(stable).find(":5:70")!=std::string::npos);
    const std::string base=argv[1];
    Database characters, chart, worlds;
    assert(characters.open(base+".people") && chart.open(base+".map") && worlds.open(base+".worlds"));
    auto blob=[](Database &db,const std::string &key) {
        BytesIO result;bool found=false;assert(db.readOptional(key,result,found));
        return std::string(result.m_data.begin(),result.m_data.end());
    };
    auto raw=[](Database &db,const std::string &key,const std::string &v) {
        assert(db.write(key,v.data(),int(v.size())));
    };
    int count=2;
    assert(characters.write("num",reinterpret_cast<const char*>(&count),sizeof(count)));
    raw(characters,"0","returning one");raw(characters,"1","returning two");
    raw(characters,q+"0",token);
    assert(traveler::credential(characters,0)==token);
    assert(characters.characterSlot(2,2,&fresh));
    auto young=traveler::credential(characters,2), peer=traveler::credential(characters,1);
    assert(traveler::validCredential(young) && traveler::validCredential(peer) && young!=peer && young!=token);
    assert(traveler::preChartSlot(characters,0) && traveler::preChartSlot(characters,1) && !traveler::preChartSlot(characters,2));
    raw(chart,"reg400_510","legacy tiles");raw(chart,"land400_510","legacy coast");raw(chart,"discovered","19");
    raw(chart,"novaSurvey2_2015_100_200","shared town mesh");
    auto view=[](PersonalMap &sheet,Database &db,const char *key) {
        BytesIO result;
        if (!sheet.read(db,key,result)) return std::string{};
        return std::string(result.m_data.begin(),result.m_data.end());
    };
    PersonalMap old,blank,oldNewWorld;
    assert(blank.bind(chart,young,2015,"",false) && !blank.inherit);
    assert(view(blank,chart,"reg400_510").empty() && view(blank,chart,"land400_510").empty() &&
        view(blank,chart,"discovered").empty() && blob(chart,blank.prefix+"reg400_510").empty());
    assert(old.bind(chart,token,2015,"",true) && old.inherit);
    assert(view(old,chart,"reg400_510")=="legacy tiles" && view(old,chart,"land400_510")=="legacy coast" &&
        view(old,chart,"discovered")=="19");
    assert(oldNewWorld.bind(chart,peer,2015,"",false) && !oldNewWorld.inherit);
    auto trail=bytes("one walked zone"),hundred=bytes("100"),preview=bytes("Jun courtyard");
    assert(old.write(chart,"reg400_510",trail) && old.write(chart,"discovered",hundred));
    assert(old.writePreview(chart,token,2015,preview));
    assert(blob(chart,"reg400_510")=="legacy tiles" && blob(chart,"discovered")=="19" &&
        blob(chart,"novaSurvey2_2015_100_200")=="shared town mesh");
    BytesIO picture;
    assert(PersonalMap::readPreview(chart,token,2015,picture) && !PersonalMap::readPreview(chart,young,2015,picture));
    assert(!old.writePreview(chart,young,2015,preview));
    assert(blank.write(chart,"land99_88",trail));
    assert(view(old,chart,"land99_88").empty());
    assert(!blank.writePreview(chart,young,7,preview));
    PersonalMap alternateSeed,remote,otherServer;
    assert(alternateSeed.bind(chart,token,7,"",true) && !alternateSeed.inherit && view(alternateSeed,chart,"reg400_510").empty());
    assert(remote.bind(chart,token,2015,"2130706433-12345",true) && !remote.inherit);
    assert(otherServer.bind(chart,token,2015,"2130706434-12345",true) && !otherServer.inherit);
    auto shore=bytes("host one shore");assert(remote.write(chart,"reg400_510",shore));
    assert(view(otherServer,chart,"reg400_510").empty() && view(old,chart,"reg400_510")=="one walked zone");
    chart.close();assert(chart.open(base+".map"));
    assert(old.bind(chart,token,2015,"",false) && old.inherit && view(old,chart,"discovered")=="100");
    assert(blank.bind(chart,young,2015,"",true) && !blank.inherit && view(blank,chart,"reg400_510").empty());
    assert(oldNewWorld.bind(chart,peer,2015,"",true) && !oldNewWorld.inherit);
    assert(remote.bind(chart,token,2015,"2130706433-12345",true) && view(remote,chart,"reg400_510")=="host one shore");
    assert(characters.characterSlot(0,3,nullptr) && traveler::credential(characters,0)==peer &&
        traveler::credential(characters,1)==young && !traveler::preChartSlot(characters,1));
    assert(characters.characterSlot(2,2,&fresh));
    auto next=traveler::credential(characters,2);
    assert(next!=token && next!=young && !traveler::preChartSlot(characters,2));
    assert(blank.bind(chart,next,2015,"",false) && view(blank,chart,"land99_88").empty());

    int n=4;
    assert(worlds.write("num",reinterpret_cast<const char*>(&n),sizeof(n)));
    for(int i=0;i<n;++i) raw(worlds,std::to_string(i),"world data "+std::to_string(i));
    sqlite3 *guard=nullptr;
    assert(sqlite3_open((base+".worlds").c_str(),&guard)==SQLITE_OK);
    assert(sqlite3_exec(guard,"CREATE TRIGGER fail_shift BEFORE UPDATE OF key ON blobs WHEN old.key='3' BEGIN SELECT RAISE(ABORT,'fixture'); END;",nullptr,nullptr,nullptr)==SQLITE_OK);
    assert(!worlds.deleteWorldSlot(1,4) && blob(worlds,"1")=="world data 1" && blob(worlds,"2")=="world data 2");
    assert(sqlite3_exec(guard,"DROP TRIGGER fail_shift",nullptr,nullptr,nullptr)==SQLITE_OK);
    assert(sqlite3_close(guard)==SQLITE_OK);
    assert(worlds.deleteWorldSlot(1,4));
    assert(blob(worlds,"0")=="world data 0" && blob(worlds,"1")=="world data 2" &&
        blob(worlds,"2")=="world data 3" && blob(worlds,"3").empty());
    assert(!worlds.deleteWorldSlot(0,4));
    assert(worlds.deleteWorldSlot(2,3) && worlds.deleteWorldSlot(0,2));
    worlds.close();assert(worlds.open(base+".worlds") && blob(worlds,"0")=="world data 2");
    assert(worlds.deleteWorldSlot(0,1) && blob(worlds,"0").empty() && !worlds.deleteWorldSlot(0,0));
    // A chart flush can contain existing two-row writers. An inner commit must remain invisible
    // outside the outer savepoint and rollback only its own work when a nested write fails.
    Database observer; assert(observer.open(base+".map"));
    auto countBefore=blob(chart,old.prefix+"discovered");
    const auto pictureBefore=blob(chart,old.prefix+"preview");
    assert(!chart.writeAtomically([&] {
        assert(old.writePreview(chart,token,2015,shore));
        assert(blob(observer,old.prefix+"preview")==pictureBefore);
        assert(old.write(chart,"discovered",shore));
        return false;
    }));
    assert(blob(observer,old.prefix+"preview")==pictureBefore && blob(chart,old.prefix+"discovered")==countBefore);
    assert(sqlite3_open((base+".map").c_str(),&guard)==SQLITE_OK);
    assert(sqlite3_exec(guard,"CREATE TRIGGER fail_pair BEFORE INSERT ON blobs WHEN NEW.key='fail-cell' BEGIN SELECT RAISE(ABORT,'fixture'); END;",nullptr,nullptr,nullptr)==SQLITE_OK);
    assert(chart.writeAtomically([&] {
        assert(!chart.writePair("partial-cell",shore,"fail-cell",trail));
        assert(blob(chart,"partial-cell").empty());
        assert(old.write(chart,"reg420_511",trail));
        assert(blob(observer,old.prefix+"reg420_511").empty());
        return true;
    }));
    assert(blob(observer,old.prefix+"reg420_511")=="one walked zone" && blob(chart,"partial-cell").empty());
    assert(sqlite3_close(guard)==SQLITE_OK);
    std::puts("Nested SQLite savepoints: whole-chart rollback, nested pair failure isolation, reader isolation, commit and previous snapshot retention passed.");
    std::puts("Personal charts: two travelers, sticky legacy import/refusal, immutable legacy, private preview, seed and host isolation, slot reuse, rollback and byte-preserving world deletion passed.");
    std::puts("Real SQLite rollback, slot compaction/reuse, distinct seals, renamed records, merged quest/knowledge/reward receipts and reopen passed.");
}

