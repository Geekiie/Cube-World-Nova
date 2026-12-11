#include "cube/FollowedStories.h"
#include <cstdio>
#include <cstdlib>
using namespace cube;
using namespace cube::rumors;
static void check(bool ok,const char *why){if(!ok){std::fprintf(stderr,"Failed: %s\n",why);std::exit(1);}}
int main() {
    Database db;check(db.open("scout.db"),"fixture storage");
    const std::string key="nova/leads/v2/testseal/331/local/old-road";
    Investigation hint{128,128,39,Camp,0,5,L"The fires nobody lit",L"The fire is behind the second ridge.",L"Mara of Lorn"};
    Investigation other{648,736,42,Falls,1,7,L"Water over stone",L"Walk down to the white water.",L"Nell of Rind"};
    auto active=folio::active({hint,other});check(db.write(key,active),"original active folio");
    int n=-1;check(folio::count(db,key,n) && n==0,"old folio opens without manufactured history");
    Followed end{hint,{202,143,26},19};bool first=false;
    check(folio::finish(db,key,end,{other},first) && first,"file the original words");
    Followed page;check(folio::count(db,key,n) && n==1 && folio::read(db,key,0,page),"read page");
    check(page.lead.told==hint.told && page.lead.from==hint.from && page.lead.day==5 && page.lead.x==128 &&
        page.landmark==end.landmark && page.arrived==19,"teller, two positions and both dates");
    check(folio::finish(db,key,end,{other},first) && !first && folio::count(db,key,n) && n==1,"single page on repeated discovery");
    BytesIO outstanding;check(db.read(key,outstanding) && outstanding.m_data==folio::active({other}).m_data,"only completed lead removed");
    const auto different=key+"/other-world";check(folio::count(db,different,n) && !n && !folio::read(db,different,0,page),"world isolation");
    db.close();check(db.open("scout.db") && folio::read(db,key,0,page),"cold reader");
    // Inject a conflicting page under the next serial; the transaction may remove nothing.
    check(db.write(key+"/followed/page/1","?",1),"conflicting row");
    Followed falls{other,{643,727,22},23};
    check(!folio::finish(db,key,falls,{},first) && !first,"unreadable existing entry preserved");
    check(db.read(key,outstanding) && outstanding.m_data==folio::active({other}).m_data && folio::count(db,key,n) && n==1,"active and completed folios agree after failure");
    check(db.erase(key+"/followed/page/1") && folio::finish(db,key,falls,{},first) && first && folio::read(db,key,1,page) &&
        page.lead.title==other.title && page.arrived==23,"retry after storage recovered");
    std::puts("PASS: older active folio, signed-world scope, original testimony, two dates and locations, single entry, cold reader, conflicting record and complete recovery");
}
