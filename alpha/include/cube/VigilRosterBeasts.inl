// Included in VigilRosterArt.h. Heads and moving lower jaws share their 23-cube origin.
inline void crystal(Clay &g,int x,int y,int z,int height,Ink c) {
    g.stroke(x,y,z,x,y-1,z+height-1,c,1);
    g.stroke(x+1,y+1,z+1,x+1,y,z+height-2,ice);
    g.put(x,y-1,z+height,pearl);
}
inline void corruption(Clay &g) {
    // The infection erupts from the knight's back, leaving his helmet and weapon in place.
    // Coordinates relative to his shoulders, just aft of the neck.
    for(int n=0;n<5;++n) {
        int x=3*n-6;
        g.stroke(x,0,0,x*2,-4,7+n,coal,1);
        g.stroke(x*2,-4,7+n,x*2+3,0,12+n,shadow,1);
        g.stroke(x*2+3,0,12+n,x*2,2,16+n,0x61455a);
    }
    g.stroke(-3,0,1,-8,-1,8,shadow,3);
    g.stroke(-8,-1,8,-6,1,15,coal,3);
    // A swept jaw hinged at the blight's neck. Leave a real air gap
    // between the two rows of teeth even when viewed straight on.
    g.bevel(-5,4,16,5,5,3,shadow,2);
    g.bevel(-5,9,16,4,4,2,coal,2);
    g.bevel(-5,3,12,4,3,3,0x421d33);
    g.bevel(-5,8,9,4,5,1,coal);
    g.bevel(-5,8,10,3,4,1,0x852032);
    g.block(-7,6,12,-3,7,13,0x541932);
    g.stroke(-4,7,11,-6,13,10,blood);
    g.stroke(-4,8,11,-5,12,11,0xd94741);
    for(int s:{-1,1}) {
        int cheek=-5+s*4;
        g.stroke(cheek,3,13,cheek,6,9,coal,1);
        g.stroke(cheek,6,9,cheek-s,12,9,0x765065);
        g.stroke(cheek,6,17,cheek,10,16,shadow,1);
        g.stroke(cheek+s,7,17,cheek+s,10,16,ember);
        g.block(cheek-s,11,16,cheek,11,17,0xff511f);
        g.put(cheek,12,17,pearl);
        g.stroke(cheek+s,8,19,cheek-s,12,18,0x98637a);
        g.stroke(cheek-s,9,18,-5+s,13,17,0x593951);
        g.put(-5+s,13,16,shadow);
        for(int y=7;y<=11;y+=2) {
            int x=cheek-(y>9?s:0);
            g.block(x,y,13,x,y,15,bone);
            g.put(x,y,10,pearl);g.put(x,y,11,bone);
        }
        barb(g,-5+s*3,2,18,-5+s*7,-3,21,coal,0x996976);
    }
    for(int x=-8;x<=-2;++x) {
        const int y=std::abs(x+5)==3?12:13;
        g.block(x,y-2,14,x,y,15,coal);
        g.block(x,y-1,14,x,y,14,0xb79a86);
        g.block(x,y-1,9,x,y,9,0x9d6164);
        if(x&1)g.block(x,y,13,x,y,x==-7?12:13,pearl);
        else g.block(x,y,10,x,y,x==-4?11:10,bone);
    }
    g.stroke(3,0,1,9,2,6,shadow,2);
    g.stroke(9,2,6,13,5,9,0x977c72,2);
    for(int i=-2;i<=2;++i) {
        g.stroke(13+i,5,9,13+2*i,7,15-std::abs(i),bone);
        g.stroke(13+2*i,7,15-std::abs(i),13+2*i,9,17-std::abs(i),pearl);
    }
}
inline void snout(Clay &g,Clay &jaw,int w,Pigment p,Ink tooth) {
    auto [cloth,metal,edge,fire]=p;
    g.bevel(0,6,0,w,5,2,metal);
    g.block(1-w,5,-2,w-1,10,-2,0x662636);
    jaw.bevel(0,6,-4,w,5,1,cloth);
    jaw.block(1-w,5,-3,w-1,10,-3,blood);
    for(int s:{-1,1}) {
        g.block(s*(w-1),10,1,s*(w-1),11,1,shadow);
        g.stroke(s*w,4,0,s*w,10,0,edge);
        for(int y=4;y<=10;y+=2) {
            g.put(s*w,y,-2,tooth);
            jaw.put(s*w,y-1,-3,tooth);
        }
        g.stroke(s*(w-1),10,-1,s*(w-1),10,-3,tooth);
    }
    for(int x=2-w;x<w;x+=2)g.put(x,11,-2,tooth);
}
// Storm mount. The neck rises past the front of the saddle. Keep the skull
// narrow between the curling horns and the jaw fringe on the moving hinge.
inline void stormBird(Clay &g,Clay &jaw,Clay &b,Pigment p) {
    const auto [down,blue,quill,fire]=p;
    constexpr Ink root=0x826d5a,ivory=0xe1d9c9,web=0x424966,night=0x161828;
    b.bevel(0,-2,0,5,8,4,down,2);
    b.bevel(0,2,-1,5,5,4,blue,2);
    for(int n=0;n<=10;++n) {
        const int z=n<=3?0:n<=8?n-3:5;
        const int w=n<=2?4:n<6?3:2;
        b.bevel(0,3+n,z,w,1,w,down);
        b.stroke(-1,3+n,z+w,1,3+n,z+w,web);
        if(n%2==0)barb(b,0,n+3,z+w,0,n-1,z+w+2,blue,quill);
        for(int s:{-1,1}) {
            b.stroke(s*w,3+n,z,s*w,n+2,z-1,blue);
            if(n%2==1)barb(b,s*(w-1),n+3,z-2,s*(w+1),n+1,z-5,down,web);
        }
    }
    // The only warm accents on the back are the bridle and saddle stitching.
    b.bevel(0,-1,4,3,3,1,0x65423a);
    b.block(-2,-3,5,2,1,5,0x382b34);
    g.bevel(0,0,0,4,5,4,down,2);
    g.bevel(0,2,1,4,4,3,web,2);
    g.bevel(0,5,0,3,4,2,root);
    g.bevel(0,8,0,2,3,2,ivory);
    g.block(-1,10,-2,1,11,0,ivory);
    g.block(-1,5,-2,1,9,-2,night);
    g.stroke(0,3,3,0,10,1,pearl);
    jaw.bevel(0,5,-3,2,5,1,down);
    jaw.block(-1,3,-2,1,9,-2,0x822832);
    for(int s:{-1,1}) {
        for(int i=0;i<5;++i) {
            const int y=4-i*3;
            barb(b,4*s,y,1,6*s,y-4,-1,web,blue);
            barb(b,s*4,y,-1,5*s,y-5,-4,down,web);
            b.stroke(s*4,y,-2,s*2,y-2,-4,i%2?blue:quill);
        }
        b.stroke(s*3,-2,4,s*5,-1,1,root);
        b.put(s*5,-1,1,gold);
        // Open crescent, thicker at the base, curling back into a hooked tip.
        g.stroke(3*s,-1,2,7*s,-2,3,root,1);
        g.stroke(7*s,-2,3,10*s,-1,6,0xbba28b,1);
        g.stroke(10*s,-1,6,9*s,1,9,ivory,1);
        g.stroke(9*s,1,9,6*s,2,10,ivory,1);
        g.stroke(6*s,2,10,4*s,3,8,pearl);
        g.stroke(4*s,3,8,5*s,3,7,root);
        g.stroke(9*s,2,10,7*s,3,10,pearl);
        g.stroke(4*s,0,3,5*s,0,2,ivory);
        g.stroke(5*s,0,2,7*s,0,3,root);
        // A pale brow over a luminous inset eye, then swept cheek feathers.
        g.stroke(2*s,5,2,5*s,1,4,ivory);
        g.stroke(2*s,6,2,4*s,4,3,root);
        g.stroke(3*s,5,1,4*s,4,1,night,1);
        g.stroke(3*s,6,1,4*s,5,1,fire);
        g.put(3*s,6,1,pearl);
        g.stroke(s,10,1,s,9,1,night);
        g.stroke(2*s,9,-1,3*s,5,-1,root);
        for(int j=0;j<3;++j) {
            barb(g,3*s,1,1-j,s*(6+j),-6-j,2-3*j,down,j==1?quill:web);
            g.stroke(4*s,2,1-j,s*(7+j),-4-j,1-3*j,blue);
        }
        for(int i=0;i<4;++i) {
            const int h=i==1?-11:-9+i;
            jaw.stroke(s,6-i,-3,s*(2+i),3-i,-6,night,1);
            jaw.stroke(s*(2+i),3-i,-6,s*(2+i),-i,h,i==2?quill:web);
        }
        jaw.stroke(2*s,8,-3,2*s,3,-4,root);
        jaw.put(2*s,7,-2,bone);
    }
    jaw.stroke(0,6,-4,0,2,-10,down,1);
    jaw.stroke(0,7,-5,0,2,-11,quill);
}
inline void quadruped(Clay &g,Clay &jaw,Clay &b,int k,Pigment p,int phase) {
    const auto f=castList[k].form;
    const auto [cloth,metal,edge,fire]=p;
    if(k==170) {stormBird(g,jaw,b,p);return;}
    const bool dragon=f==Form::Wyvern || f==Form::Briarback || f==Form::Prince;
    const bool soft=f==Form::Wolf || f==Form::Hound || f==Form::Rat || f==Form::Lycan;
    const bool tiny=f==Form::Rat || f==Form::Basilisk || f==Form::Crab;
    const int length=dragon?10:tiny?6:8;
    g.bevel(0,0,0,6,5,5,cloth,dragon?3:2);
    g.bevel(0,2,1,5,4,4,metal,dragon?2:1);
    b.bevel(0,0,0,6,length,5,cloth,dragon?3:2);
    b.bevel(0,3,0,6,5,5,metal,1);
    for(int s:{-1,1}) {
        g.block(2*s,6,1,4*s,6,2,shadow);
        g.block(2*s,7,1,3*s,7,1,fire);
        g.stroke(s,6,2,5*s,5,4,edge);
        b.stroke(s*5,3,2,s*4,-length+1,1,metal);
        for(int y=1-length;y<=3;y+=3)b.stroke(s*5,y,-2,s*3,y-2,-4,edge);
    }
    if(dragon) {
        const bool old=k==18,prince=f==Form::Prince,consumed=k==16,abyss=k==28 || k==135;
        const Ink flare=prince?ember:abyss?violet:fire;
        snout(g,jaw,consumed?2:3,p,bone);
        for(int s:{-1,1}) {
            // Back-swept paired horns, secondary broken points and a fan of cheek scales.
            g.stroke(4*s,1,4,7*s,-4,6,metal,1);
            barb(g,7*s,-4,6,(old?10:8)*s,-10,old?8:10,edge,old?bone:flare);
            g.stroke(6*s,-2,6,8*s,-4,8,edge);
            for(int j=0;j<3;++j)barb(g,5*s,1-j,2-j*2,(8+j)*s,-4-j,4-3*j,cloth,j==1?edge:metal);
            // Project the eye socket in front of the bridge. At the player's
            // height the muzzle hides anything cut into the base head.
            g.stroke(3*s,6,3,6*s,3,5,cloth,1);
            g.stroke(3*s,8,2,5*s,7,3,shadow,1);
            g.stroke(3*s,9,2,5*s,8,3,flare);
            g.put(4*s,9,3,pearl);
            g.stroke(2*s,9,3,6*s,7,5,edge);
            g.stroke(5*s,6,4,6*s,2,6,metal);
            g.stroke(3*s,7,0,6*s,4,2,metal);
            g.stroke(2*s,5,4,s,10,2,edge);
            g.stroke(s,9,2,s,11,1,cloth);
            jaw.stroke(s,9,-5,3*s,6,-4,edge);
            jaw.stroke(2*s,8,-4,4*s,3,-3,metal);
            jaw.put(2*s,10,-3,bone);
            if(abyss || old) {
                for(int i=0;i<3;++i) {
                    const int h=(abyss?8:6)-2*i;
                    barb(g,s*5,5-i*2,3-i*2,s*(8+i),1-i,h,metal,abyss?violet:bone);
                    g.stroke(s*(5+i),3-i*2,2-i*2,s*(8+i),1-i,h-2,edge);
                }
                if(abyss) {
                    crystal(g,s*3,0,5,s>0?6:4,phase>1?violet:metal);
                    g.stroke(s*3,0,6,s*2,6,4,edge);
                    g.stroke(s*2,6,4,0,9,3,phase>1?violet:metal);
                } else {
                    g.stroke(s*4,-1,4,s*6,-7,8,bone,1);
                    g.stroke(s*5,1,5,s*7,-8,9,metal);
                }
            }
            for(int j=0;j<4;++j) {
                const int y=6-j*4, x=6+(j==1 || j==2);
                // Exposed overlapping ribs continue round the flank. Keep
                // their outer edge at least one cell beyond the barrel.
                if(abyss || prince) {
                    // The collar guards the shoulder. Later ribs wrap under
                    // the belly and diminish toward the root of the tail.
                    const int rear=y-(j==0?3:j==1?2:1);
                    const int tip=j==0?-4:j==1?-5:j==2?-3:-2;
                    const int e=x+(j==0);
                    const Ink rim=abyss?(phase>1?violet:0x9d8ebb):j%2?0xd67543:ember;
                    b.stroke(5*s,y+1,3,e*s,rear,1,metal,1);
                    b.stroke(e*s,rear,1,e*s,rear,0,cloth,1);
                    b.stroke((e+1)*s,rear,1,(e+1)*s,rear+1,-1,rim);
                    b.stroke(e*s,rear+1,-1,(e-1)*s,y,tip,metal);
                    b.stroke((e+1)*s,rear+1,-1,e*s,y,tip,shade(rim,74));
                    b.stroke(e*s,y,tip,(4-j/2)*s,y+1,tip,metal);
                    b.put(e*s,y,tip,abyss?edge:ember);
                    if(abyss) {
                        const int h=j==1?7:j==3?3:5;
                        barb(b,(e+1)*s,rear,2,(e+3)*s,rear-2,h,metal,rim);
                        b.stroke((e+1)*s,rear,3,(e+2)*s,rear-2,h,edge);
                        b.put((e+1)*s,rear-1,2,phase>1?pearl:rim);
                    } else {
                        b.stroke(6*s,y+1,-1,6*s,y,-2,ember);
                        b.put(6*s,y+1,0,0xffc268);
                        if(j==0 || j==2)b.stroke(6*s,y,-2,5*s,y+1,-4,blood);
                    }
                    barb(b,s*4,y,3,s*(6+j%2),y-3,6+j%3,metal,abyss?edge:flare);
                } else {
                    const Ink ridge=consumed?bone:edge;
                    b.stroke(s*5,y,3,s*x,y-1,0,metal,1);
                    b.stroke(s*x,y-1,0,s*(x-1),y,-3,metal,1);
                    b.stroke(s*(x+1),y-2,1,s*x,y,-3,ridge);
                    b.stroke(s*x,y,-3,s*3,y+1,-5,ridge);
                }
            }
            if(consumed) {
                for(int j=0;j<3;++j)g.stroke(s*(1+j),5,-3,s*(2+j),5,-8+j,edge);
                b.stroke(s*4,7,4,s*6,7,1,bone);
                barb(b,s*6,6,2,s*8,6,6,bone,pearl);
            }
            if(prince) {
                fracture(g,s,7,5,fire);
                barb(g,s*4,4,4,s*9,1,10,cloth,ember);
                g.stroke(s*5,4,5,s*7,2,8,fire);
                g.stroke(s*2,10,2,s*5,8,0,ember);
                g.stroke(s*5,8,0,s*7,5,-2,fire);
                barb(jaw,s*3,6,-4,s*4,7,0,metal,bone);
                for(int i=0;i<3;++i)
                    barb(b,5*s,7,3-i*2,8*s,10,6-i*3,cloth,i==1?ember:edge);
            }
        }
        // The barrel ends at Y=10. Layer each following scale slightly
        // farther forward, ending at the collar immediately below the jaw.
        const Ink lip=consumed?bone:prince?ember:abyss?0x967cc1:old?0xd3b185:0xb08a67;
        for(int row=0;row<5;++row) {
            const int z=2*row-4,w=2+(row<3?row:4-row),y=10+(row==2 || row==3);
            b.bevel(0,y-1,z,w+1,2,2,metal,2);
            for(int s:{-1,1}) {
                b.stroke(0,y+1,z-1,s*w,y,z+1,lip);
                b.stroke(s*(w-1),y+1,z,s*(w+1),y-2,z+1,cloth);
                b.stroke(s*(w+1),y-2,z+1,s*6,7,z/2,edge);
            }
            if(prince || abyss)b.put(0,y+1,z,prince?gold:phase>1?violet:metal);
        }
        if(prince)fracture(b,1,12,3,fire);
        for(int j=-8;j<=1;j+=3)barb(b,0,j,4,0,j-3,abyss?9:7,metal,edge);
        if(abyss && phase>1)for(int j=-3;j<=3;j+=2)crystal(b,j,-4,4,5,violet);
        if(prince && phase>1)for(int s:{-1,1})barb(g,s*2,0,4,s*4,-4,11,ember,gold);
        return;
    }
    if(soft || f==Form::Beast || f==Form::Accursed || f==Form::Wretch) {
        const bool rat=f==Form::Rat,horror=f==Form::Beast || f==Form::Accursed;
        snout(g,jaw,horror?5:rat?2:3,p,bone);
        for(int s:{-1,1}) {
            if(soft) {
                int x=s*(rat?3:4);
                g.block(x,5,1,x,6,3,shadow);g.put(x,6,1,fire);g.put(x,6,3,pearl);
                g.stroke(x,5,4,x+s,2,4,metal);
                g.stroke(x,5,-1,x+s*2,2,-2,edge);
                g.put(2*s,8,1,shade(metal,69));
                if(!rat) {
                    g.stroke(5*s,0,4,6*s,-2,8,0xaa7468);
                    g.stroke(5*s,-2,7,6*s,-3,9,shade(cloth,71));
                    b.stroke(s*3,5,3,s*2,6,0,edge);
                    b.stroke(s*2,6,0,0,6,-3,metal);
                }
            }
            if(rat) {
                g.bevel(6*s,-2,5,2,2,3,metal);
                g.block(6*s,0,4,7*s,0,6,0xbe796f);
                g.stroke(s,9,0,s*7,10,-1,edge);
                g.stroke(2*s,9,1,s*6,10,2,bone);
            } else {
                barb(g,5*s,-1,3,6*s,-3,9,cloth,metal);
                g.stroke(4*s,1,4,6*s,-1,7,edge);
                for(int i=0;i<3;++i)barb(g,5*s,1,1-i,8*s,-3,1-2*i,metal,edge);
                for(int i=0;i<4;++i)barb(b,4*s,4-i*2,4,s*7,-i*2,5-i,metal,edge);
            }
            if(horror) {
                for(int j=0;j<3;++j)g.bevel((3+j)*s,4,3-j*2,1,1,1,ember);
                for(int j=0;j<4;++j) {
                    b.stroke(5*s,3-j*3,2,8*s,5-j*3,0,bone);
                    b.stroke(8*s,5-j*3,0,(f==Form::Accursed?12:9)*s,3-j*3,-5,bone);
                }
                if(f==Form::Beast)barb(g,s*4,-2,4,s*10,-7,8,bone,blood);
            }
        }
        g.bevel(0,10,1,2,1,1,shadow);
        if(k==171) {
            g.stroke(1,6,4,5,6,-1,blood);
            g.block(-4,7,1,-2,7,1,ember);
            for(int z=1;z<=5;++z)b.stroke(-z,6,4-z,z,6,4-z,0xe3d9cf);
        }
        if(k==107)g.stroke(-3,7,1,3,7,1,ice);
        if(k==64) {
            b.block(-1,-5,2,1,-4,10,0x674534);
            b.block(-9,-5,6,9,-4,7,0x674534);
        }
        return;
    }
    switch(f) {
    case Form::Frostwolf:
        // A human face cage, knuckle-walking harness and spiked plated back.
        g.bevel(0,0,3,6,6,4,metal,3);
        g.bevel(0,0,6,4,4,2,cloth,2);
        g.stroke(0,7,-3,0,8,5,edge);
        g.stroke(0,8,5,0,1,8,gold);
        g.block(-4,7,1,4,7,2,shadow);
        for(int s:{-1,1}) {
            g.stroke(0,8,-5,6*s,6,0,edge);
            g.stroke(4*s,6,-2,5*s,4,3,cloth,1);
            g.stroke(0,8,3,6*s,6,5,edge);
            g.stroke(s,8,4,5*s,6,6,gold);
            g.stroke(2*s,8,1,4*s,8,2,ice);
            g.put(2*s,8,2,pearl);
            g.stroke(4*s,5,4,4*s,1,7,edge);
            barb(g,5*s,2,4,8*s,-2,9,metal,gold);
            barb(g,5*s,2,2,8*s,3,5,cloth,edge);
            b.bevel(s*6,3,2,3,4,3,metal);
            for(int n=0;n<3;++n) {
                barb(b,s*(5+n),4-n,4,s*(8+n),4-n,8+n,metal,edge);
                b.stroke(5*s,7-n,-2+n*2,9*s,4-n,-1+n*2,n==2?gold:edge);
                b.stroke(s,9,n*2-3,6*s,8,n*2-1,n==2?gold:cloth);
            }
        }
        for(int i=-3;i<=3;++i)g.stroke(i,8,-4+std::abs(i)/2,i,8,0,i%2?metal:shadow);
        g.bevel(0,8,3,1,1,1,gold);g.put(0,9,3,ice);
        for(int y=-7;y<=4;y+=3) {
            b.bevel(0,y,2,7,2,4,metal);
            b.stroke(-6,y-1,6,6,y-1,6,y<0?gold:edge);
            b.stroke(-6,y,6,6,y,6,phase>1?ice:cloth);
        }
        break;
    case Form::Lizard: case Form::Rock:
        snout(g,jaw,3,p,bone);
        for(int y=-7;y<=4;y+=3)for(int x=-4;x<=4;x+=4) {
            if(f==Form::Lizard)crystal(b,x,y,3,4+((x*x+y*y)%5),0x72bae8);
            else b.bevel(x,y,4,3,3,2,(x+y)%2?metal:edge);
        }
        if(f==Form::Lizard) {
            for(int x=-3;x<=3;x+=3)crystal(g,x,-2,4,3,ice);
            for(int s:{-1,1})g.stroke(3*s,7,1,5*s,4,2,ice);
        }
        break;
    case Form::Crab: case Form::Basilisk:
        for(int s:{-1,1}) {
            if(f==Form::Crab) {
                g.block(4*s,2,4,4*s,3,7,cloth);g.bevel(4*s,3,7,1,2,1,pearl);
                b.bevel(0,0,2,9,7,4,metal,2);
                for(int n=0;n<4;++n) {
                    b.stroke(6*s,2-2*n,0,10*s,4-3*n,1,edge);
                    b.stroke(10*s,4-3*n,1,12*s,4-3*n,-5,metal);
                    barb(b,6*s,4-2*n,3,10*s,5-2*n,5,metal,edge);
                }
            } else {
                g.bevel(5*s,2,5,4,4,4,edge,2);
                g.bevel(5*s,5,5,3,2,3,shadow);
                g.put(4*s,7,6,pearl);
                g.bevel(3*s,6,-1,1,1,1,ember);
            }
        }
        g.block(-3,6,-2,3,6,-2,shadow);
        break;
    case Form::Palm:
        for(int i=-2;i<=2;++i) {
            int top=10-std::abs(i)*2;
            g.stroke(i*2,1,3,i*3,4,top,bone,1);
            g.stroke(i*3,4,top,i*3,8,top-1,metal,1);
            g.put(i*3,9,top,shadow);
            g.stroke(i*2,5,-2,i*2,6,1,bone);
        }
        g.block(-2,6,-1,2,6,1,blood);
        break;
    case Form::Centipede:
        skullFace(g,bone,fire);
        for(int s:{-1,1})for(int j=0;j<6;++j) {
            b.stroke(4*s,4-j*2,3,9*s,6-j*2,0,metal);
            b.stroke(9*s,6-j*2,0,11*s,5-j*2,-5,bone);
            g.stroke(5*s,4,4-j,7*s,0,-6+j,cloth);
        }
        break;
    case Form::Slug:
        b.bevel(0,0,-3,7,9,3,metal);
        for(int i=-3;i<=3;++i)barb(g,i,4,3,i*3,5,6+i%2,cloth,edge);
        break;
    case Form::Fly:helm(g,k,p,phase);break;
    default:break;
    }
}

inline bool apparition(Clay &g,Clay &jaw,Clay &b,int k,Pigment p,int phase) {
    const auto [cloth,metal,edge,fire]=p;
    switch(castList[k].form) {
    case Form::OldRoot: {
        constexpr Ink sap=0xbd8e51,moss=0x788347,rot=0x342328,grey=0x8c8661;
        // Split trunk. Each rib beneath the hanging moss curves out of the
        // hollow and rejoins the crown at a different height and depth.
        b.bevel(0,-1,1,9,7,7,cloth,4);
        g.bevel(-1,0,-1,6,5,6,rot,3);
        for(int i=-4;i<=4;++i) {
            const int h=6+(i*i+3*i+4)%5, x=2*i, y=3+(9+i)%3;
            const Ink bark=i%3==0?grey:i%2?cloth:metal;
            g.stroke(i,4,-5,x,2,1+i%2,bark,1);
            g.stroke(x,2,1+i%2,x+(i>1?1:0),-2,h,bark,1);
            g.stroke(x,-1,h-1,x+i%3,-5,h+1,metal);
            if(i==-2 || i==2 || i==4) {
                g.bevel(x,0,h,2,3,1,moss);
                g.stroke(x+1,2,h,x+1,2,h-4,0x556034);
            }
            b.stroke(i,6,-6,x,y,5+i%2,bark,1);
            b.stroke(x,y,4,x+2,y-2,6+(i+4)%4,metal);
            if(i%2)b.stroke(i,7,-5,x,6,3,rot);
        }
        g.stroke(-5,5,-1,-3,4,5,metal,1);
        g.stroke(-3,4,5,0,1,9,cloth,1);
        g.stroke(-4,7,0,-2,5,5,sap);
        g.stroke(4,5,-3,1,6,1,metal,1);
        g.stroke(1,6,1,3,4,7,cloth,1);
        g.stroke(-2,5,-2,1,5,2,rot,1);
        g.stroke(-3,6,-3,-1,6,-1,shadow);
        g.put(0,6,0,phase>1?ember:sap);
        g.stroke(-7,0,2,-10,-2,5,metal,1);
        g.stroke(-10,-2,5,-10,-3,10,cloth);
        g.stroke(-10,-2,5,-7,-4,7,moss);
        for(int s:{-1,1}) {
            b.stroke(6*s,1,1,10*s,-1,5,metal,2);
            b.stroke(6*s,0,-3,11*s,5,-7,cloth,1);
            b.stroke(7*s,1,-2,12*s,-4,-7,metal,1);
            for(int n=0;n<3;++n) {
                const int x=(n+8)*s;
                b.stroke(x,0,5-n,x+s*2,3,7-n,cloth,1);
                b.stroke(x+s*2,3,7-n,x+s,7,3-n,grey);
                b.stroke(x+s,7,3-n,x+s,7,-2-n,moss);
            }
        }
        // Individual swellings rather than a continuous pale band.
        auto sac=[&](int x,int y,int z,int r) {
            b.bevel(x,y,z,r,r,r,0xb1a17b,r==1?1:2);
            b.bevel(x,y+1,z,r,r,r,0xded5ac,r==1?1:2);
            b.put(x,y+r+1,z,pearl);b.put(x+1,y+r,z-1,0x9b6b59);
        };
        sac(-6,6,1,2);sac(-3,7,0,1);sac(5,6,-3,2);sac(7,5,-1,1);
        sac(-4,6,-5,2);sac(-6,6,-3,1);sac(2,7,-6,1);
        if(phase>1) {
            b.bevel(0,7,-3,3,2,3,0x873635);
            b.rim(0,9,-3,2,rot);
        } else {sac(0,8,-3,2);sac(3,7,1,1);}
        break;
    }
    case Form::Serpent:
        g.bevel(0,1,2,5,7,3,shadow);
        snout(g,jaw,4,p,bone);
        b.stroke(-3,2,-5,4,0,2,cloth,3);b.stroke(4,0,2,-1,2,7,shadow,2);
        for(int i=-4;i<=4;++i) {
            g.stroke(i,0,4,i*2,-4,7+i%3,coal,1);
            g.stroke(i*2,-4,7+i%3,i*2+2,-7,10,metal);
            b.stroke(i,0,0,i*3,-3,4+i%3,cloth,1);
            b.stroke(i*3,-3,4+i%3,i*2,-6,9,metal);
        }
        for(int s:{-1,1})g.stroke(s*2,7,3,s*4,5,4,ember);
        break;
    case Form::Mimic:
        g.block(-7,-5,0,7,5,4,metal);jaw.block(-7,-5,-5,7,5,-3,cloth);
        for(int i=-6;i<=6;++i) {
            if(std::abs(i)==4 || !i) {
                g.block(i,-5,0,i,5,5,gold);jaw.block(i,-5,-5,i,5,-4,gold);
            }
            if(i%2)g.put(i,5,-1,bone);else jaw.put(i,5,-2,bone);
        }
        g.block(-7,6,0,7,6,0,gold);g.block(-1,6,0,1,6,2,edge);
        jaw.stroke(0,3,-3,0,9,-4,blood,1);jaw.stroke(0,9,-4,2,9,-9,blood,1);
        b.bevel(0,0,0,3,2,5,cloth);
        for(int i=-3;i<=3;i+=2)b.block(-4,3,i,4,3,i,metal);
        break;
    case Form::Wheel: case Form::Boulder: case Form::Cage:
        skullFace(g,bone,fire);
        for(int i=-2;i<=2;++i) {
            for(int n=0;n<16;++n) {
                int y=int(8*std::cos(n*.392699f)),z=int(8*std::sin(n*.392699f))+3;
                if(castList[k].form==Form::Wheel) {
                    b.block(i,y-1,z,i,y+1,z,metal);
                    if(!i && n%2==0)b.stroke(0,0,3,0,y,z,edge);
                } else if(castList[k].form==Form::Boulder) {
                    b.bevel(2*i,y*2/3,z*2/3,2,2,2,n%2?bone:metal);
                    if(n%3==0)b.put(2*i,y*2/3+2,z*2/3,shadow);
                } else {
                    b.block(i*3,-5,-6,i*3,-5,11,metal);
                    b.block(i*3,5,-6,i*3,5,11,metal);
                    if(n<6)b.stroke(-6,5,n*3-5,6,5,n*3-5,edge);
                }
            }
        }
        if(k==57)for(int s:{-1,1}) {
            b.bevel(s*3,0,2,3,3,5,0x985d50);
            b.stroke(s*3,0,4,s*8,5,6,0xb68a6d);
            b.stroke(s*8,5,6,s*9,6,4,bone);
        }
        break;
    case Form::Worm: case Form::Grub:
        for(int z=-7;z<=6;z+=2)b.bevel(z/3,0,z,5,5,2,z%4==1?cloth:metal);
        for(int r=2;r<=7;++r)g.rim(0,6-r/2,0,r,r==3?blood:r%2?edge:cloth);
        for(int s:{-1,1})for(int i=-2;i<=2;++i) {
            g.stroke(s*5,5,2*i,s*2,7,i,bone);
            b.stroke(s*5,-1,2*i,s*8,2,2*i+2,edge);
        }
        if(k==87)skullFace(g,bone,fire);
        break;
    case Form::Orb:
        g.bevel(0,0,0,6,6,6,ember,3);
        for(int x=-5;x<=5;++x)g.stroke(x,4,2,x/2,-2,8-x%3,x%2?gold:fire);
        b.bevel(0,0,4,3,3,3,cloth);
        for(int i=-2;i<=2;++i)b.stroke(i,0,4,2*i,0,0,ember);
        break;
    case Form::Angel: case Form::Butterfly:
        g.bevel(0,0,0,4,4,5,cloth);
        g.block(-2,4,-1,2,4,1,fire);
        for(int i=-4;i<=4;++i) {
            g.stroke(i,1,2,2*i,-1,7-i%3,metal);
            b.stroke(i,0,4,2*i,2,-8+i%3,i%2?metal:cloth,1);
            b.stroke(2*i,2,-8+i%3,2*i-2,2,-10,i%2?edge:cloth);
        }
        if(k==152)g.rim(0,-3,0,8,gold);
        break;
    default:return false;
    }
    return true;
}

// Wing-local Y runs from shoulder to tip. Positive X trails behind the
// leading edge. Separate the long outside primaries from the shorter coverts.
inline void stormWing(Clay &g,Pigment p) {
    const auto [down,blue,quill,fire]=p;
    constexpr Ink vane=0x434865,shaft=0x7382a0;
    for(int n=0;n<=21;++n) {
        const int x=n<=11?-n*2/3:-7+(n-11)/3;
        const int width=n<5?5+n:n<17?11:11-2*(n-16);
        g.block(x,n-17,0,x+width,n-17,0,down);
        g.block(x,n-17,0,x+2,n-17,1,blue);
        g.put(x,n-17,1,n%3?shaft:quill);
        if(n%3==1) {
            g.stroke(x+1,n-17,1,x+6,n-15,1,vane);
            g.stroke(x+1,n-17,-1,x+5,n-15,-1,blue);
        }
    }
    // Hooks at the wrist sit ahead of the longest quills.
    g.stroke(-6,-6,0,-10,-4,2,down,1);
    g.stroke(-10,-4,2,-12,-6,3,0xaaa899);
    g.stroke(-12,-6,3,-12,-8,2,bone);
    g.stroke(-7,-3,1,-10,-2,2,quill);
    g.stroke(-10,-2,2,-11,-3,2,bone);
    auto feather=[&](int x,int y,int u,int v,int j) {
        const int steps=(std::max)(std::abs(u-x),std::abs(v-y));
        for(int i=0;i<=steps;++i) {
            const int a=x+(u-x)*i/steps,b=y-17+(v-y)*i/steps;
            const int radius=i<steps/4?2:i+2<steps?1:0;
            const int z=i<steps/3?0:(j%2?-1:0);
            const int dx=v-y>u-x?1:0;
            const Ink shade=j%3==0?vane:j%3==1?down:blue;
            g.block(a-dx*radius,b-(1-dx)*radius,z,a+dx*radius,b+(1-dx)*radius,z,shade);
            if(i<steps-2) {
                g.put(a,b,z+1,j%3==0?shaft:blue);
                g.put(a,b,z-1,j%3==1?blue:vane);
            }
        }
    };
    for(int i=0;i<6;++i)feather(0,2+i*2,10+i,5+i*3,i);
    for(int i=0;i<7;++i)feather(3-i,13+i,15-3*i,23+i*2-(i==6),i);
    feather(-4,18,-7,33,2);
    feather(-6,15,-10,30,4);
}
inline void wing(Clay &g,int k,Pigment p,int phase) {
    if(k==170) {stormWing(g,p);return;}
    if(k==25) {
        // Two lobes with an eyespot and an asymmetric, notched edge.
        // The shaft is the local Y axis. The animator mirrors the joint.
        for(int y=-11;y<=12;++y)for(int x=-12;x<=12;++x) {
            int a=(x-3)*(x-3)*2+(y-3)*(y-3);
            int b=(x+5)*(x+5)*2+2*y*y;
            if(a>98 && b>85)continue;
            const bool rim=a>79 && b>68;
            if(rim && x<0 && (17+x-y)%5==0)continue;
            Ink c=rim?p.edge:(a/10+x/3)%2?p.metal:p.cloth;
            int ring=(x-4)*(x-4)+(y-6)*(y-6);
            if(ring<=12)c=ring<=2?pearl:ring<=6?shadow:p.fire;
            if((x+6)*(x+6)+(y-1)*(y-1)<5)c=p.fire;
            g.put(x,y,0,c);
        }
        g.stroke(0,-11,0,0,-1,0,p.metal,1);
        g.stroke(0,-2,1,7,9,1,p.edge);
        g.stroke(0,-2,1,-8,4,1,p.edge);
        g.stroke(0,-3,1,-8,-4,1,p.edge);
        return;
    }
    if(k==123) {p.metal=0xd8d8c7;p.edge=pearl;}
    const auto [cloth,metal,edge,fire]=p;
    const Form f=castList[k].form;
    const bool feather=f==Form::Angel || f==Form::Winged || f==Form::Raven || f==Form::Vey;
    const bool insect=f==Form::Fly || f==Form::Locust || f==Form::Butterfly;
    for(int n=0;n<=24;++n) {
        int leading=n<8?n:8-(n-8)/3;
        int trailing=-3-(n<14?n/2:7-(n-14))-n%3;
        if(insect) {leading=n<12?n-1:10-(n-12)/2;trailing=-leading;}
        for(int x=trailing;x<=leading;++x) {
            if(!feather && !insect && n>15 && (n+x*2)%11==0)continue;
            const Ink c=(x==leading || x==trailing)?edge:
                feather?((x+2*n)%5==0?edge:metal):insect?((n*x)%7==0?edge:cloth):cloth;
            g.put(x,n-12,0,c);
        }
        if(feather && n%3==0)g.stroke(leading,n-12,1,trailing-2,n-14,1,edge);
    }
    g.stroke(0,-11,0,7,-4,0,metal,1);
    g.stroke(7,-4,0,3,12,0,edge);
    if(!feather)for(int i=0;i<4;++i)
        g.stroke(7,-4,1,-8+i*3,2+i*3,1,k==25 && phase>1?ember:metal);
    if(f==Form::Angel || f==Form::Butterfly)for(int i=0;i<4;++i)g.rim(0,2+i,0,1,fire);
}
inline void tail(Clay &g,int k,Pigment p) {
    const auto [cloth,metal,edge,fire]=p;
    const Form f=castList[k].form;
    const bool bush=f==Form::Wolf || f==Form::Orra;
    const bool spine=f==Form::Wyvern || f==Form::Prince || f==Form::Briarback;
    int lastX=0,lastZ=0;
    for(int y=0;y<23;++y) {
        int z=f==Form::Lizard?(y*y/52)-1:y<12?-y/5:(y-12)/3-2;
        int w=f==Form::Rat?0:bush?(y<18?2:1):y<6?2:y<15?1:0;
        int x=y<8?0:y<18?(y-8)/2:4-(y-18);
        if(spine && y>0 && !w) {
            // A single diagonal contact becomes a hole on the silhouette
            // during a tail swing. Connect each thin section face to face.
            g.block(lastX,11-y,lastZ,x,11-y,lastZ,cloth);
            g.block(x,11-y,lastZ,x,11-y,z,cloth);
        }
        lastX=x;lastZ=z;
        g.block(x-w,11-y,z-w,x+w,11-y,z+w,y%4==0?metal:cloth);
        if(f==Form::Lizard && y%4==0)crystal(g,x,11-y,z+w,3,ice);
        else if(y%4==1 && spine && y<21) {
            const int top=z+w;
            g.block(x,11-y,top,x,10-y,top+1,metal);
            g.put(x,10-y,top+2,edge);
            g.put(x,9-y,top+2,edge);
            if(y<10)g.put(x,9-y,top+1,metal);
        } else if(y%4==1 && !spine)g.stroke(x,11-y,z+w,x,9-y,z+w+2,edge);
        if(bush)g.block(x-w,11-y,z-w-1,x+w,11-y,z-w,f==Form::Wolf?edge:metal);
        if(f==Form::Orra || k==28 || k==135) {
            // A ribbon fin follows the bent spine, with a contrasting
            // luminous margin and larger terminal fan for Nightfin.
            const int height=f==Form::Orra?3+(y/3)%2:y<14?2:(y-12)/2+1;
            g.block(x,11-y,z+w,x,11-y,z+w+height,y%3?metal:edge);
            g.put(x,11-y,z+w+height,fire);
            if(y%4==2)g.put(x+w,11-y,z,fire);
        }
        if(f==Form::Prince && y%3==2)g.put(x,11-y,z+w+1,fire);
    }
}
