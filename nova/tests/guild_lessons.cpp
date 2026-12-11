#include "cube/SkillTree.h"
#include <cstdio>
#include <cstdlib>
using namespace cube;
using namespace cube::skill_tree;
void require(bool yes,const char *why){if(!yes){puts(why);_Exit(42);}}
int main(){
 Creature me(14);me.m_playerData=new Creature::PlayerData();
 me.m_entityData.classType=ClassMage;me.m_entityData.specialization=0;
 auto &book=*bookOf(me);me.m_inventory.m_copperBalance=870;
 int count=0;auto *nodes=catalog(count);unsigned short id=0;
 for(int i=0;i<count;++i)if(nodes[i].kind==KindActive && belongs(nodes[i],ClassMage,0)){id=nodes[i].id;break;}
 require(id!=0,"catalog");book.ranks[id]=1; book.slots={id,0,0xffff,0};book.reserveSlots={0xffff,id,0,0};
 book.reservePrepared=true;book.poseMs=150;book.xp[0]=122.f;book.touch();ensure(me);
 auto original=book;std::array<int,SkillCount> levels{};for(int i=0;i<SkillCount;++i)levels[i]=me.m_entityData.skillLevels[i];
 int writes=0; auto lesson=[&] {me.m_inventory.m_copperBalance-=200;unlearn(me);me.m_entityData.specialization=1;book.touch();ensure(me);};
 auto diskFull=[&] {++writes;return false;};
 require(!recordLesson(me,lesson,diskFull)&&writes==1,"failed paid transaction");
 require(me.m_inventory.m_copperBalance==870&&me.m_entityData.specialization==0&&book.ranks==original.ranks&&book.slots==original.slots&&book.reserveSlots==original.reserveSlots&&book.poseMs==150&&book.xp[0]==122.f,"all training and coins restored");
 for(int i=0;i<SkillCount;++i)require(me.m_entityData.skillLevels[i]==levels[i],"derived ability levels");
 BytesIO bytes;
 require(recordLesson(me,lesson,[&]{++writes;write(bytes,book);return true;})&&writes==2,"retry once");
 require(me.m_inventory.m_copperBalance==670&&me.m_entityData.specialization==1,"single fee and school");
 bytes.m_offset=0;Book saved;require(read(bytes,saved)&&saved.ranks[id]==0&&saved.slots[0]==0&&saved.reserveSlots[1]==0,"saved unlearning across sets");
 puts("PASS failed paid lesson restores purse, school, ranks, both sets, practice and legacy levels; retry saves once and charges once.");
}
