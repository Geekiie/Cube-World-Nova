#pragma once
#include <array>
#include <algorithm>
#include <cmath>

namespace cube::vigil::fight {
// Every actor is owned via a nonvirtual Behavior base. Keep this ledger
// fixed-size and trivially destructible. Nova hosts up to ten travelers.
enum class Priority { Nearest, Recent, Damage, Flank, Challenge };
struct Attention {
    struct Record {
        long long id=0;
        float damage=0.f;
        unsigned hit=0,served=0;
        int recent=0;
    };
    struct Option {
        Record *entry=nullptr;
        float gap=0.f;
        bool taunt=false;
    };
    static constexpr unsigned capacity=10;
    std::array<Record,capacity> party{};
    long long committed=0;
    int hold=0;
    unsigned clock=0,cycle=0;
    Priority selected=Priority::Nearest;

    void forget(long long id) {
        for(auto &r:party)if(r.id==id)r={};
        if(id==committed){committed=0;hold=0;}
    }
    Record *find(long long id) {
        Record *blank=nullptr;
        for(auto &r:party) {
            if(r.id==id)return &r;
            if(!r.id && !blank)blank=&r;
        }
        if(blank)blank->id=id;
        return blank;
    }
    void hurt(long long id,float loss,bool direct) {
        if(!id || !(loss>0.f) || !std::isfinite(loss))return;
        if(auto *p=find(id)) {
            p->damage+=loss;
            if(direct){p->hit=++clock;p->recent=5700;}
        }
    }
    void advance(int ms) {
        hold=(std::max)(0,hold-ms);
        for(auto &p:party)if(p.recent>0)p.recent=(std::max)(0,p.recent-ms);
    }
    // A new priority is considered only at neutral. Neither another hit
    // nor a taunt can swing an already warned strike around mid-animation.
    long long pick(const Option *options,unsigned count,unsigned salt) {
        if(!count){committed=0;hold=0;return 0;}
        const Option *nearestOption=options,*high=nullptr,*late=nullptr,*challenge=nullptr,*least=options;
        for(unsigned n=0;n<count;++n) {
            auto &o=options[n];
            const auto &r=*o.entry;
            if(r.id==committed && hold>0)return committed;
            auto closer=[&](const Option *p) {
                if(!p)return true;
                if(std::abs(o.gap-p->gap)>.04f)return o.gap<p->gap;
                if(r.served!=p->entry->served)return r.served<p->entry->served;
                return r.id<p->entry->id;
            };
            if(closer(nearestOption))nearestOption=&o;
            if(o.taunt && closer(challenge))challenge=&o;
            if(r.recent>0 && (!late || r.hit>late->entry->hit))late=&o;
            if(r.damage>0.f && (!high || r.damage>high->entry->damage ||
               (r.damage==high->entry->damage && closer(high))))high=&o;
            if(r.served<least->entry->served || (r.served==least->entry->served && closer(least)))least=&o;
        }
        const auto order=(cycle+salt)%3;
        const Option *next=nearestOption;
        selected=Priority::Nearest;
        if(order==1 && late){next=late;selected=Priority::Recent;}
        if(order==2 && high){next=high;selected=Priority::Damage;}
        if(challenge){next=challenge;selected=Priority::Challenge;}
        else if(count>1 && least!=next &&
                (cycle-least->entry->served>=3 || (committed==next->entry->id &&
                 ((order==1 && !late) || (order==2 && !high))))) {
            // A healer or late arrival can also get a turn under pressure.
            next=least;selected=Priority::Flank;
        }
        next->entry->served=++cycle;
        committed=next->entry->id;
        hold=2650+int((cycle*397+salt*113)%1150);
        return committed;
    }
};
}
