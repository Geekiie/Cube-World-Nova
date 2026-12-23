#include "cube/SkillTreeWorld.h"
#include "cube/SessionClock.h"
#include <cstdio>
#include <cstdlib>
#include <set>
using namespace cube;
using namespace cube::skill_tree;

static void check(bool ok, const char *what, int id=0) {
    if (!ok) { std::fprintf(stderr,"FAIL %s (%d)\n",what,id); std::exit(1); }
}

int main() {
    Creature player(17);
    player.m_playerData=new Creature::PlayerData();
    auto &e=player.m_entityData;
    e.hostilityType=HostilityPlayer;
    auto &book=*bookOf(player);
    book.bossPoints=60; book.missionPoints=18; book.keeperPoints=50;
    for (int level : {1,2,3,4,5,10,19,20,21,38,100,60000}) {
        e.level=level;
        check(classEarned(player)==2*(level-1),"two points per level",level);
    }
    e.level=20;
    for (float &xp:book.xp) xp=1.e8f;
    int count=0, trees=0, ultimates=0;
    const auto *all=catalog(count);
    std::set<int> learned;
    for (int cls : {ClassWarrior,ClassRanger,ClassMage,ClassRogue,ClassRunekeeper}) {
        e.classType=cls;
        for (int tree=TreeClass;tree<TreeCount;++tree) {
            if (general(tree) && cls!=ClassWarrior) continue;
            const int spec=specOfTree(tree);
            if (spec>=specCount(cls)) continue;
            e.specialization=spec<0?0:spec;
            Ranks ranks{};
            const Node *first=nullptr;
            std::set<int> positions;
            ++trees;
            for (int row=0;row<tierRows(tree);++row) {
                auto buy=[&](const Node &n) {
                    check(blocked(player,ranks,n)==Open,"unreachable node",n.id);
                    ++ranks[n.id];
                };
                while (treeSpent(ranks,tree,cls,e.specialization,row)<tierNeed(tree,row)) {
                    check(first!=nullptr,"missing root",tree);
                    buy(*first);
                }
                for (int i=0;i<count;++i) {
                    const Node &n=all[i];
                    if (n.tree!=tree || n.row!=row || !belongs(n,cls,e.specialization)) continue;
                    check(learned.insert(n.id).second,"duplicate id",n.id);
                    check(positions.insert(100*row+n.col).second,"overlapping node",n.id);
                    if (!first) first=&n;
                    if (row==UltimateRow) {
                        e.level=19;
                        check(blocked(player,ranks,n)==NeedsLevel,"early ultimate",n.id);
                        e.level=20; ++ultimates;
                    }
                    for (int k=0;k<n.ranks;++k) buy(n);
                    check(blocked(player,ranks,n)==Open,"hard rank cap",n.id);
                    const float a=strength(n,n.ranks), b=strength(n,n.ranks+1), c=strength(n,n.ranks+2);
                    check(a==n.ranks && c>b && b>a && c-b<b-a && b-a<1.f,"diminishing returns",n.id);
                }
            }
            check(first!=nullptr,"empty tree",tree);
        }
    }
    check(int(learned.size())==count && trees==23 && ultimates==17,"full catalog",count);
    e.classType=ClassRanger; e.specialization=0;
    book.present=true; book.ranks[667]=39; book.ranks[40]=2;
    afterLoad(player);
    check(book.notice && book.ranks[667]==0 && book.ranks[40]==2 && classEarned(player)==38,"free class reset");
    book.ranks[667]=38; afterLoad(player);
    check(book.ranks[667]==38,"retain paid ranks");
    e.level=200;
    book.ranks[667]=300;
    book.touch(); refresh(player);
    check(book.knowsTechnique[TkVolley] && book.tech[AbCooldown][TkVolley]>0.f,"active rank recovery");
    BytesIO data; write(data,book); data.m_offset=0; Book restored;
    check(read(data,restored) && restored.ranks[667]==300,"wide rank save");
    CastRay ray{V3x(Fixed(0),Fixed(0),Fixed(3)),V3f(.8f,0.f,-.6f),60.f};
    auto water=[](V3x p){return p[2].raw<0;};
    V3x at;
    check(volleySurface(ray,ray.origin,16.f,water,at) && float(at[0])>=4.f && float(at[0])<4.2f,"river surface");
    check(!volleySurface(ray,ray.origin,3.f,water,at),"water beyond reach");
    ray.clear=2.f;
    check(!volleySurface(ray,ray.origin,16.f,water,at),"water behind wall");
    using namespace std::chrono;
    for (long long start : {2147483640LL,4294967290LL,5184000000LL}) {
        const auto origin=session_clock::Clock::time_point{}+milliseconds(start);
        check(session_clock::elapsed(origin,origin+milliseconds(37))==37,"uptime crossing");
        check(session_clock::elapsed(origin,origin+hours(24*60))==5184000000ULL,"long session");
    }
    std::printf("PASS %d nodes in %d trees, %d ultimates, fixed earnings, soft caps, saves, Volley, uptime\n",count,trees,ultimates);
}
