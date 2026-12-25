// Each disguise keeps one chest mesh and one fixed ground pivot as its limbs unfold.
//
// 2.2.39 the tells an observant traveler can learn (all drawn here, from synced data only):
//  - every quiet disguise breathes, a slow swell and settle, and holds its breath for a while after
//    anyone has come near (mawBreath);
//  - in the sun's shadow map (shadow=true) the disguise casts the shadow of what it really is: feet
//    and a jaw folded under the canvas, the lintel or the lid;
//  - the quiet camp has a hearth before it: cold ash by day, and after dark flames that never move
//    and light nothing;
//  - the wayside peddler's wares are four of the very same thing laid out exactly evenly, and the
//    hooded keeper's pale eyes never blink and slide to follow you;
//  - the deep floors' hoard lies on coins as even as scales; the false stair's steps are only painted
//    on the dark of its arch (walk round it).
// Unmasking: the hearth goes out, the wares tumble, the coins slide in under it, the dark pane fades.
// The folded face, hand and foot each disguise hides (for its true shadow), resolved once.
static void mawCostumeOf(int index,int &face,int &hand,int &foot) {
    static int cache[ecology::MawForms][3];
    static bool ready=false;
    if(!ready) {
        const char *families[]={"canvas","lintel","pollard","peddler","croft","coffer","coffer","lintel"};
        for(int i=0;i<ecology::MawForms;++i) {
            const std::string costume=std::string("zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-maw-")+families[i]+"-";
            cache[i][0]=nova::modelSlot("zz-nova-fieldcraft",costume+"face.cub",-1);
            cache[i][1]=nova::modelSlot("zz-nova-fieldcraft",costume+"hand.cub",-1);
            cache[i][2]=nova::modelSlot("zz-nova-fieldcraft",costume+"foot.cub",-1);
        }
        ready=true;
    }
    face=cache[index][0];hand=cache[index][1];foot=cache[index][2];
}
// 2.2.39: songbirds and owls fall silent within about thirty blocks of a waiting mimic (and of an
// unmasked one). The local list is refreshed once a second; it is almost always empty.
static bool mawHush(World &world,const plasma::Vector<3,Fixed> &at)
{
    static int refreshed=-1000000;
    static const World *of=nullptr;
    static std::vector<plasma::Vector<3,Fixed>> quiet;
    if(of!=&world || world.m_clock-refreshed>1000 || world.m_clock<refreshed) {
        of=&world;refreshed=world.m_clock;quiet.clear();
        for(const auto &entry:world.m_creatures) {
            const Creature *c=entry.second;
            if(!c || !(c->m_entityData.hp>0.f) || !ecology::mimic(ecology::role(c->m_entityData.questZone[2])))continue;
            quiet.push_back(c->m_entityData.position);
            if(quiet.size()>=8)break;
        }
    }
    for(const auto &q:quiet)if(plasma::Vector<3,float>(at-q).squaredLength()<32.f*32.f)return true;
    return false;
}
bool drawWaysideMaw(World &world,Creature &c,CubeShader *shader,Sprite *cube,
                    const plasma::Matrix<float> &view,const plasma::Matrix<float> &projection,
                    Fixed originX,Fixed originY,const plasma::Vector<4,float> &tint,bool shadow=false)
{
    using V=plasma::Vector<3,float>;
    using C=plasma::Vector<4,float>;
    const auto &e=c.m_entityData;
    const auto form=ecology::role(e.questZone[2]);
    if(!ecology::mimic(form))return false;
    const int i=ecology::mawIndex(form);
    const bool hoard=form==ecology::HoardJaw || form==ecology::VaultJaw;
    const bool arch=form==ecology::DoorJaw || form==ecology::StairJaw;
    const bool awake=ecology::state(e.questZone[2])==ecology::Revealed;
    const int cue=ecology::mawCue(e.questZone[2]);
    const float age=float(ecology::mawAge(world.m_day,world.m_time,e.buildingModel,e.interactionState));
    const float stir=cue==ecology::MawStirs && age<920.f?std::sin(age*3.14159f/920.f):0.f;
    float rise=!awake?0.f:cue==ecology::MawOpens?std::clamp(age/950.f,0.f,1.f):1.f;
    const bool grabbing=cue==ecology::MawGrabs,biting=cue==ecology::MawChomps;
    if(grabbing)rise=std::clamp(age/265.f,0.f,1.f);
    rise=rise*rise*(3.f-2.f*rise);
    // The big special (MawRears) draws a deeper heave over its longer wind-up, then the same slam.
    const bool special=cue==ecology::MawRears;
    float brace=cue==ecology::MawBraces?std::clamp(age/1030.f,0.f,1.f):
        special?1.25f*std::clamp(age/float(ecology::MawSpecialMs-300),0.f,1.f):0.f;
    float strike=cue==ecology::MawStrikes?1.f-std::clamp(age/670.f,0.f,1.f):0.f;
    // The opener is drawn into both reaching arms. Clamp on the host's
    // second cue rather than assuming a frame rate or a local hit time.
    const float clasp=grabbing?rise:biting?1.f-std::clamp(age/405.f,0.f,1.f):0.f;
    if(grabbing)brace=1.26f*rise;
    if(biting)strike=std::sin(1.5708f*std::clamp(age/81.f,0.f,1.f))*(1.f-std::clamp((age-151.f)/390.f,0.f,1.f));
    if(special && age>=float(ecology::MawSpecialMs)) {
        brace=0.f;strike=1.f-std::clamp((age-float(ecology::MawSpecialMs))/670.f,0.f,1.f);
    }
    const float gait=awake && !brace && !strike && std::hypot(e.velocity[0],e.velocity[1])>.25f?
        std::sin(c.m_walkPhase):0.f;
    auto *shell=world.m_spriteManager.sprite(e.appearance.chestModel);
    const auto *casework=hoard && !awake?coffer::at(world,e.position,shell):nullptr;
    if(casework)shell=casework->lower.get();
    if(!cube || !shell || !shell->sizeX() || !shell->sizeY() || !shell->sizeZ())return false;
    static const int fittings[]={
        nova::modelSlot("zzz-nova-motion","58-tent-knot.cub",-1),nova::modelSlot("zzz-nova-motion","59-keystone-chevron.cub",-1),
        nova::modelSlot("zzz-nova-motion","60-pollard-toe.cub",-1),nova::modelSlot("zzz-nova-motion","61-toll-weight.cub",-1),
        nova::modelSlot("zzz-nova-motion","62-croft-shutter.cub",-1),nova::modelSlot("zzz-nova-motion","63-coffer-clasp.cub",-1),
        nova::modelSlot("zzz-nova-motion","63-coffer-clasp.cub",-1),nova::modelSlot("zzz-nova-motion","59-keystone-chevron.cub",-1)};
    const V quiet(ecology::foldedMaw[i][0],ecology::foldedMaw[i][1],ecology::foldedMaw[i][2]);
    const V size=e.appearance.size;
    const float fore=quiet[1]*.39f;
    const float faceWidth=size[0]*(arch?.80f:form==ecology::HouseJaw?.70f:.62f);
    const float lift=(form==ecology::HouseJaw?.98f:arch?.67f:.47f)*rise;
    const float heave=brace*(arch?.68f:form==ecology::HouseJaw?.54f:.15f);
    const float recoil=strike*(arch?.4f:form==ecology::HouseJaw?.46f:.12f);
    // The slow breath of a quiet disguise (none once it is awake or in the shadow pass).
    const float breath=awake || shadow?0.f:ecology::mawBreath(unsigned(world.m_clock),c.m_id,unsigned(age));
    plasma::Matrix<float> base;base.identity();
    const auto &center=(brace || strike || cue==ecology::MawOpens)?e.position:c.m_drawnPosition;
    base.translate(float(originX+center[0]),float(originY+center[1]),float(center[2])-size[2]*.5f);
    const float yaw=(brace || strike)?e.rotation[2]:c.m_drawnRotation[2];
    base.rotateZ(yaw);
    auto draw=[&](Sprite *s,const plasma::Matrix<float> &pose,const C &color){
        shader->setMaterialColor(color);shader->setMatrices(pose,view,projection);s->draw();
    };
    auto block=[&](const plasma::Matrix<float> &frame,V at,V span,const C &shade){
        auto pose=frame;pose.translate(at);pose.scale(span[0],span[1],span[2]);draw(cube,pose,tint*shade);
    };
    const float lunge=clasp*.59f+(hoard?(biting?.41f:1.60f)*strike:0.f);
    auto back=base;back.translate(0.f,lunge-.10f*rise,lift+heave-recoil);
    back.rotateX(rise*(hoard?-15.f:-4.f)+brace*(grabbing?-21.f:5.f)+strike*(biting?20.f:-8.f));
    back.rotateZ(180.f);
    back.scale(quiet[0]*(1.f-.17f*rise)*(1.f+.006f*breath)/shell->sizeX(),
               quiet[1]*(1.f-.12f*rise)*(1.f+.006f*breath)/shell->sizeY(),
               quiet[2]*(1.f-.12f*rise)*(1.f+.018f*breath)/shell->sizeZ());
    back.translate(-shell->sizeX()*.5f,-shell->sizeY()*.5f,0.f);draw(shell,back,tint);
    // Attachments are carved in the coordinate system of each quiet shell.
    // Even while walking or lifting, each pin remains on the cloth, wood or stone.
    const V pins[]={{9,3,8},{14,.7f,27},{11,6,3},{22,4,17},{16,2.5f,11},{13,.1f,12},{13,.1f,12},{14,.7f,27}};
    if(!casework)if(auto *part=world.m_spriteManager.sprite(fittings[i])) {
        auto joint=back;joint.translate(pins[i]);
        if(form==ecology::HouseJaw)joint.rotateZ(-42.f*stir-12.f*brace);
        else if(form==ecology::TreeJaw)joint.rotateX(18.f*stir+brace*21.f);
        else if(arch)joint.translate(0.f,0.f,-1.6f*stir);
        else if(form==ecology::PeddlerJaw)joint.rotateY((stir*23.f+gait*5.f));
        else joint.rotateX((hoard?32.f:-18.f)*stir+7.f*brace);
        if(form==ecology::TreeJaw)joint.translate(-part->sizeX()*.5f,-part->sizeY(),-1.f);
        else if(form==ecology::HouseJaw)joint.translate(0.f,-part->sizeY(),-part->sizeZ());
        else joint.translate(-part->sizeX()*.5f,-part->sizeY(),-part->sizeZ());
        draw(part,joint,tint);
    }
    const float yawRadians=yaw*.017453293f,co=std::cos(yawRadians),si=std::sin(yawRadians);
    const Fixed sole=center[2]-Fixed(size[2]*.5f);
    const int floor=ecology::voxelFloor(sole);
    // The ground under a point beside the body, relative to its sole (false: no footing within reach).
    auto groundAt=[&](float across,float along,float &rise0)->bool{
        const int x=ecology::voxelFloor(center[0]+Fixed(across*co-along*si));
        const int y=ecology::voxelFloor(center[1]+Fixed(across*si+along*co));
        int h=floor+2;while(h>=floor-3 && !world.getBlock(x,y,h,nullptr).isSolid())--h;
        if(h<floor-3 || world.getBlock(x,y,h+1,nullptr).blockType()!=BlockAir)return false;
        rise0=float(Fixed(h+1)-sole);
        return std::abs(rise0)<=1.2f;
    };
    if(!shadow) {
        if(form==ecology::CampJaw && rise<.999f) {
            // The hearth before the canvas. Alpha's own fire logs; by night a flame of five still
            // blocks that never flickers, throws no light and gives off no smoke or sound.
            float rest=0.f;
            const float hx=.35f,hy=quiet[1]*.5f+1.45f;
            if(groundAt(hx,hy,rest)) {
                if(auto *logs=world.m_spriteManager.sprite(SpriteCampfire)) {
                    const float k=1.45f/float((std::max)(1,(std::max)(logs->sizeX(),logs->sizeY())));
                    auto pose=base;pose.translate(hx,hy,rest);pose.scale(k,k,k);
                    pose.translate(-logs->sizeX()*.5f,-logs->sizeY()*.5f,0.f);
                    draw(logs,pose,tint*C(.62f,.58f,.55f,1.f));
                }
                const int minute=int(world.m_time/60000);
                const float flame=ecology::roosting(minute)?1.f-rise:0.f;
                if(flame>.01f) {
                    static const float tongues[][7]={{0.f,0.f,.16f,.40f,.96f,.47f,.13f},{.10f,.04f,.46f,.28f,.99f,.63f,.20f},
                        {-.07f,-.05f,.70f,.18f,1.f,.80f,.36f},{.17f,-.10f,.28f,.16f,.97f,.52f,.15f},{-.16f,.09f,.26f,.15f,.97f,.55f,.16f}};
                    for(const auto &t:tongues) {
                        const float side=t[3]*flame;
                        block(base,V(hx+t[0]-side*.5f,hy+t[1]-side*.5f,rest+t[2]*flame),V(side,side,side),C(t[4],t[5],t[6],1.f));
                    }
                }
            }
        }
        if(form==ecology::PeddlerJaw && rise<.6f) {
            // Four of one thing, evenly spaced on the counter's front, and two eyes under the hood.
            static const int wares[]={SpriteCarrot,SpriteBread,SpritePumpkin,SpriteFish1};
            if(auto *ware=world.m_spriteManager.sprite(wares[unsigned(c.m_id>>3)%4u])) {
                const float k=1.6f/float((std::max)(1,(std::max)({ware->sizeX(),ware->sizeY(),ware->sizeZ()})));
                for(int n=0;n<4;++n) {
                    auto pose=back;pose.translate(9.2f+1.9f*float(n),6.f,9.f-6.f*rise);
                    pose.rotateZ(rise*float(40+n*35));
                    pose.scale(k,k,k);pose.translate(-ware->sizeX()*.5f,-ware->sizeY()*.5f,0.f);
                    draw(ware,pose,tint);
                }
            }
            float slide=0.f;
            if(const Creature *viewer=world.m_localPlayer) {
                const V to(viewer->m_entityData.position-center);
                const float length=std::sqrt(to[0]*to[0]+to[1]*to[1]);
                // The keeper's own right, in the stall's voxels (the shell is turned half round).
                if(length>.5f)slide=-std::clamp((to[0]*co+to[1]*si)/length,-1.f,1.f)*.35f;
            }
            for(float eye:{10.8f,13.2f})block(back,V(eye+slide-.25f,8.55f,11.95f),V(.5f,.45f,.5f),C(.93f,.88f,.64f,1.f));
        }
        if(form==ecology::VaultJaw) {
            // The heap: flat coins in rows as even as scales, all one face and one tone, mounded
            // round the coffer. They rise with its breath and slide in under it as it wakes.
            const float reach=2.05f*(1.f-.55f*rise),step=.34f;
            for(int row=-7;row<=7;++row)for(int col=-7;col<=7;++col) {
                const float u=(float(col)+(row&1?.5f:0.f))*step,v=float(row)*step*.88f;
                const float r=std::sqrt(u*u+v*v);
                if(r>reach || (std::abs(u)<quiet[0]*.46f && std::abs(v)<quiet[1]*.46f))continue;
                const float mound=.24f*(1.f-(r/reach)*(r/reach))+.03f*breath*(1.f-r/reach);
                block(base,V(u-.15f,v-.15f,mound),V(.30f,.30f,.06f),C(.88f,.70f,.28f,1.f));
            }
        }
        if(form==ecology::StairJaw && rise<.7f) {
            // A dark pane in the arch with five treads painted on its face, narrowing upward into the
            // dark like a stair going down. It is one voxel thick.
            const float fade=1.f-rise/.7f;
            block(back,V(8.f,6.f,0.f),V(13.f,1.f,23.5f),C(.035f,.03f,.045f,1.f));
            for(int n=0;n<5;++n) {
                const float shade=(.34f-.06f*float(n))*fade;
                block(back,V(8.f+float(n),5.7f,float(n)*3.1f),V(13.f-2.f*float(n),.35f,1.15f),C(shade,shade*.95f,shade*.9f,1.f));
            }
        }
    }
    // In the shadow pass a quiet disguise casts its true outline: the jaw and feet folded under it.
    const float limbRise=awake?rise:shadow?.55f:0.f;
    if(limbRise<=.001f)return true;
    int faceModel=e.appearance.headModel,handModel=e.appearance.handsModel,footModel=e.appearance.feetModel;
    if(!awake)mawCostumeOf(i,faceModel,handModel,footModel);
    auto limb=[&](int model,V at,V span,float pitch,float roll){
        auto *s=world.m_spriteManager.sprite(model);
        if(!s || !s->sizeX() || !s->sizeY() || !s->sizeZ())return;
        auto pose=base;pose.translate(at);pose.rotateX(pitch);pose.rotateY(roll);
        pose.scale(span[0]/s->sizeX(),span[1]/s->sizeY(),span[2]/s->sizeZ());
        pose.translate(-s->sizeX()*.5f,-s->sizeY()*.5f,-s->sizeZ()*.5f);draw(s,pose,tint);
    };
    const float jaw=hoard?34.f:form==ecology::CampJaw?18.f:8.f;
    const float faceZ=size[2]*(arch?.47f:.32f);
    const float jawSlide=arch?1.65f*strike:hoard?.86f*strike:.23f*strike;
    limb(faceModel,{0,fore*limbRise+lunge+jawSlide,faceZ*limbRise+heave-recoil},
         {faceWidth*limbRise,faceWidth*.72f*limbRise,faceWidth*.68f*limbRise},jaw*brace-jaw*.68f*strike,0);
    for(int side:{-1,1}) {
        const float reach=side<0 && form==ecology::PeddlerJaw?.25f:1.f;
        const float kick=limbRise*(std::max)(0.f,side*gait);
        const float footHeight=size[2]*.21f*limbRise;
        limb(footModel,{side*size[0]*.32f,lunge*.74f+side*gait*.24f-.08f,footHeight*.50f+.17f*kick},
             {size[0]*.29f*limbRise,size[1]*.42f*limbRise,footHeight},side*gait*12.f,0);
        const float width=size[0]*.26f*limbRise;
        limb(handModel,{side*(size[0]*(.37f-.18f*clasp)+.19f*strike),
                    lunge+fore*.65f*limbRise+reach*(jawSlide*.60f+.40f*strike-.18f*brace)+clasp*.93f,
                    size[2]*.25f*limbRise+heave*.36f+clasp*.41f}, {width,width*1.43f+jawSlide*.54f+clasp*.92f,width*1.15f},
             -10.f-24.f*brace+31.f*strike,side*(7.f+12.f*strike));
    }
    if(!awake || cue!=ecology::MawStrikes || strike<=0.f || form==ecology::HouseJaw || hoard)return true;
    // Timber, hemp and brass reach the same locked ground lanes as the server
    // sweep. The lintel and coffer express the hit with their own descending jaws.
    if(arch)return true;
    auto section=[&](V a,V b,float thick,const C &shade) {
        const V d=b-a;const float len=d.length();if(len<.01f)return;
        auto seg=base;seg.translate(a);
        seg.rotateZ(std::atan2(-d[0],d[1])*57.29578f);seg.rotateX(std::atan2(d[2],std::hypot(d[0],d[1]))*57.29578f);
        seg.scale(thick,len+.025f,thick);seg.translate(-.5f,0.f,-.5f);draw(cube,seg,tint*shade);
    };
    const float length=(form==ecology::CampJaw?5.8f:form==ecology::TreeJaw?6.8f:8.2f)*strike;
    if(length<=fore*.65f+.54f*strike+.10f)return true;
    for(int side:{-1,1}) {
        if(form==ecology::TreeJaw && side>0)continue;
        if(form==ecology::PeddlerJaw && side<0)continue;
        V last(side*size[0]*.37f,fore*.65f+.54f*strike,size[2]*.25f);
        for(int n=1;n<=7;++n) {
            const float t=n/7.f,along=last[1]+(length-last[1])/(8-n);
            const float across=form==ecology::CampJaw?side*(.6f+along*.46f):
                form==ecology::TreeJaw?-1.3f*std::sin(along*.8f)*(t<.25f?t*4.f:1.f):.18f*(1.f-t);
            const int x=ecology::voxelFloor(center[0]+Fixed(across*co-along*si));
            const int y=ecology::voxelFloor(center[1]+Fixed(across*si+along*co));
            int h=floor+2;while(h>=floor-5 && !world.getBlock(x,y,h,nullptr).isSolid())--h;
            if(h<floor-5 || world.getBlock(x,y,h+1,nullptr).blockType()!=BlockAir)break;
            const float reach=(std::min)(1.f,2.f*t),ground=float(Fixed(h+1)-sole)+.13f;
            const V next(across,along,(1.f-reach)*size[2]*.25f+reach*ground+.13f*std::sin(t*3.14159f));
            const float thick=(form==ecology::PeddlerJaw?.09f:form==ecology::TreeJaw?.22f:.14f)*(1.f-t*.44f);
            const C shade=form==ecology::PeddlerJaw?C(.75f,.56f,.27f,1):
                 form==ecology::TreeJaw?C(.43f,.30f,.18f,1):C(.63f,.49f,.30f,1);
            section(last,next,thick,shade);last=next;
            if(n==7) {
                const bool tally=form==ecology::PeddlerJaw;
                limb(tally || form==ecology::TreeJaw?fittings[i]:e.appearance.handsModel,
                     next+V(0,0,tally?.17f:.08f),tally?V(.37f,.47f,.42f):V(.34f,.63f,.28f),-19.f,side*8.f);
            }
        }
    }
    return true;
}
