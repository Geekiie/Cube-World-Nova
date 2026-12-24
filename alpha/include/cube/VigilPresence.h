#pragma once
#include "cube/VigilRuntime.h"
namespace cube::vigil {
// Only visibility and focus use the client projection. Progress and claims
// are checked independently at the server against a fresh visitor record.
inline bool absent(const State &v,int t) {
    if(!fixture(t))return false;
    int i=area(t),k=slot(t);
    auto s=v.record.story;
    if(k==Trophy)return !(v.record.bosses&bit(i));
    if(k==Shard)return v.carried.shards&bit(i);
    if(k==Ritual)return i==20?(!(v.record.bosses&bit(20))||(s&End)):
        i==27?(s&Egg)!=0:awakened(v.record,i);
    if(k==Find) {
        switch(i) {
        case 0:return v.carried.ashen!=0;
        case 2:return v.record.quests&Cell;
        case 3:return v.record.quests&Loretta;
        case 11:return v.record.quests&OldCell;
        case 14:return (s&ArchiveKey)||!has(v.record.bosses,Lords|bit(14));
        case 16:return (s&Path)||!(v.record.bosses&bit(16));
        case 17:return (s&Eyes)||!(v.record.bosses&bit(17));
        case 25:return (s&Envoy)||!(v.record.bosses&bit(25));
        default:return v.carried.finds&bit(i);
        }
    }
    if(k>=Beacon&&k<=Beacon3)return s&(Brazier<<(k-Beacon));
    if(k==Throne4||(k>=Throne&&k<=Throne3))return v.record.quests&bit(k==Throne4?31:28+k-Throne);
    return false;
}
}
