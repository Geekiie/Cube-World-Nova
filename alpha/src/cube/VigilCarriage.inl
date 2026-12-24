// The visible deck follows the replicated rider, including on a late client.
// Guard rails are open along the motion axis. Draw in the same pass as the rider.
if(m_world.m_vigil && !m_drawPlayerOnly && m_cubeSprite && data.hostilityType==HostilityPlayer && data.hp>0.f) {
    const auto &rides=m_world.m_vigil->riders;
    auto ride=rides.find(creature->m_id);
    if(ride!=rides.end() && ride->second.first>0) {
        const auto &at=creature->m_drawnPosition;
        plasma::Matrix<float> base;base.identity();
        base.translate(float(at[0]+m_drawOriginX),float(at[1]+m_drawOriginY),float(at[2])-data.appearance.size[2]*.5f);
        if(ride->second.second==10 || ride->second.second==14)base.rotateZ(90.f);
        auto block=[&](float x,float y,float z,float w,float d,float h,unsigned ink) {
            auto part=base;part.translate(x-w*.5f,y-d*.5f,z);part.scale(w,d,h);
            m_shader->setMatrices(part,view,m_projectionMatrix);
            m_shader->setMaterialColor({float(ink>>16)/255.f,float((ink>>8)&255)/255.f,float(ink&255)/255.f,1.f});
            m_cubeSprite->draw();
        };
        constexpr unsigned brass=0xc29148,iron=0x393445;
        for(int x=-3;x<=3;++x)block(.5f*x,0,-.23f,.48f,3.2f,.23f,x%2?0x804937:0x995c41);
        for(int side:{-1,1}) {
            block(0,1.36f*side,-.51f,3.75f,.32f,.31f,iron);
            block(1.78f*side,0,1.16f,.18f,3.38f,.15f,brass);
            block(1.78f*side,0,.64f,.12f,3.38f,.13f,iron);
            for(int end:{-1,1}) {
                const float x=1.78f*side,y=1.45f*end;
                block(x,y,-.4f,.21f,.21f,2.f,iron);
                block(x,y,1.48f,.34f,.34f,.26f,brass);
                block(x,y,1.74f,.10f,.10f,2.6f,iron);
                block(x,y,3.75f,.22f,.22f,.42f,brass);
            }
            block(0,side*1.45f,4.32f,3.86f,.2f,.25f,iron);
            // Crosshead and chain wheels stay inside the former
            // 7.87-block uprights, clear of the diagonal return.
            float y=side*1.45f;
            block(0,y,4.57f,.19f,.19f,2.93f,brass);
            for(int t:{-1,1}) {
                block(.33f*t,y,4.57f,.31f,.21f,.28f,iron);
                block(.19f*t,y,4.85f,.24f,.21f,.27f,iron);
            }
            block(0,y,6.87f,.71f,.23f,.76f,iron);
            block(0,y,7.04f,.96f,.25f,.39f,iron);
            block(0,y,7.08f,.36f,.36f,.35f,brass);
            block(0,y,7.61f,.67f,.32f,.22f,brass);
        }
        block(0,0,7.44f,.34f,2.82f,.28f,iron);
        block(0,0,7.31f,.51f,.45f,.55f,brass);
        m_shader->setMaterialColor(drawColor);
    }
}
