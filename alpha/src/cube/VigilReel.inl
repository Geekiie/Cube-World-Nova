// Shot motion stays on the native collision boom. Use the host scene clock:
// guests arriving in a transition see the same beat as the rest of the party.
namespace {
struct Shot {
    float pan,tilt,pull; unsigned spark;
};
constexpr Shot framing[]={
    {-12,-6,2,0xb39ae3}, {0,0,0,0xffb14a}, {16,6,4,0xa1e6ff}, {-21,-19,7,0xe1ba75},
    {22,-2,3,0xbca0ff}, {-24,4,5,0xfa6654}, {12,1,-1,0xff6824}, {8,-22,7,0xfade88},
    {-20,-8,4,0xff530b}, {13,-5,2,0xc38bff}, {-16,-7,3,0x8771ba}, {0,0,0,0x638195},
    {15,-21,6,0xff933b}, {-24,-11,2,0x8ad2ff}, {13,-8,2,0xffdd66}, {20,4,3,0xff9b55},
    {-15,4,3,0xafdbff}, {14,-9,2,0x806ccc}, {21,-23,8,0xffb871}, {-17,-14,5,0xffdb62},
    {11,1,1,0xff490d}, {0,0,0,0xdfeaff}, {26,3,4,0xc2ecff}, {-9,0,-1,0xc7e3ff},
    {0,0,0,0xaba3ac}, {-20,-13,7,0xff7128}, {0,0,0,0xffd590}, {22,1,2,0xffd882},
    {-11,-16,8,0xb37bff}, {18,-6,3,0xfc4056}
};
static_assert(sizeof(framing)/sizeof(*framing)==Count);
void motes(GameController &g,const State &v,int i,int ms) {
    if(!valid(i)||g.m_mapOpen||!g.m_gameScreen->isVisible()||g.m_particles.size()>1350||ms<=0)return;
    const auto &site=sites[i];
    const auto now=g.m_world.getClock();
    auto fleck=[&](Point at,unsigned rgb,plasma::Vector<3,float> speed,float size,int life){
        Particle mote{};mote.type=ParticleGlow;mote.lifetime=life;mote.size=size;
        mote.startPosition=mote.position=at;mote.velocity=speed;mote.spin={.3f,.7f,.15f};
        mote.color={float(rgb>>16)/255.f,float(rgb>>8&255)/255.f,float(rgb&255)/255.f,.66f};
        g.m_particles.push_back(mote);
    };
    if(i==2 && v.localSite==2 && v.localScene==1 && v.age>0 && now/34!=(now-ms)/34) {
        // The frost gate opens at the entrance behind the visitor.
        const float t=std::clamp(1.f-v.age/2300.f,0.f,1.f);
        const float open=std::sin(3.14159265f*std::pow(t,.66f));
        const Point arch{Fixed(site.x())+.5f,Fixed(site.y()-33),Fixed(site.z+4)};
        for(int n=0;n<24;++n) {
            const float a=n*.26179939f+t*4.3f;
            const float r=(n%3?1.f:.76f)*open;
            auto at=arch;at[0]+=Fixed(4.85f*r*std::sin(a));at[2]+=Fixed(4.f*r*std::cos(a));
            fleck(at,n%3?0xa9dffe:0x507dc8,{.8f*std::cos(a),-3.1f,1.15f-.95f*std::sin(a)},
                  .15f+.19f*r,235+22*(n%5));
        }
        if(g.m_lights.size()<100) {
            Light cold{};cold.position=arch;cold.radius=5.f+open*12.f;cold.duration=120;
            cold.color={.22f,.44f,.81f};g.m_lights.push_back(cold);
        }
    }
    const bool snow=i==9||i==10||i==21||i==22,coal=i==8||i==20||i==25;
    const bool dust=i==0||i==6||i==7||i==15||i==17||i==24||i==29;
    if((coal||snow||dust)&&now/60!=(now-ms)/60) {
        for(int k=0;k<(snow?5:2);++k) {
            unsigned n=(unsigned(now/60)*5+k)*2654435761u;n^=n>>15;n*=2246822519u;
            Point at=g.m_player->m_entityData.position;
            at[0]+=Fixed(float(n&255)*.135f-17.f);at[1]+=Fixed(float(n>>8&255)*.135f-17.f);
            at[2]+=Fixed(snow?9.f:float(n>>16&63)*.1f-1.f);
            fleck(at,snow?0xd8eeff:coal?0xff9041:i==6?0xb3bd71:0xb7b1b8,
                {snow?-1.8f:.8f,float(n>>24)*.003f,coal?2.f:snow?-3.7f:-.65f},
                .035f+.01f*(n%4),snow?2950:1680);
        }
    }
    if(i==23&&phase(v.viewPhases,i)>=2&&now/90!=(now-ms)/90) {
        // Embers rise along the sides of the nave as the bowl spills.
        for(int side:{-1,1})for(int bank=0;bank<2;++bank) {
            const int j=int(now/90)%193;
            const int x=side*(bank?21:16),y=(bank?-39:-63)+(j*13+side*5)%15-7;
            Point at={Fixed(site.x()+x),Fixed(site.y()+y),Fixed(site.z)+.16f};
            fleck(at,phase(v.viewPhases,i)==3&&bank?0x9c69fb:0xff9c31,
                {-.57f*side,.23f,1.5f+(j%7)*.36f},.053f+(j%5)*.017f,1300);
        }
    }
    if(v.localSite!=i||v.localScene<1||v.localScene>4||v.age<=0||v.age/65==(v.age+ms)/65)return;
    const bool fall=v.localScene==4;
    const auto *target=g.m_world.creatureByID(0x5647000000000000LL|tag(i,Boss));
    Point origin=target?target->m_entityData.position:Point(Fixed(site.x()),Fixed(site.y()-48),Fixed(site.z+2));
    const auto &shot=framing[i];
    if(i==3 && v.localScene==2 && v.age<=1330 && v.age>270) {
        // Pieces of the slate surface and the earth underneath it, distinct
        // from the brighter phase tells on the tree itself.
        const int beat=(1330-v.age)/65;
        const float t=float(1330-v.age)*.001f;
        for(int n=0;n<9;++n) {
            const float angle=float(n+9*beat)*2.3999632f;
            const float radius=3.f+float((3*beat+7*n)%24);
            const float x=std::cos(angle),y=std::sin(angle);
            Particle fragment{};
            fragment.type=ParticleLitCube;
            fragment.position={Fixed(site.x())+Fixed(radius*x),Fixed(site.y()-48)+Fixed(radius*y),
                Fixed(site.z+1)-Fixed(GreatwoodDrop*t*t*.78f)};
            fragment.startPosition=fragment.position;fragment.lifetime=650+45*n;
            fragment.velocity={x*4.f,y*4.f,2.f-23.f*t};fragment.spin={2.f,1.8f,3.f};
            fragment.size=.12f+float((n+beat)%6)*.088f;
            fragment.color=n%2?plasma::Vector<4,float>(.39f,.34f,.31f,1.f):
                               plasma::Vector<4,float>(.54f,.49f,.42f,1.f);
            g.m_particles.push_back(fragment);
        }
    }
    const unsigned color=v.localScene==3&&i==23?0x7c54ab:shot.spark;
    const float spread=v.localScene==1?1.2f:fall?3.7f:2.7f;
    for(int n=0;n<6;++n) {
        const float a=6.283185f*n/6.f+v.age*.002f,x=std::cos(a),y=std::sin(a);
        Point at=origin;at[0]+=Fixed(x*spread);at[1]+=Fixed(y*spread);
        at[2]+=Fixed(.65f*std::sin(a+v.age*.005f));
        fleck(at,color,{x*spread-y,y*spread+x,fall?3.3f:1.4f},.075f+.026f*(n%3),fall?1740:860);
    }
    if(g.m_lights.size()<120) {
        Light light{};light.position=origin;light.radius=7+spread;light.duration=180;
        light.color={float(color>>16)/480.f,float(color>>8&255)/480.f,float(color&255)/480.f};
        g.m_lights.push_back(light);
    }
}
}
