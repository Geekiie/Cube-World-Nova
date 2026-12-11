#pragma once
#include "cube/Creature.h"
#include <array>
namespace cube::bench {
struct Piece {
    using Worn=Item Equipment::*;
    long long wearer=0;
    std::array<unsigned char,16> seal{};
    Worn worn=nullptr;
    int tab=-1,index=-1;
    Item expected;
    bool active() const {return worn || tab>=0;}
    Item *resolve(Creature *p) const {
        if(!p || p->m_id!=wearer || p->m_legacySeal!=seal)return nullptr;
        Item *found=nullptr;
        if(worn)found=&(p->m_entityData.equipment.*worn);
        else {
            auto &tabs=p->m_inventory.m_inventoryTabs;
            if(tab<0 || tab>=int(tabs.size()) || index<0 || index>=int(tabs[tab].size()) || tabs[tab][index].quantity!=1)return nullptr;
            found=&tabs[tab][index].item;
        }
        return *found==expected?found:nullptr;
    }
    bool take(Creature &p,int bag,int slot,const Item *equipped) {
        Piece next;next.wearer=p.m_id;next.seal=p.m_legacySeal;
        if(equipped) {
            for(Worn part:{&Equipment::head,&Equipment::neck,&Equipment::chest,&Equipment::feet,&Equipment::hands,
                &Equipment::shoulder,&Equipment::weaponLeft,&Equipment::weaponRight,&Equipment::ringLeft,&Equipment::ringRight,
                &Equipment::lamp,&Equipment::special,&Equipment::pet})
                if(&(p.m_entityData.equipment.*part)==equipped){next.worn=part;break;}
            if(!next.worn)return false;
            next.expected=*equipped;
        } else {
            auto &tabs=p.m_inventory.m_inventoryTabs;
            if(bag<0 || bag>=int(tabs.size()) || slot<0 || slot>=int(tabs[bag].size()) || tabs[bag][slot].quantity!=1)return false;
            next.tab=bag;next.index=slot;next.expected=tabs[bag][slot].item;
        }
        *this=next;return true;
    }
};
}
