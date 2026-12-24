// Pivot at the center of each glove, Z vertical for held tools, +Y forward.
// Arrow and crossbow mechanisms keep Nova's native nock and release positions.
inline void pommel(Clay &g,Pigment p) {
    g.block(-1,-1,-4,1,1,3,p.cloth);
    g.block(-1,-1,-5,1,1,-4,p.edge);
    for(int i=-3;i<=2;i+=2)g.block(-1,1,i,1,1,i,p.metal);
}
inline Piece grip(IDirect3DDevice9 *device,Grip shape,int k,bool left,Pigment p,int phase) {
    auto [cloth,metal,edge,fire]=p;
    if(shape==Grip::Bare || shape==Grip::Bow || shape==Grip::Crossbow)return {};
    if(shape==Grip::Bowl) {
        // Local origin is the right handle. The second handle is eighteen
        // units to its left. Keep the fire inside a hollow, banded bronze lip.
        Clay basin(43,21,17);
        constexpr int center=-9;
        constexpr int radii[]={4,4,6,7,8,8,9,9};
        constexpr Ink brass=0xb07e49,bronze=0x6d473a,patina=0x4d4143;
        for(int z=-5;z<=2;++z) {
            const int r=radii[z+5];
            for(int x=-r;x<=r;++x)for(int y=-r;y<=r;++y) {
                const int d=x*x+y*y;
                if(d>r*r+r)continue;
                if(d<=(r-2)*(r-2)) {
                    if(z<0)basin.put(center+x,y,z,z==-1?d%3?ember:gold:patina);
                    continue;
                }
                const bool band=z==2 || z==-5 || z==-2;
                const Ink base=band?gold:z==1 || z==-3?brass:bronze;
                basin.put(center+x,y,z,base);
            }
        }
        for(int s:{-1,1}) {
            basin.rim(center+s*9,0,0,2,brass);
            basin.rim(center+s*9,1,0,2,gold);
            for(int x=-6;x<=6;x+=3) {
                const int reach=9-(x*x+4)/12;
                basin.stroke(center+x-1,s*(reach-1),1,center+x,s*reach,-1,brass);
                basin.stroke(center+x,s*reach,-1,center+x+1,s*(reach-1),1,brass);
                basin.put(center+x,s*reach,0,x%2?patina:gold);
            }
        }
        for(int i=-2;i<=2;++i) {
            const int x=center+2*i,y=i%2,h=i==0?5:i<0?3:2;
            basin.stroke(x,y,-1,x,y+1,h-1,ember,1);
            basin.stroke(x,y+2,0,x+1,y+1,h,gold);
            basin.put(x+1,y+1,h+1,pearl);
        }
        return basin.bake(device);
    }
    const bool slayer=castList[k].form==Form::Slayer;
    if(shape==Grip::Kite || shape==Grip::Round || shape==Grip::Tower) {
        const bool tower=shape==Grip::Tower;
        const int r=tower?9:shape==Grip::Round?5:6;
        Clay g(21,9,25);
        for(int z=-r-2;z<=r+2;++z)for(int x=-r;x<=r;++x) {
            if(shape==Grip::Round || slayer) {
                if(x*x+z*z<=r*r)g.block(x,0,z,x,1,z,x*x+z*z>=(r-1)*(r-1)?edge:metal);
            } else {
                const int w=r-(z<0?-z*(r-1)/(r+2):z>r-1?z-r+1:0);
                if(std::abs(x)<=w)g.block(x,0,z,x,1,z,std::abs(x)==w || z>=r+1?edge:cloth);
            }
        }
        if(slayer || shape==Grip::Round) {
            g.rim(0,2,0,r,edge);
            for(int j=0;j<12;++j) {
                int x=int(float(r)*std::sin(.523599f*j)),z=int(float(r)*std::cos(.523599f*j));
                g.stroke(0,2,0,x,2,z,j%2?edge:cloth);
                if(slayer)g.stroke(x,2,z,x+x/5,2,z+z/5,phase>1?gold:edge);
            }
            g.bevel(0,2,0,2,2,2,slayer?gold:metal);
            if(k==190) {
                for(int i=-3;i<4;++i) {
                    g.stroke(i*2-1,2,5-std::abs(i),i*2+1,2,-1-std::abs(i),0x653f32);
                    g.put(i*2,2,-4+i%2,0x93a36c);
                }
                g.rim(0,3,0,2,edge);
            }
        } else {
            g.block(-1,2,-r,1,2,r,metal);
            g.rim(0,2,2,3,edge);g.put(0,3,2,fire);
            for(int s:{-1,1})g.stroke(0,2,-r+2,s*(r-1),2,r-1,edge);
            if(k==155)g.rim(0,3,2,3,ember);
            if(k==191)for(int s:{-1,1}) {
                g.stroke(s*3,3,4,0,3,-4,gold);
                g.rim(s*2,3,2,2,gold);
            }
        }
        return g.bake(device);
    }
    Clay g(29,17,41);
    pommel(g,p);
    const bool burning=shape==Grip::Flameblade || shape==Grip::Spiral ||
        (k==6 && !left && phase>1) || (k==13 && !left) || (k==12 && phase>1) ||
        (k==29 && phase>1) || k==8 || k==61 || (k>=154 && k<=156);
    const bool blue=shape==Grip::Moonblade || (k==13 && left) || (k==23 && left);
    if(burning){metal=0xad4740;edge=ember;fire=gold;}
    if(blue){metal=0x7154ad;edge=k==13 || k==23?ice:violet;fire=pearl;}
    switch(shape) {
    case Grip::Halberd: case Grip::Spear: case Grip::Swordspear:
    case Grip::Fork: case Grip::Banner: case Grip::Thundering:
        g.block(0,-1,-10,0,1,18,metal);
        g.block(-1,0,-9,1,0,-8,edge);g.block(-1,0,8,1,0,9,edge);
        if(shape==Grip::Fork) {
            g.block(-3,0,12,3,0,13,edge);
            for(int x=-3;x<=3;x+=3)g.block(x,0,13,x,0,18,metal);
        } else if(shape==Grip::Thundering || shape==Grip::Halberd) {
            const int w=shape==Grip::Thundering?6:3;
            for(int z=8;z<=19;++z) {
                int x=w+2-std::abs(14-z)/2;
                g.block(-w/2,-1,z,x,1,z,metal);
                g.block(x,0,z,x+1,0,z,shape==Grip::Thundering?gold:edge);
                g.put(2,2,z,cloth);
            }
            g.stroke(-1,0,16,-5,0,13,edge,1);
            g.stroke(0,1,15,0,1,20,edge);
            if(slayer)for(int n=0;n<3;++n) {
                g.stroke(n*2-1,2,11,n*2+1,2,14,gold);
                g.stroke(n*2+1,2,14,n*2,2,17,pearl);
            }
        } else {
            const int base=k==19?5:11;
            for(int z=base;z<=20;++z) {
                const int w=(20-z)/4;
                g.block(-w,0,z,w,0,z,edge);g.put(0,1,z,metal);
            }
            if(k==19) {
                g.stroke(-4,0,5,0,0,8,gold);g.stroke(4,0,5,0,0,8,gold);
                for(int i=6;i<20;++i)g.put(i%3-1,2,i,pearl);
            }
            if(shape==Grip::Banner)for(int x=-9;x<0;++x) {
                const int y=x%3;
                g.block(x,y,6+x%3,x,y,15,cloth);
                g.put(x,y,14,gold);
            }
        }
        break;
    case Grip::Axe: case Grip::Hatchet: case Grip::Chain:
    case Grip::Hammer: case Grip::Maul: case Grip::Mace: case Grip::Tree: {
        const bool compactBody=shape==Grip::Hatchet || shape==Grip::Mace;
        const int top=compactBody?8:14;
        g.block(-1,-1,-6,1,1,top,cloth);
        g.block(-1,1,-5,1,1,-4,edge);g.block(-1,1,top-4,1,1,top-4,edge);
        if(shape==Grip::Tree) {
            g.bevel(0,0,8,2,2,9,metal);
            for(int i=-3;i<=3;++i)barb(g,0,0,11,i*3,i,19-i%3,cloth,edge);
        } else if(shape==Grip::Axe || shape==Grip::Hatchet || shape==Grip::Chain) {
            const int w=compactBody?4:6;
            for(int x=0;x<=w;++x) {
                int h=1+x/2;
                g.block(x,-1,top-h,x,1,top+h,x==w?edge:metal);
                g.put(x,2,top+x/2,edge);
            }
            g.stroke(-3,0,top-1,0,0,top+1,metal,1);
            if(shape==Grip::Chain)for(int z=-6;z>=-17;z-=3)g.rim((z+5)/2,0,z,2,edge);
        } else {
            const int w=compactBody?2:k==2?6:5;
            g.bevel(0,0,top,w,compactBody?2:4,compactBody?3:4,metal);
            for(int s:{-1,1}) {
                g.block(w*s,-2,top-2,w*s,2,top+2,edge);
                g.block(s*(w-2),3,top-3,s*(w-2),4,top+3,cloth);
                if(k==2 || k==8) {
                    barb(g,w*s,0,top,s*(w+3),0,top+2,edge,fire);
                    barb(g,3*s,0,top+3,3*s,0,top+6,metal,edge);
                }
                if(k==8)fracture(g,s,5,top+3,gold);
            }
            g.bevel(0,4,top,1,1,2,k==2?ice:fire);
        }
        break;
    }
    case Grip::Scythe: case Grip::Sickle:
        if(shape==Grip::Scythe || k==23) {
            const int top=left?12:16, span=left?10:13;
            g.block(0,-1,left?-6:-9,0,1,top,metal);g.block(-1,0,top-2,1,0,top-1,edge);
            for(int i=0;i<=span;++i) {
                const int z=top-(i*i/(left?16:23));
                const Ink trim=k==23 && phase==3?(left?ice:violet):edge;
                g.block(i,0,z,i,0,z+1,k==23 && phase==3 && !left?shadow:metal);
                g.put(i,0,z-1,trim);
                if(k==23 && i<span-1)g.put(i,1,z,trim);
            }
            if(k==23) {g.rim(0,0,top-2,2,left?ice:gold);g.put(0,1,top-2,left?pearl:violet);}
            if(k==10)g.rim(0,0,12,4,gold);
        } else {
            g.rim(2,0,8,4,edge,1);
            g.stroke(0,0,4,0,0,7,metal);
            g.block(-2,0,4,2,0,4,fire);
        }
        break;
    case Grip::Pot:
        for(int z=1;z<=6;++z) {
            const int r=2+z;
            for(int x=-r;x<=r;++x)for(int y=-r;y<=r;++y) {
                const int v=x*x+y*y;
                if(v<=r*r)g.put(x,y,z,v>(r-2)*(r-2)?z==6?gold:metal:z==6?ember:cloth);
            }
        }
        break;
    case Grip::Book:
        g.block(-4,0,-3,4,2,5,bone);g.block(-4,3,-3,4,3,5,cloth);
        g.block(-4,3,-3,-3,3,5,gold);
        g.block(0,4,-1,0,4,4,gold);g.block(-2,4,2,2,4,2,gold);
        break;
    case Grip::Sphere:
        g.bevel(0,0,4,3,3,3,fire,2);
        g.rim(0,0,4,5,edge);g.stroke(-2,3,5,0,3,6,pearl);
        for(int s:{-1,1})barb(g,s*2,0,6,s*4,-1,10,fire,pearl);
        break;
    case Grip::Staff: case Grip::Crook: case Grip::Brand:
        g.block(0,0,-9,0,1,14,metal);
        g.block(-1,0,7,1,1,8,edge);
        if(shape==Grip::Brand) {
            g.rim(0,0,13,3,ember);g.block(-3,0,13,3,0,13,gold);
            g.stroke(0,0,11,0,0,16,ember);
        } else if(shape==Grip::Crook) {
            g.rim(3,0,14,3,edge);g.block(4,0,11,6,0,13,0);
            g.bevel(3,0,14,1,1,1,fire);
        } else {
            for(int s:{-1,1})barb(g,0,0,10,4*s,0,17,metal,edge);
            crystal(g,0,0,12,5,fire);
        }
        break;
    case Grip::Candle: case Grip::Torch: case Grip::Lantern: case Grip::Chime:
        g.block(-1,-1,2,1,1,7,shape==Grip::Candle?bone:metal);
        g.block(-2,-2,3,2,2,3,gold);
        if(shape==Grip::Chime) {
            g.bevel(0,0,5,2,2,2,gold);g.put(0,2,4,ice);
        } else {
            g.bevel(0,0,7,2,2,2,ember);g.stroke(0,0,8,1,0,11,pearl);
            g.stroke(-1,2,6,0,2,8,gold);
            if(shape==Grip::Lantern) {
                for(int s:{-1,1})g.block(3*s,0,3,3*s,0,10,metal);
                g.block(-3,-1,10,3,1,10,edge);
            }
        }
        break;
    case Grip::Claw: case Grip::Quill:
        for(int i=-1;i<=1;++i) {
            g.stroke(i*2,0,2,i*3,1,9,metal);
            g.stroke(i*3,1,9,i*4,4,12,edge);
        }
        break;
    case Grip::Greatbow:
        for(int s:{-1,1}) {
            g.stroke(0,4,0,0,2,s*12,metal,1);
            g.stroke(0,2,s*12,0,-2,s*18,edge,1);
            g.stroke(0,-3,s*18,0,-3,0,bone);
        }
        g.block(-1,0,-3,1,4,3,cloth);
        break;
    default: {
        const bool shortEdge=shape==Grip::Dagger || shape==Grip::Kukri;
        const bool thick=shape==Grip::Cleaver || shape==Grip::Saw || shape==Grip::Broken;
        const bool curve=shape==Grip::Curved || shape==Grip::Katana || shape==Grip::Kukri;
        int length=shortEdge?9:shape==Grip::Sword?14:shape==Grip::Broken?15:19;
        g.block(-4,0,3,4,0,4,edge);g.bevel(0,1,3,1,1,1,fire);
        for(int z=5;z<=length;++z) {
            int x=curve?(z-4)*(z-4)/55:shape==Grip::Spiral?(z/2%2?1:-1):0;
            int w=shape==Grip::Rapier || shape==Grip::Katana?0:thick?3:
                  shortEdge || curve || shape==Grip::Sword?1:2;
            if(!thick)w=(std::min)(w,(length-z)/2);
            g.block(x-w,0,z,x+w,0,z,metal);g.put(x+w,0,z,edge);
            if(w>1)g.put(x-w,0,z,edge);
            if(shape==Grip::Broken && z>12)g.block(x-w,0,z,x+(z-14),0,z,0);
            if(shape==Grip::Saw && z%2)g.put(x+w+1,0,z,edge);
            if(burning || blue) {
                g.put(x+w,1,z,fire);
                if(z%3==0)g.stroke(x+w+1,0,z,x+w+2,0,z+2,edge);
            } else if(w>=2)g.put(x,1,z,cloth);
        }
        if(shape==Grip::Cleaver)g.stroke(-4,0,length-4,3,0,length,edge);
        if(shape==Grip::Spiral)g.stroke(0,0,4,0,0,19,gold);
        break;
    }
    }
    return g.bake(device);
}
