// Each creature uses its own native joint frame. A local shoulder or forelock
// ends in a step, leaving air between the sleeve and the moving hand.
inline int side(int s,int span) {return s<0?-span:span-1;}
inline void veil(Clay &g,Ink cloth,Ink band,int peak,int bend) {
    // The opening runs along both cheekbones. Stagger the folds at the back
    // and narrow the roof up to a single hooked seam.
    for(int z=-6;z<=peak;++z) {
        const int w=z<2?7-(z<-4):(std::max)(1,7-((z-1)*6)/(peak-1));
        const int back=-6-(z<-1)+(z>=3?(z-2)/2:0);
        const int front=z<2?5:6-(z-2)*7/(peak-1);
        const int offset=z>2?bend*(z-2)/(peak-2):0;
        for(int x=-w;x<w;++x) {
            const int step=(std::min)(w+x,w-1-x);
            const int a=back+(step<2),b=front-(step<2);
            const int u=x+offset;
            g.put(u,a,z,step%3?cloth:shade(cloth,79));
            if(step==0 || z>=2)g.block(u,a,z,u,b,z,step?cloth:shade(cloth,87));
            if(step==0 || z==2)g.put(u,b,z,band);
        }
        if(z<2)for(int s:{-1,1}) {
            const int x=side(s,w);
            g.put(x-s,5,z,z<0?cloth:band);
            if(z<=-3)g.put(x-s,4,z,shade(cloth,129));
        }
    }
}
inline void braid(Clay &g,int x,int y,int start,int end,Ink hair,Ink ribbon) {
    for(int z=start;z>=end;--z) {
        int u=x+((start-z)/2)%2;
        g.block(u-1,y,z,u,y+1,z,z==end+1?ribbon:hair);
        if((z-start)%2)g.put(u,y+1,z,shade(hair,79));
    }
    g.put(x,y,end-1,hair);
}
// The forward rim of these three hoods is level with the native lashes.
// Slip the irises in by one cell and expose the cheek below each lock.
inline void elderPortrait(Clay &g,Friend who,Ink skin,Ink hair,Ink lining) {
    const bool chapel=who==Friend::Emma,merchant=who==Friend::Handmaid;
    const Ink iris=chapel?0x5986ad:merchant?0x985532:0x75885c;
    for(int s:{-1,1}) {
        const int x=side(s,3),temple=x+2*s;
        g.block(x,4,-4,x+s,4,-2,shade(skin,108));
        g.block(x,5,-3,x+s,5,-2,0xf4dfbb);
        g.put(x,5,-2,shade(iris,75));
        g.put(x,5,-3,iris);
        g.put(x+s,5,-2,pearl);
        g.stroke(x,5,-1,x+s,5,-1,0x583d39);
        g.put(x+s,5,-4,merchant?0xdf9672:chapel?0xe5b39c:0xb88065);
        g.put(x,5,-4,shade(skin,113));
        g.stroke(temple,4,1,x+s,5,0,shade(hair,115));
        g.stroke(temple,4,-1,temple,5,-3,hair);
        g.put(temple,5,-4,shade(hair,79));
        g.put(temple+s,5,-4,lining);
    }
    if(merchant) {
        g.put(-2,4,0,0xd7afa0);
        g.put(3,5,-4,0xc47b63);
        g.stroke(-4,4,1,-2,5,0,hair);
    } else if(chapel) {
        g.put(2,5,0,hair);
        g.put(-2,4,0,0x927569);
    } else {
        g.stroke(1,4,0,3,5,-1,0x867467);
        g.put(-3,5,-4,0xa66f52);
        g.put(-4,5,-3,0xc4bbaa);
    }
}
inline void shawl(Clay &g,Ink cloth,Ink edge,bool longBack,bool divided=false) {
    for(int z=4;z>=(longBack?-5:0);--z) {
        int w=5+(z<4 && z>0), y=-4-(z<1);
        if(divided && z< -2)w-=(-2-z);
        for(int x=-w;x<w;++x) {
            const int drop=divided?(x==-2 || x==1):(x+12)%3==0;
            if(z==-5 && drop)continue;
            const bool piping=divided && (x==-w||x==w-1) && z<=0;
            g.put(x,y-drop,z,piping||(z==0 && !longBack)||z==-5+drop?edge:cloth);
        }
        if(z<=0)continue;
        for(int s:{-1,1}) {
            int x=side(s,w);
            g.block(x,-3,z,x,2,z,z==1?edge:cloth);
            g.stroke(x,2,z,x-s,3,z,shade(cloth,118));
            g.stroke(x-s,3,z,side(s,z-1),4,z-1,cloth);
            g.put(side(s,z),4,z-1,edge);
        }
    }
}
inline void pouch(Clay &g,int x,int z,Ink hide,Ink pin) {
    g.block(x-1,3,z-1,x+1,4,z+1,hide);
    g.block(x-1,5,z,x+1,5,z+1,shade(hide,125));
    g.put(x,5,z,pin);
}
inline void luggage(Clay &g,Ink hide,Ink rope,int height) {
    for(int z=-4;z<=height;++z) {
        int w=6-(z< -2?(-2-z):z>height-4?z-height+4:0);
        int back=-5-w;
        for(int x=-w;x<w;++x) {
            const int u=(std::min)(x+w,w-1-x);
            int y=back+(u<2?2-u:0);
            g.block(x,y,z,x,-4,z,shade(hide,77+((x+18)/2*7+(z+6)/2*11)%38));
            if(x==-3 || x==2 || z==-1 || z==height-3)g.put(x,y-1,z,rope);
        }
        for(int s:{-1,1})g.block(side(s,w)+s,back+2,z,side(s,w)+s,-4,z,
            z==-1||z==height-3?rope:shade(hide,84));
    }
}
// All carried objects use the ordinary right weapon joint with the grip at
// its origin. The full vertical span is retained for the pilgrim's staff.
inline Piece keepsake(Friend f,IDirect3DDevice9 *device,Ink trim) {
    constexpr Ink ashwood=0x805539,brass=0xcf9955,iron=0x555362;
    Clay g(13,15,31);
    switch(f) {
    case Friend::Smith:
        g.block(-1,0,-4,0,0,8,ashwood);
        g.block(-1,-1,-3,0,1,-3,brass);
        g.bevel(0,0,7,2,5,2,iron);
        g.block(-2,4,5,2,5,9,0x887f7a);
        g.block(-1,6,6,1,6,8,steel);
        g.block(-1,-6,7,1,-4,8,0x7e7480);
        g.stroke(-1,-6,7,-1,-7,6,steel);
        g.block(-1,-1,9,1,1,9,brass);
        for(int s:{-1,1})g.stroke(s*2,1,6,s*2,1,8,brass);
        break;
    case Friend::Painter:
        g.stroke(0,0,-4,0,0,7,ashwood);
        g.block(0,0,6,1,0,7,brass);
        g.block(0,0,8,1,0,9,bone);
        g.put(0,0,10,0x808fce);g.put(0,0,11,0x323b70);
        break;
    case Friend::Thief:
        g.stroke(0,0,-3,0,0,4,ashwood);
        g.stroke(-2,0,3,2,0,3,trim);
        g.stroke(0,0,4,0,0,9,iron);
        g.stroke(1,0,4,1,0,8,steel);
        g.put(0,0,10,steel);
        break;
    case Friend::Knight:
        g.block(-1,-1,-3,1,1,-3,brass);g.stroke(0,0,-3,0,0,3,brass);
        g.bevel(0,0,4,2,2,2,trim);g.block(-1,-1,6,1,1,6,0x973044);
        g.put(1,0,5,pearl);
        break;
    case Friend::Emma:
        g.block(-2,2,-3,2,3,3,bone);
        for(int y:{1,4})g.block(-2,y,-3,2,y,3,0x633846);
        g.block(-3,1,-3,-3,4,3,0x7a4f36);
        g.stroke(0,4,-1,0,4,2,trim);g.stroke(-1,4,1,1,4,1,trim);
        for(int x:{-2,2})for(int z:{-3,3})g.put(x,4,z,trim);
        break;
    case Friend::Pilgrim:
        g.stroke(0,0,-8,0,0,10,ashwood);
        g.stroke(0,0,10,-2,0,12,ashwood);
        g.stroke(-2,0,12,0,0,14,ashwood);
        g.stroke(0,0,14,2,0,12,ashwood);
        g.put(0,0,12,trim);g.put(0,0,-8,iron);
        g.block(-1,0,7,0,0,9,trim);
        break;
    case Friend::Ludleth:
        for(int s:{-1,1}) {
            g.stroke(s,0,-3,0,0,3,iron);
            g.stroke(0,0,3,2*s,0,7,steel);
            g.stroke(2*s,0,7,s,0,9,iron);
        }
        g.bevel(0,0,8,1,1,1,ember);
        g.put(0,1,8,gold);g.put(0,1,3,trim);
        break;
    case Friend::Handmaid:
        g.stroke(0,0,-6,0,0,7,ashwood);
        g.rim(0,0,8,2,trim);g.put(0,0,8,0xe06049);
        g.put(0,0,11,brass);g.put(0,0,-6,trim);
        break;
    default:return {};
    }
    return g.bake(device);
}
inline const Body *visitor(int t,IDirect3DDevice9 *device,SpriteManager *sprites) {
    const Friend f=traveler(t);
    auto &model=shelf()[device][4096+int(f)];
    if(model.skull)return &model;
    static constexpr Pigment cloth[]={
        {0x373342,0x565467,0xb5ada6,0xeee2c2},{0x805037,0x533124,0xe9ad67,0xebe9e7},
        {0x5f5651,0x8c8166,0xd4b485,0x726152},{0x66616a,0x9c9faa,0xe4d4b3,0x383739},
        {0x324773,0x9fa4ab,0xe6ca8e,0xbe8856},{0x2c2a33,0x55576a,0xbfc5cc,0x413744},
        {0x872831,0x63574d,0xdf8560,0xe4dbcc},{0x65432e,0x422e26,0xc9945e,0x6b4a35},
        {0x3a3033,0x635852,0xbaa681,0xb4ac9d},{0x513c65,0x713e68,0xe5bc71,0xdad1c9},
        {0x777a97,0xb29e92,0xdedddd,0xeeeef5},{0x383446,0x595770,0xa79999,0x484153},
        {0x4c4037,0xa5824f,0xf1ce8e,0x645b4f},{0x354474,0x494364,0xe7c373,0xc89159},
        {0x8c293f,0x573736,0xd5a05f,0xbfb8a9},{0x513d39,0x66585a,0xd7a951,0xc2b8ad},
        {0x5d4f40,0x635c59,0xc6ac83,0xc4b7a3}
    };
    static_assert(sizeof(cloth)/sizeof(*cloth)==int(Friend::Hag)+1);
    const auto [coat,lining,trim,hair]=cloth[int(f)];
    const bool knight=f==Friend::Knight,smith=f==Friend::Smith;
    const bool plate=knight||f==Friend::Anri||f==Friend::Horace||f==Friend::Lapp;
    const bool pale=f==Friend::Keeper||f==Friend::Painter||f==Friend::Shira;
    const bool elder=f==Friend::Emma||f==Friend::Handmaid||f==Friend::Hag;
    const bool dark=f==Friend::Thief||f==Friend::Corvian||f==Friend::Pilgrim;
    Clay face(24,26,26),body(24,28,26),hand(9,10,8),boot(9,12,8);
    const Ink skin=dark?0x453943:smith?0xe6a27a:elder?0xd5a080:pale?0xffdbbd:
                   f==Friend::Ludleth?0xd6ac99:0xfac29c;
    const bool bare=smith||f==Friend::Painter||f==Friend::Patches||f==Friend::Ludleth;
    bootsAndHands(hand,boot,sprites,bare?SpriteHand2:plate?SpriteIronHand1:
        pale?SpriteSilkHand1:SpriteWoolHand1,plate?SpriteIronFoot1:smith?SpriteBoot:
        pale?SpriteSilkFoot1:SpriteWoolFoot1,plate?coat:skin,lining,
        plate?lining:smith?0x78402c:shade(coat,79),trim);
    if(!piece(body,sprites,plate?SpriteIronChest1:smith?SpriteDwarfBody:
        pale?SpriteSilkChest1:elder?SpriteWoolChest1:SpriteLinenChest1,
        Cut::Cloth,plate?lining:smith?skin:coat,plate?coat:lining))
        body.bevel(0,0,0,5,3,4,coat);
    body.block(-4,3,-2,3,3,-2,shade(lining,73));
    body.block(-1,4,-2,0,4,-2,trim);
    if(plate) {
        // Fit the facial plane inside the recessed visor. Later plates hide
        // all except Anri's eyes, laid a voxel behind the nose guard.
        portrait(face,sprites,f==Friend::Anri?SpriteHumanHeadF04:SpriteHumanHeadM06,
                 -1,f==Friend::Anri?skin:shadow,hair);
        for(int z=-5;z<=6;++z) {
            const int w=7-(z>3?z-3:z< -2?-2-z:0);
            const int depth=knight?6-std::abs(z)/3:5-(z>3?z-3:0);
            for(int x=-w;x<w;++x) {
                const int rim=(std::min)(x+w,w-1-x);
                int d=depth-(rim<2?2-rim:0);
                if(d<1)d=1;
                Ink c=shade(lining,z>=3?121:z<=-3?77:98);
                if(knight && (z==-4||z==-1||z==2||z==5))c=coat;
                if(z>=-1 || z<=-5 || rim<1)face.block(x,-d,z,x,d,z,c);
                else {
                    face.put(x,-d,z,c);
                    if(f!=Friend::Anri)face.put(x,d,z,shadow);
                }
                if(z==-1)face.put(x,d+1,z,trim);
            }
        }
        for(int s:{-1,1}) {
            body.bevel(side(s,5),0,3,2,3,2,lining);
            body.stroke(side(s,6),2,3,side(s,3),3,2,trim);
            body.put(side(s,5),3,3,trim);
            face.put(side(s,6),4,-2,trim);
            face.stroke(side(s,6),3,-2,side(s,4),4,-5,lining);
        }
    } else {
        const int head=smith?SpriteDwarfHeadM01:f==Friend::Ludleth?SpriteOldHead:
            elder?SpriteHumanHeadF05:f==Friend::Shira?SpriteHumanHeadF04:
            pale?SpriteHumanHeadF01:f==Friend::Patches?SpriteHumanHeadM02:SpriteHumanHeadM06;
        const int mane=smith?SpriteDwarfHairM02:f==Friend::Keeper?SpriteHumanHairF03:
            f==Friend::Painter?SpriteHumanHairF07:f==Friend::Shira?SpriteHumanHairF05:-1;
        portrait(face,sprites,head,mane,skin,hair);
        if(elder || f==Friend::Pilgrim || f==Friend::Gael || f==Friend::Thief) {
            veil(face,coat,f==Friend::Emma?trim:shade(coat,140),
                 f==Friend::Thief?8:f==Friend::Gael?7:5,f==Friend::Thief?-4:f==Friend::Gael?3:-1);
            for(int s:{-1,1}) {
                const int x=side(s,5);
                face.block(x,3,-2,x,4,1,hair);
            }
            if(elder)elderPortrait(face,f,skin,hair,lining);
        }
    }
    switch(f) {
    case Friend::Keeper:
        // Tarnished fan crossing the eyes. The two silver leaves taper to the
        // temple, only the center jewel stands clear of the silk.
        for(int s:{-1,1}) {
            for(int n=1;n<=5;++n) {
                int x=side(s,n),z=n>=4?-2:-3;
                face.block(x,4,z-1,x,5,z+1,0x484151);
                face.put(x,6,z+1,n%2?trim:0x8c8492);
                face.put(x,6,z-1,0x776e7d);
                if(n==2 || n==4)face.put(x,6,z,0x252134);
            }
            face.stroke(side(s,2),6,-2,side(s,4),5,0,trim);
            // The silken tunic bunches at the belt. Keep the outer hem
            // above both toe boxes so the feet remain separate in profile.
            const int hip=side(s,5);
            body.block(hip+s,-4,-6,hip-s,4,-4,0);
            body.block(hip,-4,-5,hip-2*s,4,-5,0);
            body.stroke(hip,1,-1,hip-s,1,-3,lining);
            body.stroke(hip,3,0,hip-s,4,-3,shade(lining,128));
            body.stroke(side(s,3),4,-2,side(s,2),4,-4,shade(coat,138));
            body.put(hip-s,4,-3,trim);
        }
        face.block(-1,6,-3,0,6,-2,trim);
        face.put(0,7,-2,pearl);face.put(-1,6,-4,trim);
        braid(face,-6,2,-1,-8,hair,trim);
        shawl(body,coat,lining,true,true);
        for(int s:{-1,1}) {
            const int shoulder=side(s,6);
            body.stroke(shoulder,-2,3,shoulder,2,3,shade(lining,133));
            body.stroke(shoulder,2,2,shoulder-s,3,1,lining);
            body.put(shoulder,1,1,trim);
        }
        body.stroke(-4,-5,2,-2,-6,-2,lining);
        body.stroke(-2,-6,-2,-2,-6,-4,shade(lining,126));
        body.stroke(-4,5,4,3,5,-1,shade(lining,120));
        body.stroke(-4,5,3,3,5,-2,coat);
        body.bevel(-3,5,3,1,1,1,trim);body.put(-3,6,3,pearl);
        // Fine silver cuff and boot binding follow their own native joints.
        hand.stroke(-1,-2,1,1,-2,1,trim);
        hand.stroke(-1,1,1,1,1,1,shade(lining,134));
        hand.put(1,2,0,trim);
        boot.stroke(-1,1,1,1,1,1,shade(lining,127));
        boot.put(0,2,1,trim);
        break;
    case Friend::Smith:
        face.bevel(0,-4,4,3,3,2,hair);face.bevel(0,-4,7,2,2,2,0xf4f0e7);
        face.block(-2,-6,5,1,-3,5,lining);
        for(int s:{-1,1}) {
            face.stroke(side(s,2),4,-5,side(s,4),5,-6,hair);
            face.stroke(side(s,4),4,-6,side(s,3),5,-8,0xc5c1be,1);
            face.stroke(side(s,5),5,-6,side(s,3),6,-8,hair);
            face.stroke(side(s,3),6,-7,side(s,1),6,s<0?-10:-9,0xd4ceca);
            face.stroke(side(s,4),4,-6,side(s,2),4,-10,hair);
            face.stroke(side(s,5),1,1,side(s,4),3,3,hair);
            body.bevel(side(s,5),0,3,2,3,2,skin);
            body.stroke(side(s,7),1,3,side(s,6),2,2,shade(skin,87));
            body.stroke(side(s,4),3,4,side(s,3),4,1,lining);
            body.put(side(s,3),4,1,trim);
        }
        face.stroke(-1,5,-7,0,5,-11,hair);
        face.put(0,6,-8,0xadabae);
        body.block(-3,3,-4,2,4,0,coat);body.block(-4,4,-2,3,4,-2,lining);
        body.block(-2,5,-1,1,5,-1,shade(coat,122));
        pouch(body,-4,-2,lining,trim);
        body.stroke(3,5,-3,4,5,0,steel);body.put(4,5,1,pearl);
        hand.block(-1,-3,0,1,-2,1,lining);
        break;
    case Friend::Thief:
        for(int s:{-1,1}) {
            const int x=side(s,3);
            face.block(x,4,-4,x+s,5,-2,0x291d20);
            face.put(x,5,-3,0xbd895c);
            face.put(x,5,-2,pearl);
            face.put(x+s,5,-4,shade(lining,103));
            face.stroke(x+s,5,-1,x+2*s,5,0,lining);
            face.stroke(side(s,6),3,-4,side(s,7),3,-8,trim);
            face.put(side(s,6),4,-6,trim);
            face.put(side(s,7),4,-7,lining);
            face.put(side(s,7),4,-8,shade(trim,126));
        }
        face.stroke(1,5,2,-4,1,7,lining);
        face.stroke(-4,1,7,-7,-2,6,coat,1);
        face.stroke(-7,-2,6,-8,-3,4,lining);
        face.block(-1,4,-5,0,5,-4,lining);face.block(-1,6,-5,0,6,-5,trim);
        shawl(body,lining,coat,false);
        body.stroke(-4,5,3,3,5,-2,0x4a3029);
        pouch(body,3,-2,0x784839,trim);pouch(body,-3,-2,0x4d342b,trim);
        body.put(3,6,-2,pearl);
        hand.stroke(-1,-2,1,1,-2,1,trim);
        hand.put(-1,2,1,0xc79a6f);
        break;
    case Friend::Handmaid:
        braid(face,5,4,-1,-9,hair,trim);
        for(int s:{-1,1}) {
            face.stroke(side(s,5),5,1,side(s,3),5,3,trim);
            face.put(side(s,5),5,-5,trim);
            body.stroke(side(s,4),5,4,side(s,1),5,0,trim);
        }
        face.put(0,6,2,gold);
        shawl(body,coat,0xc56659,true);
        for(int s:{-1,1}) {
            body.stroke(side(s,6),-1,2,side(s,6),2,2,0xbd5054);
            face.stroke(side(s,6),3,-3,side(s,5),4,-5,shade(hair,93));
        }
        body.put(0,6,0,0xffcf75);
        body.stroke(0,5,0,-2,5,-4,trim);
        pouch(body,3,-2,lining,trim);
        hand.put(-1,2,0,trim);
        break;
    case Friend::Ludleth:
        for(int x=-5;x<5;++x) {
            int y=x< -3 || x>2?3:4;
            face.block(x,y,1,x,y,2,trim);
            if(x%2)face.stroke(x,y,2,x,y,x==-3?6:x==1?5:3,trim);
            face.put(x,-5,2,trim);
        }
        for(int s:{-1,1}) {
            face.block(side(s,6),-4,2,side(s,6),2,2,trim);
            face.stroke(side(s,5),2,1,side(s,4),-3,4,hair,1);
            face.stroke(side(s,6),1,1,side(s,5),-4,4,shade(hair,76));
            body.stroke(side(s,4),4,3,side(s,3),4,-3,trim);
        }
        face.put(-1,5,2,0xb34a27);
        shawl(body,0x513239,0x916f46,true);
        body.stroke(-4,4,2,-1,5,0,0xe5c28b);
        body.stroke(3,4,2,0,5,0,trim);
        body.put(0,6,0,0xe99e56);
        hand.put(-1,2,0,0xc27a4f);hand.put(0,2,0,0xecad74);
        body.block(-4,4,-4,3,4,-3,0x2c252c);
        body.put(2,5,-3,ember);body.put(1,5,-4,0x834735);
        break;
    case Friend::Knight:
        // Bulging plate courses with a pinched neck and brass cap.
        for(int z=-4;z<=4;++z) {
            int r=7-std::abs(z)/2;
            for(int x=-r;x<r;++x)for(int y=-r;y<=r;++y) {
                int d=x*x+x+y*y;
                if(d>r*r)continue;
                body.put(x,y,z,z==3||z==0||z==-3?coat:d>r*r-r?shade(lining,111):lining);
            }
        }
        face.bevel(0,0,6,3,3,1,lining);face.bevel(0,0,8,1,1,1,trim);
        face.block(-5,6,-3,4,6,-2,shadow);
        face.stroke(-4,6,-4,3,6,-4,trim);
        for(int s:{-1,1}) {
            face.stroke(side(s,5),3,2,side(s,2),2,6,trim);
            body.put(side(s,4),5,1,trim);
        }
        break;
    case Friend::Anri:
        mantle(body,4,5,0xd7ceba,0x98908c,2);
        face.block(-1,5,-5,0,5,5,trim);
        face.stroke(-1,5,4,-1,1,7,lining);
        body.block(-2,4,-5,1,4,3,coat);
        for(int s:{-1,1}) {
            face.stroke(side(s,6),3,-3,side(s,2),4,-5,shade(lining,115));
            face.put(side(s,6),4,-2,gold);
            face.put(side(s,4),4,-2,0xe9e2ce);
            face.put(side(s,3),4,-2,0x508671);
            face.put(side(s,3),4,-3,0x336657);
            face.put(side(s,5),5,-3,shade(lining,134));
            body.stroke(side(s,4),4,3,side(s,1),5,1,trim);
        }
        body.put(-1,5,0,pearl);body.put(0,5,0,trim);
        break;
    case Friend::Horace:
        for(int x=-4;x<=4;x+=2)face.stroke(x,6,-4,x,6,-1,lining);
        face.stroke(-4,6,-4,4,6,-4,trim);
        face.stroke(0,3,6,0,-4,7,coat,1);
        face.stroke(0,-4,7,0,-7,4,trim);
        for(int s:{-1,1}) {
            body.stroke(side(s,4),4,3,side(s,2),4,-3,coat);
            for(int z:{-1,1,3})body.put(side(s,3),4,z,trim);
        }
        break;
    case Friend::Gael:
        face.stroke(3,0,6,4,-4,5,coat,1);
        face.stroke(4,-4,5,3,-7,3,shade(coat,82));
        for(int s:{-1,1}) {
            face.stroke(side(s,4),4,-5,side(s,2),4,-9,hair,1);
            face.stroke(side(s,4),5,-5,side(s,2),5,-9,shade(hair,78));
            face.stroke(side(s,1),5,-5,side(s,4),5,-6,hair);
        }
        mantle(body,4,6,coat,trim,4);
        shawl(body,coat,trim,false);
        body.stroke(4,5,3,-3,4,-2,lining);pouch(body,-3,-2,lining,trim);
        break;
    case Friend::Patches:
        // A bald dome should not read as the missing hair of a player.
        face.bevel(-1,-1,2,4,3,2,shade(skin,104));
        face.stroke(-4,4,0,-3,4,-1,hair);face.block(2,4,-1,3,4,-1,hair);
        face.put(4,4,-5,0xae7457);
        shawl(body,0x785c41,lining,false);
        body.stroke(-4,4,4,4,4,-3,lining,1);
        body.stroke(-4,5,4,4,5,-3,0xa27953);
        body.block(-2,5,1,0,5,2,trim);body.put(-1,5,1,lining);
        pouch(body,3,-2,lining,trim);
        break;
    case Friend::Pilgrim:
        luggage(body,0x615e5e,trim,9);
        face.block(-4,4,-4,3,4,0,0x291f29);
        for(int s:{-1,1}) {
            face.stroke(side(s,4),5,1,side(s,3),5,-5,lining);
            body.stroke(side(s,5),4,4,side(s,2),4,-3,trim);
            body.stroke(side(s,5),-5,4,side(s,5),3,4,trim);
        }
        face.stroke(-3,5,-4,2,5,-4,shade(lining,77));body.put(-2,5,0,trim);
        break;
    case Friend::Emma:
        braid(face,-5,3,-2,-7,hair,trim);
        for(int s:{-1,1}) {
            face.stroke(side(s,5),4,3,side(s,3),4,4,trim);
            face.put(side(s,5),5,-4,gold);
        }
        face.block(-1,5,1,0,5,2,trim);face.put(0,6,1,0x7bb6d1);
        shawl(body,lining,trim,true);
        body.stroke(4,5,4,-2,5,-2,coat);
        body.stroke(3,5,4,-3,5,-2,trim);
        body.put(-3,5,-3,trim);
        break;
    case Friend::Painter:
        // Ivory smock, a blue iris and a few flecks of the mixed pigment.
        face.put(-3,3,-4,0x628cc0);face.put(2,3,-4,0x628cc0);
        body.block(-3,3,-4,2,4,1,0xcbbca8);
        for(int s:{-1,1})body.stroke(side(s,3),4,1,side(s,3),3,4,trim);
        body.stroke(-1,5,-1,-2,5,-2,0x7e4451);body.put(-2,5,0,0x9d6544);
        body.stroke(1,5,-4,1,5,-3,0x384582);body.put(2,5,0,0x548bab);
        hand.put(-1,2,1,0x515d92);
        break;
    case Friend::Corvian:
        for(int s:{-1,1}) {
            for(int n=1;n<=5;++n) {
                int x=side(s,n);
                barb(face,x,0,1,x+s,-4-n,6-n%3,coat,lining);
                barb(body,x,2,4,x+s*2,0,-2-n%3,coat,lining);
            }
            face.block(side(s,4),4,-3,side(s,4),4,-2,pearl);
            face.put(side(s,4),5,-3,0xb5cbf3);
        }
        face.bevel(0,5,-4,2,2,1,trim);face.block(-1,6,-5,0,8,-4,0x7d7580);
        face.put(0,8,-6,shadow);
        mantle(body,4,5,coat,lining,3);
        break;
    case Friend::Lapp:
        face.block(-4,6,-2,3,6,-2,shadow);
        for(int s:{-1,1}) {
            face.stroke(side(s,5),5,-3,side(s,2),5,-4,lining);
            face.stroke(side(s,4),4,2,side(s,3),1,5,trim);
            body.stroke(side(s,6),2,2,side(s,3),4,0,trim);
        }
        face.stroke(-4,6,2,-2,6,-1,shade(lining,60));
        luggage(body,0x563e36,0x986943,4);pouch(body,-3,-2,coat,trim);
        boot.stroke(-2,2,0,2,2,0,trim);
        break;
    case Friend::Shira:
        braid(face,5,3,-2,-9,hair,trim);
        for(int s:{-1,1}) {
            face.stroke(side(s,5),4,2,side(s,1),5,0,trim);
            body.stroke(side(s,4),5,4,side(s,2),5,0,trim);
        }
        face.put(0,5,-1,0x7eb6dc);
        shawl(body,coat,trim,true);
        mantle(body,3,6,lining,trim,2);
        body.bevel(0,5,0,1,1,1,trim);body.put(0,6,0,0x61b6ce);
        break;
    case Friend::Hag:
        braid(face,5,3,0,-9,hair,trim);
        luggage(body,0x68605a,0x433737,8);
        body.bevel(-2,-9,5,3,3,3,0x80766c);
        body.bevel(3,-8,3,2,3,2,0x695c52);
        body.put(-3,-12,4,0x4c463d);body.put(0,-11,6,trim);
        shawl(body,lining,coat,false);
        pouch(body,-3,-2,0x77493b,trim);pouch(body,3,-2,0x583b2f,trim);
        break;
    }
    model.skull=face.bake(device);model.chest=body.bake(device);
    model.hands=hand.bake(device);model.feet=boot.bake(device);
    model.right=keepsake(f,device,trim);model.hideRight=!model.right;
    model.hideLeft=true;
    return &model;
}
