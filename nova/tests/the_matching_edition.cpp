#include "cube/PackIdentity.h"
#include <cstdio>
#include <cstdlib>
int main() {
    using namespace cube::pack_identity;
    const std::string a(64,'a'),b="123456789abc";
    if(prefix(a)!="aaaaaaaaaaaa" || prefix(b)!=b || !prefix("secret").empty() ||
       mismatch(a,b).find(L"Host 123456789abc.")==std::wstring::npos ||
       mismatch(a,"").find(L"Yours aaaaaaaaaaaa.")==std::wstring::npos ||
       mismatch(a,"bad host\n---").find(L"Host")!=std::wstring::npos ||
       mismatch("","")!=L"The mod packs differ.")return 1;
    std::puts("PASS: match-card pack identities, old peers, missing digest and malformed hints.");
}
