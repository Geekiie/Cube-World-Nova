// A bounded, client-local record of visible steps. This never writes decals to
// the voxel database. Preserve the last few impressions on each patch of moss.
namespace glade {
using Foot=plasma::Vector<3,Fixed>;
struct Step { Foot p; unsigned when; float yaw; };
struct Trail {
    unsigned epoch=0,clock=0;
    int seed=0,day=0;
    std::vector<Step> prints;
    std::map<long long,Foot> last;
};
static void impressions(GameController &g,const plasma::Matrix<float> &view,float rain){
    static Trail t;
    World &w=g.m_world;
    if(!g.m_player || !w.m_livingGeography || g.m_mapOpen)return;
    const auto &origin=g.m_player->m_entityData.position;
    const unsigned now=unsigned(w.m_clock),epoch=g.m_travelerEpoch.load();
    if(t.seed!=w.m_generationSeed || t.epoch!=epoch || now-t.clock>20000u || w.m_day-t.day>1) {
        t=Trail{};t.seed=w.m_generationSeed;t.epoch=epoch;
    }
    auto area=at(w.m_generationSeed,int(origin[0]),int(origin[1]));
    if(!area || float(origin[2])<1.f)return;
    auto d=passage(w,int(origin[0]),int(origin[1]));
    if(d.site!=Wild && g.m_cubeSprite){
        const Foot center(Fixed(d.x)+Fixed(d.u+.5f),Fixed(d.y)+Fixed(d.v+.5f),Fixed(d.floor)+Fixed(d.h));
        auto beam=[&](float x,float y,float z,float a,float b,float h,int c) {
            plasma::Matrix<float> m;m.identity();
            m.translate(float(center[0]+g.m_drawOriginX)+x-a*.5f,float(center[1]+g.m_drawOriginY)+y-b*.5f,float(center[2])+z);
            m.scale(a,b,h);g.m_shader->setMatrices(m,view,g.m_projectionMatrix);
            g.m_shader->setMaterialColor({float((c>>16)&255)/255.f,float((c>>8)&255)/255.f,float(c&255)/255.f,1.f});
            g.m_cubeSprite->draw();
        };
        const bool star=d.site==SkyHall;
        const float pitch=2.f*d.halfY/7;
        for(int i=-3;i<=3;++i)beam(0,i*pitch,-.38f,2*d.halfX,pitch-.012f,.38f,
             star?(std::abs(i)==3?0xe0ab48:0x88c7de):i%2?0xa46533:0x8b532a);
        for(int sign:{-1,1}) {
            beam(0,sign*.78f,-.62f,2*d.halfX-.3f,.31f,.24f,star?0x90713e:0x4e3527);
            if(d.site==Mill)beam(0,sign*1.33f,0,.15f,.15f,6.99f-d.h,0x795034);
            else if(star)beam(0,0,sign<0?-.93f:-1.26f,sign<0?1.9f:1.1f,sign<0?1.9f:1.1f,.32f,0xc7ddf4);
            else {
                beam(0,sign*1.33f,0,2.85f,.18f,.23f,0x512c20);
                beam(sign*1.2f,sign*1.33f,.23f,.14f,.14f,1.2f,0x5f3933);
                beam(sign*1.2f,sign*1.33f,1.43f,.31f,.31f,.34f,0xffbc5b);
            }
        }
        g.m_shader->setMaterialColor({1.f,1.f,1.f,1.f});
    }
    if(now-t.clock>=88u){
        t.day=w.m_day;t.clock=now;
        if(t.last.size()>160)t.last.clear();
        const bool wet=rain>.15f;
        const unsigned ttl=wet?3600u:10500u;
        auto &marks=t.prints;
        marks.erase(std::remove_if(marks.begin(),marks.end(),[&](const Step &s){
            return now-s.when>ttl;
        }),marks.end());
        for(auto &pair:w.m_creatures){
            auto *c=pair.second;
            if(!c)continue;
            auto &e=c->m_entityData;
            int k=kind(e.questZone[2]);
            // Ordinary prints come from FootTrail. Moon moss only reveals
            // the deer trail at twilight, never the player, pets or flyers.
            if(!dusk(w.m_time) || e.hp<=0 || e.hostilityType==HostilityPet ||
               e.hostilityType==HostilityPlayer || !(e.flags&(1<<CreatureFlagOnGround)) ||
               (k!=Fawn && k!=Stag && k!=Doe && k!=False))continue;
            if(plasma::Vector<3,float>(e.position-origin).squaredLength()>62*62)continue;
            if(e.binaryToggles.gliding || e.binaryToggles.climbing || e.currentAbility==AbilitySailBoat)continue;
            auto it=t.last.emplace(pair.first,e.position);
            if(it.second)continue;
            auto &prev=it.first->second;
            auto d=plasma::Vector<3,float>(e.position-prev);
            float dist=d[0]*d[0]+d[1]*d[1];
            if(dist<5.25f)continue;
            prev=e.position;
            if(dist>64.f || std::abs(d[2])>2.5f)continue;
            int sx=int(e.position[0]),sy=int(e.position[1]),f=int(e.position[2]-Fixed(.5f*e.appearance.size[2]));
            int bottom=f-2;
            while(f>=bottom && !w.getBlock(sx,sy,f,nullptr).isSolid())--f;
            if(f<bottom)continue;
            int mat=w.getBlock(sx,sy,f,nullptr).blockType();
            if(mat!=BlockGrass || w.getBlock(sx,sy,f+1,nullptr).blockType()!=BlockAir)continue;
            Foot p=e.position;p[2]=Fixed(f+1)+.012f;
            marks.erase(std::remove_if(marks.begin(),marks.end(),[&](const Step &s){
                return plasma::Vector<3,float>(p-s.p).squaredLength()<.25f;
            }),marks.end());
            marks.push_back({p,now,float(std::atan2(-d[0],d[1])*57.29578f)});
        }
        if(marks.size()>24)marks.erase(marks.begin(),marks.end()-24);
    }
    // Two small tapered toes instead of an unlit sprite-sized square.
    if(!g.m_cubeSprite)return;
    auto draw=[&](const Foot &p,float yaw,float visibility) {
        if(visibility<=.03f || !g.isSphereVisible(p,.45f,46.f))return;
        const float size=std::sqrt(visibility);
        g.m_shader->setMaterialColor({.21f,.37f,.25f,1.f});
        for(int sign:{-1,1}) {
            plasma::Matrix<float> m;m.identity();
            m.translate(float(p[0]+g.m_drawOriginX),float(p[1]+g.m_drawOriginY),float(p[2]));
            m.rotateZ(yaw);m.translate(sign*.073f*size,0.f,0.f);
            m.rotateZ(sign*13.f);m.scale(.108f*size,.215f*size,.012f);
            m.translate(-.5f,-.5f,0.f);
            g.m_shader->setMatrices(m,view,g.m_projectionMatrix);
            g.m_cubeSprite->draw();
        }
    };
    for(auto &s:t.prints)
        draw(s.p,s.yaw,ease((1.f-float(now-s.when)/(rain>.15f?3600.f:10500.f))*2.f));
    g.m_shader->setMaterialColor({1.f,1.f,1.f,1.f});
    // The submerged stone road is also legible if nobody crossed recently.
    int zx=int(origin[0])/256,zy=int(origin[1])/256;
    auto *zone=w.zone(zx,zy);
    if(!zone || !night(w.m_time))return;
    for(auto *s:zone->m_lateSpawns){
        if(!s || kind(s->questZone[2])!=Pond || s->position[0]!=Fixed(s->questZone[0])+.5f)continue;
        for(int j=-24;j<=24;j+=4) {
            int x=s->questZone[0]+int(std::sin(j*.17f)*5),y=s->questZone[1]+j;
            int f=int(s->position[2])-1;
            if(w.getBlock(x,y,f,nullptr).blockType()!=BlockWater)continue;
            draw(Foot(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(f+1)+.018f),0.f,.73f+.15f*std::sin(now*.002f-j*.24f));
        }
        break;
    }
    g.m_shader->setMaterialColor({1.f,1.f,1.f,1.f});
}
}
