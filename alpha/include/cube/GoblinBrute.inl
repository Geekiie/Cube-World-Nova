// Included inside vigil::art after Body and its per-device sprite cache.
// Keep the native ears, nose, eyes and profile at their original resolution.
// The foreman's cap, riveted apron, guards and knuckle irons are new geometry.
inline const Body *goblinBrute(SpriteManager *sprites)
{
    auto *base=sprites?sprites->sprite(SpriteGoblinHeadM03):nullptr;
    if(!base || !base->m_device || !base->m_voxels) return nullptr;
    auto *device=base->m_device;
    auto &model=shelf()[device][5100];
    if(model.skull) return &model;
    const int w=base->sizeX(),d=base->sizeY(),h=base->sizeZ();
    if(w<5 || d<4 || h<5) return nullptr;
    Clay face(w+6,d+6,h+8),torso(19,15,13),fist(9,11,9),shoe(9,11,9);
    constexpr Ink leather=0x583326,hide=0x904f28,hem=0xb8793b,iron=0x414659,
                  edge=0x778295,scarf=0xb6332e,lining=0x73212a,skin=0x8bba48;
    int top=-h,ear=0,earY=0,earZ=0;
    for(int z=0;z<h;++z)for(int y=0;y<d;++y)for(int x=0;x<w;++x) {
        const auto &pixel=base->voxel(x,y,z);
        if(base->isEmpty(&pixel,false))continue;
        const int u=x-w/2,v=y-d/2,t=z-h/2;
        face.cells[((t+face.h/2)*face.d+(v+face.d/2))*face.w+(u+face.w/2)]=pixel;
        top=(std::max)(top,t);
        if(u>ear) {ear=u;earY=v;earZ=t;}
    }
    if(top<0) return nullptr; // source still streaming
    const int span=(std::max)(2,(std::min)(h/2,w/2-1));
    const int depth=(std::max)(2,d/2-1);
    // A low, leather-bound cap with a short red crest. Leave the ears free.
    face.bevel(0,0,top,span,depth,1,leather);
    face.bevel(0,0,top+1,span-1,depth-1,1,iron);
    face.block(-1,-depth+1,top+2,1,depth-1,top+2,lining);
    face.block(0,-depth+1,top+3,0,depth-1,top+3,scarf);
    face.block(-1,depth,top,1,depth,top+1,gold);
    face.put(0,depth,top,ember);
    for(int s:{-1,1})face.put(s*(span-1),depth-1,top,gold);
    if(ear>2) {face.put(ear,earY,earZ-1,gold);face.put(ear,earY,earZ-2,pearl);}

    // Barrel chest with a narrower waist and asymmetric shoulder plates.
    torso.bevel(0,0,0,6,4,4,leather,2);
    torso.bevel(0,0,1,6,4,3,hide);
    torso.bevel(0,0,-3,5,4,1,iron);
    torso.block(-4,4,-2,4,4,2,leather);
    for(int x:{-4,-2,0,2,4})torso.stroke(x,4,-2,x,4,2,hide);
    torso.block(-5,4,-3,5,4,-3,shadow);
    torso.block(-1,5,-4,1,5,-2,gold);torso.put(0,5,-3,iron);
    for(int k=-4;k<=4;++k) {
        const int z=1+k/2;
        torso.block(k,5,z-1,k,5,z,iron);
        torso.block(k,-4,z-1,k,-4,z,iron);
        if(!(k&1))torso.put(k,5,z,hem);
    }
    torso.bevel(0,0,4,5,4,1,lining);
    torso.block(-3,4,4,3,4,4,scarf);
    torso.block(-3,-4,-2,-2,-4,3,scarf);
    for(int s:{-1,1}) {
        torso.bevel(6*s,0,2,2,3,2,skin);
        torso.bevel(6*s,0,3,2,3,1,s>0?iron:leather);
        torso.block(5*s,2,3,7*s,2,3,s>0?edge:hem);
        torso.put(s*6,3,3,gold);
        torso.bevel(4*s,4,-2,1,1,1,hide);
        torso.put(s*4,5,-2,hem);
    }
    torso.block(5,-2,4,7,2,4,edge);
    for(int y:{-1,1})torso.block(6,y,5,6,y,6,bone);
    // Plated back and brass knuckles over an exposed green palm.
    fist.bevel(0,0,0,3,3,3,leather,2);
    fist.bevel(0,1,0,3,2,2,skin);
    fist.bevel(0,-2,0,3,1,3,iron);
    fist.block(-2,-3,1,2,-3,1,edge);
    fist.block(-2,1,2,2,3,2,iron);
    for(int x:{-2,0,2}) {
        fist.block(x,3,-1,x,3,1,edge);
        fist.put(x,4,1,gold);
        fist.put(x,-3,0,hem);
    }
    fist.bevel(-3,1,0,1,1,1,skin);
    // Broad flat soles, toe cap, high cuff and a pair of copper buckles.
    shoe.bevel(0,0,-1,3,4,1,shadow);
    shoe.bevel(0,0,0,3,4,1,leather);
    shoe.bevel(0,-1,1,2,2,1,hide);
    shoe.block(-2,2,0,2,4,1,iron);
    shoe.block(-2,4,1,2,4,1,edge);
    for(int x:{-2,2})shoe.put(x,1,2,gold);
    model.chest=torso.bake(device);model.hands=fist.bake(device);
    model.feet=shoe.bake(device);model.skull=face.bake(device);
    return &model;
}

// Coral Grotto's urchin. Offset the latitude bands to break up the
// silhouette. Short lower needles leave room for the native slime bounce.
inline const Body *spinyUrchin(IDirect3DDevice9 *device)
{
    if(!device)return nullptr;
    auto &model=shelf()[device][5101];
    if(model.chest)return &model;
    constexpr Ink rind=0x30254b, plate=0x55366c, wave=0x318394, jade=0x59dacf,
        quill=0x7863aa, tip=0xf88d74, shade=0x191832;
    Clay shell(31,31,31);
    for(int x=-7;x<=7;++x)for(int y=-7;y<=7;++y)for(int z=-6;z<=6;++z) {
        if(x*x+y*y+z*z*5/4>48)continue;
        const int seam=(int(std::round(std::atan2(float(y),float(x))*3.1831f))+20)%2;
        shell.put(x,y,z,z<-2?shade:(seam?rind:plate));
    }
    for(int ring=-3;ring<=3;++ring) {
        const int count=16-std::abs(ring)*4;
        const float a=ring*.443f;
        for(int i=0;i<count;++i) {
            const float turn=(i+((ring&1)?.5f:0.f))*6.283185f/count;
            const float x=std::sin(turn)*std::cos(a),y=std::cos(turn)*std::cos(a),z=std::sin(a);
            if(y>.59f && std::abs(x)<.65f && std::abs(z)<.49f)continue;
            const float end=ring<0?(std::min)(-9.f/z,12.7f):((i+ring)&1)?14.4f:12.f;
            auto q=[](float v,float r){return int(std::lround(v*r));};
            auto segment=[&](float from,float to,Ink color,int radius=0) {
                shell.stroke(q(x,from),q(y,from),q(z,from),q(x,to),q(y,to),q(z,to),color,radius);
            };
            segment(5.f,7.1f,shade,1);
            segment(7.2f,7.3f,ring&1?wave:plate,1);
            // A one-voxel shaft needs face contacts. Diagonal-only
            // neighbors read as detached flecks from a grazing angle.
            int u=q(x,7.f),v=q(y,7.f),w=q(z,7.f);
            for(float d=7.125f;d<end+.125f;d+=.125f) {
                const float r=(std::min)(d,end);
                const Ink color=r<end-1.4f?quill:(i%3?jade:tip);
                const int a=q(x,r),b=q(y,r),c=q(z,r);
                if(a!=u) {u=a;shell.put(u,v,w,color);}
                if(b!=v) {v=b;shell.put(u,v,w,color);}
                if(c!=w) {w=c;shell.put(u,v,w,color);}
            }
        }
    }
    shell.stroke(0,0,6,0,0,8,shade,1);
    shell.stroke(0,0,9,0,0,13,quill);
    shell.stroke(0,0,13,0,0,15,tip);
    // Recessed mask framed by paired shell spots and pearl glints.
    shell.bevel(0,5,0,5,2,3,rind);
    for(int s:{-1,1}) {
        shell.block(2*s,7,-1,3*s,7,1,shade);
        shell.block(2*s,7,0,2*s,7,1,jade);
        shell.put(2*s,7,1,pearl);
        shell.put(4*s,7,-1,tip);
        shell.put(s,6,3,wave);
        shell.put(3*s,5,4,jade);
    }
    model.chest=shell.bake(device);
    return model.chest?&model:nullptr;
}
