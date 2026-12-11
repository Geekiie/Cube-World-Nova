#include "cube/WardOreShift.h"
#include "cube/HouseholdOrders.h"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace cube::wollay;

int main() {
    using namespace orework;
    Ledger shift;
    assert(shift.sound() && !deliver(shift) && !pass(shift));
    assert(cut(shift,2) && !cut(shift,2) && !deliver(shift));
    auto reopened=shift;
    assert(reopened.sound() && !cut(reopened,3) && pass(reopened));
    assert(!pass(reopened) && deliver(reopened) && reopened.iron==2);
    assert(!deliver(reopened) && !cut(reopened,2));
    auto stock=reopened;
    for (int day=3;day<8;++day)assert(cut(stock,day) && pass(stock) && deliver(stock));
    assert(stock.iron==12 && !cut(stock,8));
    orders::Counter seller;
    orders::House buyer1,buyer2,buyer3;
    for(auto *buyer:{&buyer1,&buyer2,&buyer3})assert(orders::packForWork(*buyer,2));
    // Each delivered piece supplies one more real hoop at the same market watch.
    for(auto *buyer:{&buyer1,&buyer2}) {
        assert(reopened.iron>0 && orders::exchange(*buyer,seller,7,orders::CooperHoop,2,10,0,true));
        --reopened.iron;
        assert(orders::bringHome(*buyer) && !orders::bringHome(*buyer));
    }
    assert(!reopened.iron && !orders::exchange(buyer3,seller,8,orders::CooperHoop,2,10,0));
    assert(orders::exchange(buyer3,seller,8,orders::CooperHoop,2,11,0));
    for(int i=0;i<int(sizeof(flights)/sizeof(flights[0]))-1;++i) {
        const auto a=flights[i],b=flights[i+1];
        assert(b.z>=a.z && b.z-a.z<=3 && std::abs(b.x-a.x)<=6 && std::abs(b.y-a.y)<=16);
        // West and east returns turn on the same level on a real balcony.
        if(a.y*b.y<0)assert(a.x==b.x && std::abs(a.x)==10 && a.z==b.z);
        if(a.z!=b.z)assert(a.y==b.y && std::abs(a.y)==4 && std::abs(a.x-b.x)>=3);
    }
    assert(flights[0].z==-36 && flights[20].z==0 && flights[20].x==10 && flights[20].y==0);
    std::puts("Morning ore crews: all four lighted flights, both partners, cold handoff, finite forge and returned cooper's hoops passed.");
}
