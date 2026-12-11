int groveBrook(unsigned seed,int y) {
    return -22+int(std::lround(3.5*std::sin((y+int(seed%27))*.12)+1.8*std::sin(y*.26)));
}
int groveRise(unsigned seed,int x,int y) {
    const int brook=std::abs(x-groveBrook(seed,y));
    if(y>=-21 && y<=28 && brook<=2)return -1;
    if(x>=-13 && x<=38 && y>=-3 && y<=25)return 0;
    if(std::abs(x+30)<=5 && std::abs(y-18)<=5)return 0;
    if(std::abs(x)<=4 && y<4)return 0;
    const double high=1.4+1.6*std::sin((x+int(seed%11))*.13+y*.05)+1.2*std::cos(y*.19);
    const int rise=(std::max)(0,int(std::floor(high)));
    const int path=(std::min)(std::abs(x),std::abs(y-6));
    return (std::min)({rise,(std::max)(0,brook-3),(std::max)(0,path-2)});
}
bool groveWalk(int x,int y) {
    if(y<=1)return std::abs(x)<=2;
    if(y<=8 && std::abs(x-2*y)<=2)return true;
    if(std::abs(y-7)<=1 && x>=-10 && x<=30)return true;
    if(y>=7 && y<=21)for(int cx:{3,16,29})
        if(std::abs(x-cx)<=1)return true;
    return false;
}
// Use the original surface as the outermost tread. The inside of the grove
// then meets the surrounding country on a slope instead of a rectangular cut.
void woodlandFloor(World &w,Zone &z,const CrownPlan &p,WardPoint q,int x,int y,int h) {
    auto *field=w.getField(q.u,q.v,&z);if(!field || !field->m_size)return;
    const int edge=(std::min)({x+48,47-x,y+29,41-y});
    const bool entry=std::abs(x)<=5 && y<=0;
    const int rise=groveRise(p.key,x,y);
    int floor=h+rise;
    if(edge<10 && !entry) {
        int natural=field->m_groundZ+9;
        for(int i=field->m_size-1;i>=0;--i) {
            const auto &block=field->m_blocks[i];
            const int type=block.blockType();
            if(type==BlockTree || type==BlockLeaves || type==BlockAir)continue;
            natural=field->m_baseZ+i;break;
        }
        const float f=(10.f-edge)/10.f;
        floor+=int(std::lround((natural-floor)*f*f*(3.f-2.f*f)));
    }
    const unsigned clump=wollay::landHash(p.key,(x+50)/3,(y+32)/4);
    const int grain=int(clump%13)-6;
    const int bed=std::abs(x-groveBrook(p.key,y));
    const bool wet=bed<=1 && y>=-18 && y<=24;
    const int ring=(x+9)*(x+9)+(y-7)*(y-7);
    const bool worn=groveWalk(x,y) || (ring>=9 && ring<=17);
    const bool step=worn && ((x+2*y+64)%5<2 || ring>=9 && ring<=17);
    Color color=wet?Color(76+grain,92+grain,86+grain):
        step?Color(143+grain,141+grain,115+grain):worn?Color(114+grain,115+grain,90+grain):
        bed<=3?Color(82+grain,107+grain,83+grain):Color(90+grain,119+grain,75+grain);
    const int top=field->m_baseZ+field->m_size-1;
    if(floor<field->m_baseZ)field->resize(field->m_size+field->m_baseZ-floor,field->m_baseZ-floor);
    for(int j=top;j>floor;--j) {
        if(j>0)field->getMutableBlock(j-field->m_baseZ)=airCube;
        else put(w,z,q,j,{0,0,0},BlockAir,true);
    }
    for(int j=top+1;j<floor;++j)put(w,z,q,j,{98,101,87},BlockRock);
    put(w,z,q,floor,color,wet || step?BlockRock:worn?BlockGround:BlockGrass);
    if(wet && !((y==1 || y==9) && bed==0))put(w,z,q,floor+1,{72,128,135},BlockWater);
    else if(wet)put(w,z,q,floor+1,{133,137,117},BlockRock);
}

void groveTree(World &w,Zone &z,const CrownPlan &p,int gridX,int gridY,int h) {
    const unsigned shape=wollay::landHash(p.key,gridX,gridY);
    const int x=gridX+int(shape%7)-3,y=gridY+int((shape>>4)%7)-3;
    if(y>0 && x>-16 || std::abs(x)<=5 || std::abs(x-groveBrook(p.key,y))<4 ||
        std::abs(x+30)<=5 && std::abs(y-18)<=5)return;
    const int base=h+groveRise(p.key,x,y),height=9+int(shape%6);
    // Place each limb independently on either side of a streaming boundary.
    auto voxel=[&](int dx,int dy,int dz,Color color,int material) {
        auto q=site(p,Grove,x+dx,y+dy);
        if(inside(z,q))put(w,z,q,base+dz,color,material);
    };
    const int sign=shape&1?1:-1,side=shape&2?1:-1;
    for(int j=-2;j<=height;++j)for(int dx=0;dx<2;++dx) {
        voxel(dx,0,j,dx?Color(85,73,49):Color(76,65,48),BlockTree);
        if(j<height-2)voxel(dx,1,j,{80,69,49},BlockTree);
    }
    for(int arm=0;arm<3;++arm) {
        const int dx=arm==0?sign:arm==1?-sign:0,dy=arm==2?-side:arm==1?side:0;
        const int start=height-5+arm;
        for(int i=1;i<=4;++i) {
            const Color bark{88,74,51};
            voxel(i*dx,(i-1)*dy,start+i-1,bark,BlockTree);
            voxel(i*dx,i*dy,start+i-1,bark,BlockTree);
            voxel(i*dx,i*dy,start+i,bark,BlockTree);
            if(i<4)voxel(i*dx,i*dy,i==1?1:0,{94,81,56},BlockTree);
        }
        const int top=start+5+(arm==0?2:0);
        for(int dz=-2;dz<=2;++dz)for(int xx=-4;xx<=4;++xx)for(int yy=-4;yy<=4;++yy) {
            const int spread=xx*xx+yy*yy+3*dz*dz;
            if(spread>20 || spread>14 && (xx+yy+int(shape%7)+8)%5==0)continue;
            const int value=4*int((shape>>arm)%4);
            voxel(4*dx+xx,4*dy+yy,top+dz,dz>0?Color(83+value,121+value,66):
                Color(57+value,88+value,62),BlockLeaves);
        }
    }
}

void stoneArch(World &w,Zone &z,const CrownPlan &p,int arch,int h) {
    const int cx=3+13*arch;
    auto stone=[&](int x,int y,int dz,Color color,int material=BlockBuilding) {
        auto pos=site(p,Grove,cx+x,18+y);if(inside(z,pos))put(w,z,pos,h+dz,color,material);
    };
    for(int x=-5;x<=5;++x) {
        const int a=std::abs(x);
        const int outer=a==5?6:a==4?8:a==3?9:10;
        const int inner=a>=4?0:a==3?4:a==2?6:7;
        for(int dz=inner+1;dz<=outer;++dz)for(int y=-1;y<=1;++y) {
            const int grain=((x+8+2*y+23+dz/2)%4)*5;
            const Color face=arch==0?Color(118+grain,122+grain,96+grain):
                arch==1?Color(139+grain,134+grain,108+grain):Color(91+grain,107+grain,108+grain);
            stone(x,y,dz,dz==outer?Color(93+grain,119+grain,76):face);
        }
        if(a>=4)stone(x,-2,1,{115,120,101});
        if(a<4)stone(x,-1,0,{136,139,115},BlockRock);
    }
    const Color inlay=arch==0?Color(113,82,50):arch==1?Color(206,170,94):Color(65,82,84);
    for(int x=-2;x<=2;++x)for(int dz=8;dz<=11;++dz) {
        const int a=std::abs(x);
        const bool relief=arch==0?(x==0 && dz<=10 || dz>=9 && a==dz-8):
            arch==1?(x==0 || dz==9 && a<=1):((x==-1 && dz>=9 && dz<=10) || x==0 && (dz==8 || dz==11));
        if(dz<11 || a<2)stone(x,-2,dz,relief?inlay:Color(156,156,130));
    }
    const int side=arch==1?1:-1;
    for(int dz=1;dz<=9;++dz) {
        const int dx=side*(dz<5?5:dz<8?4:3);
        stone(dx,-2,dz,{105,82,52},BlockTree);
        if(dz==5 || dz==8)stone(dx+side,-2,dz,{97,78,52},BlockTree);
    }
    // Each lantern rests in its own dark iron cradle. The hood keeps the
    // colored glass legible against the sunlit stone on either approach.
    const int niche=-side*5;
    const Color flame=arch==0?Color(225,172,99):arch==1?Color(247,211,135):Color(135,195,191);
    lamp(w,z,p,Grove,cx+niche,16,h,{83,79,64},flame);
    stone(niche,-1,3,flame,13);
    stone(niche,-2,5,{95,91,70});
}
