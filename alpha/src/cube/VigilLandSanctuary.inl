// The fire sits south of the roof lantern. The winding steps meet
// above a lower vaulted throat which leads on to the smith's aisle.
void Plan::sanctuary() {
    const RGB dark=glaze(iron,p.rock),lintel=glaze(p.wall,p.edge);
    for(int y=-21;y<=111;++y)for(int x=-70;x<=63;++x) {
        int u=abs(x+4),v=abs(y-39);
        int r=max(u,v)+min(u,v)*2/5;
        if(r>62)continue;
        const int top=68-r/3;
        if(r>=55) {
            const bool opening=u<=12||(v<=9&&y<49)||(y<4&&u<26);
            post(x,y,opening?34:min(0,level(x,y)),top,r%4?p.wall:p.rock);
            if(r==55)for(int k:{17,35,42})post(x,y,k,k+1,lintel);
            if(r==57&&(x+2*y)%14==0)post(x,y,top,top+7,p.edge);
        }
        // Ribbed funnel and narrow, dusty skylights. The inner
        // clerestory is above both the upper stair and the thrones.
        if(r<9||(abs(u-v)<=1&&r>28&&r<=46))continue;
        post(x,y,top-2,top,r%9<=1?p.wall:p.rock);
        if(x==-4||y==39||u==v)post(x,y,top-5,top,p.edge);
    }
    for(int n=0;n<16;++n) {
        double a=n*.39269908169;
        int x=-4+int(50*std::sin(a)),y=39+int(50*std::cos(a));
        int tx=-4+int(10*std::sin(a)),ty=39+int(10*std::cos(a));
        if(n==0||n==8) {
            // Both entrances lie on the axis. Split the ring columns
            // around these doorways instead of cutting off their feet.
            int width=n?12:14;
            int crown=n?23:39;
            for(int s:{-1,1}) {
                int px=x+s*width;
                pillar(px,y,0,51,2);
                beam(px,y,crown-8,x,y,crown+4,lintel,1);
                beam(px,y,49,tx,ty,62,glaze(p.edge,p.rock),1);
                if(!n) {
                    post(px-s*3,y,7,17,p.wall);
                    light(px-3*s,y,18);
                }
            }
            continue;
        }
        int b=level(x,y);
        pillar(x,y,min(0,b),50-min(0,b),2);
        beam(x,y,49,tx,ty,62,glaze(p.edge,p.rock),1);
        if(n%4==0)continue;
        screen(x,y,28,4,14,abs(x+4)>abs(y-39),0x77685c);
        if(y<73) {
            int nx=-4+int(50*std::sin(a+.39269908169));
            int ny=39+int(50*std::cos(a+.39269908169));
            if(n!=15&&!(y<0&&abs(x+4)<24)) {
                int mx=(x+nx)/2,my=(y+ny)/2;
                for(int z:{18,36}) {
                    beam(x,y,z,mx,my,z+7,lintel,1);
                    beam(nx,ny,z,mx,my,z+7,lintel,1);
                }
            }
        }
    }
    // Set-back side galleries, broken balustrades and support ribs.
    // The west arm joins the timber girders beneath the crow's nest.
    for(int s:{-1,1}) {
        int x=-4+40*s;
        for(int y=4;y<76;++y) {
            int z=level(x,y);
            int h=26+(y<16?2:0);
            for(int a=-5;a<=5;++a) {
                post(x+a,y,h,h+1,(a==-5*s)?p.edge:p.wall);
                if(a==-5*s&&y%13<10)post(x+a,y,h+2,h+3+int(y%4==0),p.wall);
            }
            if(y%14==4) {
                pillar(x,y,min(0,z),h+1-min(0,z),2);
                beam(x,y,h-6,x,y+7,h-1,lintel,1);
                beam(x,y+14,h-6,x,y+7,h-1,lintel,1);
            }
        }
        for(int y:{9,25,41,57}) {
            int a=-4+s*31;
            beam(a,y,23,x,y,28,p.rock,1);
            beam(a,y,22,x,y,26,p.wall);
        }
        // Outer vault bears the arcade running behind the throne backs.
        for(int j=0;j<3;++j) {
            int x1=-4+s*(13+13*j),y=4+5*j;
            arch(x1,y,7,7,25-j*3);
            for(int v:{-1,1}) {
                post(x1+v*6,y,9,38-j*3,dark);
                post(x1+v*6,y,38-j*3,40-j*3,p.wall);
            }
        }
    }
    for(int y=12;y<52;y+=9)beam(-53,y,27,-33,y,27,oak,1);
    beam(-47,38,0,-47,38,28,timber,1);
    beam(-47,38,28,-35,38,28,timber,1);
    light(-44,25,18);
    light(-38,34,17);
    // Warm alcoves light the archway below the throne.
    for(int y:{2,17,32})for(int s:{-1,1}) {
        int x=-4+s*7;
        post(x,y,0,14,lintel);
        beam(x,y,10,-4,y,14,y==32?lintel:p.wall);
        box(x+s,y+1,8,1,0,2,dark);
        dot(x+s,y+1,10,wax);
        light(x+s,y+1,11);
    }
    // The entrance to the merchant passage is under the central seat.
    // Build both abutments before the separate lower surface is cut.
    for(int y=6;y<=33;++y) {
        for(int s:{-1,1}) {
            int x=-4+s*6;
            post(x,y,0,13,y%5?p.wall:dark);
            if(y%6==3)post(x,y,0,12,lintel);
        }
    }
    for(int u=-7;u<=7;++u) {
        int z=12-abs(u)/2;
        post(-4+u,33,z,13,abs(u)<2?brass:lintel);
    }
    // Lower forge vault, side niches and the hidden passage behind the
    // furnace. The flue continues to the surface through the vault.
    for(int y=-90;y<=2;++y) {
        int half=y< -48?19:y< -30?14:28;
        for(int x=-half;x<=half;++x) {
            int roof=23+(y< -48?8:0)+(half-abs(x))/3;
            if(abs(x)==half)post(x,y,1,roof,y%7?p.wall:dark);
            post(x,y,roof,roof+2,abs(x)%6?dark:lintel);
            if(y%13==0)post(x,y,roof-2,roof,lintel);
        }
        if(y%13==0)for(int s:{-1,1}) {
            pillar(s*(half-1),y,0,25,1);
            beam(s*(half-1),y,20,0,y,26,p.wall,1);
        }
    }
    for(int s:{-1,1}) {
        for(int j=0;j<3;++j) {
            int y=-9-13*j;
            int x=s>0?28:-23;
            niche(x,y,4,12,j==1);
            arch(x,y,4,6,11,true);
        }
        for(int y:{-61,-73,-85}) {
            pillar(s*16,y,6,21,1);
            beam(s*16,y,23,0,y,30,timber,1);
        }
        for(int y=-77;y<22;++y) {
            post(s*77,y,2,26,p.wall);
            post(s*77,y,27,29,lintel);
            if(y%14==0)arch(s*76,y,4,7,18,true);
        }
    }
    for(int x=-29;x<=25;++x) {
        post(x,-84,1,30,x%5?glaze(p.rock,timber):p.wall);
        post(x,-95,1,32,x%7?p.wall:p.rock);
        for(int y=-95;y<=-81;++y)post(x,y,28,31,p.rock);
    }
}

// Human-scale seats use fitted voxel furniture around the pedestal
// carrying the seated actor. The four monumental thrones are carved
// in the gallery masonry, each with its own emblem and proportions.
void Plan::shrineFurniture() {
    const RGB basalt=glaze(p.rock,iron),carved=glaze(p.wall,p.edge);
    for(int k=0;k<4;++k) {
        const auto start=runs.size(),firstWick=wicks.size();
        const auto q=throne(k);
        const int x=q.x,y=q.y-5,z=throneRise(k);
        // Pine Wolf relief and matched blades, a slim gold reliquary,
        // a giant's iron seat, then the towering empty high throne.
        const int w=k==2||k==3?5:4,h=k==3?26:k==2?18:k==1?16:12;
        const RGB body=k==1?glaze(p.wall,brass):k==2?basalt:k==3?glaze(p.wall,ash):p.rock;
        const RGB trim=k==0?glaze(ash,slate):k==2?glaze(p.edge,iron):brass;
        for(int a=-w-1;a<=w+1;++a)for(int b=-3;b<=3;++b)
            post(x+a,y+b,level(x+a,y+b),z-2,body);
        for(int j=0;j<3;++j) {
            box(x,y,z-2+j,w+1-j,3-j,1,j%2?carved:body);
            box(x,y-1,z+1+j,w-1,2,1,body);
        }
        const int seat=z+(k==2?6:4);
        box(x,y-1,z+3,w,2,seat-z-2,body);
        box(x,y,seat,w-2,1,1,k==2?iron:p.banner);
        for(int j=-w;j<=w;++j) {
            int crown=seat+h-abs(j)*(k==3?2:1);
            post(x+j,y-3,z-2,crown,body);
            post(x+j,y-2,seat+1,crown-2,abs(j)==w-1?trim:body);
            if(k==3||k==1)post(x+j,y-1,seat+1,seat+h/2,k==3?p.banner:0x72533b);
            dot(x+j,y-2,crown-1,trim);
            post(x+j,y-3,crown,crown+(j==0?3:1),trim);
        }
        for(int a=1-w;a<w;++a) {
            int rise=seat+1+abs(a)%2;
            post(x+a,y+2,z,rise,(a%3)?body:carved);
            dot(x+a,y+2,z,trim);
            dot(x+a,y+2,rise,abs(a)==w-1?trim:carved);
            if(a%2==0)dot(x+a,y+2,z+2,basalt);
            dot(x+a,y+1,seat+1,(a+w)%2==0?trim:carved);
        }
        for(int s:{-1,1}) {
            int a=x+s*w;
            post(a,y-3,z-1,seat+h,body);
            post(a,y-3,seat+h,seat+h+2,trim);
            box(a-s,y,seat,0,2,3,body);
            box(a-s,y,seat+3,0,2,1,trim);
            if(k==0) {
                beam(x+3*s,y+1,seat+3,x-3*s,y+1,seat+10,trim);
                beam(x+3*s,y,seat+5,x+s,y+2,seat+3,brass);
            } else if(k==1) {
                beam(a-s,y,seat+5,x,y,seat+14,brass);
                post(a-s,y,seat+4,seat+7,trim);
            } else if(k==2) {
                beam(a+s,y+1,seat-2,a+s*2,y-2,seat+10,iron,1);
                beam(a+s*2,y-1,seat+9,a-s,y-2,seat+6,trim);
            } else {
                beam(a,y-2,seat+h-2,x,y-1,seat+h+3,carved);
                beam(a-s,y-2,seat+h-1,x,y-1,seat+h+6,brass);
            }
            int u=x+s*(w-1);
            for(int j=0;j<3;++j) {
                int v=y+3-j;
                if(abs(u+4)<=5&&v>=30)continue;
                int b=level(u,v),n=1+int(grain(u,v)%3);
                post(u,v,b,b+n-1,wax);dot(u,v,b+n,candle);
                if(!j)light(u,v,b+n+1);
            }
        }
        if(k==1)for(int n=0;n<4;++n) {
            int a=seat+6+n;
            dot(x+n,y,a,brass);dot(x-n,y,a,brass);
            dot(x+n,y,seat+12-n,brass);dot(x-n,y,seat+12-n,brass);
        }
        if(k==3)for(int b=6;b<20;b+=4) {
            dot(x,y,seat+b,brass);
            dot(x-1,y,seat+b-1,brass);dot(x+1,y,seat+b-1,brass);
        }
        if(k==2) {
            // The giant's side throne faces across the bowl. The
            // rising walkway is now clear behind the other two seats.
            const auto turn=[&](auto &r) {
                int dx=r.x-q.x,dy=r.y-q.y;
                r.x=short(q.x+4-dy);
                r.y=short(q.y+dx);
            };
            for(auto j=start;j<runs.size();++j)turn(runs[j]);
            for(auto j=firstWick;j<wicks.size();++j)turn(wicks[j]);
            for(int b=-6;b<=6;++b)for(int a=6;a<=12;++a)
                post(q.x+a,q.y+b,min(0,level(q.x+a,q.y+b)),z-2,basalt);
        }
    }
    const auto dwarf=npc(1,5);
    dot(dwarf.x,dwarf.y,9,basalt);
    for(int s:{-1,1}) {
        int x=dwarf.x+3*s;
        post(x,26,8,18,carved);post(x,26,19,21,brass);
        beam(x,26,18,dwarf.x,26,21,brass);
        post(x,27,9,11,wax);dot(x,27,12,candle);light(x,27,13);
    }
    const auto maid=npc(1,4);
    dot(maid.x,maid.y,4,0x432727);
    box(27,-15,3,1,6,2,timber);
    box(27,-15,5,1,6,1,oak);
    for(int n=0;n<5;++n) {
        int y=-18+2*n;
        post(27,y,6,6+n%2,n%2?slate:0x906343);
        dot(27,y,7+n%2,n%2?brass:bone);
    }
    for(int n=0;n<3;++n) {
        int y=-19+n*5;
        post(26,y,6,6+n%2,wax);dot(26,y,7+n%2,candle);light(26,y,8+n%2);
    }
    // A fitted anvil stands to the smith's right, opposite the
    // quenching trough. The low hearth wall is faced with dark stone.
    box(5,-68,7,1,3,2,timber);
    for(int y=-70;y<=-66;++y)dot(5,y,8,0x4e6877);
    for(int s:{-1,1}) {
        int u=13*s;
        beam(u,-78,16,u,-64,16,iron);
        for(int j=0;j<5;++j) {
            int y=-77+j*3;
            post(u,y,11+j%3,16,iron);
            dot(u,y,10+j%3,j%2?oak:brass);
            beam(u,y,11+j%3,u-s,y,13+j%3,iron);
        }
        for(int y:{-78,-65})post(u,y,8,16,oak);
        box(s*9,-79,8,1,2,11,basalt);
        post(s*7,-76,8,14,iron);dot(s*7,-76,15,brass);
        beam(s*8,-76,16,0,-76,23,iron,1);
    }
    box(0,-79,7,7,2,3,p.rock);
    for(int j=0;j<8;++j)box(0,-79,17+j,7-j/2,2,1,j%3?slate:iron);
    box(0,-79,24,3,2,24,p.rock);
    for(int x=-6;x<=6;++x) {
        int a=abs(x);
        post(x,-79,10,17,glaze(0x542421,iron));
        post(x,-78,14-a/2,17,basalt);
        if(a>=4) {
            post(x,-78,9,15,a==4?iron:p.rock);
            post(x,-77,9,14,basalt);
            dot(x,-77,15,carved);
        } else {
            dot(x,-78,10,a%2?0xbb3b20:0xee8426);
            dot(x,-77,10,(a%2)?0x64221a:0x392320);
            if(a%2==0)post(x,-78,11,11+int(a==0),0xbf3c16);
        }
        if(x%2==0)post(x,-77,16,17,iron);
    }
    for(int x:{-3,0,3})light(x,-77,11);
    for(int s:{-1,1})for(int j=0;j<3;++j) {
        int x=-4+s*(33+j*3),y=42+j*7,h=level(x,y);
        if(abs(x+41)<6||h>14||protectedWalk(x,y))continue;
        post(x,y,h,h+1,j==1?basalt:carved);
        dot(x,y,h+2,wax);light(x,y,h+3);
    }
    for(int x=6;x<=10;x+=2) {
        post(x,-74,8,13,glaze(ash,iron));dot(x,-74,14,brass);
        beam(x-1,-74,13,x+1,-74,13,iron);
    }
}
