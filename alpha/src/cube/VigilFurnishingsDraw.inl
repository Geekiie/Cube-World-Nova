// Only the shrine's central sector contains the throne room, shop
// and forge. Render these as part of that sector's native object pass.
// No hover proxies or duplicated item records are created.
if(m_world.m_vigil&&x==vigil::sites[1].x()/256&&y==vigil::sites[1].y()/256) {
    const auto &home=vigil::sites[1];
    using Furnishing=vigil::Relic;
    auto piece=[&](Furnishing style,vigil::Pad q,int grade,float dx,float dy,float heading,
                   float scale,float vertical) {
        const plasma::Vector<3,Fixed> anchor(Fixed(home.x()+q.x)+.5f,
            Fixed(home.y()+q.y)+.5f,Fixed(home.z+grade));
        if(!isSphereVisible(anchor,6.f,entityFadeEnd))return;
        float distance=std::sqrt(plasma::Vector<3,float>(anchor-m_cameraPosition).squaredLength());
        if(distance>=entityFadeEnd)return;
        auto *mesh=vigil::model(*this,style);
        if(!mesh)return;
        float alpha=distance<=entityFadeStart?1.f:
            (std::clamp)((entityFadeEnd-distance)/(std::max)(.01f,entityFadeEnd-entityFadeStart),0.f,1.f);
        plasma::Matrix<float> base;base.identity();
        // Absolute positions in this map exceed single precision for
        // half blocks. Only convert after subtracting the view origin.
        base.translate(float(anchor[0]+m_drawOriginX)+dx,
                       float(anchor[1]+m_drawOriginY)+dy,float(anchor[2]));
        base.rotateZ(heading);
        base.scale(scale,scale,vertical);
        base.translate(-.5f*mesh->sizeX(),-.5f*mesh->sizeY(),0.f);
        m_shader->setAlpha(alpha);
        m_shader->setMaterialColor({1.f,.98f,.96f,1.f});
        m_shader->setMatrices(base,view,m_projectionMatrix);
        mesh->draw();
    };
    // Seat tops around z+5 and z+10 match the fixed sitting poses
    // at the centre of the raised floor voxels. Both face +Y.
    piece(Furnishing::Chair,vigil::npc(1,4),4,0,0,0,.054f,.054f);
    piece(Furnishing::StoneSeat,vigil::npc(1,5),9,0,0,0,.059f,.054f);
    const auto smith=vigil::npc(1,1);
    piece(Furnishing::Anvil,smith,8,-1.21f,.97f,-12.f,.053f,.047f);
    piece(Furnishing::Crucible,smith,8,-2.66f,.35f,14.f,.043f,.044f);
    piece(Furnishing::Votives,vigil::npc(1,4),4,-1.78f,-.16f,17.f,.048f,.046f);
    piece(Furnishing::Votives,vigil::npc(1,5),9,1.84f,-.35f,-15.f,.048f,.046f);
    for(int n=0;n<4;++n) {
        const auto seat=vigil::throne(n);
        for(int side:{-1,1}) {
            const int ax=seat.x+(n==2?5:side*2),ay=seat.y+(n==2?side*2:-1);
            const int grade=vigil::ground(home.x()+ax,home.y()+ay)-home.z;
            piece(Furnishing::Votives,{ax,ay},grade,0,0,n==2?90.f:0.f,.059f,.052f);
        }
    }
    m_shader->setAlpha(1.f);
    m_shader->setMaterialColor({1.f,1.f,1.f,1.f});
}
