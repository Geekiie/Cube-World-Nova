// Only the loot renderer needs a special mesh. Rest points pass through
// to the same StaticObjectCampfire renderer as every village fire.
if(m_world.m_vigil && m_cubeSprite && object->type!=StaticObjectCampfire && vigil::fixture(object->unused38)) {
    const int t=object->unused38,i=vigil::area(t),k=vigil::slot(t);
    if(!vigil::represented(i,k))continue;
    // Loot glints independently of the stock chest or campfire models.
    const bool find=vigil::pickup(k);
    const auto item=find?vigil::objectId(vigil::pickId(*m_world.m_vigil,i,k)):vigil::groundItem(i,k);
    const bool special=item!=vigil::Relic::Total;
    if(special) {
        if(distanceSquared<(find?94.f:112.f)*(find?94.f:112.f)) {
            plasma::Matrix<float> base;base.identity();
            const auto &at=object->position;
            const float time=float(m_world.getClock()%60000)*.001f;
            const float lift=find?.28f+.09f*std::sin(time*2.5f):.04f;
            base.translate(float(at[0]+m_drawOriginX),float(at[1]+m_drawOriginY),float(at[2])+lift);
            const auto id=item;
            const float height=find?1.28f:id==vigil::Relic::Bell?4.2f:id==vigil::Relic::Egg?3.3f:2.3f;
            if(auto *mesh=find&&!vigil::pickupModel(i,k)?nullptr:vigil::model(*this,id)) {
                auto matrix=base;matrix.rotateZ(find?time*32.f:23.f);
                float scale=height/float(mesh->sizeZ());
                matrix.scale(scale,scale,scale);
                matrix.translate(-.5f*mesh->sizeX(),-.5f*mesh->sizeY(),id==vigil::Relic::Ash?-3.5f:0.f);
                m_shader->setMatrices(matrix,view,m_projectionMatrix);
                m_shader->setMaterialColor({1.f,1.f,1.f,1.f});
                mesh->draw();
            }
            if(find)for(int n=0;n<5;++n) {
                auto matrix=base;const float a=time*1.5f+n*1.25664f;
                matrix.translate(.35f*std::cos(a),.35f*std::sin(a),.14f+std::fmod(time*.74f+n*.22f,1.2f));
                matrix.scale(.044f,.044f,.075f);
                m_shader->setMatrices(matrix,view,m_projectionMatrix);
                m_shader->setMaterialColor({1.f,.83f,.53f,1.f});m_cubeSprite->draw();
            }
            m_shader->setMaterialColor({1.f,1.f,1.f,1.f});
        }
        continue;
    }
}
