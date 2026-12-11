static int wardBarrowProduce(int activity) {
    const int code=((activity&wollay::AtInn)?1:0)|((activity&wollay::HasStock)?2:0)|((activity&wollay::AtSupper)?4:0);
    if(code==1)return SpritePumpkin;
    if(code==2)return SpritePineapple;
    if(code>=3) {
        static const int models[]={nova::modelSlot("zz-nova-fieldcraft","crop-melon.cub",SpritePumpkin),
            nova::modelSlot("zz-nova-fieldcraft","crop-cabbage.cub",SpritePumpkin),nova::modelSlot("zz-nova-fieldcraft","crop-carrot.cub",SpriteCarrot),
            nova::modelSlot("zz-nova-fieldcraft","crop-corn-cob.cub",SpritePumpkin),nova::modelSlot("zz-nova-fieldcraft","crop-berries.cub",SpritePumpkin)};
        return models[code-3];
    }
    return SpriteSack;
}
// Draw the same Alpha crate, axle and handles at their independent berth or in Orrin's hands.
static void drawWardBarrow(World &world,CubeShader *shader,const plasma::Matrix<float> &base,
                           const plasma::Matrix<float> &view,const plasma::Matrix<float> &projection,
                           const plasma::Vector<4,float> &tint,float wheelAngle,int cargoModel) {
    shader->setMaterialColor(tint);
    auto part=[&](int id,float x,float y,float z,float width,float depth,float height,bool wheel=false) {
        auto *s=world.m_spriteManager.sprite(id);if(!s || !s->sizeX() || !s->sizeY() || !s->sizeZ())return;
        auto model=base;model.translate(x,y,z);
        if(wheel){model.rotateY(90.f);model.rotateZ(wheelAngle);}
        model.scale(width/s->sizeX(),depth/s->sizeY(),height/s->sizeZ());
        model.translate(-s->sizeX()*.5f,-s->sizeY()*.5f,-s->sizeZ()*.5f);
        shader->setMatrices(model,view,projection);s->draw();
    };
    part(SpriteOpenCrate,0.f,0.f,.85f,1.9f,2.2f,.72f);
    for(int side:{-1,1}) {
        part(SpriteBarrel,float(side),0.f,.48f,.94f,.94f,.22f,true);
        part(SpriteBench,side*.55f,-1.38f,.76f,.13f,1.5f,.17f);
        part(SpriteBench,side*.59f,-.65f,.35f,.13f,.18f,.65f);
    }
    if(cargoModel>=0) {
        if(cargoModel==SpriteWoodLog) {
            for(int i=-1;i<=1;++i)part(cargoModel,.42f*i,.06f,1.18f,.40f,1.42f,.38f);
        } else for(int i=-1;i<=1;++i)
            part(cargoModel,i*.41f,i==0?.36f:-.20f,1.28f,.66f,.72f,cargoModel==SpriteSack?.79f:.62f);
    }
}
