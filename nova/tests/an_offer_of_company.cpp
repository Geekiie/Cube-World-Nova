#include "WollayEcology.cpp"
#include <cstdio>
#include <cstdlib>
using namespace cube;
namespace road=cube::roadstory;
static void need(bool ok,const char *name){if(!ok){std::fprintf(stderr,"Failed: %s\n",name);std::exit(1);}}
int main() {
    auto heap=std::make_unique<World>(nullptr,false);auto &w=*heap;
    w.m_livingGeography=true;w.m_marketTerritories=7;w.m_day=5;w.m_generationSeed=37;
    need(w.m_database.open("company.db"),"open world");
    w.m_regions[0][0]=new Region;auto *zone=new Zone;w.m_regions[0][0]->m_zones[0][0]=zone;zone->m_position={0,0};
    Creature member(100),foe(300),cat(400),healer(10),hunter(11),stranger(12);
    for(auto *p:{&member,&foe,&cat,&healer,&hunter,&stranger}) {
        p->m_entityData.hp=50;p->m_entityData.appearance.size={1,1,2};p->m_entityData.position={Fixed(50),Fixed(50),Fixed(22)};
        p->m_entityData.hostilityType=HostilityPlayer;p->m_legacySeal[0]=static_cast<unsigned char>(p->m_id);
        w.m_creatures[p->m_id]=p;
    }
    member.m_entityData.position[0]+=2;member.m_entityData.hostilityType=HostilityFriendlyNpc;
    foe.m_entityData.hostilityType=HostilityEnemy;cat.m_entityData.hostilityType=HostilityPet;cat.m_entityData.ownerId=hunter.m_id;
    auto &book=road::memory(w);book.outings.emplace_back();auto &o=book.outings.back();
    o.first=member.m_id;o.raised=1;o.size=2;o.state=road::Fighting;
    road::outingAid(w,stranger,foe,58);need(o.aid.empty(),"unrelated foe");
    foe.m_aggro[member.m_id]=1;
    road::outingAid(w,cat,foe,60);road::outingAid(w,healer,member,35);
    road::outingAid(w,stranger,member,50);need(o.aid.size()==2 && o.aid[hunter.m_legacySeal]==10,"keeper and real healing");
    std::list<Creature*> travelers{&stranger,&hunter,&healer};
    auto pick=[&]{return road::rescuer(o,travelers,member.m_entityData.position);};
    need(pick()==&healer,"near spectator cannot take credit");
    healer.m_entityData.position[0]+=60;need(pick()==&hunter,"remaining participant");
    healer.m_entityData.position[0]-=60;
    auto offer=[&]{
        o.recruitPlayer=healer.m_id;o.recruitSeal=healer.m_legacySeal;o.recruitMember=0;o.memberState[0]=road::Offering;o.state=road::Thankful;
        member.m_entityData.questZone[2]=road::tag(road::Rival,road::Offering,true,0);
        std::memcpy(&member.m_entityData.questZone[0],&o.recruitPlayer,8);
    };
    auto answer=[&](Creature &p,int choice){
        Interaction a;a.type=InteractionTalk;a.homeRevision=road::CompanyOffer;a.position={100,0,member.m_entityData.questZone[2]};
        a.unused12a=short(choice);std::memcpy(a.homeOwner,p.m_legacySeal.data(),16);return road::answerCompany(w,p,a);
    };
    offer();need(!answer(stranger,1) && !answer(healer,3),"only the addressee and an offered choice");
    healer.m_legacySeal[1]=7;need(!answer(healer,1),"reused actor id");healer.m_legacySeal[1]=0;
    healer.m_entityData.position[0]+=15;need(!answer(healer,1),"cannot agree from the road");healer.m_entityData.position[0]-=15;
    need(answer(healer,2) && o.recruitMember==-1 && !answer(healer,1),"stay and repeated reply");
    offer();need(answer(healer,1) && o.memberState[0]==road::Walking && !answer(healer,1),"choose to walk once");
    w.m_creatures.clear();
    std::puts("PASS: specific foes, effective healing, a pet's keeper, available rescuers, bystanders, signed invitation, distance, both replies and duplicate messages.");
}
