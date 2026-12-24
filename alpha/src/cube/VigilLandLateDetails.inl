// Last, low details. No sign, ornament, light or pedestal is attached
// to a pickup, speaker or fire. The inner lanes are protected by draw().
void Plan::lateDetails() {
    // Vary the scale of long walks. A short parapet, collapsed wall or
    // inner colonnade divides a broad path into a walk and a shoulder.
    // Leave each junction, landing and actor pad open on every approach.
    auto lip=[&](Pad from,Pad to,int width,int side,int style) {
        const int dx=to.x-from.x,dy=to.y-from.y,n=max(abs(dx),abs(dy));
        if(n<17||!contains((from.x+to.x)/2,(from.y+to.y)/2,n/2+width+4))return;
        const float span=width*float(side)/std::sqrt(float(sq(dx)+sq(dy)));
        for(int j=7;j<=n-7;++j) {
            int x=from.x+dx*j/n-int(std::lround(dy*span)),y=from.y+dy*j/n+int(std::lround(dx*span));
            if(!contains(x,y,2)||protectedWalk(x,y)||cameraPad(i,x,y)||scars(i,x,y))continue;
            int h=level(x,y),k=(j-7)%13;
            if(style==1) {
                // Fluted pier on a moulded square base.
                if(k==0) {
                    box(x,y,h-2,1,1,4,p.rock);
                    box(x,y,h+2,1,1,1,glaze(p.wall,p.edge));
                    post(x,y,h+3,h+13,p.wall);
                    box(x,y,h+14,1,1,2,p.edge);
                } else if(k>=3&&k<=10) {
                    post(x,y,h-1,h,p.wall);
                    dot(x,y,h+1,p.edge);
                }
            } else if(style==2) {
                // Through-courses missing from weathered coping.
                if(k<5)continue;
                int high=h+int(grain(x/3,y/3,i)%4);
                post(x,y,h-2,high,p.rock);
                dot(x,y,high,glaze(p.wall,p.edge));
            } else {
                post(x,y,h-1,h,p.rock);
                if(k%3==0)post(x,y,h,h+2,p.wall);
                dot(x,y,h+2,glaze(p.edge,p.wall));
            }
        }
    };
    auto shoots=[&](int x,int y,int w,int l,RGB base,RGB tips,int density) {
        if(!contains(x,y,max(w,l)+1))return;
        for(int u=-w;u<=w;++u)for(int v=-l;v<=l;++v) {
            int rx=x+u,ry=y+v;
            if(!contains(rx,ry)||sq(u)*sq(l)+sq(v)*sq(w)>sq(w)*sq(l))continue;
            if(protectedWalk(rx,ry)||scars(i,rx,ry)||cameraPad(i,rx,ry))continue;
            const unsigned g=grain(rx,ry,i);
            if(int(g%17)>=density)continue;
            const int z=level(rx,ry);
            dot(rx,ry,z,g%3==0?glaze(base,tips):base,BlockLeaves);
            if(g%3==1)dot(rx,ry,z+1,g%7?tips:glaze(tips,p.edge),BlockLeaves);
        }
    };
    auto chain=[&](int x,int y,int foot,int length) {
        if(!contains(x,y,1))return;
        post(x,y,foot,foot+length,iron);
        for(int k=0;k<length;k+=4) {
            dot(x,y,foot+k,glaze(iron,p.wall));
            if(k+1<length)dot(x+int(k%8==0),y+int(k%8!=0),foot+k+1,iron);
        }
    };
    auto winter=[&](int x,int y,int h) {
        if(!contains(x,y,10)||protectedWalk(x,y)||cameraPad(i,x,y))return;
        for(int s:{-1,1})if(protectedWalk(x+s*2,y)||protectedWalk(x,y+s*2))return;
        const int z=level(x,y);
        post(x,y,z-1,z+h,glaze(timber,p.rock),BlockTree);
        for(int t=4;t<h;t+=4) {
            const int w=max(2,(h-t)/(i==21?4:3));
            for(int k=0;k<6;++k) {
                int u=int(grain(x+k,t)%unsigned(2*w+1))-w;
                int v=int(grain(y-k,t)%unsigned(2*w+1))-w;
                beam(x,y,z+t,x+u,y+v,z+t+2,timber,0,BlockTree);
                box(x+u,y+v,z+t+2,1,1,1,0x536171,BlockLeaves);
                if(k%3&&grain(x,y,13)%6)box(x+u,y+v,z+t+3,1,1,1,0xdfeaff,BlockSnow);
            }
        }
    };
    switch(i) {
    case 11:
        // Staggered iron rings against the high barred galleries,
        // and scraps of white cloth slung between their bars.
        for(int k=0;k<7;++k) {
            int x=-202+17*k;
            chain(x,76,14+k%3,22-k%3);
            chain(x,-79,12+k%2,24-k%2);
            beam(x-5,76,31,x+5,76,31,glaze(iron,p.edge));
            for(int j=-4;j<=4;++j)post(x+j,76,27+abs(j)/2+k%2,30,glaze(bone,p.wall,2));
        }
        for(int j=0;j<4;++j) {
            int x=-197+j*11,y=-116+j*2,z=level(x,y);
            if(protectedWalk(x,y))continue;
            beam(x,y,z-1,x+6,y+2,z+2,timber);
            beam(x,y,z,x+4,y-1,z,oak);
            for(int k=0;k<4;++k)dot(x+k,y+1,z,iron);
            dot(x+3,y+2,z,glaze(iron,p.edge));
            dot(x+3,y+3,z,iron);
        }
        lip({-259,206},{-234,164},5,1,2);
        lip({64,-62},{126,-112},6,-1,1);
        break;
    case 12:
        shoots(-76,155,26,15,0x565738,0x959375,6);
        shoots(101,128,19,17,0x66613d,0xada17b,7);
        for(int s:{-1,1}) {
            // Flanking heaps of dark votive vessels in the giant's hall.
            for(int k=0;k<54;++k) {
                int x=s*(35+int(grain(k,s)%6)),y=-72+int(grain(k,14)%53),z=level(x,y);
                int mound=int(grain(k,y)%4);
                post(x,y,z-1,z+mound,k%3?0x514033:0x91734d);
                if(k%5==1)dot(x,y,z+mound+1,k%2?0xba9056:0xb75b48);
            }
            lip({19,48},{-3,24},7,s,1);
        }
        break;
    case 13:
        for(int s:{-1,1}) {
            lip({88,286},{87,244},6,s,0);
            lip({87,244},{118,198},6,s,0);
            lip({118,198},{125,133},6,s,0);
            shoots(101+s*13,224,8,21,0x90613c,0xde9947,10);
            shoots(113+s*13,183,9,17,0x986742,0xd79d4a,9);
            lip({2,-216},{-51,-254},6,s,0);
            // Golden scrub gathers where the crumbling planters retain soil.
            // Follow the turn and leave the inside stair and its risers clear.
            for(int d=0;d<42;++d) {
                int y=119+d,x=69+d*2/5+s*(7+int(grain(y,s)%2));
                if(!contains(x,y,2)||protectedWalk(x,y)||cameraPad(i,x,y))continue;
                const int h=level(x,y);
                if(abs(h-level(x-s,y))>2 || grain(x,y)%7==0)continue;
                dot(x,y,h,0x69432d,BlockTree);
                dot(x,y,h+1,grain(x,y)%2?0x9e5625:0xb97532,BlockLeaves);
                if(grain(y,x)%3)dot(x,y,h+2,grain(x,y)%5?0xd48936:0xf5b654,BlockLeaves);
                if(!protectedWalk(x+s,y)&&level(x+s,y)==h)
                    dot(x+s,y,h,0xa6682a,BlockLeaves);
            }
        }
        break;
    case 14:
        for(int s:{-1,1}) {
            lip({-55,303},{-108,274},6,s,0);
            lip({-108,274},{-86,221},6,s,0);
            lip({-86,221},{-141,196},6,s,2);
            lip({19,-126},{113,-149},5,s,0);
        }
        // Wall hangings sewn through the barracks rafters.
        for(int k=0;k<5;++k) {
            int x=-131+k*12,y=246-k*4,z=level(x,y)+18;
            for(int s:{-1,1})post(x+4*s,y,min(z-2,level(x+4*s,y)),z,timber);
            beam(x-4,y,z,x+4,y,z,iron);
            for(int u=-3;u<=3;++u) {
                post(x+u,y,z-10+abs(u),z-1,p.banner);
                dot(x+u,y,z-6+abs(u),brass);
            }
        }
        break;
    case 15:
        for(int k=0;k<6;++k) {
            const int x=-13-k*7,y=157+k%2*2,z=level(x,y);
            if(!pierGround(*this,x,y))continue;
            for(int t:{-2,2})post(x+t,y,z-2,z+1,timber);
            box(x,y,z+2,3,1,1,oak);
            box(x+1,y,z+3,1,0,1,0xb69463);
            dot(x-1,y,z+3,0x843834);
            dot(x-1,y,z+4,0x658079);
            post(x-2,y,z+3,z+4,wax);
        }
        // A wide trough of pale wax between bookcases. Its uneven lip
        // crusts over a smaller vessel and runs down across the stone.
        for(int j=0;j<2;++j) {
            int x=j?-26:60,y=j?180:209,z=level(x,y);
            disk(x,y,z-2,5,4,glaze(p.rock,timber));
            disk(x,y,z+2,5,1,brass,2);
            disk(x,y,z+2,4,1,0xe0c991);
            for(int d:{-1,1})for(int v=-2;v<=2;++v)
                post(x+d*5,y+v,z+int(grain(v,x,d)%3),z+2,glaze(wax,bone,2));
            for(int k=-3;k<=3;++k) {
                post(x+k,y+4,z+int(grain(x+k,y)%3),z+3,glaze(wax,bone,2));
                dot(x+k,y+5,z,glaze(bone,p.wall));
            }
        }
        for(int s:{-1,1}) {
            lip({173,322},{157,289},6,s,1);
            lip({105,128},{169,153},6,s,0);
            lip({169,153},{218,117},6,s,2);
        }
        break;
    case 16:
        for(int j=0;j<5;++j) {
            int x=-192+j*26,y=61+j*9;
            if(!pierGround(*this,x,y))continue;
            const int z=level(x,y);
            disk(x,y,z-1,2,2,p.rock);
            disk(x,y,z+1,1,1,p.wall);
            disk(x,y,z+2,2,2,glaze(p.wall,0x566351));
            disk(x,y,z+4,2,1,p.edge,1);
            dot(x,y,z+4,0x4c6556,BlockLeaves);
        }
        for(int k=0;k<9;++k) {
            int x=-111+k*27,y=-151+k%3*33;
            shoots(x,y,17,9,0x485044,0x819078,7);
        }
        for(int s:{-1,1}) {
            int x=s*41;
            for(int k=0;k<6;++k) {
                int y=-82+k*11;
                if(protectedWalk(x,y))continue;
                const int stem=level(x,y);
                post(x,y,stem-1,23,timber,BlockTree);
                for(int d:{-1,1}) {
                    beam(x,y,stem+9,x+s*6,y+d*7,stem+1,glaze(timber,iron),1,BlockTree);
                    beam(x+s*6,y+d*7,stem+1,x+s*12,y+d*8,stem-2,oak,0,BlockTree);
                }
                beam(x,y,23,x+4*s,y-7,34,timber,1,BlockTree);
                beam(x,y,23,x-6*s,y+6,12,glaze(timber,iron),0,BlockTree);
            }
        }
        break;
    case 17:
        for(int j=0;j<8;++j) {
            int x=-101-12*j,y=181+j%3*8;
            if(!protectedWalk(x,y))grave(x,y,3+j%4,j%3-1);
            shoots(x,y,8,5,0x383641,0x796e74,4);
        }
        for(int j=0;j<8;++j) {
            const int x=-77+16*j,y=175+int(grain(j,82)%24);
            shoots(x,y,11,9,0x5a5861,0x8d9196,7);
            if(pierGround(*this,x,y))grave(x,y,2+j%3,j%3-1);
        }
        lip({-18,-171},{-63,-203},6,1,1);
        break;
    case 18:
        for(int s:{-1,1}) {
            lip({148,263},{90,257},6,s,2);
            lip({47,193},{7,184},5,s,0);
            lip({-99,116},{-96,60},5,s,0);
            lip({-116,-246},{-65,-290},5,s,2);
        }
        break;
    case 19:
        for(int s:{-1,1}) {
            lip({6,246},{-47,265},5,s,2);
            lip({-109,209},{-130,126},5,s,1);
            lip({118,33},{163,-5},5,s,2);
        }
        for(int k=0;k<12;++k) {
            int x=-153+k*5,y=226-k*2;
            if(pierGround(*this,x,y)) {
                int z=level(x,y);
                post(x,y,z-1,z+k%3,glaze(p.wall,p.rock));
                dot(x,y,z+k%3+1,glaze(p.wall,p.edge));
            }
        }
        shoots(-184,47,21,8,0x827257,0xc5b085,5);
        shoots(172,-113,12,19,0x8e7b62,0xb89e66,4);
        break;
    case 20:
        for(int s:{-1,1}) {
            lip({-160,229},{-116,211},6,s,2);
            lip({-54,223},{-33,183},6,s,2);
            lip({-33,183},{-76,143},6,s,2);
            shoots(s*52,-48,16,29,0x584344,0xb14d3a,6);
        }
        break;
    case 21:
        for(int j=0;j<28;++j) {
            int x=21+int(grain(j,4)%234),y=134+int(grain(j,8)%145);
            if(!cameraPad(i,x,y))winter(x,y,15+j%12);
        }
        shoots(-64,93,20,9,0x6c463b,0x985132,7);
        shoots(-122,48,31,9,0x724c4c,0x975957,7);
        shoots(-76,7,31,12,0x784748,0xa45743,6);
        break;
    case 22:
        // Flowers gather against the lee of the stones.
        for(int s:{-1,1}) {
            shoots(39*s,-47,12,28,0x7794ac,0xe1f3ff,14);
            shoots(32*s,-75,12,12,0x879cbc,0xeffdff,13);
            shoots(31*s,-20,12,12,0x829db4,0xe4f8ff,12);
        }
        for(int j=0;j<34;++j) {
            int x=-106+j*6,y=-106-abs(x)/4,z=level(x,y);
            if(protectedWalk(x,y)||protectedWalk(x+1,y))continue;
            if(j%5==3)continue;
            int h=5+int(grain(x,y)%22);
            if(j%3==0)box(x,y,z-1,2,2,h/3,0x7398c5,BlockSnow);
            box(x,y,z-1,1,1,h/2,0x95b6cc,BlockSnow);
            post(x,y,z-1,z+h,0xa1cae2,BlockSnow);
            post(x+1,y,min(z-1,level(x+1,y)),z+h-4,0xe9ffff,BlockSnow);
        }
        break;
    case 23:
        for(int j=0;j<19;++j)winter(-209+17*j,217+int(grain(j,52)%42),12+j%14);
        shoots(105,73,29,18,0x55272d,0x7f3736,10);
        shoots(-22,106,37,16,0x522329,0x703333,12);
        for(int s:{-1,1}) {
            lip({-46,32},{3,43},5,s,0);
            chain(s*39,-55,17,17);
            chain(s*39,-23,17,17);
        }
        break;
    case 24:
        for(int k=0;k<7;++k) {
            int x=-184+k*9,y=104+k%3*3,z=level(x,y);
            if(!pierGround(*this,x,y))continue;
            for(int d:{-1,1})beam(x-2,y+d,z,x+3,y+d,z+2,timber);
            post(x+2,y,z-1,z+2,oak);
            box(x-3,y,z-1,2,1,1,glaze(ash,p.wall));
            dot(x+1,y,z+1,0x773e34);
        }
        for(int s:{-1,1}) {
            lip({-160,200},{-113,189},6,s,2);
            lip({-91,149},{-174,119},5,s,2);
            lip({-160,-75},{-83,-54},5,s,1);
            lip({174,-92},{240,-49},6,s,2);
        }
        break;
    case 25:
        shoots(134,-19,12,8,0x685f57,0x9c9386,6);
        shoots(-71,135,26,14,0x535632,0x9a9a4e,6);
        shoots(117,125,32,10,0x454c2e,0x929c5c,7);
        for(int j=0;j<7;++j) {
            int x=176+j*7,y=-11+j*6;
            if(protectedWalk(x,y))continue;
            post(x,y,level(x,y)-1,35,glaze(timber,p.rock),BlockTree);
            beam(x,y,35,x-5,y+5,28-j*2,glaze(timber,p.rock),1,BlockTree);
            beam(x-4,y+5,29-j*2,x-12,y+15,24-j*2,oak,0,BlockTree);
        }
        break;
    case 26:
        for(int s:{-1,1}) {
            lip({-33,165},{8,163},6,s,0);
            lip({8,163},{49,149},6,s,0);
            lip({102,89},{75,49},6,s,0);
            lip({75,49},{12,64},6,s,1);
        }
        shoots(143,-36,18,7,0x777e50,0xf2efd9,12);
        shoots(230,-42,10,16,0x696e55,0xc7c4ed,11);
        for(int k=0;k<7;++k) {
            shoots(-248+k*15,241-k*5,11,13,0x727644,0xf1eace,9);
            shoots(169+k*7,36+k%4*8,7,7,0x5f6645,0xf2ecd5,6);
            shoots(77+k*17,-109+k*18,13,8,0x494c46,0x8983bb,5);
        }
        break;
    case 27:
        for(int s:{-1,1}) {
            lip({-39,-129},{-108,-148},6,s,0);
            lip({-108,-148},{-180,-196},6,s,0);
            shoots(-81,-150+17*s,22,8,0x705243,0xc05d53,8);
        }
        shoots(-98,-120,16,8,0x6a4234,0xcb4d3a,12);
        shoots(-122,-142,15,9,0x87362b,0xcc5c44,13);
        shoots(-142,-116,28,11,0x834444,0xae574a,8);
        shoots(-103,-135,21,13,0x82403d,0xc7825f,6);
        for(int k=0;k<11;++k) {
            int x=-109+k*5,y=42-k%3*7;
            if(!protectedWalk(x,y))grave(x,y,3+k%2,k%3-1);
        }
        break;
    case 28:
        for(int s:{-1,1}) {
            chain(-212+s*22,87,-8,67);
            chain(-212+s*19,97,-8,67);
            lip({-217,-21},{-171,-85},5,s,1);
        }
        break;
    case 29:
        for(int s:{-1,1}) {
            lip({-78,293},{-14,251},6,s,1);
            lip({-14,251},{39,265},6,s,2);
            for(int j=0;j<19;++j) {
                int x=s*(49+int(grain(j,s)%119)),y=-144+int(grain(j,61)%253);
                if(protectedWalk(x,y))continue;
                int z=level(x,y);
                post(x,y,z-1,z+2,glaze(p.rock,p.wall));
                dot(x,y,z+3,p.wall);
                if(j%3==0)beam(x,y,z+2,x+3*s,y,z+4,p.wall);
            }
        }
        break;
    }
}
