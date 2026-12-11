void drawLastWard(Creature &actor,Sprite *unit,CubeShader *shader,const plasma::Matrix<float> &view,
                  const plasma::Matrix<float> &projection,const Fixed &originX,const Fixed &originY,
                  const plasma::Vector<4,float> &tint) {
    const auto &s=actor.m_journey;
    const auto *ward=actor.findBuff(BuffManashield);
    if(!s.wardViewMs || !ward || ward->strength<=0.f || actor.m_entityData.hp<=0)return;
    const auto &p=actor.m_drawnPosition;
    const float width=actor.m_entityData.appearance.size[0],height=actor.m_entityData.appearance.size[2];
    const float strength=std::clamp(ward->strength/(std::max)(1.f,actor.maxHP()*.36f),0.f,1.f);
    const float catchWeight=float(s.wardHitMs)/175.f;
    const float opacity=std::clamp(s.wardViewMs/360.f,.0f,1.f);
    plasma::Matrix<float> root;root.identity();
    root.translate(float(p[0]+originX),float(p[1]+originY),float(p[2])+.08f*height);
    root.rotateZ(actor.m_drawnRotation[2]);
    for(int i=-1;i<=1;++i) {
        if(strength<.30f && i==-1)continue;
        auto panel=root;panel.rotateZ(i*(31.f+5.f*strength));
        panel.translate(0,width*(.56f-.105f*catchWeight),float(i)*height*.095f);
        panel.rotateX(-8.f-catchWeight*15.f);
        for(int end=-1;end<=1;++end) {
            auto slat=panel;slat.translate(float(end)*width*.12f,0,(-.035f*std::abs(end))*height);
            slat.rotateY(end*11.f);slat.scale(width*.142f,.045f,height*(end==0?.07f:.045f));
            slat.translate(-.5f,-.5f,-.5f);shader->setMatrices(slat,view,projection);
            shader->setMaterialColor(plasma::Vector<4,float>(1.f,.60f+.22f*catchWeight,.22f+.35f*catchWeight,opacity)*tint);
            unit->draw();
        }
    }
    shader->setMaterialColor(tint);
}
