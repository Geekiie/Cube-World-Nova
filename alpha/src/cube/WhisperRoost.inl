// The rook keeps its ordinary perch. The visitors join the end of the native
// spawn table so old deaths and every original resident keep their saved slots.
namespace {
void dressVisitor(Spawn &s,Role r) {
    auto &a=s.appearance;
    const bool hart=r==LanternHart;
    const std::string prefix=hart?"zzzzzzzzzzzzzzzzzzzzzzzzz-roost-hart-":"zzzzzzzzzzzzzzzzzzzzzzzzz-roost-moth-";
    a.chestModel=nova::modelSlot("zz-nova-fieldcraft",prefix+"body.cub",a.chestModel);
    a.headModel=nova::modelSlot("zz-nova-fieldcraft",prefix+"head.cub",a.headModel);
    if(hart) {
        a.feetModel=nova::modelSlot("zz-nova-fieldcraft",prefix+"hoof.cub",a.feetModel);
        a.tailModel=nova::modelSlot("zz-nova-fieldcraft",prefix+"tail.cub",a.tailModel);
        a.headScale*=.86f; a.chestScale*=.83f;a.feetScale*=.88f;a.tailScale*=.76f;
        a.size*=.88f;
    } else {
        a.wingsModel=nova::modelSlot("zz-nova-fieldcraft",prefix+"wing.cub",a.wingsModel);
        a.feetModel=a.tailModel=-1;
        a.size*=1.15f;
        a.wingScale*=1.18f;
    }
}
void roostVoice(ServerUpdates &out,const Pos &where,Role r,float pitch) {
    ServerUpdates::SoundPacket voice;
    voice.position=Vec(where);voice.sound=r==LanternHart?HartVoice:MothVoice;
    voice.pitch=pitch;voice.volume=r==LanternHart?.56f:.47f;
    out.sounds.push_back(voice);
}
void roostDust(ServerUpdates &out,const Pos &where,Role r,int count) {
    const bool hart=r==LanternHart;
    ServerUpdates::ParticlePacket dust;
    dust.type=ParticleLitCube;dust.position=where;dust.count=count;dust.size=hart?.064f:.047f;
    dust.spread=hart?.38f:.70f;dust.acceleration={0,0,hart?.38f:-.28f};
    dust.color=hart?Color(.94f,.77f,.32f,.84f):Color(.77f,.60f,.80f,.82f);
    out.particles.push_back(dust);
}
int roostFoot(World &w,Zone &z,int x,int y,int datum) {
    const int h=woodlandFoot(w,z,x,y);
    if(h<1 || std::abs(h-datum)>6)return -1;
    return h;
}
void flyBriar(World &w,Creature &c,const Creature *guest,const Pos &home,int beat) {
    auto &e=c.m_entityData;
    const float phase=beat*.17f;
    Pos center=home;
    if(guest && distance(guest->m_entityData.position,home)<16.f*16.f) {
        const Pos shift=guest->m_entityData.position-home;
        center[0]+=shift[0]*.32f;center[1]+=shift[1]*.32f;
    }
    const int tx=int(center[0])+int(std::sin(phase)*5.f);
    const int ty=int(center[1])+int(std::cos(phase)*3.f);
    auto *wood=w.zone(tx/256,ty/256);
    if(!wood)return;
    const int h=ground(w,*wood,tx,ty);
    if(h<1)return;
    Pos goal(Fixed(tx)+.5f,Fixed(ty)+.5f,Fixed(h)+2.6f+std::sin(phase*2.f)*.58f);
    Vec d(goal-e.position);const float len=std::sqrt(d.squaredLength());
    if(len<.25f){e.velocity={0,0,0};e.acceleration={0,0,0};return;}
    Vec direction=d*(1.f/len);
    if(w.getBlock(int(e.position[0])+int(direction[0]*2.f),int(e.position[1])+int(direction[1]*2.f),int(e.position[2]),nullptr).isSolid())direction[2]=.94f;
    e.velocity=direction*(std::min)(4.2f,len*1.5f);e.acceleration=direction*4.f;
    e.rotation[2]=std::atan2(-direction[0],direction[1])*57.29578f;
}
void attendRoost(World &w,Zone &z,const std::list<Creature*> &travelers,ServerUpdates &out) {
    auto &a=z.m_ecology;
    if(w.m_client || a.spiritSlot[0]<0 || a.spiritSlot[1]<0)return;
    const Pos home=z.m_spawns[a.first]->position;
    Creature *closest=nullptr;
    bool hushed=false,alarmed=false;float nearest=30.f*30.f;
    float stillDistance=6.f*6.f;
    long long standing=-1;
    for(auto *p:travelers) {
        if(!p || p->m_entityData.hp<=0 || p->m_entityData.hostilityType!=HostilityPlayer)continue;
        const auto &e=p->m_entityData;const float d=distance(home,e.position);
        if(d<nearest){nearest=d;closest=p;}
        if(d>12.f*12.f)continue;
        if((e.currentAbility==AbilitySneak || e.currentAbility==AbilitySit) && e.velocity.squaredLength()<3.f)hushed=true;
        if(d<stillDistance && e.currentAbility==AbilityNone && e.velocity.squaredLength()<.16f) {
            standing=p->m_id;stillDistance=d;
        }
        if(disturbsPerch(e.currentAbility) || (a.book.waryUntil>=w.m_day && d<49.f))alarmed=true;
    }
    if(staysByPerch(a.standingListener,a.standingBeats,standing))hushed=true;
    if(a.flightTicks==0) {
        if(a.restTicks>0){--a.restTicks;return;}
        const Role summoned=listenAtRoost(a.quietTicks,a.disturbance,hushed,alarmed);
        if(summoned!=None) {
            a.spirit=summoned;a.flightTicks=84;a.quietTicks=a.disturbance=0;
            const auto &birth=z.m_spawns[a.spiritSlot[summoned==LanternHart?0:1]]->position;
            roostVoice(out,birth,summoned,1.f);roostDust(out,birth,summoned,8);
        }
        return;
    }
    const Role r=a.spirit;
    const int age=84-a.flightTicks;
    Creature *visitor=w.creatureByID(z.m_spawns[a.spiritSlot[r==LanternHart?0:1]]->creatureId);
    if(visitor && visitor->m_entityData.hp>0) {
        auto &e=visitor->m_entityData;
        if(r==BriarMoth)flyBriar(w,*visitor,closest,home,age);
        else {
            // Come beside a seated listener, lead them back to the rook,
            // then browse the leaves before returning to the tree line.
            Pos goal=e.origin;
            if(age<30 && closest && nearest<15.f*15.f)goal=closest->m_entityData.position+Pos(2,-1,0);
            else if(age<63)goal=home+Pos(-2,1,0);
            if(age>=38 && age<=59 && distance(e.position,goal)<10.f) {
                halt(*visitor);e.currentAbility=AbilityEat;
            } else {
                if(e.currentAbility==AbilityEat)e.currentAbility=AbilityNone;
                walk(w,*visitor,goal,out);
            }
        }
        if(age%5==0)roostDust(out,e.position,r,2);
        if(age==36)roostVoice(out,e.position,r,r==LanternHart?.87f:1.16f);
        if(a.flightTicks==2)roostDust(out,e.position,r,12);
    }
    if(--a.flightTicks==0){a.spirit=None;a.restTicks=35;}
}
}
void seedRoostVisitors(World &w,Zone &z,int level) {
    auto &a=z.m_ecology;
    if(!w.m_livingGeography || a.site!=Roost || a.first<0 || a.count!=1)return;
    const auto &home=z.m_spawns[a.first]->position;
    const int x=int(home[0]),y=int(home[1]),datum=int(home[2]);
    constexpr int clearings[][2]={{6,4},{-5,3},{2,7},{-5,-4},{4,-4},{1,3},{0,0}};
    for(int i=0;i<2;++i) {
        int bx=x,by=y,bz=-1;
        for(int j=0;j<7;++j) {
            const auto &offset=clearings[(j+i*3)%7];
            const int h=roostFoot(w,z,x+offset[0],y+offset[1],datum);
            if(h<1)continue;
            bx=x+offset[0];by=y+offset[1];bz=h;break;
        }
        if(bz<1)continue;
        auto *s=new Spawn;Role r=i==0?LanternHart:BriarMoth;
        s->race=i==0?RaceHorse:RaceBat;s->setName(i==0?"Lantern Hart":"Briar Moth");
        s->hostilityType=HostilityFriendlyNpc;s->spawnRadius=48.f;s->level=(std::max)(1,level);
        s->questZone={z.m_position[0],z.m_position[1],tag(r,Quiet)};
        s->position={Fixed(bx)+.5f,Fixed(by)+.5f,Fixed(bz)+(i==0?0.f:2.f)};
        s->m_behavior=new Stay;a.spiritSlot[i]=int(z.m_spawns.size());z.m_spawns.push_back(s);
    }
}
