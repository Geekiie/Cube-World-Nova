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
        // A broken arch has no central keystone to carry a cornice.
        // Keep a few attached rubble courses on the surviving pier.
        if(broken) {
            int u=x+(along?0:d-w),v=y+(along?d-w:0);
            box(u,v,h+3,1,1,2,p.wall);
            dot(u,v,h+5,p.edge);
            continue;
        }
        for(int s=-w;s<=w;++s) {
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
    if(i==29) {
        // Shrouded silhouettes of buried domes, each with a different
        // broken line. Ash has erased the red roofs and gilded finials.
        for(int k=0;k<=w;++k) {
            int q=max(1,w-sq(k)/w);
            disk(u,y,foot+h+k,q,1,glaze(p.rock,ash,k%4?1:2),2);
        }
        return;
    }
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
            // Preserve the actual wheel above the combat clear height.
            post(0,v,28,top,iron);
            disk(0,v,28,4,1,brass,1);
            beam(-4,v,28,4,v,28,iron);
            beam(0,v-4,28,0,v+4,28,iron);
            for(int side:{-1,1}) {
                post(side*4,v,28,30,wax);
                dot(side*4,v,31,candle);
                light(side*4,v,32);
            }
        }
    }
    // Continuous barrel courses connect to the clerestory at both
    // sides. A damaged bay opens back to an actual reveal and jambs.
    for(int u=-w-6;u<=w+6;++u)for(int v=rear;v<=front;++v) {
        int k=abs(u),b=h+(w*w-min(k*k,w*w))/(2*w);
        int broken=abs(u-w/2)+abs(v-front+13);
        if(ruin&&broken<17&&u>3&&v>rear+len)continue;
        int course=(v-rear)*bays;
        int across=course%(len*2);
        bool spring=across<=bays||across>=len*2-bays;
        bool lightwell=k>=w-8&&k<=w-5&&!spring&&abs(across-len)<len/3;
        if(lightwell)continue;
        post(u,v,b+2,b+4,spring?glaze(p.wall,p.edge):p.rock);
        if(k==w-9||k==w-4||k<2||spring)post(u,v,b,b+1,p.wall);
        if(ruin&&broken==17)post(u,v,b,b+6,glaze(p.rock,p.wall));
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
    const RGB basalt=glaze(p.rock,iron);
    // No succession of frontier gates. A road follows its destination:
    // riverbank, pass, staircase, gallery, or the few real doors.
    for(const auto &r:ways.d) {
        if(r.id<0)continue;
        auto x=[&](int f,int s){return r.dx?(f+256)*r.dx:seam(r.number)+s;};
        auto y=[&](int f,int s){return r.dy?(f+256)*r.dy:seam(r.number)+s;};
        if(!contains(x(107,0),y(107,0),48))continue;
        bool locked=links[r.number].a==i&&door(r.number);
        bool steep=bent(r,site.z);
        // A warm pool at the inner lip and a single iron bracket at
        // the far end. Both sit outside the traversable shoulder.
        if(i==0||i==6||i==7||i==8)for(int s:{-1,1}) {
            int f=s<0?82:87;
            int a=x(f,11*s),b=y(f,11*s),z=level(x(f,0),y(f,0));
            post(a,b,min(level(a,b),z-2),z+10,p.wall);
            post(a,b,z+3,z+4,glaze(p.wall,p.edge));
            int u=x(f,10*s),v=y(f,10*s);
            post(u,v,z+2,z+5,iron);
            dot(u,v,z+6,brass);
            light(u,v,z+7);
        }
        if(locked) {
            int high=lift(r)?44:r.number==8?29:r.number==13||r.number==28?27:r.number==22?20:24;
            for(int s:{-1,1}) {
                for(int j=9;j<=27;++j) {
                    int px=x(104,s*j),py=y(104,s*j);
                    int bottom=level(px,py),top=high-(j-9)/2;
                    post(px,py,bottom,top,i==21?timber:p.wall);
                    dot(px,py,top+1,p.edge);
                }
                int px=x(99,12*s),py=y(99,12*s);
                int base=min(0,level(px,py));
                pillar(px,py,base,high+6-base,1);
                for(int k=0;k<5;++k) {
                    int w=s*(14+k*3),h=high-k*2+int(grain(k,r.number)%4);
                    int u=x(103-k%2,w),v=y(103-k%2,w);
                    post(u,v,min(0,level(u,v)),h,p.rock);
                    post(u,v,h+1,h+2,i==21?0xcedcf0:p.wall);
                    if(i==21)beam(u,v,h,u+s*2,v-3,h+4,timber);
                    if(i==7)for(int j=2;j<h;j+=6)box(u,v,j,1,1,1,glaze(p.wall,bone));
                    if((i==13||i==27)&&k==1)screen(u,v,h/2,2,11,r.dx!=0,glaze(p.banner,p.edge));
                }
                brazierCup(x(98,s*9),y(98,s*9),0,4);
            }
        }
        for(int s:{-1,1}) {
            if(!steep) {
                int course=r.number;
                for(int f=91;f<=128;++f) {
                    int u=x(f,s*9),v=y(f,s*9),z=stair(site.z,r,f,7)-site.z;
                    if(course==4||course==5||course==16||course==18||course==21) {
                        // The shoulder on the valley side can lie dozens
                        // of blocks below the tread. Carry the coping on
                        // the stair itself and follow the actual incline.
                        const bool snow=course==21,woodland=course==4||course==5;
                        const RGB brick=course==16?glaze(p.wall,basalt):p.wall;
                        const RGB edge=snow?0xc9d4df:woodland?glaze(oak,p.ground):p.edge;
                        const int offset=f+(s>0?2:0);
                        int a=x(f,s*8),b=y(f,s*8);
                        post(a,b,min(level(a,b),z-3),z-1,brick);
                        dot(a,b,z,offset%7?edge:brick);
                        int h=offset%9<2?z:z+1;
                        post(u,v,min(level(u,v),z-3),h,woodland?timber:brick);
                        dot(u,v,h+1,snow?edge:offset%5?edge:brick);
                        if(offset%8==0) {
                            int px=x(f,s*10),py=y(f,s*10);
                            int cap=z+(course==18?8:course==16?6:snow?4:5);
                            for(int k=-1;k<=1;++k) {
                                int bx=x(f+k,s*10),by=y(f+k,s*10);
                                post(bx,by,min(level(bx,by),z-8),cap-3,brick);
                                dot(bx,by,cap-2,edge);
                            }
                            post(px,py,cap-1,cap,course==16?basalt:woodland?oak:brick);
                            dot(px,py,cap+1,edge);
                            if(course==16&&i==17) {
                                post(px,py,cap+1,cap+3,brick);
                                dot(u,v,cap+2,p.edge);
                                dot(x(f,s*11),y(f,s*11),cap+2,p.edge);
                            } else if(course==18) {
                                beam(px,py,cap,x(f,s*13),y(f,s*13),cap+4,brick);
                                dot(px,py,cap+1,brass);
                            } else if(snow||woodland||i==16) {
                                int bx=x(f-3,s*10),by=y(f-3,s*10);
                                beam(px,py,cap-1,bx,by,z+1,snow?timber:0x465138);
                                if(snow)dot(bx,by,z+2,edge);
                                else for(int k=0;k<3;++k)dot(px,py,cap+1+k,k==2?0x706a3e:0x47512d);
                            }
                        }
                    } else if(course==0) {
                        if(f%11==0) {
                            grave(u,v,f%5+3,s);
                        }
                    } else if(course==26||course==12||course==9||course==13||course==28) {
                        post(u,v,min(level(u,v),z-4),z+1,p.wall);
                        dot(u,v,z+2,p.edge);
                        if(f%9==0)pillar(u,v,z+2,4,1);
                    } else {
                        int top=course==7||course==6?16:9;
                        if(course==24) {
                            int a=x(f,s*8),b=y(f,s*8);
                            post(a,b,min(level(a,b),z-2),z-1,p.rock);
                            post(u,v,min(level(u,v),z-5),z,p.wall);
                            if(f%14==0) {
                                int px=x(f,s*10),py=y(f,s*10);
                                post(px,py,min(level(px,py),z-9),z+3,basalt);
                                box(u,v,z-3,1,1,4,p.rock);
                                beam(px,py,z+3,x(f-4,s*9),y(f-4,s*9),z+top,timber);
                            }
                        }
                        if(course==15&&f%14==0) {
                            // The Garden approach crosses a steep bank.
                            // Carry each arcade pier down to the rock and
                            // key the inboard cheek into the stair's flank.
                            // Keep all seven walking shoulders untouched.
                            for(int k=-2;k<=2;++k)for(int c=8;c<=11;++c) {
                                if(abs(k)+abs(c-9)>3)continue;
                                int px=x(f+k,s*c),py=y(f+k,s*c);
                                int bottom=min(level(px,py),z-8);
                                if(c==11||abs(k)==2) {
                                    post(px,py,bottom,z-4,p.rock);
                                    dot(px,py,z-3,basalt);
                                } else post(px,py,bottom,z-3,glaze(p.wall,basalt));
                                post(px,py,z-2,z-1,p.wall);
                                dot(px,py,z-2,p.edge);
                            }
                        }
                        if(f%14==0)pillar(u,v,z,top,1);
                        post(u,v,z+top,z+top+2,course==24?timber:p.wall);
                        if(course==7||course==6) {
                            post(u,v,min(level(u,v),z),z+top,p.rock);
                            for(int c=0;c<=9;++c)post(x(f,s*c),y(f,s*c),z+top,z+top+3,p.rock);
                            if(f%19==0) {
                                int a=x(f,s*8),b=y(f,s*8);
                                post(a,b,z+3,z+5,iron);
                                light(a,b,z+6);
                            }
                        }
                    }
                }
                continue;
            }
            for(int f=104;f<128;++f) {
                int z=stair(site.z,r,f,20)-site.z;
                post(x(f,s*21),y(f,s*21),min(level(x(f,s*21),y(f,s*21)),z-1),z+1,p.wall);
                if(f==107||f==122)light(x(f,s*20),y(f,s*20),z+3);
            }
            if(!lift(r))continue;
            // Keep the cable sweep and the two return flights open.
            // The anchors stand beyond both stairs; the deeper piers
            // visually carry the gear when seen from the lower landing.
            for(int f:{91,102,114,126}) {
                int u=x(f,s*24),v=y(f,s*24),z=stair(site.z,r,f,20)-site.z;
                int low=min(level(u,v),z-14);
                int high=z+(i==28?36:i==9||i==11?31:i==3?22:15);
                box(u,v,low,2,2,high-low,p.rock);
                for(int k=4;k<=high-z;k+=9)box(u,v,z+k,2,2,1,p.wall);
                if(i==28||i==11||i==9) {
                    int a=x(f,s*22),b=y(f,s*22);
                    beam(a,b,z+5,a,b,high,iron);
                    for(int k=7;k<high-z;k+=3)dot(a,b,z+k,brass);
                    if(i==28) {
                        rock(x(f,s*31),y(f,s*31),9,26,s*5,true);
                        beam(u,v,high,x(f,s*19),y(f,s*19),high+6,slate,1);
                    }
                } else for(int k:{-1,1}) {
                    beam(u,v,z,x(f+k*6,s*23),y(f+k*6,s*23),high-3,timber);
                    if(i==4)post(x(f+k*4,s*22),y(f+k*4,s*22),high-12,high-3,0x6d7142,BlockLeaves);
                }
            }
            for(int f=98;f<=128;++f) {
                const int z=(sites[r.id].z-site.z)*(f-98)/60;
                const int u=x(f,s*5),v=y(f,s*5);
                post(u,v,z+12,z+13,iron);
                dot(u,v,z+14,f%3==0?brass:timber);
                if(f==102||f==116) {
                    post(u,v,level(u,v),z+15,iron);
                    box(u,v,z+14,1,1,2,brass);
                    light(u,v,z+16);
                }
            }
        }
        if(lift(r)) {
            // Cross girders above the maximum arced cable rise and
            // the rider's roof. Beyond the inner wall they disappear
            // into a split stone vault over the entire lower flight.
            const bool cavern=i==27||i==28;
            const int high=max(0,sites[r.id].z-site.z);
            for(int f:{102,114,126}) {
                int crown=high+39+(f==114?3:0);
                for(int s:{-1,1}) {
                    int u=x(f,s*24),v=y(f,s*24);
                    box(u,v,min(0,level(u,v)),1,1,crown+1-min(0,level(u,v)),iron);
                    beam(u,v,crown-13,x(f,s*12),y(f,s*12),crown,iron,1);
                    box(u,v,crown-1,2,2,2,brass);
                }
                beam(x(f,-24),y(f,-24),crown,x(f,24),y(f,24),crown,iron,1);
                box(x(f,0),y(f,0),crown-3,2,2,4,glaze(iron,brass));
                beam(x(f,0),y(f,0),crown-2,x(f,0),y(f,0),crown+5,brass);
            }
            if(cavern)for(int f=89;f<128;++f)for(int a=-30;a<=30;++a) {
                int u=x(f,a),v=y(f,a);
                int archZ=high+52-abs(a)/2+int(grain(u/3,v/4)%5);
                int low=abs(a)>23?min(0,level(u,v)):archZ;
                post(u,v,low,archZ+4,glaze(p.rock,slate),BlockRock);
                if(abs(a)<22&&(f%11==3||f%11==4))
                    post(u,v,archZ-4,archZ,p.wall);
                if(abs(a)>10&&abs(a)<22&&grain(u,v)%25==2)
                    post(u,v,archZ-10,archZ,p.rock,BlockRock);
            }
            box(x(98,0),y(98,0),-1,r.dx?3:4,r.dx?4:3,1,oak);
            for(int c=-4;c<=4;++c)for(int k:{95,101})
                dot(x(k,c),y(k,c),-1,c%2?iron:brass);
        }
    }
}

// The gate slides inside a hollow head rather than through the crest.
// A broad lower arch on the lift exit clears the diagonal cage sweep.
void Plan::receivers() {
    for(const auto &r:ways.d) {
        if(r.id<0||!door(r.number)||links[r.number].a!=i)continue;
        auto x=[&](int j,int s){return r.dx?(360+j)*r.dx:seam(r.number)+s;};
        auto y=[&](int j,int s){return r.dy?(360+j)*r.dy:seam(r.number)+s;};
        if(!contains(x(0,0),y(0,0),30))continue;
        auto rail=[&](int j,int s,int a,int b,RGB hue){post(x(j,s),y(j,s),a,b,hue);};
        const bool hoist=lift(r);
        const int head=hoist?22:12,hood=hoist?48:28;
        const RGB frame=i==21?timber:i==6?glaze(p.wall,0x535b3d):p.wall;
        for(int s=-10;s<=10;++s) {
            int u=abs(s),cornice=hood+3+max(0,6-u)/2;
            for(int j=-3;j<=3;++j) {
                if(u>4) {
                    // The stair returns turn outward immediately beyond
                    // the gate. The deeper buttress stays on the inside.
                    const int low=min(0,level(x(j,s),y(j,s)));
                    if(!hoist||j<=0) {
                        rail(j,s,low,head+1,u==5?iron:frame);
                        if(u==5&&abs(j)==1)rail(j,s,0,head+2,brass);
                        if(u==7||u==10)for(int h:{1,head-2,head})
                            rail(j,s,h,h+1,h==head?iron:p.edge);
                    }
                }
                if(abs(j)>1||u>4) {
                    int underside=hoist&&j>0?head+8:head;
                    rail(j,s,underside,hood+1,u==5||u==9?glaze(p.rock,frame):frame);
                    rail(j,s,underside,underside+1,u%3?p.edge:iron);
                }
                rail(j,s,hood,cornice,glaze(frame,p.rock));
                rail(j,s,cornice,cornice+1,i==21?0xcbd4df:p.edge);
            }
            // Articulated front. Paired rails, chain slots, keystone
            // and corbel shadow articulate the height of the chase.
            if(u==7||u==9)rail(-4,s,0,hood+1,frame);
            if(u==3||u==5) {
                rail(-3,s,head+2,hood-2,iron);
                for(int h=head+3;h<hood-2;h+=3)rail(-4,s,h,h+1,brass);
            }
            rail(-4,s,head+1,head+1,glaze(brass,iron));
            if(u<5)rail(-4,s,hood-1-u,hood-u,p.edge);
            if(u<=1)rail(-4,s,head+2,head+6-u,brass);
            if(!u)rail(-5,0,head+3,head+4,ruby);
        }
    }
}
