// Round keeps, hollow, with an open entrance and a winding tread on the
// inside face. Arrowslits are actual apertures through two courses.
void Plan::tower(int x,int y,int r,int h,bool roof) {
    for(int u=-r-1;u<=r+1;++u) for(int v=-r-1;v<=r+1;++v) {
        int d=u*u+v*v;
        if(d<=sq(r) && d>=sq(r-2)) {
            const bool slit=(abs(u)<=1 || abs(v)<=1);
            post(x+u,y+v,-1,abs(u)<=2?-1:1,p.rock);
            for(int k=0;k<h;++k) {
                if(abs(u)<=2 && k<=7-abs(u)) continue;
                if(slit && k>=9 && k%10<4) continue;
                dot(x+u,y+v,k,k%10==8?p.edge:(k%10==7?p.rock:p.wall));
            }
        }
        if(d>sq(r+1) || d<sq(r-3)) continue;
        post(x+u,y+v,h-1,h+1,p.edge);
        if(((u+v+32)/4)%2) post(x+u,y+v,h+2,h+4,p.wall);
    }
    // Assign each column a single riser per turn. Overlapping solid slabs
    // leave unexpectedly tall lips at diagonals, especially on small drums.
    const int ring=r-4,steps=4*(ring-1);
    constexpr double tau=6.283185307179586;
    for(int u=-ring-2;u<=ring+2;++u) for(int v=-ring-2;v<=ring+2;++v) {
        const int d=u*u+v*v;
        if(d<sq(ring-2) || d>=sq(ring+2))continue;
        double angle=std::atan2(double(v),double(u));
        if(angle<0)angle+=tau;
        const int step=int(angle*steps/tau)%steps;
        for(int k=step;k<=h+2;k+=steps) {
            if(d>=sq(ring+1) && k>=h-4)continue;
            dot(x+u,y+v,k-1,k%6==0?p.edge:oak);
            if(k==0 || k==h+2)dot(x+u,y+v,k-1,brass);
        }
    }
    if(roof) {
        for(int k=0;k<=2*r;++k) disk(x,y,h+5+k,r+1-k/2,1,k%6==0?p.edge:p.banner,2);
        post(x,y,h+5+2*r,h+11+2*r,brass);
        dot(x,y,h+12+2*r,p.inlay);
    } else {
        standard(x+r,y,h+10,-1);
        light(x,y-r+1,h+2);
    }
}

void Plan::hall(int x,int y,int w,int l,int h,bool damaged,bool ice) {
    const auto roof=ice?0xadc7e8u:p.banner;
    for(int side:{-1,1}) {
        for(int k=-l;k<=l;++k) {
            const int u=x+side*w;
            const bool broken=damaged && side>0 && k>0;
            const int top=broken?max(1,h-k*2):h;
            if(abs(k)>2) post(u,y+k,0,top,k%5==0?timber:p.wall);
            if(!broken && (k%5==2 || k%5==-2)) post(u,y+k,3,6,ice?0x89dee8:candle);
            dot(u,y+k,top,oak);
        }
        for(int k=-w;k<=w;++k) {
            const int v=y+side*l;
            int top=h+w-abs(k);
            if(damaged && side>0 && k>0) top=max(1,h-2*k);
            if(abs(k)>2) post(x+k,v,0,top,k%5==0?timber:p.wall);
            else if(top>=8) post(x+k,v,7,top,oak);
            if(top>h) {
                dot(x+k,v,h,oak);
                if(abs(k)<3) post(x+k,v,h+1,min(top,h+4),k==0?iron:p.inlay);
            }
        }
        for(int k=0;k<=w+2;++k) {
            const int b=h+w-k;
            for(int d=-l-2;d<=l+2;++d) {
                if(damaged && side>0 && d>1 && k>1) continue;
                const int u=x+side*k,v=y+d;
                post(u,v,b,b+1,(k%4)?roof:p.rock);
                if(!damaged && ice && (d%3==0 || k==w+2)) {
                    post(u,v,b+2,b+3,0xe6f8ff,BlockSnow);
                    if(k==w+2 && d%2==0) post(u,v,b-1-int(grain(u,v)%5),b-1,0x9acbe9);
                }
                if(abs(d)==l+2) dot(u,v,b-1,timber);
            }
        }
    }
    if(damaged) {
        beam(x+1,y+3,h+w-1,x+w+3,y+l,0,timber);
        for(int k=1;k<=w;++k) box(x+k,y+4,0,0,2,k%3+1,k%2?oak:p.wall);
    }
    box(x-4,y-3,0,1,1,h+w+3,p.rock);
    box(x-4,y-3,h+w+3,2,2,1,p.edge);
    for(int v:{-1,1}) {
        box(x-4,y+v*3,0,1,0,1,oak);
        post(x-4,y+v*3,1,2,brass);
        light(x-4,y+v*3,3,ice);
    }
}

void Plan::tree(int x,int y,int h,bool pale) {
    const RGB trunk=pale?0xb6a9a0u:0x594236u;
    const int level=height(i,ways,x,y)-site.z;
    disk(x,y,level,2,5,trunk,0,BlockTree);
    beam(x,y,level+2,x+1,y-1,level+h,trunk,1,BlockTree);
    for(int k=0;k<6;++k) {
        const double a=k*1.047+double(grain(x,y)%10)*.1;
        const int u=int(7*std::cos(a)),v=int(7*std::sin(a));
        const int b=level+h-3+(k%3)*3;
        beam(x,y,level+2,x+u/2,y+v/2,level,trunk,0,BlockTree);
        beam(x+1,y-1,level+h-6,x+u,y+v,b,trunk,0,BlockTree);
        beam(x+u,y+v,b,x+u+1,y+v,b+3,trunk,0,BlockTree);
        if(pale && k%3==0) continue;
        for(int j=-2;j<=2;++j) {
            const RGB leaf=pale?(j>=1?0xa25e63u:0x79434bu):(j>=1?0x929346u:0x627547u);
            disk(x+u,y+v,b+4+j,5-abs(j),1,leaf,0,BlockLeaves);
        }
        if(!pale) for(int n:{-1,1}) post(x+u+3*n,y+v,b-4-int(grain(k,u)%4),b+3,0x717c43,BlockLeaves);
    }
}

void Plan::boat(int x,int y,bool crypt) {
    for(int k=-11;k<=11;++k) {
        int w=min(4,(12-abs(k))/2);
        int h=max(0,abs(k)-7);
        for(int a=-w;a<=w;++a) {
            int t=h+abs(a)/2;
            post(x+a,y+k,-1,t,crypt?p.rock:timber);
            if(abs(a)==w) post(x+a,y+k,t+1,t+2,crypt?bone:oak);
        }
        if(k%5==0 && abs(k)<8) box(x,y+k,3,w,0,1,crypt?brass:oak);
    }
    for(int s:{-1,1}) {
        beam(x+s*2,y-4,4,x+s*7,y+4,2,oak);
        box(x+s*7,y+4,2,1,2,1,crypt?bone:brass);
    }
    if(crypt) {
        box(x,y,4,1,4,2,p.wall);
        box(x,y-3,6,1,1,2,bone);
        light(x,y+9,7,true);
    }
}

void Plan::roads() {
    for(const auto &r:ways.d) {
        if(r.id<0) continue;
        auto x=[&](int f,int c){return f*r.dx-c*r.dy;};
        auto y=[&](int f,int c){return f*r.dy+c*r.dx;};
        arch(x(98,0),y(98,0),0,8,r.number==6?17:13,r.dy==0);
        for(int s:{-1,1}) {
            // A nine-wide gate seals the opening right up to the jambs.
            // Wings run along the crest outside the flanking stair returns.
            // The cable itself and the call plates remain on the open side.
            const int reach=bent(r,site.z)?23:16;
            for(int a=5;a<=reach;++a) {
                const int u=x(98,s*a),v=y(98,s*a);
                const int h=a<=7?11:max(3,10-(a-8)/2);
                post(u,v,height(i,ways,u,v)-site.z,h-1,p.wall);
                dot(u,v,h,p.edge);
                dot(u,v,1,p.rock);
                if(a%4==0)post(u,v,h+1,h+2,p.wall);
                if(a==5)post(u,v,2,9,iron);
            }
            const int c=s*11;
            pillar(x(98,c),y(98,c),0,17,1);
            post(x(98,c),y(98,c),17,21,p.banner);
            light(x(98,c),y(98,c),22,r.id==7 || r.id==6);
            // Engraved rosettes facing into the precinct match the next district.
            box(x(95,c),y(95,c),8,1,1,3,palettes[r.id].inlay);
            if(!bent(r,site.z)) {
                for(int f=103;f<=128;++f) {
                    const int z=stair(site.z,r,f,7)-site.z;
                    post(x(f,s*7),y(f,s*7),z,z+(f%5?1:3),f%5?p.wall:p.edge);
                }
                continue;
            }
            for(int f=104;f<128;++f) {
                const int z=stair(site.z,r,f,20)-site.z;
                post(x(f,s*20),y(f,s*20),z-1,z+1,p.wall);
                if(f==107 || f==122) light(x(f,s*20),y(f,s*20),z+2);
            }
            // Cut through the parapet only at the two landings.
            for(int f=108;f<124;++f) {
                const int z=stair(site.z,r,f,14)-site.z;
                post(x(f,s*14),y(f,s*14),z-1,z,p.edge);
            }
            if(!lift(r)) continue;
            // Latticed rail supports and cables follow the moving carriage.
            for(int f=98;f<=128;++f) {
                const int z=(sites[r.id].z-site.z)*(f-98)/60;
                const int u=x(f,s*5),v=y(f,s*5);
                post(u,v,z+12,z+13,iron);
                dot(u,v,z+14,f%3==0?brass:timber);
                if(f==102 || f==116) {
                    const int foot=height(i,ways,u,v)-site.z;
                    post(u,v,foot,z+15,iron);
                    box(u,v,z+14,1,1,2,brass);
                    light(u,v,z+16);
                }
            }
        }
        if(lift(r)) {
            box(x(98,0),y(98,0),-1,r.dx?3:4,r.dx?4:3,1,oak);
            for(int c=-4;c<=4;++c) {
                dot(x(101,c),y(101,c),-1,c%2?iron:brass);
                dot(x(95,c),y(95,c),-1,c%2?iron:brass);
            }
        }
    }
}

// The repeating three-part motif on the road appears at every working
// lamp, reliquary and pull chain. Leave the centre clear.
void Plan::fixtures() {
    if(i==1||i==13)stalls();
    for(int sign:{-1,1}) {
        const int x=sign*12,y=56;
        for(int a=-7;a<=7;++a) for(int b=-7;b<=7;++b) {
            int d=a*a+b*b;
            if(d>49) continue;
            const bool star=abs(a)+abs(b)<=4 && (a==0||b==0||abs(a)==abs(b));
            const RGB stone=glaze(p.wall,p.rock,int(grain(a/2,b/2)%3));
            dot(x+a,y+b,-1,d>36?glaze(stone,p.edge):star?glaze(stone,p.inlay,2):stone,BlockRoad);
        }
        lamp(x+sign*7,y+3,4,sign>0);
        if(i!=12) {
            lamp(x+sign*7,y-5,6,sign>0);
            beam(x+sign*7,y-3,0,x+sign*7,y+1,0,p.rock);
            for(int n=0;n<4;++n) {
                const int ar=x+sign*(6+n%2),br=y-3+n;
                const int w=1+int(grain(n,sign,i)%3);
                post(ar,br,0,w-1,i==0||i==5?0x536b39:i==7?0xa2c5df:wax);
                dot(ar,br,w,i==0||i==5?ruby:candle);
            }
        } else {
            // The last story looks over the speaker toward the eclipse.
            // Both lanterns and their chains sit well outside this view.
            for(int j=0;j<4;++j) {
                const int h=2+2*j;
                post(x+sign*(9+j),y-j,0,h,p.rock);
                dot(x+sign*(9+j),y-j,h+1,brass);
            }
        }
        if(sign<0)continue;
        const int u=sign*60,v=-sign*32;
        arch(u,v-5,0,7,9,false,false);
        for(int s:{-1,1}) {
            post(u+s*5,v+2,0,2,p.wall);
            dot(u+s*5,v+2,3,p.inlay);
            light(u+s*5,v+2,4,sign<0);
            beam(u+s*6,v,0,u+s*6,v-4,0,p.edge);
            if(sign>0) {
                box(u+s*6,v-2,0,1,1,2,timber);
                beam(u+s*5,v-1,1,u+s*7,v-1,1,brass);
                dot(u+s*6,v-1,2,iron);
            } else {
                for(int j=0;j<4;++j) {
                    const int high=1+int(grain(j,s,i)%3);
                    post(u+s*6,v-j,1,high,wax);
                    dot(u+s*6,v-j,high+1,candle);
                }
            }
        }
        for(int b=-4;b<=4;++b)
            for(int a=-4;a<=4;++a)
                dot(u+a,v+b,-1,max(abs(a),abs(b))==4?p.inlay:p.wall,BlockRoad);
    }
    if(i==9 || i==11 || i==13) {
        for(int n:{-1,1}) {
            pillar(60+n*5,36,0,10,1);
            post(60+n*4,35,2,10,brass);
        }
        box(60,36,10,6,1,2,p.rock);
        for(int k=0;k<3;++k) box(60,35,11+k*2,2-k,0,2,p.inlay);
        light(60,35,17,true);
    }
}
