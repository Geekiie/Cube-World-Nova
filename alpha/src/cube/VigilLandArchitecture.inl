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

// A hollow arcade. The joints on the underside and the painted cap face
// in both directions so the same bridge reads from above and below.
void Plan::colonnade(int x,int y,int w,int count,int h,bool along,bool ruin) {
    for(int n=0;n<count;++n) {
        const int d=(n*2+1-count)*w;
        const bool broken=ruin && (n==0 || n%3==2);
        arch(x+(along?0:d),y+(along?d:0),0,w,h,along,broken);
        for(int s=-w;s<=w;++s) {
            if(broken && s>1)continue;
            int j=d+s,u=x+(along?0:j),v=y+(along?j:0);
            post(u,v,h+w,h+w+1,p.wall);
            dot(u,v,h+w+2,p.edge);
            if(s%4==0)post(u,v,h+w+3,h+w+4,p.wall);
        }
    }
}
void Plan::spire(int x,int y,int r,int h,int lean) {
    const int foot=level(x,y);
    for(int k=0;k<h;k+=2) {
        int u=x+k*lean/h,w=max(2,r-k/16);
        bool band=k%12==0;
        disk(u,y,foot+k,w+int(band),2,band?p.edge:p.wall,2);
        for(int side:{-1,1}) {
            if(!band && k%12>=4) {
                post(u+w*side,y,foot+k,foot+k+1,p.rock);
                post(u,y+w*side,foot+k,foot+k+1,p.rock);
                if(k%12<8)dot(u,y+w*side,foot+k,p.inlay);
            }
        }
    }
    int w=max(2,r-h/16)+2,u=x+lean;
    for(int k=0;k<w*3;++k) {
        int q=w-k/3;
        disk(u,y,foot+h+k,q,1,k%7?p.banner:p.rock,2);
        for(int sign:{-1,1})dot(u+q*sign,y,foot+h+k,p.edge);
    }
    post(u,y,foot+h+w*3-1,foot+h+w*3+6,brass);
    dot(u,y,foot+h+w*3+7,p.inlay);
}

void Plan::screen(int x,int y,int z,int w,int h,bool across,RGB glass) {
    for(int s=-w;s<=w;++s) {
        int u=x+(across?0:s),v=y+(across?s:0),cap=h-s*s/max(2,w);
        post(u,v,z,z+cap,abs(s)==w?p.edge:s%3==0?p.rock:glass);
        if(abs(s)<w && s%3) {
            for(int b=2;b<cap;b+=5) {
                dot(u,v,z+b,p.wall);
                dot(u,v,z+b-1,glaze(glass,p.edge,2));
            }
        }
        post(u,v,z+cap,z+cap+1,p.edge);
        dot(u,v,z+cap+2,p.rock);
    }
}
void Plan::rib(int x,int y,int z,int w,int h,bool fractured) {
    for(int side:{-1,1}) {
        const int u=x+w*side;
        pillar(u,y,z,h,2);
        for(int t=0;t<=w;++t) {
            const int d=u-side*t,b=z+h+(w*t-t*t/2)/w;
            if(fractured && t>w*2/3 && side<0)break;
            post(d,y,b-1,b+2,p.wall);
            dot(d,y,b-2,glaze(p.edge,p.wall));
            dot(d,y,b+3,p.rock);
            if(t%8==0)box(d,y,b-2,0,1,3,p.edge);
        }
        if(!fractured) {
            beam(u,y,z+h,x,y+7,z+h+w/2,p.rock);
            beam(u,y,z+h,x,y-7,z+h+w/2,p.rock);
        }
    }
    if(!fractured)box(x,y,z+h+w/2-2,1,1,5,p.inlay);
}

void Plan::facade(int x,int y,int z,int r,int h,bool open) {
    // The thin outer wheel, quatrefoil and ring of radiating tracery sit
    // a block forward of the stonework, catching side light from the doors.
    const int rose=max(4,min(10,r/2)),axis=z+h-rose-3;
    for(int j=-r;j<=r;++j) {
        const int low=open && abs(j)<=7?z+19-abs(j):z;
        const int high=z+h+(r-abs(j))/2;
        post(x+j,y,low,high,j%9==0?p.rock:p.wall);
        dot(x+j,y,high+1,p.edge);
        if(j%4==0)post(x+j,y,high+2,high+5,p.wall);
        for(int k=-rose;k<=rose;++k) {
            const int d=j*j+k*k;
            if(d>sq(rose))continue;
            const int u=x+j,v=axis+k;
            const bool lead=d>=sq(rose-1)||abs(j)==abs(k)||!j||!k||abs(d-sq(rose/2))<=3;
            dot(u,y+1,v,lead?p.edge:d<7?p.inlay:(j*k>0?p.banner:glaze(p.inlay,p.wall)));
            if(lead && d>=sq(rose-1))dot(u,y+2,v,p.rock);
        }
    }
    if(open)arch(x,y+1,z,9,11);
    for(int sign:{-1,1}) {
        int u=x+sign*(r-2);
        pillar(u,y+1,z,h+3,2);
        post(u,y+1,z+h+3,z+h+11,p.edge);
        if(r>15)screen(x+sign*(r-8),y+1,z+4,3,h-6,false,glaze(p.inlay,p.wall,2));
        brazierCup(x+sign*10,y+3,z,5);
    }
}
void Plan::galleryHall(int w,int len,int h,int bays,int opening,bool ruin) {
    // Broad side aisles below a series of groin vaults. Transverse slots,
    // missing roof bays and the clerestory leave real paths for skylight.
    const int rear=-48-len,front=-48+len;
    const bool day=i==9 || i==10 || i==27;
    for(int side:{-1,1}) {
        const int wall=side*(w+6);
        for(int t=rear;t<=front;++t) {
            int j=t-rear;
            if(ruin && side>0 && j>len+7 && j<len*2-4)continue;
            if(abs(t+32)<=4 || abs(t+62)<=4)post(wall,t,10,h+7,p.wall);
            else post(wall,t,0,h+7,j%10==0?p.rock:p.wall);
            dot(wall,t,h+8,p.edge);
            if(j%4==0)dot(wall,t,h+9,p.edge);
        }
        for(int n=0;n<bays;++n) {
            int v=rear+(2*n+1)*len/bays;
            if(ruin && side>0 && n==bays-2)continue;
            screen(wall-side,v,8,4,h-3,true,day?0xc8def4:i==13?0xf6ac59:i==23?0xc8c4ad:glaze(p.inlay,p.wall));
            if((n&1)==0) {
                int u=side*(w-2);
                light(u,v,5,day);
                box(u,v,0,1,2,2,p.wall);
                tapers(u,v,2,5);
            }
        }
    }
    for(int n=0;n<=bays;++n) {
        int v=rear+n*2*len/bays;
        rib(0,v,0,w,h,ruin && n%3==0);
        if(n>0 && n<bays && n%2==1) {
            int top=h+w/2;
            post(0,v,24,top,iron);
            disk(0,v,24,4,1,brass,1);
            for(int side:{-1,1}) {
                post(side*4,v,24,26,wax);
                dot(side*4,v,27,candle);
                light(side*4,v,28);
            }
        }
    }
    for(int u=-w;u<=w;++u)for(int v=rear;v<=front;++v) {
        if(abs(u)<3 || abs(u)>w-5 || (v+130)%14<3)continue;
        if(ruin && grain(u/7,v/7)%5==0)continue;
        int k=abs(u),b=h+(w*w-k*k)/(2*w);
        dot(u,v,b+2,(v+130)%14==4?p.edge:p.rock);
    }
    facade(0,rear,0,w+5,h+13,ways.at(0,-1).id>=0);
    for(int sign:{-1,1}) {
        for(int u=opening;u<w+7;++u) {
            int top=h+min(9,(w-u)/2);
            if(ruin && sign<0)top=max(2,top-2*u);
            post(sign*u,front,0,top,p.wall);
            dot(sign*u,front,top+1,p.edge);
        }
        if(!ruin)screen(sign*(opening+8),front+1,6,4,h-7,false,day?0xa5d0f1:p.inlay);
    }
    arch(0,front+1,0,opening,15,false,ruin);
}

void Plan::bridge(int x,int y,int z,int span,int w,bool rope) {
    // Return stairs either side. A plank is one solid block thick, so a
    // second route remains open underneath when it crosses a lower lane.
    for(int a=-span;a<=span;++a) {
        int base=z+min(0,span-abs(a)-z);
        int sag=rope?(span*span-a*a)*3/(span*span):0;
        int k=max(0,base-sag);
        box(x+a,y,k-1,0,w,1,rope?(a%4?oak:timber):p.wall);
        for(int sign:{-1,1}) {
            const int v=y+sign*w;
            if(a%4==0 || abs(a)==span)post(x+a,v,k,k+(rope?3:1),rope?timber:p.edge);
            dot(x+a,v,k+(rope?3:1),rope?brass:p.edge);
            if(rope && a%3==0)post(x+a,v,k+1,k+2,oak);
            if(!rope && a%9==0)post(x+a,v,min(0,level(x+a,v)),k-1,p.rock);
        }
    }
}
void Plan::roads() {
    for(const auto &r:ways.d) {
        if(r.id<0) continue;
        auto x=[&](int f,int c){return f*r.dx-c*r.dy;};
        auto y=[&](int f,int c){return f*r.dy+c*r.dx;};
        arch(x(98,0),y(98,0),0,8,lift(r)?19:13,r.dy==0);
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
            light(x(98,c),y(98,c),22,r.id==9 || r.id==10 || r.id==22);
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
