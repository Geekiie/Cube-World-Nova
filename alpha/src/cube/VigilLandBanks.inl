// The same route tangent drives curb, brush and drainage. Details
// inside a bend are clipped by the full union of traversable lanes.
void Plan::verges() {
    bool snow=i==21||i==22||i==23||i==9||i==10;
    bool mire=i==4||i==6||i==16||i==25||i==26;
    bool tomb=i==0||i==17||i==5||i==1;
    RGB leaf=i==4?0x986438:i==16?0x40645a:i==26?0x537355:i==0?0x727557:0x66663b;
    RGB twig=glaze(timber,p.rock,2);
    for(const auto &c:map.strokes) {
        const int dx=c.end.x-c.start.x,dy=c.end.y-c.start.y;
        const int len=max(abs(dx),abs(dy));
        if(!len)continue;
        float inv=1.f/std::sqrt(float(dx*dx+dy*dy));
        bool tunnel=c.kind==Crypt||c.kind==Hall;
        bool bank=c.kind==Grave||c.kind==Silt||c.kind==Earth||c.kind==Snow||c.kind==Ice;
        bool timbered=c.kind==Wood||c.kind==Root;
        for(int t=1;t<len;t+=3) {
            int a=c.start.x+dx*t/len,b=c.start.y+dy*t/len;
            if(!contains(a,b,c.r+28)||max(abs(a),abs(b))>338)continue;
            if(hasBoss(i)&&sq(a)+sq(b+48)<sq(37))continue;
            if(i==1&&abs(a)<76&&b<104)continue;
            if(i==0&&(sq(a+220)+sq(b-285)<sq(22)||sq(a+112)+sq(b-314)<sq(25)))continue;
            if(i==2&&abs(a)<=36&&b<=-5&&b>=-120)continue;
            if(i==3&&sq(a+46)+sq(b-163)<sq(14))continue;
            if(i==9&&abs(a+51)<17&&b>=161&&b<=265)continue;
            const int floorZ=level(a,b);
            for(int s:{-1,1}) {
                const auto g=grain(a,b,i+2*s);
                const int inset=i==6||i==4||i==23?int(g/29%6):0;
                const int w=max(5,c.r-2+int(g%5)+inset);
                const int u=int(std::lround(-dy*inv*w*s)),v=int(std::lround(dx*inv*w*s));
                const int x=a+u,y=b+v;
                if(protectedWalk(x,y)||scars(i,x,y))continue;
                int z=level(x,y),h=int(g/11%6);
                if(tunnel) {
                    // A small turning space before the narrow grate or
                    // the descending chamber should stay clear at eye level.
                    if(i==11&&(sq(x-100)+sq(y-39)<144||sq(x-237)+sq(y+139)<144))continue;
                    if(i==28&&w<8)continue;
                    // Recessed ossuary shelves and entrance pilasters.
                    if(g%3==0)continue;
                    if(abs(z-floorZ)>5)continue;
                    int top=floorZ+10+int(g%3);
                    if(i==7||i==11||i==28) {
                        post(x,y,min(z,floorZ),top,glaze(slate,p.rock));
                        for(int k=1;k<=9;k+=4) {
                            box(x,y,z+k,abs(v)>abs(u),abs(u)>=abs(v),1,p.wall);
                            if(i==7) {
                                dot(x,y,z+k+1,bone); dot(x,y,z+k+2,glaze(bone,p.wall));
                                dot(x-(u>0)+(u<0),y-(v>0)+(v<0),z+k+1,p.rock);
                            } else if(i==11)post(x,y,z+k+1,z+k+3,iron);
                            else post(x,y,z+k+1,z+k+2,0x586586);
                        }
                    } else if(g%5==1) {
                        post(x,y,min(z,floorZ),top+3,p.wall);
                        box(x,y,z,1,1,2,p.rock);
                        box(x,y,top,1,1,2,glaze(p.edge,p.wall));
                    }
                    continue;
                }
                if(timbered) {
                    if(h<3)continue;
                    int tx=a+3*u/2,ty=b+3*v/2,ground=level(tx,ty);
                    if(c.kind==Root) {
                        if(i==22||i==25) {
                            // Bands of bark interleave down the span.
                            int px=tx+u/2,py=ty+v/2;
                            const RGB bark=glaze(twig,0x946046,g%3);
                            beam(x,y,floorZ-4,tx,ty,floorZ-3+h,bark,1,BlockTree);
                            beam(tx,ty,floorZ-3+h,px,py,floorZ-5+h,bark,0,BlockTree);
                            beam(px,py,floorZ-5+h,px+u/2,py+v/2,min(ground,floorZ-8),twig,0,BlockTree);
                        }
                        beam(a,b,floorZ-3,tx,ty,floorZ-4+h,twig,1,BlockTree);
                        beam(tx,ty,floorZ-4+h,tx+u,ty+v,min(floorZ-7,ground),timber,1,BlockTree);
                        if(snow)post(tx,ty,floorZ+h-3,floorZ+h-3,0xd7e3ef,BlockSnow);
                    } else {
                        beam(a,b,floorZ-2,x,y,floorZ-2,timber);
                        post(x,y,min(z,floorZ-8),floorZ+h-3,timber);
                        dot(x,y,floorZ+h-2,snow?p.edge:iron);
                    }
                    continue;
                }
                if(abs(z-floorZ)>9) {
                    if(t%4==1 && (c.kind==Span||c.kind==Wall))
                        beam(x,y,min(z,floorZ-6),a+u/2,b+v/2,floorZ-2,p.rock,1);
                    continue;
                }
                if(bank) {
                    // Collect growth in thickets rather than a pair of
                    // equidistant hedges. On the swamp side the roots dry
                    // to ochre where they meet the submerged stone.
                    const auto patch=grain((x+386)/18,(y+385)/14,i);
                    if((i==4||i==6||i==16||i==23)&&patch%7<=2)continue;
                    if(i==6&&patch%3==0&&h>=2) {
                        RGB exposed=glaze(timber,0xcaba8b,2);
                        for(int k=0;k<3;++k) {
                            int tx=x+u/2+k-1,ty=y+v/2+int(g%5)-k;
                            if(scars(i,tx,ty)||protectedWalk(tx,ty))continue;
                            beam(x,y,z+2,tx,ty,level(tx,ty),exposed,0,BlockTree);
                        }
                    }
                    if(i==5&&h>=3&&g%3==1) {
                        for(int j=0;j<3;++j) {
                            int tx=x+dx*j*5/len,ty=y+dy*j*5/len;
                            if(!protectedWalk(tx,ty))grave(tx,ty,3+(j+h)%4,s);
                        }
                    }
                    if(tomb&&g%6==0)grave(x,y,4+h,s);
                    else if(g%7==0)rock(x,y,2+h%3,2+h,s,snow);
                    else if((mire||tomb||snow)&&g%9==2&&patch%5<3) {
                        int tx=x+u/2,ty=y+v/2;
                        if(!protectedWalk(tx,ty)&&abs(level(tx,ty)-floorZ)<9) {
                            if(i==23&&s>0)continue;
                            foliage(tx,ty,7+h+int(patch%7),snow?0xc4d6e8:mire?leaf:0);
                            beam(tx,ty,level(tx,ty)+3,x,y,z,twig,1,BlockTree);
                        }
                    }
                    for(int k=0;k<3+int(g%5);++k) {
                        int tx=x+int(grain(t,k,y)%9)-4,ty=y+int(grain(k,t,x)%9)-4;
                        if(!contains(tx,ty)||protectedWalk(tx,ty)||scars(i,tx,ty))continue;
                        int q=level(tx,ty);
                        if(snow) {
                            dot(tx,ty,q,k==2?0xb4c3da:0xd9e2ed,BlockSnow);
                            if(i==22&&k%2)dot(tx,ty,q+1,k%3?0x7f7598:0x56646a,BlockLeaves);
                        } else {
                            int stems=int(grain(tx,ty)%(i==26||i==4?3:4));
                            RGB shade=glaze(leaf,stems%2?0xaf9c64:0x314037);
                            if(i==3) {
                                // Both grave paths crest here. Keep the inner turn
                                // trampled and the outer brush below a duellist's eyes.
                                const int bend=sq(tx+191)+sq(ty+103);
                                if(bend<sq(10))continue;
                                if(bend<sq(19))stems=1;
                            }
                            if(i==12||i==16||i==25) {
                                // Short, splayed tufts varying with the
                                // depth of the marsh instead of tall posts.
                                const unsigned tuft=grain(tx/3,ty/3,43);
                                if(tuft%5==0)continue;
                                dot(tx,ty,q,glaze(shade,leaf,tuft%4),BlockLeaves);
                                if(stems==3&&tuft%3==2)
                                    dot(tx,ty,q+1,glaze(shade,0x987e55),BlockLeaves);
                                continue;
                            }
                            if(i==26) {
                                if(stems==1||k%3==0)
                                    dot(tx,ty,q,k%4?0xece3c9:0x9583ae,BlockLeaves);
                                else dot(tx,ty,q,shade,BlockLeaves);
                                continue;
                            }
                            post(tx,ty,q,q+stems/2,shade,BlockLeaves);
                            if(mire&&stems==3)dot(tx,ty,q+2,0x9f9252,BlockLeaves);
                            if(i==17&&k%3==0)dot(tx,ty,q,0x8d8b90,BlockRock);
                            if(i==4&&k%3==1)dot(tx,ty,q,k%2?0xad7437:0x885037,BlockLeaves);
                        }
                    }
                    if(tomb&&c.kind==Silt&&h>=3) {
                        // Raised shale on the way down into the pool.
                        int high=clamp((w-4)*2+h-5,1,13);
                        post(x,y,min(z,floorZ),floorZ+high,glaze(p.rock,p.wall),BlockRock);
                        post(x+u/3,y+v/3,min(level(x+u/3,y+v/3),z),floorZ+high+1,p.rock,BlockRock);
                    }
                } else if(c.kind==Ash||c.kind==Cloud||i==29) {
                    if(c.kind==Cloud)continue;
                    if(g%7==2&&i!=29)rock(x,y,3+h%3,2+h/2,-s);
                    if(i==20&&!ceremony(x,y)) {
                        if(g%11==1||g%11==4)kilnBlade(*this,x,y,g%13==4);
                        else if(g%4==1)dot(x,y,z-1,g%9?0x77493d:0xb05845,BlockRock);
                    }
                    if(i==24&&g%4==1)beam(x,y,z,x+5*s,y-3,z+h+3,p.wall,1);
                } else if(g%4!=0) {
                    int low=min(z,floorZ-1);
                    RGB cap=snow?p.edge:h==2?p.wall:glaze(p.wall,p.rock);
                    post(x,y,low,z+h/3,cap,BlockRock);
                    if(c.kind==Risers||c.kind==Ruin) {
                        post(x,y,z,z+h/2,cap);
                        if(i==25) {
                            // Fragments of old stave and coursed brick
                            // at the foot of the mill, tipped into ash.
                            int tx=x+(u>0)-(u<0),ty=y+(v>0)-(v<0);
                            if(!protectedWalk(tx,ty)) {
                                int b=level(tx,ty);
                                post(tx,ty,min(b,z),z+h/3,glaze(p.wall,ash),BlockRock);
                                if(h>=4)beam(tx,ty,z+h/3,x,y,z+2,timber);
                            }
                        } else if(h==5)box(x,y,z+2,1,1,1,p.wall);
                    }
                    if(i==2&&g%4==1) {
                        for(int j=0;j<6;++j) {
                            int tx=x+int(grain(g,j)%7)-3,ty=y+int(grain(j,g)%7)-3;
                            if(!protectedWalk(tx,ty))dot(tx,ty,level(tx,ty),j%3?0x835637:0xa0733d,BlockLeaves);
                        }
                        if(h>3)beam(x,y,z,x+u/2,y+v/2,z-4,timber);
                    }
                    if((i==14||i==26||i==27)&&g%3==1) {
                        dot(x,y,z+h/3+1,i==26?0xbeb898:0x646c3b,BlockLeaves);
                        if(i==27&&h==4)dot(x,y,z+3,0xaf7970,BlockLeaves);
                    }
                }
            }
        }
    }
}
