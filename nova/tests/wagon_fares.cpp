#include "cube/WagonLedger.h"
#include <cstdio>
#include <cstdlib>
using namespace cube;
using namespace wagon_ledger;
static void check(bool x,const char *msg){if(!x){puts(msg);std::exit(2);}}
int main() {
    int purse=29,due=30,writes=0;
    auto yes=[&]{++writes;return true;};auto no=[&]{++writes;return false;};
    check(board(purse,due,yes)==Charge::Short && purse==29 && due==30 && !writes,"short fare");
    purse=60;check(board(purse,due,no)==Charge::Unavailable && purse==60 && due==30,"save rejected");
    check(board(purse,due,yes)==Charge::Paid && purse==30 && !due,"board once");
    check(board(purse,due,no)==Charge::Paid && purse==30 && writes==2,"no new fare on reboarding");
    Towns towns{{221,333},{710,460}};BytesIO raw;write(towns,raw);
    BytesIO restored;restored.m_data=raw.m_data;Towns roundTrip;
    check(read(restored,roundTrip) && roundTrip==towns,"old ledger format");
    BytesIO damaged;damaged.m_data=raw.m_data;damaged.m_data.pop_back();
    check(!read(damaged,roundTrip) && roundTrip==towns,"truncated file");
    BytesIO impossible;Towns bad{{221,333},{-1,10}};write(bad,impossible);
    BytesIO invalid;invalid.m_data=impossible.m_data;
    check(!read(invalid,roundTrip) && roundTrip==towns,"bad coordinate keeps good record");
    puts("PASS first boarding, save rollback, short purse, no second fare and intact previous-format town ledger.");
}
