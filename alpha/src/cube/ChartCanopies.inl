#include "ChartGrowth.inl"
// Links each surveyed tree to the same occupied blocks as its world model. The sparse
// chart only supplies permission to reveal a column; a canopy never becomes a cliff.
bool chartCanopies(World &w,const Point &observer,const wollay::Survey &survey,
                   int cx,int cy,int radius,wollay::Survey &ground,std::vector<wollay::ChartBough> &out) {
    namespace L=caverns::landscape;
    auto *home=w.zone(int(observer[0])/256,int(observer[1])/256);
    if(!home || !home->m_cavernLandscape)return true;
    const int floor=elevationFloor(*home,observer);
    if(floor<0 || floor>=home->m_depthPlan.count)return true;
    const auto p=relief(*home,floor);
    const auto grid=L::cachedGrid(p,false);
    if(!grid || grid->tw<=0)return false;
    const auto &G=*grid;
    const int bed=base(*home,floor),mirror=sign(floor);

    auto fieldAt=[&](int wx,int wy)->const Field* {
        const auto *zone=w.zone(wx/256,wy/256);
        return zone?&zone->m_fields[(wy&255)*256+(wx&255)]:nullptr;
    };
    surveyedGrowth(p,G,home->m_depthTownX,home->m_depthTownY,bed,mirror,survey,cx,cy,radius,fieldAt,out);
    chartedFloor(p,G,home->m_depthTownX,home->m_depthTownY,bed,mirror,fieldAt,out,ground);
    return true;
}
