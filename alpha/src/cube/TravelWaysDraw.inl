// 2.2.40 travel, drawn (TravelWays.h, notes2240\travel.md). Included by GameControllerRender.cpp inside its
// anonymous namespace, after TravelingCanvasDraw.inl, hence a namespace of its own.
//   - the carter's wagon: a plank bed with side boards on four turning wheels, a bench across the bed for the
//     passenger, a canvas tilt over the back, the carter on the driving board (a cloak, a hat, the reins)
//     and Alpha's own cow parts as the ox in the shafts, its feet stepping with the wheels; a lamp at night.
//     Under a passenger (the local ride, or any traveler seated and moving at a wagon's pace), and parked on
//     the road while it waits.
//   - the portage: the traveler's own boat (the special item's model), upturned over the head.
// Built from the unit cube and existing Alpha models, lit by the light of the block the wagon stands in.
namespace travel_draw {
using Vec3=plasma::Vector<3,float>;
using Tint=plasma::Vector<4,float>;
struct Pen {
    GameController &g;
    const plasma::Matrix<float> &view;
    Tint tint;
    plasma::Matrix<float> base;   // the wagon's frame: origin on the road under its middle, +y ahead
    float light=1.f;
    void paint(const Tint &c) { g.m_shader->setMaterialColor(Tint(c[0],c[1],c[2],light)*tint); }
    void box(const Vec3 &at,const Vec3 &size,const Tint &c,float pitch=0.f,float roll=0.f) {
        auto m=base; m.translate(at[0],at[1],at[2]); m.rotateX(pitch); m.rotateY(roll);
        m.scale(size[0],size[1],size[2]); m.translate(-.5f,-.5f,-.5f);
        paint(c); g.m_shader->setMatrices(m,view,g.m_projectionMatrix); g.m_cubeSprite->draw();
    }
    void bar(const Vec3 &a,const Vec3 &b,float width,const Tint &c) {
        const Vec3 d=b-a;
        const float length=d.length();
        if(length<.01f) return;
        auto m=base; m.translate(a[0],a[1],a[2]);
        m.rotateZ(std::atan2(-d[0],d[1])*57.29578f);
        m.rotateX(std::atan2(d[2],std::sqrt(d[0]*d[0]+d[1]*d[1]))*57.29578f);
        m.scale(width,length,width); m.translate(-.5f,0.f,-.5f);
        paint(c); g.m_shader->setMatrices(m,view,g.m_projectionMatrix); g.m_cubeSprite->draw();
    }
    // A model with its voxels voxel blocks wide, centred on at (turned by turn degrees about x).
    void model(Sprite *s,const Vec3 &at,float voxel,float turnX=0.f,const Tint &c=Tint(1,1,1,1)) {
        if(!s || !s->sizeX() || !s->sizeY() || !s->sizeZ()) return;
        auto m=base; m.translate(at[0],at[1],at[2]); if(turnX!=0.f) m.rotateX(turnX);
        m.scale(voxel,voxel,voxel); m.translate(-s->sizeX()*.5f,-s->sizeY()*.5f,-s->sizeZ()*.5f);
        paint(c); g.m_shader->setMatrices(m,view,g.m_projectionMatrix); s->draw();
    }
};

struct Pose {
    double x=0,y=0; float z=0,hx=0,hy=1,wheel=0;
    bool lamp=false, rider=false;
    bool driver=true;   // patch 725: the office's own wagon stands at its kerb with nobody on the board
};
inline void wagon(GameController &g,const plasma::Matrix<float> &view,const Tint &tint,const Pose &p) {
    Pen pen{g,view,tint,plasma::Matrix<float>(),1.f};
    pen.base.identity();
    pen.base.translate(float(Fixed(p.x)+g.m_drawOriginX),float(Fixed(p.y)+g.m_drawOriginY),p.z);
    pen.base.rotateZ(std::atan2(-p.hx,p.hy)*57.29578f);
    pen.light=std::clamp(g.m_world.cubeLight(int(std::floor(p.x)),int(std::floor(p.y)),int(std::floor(p.z))+1,nullptr,0)/255.f,.22f,1.f);
    const Tint plank(.56f,.41f,.26f,1),board(.50f,.36f,.22f,1),dark(.36f,.26f,.17f,1),iron(.30f,.30f,.32f,1),
               canvas(.86f,.79f,.64f,1),stripe(.66f,.36f,.22f,1),rope(.64f,.52f,.34f,1);
    // Bed, sides, ends, axles.
    pen.box({0.f,0.f,.94f},{1.9f,3.7f,.22f},plank);
    for(float s:{-.92f,.92f}) pen.box({s,0.f,1.24f},{.12f,3.7f,.40f},board);
    pen.box({0.f,-1.80f,1.22f},{1.9f,.12f,.36f},board);
    pen.box({0.f,1.80f,1.16f},{1.9f,.12f,.26f},board);
    for(float y:{-1.15f,1.15f}) pen.box({0.f,y,.68f},{2.3f,.16f,.16f},dark);
    // Wheels: the pump's flywheel model where it is installed, else a chunky spoked rim.
    static const int wheelId=nova::modelSlot("zz-nova-fieldcraft",std::string(100,'z')+"-pump-flywheel.cub",-1);
    Sprite *rim=wheelId>=0?g.m_world.m_spriteManager.sprite(wheelId):nullptr;
    for(float x:{-1.12f,1.12f}) for(float y:{-1.15f,1.15f}) {
        if(rim && rim->sizeX() && rim->sizeY() && rim->sizeZ()) {
            auto m=pen.base; m.translate(x,y,.68f);
            m.rotateX(-p.wheel); m.rotateZ(90.f);
            m.scale(1.36f/rim->sizeX(),.22f/rim->sizeY(),1.36f/rim->sizeZ());
            m.translate(-rim->sizeX()*.5f,-rim->sizeY()*.5f,-rim->sizeZ()*.5f);
            pen.paint(Tint(.83f,.77f,.68f,1)); g.m_shader->setMatrices(m,view,g.m_projectionMatrix); rim->draw();
        } else {
            pen.box({x,y,.68f},{.18f,1.30f,.20f},dark,-p.wheel);
            pen.box({x,y,.68f},{.18f,1.30f,.20f},dark,-p.wheel+90.f);
            pen.box({x,y,.68f},{.22f,.30f,.30f},iron);
        }
    }
    // The passenger's bench across the bed, and the driving board up front.
    pen.box({0.f,-.45f,1.40f},{1.70f,.42f,.12f},plank);
    for(float s:{-.7f,.7f}) pen.box({s,-.45f,1.20f},{.12f,.12f,.30f},dark);
    pen.box({0.f,1.45f,1.56f},{1.70f,.40f,.12f},plank);
    // The canvas tilt over the back: hoops and a rounded cover.
    for(float y:{-1.70f,-1.20f}) {
        for(float s:{-1.f,1.f}) pen.bar({s*.90f,y,1.36f},{s*.86f,y,2.20f},.08f,dark);
        pen.bar({-.86f,y,2.20f},{0.f,y,2.52f},.08f,dark);
        pen.bar({.86f,y,2.20f},{0.f,y,2.52f},.08f,dark);
    }
    for(int i=0;i<5;++i) {
        const float a=-1.f+i*.5f;                // across the tilt, side to side
        const float x=a*.86f,z=2.24f+.30f*(1.f-a*a);
        pen.box({x,-1.46f,z},{.40f,.78f,.10f},i==1?stripe:canvas,0.f,a*-34.f);
    }
    // The carter: cloak, head, hat, arms on the reins.
    const Tint cloak(.31f,.35f,.23f,1),skin(.86f,.68f,.52f,1),hat(.42f,.30f,.18f,1);
    if(p.driver) {
    pen.box({-.42f,1.42f,1.98f},{.56f,.46f,.72f},cloak);
    pen.box({-.42f,1.47f,2.54f},{.40f,.40f,.40f},skin);
    pen.box({-.42f,1.47f,2.79f},{.76f,.76f,.07f},hat);
    pen.box({-.42f,1.47f,2.92f},{.42f,.42f,.22f},hat);
    for(float s:{-.24f,.24f}) pen.bar({-.42f+s,1.52f,2.16f},{-.42f+s*.6f,1.98f,1.86f},.12f,cloak);
    }
    // Shafts and yoke to the ox.
    for(float s:{-.50f,.50f}) pen.bar({s,1.80f,.96f},{s*.9f,3.05f,1.30f},.10f,board);
    pen.box({0.f,3.05f,1.40f},{1.20f,.14f,.14f},dark);
    // The ox: Alpha's cow, a size larger, stepping with the wheels.
    {
        auto &sprites=g.m_world.m_spriteManager;
        const float u=.19f;                    // blocks per model unit
        const float walk=p.wheel*.0349f;       // two steps for each turn of a wheel
        const float bob=std::abs(std::sin(walk))*.3f*u;
        const Vec3 o(0.f,3.65f,1.80f+bob);
        pen.model(sprites.sprite(SpriteCowBody),o+Vec3(0.f,0.f,-2.f*u),u*1.2f);
        pen.model(sprites.sprite(SpriteCowHead),o+Vec3(0.f,10.f*u,1.f*u),u*.65f);
        const float feet[4][3]={{3.f,3.f,.8f},{-3.f,3.f,.8f},{3.f,-4.f,.75f},{-3.f,-4.f,.75f}};
        for(int i=0;i<4;++i) {
            const float phase=walk+((i==0 || i==3)?0.f:3.14159f);
            const float step=std::sin(phase),lift=(std::max)(0.f,std::cos(phase));
            pen.model(sprites.sprite(SpriteCowFoot),
                      o+Vec3(feet[i][0]*u,(feet[i][1]+step*1.4f)*u,(-6.75f+lift*.9f)*u-bob),u*feet[i][2]);
        }
        // The reins from the carter's hands to the ox's head.
        // (With nobody on the board they are looped over its front rail.)
        for(float s:{-.30f,-.54f}) pen.bar({s,p.driver?1.98f:1.80f,p.driver?1.86f:1.50f},{s*.3f,3.65f+9.f*u,1.80f+1.f*u},.03f,rope);
    }
    // A lamp on the front corner at night.
    pen.bar({-.92f,1.80f,1.40f},{-.92f,1.80f,2.30f},.08f,dark);
    if(p.lamp) {
        Sprite *lamp=g.m_world.m_spriteManager.sprite(SpriteLantern02);
        const float keep=pen.light; pen.light=1.f;
        if(lamp && lamp->sizeX() && lamp->sizeY() && lamp->sizeZ())
            pen.model(lamp,{-.92f,1.92f,2.10f},.48f/float((std::max)({lamp->sizeX(),lamp->sizeY(),lamp->sizeZ()})));
        else pen.box({-.92f,1.92f,2.12f},{.22f,.22f,.28f},Tint(1.f,.86f,.52f,1));
        pen.light=keep;
    }
    g.m_shader->setMaterialColor({1,1,1,1});
}

// Wheel phase follows distance covered between drawn frames, including gentle starts.
struct Seen { double x,y; float wheel; unsigned at; };

// The belongings a wanderer can carry alone. At a night stop the bundle rests beside its owner.
void roadGoods(GameController &g,Creature &c,const plasma::Matrix<float> &view,const Tint &tint) {
    const auto &e=c.m_entityData;
    const int state=roadstory::stateOf(e.questZone[2]),who=roadstory::auxOf(e.questZone[2])&3;
    if(who>2 || (roadstory::auxOf(e.questZone[2])&16) || state==roadstory::Robbed || state==roadstory::Beset)return;
    if(g.m_player && Vec3(c.m_drawnPosition-g.m_cameraPosition).squaredLength()>62.f*62.f)return;
    const auto &p=c.m_drawnPosition;
    const float body=(std::clamp)(e.appearance.size[2]*.5f,.56f,1.5f);
    const float feet=float(p[2])-e.appearance.size[2]*.5f;
    const bool seated=state==roadstory::Camping && e.currentAbility==AbilitySit;
    Pen pen{g,view,tint,plasma::Matrix<float>(),1.f};
    pen.base.identity();
    pen.base.translate(float(p[0]+g.m_drawOriginX),float(p[1]+g.m_drawOriginY),feet);
    pen.light=std::clamp(g.m_world.cubeLight(int(p[0]),int(p[1]),int(feet)+1,nullptr,0)/255.f,.20f,1.f);
    if(seated) {
        const int x=int(p[0]+Fixed(.80f*body)),y=int(p[1]);
        const int z=int(std::floor(feet+.2f))-1;
        if(!g.m_world.getBlock(x,y,z,nullptr).isSolid() || g.m_world.getBlock(x,y,z+1,nullptr).isSolid())return;
        pen.base.translate(.80f*body,0.f,z+1.02f-feet);
    } else {
        pen.base.rotateZ(c.m_drawnRotation[2]);
        pen.base.translate(0.f,-e.appearance.size[1]*.49f,.85f*body);
    }
    pen.base.scale(body,body,body);
    const Tint leather(.43f,.27f,.16f,1),linen(.79f,.73f,.56f,1),brass(.71f,.55f,.27f,1);
    if(who==0) {
        pen.box({-.10f,-.10f,.19f},{.44f,.26f,.38f},linen);
        pen.box({.16f,-.13f,.12f},{.23f,.24f,.25f},Tint(.64f,.55f,.38f,1));
        pen.box({-.10f,-.11f,.21f},{.075f,.28f,.43f},brass);
        pen.box({.16f,-.14f,.13f},{.25f,.26f,.05f},leather);
    } else if(who==1) {
        pen.box({0,-.11f,.17f},{.44f,.22f,.34f},leather);
        const Tint iron(.41f,.49f,.53f,1);
        pen.box({-.17f,-.25f,.25f},{.065f,.07f,.41f},brass,0,12.f);
        pen.box({-.14f,-.26f,.46f},{.22f,.12f,.12f},iron,0,12.f);
        pen.box({.19f,-.20f,.10f},{.16f,.13f,.20f},iron);
        pen.box({.19f,-.20f,.19f},{.19f,.16f,.025f},linen);
    } else {
        const Tint cover(.44f,.20f,.14f,1);
        pen.box({0,-.13f,.23f},{.36f,.11f,.40f},linen);
        for(float side:{-.20f,-.055f})pen.box({0,side,.23f},{.40f,.035f,.44f},cover);
        pen.box({-.19f,-.13f,.23f},{.045f,.17f,.45f},leather);
        for(int i=0;i<3;++i)pen.box({-.16f,-.222f,.11f+.12f*i},{.045f,.022f,.028f},brass);
    }
    g.m_shader->setMaterialColor({1,1,1,1});
}
// The creature loop: the wagon under a passenger, the boat over a carrier.
inline void rider(GameController &g,Creature &c,const plasma::Matrix<float> &view,const Tint &tint) {
    if(!travelways::active(g.m_world)) return;
    const auto &e=c.m_entityData;
    if(e.hp<=0.f)return;
    if(roadstory::actor(e.questZone[2]) && roadstory::kindOf(e.questZone[2])==roadstory::Wanderer){
        roadGoods(g,c,view,tint);return;
    }
    if(e.hostilityType!=HostilityPlayer)return;
    if(&c==g.m_player) {
        const auto &r=travelways::ride();
        if(r.state==travelways::Riding) {
            // From the drawn body, so the bench and the passenger never part by a frame's travel.
            Pose p; p.hx=r.hx; p.hy=r.hy; p.wheel=r.wheel; p.lamp=r.lamp; p.rider=true;
            p.x=double(c.m_drawnPosition[0].raw)/65536.0+r.hx*.45; p.y=double(c.m_drawnPosition[1].raw)/65536.0+r.hy*.45;
            p.z=float(c.m_drawnPosition[2])-travelways::BenchTop-e.appearance.size[2]*.5f;
            wagon(g,view,tint,p);
        }
    } else if(travelways::wagonSeated(c)) {
        static std::map<long long,Seen> wheels;
        static unsigned sweep=0;
        const unsigned now=static_cast<unsigned>(g.m_world.getClock());
        if(now-sweep>2000u) {
            for(auto i=wheels.begin();i!=wheels.end();) {
                if(now-i->second.at>2000u) i=wheels.erase(i); else ++i;
            }
            sweep=now;
        }
        const double px=double(c.m_drawnPosition[0].raw)/65536.0,py=double(c.m_drawnPosition[1].raw)/65536.0;
        auto &wheel=wheels.try_emplace(c.m_id,Seen{px,py,0.f,now}).first->second;
        const double step=std::hypot(px-wheel.x,py-wheel.y);
        if(now-wheel.at<500u && step<12.0)
            wheel.wheel=std::fmod(wheel.wheel+float(step)*360.f/(6.2832f*.7f),360.f);
        wheel.x=px; wheel.y=py; wheel.at=now;
        const float yaw=c.m_drawnRotation[2]*.017453293f;
        Pose p; p.hx=-std::sin(yaw); p.hy=std::cos(yaw); p.wheel=wheel.wheel;
        p.x=px+p.hx*.45; p.y=py+p.hy*.45;
        p.z=float(c.m_drawnPosition[2])-travelways::BenchTop-e.appearance.size[2]*.5f;
        p.lamp=g.m_world.m_time<5*World::MillisecondsPerHour+30*60000 || g.m_world.m_time>=19*World::MillisecondsPerHour+30*60000;
        wagon(g,view,tint,p);
    }
    if(travelways::portaging(c)) {
        Sprite *boat=g.m_world.m_spriteManager.sprite(SpriteBoat2);
        if(boat && boat->sizeX() && boat->sizeY() && boat->sizeZ()) {
            // Upturned over the head, as the hull is carried along a bank, at the size it sails at.
            const float voxel=e.appearance.size[0]/11.2f*e.appearance.chestScale*2.f;
            const float feet=float(c.m_drawnPosition[2])-e.appearance.size[2]*.5f;
            plasma::Matrix<float> m; m.identity();
            m.translate(float(c.m_drawnPosition[0]+g.m_drawOriginX),float(c.m_drawnPosition[1]+g.m_drawOriginY),
                        feet+e.appearance.size[2]+boat->sizeZ()*voxel*.45f);
            m.rotateZ(c.m_drawnRotation[2]);
            m.rotateY(180.f);
            m.scale(voxel,voxel,voxel);
            m.translate(-boat->sizeX()*.5f,-boat->sizeY()*.5f,0.f);
            const float light=std::clamp(g.m_world.cubeLight(int(c.m_drawnPosition[0]),int(c.m_drawnPosition[1]),
                                                             int(c.m_drawnPosition[2])+1,nullptr,0)/255.f,.22f,1.f);
            g.m_shader->setMaterialColor(Tint(1.f,1.f,1.f,light)*tint);
            g.m_shader->setMatrices(m,view,g.m_projectionMatrix);
            boat->draw();
            g.m_shader->setMaterialColor({1,1,1,1});
        }
    }
}
// The world pass: the local traveler's wagon waiting on the road (booked, or left while they stepped down).
inline void world(GameController &g,const plasma::Matrix<float> &view,const Tint &tint) {
    if(!travelways::active(g.m_world)) return;
    const auto &r=travelways::ride();
    const double camX=double(g.m_cameraPosition[0].raw)/65536.0,camY=double(g.m_cameraPosition[1].raw)/65536.0;
    if(r.state==travelways::Waiting || r.state==travelways::Halted) {
        const double dx=camX-r.x,dy=camY-r.y;
        if(dx*dx+dy*dy<=200.0*200.0) {
            Pose p; p.x=r.x; p.y=r.y; p.z=r.z; p.hx=r.hx; p.hy=r.hy; p.wheel=r.wheel; p.lamp=r.lamp;
            wagon(g,view,tint,p);
        }
    }
    // Patch 725 (the player: "have the big wagon next to the building so it's easier to spot. That would be the
    // wagon you ride in"): the wagon office's own wagon at its kerb, heading for the gate (the booked ride
    // boards this very wagon, so it is not drawn twice), and a wagon that has just set its passenger down.
    const World &w=g.m_world;
    const bool night=w.m_time<5*World::MillisecondsPerHour+30*60000 || w.m_time>=19*World::MillisecondsPerHour+30*60000;
    auto &st=travelways::stand();
    if(st.on) {
        const double dx=camX-st.x,dy=camY-st.y;
        if(dx*dx+dy*dy>90.0*90.0 || r.state!=travelways::Idle) st.on=false;
        else { Pose p; p.x=st.x; p.y=st.y; p.z=st.z; p.hx=st.hx; p.hy=st.hy; p.lamp=night; wagon(g,view,tint,p); }
    }
    travelways::Yard yard;
    if(!travelways::wagonYard(g.m_world,int(camX),int(camY),yard) || !yard.zKnown) return;
    auto same=[&](int x,int y){return std::abs(x-yard.townX)<=96 && std::abs(y-yard.townY)<=96;};
    if(r.state!=travelways::Idle && (same(r.fromX,r.fromY) || same(r.toX,r.toY))) return;
    if(st.on && same(st.townX,st.townY)) return;
    const double dx=camX-yard.x,dy=camY-yard.y;
    if(dx*dx+dy*dy>200.0*200.0) return;
    Pose p; p.x=yard.x; p.y=yard.y; p.z=yard.z; p.hx=yard.hx; p.hy=yard.hy; p.lamp=night; p.driver=false;
    wagon(g,view,tint,p);
}
}
