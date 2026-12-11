#pragma once
#include "cube/WollayOldVoices.h"
#include "cube/WollayOmens.h"

namespace cube { namespace stars {
struct Pattern {
    bool visible=false;
    float dx=0,dy=0,altitude=0,turn=0;
};
// A five-star bell tips toward the old celestial observatory on an occasional
// clear autumn night (about one night in 36). Its bearing changes as a traveler goes around that actual site.
inline Pattern bell(unsigned seed,int day,int clock,int x,int y,bool living=false)
{
    Pattern p;
    auto sky=sky::at(seed,day,clock);
    int minute=clock/60000;
    int night=minute<300?day-1:day;
    if (sky.season!=sky::Season::Autumn || sky.weather!=sky::Weather::Fair ||
        (minute<1210 && minute>=220) || night<sky::QuietOpeningDays ||
        wollay::landHash(seed^0x62656c6cu,night,5)%9u!=0) return p;
    auto mark=voices::site(wollay::crownPlan(seed,living),voices::Celestial);
    float dx=float(mark.u-x),dy=float(mark.v-y);
    float d=std::sqrt(dx*dx+dy*dy);
    if (d<8 || d>6400.f) return p;
    float phase=float((minute+1440-1210)%1440)/450.f;
    p.visible=true;p.dx=dx/d;p.dy=dy/d;
    p.altitude=45.f+22.f*std::sin(phase*3.14159265f);
    p.turn=.38f*std::sin(phase*6.2831853f);
    return p;
}
inline plasma::Vector<3,float> point(const Pattern &p,int star)
{
    constexpr float widths[]={0,-3.6f,3.6f,-2.1f,2.1f};
    constexpr float heights[]={-5.6f,0,0,5.4f,5.4f};
    float lateral=widths[star]+heights[star]*p.turn;
    return {p.dx*82.f-p.dy*lateral,p.dy*82.f+p.dx*lateral,p.altitude+heights[star]};
}
} }
