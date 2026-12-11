#include "cube/LivingLegacy.h"
#include <cassert>
#include <cstdio>
#include <cstring>

namespace cube {
class World { public: static constexpr int MillisecondsPerHour=3600000; };
namespace legacy {
#include "life_methods.inc"
} }
using namespace cube::legacy;

int main() {
#ifdef HAS_NOTEBOOK_REPORT
    assert(notebookPages(0)==-1);
    assert(notebookPages(notebookReport(0))==0);
    assert(notebookPages(notebookReport(65536))==65536);
    assert(notebookPages(notebookReport(100000))==100000);
    assert(notebookPages(notebookReport(static_cast<std::size_t>(-1)))==100000);
    assert(notebookPages(NotebookTag|100001)==-1);
    assert(notebookPages(NotebookTag^0x00020000u)==-1);
#endif
    const int h=cube::World::MillisecondsPerHour;
    Life guide,patient,heir; guide.owner[0]=1; patient.owner[0]=2; heir.owner[0]=3;
    assert(!lastStand(guide,patient) && !rescue(patient));
    guide.phase=Vowed; patient.phase=Vowed;
    wound(patient,5,10*h); assert(patient.phase==Wounded && !expired(patient,5,13*h-1));
    assert(expired(patient,5,13*h)); assert(rescue(patient) && !rescue(patient));
    wound(patient,5,19*h);
    assert(!expired(patient,6,6*h) && expired(patient,6,7*h));
    guide.x=271; guide.y=525;
    assert(lastStand(guide,patient) && guide.phase==Dead && patient.phase==Vowed);
    assert((guide.memories&LastStand) && (patient.memories&Rescued));
    assert(!lastStand(guide,patient));
    assert(inherit(heir,guide,0) && !inherit(heir,guide,0) && heir.ancestor==1);
    Life mentor; mentor.phase=Retired; mentor.owner[0]=4; mentor.x=610; mentor.y=198;
    assert(!inherit(mentor,mentor,3)); Life student; student.owner[0]=5;
    assert(inherit(student,mentor,3) && (student.memories&Mentored) && student.phase==Regular);
    std::vector<Life> rows{guide,patient,heir,mentor,student};
    Header head; head.count=int(rows.size());
    std::vector<unsigned char> bytes(sizeof(head)+sizeof(Life)*rows.size());
    std::memcpy(bytes.data(),&head,sizeof(head)); std::memcpy(bytes.data()+sizeof(head),rows.data(),sizeof(Life)*rows.size());
    Book world; assert(decode(world,bytes.data(),int(bytes.size())));
    assert(world.sites.at({1,2})[0]==0 && world.sites.at({2,0})[0]==3);
    assert(!inherit(world.lives[2],world.lives[0],0) && world.lives[4].ancestor==4);
    assert(!decode(world,bytes.data(),int(bytes.size()-1)));
    auto corrupt=bytes; corrupt[0]^=1; assert(!decode(world,corrupt.data(),int(corrupt.size())));
    assert(world.journals.size()==rows.size() && world.journals[0].companion==-1);
    auto modern=bytes;
    rows[3].race=185;
    std::memcpy(modern.data()+sizeof(head),rows.data(),sizeof(Life)*rows.size());
    assert(decode(world,modern.data(),int(modern.size())) && world.lives[3].race==185);
    std::vector<Journal> pages(rows.size());
    pages[3].day=19;pages[3].companion=35;pages[3].profession=2;pages[3].notebooks=38;
    modern.resize(bytes.size()+sizeof(Journal)*pages.size());
    std::memcpy(modern.data()+bytes.size(),pages.data(),sizeof(Journal)*pages.size());
    assert(decode(world,modern.data(),int(modern.size())) && world.journals[3].companion==35 && world.journals[3].day==19);
    assert(!decode(world,modern.data(),int(modern.size())-1));
    rows[3].owner=rows[4].owner;
    std::memcpy(bytes.data()+sizeof(head),rows.data(),sizeof(Life)*rows.size());
    assert(!decode(world,bytes.data(),int(bytes.size())));
    assert(world.lives[3].owner!=world.lives[4].owner);
#ifdef HAS_REGIONAL_LOSS
    world.lives[0].level=1;
    world.journals[0].day=5;
    assert(regionalLoss(world,5,272,528)==&world.lives[0]);
    assert(!regionalLoss(world,4,272,528) && !regionalLoss(world,8,272,528));
    assert(!regionalLoss(world,5,4096,528) && regionalLoss(world,37,272,528)==&world.lives[0]);
    world.lives[0].memories=0;
#ifdef HAS_LOCAL_VIGIL
    assert(regionalLoss(world,5,272,528)==&world.lives[0]);
    assert(regionalLoss(world,5,271+LocalVigilReach,525)==&world.lives[0]);
    assert(!regionalLoss(world,5,272+LocalVigilReach,525));
#else
    assert(!regionalLoss(world,5,272,528));
#endif
    world.lives[0].level=20;
    assert(regionalLoss(world,5,272,528)==&world.lives[0]);
    world.lives[0].phase=Vowed;
    assert(!regionalLoss(world,5,272,528));
#endif
    std::puts("Legacy: regular isolation, wound deadlines, rescue, last stand, mentor, one inheritance and saved memorial sites passed");
}
