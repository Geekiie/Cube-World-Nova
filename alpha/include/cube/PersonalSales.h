#pragma once
#include "cube/BytesIO.h"
#include "cube/Inventory.h"
#include <list>
#include <string>

namespace cube { namespace shopping {
struct PersonalSale {
    int seed=0;
    std::string realm;
    long long seller=0;
    Item item;
    int paid=0;
    bool at(int world,const std::string &name,long long id) const { return seed==world && realm==name && seller==id; }
};

struct PersonalSales {
    std::list<PersonalSale> recent;
    void record(int seed,const std::string &realm,long long seller,const Item &item) {
        record(seed,realm,seller,item,item.price());
    }
    void record(int seed,const std::string &realm,long long seller,const Item &item,int paid) {
        if (paid<0 || !seller || realm.empty() || realm.size()>1024 || item.category==ItemCategoryNone) return;
        recent.push_front({seed,realm,seller,item,paid});
        if (recent.size()>10) recent.pop_back();
    }
    std::list<PersonalSale>::iterator find(int seed,const std::string &realm,long long seller,int displayIndex) {
        for(auto it=recent.begin();it!=recent.end();++it)
            if(it->at(seed,realm,seller) && displayIndex--==0) return it;
        return recent.end();
    }
    void write(BytesIO &out) const {
        const unsigned tag=0x314c4553, count=unsigned(recent.size());
        out.write(&tag,4); out.write(&count,4);
        for(const auto &row:recent) {
            const unsigned length=unsigned(row.realm.size());
            out.write(&row.seed,4); out.write(&length,4);
            if(length) out.write(row.realm.data(),int(length));
            out.write(&row.seller,sizeof(row.seller));
            out.write(&row.paid,4); out.write(&row.item,sizeof(row.item)); // Same item representation as the purse's inventory.
        }
    }
    void read(BytesIO &in) {
        auto remaining=[&]{return in.size()-in.m_offset;};
        if(remaining()<8) return;
        unsigned tag=0,count=0;
        in.read(&tag,4); in.read(&count,4);
        if(tag!=0x314c4553 || count>10) return;
        std::list<PersonalSale> accepted;
        for(unsigned n=0;n<count;++n) {
            if(remaining()<8) return;
            PersonalSale row; unsigned length=0;
            in.read(&row.seed,4); in.read(&length,4);
            if(length>1024 || remaining()<int(length+sizeof(row.seller)+4+sizeof(row.item))) return;
            row.realm.resize(length);
            if(length) in.read(&row.realm[0],int(length));
            in.read(&row.seller,sizeof(row.seller)); in.read(&row.paid,4); in.read(&row.item,sizeof(row.item));
            if(!row.seller || row.paid<0 || row.item.category==ItemCategoryNone || row.item.spiritCount<0 ||
               row.item.spiritCount>Item::SpiritCapacity) return;
            accepted.push_back(row);
        }
        recent.swap(accepted);
    }
};
} }
