// Close landmarks. All dimensions use the local encounter plane, except
// where a pedestal follows an exposed terrace. The final aisle pass keeps
// service points and the main line of each turn accessible.
void Plan::handwork() {
    auto roots=[&](int x,int y,int h,RGB leaves) {
        if(!contains(x,y,h+15)||protectedWalk(x,y))return;
        int z=level(x,y);
        foliage(x,y,h,leaves);
        for(int k=0;k<6;++k) {
            int u=x+int(grain(x,k)%23)-11,v=y+int(grain(y,k)%25)-12;
            int b=level(u,v);
            beam(x,y,z+7,u,v,min(b,z+2),glaze(timber,p.rock),1,BlockTree);
            if(b<z)beam(u,v,b,u+3,v,z+2,oak,0,BlockTree);
        }
    };
    auto brazier=[&](int x,int y,int h) {
        if(!contains(x,y,6)||protectedWalk(x,y))return;
        int z=level(x,y);
        box(x,y,z-2,1,1,3,p.rock);
        brazierCup(x,y,z+1,h);
    };
    auto remnant=[&](int x,int y,int s) {
        int z=level(x,y);
        box(x,y,z,1,1,2,iron);
        box(x+s,y,z+2,1,0,1,glaze(p.wall,iron));
        dot(x+2*s,y+1,z+2,bone);
        beam(x,y,z+1,x-3*s,y+1,z,slate);
        beam(x+2*s,y,z+1,x+5*s,y-2,z,glaze(iron,bone));
        post(x-s,y+1,z,z+2,p.banner);
        dot(x-s,y+1,z+3,glaze(p.edge,iron));
    };
    auto fracture=[&](int x,int y,int r,int h,int tilt) {
        if(!contains(x,y,30)||protectedWalk(x,y))return;
        int z=level(x,y);
        for(int a=-r;a<=r;++a) {
            int high=h-abs(a)*2+int(grain(x+a,y)%5);
            if(high<=0)continue;
            int low=min(z,level(x+a,y));
            post(x+a,y,low,z+min(3,high),p.rock);
            for(int k=2;k<high;k+=3) {
                int b=x+a+k*tilt/max(1,h);
                post(b,y,z+k,z+k+3,k%9==2?p.wall:p.rock);
                if(k+3>=high)dot(b,y,z+k+4,p.edge);
            }
        }
    };
    switch(i) {
    case 0:case 17: {
        // Close the first gorge almost over the shoulders of the
        // procession. Pale graves reappear around the unlit ridge.
        if(!i) {
            // A band of low washed stone and a ragged chalk seam on
            // the far bank. Leave the whole dodge pad open to the sky.
            for(int j=0;j<12;++j) {
                int x=-201+(j<3?3:0)-max(0,j-6),y=274+3*j;
                for(int t=0;t<=4;++t) {
                    int u=x+t,v=y+(t+j)%3;
                    if(alley(i,u,v)||protectedWalk(u,v))continue;
                    int h=level(u,v);
                    post(u,v,h-1,h+int(grain(u,v)%3),glaze(p.rock,0x6b7774),BlockRock);
                    if(t==2&&j%3==2)post(u,v,h+1,h+4+j%2,p.wall,BlockRock);
                }
            }
            for(int t=0;t<15;++t)for(int s:{-1,1}) {
                int x=-238+4*t+s*(11+t%3),y=317-5*t;
                if(!contains(x,y,20)||sq(x+220)+sq(y-285)<sq(20))continue;
                int z=level(-238+4*t,y);
                int high=z+6+t%3*3;
                for(int j=-3;j<=4;++j) {
                    int u=x+s*j,v=y+j/3,h=high+int(grain(u,v)%5);
                    post(u,v,min(level(u,v),z),h,glaze(p.wall,p.rock),BlockRock);
                    if(j==1)beam(u,v,h,u+s,v-3,h+3,p.rock,1);
                }
                if(t%3==1)grave(x-3*s,y-1,6,-s);
                if(t==3||t==11)roots(x+s*2,y,13,0);
            }
            for(int s:{-1,1}) {
                int u=8*s;
                box(u,-82,-2,1,2,8,p.rock);
                post(u,-80,4,9,brass);dot(u,-80,10,candle);
                for(int n=0;n<4;++n)grave(s*(12+3*n),-82+n,6+n%2,s);
            }
        }
        for(int t=0;t<21;++t) {
            int x=-179+t*5,y=t<8?107-t*5:70+(t%3)*3;
            if(!protectedWalk(x,y)) {
                grave(x,y,4+t%4,t%3-1);
                if(i==17) {
                    int z=level(x,y);
                    post(x,y,z+2,z+3,0x828ea6);
                    if(t%7==3)light(x,y,z+4,true);
                }
            }
        }
        if(i==17)for(int t=0;t<18;++t) {
            int x=262+t*2,y=133+t%6*4;
            grave(x,y,4+t%3,-1);
            if(t%3==1) {
                int u=266-3*t,v=148+t*2,z=level(u,v);
                post(u,v,z,z+2,0x68687e);
                beam(u,v,z+2,u+4,v+1,z+1,0x9c97a1);
            }
        }
        break;
    }
    case 1: {
        // The five plinths remain between two traversable aisles. The
        // thin annular return past the Fire Keeper touches no seat.
        if(!contains(0,0,104))break;
        for(int n=0;n<5;++n) {
            int x=-30+n*13,y=14+abs(n-2)*6;
            int r=n==2?6:4,h=n==2?17:n==0?6:9+n%3;
            for(int s:{-1,1}) {
                int u=x+5*s;
                box(u,y+1,0,0,1,3,p.wall);
                post(u,y+2,2,4,brass);
                dot(u,y+2,5,candle);
                tapers(u,y+3,0,4);
                beam(x+s*r,y-2,h+3,x+s*r,y-2,h+r+5,brass);
            }
            for(int j=0;j<r;++j)box(x,y,j,r+1-j,r-j,1,j%2?p.wall:glaze(p.wall,p.edge));
            box(x,y-2,r,r-1,1,h,p.rock);
            for(int j=1-r;j<r;++j) {
                int top=r+h+2-abs(j);
                post(x+j,y-1,r,top,abs(j)==r-1?p.edge:p.wall);
                dot(x+j,y-1,top+1,brass);
            }
            box(x,y,r,r-2,1,1,p.banner);
            for(int s:{-1,1})box(x+s*(r-1),y+1,r,0,2,3,p.edge);
        }
        // Soot-black forge, firebox, brick flue, vise and suspended
        // tongs. The chest corridor runs behind it, through the west.
        for(int x=-29;x<=25;++x) {
            post(x,-84,-1,30,x%5?glaze(p.rock,timber):p.wall);
            post(x,-95,-3,32,x%7?p.wall:p.rock);
            for(int y=-95;y<=-81;++y)post(x,y,28,31,p.rock);
        }
        for(int s:{-1,1}) {
            pillar(s*13,-80,0,28,2);
            beam(s*16,-80,23,0,-80,29,timber,1);
            beam(9*s,-76,9,16*s,-72,10,iron);
            for(int j=0;j<5;++j) {
                int x=s*(9+j),y=-76+j/2;
                post(x,y,5+j%3,9,iron);
                dot(x,y,4+j%3,j%2?oak:brass);
            }
        }
        box(-4,-81,-1,7,2,4,p.rock);
        for(int j=0;j<8;++j)box(-5,-81,9+j,6-j/2,2,1,j%3?slate:iron);
        box(-5,-81,16,2,2,14,p.rock);
        for(int x=-9;x<=-2;++x) {
            post(x,-81,3,6,0x912e1c);
            post(x,-80,3,4+int(grain(x,i)%4),0xf97d21);
            dot(x,-79,3,candle);
        }
        light(-5,-79,5);
        box(-7,-76,-1,2,2,4,timber);
        box(-7,-76,3,3,1,2,iron);beam(-5,-76,4,-2,-76,5,slate);
        box(27,-13,-1,2,8,4,timber);
        box(26,-12,3,2,7,1,oak);
        tapers(26,-14,4,5);
        box(27,-9,4,1,2,2,slate);dot(26,-9,6,bone);
        break;
    }
    case 2:
        for(int s:{-1,1}) {
            int x=-212+13*s;
            box(x,318,min(24,level(x,318)),2,5,43,p.rock);
            for(int n=0;n<5;++n)box(x,319,37+8*n,3,4,2,p.wall);
            beam(x,315,65,x+5*s,309,80,p.wall,1);
            post(-149+s*8,103,-10,13,iron);
            post(-149+s*7,98,-8,10,brass);
        }
        for(int t=-9;t<=9;++t) {
            post(-149+t,94,-9,12,p.wall);
            if(t%2==0)post(-149+t,96,-6,11,iron);
            dot(-149+t,96,1,brass);
        }
        box(-149,96,11,10,1,3,timber);
        // Greirat's short wall hook stands on the southern return.
        post(-146,106,-4,0,iron);dot(-146,106,0,brass);
        light(-146,106,1);
        beam(-146,106,-2,-144,106,0,iron);
        for(int s:{-1,1}) {
            post(81+s*2,88,min(4,level(81+s*2,88)),6,timber);
            beam(81+s*2,88,5,81,88,7,iron);
        }
        box(81,88,5,1,1,4,oak);box(81,88,9,2,1,2,iron);
        brazier(69,88,2);
        for(int j=0;j<6;++j) {
            int x=-139+6*j;
            post(x,124,19,31,p.rock);
            beam(x,124,31,x+7,122,36,glaze(p.rock,bone));
        }
        break;
    case 3:
        for(int s:{-1,1}) {
            int x=262+s*10;
            box(x,-122,-19,1,3,64,p.rock);
            post(x-s,-125,-13,45,iron);
            for(int z=-9;z<40;z+=6)box(x,-122,z,2,2,1,glaze(oak,iron));
            beam(x,-120,12,262,-120,20,timber,1);
            beam(x,-122,31,262,-122,34,p.wall,1);
            beam(x,-125,-10,x,-129,10,timber,1);
            box(x,-129,min(-12,level(x,-129)),1,1,11-min(-12,level(x,-129)),iron);
            beam(x,-129,-3,262,-129,10,timber,1);
            beam(x,-129,10,262,-129,10,oak,1);
            for(int k=0;k<19;++k) {
                int u=262+s*6;
                post(u,-128,8-2*k,9-2*k,iron);
                dot(u+s,-128,9-2*k,glaze(iron,brass,2));
            }
            for(int j=0;j<5;++j) {
                int u=-105+s*(3+2*j);
                int h=level(u,104);
                beam(u,104,h,-105,101,h+4,timber,1);
                beam(-105,102,17,u,100-j,21+j,glaze(timber,slate),1,BlockTree);
                beam(u,100-j,21+j,u+s*5,98-j,29-j,timber,0,BlockTree);
            }
        }
        post(-105,102,-2,25,timber,BlockTree);
        box(-105,102,4,1,1,7,0xdc5321);
        light(-105,103,9);
        for(int j=0;j<8;++j) {
            int x=-253+14*j,y=224+j%2*13,z=level(x,y);
            beam(x,y,z,x+4,y+1,z+8,timber,1);
            beam(x+4,y+1,z+8,x+11,y+4,z+6,oak);
            beam(x,y,z,x+3,y+4,z+2,timber);
        }
        break;
    case 4:
        roots(-304,-177,21,0x96643d);roots(-269,-134,14,0x727747);
        for(int j=0;j<5;++j) {
            int x=-246+11*j,y=-217+j*6;
            fracture(x,y,4,9+4*j,j-2);
            if(j%2)roots(x-4,y+5,20+4*j,0x9b7137);
        }
        roots(-329,-181,26,0x576b39);
        for(int n=0;n<6;++n) {
            fracture(-58+24*n,-87+n%3*4,8,9+n%4*3,n%3-2);
            if(n%2)remnant(142+4*n,94,n%3?1:-1);
        }
        for(int s:{-1,1}) {
            pillar(-186+s*12,-115,8,31,1);
            beam(-186+s*12,-115,34,-186,-115,47,p.wall,1);
            beam(153+s*6,92,0,153+s*10,92,7,timber,1);
        }
        break;
    case 5:
        for(int n=0;n<18;++n) {
            int x=-147-n*2,y=279-4*n;
            if(n%5==0)fracture(x-6,y,6,21,3);
            grave(x,y,4+n%4,n%3-1);
            if(n%5!=3)grave(x-8,y+4,3+(n+2)%5,-1);
            if(n%4==2)tapers(x-8,y+6,level(x-8,y+6),3+n%3);
        }
        for(int s:{-1,1}) {
            int x=-124+11*s;
            niche(x,125,13,11,true);tapers(x,130,13,5);
            pillar(x,116,7,39,2);
            beam(x,116,37,x+s*10,110,51,p.wall,1);
            box(-231+4*s,152,31,1,1,5,slate);
            dot(-231+4*s,152,36,bone);
        }
        grave(-230,150,8);
        for(int j=0;j<7;++j) {
            int x=j*7-20,y=-84-j%3;
            box(x,y,-3,2,1,4+j%3,p.rock);
            tapers(x,y,1+j%3,3+j%5);
        }
        break;
    case 6:
        for(int k=0;k<3;++k) {
            auto q=cube::vigil::brazier(k);
            roots(q.x-14-k*3,q.y+7+k*4,13+5*k,k==2?0:0x64714e);
            for(int s:{-1,1})brazier(q.x+s*8,q.y-4,4);
        }
        for(int j=0;j<7;++j) {
            int x=-107+j*31;
            fracture(x,-92+j%3*5,13,19+j%4*5,j%4-2);
            remnant(-29+j*10,-82,-1);
            if(j%2)roots(-227+j*16,195,21,0x586341);
        }
        for(int j=0;j<15;++j) {
            int x=-101+j,y=163+j/4,h=level(x,y);
            post(x,y,h,h+9-j/2,glaze(p.wall,p.rock));
            dot(x,y,h+10-j/2,0x798250,BlockLeaves);
        }
        break;
    case 7:
        for(int s:{-1,1}) {
            for(int k=0;k<25;++k) {
                int x=s*(10+k);
                post(x,-86,-2,24+k%4,k%2?p.rock:glaze(slate,p.wall));
                for(int h:{3,9,15,21}) {
                    dot(x,-85,h,k%5?p.wall:bone);
                    post(x,-85,h+1,h+3,p.rock);
                }
            }
            for(int n=0;n<4;++n)rib(-240+n*23,-156-n*9,12+n*3,9,11,n==2);
            post(47+11*s,90,-23,8,timber);
            beam(47+11*s,90,-12,47,90,2,oak,1);
        }
        box(0,-90,-2,9,1,27,0x1c1826);
        break;
    case 8:
        for(int j=0;j<6;++j) {
            int x=204+j*9,y=-294+j*13;
            roots(x,y,13+j*2,0);
            fracture(x+13,y,9,13+j*4,j-3);
            if(j%2==0)fracture(82+j*26,32,11,27+j*2,3);
            remnant(153+3*j,-92+j*2,1);
        }
        brazier(-181,29,2);brazier(-181,39,3);
        for(int j=0;j<8;++j) {
            int x=-177+j*3,y=25+j%3,z=level(x,y);
            post(x,y,z,z+2+j%4,glaze(p.rock,timber));
            beam(x,y,z+2,x-3,y+2,z+1,j%3?0x76362b:0xb5562b);
        }
        break;
    case 9:
        for(int s:{-1,1}) {
            int x=-51+s*10;
            for(int k=0;k<5;++k) {
                int y=173+k*21;
                post(x,y,-39,5,p.rock);
                box(x,y,5,1,1,1,p.wall);
                post(x,y,6,9,iron);
                dot(x,y,10,0x95bee7);
            }
            int u=-51+s*14;
            for(int y=254;y<=275;++y)post(u,y,min(-17,level(u,y)),2,p.wall);
            arch(u,264,-17,11,14,true);
            beam(u,258,0,u,274,4,0xb7c2da);
            fracture(-83+s*39,142,12,48,s*5);
            pillar(308,235+s*15,-21,47,2);
            beam(308,235+s*15,23,312,235,36,p.wall,1);
        }
        break;
    case 10:
        for(int s:{-1,1}) {
            for(int k=0;k<5;++k) {
                int x=s*(56-k*2),y=219-k*19,z=level(x,y);
                pillar(x,y,min(z,2),65+k*8,2);
                beam(x,y,56+k*6,x-s*14,y-14,76+k*6,p.wall,1);
                if(k%2)screen(x,y,41,6,23,true,0xd3b789);
            }
            spire(s*24,120,8,99,s*3);
            pillar(s*24,120,-24,44,3);
        }
        break;
    case 11:
        brazier(-81,80,2);
        for(int s:{-1,1}) {
            for(int j=0;j<8;++j) {
                int v=-128+j*3;
                post(206+8*s,v,-11,15,iron);
                post(206+9*s,v+1,2,4,glaze(timber,brass));
                beam(-77+j,86+s*6,8,-79+j,86+s*6,11+j%3,j%2?iron:brass);
            }
            for(int k=0;k<5;++k) {
                int x=-325+k*12,y=224+12*s;
                pillar(x,y,min(level(x,y),0),21,1);
                beam(x,y,16,x+10,y,21,p.rock);
                if(k%2)cages(x,y,6,1,false);
            }
        }
        break;
    case 12:
        for(int s:{-1,1}) {
            for(int j=0;j<9;++j) {
                int x=s*(43+j%2*2),y=-91+j*11;
                fracture(x,y,6,26+j%5*3,2*s);
                if(j%3==1) {
                    box(x-s*4,y,-3,2,2,9,p.wall);
                    post(x-s*4,y,6,21,iron);
                    for(int t=0;t<8;++t)post(x-s*(4+t),y,10+t%4,20,glaze(p.banner,p.rock));
                }
            }
            for(int k=0;k<6;++k) {
                int x=-338+k*21,y=-198+k*5+s*9;
                arch(x,y,-17,11,13);
            }
            brazier(88+s*11,169,3);
            int x=88+s*12;
            box(x,179,-10,1,1,13,p.rock);
            post(x,179,3,4,p.edge);
            tapers(x,179,5,4);
        }
        break;
    case 13:
        for(int s:{-1,1}) {
            for(int j=0;j<6;++j) {
                int y=-87+j*17;
                box(44*s,y,-5,2,9,41,p.wall);
                screen(s*41,y,10,6,21,true,glaze(p.banner,p.inlay));
                pillar(s*37,y+8,-4,42,1);
                beam(s*37,y+8,29,s*23,y+8,46,p.rock,1);
            }
            niche(s*12,-85,1,11,true);
            brazier(s*14,-82,4);
        }
        break;
    case 14:
        for(int s:{-1,1}) {
            for(int j=0;j<6;++j) {
                int x=-60+s*(33+j*4),y=328-j*28;
                if(s<0&&(j==1||j==2))x-=47;
                fracture(x,y,9,26+6*j,-s*2);
                if(j==2||j==4)monument(x+s*20,y,11,50+9*j,1);
            }
        }
        // Broken ribbed wings project over the approach to the barracks.
        for(int j=0;j<8;++j) {
            int x=-156+j*5;
            beam(x,136,39,x-j-5,124,55+j,glaze(iron,timber),1);
            beam(x-j-5,124,55+j,x-j-21,126,50+j,glaze(bone,p.wall));
        }
        break;
    case 15:
        box(0,-85,-2,10,5,6,p.rock);
        // Sunset through a tall lancet over the princes, with the
        // western passage kept at its original head clearance.
        for(int j=-12;j<=12;++j) {
            int z=54-abs(j)*2;
            post(j,-95,28,z,abs(j)%5==2?p.rock:glaze(0xffb266,p.wall));
            post(j,-94,z,z+3,p.edge);
            if(abs(j)%5==2)post(j,-94,16,z,slate);
        }
        for(int s:{-1,1})beam(11*s,-93,30,0,-93,44,brass);
        for(int s:{-1,1}) {
            box(12*s,-94,-2,12,1,38,p.wall);
            pillar(15*s,-91,0,36,2);
            screen(s*10,-92,13,5,17,false,0xc8a67e);
            box(s*10,-84,-1,2,1,4,p.rock);
            tapers(s*10,-84,3,5);brazier(s*15,-82,4);
            box(24*s,34,0,3,1,3,timber);
            box(24*s,34,3,4,2,1,oak);
            box(24*s,34,4,1,1,1,wax);
            tapers(24*s+2,34,4,3);
            for(int j=0;j<7;++j) {
                int x=112+j*12,y=s<0?108:173;
                // Above the books, the exposed truss runs along the
                // actual roof. Both shoes join a dressed stone pier.
                int z=level(x,y),u=x+12;
                int crown=58-abs(j-3);
                int low=min(z,22);
                box(x,y,low,1,1,crown-low,p.rock);
                box(x,y,crown-2,2,2,2,p.wall);
                beam(x,y,crown-1,u,y,58-abs(j-2)-1,slate,1);
                beam(x,y,crown-8,x+7,y,crown-1,timber,1);
                if(j==6)box(u,y,min(level(u,y),20),1,1,crown-min(level(u,y),20),p.wall);
                if(j%3==0) {
                    for(int t=0;t<5;++t)disk(x,y,crown+t,2-t/2,1,t%2?slate:p.edge);
                    post(x,y,crown+4,crown+7,brass);
                }
            }
        }
        break;
    case 16:
        for(int j=0;j<8;++j) {
            int x=-70+j*19,y=65+j%3*9;
            roots(x,y,16+j%3*4,0x4d674f);
            if(j%2) {
                int z=level(x,y);
                beam(x,y,z+12,x+11,y-4,z+4,glaze(timber,p.rock),2,BlockTree);
            }
            box(163,-100,15+j*2,1,5,1,j%2?iron:timber);
            post(162,-100,14,39,iron);
        }
        roots(281,-196,18,0x507353);roots(249,-106,24,0x517651);
        for(int s:{-1,1}) {
            post(161+s*5,-102,-15,39,iron);
            beam(161+s*5,-102,37,161,-102,42,brass);
            post(161+s*5,-101,24,32,0x76b5a8);
            for(int j=0;j<6;++j) {
                int x=142+s*(j+7),y=-91+j*2,z=level(x,y);
                post(x,y,z,z+j%4,glaze(0x74bbb2,p.rock,j%3));
            }
        }
        box(161,-103,14,8,1,4,p.wall);
        break;
    case 18:
        for(int j=0;j<7;++j) {
            int x=195-j*15,y=254+j%2*21;
            if(j%2)roots(x+9,y-33,16+j,0);
            else fracture(x,y,5,19-j,j-3);
            if(j!=1)remnant(x-3,y+4,1);
            int z=level(54,10-j*7);
            beam(54,10-j*7,z,59,13-j*7,z+6+j,glaze(bone,p.wall),1);
            if(j%2==0)grave(45,-42+j,4);
        }
        break;
    case 19:
        for(int s:{-1,1}) {
            int x=-43+s*15;
            box(x,88,min(-7,level(x,88)),1,2,57,timber);
            box(x,88,44,3,2,2,brass);
            beam(x,88,48,-43,88,63,glaze(p.rock,timber),2);
            for(int j=0;j<10;++j)beam(x,83+j,49,-43,83+j,63,p.wall);
            for(int j=0;j<6;++j) {
                int u=27-j*14+s*12,v=253+j%2*9+s*(14+j%3),h=level(u,v);
                if(protectedWalk(u,v)||j==3&&s<0)continue;
                post(u,v,h,h+17,iron);
                for(int k=0;k<7+j%3;++k) {
                    dot(u+k,v-k/3,h+17,glaze(iron,brass));
                    if(k!=6)post(u+k,v-k/3,h+11+int(grain(k,j,s)%5),h+16,p.banner);
                }
                disk(u,v,h,2,2,p.wall);
            }
        }
        bell(-43,88,32,6);
        for(int s:{-1,1}) {
            int x=-31+s*16;
            pillar(x,199,level(x,199),39,2);
            int z=level(x,199)+38;
            for(int j=0;j<6;++j) {
                box(x,199,z+j,7-j,5-j/2,1,j%2?p.wall:slate);
                post(x+3*s,201+j,z-8+j%3,z+1,p.banner);
            }
        }
        break;
    case 20:
        for(int s:{-1,1})for(int n=0;n<9;++n) {
            int x=-204+s*24+n*6,y=267-n*14,z=level(x,y);
            fracture(x,y,6,12+n%3*5,-s*4);
            if(n%3==1) {
                arch(x,y,z,12,19,true,true);
                beam(x,y,z+12,x-s*9,y+15,z+22,p.wall,1);
            }
        }
        for(int j=0;j<72;++j) {
            int x=int(grain(j,66)%135)-67,y=int(grain(j,67)%115)-80;
            if(sq(x)+sq(y+48)<sq(34)||!contains(x,y)||ceremony(x,y)||protectedWalk(x,y))continue;
            int z=level(x,y),t=j%3-1;
            beam(x,y,z,x+t,y,z+3+j%3,glaze(ash,iron));
            beam(x+t-1,y,z+3+j%3,x+t+1,y,z+3+j%3,brass);
            post(x+t,y,z+4+j%3,z+5+j%3,oak);
        }
        break;
    case 21:
        for(int s:{-1,1}) {
            int x=28+s*9;
            box(x,42,9,1,2,24,timber);
            beam(x,42,27,28,42,35,oak,1);
            library(x,37,12,5,10);
            tapers(x,39,13,4,true);
            for(int j=0;j<6;++j) {
                int u=-158+j*27,v=156+s*11,h=level(u,v);
                beam(u,v,h,u+s*4,v,h+13,timber,1);
                beam(u+s*4,v,h+13,u+s*8,v+11,h+8,oak);
                if(j==3||j==5) {
                    remnant(u,v,1);
                    for(int k=0;k<5;++k)beam(u,v,h+2,u+s*(k+3),v+5-k,h+k,slate);
                }
            }
        }
        break;
    case 22:
        for(int n=0;n<7;++n) {
            int x=310-n*22,y=75+n%3*18;
            if(n==1||n==3)y-=27;
            roots(x,y,25+n%4*5,0xc4d6e8);
            beam(x,y,level(x,y)+4,x-21,y+6,level(x-21,y+6)+2,glaze(timber,slate),2,BlockTree);
        }
        // The broad headstone stands clear of the colonnade. A
        // weathered knot and rows of return marks cut across its face.
        box(4,-84,-1,8,1,3,p.rock);
        box(4,-84,2,6,1,14,glaze(p.wall,p.edge));
        for(int d=-6;d<=6;++d) {
            int h=24-abs(d);
            post(4+d,-84,16,h,p.wall);
            dot(4+d,-83,h,p.edge);
            for(int t=3;t<15;++t) {
                int r=sq(d)+sq(t-9);
                if((r>=13&&r<=20)||(!d&&t<7))dot(4+d,-82,t,0x465375);
            }
        }
        for(int j=0;j<11;++j)post(-1+j,-82,1,1+j%3,j%2?0x846e96:0xb0a5c3,BlockLeaves);
        box(4,-89,-4,7,3,9,p.rock);
        box(4,-89,4,5,2,13,p.wall);
        for(int x=-5;x<=5;++x)post(4+x,-89,16,22-abs(x),0xd7e2ec,BlockSnow);
        post(4,-86,5,15,p.rock);beam(1,-86,11,7,-86,11,p.rock);
        for(int j=0;j<75;++j) {
            int x=int(grain(j,81)%82)-41,y=-89+int(grain(j,82)%11);
            if(court(x,y))continue;
            int z=level(x,y);
            dot(x,y,z,0x50645f,BlockLeaves);dot(x,y,z+1,j%3?0x9588aa:0xf1effc,BlockLeaves);
        }
        break;
    case 23:
        for(int s:{-1,1}) {
            int x=28+s*9;
            box(x,-133,19,2,5,4,timber);
            box(x,-133,23,2,5,1,oak);
            tapers(x,-131,24,4);light(x,-133,27);
            post(x,-138,22,31,timber);
            beam(x,-138,30,28,-138,33,oak);
            screen(26*s,28,8,6,25,false,glaze(p.banner,0xa5cbe1,2));
            fracture(s*36,-43,4,10,2);
            for(int j=0;j<7;++j) {
                if(s>0&&j<4)continue;
                int u=-167+s*11+j*10,v=210+j%3*4,z=level(u,v);
                post(u,v,z,z+6,timber);
                beam(u,v,z+5,u+8,v-2,z+3,oak);
            }
        }
        break;
    case 24:
        for(int j=0;j<8;++j) {
            int x=-249+j*8,y=258+j%2*4;
            if(j==3||j==4||j==5||j==6)continue;
            fracture(x,y,6,17+j%4*3,j-5);
            int z=level(x,y);
            beam(x,y,z+6,x+9,y-12,z+11,timber,1);
            if(j%2==0)beam(x,y,z+10,x-13,y-7,z+29,p.wall,1);
            beam(x,y,z+4,x-5,y+6,z+9,p.rock,1);
            int foot=min(level(x-5,y+6),z);
            box(x-5,y+6,foot,1,1,z+11-foot,timber);
            beam(x-5,y+6,z+1,x,y,z+6,iron);
        }
        for(int j=0;j<5;++j) {
            int u=-202+j*27,v=218-j*18,z=level(u,v);
            if(j==1)continue;
            arch(u,v,z,14,23,false,true);
        }
        break;
    case 25:
        for(int s:{-1,1}) {
            int x=-288+s*27,y=-132,z=level(x,y);
            fracture(x,y,9,27,s*5);
            beam(x,y,z+17,x+s*17,y-4,z+34,oak,1);
            beam(x,y,z+17,x-s*10,y-4,z+5,timber,1);
            for(int j=0;j<6;++j) {
                beam(x,y,z+17-j,x+s*16,y-4,z+33-j,j%3?0x9b7755:oak);
                if((j+s)%4!=0)fracture(s*(18+j*8),-88+j%2*3,7,16+int(grain(j,s)%24),s*(3+j));
            }
            brazier(22*s,-83,3);
            beam(24*s,-91,11,s*8,-91,29,slate,2);
        }
        box(0,-94,-6,39,2,28,0x372834);
        break;
    case 26:
        for(int j=0;j<13;++j) {
            int x=-235+j*14,y=257-j*6;
            if(j==3||j==4)y+=21;
            grave(x,y,5+j%3,-1);
            remnant(x-3,y+1,1);
            if(j%3==1)fracture(x-3,y,5,9,1);
            int z=level(x,y);
            for(int k=0;k<5;++k) {
                int u=x+k,v=y+3,h=level(u,v);
                dot(u,v,h,0x53724b,BlockLeaves);
                dot(u,v,h+1,k%2?0xebe3ce:0xa793ae,BlockLeaves);
                if(k%3==0)beam(u-1,v,h,u+2,v,h,glaze(p.edge,ash),0,BlockRock);
            }
            if(!protectedWalk(x,y))beam(x,y,z+3,x+3,y+1,z+2,glaze(brass,p.wall));
        }
        break;
    case 27:
        for(int s:{-1,1}) {
            for(int j=0;j<6;++j) {
                int x=206+s*(j==2?36:20)-j*12,y=264-j*13;
                if(j==1&&s<0)continue;
                fracture(x,y,8,16+j%3*7,s*3);
                if(j%2==1)niche(x,y+2,level(x,y),9,false);
            }
            for(int j=0;j<4;++j) {
                int x=s*37,y=-77+j*19;
                if(j!=2) {
                    post(x-s*2,y-2,11,14,0x485743,BlockLeaves);
                    for(int k=0;k<4;++k) {
                        post(x-s*2,y-2+k,14-k,15,0x537251,BlockLeaves);
                        if((k+j)%3==0)dot(x-s*3,y-2+k,13-k,0xa7716b,BlockLeaves);
                    }
                }
                box(x,y,-3,1,7,42,p.wall);
                screen(x-s*2,y,17,5,14,true,0xd9cfb7);
                for(int k=-4;k<=4;k+=2)post(x-s*3,y+k,18,31,glaze(p.rock,brass));
                beam(x,y,36,x-s*23,y,56,p.rock,1);
            }
        }
        break;
    case 28:
        for(int s:{-1,1}) {
            for(int k=0;k<8;++k) {
                int x=-327+k*10,y=154+s*(13+k%3*2),z=level(x,y);
                fracture(x,y,7,34+k%3*4,-s*4);
                if(k<5) {
                    int cap=max(49,sites[27].z-site.z+52-(x+344)*6/5);
                    post(x,y,min(z,cap-9),cap,p.rock,BlockRock);
                    beam(x,y,cap-11,x+5,154,cap+3,p.rock,2);
                    if(s<0)post(x+5,154,cap-7+k%4,cap+6,0x494165,BlockRock);
                }
            }
            for(int j=0;j<7;++j) {
                int x=s*(8+j*6);
                post(x,-88,-3,17+j%3*7,0x3a4566,BlockRock);
                beam(x,-88,4,x+3*s,-87,10+j,0x5c7597);
            }
        }
        break;
    case 29:
        for(int s:{-1,1}) {
            for(int j=0;j<5;++j) {
                int x=-53+s*(19+j),y=290-14*j,z=level(x,y);
                int h=14+j%2*4;
                pillar(x,y,z,h,1);
                if(j<4) {
                    int end=level(x-s,y-14)+14+(j+1)%2*4;
                    int top=max(z+h,end)+4;
                    beam(x,y,z+h-1,x-s*8,y-6,top,p.wall);
                    beam(x-s*8,y-6,top,x-s,y-14,end-1,p.wall);
                }
                rock(x-s*4,y,4,5,j%3);
            }
            for(int j=0;j<14;++j) {
                int x=s*(74+j*10),y=-168+int(grain(j,s)%267);
                rock(x,y,9+j%5,3+j%4,s*4);
                if(j%3==0)fracture(x,y,3,5,j%3);
            }
        }
        break;
    }
}
