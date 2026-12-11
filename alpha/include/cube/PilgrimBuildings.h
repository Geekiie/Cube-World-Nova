#pragma once
#include "cube/WollayWard.h"
// The same material silhouettes are sampled by the generator and both peers.
namespace cube::wollay {
enum class BuildMat { Air,Beam,Roof,Stone,Gold,Crop,Lamp,Canvas,Stripe,Plaster,Tile,Glass,Iron,Plank,Ember,Leaf };
using PortMat=BuildMat;
#define NOVA_COUNCIL_BAKEHOUSE 1
constexpr WardPoint bakehouseFlue{-6,7};
constexpr int bakehouseRim=13;
inline bool bakehouseHeat(int hour) {return (hour>=4 && hour<7) || hour==13;}
inline PortMat pilgrimTent(int x,int y,int z,bool east) {
    using M=PortMat;
    const int ax=magnitude(x),ay=magnitude(y);
    if(ax>6 || ay>6)return M::Air;
    if(ay<=5 && ax<=5 && z==7-ax)return (y+9)%5==0?M::Stripe:M::Canvas;
    if(ay==5 && ax==0 && z<=6)return M::Beam;
    if(y==5 && ax<5 && z<7-ax)return M::Canvas;
    if(y==-5 && ax>=3 && z<7-ax)return M::Stripe;
    if(ay==6 && ax==6 && z==1)return M::Beam;
    if(z==1 && x>=-4 && x<=-2 && y>=-3 && y<=2)return y==2?M::Plaster:(east?M::Roof:M::Stripe);
    if(z<=2 && x>=2 && x<=3 && y>=2 && y<=4)return z==2?M::Plank:M::Beam;
    return M::Air;
}
enum class PortRoom { Bunk, Bakehouse, Factor, Smithy, Assembly, Store, Seat };
inline PortMat portHouse(int x,int y,int z,int width,int depth,int eave,bool east,bool oven,PortRoom room=PortRoom::Bunk) {
    using M=PortMat;
    const int ax=magnitude(x),ay=magnitude(y);
    if(ax>width+1 || ay>depth+1)return M::Air;
    const int roof=eave+1+(width+1-ax)/2;
    if(oven && x>=width-3 && x<=width-1 && y>=depth-3 && y<=depth-1) {
        if(z>eave+6)return M::Air;
        // The stone around the open flue continues all the way up to its rim.
        if(x==width-2 && y==depth-2 && z>=3)return M::Air;
        if(z==2 && x==width-2 && y==depth-3)return M::Ember;
        return M::Stone;
    }
    if(z==roof)return (ax==0 || ay==depth+1)?M::Beam:east?M::Tile:M::Roof;
    if(ax>width || ay>depth)return M::Air;
    if(z<=eave+1 && (ax==width || ay==depth)) {
        if(y==-depth && ax<=2 && z<=5)return M::Air;
        if((ax==width && magnitude(y)<=2 || ay==depth && ax>=width-4 && ax<=width-2) && z>=3 && z<=5)
            return (z==3 || (z==5 && east))?M::Plank:M::Air;
        if(ax==width && ay==depth || z==eave || x%6==0 && ay==depth || y%6==0 && ax==width)return M::Beam;
        return z<=2?M::Stone:M::Plaster;
    }
    if(ay==depth && z<roof)return z==eave+1 || x==0?M::Beam:M::Plaster;
    // The public door and five-block aisle are shared; the fittings belong to the actual trade.
    if(room!=PortRoom::Bunk) {
        const bool rear=y==depth-2 && x>=-width+2 && x<=-2;
        if(room==PortRoom::Factor && rear && z>=1 && z<=5) {
            if(x==-width+2 || x==-2)return M::Beam;
            return z==1 || z==4?M::Plank:(x%2==0 && z!=3)?M::Glass:M::Air;
        }
        if((room==PortRoom::Bakehouse || room==PortRoom::Smithy) && rear && z<=3) {
            if(z==2)return M::Plank;
            if(z==1 && (x==-width+2 || x==-2))return M::Beam;
            if(z==3 && x%2==0)return room==PortRoom::Bakehouse?M::Crop:M::Iron;
        }
        if((room==PortRoom::Assembly || room==PortRoom::Seat) && rear) {
            if(z<=2 && (x==-width+2 || x==-2))return M::Beam;
            if(z==3)return M::Plank;
            if(z==4 && x==-3)return room==PortRoom::Seat?M::Gold:M::Canvas;
        }
        if(room==PortRoom::Store && x>=-width+2 && x<=-width+4 && y>=2 && y<=depth-2 && z<=3)
            return y%3==0 || x==-width+4?M::Beam:z==3?M::Crop:M::Plank;
        if(x==width-2 && y<=1 && y>=-2 && z==1)return room==PortRoom::Smithy?M::Stone:M::Plank;
        return M::Air;
    }
    // A trestle table, rush bench and bright turned-down bunk leave both door approaches clear.
    if(y==depth-2 && x<0 && x>=-width+2 && (z==3 || z<=2 && (x==-width+2 || x==-1)))return M::Plank;
    if(y==depth-4 && x<0 && x>=-width+2 && z==1)return M::Beam;
    if(x>=-width+1 && x<=-width+3 && y>=-depth+2 && y<=-depth+6 && z==1)return y==-depth+6?M::Canvas:M::Stripe;
    return M::Air;
}
inline PortMat portStall(int x,int y,int z,bool east) {
    using M=PortMat;
    if(magnitude(x)>6 || magnitude(y)>5)return M::Air;
    if(z==7+magnitude(y)/3)return ((x+7)/2)%3==0?M::Canvas:east?M::Roof:M::Stripe;
    if(magnitude(x)==5 && magnitude(y)==4 && z<=7)return M::Beam;
    if(y>=0 && y<=1 && magnitude(x)<=4) {
        if(z==3 || z<=2 && magnitude(x)==4)return M::Plank;
        if(z==4 && y==1 && x%2==0)return east?M::Glass:M::Crop;
    }
    return M::Air;
}
inline PortMat portTower(int x,int y,int z,int height,bool east) {
    using M=PortMat;
    const int ax=magnitude(x),ay=magnitude(y),r=largest(ax,ay);
    if(r>5 || z>height+5)return M::Air;
    if(z>=height && r<=5 && z==height+5-r)return east?M::Tile:M::Roof;
    if(z>height)return M::Air;
    if(r==4 && z<height) {
        if(y==-4 && ax<=1 && z<=4)return M::Air;
        if((x==0 || y==0) && (z==7 || z==8 || z==height-3 || z==height-2))return M::Air;
        if(ax==4 && ay==4 || z==height-4)return M::Beam;
        return M::Stone;
    }
    if(z==height-5 && r<4)return M::Plank;
    return M::Air;
}
inline PortMat completedPortVoxel(int stage,bool marsh,int x,int y,int z,bool east=false) {
    using M=PortMat;
    if(z<1)return M::Air;
    // These two sites anchor the original footpath, freight table and the cook's bench.
    if(stage>=1) {
        auto m=portHouse(x+11,y-3,z,7,6,7,east,true,PortRoom::Bakehouse);if(m!=M::Air)return m;
    } else {
        auto m=pilgrimTent(x+11,y-3,z,east);if(m!=M::Air)return m;
    }
    if(stage>=2) {
        auto m=portStall(x-12,y-6,z,east);if(m!=M::Air)return m;
    } else {
        auto m=pilgrimTent(x-13,y-6,z,!east);if(m!=M::Air)return m;
    }
    // Two embers and a drying frame at the permanent outdoor cooking hearth.
    const int fire=largest(magnitude(x+13),magnitude(y+10));
    if(fire<=2 && z==1)return fire==2?M::Stone:M::Ember;
    if(magnitude(x+13)==3 && y==-10 && z<=4 || y==-10 && z==4 && magnitude(x+13)<=3)return M::Iron;
    if(x==-13 && y==-10 && (z==2 || z==3))return M::Iron;
    if((x==-3 || x==3) && y==-15 && z<=6)return z==6?M::Beam:z==5?M::Lamp:M::Beam;
    // Glaziers cool their cullet in sand; Alder Fold grows wattle and ochre gourds.
    if(stage>=1 && x>=7 && x<=19 && y>=-14 && y<=-10 && z==1 && x%4!=0)
        return east?(x%3==0?M::Glass:M::Stone):marsh?M::Leaf:M::Crop;
    if(stage>=2) {
        auto m=portHouse(x-34,y-12,z,8,7,8,east,false,PortRoom::Factor);if(m!=M::Air)return m;
        m=portStall(x-38,y+6,z,!east);if(m!=M::Air)return m;
        if(x>=25 && x<=30 && y>=-11 && y<=-9 && z<=(x%4==0?3:2))return east?M::Glass:M::Plank;
    }
    if(stage>=3) {
        auto m=portTower(x+17,y-17,z,13,east);if(m!=M::Air)return m;
        m=portTower(x-23,y-1,z,13,east);if(m!=M::Air)return m;
        m=portHouse(x-58,y-17,z,8,7,8,east,true,PortRoom::Smithy);if(m!=M::Air)return m;
        m=portHouse(x-34,y-61,z,8,6,8,east,false);if(m!=M::Air)return m;
        if((x==-2 || x==2) && y==18 && z<=5)return z==5?M::Lamp:M::Beam;
    }
    if(stage>=4) {
        auto m=portHouse(x-36,y-37,z,11,8,11,east,false,PortRoom::Assembly);if(m!=M::Air)return m;
        m=portTower(x-48,y-43,z,18,east);if(m!=M::Air)return m;
        m=portHouse(x-63,y+3,z,7,6,8,east,false,PortRoom::Store);if(m!=M::Air)return m;
        // Parapets have real gaps between merlons. Three gated alleys reach the next ward.
        if(y==15 && x>=-21 && x<=23 && magnitude(x)>3 && magnitude(x-13)>2 && magnitude(x+11)>2 && z<=7)
            return z==7 && (x+30)%5>1?M::Air:z>=6?M::Plank:M::Stone;
        if(magnitude(x-62)==5 && y>=31 && y<=40 && z<=(y%3==0?3:2))return z==1?M::Stone:M::Crop;
    }
    if(stage>=5) {
        auto m=portHouse(x-(east?8:58),y-(east?53:60),z,10,7,11,!east,false,PortRoom::Seat);if(m!=M::Air)return m;
        m=portTower(x-57,y-48,z,22,east);if(m!=M::Air)return m;
        if(x>=-4 && x<=4 && y>=9 && y<=12) {
            if(magnitude(x)==4 && (y==9 || y==12) && z<=12)return M::Stone;
            if(z>=9 && z<=11 && (y==9 || y==12) && (z>=11 || magnitude(x)>=3))return M::Plank;
            if(z==12 && magnitude(x)<=4)return east?M::Tile:M::Roof;
            if(y==12 && z==13 && magnitude(x)<=1)return M::Gold;
        }
        // A bell cradle crowns the borough's public registry.
        if(magnitude(x-(east?8:58))<=2 && magnitude(y-(east?53:60))<=2 && z>=18 && z<=24) {
            if(z==24 || (magnitude(x-(east?8:58))==2 && magnitude(y-(east?53:60))==2))return M::Beam;
            if(z==22 && x==(east?8:58) && y==(east?53:60) || z==21 && magnitude(x-(east?8:58))+magnitude(y-(east?53:60))<=1)return M::Gold;
        }
    }
    return M::Air;
}
}
