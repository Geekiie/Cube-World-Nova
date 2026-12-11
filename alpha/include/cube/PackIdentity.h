#pragma once
#include <string>
namespace cube::pack_identity {
constexpr int Shown=12;
inline std::string prefix(const std::string &digest) {
    if((digest.size()!=Shown && digest.size()!=64) || digest.find_first_not_of("0123456789abcdef")!=std::string::npos)return {};
    return digest.substr(0,Shown);
}
inline std::wstring mismatch(const std::string &ours,const std::string &theirs) {
    auto mark=[](const std::string &s){const auto p=prefix(s);return std::wstring(p.begin(),p.end());};
    const auto guest=mark(ours),host=mark(theirs);
    std::wstring words=L"The mod packs differ.";
    if(!guest.empty())words+=L" Yours "+guest+L".";
    if(!host.empty())words+=L" Host "+host+L".";
    return words;
}
}
