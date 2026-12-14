// A bounded, client-local record of visible steps. This never writes decals to
// the voxel database. Preserve the last few impressions on each patch of moss.
namespace glade {
using Foot=plasma::Vector<3,Fixed>;
struct Step { Foot p; unsigned when; float yaw; int mark; };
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
        const unsigned ttl=wet?6800u:night(w.m_time)?130000u:1100000u;
        auto &marks=t.prints;
        marks.erase(std::remove_if(marks.begin(),marks.end(),[&](const Step &s){
            return now-s.when>ttl && !dusk(w.m_time);
        }),marks.end());
        for(auto &pair:w.m_creatures){
            auto *c=pair.second;
            if(!c)continue;
            auto &e=c->m_entityData;
            int k=kind(e.questZone[2]);
            if(e.hp<=0 || (k<0 && e.hostilityType!=HostilityPlayer && e.hostilityType!=HostilityPet))continue;
            if(plasma::Vector<3,float>(e.position-origin).squaredLength()>62*62)continue;
            if(e.binaryToggles.gliding || e.binaryToggles.climbing || e.currentAbility==AbilitySailBoat)continue;
            auto it=t.last.emplace(pair.first,e.position);
            if(it.second)continue;
            auto &prev=it.first->second;
            auto d=plasma::Vector<3,float>(e.position-prev);
            float dist=d[0]*d[0]+d[1]*d[1];
            if(dist<.77f)continue;
            prev=e.position;
            if(dist>64.f || std::abs(d[2])>2.5f)continue;
            int sx=int(e.position[0]),sy=int(e.position[1]),f=int(e.position[2]-Fixed(.5f*e.appearance.size[2]));
            int bottom=f-2;
            while(f>=bottom && !w.getBlock(sx,sy,f,nullptr).isSolid())--f;
            if(f<bottom)continue;
            int mat=w.getBlock(sx,sy,f,nullptr).blockType();
            if(mat!=BlockGrass && mat!=BlockWet && mat!=BlockLeaves)continue;
            if(mat==BlockLeaves && k!=Pond)continue;
            int mark=e.hostilityType==HostilityPet?5:e.hostilityType==HostilityPlayer?0:
                k==Hare || k==LongHare?1:k==Fawn||k==Stag||k==Doe?2:k==False?3:4;
            Foot p=e.position;p[2]=Fixed(f+1)+.025f;
            // A flooded shelf carries the imprint at its waterline.
            if(w.getBlock(sx,sy,f+1,nullptr).blockType()==BlockWater)p[2]+=Fixed(1);
            marks.erase(std::remove_if(marks.begin(),marks.end(),[&](const Step &s){
                return plasma::Vector<3,float>(p-s.p).squaredLength()<.25f;
            }),marks.end());
            marks.push_back({p,now,float(std::atan2(-d[0],d[1])*57.29578f),mark});
        }
        if(marks.size()>256)marks.erase(marks.begin(),marks.end()-256);
    }
    auto draw=[&](const Foot &p,int mark,float scale,float yaw,float shine){
        int model=art('p',mark);
        Sprite *s=model<0?nullptr:w.m_spriteManager.sprite(model);
        if(!s || !g.isSphereVisible(p,1.f,68.f))return;
        plasma::Matrix<float> m;m.identity();
        m.translate(float(p[0]+g.m_drawOriginX),float(p[1]+g.m_drawOriginY),float(p[2]));
        m.rotateZ(yaw);m.scale(scale,scale,.028f);
        m.translate(-.5f*s->sizeX(),-.5f*s->sizeY(),0);
        g.m_shader->setMatrices(m,view,g.m_projectionMatrix);
        g.m_shader->setMaterialColor(plasma::Vector<4,float>(.42f+.48f*shine,.52f+.57f*shine,.49f+.77f*shine,.65f+.35f*shine));
        s->draw();
    };
    for(size_t i=0;i<t.prints.size();++i){
        auto &s=t.prints[i];float age=float(now-s.when);
        float shine=night(w.m_time)?ease(1.f-age/(rain>.1f?5600.f:24000.f)):0.f;
        if(dusk(w.m_time)) {
            float wave=(w.m_time-Sunset*Hour)/3600000.f-float(i)/float(t.prints.size());
            shine=std::max(shine,ease(wave*16)*ease((1-wave)*2));
        }
        draw(s.p,s.mark,s.mark==5?.064f:.083f,s.yaw,shine);
    }
    // The submerged stone road is also legible if nobody crossed recently.
    int zx=int(origin[0])/256,zy=int(origin[1])/256;
    auto *zone=w.zone(zx,zy);
    if(!zone || !night(w.m_time))return;
    for(auto *s:zone->m_lateSpawns){
        if(!s || kind(s->questZone[2])!=Pond || s->position[0]!=Fixed(s->questZone[0])+.5f)continue;
        for(int j=-25;j<=25;j+=2) {
            int x=s->questZone[0]+int(std::sin(j*.17f)*5),y=s->questZone[1]+j;
            int f=int(s->position[2])-1;
            if(w.getBlock(x,y,f,nullptr).blockType()!=BlockWater)continue;
            draw(Foot(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(f+1)+.04f),2,.098f,0.f,.78f+.2f*std::sin(now*.002f-j*.24f));
        }
        break;
    }
}
}
