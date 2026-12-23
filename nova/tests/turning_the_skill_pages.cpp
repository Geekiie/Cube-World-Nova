#include "cube/SkillBookNavigation.h"
#include <cstdio>
#include <cstdlib>
#include <set>
using namespace cube;
using namespace cube::skill_tree;
static void check(bool ok,const char *why){if(!ok){std::fprintf(stderr,"Failed: %s\n",why);std::exit(1);}}
int main(){
    int total=0;const Node *all=catalog(total);
    for(int cls:{ClassWarrior,ClassRanger,ClassMage,ClassRogue,ClassRunekeeper})for(int tree=0;tree<TreeCount;++tree){
        std::set<int> want,got;
        for(int i=0;i<total;++i)if(all[i].tree==tree && shown(all[i],cls))want.insert(all[i].id);
        int start=book_nav::next(cls,tree,0,false),id=start,prev=0;
        for(size_t i=0;i<want.size();++i){
            check(got.insert(id).second,"visit each skill exactly once");
            if(prev)check(book_nav::next(cls,tree,id,true)==prev,"reverse follows the same visible grid");
            prev=id;id=book_nav::next(cls,tree,id,false);
        }
        check(want==got && id==start && book_nav::next(cls,tree,0,true)==prev,"whole tree and wrapping");
    }
    check(book_nav::reveal(4,9,0,70)==5 && book_nav::reveal(65,9,0,70)==-4 &&
          book_nav::reveal(40,9,0,70)==0 && book_nav::reveal(9,20,0,10)==-4,"pan only as far as the node needs");
    Creature a(81),b(82);book_nav::Reader reader;
    reader.remember(a,2);check(reader.matches(a,2) && !reader.matches(b,2) && !reader.matches(a,1),"body and slot own uncommitted lessons");
    a.m_legacySeal[3]=11;check(reader.matches(a,2),"new traveler receives first seal");
    reader.remember(a,2);a.m_legacySeal[3]=22;check(!reader.matches(a,2),"different signed traveler in a reused slot");
    a.m_legacySeal={};check(!reader.matches(a,2),"new unsigned body in a previously signed slot");
    a.m_entityData.classType=ClassWarrior;a.m_entityData.level=15;
    a.m_playerData=new Creature::PlayerData;
    ensure(a);auto &book=*bookOf(a);auto pending=book.ranks;
    const Node *lesson=nullptr;for(int i=0;i<total;++i)if(all[i].tree==TreeClass && shown(all[i],ClassWarrior) && blocked(a,pending,all[i])==Open){lesson=&all[i];break;}
    check(lesson!=nullptr,"available lesson");const auto old=book.ranks;
    ++pending[lesson->id];check(removable(a,pending,*lesson) && book.ranks==old,"temporary lesson can be taken back");
    --pending[lesson->id];check(pending==old,"undo restores this visit");
    std::puts("PASS: whole native class and specialization catalogs in visual order, reverse and wrap, focused canvas, pending rank, newly signed traveler and reused slots");
}
