// Reuse the very same item as the one released by the hand. Draw at
// most one sighting interval beyond the latest host position. The host
// alone performs the collision sweep, effect, expiry and cancellation.
if(m_world.m_vigil) {
    for(auto &entry:m_world.m_vigil->airborne) {
        auto &cast=entry.second;
        cast.drawn=false;
        if(!vigil::goods::projectile(cast.kind))continue;
        const auto shape=vigil::goods::book[cast.kind].shape;
        const bool spear=shape==vigil::goods::Form::Spear;
        const bool knife=shape==vigil::goods::Form::Knife;
        const float dt=.001f*float((std::min)(cast.age,48));
        const float time=float((spear?810:knife?990:1620)-cast.life)*.001f+dt;
        auto advance=cast.velocity*dt;
        if(!knife&&!spear)advance[2]-=11.5f*dt*dt;
        auto at=cast.at+vigil::Point(advance);
        if(spear)at[2]+=Fixed(.76f);
        if(!isSphereVisible(at,1.65f,plantFadeEnd))continue;
        auto *model=vigil::supplySprite(m_device,cast.kind);
        if(!model||!model->sizeZ())continue;
        plasma::Matrix<float> arc;arc.identity();
        arc.translate(float(at[0]+m_drawOriginX),float(at[1]+m_drawOriginY),float(at[2]));
        const auto &velocity=cast.velocity;
        constexpr float degrees=57.29577951f;
        arc.rotateZ(degrees*std::atan2(velocity[1],velocity[0]));
        float span=.68f;
        if(knife) {
            // The long axis of the supply model runs from grip to point.
            arc.rotateY(degrees*std::atan2(std::hypot(velocity[0],velocity[1]),velocity[2]));
            arc.rotateZ(32.f+time*185.f);
            span=1.14f;
        } else if(spear) {
            arc.rotateY(16.f);
            arc.rotateZ(320.f*time);span=2.58f;
        } else {
            arc.rotateY(385.f*time+13.f);
            arc.rotateX(125.f*time);
            if(shape==vigil::goods::Form::Charm)span=.81f;
        }
        float scale=span/float(model->sizeZ());
        arc.scale(scale,scale,scale);
        arc.translate(-.5f*model->sizeX(),-.5f*model->sizeY(),-.5f*model->sizeZ());
        m_shader->setMaterialColor({1.08f,1.04f,1.f,1.f});
        m_shader->setMatrices(arc,view,m_projectionMatrix);
        model->draw();
        cast.drawn=true;
    }
}
