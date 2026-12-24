// Details that cross the original building footprints. Work before the
// final road carve. In particular, do not insert rocks after clearance.
void Plan::dress() {
    const bool winter=i==9 || i==10 || i==21 || i==22 || i==23;
    if(i!=1 && i!=20 && i!=29) {
        // Split the broad fire terraces into worn approaches. The darker
        // plate edges follow the shape of each ridge and its stair nosing.
        for(int y=42;y<64;++y)for(int x=-24;x<=24;++x) {
            int t=trail(i,y),u=abs(x-t),z=level(x,y);
            if(y>=49 && y<=62 && abs(abs(x)-12)<7)continue;
            if(u>16 && grain(x/3,y/3)%4)continue;
            const bool edge=z!=level(x,y+1);
            if(!edge&&grain(x,y,i)%9)continue;
            auto base=winter?glaze(p.edge,p.ground):p.ground;
            dot(x,y,z-1,glaze(base,edge?p.wall:p.rock,edge?2:1),winter?BlockSnow:BlockRoad);
        }
    }
    switch(i) {
    case 0:case 17:
        for(int s:{-1,1}) {
            // Ranks rise toward the ridge, leaving the stone door visible.
            for(int j=0;j<12;++j) {
                int x=s*(9+2*j),y=-82+j*2;
                int z=level(x,y);
                if(court(x,y))continue;
                for(int n=0;n<3;++n) {
                    int u=x+s*n*2,v=y-n*3;
                    box(u,v,z,1,1,n+1,glaze(p.wall,p.rock));
                    post(u,v,z+n+1,z+n+3+j%3,p.wall);
                    dot(u,v,z+n+4+j%3,p.edge);
                    if(n==0)dot(u,v+1,z+2,iron);
                }
            }
            for(int j=0;j<12;++j) {
                int x=s*(24+j%5*2),y=-12+j*4;
                if(!alley(i,x,y)) {
                    box(x,y,level(x,y),1,1,1,p.rock,BlockRock);
                    if(j%3==0)grave(x,y,3+j%4,-s);
                }
            }
            if(i==17)for(int y:{-69,-56,-31,-22}) {
                int x=s*(abs(y+48)>15?28:33);
                tapers(x,y,0,5);
                light(x,y,3);
            }
        }
        // Fine reeds and shells retained as flat, walkable wet marks.
        for(int y=-75;y<=-21;++y)for(int x=-26;x<=26;++x) {
            int d=x*x+sq(y+48);
            if(d<13*13 || d>26*26 || abs(x+(y+48)/3)<4)continue;
            unsigned fleck=grain(x,y,8);
            if(fleck%4==0)dot(x,y,-1,i==0?0x455768:0x2c314f,BlockRock);
            else if(fleck%13==0)dot(x,y,-1,i==0?0x898265:0x4d4b51,BlockRock);
        }
        break;
    case 1:
        // Each seat has a crown or plume on the back, visible from the
        // hearth even when the traveler is shorter than the candles.
        for(int n=0;n<5;++n) {
            const int x=-30+n*13,y=14+abs(n-2)*6;
            const int h=n==2?23:n==0?10:13+n%3;
            const int z=level(x,y)+h;
            for(int a=-2;a<=2;++a) {
                post(x+a,y,z-3,z+1-abs(a),glaze(iron,brass,n%3+1));
                if((n==0&&a!=0) || (n==1&&a%2) || (n==2&&abs(a)<=1) ||
                   (n==3&&abs(a)==2) || n==4)
                    post(x+a,y,z+2-abs(a),z+3-abs(a)+int(a==0),brass);
            }
            dot(x,y+1,z-1,n==2?ruby:candle);
        }
        beam(-47,39,9,-47,39,30,timber,1);
        post(-35,39,0,30,timber);
        beam(-47,39,29,-35,39,29,timber,1);
        light(-44,25,18);
        light(-38,34,17);
        break;
    case 2:
        // Put the forge up against the wall, past the pickup shelf.
        box(75,-23,0,3,1,3,timber);
        box(75,-23,3,2,1,1,iron);
        box(74,-23,4,1,1,1,iron);
        box(75,-23,5,3,1,1,slate);
        beam(71,-23,5,68,-23,6,slate);
        light(78,-21,5);
        // The banner is raised on a balcony looking past the gatehouse.
        // Hold the vaulted opening over a chipped parapet, not the road.
        arch(19,-82,0,6,13);
        for(int s:{-1,1}) {
            int x=19+s*5;
            pillar(x,-86,0,8,1);
            standard(x,-85,11,s);
            light(x,-84,6);
            beam(x,-80,0,x,-89,0,p.edge);
        }
        for(int x=14;x<=24;++x) {
            post(x,-89,min(0,level(x,-89)),x%5?0:1,p.wall);
            dot(x,-89,x%5?1:2,p.edge);
        }
        for(int s:{-1,1}) {
            niche(s*18,-80,0,11,true);
            for(int y=-70;y<=-23;y+=13)lamp(s*33,y,5);
        }
        break;
    case 3:
        for(int s:{-1,1}) {
            colonnade(s*19,-85,6,3,12,false);
            tapers(s*13,-82,0,5);
            light(s*7,-81,4);
        }
        // Keep the cracked exit broad enough to recognize from the rim.
        arch(41,-20,0,6,7);
        for(int s:{-1,1})lamp(41+s*5,-25,4);
        break;
    case 4:
        for(int s:{-1,1}) {
            pillar(s*20,-77,0,s>0?14:9,2);
            beam(s*20,-77,9,s*9,-82,16,p.wall,1);
            for(int k=0;k<9;++k) {
                int x=s*(18+k*2),y=-78+k;
                box(x,y,0,1,1,2+k%3,k%3?p.rock:p.wall);
            }
        }
        break;
    case 5:
        for(int s:{-1,1}) {
            for(int j=0;j<4;++j) {
                int y=-66+j*13;
                post(s*32,y,0,13,iron);
                beam(s*30,y,12,s*34,y,12,brass);
                post(s*32,y,14,17,p.edge);
                tapers(s*32,y+2,0,3);
            }
            grave(-54+s*8,54,4,-s);
            tapers(-54+s*8,55,0,5);
        }
        break;
    case 6:
        for(int j=0;j<4;++j) {
            box(0,-83+j,j,21-j*3,1,1,p.wall);
            tapers(0,-82+j,j+1,37-j*5);
        }
        niche(0,-83,4,14,true);
        for(int s:{-1,1})for(int n=0;n<5;++n) {
            int x=s*33,y=-71+n*12;
            box(x,y,0,1,5,1,p.rock);
            for(int k=-4;k<=4;++k)if(k%3)dot(x,y+k,1,candle);
            if(n%2==0)light(x,y,3);
        }
        break;
    case 7:
        // The aboveground stair is seen beyond three staggered crypt
        // arches. Never allow a side gap to look out at empty sky.
        for(int s:{-1,1}) {
            post(s*8,-90,0,23,p.rock);
            box(s*17,-91,0,8,2,17,p.rock);
            box(s*12,-90,17,12,1,5,p.wall);
            lamp(s*8,-87,6);
        }
        break;
    case 8:
        // Stop the coast before the approach from the Catacombs. Its
        // first rank was too far east and crossed the guard shoulders.
        for(int j=0;j<8;++j) {
            int x=-67+7*j;
            rock(x,-101,6,12+j%4*5,-4);
            if(j%3==0)post(x,-97,0,7,p.rock);
        }
        for(int s:{-1,1})for(int j=0;j<6;++j)
            beam(s*(35+j),-56+j*3,1,s*(25+j),-59+j*3,12+j,p.rock,1);
        break;
    case 9:case 10:
        for(int s:{-1,1}) {
            screen(s*14,-80,3,5,24,false,0xd8eaff);
            light(s*13,-79,11,true);
            for(int j=0;j<3;++j) {
                int x=s*(18+6*j);
                pillar(x,-78,0,14+j*5,1);
                post(x,-78,14+j*5,17+j*5,p.edge);
            }
        }
        break;
    case 11:
        for(int s:{-1,1})for(int row=0;row<4;++row) {
            int x=s*(18+row%2*5),y=-72+row*15;
            cages(x,y,2,2,false);
            beam(x,y,8,x+s*9,y,8,timber);
            post(x+s*9,y,0,9,timber);
        }
        break;
    case 12:
        for(int side:{-1,1})for(int j=0;j<10;++j) {
            int x=side*(33+j%3),y=-73+j*5;
            box(x,y,0,1,2,1+j%3,p.rock);
            if(j%2==0)tapers(x,y,1+j%3,5);
        }
        break;
    case 13:
        for(int s:{-1,1})for(int k=0;k<4;++k) {
            int y=-70+14*k;
            for(int j=-3;j<=3;++j)
                post(s*32,y+j,8+abs(j),20,abs(j)==3?brass:p.banner);
            beam(s*32,y-4,21,s*32,y+4,21,brass);
            if(k%2==0)light(s*32,y,8);
        }
        break;
    case 14:
        for(int s:{-1,1})for(int j=0;j<13;++j) {
            int y=-74+4*j;
            post(s*32,y,0,1+j%3,p.rock);
            if(j%4==0)standard(s*34,y,13,s);
        }
        break;
    case 15:
        for(int s:{-1,1})for(int j=0;j<5;++j)
            tapers(s*(15+j*4),-79-j,0,5);
        break;
    case 16:
        for(int s:{-1,1}) {
            for(int j=0;j<13;++j) {
                int y=-77+j*5,x=s*(34+int(grain(s,j)%4));
                beam(x,y,14,x-s*3,y+4,0,0x4d4337,1);
                if(j%3==0)foliage(x+s*4,y,16,0x526040);
            }
            foliage(s*29,34,15,0x607452);
            light(s*17,33,5,true);
        }
        break;
    case 18:
        for(int s:{-1,1}) {
            // The cross aisle cut the foot from a colonnade. Carry the
            // original pier on twin corbels clear of the cart route.
            for(int d:{-1,1}) {
                pillar(s*50,18+d*7,level(s*50,18+d*7),14,1);
                beam(s*50,18+d*7,10,s*50,17,14,p.wall,1);
            }
            box(s*50,17,13,1,5,2,p.edge);
        }
        break;
    case 19:
        for(int s:{-1,1})for(int n=0;n<4;++n)
            rock(s*(7+n*10),-90,8,7+n*2,4*s,true);
        break;
    case 20:
        for(int s:{-1,1}) {
            light(s*5,-19,3);
            for(int j=0;j<10;++j) {
                int u=s*(13+j*3),v=-78+j+int(grain(j,s)%5)-2;
                int ht=2+int(grain(s,j)%6);
                int lean=s*(j%3);
                beam(u,v,0,u+lean,v-2,ht,iron);
                beam(u+lean-1,v-2,ht,u+lean+1,v-2,ht,glaze(iron,brass,j%4?1:2));
                dot(u+lean,v-2,ht+1,timber);
            }
        }
        break;
    case 21:case 22:
        for(int j=0;j<700;++j) {
            int x=int(grain(j,i)%52)-26,y=int(grain(i,j)%96)-61;
            if(scars(i,x,y))continue;
            if(grain((x+30)/5,(y+64)/5,i)%3==0)
                dot(x,y,level(x,y)-1,j%3?0xdbe1eb:0xabc9d9,BlockSnow);
        }
        break;
    case 23:
        screen(0,-84,3,5,17,false,0x9e8678);
        for(int s:{-1,1}) {
            pillar(s*7,-81,0,17,1);
            tapers(s*5,-78,0,8);
            lamp(s*8,-78,6);
            for(int k=0;k<4;++k) {
                int x=82+4*s,y=7+k*10;
                post(x,y,0,5,timber);
                dot(x,y,4,brass);dot(x,y,5,candle);
                if(k%2==0)light(x-s,y,6);
            }
        }
        break;
    case 24:
        for(int s:{-1,1}) {
            spire(s*16,-80,8,36,s*-23);
            beam(s*14,-79,3,s*4,-71,17,p.rock,2);
            box(s*22,-76,0,10,3,5,p.rock);
            int x=82+s*4;
            for(int j=0;j<4;++j) {
                int y=12+9*j;
                post(x,y,0,6,iron);
                box(x,y,3,0,1,1,brass);
                dot(x,y,4,candle);
                light(x-s,y,5);
            }
            beam(x,34,0,x,43,6,timber,1);
        }
        break;
    case 25:
        for(int s:{-1,1}) {
            beam(s*41,-71,20,s*8,-85,8,p.rock,2);
            beam(s*41,-71,18,s*23,-84,4,p.wall,1);
        }
        break;
    case 26:
        for(int s:{-1,1}) {
            tower(s*67,-77,10,37,true);
            arch(s*62,-74,0,12,15);
        }
        break;
    case 27:
        for(int s:{-1,1})for(int t=0;t<4;++t) {
            int x=s*33,y=-70+14*t;
            post(x,y,0,11,brass);
            beam(x,y,11,x+2*s,y,13,brass);
            beam(x,y,11,x-2*s,y,13,brass);
            post(x,y,12,15,candle);
            if(t%2==0)light(x,y,9);
        }
        break;
    case 28:
        // A connected rock skin over the dripstone rows is visible from
        // the western hoist. Keep the fissures over the wet basin narrow.
        for(int y=-85;y<=44;++y)for(int x=-49;x<=49;++x) {
            if(abs(x)>31 || y< -77 || y>0 || (y+82)%12<=5 || abs(x+10)<4) {
                int h=41+int(grain((x+48)/6,(y+96)/7)%4);
                post(x,y,39,h,glaze(p.rock,p.wall));
            }
        }
        for(int side:{-1,1}) {
            for(int y=-77;y<=41;y+=7) {
                int x=side*(44+int(grain(y,side)%5));
                beam(x,y,min(0,level(x,y)),x,y+2,41,p.rock,2);
            }
            light(10*side,34,6,true);
            for(int j=0;j<4;++j) {
                int x=-80+side*5,y=-30+6*j;
                post(x,y,0,3,p.wall);
                box(x,y,4,1,0,1,brass);
                post(x,y,5,6,0xd8bb86);
                dot(x,y,7,candle);
                light(x-side,y,7);
            }
        }
        // The final two rows form stepped buttresses above the mouth.
        // At y=40 the hoist observer can see underneath the whole return.
        for(int x=-45;x<=45;++x) {
            int drop=abs(x)/4+int(grain((x+60)/3,4)%4);
            post(x,43,36-drop,40,glaze(p.rock,p.wall));
            if(x%4==0)post(x,44,34-drop,38,p.rock);
        }
        break;
    case 29:
        // Partly buried ribs of the old capital punctuate the break
        // between two tower stumps. The central ash run stays level.
        for(int k=-4;k<=4;++k) {
            const int x=k*3,y=-87+abs(k),h=5+int(grain(k,127)%7);
            post(x,y,0,h,glaze(p.wall,ash,2));
            beam(x,y,h,x+2,y+1,h+2,p.wall);
            for(int a=1;a<=2;++a)post(x+a,y,0,h/2,glaze(p.edge,p.ground));
        }
        for(int side:{-1,1})for(int j=0;j<16;++j) {
            int x=side*(18+j*3),y=-80+int(grain(side,j)%14);
            if(court(x,y))continue;
            int h=1+int(grain(j,12)%4);
            box(x,y,0,2,1,h,glaze(p.rock,p.wall));
            if(j%5==0)beam(x,y,h,x+side*2,y,8,iron);
        }
        break;
    default:break;
    }
}
