// The four approach districts.
void Plan::sanctum() {
    if(i==0) {
        for(int side:{-1,1}) {
            // The names nearest the first fire still have flowers. The farther
            // rows lie progressively flatter, ending in a field of broken feet.
            for(int row=0;row<10;++row) for(int col=0;col<5;++col) {
                int x=side*(24+col*10),y=81-row*9;
                if(reserved(x,y) || street(x,y) || (row+col*2)%7==0) continue;
                const int h=max(1,5-row/3-int(grain(x,y)%3));
                box(x,y,0,1,0,h,p.wall);
                box(x,y+2,0,1,1,1,p.rock);
                if(h>2) {
                    dot(x,y,h,p.edge);
                    post(x,y+1,1,h-2,p.edge);
                    dot(x+1,y+3,1,side>0?ruby:wax,BlockLeaves);
                }
            }
            tree(side*17,68,13,true);
            tree(side*48,-10,20,true);
            tree(side*81,36,15,true);
            tree(side*37,-73,21,true);
            for(int n:{-1,1}) arch(side*35,-48+n*16,0,9,10,true,n==side);
            hall(side*74,-58,8,13,10,side>0);
            // Half buried in the reflecting pond.
            for(int x=67;x<=86;++x) for(int y=53;y<=79;++y)
                if(sq(x-77)*2+sq(y-66)<=158) dot(side*x,y,-1,0x586878,BlockWater);
            for(int k=0;k<4;++k) box(side*(73+k*2),60+k*3,0,1,0,3-k/2,p.edge);
        }
        arch(0,29,0,10,10,false,true);
        for(int j:{-1,1}) {
            arch(j*12,-83,0,8,13,false);
            box(j*12,-83,20,8,2,2,p.edge);
        }
    }
    if(i==1) {
        // A copper lantern hangs by four crossed braces above the quiet hall.
        for(int side:{-1,1}) {
            for(int k:{-1,1}) {
                tower(side*76,k*75,11,35+(side+k)*3,true);
                pillar(side*20,k*20,0,30,3);
                beam(side*20,k*20,30,0,0,39,brass,1);
                arch(side*39,k*19,0,13,15);
                arch(side*30,k*36,0,13,15,true);
                for(int j=0;j<8;++j) {
                    const int h=1+int(grain(side,k,j)%4),x=side*(10+j),y=k*18;
                    post(x,y,0,h,wax);
                    dot(x,y,h+1,candle);
                    if(j==0 || j==7) light(x,y,h+2);
                }
            }
            hall(side*40,72,8,12,10,false);
            for(int k=-2;k<=2;++k) {
                arch(side*43,-53+k*13,0,6,13,true);
                box(side*43,-53+k*13,22,4,6,2,p.edge);
            }
        }
        post(0,0,27,39,iron);
        for(int j=0;j<15;++j) {
            const int r=min(9,min(j+3,18-j));
            disk(0,0,13+j,r,1,j%7==0?brass:p.inlay,2);
        }
        for(int k:{-1,1}) for(int n:{-1,1}) {
            post(k*5,n*5,12,28,iron); light(k*5,n*5,12);
        }
    }
    if(i==2) {
        // The counting arcade stops abruptly at the crushed press.
        for(int sign:{-1,1}) {
            for(int k=-3;k<=3;++k) {
                const int y=k*21;
                const bool collapse=(k+sign)%4==0;
                arch(sign*39,y,0,10,16,true,collapse);
                if(!collapse) {
                    box(sign*39,y,29,3,10,2,p.edge);
                    box(sign*39,y,31,4,10,1,brass);
                } else for(int n=0;n<7;++n)
                    box(sign*(41+n),y-7+n,0,1,1,1+n%4,p.wall);
            }
            hall(sign*75,60,9,18,14,sign<0);
            // Round dies with a raised, double-struck mint mark.
            for(int j=0;j<3;++j) {
                int x=sign*(19+j*6),y=18+j*8;
                disk(x,y,0,5,3,p.rock);
                disk(x,y,3,5,1,brass,2);
                beam(x-2,y,3,x+2,y,3,brass);
                post(x,y,3,4,p.inlay);
            }
        }
        for(int v:{-1,1}) pillar(v*15,-84,0,28,2);
        box(0,-84,28,18,4,4,p.wall);
        beam(-11,-84,36,11,-84,12,p.inlay,2);
        beam(11,-84,12,29,-69,1,brass,2);
        for(int x=-12;x<=12;++x) for(int k=-12;k<=12;++k)
            if(sq(x)+sq(k)<145)
                post(x,-85,16+k,16+k,sq(x)+sq(k)>94 || abs(k)==abs(x)?brass:p.rock);
    }
    if(i==3) {
        for(int s:{-1,1}) {
            tower(s*77,-68,15,54+s*8,false);
            tower(s*73,69,12,42,true);
            tower(s*34,-82,10,48,false);
            standard(s*31,-21,20,-s);
            for(int j=-65;j<=67;++j) {
                if(abs(j)<15) continue;
                const int x=s*80;
                box(x,j,0,1,0,20,p.wall);
                box(x,j,19,3,0,2,p.edge);
                if(j%6>=0 && j%6<3) box(x+s*3,j,21,0,0,3,p.wall);
                if(j%14==0) {
                    box(x+s*2,j,0,1,1,19,p.rock);
                    light(x-s*2,j,21);
                }
            }
            // Treads to the south curtain, starting beside the fire.
            for(int n=0;n<22;++n) box(s*(55+n),49,0,0,2,n+1,n%4?p.wall:p.edge);
            for(int f:{-1,1}) arch(s*31,f*11,0,10,22);
            for(int k=0;k<4;++k) {
                int x=s*(15+k*12);
                pillar(x,-86,0,28,2);
                box(x,-86,26,6,2,3,p.wall);
            }
        }
        arch(0,-85,0,12,24);
        box(0,-86,36,24,2,3,p.rock);
    }
}

void Plan::march() {
    if(i==4) {
        for(int s:{-1,1}) {
            hall(s*32,73,8,12,11,s<0);
            hall(s*77,53,9,13,12,s>0);
            hall(s*75,-64,10,14,14,true);
            hall(s*44,-48,8,13,13,s<0);
            for(int y:{-16,16,40}) {
                // Sailcloth on split timber poles. Intermittent tears admit
                // daylight to the last piles of dried fruit.
                const int x=s*(y>0?23:35);
                for(int a:{-1,1}) for(int b:{-1,1}) post(x+6*a,y+4*b,0,8,timber);
                for(int a=-7;a<=7;++a) for(int b=-5;b<=5;++b) {
                    if((a+9+b)%11==0 && b>1) continue;
                    dot(x+a,y+b,10-abs(b)/2,(a+8)%5<2?p.banner:bone);
                }
                box(x,y-3,0,5,1,2,oak);
                for(int n=-4;n<=4;++n) dot(x+n,y-3,2,n%3?ruby:brass);
                for(int n=0;n<3;++n) box(x+6,y+n,0,1,1,1+n,timber);
            }
        }
        for(int s:{-1,1}) {
            box(16+s*3,-7,1,0,4,3,oak);
            box(16+s*3,-12,1,0,0,1,iron);
        }
        box(16,-7,2,3,4,1,oak);
        beam(16,-9,3,16,-19,0,timber);
        for(int u=0;u<6;++u) dot(15+u,-13-u,0,brass);
    }
    if(i==5) {
        for(int s:{-1,1}) {
            tree(s*24,77,13,false);
            tree(s*44,-52,19,false);
            tree(s*75,-32,12,false);
            tree(s*70,12,15,false);
            boat(s*78,62,false);
            for(int k=-9;k<=9;++k) {
                const int x=s*55,y=k*9;
                if(!reserved(x,y)) {
                    post(x,y,-1,2,timber);
                    dot(x,y,1,brass);
                }
                for(int j=0;j<4;++j) {
                    const int u=s*(19+int(grain(x,j,k)%62)),v=y+j-1;
                    if(street(u,v) || reserved(u,v) || court(u,v) || scars(i,u,v)) continue;
                    post(u,v,-1,j/2,0x889553,BlockLeaves);
                    dot(u,v,j/2+1,0xe7a64b,BlockLeaves);
                }
            }
        }
        // The stranded mast and torn sail above the mire.
        post(-44,30,-1,23,timber);
        beam(-50,30,20,-36,30,20,oak);
        for(int n=0;n<12;++n) post(-49+n,30,9+abs(6-n)+n%3,19,p.banner);
    }
    if(i==6) {
        // A low barrel vault between the upper galleries. Side chambers
        // have their own shallower vaults and two narrow shafts by the stair.
        for(int side:{-1,1}) {
            for(int n=-4;n<=4;++n) {
                arch(side*41,20*n,0,10,16,true);
                box(side*41,20*n,28,4,10,2,p.edge);
                for(int k:{-1,1}) {
                    int x=side*79,y=n*20+k*4;
                    if(abs(y)<9) continue;
                    box(x,y,0,3,3,9,p.rock);
                    for(int h:{2,6}) {
                        box(x-side*4,y,h,0,3,1,bone);
                        box(x-side*4,y,h+1,0,1,1,p.edge);
                        dot(x-side*5,y-1,h+1,iron);
                        dot(x-side*5,y+1,h+1,iron);
                    }
                }
            }
            boat(side*24,31,true);
            boat(side*73,-52,true);
            for(int y=-80;y<=80;y+=16) {
                beam(side*41,y,26,side*8,y,31,p.edge,1);
                beam(side*8,y,31,0,y,32,p.wall,1);
                light(side*41,y,8);
            }
            for(int x=side>0?1:0;x<=90;++x) for(int y=-90;y<=90;++y) {
                if((x>=7&&x<=12&&y>71&&y<83) || (side<0&&x>=81&&abs(y)<=4) ||
                   (x<6 && abs(y+48)<7) || (x<5 && y>=7 && y<15))continue;
                const int h=x>45?16+max(0,(65-x)/2):33-x*x/237;
                post(side*x,y,h,h,p.rock,BlockRock);
            }
            for(int y:{-73,-47,-13,18,45,72}) {
                pillar(side*92,y,-1,28,3);
                beam(side*35,y,0,side*35,y+3,16,bone);
                box(side*35,y+3,14,1,0,5,bone);
            }
        }
    }
    if(i==7) {
        for(int s:{-1,1}) {
            hall(s*74,-57,9,17,15,false,true);
            hall(s*32,72,8,13,11,false,true);
            tower(s*76,64,10,39,true);
            tower(s*46,-42,9,33+s*5,true);
            for(int k=-20;k<=20;++k) {
                const int x=s*(40+k),h=11+int(grain(x/3,s)%19);
                box(x,-88,0,0,3,h,p.rock);
                post(x,-84,0,h-1,k%5?0x8ed6ed:0xdbefff);
                for(int d=0;d<4;++d) post(x,-83+d,0,(h/2)/(1+d),0xb7e6f3);
            }
            for(int k=0;k<7;++k) {
                const int x=s*(46+k),v=18+k*5;
                for(int a=0;a<15;++a)
                    disk(x+s*a/4,v,a,(16-a)/4,1,k%2?p.edge:p.inlay);
            }
        }
    }
}

void Plan::vault() {
    if(i==8) {
        for(int s:{-1,1}) {
            // Through the gaps the player can see which cell has lost its bars.
            for(int n=-4;n<=4;++n) {
                if(n==0) continue;
                const int y=n*18,x=s*73;
                box(x+s*9,y,0,1,9,16,p.wall);
                box(x,y-9,0,10,1,16,p.wall);
                box(x,y,16,11,9,2,p.edge);
                box(x,y,7,9,8,1,oak);
                for(int j=-7;j<=7;j+=2) {
                    if(n==3 && j<5 && j> -5) continue;
                    post(x-s*9,y+j,0,15,iron);
                    dot(x-s*9,y+j,5,brass);
                }
                box(x,y-4,0,3,1,2,timber);
                box(x+s*2,y-4,2,1,1,1,ash);
                light(x-s*6,y,4);
            }
            arch(s*38,-48,0,22,18,true);
            for(int k:{-2,-1,1,2}) {
                int x=s*36,y=k*31;
                beam(x,y,30,x+s*28,y,17,iron,1);
                post(x,y,17,30,brass);
                disk(x,y,8,5,1,iron);
                disk(x,y,17,5,1,iron);
                for(int a=0;a<12;++a)
                    post(x+int(std::round(4*std::cos(.524*a))),y+int(std::round(4*std::sin(.524*a))),9,16,iron);
                post(x,y,9,11,bone);
                dot(x,y,12,p.edge);
            }
            // Rings from which the bells have been cut.
            for(int z=-7;z<=7;++z) for(int x=-7;x<=7;++x)
                if(x*x+z*z>=31 && x*x+z*z<53) post(24*s+x,-81,24+z,25+z,brass);
            post(24*s,-81,0,18,iron);
        }
    }
    if(i==9) {
        for(int s:{-1,1}) {
            for(int k:{-1,1}) {
                const int x=s*74,y=k*55,h=k>0?23:34;
                for(int z=0;z<h;++z) {
                    int r=min(13,6+abs(h-z)/2);
                    disk(x,y,z,r,1,z%6==0?iron:p.wall,3);
                }
                for(int j=0;j<17;++j) {
                    post(x+s*5,y+j,0,max(1,14-j),j%3?0xe04722:0xfa8839);
                    if(j%6==0) light(x+s*5,y+j,max(2,15-j));
                }
                for(int b:{-1,1}) post(x+b*11,y,0,h+3,iron);
                box(x,y,h+3,12,1,2,iron);
                post(x,y,h-9,h+5,brass);
            }
            for(int n=-3;n<=3;++n) {
                int v=n*21;
                pillar(s*43,v,0,19,1);
                box(s*43,v,19,3,10,2,iron);
                if(n!=3) beam(s*43,v,6,s*43,v+21,18,timber);
            }
            for(int f:{-1,1}) beam(s*43,f*44,20,0,f*44,25,iron,1);
            beam(s*14,-44,23,s*10,-44,17,brass);
            beam(s*10,-44,17,s*6,-44,20,iron);
            for(int u=0;u<=10;++u)
                box(s*(31+u),70,0,0,2,5+int(grain(u,s)%12),p.rock,BlockRock);
        }
    }
    if(i==10) {
        for(int s:{-1,1}) {
            for(int k=-4;k<=4;++k) {
                const int v=20*k;
                pillar(s*37,v,0,35,2);
                beam(s*37,v,33,s*26,v,46,p.wall,1);
                beam(s*26,v,46,0,v,56,p.edge,1);
                beam(s*37,v,32,s*64,v,16,p.edge,1);
                pillar(s*67,v,0,20,2);
                arch(s*81,v,0,9,22,true);
                post(s*32,v,22,39,brass);
                light(s*32,v,21,true);
                for(int a=-7;a<=7;++a) {
                    int h=19-abs(a);
                    if(abs(v)<10) continue;
                    post(s*82,v+a,3,h,a%4==0?iron:((a+v)%3==0?p.inlay:p.banner));
                }
            }
            for(int k=0;k<5;++k) {
                box(19*s,14+7*k,0,8,1,2,oak);
                box(19*s,15+7*k,2,8,0,2,timber);
            }
            for(int u=0;u<36;++u) for(int v=-88;v<=88;++v) {
                int h=57-u*u/63;
                const int archSpan=(v+90)%20;
                const int glass=u>24 && v> -55 ? 12 : (u<13?13:17);
                if(u>4 && archSpan<glass)post(s*u,v,h,h+1,p.banner);
                if(u==35) post(s*u,v,38,40,p.rock);
            }
            tower(s*49,73,10,56,true);
            pillar(s*24,-86,0,49,2);
        }
        choir();
    }
    if(i==11) {
        for(int s:{-1,1}) {
            for(int k=0;k<8;++k) {
                const int y=74-9*k,w=30-k;
                beam(s*w,y,0,s*(w+2),y-1,16,bone,1);
                beam(s*(w+2),y-1,16,s*23,y-3,25,bone,1);
                beam(s*23,y-3,25,s*7,y-4,30,bone,1);
                beam(s*7,y-4,30,0,y-4,32,p.edge,1);
                if(k%2) light(s*w,y+2,4);
            }
            // The head rests on the ridge, horns reaching across the arena.
            beam(s*23,-85,9,s*13,-85,19,bone,2);
            beam(s*13,-85,19,s*10,-71,22,bone,2);
            beam(s*13,-85,19,s*24,-74,35,p.edge,1);
            beam(s*24,-74,35,s*26,-62,38,bone);
            for(int k=0;k<10;++k) post(s*10,-79+k,18+k%3,22,bone);
            box(s*15,-82,15,2,2,3,p.rock);
            light(s*15,-80,15);
            for(int k:{-1,1}) {
                const int x=s*76,y=k*57;
                for(int a=0;a<26;++a) disk(x,y,a,13-a/4,1,a%5?p.rock:p.wall);
                disk(x,y,26,10,2,oak,3);
                for(int n=0;n<3;++n) for(int a=-4;a<=4;++a)
                    disk(x-5+5*n,y+(n%2?3:-3),31+a,3-abs(a)/2,1,n==0?p.edge:bone);
                for(int a=0;a<27;++a) box(x+s*7,y-k*(35-a),0,2,0,a+1,a%5?p.wall:p.edge);
            }
        }
        for(int k=-1;k<9;++k) box(0,72-9*k,30,3,5,4,k%2?p.edge:bone);
        beam(-14,-85,19,14,-85,19,bone,2);
    }
}

void Plan::shore() {
    if(i==12) {
        // A broken corona, hanging in a vertical plane. Overlapping rings
        // thicken to an ember on the east, fracture to the west.
        for(int x=-52;x<=52;++x) for(int z=-52;z<=52;++z) {
            const int d=x*x+z*z;
            if(d>sq(52)) continue;
            const int v=-110+int((x+50)/18),h=47+z;
            if(h<0)continue;
            if(d<sq(42)) {
                dot(x,v,h,d>sq(40)?p.banner:0x382b4b);
                if(grain(x,z)%57==0) dot(x,v+1,h,brass);
            } else if(x>0 || (x+z+100)%13>2) {
                box(x,v,h,0,d<sq(47)?2:0,1,d<sq(45)?wax:d<sq(47)?p.inlay:p.rock);
            }
        }
        for(int s:{-1,1}) {
            for(int k=0;k<7;++k) {
                const int x=s*(42+k*6),y=12*k-64,h=17+int(grain(x,y)%25);
                const int r=4+k%4;
                for(int a=0;a<r*2;++a)
                    disk(x,y,h+a,r-abs(a-r)/2,1,a==r?p.inlay:p.rock,0,BlockRock);
                beam(x,y,h+3,x+5*s,y+5,0,iron);
                light(x,y,h+2*r);
            }
            // Wrecked terraces run against the grain of the old sea.
            for(int k=0;k<33;++k) {
                const double a=k*.09;
                int x=s*(22+int(18*std::sin(a))),y=46+int(27*std::cos(a));
                box(x,y,k-1,3,2,1,k%7?p.wall:p.inlay);
            }
        }
    } else {
        for(int s:{-1,1}) {
            for(int k=-3;k<=3;++k) {
                arch(s*36,23*k,0,11,18,true);
                box(s*36,23*k,31,4,12,2,p.wall);
                for(int side:{-1,1}) box(s*36+side*4,23*k,33,0,12,3,p.edge);
            }
            for(int k=0;k<4;++k) {
                const int x=s*(16+8*k);
                post(x,28,6,32,iron);
                box(x,28,5,1,1,2,oak);
                box(x,28,7,1,1,1,brass);
                box(x,28,8,1,1,1,timber);
            }
            box(s*29,28,31,15,1,2,timber);
            // Mineral lines on the empty banks.
            for(int y=16;y<=42;++y)
                for(int j=0;j<4;++j) dot(s*(46-j),y,-4-j,j%2?p.inlay:p.edge);
            tower(s*76,-66,11,27,false);
        }
        disk(0,-48,-1,26,1,p.rock,3);
        disk(0,-48,-1,21,1,glaze(p.ground,p.inlay),1);
        for(int k=-23;k<=23;++k) for(int s:{-1,1}) {
            if(k%3)dot(k,-48+s*k,-1,glaze(p.ground,brass),BlockRoad);
            dot(k,-48,-1,glaze(p.ground,p.edge),BlockRoad);
        }
    }
}

void Plan::landmarks() {
    if(i<=3) sanctum();
    else if(i<=7) march();
    else if(i<=11) vault();
    else shore();
    if(i==6 || i==13) {
        // A blind frontage. Slip behind the second wall, turn under a
        // shallow lintel and follow the brass studs to the hidden chamber.
        const int y=i==6?-32:32;
        for(int j=-1;j<=1;j+=2) {
            box(60+11*j,y,0,1,12,13,p.wall);
            box(60,y+12*j,0,12,1,13,p.wall);
        }
        box(60,y,13,12,12,2,p.rock);
        box(49,y+6,0,2,2,6,0,BlockAir);
        box(45,y+6,0,0,6,8,p.wall);
        for(int x=47;x<=57;x+=2) dot(x,y+6,-1,brass,BlockRoad);
        light(53,y+6,4,true);
    }
}
