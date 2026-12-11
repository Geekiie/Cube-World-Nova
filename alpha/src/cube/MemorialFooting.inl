#define NOVA_READING_BANK 1
// A journal records where its traveler died. Its stone needs room for another
// traveler to stand and turn the pages. Reserve its footing on the authority.
struct StoneSite {
    int x=0, y=0, floor=0, floating=0;
};
bool groundForMarker(World &w,int x,int y,int foot) {
    auto *field=w.getField(x,y);
    if(!field)return false;
    const auto below=w.getBlock(x,y,foot-1,nullptr).blockType();
    return below!=BlockAir && below!=BlockWater && below!=BlockLeaves && below!=BlockTree &&
        w.getBlock(x,y,foot,nullptr).blockType()==BlockAir &&
        w.getBlock(x,y,foot+1,nullptr).blockType()==BlockAir &&
        w.getBlock(x,y,foot+2,nullptr).blockType()==BlockAir;
}
bool openStep(World &w,int x,int y,int foot) {
    for(int dz:{0,-1,1}) if(groundForMarker(w,x,y,foot+dz))return true;
    return false;
}
bool placeForReader(World &w,int x,int y,int foot) {
    // A single dry voxel between two water steps is wide enough for the
    // origin but cannot accommodate both the model and a turning visitor.
    static constexpr int sides[][2]={{1,0},{0,1},{-1,0},{0,-1}};
    for(const auto &side:sides) {
        const int dx=side[0],dy=side[1];
        if(!openStep(w,x+dx,y+dy,foot) || !openStep(w,x+2*dx,y+2*dy,foot))continue;
        for(int turn:{-1,1}) {
            int ox=turn*dy,oy=-turn*dx;
            if(openStep(w,x+ox,y+oy,foot) && openStep(w,x+dx+ox,y+dy+oy,foot) &&
               openStep(w,x+2*dx+ox,y+2*dy+oy,foot))return true;
        }
    }
    return false;
}
// Keep selections in the same chamber. Water is traversable, a solid roof
// or a wall between the death and the reader's side is not.
bool sameOpening(World &w,const Life &life,int dx,int dy,int foot) {
    const int dz=foot-life.z;
    const int steps=2*(std::max)({std::abs(dx),std::abs(dy),std::abs(dz)});
    for(int i=1;i<steps;++i) {
        const float t=float(i)/steps;
        const int x=int(std::floor(life.x+.5+dx*t)), y=int(std::floor(life.y+.5+dy*t));
        const int z=int(std::floor(life.z+1.0+dz*t));
        if(!w.getField(x,y) || w.getBlock(x,y,z,nullptr).isSolid())return false;
    }
    return true;
}
StoneSite chooseStoneSite(World &w,const Life &life) {
    // Prefer the original cell, then an accessible bank near the fall. Search
    // around its depth so a death in a mine stays in that room.
    const int bx=life.x,by=life.y,bz=life.z;
    StoneSite best{bx,by,bz,0};
    int bestScore=100000;
    for(int ring=0;ring<=14 && ring*ring<bestScore;++ring) {
        for(int dy=-ring;dy<=ring;++dy)for(int dx=-ring;dx<=ring;++dx) {
            if((std::max)(std::abs(dx),std::abs(dy))!=ring)continue;
            const int horizontal=dx*dx+dy*dy;
            if(horizontal>=bestScore)continue;
            for(int off=0;off<=10;++off) {
                for(int sign=1;sign>=-1;sign-=2) {
                    if(!off && sign<0)continue;
                    const int z=bz+sign*off;
                    const int score=horizontal+2*off*off;
                    if(score>=bestScore || !groundForMarker(w,bx+dx,by+dy,z) ||
                        !placeForReader(w,bx+dx,by+dy,z) || !sameOpening(w,life,dx,dy,z))continue;
                    best={bx+dx,by+dy,z,0};bestScore=score;
                }
            }
        }
    }
    if(bestScore<100000)return best;
    auto *column=w.getField(bx,by);
    if(!column)return best;
    // When there is no shore, follow only contiguous water. A roof keeps
    // the memorial in its own flooded chamber.
    int top=bz;
    if(w.getBlock(bx,by,top,nullptr).blockType()!=BlockWater &&
       w.getBlock(bx,by,top-1,nullptr).blockType()==BlockWater)--top;
    if(w.getBlock(bx,by,top,nullptr).blockType()==BlockWater) {
        const int ceiling=(std::max)(3,column->m_baseZ+column->m_size+2);
        while(top<ceiling && w.getBlock(bx,by,top,nullptr).blockType()==BlockWater)++top;
        if(w.getBlock(bx,by,top,nullptr).blockType()==BlockAir &&
           w.getBlock(bx,by,top+1,nullptr).blockType()==BlockAir)return {bx,by,top,1};
    }
    return best;
}
