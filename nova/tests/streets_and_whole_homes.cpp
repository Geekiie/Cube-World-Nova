#include "cube/ParcelRoads.h"
#include <cassert>
#include <cstdio>

using cube::roads::ParcelRoads;
using cube::wollay::StreetParcel;
namespace {
struct Sheet {
    int x0;
    std::vector<short> old=std::vector<short>(256*256,ParcelRoads::None);
    ParcelRoads routed;
    int cell(int x,int y)const{return x-x0+y*256;}
    int floor(int x,int y)const {
        const int n=cell(x,y);
        if(!routed.protectedColumns.empty() && routed.protectedColumns[n])return ParcelRoads::None;
        return !routed.diversion.empty() && routed.diversion[n]!=ParcelRoads::None?routed.diversion[n]:old[n];
    }
};
void lay(Sheet &s,const std::vector<StreetParcel> &lots) {
    for(int y=124;y<=131;++y)for(int x=s.x0;x<s.x0+256;++x)s.old[s.cell(x,y)]=short(95+x/12);
    s.routed=cube::roads::divertStreets(s.x0,0,s.old,lots);
    for(const auto &r:lots)for(int x=std::max(r.left,s.x0);x<=std::min(r.right,s.x0+255);++x)
        for(int y=r.bottom;y<=r.top;++y)assert(s.floor(x,y)==ParcelRoads::None);
}
bool reaches(const Sheet &a,const Sheet &b) {
    auto h=[&](int x,int y){return x<256?a.floor(x,y):b.floor(x,y);};
    std::vector<unsigned char> visited(512*256);
    std::vector<std::pair<int,int>> wave{{0,127}};
    for(size_t i=0;i<wave.size();++i){
        const auto [x,y]=wave[i];if(x==511 && y==127)return true;
        for(auto d:std::array<std::pair<int,int>,4>{{{-1,0},{1,0},{0,-1},{0,1}}}) {
            const int xx=x+d.first,yy=y+d.second;
            if(xx<0 || xx>=512 || yy<0 || yy>=256 || visited[xx+yy*512])continue;
            const int floor=h(xx,yy);if(floor==ParcelRoads::None || std::abs(floor-h(x,y))>1)continue;
            visited[xx+yy*512]=1;wave.emplace_back(xx,yy);
        }
    }
    return false;
}
}
int main() {
    // A house across the carriageway, a roof meeting its shoulder, and a third house spanning two zones.
    const std::vector<StreetParcel> lots={{61,110,102,144},{159,130,191,158},{246,118,269,141}};
    Sheet east{256},west{0},repeat{0};lay(east,lots);lay(west,lots);lay(repeat,lots);
    assert(west.routed.diversion==repeat.routed.diversion && west.routed.protectedColumns==repeat.routed.protectedColumns);
    assert(west.routed.branches>=2 && east.routed.branches>=1 && reaches(west,east));
    Sheet quiet{0};lay(quiet,{{70,20,90,40}});assert(quiet.routed.diversion.empty());
    std::puts("Whole parcels, a narrow verge and a one-block-graded two-zone road");
}
