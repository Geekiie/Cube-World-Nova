// A single resident door, four meshes at most. Solid strips sink into
// the jambs. The rings brighten without rebuilding terrain or the sprites.
namespace town_depths::shutter {
namespace {
struct DoorCache {
    IDirect3DDevice9 *device=nullptr;
    int x=-1,y=-1,bed=0,columns=-1;
    unsigned seed=0;
    Playback play;
    struct Leaf {
        std::unique_ptr<Sprite> panel,ring;
        void build(IDirect3DDevice9 *d,const Frame &door,int side,int width) {
            panel.reset();ring.reset();
            if(width<=0)return;
            std::vector<Paint> rock(width*Layers*Height,Paint(0,0,0)),inlay=rock;
            sculpt(door,side,width,rock.data(),inlay.data());
            panel=std::make_unique<Sprite>(d,false);
            panel->setVoxels(width,Layers,Height,rock.data(),false);
            ring=std::make_unique<Sprite>(d,false);
            ring->setVoxels(width,Layers,Height,inlay.data(),false);
        }
    } leaf[2];
};
DoorCache &cache() {static DoorCache c;return c;}
}
void discard(IDirect3DDevice9 *device) {
    if(cache().device==device)cache()=DoorCache{};
}
void draw(GameController &g,const plasma::Matrix<float> &view,const plasma::Vector<4,float> &tint) {
    Frame door;
    const auto &eye=g.m_cameraPosition;
    if(!nearDoor(g.m_world,int(eye[0]),int(eye[1]),int(eye[2]),door))return;
    const Point centre(Fixed(door.x)+.5f,Fixed(door.y)+.5f,Fixed(door.bed+Height/2));
    if(!g.isSphereVisible(centre,20.f,178.f))return;
    auto &c=cache();
    if(c.device!=g.m_device || c.x!=door.x || c.y!=door.y || c.bed!=door.bed || c.seed!=door.seed) {
        c=DoorCache{};c.device=g.m_device;c.x=door.x;c.y=door.y;c.bed=door.bed;c.seed=door.seed;
    }
    const unsigned elapsed=g.m_world.m_client?
        c.play.elapsed(unsigned(g.m_world.getClock()),door.awake,door.columns):door.elapsed;
    const float travel=std::clamp(distance(elapsed),float(door.columns),float(door.columns+1));
    const float heat=std::clamp(elapsed/750.f,0.f,1.f);
    const float light=std::clamp(g.m_world.cubeLight(door.x,door.y+(eye[1]<centre[1]?-2:2),
                                door.bed+12,nullptr,0)/255.f,.38f,1.f);
    const int seam=door.x+(door.sign>0?1:0);
    for(int side:{-1,1}) {
        auto &leaf=c.leaf[side>0];
        const int width=Half+(side<0?1:0)-door.columns;
        if(c.columns!=door.columns)leaf.build(g.m_device,door,side,width);
        if(!leaf.panel)continue;
        const int direction=door.sign*side;
        plasma::Matrix<float> model;
        model.identity();
        model.translate(float(Fixed(seam)+g.m_drawOriginX)+direction*travel-(direction<0?float(width):0.f),
                        float(Fixed(door.y-1)+g.m_drawOriginY),float(door.bed+1));
        g.m_shader->setMatrices(model,view,g.m_projectionMatrix);
        g.m_shader->setMaterialColor(plasma::Vector<4,float>(1.f,1.f,1.f,light+.08f*heat)*tint);
        leaf.panel->draw();
        g.m_shader->setMaterialColor({tint[0],tint[1],tint[2],light*.51f+heat*1.1f});
        leaf.ring->draw();
    }
    c.columns=door.columns;
    g.m_shader->setMaterialColor(tint);
}
}
