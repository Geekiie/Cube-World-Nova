// Sorted equal-height columns share one native lattice mesh per visible
// run. A removed pane splits a run, leaving that gap open on the next frame.
namespace window_frames {
constexpr int Fine = 6;            // voxels to the block
constexpr float Far = 120.f;       // beyond this a frame is not drawn

inline Sprite *model(IDirect3DDevice9 *device, int width, int height, int axis, bool leftEdge, bool rightEdge) {
    static std::map<int, std::unique_ptr<Sprite>> kept;
    static IDirect3DDevice9 *owner=nullptr;
    if(owner!=device){kept.clear();owner=device;}
    const int key = (width*(window_rule::MaxTall+1)+height)*8 + axis * 4 + (leftEdge ? 2 : 0) + (rightEdge ? 1 : 0);
    auto found = kept.find(key);
    if (found != kept.end()) return found->second.get();
    using Color = plasma::Vector<3, unsigned char>;
    const Color frame(77, 42, 18), bar(66, 36, 16);
    auto sprite = std::make_unique<Sprite>(device, false);
    const int tall=Fine*height,wide=Fine*width;
    if(axis)sprite->resize(1,wide,tall);else sprite->resize(wide,1,tall);
    for(int a=0;a<wide;++a)for(int z=0;z<tall;++z) {
        const bool mullion=a%Fine==0,right=rightEdge && a==wide-1,foot=z%Fine==0,head=z==tall-1;
        if(!mullion && !right && !foot && !head)continue;
        const bool edge=(a==0 && leftEdge) || right || z==0 || head;
        (axis ? sprite->voxel(0, a, z) : sprite->voxel(a, 0, z)) = edge ? frame : bar;
    }
    sprite->updateMesh();
    return kept.emplace(key, std::move(sprite)).first->second.get();
}

inline void draw(GameController &g, Zone &zone, float fadeStart, float fadeEnd, const plasma::Matrix<float> &view,
                 const plasma::Matrix<float> &projection, const plasma::Vector<4, float> &tint) {
    const auto &frames=zone.m_windowFrames;
    if(frames.empty() || fadeEnd<=0.f)return;
    const float reach=(std::min)(fadeEnd,Far),start=(std::min)(fadeStart,reach*.9f);
    const int cx=int(g.m_cameraPosition[0]),cy=int(g.m_cameraPosition[1]),span=int(reach)+1;
    constexpr float voxel=1.f/float(Fine),inset=.5f-.5f*voxel;
    auto intact=[&](const auto &f) {
        const auto *field=g.m_world.getField(f.x,f.y,&zone);
        if(!field || !field->m_blocks)return false;
        const int base=f.z-field->m_baseZ;
        if(base<0 || base+f.height>field->m_size)return false;
        for(int h=0;h<f.height;++h)if(!window_panes::pane(field->m_blocks[base+h]))return false;
        return true;
    };
    for(size_t i=0;i<frames.size();) {
        const auto &f=frames[i++];
        if(std::abs(f.x-cx)>span || std::abs(f.y-cy)>span || !intact(f))continue;
        int width=1;
        while(i<frames.size() && width<window_rule::MaxWide &&
              window_panes::follows(frames[i-1],frames[i]) && intact(frames[i])){++i;++width;}
        const int lx=f.axis?0:1,ly=f.axis?1:0,mid=f.z+f.height/2;
        const float half=.5f*float(width-1);
        const plasma::Vector<3,Fixed> middle{Fixed(f.x)+(.5f+lx*half),Fixed(f.y)+(.5f+ly*half),Fixed(f.z)+.5f*f.height};
        if(!g.isSphereVisible(middle,.5f*f.height+.8f+half,reach+half))continue;
        auto delta=plasma::Vector<3,float>(middle-g.m_cameraPosition);
        delta[f.axis]=(std::max)(0.f,std::fabs(delta[f.axis])-half);
        const float d2=delta.squaredLength();
        if(d2>reach*reach)continue;
        const bool leftEdge=!window_panes::pane(g.m_world.getBlock(f.x-lx,f.y-ly,mid,nullptr));
        const bool rightEdge=!window_panes::pane(g.m_world.getBlock(f.x+width*lx,f.y+width*ly,mid,nullptr));
        Sprite *sprite=model(g.m_device,width,f.height,f.axis,leftEdge,rightEdge);
        if(!sprite)continue;
        const int light=g.m_world.cubeLight(f.x+lx*(width/2),f.y+ly*(width/2),mid,&zone,0);
        plasma::Matrix<float> pose;
        pose.identity();
        pose.translate(float(g.m_drawOriginX+Fixed(f.x))+(f.axis?inset:0.f),
                       float(g.m_drawOriginY+Fixed(f.y))+(f.axis?0.f:inset),float(f.z));
        pose.scale(voxel,voxel,voxel);
        g.m_shader->setAlpha(d2>start*start?(reach-std::sqrt(d2))/(reach-start):1.f);
        g.m_shader->setMaterialColor({tint[0],tint[1],tint[2],float((std::max)(70,light))/255.f*tint[3]});
        g.m_shader->setMatrices(pose,view,projection);
        sprite->draw();
    }
}
}
