// Landmarks use the geometry of the supplied traversal, condensed into
// traversable districts. Coordinates are measured from the entrance toward
// the horizon. Left/right hand paths rejoin the main climb at different
// levels; when a site returns later its old footings are still identifiable.
void Plan::landmarks() {
    if(i<=6 || i==17)shrines();
    else if(i<=12)undercroft();
    else if(i<=19)lothric();
    else farLands();
}

void Plan::shrines() {
    switch(i) {
    case 0:case 17: {
        // The same flooded basin by daylight and in the absence of flame.
        // On the return trip one side of the memorial arcade has fallen.
        const bool night=i==17;
        for(int s:{-1,1}) {
            for(int t=0;t<24;++t) {
                int y=7+t*3,x=trail(i,y)+s*(8+(t%4)*3);
                if(y>=49 && abs(x)<=28)x=s*(32+(t%4)*3);
                grave(x,y,3+int(grain(s,t)%5),s*(t%3));
                if(t%4==0)grave(x+s*4,y-2,4,s);
            }
            for(int k=0;k<6;++k) {
                int x=s*(38+int(grain(k,s)%9));
                rock(x,42-k*8,7,13+int(grain(s,k)%12),-s*5);
            }
            arch(s*19,-75,0,10,12,false,night && s<0);
            colonnade(s*34,-45,7,4,10,true,s<0 || night);
            for(int k=0;k<8;++k) {
                int x=s*(14+k*2),y=-80+k*3;
                grave(x,y,4+(k%3),-s);
                beam(x,y,2,x+s*9,y-4,14,p.rock);
            }
            if(!night)brazierCup(s*7,-79,0,5);
            foliage(s*22,-79,23,0);
            for(int j=0;j<7;++j)
                beam(s*22,-79,10+j,s*(12-j),-69+j,2+j,timber,0,BlockTree);
            if(!night)lamp(s*7,-13,4);
        }
        // The first crystal lizard sits in a cold side pocket behind the bend.
        fissure(61,-81,14,20,true);
        for(int k=0;k<8;++k) {
            int x=46+k*4,y=-70+int(grain(k,31)%6);
            beam(x,y,0,x+3,y-1,6+k%5,0x88bdda,1);
            dot(x+3,y-1,7+k%5,0xe8fcff);
        }
        light(56,-69,3,true);
        arch(0,-81,0,9,15,false,night);
        for(int side:{-1,1}) {
            box(side*9,-82,0,3,1,14,timber);
            for(int k:{2,6,11})box(side*9,-80,k,3,0,1,iron);
            post(side*7,-80,2,11,brass);
        }
        if(night) {
            facade(0,-89,0,24,23,false);
            for(int j=0;j<6;++j)grave(-53+j*5,-67,3+j%3,-2);
        }
        break;
    }
    case 1: {
        // The sunken ash circle and its five thrones occupy the living end
        // of the shrine. There are two ways around the tall central seat.
        for(int q=6;q<=19;q+=3)disk(-12,56,-1,q,1,q%2?p.wall:p.rock,1,BlockRoad);
        for(int n=0;n<5;++n) {
            int x=-30+n*13,y=14+abs(n-2)*6;
            int z=level(x,y);
            int h=n==2?17:n==0?6:9+n%3;
            dais(x,y,z,n==2?6:4,h,n==2);
            arch(x,y-5,z,7,h+12);
            for(int side:{-1,1}) {
                int u=x+side*5;
                tapers(u,y+4,z,5);
                light(u,y+4,z+3);
            }
        }
        for(int s:{-1,1}) {
            colonnade(s*36,42,8,5,12,true);
            colonnade(s*36,42,8,5,27,true);
            for(int y=20;y<74;y+=12) {
                pillar(s*36,y,-2,32,2);
                tapers(s*33,y+2,0,5);
            }
            for(int t=0;t<4;++t)niche(s*26,-15-t*15,0,12,t==2);
            for(int k=0;k<24;++k) {
                int x=s*(34+k),z=level(x,71);
                dot(x,71,z,glaze(timber,p.rock));
            }
        }
        // Narrow road outside the shrine leading to the lone swordsman.
        tower(-80,-18,12,33,true);
        spire(-71,37,10,41);
        bridge(-67,23,12,22,3,false);
        facade(0,-82,0,29,31,true);
        for(int y:{-65,-43,-19,6,32,65})rib(0,y,0,33,24);
        for(int a:{-16,16}) {
            box(a,39,-2,4,2,2,oak);
            tapers(a,39,0,6);
        }
        break;
    }
    case 2: {
        // Sun-bleached tower tops over the deep, dark stair to Vordt.
        tower(-39,22,14,29,false);
        tower(48,65,12,26,true);
        colonnade(-42,-25,9,4,17,true);
        bridge(0,8,16,40,4,false);
        for(int s:{-1,1}) {
            spire(s*43,-67,10,46);
            standard(s*23,4,21,-s);
            for(int k=0;k<7;++k) {
                int x=s*15,y=-6-k;
                disk(x,y,level(x,y),3,2,k%3?0xbb7833:0xe9ac4d,0,BlockLeaves);
            }
            for(int j=0;j<8;++j) {
                int x=s*(28+j*2),y=19+j;
                beam(x,y,7,x-s*7,y,15+j/2,bone,1);
            }
        }
        galleryHall(34,34,28,5,12,true);
        arch(0,-13,0,14,16);
        for(int j=0;j<9;++j) {
            int a=31+j%3;
            dot(a,-67+j*5,1,0x8bd2fa);
            dot(-a,-63+j*4,1,0xaac8f2);
        }
        break;
    }
    case 3: {
        hall(35,31,10,13,13,true);
        hall(-50,66,10,11,10,true);
        hall(64,58,14,12,12,false);
        hall(75,-23,8,14,11,true);
        bridge(13,10,11,22,3,true);
        pennants(-38,39,27,30,17);
        cages(29,6,7,3,true);
        tower(80,13,10,36,true);
        for(int side:{-1,1}) {
            colonnade(34*side,-48,7,5,10,true,side<0);
            hall(side*34,-77,10,9,9,true);
            brazierCup(side*26,-72,0);
            for(int k=0;k<4;++k)foliage(side*(23+k*4),-73-k*3,17+k,0);
        }
        colonnade(0,-81,6,6,12,false);
        for(int j=0;j<300;++j) {
            int x=int(grain(j,0)%61)-30,y=-74+int(grain(j,1)%54);
            if(abs(x)+abs(y+48)>18)dot(x,y,-1,j%2?0x884960:0x6b424d,BlockGround);
        }
        ashlands(5,-58,42,180,false);
        break;
    }
    case 4: {
        for(int k=0;k<18;++k) {
            int y=8+int(grain(k,3)%75),x=(k%2?1:-1)*(22+int(grain(64,k)%56));
            foliage(x,y,12+int(grain(k,26)%11),k%3?0x846036:0xad642d);
        }
        for(int s:{-1,1}) {
            for(int t=0;t<5;++t) {
                int x=s*(13+t*4),y=16-t*6;
                beam(x-3,y,0,x+3,y,9,timber);
                beam(x+3,y,0,x-3,y,9,timber);
            }
            colonnade(s*34,-44,8,3,10,true,true);
            for(int k=0;k<4;++k) {
                rock(s*(25+k*4),-79+3*k,6,13+k*3,-s*4);
                foliage(s*(28+k*4),-80+4*k,15+k,0x678353);
            }
        }
        arch(0,-12,0,11,13,false,true);
        colonnade(0,-81,8,4,9,false,true);
        for(int n=0;n<40;++n) {
            int x=int(grain(n,i)%69)-34,y=-79+int(grain(n,2)%62);
            if(!court(x,y) && !alley(i,x,y))box(x,y,0,1,1,n%5+1,p.rock);
        }
        break;
    }
    case 5: {
        // Roof buttresses, the deep aisle and the red-robed congregation.
        galleryHall(36,38,32,7,14);
        for(int s:{-1,1}) {
            tower(s*45,24,11,35,true);
            for(int k=0;k<5;++k) {
                int y=-71+k*13;
                beam(s*48,y,1,s*37,y,25,p.wall,2);
                beam(s*48,y,18,s*37,y,29,p.edge,1);
                pillar(s*49,y,0,18,1);
            }
            for(int k=0;k<7;++k)tapers(s*30,-72+k*7,0,5);
            spire(s*23,-87,8,45);
        }
        bridge(0,3,18,42,4,false);
        for(int k=0;k<6;++k) {
            int y=-86+k;
            box(0,y,k,15-k,1,2,k%2?p.rock:p.edge);
            tapers(0,y+1,k+2,23-2*k);
        }
        box(0,-82,7,8,1,3,p.wall);
        box(0,-82,10,10,2,1,p.edge);
        tapers(0,-81,11,17);
        break;
    }
    case 6: {
        for(int k=0;k<3;++k) {
            const auto b=brazier(k);
            const int x=b.x,y=b.y-8;
            for(int h=0;h<25;++h) {
                int w=h<3?6:h>21?5:4;
                disk(x,y,h,w,1,h%6?p.wall:p.edge,2);
            }
            for(int d:{-1,1}) {
                post(x+d*3,y+4,0,25,p.rock);
                tapers(x+d*5,y+4,0,3);
            }
            disk(x,y,25,6,2,p.rock,2);
            disk(x,y,27,4,1,iron);
            light(x,y+4,4);
        }
        for(int s:{-1,1}) {
            for(int j=0;j<6;++j) {
                int x=s*(12+j*7),y=23+int(grain(j,s)%17);
                foliage(x,y,15+j,0x586c39);
            }
            colonnade(35*s,-52,8,4,12,true);
            for(int k=0;k<6;++k) {
                int y=-15-11*k;
                box(38*s,y,0,1,5,23,p.rock);
                tapers(s*32,y,0,4);
            }
            pillar(s*10,-12,0,20,2);
            box(s*12,-13,0,3,0,18,timber);
            standard(15*s,-15,19,-s);
        }
        for(int y:{-19,-43,-66})rib(0,y,0,35,18);
        facade(0,-83,0,34,31,false);
        for(int k=0;k<47;++k) {
            int x=int(grain(k,2)%48)-24,y=-72+int(grain(k,3)%47);
            beam(x,y,-1,x+3,y+2,-1,k%2?iron:p.banner);
        }
        break;
    }
    }
}

void Plan::undercroft() {
    switch(i) {
    case 7: {
        // Deep bays and narrow slots overhead. Lamps run all the way up
        // to the guide and under the rope walk, not just around the boss.
        for(int s:{-1,1}) {
            colonnade(s*36,-46,7,6,14,true);
            colonnade(s*41,21,7,4,13,true);
            for(int j=0;j<14;++j) {
                int y=-79+10*j,x=s*40;
                box(x,y,0,1,4,29,p.rock);
                for(int n=1;n<18;n+=4) {
                    box(x-s*2,y,n,0,4,1,p.wall);
                    for(int k=-3;k<=3;k+=2) {
                        dot(x-2*s,y+k,n+1,bone);
                        dot(x-3*s,y+k,n+1,p.edge);
                    }
                }
                if(j%2)brazierCup(x-5*s,y,0,4);
            }
            for(int j=0;j<8;++j) {
                int y=-9+8*j,x=trail(i,y)+8*s;
                lamp(x,y,level(x,y)+4);
                light(x,y,level(x,y)+3);
            }
            for(int y:{-63,-42,-27})light(s*8,y,6);
            rock(s*23,-80,9,32,-s*6);
        }
        for(int y=-78;y<=52;y+=15)rib(0,y,0,37,y<0?26:17);
        for(int y=-83;y<54;++y)for(int x=-40;x<=40;++x) {
            if((x+44)%17<3 && y%11<5)continue;
            int k=30+(40-abs(x))/3;
            dot(x,y,k,p.rock);
            if(y%12==0)dot(x,y,k-1,p.wall);
        }
        facade(0,-84,0,41,36,true);
        bridge(-2,5,13,31,3,true);
        cages(10,12,4,3,true);
        break;
    }
    case 8: {
        // Branching roots meet a shelf of high dark rock over the lake.
        for(int n=0;n<18;++n) {
            int side=n%2?1:-1,x=side*(35+n%5*3),y=-72+8*n;
            rock(x,y,9,19+n%7*3,side*3);
            beam(x,y,33,x-side*23,y-11,37,timber,2);
            beam(x-side*23,y-11,37,x-side*32,y-24,34,timber,1);
            beam(x,y,25,x+3*side,y-3,0,timber,1);
            if(n%3==0)brazierCup(x-4*side,y,0,2);
        }
        for(int x=-27;x<=27;x+=9) {
            int h=22+int(grain(x,1)%18);
            rock(x,-85,8,h,-6);
            post(x,-81,1,h/2,0xb34e32);
            light(x,-80,3);
        }
        for(int s:{-1,1}) {
            colonnade(73*s,-32,5,5,7,true,true);
            for(int j=0;j<7;++j) {
                int x=(22+3*j)*s,y=-80+3*j;
                beam(x,y,0,x-6*s,y-1,9+j,bone);
                beam(x-6*s,y-1,9+j,x-9*s,y-1,11+j,bone);
            }
        }
        colonnade(0,68,8,5,10,false,true);
        ashlands(0,-47,46,200,true);
        break;
    }
    case 9: {
        // Snowy river approach curves up onto the cathedral arcade.
        for(int side:{-1,1}) {
            for(int j=0;j<5;++j) {
                int y=43-10*j,x=trail(i,y)+10*side;
                int z=level(x,y);
                pillar(x,y,z,9,1);
                disk(x,y,z+9,3,1,0xe0f3ff,0,BlockSnow);
                post(x,y,z+10,z+14,iron);
                light(x,y,z+14,true);
                beam(x,y,z-1,x,y,z-9,p.wall,1);
                if(j<4)beam(x,y,z+1,trail(i,y-10)+10*side,y-10,level(trail(i,y-10)+10*side,y-10)+1,p.edge);
            }
            spire(side*38,30,7,39);
            spire(side*28,-78,9,54);
            hall(side*68,-12,10,11,15,false,true);
            foliage(side*32,46,14,0xc4d6e8);
            for(int k=0;k<6;++k) {
                int y=-69+k*10;
                box(side*34,y,0,2,1,2,timber);
                post(side*33,y,1,3,oak);
                if(k%2)tapers(side*30,y,1,4,true);
            }
        }
        galleryHall(36,35,31,6,11);
        for(int k:{-1,1})standard(24*k,-74,27,-k);
        for(int k=0;k<20;++k) {
            int y=25-k;
            post(-42,y,0,8,p.wall);
            dot(-42,y,9,0xe3f4ff,BlockSnow);
        }
        break;
    }
    case 10: {
        // A single broad stair climbing between the colossal pedestals,
        // with a dark break in the ivory of the devoured god's chamber.
        for(int s:{-1,1}) {
            spire(s*36,9,12,64);
            spire(s*51,-63,8,47);
            for(int k=0;k<48;++k) {
                int z=level(s*11,k);
                post(s*11,k,z-2,z+2,p.wall);
                dot(s*11,k,z+3,0xecf8ff,BlockSnow);
                if(k%9==0)pillar(s*11,k,z+3,5,1);
            }
            niche(s*17,26,16,20,true);
            for(int k=0;k<5;++k) {
                int y=-68+12*k;
                pillar(s*33,y,0,35,1);
                box(s*33,y,1,2,2,1,ash);
            }
        }
        facade(0,1,10,32,42,true);
        galleryHall(38,38,36,5,12,true);
        for(int n=0;n<25;++n) {
            int x=int(grain(n,i)%47)-23;
            beam(x,-84,13,x+4,-78,2,0x332538,1);
        }
        break;
    }
    case 11: {
        // Long two-storey rows of cells. The floor recedes at the center,
        // leaving the barred gallery and its chains silhouetted overhead.
        for(int s:{-1,1}) {
            for(int z:{-10,6}) {
                for(int j=0;j<11;++j) {
                    int x=29*s,y=41-10*j;
                    box(x,y,z,7,0,12,p.wall);
                    box(x,y-5,z+12,7,5,1,p.rock);
                    box(36*s,y-5,z,1,4,13,p.wall);
                    for(int d=1;d<=9;d+=2) {
                        if(j%4==1 && d<5)continue;
                        post(22*s,y-d,z,z+11,iron);
                    }
                    beam(22*s,y-9,z+6,22*s,y-1,z+6,p.rock);
                    box(27*s,y-6,z,1,2,1,oak);
                    if(j%3==1)light(21*s,y-4,z+6);
                }
            }
            colonnade(38*s,-24,9,5,21,true);
            for(int n=0;n<5;++n)brazierCup(s*14,29-n*22,0,3);
        }
        cages(5,-38,5,3,true);
        cages(-19,-19,0,2,false);
        bridge(0,4,11,39,4,false);
        bridge(0,-55,10,40,4,false);
        facade(0,-84,0,37,31,false);
        break;
    }
    case 12: {
        // Lord of Cinder's hall, leaning piers, flames and broad throne.
        for(int s:{-1,1}) {
            spire(s*35,20,9,33,s*12);
            colonnade(s*34,-48,7,5,19,true);
            for(int j=0;j<5;++j) {
                int y=-18-j*14;
                pillar(36*s,y,0,28,2);
                box(39*s,y,0,1,7,32,p.rock);
                screen(s*37,y,12,3,15,true,0xb76a3c);
                brazierCup(s*31,y,0,5);
            }
            for(int j=0;j<8;++j) {
                int x=12+j;
                beam(x*s,-82,0,(x+2)*s,-80,8+j%3,bone);
            }
        }
        for(int y:{-69,-50,-31,-12})rib(0,y,0,34,24);
        facade(0,-88,0,35,33,false);
        dais(0,-83,0,7,15,true);
        disk(0,-81,10,7,2,iron);
        disk(0,-81,12,6,2,0xe45d2d);
        for(int n=-4;n<=4;++n)post(n,-81,14,15+int(grain(n,i)%5),n%2?0xff9c3e:0xffcb58);
        light(0,-79,16);
        break;
    }
    }
}

void Plan::lothric() {
    switch(i) {
    case 13:
        galleryHall(35,36,30,5,12);
        for(int s:{-1,1}) {
            tower(s*50,24,12,32,false);
            foliage(s*22,35,14,0xc68639);
            for(int j=0;j<6;++j) {
                int y=-67+9*j;
                box(s*32,y,0,2,0,2,timber);
                box(s*32,y+1,0,2,0,1,oak);
                tapers(s*33,y+3,0,4);
            }
            for(int k=0;k<4;++k) {
                int y=-71+14*k;
                pillar(s*35,y,0,30,2);
                screen(s*37,y,8,5,21,true,0xf4a65b);
            }
            post(s*2,-83,0,31,oak);
            for(int k=0;k<31;k+=2)beam(-2,-83,k,2,-83,k,brass);
            niche(s*15,-80,0,15,true);
        }
        bell(0,25,17,5);
        break;
    case 14:
        // Fly over two battlements and rejoin the road between the
        // heralds. The open bridge leaves sky right down to its parapet.
        for(int s:{-1,1}) {
            tower(s*42,15,14,30,true);
            tower(s*31,-84,11,43,true);
            for(int v=-78;v<=-16;++v) {
                int x=s*32;
                bool gap=v> -52 && v< -44 && s>0;
                if(!gap)post(x,v,0,v%3?1:2,p.wall);
                if(!gap)dot(x,v,3,p.edge);
                if((v+78)%15==0) {
                    box(x+s,v,0,1,1,4,p.rock);
                    box(x+s,v,4,2,2,1,p.edge);
                    post(x+s,v,5,8,p.wall);
                    post(x,v,8,9,bone);
                    beam(x+2*s,v,6,x-s,v,12,iron);
                }
            }
            for(int j=0;j<7;++j) {
                int y=12+5*j,x=trail(i,y)-9*s,z=level(x,y);
                box(x,y,z,1,2,3,p.rock);
                dot(x,y,z+4,p.inlay);
                if(j%3==0)brazierCup(x,y,z+3,2);
            }
        }
        facade(0,-82,0,29,41,true);
        bridge(0,29,19,47,4,false);
        for(int k=0;k<30;++k) {
            int x=int(grain(k,14)%58)-29,y=-78+int(grain(14,k)%58);
            if(abs(x)>15)beam(x,y,-1,x+2,y-1,-1,k%3?p.rock:brass);
        }
        break;
    case 15:
        // Map tables and wax baths below open roof windows. The exposed
        // southern gallery over the books is guarded by three winged knights.
        for(int s:{-1,1}) {
            for(int v:{8,26,44}) {
                library(s*23,v,level(s*23,v),10,23);
                box(s*20,v+2,20,11,1,1,timber);
            }
            library(s*58,41,0,11,15);
            spire(s*48,-70,10,55);
            for(int j=0;j<4;++j)screen(s*39,-69+j*13,7,5,24,true,0xffedd0);
        }
        disk(-11,28,13,5,3,iron,2);
        disk(-11,28,15,4,1,wax);
        for(int k=0;k<6;++k)post(-14+k,31,11+k%3,15,wax);
        tapers(-11,32,16,7);
        galleryHall(34,37,35,6,14,true);
        facade(0,-9,0,28,45,true);
        for(int k=0;k<6;++k)box(0,-78-k,k,15-k,1,1,k%3?p.wall:p.edge);
        dais(0,-85,3,6,12,true);
        for(int side:{-1,1})standard(side*19,-80,22,-side);
        break;
    case 16:
        for(int s:{-1,1}) {
            colonnade(s*37,-42,7,5,19,true,true);
            for(int j=0;j<7;++j) {
                int x=s*(25+j*3),y=-72+j*13;
                foliage(x,y,19+j%4,0x628056);
                beam(x,y,13,x-s*8,y+6,27,timber,1,BlockTree);
                if(j%2==0)nest(x+s*3,y+5,0);
            }
            for(int j=0;j<6;++j) {
                int x=s*(9+j*4),y=-85+2*j;
                rock(x,y,6,18+j,2*s);
                post(x,y+4,0,6+j,0x61744c,BlockLeaves);
                if(j%3==0)light(x,y+5,5,true);
            }
            for(int n=0;n<4;++n)foliage(s*(13+n*8),40-n*4,16+n,0x57734d);
        }
        for(int y:{-69,-43,-17})rib(0,y,0,35,25,true);
        arch(0,-13,0,13,13);
        nest(0,-84,0);
        break;
    case 18:
        for(int s:{-1,1}) {
            tower(s*33,-18,10,28,false);
            tower(s*25,-80,11,33,true);
            colonnade(s*47,-44,8,5,16,true,s>0);
            colonnade(s*50,24,8,3,10,true);
            for(int k=0;k<4;++k) {
                int x=s*(14+7*k),y=-76-2*k;
                pillar(x,y,0,19,1);
                if(k%2==0)standard(x,y,23,-s);
            }
        }
        arch(0,-78,0,12,17);
        // The climb starts on the far side of the east court. Its return
        // projects over the arena, stopping ten blocks beside the wyvern.
        for(int x=10;x<=35;++x) {
            box(x,-48,7,0,2,1,x%6?glaze(slate,p.rock):iron);
            if(x%5==0)box(x,-48,6,0,2,1,iron);
        }
        for(int s:{-1,1}) {
            for(int x=36;x<=55;++x) {
                int y=-48+s*5,h=max(0,49-x);
                post(x,y,0,h+1,p.wall);
                dot(x,y,h+2,p.edge);
            }
            brazierCup(39,-48+s*6,8,2);
        }
        break;
    case 19:
        // Behind the massive bell the stone yields to a cloud surface.
        for(int s:{-1,1}) {
            tower(40*s,25,12,40,true);
            colonnade(39*s,-12,8,3,17,true,true);
            for(int j=0;j<8;++j) {
                int x=(37+int(grain(s,j)%9))*s,y=-72+j*8;
                disk(x,y,-1,8,1,0xb8b7b3);
                if(j%3==0) {
                    pillar(x,y,0,6+j*2,1);
                    standard(x,y,15+j*2,-s);
                }
            }
        }
        arch(0,-7,7,19,23);
        bell(0,-6,19,9);
        for(int t=-33;t<=33;t+=12) {
            int y=-86+int(grain(i,t)%4);
            rock(t,y,7,8+abs(t)/2,3);
            for(int k=0;k<5;++k)disk(t,y+4,-1,5+k,1,k%2?p.ground:p.edge,2);
        }
        break;
    }
}

void Plan::farLands() {
    switch(i) {
    case 20: {
        // The final incline sheds its paving until a single ashen summit
        // remains. The sword field carries all the way down the shoulders.
        for(int n=0;n<16;++n) {
            int s=n%2?1:-1,x=s*(36+int(grain(n,3)%35)),y=37-8*n;
            int h=18+int(grain(n,i)%27);
            rock(x,y,7+n%4,h,s*(h/3));
            if(n%3==0)spire(x+s*9,y,6,h,-s*16);
        }
        for(int s:{-1,1}) {
            for(int k=0;k<7;++k) {
                int x=s*(10+k*5),y=-84+int(grain(k,s)%6);
                int notch=s<0&&k<5?min(13,6+k*2):0;
                rock(x,y,5,10+k*4-notch,5*s);
                beam(x,y,3,x+s*12,y-5,19+k*3-notch,p.rock,1);
            }
        }
        ashlands(0,-15,82,1350,true);
        for(int n=0;n<127;++n) {
            int x=int(grain(n,2)%59)-29,y=int(grain(n,3)%57)-76;
            if((x*x+(y+48)*(y+48))>260)dot(x,y,-1,n%5?0xc16e53:0xffb16b);
        }
        for(int k:{-1,1})light(k*21,-70,3);
        break;
    }
    case 21: {
        // Snowfield above the Corvian village. The wolf route winds high
        // on the left. The other door enters the painter's library.
        tower(46,34,13,37,false);
        bridge(-5,8,16,43,3,true);
        hall(-60,-36,13,13,15,false,true);
        library(-60,-43,0,10,12);
        library(-60,-24,0,9,12);
        for(int n=0;n<6;++n) {
            int s=n%2?1:-1;
            hall(s*(18+n*3),-65+n*11,7,9,10+n%3,n%2,true);
            pennants(s*14,-65+n*11,s*34,-59+n*11,14);
        }
        for(int n=0;n<21;++n) {
            int s=n%2?1:-1,x=s*(12+int(grain(i,n)%60)),y=-12+int(grain(n,i)%87);
            foliage(x,y,12+n%9,0xc4d6e8);
        }
        arch(0,-79,0,9,13);
        for(int s:{-1,1})fissure(s*32,-84,16,17,true);
        break;
    }
    case 22: {
        // Ice forms the distal wall. The broad arches of the aqueduct
        // remain above the memorial when sighting back across the lake.
        fissure(0,-86,26,35,true);
        colonnade(0,-78,9,5,18,false);
        for(int s:{-1,1}) {
            for(int n=0;n<9;++n) {
                rock(s*(33+n%4*4),-74+12*n,7,13+n,s*4,true);
                beam(s*39,-72+n*12,4,s*27,-61+n*12,25,0x99c4ee,1);
            }
            foliage(19*s,-76,24,0xc4d6e8);
            for(int j=0;j<4;++j)grave((9+j*3)*s,-79,4+j);
        }
        box(0,-80,0,3,2,2,p.rock);
        post(0,-80,2,11,p.edge);
        beam(-3,-80,8,3,-80,8,p.edge);
        for(int n=0;n<350;++n) {
            int x=int(grain(n,59)%59)-29,y=-74+int(grain(n,65)%48);
            dot(x,y,-1,n%5?0xd8edff:0xabc3d1,BlockGround);
        }
        break;
    }
    case 23: {
        // Nave seen from the chapel stairs. Wax and ash gather under the
        // black timbers, with the execution bell over the apse.
        for(int s:{-1,1}) {
            spire(s*27,1,8,33);
            hall(s*42,24,9,13,12,true,true);
            for(int n=0;n<5;++n) {
                int y=-70+11*n;
                box(32*s,y,0,1,1,26,timber);
                beam(32*s,y,26,0,y,42,timber,1);
                box(32*s,y+4,0,2,0,2,oak);
                tapers(34*s,y+3,0,4);
            }
            standard(s*22,-78,17,-s);
            foliage(s*39,50,18,0xc4d6e8);
        }
        galleryHall(35,36,25,5,12,true);
        bell(0,-81,15,7);
        for(int j=0;j<4;++j) {
            box(0,-79-j,j,11-j,1,1,p.wall);
            tapers(0,-79-j,j+1,14);
        }
        break;
    }
    case 24: {
        // Gravity has turned a belfry sideways across the route. Its roof
        // and one intact arch form the threshold into the last descent.
        for(int s:{-1,1}) {
            for(int j=0;j<4;++j) {
                int x=s*(24+j*9),y=32-j*29;
                spire(x,y,9+j,28+8*j,16*-s);
                for(int k=0;k<10;++k) {
                    int u=x+int(grain(k,j)%17)-8,v=y+int(grain(j,k)%18)-9;
                    if(abs(u)<90)box(u,v,level(u,v),2,1,k%6+1,k%3?p.wall:p.edge);
                }
            }
        }
        for(int d=0;d<62;++d) {
            int u=d-31,z=9+d/3;
            for(int k=-10;k<=10;++k) {
                int w=10-abs(k)/2;
                if((k+d)%5)dot(u,-44+k,z+w,d%9?p.wall:p.edge);
                if(abs(k)>8)post(u,-44+k,z-w,z+w,p.rock);
            }
        }
        arch(0,-34,0,14,16,false,true);
        bridge(0,-16,14,32,3,false);
        ashlands(0,-35,63,440,false);
        break;
    }
    case 25: {
        for(int s:{-1,1}) {
            spire(46*s,24,10,24,-s*11);
            for(int n=0;n<7;++n) {
                int x=s*(37+n%3*4),y=-70+n*11;
                rock(x,y,8,20+n*2,s*4);
                beam(x,y,0,x+s*4,y+7,27,timber,1,BlockTree);
                beam(x+s*4,y+7,27,x-s*32,y-4,39,timber,2,BlockTree);
                if(n%2==0)brazierCup(x-4*s,y,0,3);
            }
            for(int k=0;k<8;++k) {
                int u=s*(14+k*2);
                beam(u,-83,0,u+s*5,-74,19+k,p.rock,2);
            }
        }
        fissure(0,-86,22,32);
        arch(0,-14,0,11,15,false,true);
        for(int k=0;k<16;++k) {
            int x=23+k,y=14-k;
            box(x,y,2+k,1,2,1,oak);
            if(k%4==0)post(x,y+2,0,k+3,timber);
        }
        ashlands(0,-48,48,260,true);
        break;
    }
    case 26: {
        for(int s:{-1,1}) {
            colonnade(s*37,-23,9,6,20,true);
            for(int j=0;j<7;++j) {
                int x=38*s,y=-78+j*18;
                pillar(x,y,0,31,2);
                screen(x-s,y,12,5,16,true,0x9eb3b4);
                for(int k=0;k<5;++k) {
                    int u=x-3*s,b=y-6+k;
                    post(u,b,9+int(grain(u,b)%11),26,k%3?0x526c49:0x688258,BlockLeaves);
                }
            }
            for(int k=0;k<6;++k) {
                int y=-70+k*12,x=s*16;
                box(x,y,0,1,1,1,p.wall);
                post(x,y,1,5,p.edge);
                disk(x,y,6,2,1,p.inlay);
            }
            spire(s*30,-84,11,53);
        }
        facade(0,-81,0,28,38,true);
        bridge(4,9,14,41,4,false);
        ashlands(0,-31,56,1080,false);
        break;
    }
    case 27: {
        galleryHall(36,36,31,6,12);
        for(int side:{-1,1}) {
            spire(42*side,-70,11,42);
            for(int k=0;k<5;++k) {
                int y=-75+k*13;
                screen(side*37,y,6,5,24,true,0xd6d5ad);
                pillar(side*34,y,0,32,2);
                tapers(32*side,y,1,5);
            }
            for(int n=0;n<5;++n)foliage(19*side,43-n*11,12+n,0x935355);
        }
        // A scorched bridge on the left serves the dragon mechanism. Both
        // ends join dry ground. Its diagonal wing is a trail of burnt tiles.
        for(int y=-19;y<=47;++y) {
            for(int x=-37;x<=-27;++x) {
                int d=x+32;
                bool scorch=abs(d-(y+12)%15+5)<3 || (abs(y-12)<15 && d<0);
                RGB tile=scorch?(grain(x,y)%9?0x39333a:0xcf5a30):p.wall;
                dot(x,y,-1,tile);
            }
            for(int side:{-1,1}) {
                int u=-32+side*6;
                if(abs(y-18)>4 && abs(y-37)>3)post(u,y,0,y%7?1:3,p.wall);
                if(y%12==0)brazierCup(u,y,2,3);
            }
        }
        arch(-32,36,0,8,11,false,true);
        ashlands(0,28,39,550,false);
        break;
    }
    case 28: {
        // Jagged ceiling mouths and offset walls sell the volume behind
        // Midir. Cool practicals pick out the edge of the wet floor.
        for(int s:{-1,1}) {
            for(int j=0;j<11;++j) {
                int x=s*(41+int(grain(s,j)%8)),y=-81+j*12;
                rock(x,y,9,32+int(grain(j,2)%17),3*s);
                beam(x,y,27,x-s*31,y+4,39,p.rock,2);
                for(int n=0;n<5;++n) {
                    int u=x-s*int(grain(n,j)%36),v=y+n;
                    post(u,v,28+int(grain(j,n)%9),41,p.rock);
                }
                if(j%2==0)light(x-s*6,y,5,true);
            }
        }
        fissure(0,-88,37,34);
        for(int y=-82;y<10;++y)for(int x=-40;x<=40;++x) {
            if((y+90)%14<=2 || abs(x+10)<4)continue;
            dot(x,y,40+int(grain(x/4,y/4)%3),p.rock);
        }
        for(int k=0;k<115;++k) {
            int x=int(grain(k,3)%67)-33,y=-80+int(grain(k,5)%58);
            if(!court(x,y) && !alley(i,x,y))post(x,y,0,1+k%5,p.wall);
        }
        break;
    }
    case 29: {
        // Open dunes. The only tall skyline left is a broken pointed arch
        // and the distant jagged silhouette of the buried city.
        for(int side:{-1,1}) {
            for(int n=0;n<5;++n) {
                int x=side*(17+n*13),y=-87+int(grain(side,n)%6);
                if(n!=1 && n!=3)spire(x,y,5+n%3,13+6*n,side*(8+n));
                else {
                    int h=n*3+4;
                    for(int j=-5;j<=5;++j)
                        post(x+j,y,0,h-abs(j)+int(grain(j,n)%3),glaze(ash,p.rock,2));
                    beam(x-4,y,h,x+5,y+4,h+5,p.wall,1);
                }
                rock(x-side*5,y,10,13+n,side*6);
            }
            for(int k=0;k<12;++k) {
                int x=side*(34+int(grain(k,7)%38)),y=27-8*k;
                grave(x,y,2+k%4,2*-side);
            }
            pillar(side*18,39,0,17,2);
            beam(side*18,39,15,side*9,39,21,p.wall,1);
        }
        arch(31,-67,0,8,14,false,true);
        facade(-44,2,0,18,25,false);
        for(int k=0;k<140;++k) {
            int x=int(grain(k,7)%67)-33,y=-79+int(grain(k,1)%65);
            if(!court(x,y))box(x,y,0,1,1,1+k%2,p.wall);
        }
        break;
    }
    }
}

// Optional routes and landmark silhouettes. Preserve the breaks in the
// skyline around the eclipse. A traveler should be able to identify the
// side of a gate from its approach before the destination text appears.
void Plan::sideRoutes() {
    for(const auto &q:ways.d) {
        if(q.id<0)continue;
        int sign=(q.number%2)?1:-1;
        auto x=[&](int forward,int side){return q.dx*forward-q.dy*side;};
        auto y=[&](int forward,int side){return q.dy*forward+q.dx*side;};
        int u=x(88,8*sign),v=y(88,8*sign);
        if(i==0 || i==17 || i==4 || i==6 || i==21) {
            grave(u,v,5,-sign);
            grave(x(83,11*sign),y(83,11*sign),4);
        } else if(i==8 || i==25 || i==28) {
            rock(u,v,3,8,3*sign,i==28);
        } else if(i==7 || i==11) {
            cages(u,v,0,1,false);
        } else {
            pillar(u,v,0,8,1);
            post(u,v,8,14,iron);
            dot(u,v,11,palettes[q.id].inlay);
        }
        if(q.dx) {
            for(int n=0;n<5;++n) {
                int a=79-n*4,b=4+n*3;
                int at=x(a,b*sign),bt=y(a,b*sign);
                int z=level(at,bt);
                post(at,bt,z-1,z+n/2,n%3?p.rock:p.wall);
                if(n==1)light(at,bt,z+2,i==9||i==22||i==28);
            }
        }
    }
    switch(i) {
    case 0:case 17:
        // A dry turn behind the cataract opens onto the crystal hollow.
        rock(59,-52,6,16,4,true);
        rock(79,-52,6,18,-6,true);
        beam(59,-52,11,78,-52,16,p.rock,2);
        for(int j=0;j<10;++j) {
            int u=55+j,v=-49+j%3,h=5+j%4;
            beam(u,v,0,u+2,v-2,h,0x73a3bb);
            dot(u+2,v-2,h+1,0xbdedff);
        }
        light(67,-50,3,true);
        break;
    case 2:case 14: {
        // The split corpse draped over the crenellations. One folded
        // wing is still attached. A row of pale ribs marks the old stair.
        const int s=i==2?-1:1;
        const RGB hide=i==2?0x64584c:0x544044;
        for(int j=0;j<30;++j) {
            int x=s*(28+j),y=37-j/3,z=9+(j<18?j/2:9-(j-18)/2);
            disk(x,y,z,3,4,hide);
            post(x,y,z+3,z+5+j%3,bone);
            if(j%3==0) {
                beam(x,y-2,z+1,x-s*4,y-6,z-4,bone);
                beam(x-s*4,y-6,z-4,x-s*3,y-6,z-7,p.edge);
            }
        }
        for(int k=0;k<24;++k) {
            int y=31-k,x=s*(45+k/2);
            beam(x,y,18+k/2,x+s*(18-k/2),y,11+k/4,k%6?hide:p.rock);
            if(k%6==0)beam(x,y,18+k/2,x+s*(23-k/2),y-4,10+k/4,bone);
        }
        box(26*s,37,8,3,3,3,hide);
        box(22*s,38,7,2,2,2,p.wall);
        for(int d:{-1,1}) {
            beam(26*s,37+2*d,11,31*s,38+5*d,17,bone);
            dot(24*s,37+3*d,9,i==2?0x272331:0xff8742);
            dot(21*s,38+d,6,bone);
        }
        break;
    }
    case 3:
        // Narrow handcart with an iron rim beside the hanging road.
        for(int s:{-1,1})for(int d=-3;d<=3;++d)
            for(int k=-3;k<=3;++k)if(d*d+k*k>=4 && d*d+k*k<=10)
                dot(48+3*s,37+d,3+k,iron);
        box(48,38,3,2,4,1,oak);
        for(int s:{-1,1}) {
            box(48+2*s,38,4,0,4,2,timber);
            beam(48+2*s,34,4,48+2*s,28,1,oak);
        }
        break;
    case 4:
        for(int k=0;k<5;++k) {
            int x=-24-k*6;
            post(x,63,0,8,timber);
            beam(x-3,63,3,x+3,63,7,oak);
            dot(x,64,5,bone);
        }
        break;
    case 6:
        for(int j=0;j<42;++j) {
            int x=int(grain(j,21)%99)-49,y=int(grain(j,30)%94)-50;
            if(!scars(i,x,y))continue;
            beam(x,y,0,x+2,y,1,bone);
            post(x-1,y+1,0,2,0x827b30,BlockLeaves);
        }
        break;
    case 8:
        // Ridge on the back of the Demon King's chamber. The first light
        // banks left under a root arch before the arena becomes visible.
        for(int k=-53;k<0;++k) {
            int h=3+(k+60)%5;
            post(k,-88,0,h,p.rock);
            dot(k,-88,h+1,glaze(p.wall,p.rock));
            if(k%12==0)light(k,-90,h);
        }
        beam(-52,-98,0,-60,-95,16,timber,1);
        beam(-60,-95,16,-63,-80,2,timber,2);
        for(int k=0;k<6;++k)brazierCup(-55,-86+10*k,0,2);
        break;
    case 11:
        for(int k=0;k<4;++k) {
            int u=53-k*10;
            arch(u,-69,0,7,8,true);
            post(u,-75,2,14,iron);
            if(k%2==0)light(u,-72,4);
        }
        break;
    case 15:
        // An irregular line of books is the clue that the last stack is
        // open behind its end panel. The stairs meet the upper roof walk.
        library(43,-24,0,8,18);
        library(44,-13,0,7,15);
        for(int k=0;k<16;++k) {
            int y=k-8;
            for(int s:{-1,1})post(42+4*s,y,0,k+2,timber);
            if(k%6==0)light(46,y,k+4);
        }
        break;
    case 16:
        for(int n=0;n<5;++n) {
            int y=-4-n*6;
            beam(-84,y,0,-80,y,12+n,timber,1,BlockTree);
            beam(-80,y,12+n,-70,y,4,0x607449,1,BlockLeaves);
            post(-72,y,1,7,timber,BlockTree);
        }
        break;
    case 19:
        for(int s:{-1,1}) {
            pillar(62+9*s,-53,0,14,1);
            box(62+9*s,-43,0,0,11,2,p.wall);
        }
        nest(64,-66,0);
        break;
    case 21:
        // Covered return below the Corvian roofs.
        for(int d=0;d<29;++d) {
            int x=-52+d;
            box(x,-36,9,0,5,1,d%4?timber:oak);
            if(d%6==0)for(int s:{-1,1})post(x,-36+s*5,0,10,oak);
            if(d%3)post(x,-31,6+d%3,9,0xaec7de);
        }
        light(-31,-40,6);
        break;
    case 23: {
        // The winch in the red, fly-ridden crypt opens the chapel steps.
        // Place its wheel behind the real lever without obstructing it.
        for(int d=-6;d<=6;++d)for(int n=-6;n<=6;++n) {
            int q=d*d+n*n;
            if((q>=22 && q<=37)||!d||!n||abs(d)==abs(n))
                dot(60+d,24,8+n,q>=22?oak:iron);
        }
        for(int s:{-1,1}) {
            pillar(60+s*9,27,0,15,1);
            post(60+s*7,29,2,18,iron);
        }
        box(63,30,17,22,18,2,p.rock);
        for(int k=0;k<7;++k) {
            int y=5+6*k;
            pillar(76,y,0,15,1);
            if(k%2)light(77,y,5);
        }
        for(int x=46;x<=85;++x)for(int y=13;y<=42;++y) {
            int z=level(x,y);
            unsigned n=grain(x,y,i);
            if(n%3==0)dot(x,y,z-1,n%9==0?0x542539:0x812e3a);
            if(n%5==0 && !alley(i,x,y))post(x,y,z,z+int(n%3),0x98394c,BlockLeaves);
        }
        break;
    }
    case 24: {
        // The southern wall is now the floor of a ruined reading room.
        for(int j=0;j<15;++j) {
            int y=5+3*j;
            beam(45,y,12,80,y,32,j%4?p.wall:p.edge,1);
            if(j%3==0)pillar(78,y,0,30,2);
        }
        for(int n=0;n<9;++n) {
            int x=59+(n%3)*6,y=12+(n/3)*9;
            box(x,y,3,2,2,1,timber);
            for(int s:{-1,1})for(int d:{-1,1})post(x+2*s,y+2*d,0,2,oak);
            box(x+2,y,4,0,2,1,n%2?bone:iron);
        }
        for(int n=0;n<24;++n) {
            int x=-31+int(grain(n,5)%39),y=12+int(grain(n,3)%20);
            int z=level(x,y);
            if(!alley(i,x,y))box(x,y,z,1,1,1+n%3,n%2?p.edge:p.wall);
        }
        break;
    }
    case 25:
        // The high roots from the footage can actually be crossed. Below,
        // the low route through the pools remains open.
        for(int x=-54;x<=54;++x) {
            int y=rootBranch(x),z=gallery(i,x,y);
            for(int s:{-1,1}) {
                int v=y+s*4;
                post(x,v,z-3,z-(x%5!=0),x%3?timber:oak,BlockTree);
                if(x%13==0)beam(x,v,z-2,x+4,v+6*s,z+5,timber,1,BlockTree);
                if(x%17==0)post(x,v,0,z,timber,BlockTree);
            }
        }
        for(int s:{-1,1}) {
            foliage(s*44,32,19,0);
            for(int j=0;j<5;++j)beam(s*44,32,20,s*(j*5+12),16,22+j,oak,1,BlockTree);
        }
        break;
    case 26: {
        // White flowers on the mausoleum terrace give way to purple
        // blossoms, flooded lower streets and low, half-buried tombs.
        for(int n=0;n<18;++n) {
            int u=(n%2?1:-1)*(24+n),v=26-n*3;
            pillar(u,v,level(u,v),10+n%4,1);
            for(int t=0;t<4;++t) {
                int y=v+t;
                post(u+1,y,level(u,y)+6,12+level(u,y),0x587351,BlockLeaves);
            }
        }
        for(int n=0;n<9;++n) {
            int x=37+n*4;
            spire(x,-77,4,12+n%3*4,0);
            for(int t=0;t<4;++t)dot(x+t,-72,0,t%2?0xcfb9de:0x927da3,BlockLeaves);
        }
        for(int x=-47;x<=51;++x)for(int y=-70;y<=-35;++y) {
            if(alley(i,x,y))continue;
            RGB water=grain(x/4,y/3)%4?0x3a4349:0x495862;
            dot(x,y,-1,water);
            if(grain(x,y)%43==0)dot(x,y,0,0x757160,BlockLeaves);
            if(grain(x/3,y/3)%19==0)dot(x,y,-1,0x718175);
        }
        break;
    }
    case 27:
        for(int j=0;j<3;++j) {
            int y=5+j*10;
            for(int k=-5;k<=5;++k) {
                int top=-(2+k*k/6);
                for(int s:{-1,1})post(-32+s*6,y+k,top,-1,p.wall);
            }
        }
        for(int s:{-1,1}) {
            int u=-32+s*6;
            for(int k=0;k<5;++k)post(u,1+k*8,-12,-1,p.rock);
        }
        break;
    case 28: {
        // Ring of candle niches beneath the elevator, then a succession
        // of chipped openings looking down into the wet chasm.
        for(int j=0;j<3;++j) {
            int y=-12-9*j;
            arch(-80,y,0,7,10);
            for(int s:{-1,1})tapers(-80+s*5,y+3,0,3);
        }
        for(int r=0;r<9;++r) {
            int z=8+r*5;
            disk(-80,-19,z,15,2,r%2?p.edge:p.wall,2);
            if(r%2==0)for(int s:{-1,1})light(-80+s*12,-19,z+2);
        }
        for(int s:{-1,1})for(int d:{-1,1})pillar(-80+s*10,-19+d*10,0,49,1);
        break;
    }
    case 29:
        for(int j=0;j<21;++j) {
            int x=j*3-29,y=-83+int(grain(j,i)%4);
            if(j%4)box(x,y,0,1,1,j%6+1,j%3?p.rock:p.wall);
        }
        for(int j=0;j<8;++j) {
            int u=-46+j*5;
            grave(u,-79+j,5-j%3,-1);
            beam(u,-78+j,1,u+4,-78+j,4,p.wall);
        }
        break;
    default:break;
    }
}
