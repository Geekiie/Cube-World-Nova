// All parts use the same local frame, including the published mouth position.
// A joint extends a little inside each neighboring mesh so a deep bank never
// reveals daylight at a shoulder, a hock or the base of the neck.
struct DragonFigure {
    using V=ridge_dragon::V;
    using Matrix=plasma::Matrix<float>;
    using Color=plasma::Vector<4,float>;
    GameController &g;
    const Matrix &view;
    const ridge_dragon::Pose &p;
    Matrix frame;
    Color light,scales;
    Sprite *joint;
    Matrix piece(Sprite *s,Matrix m,V size,V pivot,Color tint) {
        if(!s || !s->sizeX() || !s->sizeY() || !s->sizeZ())return m;
        m.scale(size[0]/s->sizeX(),size[1]/s->sizeY(),size[2]/s->sizeZ());
        m.translate(-s->sizeX()*pivot[0],-s->sizeY()*pivot[1],-s->sizeZ()*pivot[2]);
        g.m_shader->setMaterialColor(tint);g.m_shader->setMatrices(m,view,g.m_projectionMatrix);s->draw();
        return m;
    }
    Matrix at(V point) const {
        Matrix m=frame;m.translate(point);return m;
    }
    Matrix span(Sprite *s,V start,V end,float width,float height,float overlap,Color tint) {
        const V d=end-start;
        auto m=at((start+end)*.5f);
        m.rotateZ(std::atan2(-d[0],d[1])*ridge_dragon::degrees);
        m.rotateX(std::atan2(d[2],std::hypot(d[0],d[1]))*ridge_dragon::degrees);
        return piece(s,m,{width,std::sqrt(d.squaredLength())+overlap,height},{.5f,.5f,.5f},tint);
    }
    void wing(Sprite *s,V root,V tip,int side,float chord,float depth,float hinge) {
        const V d=tip-root;
        auto m=at(root);
        m.rotateZ(std::atan2(side*d[1],side*d[0])*ridge_dragon::degrees);
        m.rotateY(-side*std::atan2(d[2],std::hypot(d[0],d[1]))*ridge_dragon::degrees);
        piece(s,m,{std::sqrt(d.squaredLength())+.10f,chord,depth},{side<0?1.f:0.f,hinge,.50f},light);
    }
    void wings(Sprite *inner,Sprite *outer,int side) {
        const float open=p.air;
        const float beat=std::sin(p.beat),trailing=std::sin(p.beat-.74f);
        const V shoulder=p.body(side*1.12f,1.12f,.63f);
        const V elbow=p.body(side*(1.65f+.73f*open),-.18f+1.48f*open,1.08f+open*(.29f+beat*.78f));
        const V wrist=p.body(side*(1.68f+1.93f*open),-.83f+2.18f*open,1.34f+open*(.23f+beat*1.32f));
        const V tip=p.body(side*(1.62f+5.56f*open),-3.70f+2.52f*open,.73f+open*(.64f+trailing*2.26f));
        wing(inner,shoulder,wrist,side,1.56f+1.54f*open,.43f,.72f);
        span(joint,shoulder,elbow,.46f,.48f,.16f,scales);
        span(joint,elbow,wrist,.34f,.34f,.15f,scales);
        wing(outer,wrist,tip,side,1.65f+2.58f*open,.47f,.78f);
    }
    Matrix leg(Sprite *paw,int side,bool fore) {
        const float group=fore?1.f:-1.f;
        const float phase=p.stride+(side*group<0?3.14159f:0.f);
        const float tuck=p.air*(1.f-.66f*p.settle);
        const V hip=p.body(side*(fore?1.04f:1.10f),group*1.43f,-.26f);
        V foot{side*(1.32f+.14f*tuck),group*(fore?1.65f:1.53f)-tuck*.61f+.57f*p.walk*std::cos(phase),
               .82f*tuck+.29f*p.walk*(std::max)(0.f,std::sin(phase))};
        if(tuck<.96f) {
            const auto footSite=p.world({foot[0],foot[1],0});
            const float ground=ridge_dragon::support(g.m_world,footSite,p.scale);
            if(ground>-99999.f)foot[2]+=(1.f-tuck)*(std::clamp)((ground-float(p.feet[2]))/p.scale,-1.45f,1.23f);
        }
        // Folded feet ride with the torso through a bank or climb instead of
        // hanging level, so the thigh sleeve never stretches out of its hip.
        if(tuck>0.f) {
            const V carried=p.body(foot[0],foot[1],foot[2]-p.chestHeight);
            foot+=(carried-foot)*tuck;
        }
        const V ankle=foot+V(0,-.12f,.36f);
        const V knee{(hip[0]+ankle[0])*.5f+side*.13f,hip[1]-group*(.49f+.29f*tuck),
                     (hip[2]+ankle[2])*.52f+.12f};
        span(joint,hip,knee,fore?.86f:1.04f,fore?.84f:1.11f,.26f,scales);
        span(joint,knee,ankle,.51f,.59f,.24f,scales);
        auto m=at(foot);m.rotateX(tuck*(24.f+p.pitch));m.rotateY(tuck*p.bank);
        return piece(paw,m,{.80f,1.20f,.74f},{.5f,.35f,0},light);
    }
};

bool drawRidgeDragon(GameController &g,Creature &c,const plasma::Matrix<float> &view,
                     const plasma::Vector<4,float> &light,bool hideHead) {
    // A roost encounter has separate wing, jaw and tail joints driven by
    // the shared attack clock in AnimationState, including for faded actors.
    if(c.m_entityData.race!=RaceDragon || wick::marked(c.m_entityData.questZone[2]) || vigil::marked(c.m_entityData.questZone[2]) ||
       legacy::memorial(c)==legacy::Dead)return false;
    const auto &e=c.m_entityData;
    const bool wyrm=e.questZone[2]==(legends::Tag|legends::Dragon);
    auto &sprites=g.m_world.m_spriteManager;
    auto *body=sprites.sprite(e.appearance.chestModel);
    auto *head=sprites.sprite(e.appearance.headModel);
    auto *tail=sprites.sprite(e.appearance.tailModel);
    auto *foot=sprites.sprite(e.appearance.feetModel);
    static const int jointSlot=nova::modelSlot("zzz-nova-motion","47-dragon-joint.cub",-1);
    static const int outerSlots[]={nova::modelSlot("zzz-nova-motion","48-dragon-port-fan.cub",-1),
                                    nova::modelSlot("zzz-nova-motion","49-dragon-starboard-fan.cub",-1)};
    static const int innerSlots[]={nova::modelSlot("zz-nova-fieldcraft","zzzzzzzzzzzzzzzzz-obsidian-port.cub",-1),
                                    nova::modelSlot("zz-nova-fieldcraft","zzzzzzzzzzzzzzzzz-obsidian-starboard.cub",-1)};
    auto *joint=sprites.sprite(jointSlot);
    if(!body || !head || !foot || !tail || !joint || !body->sizeX())return false;
    const auto p=ridge_dragon::pose(g.m_world,c,c.m_drawnPosition,c.m_drawnRotation[2],e.attackRotation);
    auto scales=light;
    const auto skin=body->voxel(body->sizeX()/2,body->sizeY()/2,body->sizeZ()/2);
    for(int i=0;i<3;++i)scales[i]*=skin[0] || skin[1] || skin[2]?
        (std::clamp)(float(skin[i])/148.f,.15f,1.36f):(wyrm?.56f:.83f);
    DragonFigure draw{g,view,p,{},light,scales,joint};
    draw.frame.identity();
    draw.frame.translate(float(p.feet[0]+g.m_drawOriginX),float(p.feet[1]+g.m_drawOriginY),float(p.feet[2]));
    draw.frame.rotateZ(p.heading);draw.frame.scale(p.scale,p.scale,p.scale);
    auto &state=c.m_animationState;
    state.m_hasSpriteUpdate=true;state.m_originX=g.m_drawOriginX;state.m_originY=g.m_drawOriginY;
    state.m_chestSprite=body;state.m_tailSprite=tail;state.m_feetSprite=state.m_handsSprite=foot;state.m_headSprite=head;
    auto torso=draw.at({0,0,p.chestHeight});torso.rotateX(p.pitch);torso.rotateY(p.bank);
    state.m_bodyMatrix=torso;
    state.m_chestMatrix=draw.piece(body,torso,{3.38f,5.62f,2.78f+.17f*p.breath},{.5f,.5f,.5f},light);
    draw.span(joint,p.tailBase,p.tailBend,1.42f,1.31f,.50f,scales);
    draw.span(joint,p.tailBend,p.tailJoint,1.08f,1.02f,.40f,scales);
    state.m_tailMatrix=draw.span(tail,p.tailTip,p.tailJoint,1.10f,.97f,.40f,light);
    draw.span(joint,p.collar,p.skull,1.35f,1.25f,.65f,scales);
    if(!hideHead) {
        auto skull=draw.at(p.skull);skull.rotateZ(p.look);skull.rotateX(p.headPitch);
        state.m_headMatrix=draw.piece(head,skull,{1.65f,3.46f,1.76f},{.5f,.075f,.50f},light);
    }
    for(int side:{-1,1}) {
        const int i=side<0?0:1;
        auto *inner=sprites.sprite(innerSlots[i]),*outer=sprites.sprite(outerSlots[i]);
        draw.wings(inner,outer?outer:inner,side);
        auto front=draw.leg(foot,side,true),rear=draw.leg(foot,side,false);
        if(side<0){state.m_rightHandMatrix=front;state.m_rightFootMatrix=rear;}
        else {state.m_leftHandMatrix=front;state.m_leftFootMatrix=rear;}
    }
    g.m_shader->setMaterialColor(light);
    return true;
}
