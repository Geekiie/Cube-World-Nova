// Inside heights, beside the shelf and wind-bank builders.
int leewardRim(unsigned seed,int i,int x,int y,int rim) {
    const int r=islands[i].r;
    if(std::abs(y)<=7)return rim;
    const int sign=((seed>>(3*i))&1)?1:-1;
    const int cross=y*sign;
    const int shoulder=r/2-std::abs(x+r/4);
    if(cross>r/2 && shoulder>0)rim+=shoulder*(i%2?6:9);
    const int notch=r/3-std::abs(x-r/4);
    if(cross< -r/3 && notch>0)rim-=notch*(i==1 || i==3?13:7);
    return rim;
}

int shelfKeel(unsigned seed,int i,int x,int y,int rim) {
    const int r=islands[i].r;
    const int seam=caverns::wave(x+int((seed>>(4*i))&15),23)/3+(i%3-1)*3;
    const int height=(std::max)(0,(i==4?7:5)-std::abs(y-seam));
    return height*std::clamp(rim,0,r*r/2)/(r*r/2);
}

void highSedges(World &w,Zone &z,unsigned seed,int i) {
    const auto &s=islands[i];
    // Each tuft has a confirmed turf root. These are grass and ground leaves;
    // the Wind-plume and Edelweiss remain actual, singular gathered goods.
    const int stations[][2]={{-3,-4},{5,-4},{-7,6},{4,8},{-8,-5},{2,-10}};
    const int count=i==2?6:i==0?4:i==4?2:3;
    for(int n=0;n<count;++n) {
        const unsigned lay=caverns::hash(seed,i,n);
        const int dx=(i==4?(n?6:-6):stations[n][0])+int(lay%3)-1;
        const int dy=(i==4?(n?-10:10):stations[n][1])+int((lay>>3)%3)-1;
        for(int blade=0;blade<5;++blade) {
            const int x=s.u+dx+blade/2,y=s.v+dy+(blade%2)-(blade/3);
            if(i<4) {
                const auto bank=bankFrom(i);
                if(x>=bank.firstX-1 && x<=bank.lastX+2 &&
                   std::abs(y-bankAxis(bank,std::clamp(x,bank.firstX,bank.lastX)))<=5)continue;
            }
            if(std::abs(y-s.v)<=2 && x>=s.u-4 && x<=s.u+7)continue;
            const int wx=z.m_position[0]*256+x,wy=z.m_position[1]*256+y;
            const int datum=z.m_skyFloor+s.h;
            int top=datum+5;
            while(top>=datum-1 && w.getBlock(wx,wy,top,&z).blockType()==BlockAir)--top;
            if(top<datum-1 || w.getBlock(wx,wy,top,&z).blockType()!=BlockGrass)continue;
            Zone::Plant tuft;tuft.type=blade==3?PlantLeaf:((n+blade)&1)?PlantGrass2:PlantGrass3;
            tuft.position={Fixed(wx)+.5f,Fixed(wy)+.5f,Fixed(top+1)};
            tuft.rotation=float(54+int(lay%45)+blade*11);tuft.scale=blade==3?.11f:.085f+float(blade%3)*.013f;
            tuft.flags|=1<<PlantFlagSway;tuft.daylight=255.f;
            z.m_plants.push_back(tuft);
        }
    }
}

void windPrunedTree(World &w,Zone &z,unsigned seed,int i) {
    const auto &s=islands[i];
    const int u=s.u-(i==2?8:2),v=s.v+(i==2?4:-8)-int(seed&1);
    const int x=z.m_position[0]*256+u,y=z.m_position[1]*256+v;
    int root=z.m_skyFloor+s.h+5;
    while(root>=z.m_skyFloor+s.h && !w.getBlock(x,y,root,&z).isSolid())--root;
    if(w.getBlock(x,y,root,&z).blockType()!=BlockGrass)return;
    const Color bark(108,91,67),light(137,116,78);
    const auto log=[&](int dx,int dy,int dz,Color c) {
        place(w,z,u+dx,v+dy,root+dz,c,BlockTree|(1<<BlockFlagDestructible));
    };
    for(int h=1;h<=5;++h)log(0,0,h,h==1?light:bark);
    log(0,1,1,bark);log(-1,0,1,light);
    const int bend=i==2?-1:1;
    // Joined elbows, a protected bird-sized ledge and a longer windward bough.
    for(int j=1;j<=4;++j) {
        log(j,0,4+j/3,bark);
        log(j,bend,4+j/3,light);
        if(j>=2)log(j,2*bend,5,bark);
    }
    log(-1,0,4,bark);log(-2,0,4,light);log(-2,0,5,bark);
    for(int xx=-3;xx<=5;++xx)for(int yy=-3;yy<=3;++yy) {
        const int side=yy*bend;
        const int radius=(xx+1)*(xx+1)+yy*yy*2;
        const int sail=(xx-3)*(xx-3)+(side-1)*(side-1)*2;
        if(radius>9 && sail>8)continue;
        const int top=radius<=4 || sail<=3?7:6;
        const bool pale=(xx+yy+int(seed&3))%4==0;
        for(int h=6;h<=top;++h)place(w,z,u+xx,v+yy,root+h,
            h==7 || pale?Color(142,169,89):Color(94,136,81),BlockLeaves|(1<<BlockFlagDestructible));
    }
}

void sanctuaryStone(World &w,Zone &z,unsigned seed,int dx,int dy,int u,int v,int floor) {
    const int ax=std::abs(dx),ay=std::abs(dy);
    if(ax>13 || ay>8)return;
    const Color pearl(219,223,206),ledge(191,203,194),shade(151,174,183),gilt(219,201,145);
    const auto stone=[&](int dz,Color color){place(w,z,u,v,floor+dz,color,BlockBuilding);};
    const unsigned grain=caverns::hash(seed,dx,dy);
    if(ax<=12 && ay<=7) {
        const bool verge=(ax==12 || ay==7) && (grain&3)==0;
        if(!verge) {
            const bool runner=ay==3 && dx>=-9 && dx<=8 && (dx+12)%4!=0;
            const bool worn=((dx+13)/3+(dy+8)/2)%3==0;
            stone(0,runner?shade:worn?Color(200,206,184):ledge);
        }
    }
    // Two aisles of fitted stone, each with distinct breaks. Every surviving
    // lintel has a pier on one end. The central walking aisle stays open.
    const int bay=dx< -5?-10:dx>5?10:0;
    const int from=std::abs(dx-bay),side=dy<0?-1:1;
    const int height=bay==0?10:bay<0?8:9;
    const bool ruined=bay==(int(seed%2)?10:-10) && side==((seed&4)?1:-1);
    if(from<=1 && ay>=5 && ay<=7) {
        stone(1,shade);
        if(from==0 || ay==6)stone(2,ledge);
    }
    if(from==0 && (ay==6 || ay==7)) {
        const int shaft=ruined?(ay==7?4:3):height;
        for(int h=3;h<=shaft;++h)stone(h,h==3 || h==height-1?shade:pearl);
        if(!ruined)stone(shaft+1,ledge);
    }
    if(!ruined && from<=1 && ay>=5 && ay<=7)stone(height,ledge);
    if(!ruined && from==0 && ay<6) {
        const int reach=bay==0?6:bay<0?3:4;
        const int inset=6-ay;
        if(inset<=reach) {
            const int top=height+1+inset/2;
            stone(top-1,ledge);stone(top,inset==reach && bay!=0?gilt:pearl);
        }
    }
    if(!ruined && ay==6 && from>0 && from<=((side+(bay/10))%2?3:2)) {
        stone(height,shade);stone(height+1,pearl);
    }
    // Weathered shoulders under the Votive Wing at (+7,+2); both pickups sit
    // in the open aisle, on their original walkable floor.
    if(dx>=8 && dx<=11 && ay==4)stone(1,dx==11?gilt:ledge);
    if(dx==12 && ay<=4) {
        if(ay<=1)for(int h=1;h<=4;++h)stone(h,h==4?gilt:shade);
        if(ay>=1) {stone(2+ay,ledge);stone(3+ay,ay==4?gilt:pearl);}
    }
}
