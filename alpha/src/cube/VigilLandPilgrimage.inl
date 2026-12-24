// Opening passage. The dawn and unlit versions share the cut in the
// mountain. Its shrine, its reflected basin and the access side differ.
void Plan::ashBasin() {
    const bool dark=i==17;
    const RGB shale=glaze(p.rock,p.wall);
    if(!dark&&contains(-238,320,108)) {
        // Open, tipped sarcophagus, split lower edge and a displaced lid.
        const int x=-238,y=320,z=level(x,y);
        for(int s:{-1,1}) {
            box(x+3*s,y,z,0,4,2,s<0?p.wall:shale);
            for(int j=-4;j<=4;++j) {
                dot(x+3*s,y+j,z+2,p.rock);
                if(j%3==0)dot(x+3*s,y+j,z+3,glaze(p.wall,p.edge));
            }
            box(x,y+4*s,z,2,0,s>0?2:1,shale);
        }
        for(int j=-4;j<=5;++j)
            beam(x-10,y+j,z-1,x-5,y+j,z+2+j%2,j< -2?p.rock:p.wall);
        for(int j=-16;j<=18;j+=5) {
            int u=x+j,v=y+18+int(grain(j,7)%8);
            ridge(u,v,10,25+int(grain(j,8)%27),j/4);
            grave(u,v-9,5,j%3);
        }
        box(x+8,y+1,z,1,0,3,p.wall);
        dot(x+8,y+1,z+3,p.edge);
        for(int s:{-1,1})for(int t=0;t<21;++t) {
            int u=x+25*s+t*2,v=y-t*4;
            if(s<0)u-=4;
            int height=9+int(grain(t,s)%22);
            ridge(u,v,10+(t%3),height,-s*4);
            if(t%3)grave(u-7*s,v-1,4+t%4,t%3);
            if(t%6==0)oakTree(u-3*s,v,11+t/3);
        }
        light(x+10,y+5,z+6,true);
    }
    // Rock faces on the far bank, with one small arch through the river
    // and a break where the path splits between the pool and the climb.
    for(int j=0;j<27;++j) {
        int x=-206+j*12,y=234+int(grain(j,i)%23);
        if(x> -158&&x< -69)y+=46;
        ridge(x,y,15+j%6,21+int(grain(j,7)%24),5-j%11);
        if(j%3==2)oakTree(x+4,y-12,19);
    }
    if(!dark) {
        int z=level(-166,224);
        arch(-166,224,z,14,15,false,true);
        pillar(-182,218,z,23,2);
        box(-179,211,z,2,4,7,shale);
        arch(-124,212,level(-124,212),12,14,true,true);
        for(int j=0;j<13;++j) {
            int u=-30+7*j,v=180+int(grain(j,33)%9);
            ridge(u,v,9,10+j%4*4,-4);
        }
    }
    for(int j=0;j<19;++j) {
        int x=31+j*9,y=163+int(grain(j,6)%16);
        ridge(x,y,17,21+int(grain(j,7)%21),-7);
        int z=level(x,y+10);
        beam(x,y+10,z,x-3,y+8,z+7+j%7,p.rock,1);
        for(int k=0;k<4;++k) {
            int u=x+k*2,v=y+9+int(grain(k,j)%4);
            int base=level(u,v),top=base+3+int(grain(j,k)%11);
            beam(u,v,base,u+k-1,v+2,top,0x6697b3,1);
            dot(u+k-1,v+2,top+1,0xb1e4f1);
        }
        if(j%4==0)light(x,y+11,z+4,true);
    }
    // Climb toward weather and light. On the outside of this bend the
    // ground disappears. The inside has deep erosion cuts above the fire.
    for(int n=0;n<18;++n) {
        int x=-168+n*7,v=130+n%3*4;
        ridge(x,v,16,25+int(grain(n,8)%35),-(n%5));
        if(n%3==0)oakTree(x,v-14,11+n/2);
        grave(x,v+14,5,n%3-1);
    }
    for(int k=0;k<11;++k) {
        int x=-119+k*8,y=91+(k%2)*6;
        int z=level(x,y);
        post(x,y,z,z+5+k%4,p.wall);dot(x,y,z+6+k%4,p.edge);
        if(k==2||k==8)arch(x,y,z,7,10,false,true);
    }
    for(int j=0;j<13;++j) {
        int x=-88-5*j,y=42+int(grain(j,39)%7);
        if(j%2)grave(x,y,4+j%4,-1);
        if(j%3==0)ridge(x,y,9,19,3);
    }
    for(int s:{-1,1}) {
        for(int j=0;j<19;++j) {
            int x=s*(78+int(grain(j,s)%27));
            int y=-102+j*6;
            ridge(x,y,14,21+int(grain(j,i)%39),s*5);
            if(j%5==0)oakTree(x-s*11,y,13+j);
        }
        int x=10*s;
        box(x,-85,-3,4,4,22,p.wall);
        for(int t=3;t<=20;t+=6)box(x,-85,t,5,4,1,p.edge);
        for(int n=0;n<6;++n) {
            int u=x+s*(4+n*4),v=-85-n;
            post(u,v,-4,25-n*2,p.rock);
            grave(u,v-2,4+n%3);
        }
        if(!dark) {
            brazierCup(8*s,-78,0,5);
            post(6*s,-81,2,10,brass);
            dot(7*s,-79,8,0xffda70);
            light(7*s,-77,8);
        }
    }
    arch(0,-86,0,11,18);
    if(!dark) {
        for(int j=0;j<32;++j) {
            int x=23+int(grain(j,45)%101),y=-100-6*j;
            if(alley(i,x,y))continue;
            grave(x,y,4+j%5,-j%3);
            if(j%4==0)ridge(x+16,y,10,19,j%5);
        }
        monument(-51,-274,14,53,3);
        monument(152,-270,13,63,1);
        ridge(0,-186,32,62,-5);
        for(int n=0;n<9;++n) {
            int x=15+n*11;
            oakTree(x,-232-n*8,15+n/2);
        }
    } else {
        // A second, cold shrine with no resident copies of the living
        // merchants. It is discovered behind the ruined gallery.
        chapel(-4,-206,41,50,39);
        for(int s:{-1,1}) {
            monument(s*62,-195,13,65,3);
            for(int k=0;k<3;++k)niche(s*26,-180-k*19,13,11,false);
        }
        disk(9,-202,12,11,1,ash,2);
        for(int n=0;n<5;++n)dais(-29+n*13,-230+abs(n-2)*6,12,n==2?6:4,n==2?17:8,n==2);
        light(-5,-193,18,true);
    }
}

// The shrine has a sunken nave, outer hilltop, apses, an oculus, and
// separate return stairs. Seen from the outer hill its walls hide all
// but the high crown of the first audience chamber.
void Plan::hearth() {
    for(int s:{-1,1}) {
        for(int j=0;j<13;++j) {
            int a=s*(41+int(grain(j,1)%23)),b=185+11*j;
            grave(a,b,j%4+5,s);
            ridge(a+s*17,b,17,9+j%6*4,-s*2);
            if(j%3==0)oakTree(a,b-5,18);
        }
        for(int n=0;n<9;++n) {
            int a=s*(85+int(grain(n,s)%14)),b=-50+n*13;
            ridge(a,b,20,22+n%4*5,-s*4);
            if(n%2==0)monument(a,b,10,47+n%3*11,1);
        }
    }
    // Triple entrance and tall detached belfry, bridge to the roof.
    monument(-142,28,15,78,2);monument(98,82,13,52,1);
    monument(132,31,15,94,1);monument(103,-44,15,75,0);
    for(int s:{-1,1}) {
        monument(35*s,110,16,54,3);
        monument(61*s,74,12,66,1);
        monument(61*s,-70,14,70,1);
        pillar(16*s,118,17,33,2);
        arch(27*s,117,22,9,15);
        for(int d=0;d<4;++d) {
            int a=s*(18+8*d);
            beam(a,116,49-d*3,a+s*4,108,64-d*3,p.rock,1);
        }
        for(int d=0;d<17;++d) {
            int x2=s*(17+d*3),y2=170+(d%4)*6;
            if(!alley(i,x2,y2))grave(x2,y2,5+int(grain(d,s)%5),s);
        }
    }
    arch(1,120,25,15,24);
    facade(1,103,24,44,38,true);
    if(!contains(0,18,160))return;
    // An octagonal, staggered shell. Four high windows and a broken
    // skylight leave the center of the pit in soft, indirect light.
    for(int b=-84;b<=111;++b)for(int a=-65;a<=65;++a) {
        int dx=abs(a+4),dy=abs(b-32);
        int d=max(dx,dy)+min(dx,dy)*2/5;
        if(b< -26) {
            if(dx<29&&b>-82) {
                int top=26+(28-dx)/3;
                post(a,b,top,top+1,p.rock);
                if(dx==28)post(a,b,-5,top,p.wall);
            }
            continue;
        }
        if(d>62)continue;
        int z=68-d/3;
        if(d>=55) {
            bool gate=dx<=13||dy<=7;
            int low=min(0,level(a,b));
            if(!gate)post(a,b,low,z-2,d%4?p.wall:p.rock);
            else post(a,b,34,z-2,p.wall);
            if(d==57&&(a+2*b)%14==0)post(a,b,z,z+7,p.edge);
        }
        bool slit=(abs(dx-dy)<=1)&&d>28&&d<=46;
        if(d<9||slit)continue;
        post(a,b,z-2,z,d%10<=1?p.wall:p.rock);
        if(a==-4||b==32||dx==dy)post(a,b,z-5,z,p.edge);
    }
    for(int n=0;n<12;++n) {
        double a=n*.5235987756;
        int u=-4+int(49*std::sin(a)),v=32+int(49*std::cos(a));
        int k=-4+int(12*std::sin(a)),l=32+int(12*std::cos(a));
        pillar(u,v,0,50,2);
        beam(u,v,48,k,l,62,glaze(p.edge,p.rock),1);
        if(n%3)screen(u,v,21,4,19,(n/3)%2==1,0x736b5b);
        if(n%2==0)tapers(u,v,1,5);
    }
    for(int r:{9,14,21,23})disk(-4,56,-1,r,1,glaze(p.wall,bone),1,BlockRoad);
    // Wrapped smith's arcade and Handmaid alcove. Three overhead cross
    // frames hold a displaced bellows, ironwork and soot-darkened tools.
    for(int s:{-1,1}) {
        for(int j=0;j<4;++j) {
            int v=-31-j*14;
            arch(16*s,v,0,7,14,true);
            tapers(18*s,v,0,j+3);
            if(j%2)light(13*s,v,5);
        }
        box(s*12,-69,0,2,3,4,glaze(slate,iron));
        beam(10*s,-67,4,13*s,-67,10,timber);
        post(10*s,-68,-2,9,iron);
        post(8*s,-67,2,10,brass);
        if(s>0) {
            box(27,-13,0,2,9,4,timber);
            box(25,-11,4,1,3,1,oak);tapers(26,-15,4,9);
        }
    }
    box(-7,-76,0,2,2,3,timber);
    box(-7,-76,3,3,1,2,iron);
    beam(-5,-76,4,-2,-76,5,slate);
    for(int j=0;j<6;++j)beam(-14+4*j,-81,0,-10+4*j,-81,8+j%3,iron);
    for(int j=0;j<3;++j)rib(0,-44-j*14,0,18,16);
    light(-6,-75,5);
    for(int b=-54;b<=32;++b) {
        post(79,b,5,24,p.wall);post(80,b,24,26,p.edge);
        if(b%12==0)arch(78,b,0,6,14,true);
    }
    for(int n=0;n<5;++n) {
        int x=-30+n*13,y=14+abs(n-2)*6;
        arch(x,y-10,7,7,n==2?31:22);
        for(int d:{-1,1}) {
            post(x+6*d,y-2,1,25,p.rock);
            post(x+6*d,y-2,25,32,p.wall);
            dot(x+6*d,y-2,33,brass);
            tapers(x+5*d,y+3,0,7);
        }
    }
    for(int y=12;y<52;y+=9)beam(-53,y,27,-33,y,27,oak,1);
}

// A drake settled over a parapet. The living one is a separate creature
// stationed at the head of this route. This collapsed one is weight on
// the masonry, with a snaking neck and two broken fingers on the far side.
void Plan::ley(int x,int y,int sign) {
    if(!contains(x,y,64))return;
    int z=i==2?31:level(x,y)+4;
    const RGB skin=i==14?0x583f39:0x685d50;
    for(int j=-22;j<=30;++j) {
        int u=x+sign*j,v=y+int(std::sin(j*.095)*5),h=z+7-abs(j)/5;
        int r=max(2,7-abs(j)/4);
        for(int a=-r;a<=r;++a) {
            int b=int(std::sqrt(double(r*r-a*a)));
            post(u,v+a,h-b,h+b,glaze(skin,p.rock));
            if((j+50)%3==0)dot(u,v+a,h+b,skin);
        }
        if(j%4==0)beam(u,v,h+r,u+sign*3,v,h+r+5,bone);
        if(abs(j)>8&&j%4==0) {
            beam(u,v+2,h,u+sign*4,v+7,h-3,bone);
            beam(u+sign*4,v+7,h-3,u+sign*7,v+8,h-9,p.rock);
        }
    }
    for(int s:{-1,1})for(int j=0;j<38;++j) {
        int u=x+int(j*.58)*sign,v=y+j*s;
        int top=z+j/3+8;
        beam(u,v,top,u+sign*(28-j/2),v,top-3-j/4,j%8==0?bone:glaze(skin,p.rock));
        if(j%8==0)beam(u,v,top+1,u+sign*(40-j/2),v-4*s,top-6-j/4,skin,1);
    }
    box(x-26*sign,y-4,z+1,5,4,6,skin);
    box(x-32*sign,y-4,z,4,3,3,glaze(skin,slate));
    for(int s:{-1,1}) {
        beam(x-25*sign,y-4+s*2,z+7,x-18*sign,y-4+s*6,z+14,bone,1);
        dot(x-29*sign,y-4+s*4,z+5,0x252331);
        for(int j=0;j<6;++j)post(x-(29+j)*sign,y-4+s*3,z-2+j%2,z,bone);
    }
}
void Plan::dragonWall() {
    // Look over parapets into the converging High Wall and the nearer
    // cathedral. Each terrace backs onto a lower route plus its skyline.
    for(int j=0;j<8;++j) {
        int u=j==1?-184:-271+j*55,v=j==1?342:328-j*9;
        monument(u,v,10+j%3*3,35+int(grain(j,7)%41),j%3?1:0);
    }
    for(int n=0;n<5;++n) {
        int u=212+n*17;
        monument(u,151-n*55,13+n%2*3,78+n*11,n%2?1:2);
        if(n) {
            bias=level(u,151-n*55);
            colonnade(u-8,178-n*55,9,3,37,true,n==3);
            bias=0;
        }
    }
    monument(-245,293,19,65);monument(-119,268,13,43);
    monument(-144,197,19,58);monument(-287,164,19,42,3);
    monument(-196,101,17,61,1);monument(-61,106,22,53,1);
    monument(15,168,13,69,1);monument(130,118,15,72);
    monument(148,70,21,84,2);
    monument(106,-43,16,52,1);monument(201,-11,23,78,1);
    chapel(-12,-187,51,59,77);
    for(int s:{-1,1}) {
        monument(s*56,-124,16,96,1);
        monument(s*55,-228,17,104,1);
        for(int k=0;k<5;++k)ridge(188*s,24-k*44,18,49+k*8,-s*8);
    }
    fence(-227,307,-125,284,4,true);
    fence(-108,286,-45,261,4,true);
    fence(-57,70,39,92,4,true);
    for(int j=0;j<11;++j) {
        int x=-146+j*8,y=221-j*2;
        if(j%3)grave(x,y,6,j%3);
        box(x,y,14,1,1,14,p.wall);
    }
    // The detour beneath the wyvern has two visible floors, murder
    // holes, side bars and a deep room ending in a single cell.
    for(int s:{-1,1})for(int j=0;j<7;++j) {
        int px=-202+11*s,py=88+j*12;
        pillar(px,py,-5,38,2);
        post(px,py,34,38,p.edge);
        if(j%2==0)light(px-s*2,py,6);
    }
    for(int t=-11;t<12;++t) {
        int x=-152+t;
        post(x,89,-8,12,p.wall);
        if(abs(t)>4&&t%2==0)post(x,113,-4,10,iron);
        box(x,103,12,0,13,3,p.rock);
    }
    cages(-161,97,-3,2,false);
    // The resting drake lies against the rampart, with its head
    // at the west bend and the broken wing visible above the paving.
    for(int x=-132;x<=-68;++x)for(int y=107;y<=128;++y) {
        post(x,y,min(level(x,y),22),26,glaze(p.wall,p.rock));
        if(y==127&&x%9< -4)post(x,y,27,30,p.wall);
    }
    ley(-101,116,1);
    // Fountain court, swept golden leaves, two ruined wings and a deep
    // route to the cell across from the first living drake.
    for(int a=-8;a<=8;++a)for(int b=-8;b<=8;++b) {
        int d=a*a+b*b;
        int x=-18+a,y=94+b;
        if(d<72)post(x,y,min(-3,level(x,y)),d>54?4:2,d>54?p.wall:0x465368);
    }
    pillar(-18,94,2,11,2);niche(-18,94,11,7,false);
    for(int n=0;n<190;++n) {
        int x=-84+int(grain(n,79)%154),y=27+int(grain(n,89)%99);
        if(alley(i,x,y))continue;
        int h=level(x,y);
        dot(x,y,h,n%3?0xb78639:0xbd9643,BlockLeaves);
    }
    for(int k=0;k<5;++k) {
        int y=-105-k*42;
        arch(114,y,level(114,y),19,24,false,k==1);
        for(int s:{-1,1}) {
            int x=114+s*(24+k%2*6);
            pillar(x,y,level(x,y),53,3);
            beam(x,y,45,x+13*s,y,68,p.wall,1);
        }
    }
}
