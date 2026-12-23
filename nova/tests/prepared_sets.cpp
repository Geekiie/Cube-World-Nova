#include "cube/SkillTree.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace cube;
using namespace cube::skill_tree;
void must(bool ok, const char *test) { if (!ok) { puts(test); _Exit(23); } }
int main() {
    Creature player(17); player.m_playerData = new Creature::PlayerData();
    auto &book = *bookOf(player);
    int count=0; const auto *tree=catalog(count); unsigned short learned=0;
    for (int i=0;i<count;++i) if(tree[i].kind==KindActive){learned=tree[i].id;break;}
    must(learned!=0,"active catalog entry"); book.ranks[learned]=1;
    book.slots={learned,0xffff,0,learned}; book.xp[0]=73.25f; book.bossPoints=7;
    book.poseAnimation=0; book.combatMs=6000; player.m_entityData.hp=10;player.m_entityData.currentAbility=AbilityNone;
    must(canChangeSet(player),"rest gate"); book.combatMs=5999;must(!canChangeSet(player),"combat gate");
    book.combatMs=6000;player.m_combo.bufferMs=75;must(!canChangeSet(player),"queued attack gate");player.m_combo.bufferMs=0;
    book.poseAnimation=6;book.poseLength=900;book.poseMs=899;must(!canChangeSet(player),"cast gate");
    book.poseMs=900;must(canChangeSet(player),"finished cast"); player.m_entityData.hp=0;must(!canChangeSet(player),"death gate");
    auto first=book.slots;exchangeSets(book);must(book.secondSet&&book.reservePrepared&&book.slots==first,"first copy");
    book.slots={0xffff,0,learned,0};auto second=book.slots;exchangeSets(book);
    must(!book.secondSet&&book.slots==first&&book.reserveSlots==second,"independent layouts");
    exchangeSets(book);BytesIO bytes;write(bytes,book);bytes.m_offset=0;Book restored;
    must(read(bytes,restored)&&restored.readVersion==5&&restored.slots==second&&restored.reserveSlots==first&&restored.secondSet&&restored.xp[0]==73.25f&&restored.bossPoints==7,"version 5 round trip");
    auto damaged=bytes;damaged.m_offset=0;damaged.m_data[damaged.size()-9]=2;
    must(!read(damaged,restored)&&restored.slots==second,"invalid state rejected intact");
    auto old=bytes;old.m_offset=0;
    old.m_data.erase(old.m_data.begin()+17,old.m_data.begin()+20); // v4 stored a single byte per rank
    int length=old.size()-8,version=4;
    memcpy(&old.m_data[4],&length,4);memcpy(&old.m_data[8],&version,4);
    must(read(old,restored)&&restored.ranks[learned]==1&&restored.secondSet&&restored.reserveSlots==first,"v4 migration");
    old.m_offset=0;old.m_data.resize(old.size()-9);length=old.size()-8;version=3;
    memcpy(&old.m_data[4],&length,4);memcpy(&old.m_data[8],&version,4);
    must(read(old,restored)&&!restored.secondSet&&!restored.reservePrepared&&restored.slots==second&&restored.xp[0]==73.25f,"v3 migration");
    old.m_offset=0;old.m_data.pop_back();--length;memcpy(&old.m_data[4],&length,4);
    must(!read(old,restored),"truncated practice");book.ranks[learned]=0;cleanAbilitySets(book);
    must(book.slots[2]==0&&book.reserveSlots[0]==0&&book.slots[0]==0xffff&&book.reserveSlots[1]==0xffff,"unlearn across sets");
    puts("PASS two independent sets, shared practice, first copy, rest/cast/queue/death gates, v3 migration, v4 migration, v5 persistence, corrupt/truncated trailers, automatic and empty keys, unlearn in both sets");
}
