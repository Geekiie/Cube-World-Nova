// Sightlines are measured at ordinary traveler height. The foreground objects
// sit outside the service line. The low friezes, backed galleries and partial
// walls remain visible below the boss bar even with the camera pitched down.
void Plan::lamp(int x,int y,int h,bool cold) {
    const int foot=min(0,level(x,y));
    post(x,y,foot-1,foot,p.rock);
    post(x,y,foot+1,h,iron);
    dot(x,y,foot+1,brass);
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

void Plan::grave(int x,int y,int h,int tilt) {
    int z=level(x,y);
    box(x,y,z,1,0,1,p.rock);
    for(int k=1;k<=h;++k) {
        int u=x+k*tilt/h;
        dot(u,y,z+k,k==2?p.edge:p.wall);
        if(k<h && h>4)dot(u+1,y,z+k,p.wall);
        if(k==h-2 && h>3)dot(u,y+1,z+k,glaze(p.rock,p.wall));
    }
    if(h>4)dot(x+tilt+1,y,z+h-1,p.edge);
    dot(x-1,y+1,z,glaze(p.ground,p.rock));
    if(grain(x,y)%4==0)dot(x+1,y+1,z,0xb7a264,BlockLeaves);
}

void Plan::brazierCup(int x,int y,int z,int h) {
    post(x,y,z,z+h,iron);
    dot(x,y,z+1,brass);
    disk(x,y,z+h,2,1,iron);
    disk(x,y,z+h+1,1,1,0xe97831);
    post(x,y,z+h+2,z+h+3,candle);
    for(int side:{-1,1}) {
        dot(x+side,y,z+h+2,0xff9846);
        dot(x+2*side,y,z+h+1,brass);
    }
    light(x,y,z+h+3);
}
void Plan::rock(int x,int y,int r,int h,int lean,bool cold) {
    const int base=level(x,y);
    for(int u=-r;u<=r;++u)for(int v=-r;v<=r;++v) {
        const int cut=int(grain((x+u+128)/3,(v+y+128)/3)%3);
        const int dist=max(abs(u),abs(v))+min(abs(u),abs(v))/2;
        if(dist>r-cut/2)continue;
        const int high=max(1,h-(h*dist)/(r+2)-cut);
        for(int k=0;k<high;k+=4) {
            int dx=x+u+lean*k/h;
            RGB surface=cold?glaze(0x74a4cc,p.edge):glaze(p.rock,p.wall,unsigned(1+((k/4+cut)%2)));
            post(dx,y+v,base+k,base+min(k+3,high-1),surface,BlockRock);
        }
        if(cold)dot(x+u+lean*(high-1)/h,y+v,base+high,p.edge,BlockSnow);
    }
}
void Plan::niche(int x,int y,int z,int h,bool lit) {
    // Pilgrim in a recessed arch, with a peaked cowl and two clasped hands.
    arch(x,y,z,5,h);
    box(x,y,z,2,1,2,p.edge);
    box(x,y,z+2,1,1,h-3,p.rock);
    post(x,y,z+h-2,z+h+1,p.wall);
    dot(x,y+1,z+h-2,lit?bone:slate);
    dot(x,y+2,z+h-4,brass);
    dot(x+1,y+2,z+h-4,p.edge);
    if(lit)tapers(x,y+2,z,3);
}
void Plan::nest(int x,int y,int z) {
    for(int d=0;d<3;++d) {
        disk(x,y,z+d,3+d,1,d%2?oak:timber,2);
        beam(x-4+d,y-2,z+d,x+3,y+5-d,z+d+1,d%2?timber:oak);
        beam(x+3,y-4,z+d,x-4,y+2,z+d+1,d%2?oak:timber);
    }
    box(x,y,z+2,1,1,2,bone);
    dot(x,y,z+4,wax);
}
void Plan::bell(int x,int y,int z,int r) {
    for(int k=0;k<=2*r;++k) {
        int w=k==2*r?1:max(2,r-k/3);
        RGB copper=k==0 || k==2 || k==r+2?brass:0x876340;
        disk(x,y,z+k,w,1,copper,2);
    }
    post(x,y,z-1,z+2*r+4,iron);
    disk(x,y,z-2,2,2,brass);
    beam(x-r-4,y,z+2*r+4,x+r+4,y,z+2*r+4,timber,1);
    for(int side:{-1,1}) {
        box(x+side*(r+4),y,0,1,1,z+2*r+4,timber);
        box(x+side*(r+4),y,4,2,2,1,iron);
    }
}
void Plan::foliage(int x,int y,int h,int color) {
    // Split, rooted crown. The drape is longer on the sheltered branches.
    int z=level(x,y);
    int skew=(x%3);
    beam(x,y,z,x+skew,y-1,z+h,timber,h>12?1:0,BlockTree);
    for(int j=0;j<7;++j) {
        double a=j*.8976+.18*(grain(x,y)%7);
        int dx=int((h/2)*std::cos(a)),dy=int((h/2)*std::sin(a));
        int u=x+dx,v=y+dy,top=z+h+j%3*2;
        beam(x,y,z+3,x+dx/2,y+dy/2,z,timber,0,BlockTree);
        beam(x+skew,y,z+h/2,u,v,top-2,timber,0,BlockTree);
        beam(u,v,top-2,u+1,v,top+2,timber,0,BlockTree);
        if(!color)continue;
        for(int k=-2;k<=2;++k) {
            int r=(h>=13?5:3)-abs(k);
            disk(u,v,top+k,r,1,k<0?glaze(static_cast<RGB>(color),p.rock):static_cast<RGB>(color),0,BlockLeaves);
            if(color==0xc4d6e8 && k==2)disk(u,v,top+k+1,r,1,0xf2f8ff,0,BlockSnow);
        }
        if(color==0x628056 && j%2)post(u+1,v,top-8,top,0x697950,BlockLeaves);
    }
}
void Plan::dais(int x,int y,int z,int r,int h,bool high) {
    for(int k=0;k<r;++k) {
        box(x,y,z+k,r+2-k,r-k,1,k%3?p.wall:p.edge);
        if(k==r-2)dot(x,y+2,z+k,p.inlay);
    }
    box(x,y-2,z+r,r-1,1,h,p.rock);
    for(int a=1-r;a<r;++a) {
        int top=z+r+h+2-abs(a);
        post(x+a,y-1,z+r,top,abs(a)==r-1?p.edge:p.wall);
        dot(x+a,y-1,top+1,brass);
    }
    for(int sign:{-1,1}) {
        int u=x+sign*(r-1);
        box(u,y+1,z+r,0,2,3,p.edge);
        post(u,y-1,z+r+h-1,z+r+h+3,p.edge);
        if(high)post(u,y-1,z+r+h+4,z+r+h+6,brass);
    }
    box(x,y,z+r,r-2,1,1,p.banner);
    tapers(x,y+r+1,z,2*r+1);
}
void Plan::ashlands(int x,int y,int r,int count,bool embers) {
    for(int t=0;t<count;++t) {
        int u=x+int(grain(t,31,i)%(2*r+1))-r,v=y+int(grain(t,77,i)%(2*r+1))-r;
        if(max(abs(u),abs(v))>95 || sq(u-x)+sq(v-y)>r*r ||
           court(u,v)||alley(i,u,v)||protectedPad(u,v))continue;
        int z=level(u,v);
        if(t%4==0 && embers) {
            unsigned cut=grain(u,v,i+91);
            int h=i==20?1+int(cut%4):2;
            post(u,v,z,z+h-1,cut%3?iron:slate);
            int tilt=(cut%4==1)-(cut%4==2);
            RGB grip=i==20?glaze(iron,brass,cut%7?1:3):brass;
            if(cut%5)beam(u-1,v,z+h-tilt,u+1,v,z+h+tilt,grip);
            else beam(u,v-1,z+h,u,v+1,z+h,grip);
            dot(u,v,z+h+1,timber);
        } else {
            int d=int(grain(u,v)%3);
            if(i==20 && t%3)dot(u,v,z-1,d?0x553d3a:0x93624b,BlockRock);
            else dot(u,v,z,embers?d?0x9c4e38:0xff9e50:d?0x8c9981:0xe5e7cf,BlockLeaves);
            if(t%6==0)dot(u+1,v,z,embers?0xd77542:0xbfd6bf,BlockLeaves);
        }
    }
}
void Plan::fissure(int x,int y,int h,int span,bool cold) {
    for(int k=-span;k<=span;k+=4) {
        int d=int(grain(k,x,i)%7),u=x+k,v=y-d;
        rock(u,v,4+d%3,h+d*3,(k<0?1:-1)*(d+1),cold);
        if(k%12==0) {
            int z=level(u,v)+h/2;
            beam(u,v,z,u+6,v+3,z+h/3,cold?p.edge:p.rock,1,BlockRock);
        }
    }
}
void Plan::cages(int x,int y,int z,int n,bool hanging) {
    for(int k=0;k<n;++k) {
        int u=x+8*k,v=y,b=z+(hanging?k%3*2:0);
        disk(u,v,b,3,1,timber);
        disk(u,v,b+7,3,1,iron);
        for(int a=-2;a<=2;a+=2)for(int c=-2;c<=2;c+=2)
            if(a || c)post(u+a,v+c,b+1,b+6,iron);
        disk(u,v,b+2,3,1,iron,1);
        if(hanging) {
            post(u,v,b+8,z+18,iron);
            if(k%2==0)light(u,v,b+1);
        } else {
            post(u,v,b+1,b+3,slate);
            dot(u,v,b+4,bone);
        }
    }
    if(hanging)beam(x-5,y,z+18,x+n*8,y,z+18,timber,1);
}
void Plan::library(int x,int y,int z,int w,int h) {
    const RGB cloth[]={0x9f5341,0x354551,0x78603b,0x795146,0xb09363,0x638379};
    box(x,y,z,w,0,h,timber);
    for(int k=0;k<h;k+=4)for(int j=-w;j<=w;++j) {
        int u=x+j;
        if(j%7==0 || abs(j)==w)post(u,y+1,z+k,z+k+3,timber);
        else {
            unsigned m=grain(u,y,k);
            dot(u,y+1,z+k,oak);
            post(u,y+1,z+k+1,z+k+2+int(m%2),cloth[m%6]);
            if(m%7==0)dot(u,y+1,z+k+1,brass);
        }
    }
    box(x,y,z+h,w,1,1,oak);
    tapers(x-w+2,y+2,z,5);
}
void Plan::tapers(int x,int y,int z,int n,bool cool) {
    for(int k=0;k<n;++k) {
        int u=x+k-n/2,h=i==1?int(grain(u,y,i)%2):1+int(grain(u,y,i)%3);
        if(k%4==3)continue;
        if(i==1 && k!=n/2 && grain(u,y,1)%3==0)continue;
        post(u,y,z,z+h-1,cool?0x8aa1c7:wax);
        dot(u,y,z+h,cool?0xafebff:candle);
        if(k==n/2)light(u,y,z+h+1,cool);
    }
}

// The cliff line deliberately loses height at each lookout. Keep both
// hands of a lift approach free, including the projecting side rails.
void Plan::margin() {
    const bool winter=i==9 || i==10 || i==21 || i==22 || i==23;
    const bool citadel=i==2 || i==5 || i==9 || i==10 || i==13 || i==14 || i==15 || i==24 || i==27;
    for(int s:{-1,1}) {
        for(int t:{-72,-42,24,62}) {
            int x=s*(85+int(grain(t,s,i)%10)),y=t+int(grain(t,14,i)%7);
            if(citadel && t!=24) {
                spire(x,y,6+int(grain(t,s)%4),30+int(grain(x,y)%23),i==24?-18:0);
                if(i!=24)beam(x,y,19,x-s*18,y-10,27,p.wall,1);
            } else if(i==3 || i==21) {
                hall(x-s*5,y,7,10,9,t<0,winter);
            } else if(i!=19 && i!=29)rock(x,y,8,14+int(grain(x,y)%21),s*5,winter);
        }
        if(i==19 || i==20 || i==29)continue;
        if(citadel)spire(s*44,89,8,36,i==24?-20:0);
        else if(i==6 || i==4 || i==16 || i==21)foliage(s*39,80,22,winter?0xc4d6e8:0x628056);
        else rock(s*43,87,10,29,4*s,winter);
    }
}
void Plan::fixtures() {
    // Keep the camera boom behind the flame outside all planting, and
    // place the physical stories on the far side of the interaction.
    for(int s:{-1,1}) {
        int u=s*12;
        for(int a=-5;a<=5;++a)for(int b=-5;b<=5;++b) {
            int q=a*a+b*b;
            if(q>25)continue;
            RGB stone=q>16?p.wall:glaze(p.ground,s<0?p.rock:p.edge);
            dot(u+a,56+b,-1,stone,BlockRoad);
        }
        int d=s*29;
        if(i==0 || i==17 || i==21 || i==29)grave(d,49,6,s);
        else if(i==6 || i==8 || i==12 || i==25)brazierCup(d,49,level(d,49));
        else if(i==1 || i==5 || i==13 || i==15 || i==23 || i==27)tapers(d,49,0,7);
        else lamp(d,49,4,i==9 || i==10 || i==22 || i==28);
    }
    // Chisel the discovery route into the actual paving of the court.
    const auto hearth=bossFire(i);
    if(hasBoss(i))for(int a=-2;a<=2;++a)for(int b=-2;b<=2;++b)
        if(a*a+b*b<=5)dot(hearth.x+a,hearth.y+b,-1,glaze(p.ground,p.rock),BlockRoad);
    for(int s:{-1,1}) {
        const int x=s*60,y=-s*32;
        if(i==20 || i==29) {
            grave(x+s*6,y-4,4,-s);
            continue;
        }
        if(s>0) {
            box(x+6,y-1,0,1,2,1,timber);
            dot(x+6,y-1,1,brass);
            post(x+6,y,1,4,iron);
            light(x+6,y,5);
        } else {
            grave(x-6,y-4,5);
            tapers(x-6,y-3,0,3);
        }
    }
    for(int n=0;n<Roads;++n) {
        if(!warp(n)||links[n].a!=i)continue;
        auto b=portal(i);
        for(int a=-4;a<=4;++a)for(int v=-4;v<=4;++v)
            if(a*a+v*v<=16)dot(b.x+a,b.y+v,-1,glaze(p.edge,p.wall,abs(a)==abs(v)?1:3),BlockRoad);
        if(i==2) {
            standard(b.x+5,b.y,17,-1);
            pillar(b.x-5,b.y,0,6,1);
        } else if(i==5) {
            box(b.x,b.y-6,1,5,0,10,brass);
            for(int k=-4;k<=4;++k) {
                post(b.x+k,b.y-5,2,9,0x8fa8c4);
                post(b.x+k,b.y-5,2,5+int(grain(k,i)%4),0xdceaff);
                dot(b.x+k,b.y-5,2,p.rock);
            }
            tapers(b.x,b.y-4,0,5);
        } else if(i==11) {
            for(int k:{-1,1}) {
                niche(b.x+8*k,b.y-4,0,9,false);
                post(b.x+8*k,b.y-4,10,15,p.edge);
            }
        } else if(i==15 || i==13) {
            for(int k:{-1,1}) {
                box(b.x+6*k,b.y,0,1,1,28,iron);
                post(b.x+5*k,b.y,3,29,brass);
            }
            beam(b.x-7,b.y,28,b.x+7,b.y,28,timber,1);
        } else if(i!=1) {
            for(int k:{-1,1}) {
                grave(b.x+6*k,b.y,5,k);
                lamp(b.x+6*k,b.y,3);
            }
        }
    }
}

// Each detour terminates in a landmark from the corresponding traversal.
// Leave a three-block passage to the collectible on its near side.
void Plan::relics() {
    auto b=shard(i);
    int x=b.x,y=b.y,z=level(x,y);
    switch(i) {
    case 1:
        for(int d:{-6,6}) {
            post(x+d,y,0,z+11,timber);
            beam(x+d,y,z+11,x,y,z+16,oak,1);
        }
        beam(x-8,y,z+11,x+8,y,z+11,timber,1);
        nest(x,y,z+12);
        for(int k=0;k<4;++k)beam(x-8,y+k*6,z-2,x+8,y+k*6,z-2,timber);
        break;
    case 2:
        tower(x,y,11,28,false);
        box(x+3,y-5,0,1,1,2,timber);
        box(x+3,y-5,2,2,0,1,iron);
        beam(x+3,y-4,2,x+5,y-4,4,oak);
        box(x+5,y-4,4,1,0,1,iron);
        brazierCup(x-4,y-5,0,2);
        break;
    case 3:
        foliage(x,y-8,22,0);
        for(int k=-3;k<=3;++k) {
            beam(x+k,y-5,0,x-k,y-10,5,timber,1);
            int h=5+int(grain(k,y)%8);
            post(x+k,y-6,2,h,0xe05c21);
            post(x+k,y-5,2,h-3,0xffac47);
        }
        light(x,y-5,6);
        break;
    case 4:
        for(int k:{-1,1}) {
            foliage(x+k*7,y+6,14,0x985736);
            post(x+k*4,y-5,z,z+7,timber);
            beam(x+k*4,y-5,z+5,x,y-5,z+7,oak);
        }
        brazierCup(x,y-5,z,2);
        break;
    case 5:
        grave(x,y-6,7);
        for(int k:{-1,1}) {
            box(x+k*3,y-5,0,1,0,2,slate);
            dot(x+k*3,y-5,2,bone);
        }
        tapers(x,y-5,0,4);
        break;
    case 6:
        for(int k=0;k<16;++k)box(x-3-k,y-6,k/2,0,2,1,k%3?p.wall:p.edge);
        post(x-17,y-6,0,8,p.rock);
        beam(x+6,y-8,0,x+3,y-4,4,p.rock,1);
        for(int k=0;k<4;++k)box(x+3+k,y+4,0,0,1,k%2+1,0x39392a);
        break;
    case 8:
        for(int d:{-6,6})box(x+2,y+d,0,11,1,10,p.rock);
        box(x+2,y,10,12,7,3,p.wall);
        arch(x+9,y,0,6,6,true);
        // Flanking blocks wear away toward a narrow apparent seam.
        for(int d:{-1,1})for(int k=0;k<4;++k) {
            post(x+6,y+d*(4+k),0,9-k,p.wall);
            dot(x+6,y+d*(4+k),4,p.rock);
        }
        tapers(x-4,y-2,0,3);
        break;
    case 10:
        box(x-5,y,0,1,2,2,timber);
        for(int k:{-1,1})box(x-5,y+k,2,1,0,1,brass);
        dot(x-4,y,1,p.inlay);
        break;
    case 11:
        for(int d:{-7,7})box(x,y+d,0,9,0,12,p.wall);
        box(x+9,y,0,0,6,12,p.wall);
        cages(x+5,y-3,0,1,false);
        post(x+4,y,0,1,timber);
        for(int k=1;k<=4;++k)dot(x+5,y+k,0,k%2?iron:brass);
        break;
    case 15:
        for(int d:{-1,1}) {
            spire(x+d*13,y-10,6,31);
            beam(x+d*10,y+10,z,x+d*10,y-16,z,slate,1);
        }
        box(x,y-16,z,10,1,3,p.wall);
        standard(x+8,y-16,z+14,-1);
        break;
    case 16:
        for(int sign:{-1,1}) {
            box(x+7*sign,y-3,0,1,1,z+15,timber);
            post(x+6*sign,y-3,0,z+16,iron);
            beam(x+7*sign,y+8,z,x+7*sign,y-6,z,oak,1);
        }
        box(x,y-4,z+14,7,1,3,iron);
        disk(x,y-4,z+13,3,1,brass,1);
        break;
    default:break;
    }
}
void Plan::camps() {
    for(int n=0;n<outposts(i);++n) {
        const auto b=outpost(i,n);
        const int x=b.x,y=b.y,z=level(x,y);
        for(int a=-4;a<=4;++a)for(int v=-4;v<=4;++v)
            if(a*a+v*v<=16)dot(x+a,y+v,z-1,glaze(p.ground,p.wall,(a*a+v*v>10)?3:1),BlockRoad);
        switch(i) {
        case 2:tower(x,y,13,24,true);break;
        case 3:
            if(!n) {
                box(x,y,11,11,10,3,p.rock);
                for(int s:{-1,1})pillar(x+8*s,y,0,12,1);
                cages(x-5,y-7,0,2,false);
            } else {
                bridge(x,y+8,10,20,3,true);
                box(x-9,y+8,0,2,3,6,p.wall);
            }
            break;
        case 4:
            if(!n) {
                tower(x-8,y-3,10,17,false);
                arch(x,y-7,0,9,9,false,true);
            } else {
                foliage(x+6,y-7,19,0x9c5c34);
                beam(x-10,y-8,8,x-6,y-8,0,timber);
                beam(x-6,y-8,8,x-10,y-8,0,timber);
            }
            break;
        case 5:
            if(n) {
                box(x,y-8,0,6,1,6,p.rock);
                box(x,y-7,1,5,1,1,p.banner);
                tapers(x,y-6,0,9);
            } else {
                hall(x,y,12,11,14,false);
                niche(x,y-8,0,9,true);
            }
            break;
        case 6:colonnade(x,y-8,6,3,7,false,!n);break;
        case 7:
            arch(x,y-7,0,10,9);
            bridge(x,y+9,10,18,4,true);
            break;
        case 8:
            if(n)niche(x,y-8,0,10,true);
            else {
                arch(x,y-9,0,8,8,false,true);
                for(int s:{-1,1})brazierCup(x+8*s,y-7,0);
            }
            break;
        case 9:
            if(n) {
                hall(x,y,13,13,16,false,true);
                niche(x,y-7,0,9,true);
            } else {
                arch(x,y-10,0,10,12);
                for(int s:{-1,1})lamp(x+s*8,y-7,6,true);
            }
            break;
        case 11:hall(x,y,10,10,13,false);break;
        case 14:
            tower(x+2,y-7,13,35,false);
            standard(x+7,y,16,-1);
            break;
        case 15:
            for(int s:{-1,1}) {
                beam(x+s*9,y+12,z,x+s*9,y-8,z,p.rock,1);
                pillar(x+s*9,y-7,0,z+4,1);
            }
            break;
        case 17:facade(x,y-8,0,13,21,false);break;
        case 18:
            colonnade(x,y-9,6,3,11,false);
            for(int s:{-1,1})niche(x+7*s,y-7,0,10,true);
            break;
        case 21:
            if(n)hall(x,y,12,10,11,true,true);
            else {
                for(int s:{-1,1})rock(x+9*s,y,8,20,4*-s,true);
                box(x,y,15,9,7,4,p.rock);
                bridge(x,y-11,11,24,4,true);
            }
            break;
        case 23:
            for(int s:{-1,1})rock(x+9*s,y,6,18,s*3,true);
            foliage(x+5,y-7,16,0xc4d6e8);
            break;
        case 25:
            beam(x-8,y-7,0,x+8,y-7,15,timber,2);
            box(x-5,y-7,0,1,1,8,p.wall);
            break;
        case 26:colonnade(x,y-9,7,3,13,false);break;
        case 27:
            for(int s:{-1,1})grave(x+s*4,y-8,6);
            tapers(x,y-7,0,7);
            break;
        default:break;
        }
    }
}
