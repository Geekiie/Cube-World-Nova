// Site-space builders. Masonry, wood frame, buttress, lintel, spandrel
// and roof are independent masses, including when viewed from above.
void Plan::ridge(int x,int y,int r,int h,int tilt) {
    if(!contains(x,y,r+abs(tilt)+5))return;
    int foot=level(x,y);
    for(int b=-r;b<=r;++b)for(int a=-r;a<=r;++a) {
        int d=max(abs(a),abs(b))+min(abs(a),abs(b))/3;
        int k=int(grain((x+a+384)/3,(y+b+384)/4,i)%6);
        if(d+k/2>=r)continue;
        int extent=max(1,(h-k)*(r-d)/(r+1));
        int low=min(foot,level(x+a,y+b));
        for(int t=0;t<extent;t+=9) {
            int u=x+a+tilt*t/h,v=y+b;
            if(alley(i,u,v))continue;
            int top=foot+min(t+10,extent);
            RGB c=glaze(p.rock,p.wall,1+(t/9+k)%2);
            post(u,v,t?foot+t:low,top,c,BlockRock);
            if(t+9>=extent&&(i==9||i==10||i==21||i==22||i==23))
                dot(u,v,top+1,0xdce3ef,BlockSnow);
        }
    }
}
void Plan::monument(int x,int y,int r,int h,int style) {
    if(!contains(x,y,r+31))return;
    const int z=level(x,y);
    // A tapered octagonal keep or bell lantern, with its foundations
    // reaching the nearest actual rock ledge.
    auto oct=[&](int a,int b){return max(abs(a),abs(b))+min(abs(a),abs(b))*2/5;};
    const RGB roof=i==9||i==10||i==21?0x92a4bb:i==2||i==14||i==15?0x4d4546:p.banner;
    for(int b=-r-2;b<=r+2;++b)for(int a=-r-2;a<=r+2;++a) {
        const int t=oct(a,b),u=x+a,v=y+b;
        if(t>r+2 || t<r-2)continue;
        int low=level(u,v);
        post(u,v,min(low,z-2),z+4,p.rock);
        if(t>r)continue;
        bool rib=abs(a)==abs(b)||a==0||b==0;
        int peak=z+h-(style==3?(a+r)/2+int(grain(a,b)%6):0);
        for(int k=z+4;k<=peak;k+=13) {
            int e=min(peak,k+12);
            bool slit=abs(a+b)%6==1;
            post(u,v,k,e,rib?p.edge:t==r-1?p.rock:p.wall);
            if(slit&&e-k>7) {
                post(u,v,k+3,e-3,p.rock);
                dot(u,v,k+3,glaze(p.inlay,p.wall));
            }
            if(t>=r-1)post(u,v,e-1,e,p.edge);
        }
        if(style==3)post(u,v,peak,peak+2,p.rock);
    }
    if(style==3)return;
    for(int a=-r-1;a<=r+1;++a)for(int b=-r-1;b<=r+1;++b)
        if(oct(a,b)<r+2)post(x+a,y+b,z+h,z+h+2,p.edge);
    for(int s:{-1,1})for(int t:{-1,1}) {
        int a=x+s*r*2/3,b=y+t*r*2/3;
        int low=min(z,level(a,b));
        box(a,b,low,1,1,z+h-low+6,p.rock);
        box(a,b,z+h+2,2,2,2,p.edge);post(a,b,z+h+5,z+h+11,brass);
    }
    if(!style) {
        for(int k=-r;k<=r;k+=6)for(int s:{-1,1}) {
            int e=s*(r-abs(k)*2/5);
            box(x+k,y+e,z+h+2,1,1,4,p.wall);box(x+e,y+k,z+h+2,1,1,4,p.wall);
        }
        return;
    }
    if(style==2){
        for(int s:{-1,1})for(int t:{-1,1})pillar(x+s*r/2,y+t*r/2,z+h+2,18,1);
        bell(x,y,z+h+7,max(3,r/3));
        h+=19;
    }
    for(int t=0;t<=r*3;t+=2) {
        int b=r+1-t/3;
        disk(x,y,z+h+3+t,b,2,t%10==0?p.rock:roof,2);
        for(int s:{-1,1}) {
            post(x+b*s,y,z+h+3+t,z+h+4+t,p.edge);
            post(x,y+b*s,z+h+3+t,z+h+4+t,p.edge);
        }
    }
    post(x,y,z+h+3+r*3,z+h+13+r*3,brass);dot(x,y,z+h+14+r*3,p.inlay);
}
void Plan::chapel(int x,int y,int w,int d,int h,bool ice) {
    if(!contains(x,y,max(w,d)+16))return;
    const int z=level(x,y);
    RGB glass=ice?0xb9d5de:glaze(p.banner,p.inlay,2);
    for(int s:{-1,1}) {
        int u=x+s*w;
        for(int v=-d;v<=d;++v) {
            int k=(v+d)%15;
            int start=min(level(u,y+v),z);
            if(abs(v)>=5)post(u,y+v,start,z+h-1,k==0?p.rock:p.wall);
            else post(u,y+v,z+11,z+h-1,p.wall);
            if(k>3&&k<12) {
                int height=h-6-abs(k-7);
                post(u,y+v,z+12,z+height,k==7||k==4||k==10?p.rock:glass);
                dot(u,y+v,z+height+1,p.edge);
            }
            post(u,y+v,z+h,z+h+1,p.edge);
            if(k)continue;
            int b=u+8*s;
            pillar(b,y+v,min(level(b,y+v),z),h/2+6,1);
            beam(b,y+v,z+h/2,u,y+v,z+h-4,p.wall,1);
            beam(b,y+v,z+h/2+3,u,y+v,z+h-1,p.edge);
        }
    }
    facade(x,y+d,z,w,h,true);facade(x,y-d,z,w,h,true);
    for(int v=-d;v<=d;v+=15)rib(x,y+v,z,w-3,h-4);
    for(int a=-w-1;a<=w+1;++a)for(int b=-d;b<=d;++b) {
        if(abs(a)<2&&b%13>4)continue;
        int top=z+h+(w-abs(a))*2/3;
        post(x+a,y+b,top,top+1,abs(a)%8?ice?0x9cb1c2:glaze(slate,p.rock):p.edge);
    }
    for(int b=-d+9;b<=d-8;b+=24) {
        int top=z+h+w/3;
        post(x,y+b,top-7,z+h+2*w/3,iron);
        disk(x,y+b,top-8,3,1,brass,1);
        for(int s:{-1,1}) {
            post(x+s*3,y+b,top-8,top-5,wax);
            dot(x+s*3,y+b,top-4,candle);
            light(x+s*(w-5),y+b,z+7,ice);
        }
    }
}
void Plan::tenement(int x,int y,int w,int d,int h,bool snow) {
    if(!contains(x,y,max(w,d)+6))return;
    const int z=level(x,y);
    for(int a=-w;a<=w;++a)for(int b=-d;b<=d;++b) {
        if(abs(a)!=w&&abs(b)!=d)continue;
        int low=min(level(x+a,y+b),z-1);
        post(x+a,y+b,low,z+2,p.rock);
        post(x+a,y+b,z+3,z+h-1,(a+b)%6?glaze(timber,p.wall):timber);
    }
    bias=z;
    hall(x,y,w,d,h,false,snow);
    for(int side:{-1,1}) {
        const int b=y+d+1;
        for(int k=5;k<h-4;k+=9) {
            beam(x-w,b,k,x+w,b,k,timber);
            box(x+side*(w-3),b,k+1,1,0,4,k%3==0?p.rock:glaze(0xad754d,p.rock));
            for(int j:{-1,1})post(x+side*(w-3)+j*2,b,k+1,k+4,oak);
            beam(x,b,k,x+side*w,b,k+7,timber);
        }
    }
    bias=0;
}
void Plan::fence(int x,int y,int u,int v,int h,bool stone) {
    int m=max(1,max(abs(u-x),abs(v-y)));
    for(int k=0;k<=m;++k) {
        int a=x+(u-x)*k/m,b=y+(v-y)*k/m;
        if(!contains(a,b)||alley(i,a,b))continue;
        int c=level(a,b);
        if(stone) {
            post(a,b,c,c+h+(k%6<3),p.wall);dot(a,b,c+h+1+(k%6<3),p.edge);
        } else {
            if(k%5==0)post(a,b,c,c+h+1,timber);
            dot(a,b,c+h/2,timber);dot(a,b,c+h,oak);
        }
    }
}
void Plan::oakTree(int x,int y,int h,int crown) {
    if(!contains(x,y,h)||alley(i,x,y))return;
    if(i==0&&sq(x+220)+sq(y-285)<sq(23))return;
    if(i==4&&sq(x+286)+sq(y+157)<sq(21))return;
    if(i==18&&sq(x-185)+sq(y-289)<sq(24))return;
    int z=level(x,y);
    foliage(x,y,h,crown);
    for(int j=0;j<5;++j) {
        int a=x+int(grain(j,x)%9)-4,b=y+int(grain(j,y)%7)-3;
        beam(x,y,z+h/2,a,b,z+h+3+j%4,glaze(timber,p.rock),0,BlockTree);
        beam(a,b,z+h+3+j%4,a+j%3*4-3,b-3,z+h+10,timber,0,BlockTree);
    }
}
void Plan::campDetails() {
    auto c=campPad(i);
    int x=c.x,y=c.y,h=level(x,y);
    if(i==0) {
        for(int t=-21;t<20;t+=4)grave(x+8+t/7,y+t,5+t%3,t%2);
        for(int a=0;a<4;++a)ridge(x+27+a*6,y+9+a*5,12,17+a*6,a);
    }
    if(i==1) {
        for(int n=0;n<4;++n) {
            auto q=throne(n);
            if(contains(q.x,q.y))box(q.x,q.y,-1,3,1,1,glaze(p.wall,p.edge));
        }
        return;
    }
    // Each hearth sits in material from its immediate surroundings.
    for(int a=-5;a<=5;++a)for(int b=-4;b<=4;++b) {
        int d=sq(a)+sq(b);
        if(d<7||d>16+int(grain(a,b,i)%6))continue;
        int z=level(x+a,y+b);
        dot(x+a,y+b,z-1,d>15?p.wall:glaze(p.rock,p.ground),BlockRock);
    }
    if(i==4)oakTree(x-21,y+9,19,0x8e703e);
    if(i==6)oakTree(x-20,y-18,29);
    if(i==16)oakTree(x+6,y-23,17,0x52725c);
    if(i==21)oakTree(x-18,y-7,20,0xc4d6e8);
    if(i==5||i==13||i==14||i==15||i==27) {
        niche(x-12,y-6,h,11,false);
        tapers(x-12,y-4,h,5);
    }
    if(i==7||i==8||i==11||i==28) {
        for(int s:{-1,1}) {
            int u=x+s*10,v=y-3,b=level(u,v);
            pillar(u,v,b,15,2);
            light(u-s*2,v,h+4,i==28);
        }
    }
}
void Plan::lanterns() {
    // A route's architecture follows the tangent, including diagonal
    // spans. The curb and the bearer share exactly the same elevation.
    for(const auto &stroke:map.strokes) {
        auto a=stroke.start,b=stroke.end;
        int dx=b.x-a.x,dy=b.y-a.y,len=max(abs(dx),abs(dy));
        if(!len)continue;
        bool roof=covered(stroke.kind);
        bool high=stroke.kind==Span||stroke.kind==Wall||stroke.kind==Roof;
        bool timbered=stroke.kind==Wood||stroke.kind==Root;
        bool open=stroke.kind==Earth||stroke.kind==Grave||stroke.kind==Snow;
        int pitch=roof?18:high?33:23;
        for(int n=0;n<=len;++n) {
            int x=a.x+dx*n/len,y=a.y+dy*n/len;
            if(!contains(x,y,stroke.r+11)||max(abs(x),abs(y))>=337 || court(x,y))continue;
            bool check=n%pitch==pitch/2;
            if(!check&&!high&&!timbered)continue;
            if(!check&&stroke.kind==Roof)continue;
            int z=level(x,y);
            float scale=(stroke.r+1.6f)/std::sqrt(float(dx*dx+dy*dy));
            int sx=int(std::lround(-dy*scale)),sy=int(std::lround(dx*scale));
            for(int s:{-1,1}) {
                const int u=x+s*sx,v=y+s*sy;
                if(alley(i,u,v)||court(u,v)||protectedWalk(u,v))continue;
                if(roof&&check) {
                    int sconce=z+4;
                    int low=min(z,level(u,v));
                    post(u,v,low,sconce+5,p.wall);
                    dot(u,v,sconce,brass);
                    int t=u-(s*sx>0)+(s*sx<0),w=v-(s*sy>0)+(s*sy<0);
                    post(t,w,sconce,sconce+1,iron);
                    dot(t,w,sconce+2,candle);
                    light(t,w,sconce+3,i==9||i==11||i==22||i==28);
                    if(i==7&&s<0) {
                        box(u,v,z+8,1,1,1,bone);
                        dot(u,v,z+9,p.rock);
                    }
                } else if(high || timbered) {
                    const bool planks=timbered||i==7||i==21;
                    const RGB stone=planks?timber:p.wall;
                    int floor=level(u,v);
                    if(stroke.kind!=Root) {
                        post(u,v,max(min(floor,z-2),z-8),z,stone);
                        if(i==2||i==14||i==26||i==27) {
                            int slice=(n/4+int(grain(a.x,s)%7))%8;
                            int h=slice==0||slice==6?0:(slice==2||slice==4?2:1);
                            post(u,v,z,z+h,stone);
                            if(h)dot(u,v,z+h,glaze(p.wall,p.edge));
                        } else if(!planks||n%7==0) {
                            post(u,v,z,z+1,stone);
                            dot(u,v,z+2,planks?oak:p.edge);
                        } else dot(u,v,z+1,oak);
                    } else {
                        if((n/9)%2)beam(u,v,z-4,u+s*4,v,z+1,oak,1,BlockTree);
                        post(u,v,z-4,z-1,timber,BlockTree);
                    }
                    if(n%30==4 && !planks)
                        box(u,v,min(floor-16,z-24),1,1,z-min(floor-16,z-24)+1,p.rock);
                    if(check && (i==9||i==11||i==27||i==14||i==12)) {
                        post(u,v,z,z+6,iron);
                        box(u,v,z+6,1,1,2,brass);
                        dot(u,v,z+8,candle);light(u,v,z+8,i==9);
                    }
                } else if(open&&check) {
                    if(i==0||i==17||i==5)grave(u,v,4+n%5,s);
                    else if((i==4||i==21||i==23)&&grain(u,v)%4) {
                        int tx=u+s*(8+int(grain(u,n)%10)),ty=v-s*int(grain(v,n)%15);
                        if(!alley(i,tx,ty))oakTree(tx,ty,14+int(grain(tx,ty)%14),i==4?0xa57944:0xd7dfec);
                    }
                } else if(check&&(i==7||i==11||i==12||i==28)) {
                    post(u,v,min(z,level(u,v)),z+4,p.rock);
                    dot(u,v,z+5,candle);light(u,v,z+6,i==28);
                }
            }
        }
    }
}
