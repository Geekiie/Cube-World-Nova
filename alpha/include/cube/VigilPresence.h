#pragma once
#include "cube/VigilPlacement.h"
#include "cube/VigilRuntime.h"
namespace cube::vigil {
// Only visibility and focus use the client projection. Progress and claims
// are checked independently at the server against a fresh visitor record.
inline bool absent(const State &v,int t) {
    if(!fixture(t))return false;
    int i=area(t),k=slot(t);
    // An empty guest inventory during connection is not proof that loot
    // remains unclaimed. Suppress both the prompt volume and the model.
    if(!v.personalReady && (pickup(k) || !represented(i,k)))return true;
    auto s=v.record.story;
    if(k==BasinDoor)return false; // rendered collision, never an offered lever
    if(k>=Lift&&k<Lift+Roads)return !(v.record.gates&bit(k-Lift));
    if(k>=Passage&&k<Passage+Roads)return !ready(v.record,k-Passage);
    if(k==Ritual&&i==13&&!(s&Basin))return true;
    if(k==Ritual&&i==27&&!(v.record.bosses&bit(27)))return true;
    if(k==Wheel) {
        if(i==11)return !(s&Path)||(s&Meditation);
        if(i==21)return !(s&Contraption)||(s&Stairs);
        if(i==15)return s&Return;
        if(i==23)return s&Winch;
    }
    if(k==Flame&&i==1&&!(s&(Sword|Kindled)))return true;
    if(k==Coffer)return (v.carried.chests&bit(i))&&(!(v.record.bosses&bit(i))||(v.carried.honors&bit(i)));
    if(k==Trophy)return !(v.record.bosses&bit(i));
    if(k==Shard)return (i==11&&!(s&Mimic))||(v.carried.shards&bit(i));
    if(k==Ritual)return i==20?(!(v.record.bosses&bit(20))||(s&End)):
        i==27?(s&Egg)!=0:awakened(v.record,i);
    if(k>=Cache&&k<=CacheEnd) {
        const auto &c=goods::caches[i][k-Cache];
        return !c.amount||(v.carried.bag.claimed[i]&bit(k-Cache))||(v.record.gifts&goods::giftBit(c.item));
    }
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
    if(k==Throne4||(k>=Throne&&k<=Throne3)) {
        const int n=k==Throne4?3:k-Throne;
        constexpr int bearer[]={6,10,12,15};
        return !(v.record.bosses&bit(bearer[n]))||(v.record.quests&bit(28+n));
    }
    return false;
}
}
