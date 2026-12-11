#include "WollayResidents.cpp"
#include <cstdio>
#include <cstdlib>
#include <cwchar>
#include <memory>
using namespace cube;using namespace cube::wollay;namespace g=cube::crownentry;
static void check(bool b,const char*s){if(!b){std::fprintf(stderr,"%s\n",s);std::exit(1);}}
int main(){
    auto w=std::make_unique<World>(nullptr,false);const auto plan=crownPlan(w->m_generationSeed,true);
    Creature p(6),warden(8),guest(9);const int floor=crownGrade(plan,plan.cx,plan.cy);
    auto place=[&](Creature &c,int radial,int along){c.m_entityData.position={Fixed(plan.cx+CrownWallRadius+radial)+.5f,Fixed(plan.cy+along)+.5f,Fixed(floor+2)};
        c.m_entityData.appearance.size={1,1,2};c.m_entityData.hp=22;c.m_entityData.hostilityType=HostilityPlayer;};
    place(warden,5,10);place(p,-7,0);p.m_entityData.level=20;
    auto advice=[&](const wchar_t *words){return std::wcsstr(crownWicketAdvice(*w,warden,p),words)!=nullptr;};
    check(advice(L"Going out"),"unranked traveler inside");place(p,5,0);check(advice(L"level 80"),"roadside admission");
    p.m_entityData.level=80;check(advice(L"between the grilles"),"first visit");
    p.m_gateTraveler.book.day[1]=7;check(advice(L"our stamp"),"unwalked current road");p.m_gateTraveler.book.day[0]=8;
    check(advice(L"south stamp"),"next road around wall");place(guest,-1,0);guest.m_entityData.level=5;
    w->m_creatures[9]=&guest;check(advice(L"narrow wicket"),"blocked cartway takes precedence");w->m_creatures.clear();
    p.m_gateTraveler.book.day[2]=9;check(advice(L"north stamp"),"remaining northern road");
    p.m_gateTraveler.book.day[3]=10;check(advice(L"All four stamps"),"completed book");
    std::puts("PASS: novice exit, entry requirement, first visit, two missing roads, busy lane and finished road book.");
}
