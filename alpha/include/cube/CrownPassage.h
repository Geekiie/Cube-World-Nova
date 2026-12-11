#pragma once
#include "cube/CrownGatehouse.h"
#include <algorithm>
#include <array>
namespace cube::crownentry {
constexpr int ArrivalPage=0x43525031,RoadPage=0x43525032,HomePage=0x43525033;
inline const wchar_t *gateName(int face) {
    constexpr const wchar_t *names[]={L"East Gate",L"West Gate",L"North Gate",L"South Gate"};
    return face>=0 && face<4?names[face]:L"";
}
struct Crossing {
    int face=-1,lane=-1,phase=0;
    unsigned last=0;
    float radial=0;
    void reset(){face=-1;lane=-1;phase=0;}
    bool observe(int side,int wicket,float at,float feet,float height,int rank,const Lane &g,unsigned now) {
        if(side<0 || side>=4 || wicket<0 || wicket>1 || rank<Rank || feet< -1 || feet+height>Lift+1) {
            reset();return false;
        }
        if(face!=side || lane!=wicket || now-last>650u || std::abs(at-radial)>5.f)reset();
        face=side;lane=wicket;last=now;radial=at;
        const int clearance=(std::max)(1,int(std::ceil(feet+height)));
        if(at>Front+.6f){phase=1;return false;}
        if(at<Rear-.6f){
            const bool crossed=phase==2 && g.raise[City]>=clearance;phase=0;return crossed;
        }
        if(at<Front-.5f && at>Rear+.5f && phase==1)phase=g.raise[Street]>=clearance?2:0;
        return false;
    }
};
struct RoadBook {
    int magic=ArrivalPage;
    std::array<int,4> day{{-1,-1,-1,-1}};
    int closingDay()const {
        if(std::any_of(day.begin(),day.end(),[](int d){return d<0;}))return -1;
        return *std::max_element(day.begin(),day.end());
    }
    bool valid()const{return magic==ArrivalPage && std::all_of(day.begin(),day.end(),[](int d){return d>=-1;});}
};
inline const wchar_t *roadAdvice(const RoadBook &book,int face) {
    if(face<0 || face>=4 || std::none_of(book.day.begin(),book.day.end(),[](int d){return d>=0;}))return nullptr;
    if(book.day[face]<0)return L"There's room for our stamp. Walk in through this gate and I'll enter the day.";
    if(book.closingDay()>=0)return L"All four stamps. You've seen the Crown from every road.";
    // 2.2.222 (polish): the warden no longer sends travelers round the wall to the gates still blank.
    // The book fills as the roads bring you in; a list of stamps left to collect read like a chore.
    return nullptr;
}
struct GateTraveler {
    Crossing crossing;
    std::array<int,4> pending{{-1,-1,-1,-1}};
    unsigned retry=0;
    int seed=0;
    bool waiting=false;
    RoadBook book;
    struct Homecoming {int day=-1,x=0,y=0,z=0;} home;
    bool homeRead=false;int homeInked=-1;
    bool loaded=false,offered=false;
    unsigned offeredAt=0;
    std::array<int,5> inked{{-1,-1,-1,-1,-1}};
    void arrive(int face,int day){if(pending[face]<0)pending[face]=day;waiting=true;}
};
}
