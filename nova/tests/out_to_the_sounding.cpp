#include "WollayOmens.cpp"
#include <cstdio>
#include <cstdlib>

using namespace cube;
static void require(bool ok,const char *reason) {
    if(!ok){std::fprintf(stderr,"Failed: %s\n",reason);std::exit(1);}
}
int main() {
    wonders::Ledger book;
    Zone::Airship ship;ship.id=230;ship.home={50,80,6};ship.destination={50,128,6};
    Creature walker(8),guest(10);
    for(auto *c:{&walker,&guest}) {
        c->m_legacySeal[0]=static_cast<unsigned char>(c->m_id);
        c->m_entityData.hp=10;c->m_entityData.hostilityType=HostilityPlayer;
        ship.riders.insert(c->m_id);
    }
    omen::Window sky;sky.kind=omen::Phantom;sky.strength=1.f;
    auto minute=[&](int elapsed) {
        sky.minute=(1150+elapsed)%1440;
        ship.currentPosition=ship.home+(ship.destination-ship.home)*Fixed(omen::shipRun(sky));
        ++book.tick;
    };
    auto ride=[&](Creature &p){return wonders::rodeToSounding(book,ship,p,sky,28);};
    // Follow one complete outbound sailing minute by minute.
    bool arrived=false;
    for(int t=225;t<=260;++t) {
        minute(t);
        if(ride(walker)){require(!arrived && t>=254,"actual outbound arrival");arrived=true;book.passengers.at(walker.m_id).arrived=true;}
        if(t>=255)require(!ride(guest),"boarding offshore cannot claim the sounding");
    }
    require(arrived,"passage from slip");book.passengers.clear();arrived=false;
    for(int t=300;t<=338;++t) {
        minute(t);
        if(t==314) ship.riders.erase(guest.m_id);
        if(t==320) ship.riders.insert(guest.m_id);
        require(!ride(guest),"left deck mid-crossing");
        if(t==320)walker.m_legacySeal[1]=1;
        require(!ride(walker),"a different character cannot inherit a crossing");
    }
    minute(375);require(!ride(guest),"start new trip");
    minute(409);require(!ride(guest),"sleep or time skip cannot complete the route");
    book.passengers.clear();
    for(int t=449;t<=484;++t) {
        minute(t);if(t==466)++ship.id;
        require(!ride(guest),"changing hull breaks the passage");
    }
    Zone z;z.m_omen.kind=omen::Phantom;z.m_omen.x=50;z.m_omen.y=50;z.m_omen.stepX=0;z.m_omen.stepY=1;z.m_omen.span=48;
    auto wake=[&](int t,ServerUpdates &out) {minute(t);omen::particles(z,sky,13000,out);};
    ServerUpdates waiting,leaving,turning,returning;
    wake(2,waiting);wake(18,leaving);wake(35,turning);wake(55,returning);
    require(waiting.particles.empty() && turning.particles.empty() && turning.sounds.size()==1,"quiet at rest and sounding bell");
    require(leaving.particles.size()==2 && returning.particles.size()==2 &&
            leaving.particles.front().acceleration[1]<0 && returning.particles.front().acceleration[1]>0,"wake reverses with the vessel");
    ServerUpdates repeated;wake(35,repeated);require(repeated.sounds.empty(),"one bell per stop");
    sky.kind=omen::Quiet;ServerUpdates fair;omen::particles(z,sky,13000,fair);require(fair.particles.empty() && fair.sounds.empty() && !ride(guest),"ordinary shore");
    std::puts("PASS: slip-to-sounding crossing, independent passengers, broken trips, both wakes and quiet water at rest.");
}
