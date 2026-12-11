#pragma once
#include "cube/EndlessTower.h"
#include "cube/ServerUpdates.h"

namespace cube::endless_tower {
struct TallyRecord {
    int highest=0,attuned=0,crystals=0;
    unsigned climbs=0,kinds=0,relics=0;
    static int count(unsigned mask) {int n=0;while(mask){mask&=mask-1;++n;}return n;}
    bool earned(int i) const {return i>=0 && i<Relics && (relics&(1u<<i));}
    bool visited(int i) const {return i>=0 && i<=Top && (kinds&(1u<<i));}
    void write(ServerUpdates::ScarPassage &e,int slot) const {
        e.move=slot+1;e.deepest=highest;e.anchor=attuned;e.layer=int(kinds);e.archiveDone=int(relics);
        e.depth=static_cast<long long>((static_cast<unsigned long long>(unsigned(crystals))<<32)|climbs);
    }
    bool read(const ServerUpdates::ScarPassage &e) {
        if(e.move<1 || e.deepest<0 || e.deepest>Floors || e.anchor<0 || e.anchor>e.deepest || e.anchor%Every ||
           e.layer<0 || unsigned(e.layer)>>(Top+1) || e.archiveDone<0 || unsigned(e.archiveDone)>>Relics)return false;
        const auto packed=static_cast<unsigned long long>(e.depth);
        if((packed>>32)>static_cast<unsigned long long>(e.anchor/Every))return false;
        highest=int(e.deepest);attuned=int(e.anchor);crystals=int(packed>>32);climbs=unsigned(packed);
        kinds=unsigned(e.layer);relics=unsigned(e.archiveDone);return true;
    }
};
}
