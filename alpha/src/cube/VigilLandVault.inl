// The tree and the hollow underneath share a single zone. The broken
// surface is deterministic on both peers. Keep its colour here too, so
// resetting a failed encounter restores every paving stone and blossom.
std::atomic<unsigned> vaultRevision{0};

Block settlementFlag(int x,int y) {
    const int row=(y+128)/4,u=x+128+3*(row&1),k=y+48;
    const auto slab=grain(u/6,row,3);
    const auto fleck=grain(x,y,7);
    const bool joint=y%4==0 || u%6==0;
    const int r=x*x+k*k;
    RGB base=slab%9==0?0x787176:slab%3?0x666168:0x736c68;
    const bool scar=abs(x*2+k+int(slab%4))<=1 || abs(x-3*k-int(slab%4))<=1;
    if(joint || (scar&&r<360))base=glaze(base,0x35343d,2);
    if(r>475 && grain((x+128)/5,(y+128)/4,9)%4==0) {
        base=glaze(base,0x575643,2);
        if(fleck%3==0)base=fleck%2?0x925e89:0xab7497;
    }
    return tint(base,int(fleck%9)-4,BlockRoad);
}

void Plan::undercourt() {
    // A central puddle, broken tomb flags, two recessed crypt walls, tree
    // roots trailing from the rim, and lines of offerings round the pit.
    // No interior flags on these voxels. They must be visible from the lip.
    constexpr int bottom=-GreatwoodDrop;
    auto write=[&](int x,int y,int h,Block block) {
        auto &f=zone.m_fields[x+128+(y+128)*256];
        const int idx=h+site.z-f.m_baseZ;
        if(idx>=0 && idx<f.m_size)f.m_blocks[idx]=block;
    };
    for(int y=-87;y<=-9;++y)for(int x=-39;x<=46;++x) {
        const int k=y+48,r=x*x+k*k;
        const int depth=vaultDepth(x,y);
        if(!depth && r>39*39)continue;
        const unsigned seed=grain(x,y,331);
        if(depth) {
            int z=-depth;
            const int row=(y+128)/3,paver=(x+128+2*(row&1))/5;
            const unsigned slab=grain(row,paver,7);
            const bool wet=r<285+int(slab%96) || (abs(k-x/3)<4 && r<910);
            RGB tile=wet?glaze(0x253947,0x416477,slab%3):slab%4?0x403d47:0x565059;
            if(!wet && (y%3==0 || (x+128+2*(row&1))%5==0))tile=glaze(tile,0x232633,2);
            if(!pit(x,y))tile=(x==38||x==44)?0x816953:(y%5?0x57525d:0x756d6b);
            if(wet && (k+int(slab%2)+x/4)%9==0 && seed%3==0)tile=glaze(tile,0x899498,2);
            write(x,y,z-1,tint(tile,int(seed%11)-5,BlockRock));
            for(int h=z;h< -1;++h) {
                bool roof=!pit(x,y)&&h>=z+8;
                write(x,y,h,roof?tint(h==z+8?0x54474b:0x38323a,int(seed%7)-3,BlockRock):Block());
            }
            write(x,y,-1,settlementFlag(x,y));
            continue;
        }
        if(r<=33*33)continue;
        const int a=abs(x)>abs(k)?abs(k):abs(x);
        const bool recess=a%11>=2&&a%11<=8;
        int reach=recess?37:34;
        const bool lamp=(a%11==5 && r>=34*34 && r<35*35 && (abs(x)<28||x<0));
        const int spring=bottom+13-abs(a%11-5);
        for(int h=bottom-1;h<0;++h) {
            const unsigned band=grain((x+128)/3,(y+128)/3,h/3);
            bool open=h>=bottom && h<spring && r<reach*reach;
            RGB rock=band%7?0x363540:0x484552;
            if(h==bottom-1)rock=0x574e52;
            if(!open && h==spring && recess)rock=0x696069;
            if(r<35*35 && (h==bottom+16||h==bottom+18||h==bottom+29))rock=0x554c52;
            if(lamp && h<=bottom+2) {open=false;rock=h==bottom+2?0x96785c:0x554750;}
            if(!recess && h> -22-int(seed%8)) {
                rock=seed%5?0x473333:0x685149;
                if(seed%7==0 && h< -12)rock=0x79634f;
            }
            write(x,y,h,open?Block():tint(rock,int(seed%7)-3,BlockRock));
        }
        if(lamp)light(x,y,bottom+3);
    }
    // Roots and wax are actual silhouettes against the darker side chapels.
    // Keep all decoration outside r=33 and away from the stair mouth.
    for(int s:{-1,1})for(int j=-2;j<=2;++j) {
        int x=j*11,y=-48+s*int(std::sqrt(float(35*35-x*x)));
        for(int n=-2;n<=2;++n) {
            const int u=x+n;
            if(pit(u,y))continue;
            const int end=-6-int(grain(u,y,4)%18);
            for(int h=-1;h>=end;--h)
                write(u,y,h,tint(n%2?0x39282c:0x533d3c,h%4,BlockTree));
        }
    }
    for(int step=0;step<GreatwoodDrop;step+=6) {
        int y=-61+step,x=step%12?37:45;
        for(int n=0;n<5;++n)write(x,y,bottom+step+n,tint(n==3?brass:oak,0,BlockBuilding));
        light(x==37?38:44,y,bottom+step+3);
    }
    light(33,-63,bottom+4,true);
}
