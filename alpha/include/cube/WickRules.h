#pragma once
#include "cube/Wick.h"

namespace cube::wick {
constexpr unsigned bit(int n) { return 1u<<n; }
constexpr unsigned Both=bit(9)|bit(10);
constexpr int Roads=int(sizeof(links)/sizeof(links[0]));
constexpr int shortcut=Roads-1;
enum Promise : unsigned {
    Copy=1, Publish=2, Forgive=4, Iron=8, Ferry=16, Ring=32, Bury=64, Rain=128,
    Roost=256, Return=512, Inherit=1024, Release=2048
};
constexpr unsigned End=Inherit|Release;
struct Record {
    unsigned version=1, fires=0, gates=0, bosses=0, story=0, rests=0;
    unsigned dead[Count]={};
};
struct Passport {
    unsigned version=1, checkpoint=0, chests=0, honors=0, memories=0;
};
constexpr bool valid(int site) { return unsigned(site)<Count; }
constexpr bool has(unsigned bits,unsigned mask) { return (bits&mask)==mask; }
constexpr bool ready(const Record &r,int road) {
    if(unsigned(road)>=Roads) return false;
    switch(road) {
        case 1: case 3:return true;
        case 9:return has(r.bosses,bit(9)) && (r.story&Roost);
        case 10:return has(r.bosses,Both|bit(11));
        case 14:return has(r.bosses,Both);
        case 15:return (r.story&Return)!=0;
        default:return has(r.bosses,bit(links[road].a));
    }
}
constexpr bool accessible(const Record &r,int site) {
    if(!valid(site))return false;
    if(site==0)return true;
    for(int i=0;i<shortcut;++i)
        if(links[i].b==site && (r.gates&bit(i)))return true;
    return false;
}
constexpr bool unlock(Record &r,int road) {
    if(!ready(r,road) || !accessible(r,links[road].a))return false;
    r.gates|=bit(road);
    return true;
}
constexpr bool decide(Record &r,int i,int choice) {
    const auto s=r.story;
    if(!accessible(r,i)||choice<0||choice>1)return false;
    switch(i) {
    case 2: r.story|=Copy; break;
    case 8: if((s&Copy)&&!(s&(Publish|Forgive)))r.story|=choice?Forgive:Publish;break;
    case 9: if((s&(Publish|Forgive))&&(r.bosses&bit(i)))r.story|=Iron;break;
    case 5: r.story|=Ferry;break;
    case 6: if((s&Ferry)&&!(s&(Ring|Bury)))r.story|=choice?Bury:Ring;break;
    case 10: if((s&(Ring|Bury))&&(r.bosses&bit(i)))r.story|=Rain;break;
    case 12: if(!(s&End)&&(r.bosses&bit(i)))r.story|=choice?Release:Inherit;break;
    }
    return s!=r.story;
}
constexpr int ceiling(const Record &r) {
    int n=0;
    for(int i=0;i<Count;++i)if(r.bosses&bit(i))++n;
    return 6+n*2;
}
constexpr bool travel(const Record &r,int from,int to) {
    return valid(from)&&valid(to)&&from!=to&&accessible(r,from)&&accessible(r,to)&&has(r.fires,bit(from)|bit(to));
}
}
