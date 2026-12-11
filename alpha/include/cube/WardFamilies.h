#pragma once
#include "cube/WollayLands.h"
#include <string>

namespace cube::wollay {
// The same civic job and frontage always select the same person. The ordinal is
// independent of zone loading order, missing buildings and the population clock.
inline unsigned familySeat(int row,int side,int lot) {
    return 12u+unsigned(((row+2)*2+int(side>0))*32+lot+16);
}
inline unsigned wardKinKey(int seed,int x,int y) {
    return landHash(unsigned(seed)^0x8f4d9713u,x/256,y/256);
}
inline std::string wardKinName(unsigned key,unsigned seat,bool firstOnly=false) {
    static const char *const forenames[]={
        "Alwen","Bera","Cael","Della","Enna","Farin","Garo","Hildi",
        "Iven","Jessa","Kavi","Lotte","Mina","Noll","Ossa","Perran",
        "Runa","Sella","Toren","Una","Venn","Willa","Yorin","Zeri",
        "Arlo","Brana","Cora","Daro","Evin","Fia","Gilda","Harn",
        "Iona","Jori","Kelda","Linn","Marae","Niva","Orla","Pella",
        "Rado","Suma","Tilda","Ulli","Vara","Wren","Yara","Zenn",
        "Astri","Borin","Ceris","Deni","Edda","Fennel","Gera","Hesta",
        "Ilse","Jolan","Kest","Lenda","Miro","Nessa","Odo","Pola"};
    static const char *const surnames[]={
        "Ash","Birch","Cress","Dale","Elder","Fen","Gorse","Heath",
        "Ives","Junco","Knoll","Lark","Moss","Nettle","Oak","Pike",
        "Reed","Stone","Thorn","Vale","Wick","Yew","Banks","Clay",
        "Dell","Elm","Flint","Glen","Holt","Marsh","Rill","Sedge"};
    // An odd stride permutes all 2048 combinations without replacement.
    const unsigned code=(seat*((key>>14)|1u)+(key^(key>>12)))&2047u;
    const char *given=forenames[code&63u];
    return firstOnly?std::string(given):std::string(given)+" "+surnames[code>>6];
}
}
