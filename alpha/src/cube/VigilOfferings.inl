// One physical bed of ash per fire. The blade, embers and flames are driven
// by the same host record as the interaction, point light and sound.
if(m_world.m_vigil && m_cubeSprite && vigil::fixture(object->unused38)) {
    const int t=object->unused38,i=vigil::area(t),k=vigil::slot(t);
    // Prompt-only trigger volumes never fall back to a stock lever,
    // altar, cloned inventory model or shortcut marker.
    if(!vigil::represented(i,k))continue;
    if(vigil::hearth(k)) {
        const auto &record=m_world.m_vigil->record;
        const bool bare=i==1&&k==vigil::Flame&&!(record.story&vigil::Kindled);
        const int fire=vigil::fireId(i,k);
        const bool hot=!bare&&vigil::lit(record,fire);
        const auto &at=object->position;
        plasma::Matrix<float> base;base.identity();
        base.translate(float(at[0]+m_drawOriginX),float(at[1]+m_drawOriginY),float(at[2])-.01f);
        base.rotateZ(21.f+float(67*fire%159));
        const float fade=distanceSquared<=objectFadeStart*objectFadeStart?1.f:
            (std::clamp)((objectFadeEnd-std::sqrt(distanceSquared))/(std::max)(.01f,objectFadeEnd-objectFadeStart),0.f,1.f);
        m_shader->setAlpha(fade);
        auto piece=[&](Sprite *mesh,plasma::Matrix<float> matrix,float width,float height,
                       const plasma::Vector<4,float> &shade) {
            if(!mesh)return;
            matrix.scale(width,width,height);
            matrix.translate(-.5f*mesh->sizeX(),-.5f*mesh->sizeY(),0.f);
            m_shader->setMatrices(matrix,view,m_projectionMatrix);
            m_shader->setMaterialColor(shade);
            mesh->draw();
        };
        piece(vigil::model(*this,vigil::Relic::Hearth),base,.052f,.051f,hot?
              plasma::Vector<4,float>{1.13f,.91f,.75f,1.f}:plasma::Vector<4,float>{.93f,.92f,.97f,1.f});
        if(!bare) {
            const float cycle=float(m_world.getClock()%60000)/60000.f;
            const float t=cycle*6.2831853f;
            const float pulse=std::sin(31.f*t+fire);
            const auto &v=*m_world.m_vigil;
            const bool drawing=i==1&&fire==1&&v.localScene==6&&v.localSite==1;
            float lift=drawing?std::clamp((v.age-1850.f)/1350.f,0.f,1.f):0.f;
            lift=lift*lift*(3.f-2.f*lift);
            auto sword=base;sword.translate(.035f,0.f,.10f+1.23f*lift);
            sword.rotateY(-11.f+31.f*lift);
            piece(vigil::model(*this,vigil::Relic::Brand),sword,.048f,.048f,
                  {hot?1.39f+.07f*pulse:1.04f,hot?1.16f:.86f,hot?.99f:.79f,1.f});
            const bool close=distanceSquared<52.f*52.f;
            if(hot&&lift<.1f) {
                auto *wisp=vigil::model(*this,vigil::Relic::Wisp);
                // Low tongues lick out from the socket. A longer flame behind
                // the blade leaves the incandescent spiral exposed at the front.
                for(int n=0;n<(close?5:2);++n) {
                    const float a=n*2.39996f+.22f*std::sin(29.f*t+fire);
                    const float sway=std::sin((55.f+4*n)*t+1.7f*n);
                    const float lick=std::sin((91.f-7*n)*t+n)+.35f*std::sin(139.f*t+fire);
                    const float r=n==0?.10f:n==1?.18f:.32f;
                    auto tongue=base;
                    tongue.translate(r*std::cos(a),r*std::sin(a),.215f);
                    tongue.rotateZ(57.29578f*a);
                    tongue.rotateY(-6.f+8.f*sway);
                    const float h=(n==0?.061f:n==1?.051f:.031f)*(1.f+.17f*lick);
                    piece(wisp,tongue,n<2?.048f:.034f,h,{1.4f,1.23f+.09f*sway,1.f,1.f});
                }
            }
            if(close) {
                for(int n=0;n<5;++n) {
                    const float a=n*2.46f,heat=.5f+.5f*std::sin((26.f+n*7)*t+a);
                    auto coal=base;
                    coal.translate(.34f*std::cos(a),.34f*std::sin(a),.372f+.021f*heat);
                    coal.rotateZ(n*141.f);
                    piece(m_cubeSprite,coal,.085f+.064f*heat,.051f,
                          {.89f+.5f*heat,(hot?.46f:.12f)+.24f*heat,.04f,1.f});
                }
                for(int n=0;n<(hot?8:2);++n) {
                    const float f=std::fmod(cycle*((hot?46.f:24.f)+n*3.f)+n*.382f,1.f);
                    const float a=fire+n*2.4f+1.4f*f+.32f*std::sin(27.f*t+n);
                    const float r=.16f+.24f*f;
                    auto speck=base;
                    speck.translate(r*std::cos(a)+.12f*f,r*std::sin(a),.39f+(hot?1.61f:.55f)*f);
                    const float s=(hot?.049f:.030f)*std::sin(f*3.14159265f);
                    if(s>.004f)piece(m_cubeSprite,speck,s,s*1.5f,{1.48f,.72f-.47f*f,.06f,1.f});
                }
            }
        }
        m_shader->setMaterialColor({1.f,1.f,1.f,1.f});
        m_shader->setAlpha(1.f);
        continue;
    }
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
