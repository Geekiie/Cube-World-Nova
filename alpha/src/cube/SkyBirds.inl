// 2.2.222g (the player: "Add birds flying around in this main menu and also add birds flying around in the
// game too, high up. They can also land on trees and stuff, they should be really small and not be
// like enemies you can hurt, just birds flying around and hanging out"): small flocks of the frame's
// own, drawn here and known to nothing else. They are not creatures: nothing targets them, the host
// never hears of them and a save holds none. A flock crosses the country well above the ground, now
// and then circles a place for a while, and there its birds drop one by one onto a treetop (or a roof
// or a rock), sit, look about and lift off again; a bird on its perch leaves when someone walks up.
// By night none set out. Included by WollayLegendDraw.cpp (Form).
namespace sky_birds {
struct Bird {
    float phase=0,phase2=0,radius=8,rate=.5f,flap=14;
    int state=0;          // 0 flying, 1 coming down, 2 perched, 3 lifting off
    float blend=1;        // 1 with the flock, 0 on the perch
    float pace=.3f;       // the descent's share of the way a second
    double perch[3]={}; float perchYaw=0,rest=0;
    double last[3]={}; float yaw=0; bool placed=false;
};
struct Flock {
    bool alive=false;
    // Patch 716 (the player: "Birds flying in the sky are super glitchy they keep juttering around"): where a
    // flock and its birds are is kept in doubles. A float holds a world coordinate of eight million blocks
    // only to the half or whole block, so every bird moved in block-sized jerks.
    double x=0,y=0;
    float ground=0,height=60,heading=0,turn=0,speed=6,age=0;
    bool groundKnown=false;
    int kind=0,count=0,formation=0;
    bool circling=false; float change=30;
    Bird birds[7];
};
enum { Flocks=4 };
struct Sky {
    Flock flocks[Flocks];
    long long tick=0;
    unsigned seed=0x9E3779B9u;
    float next=4;
    unsigned world=0,lastPassage=0; bool menu=false;
};
inline Sky &sky() { static Sky s; return s; }
inline float roll(Sky &s) { // 0..1
    s.seed^=s.seed<<13; s.seed^=s.seed>>17; s.seed^=s.seed<<5;
    return float(s.seed&0xffffff)/float(0x1000000);
}
inline float between(Sky &s,float a,float b) { return a+(b-a)*roll(s); }
// The top block of a column, and whether the zone holds it yet.
inline bool top(World &w,int x,int y,int &z,int &type) {
    Field *field=w.getField(x,y);
    if(!field || field->m_size<=0 || !field->m_blocks)return false;
    for(int i=field->m_size-1;i>=0;--i) {
        const int t=field->m_blocks[i].blockType();
        if(t!=BlockAir) { z=field->m_baseZ+i; type=t; return true; }
    }
    return false;
}
inline double blocks(const Fixed &f) { return double(f.raw)/65536.0; }
inline void where(const Flock &f,const Bird &b,double out[3]) {
    if(f.formation) {
        // The closest country sees pairs following a lead bird. Longer
        // journeys can turn up a slant, a streamer, two wings or a braid.
        const int i=int(&b-f.birds);
        const float side=(i%2==1?1.f:-1.f),rank=float((i+1)/2);
        float along=-3.4f*rank, across=side*rank*3.1f;
        float rise=1.5f*std::sin(f.age*.84f-i*.4f);
        switch(f.formation) {
        case 2: along=-2.6f*i; across=2.5f*(i-2); break;
        case 3: along=-3.4f*i; across=5.f*std::sin(.65f*f.age-i*.7f); break;
        case 4: across=side*(2.f+rank*(2.f+1.4f*std::cos(f.age*.7f))); break;
        case 5: {
            const float wave=f.age*.52f-rank*.62f;
            along=-4.6f*rank;
            across=i?side*6.f*std::cos(wave):0.f;
            rise+=i?side*3.5f*std::sin(wave):0.f;
            break;
        }
        }
        const float dx=std::cos(f.heading),dy=std::sin(f.heading);
        out[0]=f.x+double(dx*along-dy*across);
        out[1]=f.y+double(dy*along+dx*across);
        out[2]=double(f.ground+f.height+rise+.4f*std::sin(f.age+b.phase));
        return;
    }
    const float t=f.age*b.rate;
    out[0]=f.x+double(std::cos(t+b.phase)*b.radius);
    out[1]=f.y+double(std::sin(t*.83f+b.phase2)*b.radius*.8f);
    out[2]=double(f.ground+f.height+std::sin(t*1.7f+b.phase)*2.5f+b.phase2);
}
inline void launch(Sky &s,Flock &f,double cx,double cy,bool menu) {
    f=Flock();
    f.alive=true;
    const float bearing=between(s,0,6.2831853f),apart=menu?between(s,70,150):between(s,150,200);
    const float fromX=std::cos(bearing)*apart,fromY=std::sin(bearing)*apart;
    f.x=cx+double(fromX); f.y=cy+double(fromY);
    // Bound for somewhere near the viewer, so the flock passes by rather than straight overhead.
    const float tx=between(s,-60,60),ty=between(s,-60,60);
    f.heading=std::atan2(ty-fromY,tx-fromX);
    f.speed=between(s,4.5f,7.5f);
    f.height=between(s,38,78);
    f.kind=int(roll(s)*3)%3;
    f.count=3+int(roll(s)*5)%5;
    f.change=between(s,18,45);
    for(int i=0;i<f.count;++i) {
        Bird &b=f.birds[i];
        b.phase=between(s,0,6.2831853f); b.phase2=between(s,0,6.2831853f);
        b.radius=between(s,4,13); b.rate=between(s,.35f,.7f)*(roll(s)<.5f?-1.f:1.f); b.flap=between(s,12,17);
    }
}
// Use a normal flock slot and the same height tracking as local songbirds.
// The crossing is a visual event only, without a creature or simulation tick.
inline void passage(const World &w,Sky &s,Flock &f,double cx,double cy) {
    if(!w.m_livingGeography || w.m_marketTerritories<7)return;
    const auto flight=crown_trail::passage(unsigned(w.m_generationSeed),int(cx),int(cy),w.m_day,w.m_time);
    if(!flight.formation || flight.window==s.lastPassage)return;
    s.lastPassage=flight.window;
    f.formation=flight.formation;
    f.heading=float(crown_trail::heading(int(cx),int(cy)));
    const double dx=std::cos(f.heading),dy=std::sin(f.heading);
    const double beside=(roll(s)<.5f?-1.:1.)*between(s,24,48);
    f.x=cx-155.*dx-beside*dy;
    f.y=cy-155.*dy+beside*dx;
    f.speed=between(s,7,10);
    f.height=between(s,30,45);
    f.kind=0;
    f.count=flight.count;
    for(int i=0;i<f.count;++i) {
        f.birds[i].phase=between(s,0,6.2831853f);
        f.birds[i].phase2=between(s,0,6.2831853f);
        f.birds[i].flap=between(s,16,21);
    }
}
inline void step(GameController &g,Sky &s,float dt,double cx,double cy,bool menu,bool day) {
    World &w=g.m_world;
    int living=0;
    for(Flock &f:s.flocks) {
        if(!f.alive)continue;
        const float dx=float(f.x-cx),dy=float(f.y-cy),away=std::sqrt(dx*dx+dy*dy);
        if(away>(menu?230.f:270.f)) { f.alive=false; continue; }
        ++living;
        f.age+=dt;
        f.change-=dt;
        if(!f.formation && f.change<=0) {
            // A flock only settles to circle by day, over land the zone holds.
            f.circling=!f.circling && day && f.groundKnown && away<(menu?150.f:120.f);
            f.change=f.circling?between(s,28,50):between(s,25,60);
        }
        if(!day)f.circling=false;
        f.turn+=between(s,-.5f,.5f)*dt; f.turn=std::clamp(f.turn,-.18f,.18f);
        float turn=f.formation?0.f:f.turn;
        if(menu && away>150.f) { // the title's flocks stay about the lookout
            const float home=std::atan2(-dy,-dx);
            float d=home-f.heading; while(d>3.14159265f)d-=6.2831853f; while(d<-3.14159265f)d+=6.2831853f;
            turn=std::clamp(d,-.5f,.5f);
        }
        f.heading+=turn*dt;
        const float speed=f.speed*(f.circling?.12f:1.f);
        f.x+=double(std::cos(f.heading)*speed*dt); f.y+=double(std::sin(f.heading)*speed*dt);
        int z=0,type=0;
        if(top(w,int(f.x),int(f.y),z,type)) {
            const float ground=float((std::max)(z,0));
            if(!f.groundKnown) { f.ground=ground; f.groundKnown=true; }
            // The flock eases over the country below it: it rides a hill, and does not hop for each tree.
            else f.ground+=std::clamp((ground-f.ground)*(std::min)(1.f,dt*.35f),-3.f*dt,3.f*dt);
        }
        for(int i=0;i<f.count;++i) {
            Bird &b=f.birds[i];
            if(b.state==0) {
                if(f.circling && roll(s)<.06f*dt) {
                    // A perch near the circle: a treetop first, another top now and then.
                    for(int tries=0;tries<8;++tries) {
                        const int px=int(f.x+between(s,-24,24)),py=int(f.y+between(s,-24,24));
                        int pz=0,pt=0;
                        if(!top(w,px,py,pz,pt) || pz<=0 || pt==BlockWater)continue;
                        if(pt!=BlockLeaves && pt!=BlockTree && roll(s)>.2f)continue;
                        b.perch[0]=px+.5; b.perch[1]=py+.5; b.perch[2]=pz+1.;
                        double at[3]; where(f,b,at);
                        const float gx=float(at[0]-b.perch[0]),gy=float(at[1]-b.perch[1]),gz=float(at[2]-b.perch[2]);
                        b.pace=1.f/(std::max)(3.f,std::sqrt(gx*gx+gy*gy+gz*gz)/8.f);
                        b.state=1;
                        break;
                    }
                }
            } else if(b.state==1) {
                b.blend-=b.pace*dt;
                if(b.blend<=0) { b.blend=0; b.state=2; b.rest=between(s,8,26); b.perchYaw=b.yaw; }
            } else if(b.state==2) {
                b.rest-=dt;
                const float fx=float(f.x-b.perch[0]),fy=float(f.y-b.perch[1]);
                bool leave=b.rest<=0 || fx*fx+fy*fy>60.f*60.f || !day;
                int pz=0,pt=0;
                if(!top(w,int(b.perch[0]),int(b.perch[1]),pz,pt) || pz+1!=int(b.perch[2]))leave=true; // the perch went
                if(!menu && g.m_player) {
                    const auto &p=g.m_player->m_entityData.position;
                    const float ux=float(blocks(p[0])-b.perch[0]),uy=float(blocks(p[1])-b.perch[1]),uz=float(blocks(p[2])-b.perch[2]);
                    if(ux*ux+uy*uy+uz*uz<7.f*7.f)leave=true;
                }
                if(leave)b.state=3;
            } else {
                b.blend+=dt/3.5f;
                if(b.blend>=1) { b.blend=1; b.state=0; }
            }
        }
    }
    s.next-=dt;
    const int wanted=menu?3:2;
    if(day && living<wanted && s.next<=0) {
        for(Flock &f:s.flocks) if(!f.alive) {
            launch(s,f,cx,cy,menu);
            if(!menu)passage(w,s,f,cx,cy);
            break;
        }
        s.next=menu?between(s,3,10):between(s,15,50);
    }
}
inline void draw(GameController &g,const Matrix &view) {
    if(!g.m_player || g.m_drawPlayerOnly)return;
    World &w=g.m_world;
    Sky &s=sky();
    const bool menu=menu_backdrop::live().load();
    if(menu && (!menu_backdrop::settled(w) || menu_backdrop::lastShot().focus[2].raw==0 || g.m_waitNode->isVisible()))return;
    // The frame's length from the fine clock: GetTickCount64 steps about every 16 ms, so at a high frame
    // rate a frame was either no time long or two frames long.
    LARGE_INTEGER count,rate;
    QueryPerformanceCounter(&count); QueryPerformanceFrequency(&rate);
    const long long tick=count.QuadPart;
    float dt=s.tick && rate.QuadPart>0?float(double(tick-s.tick)/double(rate.QuadPart)):0.f;
    s.tick=tick;
    if(s.world!=unsigned(w.m_generationSeed) || s.menu!=menu || dt>3.f) { // another world, or a long pause
        for(Flock &f:s.flocks)f.alive=false;
        if(s.world!=unsigned(w.m_generationSeed) || s.menu!=menu)s.lastPassage=0;
        s.world=unsigned(w.m_generationSeed); s.menu=menu; s.next=menu?1.5f:between(s,6,20); dt=0;
    }
    dt=(std::min)(dt,.1f);
    const float hour=float(w.m_time)/3600000.f;
    const bool day=menu || (hour>5.5f && hour<19.5f);
    double cx=blocks(g.m_cameraPosition[0]),cy=blocks(g.m_cameraPosition[1]);
    if(menu) { const auto focus=menu_backdrop::lastShot().focus; cx=blocks(focus[0]); cy=blocks(focus[1]); }
    step(g,s,dt,cx,cy,menu,day);
    static const int crow=SpriteCrowBody,gull=SpriteSeagullBody;
    const double ex=blocks(g.m_cameraPosition[0]),ey=blocks(g.m_cameraPosition[1]),ez=blocks(g.m_cameraPosition[2]);
    for(Flock &f:s.flocks) {
        if(!f.alive)continue;
        const int sprite=f.kind==1?crow:gull;
        // A gull, a crow, and a brown songbird in the gull's shape.
        const Color feather=f.formation?Color(.28f,.39f,.51f,1.f):f.kind==0?Color(1.f,1.f,1.f,1.f):f.kind==1?Color(.5f,.5f,.56f,1.f):Color(.62f,.47f,.33f,1.f);
        const float size=f.formation?.91f:f.kind==2?.75f:1.f;
        for(int i=0;i<f.count;++i) {
            Bird &b=f.birds[i];
            double fly[3]; where(f,b,fly);
            const float e=b.blend*b.blend*(3.f-2.f*b.blend);
            double at[3];
            for(int k=0;k<3;++k)at[k]=b.perch[k]+(fly[k]-b.perch[k])*double(e);
            if(b.state==0)for(int k=0;k<3;++k)at[k]=fly[k];
            const bool sitting=b.state==2;
            if(!sitting && b.placed && dt>0) {
                // The bird turns toward the way it moves rather than snapping to it each frame.
                const float vx=float(at[0]-b.last[0])/dt,vy=float(at[1]-b.last[1])/dt;
                if(vx*vx+vy*vy>.04f) {
                    float turn=std::atan2(-vx,vy)*57.2957795f-b.yaw;
                    while(turn>180.f)turn-=360.f; while(turn<-180.f)turn+=360.f;
                    b.yaw+=turn*(std::min)(1.f,dt*7.f);
                    if(b.yaw>180.f)b.yaw-=360.f; else if(b.yaw<-180.f)b.yaw+=360.f;
                }
            } else if(!b.placed) {
                b.yaw=(f.heading-1.5707963f)*57.2957795f;
            }
            for(int k=0;k<3;++k)b.last[k]=at[k];
            b.placed=true;
            float yaw=b.yaw,hop=0;
            if(sitting) { // it looks about, and hops now and then
                yaw=b.perchYaw+(std::sin(f.age*.6f+b.phase)>0.f?35.f:-25.f);
                const float beat=std::sin(f.age*1.3f+b.phase2);
                if(beat>.92f)hop=(beat-.92f)*2.f;
            }
            const float ux=float(at[0]-ex),uy=float(at[1]-ey),uz=float(at[2]-ez),apart=ux*ux+uy*uy+uz*uz;
            Form form(g,view,Pos(Fixed(at[0]),Fixed(at[1]),Fixed(at[2]+double(hop))),yaw);
            const float n=size;
            form.part(sprite,0,0,.14f*n,.26f*n,.6f*n,.24f*n,feather);
            if(e<.04f)continue; // wings folded on the perch
            // Beats with short glides between them; the wings open as the bird leaves its perch.
            const float t=f.age*b.flap+b.phase;
            const bool glide=b.state==0 && std::sin(f.age*.55f+b.phase2)>.55f;
            const float angle=glide?9.f:38.f*std::sin(t);
            const float span=.52f*n*(std::min)(1.f,e*4.f);
            form.part(sprite,-.1f*n,.04f*n,.2f*n,span,.26f*n,.05f*n,feather,-angle,0,1.f,.5f);
            form.part(sprite,.1f*n,.04f*n,.2f*n,span,.26f*n,.05f*n,feather,angle,0,0.f,.5f);
            if(f.formation && apart<90.f*90.f) {
                form.part(sprite,0,.16f*n,.08f*n,.21f*n,.21f*n,.12f*n,Color(.88f,.57f,.24f,1.f));
                for(int side:{-1,1})
                    form.part(sprite,side*.11f*n,-.42f*n,.16f*n,.08f*n,.4f*n,.05f*n,feather);
            } else if(apart<90.f*90.f)form.part(sprite,0,-.4f*n,.16f*n,.18f*n,.26f*n,.05f*n,feather); // the tail
        }
    }
    g.m_shader->setMaterialColor(Color(1.f,1.f,1.f,1.f));
}
}
void drawBirds(GameController &g,const Matrix &view) { sky_birds::draw(g,view); }
