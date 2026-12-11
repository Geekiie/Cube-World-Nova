void crownSaddle(GameController &g,const Creature &c,const Matrix &view,float floor,float height,float width,float length,Color light) {
    const auto &pose=c.m_animationState;
    Sprite &shell=*pose.m_chestSprite;
    const float cx=shell.sizeX()*.5f,cy=shell.sizeY()*.5f;
    auto block=[&](float x,float y,float z,float w,float d,float h,const Color &colour) {
        auto *cube=g.m_cubeSprite;if(!cube || !cube->sizeX())return;
        Matrix m=pose.m_chestMatrix;
        m.translate(x,y,z);m.scale(w/cube->sizeX(),d/cube->sizeY(),h/cube->sizeZ());
        m.translate(-.5f*cube->sizeX(),-.5f*cube->sizeY(),-.5f*cube->sizeZ());
        g.m_shader->setMaterialColor(colour*light);g.m_shader->setMatrices(m,view,g.m_projectionMatrix);cube->draw();
    };
    const Color leather(.40f,.24f,.14f,1),edge(.53f,.34f,.20f,1),iron(.65f,.63f,.48f,1);
    for(float along:{.32f,.67f}) {
        const int row=int(shell.sizeY()*along);
        int first=-1,last=-1,previous=-1;
        for(int x=0;x<shell.sizeX();++x) {
            int z=shell.sizeZ()-1;
            for(;z>=0;--z){const auto &v=shell.voxel(x,row,z);if(v[0] || v[1] || v[2])break;}
            if(z<0)continue;
            if(first<0)first=x;
            last=x;
            block(x+.5f,row+.5f,z+1.10f,1.02f,1.20f,.26f,leather);
            if(previous>=0 && previous!=z) {
                const float h=float(std::abs(previous-z));
                block(float(x),row+.5f,(previous+z)*.5f+1.f,.26f,1.2f,h+.27f,edge);
            }
            previous=z;
        }
        if(first<0)continue;
        for(int side:{-1,1}) {
            const int x=side<0?first:last;
            int top=-1,bottom=shell.sizeZ();
            for(int z=0;z<shell.sizeZ();++z) {
                const auto &v=shell.voxel(x,row,z);
                if(v[0] || v[1] || v[2]){top=z;bottom=(std::min)(bottom,z);}
            }
            const float face=x+.5f+.57f*side,mid=.5f*(top+bottom+1);
            block(face,row+.5f,mid,.28f,1.20f,top-bottom+1.28f,leather);
            for(float y:{-.12f,1.12f})block(face+side*.19f,row+y,mid,.22f,.24f,1.47f,iron);
            for(float z:{-.62f,.62f})block(face+side*.19f,row+.5f,mid+z,.22f,1.39f,.23f,iron);
            block(face+side*.31f,row+.55f,mid+.02f,.17f,.69f,.21f,iron);
        }
    }
    // The top of the existing brass-tipped pin is the root of the cloth.
    Form flag(g,view,c.m_drawnPosition,0);
    flag.base=pose.m_chestMatrix;
    flag.base.translate(cx+width*(12.5f/31.f-.5f),cy+length*(23.5f/37.f-.5f),floor+height*(21.2f/24.f));
    const float gust=6.28318531f*float((g.m_world.m_time+unsigned(c.m_id&511)*10u)%23700u)/23700.f;
    const float wind=32.f*std::sin(float(g.m_world.m_time%391000u)/391000.f*6.28318531f);
    flag.base.rotateZ(wind+8.f*std::sin(gust));
    static const int hoist=nova::modelSlot("zzz-nova-motion","50-crownback-hoist.cub",-1);
    static const int fly=nova::modelSlot("zzz-nova-motion","51-crownback-swallowtail.cub",-1);
    const float a=.065f*width,b=.14f*width;
    flag.part(hoist,0,0,0,a,.035f*width,.09f*width,light,0,0,0,.5f);
    flag.base.translate(a*.93f,0.f,0.f);flag.base.rotateZ(18.f*std::sin(gust-.8f));
    flag.part(fly,0,0,0,b,.046f*width,.09f*width,light,-5.f*std::sin(gust-1.2f),0,0,.5f);
}
