// 2.2.39 mid-air traversal, drawn (AirWays.h, notes2239\air-traversal.md). Included by
// GameControllerRender.cpp inside namespace cube, after GrapnelDraw.inl. Built from the unit cube like the
// cliff hook's cord: Alpha's chunky shapes, lit by the light of the block they hang in.
//   - a rope ladder: two rope rails down the face, plank rungs every half block, ties to the lip's stakes;
//   - an old stone lift: the slab (a mossy rim, a pale inlay), two iron chains to the lintel, and a timber
//     drum on the lintel that turns while the slab moves;
//   - a zipline: the sagging cord in short pieces, and its iron runner with a wooden grip (parked at the
//     high post, or over the local rider's hands);
//   - the streak particle (StreakPart): a pale stretched cube along its heading, fading and thinning.
// GameControllerRender.cpp includes this inside its anonymous namespace, hence a namespace of its own.
namespace airways_draw {
using namespace ::cube::airways;
struct Brush {
    GameController &g;
    const plasma::Matrix<float> &view;
    plasma::Vector<4,float> tint;
    float ox, oy;      // where the zone's corner is drawn
    float light=1.f;
    void paint(const plasma::Vector<4,float> &c) {
        g.m_shader->setMaterialColor(plasma::Vector<4,float>(c[0],c[1],c[2],light)*tint);
    }
    void box(const Vec3 &centre,const Vec3 &size,float yaw,float pitch,const plasma::Vector<4,float> &c) {
        plasma::Matrix<float> m; m.identity();
        m.translate(ox+centre[0],oy+centre[1],centre[2]);
        m.rotateZ(yaw); m.rotateX(pitch);
        m.scale(size[0],size[1],size[2]); m.translate(-.5f,-.5f,-.5f);
        paint(c); g.m_shader->setMatrices(m,view,g.m_projectionMatrix); g.m_cubeSprite->draw();
    }
    void bar(const Vec3 &a,const Vec3 &b,float width,const plasma::Vector<4,float> &c) {
        const Vec3 d=b-a;
        const float length=d.length();
        if(length<.01f) return;
        plasma::Matrix<float> m; m.identity();
        m.translate(ox+a[0],oy+a[1],a[2]);
        m.rotateZ(std::atan2(-d[0],d[1])*57.29578f);
        m.rotateX(std::atan2(d[2],std::sqrt(d[0]*d[0]+d[1]*d[1]))*57.29578f);
        m.scale(width,length,width); m.translate(-.5f,0.f,-.5f);
        paint(c); g.m_shader->setMatrices(m,view,g.m_projectionMatrix); g.m_cubeSprite->draw();
    }
    void lightAt(int x,int y,int z) {
        light=std::clamp(g.m_world.cubeLight(x,y,z,nullptr,0)/255.f,.22f,1.f);
    }
};

inline void drawLadder(Brush &b,const Way &l,int bx,int by) {
    const plasma::Vector<4,float> rope(.64f,.52f,.34f,1.f),plank(.56f,.41f,.26f,1.f),dark(.47f,.34f,.21f,1.f);
    const Vec3 out(float(l.ox),float(l.oy),0.f),side(-float(l.oy),float(l.ox),0.f);
    const Vec3 face(float(l.x-bx)+.5f-out[0]*.5f,float(l.y-by)+.5f-out[1]*.5f,0.f);
    b.lightAt(l.x,l.y,(l.z+l.z1)/2);
    const float bottom=float(l.z)-.05f,top=float(l.z1)+.15f;
    const float yaw=std::atan2(side[1],side[0])*57.29578f;
    for(float s:{-.36f,.36f}) {
        const Vec3 rail=face+out*.11f+side*s;
        b.bar(rail+Vec3(0,0,bottom),rail+Vec3(0,0,top),.07f,rope);
        // Over the lip to its stake.
        b.bar(rail+Vec3(0,0,top),face-out*.5f+side*(s>0?1.f:-1.f)+Vec3(0,0,float(l.z1)+.75f),.06f,rope);
    }
    int n=0;
    for(float h=bottom+.35f;h<top-.08f;h+=.56f,++n)
        b.box(face+out*.12f+Vec3(0,0,h),Vec3(.80f,.11f,.09f),yaw,0.f,(n%3==1)?dark:plank);
}
inline void drawLift(Brush &b,const World &w,const Way &l,int bx,int by) {
    const plasma::Vector<4,float> stone(.55f,.54f,.50f,1.f),moss(.45f,.51f,.37f,1.f),inlay(.70f,.78f,.76f,1.f),
        iron(.33f,.33f,.35f,1.f),wood(.47f,.35f,.22f,1.f),band(.38f,.37f,.36f,1.f);
    float h,v;
    liftPhase(w,l,h,v);
    const Vec3 out(float(l.ox),float(l.oy),0.f),side(-float(l.oy),float(l.ox),0.f);
    const Vec3 centre(float(l.x-bx)+1.5f,float(l.y-by)+1.5f,0.f);
    b.lightAt(l.x+1,l.y+1,int(h)+1);
    b.box(centre+Vec3(0,0,h-.27f),Vec3(2.92f,2.92f,.5f),0.f,0.f,stone);
    for(float s:{-1.40f,1.40f}) {
        b.box(centre+Vec3(s,0,h-.01f),Vec3(.12f,2.92f,.06f),0.f,0.f,moss);
        b.box(centre+Vec3(0,s,h-.01f),Vec3(2.92f,.12f,.06f),0.f,0.f,moss);
    }
    b.box(centre+Vec3(0,0,h+.003f),Vec3(.62f,.62f,.02f),45.f,0.f,inlay);
    // The chains run from the slab's outer edge to the lintel.
    const float lintel=float(l.z1)+3.f;
    for(float s:{-1.05f,1.05f}) {
        const Vec3 foot=centre+out*1.25f+side*s;
        b.bar(foot+Vec3(0,0,h),foot+Vec3(0,0,lintel),.08f,iron);
        b.box(foot+Vec3(0,0,h+.08f),Vec3(.22f,.22f,.16f),0.f,0.f,iron);
    }
    // The drum on the lintel turns with the slab (a full turn for each 5.5 blocks of travel).
    const float yaw=std::atan2(side[1],side[0])*57.29578f;
    const float turn=h*65.f;
    b.lightAt(l.x+1,l.y+1,l.z1+4);
    const Vec3 drum=centre+out*1.f+Vec3(0,0,lintel+1.45f);
    for(float a:{0.f,45.f}) b.box(drum,Vec3(3.1f,.72f,.72f),yaw,turn+a,wood);
    for(float s:{-1.2f,1.2f}) b.box(drum+side*s,Vec3(.16f,.82f,.82f),yaw,turn,band);
}
inline void drawLine(Brush &b,const Way &l,int bx,int by,bool ridden,float t) {
    const plasma::Vector<4,float> cord(.58f,.47f,.31f,1.f),iron(.40f,.40f,.42f,1.f),grip(.52f,.38f,.23f,1.f);
    const Vec3 a=linePoint(l,0.f,bx,by),e=linePoint(l,1.f,bx,by);
    const float span=(e-a).length();
    const Vec3 mid=linePoint(l,.5f,bx,by);
    b.lightAt(bx+int(mid[0]),by+int(mid[1]),int(mid[2]));
    const int n=(std::max)(10,int(span/1.2f));
    Vec3 last=a;
    for(int i=1;i<=n;++i) {
        const Vec3 next=linePoint(l,float(i)/float(n),bx,by);
        b.bar(last,next,.06f,cord);
        last=next;
    }
    const float at=ridden?t:.012f;
    const Vec3 p=linePoint(l,at,bx,by);
    Vec3 dir=linePoint(l,(std::min)(1.f,at+.02f),bx,by)-linePoint(l,(std::max)(0.f,at-.02f),bx,by);
    const float yaw=std::atan2(-dir[0],dir[1])*57.29578f;
    b.box(p+Vec3(0,0,.02f),Vec3(.22f,.36f,.22f),yaw,0.f,iron);
    b.bar(p,p-Vec3(0,0,.56f),.045f,cord);
    b.box(p-Vec3(0,0,.58f),Vec3(.62f,.08f,.08f),yaw,0.f,grip);
}
inline void draw(GameController &g,const plasma::Matrix<float> &view,const plasma::Vector<4,float> &tint) {
    if(!g.m_player || !active(g.m_world)) return;
    const auto &cam=g.m_cameraPosition;
    const int cx=int(cam[0])/256,cy=int(cam[1])/256;
    const auto &r=ride();
    bool drew=false;
    for(int zx=cx-1;zx<=cx+1;++zx) for(int zy=cy-1;zy<=cy+1;++zy) {
        const Zone *z=g.m_world.zone(zx,zy);
        if(!z || z->m_airWays.empty()) continue;
        const int bx=zx*256,by=zy*256;
        Brush b{g,view,tint,float(Fixed(bx)+g.m_drawOriginX),float(Fixed(by)+g.m_drawOriginY)};
        const float camX=float(cam[0]-Fixed(bx)),camY=float(cam[1]-Fixed(by));
        for(size_t i=0;i<count(z->m_airWays);++i) {
            const Way l=way(z->m_airWays,i);
            float ax=float(l.x-bx),ay=float(l.y-by);
            if(l.kind==Line) { const Vec3 m=linePoint(l,.5f,bx,by); ax=m[0]; ay=m[1]; }
            const float reach=l.kind==Line?150.f:110.f;
            if((ax-camX)*(ax-camX)+(ay-camY)*(ay-camY)>reach*reach) continue;
            drew=true;
            if(l.kind==Ladder) drawLadder(b,l,bx,by);
            else if(l.kind==Lift) drawLift(b,g.m_world,l,bx,by);
            else if(l.kind==Line) drawLine(b,l,bx,by,r.kind==Line && r.zx==zx && r.zy==zy && r.index==i,r.t);
        }
    }
    if(drew) { g.m_shader->setMaterialColor({1,1,1,1}); g.m_shader->setAlpha(1.f); }
}
inline bool drawParticle(GameController &g,const Particle &p,const plasma::Matrix<float> &view,const plasma::Vector<4,float> &tint) {
    if(p.type!=StreakPart) return false;
    const float t=std::clamp(float(p.age)/float((std::max)(1,p.lifetime)),0.f,1.f);
    float alpha=p.color[3]*std::pow(1.f-t,1.5f);
    const float size=p.size*(1.f-.55f*t);
    const Vec3 drawn(float(p.position[0]+g.m_drawOriginX),float(p.position[1]+g.m_drawOriginY),float(p.position[2]));
    // Gone as the camera comes within its own length (never a pale wash over the screen).
    const float d=Vec3(p.position-g.m_cameraPosition).length();
    alpha*=std::clamp((d-.6f)/1.4f,0.f,1.f);
    if(alpha<=.01f || size<=.005f) return true;
    const Vec3 &h=p.rotation;
    const float light=std::clamp(g.m_world.cubeLight(int(p.position[0]),int(p.position[1]),int(p.position[2]),nullptr,0)/255.f,.3f,1.f);
    plasma::Matrix<float> m; m.identity();
    m.translate(drawn[0],drawn[1],drawn[2]);
    m.rotateZ(std::atan2(-h[0],h[1])*57.29578f);
    m.rotateX(std::asin(std::clamp(h[2],-1.f,1.f))*57.29578f);
    m.scale(size*.75f,size*(3.4f-1.2f*t),size*.75f); m.translate(-.5f,-.5f,-.5f);
    g.m_shader->setAlpha(alpha);
    g.m_shader->setMaterialColor(plasma::Vector<4,float>(p.color[0],p.color[1],p.color[2],light)*tint);
    g.m_shader->setMatrices(m,view,g.m_projectionMatrix); g.m_cubeSprite->draw();
    g.m_shader->setAlpha(1.f);
    return true;
}
}
