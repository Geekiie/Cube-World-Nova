#include "cube/BlockJournalIndex.h"
#include "cube/Block.h"
#include <cassert>
#include <map>
#include <utility>

namespace {
using P=std::array<int,3>;
struct Edit { P position;cube::Block block;int day; };
using Result=std::pair<int,std::array<unsigned char,3>>;
std::map<P,Result> replay(const std::vector<Edit> &rows,int day) {
    std::map<P,Result> result;
    for (const auto &row:rows)if(row.day<0 || row.day>=day-3) {
        const auto &c=row.block.color;
        result[row.position]={row.block.type,{c[0],c[1],c[2]}};
    }
    return result;
}
}
int main() {
    const cube::Block stone({121,130,106},cube::BlockRock);
    const cube::Block aged({121,130,106},cube::BlockRock|(1<<cube::BlockFlagDestructible));
    const cube::Block pale({122,130,106},cube::BlockRock);
    const P a={70,51,-7},b={326,51,-7},c={70,51,65529};
    std::vector<Edit> original,compact;
    cube::BlockJournalIndex history;
    auto append=[&](P p,cube::Block rock,int day,bool expected) {
        Edit row{p,rock,day};
        original.push_back(row);
        assert(history.append(compact,row)==expected);
    };
    append(a,stone,-1,true);append(b,stone,-1,true);append(a,stone,-1,false);
    append(a,aged,1,true);append(a,stone,1,true);append(a,aged,1,true);
    append(c,aged,1,true);append(a,aged,1,false);
    append(a,aged,2,true);append(a,pale,2,true);append(a,aged,2,true);
    append(a,stone,3,true);append(b,pale,3,true);append(a,stone,3,false);
    for(int day=0;day<10;++day)assert(replay(original,day)==replay(compact,day));
    assert(compact.size()==11 && original.size()==14);
    // A direct external append remains visible to a subsequent emitted packet.
    compact.push_back({a,stone,8});assert(!history.append(compact,compact.back()));
    compact.clear();assert(history.append(compact,{a,pale,-1}));
}
