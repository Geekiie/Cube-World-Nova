// Included in VigilRosterArt.h, in the art namespace.
inline void circlet(Clay &g,int z,int peak,Ink trim,Ink gem) {
    g.block(-5,5,z,5,6,z,trim);
    for(int s:{-1,1}) {
        g.block(5*s,-4,z,6*s,5,z,trim);
        g.stroke(4*s,5,z,6*s,3,peak-1,trim);
        g.stroke(2*s,6,z,3*s,5,peak-2,trim);
        g.put(6*s,3,peak-1,gem);
    }
    barb(g,0,6,z,0,5,peak,trim,gem);
    g.put(0,7,z,gem);
}
inline void skullFace(Clay &g,Ink c,Ink eye) {
    g.bevel(0,1,1,5,5,4,c);
    g.bevel(0,3,-3,4,3,2,c);
    for(int s:{-1,1}) {
        g.block(2*s,6,0,4*s,6,2,shadow);
        g.put(3*s,7,0,eye);g.put(5*s,5,-2,shadow);
        g.stroke(4*s,6,-1,3*s,6,-2,c);
    }
    g.block(0,6,-1,0,6,0,shadow);
    g.block(-3,6,-3,3,6,-3,shadow);
    for(int i=-3;i<=3;i+=2)g.put(i,6,-3,pearl);
}
inline void helm(Clay &g,int k,Pigment p,int phase) {
    const auto [cloth,metal,edge,fire]=p;
    const Form f=castList[k].form;
    const Ink eye=k==167 || f==Form::Deacon || f==Form::Yhorm || (k==17 && phase>1)?0xff4032:fire;
    const bool visor=f==Form::Horace || f==Form::Gundyr || f==Form::Slayer || f==Form::Lorian ||
        f==Form::Knight || f==Form::Silver || f==Form::Cathedral || f==Form::Cinder ||
        f==Form::Dancer || f==Form::BlackKnight || f==Form::Soldier || f==Form::Witch ||
        f==Form::Havel || f==Form::Winged || f==Form::Outrider || f==Form::Vilhelm ||
        f==Form::Gravetender || f==Form::PontiffKnight;
    const bool face=f==Form::Wild || f==Form::Deacon || f==Form::Peasant ||
        f==Form::Friede || f==Form::Halflight || f==Form::Aldrich || f==Form::PrinceChild ||
        f==Form::Carrier || f==Form::Husk || f==Form::Giant || f==Form::King || f==Form::Evangelist;
    if(f==Form::Harald) {
        // Empty neck with charred roots in place of a head.
        for(int s:{-1,1}) {
            g.stroke(4*s,0,-5,5*s,-2,0,cloth,1);
            g.stroke(5*s,-2,0,3*s,-1,2,metal);
        }
        return;
    }
    g.bevel(0,0,0,6,5,5,cloth,2);
    g.bevel(0,1,0,5,5,4,face?(f==Form::Husk || f==Form::Peasant?0x956954:0xd6b398):visor?metal:coal);
    g.block(-4,6,-1,4,6,1,face?0xc2977e:shadow);
    for(int s:{-1,1}) {
        g.block(2*s,7,0,3*s,7,face?1:0,face?shadow:eye);
        if(face)g.put(2*s,7,1,pearl);
        g.block(5*s,3,-3,5*s,5,2,cloth);
        g.stroke(s,6,1,4*s,6,2,face?cloth:edge);
        g.block(3*s,-4,-3,4*s,-4,3,metal);
        if(visor) {
            g.block(4*s,6,-3,4*s,6,0,edge);
            g.stroke(3*s,6,-4,s,7,-2,cloth);
            g.stroke(5*s,5,0,5*s,2,3,edge);
            g.put(5*s,5,-1,gold);
        }
    }
    if(face)g.block(-1,6,-2,1,6,-2,0x81554d);
    if(visor) {
        g.block(0,6,-4,0,7,3,edge);
        g.block(0,-4,5,0,3,5,edge);
    }
    switch(f) {
    case Form::Horace:
        g.bevel(0,0,4,6,5,2,metal);
        g.block(-5,6,1,5,6,2,edge);
        for(int x=-4;x<=4;x+=2)g.block(x,7,-4,x,7,0,metal);
        g.block(-3,7,-5,3,7,-4,cloth);g.stroke(-3,7,4,2,7,-2,blood);
        break;
    case Form::Gundyr:
        // Tower helm with a fluted brow, divided lower mask and an open crest.
        g.bevel(0,0,5,5,4,2,metal);
        for(int s:{-1,1}) {
            g.stroke(5*s,0,5,3*s,-1,10,metal,1);
            g.stroke(6*s,0,6,4*s,-1,11,edge);
            g.stroke(4*s,5,2,2*s,3,7,edge);
            g.block(2*s,6,-3,2*s,6,-1,shadow);
            if(k==17 && phase>1)g.stroke(s*4,6,0,s*6,1,2,ember);
        }
        g.block(0,4,4,0,4,8,edge);
        if(k==0)g.stroke(-2,7,-4,4,7,-2,blood);
        break;
    case Form::Sage: case Form::Evangelist:
        if(f==Form::Sage) {
            skullFace(g,0xac9e9e,fire);
            g.block(-3,6,-4,3,6,-2,shadow);
            for(int s:{-1,1})g.stroke(4*s,4,1,4*s,3,-6,edge,1);
        } else {
            g.block(-3,6,-3,3,6,-2,0x872734);
            g.block(-2,7,-2,2,7,-2,pearl);
        }
        for(int x=-11;x<=11;++x)for(int y=-9;y<=9;++y) {
            int d=x*x+y*y;
            if(d<=121)g.put(x,y,3+(x>5?(x-4)/3:y<-4?-1:0),d>95?metal:cloth);
        }
        for(int z=4;z<=10;++z) {
            int w=(f==Form::Sage?10-z:13-z);
            g.block(-w+(z-5)/2,-w,z,w+(z-5)/2,w,z,z==5?edge:cloth);
        }
        if(f==Form::Sage)g.stroke(2,0,10,7,0,9,metal);
        else g.block(-1,5,4,1,6,6,gold);
        break;
    case Form::Deacon: case Form::Priest:
        for(int s:{-1,1})g.block(5*s,1,-2,5*s,4,3,bone);
        if(k==5 || k==164 || k==120) {
            g.bevel(0,0,6,5,4,3,k==5?blood:edge);
            g.block(0,4,4,0,5,10,gold);g.block(-2,4,8,2,5,8,gold);
            for(int s:{-1,1})g.stroke(5*s,4,6,0,4,10,bone);
        } else {
            g.bevel(0,0,4,5,4,2,0xc09883);
            g.block(-2,6,-3,2,6,-2,shadow);
        }
        break;
    case Form::Watcher: case Form::Follower:
        for(int z=3;z<=10;++z) {
            const int w=(10-z)*6/7;
            g.block(-w,-w,z,w,w,z,metal);
            g.put(0,w,z,edge);
        }
        g.bevel(0,0,3,8,7,1,metal);
        g.block(-7,7,3,7,7,3,edge);
        g.block(-5,6,-4,5,7,-2,f==Form::Watcher?0x742f36:cloth);
        g.stroke(-5,6,-1,1,7,-4,metal);
        for(int s:{-1,1})g.stroke(s,6,1,4*s,7,2,shadow);
        if(f==Form::Watcher) {
            g.block(-1,-1,7,1,1,9,metal);
            g.stroke(0,1,9,0,0,11,edge);
            g.stroke(0,0,10,-4,-3,8,0x843441);
            g.stroke(-4,-3,8,-6,-7,7,0x642e32);
            g.stroke(-6,-7,7,-8,-7,4,k==6 && phase>1?ember:0x843441);
            for(int s:{-1,1})g.stroke(5*s,4,4,s,2,8,edge);
        }
        break;
    case Form::Wolnir: case Form::Skeleton: case Form::Carthus: case Form::Wraith:
        skullFace(g,f==Form::Wraith?steel:bone,eye);
        if(f==Form::Wolnir) {
            circlet(g,4,10,gold,pearl);
            for(int s:{-1,1}) {
                g.stroke(4*s,3,5,9*s,-2,7,gold);
                g.stroke(s*5,6,-1,s*5,4,3,0x927357);
                g.stroke(3*s,7,-2,5*s,6,-2,0xaa906d);
                g.stroke(4*s,6,5,s,7,6,0x96653c);
                g.put(s,7,6,pearl);
            }
            g.stroke(0,6,5,-1,6,3,0x927357);
            g.put(-2,6,3,0xaa906d);
        }
        if(f==Form::Carthus) {
            g.bevel(0,0,4,6,5,2,metal);g.block(-4,6,2,4,6,2,cloth);
            g.stroke(-6,0,3,-8,-5,-4,blood,1);
        }
        if(f==Form::Wraith)for(int s:{-1,1})barb(g,s*4,0,4,s*7,-4,10,cloth,edge);
        break;
    case Form::Demon: case Form::Goat: case Form::Millwood: case Form::Birch:
        for(int s:{-1,1}) {
            const Ink tip=f==Form::Demon && (phase>1 || k==61)?ember:edge;
            g.stroke(5*s,1,2,9*s,-2,5,metal,1);
            barb(g,9*s,-2,5,6*s,-4,10,metal,tip);
            if(f==Form::Millwood || k==8 || f==Form::Birch) {
                g.stroke(8*s,-2,7,10*s,-1,10,edge);
                g.stroke(6*s,0,4,5*s,2,8,tip);
            }
            if(f==Form::Demon) {
                g.stroke(s*4,6,-3,s*2,6,-1,ember);
                g.stroke(s*2,7,-2,s*4,7,0,gold);
            }
        }
        if(f==Form::Goat || f==Form::Demon) {
            g.bevel(0,5,-2,3,3,2,cloth);
            for(int s:{-1,1})g.stroke(2*s,8,-3,3*s,9,-1,bone);
            g.block(-1,7,-3,1,7,-1,shadow);
            if(f==Form::Demon)fracture(g,1,6,4,fire);
        }
        if(f==Form::Birch)for(int i=-4;i<=4;i+=2)barb(g,i,-1,4,i*2,-2,11,metal,edge);
        break;
    case Form::Pontiff: case Form::Aldrich: case Form::Lorian: case Form::PrinceChild:
    case Form::King: case Form::Witch: case Form::Judicator:
        if(f!=Form::Lorian)for(int s:{-1,1})for(int n=0;n<4;++n) {
            const bool storm=f==Form::King;
            const Ink hair=storm || f==Form::PrinceChild || f==Form::Aldrich?0xe0dada:metal;
            barb(g,s*(4+n%2),2-n*2,3,s*(storm?7+n:5+n),-6-n,
                 storm?11-n:-7-n,hair,n%2?hair:edge);
        }
        if(f==Form::King) {
            for(int i=-4;i<=4;++i)barb(g,i,0,4,i*2,-5,11-std::abs(i%3),pearl,steel);
            g.block(-4,6,1,4,6,1,shadow);
        }
        if(f==Form::Pontiff)g.bevel(0,0,5,5,4,3,metal);
        circlet(g,3,f==Form::Lorian?8:10,f==Form::Witch?edge:gold,fire);
        if(f==Form::Judicator)for(int n=-4;n<=4;n+=2)
            g.stroke(n,6,-2,n,4,-8+std::abs(n)/2,edge,1);
        break;
    case Form::Yhorm: case Form::Gael: case Form::Friede: case Form::Hood:
    case Form::Slave: case Form::Murk: case Form::Pilgrim: case Form::Warden:
    case Form::Ringed: case Form::Ariandel: case Form::Scholar: case Form::Thrall:
        for(int s:{-1,1}) {
            g.stroke(0,6,4,5*s,5,1,cloth,1);
            g.stroke(5*s,5,1,5*s,4,-4,cloth,1);
            g.stroke(s,7,3,5*s,7,1,metal);
        }
        if(f==Form::Gael || f==Form::Thrall || f==Form::Scholar)
            barb(g,0,0,5,-3,-6,10,cloth,metal);
        if(f==Form::Gael || f==Form::Ariandel)for(int i=-3;i<=3;++i)
            g.stroke(i,6,-2,i,4,-8+std::abs(i),i%2?edge:steel);
        if(f==Form::Ariandel) {
            g.stroke(0,6,3,0,8,-2,0xbfa476);
            g.put(0,8,-3,bone);
            for(int s:{-1,1}) {
                g.stroke(5*s,4,3,s,7,2,shadow);
                g.put(2*s,7,1,gold);
                for(int i=0;i<4;++i) {
                    barb(g,s*4,3-i,2,s*(6+i),1-i,-7+i,0x424154,steel);
                    g.stroke(s*(1+i),7,-1,s*(2+i),6,-9+i,0xcfc5b8);
                }
            }
        }
        if(f==Form::Friede) {
            g.stroke(-4,6,2,-4,6,-6,0xb9ab94);
            g.stroke(4,6,1,4,6,-4,bone);
        }
        if(f==Form::Yhorm || f==Form::Ringed) {
            g.block(-3,6,-4,3,6,-1,shadow);
            for(int s:{-1,1})g.stroke(4*s,6,-1,s*5,6,-4,edge);
        }
        if(f==Form::Thrall) {
            g.block(-4,6,-2,4,6,-2,bone);
            for(int x=-3;x<=3;x+=2)g.put(x,6,-2,shadow);
        }
        break;
    case Form::Dancer: case Form::PontiffKnight: case Form::Outrider:
        for(int s:{-1,1}) {
            g.stroke(0,7,-4,5*s,6,1,edge);
            g.stroke(2*s,6,2,6*s,-1,6,edge,1);
            barb(g,5*s,-1,5,4*s,-6,10,metal,ice);
            for(int z=1;z<5;++z)g.stroke(s*5,5,-z,s*(5+z),-4,-z+2,steel);
        }
        if(f==Form::Dancer)for(int x=-5;x<=5;++x)
            g.stroke(x,-4,4,x,-10,-5+std::abs(x),x%2?0x95a9cf:0xc2d1e6);
        break;
    case Form::Cinder: case Form::Slayer: case Form::Silver: case Form::BlackKnight:
    case Form::Knight: case Form::Winged: case Form::Gargoyle:
        for(int s:{-1,1}) {
            if(f==Form::Silver || f==Form::Slayer || f==Form::BlackKnight || f==Form::Gargoyle) {
                barb(g,s*5,1,2,s*9,-5,9,metal,edge);
                g.stroke(s*5,4,2,s*8,-3,7,edge);
            }
            if(f==Form::Slayer)barb(g,s*3,4,2,s*2,9,5,metal,gold);
            if(f==Form::Cinder) {
                barb(g,s*4,0,4,6*s,-2,9,cloth,ember);
                fracture(g,s,6,4,gold);
            }
            g.stroke(4*s,6,-1,s,7,-4,edge);
        }
        if(f==Form::Knight || f==Form::Winged) {
            g.block(-1,-2,4,1,4,7,edge);
            g.stroke(0,2,8,0,-6,7,cloth,1);
            g.stroke(0,-5,7,0,-9,2,cloth,1);
            g.stroke(0,2,9,0,-6,8,f==Form::Knight?blood:bone);
        }
        break;
    case Form::Wild: case Form::Halflight: case Form::Guardian:
        for(int x=-5;x<=5;++x)g.stroke(x,3,4,x,-5,5-std::abs(x%3),metal,1);
        if(f==Form::Guardian) {
            g.bevel(0,0,1,6,6,5,edge);
            g.block(-3,6,0,3,6,0,shadow);
            g.stroke(0,6,-3,0,6,3,gold);
        } else if(f==Form::Wild)g.stroke(0,-3,4,0,-7,7,cloth,1);
        else circlet(g,3,7,gold,ice);
        break;
    case Form::Wax: case Form::Jailer: case Form::Husk: case Form::Giant:
        if(f==Form::Giant) {
            g.bevel(0,0,4,6,5,2,cloth);
            g.block(-5,7,0,5,7,2,metal);
            for(int i=-4;i<=4;i+=2)g.put(i,7,1,edge);
        } else if(f==Form::Husk) {
            for(int n=0;n<6;++n)barb(g,n-3,3,3,2*n-5,4,6+n%3,bone,cloth);
        } else {
            const Ink c=f==Form::Wax?bone:0xb99a85;
            g.bevel(0,2,0,5,5,5,c);
            if(f==Form::Wax)for(int x=-4;x<=4;x+=2)g.stroke(x,6,2,x,6,-4-(x*x%3),pearl);
            else {
                g.block(-3,7,0,3,7,0,cloth);
                g.stroke(-3,7,-1,0,7,-3,shadow);g.stroke(3,7,-1,0,7,-3,shadow);
            }
        }
        break;
    case Form::Raven: case Form::Locust: case Form::Snake: case Form::Fly:
        if(f==Form::Raven) {
            g.bevel(0,6,-1,2,3,1,edge);
            g.stroke(0,8,-1,0,11,-3,metal,1);
            for(int s:{-1,1})for(int j=0;j<3;++j)barb(g,s*4,-1,2-j,s*(6+j),-6,6-j*2,cloth,metal);
        } else if(f==Form::Snake) {
            g.bevel(0,5,-2,4,4,2,metal);
            g.block(-3,9,-2,3,9,-2,shadow);
            for(int s:{-1,1}) {
                g.stroke(s*3,9,-1,s*3,10,-3,bone);
                g.stroke(s*5,0,2,s*8,-2,4,edge);
            }
            g.stroke(0,9,-2,-1,11,-3,blood);
        } else for(int s:{-1,1}) {
            g.bevel(s*4,5,1,2,2,3,fire);g.put(s*4,7,2,pearl);
            g.stroke(s*2,1,4,s*5,4,10,edge);g.stroke(s*3,6,-2,s,8,-5,metal);
        }
        break;
    case Form::Mimic: case Form::Cage: case Form::Serpent:
    case Form::Worm: case Form::Grub: case Form::Orb: case Form::Wheel:
    case Form::Boulder: case Form::Angel: case Form::Butterfly:case Form::Greatwood:
        break; // independent meshes
    default:
        if(f==Form::Peasant || f==Form::Carrier) {
            g.bevel(0,0,3,8,7,1,metal);
            g.bevel(0,0,5,5,4,2,cloth);
            g.block(-5,6,4,5,6,4,edge);
        } else if(f==Form::Cathedral || f==Form::Havel || f==Form::Vilhelm) {
            g.bevel(0,0,3,6,6,3,metal);
            g.block(-5,6,0,5,7,1,shadow);
            g.block(-4,7,2,4,7,2,edge);
            for(int x=-3;x<=3;x+=2)g.block(x,6,-3,x,6,-2,shadow);
            if(f==Form::Cathedral)g.block(0,6,-4,0,7,6,gold);
            if(f==Form::Vilhelm)g.stroke(0,4,6,0,-5,7,edge);
        } else {
            g.bevel(0,0,4,6,5,2,metal);
            g.block(-4,6,3,4,6,3,edge);
            if(f==Form::Hunter || f==Form::Mercenary)g.block(-4,6,-3,4,6,-2,cloth);
        }
        break;
    }
}

inline void mantle(Clay &g,int breadth,int length,Ink cloth,Ink trim,int tears) {
    for(int z=4;z>=-length;--z) {
        const int y=-4-(5-z)/3,w=breadth+(5-z)/5;
        for(int x=-w;x<=w;++x) {
            const int fray=tears?((std::abs(x*7+13)+x*x)%tears):0;
            if(z<fray-length)continue;
            g.put(x,y-((x+21)%4==0),z,std::abs(x)==w || z==fray-length?trim:cloth);
        }
    }
}
inline void robe(Clay &g,int w,int length,Ink main,Ink border) {
    for(int z=3;z>=-length;--z) {
        int x=w+(3-z)/5,y=3+(3-z)/7;
        g.block(-x,-y,z,x,y,z,z==-length?border:main);
        for(int s:{-1,1}) {
            g.put((x-1)*s,y,z,border);
            g.put(2*s,y,z,border);
            g.put(x*s,y,z,0);g.put(x*s,-y,z,0);
        }
    }
}
inline void chest(Clay &g,int k,Pigment p,int phase) {
    const auto [cloth,metal,edge,fire]=p;
    const auto &a=castList[k]; const auto f=a.form;
    const bool heavy=f==Form::Horace || f==Form::Gundyr || f==Form::Knight || f==Form::Slayer || f==Form::Lorian ||
        f==Form::BlackKnight || f==Form::Havel || f==Form::Silver || f==Form::Yhorm ||
        f==Form::Cathedral || f==Form::Winged || f==Form::Vilhelm || f==Form::Ringed ||
        f==Form::Millwood || f==Form::Cinder || f==Form::Gael || f==Form::Harald;
    const bool cleric=f==Form::Deacon || f==Form::Evangelist || f==Form::Priest ||
        f==Form::Sage || f==Form::Friede || f==Form::Pontiff || f==Form::Witch ||
        f==Form::Scholar || f==Form::Wax || f==Form::Jailer || f==Form::Judicator;
    const bool stout=f==Form::Winged || f==Form::Harald || f==Form::Evangelist || k==165;
    g.bevel(0,0,0,stout?7:5,stout?5:3,5,cloth);
    if(heavy || a.style==Role::Guard) {
        g.bevel(0,1,1,5,3,4,metal);
        for(int s:{-1,1}) {
            g.stroke(0,4,1,4*s,4,3,edge);
            g.stroke(0,4,-2,4*s,4,0,cloth);
            g.bevel(6*s,0,3,heavy?3:2,4,2,metal);
            g.stroke(s*5,4,3,s*8,3,3,edge);
            if(heavy) {
                g.stroke(6*s,4,2,9*s,2,2,cloth);
                g.bevel(4*s,0,-4,2,3,2,metal);
                g.block(4*s,3,-4,5*s,3,-4,edge);
            }
        }
    } else {
        g.stroke(-4,3,4,4,3,-3,metal,1);
        g.stroke(-4,4,4,4,4,-3,edge);
    }
    g.block(-5,3,-3,5,4,-3,coal);g.bevel(0,4,-3,2,1,1,gold);
    g.block(-1,5,-3,1,5,-3,cloth);
    if(cleric) {
        robe(g,stout?6:4,7,cloth,metal);
        for(int s:{-1,1}) {
            g.stroke(s*4,4,4,s,4,1,edge);
            g.stroke(s*4,5,4,s*3,5,-6,metal);
        }
        g.put(0,5,1,fire);
    }
    switch(f) {
    case Form::Gundyr:
        g.bevel(-7,0,4,4,5,3,metal);
        for(int i=0;i<=3;++i)g.stroke(-10+i,4,5,-7+i,5,2,edge);
        for(int x=-4;x<=4;x+=2)g.block(x,4,-6,x,4,-4,edge);
        if(!k && phase==1)g.stroke(0,5,0,-3,9,4,0x843730,1);
        break;
    case Form::Sage:
        mantle(g,5,7,metal,edge,4);
        for(int s:{-1,1})for(int i=0;i<=3;++i)g.stroke(5*s,2-i,5,(6+i)*s,3-i,-2-i,cloth,1);
        g.bevel(0,5,1,1,1,2,fire);
        break;
    case Form::Deacon: case Form::Priest:
        for(int s:{-1,1}) {
            g.block(s*3,5,-6,s*4,5,3,0x972c3d);g.block(s*3,6,-5,s*3,6,4,gold);
            g.stroke(s*4,5,4,0,5,0,gold);
        }
        g.block(0,5,-2,0,5,0,k==5?ember:bone);
        if(k==5 && phase>1)for(int s:{-1,1})barb(g,5*s,-2,3,9*s,-5,10,blood,ember);
        break;
    case Form::Watcher: case Form::Warden: case Form::Follower:
        mantle(g,4,7,cloth,metal,5);
        g.bevel(0,-1,4,7,5,2,f==Form::Watcher?0x6c3032:metal);
        for(int s:{-1,1})g.stroke(0,5,2,6*s,3,4,edge);
        g.stroke(-5,-4,4,-8,-7,-4,0x883a34,1);
        if(k==6 && phase>1)fracture(g,1,4,4,gold);
        break;
    case Form::Wolnir: case Form::Carthus: case Form::Skeleton: case Form::Wraith: {
        const bool lord=f==Form::Wolnir;
        const Ink ribs=f==Form::Wraith?steel:bone;
        const int w=lord?8:5;
        g.block(-6,-4,-4,6,5,5,0);
        g.block(-1,-1,-5,1,1,4,ribs);
        for(int s:{-1,1})for(int z=-2;z<=4;z+=2) {
            g.stroke(s,0,z,w*s,1,z+1,ribs);
            g.stroke(w*s,1,z+1,(w-1)*s,4,z,ribs);
            g.stroke((w-1)*s,4,z,s,4,z-1,ribs);
        }
        g.block(0,4,-1,0,4,4,ribs);
        if(lord) {
            mantle(g,7,7,cloth,shadow,4);
            for(int s:{-1,1}) {
                g.stroke(8*s,3,4,0,5,-2,0xa57347,1);
                for(int i=0;i<5;++i)g.rim(s*(8-2*i),5+i/3,4-i*3/2,1,gold);
            }
            g.bevel(0,5,-3,2,1,2,0x387b94);g.put(0,6,-2,ice);
            for(int x=-10;x<=10;++x) {
                const int z=-5+std::abs(x%3);
                g.stroke(x,-3,-6,x,4,z-1,0x2a2535,1);
                g.stroke(x,4,z-1,x,5+x%3,z+x%4-2,x%2?shadow:0x463641);
                if(x%3==0)g.stroke(x,3,z,x+1,2,z+2,shadow);
            }
        }
        break;
    }
    case Form::Demon: case Form::Goat: case Form::Birch:
        for(int s:{-1,1}) {
            for(int i=0;i<4;++i)barb(g,4*s,-i,3,(6+i)*s,-i-1,5+i,metal,edge);
            if(f==Form::Demon) {
                fracture(g,s,4,4,fire);
                for(int i=0;i<3;++i)barb(g,3*s,-2,3-i,6*s,-7,7-i,cloth,phase>1?ember:metal);
            } else {
                g.stroke(3*s,3,3,5*s,5,-2,bone);
                g.stroke(5*s,-1,-2,8*s,-2,-6,metal,1);
            }
        }
        if(f==Form::Birch)for(int x=-4;x<=4;x+=2)g.stroke(x,1,0,x*2,2,-8,metal,1);
        break;
    case Form::Pontiff: case Form::Witch: case Form::Dancer: case Form::PontiffKnight:
    case Form::Outrider:
        mantle(g,4,8,f==Form::Dancer?0x8ca7cf:metal,edge,4);
        for(int s:{-1,1}) {
            for(int i=0;i<3;++i)g.stroke(3*s,4,4-i*2,s*7,-3,3-i*2,edge);
            g.stroke(5*s,3,3,0,5,-2,metal);
            if(f==Form::Dancer)for(int i=0;i<6;++i) {
                const int x=(5+i)*s, h=5-i%2;
                g.stroke((4+i/2)*s,-2,4,x,-7,h,i%2?edge:0x9cb1cf);
                g.stroke(x,-7,h,x+s*2,-11,-4+i,i%2?0x8aa0cb:0xacc5ed);
                g.stroke(x+s*2,-11,-4+i,x+s,-13,-6+i,edge);
            }
        }
        if(f==Form::Pontiff)g.block(0,5,-6,0,5,2,gold);
        break;
    case Form::Aldrich:
        g.bevel(0,-2,-5,9,8,4,coal);
        for(int x=-8;x<=8;x+=2) {
            const int u=(x+10)/2;
            barb(g,x,4,-6,x+u%2,7,-3+u%4,cloth,phase>1?ember:metal);
            g.stroke(x,5,-6,x+1,6+u%3,-7,0x473359,1);
            g.stroke(x+1,6+u%3,-7,x,8+u%4,-6+u%2,u%2?metal:0x62435e);
            if(u==2 || u==6) {
                g.bevel(x,7,-6,1,2,2,0x97786e);
                g.put(x,9,-6,shadow);
            }
            barb(g,x,-6,-5,x,-10,3+(x*x)%5,metal,phase>1?gold:cloth);
        }
        g.stroke(-5,3,4,3,4,-1,bone,1);
        break;
    case Form::Yhorm: case Form::Gael: case Form::Cinder: case Form::King:
        mantle(g,5,8,cloth,f==Form::Gael?0xb64045:metal,6);
        if(f==Form::Gael) {
            g.bevel(0,-1,5,7,5,2,0x8d2832);
            for(int i=-4;i<=4;++i) {
                g.stroke(i,-5,4,i*2,-10,-4+i%3,0x8b2b36,1);
                if(i!=-2 && i!=2) {
                    const int tip=i*2+4;
                    g.stroke(i*2,-10,-4+i%3,tip,-13,phase>1?3+i%4:-3+i%4,
                             i%2?0xaa2e36:0x76213b);
                    g.put(tip,-14,phase>1?3+i%4:-3+i%4,phase==3?ember:blood);
                }
                if(phase>1)barb(g,i,-6,3,i*2,-11,7+i%3,0xad3141,phase>2?0xff8068:blood);
            }
        }
        if(phase>1 || f==Form::Cinder)for(int s:{-1,1})fracture(g,s,5,3,gold);
        break;
    case Form::Slayer: case Form::Lorian: case Form::Silver: case Form::Knight:
    case Form::Horace: case Form::Cathedral: case Form::BlackKnight: case Form::Vilhelm:
        mantle(g,4,6,cloth,metal,f==Form::Slayer?5:2);
        for(int s:{-1,1}) {
            g.stroke(0,5,2,s*4,4,4,gold);
            g.stroke(0,5,-1,s*3,4,2,edge);
            if(f==Form::Slayer || f==Form::Lorian)barb(g,s*7,0,4,s*10,-3,7,metal,edge);
        }
        if(f==Form::Horace)g.stroke(-4,5,4,3,5,-3,blood);
        if(f==Form::Lorian)fracture(g,-1,5,3,ember);
        break;
    case Form::Winged: case Form::Harald: case Form::Havel: case Form::Millwood:
        g.bevel(0,1,0,7,5,5,metal);
        for(int z=-3;z<=4;z+=3)g.block(-6,6,z,6,6,z,cloth);
        for(int s:{-1,1}) {
            g.stroke(2*s,6,-4,5*s,6,4,edge);
            if(f==Form::Harald || f==Form::Millwood)
                for(int i=0;i<4;++i)barb(g,6*s,i,4,(7+i)*s,i,-1-i,cloth,edge);
        }
        if(f==Form::Harald)g.bevel(0,2,5,5,4,2,shadow);
        if(f==Form::Winged)g.rim(0,6,1,3,gold);
        break;
    case Form::Ringed:
        g.rim(0,5,1,3,ember);g.rim(0,5,1,2,shadow);
        g.block(-1,5,0,1,5,2,shadow);
        g.put(-2,5,3,gold);g.put(2,5,-1,gold);mantle(g,4,8,cloth,ember,6);
        break;
    case Form::Ariandel: case Form::Crucified:
        g.block(-1,-5,-7,1,-4,11,0x674534);
        g.block(-10,-5,2,10,-4,4,0x845b3a);
        for(int s:{-1,1}) {
            g.stroke(6*s,-4,3,0,5,-3,steel);
            if(f==Form::Ariandel) {
                g.block(s*5,-5,-6,s*6,-4,9,metal);
                g.stroke(s*5,-4,8,0,-4,11,gold);
                // A ragged mantle hangs over both shoulders and the chair.
                for(int i=0;i<6;++i) {
                    const int z=8-2*i;
                    barb(g,4*s,2,z,s*(10+i%3),-1,z-2,0x383648,0x757182);
                    barb(g,6*s,-1,z,s*(12-i%3),-6,z-4,0x272634,0x534c5a);
                    g.stroke(4*s,3,z,8*s,2,z-3,0x5a5762);
                }
            }
        }
        break;
    case Form::Pilgrim: case Form::Carrier: case Form::Murk:
        g.bevel(0,-5,3,6,4,7,metal);
        for(int i=-4;i<=4;i+=2)g.block(i,-10,-4,i,-9,10,cloth);
        for(int i=-4;i<=10;i+=4)g.block(-6,-10,i,6,-9,i,edge);
        break;
    case Form::Giant: case Form::Husk: case Form::Wild: case Form::Gravetender:
        g.bevel(0,1,1,5,3,4,k==22?0xc7a680:0x997867);
        for(int s:{-1,1})for(int z=-1;z<=3;z+=2)g.stroke(s,4,z,s*4,4,z+1,cloth);
        g.block(-5,4,-3,5,4,-2,metal);
        if(f==Form::Giant)for(int s:{-1,1})g.stroke(6*s,3,4,0,5,-1,edge);
        break;
    default:
        if(f==Form::Raven || f==Form::Snake || f==Form::Peasant || f==Form::Guardian ||
           f==Form::PrinceChild || f==Form::Halflight)mantle(g,4,6,cloth,metal,4);
        if(a.style==Role::Archer) {
            g.stroke(-3,-4,-4,4,-5,4,cloth,1);
            for(int x=1;x<=4;++x)g.stroke(x,-6,0,x+4,-6,8,x%2?edge:metal);
        }
        break;
    }
}
