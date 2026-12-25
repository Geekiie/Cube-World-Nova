void Plan::horizons() {
    if(i==0||i==17)ashBasin();
    else if(i==1)hearth();
    else if(i==2)dragonWall();
    else if(i<=8)frontiers();
    else if(i<=16)ruins();
    else mountains();
    if(i==1) {
        // Beyond the smith, the bell tower is seen from below between
        // the collapsed support bays of its winding stair. Keep the
        // stair itself, the ash and both shoulders clear.
        monument(-52,-169,11,68+clamp(5-level(-52,-169),0,64),2);
        monument(-22,-196,7,51+clamp(2-level(-22,-196),0,52),3);
        for(int n=0;n<6;++n) {
            const int y=-90-n*8;
            const int axis=-39-n*3/4;
            for(int s:{-1,1}) {
                const int x=axis+8*s,h=10+n;
                const int base=min(level(x,y),h-8);
                int high=h+((n+int(s>0))%3==1?4:12+int(grain(n,s)%6));
                box(x,y,base,1,2,h+1-base,p.rock);
                post(x,y,h,high,p.wall);
                post(x+s,y,h,high-2,p.rock);
                box(x,y,high,1,1,1,p.edge);
                if(n!=5) {
                    int x2=-39-(n+1)*3/4+8*s;
                    beam(x,y,h,x2,y-8,h+1,p.wall,1);
                    beam(x,y,h-5,x2,y-8,h+1,p.rock);
                    beam(x,y,h+2,x2,y-8,h+3,glaze(p.edge,p.wall));
                }
                if(n==1||n==4) {
                    post(x-s,y,h+1,h+3,iron);
                    dot(x-s,y,h+4,brass);
                    light(x-s,y,h+5);
                }
            }
        }
        for(int n=0;n<9;++n) {
            const int x=-91+12*n,y=-148-abs(n-5)*2;
            int top=12+int(grain(x,y)%16);
            if(n==4||n==6)continue;
            pillar(x,y,min(level(x,y),-2),top+2,n%2+1);
            if(n!=3&&n<7)beam(x,y,top-4,x+6,y,top+2,p.rock,1);
        }
    }
    if(i==2) {
        // Four uneven torch bays along the turn under the kennel.
        for(int n=0;n<4;++n) {
            const int s=n%2?1:-1;
            const int x=-274+11*n,y=165-4*n+6*s;
            post(x,y,min(12,level(x,y)),28,p.wall);
            post(x,y-s,16,20,iron);
            dot(x,y-s,21,brass);
            light(x,y-s,22);
            beam(x,y,24,x,y-3*s,28,glaze(p.edge,p.rock));
        }
    }
    if(i==10) {
        // Second tier of the city beyond the high promenade.
        for(int j=0;j<4;++j) {
            const int px=132+19*j,py=276+j*14;
            monument(px,py,7+j%3,34+(j%2)*17+clamp(2-level(px,py),0,48),j==1?3:j%2);
            if(j>0)beam(px-19,py-14,24,px,py,24,p.wall,1);
        }
        for(int n=0;n<6;++n) {
            int x=28-21*n,y=259+n*5;
            monument(x,y,6+n%2,26+n%3*8+clamp(6-level(x,y),0,48),n%3);
        }
    }
}
void Plan::frontiers() {
    switch(i) {
    case 3: {
        // Hamlet. A wedge of crooked roof ridges follows the procession
        // from the portcullis to the hanging cages and the pyre.
        for(int n=0;n<9;++n) {
            int x=-253+n*14,y=218+n%2*35;
            if(n==4)continue;
            tenement(x,y,7+n%3,9,13+n%4*3);
            if(n%2==1)tenement(x,y+19,8,8,14);
        }
        for(int n=0;n<10;++n) {
            int x=-132+int(grain(n,8)%61),y=66+n*13;
            if(abs(y-111)>13)tenement(x,y,9,9+n%4,16+n%4*4);
            if(n%3==0)cages(x-4,y+2,level(x,y)+6,2,true);
        }
        for(int s:{-1,1}) {
            int z=level(-251+s*11,262);
            pillar(-251+s*11,262,z,24,2);
            beam(-251+s*11,262,z+20,-251,262,z+27,timber,1);
            for(int n=0;n<4;++n) {
                int x=-251+s*(4+n*4);
                post(x,262,z+16-n%2*4,z+23,iron);
                box(x,262,z+12-n%2*4,1,0,4,glaze(slate,timber));
                dot(x,262,z+10-n%2*4,bone);
            }
        }
        for(int n=0;n<11;++n) {
            int x=-192+n*6,y=44+int(grain(n,9)%39);
            grave(x,y,3+n%4,n%4-2);
            oakTree(x-4,y+11,15+n%6);
        }
        // Turn behind the roofs onto a route across the ravine and
        // another descending into the rat channel beneath the settlement.
        tenement(19,103,15,12,24);tenement(53,72,11,13,18);
        tenement(90,117,11,17,23);tenement(98,52,12,13,16);
        for(int j=0;j<6;++j) {
            int u=-20+j*13,v=162+j%2*11;
            pillar(u,v,-17,29,1);beam(u,v,10,u+13,v+7,11,timber);
            if(j%2)cages(u,v,4,2,true);
        }
        chapel(-166,-38,21,33,27);
        for(int j=0;j<23;++j) {
            int x=-212+j*6,y=-96+int(grain(j,3)%22);
            grave(x,y,3+j%3,j%3);
            if(j%7==0)ridge(x,y,9,12,-4);
        }
        // The tower is deliberately visible from the distant gallows.
        monument(272,-94,24,103,0);
        monument(294,-122,13,76,1);
        for(int s:{-1,1}) {
            box(256+7*s,-116,-16,1,3,96,timber);
            post(256+5*s,-116,-16,82,iron);
            box(256,-116,80,9,2,3,oak);
            light(256+7*s,-120,-6);
        }
        for(int n=0;n<8;++n) {
            int x=177+int(grain(n,72)%59),y=14+8*n;
            int z=level(x,y);
            beam(x,y,z,x+n%5-2,y+7,z+2,glaze(timber,p.rock),1);
            if(n%3==0)brazierCup(x,y,z,2);
        }
        break;
    }
    case 4: {
        // A pair of cliff faces narrows the first woodland. The arches
        // and merlons of the fort emerge before the open woods below.
        for(int n=0;n<16;++n) {
            int x=-316+n*11,y=-187+int(grain(n,9)%19);
            ridge(x,y-28,18+n%7,35+n%5*6,6);
            if(n<8&&n!=3&&n!=4)ridge(x,y+58,11+n%4,18+n%5*2,-4);
        }
        monument(-218,-82,15,32,3);
        for(int j=0;j<4;++j) {
            int x=-211+17*j,y=-84-7*j;
            arch(x,y,16,9,21,false,j==1||j==3);
            if(j==0)standard(x-8,y,34,1);
        }
        for(int s:{-1,1}) {
            int x=-154+9*s;
            pillar(x,-73,0,36,2);
            box(x,-82,15,1,13,6,p.rock);
        }
        for(int n=0;n<150;++n) {
            int x=int(grain(n,27)%474)-233,y=-114+int(grain(n,55)%373);
            if(court(x,y)||alley(i,x,y)||sq(x-159)+sq(y-155)<sq(56)||
               sq(x-153)+sq(y-100)<sq(25))continue;
            oakTree(x,y,14+int(grain(n,17)%17),n%5==0?0x6e723c:n%3?0x83562d:0xa07540);
        }
        for(int n=0;n<11;++n) {
            int x=30+n*11,y=62+n%3*4;
            int z=level(x,y);
            beam(x-3,y,z,x+3,y,z+12,oak);
            beam(x+3,y,z,x-3,y,z+12,timber);
            if(n%2)post(x,y,z+5,z+9,slate);
        }
        for(int s:{-1,1}) {
            monument(67*s,27,13,37,3);
            for(int n=0;n<4;++n) {
                int x=74*s,y=-19-21*n;
                arch(x,y,level(x,y),10,17,true,n%2==0);
            }
        }
        monument(242,205,12,31,3);
        monument(288,285,16,47);
        for(int n=0;n<9;++n)ridge(-131+n*14,-193-n%3*26,18,38+n*3,4);
        break;
    }
    case 5:
        // Cemetery below the flying arches. The lower chapel is a real
        // departure point for the snowfield. The well is outside its wall.
        chapel(-117,138,21,29,22);
        for(int n=0;n<55;++n) {
            int x=-267+int(grain(n,15)%96),y=87+int(grain(n,9)%122);
            if(alley(i,x,y))continue;
            grave(x,y,3+n%5,n%4-2);
            if(n%10==0)oakTree(x,y+3,15+n%7);
        }
        disk(-78,141,level(-78,141),5,3,p.wall,2);
        for(int s:{-1,1})post(-78+s*4,141,13,23,timber);
        beam(-82,141,23,-74,141,23,oak);post(-78,141,14,22,iron);
        // Three successive layers of buttress, transept and high beam.
        for(int s:{-1,1}) {
            monument(85*s,-144,20,91,1);
            monument(104*s,-108,12,76,1);
            monument(157*s,-65,21,90,2);
            monument(137*s,12,15,82,1);
            for(int n=0;n<7;++n) {
                int y=-122+27*n,u=74*s;
                int floor=level(u,y);
                pillar(u,y,floor,64-floor,3);
                pillar(119*s,y,min(0,level(119*s,y)),59,2);
                beam(119*s,y,33,u,y,66,p.wall,2);
                beam(119*s,y,39,u,y,72,p.edge,1);
                beam(u,y,63,s*41,y,83,p.rock,2);
                screen(u,y+10,24,6,28,true,0x6a778f);
            }
        }
        for(int x=-86;x<=86;++x) {
            int z=88-abs(x)/3;
            if(abs(x)<10||x%14==0)continue;
            for(int y=-149;y<38;++y)
                if(y%29)post(x,y,z,z+2,abs(x)%9?slate:p.wall);
        }
        for(int n=-3;n<=3;++n) {
            int x=49*n;
            pillar(x,-135,level(x,-135),76,2);
            beam(x,-135,61,x-44,-135,61,p.wall,1);
            beam(x,-135,64,x,-53,60,slate,1);
        }
        chapel(185,-71,19,25,31);
        for(int n=0;n<7;++n) {
            int x=-100+n*32,y=74+n%2*16;
            arch(x,y,-9,16,33,false,n==1);
            disk(x,y,-7,8,2,glaze(p.rock,0x3d301e));
        }
        break;
    case 6:
        for(int n=0;n<72;++n) {
            int x=-268+int(grain(n,28)%501),y=-127+int(grain(n,6)%355);
            if(!alley(i,x,y)&&!court(x,y))
                oakTree(x,y,12+int(grain(n,5)%25),n%5==0?0x626940:0);
        }
        for(int n=0;n<3;++n) {
            auto q=brazier(n);
            int x=q.x,y=q.y-23;
            monument(x,y,10,53+n*12,0);
            disk(x,y,level(x,y)+57+n*12,8,2,glaze(p.rock,iron));
            for(int t=0;t<5;++t) {
                int u=x+t-2;
                post(u,y,level(x,y)+58+n*12,level(x,y)+67+n*12-abs(t-2)*2,t%2?0x9f3f23:0xec8637);
            }
            light(x,y,level(x,y)+67+n*12);
        }
        // The old wolf's viaduct rises out of the mire. Its treads are
        // supported all the way down to the water on each side.
        monument(-172,-171,21,61,0);
        for(int j=0;j<8;++j) {
            int x=-143+j*31;
            arch(x,-168,-8,15,37,false,j==7);
            box(x,-168,43,16,8,4,p.rock);
            box(x,-160,46,16,1,3,p.edge);
        }
        for(int j=0;j<28;++j) {
            int x=-90+j*8,y=-68+int(grain(j,33)%39);
            if(abs(x)<48)continue;
            grave(x,y,4+j%4,1);
            if(j%3==0)ridge(x+6,y+4,9,22,-4);
        }
        chapel(32,-126,22,23,29);
        // The broken south feeder of the Old Pine Wolf's viaduct.
        for(int j=0;j<6;++j) {
            int x=-217+j*32,y=197+7*j;
            if(!contains(x,y,28))continue;
            int z=min(-10,level(x,y));
            if(j!=2) {
                arch(x,y,z,16,23+j*2,false,j==1||j==3);
                if(j==0||j>3)box(x,y,z+39+j*2,16,2,2,p.rock);
            } else ridge(x,y,11,16,-6);
            for(int n=0;n<5;++n) {
                int u=x+n*3,v=y+6+n;
                if(!scars(i,u,v)&&!alley(i,u,v))
                    post(u,v,level(u,v),level(u,v)+n%4,glaze(p.rock,0x797b48),BlockRock);
            }
        }
        break;
    case 7: {
        // The first undercroft has galleries at opposing elevations.
        // Through a broken wall the lower bridge and corpse trench emerge.
        for(int row=0;row<2;++row)for(int n=0;n<8;++n) {
            int x=-297+19*n,y=-188+row*37;
            arch(x,y,1,10,35,false,n==5);
            box(x,y,41,10,3,3,p.rock);
            for(int k=0;k<6;++k) {
                int z=11+k*4;
                box(x+8,y+3,z,2,0,1,slate);
                for(int a=-1;a<=1;++a)dot(x+8+a,y+3,z+1,bone);
            }
        }
        for(int n=0;n<7;++n) {
            int v=8+n*22;
            arch(-141,v,0,12,21,true,n%3==1);
            if(n%2)cages(-141,v,9,2,true);
        }
        for(int s:{-1,1}) {
            ridge(44+41*s,95,27,48,-s*4);
            for(int t=0;t<7;++t) {
                int x=47+s*6,v=61+t*13;
                beam(x,v,6,48+s*22,v,29,timber);
                post(x,v,-4,8,oak);
            }
        }
        for(int n=0;n<9;++n) {
            int x=118+13*n,y=215+n*13;
            ridge(x,y,12,33+n%3*8,7);
            if(n%3==0)brazierCup(x,y+12,level(x,y+12),3);
        }
        break;
    }
    case 8: {
        // The buried ballista faces into the open lake from the eastern
        // shelf. Its base and two giant arms can be read from the entrance.
        int z=level(277,-133);
        disk(277,-133,z,17,5,p.rock,4);disk(277,-133,z+5,12,3,timber);
        for(int s:{-1,1}) {
            beam(272,-133,z+8,293,-133+s*38,z+17,oak,2);
            beam(243,-133,z+21,293,-133+s*38,z+17,iron);
            beam(272,-133,z+8,277,-133+s*15,z+16,brass);
        }
        beam(228,-133,z+22,295,-133,z+16,timber,1);
        for(int t=0;t<6;++t)box(229+t,-133,z+22-t/4,0,t/2,1,iron);
        for(int n=0;n<19;++n) {
            int x=-228+n*28,y=-218+int(grain(n,13)%54);
            ridge(x,y,35,61+n%4*12,-9);
            beam(x,y,63,x-65,y+84,42,glaze(timber,p.rock),3);
            beam(x-48,y+63,48,x-29,y+102,31,timber,1);
        }
        for(int n=0;n<12;++n) {
            int x=-177+n*22,y=143+int(grain(n,11)%52);
            arch(x,y,-2,12,26,false,n%3==1);
            post(x+13,y,3,24,timber);beam(x+13,y,24,x,y+19,35,timber,1);
        }
        for(int n=0;n<8;++n)ridge(252+n%3*21,-72+n*19,25,49+n*3,4);
        light(286,-6,11,true);cages(-143,87,6,4,false);
        break;
    }
    }
}

void Plan::ruins() {
    switch(i) {
    case 9: {
        // First uninterrupted view down the bridge. Three tall spans,
        // tight central avenue, spired silhouettes in three receding rows.
        for(int s:{-1,1}) {
            for(int k=0;k<3;++k) {
                int y=178+31*k;
                arch(-51+s*8,y,-43,16,24,true);
                box(-51+s*8,y,-5,1,16,5,p.rock);
                for(int d=-15;d<=15;++d) {
                    int h=level(-51,y+d),u=-51+s*9;
                    int low=min(-5,-4-sq(abs(d))/18);
                    post(u,y+d,low,h+1,p.wall);
                    dot(u,y+d,h+2,(d%6)?0xc8d8ea:p.edge,BlockSnow);
                    if(d%5==0)post(u,y+d,h+2,h+3,p.edge);
                }
                int v=y+15;
                pillar(-51+s*10,v,-43,57,1);
                post(-51+s*9,v,8,10,brass);
                light(-51+s*9,v,11,true);
            }
            monument(-48+18*s,161,11,s<0?45:57,1);
            int x=-51+50*s;
            monument(x,158-18*s,s<0?7:9,s<0?82:98,1);
            tenement(x+s*16,182-19*s,9+s,8,23-6*s,true);
        }
        // The causeway aims at a small west-facing balcony below
        // the first pair of slate roofs. The road turns left at its foot.
        for(int j=-11;j<=11;++j) {
            int x=-50+j,h=12+int(abs(j)>=9);
            post(x,138,min(level(x,138),3),h,p.wall);
            post(x,138,h+1,h+1,glaze(p.edge,0xdfe5eb),BlockSnow);
            if((j+10)%4==0)post(x,138,h+2,h+4,p.edge);
            if(abs(j)==9) {
                int z=level(x,138);
                pillar(x,138,z,22-z,1);
                box(x,138,22,1,1,1,p.edge);
                post(x,138,23,28,brass);
            }
        }
        for(int n=0;n<11;++n) {
            int x=-268+n*47,v=-191+int(grain(n,17)%65);
            monument(x,v,n%2?11:14,38+int(grain(n,2)%77),n%4?1:2);
            if(n%2)monument(x+17,v+27,8,37,1);
        }
        chapel(-145,64,20,31,36,true);
        for(int n=0;n<10;++n) {
            int x=-208+n*28,y=99+int(grain(n,i)%27);
            if(abs(x+78)<33)continue;
            tenement(x,y,10,13,21+n%4*5,true);
        }
        monument(92,33,16,84,1);monument(-128,-77,16,89,1);
        for(int n=0;n<37;++n) {
            int x=-218+int(grain(n,62)%372),y=-98+int(grain(n,2)%235);
            if(abs(x)>45&&!alley(i,x,y))oakTree(x,y,14+n%7,0xc4d6e8);
        }
        // Kitchen above the water and the low arches into the dungeon.
        tenement(126,154,19,14,23);
        for(int n=0;n<6;++n) {
            int x=-173+n*54;
            arch(x,193,-33,16,27,false,n==4);
            if(n%2==0)box(x,193,-5,22,1,2,p.edge);
        }
        for(int n=0;n<7;++n) {
            int x=218+n*16;
            pillar(x,255,-27,48,2);
            if(n)arch(x-8,255,-27,9,33);
        }
        break;
    }
    case 10:
        // Flanking bastions, staggered stair parapets, rising piers
        // framing the great opening on the summit.
        for(int s:{-1,1}) {
            monument(62*s,145,22,94,1);
            monument(101*s,173,18,88,1);
            monument(84*s,32,24,113,1);
            monument(63*s,-77,19,119,2);
            for(int n=0;n<5;++n) {
                int y=172-n*57;
                monument(182*s,y,14,65+n*6,n%2?2:1);
                int z=level(52*s,y);
                pillar(52*s,y,min(z,0),91,3);
                beam(52*s,y,63,92*s,y,99,p.rock,2);
                screen(55*s,y+15,24,9,48,true,0xa7c4df);
            }
            for(int k=0;k<=13;++k) {
                int y=144+k*6,z=58-k*3;
                post(30*s,y,min(z-14,level(30*s,y)),z+4,p.rock);
                box(30*s,y,z+5,1,1,1,p.edge);
            }
        }
        // The upper split stair sits above a frozen cascade. Recess
        // the steps in the middle between two flights of blue granite.
        for(int j=0;j<6;++j) {
            int y=199-10*j;
            for(int s:{-1,1}) {
                int x=s*(13-j/2),h=level(x,y);
                pillar(x,y,h-4,10,1);
                box(x,y,h+6,2,2,1,p.edge);
                post(x,y,h+7,h+9,brass);
                dot(x,y,h+10,p.inlay);
                if(j%2==0)light(x,y,h+11,true);
                for(int k=0;k<10;++k) {
                    int top=level(x,y-k);
                    post(x,y-k,top-3,top+1,p.wall);
                    dot(x,y-k,top+2,0xbfcae1,BlockSnow);
                }
            }
            for(int u=-8;u<=8;++u) {
                int high=level(u,y-1);
                int low=level(u,y+1);
                post(u,y,min(low,high)-2,high-1,
                    abs(u)>6?p.edge:glaze(0x6587a8,0xc3d5eb,unsigned(grain(u,j)%3)),BlockRock);
                if((u+j)%4==0)dot(u,y,high,0xe4edff,BlockSnow);
            }
        }
        // Sight from the lower stair onto the paired cathedral needles.
        monument(21,192,6,81,1);monument(-71,218,8,108,1);
        for(int j=0;j<7;++j) {
            int x=45+8*j,y=239+j*3,h=14-j%4;
            int low=min(0,level(x,y));
            box(x,y,low,1,2,h-low,p.rock);
            post(x,y,h-1,h+2+j%3,p.wall);
            if(j!=2)beam(x,y,h,x+7,y+3,12,glaze(p.edge,p.wall));
        }
        facade(1,121,49,42,76,true);
        arch(1,116,53,21,36);
        for(int s:{-1,1})for(int n=0;n<4;++n)
            arch(s*138,-14+n*38,15,19,57,true);
        for(int j=0;j<5;++j)screen(-23+j*12,-86,11,5,30,false,0xd8ecfc);
        break;
    case 11: {
        // Tiered gaol around an irregular well. Crossings look down
        // onto the adjacent cell gallery and the giant's sunken pit.
        for(int n=0;n<11;++n)for(int s:{-1,1}) {
            int x=-218+n*18,y=s>0?76:-79;
            int low=min(-7,level(x,y));
            pillar(x,y,low,58-low,2);
            for(int k=0;k<3;++k) {
                int z=k*16+3;
                arch(x+9,y,z,9,11);
                for(int t=0;t<8;++t)post(x+2*t,y+2,z,z+10,iron);
                box(x+9,y,z-1,9,5,2,p.rock);
                if(k%2==0)light(x+7,y-s*2,z+4);
            }
        }
        for(int n=0;n<6;++n) {
            cages(-151,n*19-54,12+n%3*4,2,true);
            beam(-148,n*19-54,37,-98,n*19-54,33,timber);
        }
        for(int j=0;j<4;++j) {
            int x=135+j*36;
            monument(x,-32+j*11,15,55+j*8,3);
            cages(x-8,-37+j*11,1,3,false);
        }
        int z=level(77,-153);
        for(int s:{-1,1}) {
            arch(77+s*14,-157,z,7,19);
            post(77+s*11,-162,z,z+22,p.edge);
            beam(77+s*7,-155,z+6,77+s*22,-155,z+13,bone,1);
            beam(77+s*22,-155,z+13,77+s*34,-154,z+21,bone);
        }
        ridge(139,-222,37,65,4);monument(198,-124,16,57,3);
        break;
    }
    case 12:
        for(int j=0;j<7;++j) {
            int x=-316+20*j,y=-196+j*6;
            arch(x,y,-17,11,29,false,j==2);
            if(j%3==0)monument(x,y+41,12,58,3);
        }
        monument(-172,-131,22,66,2);
        monument(-72,-179,16,49,3);
        chapel(96,154,27,36,27);
        for(int n=0;n<12;++n) {
            int x=-126+n%3*39,y=63+n*9;
            arch(x,y,-11,11,16,true,true);
            beam(x+6,y,-5,x-21,y+9,6,p.rock,1);
        }
        for(int n=0;n<17;++n) {
            int x=-124+n*15,y=-131+int(grain(n,34)%14);
            post(x,y,level(x,y),54+n%3*12,p.rock);
            if(n%2)monument(x,y,8,42+n%5*7,3);
        }
        bell(72,148,27,10);light(93,153,15);
        break;
    case 13:
        // Raised approach from the frost gate, western terrace to the
        // garden lift, canted central buttresses behind the ritual.
        for(int n=0;n<9;++n) {
            int y=136+n*22;
            arch(129,y,11,14,23,true,n==2);
            if(n%3==2)monument(147,y,12,46+n*4,1);
        }
        monument(183,103,15,65,0);
        // Small processional shelter with stone hoods between its ribs.
        monument(53,219,8,42,2);
        for(int s:{-1,1}) {
            int x=87+16*s;
            pillar(x,241,7,23,2);
            box(x,241,24,2,2,7,p.rock);
            for(int k=-2;k<=2;++k)
                post(x+k,244,19+abs(k),29-abs(k),glaze(p.wall,slate));
            post(x,245,26,28,glaze(p.edge,bone));
            beam(x,245,23,x-s*3,246,25,p.edge);
            standard(x,240,43,s);
            brazierCup(x+s*4,245,level(x+s*4,245),3);
        }
        for(int s:{-1,1}) {
            monument(s*69,42,19,75,1);
            monument(s*66,-79,17,87,1);
            for(int j=0;j<6;++j) {
                int y=-93+j*21;
                pillar(49*s,y,0,47,2);
                beam(49*s,y,28,34*s,y,54,p.wall,2);
                if(j%2==1)light(s*43,y,12);
            }
        }
        for(int n=0;n<5;++n) {
            int x=-156+n*40;
            arch(x,-202,14,19,29,false,n==0);
            monument(x,-242,12,59,n%2?1:0);
        }
        monument(-257,-195,15,67,2);
        break;
    case 14:
        for(int n=0;n<7;++n) {
            int x=-248+n*63;
            if(n==2)monument(-154,288,14,73,1);
            else monument(x,260-n%2*35,18,57+n*6,n%2?1:0);
            if(n>0)arch(x-30,238,4,32,53,false,n==3);
        }
        for(int s:{-1,1}) {
            monument(-111+s*52,101,19,63,0);
            monument(70*s,-88,17,84,1);
            for(int j=0;j<6;++j) {
                int x=-152+j*19,y=75+19*s;
                pillar(x,y,-5,45,2);
                beam(x,y,37,x+14,y,45,p.edge,1);
            }
        }
        // Stepped roofline framed by the turn at the barracks.
        monument(-123,149,10,93,1);monument(-83,155,8,80,1);
        for(int v=164;v<=197;++v) {
            int roof=70-abs(v-183);
            for(int x=-111;x<-76;++x)post(x,v,roof-2,roof,x%8?slate:p.wall);
            if(v%11==0)post(-112,v,level(-112,v),roof+6,p.rock);
        }
        ley(-144,102,-1);ley(-49,57,1);
        chapel(119,112,23,37,41);
        monument(202,-213,23,67,1);
        for(int j=0;j<7;++j) {
            int x=16+j*21,y=-172-j%2*18;
            arch(x,y,0,11,23,false,j==5);
        }
        break;
    case 15: {
        // The stacked book aisles are cut by the wax path, west return,
        // high bridge and one last spiral around the roofs.
        for(int k=0;k<3;++k)for(int n=0;n<10;++n) {
            int x=-181+n*26,y=113+k*58;
            if(!contains(x,y,23))continue;
            int z=level(x,y);
            for(int h=0;h<3;++h) {
                int b=z+h*17;
                library(x,y,b,9,11);
                box(x,y,b+12,11,2,2,glaze(oak,timber));
                if(h==2)beam(x,y,b+15,x+23,y,b+15,p.rock,1);
            }
            if(n%4==0)light(x+7,y+6,z+6);
        }
        for(int s:{-1,1}) {
            monument(s*97,163,18,79,1);
            monument(s*88,-38,16,78,2);
            monument(s*51,-112,17,87,1);
            for(int n=0;n<5;++n) {
                int y=110+n*29;
                pillar(s*74,y,-9,76,n%2?1:2);
                if(n%2&&s>0)screen(s*73,y-4,38,5,18,true,0x9d7546);
                beam(s*74,y,66,0,y,91,timber,1);
            }
        }
        // Roof viewed from the bridge to the winged trio.
        for(int x=-142;x<104;++x)for(int y=106;y<=264;++y) {
            if(!contains(x,y)||abs(x)%43<=5||(y+9)%29<4)continue;
            int h=96-abs(x+24)/5;
            post(x,y,h,h+1,x%7==0?iron:slate);
        }
        for(int n=0;n<5;++n) {
            int x=143+n%2*52,y=87-n*29;
            monument(x,y,11,61+n*4,n%2?1:0);
        }
        // A buttressed gable across the eastern gap, visible through
        // the near truss while looking over the northeast parapet.
        monument(228,74,12,70,1);
        for(int k=-16;k<=16;++k) {
            int x=212+k,h=55-abs(k);
            post(x,91,min(level(x,91),0),h,k%5?p.rock:p.wall);
            beam(x,91,h,x,48,h-3,k%6?slate:iron,1);
            if(k%6==0)post(x,48,min(0,level(x,48)),h-3,p.wall);
            if(abs(k)%4==2&&abs(k)<12)post(x,92,36,h-3,0xae7863);
        }
        // A lead hip roof below the crossing. Dormers, sheets, a
        // stepped gable and bell turrets project through the evening haze.
        for(int k=-19;k<=19;++k)for(int j=-46;j<=46;++j) {
            int x=170+j,y=209+k,h=48-max(abs(k),abs(j)-26);
            post(x,y,h-1,h,j%7?slate:iron);
            if(abs(k)==19&&j%11==0)post(x,y,min(12,level(x,y)),h,p.rock);
            if(k==-12&&j%21==0) {
                box(x,y,h,2,2,5,p.rock);
                dot(x,y-2,h+2,p.inlay);
                for(int t=0;t<4;++t)box(x,y,h+5+t,3-t,2,1,slate);
            }
        }
        for(int k=0;k<3;++k)monument(119+58*k,206+k*2,8+k,55+13*k,k?1:2);
        disk(28,203,-17,7,3,wax,2);
        for(int n=0;n<8;++n)tapers(21+n*2,208,-17,4);
        break;
    }
    case 16:
        monument(273,-98,16,51,3);
        for(int j=0;j<5;++j) {
            int x=181+j*15,y=-128-j%2*4,z=level(x,y);
            pillar(x,y,min(z,0),49,1);
            beam(x,y,31,x+6,y,39,p.wall,1);
            if(j%2==0) {
                beam(x+6,y,39,x+15,y+3,32,p.wall,1);
                for(int k=0;k<6;++k)post(x+k,y+1,25+k,34+k,0x546955,BlockLeaves);
            }
        }
        screen(176,-109,25,8,18,true,0x79a69c);
        monument(170,-117,10,55,2);
        monument(138,-124,15,65,2);
        for(int s:{-1,1}) {
            for(int j=0;j<8;++j) {
                int x=s*(88+int(grain(s,j)%48)),y=-172+j*39;
                arch(x,y,-12,13,34,true,j%3==2);
                beam(x,y,16,x-s*9,y-16,26,timber,1);
            }
        }
        for(int n=0;n<55;++n) {
            int x=-183+int(grain(n,4)%353),y=-181+int(grain(n,5)%284);
            if(abs(x)>54&&!alley(i,x,y)&&sq(x-153)+sq(y+93)>sq(31))oakTree(x,y,19+n%13,n%3?0x647654:0);
        }
        for(int n=0;n<6;++n)ridge(-186-n*17,n*28-29,22,51,-5);
        for(int n=0;n<9;++n) {
            int x=-22+n*6,z=level(x,-91);
            disk(x,-91,z+1,3,3,0x9f988d);
            beam(x,-93,z+4,x+2,-93,z+11,p.rock);
        }
        break;
    }
}

void Plan::mountains() {
    switch(i) {
    case 18:
        // Three superimposed layers of sun-bleached sanctuary. A long
        // route over the east flank ends on the actual striking ledge.
        for(int s:{-1,1}) {
            for(int n=0;n<10;++n) {
                int x=s*(201+int(grain(s,n,8)%86)),y=-252+n*48;
                if(y>200&&s>0)x+=54;
                ridge(x,y,36+n%3*6,77+n%4*23,s*(n+9));
                if(n%3==0)monument(x-s*21,y,13,54+n*3,1);
            }
            for(int j=0;j<6;++j) {
                int y=18+j*27,x=s*94;
                arch(x,y,2,14,32,true,j==3);
                arch(x,y,47,14,14,true,j==1);
                box(x,y,46,4,14,3,p.wall);
                if(j%2)standard(x,y,68,s);
            }
        }
        // Eroded columns frame the first vista. The approach remains
        // open towards the far temple, across the second hairpin.
        for(int j=0;j<5;++j) {
            int x=158-j*18,y=295-j*4,z=level(x,y);
            int cap=38-j*3;
            pillar(x,y,min(0,z),cap-min(0,z),2);
            if(j<2) {
                beam(x,y,cap,x-18,y-4,cap-3,p.edge,1);
                beam(x,y,cap-8,x-8,y-2,cap-2,p.wall,1);
                beam(x-18,y-4,cap-10,x-8,y-2,cap-2,p.wall,1);
            }
            if(j%2)standard(x,y,cap+6,-1);
        }
        monument(80,208,11,56,3);
        monument(169,90,24,42);monument(19,216,18,53);
        chapel(-123,-167,37,39,42);
        for(int n=0;n<7;++n) {
            int x=30+n*15;
            post(x,-42,level(x,-42),14+n*3,p.rock);
            if(n%2)box(x,-44,12+n*3,8,1,2,p.edge);
        }
        for(int s:{-1,1}) {
            pillar(40,-48+s*5,1,11,1);
            int y=-48+s*3;
            post(34,y,min(0,level(34,y)),7,p.wall);
            beam(34,y,0,36,y,7,p.edge,1);
            beam(34,-48+s*3,7,44,-48+s*3,7,p.rock);
        }
        break;
    case 19:
        for(int n=0;n<8;++n) {
            int x=-198+n*25,y=161+n%3*12,z=level(x,y);
            arch(x,y,z,13,20,false,n==1||n==5);
            if(n%3==0)monument(x,y+31,14,36,n==3?2:0);
        }
        for(int j=0;j<10;++j) {
            int x=121+int(grain(j,31)%98),y=-235+48*j;
            ridge(x+44,y,32,96+j*5,13);
            if(j%2==0)arch(x,y,level(x,y),14,23,true,j==2);
        }
        monument(-97,133,11,69,2);
        monument(193,-164,21,79,0);
        arch(-63,177,15,18,36,false,true);
        for(int j=0;j<12;++j) {
            int x=-130+17*j,y=109+j%3*7,z=level(x,y);
            if(abs(x+39)<20)continue;
            int top=z+9+j%5;
            box(x,y,z,1,1,top-z,p.rock);
            beam(x,y,top,x+7,y,top-4,p.wall);
        }
        bell(-39,104,53,13);
        for(int s:{-1,1}) {
            pillar(-39+17*s,104,11,93,3);
            beam(-39+17*s,104,97,-39,104,109,p.rock,1);
            standard(-42+22*s,112,64,-s);
            for(int j=0;j<9;++j) {
                int x=s*(90+13*j),y=-204+int(grain(j,s)%52);
                ridge(x,y,22,32+j*7,s*6);
            }
        }
        break;
    case 20:
        // The skyline folds inward. Keep the central notch open so the
        // eclipsed sun remains visible from the last choice.
        for(int s:{-1,1})for(int n=0;n<11;++n) {
            int x=s*(137+int(grain(n,s)%102)),y=-259+n*54;
            ridge(x,y,28,52+n%4*13,-s*18);
            if(!contains(x,y,106))continue;
            spire(x,y,13+n%4,91+n%4*13,-s*(28+n*4));
            if(n%2==0) {
                int z=level(x,y);
                for(int j=0;j<4;++j) {
                    int u=x-s*j*14,v=y+j*6;
                    if(y<0&&abs(u)<117)continue;
                    int foot=min(level(u,v),z-j*4);
                    box(u,v,foot,3,2,z-j*4+6-foot,p.rock);
                    if(j<3)for(int k=0;k<3;++k) {
                        int h=z+24+k*19-j*4,d=14+k*11;
                        beam(u-s*d,v+6+k*6,h,u-s*(d+14),v+12+k*6,h-4,p.wall,1);
                        beam(u-s*(d+4),v+6+k*6,h+7,u-s*(d+18),v+12+k*6,h+3,p.wall,1);
                        beam(u-s*d,v+6+k*6,h,u-s*(d+10),v+10+k*6,h+5,p.edge);
                    }
                    beam(u,v,z-j*4,u-s*51,v+24,z+86-j*6,p.rock,2);
                    beam(u-s*42,v+19,z+70-j*6,u-s*61,v+27,z+109-j*5,p.wall,1);
                }
            }
        }
        for(int n=0;n<340;++n) {
            int x=int(grain(n,10)%355)-177,y=61+int(grain(n,5)%209);
            if(alley(i,x,y))continue;
            int z=level(x,y),h=1+n%5;
            beam(x,y,z,x+n%3-1,y,z+h,slate);
            if(n%7==0)post(x,y,z,z+3,0x8b4633);
            else beam(x-1,y,z+h,x+1,y,z+h,iron);
            dot(x+n%3-1,y,z+h+1,oak);
        }
        break;
    case 21:
        // Two visibly different ways out of the snowfield. The west
        // climbs the village, the north breaks into a long rope deck.
        for(int n=0;n<137;++n) {
            int x=-291+int(grain(n,19)%584),y=-222+int(grain(n,65)%508);
            if(alley(i,x,y)||abs(x)<82&&abs(y)<86||
               (x<=152&&x>=40&&y>=201&&y<=252))continue;
            oakTree(x,y,18+n%21,n%3?0x9fb8bc:0xc4d6e8);
        }
        monument(170,80,17,64,3);
        for(int j=0;j<8;++j) {
            int x=-166+j*23,y=141+(j%5)*7;
            tenement(x,y,11,12,15+j%3*5,true);
        }
        for(int j=0;j<8;++j)ridge(-280+28*j,64-j*7,27,43+j*5,6);
        for(int s:{-1,1}) {
            int x=-84+s*7;
            for(int n=0;n<24;++n) {
                int u=x+(n-12)*4/10,y=-302+n*4,z=23-(sq(n-12))/39;
                post(u,y,z-5,z+2,timber);
                if(n<23)beam(u,y,z+2,u+1,y+4,z+3,oak);
            }
            ridge(-119+63*s,-322,36,68,s*6);
        }
        for(int j=0;j<5;++j) {
            int x=-11+31*j,y=159+7*(j%3);
            tenement(x,y,8+j%3,10,16+j*3,true);
            if(j>0) {
                int prev=159+7*((j-1)%3);
                int left=level(x-31,prev)+13;
                int right=level(x,y)+13;
                for(int b=-1;b<=1;++b)
                    beam(x-29,prev+b,left,x,y+b,right,b?timber:oak);
                beam(x-29,prev,left+3,x,y,right+3,iron);
                post(x-13,(prev+y)/2,(left+right)/2,(left+right)/2+3,timber);
            }
        }
        chapel(40,3,21,29,28,true);
        box(55,12,11,3,2,5,slate);
        box(55,12,16,2,1,3,0x7e3424);
        post(54,12,16,19,0xec762c);
        box(55,12,20,4,2,1,oak);
        box(56,12,21,1,2,20,p.rock);
        light(53,12,18);
        for(int j=0;j<6;++j) {
            int x=32+j*3,y=-1+j%2,z=level(x,y);
            for(int d=0;d<j%3+1;++d) {
                box(x,y,z+2*d,1,0,1,j%2?p.banner:timber);
                box(x,y,z+2*d+1,1,0,1,glaze(wax,ash));
            }
        }
        for(int t=0;t<5;++t)library(24,-12+t*9,9,7,11);
        break;
    case 22:
        for(int j=0;j<17;++j) {
            int x=-177+j*21,y=189+int(grain(j,34)%37);
            ridge(x,y,19+j%5,54+(j%5)*7,j%3-2);
            for(int s:{-1,1}) {
                int top=42+j%3*15;
                beam(x,y,top,x+s*31,y-46,top-21,glaze(timber,p.rock),2,BlockTree);
                beam(x+s*31,y-46,top-21,x+s*41,y-56,top-35,oak,1,BlockTree);
            }
        }
        for(int j=0;j<11;++j) {
            int x=-151+j*29,y=-160+int(grain(j,65)%28);
            ridge(x,y,32,73+(j%5)*7,-8);
            pillar(x,y,27,72,3);
            if(j<10)arch(x+14,y,74,15,24,false,true);
        }
        // A broken span over the exposed tree walk, snapped boards
        // hanging at different angles from the two surviving anchors.
        for(int s:{-1,1}) {
            int x=193+s*38,y=92+s*8;
            int low=min(20,level(x,y));
            pillar(x,y,low,61-low,3);
            for(int n=0;n<(s>0?25:31);++n) {
                int h=56-n*n/71,u=x-s*n,v=y-s*n/5;
                if(n%7!=4)box(u,v,h,0,3,1,n%3?timber:oak);
                for(int side:{-1,1}) {
                    dot(u,v+3*side,h+4,timber);
                    if(n%5==0)post(u,v+3*side,h,h+4,oak);
                }
            }
            for(int j=0;j<8;++j) {
                int u=175+14*j,v=90+13*s+j%3*4,z=level(u,v);
                beam(u,v,z-3,u+8,v+s*14,z+7+j,timber,2,BlockTree);
                beam(u+8,v+s*14,z+7+j,u+23,v+s*19,z+2+j,oak,1,BlockTree);
            }
        }
        for(int n=0;n<243;++n) {
            int x=-88+int(grain(n,18)%188),y=-119+int(grain(n,44)%190);
            if(court(x,y)||alley(i,x,y))continue;
            int z=level(x,y);
            dot(x,y,z,0xa7b3a8,BlockLeaves);dot(x,y,z+1,0xe1f0f2,BlockLeaves);
        }
        break;
    case 23:
        for(int s:{-1,1}) {
            monument(87*s,-47,12,66,1);
            for(int n=0;n<7;++n)ridge(s*(144+int(grain(s,n)%102)),241-n*68,34,55+7*n,-s*4);
            for(int n=0;n<5;++n) {
                int v=-55+19*n,x=s*53;
                box(x,v,0,1,7,51,timber);
                beam(x,v,37,s*31,v,63,slate,1);
            }
        }
        // Locked wheels lead from the red undercroft into the chapel.
        for(int n=0;n<8;++n) {
            int x=48+15*n;
            arch(x,63,-9,8,19,false,n==3);
            if(n%2)cages(x,73,-7,2,true);
        }
        tenement(25,-135,19,17,27,true);
        for(int n=0;n<6;++n) {
            box(35,-143,20+n,4,0,1,glaze(p.wall,0xbcd6dc));
            dot(35-n,-142,20+n,0xa4594c);
        }
        for(int n=0;n<14;++n) {
            int x=-187+n*20,y=239+n%2*44+int(grain(n,i)%14);
            if(n>3)oakTree(x,y,17+int(grain(n,19)%14),0xc4d6e8);
        }
        for(int j=0;j<7;++j) {
            int x=-156+j*14,y=157+j/3;
            int low=min(18,level(x,y));
            pillar(x,y,low,50-low,1);
            box(x+7,y,31,6,1,2,p.wall);
            screen(x+7,y,33,6,15,false,glaze(0xe9c789,slate));
            beam(x,y,49,x+9,y,56,p.edge);
            beam(x+9,y,56,x+14,y,49,p.wall);
        }
        for(int n=0;n<10;++n) {
            int u=-201+n*6,v=238-n*6,z=level(u,v);
            post(u,v,z,z+3,timber);
            if(n)beam(u,v,z+2,u-6,v+6,level(u-6,v+6)+2,oak);
            if(n==3||n==8)beam(u,v,z,u-12,v-4,z+11,timber,1,BlockTree);
        }
        break;
    case 24:
        for(int n=0;n<13;++n) {
            int x=-221+n*37,y=155-n*18+(n%2?56:-46);
            ridge(x,y,28,63+n%4*8,n%2?18:-17);
            if(!contains(x,y,104))continue;
            spire(x,y,13,61+n*4,(n%2?1:-1)*(28+n*3));
            for(int s:{-1,1}) {
                int low=level(x,y)+19;
                beam(x,y+s*3,low,x+s*49,y+s*11,low+48,p.rock,2);
                beam(x+s*41,y+s*10,low+43,x+s*63,y+s*31,low+48,p.wall);
            }
        }
        // The tower tips are visible from the first drop. Unbroken
        // roof eaves turn down with the falling masonry.
        for(int s:{-1,1}) {
            int x=-167+s*49,y=s>0?98:154;
            if(!contains(x,y,87))continue;
            int z=level(x,y);
            spire(x,y,9,87-s*24,s*37);
            for(int j=0;j<8;++j) {
                int v=y+j*4;
                beam(x,v,z+13,x+s*34,v,z+53,p.wall,1);
                beam(x+s*34,v,z+53,x+s*42,v+3,z+52,j%3?slate:p.edge);
            }
        }
        // The ash descent looks over a second row of toppled naves.
        // Keep the lower roof behind the exile's road, one turn after
        // the camp. Its spire leans through the neighboring gable.
        spire(203,-202,12,62,-28);
        spire(147,-231,8,87,24);
        for(int j=0;j<2;++j) {
            int cx=177+j*50,cy=-195+j*24;
            for(int k=-14;k<=14;++k) {
                int x=cx+k,h=33-abs(k)+j*15;
                post(x,cy,min(level(x,cy),h-7),h,k%4?p.wall:p.rock);
                beam(x,cy,h,x+12,cy-32,h+26,k%6?slate:p.edge,1);
                if(!(k%7))post(x+12,cy-32,min(h,level(x+12,cy-32)),h+26,p.rock);
            }
        }
        chapel(-103,-49,31,34,45);
        for(int j=0;j<6;++j) {
            int x=-149+j*5,y=43-j%3,z=level(x,y);
            post(x,y,z,z+8+j%2,p.rock);
            if(j!=2)beam(x,y,z+8,x+5,y,z+11,p.wall,1);
        }
        for(int t=0;t<4;++t)library(-121,-71+t*19,11,14,13);
        for(int t=0;t<7;++t) {
            int x=-267+t*24,v=233-t*21;
            arch(x,v,level(x,v),11,23,false,true);
            if(t%3)cages(x,v,level(x,v)+6,2,true);
        }
        break;
    case 25: {
        // The fire is west and slightly north of the mill. Run the
        // spindle out along (-2,-1) with the sail plane across (-1,2).
        // The rim brackets carry the axle above the cracked tower mouth.
        const int x=-216,y=-65,h=40,hubX=x-16,hubY=y-8;
        const int base=level(x,y);
        monument(x,y,11,h-base,3);
        for(int side:{-1,1}) {
            int u=x-7-side*2,v=y-4+side*4;
            box(u,v,min(base,level(u,v)),1,1,h-min(base,level(u,v))+4,oak);
            beam(u,v,h-10,x-11,y-5,h-2,timber,1);
            beam(u,v,h+3,x-8,y-4,h+5,slate,1);
            box(u,v,h-5,1,1,1,iron);
        }
        beam(x-5,y-8,h-3,x-9,y,h-3,timber,1);
        box(x-8,y-4,h-2,2,2,5,iron);
        beam(x+4,y+2,h,hubX,hubY,h,oak,1);
        box(hubX,hubY,h-2,2,2,5,glaze(oak,iron));
        // Tangent and vertical offsets share a single integer lattice
        // for ribs, bindings and canvas. Lowest tip stays above the road.
        auto sail=[&](int u,int z,int v,int k,RGB color,int r=0) {
            auto tx=[&](int t){return hubX-int(std::lround(t*.4472136));};
            auto ty=[&](int t){return hubY+int(std::lround(t*.8944272));};
            beam(tx(u),ty(u),h+z,tx(v),ty(v),h+k,color,r);
        };
        for(int d:{-1,1})for(int e:{-1,1}) {
            const int u=d*(d==e?22:11),v=e*(d==e?11:22);
            sail(0,0,u,v,timber,1);
            for(int t=1;t<=7;++t) {
                int a=int(std::lround(-v*t/25.)),b=int(std::lround(u*t/25.));
                int end=24;
                if(d<0&&e>0)end=24-t*2; // torn lee sail
                if(d>0&&e>0&&t==6)end=14;
                RGB cloth=t==7?oak:t==4?0x90674a:((t+d)%3?0xc49968:0xb28a5b);
                sail(u*7/25+a,v*7/25+b,u*end/25+a,v*end/25+b,cloth);
            }
            for(int t:{7,15,23}) {
                if(d<0&&e>0&&t>15)continue;
                int a=u*t/25,b=v*t/25,w=d<0&&e>0&&t==15?4:7;
                sail(a,b,a-v*w/25,b+u*w/25,oak);
                sail(a,b,a,b,glaze(iron,brass),1);
            }
        }
        beam(hubX,hubY,h,hubX-3,hubY-1,h,iron,1);
        box(hubX-4,hubY-2,h-1,0,1,3,brass);
        for(int s:{-1,1}) {
            int u=s<0?-197:196,v=s<0?27:112,z=level(u,v);
            monument(u,v,17,51,3);
            for(int a:{-1,1}) {
                beam(u,v+13,z+31,u+35*a,v+13,z+49,timber,1);
                beam(u,v+13,z+31,u-16*a,v+13,z+67,oak,1);
                for(int j=0;j<10;++j)
                    beam(u+7*a,v+13,z+35-j,u+31*a,v+13,z+47-j,glaze(bone,p.ground));
            }
            for(int n=0;n<7;++n) {
                if(s<0&&n==4) {
                    ridge(-233,-53,13,15,3);
                    continue;
                }
                if(s<0&&n==5) {
                    ridge(-237,-131,18,45,5);
                    continue;
                }
                ridge(s*(186+n*13),91-n*42,26,37+n*8,-s*7);
            }
        }
        for(int n=0;n<18;++n) {
            int x=-205+n*22,y=143+n%3*11,z=level(x,y);
            if(alley(i,x,y))continue;
            beam(x,y,z,x-54,y-74,z+21,timber,2,BlockTree);
            beam(x-31,y-38,z+13,x-22,y-94,z+29,oak,1,BlockTree);
        }
        break;
    }
    case 26:
        // Ridge city. Under the receiving gallery an exposed run below
        // the archers separates the top approach from the sunken streets.
        for(int n=0;n<8;++n) {
            int y=128+n*21;
            if(n==6)continue;
            arch(-229,y,18,11,51,true);
            arch(-229,y,80,11,23,true,n==1);
            box(-229,y,76,2,11,4,p.wall);
            if(n%3==0)monument(-259,y,12,71,1);
        }
        for(int n=0;n<8;++n) {
            int x=-222+n*31,y=223-n*6;
            if(n==1){x=-211;y=196;}
            if(n==2)y=170;
            arch(x,y,-18,16,42,false,n==2);
            int low=min(level(x,y),3);
            pillar(x,y,low,64-low,2);
            box(x,y,51,3,3,3,p.wall);
            if(n%2) {
                standard(x,y,69,-1);
                niche(x,y+8,52,9,false);
            }
        }
        for(int n=0;n<14;++n) {
            int x=95+int(grain(n,17)%152),y=142-26*n;
            if(n%2)monument(x,y,14,72+n*4,n%3);
            else arch(x,y,-12,18,34,true);
            for(int j=0;j<9;++j) {
                int u=x+14,v=y-12+j*3;
                post(u,v,11+int(grain(j,n)%12),39,0x627143,BlockLeaves);
            }
        }
        // A lower garden below the first exposed turn. The screen
        // ends fall in steps, leaving the high domes in silhouette.
        for(int n=0;n<5;++n) {
            int x=-291+14*n,y=231-7*n,top=41-3*n;
            int base=min(level(x,y),top-13);
            pillar(x,y,base,top-base,1);
            box(x,y,top,2,2,1,0xc1a974);
            if(n==4)continue;
            beam(x,y,top,x+14,y-7,top-3,p.wall,1);
            beam(x,y,top-8,x+6,y-3,top-1,p.edge);
            for(int t=2;t<11;++t) {
                int h=top-t/5;
                post(x+t,y-t/2,h-2-int(grain(t,n)%7),h,0x4d663d,BlockLeaves);
            }
        }
        // Three offset domes under the upper bastion and the long
        // colonnade curving back to the first overlook.
        for(int j=0;j<3;++j) {
            int x=-179+39*j,y=105-j*16,z=level(x,y),r=14+j*2;
            monument(x,y,r,42+9*j,0);
            for(int h=0;h<r;++h) {
                int w=max(1,int(std::sqrt(float(r*r-h*h))));
                disk(x,y,z+46+9*j+h,w,1,h%4?0x766a55:0xb89b68,2);
            }
            post(x,y,z+45+9*j+r,z+50+9*j+r,brass);
        }
        for(int j=0;j<6;++j) {
            int x=-205+29*j,y=140+j*j;
            arch(x,y,-2,15,24,false,j==3);
            beam(x-15,y,37,x+15,y+2*j,37,p.rock,1);
        }
        for(int n=0;n<150;++n) {
            int x=-205+int(grain(n,41)%168),v=118+int(grain(n,55)%180);
            if(alley(i,x,v))continue;
            for(int j=0;j<4;++j) {
                int u=x+j,q=v+j%2,h=level(u,q);
                dot(u,q,h,0x667044,BlockLeaves);
                if(j%2)dot(u,q,h+1,j==1?0xd4b68c:0xf1e7cf,BlockLeaves);
            }
        }
        break;
    case 27:
        for(int s:{-1,1}) {
            monument(108*s,-43,24,92,1);
            for(int j=0;j<5;++j) {
                int y=-113+j*29,x=75*s;
                arch(x,y,4,14,43,true);
                beam(x,y,36,s*45,y,62,p.wall,2);
                screen(s*47,y,23,11,30,true,0xd6cbad);
            }
        }
        for(int n=0;n<8;++n) {
            int x=-141+n*41,y=174+n%3*26;
            arch(x,y,8,21,45,false,n==4);
            monument(x,y+36,11,49+n*5,n%2?1:3);
            for(int j=0;j<6;++j)post(x+12,y-j,19+2*j,41,0x666647,BlockLeaves);
        }
        chapel(-163,-187,28,37,58);
        tenement(129,189,13,11,33);
        monument(200,195,11,45,2);
        for(int j=0;j<12;++j) {
            int x=178+j*4,y=211+j%3,z=level(x,y);
            box(x,y,z-1,1,1,3+j%4,p.rock);
            if(j%4==1)dot(x,y,z+4,glaze(p.edge,p.rock));
        }
        for(int x=-9;x<=9;++x) {
            int top=46-abs(x)*2;
            post(x,-87,16,top,x%4?0xc2b493:p.wall);
            post(x,-86,top,top+2,p.edge);
            if(x%4==0)post(x,-86,16,top,glaze(iron,p.wall));
        }
        for(int j=0;j<9;++j) {
            int x=-221+j*17,y=66+int(grain(j,3)%18);
            grave(x,y,8,j%3);grave(x+4,y+1,6,-1);
        }
        for(int s:{-1,1}) {
            int u=-32+s*9;
            for(int j=0;j<4;++j) {
                int v=4+j*8;
                post(u,v,-21,4,p.rock);dot(u,v,5,p.edge);
                if(j==0||j==3)brazierCup(u,v,3,3);
            }
        }
        break;
    case 28:
        for(int j=0;j<15;++j) {
            int x=-244+int(grain(j,1)%104),y=-136+j*22;
            ridge(x,y,28,34+(j%5)*7,7);
            if(j%3)beam(x,y,51,x+83,y-13,42,p.rock,3);
        }
        for(int s:{-1,1}) {
            for(int j=0;j<11;++j) {
                int x=s*(53+int(grain(j,s)%45)),y=-99+j*17;
                ridge(x,y,25,61+(j%5)*7,-s*10);
                beam(x,y,45,s*16,y+11,54,p.rock,3);
            }
        }
        // Continue the high shaft roof beyond the final cross girder.
        // The moving cab stops at -354. This return vault begins at
        // -344, then turns north into the existing carved stair.
        if(contains(-303,156,77)) {
            int high=sites[27].z-site.z+52;
            for(int x=-344;x<=-258;++x)for(int y=124;y<=190;++y) {
                int d=x+344,side=abs(y-154-min(9,d/6));
                int roof=max(42,max(49,high-d*6/5)-side/2)+int(grain(x/4,y/4)%5);
                int crest=roof+5;
                bool throat=x>=-302&&x<=-262&&y<150;
                bool wall=(!throat&&side>23)||x>=-262;
                int low=wall?min(0,level(x,y)):roof;
                if(!wall&&side>10&&grain(x/3,y/4)%9==0)low-=6;
                post(x,y,low,crest,glaze(p.rock,slate),BlockRock);
                if(side>=20&&side<=23&&!throat&&d%13<3)
                    post(x,y,min(0,level(x,y)),roof,p.rock,BlockRock);
            }
        }
        // Lower stair. Individual flames are recessed into the actual
        // inner wall, within one light radius of both descending turns.
        for(auto q:{Pad{-33,21},Pad{-10,25},Pad{-19,2},Pad{-38,54},Pad{-60,78}}) {
            int z=level(q.x,q.y);
            if(alley(i,q.x,q.y))continue;
            int h=z+4;
            post(q.x,q.y,min(z,h-3),h,glaze(slate,brass));
            dot(q.x,q.y,h+1,candle);
            light(q.x,q.y,h+2,q.x%2==0);
        }
        break;
    case 29:
        // The last surviving chapel is near the egg. Ahead the horizon
        // has only fragments of the domes, dunes and the distant walls.
        chapel(-51,267,39,35,53);
        for(int u:{-243,168}) {
            int y=u<0?-201:-133,z=level(u,y);
            for(int j=-4;j<=4;++j) {
                int x=u+j*8;
                int h=15-abs(j)*2+int(grain(j,u)%7);
                box(x,y,min(z-6,level(x,y)),3,2,h+8,glaze(p.rock,ash));
                if(j%3==0)post(x,y,z,z+h+5,p.wall);
            }
        }
        for(int j=0;j<13;++j) {
            int x=-291+j*42,y=-204-int(grain(j,21)%96);
            if(j==4||j==6||j==7||j==8)continue;
            monument(x,y,9+j%3,33+j%5*13,3);
            if(j%3)arch(x+23,y,level(x,y),17,27,false,true);
        }
        for(int n=0;n<87;++n) {
            int x=-208+int(grain(n,59)%415),y=-150+int(grain(n,38)%334);
            if(!alley(i,x,y)&&!court(x,y))grave(x,y,2+n%4,n%5-2);
        }
        break;
    }
}
