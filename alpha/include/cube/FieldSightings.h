#pragma once
#include "cube/WollayLegendRoute.h"
#include <cmath>
#include <string>

namespace cube { class World; class Creature; namespace legends {
struct Sighting {int species=-1,zx=0,zy=0,dx=0,dy=0;};
inline int bearing(int east,int north)
{ return (int(std::lround(std::atan2(double(east),double(north))*4./3.141592653589793))+8)%8; }
Sighting innReport(const World &,const Creature &);
std::wstring rumor(const Sighting &);
} }
