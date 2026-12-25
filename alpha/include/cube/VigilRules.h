#pragma once
#include "cube/Vigil.h"
#include "cube/VigilGoods.h"

namespace cube::vigil {
constexpr unsigned bit(int n) {return unsigned(n)<32 ? 1u<<n : 0;}
constexpr bool valid(int i){return unsigned(i)<Count;}
constexpr bool has(unsigned bits,unsigned mask){return (bits&mask)==mask;}
constexpr unsigned Lords=bit(6)|bit(10)|bit(12), Thrones=Lords|bit(15);
enum Promise : unsigned {
    Drawn=bit(0), Kindled=bit(1), Banner=bit(2), Basin=bit(3),
    Brazier=bit(4), Flames=7u<<4, Chalice=bit(7), Vows=bit(8), ArchiveKey=bit(9),
    Meditation=bit(10), Bell=bit(11), Eyes=bit(12), Sight=bit(13), Crown=bit(14),
    Scrap=bit(15), Contraption=bit(16), Stairs=bit(17), Winch=bit(18),
    Envoy=bit(19), Bridge=bit(20), Egg=bit(21), Pigment=bit(22),
    Return=bit(23), Mimic=bit(26),
    Path=bit(27), Sword=bit(28), Doll=bit(29), Blood=bit(30), LiftKey=bit(31)
};
enum Quest : unsigned {
    Cell=1, Freed=2, Merrin=4, Sent=8, Stay=16, Saved=32, Lost=64,
    Tower=128, Well=256, Armour=512, Soup=1024, OldCell=2048, PromiseKept=4096,
    Meeting=8192, Wynn=16384, Tell=32768, Quiet=65536, Pilgrim=131072, Vengeance=262144,
    Safe=524288, Trust=1048576, Pardon=2097152, Refuse=4194304, Delivered=8388608,
    Name=16777216, Nameless=33554432, Buckle=67108864, Grief=134217728
};
constexpr unsigned Shards=bit(1)|bit(2)|bit(3)|bit(4)|bit(5)|bit(6)|bit(8)|bit(10)|bit(11)|bit(15)|bit(16);
constexpr int outposts(int i) {
    constexpr int count[]={0,0,1,2,2,2,2,1,2,2,0,1,0,0,1,1,0,1,1,0,0,2,0,1,0,1,1,1,0,0};
    return valid(i)?count[i]:0;
}
constexpr bool hasBoss(int i){return valid(i)&&i!=1&&i!=11&&i!=21&&i!=24&&i!=26;}
constexpr int Fires=4*Count;
constexpr bool validFire(int n) {
    return unsigned(n)<Fires&&(n<Count||(n<2*Count?hasBoss(n%Count):outposts(n%Count)>n/Count-2));
}
struct Record {
    unsigned version=2, fires=0, gates=0, bosses=0, story=0, rests=0;
    unsigned dead[Count]={}, embers=0, paths[2]={}, quests=0;
    unsigned gifts=0;
};
inline bool libraryKeyReady(const Record &r) { return has(r.bosses,bit(14)); }
struct Work {
    unsigned lo=0,hi=0;
    unsigned char rank=0,gem=0,tier=0,count=0;
    signed char xyz[22][3]={};
    unsigned short order=0;
};
struct Supplies {
    unsigned short quantity[goods::Total]={},claimed[Count]={};
    unsigned char blue=0,allotted=0;
    unsigned bones=0,strength=0;
    unsigned account=0,revision=0,action=0;
    long long net=0;
    Work work[32]={};
};
struct Passport {
    unsigned version=2,checkpoint=0,chests=0,honors=0,memories=0;
    unsigned shards=0,upgrades=0,charges=3,azure=0,finds=0;
    Supplies bag;
    constexpr unsigned capacity() const {return 3+azure+upgrades;}
    constexpr unsigned maximum(bool mp=false) const {return mp?bag.allotted:capacity()-bag.allotted;}
    constexpr unsigned left(bool mp=false) const {return mp?bag.blue:charges;}
    constexpr void refill(){charges=maximum();bag.blue=bag.allotted;}
    constexpr unsigned loose() const {
        unsigned n=0;for(unsigned q=shards;q;q&=q-1)++n;
        return n>=upgrades?n-upgrades:0;
    }
    constexpr bool sane() const {
        return validFire(int(checkpoint)) && azure<=1 && !(shards&~Shards) &&
            upgrades<=11 && bag.allotted<=capacity() && (azure||!bag.allotted) &&
            bag.blue<=bag.allotted && charges<=maximum() && bag.strength<=10;
    }
};
// The two upper bits of the legacy trophy mask cannot name a district.
// This bit lasts only for the current attempt. A cold start always closes it.
static_assert(Count<=31);
constexpr void tundraArrival(Record &r,bool active) {
    if(active)r.embers|=bit(31);else r.embers&=~bit(31);
}
constexpr bool awakened(const Record &r,int i) {
    switch(i) {
    case 0:return r.story&Drawn;
    case 2:return (r.embers&bit(31))||(r.bosses&bit(2));
    case 6:return has(r.story,Flames);
    case 7:return r.story&Chalice;
    case 13:return r.story&Vows;
    case 19:return r.story&Bell;
    case 23:return r.story&Winch;
    case 28:return r.story&Bridge;
    default:return true;
    }
}
// Every site is reached from the surrounding country. Local puzzles
// and discovered campfires use their own flags.
constexpr bool accessible(const Record &,int site) {return valid(site);}
constexpr bool lit(const Record &r,int fire) {
    if(!validFire(fire)||!accessible(r,fire%Count))return false;
    const unsigned mask=fire<Count?r.fires:fire<2*Count?r.embers:r.paths[fire/Count-2];
    return (mask&bit(fire%Count))!=0;
}
inline void light(Record &r,int fire) {
    if(!validFire(fire))return;
    auto &mask=fire<Count?r.fires:fire<2*Count?r.embers:r.paths[fire/Count-2];
    mask|=bit(fire%Count);
}
constexpr bool travel(const Record &r,int from,int to){return from!=to&&lit(r,from)&&lit(r,to);}
}
