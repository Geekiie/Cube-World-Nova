#pragma once
#include <algorithm>

namespace cube::wollay::orework {
enum Stage { BeforeCut, FromTheMine, InThePortersHands, AtTheForge };
struct Ledger {
    int version=1,day=-1,stage=BeforeCut,iron=0;
    bool sound() const {
        return version==1 && day>=-1 && stage>=BeforeCut && stage<=AtTheForge &&
               iron>=0 && iron<=12 && (day>=0 || stage==BeforeCut);
    }
};
inline bool cut(Ledger &r,int day) {
    if(day<0 || r.iron>10 || (r.stage!=BeforeCut && !(r.stage==AtTheForge && day>r.day)))return false;
    r.day=day;r.stage=FromTheMine;return true;
}
inline bool pass(Ledger &r) {
    if(r.stage!=FromTheMine)return false;
    r.stage=InThePortersHands;return true;
}
inline bool deliver(Ledger &r) {
    if(r.stage!=InThePortersHands || r.iron>10)return false;
    r.stage=AtTheForge;r.iron+=2;return true;
}
// World-axis coordinates inside the four sculpted flights. The dry east doorway
// joins the town's own rotated street after the last tread.
struct Step { int x,y,z; };
constexpr Step flights[] = {
    {10,4,-36},{5,4,-34},{0,4,-31},{-5,4,-29},{-10,4,-27},{-10,-4,-27},
    {-5,-4,-25},{0,-4,-22},{5,-4,-20},{10,-4,-18},{10,4,-18},
    {5,4,-16},{0,4,-13},{-5,4,-11},{-10,4,-9},{-10,-4,-9},
    {-5,-4,-7},{0,-4,-4},{5,-4,-2},{10,-4,0},{10,0,0},{16,0,0},{16,16,0}
};
}
