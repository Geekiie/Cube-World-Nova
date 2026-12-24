// Bonfires retain the native campfire base and flame pass. Loot is a
// small free-standing glint so no physical loot stack can escape this world.
if(m_world.m_vigil && m_cubeSprite && vigil::fixture(object->unused38)) {
    const int t=object->unused38,i=vigil::area(t),k=vigil::slot(t);
    const bool find=k==vigil::Find||k==vigil::Shard;
    const bool blade=vigil::hearth(k)&&!(i==1&&!(m_world.m_vigil->record.story&vigil::Kindled));
    const bool sign=k==vigil::Ritual&&i==0;
    if(find||blade||sign) {
        if(distanceSquared<(find?86.f:60.f)*(find?86.f:60.f)) {
            plasma::Matrix<float> base;base.identity();
            const auto &at=object->position;
            base.translate(float(at[0]+m_drawOriginX),float(at[1]+m_drawOriginY),float(at[2]));
            const float time=float(m_world.getClock()%60000)*.001f;
            auto part=[&](float x,float y,float z,float w,float d,float h,unsigned color) {
                auto matrix=base;
                matrix.translate(x-w*.5f,y-d*.5f,z);
                matrix.scale(w,d,h);m_shader->setMatrices(matrix,view,m_projectionMatrix);
                m_shader->setMaterialColor({float(color>>16)/255.f,float((color>>8)&255)/255.f,float(color&255)/255.f,1.f});
                m_cubeSprite->draw();
            };
            if(find) {
                base.rotateZ(time*44.f);
                const bool amber=k==vigil::Shard;
                const float high=.6f+.13f*std::sin(time*3);
                part(0,0,high,.29f,.28f,.37f,amber?0xff9423:0xcbd9ff);
                part(0,0,high+.08f,.31f,.31f,.14f,0xfffce0);
                part(.05f,0,high+.34f,.13f,.15f,.28f,amber?0xffde80:0xf1f6ff);
                for(int n=0;n<6;++n) {
                    const float a=time*1.5f+n*1.0472f;
                    part(.27f*std::cos(a),.27f*std::sin(a),.38f+std::fmod(time+n*.17f,1.f),.045f,.045f,.08f,0xffedbc);
                }
            } else {
                base.rotateZ(sign?0.f:23.f);base.rotateY(-11.f);
                for(int n=0;n<13;++n) {
                    const float x=n%4==0?-.065f:n%4==2?.065f:0.f;
                    part(x,0,.22f+n*.1f,.165f,.14f,.104f,n%2?0x5e4c43:0x382d30);
                    part(-x,.073f,.22f+n*.1f,.06f,.044f,.102f,n%2?0xffc149:0xcf4920);
                }
                part(0,0,1.51f,.84f,.14f,.085f,0x53443f);
                for(float side:{-1.f,1.f})part(side*.41f,0,1.46f,.1f,.14f,.16f,0xbb803b);
                part(0,0,1.59f,.11f,.11f,.41f,0x34272a);
                part(0,0,1.98f,.17f,.14f,.13f,0xa27d4d);
            }
            m_shader->setMaterialColor({1.f,1.f,1.f,1.f});
        }
        if(find||sign)continue;
    }
}
