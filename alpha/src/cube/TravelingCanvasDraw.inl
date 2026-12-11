void drawTravelingCanvas(World &world,Creature &keeper,CubeShader *shader,Sprite *cube,
                        const plasma::Matrix<float> &view,const plasma::Matrix<float> &projection,
                        Fixed originX,Fixed originY,const plasma::Vector<4,float> &tint)
{
    const auto &e=keeper.m_entityData;
    static const int bodyId=nova::modelSlot("zzz-nova-motion","56-unas-canvas-carriage.cub",-1);
    static const int wheelId=nova::modelSlot("zz-nova-fieldcraft",std::string(100,'z')+"-pump-flywheel.cub",-1);
    auto *body=world.m_spriteManager.sprite(bodyId);
    if(!body || !cube)return;
    plasma::Matrix<float> base;base.identity();
    base.translate(float(keeper.m_drawnPosition[0]+originX),float(keeper.m_drawnPosition[1]+originY),
                   float(keeper.m_drawnPosition[2])-.5f*e.appearance.size[2]);
    base.rotateZ(canvas::yaw(e));
    auto show=[&](Sprite *sprite,const plasma::Matrix<float> &pose,const plasma::Vector<4,float> &color) {
        shader->setMatrices(pose,view,projection);shader->setMaterialColor(tint*color);sprite->draw();
    };
    auto hull=base;hull.translate(-.35f,-4.15f,0.f);hull.scale(.1f,.1f,.1f);
    show(body,hull,{1,1,1,1});
    if(auto *rim=world.m_spriteManager.sprite(wheelId)) {
        for(float x:{-.03f,2.42f}) for(float y:{-3.10f,-1.f}) {
            auto pose=base;pose.translate(x,y,canvas::WheelRadius);
            pose.rotateX(-canvas::wheel(e));pose.rotateZ(90.f);
            pose.scale(1.4f/rim->sizeX(),.23f/rim->sizeY(),1.4f/rim->sizeZ());
            pose.translate(-rim->sizeX()*.5f,-rim->sizeY()*.5f,-rim->sizeZ()*.5f);
            show(rim,pose,{.83f,.77f,.68f,1});
        }
    }
    auto slat=[&](float x,float y,float z,float width,float depth,float height,
                  const plasma::Vector<4,float> &color,float slope=0.f) {
        auto pose=base;pose.translate(x,y,z);pose.rotateY(slope);pose.scale(width,depth,height);
        pose.translate(-.5f,-.5f,-.5f);show(cube,pose,color);
    };
    const float span=canvas::Throw*canvas::unroll(e),edge=canvas::Rail-span;
    for(int i=0;i<7;++i) {
        const float y=-3.65f+(i+.5f)*.52f;
        const plasma::Vector<4,float> fabric=i%3==1?plasma::Vector<4,float>(.66f,.35f,.20f,1):
                                                    plasma::Vector<4,float>(.84f,.75f,.60f,1);
        if(span>.01f)slat(canvas::Rail-span*.5f,y,2.99f-span*.065f,span+.02f,.53f,.075f,fabric,-7.4f);
        slat(edge,y,2.94f-span*.13f,.12f,.52f,.14f+(i%2)*.045f,fabric);
    }
    if(span>.01f)for(float y:{-3.47f,-.18f})
        slat(canvas::Rail-span*.5f,y,2.88f-span*.065f,span,.07f,.075f,{.51f,.36f,.20f,1},-7.4f);
    if((e.questZone[2]&1024) && canvas::unroll(e)>.3f) {
        const auto food=[&](int id,float y,float length) {
            auto *sprite=world.m_spriteManager.sprite(id);
            if(!sprite || !sprite->sizeX() || !sprite->sizeY() || !sprite->sizeZ())return;
            const float fit=length/float((std::max)({sprite->sizeX(),sprite->sizeY(),sprite->sizeZ()}));
            auto pose=base;pose.translate(.29f,y,1.81f);pose.rotateZ(-18.f);pose.scale(fit,fit,fit);
            pose.translate(-sprite->sizeX()*.5f,-sprite->sizeY()*.5f,0.f);show(sprite,pose,{1,1,1,1});
        };
        food(SpriteMushroomSpit,-1.56f,.75f);
    }
}
