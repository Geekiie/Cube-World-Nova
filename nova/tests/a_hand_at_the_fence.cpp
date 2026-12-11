#include "WollayEcology.cpp"
#include <cstdio>
#include <cstdlib>
using namespace cube;
namespace work=cube::roadstory;
static void check(bool ok,const char *why){if(!ok){std::fprintf(stderr,"Failed: %s\n",why);std::exit(1);}}
int main() {
    auto heap=std::make_unique<World>(nullptr,false);auto &w=*heap;w.m_day=11;w.m_time=10*3600000;
    w.m_livingGeography=true;w.m_marketTerritories=7;w.m_generationSeed=713;
    check(w.m_database.open("yard.db"),"town database");
    w.m_regions[0][0]=new Region;auto *z=new Zone;w.m_regions[0][0]->m_zones[0][0]=z;z->m_position={0,0};
    const Block grass({65,137,82},BlockGrass);
    for(int x=38;x<172;++x)for(int y=38;y<172;++y)w.setBlock(x,y,20,grass,z);
    constexpr int cx=102,cy=102,start=10;constexpr float radius=25.f,edge=radius-6.f;
    const auto hash=wollay::landHash(unsigned(w.m_generationSeed)^0x63616d70u,cx/64,cy/64);
    const float turn=float((hash>>4)%360u)*.0174533f,ax=std::cos(turn),ay=std::sin(turn);
    auto parts=ecology::wreckage(w,cx,cy,radius,start);
    const auto first=std::find_if(parts.begin(),parts.end(),[](const auto &p){return p.bay==6;});
    check(first!=parts.end(),"middle post exists");
    const int sx=first->x-int(std::lround(1.75f*ax)),sy=first->y-int(std::lround(1.75f*ay));
    Creature hand(10),friendHand(11),mender(12);
    for(auto *p:{&hand,&friendHand,&mender}) {
        p->m_entityData.hp=20;p->m_entityData.hostilityType=HostilityPlayer;p->m_legacySeal[0]=static_cast<unsigned char>(p->m_id);
        p->m_entityData.appearance.size={1,1,2};p->m_entityData.position={Fixed(sx)+.5f,Fixed(sy)+.5f,Fixed(22)};
        w.m_creatures[p->m_id]=p;
    }
    mender.m_entityData.hostilityType=HostilityFriendlyNpc;mender.m_entityData.questZone={0,0,work::tag(work::Carpenter,work::Working,true,0)};
    auto *way=new work::CarpenterWay(cx,cy,ax,ay,edge,start);mender.m_behavior=way;ServerUpdates out;
    auto offer=[&](Creature &p){
        Interaction a;a.type=InteractionTalk;a.homeRevision=work::BraceOffer;a.position={12,0,0};
        std::memcpy(a.homeOwner,p.m_legacySeal.data(),16);work::offerBrace(w,p,a,out);return out.scarPassages.back().move;
    };
    check(offer(hand)==work::TakingPost && offer(friendHand)==work::OccupiedPost,"two helpers, one post");
    hand.m_entityData.position[0]+=30;way->tend(w,mender,350,out);
    check(out.scarPassages.back().move==work::LeftPost && !raids::fence(w,cx,cy)->posts,"walking away releases work");
    check(offer(friendHand)==work::TakingPost && offer(friendHand)==work::AlreadyHelping,"new helper takes over");
    for(int i=0;i<5;++i)way->tend(w,mender,350,out);
    check(!raids::fence(w,cx,cy)->posts && out.sounds.size()==1,"first mallet beat");
    way->tend(w,mender,350,out);const unsigned mask=raids::fence(w,cx,cy)->posts;
    check(mask && !(mask&(mask-1)) && out.sounds.size()==2 && out.scarPassages.back().move==work::SetPost,"one completed section, two blows");
    int actual=0;for(const auto &p:parts)if(p.bay>=0 && (mask&(1u<<p.bay)) &&
        w.getBlock(p.x,p.y,p.z,z).color==p.block.color)++actual;
    check(actual==2,"both timbers physically set ahead of day three");
    int bay=0;while(!(mask&(1u<<bay)))++bay;
    w.m_raidRecords.reset();check(raids::fence(w,cx,cy)->posts==mask && !raids::brace(w,cx,cy,start,bay),"cold fence and repeated fastening");
    w.m_day=15;check(offer(friendHand)==work::NoPost,"finished posts are left in place");
    w.m_creatures.clear();
    std::puts("PASS: signed carpenter choice, physical worksite, interrupted visit, competing helpers, two mallet beats, real early timbers, cold fence record, duplicate and finished posts.");
}
