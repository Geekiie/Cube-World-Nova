// Sightlines are measured at ordinary traveler height. The foreground objects
// sit outside the service line. The low friezes, backed galleries and partial
// walls remain visible below the boss bar even with the camera pitched down.
void Plan::lamp(int x,int y,int h,bool cold) {
    post(x,y,-1,0,p.rock);
    post(x,y,1,h,iron);
    dot(x,y,1,brass);
    dot(x,y,h-1,p.edge);
    dot(x,y,h,cold?0x85dbd8:candle);
    light(x,y,h+1,cold);
}

void Plan::pennants(int x,int y,int x2,int y2,int h) {
    const int width=max(abs(x2-x),abs(y2-y));
    if(width<1)return;
    post(x,y,-1,h,oak);
    post(x2,y2,-1,h,timber);
    for(int k=0;k<=width;++k) {
        const int u=x+(x2-x)*k/width,v=y+(y2-y)*k/width;
        const int top=h-12*k*(width-k)/(width*width);
        dot(u,v,top,brass);
        if(k%5==0)continue;
        const int hem=top-1-(k%5>=2&&k%5<=3?2:1);
        post(u,v,hem,top-1,(k/5)%3==1?bone:(k/5)%3==2?p.banner:ruby);
    }
}

void Plan::reliquary(int x,int y,int h,bool tended) {
    box(x,y,0,2,1,1,p.rock);
    box(x,y,1,1,0,h-1,p.wall);
    post(x,y+1,1,h-1,p.edge);
    dot(x,y,h,p.edge);
    beam(x-1,y+1,h-2,x+1,y+1,h-2,brass);
    if(!tended)return;
    for(int s:{-1,1}) {
        const int u=x+2*s;
        post(u,y+1,1,2,0x48633b,BlockLeaves);
        dot(u,y+1,3,s>0?ruby:wax,BlockLeaves);
        dot(u-s,y+2,0,0x718243,BlockLeaves);
        dot(u,y+2,0,0xa56e40,BlockLeaves);
    }
}

void Plan::stalls() {
    // Three small counters meet the back edge of the fire's causeway.
    // Each has a different silhouette. Clear space around all three actors
    // and the long side approaches lets a party shop together.
    for(int n=-1;n<=1;++n) {
        const int x=5*n;
        const RGB fabric=n==1?0xa04b49:n==0?0x376b6f:0x615389;
        for(int side:{-1,1}) {
            post(x+2*side,52,0,8,timber);
            post(x+2*side,48,0,9,oak);
            beam(x+2*side,52,6,x+2*side,54,8,timber);
            beam(x+2*side,48,5,x+2*side,52,8,oak);
        }
        for(int a=-2;a<=2;++a) {
            for(int y=47;y<=55;++y)
                dot(x+a,y,10-(y-47)/3,a==0||a==-2?bone:fabric);
            post(x+a,55,7+(a%2==0),8,a%2?fabric:bone);
            post(x+a,48,0,4,a==0?oak:timber);
            dot(x+a,49,2,brass);
            dot(x+a,51,1,oak);
            dot(x+a,52,0,timber);
            dot(x+a,52,1,oak);
        }
        beam(x-2,50,5,x+2,50,5,iron);
        if(n==1) {
            // Dipping rack, drying wicks, wax cauldron and sealed pots.
            for(int j=-1;j<=1;++j) {
                post(x+j,51,5,7,brass);
                post(x+j,51,4-abs(j),5,wax);
                dot(x+j,52,2,j==1?brass:ruby);
            }
            disk(x,49,1,1,2,iron);
            dot(x,49,3,candle);
        } else if(n==0) {
            // Paired swords on angled pegs and an anvil under the bench.
            for(int s:{-1,1}) {
                beam(x+s,50,3,x-s,50,6,0xb7b9c1);
                beam(x+s-1,50,3,x+s+1,50,3,brass);
                dot(x+s,50,2,oak);
            }
            post(x,52,2,3,iron);
            beam(x-1,52,3,x+1,52,3,ash);
        } else {
            // A quilted gambeson hangs by a bronze helm and boot pair.
            box(x,50,3,1,0,3,fabric);
            post(x,51,3,5,brass);
            dot(x,51,6,p.edge);
            post(x+1,52,2,3,brass);
            dot(x+1,52,2,iron);
            dot(x-1,52,2,timber);
            dot(x,52,2,timber);
        }
        light(x,53,6);
    }
    for(int s:{-1,1}) {
        lamp(s*8,50,5);
        box(s*7,46,0,1,1,3,timber);
        beam(s*6,47,1,s*8,47,1,brass);
        box(s*7,46,3,1,1,1,oak);
        for(int j=0;j<4;++j) {
            post(s*(11+j),46,0,1+j%3,wax);
            dot(s*(11+j),46,2+j%3,candle);
        }
    }
}

void Plan::approach() {
    switch(i) {
    case 0: {
        // The funeral procession forks at the living roots, always after
        // the first encounter. The western side has a cut through the tombs.
        for(int s:{-1,1}) {
            tree(s*14,36,12,true);
            for(int j=0;j<3;++j) {
                reliquary(s*(9+3*j),44-j*9,5-j,true);
                beam(s*(13+j),36,4,s*(8+2*j),31+4*j,0,timber);
            }
            box(s*14,12,0,2,1,3,p.wall);
            lamp(s*10,13,4);
            for(int y=17;y<45;y+=2) {
                const int x=s*(8+int(grain(y,s)%4));
                dot(x,y,0,0x516136,BlockLeaves);
                if(y%3==0)dot(x,y,1,s<0?0xb94357:wax,BlockLeaves);
            }
        }
        for(int x=-5;x<=5;++x)post(x,12,0,2+int(grain(x,12)%3),p.wall);
        reliquary(-2,13,6,true);
        reliquary(3,11,4,false);
        beam(-3,13,2,5,10,0,timber);
        break;
    }
    case 1:
        // A public taper-making station below the high copper lantern.
        for(int s:{-1,1}) {
            beam(s*9,27,0,s*9,39,0,p.edge);
            post(s*9,27,0,10,oak);
            post(s*9,39,0,10,oak);
            beam(s*9,27,9,s*9,39,9,brass);
            for(int k=28;k<=38;k+=2) {
                post(s*9,k,6,8,iron);
                post(s*9,k,4+k%3,6,wax);
                post(s*10,k,1,1+k%4,wax);
            }
            lamp(s*11,28,5);
        }
        disk(0,28,0,4,2,iron);
        disk(0,28,2,4,1,brass);
        disk(0,28,2,3,1,wax);
        beam(-5,24,4,2,29,2,timber);
        break;
    case 2:
        for(int n=0;n<3;++n) {
            const int x=n==0?-3:n==1?1:6, y=n==0?35:n==1?29:28;
            const int h=5-n;
            disk(x,y,0,5,h,p.rock);
            disk(x,y,h-1,5,1,brass,2);
            beam(x-2,y,h,x+2,y,h,p.edge);
            beam(x,y-2,h,x,y+2,h,p.edge);
            for(int k=0;k<4;++k)dot(x-2+k,y+4,h-1,iron);
        }
        arch(-10,12,0,7,10,false,true);
        box(7,12,0,7,1,6,p.wall);
        box(7,12,6,7,1,1,brass);
        for(int x=1;x<15;x+=4)lamp(x,14,4);
        break;
    case 3:
        // Court and wall walk share the same reveal. The treads rise on
        // the exposed side of a bastion pierced by a dogleg below.
        tower(-4,28,9,17,false);
        box(9,11,0,11,1,10,p.wall);
        box(9,11,10,11,2,1,p.edge);
        for(int x=-2;x<=20;x+=4)box(x,11,11,1,1,2,p.rock);
        for(int k=0;k<11;++k)box(15,24-k,0,2,0,k+1,k%3?p.wall:p.edge);
        for(int k=0;k<11;++k)box(15-k,8,0,0,1,11-k,k%3?p.wall:p.edge);
        standard(-2,12,16,1);
        lamp(-5,10,5);
        break;
    case 4:
        // The loom fell through its own stall. The warp still spans the road.
        for(int s:{-1,1}) {
            post(3+s*7,30,0,11,timber);
            beam(3+s*7,30,7,3+s*10,33,0,oak);
            post(3+s*7,26,0,4,oak);
        }
        beam(-4,30,10,10,30,9,oak);
        for(int k=-3;k<=9;++k) {
            int low=2+int(grain(k,3)%4);
            post(k,30,low,k==-3?10:9,k%3?ruby:bone);
            beam(k,30,low,k,26,4,k%3?ruby:bone);
        }
        box(3,26,0,7,0,4,timber);
        box(-4,13,0,5,1,3,oak);
        for(int n=-8;n<=0;++n)dot(n,14,3,n%2?ruby:brass);
        pennants(-13,35,14,34,14);
        break;
    case 5:
        // A beached skiff is wedged against the floodgates.
        boat(-3,22,false);
        post(-4,22,3,13,timber);
        beam(-7,22,11,1,22,10,oak);
        for(int n=-6;n<=0;++n)post(n,22,6+abs(n+3),10,p.banner);
        for(int s:{-1,1}) {
            lamp(s*8,36,4);
            lamp(s*9,17,5);
            for(int n=0;n<7;++n) {
                const int x=s*(12+n),y=14-n;
                post(x,y,-1,1+n%4,timber);
                dot(x,y,1+n%4,oak);
            }
        }
        break;
    case 6:
        crypt();
        break;
    case 7:
        arch(-7,23,0,8,13);
        for(int x=1;x<=16;++x) {
            const int h=7+int(grain(x/2,18)%6);
            post(x,23,0,h,p.wall);
            post(x,24,0,h-2,0x739fca);
            dot(x,24,h-1,p.edge);
        }
        for(int x=-14;x<=1;++x)post(x,23,13+abs(x+7)%4,20,0x96bfd9);
        for(int z=0;z<8;++z)disk(-1,13,z,4-z/2,1,z%2?p.edge:0x97c4de);
        lamp(-8,29,5,true);
        break;
    case 8:
        for(int x=-10;x<=2;++x) {
            post(x,24,0,3,p.rock);
            if(x%2==0)post(x,24,4,15,iron);
            post(x,24,15,16,p.edge);
        }
        box(-4,24,16,7,3,1,p.wall);
        box(6,12,0,6,1,3,p.rock);
        for(int x=0;x<13;x+=2)post(x,12,3,9,iron);
        beam(0,12,8,12,12,8,brass);
        for(int s:{-1,1})lamp(s*7,17,5);
        break;
    case 9:
        for(int s:{-1,1}) {
            box(s*8,30,0,1,1,13,p.rock);
            box(s*8,30,11,1,1,2,brass);
            beam(s*8,30,12,s*14,19,0,iron);
            lamp(s*6,35,4);
            for(int n=0;n<9;++n) {
                int x=s*(12+n),y=11+n/2;
                post(x,y,0,1+int(grain(n,s)%4),p.rock,BlockRock);
            }
        }
        box(0,30,13,10,1,2,iron);
        post(-2,30,8,13,brass);
        for(int z=0;z<9;++z)disk(-2,30,z,3+z/4,1,z%3==0?iron:p.wall);
        disk(-2,30,8,4,1,0xfb9439);
        light(-2,30,9);
        break;
    case 10:
        // The choir screen is open on two sides. Its broken center lantern
        // and loose folios offer a path between the first rows of pews.
        for(int s:{-1,1}) {
            arch(s*9,26,0,5,10);
            pillar(s*4,26,0,18,1);
            light(s*5,28,6);
        }
        box(0,26,0,3,1,4,p.wall);
        for(int x=-3;x<=3;++x)post(x,26,4,16-abs(x),x%2?brass:p.banner);
        for(int j=0;j<5;++j)dot(-3+j,29+j,0,j%2?bone:wax);
        break;
    case 11:
        disk(1,24,0,9,2,timber,2);
        for(int k=0;k<3;++k) {
            const int x=k*5-4,y=k==1?27:22;
            for(int h=-4;h<=4;++h)disk(x,y,4+h,max(1,3-abs(h)/2),1,k==0?p.edge:bone);
            for(int h=0;h<6;++h)dot(x+(h%2),y+3,h+1,p.wall);
        }
        pennants(-18,36,19,36,14);
        break;
    case 12:
        // An avenue built from the last hearing's overturned benches.
        // The central break leaves the ending's view of the sky unobscured.
        for(int s:{-1,1}) {
            for(int j=0;j<6;++j) {
                const int x=s*(16-j*2),y=39-5*j;
                reliquary(x,y,5+j%2,false);
                if(j%2==0)lamp(x+s*3,y+1,6);
            }
        }
        beam(-9,10,3,2,13,0,p.wall,1);
        break;
    case 13:
        for(int s:{-1,1}) {
            for(int j=0;j<5;++j) {
                int y=14+7*j;
                post(s*9,y,0,2,iron);
                dot(s*9,y,3,brass);
                if(j!=4)beam(s*9,y,2,s*9,y+7,2,timber);
            }
            light(s*9,14,4,true);
        }
        break;
    }
}

void Plan::crypt() {
    // Dark naves end in paired tiers of boat-shaped niches. Fold the west
    // and north walls round the stair openings to keep the horizon outside.
    for(int side:{-1,1})for(int k=-91;k<=91;++k) {
        const int h=abs(k)>45?16+max(0,(65-abs(k))/2):33-k*k/237;
        const bool north=side>0 && abs(k)<=6,west=side<0 && abs(k)<=6;
        post(k,side*91,north?9:0,h,p.rock);
        post(side*91,k,west?9:0,18,p.rock);
        if(k%5==0) {
            post(k,side*90,north?9:0,h,p.wall);
            post(side*90,k,west?9:0,18,p.wall);
        }
        if(abs(k)>7)for(int z:{1,5,9,13}) {
            dot(side*90,k,z,p.wall);
            dot(k,side*90,z,p.wall);
        }
    }
    for(int s:{-1,1}) {
        box(s*7,89,0,1,5,11,p.rock);
        box(-89,s*7,0,5,1,11,p.rock);
        lamp(s*5,85,5);
        lamp(-85,s*5,5);
    }
    box(0,-97,0,10,0,17,p.rock);
    box(0,-94,16,10,3,2,p.rock);
    box(91,33,0,1,3,7,0,BlockAir);
    box(96,33,0,0,7,13,p.rock);
    lamp(89,30,5);
    // Inset, curved second wall. Gaps beyond the last pair of arches
    // provide access to the hidden choir walk between the two walls.
    for(int j=-4;j<=4;++j) {
        const int x=10*j,y=-86+sq(j)/2;
        arch(x,y,0,5,9);
        box(x,y-1,0,5,0,19,p.wall);
        for(int k=0;k<3;++k) {
            int z=1+4*k;
            box(x,y,z,3,0,3,0x392c30);
            beam(x-3,y+1,z,x+3,y+1,z,oak);
            beam(x-2,y+1,z+1,x+1,y+1,z+1,bone);
            dot(x+2,y+1,z+1,p.edge);
            dot(x-3,y+1,z+1,brass);
            dot(x+3,y+1,z+1,brass);
        }
        lamp(x-3,y+2,4);
        light(x+3,y+1,8);
    }
    for(int side:{-1,1}) {
        for(int y=-65;y<=73;y+=17) {
            const int x=side*34;
            lamp(x,y,4);
            post(x,y,6,24,iron);
            disk(x,y,7,2,1,brass);
            light(x-side,y,8);
        }
        lamp(side*7,35,4);
        lamp(side*8,12,5);
        lamp(side*8,-12,4);
        // The vessel overhead hangs from four bronze chains. Ivory ribs
        // descend to a carved keel, with an upturned prow at each end.
        for(int x=-18;x<=18;++x) {
            const int rise=sq(x)/68;
            for(int t=0;t<=4;++t) {
                int z=15+rise+t*t/5;
                dot(x,-60+side*t,z,x%4==0?bone:oak);
                if(t==4)dot(x,-60+side*t,z+1,brass);
            }
        }
        for(int x:{-13,13})post(x,-60+side*4,19,34,brass);
    }
    // Processional slab, two passages around it and a rear pool of amber.
    box(-3,24,0,6,2,3,p.rock);
    box(-3,24,3,6,2,1,p.edge);
    box(-3,24,4,4,1,2,p.wall);
    box(1,24,5,1,1,2,bone);
    for(int x:{-8,2})post(x,24,4,14,brass);
    beam(-8,24,13,2,24,13,oak);
    for(int j=-2;j<=2;++j) {
        beam(-4+j,22,3,-2+j,22,5,bone);
        dot(-3+j,27,0,candle);
    }
    // A broken roof lantern lights the bearer without opening a sightline
    // to the horizon. The upper boat crosses the far end of its light.
    for(int s:{-1,1})for(int n:{-1,1}) {
        post(s*7,-48+n*6,16,33,iron);
        disk(s*7,-48+n*6,15,2,1,brass);
        light(s*7,-48+n*6,16);
    }
}

void Plan::choir() {
    // The circular glass sits above a fan of three lancets. The same colors
    // run all the way down to the altar where a short traveler can see them.
    for(int x=-51;x<=51;++x) {
        const int a=abs(x),y=-88+a*a/170;
        post(x,y,0,52-a*a/67,p.rock);
        if(x%7==0)post(x,y+1,0,44-a*a/75,p.wall);
        for(int z=1;z<=14;++z) {
            int u=(x+56)%8-4;
            if(z+abs(u)*2>15 || abs(u)>2)continue;
            const bool lead=u==0 || z==5 || z==10;
            dot(x,y+1,z,lead?brass:(a/8)%2==0?0x556cbd:0x924e76);
        }
    }
    auto glass=[&](int cx,int cz,int radius,int y) {
        for(int x=-radius;x<=radius;++x)for(int h=-radius;h<=radius;++h) {
            const int r=x*x+h*h;
            if(r>sq(radius))continue;
            const double theta=std::atan2(double(h),double(x))*6;
            const bool lead=r>sq(radius-1)||r<=sq(radius/6)||abs(std::sin(theta))<.23||
                abs(r-sq(radius*2/3))<radius/2;
            const RGB petal=r<sq(radius*2/3)?0x5fb6ca:std::sin(theta)<0?0x835dba:0xc35661;
            box(cx+x,y,cz+h,0,int(lead),1,lead?brass:petal);
        }
    };
    glass(0,28,21,-83);
    for(int s:{-1,1}) {
        glass(s*27,10,9,-79);
        for(int k=0;k<3;++k) {
            int x=s*(9+k*9),y=-83+k*3;
            pillar(x,y,0,15+5*k,1);
            beam(x,y,15+5*k,x-s*5,y+1,20+5*k,p.edge);
            lamp(x-s*2,y+1,4);
        }
        for(int y=-68;y<=38;y+=15) {
            lamp(s*35,y,6,true);
            for(int k=0;k<3;++k)
                post(s*34,y-k,0,2+k,wax);
        }
        for(int n=-2;n<=2;++n) {
            int h=14+2*abs(n);
            post(s*17+n,-78,0,h,brass);
            dot(s*17+n,-77,h-1,iron);
        }
    }
    box(0,-83,0,8,1,2,p.wall);
    box(0,-83,2,7,1,1,bone);
    for(int x=-6;x<=6;x+=2) {
        int h=4+abs(x)/3;
        post(x,-82,3,h,wax);
        dot(x,-82,h+1,candle);
        if(x%4==0)light(x,-82,h+2);
    }
}

void Plan::backdrop() {
    if(i==6 || i==10)return;
    for(int s:{-1,1}) {
        switch(i) {
        case 0:
            for(int n=0;n<6;++n) {
                const int x=s*(9+n*6),y=-84+n*n/3;
                reliquary(x,y,4+n%4,n%2==0);
                if(n==2 || n==4)tree(x+s*2,y-3,11+n,true);
            }
            for(int n=0;n<4;++n)box(s*(13+n*7),-88,0,3,0,3+n%3,p.wall);
            lamp(s*8,-84,4);
            break;
        case 1:
            for(int j=0;j<6;++j) {
                const int x=s*(11+j*6),h=4+j%3;
                box(x,-84,0,2,1,h,p.rock);
                disk(x,-84,h,2,1,brass);
                post(x,-84,h+1,h+4,wax);
                light(x,-84,h+5);
            }
            break;
        case 2:
            for(int j=0;j<4;++j) {
                const int x=s*(19+j*9),y=-87+j*3;
                box(x,y,0,4,0,16+j*2,p.wall);
                box(x,y+1,3,3,0,8,p.rock);
                box(x,y+1,2,4,0,1,brass);
                for(int k=-2;k<=2;k+=2)post(x+k,y+2,3,10,brass);
                lamp(x,y+3,4);
                for(int k=0;k<4;++k)
                    disk(x+(k-1)*s,y+4,k,3,1,k%2?brass:p.edge);
            }
            box(s*6,-87,0,6,0,12,p.wall);
            for(int j=0;j<8;++j)post(s*(3+j),-86,0,j%2?4:2,iron);
            break;
        case 3:
            for(int j=0;j<3;++j) {
                int x=s*(13+j*8);
                box(x,-89,0,4,1,13+j*4,p.wall);
                box(x,-87,5,2,0,7,p.rock);
                beam(x,-86,7,x,-86,11,brass);
                beam(x-1,-86,9,x+1,-86,9,brass);
                if(!j)standard(x,-82,14,s);
                lamp(x,-82,4);
            }
            break;
        case 4:
            for(int j=0;j<3;++j) {
                const int x=s*(8+j*15),y=-91+3*j;
                hall(x,y,7,6,9+j*3,j==2);
                for(int n:{-1,1}) {
                    beam(x+6*n,y+8,0,x+n,y+7,9,oak);
                    box(x+n*4,y+7,3,1,0,3,candle);
                    post(x+n*4,y+8,3,5,timber);
                }
                for(int k=-6;k<=6;++k) {
                    if(k%7==1)continue;
                    post(x+k,y+8,8+(k%2),10,k%4?0x407581:bone);
                    dot(x+k,y+9,9,oak);
                }
                box(x+4*s,y+9,0,1,1,2,timber);
                for(int k=-1;k<=1;++k)dot(x+s*4+k,y+9,2,k?ruby:brass);
            }
            pennants(s*4,-84,s*28,-75,15);
            lamp(s*5,-84,4);
            break;
        case 5: {
            // A fallen mill wheel, feeder ditch and tipped baskets.
            const int x=s*19;
            hall(x,-91,8,6,12,true);
            for(int a=-10;a<=10;++a)for(int b=-10;b<=10;++b) {
                const int d=sq(a)+sq(b);
                if(d>101 || (d<75 && abs(a)!=abs(b) && a && b))continue;
                box(x+a,-82,b+10,0,1,1,d<8?iron:oak);
                if(d>75 && (a+b)%3==0)dot(x+a,-80,b+10,0x93a157);
            }
            for(int j=0;j<10;++j)post(s*(9+j*3),-77+j,-1,1+j%4,0x778842,BlockLeaves);
            tree(s*38,-66,16,false);
            break;
        }
        case 7:
            for(int n=0;n<8;++n) {
                int x=s*(11+n);
                post(x,-85,0,n+3,n%2?0x6888a8:0x7295b3);
                dot(x,-85,n+4,p.edge);
            }
            lamp(s*9,-84,4,true);
            break;
        case 8:
            for(int j=0;j<4;++j) {
                const int x=s*(6+j*12),y=-86+2*j*j;
                for(int n=-6;n<=6;++n) {
                    post(x+n,y-2,0,28,p.rock);
                    post(x+n,y-1,2,24,n%3?0x865941:0x61403b);
                    if(n%2==0)post(x+n,y,0,26,iron);
                    if(abs(n)==6)post(x+n,y+1,0,28,p.wall);
                }
                for(int h:{0,8,16,25}) {
                    box(x,y,h,6,2,1,brass);
                    box(x,y,h+1,6,2,1,p.wall);
                    light(x+2,y-1,h+4);
                }
                for(int k:{-3,3}) {
                    post(x+k,y+3,6,29,iron);
                    for(int h=7;h<=28;h+=4)dot(x+k,y+3,h,brass);
                }
                if(j%2==0) {
                    beam(x-3,y+3,6,x+3,y+3,6,iron);
                    box(x,y+3,3,2,1,3,p.rock);
                    dot(x,y+4,5,p.edge);
                }
                lamp(x+4,y+3,4);
            }
            break;
        case 9:
            for(int j=0;j<5;++j) {
                const int x=s*(13+j*8),y=-85+j*2;
                const int h=6+int(grain(x,y)%12);
                box(x,y,-1,3,1,h,p.rock);
                post(x,y+2,1,h,0xe26932);
                box(x,y,h,4,1,2,iron);
                beam(x,y+1,h+1,x+5*s,y,h+5,oak);
                if(j%2==0)light(x,y+3,4);
            }
            break;
        case 11:
            pennants(s*12,-84,s*39,-67,15);
            for(int j=0;j<6;++j) {
                int x=s*(9+j*6),y=-85+j*3;
                for(int n=0;n<3;++n)disk(x,y,2*n,4-n,2,p.rock);
                post(x,y,6,9,bone);
                if(j%2==0)light(x,y,10);
            }
            break;
        case 12:
            // Shards of the same corona float at eye level over its reflection.
            for(int j=0;j<8;++j) {
                int x=s*(7+5*j),y=-88+j*2,h=1+j*j/5;
                for(int n=0;n<4;++n) {
                    const int k=x+s*n;
                    post(k,y,h+n/2,h+2+n/2,n==0?brass:p.rock);
                    dot(k,y,h+3+n/2,n%3?p.inlay:bone);
                    if(n%2==0)dot(k,y+2,h+6,p.banner);
                }
                if(j%3==1)light(x,y+1,h+4);
                for(int k=0;k<5;++k) {
                    int u=x+k*s,v=-78+j*2;
                    if(!court(u,v))dot(u,v,-1,k%3?p.wall:brass,BlockRoad);
                }
            }
            break;
        case 13:
            for(int j=0;j<4;++j) {
                int x=s*(15+11*j);
                arch(x,-85,0,6,13);
                box(x,-85,21,6,1,2,p.edge);
                post(x,-85,8,20,iron);
                disk(x,-85,6,2,3,oak,1);
            }
            break;
        }
    }
}

void Plan::margin() {
    // Only a connected pass has an arch and lanterns at the map edge.
    // Elsewhere the wall trails away into scars of the old settlement.
    for(int j=0;j<4;++j) {
        if(ways.d[j].id>=0 || (!standalone() && i==0 && j==3))continue;
        const int dx=j<2?(j==0?-1:1):0,dy=j>=2?(j==2?-1:1):0;
        for(int a=-86;a<=86;++a) {
            int f=100+int(grain(a/6,j,i)%4);
            int x=f*dx-a*dy,y=f*dy+a*dx;
            int h=2+int(grain(a/3,i,j)%4);
            if(abs(a)<=7)h+=2;
            if(i==11 || i==12)h=1;
            if(abs(a)>18 && grain(a/4,j)%6==0)continue;
            const int base=height(i,ways,x,y)-site.z;
            post(x,y,base,h-1,i==0||i==5?0x4e573e:p.rock,BlockRock);
            dot(x,y,h,i==7?0xcfddec:p.wall);
            if(i==0 || i==5)post(x,y,h,h+1,0x698043,BlockLeaves);
        }
    }
    // Each edge has a distinct deposit. Keep all fighting strips and posts
    // clear and avoid hiding the actual outline of a dangerous floor.
    for(int s:{-1,1}) {
        for(int j=0;j<46;++j) {
            const int v=-76+j*3,x=s*(33+int(grain(i,j)%6));
            if(street(x,v)||reserved(x,v)||scars(i,x,v))continue;
            const int z=height(i,ways,x,v)-site.z;
            const int h=int(grain(s,v,i)%3);
            if(i==5||i==0) {
                post(x,v,z,z+h,0x607743,BlockLeaves);
                dot(x,v,z+h+1,i==0?0xebc4bd:0xd98a45,BlockLeaves);
            } else if(i==11 || i==6) {
                if(j%3==0)beam(x,v,z,x+2*s,v+1,z+1,bone);
                else dot(x,v,z,p.wall);
            } else if(i==12) {
                if(j%4==0) {
                    post(x,v,z,z+1,p.rock);
                    post(x+s,v,z,z+1+h,p.edge);
                }
            } else {
                post(x,v,z,z+h,i==7?0x98bdd9:h==0?p.rock:p.wall);
                if(h==2)dot(x,v+1,z,p.edge);
            }
        }
        // Clusters along the route vary between violet salt, dry leaves,
        // ribbons of cast iron and the last unspoiled grass of the orchard.
        for(int j=0;j<86;++j) {
            const int x=s*(7+int(grain(s,j,i)%23)),y=6+int(grain(i+11,j,s)%43);
            if(street(x,y)||reserved(x,y)||scars(i,x,y)||i==13)continue;
            if((i==5||i==7||i==8||i==9)&&abs(x)<12)continue;
            const int z=height(i,ways,x,y)-site.z;
            if(i==0 || i==5) {
                post(x,y,z,z+int(j%5==0),j%3?0x627a43:0x8b8d46,BlockLeaves);
                if(j%7==0)dot(x,y,z+1,i==0?0xf3cbd5:0xe2ae51,BlockLeaves);
            } else {
                dot(x,y,z-1,glaze(p.ground,j%2?p.rock:p.edge,2),BlockRoad);
                if(j%9==0)dot(x,y,z,j%2?p.rock:p.edge);
            }
        }
        if(i==5) {
            // Silted skeletons on the dry lip and clusters of mustard reeds.
            for(int j=0;j<4;++j) {
                const int x=s*(15+j*5),y=17-(j%2);
                beam(x,y,0,x+s*3,y-2,0,bone);
                dot(x+s*2,y,0,p.edge);
                dot(x+s*3,y-1,0,bone);
                dot(x,y,1,0xe8d784);
            }
            for(int j=0;j<=28;++j) {
                int x=s*(41+j%4),y=19+j;
                post(x,y,-1,1+j%3,0x778645,BlockLeaves);
                dot(x,y,2+j%3,0xf3ce69,BlockLeaves);
            }
        }
    }
}
