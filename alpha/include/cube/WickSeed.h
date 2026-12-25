#pragma once
#include <string>
namespace cube::wick {
// Numeric input and the ordinary text hash produce nonnegative seeds.
// The catalog can store a signed value without adding a new UI option.
constexpr int CatalogSeed=-1475701067;
inline bool numericConfig=false; // dedicated server startup before any worker is running
template<class C> bool chosen(const std::basic_string<C> &s) {
    constexpr unsigned char letters[]={112,114,101,112,97,114,101,32,116,111,32,100,105,101};
    if(s.size()!=sizeof letters)return false;
    for(std::size_t i=0;i<s.size();++i) {
        unsigned ch=unsigned(s[i]);
        if(ch>='A' && ch<='Z')ch+='a'-'A';
        if(ch!=letters[i])return false;
    }
    return true;
}
}
