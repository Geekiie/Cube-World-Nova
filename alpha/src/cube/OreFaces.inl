// Short stepped inclusions on exposed ore, cut by a growing dark fault
// after each confirmed strike. Rendering uses the ordinary world depth test.
if(m_player && !m_mapOpen && ore_mining::active(m_world) && m_cubeSprite) {
    const unsigned clock=unsigned(m_world.getClock());
    const auto eye=m_player->sightPosition();
    ore_mining::surveyFaces(m_world,m_oreSurvey,eye,int(clock));
    struct Face {int x,y,z,kind;float wear,distance;unsigned age;};
    std::vector<Face> ores;
    auto gatherFace=[&](int x,int y,int z,int kind,float done,unsigned age) {
        const plasma::Vector<3,Fixed> pos(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(z)+.5f);
        const float d=plasma::Vector<3,float>(pos-eye).squaredLength();
        if(d>22.f*22.f || !isSphereVisible(pos,1.f,25.f))return;
        if(ore_blocks::kind(m_world.getBlock(x,y,z,nullptr))!=kind)return;
        ores.push_back({x,y,z,kind,done,d,age});
    };
    const int ax=toBlock(eye[0])/256,ay=toBlock(eye[1])/256;
    for(int by=ay-1;by<=ay+1;++by)for(int bx=ax-1;bx<=ax+1;++bx) {
        auto *zone=bx>=0 && by>=0?m_world.zone(bx,by):nullptr;
        if(!zone)continue;
        for(const auto &h:zone->m_oreWear)if(clock-h.when<=20000u)
            gatherFace(h.x,h.y,h.z,h.kind,h.done,clock-h.when);
    }
    const auto worn=ores.size();
    for(const auto &o:m_oreSurvey.seen) {
        if(std::any_of(ores.begin(),ores.begin()+worn,[&](const Face &f){
            return f.x==o.x && f.y==o.y && f.z==o.z;
        }))continue;
        gatherFace(o.x,o.y,o.z,o.kind,0.f,20001u);
    }
    const auto cap=std::min(ores.size(),size_t(22));
    std::partial_sort(ores.begin(),ores.begin()+cap,ores.end(),[](const Face &a,const Face &b){
        if((a.wear>0.f)!=(b.wear>0.f))return a.wear>0.f;
        return a.distance<b.distance;
    });
    int budget=48;
    for(size_t i=0;i<cap && budget>0;++i) {
        const auto &o=ores[i];
        const int xyz[]={o.x,o.y,o.z};
        const auto &color=ore_blocks::palette[o.kind][2];
        const unsigned seed=ore_mining::keyOf(o.x,o.y,o.z);
        const float glint=std::max(0.f,1.f-std::abs(float((clock+seed%3200u)%3200u)-1600.f)/290.f);
        const float flash=std::max(0.f,1.f-float(o.age)/240.f);
        const float shine=.68f+.24f*glint+.32f*flash;
        const plasma::Vector<4,float> bright(color[0]*shine/255.f,color[1]*shine/255.f,color[2]*shine/255.f,1.f);
        const plasma::Vector<4,float> shadow(color[0]/815.f,color[1]/815.f,color[2]/815.f,1.f);
        const plasma::Vector<4,float> crack(.054f,.039f,.041f,1.f);
        for(int n=0;n<3 && budget>0;++n) {
            const float camera=float(m_cameraPosition[n]-Fixed(xyz[n]))-.5f;
            if(std::abs(camera)<=.5f)continue;
            const int side=camera>0.f?1:-1;
            if(m_world.getBlock(o.x+(n==0?side:0),o.y+(n==1?side:0),o.z+(n==2?side:0),nullptr).isSolid())continue;
            --budget;
            const int u=n==0?1:0,v=n==2?1:2;
            auto chip=[&](float a,float b,float width,float height,float depth,const plasma::Vector<4,float> &ink) {
                float center[3]={.5f,.5f,.5f},size[3]={};
                center[n]+=side*(.5f+depth*.5f);
                center[u]+=a*((seed>>n)&1u?-1.f:1.f);center[v]+=b;
                size[n]=depth;size[u]=width;size[v]=height;
                plasma::Matrix<float> m;
                m.identity();
                m.translate(float(Fixed(o.x)+m_drawOriginX)+center[0],float(Fixed(o.y)+m_drawOriginY)+center[1],float(o.z)+center[2]);
                m.scale(size[0],size[1],size[2]);m.translate(-.5f,-.5f,-.5f);
                m_shader->setMaterialColor(ink);
                m_shader->setMatrices(m,view,m_projectionMatrix);
                m_cubeSprite->draw();
            };
            chip(-.19f,-.08f,.33f,.17f,.023f,shadow);
            chip(.085f,.056f,.31f,.16f,.026f,shadow);
            chip(-.19f,-.035f,.28f,.072f,.042f,bright);
            chip(.085f,.105f,.25f,.072f,.048f,bright);
            chip(.29f,.215f,.12f,.105f,.033f,bright);
            if(o.wear<=0.f)continue;
            chip(.005f,.045f,.065f,.30f,.057f,crack);
            chip(-.072f,.19f,.21f,.06f,.06f,crack);
            if(o.wear>.28f) {
                chip(-.15f,.30f,.058f,.22f,.064f,crack);
                chip(.098f,-.10f,.235f,.071f,.068f,crack);
                chip(.19f,-.225f,.055f,.25f,.072f,crack);
            }
            if(o.wear>.58f) {
                chip(-.115f,-.04f,.25f,.06f,.076f,crack);
                chip(-.22f,-.16f,.055f,.23f,.08f,crack);
                chip(-.32f,-.26f,.24f,.055f,.084f,crack);
                chip(.28f,-.34f,.22f,.055f,.088f,crack);
            }
        }
    }
}
