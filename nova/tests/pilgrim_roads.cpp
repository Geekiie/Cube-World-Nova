#include "cube/WollayPilgrims.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <cstring>
using namespace cube::wollay;
template<class P> auto projectedPort(const P &p,int) -> decltype(pilgrimSurveyLimits(p,0,0),bool()) {return true;}
template<class P> bool projectedPort(const P &,long) {return false;}
template<class Memory> auto routeDeliveries(int) -> decltype(Memory{}.routeSince,void()) {
    // At the first live R25 return, those two scheduled calls had happened while
    // Lena was between ports. The safe-road shipment was dated to road minute 882.
    Memory old;
    old.firstWreck=720;old.safe=1;old.news=Safe;old.cleared=882;
    old.town[0].deeds=Safe|Distant;old.town[1].deeds=Distant;
    dateOldRoad(old,1054);
    assert(carryUnseenNews(old,1054,false,false,false));
    assert(old.lastRouteStop==11 && old.stock==8 && (old.town[1].deeds&Safe));
    assert(old.deedDate[1][2]==990 && old.deedDate[1][1]==1054);
    old.stock-=2;
    assert(!carryUnseenNews(old,1055,false,false,false) && old.stock==6);
    Memory cold;std::memcpy(&cold,&old,sizeof(cold));
    assert(validRoadMemory(cold));
    cold.rescued=1;cold.news|=Rescue;cold.rescuedAt=1070;
    assert(carryUnseenNews(cold,1082,true,false,true));
    assert(cold.lastRouteStop==11 && !(cold.town[0].deeds&Rescue));
    assert(moorTrader(cold,roadLeg(1082,GlassTrader),1082));
    assert(cold.lastRouteStop==12 && cold.stock==8 && cold.deedDate[0][0]==1082);
    assert(advanceRoadMemory(cold,1082) && cold.town[0].due==1090);
    assert(carryUnseenNews(cold,1197,false,false,false));
    assert(cold.deedDate[1][0]==1170);
    assert(advanceRoadMemory(cold,1197));
    assert(cold.town[0].stage==3 && cold.town[1].stage==2 && cold.town[1].due==1203);
    // The letter cannot describe a rescue from a later day.
    Memory fresh;fresh.routeSince=720;fresh.firstWreck=720;fresh.rescued=1;fresh.news=Rescue;fresh.rescuedAt=1000;
    assert(carryUnseenNews(fresh,1040,false,false,false));
    assert(!(fresh.town[0].deeds&Rescue) && !(fresh.town[1].deeds&Rescue));
    assert(carryUnseenNews(fresh,1085,true,false,false));
    assert(!carryUnseenNews(fresh,1130,false,false,false));
    assert(!(fresh.town[0].deeds&Rescue));
    assert(moorTrader(fresh,roadLeg(1171,GlassTrader),1171));assert(fresh.town[1].deeds&Rescue);
    assert(!moorTrader(fresh,roadLeg(1174,GlassTrader),1174));
    fresh.deedDate[0][0]=-2;assert(!validRoadMemory(fresh));
}
template<class Memory> void routeDeliveries(long) {}
static void checkConstruction(const RoadMemory &m,int stage,int64_t minute) {
#if __has_include("cube/PilgrimBuildings.h")
    constexpr int west=PortWest,east=PortEast,front=PortFront,back=PortBack,top=27,sites=2;
    auto voxel=[](int view,int x,int y,int h,int site){return portVoxel(view,false,x,y,h,site!=0);};
#else
    constexpr int west=-24,east=24,front=-15,back=15,top=13,sites=1;
    auto voxel=[](int view,int x,int y,int h,int){return portVoxel(view,false,x,y,h);};
#endif
    int views[5]={stage,0,0,0,stage+1};
    for(int phase=1;phase<=3;++phase) {
        const auto stamp=minute+(constructionMinutes(stage)*(phase-1)+2)/3;
        views[phase]=portView(m,0,stamp);
        assert((views[phase]>>6)==phase);
    }
    for(int site=0;site<sites;++site) {
        int finished[5]{},before=0,after=0;
        for(int x=west;x<=east;++x)for(int y=front;y<=back;++y)for(int h=1;h<=top;++h) {
            const auto old=voxel(views[0],x,y,h,site),next=voxel(views[4],x,y,h,site);
            before+=old!=BuildMat::Air;
            after+=next!=BuildMat::Air;
            if(next==BuildMat::Air || next==old)continue;
            for(int state=1;state<=4;++state)
                finished[state]+=voxel(views[state],x,y,h,site)==next;
        }
        // A stall replaces the temporary tent over its counter. Count the blocks
        // matching the finished building as well as the size of the whole ward.
        for(int state=1;state<=4;++state)assert(finished[state]>finished[state-1]);
        assert(after>before);
    }
}
#if __has_include("cube/PilgrimStroke.h")
static void checkBuilderJoints() {
    for(int site:{0,1})for(int stage=0;stage<5;++stage)for(int phase=1;phase<=3;++phase) {
        const int view=stage|8|(phase<<6);
        const auto &work=buildingStation(stage,phase,site!=0);
        assert(work.height>=1 && work.height<=3);
        assert(magnitude(work.feet.u-work.face.u)+magnitude(work.feet.v-work.face.v)==1);
        assert(work.material!=BuildMat::Air);
        assert(portVoxel(view,false,work.face.u,work.face.v,work.height,site!=0)==work.material);
        assert(completedPortVoxel(stage,false,work.face.u,work.face.v,work.height,site!=0)!=work.material);
        for(int h=1;h<=4;++h)assert(portVoxel(view,false,work.feet.u,work.feet.v,h,site!=0)==BuildMat::Air);
    }
    assert(workPose(0)==RestingHand);
    for(unsigned second:{0u,1540u,3080u}) {
        assert(workPose(BuilderCue|strokeAt(second))==RaiseTool);
        assert(strokeAt(second+600)==StrikeJoint);
        assert(strokeAt(second+990)==WithdrawTool);
        assert(strokeAt(second+1400)==RestingHand);
    }
}
#endif
#if __has_include("cube/PilgrimYardWalk.h")
static void checkBuilderWalks() {
    for(int site:{0,1})for(bool marsh:{false,true}) {
        const auto rest=builderWorkplace(0,0,site!=0);
        WardPoint last=rest;
        for(int stage=0;stage<5;++stage)for(int phase=1;phase<=3;++phase) {
            const int view=handworkView(stage|8|(phase<<6),0);
            const auto dest=buildingStation(stage,phase,site!=0).feet;
            auto floor=[&](int x,int y,int h){return !h || portVoxel(view,marsh,x,y,h,site!=0)!=BuildMat::Air;};
            auto follow=[&](WardPoint from,WardPoint to){
                const auto route=yardWalk({from.u,from.v,0},to,floor);
                assert(!route.empty() || (from.u==to.u && from.v==to.v));
                for(auto cell:route) {
                    assert(magnitude(from.u-cell.u)+magnitude(from.v-cell.v)==1 && !cell.h);
                    for(int h=1;h<=3;++h)assert(!floor(cell.u,cell.v,h));
                    from={cell.u,cell.v};
                }
                assert(from.u==to.u && from.v==to.v);
            };
            follow(last,dest);follow(dest,rest);last=dest;
        }
    }
    // The old third shift left a worker on a roof. A safe fall into a lane
    // is possible. A ground worker facing the same wall must go around it.
    auto shed=[](int x,int y,int h){return h==0 || (x>=1 && x<=4 && y>=1 && y<=4 && h<=5);};
    const auto down=yardWalk({2,2,5},{7,2},shed);assert(!down.empty() && down.back().h==0);
    const auto around=yardWalk({0,2,0},{7,2},shed);assert(!around.empty());
    for(auto cell:around)assert(!cell.h && !shed(cell.u,cell.v,1));
}
#endif

#ifdef NOVA_COUNCIL_BUILDERS
static void checkCourtWorks() {
    using namespace cube;
    assert(yard::localCraft(0,Swamp)==yard::Reedwork && yard::localCraft(0,Native)==yard::SplitOak);
    assert(yard::localCraft(1,Savanna)==yard::IronCramp && yard::localCraft(1,Mushroom)==yard::FiredGlass);
    assert(yard::rawSupply(yard::Reedwork,ItemCategoryMaterial,MaterialItemFiber,ItemMaterialLinen,0));
    assert(!yard::rawSupply(yard::Reedwork,ItemCategoryMaterial,MaterialItemFiber,ItemMaterialLinen,CargoMark|Drawing));
    assert(!yard::rawSupply(yard::IronCramp,ItemCategoryMaterial,MaterialItemNugget,ItemMaterialSilver,0));
    RoadMemoryV3 old;
    old.routeSince=43;old.town[0].deeds=Rescue;old.town[0].due=104;
    RoadMemory migrated;static_cast<RoadMemoryV3&>(migrated)=old;
    const auto plan=crownPlan(6618,true);
    openCourtWorks(migrated,plan,6618,100);
    assert(!advanceRoadMemory(migrated,103) && migrated.town[0].due==104);
    assert(advanceRoadMemory(migrated,104) && !migrated.works[0].finished && migrated.lastBuild[0]==104);
    RoadMemory early=migrated; early.town[1].deeds=Rescue; early.deedDate[1][0]=72;
    assert(advanceRoadMemory(early,109) && early.lastBuild[1]==80 && !early.works[1].finished);
    RoadMemory m;openCourtWorks(m,plan,6618,200);
    m.works[0].craft=yard::Reedwork;m.firstWreck=201;
    assert(pledgeCourtMaterial(m,0,203) && !pledgeCourtMaterial(m,0,204));
    grantRoadDeed(m,0,Rescue,205);
    assert(advanceRoadMemory(m,205) && m.town[0].due==215);
    assert(constructionPhase(m.town[0],205,m.works[0].duration)==1);
    assert(pledgeCourtMaterial(m,0,206) && !pledgeCourtMaterial(m,0,207));
    assert(advanceRoadMemory(m,215) && m.works[0].finished==(yard::Eaves|yard::WatchRail|yard::Pattern));
    auto view=portView(m,0,216);
    assert(portVoxel(view,true,-11,-4,6)==BuildMat::Gold && portVoxel(view,true,-17,-6,3)==BuildMat::Plank);
    for(int i=-2;i<=2;++i)for(int z=1;z<=5;++z)assert(portVoxel(view,true,-11+i,-3,z)==BuildMat::Air);
    m.cleared=217;m.safe=1;m.rival=Rescued;
    assert(advanceRoadMemory(m,217) && m.alliedSince==217);
    grantRoadDeed(m,0,Distant,224);
    assert(advanceRoadMemory(m,224) && m.works[0].paid==Distant && m.works[0].duration==7);
    assert(m.works[0].pending==(yard::Eaves|yard::PublicScale|yard::Pattern|yard::FirstAid));
    assert(advanceRoadMemory(m,231) && validRoadMemory(m));
    view=portView(m,0,231);
    assert(portVoxel(view,true,-19,2,3)==BuildMat::Gold && portVoxel(view,true,-19,7,4)==BuildMat::Canvas);
    RoadMemory cold;std::memcpy(&cold,&m,sizeof(m));assert(validRoadMemory(cold));
    assert(cold.works[0].paid==Distant && !cold.works[1].finished);
    // Funding cannot be spent again on the next project, and a future gift cannot discount older work.
    grantRoadDeed(cold,0,Safe,235);cold.works[0].gifts[2]=240;
    assert(advanceRoadMemory(cold,242) && cold.works[0].pending==(yard::Eaves|yard::FirstAid));
    assert(cold.works[0].duration==15);
    auto bad=cold;bad.works[0].duration=51;assert(!validRoadMemory(bad));
    bad=cold;bad.works[1].gifts[2]=-2;assert(!validRoadMemory(bad));
    bad=cold;bad.town[0].stage=4;bad.town[0].due=250;assert(!pledgeCourtMaterial(bad,0,243));
}
#endif

int main()
{
#ifdef NOVA_COUNCIL_BAKEHOUSE
    for(bool east:{false,true}) {
        for(int stage=1;stage<=5;++stage) {
            const auto block=[&](int x,int y,int h) {return portVoxel(stage,false,x,y,h,east);};
            for(int h=bakehouseRim-1;h<=bakehouseRim;++h) {
                for(int dx=-1;dx<=1;++dx) for(int dy=-1;dy<=1;++dy)
                    assert(block(bakehouseFlue.u+dx,bakehouseFlue.v+dy,h)==
                           (dx==0 && dy==0?BuildMat::Air:BuildMat::Stone));
            }
            for(int h=1;h<=4;++h)assert(block(bakehouseFlue.u,bakehouseFlue.v-2,h)==BuildMat::Air);
            assert(block(bakehouseFlue.u,bakehouseFlue.v-1,2)==BuildMat::Ember);
        }
        assert(portVoxel(0,false,-13,-10,3,east)==BuildMat::Iron);
        assert(portVoxel(0,false,-12,-11,1,east)==BuildMat::Ember);
        for(int h=2;h<=4;++h)assert(portVoxel(0,false,-12,-11,h,east)==BuildMat::Air);
        for(int h=0;h<24;++h)assert(bakehouseHeat(h)==(h==4 || h==5 || h==6 || h==13));
    }
#endif
#ifdef NOVA_WAGON_SUPPER
    {
        WagonService una;
        una.greet(37);assert(una.customer==37 && una.wait(5000,true));
        una.greet(52);assert(una.customer==37 && una.wait(10999,true));
        assert(!una.wait(1,true) && !una.customer);
        una.greet(52);assert(!una.customer);
        assert(!una.wait(22000,false));una.greet(52);
        assert(una.customer==52 && !una.wait(50,false) && !una.customer);
        for(bool safe:{false,true}) for(bool inn:{false,true}) {
            const std::wstring fare=wagonFare(inn,true,safe);
            assert(fare.find(L"one raw mushroom")!=std::wstring::npos);
            assert(fare.find(L"ask me")!=std::wstring::npos);
            assert((fare.find(L"tonic")!=std::wstring::npos)==(!inn && safe));
            const std::wstring empty=wagonFare(inn,false,safe);
            assert(empty.find(L"next stop")!=std::wstring::npos && empty.find(L"mushroom")==std::wstring::npos);
        }
    }
#endif
#if defined(NOVA_PILGRIM_RIVAL_FATES)
    static_assert(Seeking==0 && Corrupted==1 && Rescued==2 && Recruited==3 && RecruitedAfterFall==4);
    for(int fate:{Seeking,Corrupted,Rescued,Recruited,RecruitedAfterFall}) {
        RoadMemory warm;warm.rival=fate;
        warm.recruiterSeal[11]=231;
        const int next=acceptRivalSupper(fate);
        warm.rival=next;
        RoadMemory cold;std::memcpy(&cold,&warm,sizeof(cold));
        assert(validRoadMemory(cold) && cold.recruiterSeal==warm.recruiterSeal);
        assert(cold.rival==next && acceptRivalSupper(next)==next);
        assert(eddaFell(next)==(fate==Corrupted || fate==RecruitedAfterFall));
        assert(pellJoined(next)==(fate!=Seeking));
    }
    RoadMemory incompatible;incompatible.rival=RecruitedAfterFall+1;assert(!validRoadMemory(incompatible));
#endif
#if __has_include("cube/PilgrimFreight.h")
    std::set<std::string> parcelArt;
    auto localCrown=crownPlan(6618,true);
    for(int origin:{0,1})for(int kind=Glass;kind<=Seal;++kind) {
        const int stamp=stampedCargo(localCrown,origin,Goods(kind));
        const auto &parcel=roadParcels[kind-1];
        assert(signedRoadParcel(cube::ItemCategoryMaterial,parcel.item,stamp)==&parcel);
        assert(!signedRoadParcel(cube::ItemCategoryMaterial,parcel.item,0));
        assert(!signedRoadParcel(cube::ItemCategoryWeapon,parcel.item,stamp));
        assert(!signedRoadParcel(cube::ItemCategoryMaterial,roadParcels[kind%4].item,stamp));
        assert(parcel.label[origin][0] && parcel.art[origin][0]);
        parcelArt.emplace(parcel.art[origin]);
    }
    assert(parcelArt.size()==7);
#endif
#if __has_include("cube/PilgrimAccord.h")
    unsigned marks=0;
    for(int site:{0,1}) {
        for(int kind=Glass;kind<=Seal;++kind) {
            const unsigned receipt=courierMark(site,kind);
            assert(receipt && !(marks&receipt));marks|=receipt;
        }
        const unsigned witness=courierMark(site,Seal,true);
        assert(witness && !(marks&witness));marks|=witness;
    }
    assert(marks==CourierMask && !courierMark(-1,Glass) && !courierMark(0,Seal+1));
    assert(!courierMark(0,Glass,true) && std::wstring(gateWords(courierMark(1,Glass),0)).find(L"quarry crates")!=std::wstring::npos);
    RoadMemory established;
    established.town[0].stage=established.town[1].stage=5;
    for(int site:{0,1})assert(exportGoods(established,site)==Drawing && sendsWitnessCopy(established,site));
    assert(std::wstring(gateWords(0,3)).find(L"Both courts have signed")!=std::wstring::npos);
    assert(std::wstring(gateWords(courierMark(0,Seal)|courierMark(1,Seal),3)).find(L"both seals")!=std::wstring::npos);
    assert(std::wstring(gateWords(courierMark(1,Seal,true),3)).find(L"witness mark")!=std::wstring::npos);
    assert(std::wstring(accordWords(0))!=accordWords(1));
#endif
#if __has_include("cube/PilgrimMasonry.h")
    for(int site:{0,1})for(int stage=0;stage<5;++stage) {
        unsigned progress=0;
        for(int phase=1;phase<=3;++phase) {
            const auto &course=masonryCourse(site,stage,phase);
            assert(course.count>=1 && course.count<=3);
            const int view=stage|8|(phase<<6);
            for(int i=0;i<course.count;++i) {
                const auto &b=course.blocks[i];
                const auto &station=buildingStation(stage,phase,site!=0);
                assert(magnitude(b.u-station.feet.u)<=2 && magnitude(b.v-station.feet.v)<=2 && b.h>=1 && b.h<=3);
                const auto oldWork=progress;
                for(bool wet:{false,true}) {
                    assert(portVoxel(handworkView(view,progress),wet,b.u,b.v,b.h,site!=0)==completedPortVoxel(stage,wet,b.u,b.v,b.h,site!=0));
                }
                progress+=1u<<masonryShift(stage,phase);
                for(bool wet:{false,true}) {
                    const auto settled=portVoxel(handworkView(view,progress),wet,b.u,b.v,b.h,site!=0);
                    assert(settled==completedPortVoxel(stage+1,wet,b.u,b.v,b.h,site!=0));
                    assert(settled!=portVoxel(handworkView(view,oldWork),wet,b.u,b.v,b.h,site!=0));
                    if(phase<3)assert(settled==portVoxel(handworkView(stage|8|((phase+1)<<6),0),wet,b.u,b.v,b.h,site!=0));
                }
            }
        }
        assert((progress>>30)==0 && handworkView(stage+1,progress)==stage+1);
    }
#endif
#if __has_include("cube/PilgrimStroke.h")
    checkBuilderJoints();
#if __has_include("cube/PilgrimYardWalk.h")
    checkBuilderWalks();
#endif
#endif
    for (int seed: {1,34,73,9786}) {
        auto p=crownPlan(seed);
        auto a=townPos(p,0,0,0),b=townPos(p,1,0,0);
        assert(magnitude(a.u-b.u)+magnitude(a.v-b.v)==1024);
        for(int i:{0,1}) {
            auto o=townPos(p,i,0,0);
            for(int x:{-25,25}) for(int y:{-16,16}) {
                auto q=townPos(p,i,x,y);
                assert(q.u/256==o.u/256 && q.v/256==o.v/256);
                assert(crownGrade(p,o.u,o.v)==crownGrade(p,q.u,q.v));
            }
        }
        RoadMemory m;
        assert(validRoadMemory(m) && !advanceRoadMemory(m,42));
        m.town[0].deeds=Rescue; m.town[1].deeds=Rescue; m.rescued=1; m.news=Rescue;
        int64_t minute=50;
        for(int stage=0;stage<5;++stage) {
            if(stage==1 || stage==3 || stage==4) {
                for(int i:{0,1}) {
                    auto exportKind=exportGoods(m,1-i);
                    assert(exportKind==(stage==1?Glass:stage==3?Drawing:Seal));
                    assert(stampedCargo(p,i,exportKind)!=stampedCargo(p,1-i,exportKind));
                    assert(!receiveGoods(m,i,i,exportKind,minute));
                    assert(receiveGoods(m,i,1-i,exportKind,minute));
                    assert(!receiveGoods(m,i,1-i,exportKind,minute));
                }
            }
            if(stage==2) {
                assert(receiveGoods(m,0,0,Freight,minute));
                assert(!receiveGoods(m,1,0,Freight,minute));
                assert(moorTrader(m,roadLeg(90,GlassTrader)));
            }
            assert(advanceRoadMemory(m,minute));
            auto due=m.town[0].due;
            assert(due==minute+8+stage*3 && (portView(m,0,minute)&8));
            // A late client reconstructs the same framing from the serializable marker alone.
            if(seed==1)checkConstruction(m,stage,minute);
            for (int state=1;state<=3;++state) {
                auto work=builderWorkplace(stage,state);
                for(int h=1;h<=3;++h) {
                    assert(portVoxel(stage|8|(state<<6),false,work.u,work.v,h)==BuildMat::Air);
#if __has_include("cube/PilgrimStroke.h")
                    const auto eastWork=builderWorkplace(stage,state,true);
                    assert(portVoxel(stage|8|(state<<6),false,eastWork.u,eastWork.v,h,true)==BuildMat::Air);
#elif __has_include("cube/PilgrimBuildings.h")
                    assert(portVoxel(stage|8|(state<<6),false,work.u,work.v,h,true)==BuildMat::Air);
#endif
                }
            }
            RoadMemory restarted; std::memcpy(&restarted,&m,sizeof(m)); m=restarted;
            assert(validRoadMemory(m) && !advanceRoadMemory(m,due-1));
            minute=due; assert(advanceRoadMemory(m,minute));
            assert(m.town[0].stage==stage+1 && m.town[1].stage==stage+1);
        }
        assert(portVoxel(1,false,-11,-3,1)==BuildMat::Air);
        assert(portVoxel(8,false,-17,-11,1)==BuildMat::Beam);
        for (int role:{RivalBlade,RivalMedic}) {
            bool inside=false,exited=false;
            for (int t=101;t<=281;++t) { // One complete trip beginning at the west council.
                auto location=rivalRoute(t,role),prior=rivalRoute(t-1,role);
                assert(magnitude(location.u-prior.u)+magnitude(location.v-prior.v)<=24);
                if (int width=culvertWidth(location.v)) {
                    assert(magnitude(location.u-522)<width);
                    auto pt=crownWorld(p,siteU(p,0)+location.u,location.v);
                    auto start=crownWorld(p,siteU(p,0)+522,18);
                    assert(magnitude(crownGrade(p,pt.u,pt.v)-crownGrade(p,start.u,start.v))<=1);
                }
                if(culvertDepth(location.v)==4) inside=true;
                if(inside && location.u>600) exited=true;
            }
            assert(inside && exited);
        }
        m.firstWreck=minute; assert(!advanceRoadMemory(m,minute+1439));
        assert(advanceRoadMemory(m,minute+1440) && m.rival==Corrupted);
        m.rival=Recruited; assert(!advanceRoadMemory(m,minute+3000));
    }
#if __has_include("cube/PilgrimBuildings.h")
    // Seed 2015's native generation seed is 6618. Exercise the actual cut that
    // dropped Lena into the Glass Reach yard and the three rotated historic plans.
    for (auto plan:{crownPlan(6618,true),crownPlan(1),crownPlan(34),crownPlan(73),crownPlan(9786)}) {
        for(int site:{0,1}) {
            auto origin=townPos(plan,site,0,0);
            for(int x:{PortWest,PortEast})for(int y:{PortFront,PortBack}) {
                auto edge=townPos(plan,site,x,y);
                assert(edge.u/256==origin.u/256 && edge.v/256==origin.v/256);
                assert(pilgrimFloor(plan,edge.u,edge.v)==crownGrade(plan,origin.u,origin.v));
                assert(pilgrimYard(plan,edge.u,edge.v));
            }
            for (int stage=0;stage<=5;++stage) {
                for(int y=-17;y<=-4;++y)for(int h=1;h<=4;++h)
                    assert(portVoxel(stage,false,0,y,h,site!=0)==BuildMat::Air);
            }
            float previous=0;
            for(int i=0;i<=148;++i) {
                auto q=townPos(plan,site,-24,PortBack+i);
                int distance=pilgrimEdge(plan,crownLocal(plan,q.u,q.v));
                float grade=pilgrimApproach(plan,q.u,q.v,distance,130.f);
                if(i>0) {
                    const float step=std::abs(grade-previous);
                    if(projectedPort(plan,0) || plan.span==CrownApproach)assert(step<=1.26f);
                    else assert(step<=2.26f); // Frozen 182's measured historic-grid step; 195 removes it.
                }
                if(!i)assert(grade==crownGrade(plan,origin.u,origin.v));
                previous=grade;
            }
            assert(completedPortVoxel(0,false,-11,3,7,site!=0)!=BuildMat::Air);
            assert(completedPortVoxel(0,false,-11,-1,2,site!=0)==BuildMat::Air);
            assert(completedPortVoxel(4,false,36,29,3,site!=0)==BuildMat::Air);
            assert(completedPortVoxel(4,false,36,37,18,site!=0)!=BuildMat::Air);
            // The tier-five gate and council archive both admit a grown adventurer.
            assert(completedPortVoxel(5,false,0,9,3,site!=0)==BuildMat::Air);
            assert(completedPortVoxel(5,false,site?8:58,site?46:53,3,site!=0)==BuildMat::Air);
        }
        auto ambush=crownWorld(plan,siteU(plan,0)+525,14);
        assert(!pilgrimYard(plan,ambush.u,ambush.v));
    }
#endif
#ifdef NOVA_COUNCIL_BUILDERS
    checkCourtWorks();
#endif
    routeDeliveries<RoadMemory>(0);
#ifdef NOVA_RESCUED_CONVOY
    {
        RoadMemory rescued;
        rescued.rescued=1; rescued.rescuedAt=48;
        assert(!convoyReleased(rescued) && !unloadRescuedConvoy(rescued,3000));
        rescued.safe=1; rescued.cleared=61;
        WardPoint previous=convoyRoute(rescued,61,false);
        assert(previous.u==499 && previous.v==9);
        for(int dt=1;dt<=ConvoyMinutes;++dt) {
            const auto cart=convoyRoute(rescued,61+dt,false),horse=convoyRoute(rescued,61+dt,true);
            assert(std::abs(cart.u-previous.u)<=10 && std::abs(cart.v-previous.v)<=5);
            assert(cart.v>=6 && horse.v>=3 && horse.u==cart.u+4);
            if(cart.u>4) assert(cart.v<=9);
            previous=cart;
        }
        assert(previous.u==4 && previous.v==34);
        assert(!unloadRescuedConvoy(rescued,61+ConvoyMinutes-1));
        assert(unloadRescuedConvoy(rescued,61+ConvoyMinutes) && rescued.convoyBottles==3);
        auto reopened=rescued;
        --reopened.convoyBottles;
        assert(validRoadMemory(reopened) && !unloadRescuedConvoy(reopened,9000) && reopened.convoyBottles==2);
        reopened.convoyBottles=4;assert(!validRoadMemory(reopened));
        RoadMemory historic;
        historic.rescued=historic.driverAlreadyHome=1; historic.rescuedAt=21;
        assert(convoyRoute(historic,32,false).u==4);
        historic.safe=1;historic.cleared=45;
        assert(unloadRescuedConvoy(historic,1000) && !historic.convoyBottles);
    }
#endif
    RoadMemory m;
    for(int minute=1;minute<180;++minute) {
        auto prev=roadLeg(minute-1,GlassTrader),cur=roadLeg(minute,GlassTrader);
        assert(magnitude(cur.blocks-prev.blocks)<=16);
    }
    assert(moorTrader(m,roadLeg(0,GlassTrader)) && m.stock==3);
    --m.stock; assert(!moorTrader(m,roadLeg(24,GlassTrader)) && m.stock==2);
    assert(!moorTrader(m,roadLeg(68,GlassTrader)) && moorTrader(m,roadLeg(90,GlassTrader)));
    assert(roadLeg(90,WagonHost).blocks!=roadLeg(90,GlassTrader).blocks);
    std::puts("Two growing settlements, five gated transitions, visible construction phases, culvert expeditions and finite trade passed.");
}

