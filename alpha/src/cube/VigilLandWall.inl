// The castle follows three interlocked precincts. Its foundations run
// continuously between drums. Wall heads on the public side carry a
// walk, while arrow loops, drainage and tiered corbels face the drop.
void Plan::curtain() {
    const RGB mortar=glaze(p.rock,0x594e4c),ashlar=glaze(p.wall,p.edge),roof=0x454552;
    auto wall=[&](int x,int y,int h,int tx,int ty,int end,int depth,bool teeth=true) {
        int dx=tx-x,dy=ty-y,count=max(abs(dx),abs(dy));
        if(!count||!contains((tx+x)/2,(ty+y)/2,count/2+depth+8))return;
        const int sx=abs(dx)<abs(dy),sy=1-sx;
        for(int n=0;n<=count;++n) {
            int u=x+dx*n/count,v=y+dy*n/count,top=h+(end-h)*n/count;
            int bay=(n+7)/18;
            int rhythm=(n+7)%18;
            // Storm damage at two weak joints. Keep the walk and gate
            // receivers level underneath the ruined parapet.
            auto scar=grain(x+bay,y);
            if(teeth&&n>6&&n<count-6&&scar%5==0)
                top-=max(0,5-abs(rhythm-10));
            for(int k=-depth;k<=depth;++k) {
                int a=u+k*sx,b=v+k*sy;
                if(!contains(a,b))continue;
                int base=min(level(a,b),top-5);
                bool facing=abs(k)==depth;
                post(a,b,base,top,facing?p.wall:mortar);
                if(facing) {
                    for(int t=top-4;t>base;t-=13) {
                        post(a,b,t,t+1,ashlar);
                        if(rhythm==6||rhythm==7||rhythm==13) {
                            post(a,b,max(base,t-8),t-3,iron);
                            dot(a,b,max(base,t-8),grain(n,t)%3?mortar:p.inlay);
                        }
                    }
                    // Breteches project from selected bays. The gaps
                    // between their corbels reveal the undercroft below.
                    if(scar%4==1&&rhythm>=4&&rhythm<14&&n<count-3&&n>2) {
                        int sign=k>0?1:-1;
                        int h=top-9;
                        for(int d=1;d<=4;++d) {
                            int u1=a+sx*d*sign,v1=b+sy*d*sign;
                            if(rhythm%3==1)post(u1,v1,h-5+d,h,mortar);
                            post(u1,v1,h,h+1,oak);
                            if(d==4||rhythm==4||rhythm==13) {
                                if(rhythm%3)post(u1,v1,h+2,h+4,mortar);
                                else post(u1,v1,h+2,h+5,timber);
                            }
                            post(u1,v1,h+9-d,h+10-d,roof);
                        }
                    }
                    const int span=rhythm<3?2:0;
                    if(span) {
                        int sign=k>0?1:-1;
                        for(int d=1;d<=span;++d) {
                            int pX=a+d*sx*sign,pY=b+d*sy*sign;
                            post(pX,pY,min(base,level(pX,pY)),top-d*3,glaze(p.wall,mortar));
                            dot(pX,pY,top+1-d*3,ashlar);
                        }
                    }
                }
                if(!facing&&abs(k)<depth-1)continue;
                int m=teeth?int(n%7<=3)*2:0;
                post(a,b,top+1,top+1+m,m?p.wall:ashlar);
                dot(a,b,top+2+m,ashlar);
            }
        }
    };
    // Western enclosure and switchback behind the cemetery of pilgrims.
    wall(-287,164,26,-307,219,23,3);
    wall(-307,219,23,-245,293,56,3);
    wall(-245,293,56,-184,342,71,4);
    wall(-184,342,71,-105,314,54,4);
    wall(-105,314,54,-21,314,35,4);
    wall(-21,314,35,26,253,24,4);
    wall(-287,164,26,-252,117,32,4);
    wall(-252,117,32,-196,101,37,4);
    wall(-196,101,37,-146,117,36,4);
    wall(-146,117,36,-122,119,33,4);
    wall(-125,120,26,-70,120,26,6);
    wall(-70,120,26,-61,106,34,5);
    wall(-196,101,37,-220,56,34,4);
    wall(-220,56,34,-134,27,46,3);
    wall(-134,27,46,-78,33,31,4);
    // Inner ward. Vertical returns make visible two separate ways
    // through the castle instead of a single exposed skyline.
    wall(-245,293,44,-249,236,33,4);
    wall(-249,236,33,-184,223,42,4);
    wall(-184,223,42,-144,197,43,3);
    wall(-119,268,41,-144,197,43,3);
    wall(-144,197,43,-126,168,36,4);
    wall(-113,260,37,-59,261,29,3);
    wall(-59,261,29,-45,216,23,2);
    wall(-41,216,21,15,168,34,3);
    wall(15,168,34,130,118,35,4);
    wall(15,168,34,29,137,27,4);
    wall(29,137,27,15,108,24,3);
    wall(130,118,35,148,70,42,4);
    wall(148,70,42,106,-43,55,5);
    wall(-61,106,32,-95,61,31,4);
    wall(-95,61,31,-78,33,31,4);
    wall(-78,33,31,-42,-13,39,4);
    wall(42,-13,39,106,-43,55,4);
    wall(106,-43,55,94,-153,61,4);
    wall(94,-153,61,61,-209,49,4);
    wall(61,-209,49,74,-305,27,4);
    wall(74,-305,27,74,-337,22,4);
    wall(145,-306,35,141,-243,52,5);
    wall(141,-243,52,203,-218,63,4);
    wall(203,-218,63,252,-155,71,4);
    wall(252,-155,71,232,-63,65,5);
    wall(232,-63,65,201,-11,47,4);
    wall(201,-11,47,148,70,42,4);
    // Close the masonry directly below the winding wall walk. The
    // visible rim follows the union of floors, never their centre lines.
    for(int v=north-1;v<=north+256;++v)for(int u=west-1;u<=west+256;++u) {
        Trace t=map.read(u,v);
        if(t.edge>0||t.edge< -1||v< -337)continue;
        if(t.kind!=Wall&&t.kind!=Risers&&t.kind!=Roof&&t.kind!=Stone)continue;
        if(abs(u)<43&&v<=0)continue;
        int h=t.h-site.z;
        for(int k:{0,1,2,3}) {
            int dx=(k==0)-(k==1),dy=(k==2)-(k==3);
            int a=u+dx,b=v+dy;
            if(!contains(a,b)||alley(i,a,b))continue;
            int low=level(a,b);
            if(low>h-3)continue;
            int m=(u+v+768)%9;
            post(a,b,low,h-1,glaze(p.wall,mortar,2));
            for(int z=h-5;z>low;z-=9)dot(a,b,z,m==4?iron:ashlar);
            if(t.kind==Roof) {
                dot(a,b,h-1,roof);
                continue;
            }
            int top=t.kind==Risers?0:(m<4?2:0);
            post(a,b,h,h+top,p.wall);
            dot(a,b,h+top,ashlar);
        }
    }
    // Timber floors bridge the dark kennel and its door recesses.
    for(int n=0;n<4;++n) {
        int y=182+11*n;
        beam(-301,y,26,-271,y,26,oak,1);
        for(int s:{-1,1}) {
            int x=-286+s*14;
            post(x,y,8,26,timber);
            beam(x,y,18,x-s*6,y,26,oak);
            if(n!=2)beam(x,y,11,x,y+11,11,iron);
        }
        for(int k=-4;k<=5;++k)beam(-301,y+k,27,-273,y+k,27,(n+k)%3?timber:oak);
    }
    for(int y:{183,205})cages(-276,y,14,2,false);
    // Open kennel vents and timber shutters in three different states.
    for(int k=0;k<3;++k) {
        int y=175+12*k;
        for(int t=-4;t<=4;++t) {
            int h=22-abs(t)/2;
            int x=-281;
            post(x,y+t,9,h,abs(t)==4?oak:iron);
            if(k==0||t<=-1)post(x+1,y+t,9,h-t*t/6,(t%2)?timber:oak);
            dot(x+1,y+t,h+1,ashlar);
            if(t%4==0)post(x+2,y+t,10,h,timber);
        }
        beam(-279,y-4,11,-279,y+4,17,oak);
        post(-278,y-4,11,15,iron);
        light(-278,y-4,16);
    }
    for(int x=-244;x<=-171;x+=17) {
        pillar(x,222,7,29,2);
        beam(x,222,28,x+8,222,36,mortar,1);
        beam(x+17,222,28,x+8,222,36,mortar,1);
    }
    // Tall arched doors at the starting prison. Looking over the
    // parapet, the more distant sloping roofs echo the closer descent.
    for(int s:{-1,1}) {
        int x=-212+11*s;
        pillar(x,310,47,34,3);
        wall(x,310,77,x,334,79,3,false);
        for(int y=275;y<=295;y+=10) {
            int u=-205+s*(12+(y-275)/5);
            if(!alley(i,u,y))grave(u,y,5+s,s);
        }
    }
    arch(-212,310,53,11,16);
    for(int x=-224;x<=-200;++x) {
        int h=85-abs(x+212)/2;
        post(x,334,41,h,mortar);
        for(int y=310;y<=334;++y)post(x,y,h,h+2,roof);
    }
    // Linked ridge tiles. Broken edges expose rafters and the
    // occupied lower stair below the slates.
    for(int n=0;n<4;++n) {
        int x=12+n*28,y=244-9*n;
        if(!contains(x,y,45))continue;
        int top=23+n*3+(n==1?5:0);
        for(int u=-15;u<=15;++u)for(int v=-14;v<=15;++v) {
            int h=top-abs(v)*2/3;
            if(n==2&&abs(u-4)+abs(v-4)<=4) {
                if(u%4==0)post(x+u,y+v,h-3,h-2,oak);
                continue;
            }
            if(n!=2&&u>=-8&&u<=-2&&v>3&&v<13) {
                int crown=top+1-abs(u+5);
                if(v==12)post(x+u,y+v,h-3,crown,abs(u+5)<2?iron:timber);
                post(x+u,y+v,crown,crown+1,roof);
            }
            int a=x+u,b=y+v;
            if(alley(i,a,b))continue;
            if(abs(u)==15||abs(v)==14) {
                post(a,b,min(level(a,b),h-3),h-2,abs(u+v)%9?mortar:p.wall);
                if((u+v+60)%6==2)post(a,b,h-9,h-5,iron);
            }
            post(a,b,h-2,h-1,v%3?roof:glaze(roof,ash));
            if(!v)dot(a,b,h,p.edge);
        }
        box(x+8,y+5,top-5,1,2,11,mortar);
        box(x+8,y+5,top+6,2,3,1,p.wall);
    }
    // Storehouse above the winged knight's fountain. Shafts of light
    // enter through worn slats in an otherwise continuous lower vault.
    for(int x=26;x<=108;++x) {
        for(int s:{-1,1}) {
            int y=95+s*16;
            post(x,y,min(0,level(x,y)),30,x%10?mortar:p.wall);
            if(x%11==0)post(x,y-s,10,24,p.wall);
            if(x%11==3)post(x,y,13,18,iron);
            if(x%17==3)post(x,y-s,16,17,glaze(brass,iron));
        }
        if(x%13!=7)for(int y=80;y<=110;++y)post(x,y,26,29,x%5?roof:oak);
        if(x%12==3)beam(x,80,24,x,110,24,timber,1);
    }
    for(int y:{83,106})for(int j=0;j<4;++j) {
        int x=33+17*j;
        box(x,y,5,3,1,3,timber);
        box(x,y,8,3,1,1,oak);
        post(x+2,y,8,12,iron);
        if(!(j%2))light(x+2,y,13);
    }
    for(int s:{-1,1}) {
        int x=-18+s*29;
        for(int y:{62,83,104}) {
            pillar(x,y,-2,22,2);
            beam(x,y,14,x,y+9,22,p.wall,1);
            if(y<100)beam(x,y+21,14,x,y+9,22,p.wall,1);
        }
        for(int y=19;y<=49;++y) {
            int u=-16+s*10;
            if(y%6==0)post(u,y,-3,11,glaze(mortar,p.wall));
        }
    }
}

// Dark nave from threshold to the paired doors. Tie the crossing ribs
// into a continuous barrel vault. The ribs do not stop in open air, and
// there are no detached roof corners to intersect a rotating camera.
void Plan::tundraHall() {
    const RGB ashlar=glaze(p.wall,0x747c90,2),blue=0x63718b;
    const RGB shadow=glaze(p.rock,0x212633,2),trim=glaze(p.edge,0x788797,2);
    if(contains(0,-49,96)) {
        for(int y=-89;y<=-8;++y) {
            const int k=abs(y+48);
            int half=36-max(0,k-18)*2/3;
            int bay=(y+90)%14;
            bool column=bay<=2;
            int flute=min(3,abs(bay-8));
            for(int s:{-1,1}) {
                int u=half*s;
                for(int j=0;j<6;++j) {
                    int x=u+s*j;
                    post(x,y,min(-1,level(x,y)),40,j==0?ashlar:shadow);
                    post(x,y,40,44,ashlar);
                    dot(x,y,45,trim);
                }
                post(u,y,0,2,shadow);
                dot(u,y,3,trim);
                post(u,y,17,18,shadow);
                post(u,y,25,26,trim);
                if(column) {
                    post(u-s,y,-1,29,p.wall);
                    post(u-2*s,y,-1,30,shadow);
                    for(int z:{2,12,23,26}) {
                        post(u-2*s,y,z,z+1,trim);
                        dot(u-3*s,y,z,ashlar);
                    }
                } else if(bay>=5&&bay<=11) {
                    post(u,y,5,16-flute,shadow);
                    post(u,y,21,31-flute,0x313746);
                    if(bay%2==0)post(u,y,22,30-flute,blue);
                    dot(u,y,32-flute,trim);
                    dot(u,y,17-flute,ashlar);
                }
                if(bay==8) {
                    int x=u-2*s;
                    post(x,y,0,6,iron);
                    box(x,y,5,1,1,2,brass);
                    dot(x,y,7,candle);light(x,y,8);
                    // Ice banks and curved traces of an earlier charge.
                    for(int t=0;t<8;++t) {
                        int a=x+s*(t%3),b=y+t-4;
                        if(sq(a)+sq(b+48)<=sq(32))continue;
                        post(a,b,0,1+int(grain(a,b)%4),t%2?blue:0x93adb9,BlockRock);
                    }
                }
            }
            for(int x=-half;x<=half;++x) {
                int a=abs(x);
                int ceiling=47-(a*a*18)/(half*half);
                int top=54-a/4;
                post(x,y,ceiling,top,shadow);
                post(x,y,ceiling,ceiling+1,(x%5==0)?p.wall:ashlar);
                if(column) {
                    post(x,y,ceiling-3,ceiling,ashlar);
                    dot(x,y,ceiling-4,x%7?trim:shadow);
                }
                if(a<=2||a==half-1)post(x,y,ceiling-3,ceiling+1,ashlar);
                if(a==0&&bay==1)box(0,y,ceiling-5,2,2,3,glaze(ashlar,brass));
            }
        }
        // Near threshold. The first sightline leads to the actual end
        // door. An empty dark opening behind the visitor admits Tundra Maw.
        for(int x=-32;x<=32;++x) {
            int a=abs(x),h=50-a/4;
            int low=a<=12?24-a/2:0;
            for(int j=0;j<5;++j)post(x,-12+j,low,h,abs(x)%6?ashlar:shadow);
            if(low>0)post(x,-7,low,low+2,trim);
            if(a==12)post(x,-7,0,43,p.wall);
            if(a<=4)post(x,-7,33,41-abs(x),a%2?brass:p.rock);
        }
        for(int s:{-1,1}) {
            int x=23*s;
            pillar(x,-6,0,42,3);post(x,-6,42,48,p.wall);
            beam(x,-6,42,0,-6,54,ashlar,1);
            arch(23*s,-8,1,6,15);
            disk(43*s,-14,-20,12,20,shadow,3);
            disk(46*s,-74,-36,13,36,shadow,3);
            tower(43*s,-14,11,57,true);
            tower(46*s,-74,12,70,true);
            for(int t=0;t<5;++t) {
                int y=-19-t*14;
                int width=t%2?57:52;
                int foot=min(-4,level(s*width,y));
                pillar(s*width,y,foot,43-foot,2);
                beam(s*width,y,31,s*37,y,46,ashlar,2);
                beam(s*width,y,39,s*37,y,49,trim,1);
            }
        }
        // Dedicated hollow slot. The two leaves/gate occupy y=-84.
        // The cap is built above full travel, never through the mesh.
        const int doorY=tundraDoor().y;
        for(int x=-32;x<=32;++x) {
            int a=abs(x);
            for(int j=-5;j<=4;++j) {
                int y=doorY+j,roof=52-a/6;
                int base=a>6?min(0,level(x,y)):abs(j)<=2?48:22;
                post(x,y,base,roof,abs(j)==3?shadow:ashlar);
                if(a<=6&&abs(j)>=3)post(x,y,22,23,trim);
                if(a==7||a==10)post(x,y,0,roof-2,a==7?iron:trim);
                if(a==8&&abs(j)<=2)post(x,y,0,45,brass);
            }
            if(a<12) {
                post(x,-79,35-a,36-a,trim);
                post(x,-78,37-a,38-a,ashlar);
            }
            if(a<4)post(x,-79,25,32-a,a==0?brass:shadow);
        }
        for(int s:{-1,1}) {
            for(int x:{8,12})pillar(s*x,-80,0,32,x==8?1:2);
            pillar(19*s,-79,0,38,3);
            post(11*s,-76,0,6,iron);
            box(11*s,-76,6,1,1,1,brass);
            dot(11*s,-76,7,candle);light(11*s,-76,8);
            for(int k=0;k<4;++k) {
                int x=s*(13+3*k);
                post(x,-90,0,31,p.wall);post(x,-90,32,35,trim);
            }
        }
    }
    if(!contains(0,-156,210))return;
    // Beyond the door the bridge has fallen away. The broken lip
    // projects above the valley instead of into another castle facade.
    for(int y=-119;y<=-88;++y)for(int x=-15;x<=15;++x) {
        int a=abs(x);
        int limit=114+int(grain(x/3,y/6)%4);
        if(-y>limit||a>13+int(y%5==0))continue;
        int z=level(x,y);
        post(x,y,min(z-1,-40),-1,a<10?ashlar:shadow);
        if(a>=12&&y> -112) {
            post(x,y,0,(y%5==0)?3:1,p.wall);
            dot(x,y,(y%5==0)?4:2,trim);
        } else if(a>8&&y<=-111&&grain(x,y)%4==0)dot(x,y,0,ashlar);
    }
    // The old flood piers vanish into a ravine. A cluster of
    // steep-roofed houses climbs the far bank. The nearest terrace is
    // well below the banner, so it first appears over the broken lip.
    auto hamlet=[&](int x,int y,int grade,int w,int ridgeTop,bool bell) {
        if(!contains(x,y,w+11))return;
        RGB plaster=glaze(p.wall,0x937a62),tiles=bell?0x343747:0x51463f;
        for(int u=-w-3;u<=w+3;++u)for(int v=-10;v<=10;++v) {
            int a=x+u,b=y+v,low=level(a,b);
            if(low>grade||alley(i,a,b))continue;
            int apron=max(0,max(abs(u)-w,abs(v)-7));
            int lip=grade-apron*4-int(grain(a/4,b/3)%3);
            if(low<=lip)post(a,b,low,lip,glaze(shadow,ashlar,2),BlockRock);
            if(apron)continue;
            int top=ridgeTop-abs(u)*4/3-(bell?abs(v)/2:0);
            if(abs(v)==6||abs(u)==w-1) {
                post(a,b,lip,top-1,(u%5&&v%5)?plaster:timber);
                post(a,b,grade+5,grade+5,timber);
                if(v==6&&abs(u)%4==1)post(a,b,grade+6,grade+8,iron);
            }
            post(a,b,top-1,top,tiles);
            if(!u)dot(a,b,top+1,slate);
        }
        int u=x+w/2;
        box(u,y-2,ridgeTop-w,1,1,w+2,bell?ashlar:shadow);
        box(u,y-2,ridgeTop+2,1,1,1,trim);
        if(!bell)return;
        for(int s:{-1,1})for(int d:{-1,1})
            box(x+s*3,y+d*3,ridgeTop-7,1,1,17,ashlar);
        box(x,y,ridgeTop+9,5,5,2,trim);
        post(x,y,ridgeTop+4,ridgeTop+9,iron);
        box(x,y,ridgeTop+4,1,1,2,glaze(timber,brass));
        for(int k=0;k<18;++k)box(x,y,ridgeTop+11+k,5-k/3,5-k/3,1,tiles);
        post(x,y,ridgeTop+29,ridgeTop+32,iron);
    };
    hamlet(-29,-153,-36,7,-16,false);
    hamlet(-14,-160,-42,6,-23,false);
    hamlet(13,-155,-38,6,-19,false);
    hamlet(25,-168,-31,5,-12,false);
    hamlet(-6,-187,-33,7,-12,false);
    hamlet(-24,-197,-26,8,-7,true);
    hamlet(11,-201,-28,7,-7,false);
    hamlet(24,-193,-22,6,1,false);
    hamlet(1,-218,-26,6,-1,false);
    for(int s:{-1,1}) {
        int h=s<0?-24:-17;
        disk(s*10,-141,-82,5,82+h,shadow);
        disk(s*10,-141,h,6,2,ashlar);
        beam(s*10,-141,h,s*9,-148,h+5,shadow,2);
    }
    // Stepped houses read as the settlement below. Projecting turns
    // and clustered roof pitches continue behind the ruined abutment.
    for(int j=0;j<18;++j) {
        int x=-61+int(grain(j,6)%112),y=-145-int(grain(j,2)%76);
        if(!contains(x,y,23))continue;
        int z=level(x,y);
        if(z> -45)continue;
        int w=4+j%4,h=8+int(grain(j,11)%9);
        for(int u=-w;u<=w;++u)for(int v=-6;v<=6;++v) {
            int a=x+u,b=y+v;
            if(abs(v)==6||abs(u)==w) {
                post(a,b,min(z-1,level(a,b)),z+h+1,abs(u)%4?glaze(p.wall,oak):timber);
                if(abs(v)==6&&u%3==0)post(a,b,z+h-4,z+h-2,iron);
            }
            post(a,b,z+h-1+w-abs(u),z+h+w-abs(u),j%3?0x51443d:0x4c4956);
        }
    }
}
