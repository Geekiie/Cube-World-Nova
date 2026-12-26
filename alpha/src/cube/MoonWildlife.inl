// These pieces sit on the animal's normal sockets. The rig still drives
// locomotion, flight, recoil and attacks. Cache them with the device's other
// locally sculpted parts so a lost device releases them with the sprite bank.
namespace cube::glade::wildlife {
using vigil::art::Body;
using vigil::art::Clay;
using vigil::art::Ink;
constexpr Ink dark=0x211b2e, cream=0xffedc7, amber=0xffb245;

inline void cathedral(Body &body,IDirect3DDevice9 *device) {
    // An owl's entire body is on its head joint. Fill the 17-high frame
    // down to the talons, with a heart-shaped face and an overhanging bill.
    Clay bird(17,17,21);
    bird.bevel(0,-1,-2,6,5,6,0x66516a,3);
    bird.bevel(0,2,-3,5,3,5,0xd6b693,2);
    bird.bevel(0,0,3,7,5,5,0x9d7f7b,2);
    for(int s:{-1,1}) {
        bird.bevel(s*3,4,3,4,2,4,cream,2);
        bird.bevel(s*3,6,3,2,1,2,0x603736);
        bird.block(s*3-1,7,2,s*3+1,7,4,amber);
        bird.block(s*3,7,2,s*3,7,4,dark);
        bird.put(s*3,7,4,0xfffae2);
        bird.stroke(s,6,5,s*6,5,7,0x7a5351);
        bird.block(s*5,0,6,s*6,2,8,0x805960);
        bird.block(s*6,0,8,s*6,1,9,cream);
        for(int i=0;i<3;i++) {
            bird.stroke(s*(1+i),5,-1-i*2,s*(2+i),5,-i*2,0x946552);
            bird.stroke(s*3,-6,1-i*2,s*2,-6,-i*2,0xb99f86);
        }
    }
    bird.block(-1,6,0,1,7,2,amber);
    bird.block(0,7,-1,0,8,1,0xe17d27);
    body.skull=bird.bake(device);
    Clay wing(13,17,1);
    for(int x=-6;x<=6;++x) {
        const int start=(std::max)(0,std::abs(x)-2);
        const int end=16-(x*x)/5-((x&1)?1:0);
        for(int y=start;y<=end;++y) {
            const Ink color=y==end?cream:y>=end-3?0x49354f:
                y%5==2?0xc0a284:y<4?0x80626b:0x966e63;
            wing.put(x,y-8,0,color);
        }
    }
    body.wings=wing.bake(device);
    Clay claw(5,5,3);
    claw.block(-1,-2,0,1,1,1,0xd98225);
    for(int i:{-2,0,2})claw.block(i,0,-1,i,2,0,dark);
    body.feet=claw.bake(device);
}

inline void thimble(Body &body,IDirect3DDevice9 *device) {
    // The old beetle rig has two feet. Each drives four fanned legs,
    // turned around the vertical on the far side. No extra draw calls.
    Clay bug(15,23,13);
    bug.bevel(0,-4,1,6,6,5,0x643466,3);
    bug.bevel(0,4,0,4,4,3,0x382641,2);
    for(int s:{-1,1}) {
        bug.bevel(s*2,7,1,1,1,1,0xffbe69);
        bug.put(s*2,8,1,dark);
        bug.put(s*3,7,2,0xff8b56);
        bug.put(s*4,6,1,0xff8b56);
        bug.put(s*3,7,0,0xff8b56);
        bug.block(s*2,6,-2,s*2,8,-1,cream);
        bug.put(s*2,8,-3,0xd39972);
        bug.stroke(s*4,-4,5,s,-6,6,0xe39797);
        bug.stroke(s*4,-3,5,s,-1,6,0xffc799);
        for(int i=0;i<3;++i)bug.put(s*5,-6+2*i,3,0xe9a7a0);
    }
    bug.block(-1,-5,6,1,-3,6,0xffc879);
    body.skull=bug.bake(device);
    Clay fan(15,21,9);
    for(int s:{-1,1})for(int pair=0;pair<2;++pair) {
        const int a=s*(pair?3:1),b=s*(pair?6:2),c=s*(pair?9:3),k=pair?4:6;
        fan.stroke(-1,a,1,k,b,3,0x492750);
        fan.stroke(-1,a,0,k,b,2,0x2c1e39);
        fan.block(k-1,b,2,k,b,3,0xb56b8b);
        fan.stroke(k,b,2,k+1,c,-1,0x462749);
        fan.stroke(k+1,c,-1,k,c,-3,0x241931);
        fan.put(k,c,-3,0xe3a389);
    }
    body.feet=fan.bake(device);
}

inline void inkwell(Body &body,IDirect3DDevice9 *device) {
    Clay snail(17,25,17);
    snail.bevel(0,0,-3,5,11,2,0x609693,2);
    snail.bevel(0,7,-1,4,4,3,0x85c8ab,2);
    snail.bevel(0,-3,2,6,7,6,0x25577e,3);
    for(int s:{-1,1}) {
        snail.stroke(s*2,8,1,s*4,10,5,0x78a583);
        snail.bevel(s*4,10,5,1,1,1,cream);
        snail.put(s*4,11,5,dark);
        auto trace=[&](int y,int z,int v,int h){snail.stroke(s*6,y,z,s*6,v,h,0x64cfd3);};
        trace(-5,-1,0,-1);trace(0,-1,0,4);trace(0,4,-5,4);
        trace(-5,4,-5,1);trace(-5,1,-2,1);trace(-2,1,-2,2);
    }
    body.skull=snail.bake(device);
}

inline void bramble(Body &body,IDirect3DDevice9 *device) {
    Clay snout(17,17,15);
    snout.bevel(0,-1,0,5,5,4,0x91564a,2);
    snout.bevel(0,3,-1,4,3,3,0xb77358,2);
    snout.bevel(0,6,-1,3,2,2,0xe69b81);
    for(int s:{-1,1}) {
        snout.block(s*3,4,1,s*4,4,2,dark);
        snout.put(s*3,4,2,cream);
        snout.block(s,8,-1,s,8,0,0x693239);
        snout.bevel(s*4,-1,4,2,2,2,0x744139);
        snout.block(s*4,1,4,s*5,1,5,0xe68980);
        snout.block(s*3,4,-3,s*5,5,-2,0xe6bf85);
        snout.block(s*5,5,-2,s*5,6,0,cream);
        snout.put(s*6,6,1,cream);
    }
    for(int i=-2;i<=2;++i)snout.block(i,-4,3,i,-1,6-std::abs(i),0x52303a);
    body.skull=snout.bake(device);
    Clay back(13,19,17);
    back.bevel(0,0,0,5,8,4,0x864837,2);
    for(int y=-6;y<=6;++y) {
        back.block(-2,y,3,2,y,5,0x5c3231);
        back.stroke(0,y,5,0,y-2,6+(y&1),0x43292d);
        for(int s:{-1,1}) {
            if((y+6)%3==0)back.block(s*5,y,0,s*5,y,2,0xb68353);
            if((y&1)==0)back.put(s,y,6,0xac6e4a);
        }
    }
    body.chest=back.bake(device);
}

inline void orchard(Body &body,IDirect3DDevice9 *device) {
    Clay face(21,21,19);
    face.bevel(0,-1,0,8,7,7,0x79472e,3);
    face.bevel(0,5,-1,5,4,4,0xb7814f,2);
    face.bevel(0,9,0,3,1,2,0x2e2225);
    for(int s:{-1,1}) {
        face.bevel(s*6,0,6,3,2,3,0x5a3231,2);
        face.bevel(s*6,2,6,2,1,2,0xcca674);
        face.block(s*4,6,1,s*5,6,3,dark);
        face.put(s*4,6,3,cream);
    }
    face.block(0,9,-3,0,9,-1,dark);
    body.skull=face.bake(device);
    Clay fur(17,19,15);
    fur.bevel(0,0,0,7,8,5,0x74412b,3);
    fur.bevel(0,4,3,6,4,4,0x62312a,2);
    fur.bevel(0,-8,1,2,1,2,0x4f2c2b);
    body.chest=fur.bake(device);
}

inline void pump(Body &body,IDirect3DDevice9 *device) {
    Clay c(15,15,17);
    c.bevel(0,0,0,4,4,5,0x87614e);
    for(int z:{-4,3})c.bevel(0,0,z,5,5,1,0x403e46);
    c.bevel(0,0,5,3,3,1,0xbd8350);
    c.block(-1,-1,6,1,1,8,0x6d5447);
    c.block(0,0,8,0,0,8,dark);
    c.block(4,-2,-4,6,2,2,0xd2a365);
    c.block(5,-3,2,6,3,3,0x734734);
    body.chest=c.bake(device);
}

// Small glade animals use their own faces, paws, fins and markings on the
// bones closest to their gait. A swimmer's snout sits on the bill socket.
inline void riverfolk(Body &body,IDirect3DDevice9 *device,int k) {
    if(k==Skater) {
        Clay mask(19,17,13);
        mask.bevel(0,0,0,4,5,3,0x41665b,2);
        for(int s:{-1,1}) {
            mask.bevel(s*4,3,1,2,2,2,0x172d38);
            mask.put(s*4,5,2,0x9ffcf3);
            mask.stroke(s,4,2,s*6,7,5,0xa8d6aa);
            mask.put(s*6,7,5,0xf5c268);
        }
        mask.block(-1,4,-1,1,7,0,0x83bb8c);
        body.skull=mask.bake(device);
        Clay hull(19,25,11);
        hull.bevel(0,-1,0,4,10,3,0x254e4c,2);
        for(int y=-8;y<=6;y+=3) {
            hull.bevel(0,y,1,4,1,2,0x4c8472);
            hull.put(0,y,3,0xf8d981);
        }
        // A middle pair of steering blades in addition to the four feet.
        for(int s:{-1,1}) {
            hull.stroke(s*2,0,0,s*8,1,2,0x346d67);
            hull.stroke(s*8,1,2,s*9,-3,-4,dark);
            hull.block(s*9,-5,-5,s*8,-2,-4,0x80b89b);
        }
        body.chest=hull.bake(device);
        Clay skate(5,13,5);
        skate.block(-1,-4,-1,1,5,0,0x23474a);
        skate.stroke(0,3,0,0,6,2,0x85cfbf);
        skate.bevel(0,0,1,1,2,1,0x50847a);
        body.feet=skate.bake(device);return;
    }
    const bool mouse=k==Mouse;
    const Ink coat=mouse?0xba9155:0x744331;
    Clay face(19,19,17);
    face.bevel(0,-1,0,6,5,5,coat,3);
    face.bevel(0,4,-1,4,3,2,0xf6dba3,2);
    for(int side:{-1,1}) {
        int r=mouse?3:2;
        face.bevel(side*5,-1,4,r,2,r,coat);
        face.bevel(side*5,1,4,r-1,1,r-1,0xe4a184);
        face.block(side*3,4,1,side*4,4,2,dark);
        face.put(side*3,4,2,cream);
        for(int i:{-1,1})face.stroke(side*2,6,-1,side*7,7,-1+i,cream);
    }
    face.block(-1,7,-1,1,8,0,mouse?0xe48f84:dark);
    if(mouse) {
        face.stroke(0,0,5,1,-1,7,0x695730);
        face.bevel(3,-1,6,2,2,1,0x96b149);
        Clay pear(13,23,17);
        pear.bevel(0,0,0,5,6,6,coat,3);
        pear.bevel(0,4,-1,4,3,5,0xf5d7a2,2);
        pear.stroke(0,-5,-2,-4,-10,-3,0xc27f65);
        pear.stroke(-4,-10,-3,-6,-8,1,0xe7a088);
        body.chest=pear.bake(device);
    } else {
        Clay river(15,21,11);
        river.bevel(0,0,0,5,9,4,coat,2);
        river.bevel(0,4,-1,4,4,3,0xe2ae7c,2);
        river.bevel(0,6,0,5,1,4,0x3c9bad);
        river.bevel(-5,6,1,2,1,2,0x8aded5);
        river.stroke(-5,6,1,-6,0,-2,0x47a0ad);
        body.chest=river.bake(device);
        Clay fin(7,7,13);
        fin.bevel(0,0,0,2,2,6,coat);
        fin.bevel(0,0,-4,1,1,2,0x482c28);
        body.tail=fin.bake(device);
    }
    body.skull=face.bake(device);
}

inline void poolCarp(Body &body,IDirect3DDevice9 *device) {
    Clay c(13,27,17);
    c.bevel(0,2,0,4,9,5,0x40869a,3);
    c.bevel(0,3,-2,4,6,3,0xbbe7db,2);
    for(int side:{-1,1}) {
        c.bevel(side*3,8,1,1,2,2,cream);
        c.put(side*4,8,1,dark);
        c.stroke(side*3,4,0,side*6,-1,-2,0xb97147);
        for(int i=0;i<3;++i) {
            c.block(side*4,2-i*3,-1,side*4,3-i*3,1,0xe0b962);
            c.put(side*4,3-i*3,1,cream);
        }
        c.stroke(0,-6,0,0,-12,side*4,0xd98a41,1);
        c.stroke(0,3,4,0,-4,7,0xf4ad5d);
    }
    c.block(-1,-8,-1,1,-5,1,0x43879a);
    c.block(-1,10,-1,1,11,-1,0xed9779);
    body.chest=c.bake(device);
}

inline void blossom(Body &body,IDirect3DDevice9 *device) {
    Clay maw(23,21,19);
    maw.bevel(0,-2,-3,5,5,5,0x638647,2);
    maw.bevel(0,2,0,6,3,5,0x64243b,2);
    maw.bevel(0,5,0,4,1,4,0x36132a);
    for(int s:{-1,1}) {
        maw.bevel(s*7,1,0,3,2,5,0xe65b7b,2);
        maw.bevel(s*4,0,5,3,2,3,0xff89a1,2);
        maw.bevel(s*5,0,-4,3,2,3,0xeb785a,2);
        for(int x=-3;x<=3;x+=2)maw.block(x,6,s*4,x,6,s*3,cream);
        maw.bevel(s*3,4,5,1,1,1,0xffbf36);
        maw.put(s*3,5,5,dark);
        maw.stroke(s*2,-1,-4,s*8,-2,-2,0xa5bd52);
    }
    maw.block(-1,4,-3,1,6,-2,0xff7375);
    body.skull=maw.bake(device);
}

inline void lanternMask(Body &body,IDirect3DDevice9 *device) {
    Clay shell(17,15,21);
    shell.bevel(0,0,0,6,6,6,0x794d3b,3);
    for(int a:{-4,0,4})shell.bevel(a,0,0,3,6,6,0xc97336,2);
    for(int s:{-1,1}) {
        shell.block(s,6,0,s*4,7,2,dark);
        shell.block(s*2,7,1,s*3,7,2,0xffcd59);
        shell.put(s*4,7,3,dark);
    }
    shell.block(-4,6,-3,4,7,-2,dark);
    for(int i=-4;i<=4;++i)shell.put(i,7,-3+(i&1),0xffc662);
    shell.block(-1,0,6,1,1,8,0x604522);
    shell.stroke(0,0,8,2,0,9,0x67452d);
    shell.bevel(-3,0,7,2,2,1,0x739340);
    body.skull=shell.bake(device);
}

inline void flight(Body &body,IDirect3DDevice9 *device,int k) {
    // The root is at local y=0 after Animation rotates each wing.
    const bool royal=k==Queen, hornet=k==Hornet;
    const int n=royal?19:hornet?14:16;
    Clay pair(15,n,1);
    for(int v=0;v<n;++v) {
        const int r=hornet?1+(v<n-2 && v>2):v<3?2:v<n/2?5:v==n/2?3:v<n-3?6:2+n-v;
        for(int x=-r;x<=r;++x) {
            const int y=v-n/2;
            const Ink edge=royal?0x6d3475:hornet?0x409ab2:0x8d4b37;
            Ink panel=royal?0xe98cba:hornet?0xc4f9ec:0xffc754;
            if(v<5)panel=hornet?0x6fd9e2:0xe78353;
            if(std::abs(x)==r || v==n-1 || x==0 || (x+v)%7==0)panel=edge;
            if(!hornet && (std::abs(x)==3 && v==n-5))panel=cream;
            pair.put(x,y,0,panel);
        }
    }
    body.wings=pair.bake(device);
    if(k==Moth) {
        Clay head(15,17,15);
        head.bevel(0,0,0,4,5,5,0xe9ad60,2);
        head.bevel(0,-2,-2,5,4,3,cream,2);
        for(int s:{-1,1}) {
            head.bevel(s*3,4,1,2,2,2,0x412238);
            head.put(s*3,6,2,cream);
            head.stroke(s,0,4,s*5,1,7,0x633741);
            head.put(s*5,1,7,amber);
        }
        body.skull=head.bake(device);
    }
}

inline bool onBack(int k) {
    return k==Crow || k==Burr || k==Hare || k==LongHare || k==Sheep || k==Pond || k==Voyager;
}

// Keep the loaded face and its native centre. Root the new details in an
// occupied point on the part so alternate faces and poses keep their seams.
inline void trim(Body &body,Sprite &src,int k) {
    if(!src.m_voxels || src.sizeX()<2 || src.sizeY()<2 || src.sizeZ()<2)return;
    const int w=src.sizeX(),d=src.sizeY(),h=src.sizeZ();
    if(w>64 || d>64 || h>64)return;
    const int pad=onBack(k) && k!=Voyager?7:12;
    Clay part(w+pad*2,d+pad*2,h+pad*2);
    int x=0,y=0,z=-999;
    for(int a=0;a<w;++a)for(int b=0;b<d;++b)for(int f=0;f<h;++f) {
        const auto voxel=src.m_voxels[(f*d+b)*w+a];
        if(!voxel[0] && !voxel[1] && !voxel[2])continue;
        part.cells[((f+pad)*part.d+b+pad)*part.w+a+pad]=voxel;
        // Animals with an integrated head carry their loads behind the ears.
        if(onBack(k) && (b<d/5 || b>d/2))continue;
        if(std::abs(a-w/2)<=2 && (f-h/2>z ||
           (f-h/2==z && std::abs(a-w/2)+std::abs(b-d/2)<std::abs(x)+std::abs(y)))) {
            x=a-w/2;y=b-d/2;z=f-h/2;
        }
    }
    if(z==-999)return;
    const Ink bronze=0xba793e,lichen=0x70a344,scarlet=0xc33b37,fern=0x345b45,steel=0x63758b;
    auto flower=[&](int a,int b,int c,Ink hue) {
        for(int side:{-1,1}) {
            part.put(a+side,b,c,hue);part.put(a,b+side,c,hue);
        }
        part.put(a,b,c,amber);
    };
    auto chime=[&](int a,int b,int c) {
        part.bevel(a,b,c,2,2,2,bronze);
        part.block(a-2,b-1,c-2,a+2,b+1,c-2,amber);
        part.put(a,b,c-3,dark);
        part.put(a,b+2,c,cream);
    };
    auto cap=[&](Ink base,Ink rim,int r) {
        part.bevel(x,y,z,r+1,r,1,rim);
        part.bevel(x,y,z+1,r,r-1,2,base,2);
        part.block(x-r+1,y-2,z-1,x+r-1,y+1,z,base);
    };
    switch(k) {
    case Crow:
        // A brass mail tube and its wax seal, strapped across the back.
        part.block(x-3,y-2,z,x+3,y,z+2,0x95552c);
        part.block(x-2,y-2,z+1,x+2,y,z+2,cream);
        part.block(x,y-2,z+1,x+1,y,z+2,scarlet);
        break;
    case Hare:
        part.bevel(x,y,z+1,3,3,1,0xe28543);
        part.block(x-1,y-1,z+2,x+1,y+1,z+2,cream);
        for(int s:{-1,1})part.put(x+s,y,z+2,dark);
        break;
    case LongHare:
        part.bevel(x,y,z+1,4,2,2,0x9e603c);
        part.block(x-4,y,z+2,x+4,y+1,z+3,cream);
        for(int s:{-1,1})part.block(x+2*s,y-2,z,x+2*s,y+1,z+3,0x723a2c);
        part.block(x-1,y-2,z+1,x+1,y-2,z+2,amber);
        break;
    case Sheep:
        for(int i:{-3,0,3})for(int j:{-2,1})
            part.bevel(x+i,y+j,z,3,3,2+(i==0),j<0?0xe7dbc4:0xfff1d5);
        part.block(x-5,y-1,z+2,x+5,y-1,z+2,0x8597c4);
        part.bevel(x+4,y-1,z+3,2,1,1,0x50619b);
        break;
    case Toad:
        // A porcelain rim, little loop handle, and stalked eyes.
        part.bevel(x,y,z+1,4,3,1,0x6ca9ad);
        part.bevel(x,y,z+2,3,2,1,cream);
        part.block(x+3,y,z+1,x+5,y,z+1,cream);
        part.block(x+5,y,z-1,x+5,y,z+1,cream);
        part.block(x+3,y,z-1,x+5,y,z-1,cream);
        for(int s:{-1,1}) {
            part.bevel(x+3*s,y+2,z+1,1,1,1,0x91b75a);
            part.put(x+3*s,y+3,z+1,dark);
        }
        break;
    case Bill:
        for(int s:{-1,1}) {
            part.stroke(x,y,z,x+s*4,y-2,z+5,0x398987);
            part.bevel(x+s*4,y-2,z+5,2,1,2,0x79cbbf);
            part.put(x+s*4,y-1,z+5,0x2c3767);
        }
        part.block(x,y,z,x,y,z+6,0x398987);
        chime(x,y,z+7);
        break;
    case Bat:
        for(int s:{-1,1}) {
            part.block(x,y,z,x+s*3,y,z+1,0x755044);
            part.stroke(x+s*3,y,z+1,x+s*4,y,z+4,0xa9743d);
            for(int j:{-1,0,1})part.stroke(x+s*4,y,z+3,x+s*4+j*2,y+j,z+5,cream);
            part.put(x+s*4,y,z+4,amber);
        }
        break;
    case Pond:
        part.bevel(x,y,z,5,4,1,0x427066);
        part.bevel(x,y,z+1,4,3,1,0x6dcac6);
        for(int s:{-1,1}) {
            part.bevel(x+3*s,y+s,z+2,2,2,1,lichen);
            flower(x+3*s,y+s,z+3,0xfaaacb);
        }
        break;
    case Voyager:
        part.bevel(x,y,z,5,4,1,0x576f3b);
        part.block(x-1,y-1,z,x+1,y+1,z+6,0x71492f);
        for(int s:{-1,1}) {
            part.stroke(x,y,z+3,x+s*4,y,z+6,0x71492f);
            part.bevel(x+s*4,y,z+7,3,4,2,fern,2);
            part.bevel(x+s*4,y,z+8,3,3,2,lichen,2);
            part.bevel(x+s*4,y+3,z+6,1,1,1,scarlet);
        }
        part.bevel(x,y,z+8,3,3,3,0x85b44c,2);
        break;
    case Fawn: case False: case Stag: case Doe: case Antlers: {
        const bool calf=k==Fawn || k==False;
        const Ink bark=k==False?0x4c2c46:calf?0xd78748:0x976035;
        const Ink flame=k==False?0xf4456d:k==Antlers?0x87eee0:0xffdc75;
        for(int s:{-1,1}) {
            const int root=x+2*s,tip=x+s*(calf?3:8);
            part.block(x,y,z-1,root,y,z+1,bark);
            part.stroke(root,y,z+1,tip,y,z+(calf?2:5),bark);
            part.block(tip,y,z+(calf?2:5),tip,y,z+(calf?3:7),bark);
            part.put(tip,y,z+(calf?4:8),flame);
            if(!calf) {
                part.block(x+s*5,y,z+3,x+s*5,y,z+6,bark);
                part.put(x+s*5,y,z+7,flame);
                part.block(tip,y,z+5,tip+s*2,y,z+5,bark);
                part.put(tip+s*2,y,z+6,flame);
            }
            if(k==False)part.stroke(tip,y,z+2,tip+s*4,y+2,z+5,0xce3163);
            if(k==Doe)for(int i=0;i<4;++i) {
                int a=x+s*(2+i*2);
                part.block(a,y,z,a,y,z+1+i,bronze);
                part.put(a,y,z-1,amber);
            }
            if(k==Antlers) {
                part.stroke(tip,y,z+6,x+s*4,y,z+10,bark,1);
                part.block(x+s*4,y,z+10,x,y,z+11,flame);
            }
        }
        if(k==Doe)part.put(x,y,z+2,amber);
        break;
    }
    case Crab: case Mother: {
        const int count=k==Mother?2:1;
        for(int i=-count+1;i<count;++i) {
            const int a=x+i*5;
            part.stroke(x,y,z,a,y,z+2,bronze);
            chime(a,y,z+4);
        }
        if(k==Mother) {
            part.block(x-6,y,z+6,x+6,y,z+6,0x774c3b);
            part.rim(x,y,z+8,2,amber);
        }
        break;
    }
    case Giant:
        part.bevel(x,y,z,6,5,2,fern,2);
        for(int s:{-1,1}) {
            part.bevel(x+s*4,y,z+1,3,3,2,lichen);
            part.stroke(x+s*4,y,z,x+s*6,y+3,z-5,fern);
            flower(x+s*4,y,z+3,cream);
        }
        break;
    case Wolf:
        for(int i=-2;i<=2;++i) {
            const int top=5-std::abs(i);
            part.stroke(x,y,z,x+i*2,y-2,z+top,0x723533,1);
            part.stroke(x+i*2,y-2,z+top,x+i*2,y-3,z+top+2,amber);
        }
        break;
    case Lynx:
        for(int s:{-1,1}) {
            part.block(x,y,z-1,x+s*7,y,z,0x935541);
            part.bevel(x+s*7,y,z+2,3,2,3,0x9d6047,2);
            part.bevel(x+s*7,y+1,z+2,2,1,2,0xe7b48a);
            part.stroke(x+s*7,y,z+3,x+s*9,y-1,z+8,dark);
            part.stroke(x+s*7,y,z+3,x+s*7,y-1,z+7,dark);
        }
        break;
    case Shepherd:
        cap(0x774730,0x4f602d,5);
        for(int s:{-1,1})for(int i=0;i<3;++i) {
            part.stroke(x+s*i*2,y,z+2,x+s*(i+1)*2,y-1,z+5+i,fern);
            part.put(x+s*(i+1)*2,y-1,z+5+i,scarlet);
        }
        break;
    case Burr:
        part.bevel(x,y,z,4,3,1,0x776044);
        for(int i=-2;i<=2;++i)for(int j=-1;j<=1;++j) {
            const int a=x+3*i,b=y+j*4;
            part.stroke(x+2*i,y+j*2,z,a,b,z+3,0xb08044);
            part.put(a,b,z+4,cream);
            part.put(a,b+1,z+4,cream);
        }
        break;
    case Hornet:
        for(int s:{-1,1}) {
            part.stroke(x,y,z,x+s*2,y,z+3,0x235463);
            part.stroke(x+s*2,y,z+3,x+s*5,y+1,z+4,0x9ae6e2);
        }
        break;
    case Bellman:
        cap(0x2e625f,0x9c7045,6);
        part.rim(x,y,z+4,2,bronze);
        for(int s:{-1,1}) {
            part.stroke(x+s*4,y,z+1,x+s*7,y,z-4,0x407579);
            chime(x+s*7,y,z-5);
        }
        break;
    case Thief:
        cap(0x773e39,0x512b31,5);
        part.stroke(x+4,y,z+2,x+7,y+1,z+4,dark);
        part.block(x+7,y+1,z,x+7,y+1,z+4,bronze);
        part.bevel(x+7,y+1,z-1,1,1,2,amber);
        part.block(x+6,y,z-3,x+8,y+2,z-3,bronze);
        break;
    case Keeper:
        part.block(x-1,y-1,z,x+1,y+1,z+4,amber);
        for(int s:{-1,1}) {
            part.stroke(x,y,z+2,x+s*4,y,z+5,0x623d56);
            part.bevel(x+s*3,y,z+6,3,1,3,0x915982,2);
            part.bevel(x+s*3,y,z+3,2,1,1,0x7b536c);
            part.put(x+s*3,y+1,z+6,cream);
        }
        break;
    case Knight:
        cap(0xd1c7a9,0x746a67,6);
        part.block(x-1,y-4,z+3,x+1,y+4,z+4,0x7a4540);
        part.stroke(x,y-1,z+4,x,y-7,z+6,0xb84833,1);
        for(int s:{-1,1})part.block(x+s*6,y,z-4,x+s*6,y+3,z,0xd1c7a9);
        break;
    case Late:
        cap(0x434366,0x302a3e,6);
        part.bevel(x+1,y,z+4,4,4,2,0x49445c,2);
        part.block(x-3,y+3,z+3,x+3,y+3,z+3,0x8c7090);
        part.stroke(x+4,y,z+4,x+8,y-2,z+7,0x86d9dc);
        break;
    case Suit:
        part.bevel(x,y,z-1,7,6,4,steel,2);
        part.block(x-5,y+6,z-3,x+5,y+6,z-1,dark);
        for(int a=-5;a<=5;a+=2)part.block(x+a,y+6,z-3,x+a,y+6,z-1,0x9cb4b9);
        part.rim(x,y,z+4,2,steel);
        break;
    case Duke:
        cap(0x913e3e,bronze,5);
        for(int i=-2;i<=2;++i) {
            part.block(x+2*i,y,z+2,x+2*i,y,z+6-std::abs(i),amber);
            part.put(x+2*i,y,z+7-std::abs(i),i?0xd3473c:0x84f8cd);
        }
        break;
    case Starling:
        part.rim(x,y,z+5,5,0x647b96);
        for(int s:{-1,1}) {
            part.stroke(x,y,z+5,x+4*s,y,z+6,0xffce67);
            part.stroke(x,y,z+5,x+3*s,y,z+2,amber);
        }
        part.block(x,y,z+4,x,y,z+9,cream);
        break;
    case Guest:
        cap(0x372443,0x9d3850,7);
        part.block(x-3,y-2,z+2,x+3,y+2,z+7,0x452c48);
        part.block(x-4,y-3,z+7,x+4,y+3,z+7,0x251c2b);
        part.stroke(x+3,y,z+3,x+7,y,z+8,cream);
        break;
    case Queen:
        for(int i=-2;i<=2;++i) {
            part.stroke(x,y,z,x+i*3,y-1,z+8-std::abs(i)*2,0xc97895);
            part.bevel(x+i*3,y-1,z+8-std::abs(i)*2,1,1,1,amber);
        }
        break;
    case OldGulp:
        for(int s:{-1,1}) {
            part.bevel(x+s*3,y,z,3,3,3,0x587850,2);
            part.bevel(x+s*3,y+2,z+1,2,2,2,amber);
            part.block(x+s*3-1,y+4,z+1,x+s*3+1,y+4,z+1,dark);
        }
        part.bevel(x,y-1,z+3,3,3,1,fern);
        flower(x,y-2,z+4,0xf298a4);
        break;
    case Bandits:
        cap(0x724638,0x33253a,6);
        for(int s:{-1,1})for(int i=0;i<4;++i) {
            part.stroke(x+s*3,y-i,z+1,x+s*(6+i),y-i,z+4,0x825742);
            part.stroke(x+s*(6+i),y-i,z+4,x+s*(7+i),y-i,z+2,cream);
        }
        break;
    default:return;
    }
    if(onBack(k))body.chest=part.bake(src.m_device);
    else body.skull=part.bake(src.m_device);
}

inline void dress(int k,Sprite *&head,Sprite *&chest,Sprite *&feet,Sprite *&wings,Sprite *&tail) {
    if(k<0 || (k>=Pella && k!=Smoker))return;
    auto *src=onBack(k)?chest:head?head:chest;
    if(!src)return;
    auto *device=src->m_device;
    auto &body=vigil::art::shelf()[device][7400+k];
    if(!body.skull && !body.chest && !body.wings) {
        switch(k) {
        case Owl:cathedral(body,device);break;
        case Spider:thimble(body,device);break;
        case Snail:inkwell(body,device);break;
        case Sow:bramble(body,device);break;
        case Bear:orchard(body,device);break;
        case Smoker:pump(body,device);break;
        case Mouse:case Otter:case Skater:riverfolk(body,device,k);break;
        case Carp:poolCarp(body,device);break;
        case Maw:blossom(body,device);break;
        case Jack:lanternMask(body,device);break;
        case Moth:flight(body,device,k);break;
        case Hornet:case Queen:flight(body,device,k);trim(body,*src,k);break;
        default:trim(body,*src,k);break;
        }
    }
    if(body.skull)head=body.skull.get();
    if(body.chest)chest=body.chest.get();
    if(body.feet)feet=body.feet.get();
    if(body.wings)wings=body.wings.get();
    if(body.tail)tail=body.tail.get();
    if(k==Bear || k==Skater)tail=nullptr;
    if(k==Snail)feet=nullptr;
}
}
