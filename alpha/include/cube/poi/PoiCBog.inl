// 2.2.224 points of interest, CONTENT C: Witchlight Bog (look 65). A fog swamp of hummocks and witch lights: black
// water, peat, crooked black trees, the acid-green witch light; dark.
namespace bog {
using namespace ckit;
inline Rgb bark(){return rgb(44,38,34);}
inline Rgb peat(){return rgb(62,48,38);}
inline Rgb reed(){return rgb(96,112,62);}
inline Rgb plank(){return rgb(84,70,54);}
inline Rgb witchCloth(){return rgb(84,52,96);}
inline Rgb boneC(){return rgb(206,200,180);}
// a hummock: the ground raised in a low mound (one a block at its rim)
inline void hummock(const Build &b,int u0,int v0,int rad,int height){
    const int g=b.g0;
    for(int v=-rad-height;v<=rad+height;++v)for(int u=-rad-height;u<=rad+height;++u){
        const float d=std::sqrt(float(u*u+v*v));
        const int want=g+std::min(height,int(std::lround(float(rad+height)-d)));
        Cell *c=b.cell(u0+u,v0+v);if(!c || !(c->flags&Open) || c->under!=-128)continue;
        if(want>=g && (c->flags&Wet)){c->flags&=static_cast<unsigned char>(~(Wet|Shore));c->water=-128;b.level(u0+u,v0+v,want);}
        else if(want>c->ground)b.level(u0+u,v0+v,want);
    }
}
// a crooked black tree: a leaning trunk, crooked limbs, moss strands, arching roots
inline void blackTree(const Build &b,int u0,int v0,int height,int salt,bool lamps){
    const int g=gnd(b,u0,v0);height=std::min(height,lowRoof(b,3,u0,v0)-g-3);if(height<5)return;
    const float la=float(b.hash(salt,1)%628u)*.01f;
    float pu=float(u0),pv=float(v0);
    for(int h=1;h<=height;++h){
        pu+=std::cos(la)*.12f;pv+=std::sin(la)*.12f;
        const int w=h<height/3?1:0;
        for(int a=-w;a<=w;++a)for(int c=-w;c<=w;++c)if(std::abs(a)+std::abs(c)<=w)b.put(int(std::lround(pu))+a,int(std::lround(pv))+c,g+h,b.vary(bark(),a,c,h,4),Wood);
    }
    const float tu=pu,tv=pv;
    for(int k=0;k<5;++k){
        const float a=float(k)*1.2566f+la,len=3.f+b.frac(k,salt)*3.f;const int h0=g+height-2-int(k%3);
        const float eu=tu+std::cos(a)*len,ev=tv+std::sin(a)*len;
        rod(b,tu,tv,float(h0),eu,ev,float(h0+2),.4f,bark(),Wood,3);
        for(int s=1;s<=2+int(k%3);++s)b.put(int(std::lround(eu)),int(std::lround(ev)),h0+2-s,s==2+int(k%3)?b.shine():shade(reed(),-20),s==2+int(k%3)?Glow:Leaf);
        if(lamps && k%2==0)lantern(b,int(std::lround(eu)),int(std::lround(ev)),h0-2,h0+1,rgb(40,36,34),b.shine());
    }
    for(int k=0;k<4;++k){const float a=float(k)*1.5708f+.6f;
        rod(b,float(u0),float(v0),float(g+3),float(u0)+std::cos(a)*3.5f,float(v0)+std::sin(a)*3.5f,float(gnd(b,u0+int(std::cos(a)*3.5f),v0+int(std::sin(a)*3.5f))),.5f,bark(),Wood,3);}
}
// a stilt hut: a plank floor on posts at `floorH`, plank walls, a pitched roof of reed thatch; door on +v
inline void stiltHut(const Build &b,int u0,int v0,int hw,int hd,int floorH,int tilt,bool door=true){
    for(int su:{-1,1})for(int sv:{-1,1})for(int h=gnd(b,u0+su*hw,v0+sv*hd)-1;h<=floorH;++h)b.put(u0+su*hw,v0+sv*hd,h,bark(),Wood);
    box(b,u0-hw,v0-hd,u0+hw,v0+hd,floorH,floorH,plank(),Wood,4);
    for(int v=-hd;v<=hd;++v)for(int u=-hw;u<=hw;++u){
        if(std::abs(u)!=hw && std::abs(v)!=hd)continue;
        for(int h=floorH+1;h<=floorH+3+(u*tilt)/std::max(1,hw);++h){
            if(door && v==hd && u==0 && h<=floorH+2)continue;
            b.put(u0+u,v0+v,h,b.vary(plank(),u,v,h,6),Wood);
        }
    }
    for(int k=0;k<=hw+1;++k)for(int v=-hd-1;v<=hd+1;++v){
        for(int s:{-1,1})b.put(u0+s*(hw+1-k),v0+v,floorH+4+k+(s*(hw+1-k)*tilt)/std::max(1,hw),b.vary(reed(),k,v,s,8),Leaf);
    }
}
// a black iron cauldron with a glowing brew
inline void cauldron(const Build &b,int u0,int v0,int rad){
    const int g=gnd(b,u0,v0);
    b.blob(float(u0),float(v0),float(g+rad),float(rad)+.5f,float(rad)+.5f,float(rad),[&](int u,int v,int h,Rgb &c,unsigned char &t){
        if(h>g+rad)return false;
        const float d=std::sqrt(float((u-u0)*(u-u0)+(v-v0)*(v-v0)));
        if(h==g+rad && d<float(rad)-.5f){c=b.shine();t=Glow;return true;}
        c=rgb(30,30,34);return true;});
    for(int su:{-1,1})b.put(u0+su*(rad+1),v0,g+1,rgb(30,30,34));
}
// ---------------------------------------------------------------- L1 The Coven Circle
const wchar_t *const covenTexts[]={L"Read the hag-stone",L"Nine stood here at the turning of the year, and nine will stand here again."};
inline void coven(Build &b){
    recenter(b,12,b.r/2,6,1);
    const int g=b.g0;
    hummock(b,0,0,11,2);
    const int G=g+2;
    // nine stones in a ring, the cauldron in the middle, bone charms on cords between the stones
    for(int k=0;k<9;++k){
        const float a=float(k)*.698f;const int u=int(std::lround(std::cos(a)*9.f)),v=int(std::lround(std::sin(a)*9.f));
        menhir(b,u,v,2,2,6+int(b.hash(k,3)%4u),b.vary(b.main(),u,v,k,6),0);
        b.glow(u,v,gnd(b,u,v)+3,b.shine());
    }
    cauldron(b,0,0,2);
    for(int k=0;k<6;++k){const float a=float(k)*1.047f+.3f;const int u=int(std::lround(std::cos(a)*5.f)),v=int(std::lround(std::sin(a)*5.f));
        for(int h=G+1;h<=G+3;++h)b.put(u,v,h,bark(),Wood);b.put(u,v,G+4,boneC());}
    b.read(0,4,45,0);
    b.chest(2,-3,2);
    b.guard(0,6,1);
}
// ---------------------------------------------------------------- L2 The Mire Hulk's Wallow
inline void wallow(Build &b){
    recenter(b,12,b.r/2,6,2);
    const int g=b.g0,R=std::min(b.r-6,18);
    // a wide flat of black mud, pocked with sucking pools, dead stumps standing in it
    for(int v=-R;v<=R;++v)for(int u=-R;u<=R;++u){
        const float d=std::sqrt(float(u*u+v*v));if(d>float(R))continue;
        Cell *c=b.cell(u,v);if(!c || !(c->flags&Open) || c->under!=-128)continue;
        if(!(c->flags&Wet))b.level(u,v,g);
        if((b.hash(u/3,v/3,4)%5u)==0 && d>4.f)b.pool(u,v,g,1);
        else if(!(c->flags&Wet))b.put(u,v,g,b.vary(peat(),u,v,g,6));
    }
    for(int k=0;k<7;++k){const float a=float(k)*.9f+.2f,d=float(R)*(.4f+.5f*b.frac(k,2));const int u=int(std::cos(a)*d),v=int(std::sin(a)*d);
        b.level(u,v,g);for(int h=g+1;h<=g+2+int(k%4);++h)b.put(u,v,h,bark(),Wood);b.put(u+1,v,g+1,bark(),Wood);}
    // the hoard on the broad stump at the back
    b.level(0,-R+4,g);plinth(b,0,-R+4,1.8f,g+3,bark(),Wood,4);
    b.chest(0,-R+4,2,0,g+4);
    for(int s=1;s<=2;++s)b.put(0,-R+4+2+s,g+s,bark(),Wood);
    b.guard(0,2,2);
}
// ---------------------------------------------------------------- L3 The Wisp Causeway (puzzle)
const wchar_t *const causewayTexts[]={L"Light the post lantern",L"Light the post lantern",L"Light the post lantern",
    L"Read the boatman's board",L"Light them as the wisps rise from the reeds: the lowest first, the highest last."};
inline void causeway(Build &b){
    recenter(b,10,b.r/2,6,3);
    const int g=b.g0,R=std::min(b.r-6,18);
    // black water across the region, a zigzag boardwalk over it from the front to a stilt hut at the back
    for(int v=-R;v<=R;++v)for(int u=-R;u<=R;++u){const float d=std::sqrt(float(u*u+v*v));if(d<float(R) && d>2.f)b.pool(u,v,g,2);}
    static const signed char path[6][2]={{0,18},{-6,12},{5,6},{-5,0},{6,-6},{0,-12}};
    for(int k=0;k<5;++k){
        const float u0=float(path[k][0])*float(R)/18.f,v0=float(path[k][1])*float(R)/18.f,u1=float(path[k+1][0])*float(R)/18.f,v1=float(path[k+1][1])*float(R)/18.f;
        const int n=int(std::ceil(std::hypot(u1-u0,v1-v0)));
        for(int s=0;s<=n;++s){const int u=int(std::lround(u0+(u1-u0)*float(s)/float(n))),v=int(std::lround(v0+(v1-v0)*float(s)/float(n)));
            for(int a=-1;a<=1;++a)for(int c=-1;c<=1;++c){if(b.wet(u+a,v+c))b.put(u+a,v+c,g,b.vary(plank(),u+a,v+c,s,6),Wood);}}
    }
    // three post lanterns at the turns, each with a wisp hanging over the reeds beside it at its own height
    static const int heights[3]={6,2,4},slots[3]={2,0,1};
    for(int k=0;k<3;++k){
        const int u=int(float(path[k+1][0])*float(R)/18.f)+2,v=int(float(path[k+1][1])*float(R)/18.f);
        for(int h=g+1;h<=g+4;++h)b.put(u,v,h,bark(),Wood);
        b.put(u,v,g+5,rgb(36,34,32));
        b.part(u-1,v,slots[k],46,slots[k],g+1);
        for(int h=g+1;h<=g+heights[k];++h)b.put(u+2,v,h,reed(),Leaf);
        b.glow(u+2,v,g+heights[k]+1,b.shine());
    }
    // the stilt hut at the end, its door barred until the lanterns burn in order
    stiltHut(b,0,-R+2,3,3,g+1,1,true);
    for(int h=g+2;h<=g+3;++h)b.door(0,-R+2+3,h,plank());
    b.chest(0,-R+2,2,Locked,g+2);
    b.read(2,R-1,45,3);
}
// ---------------------------------------------------------------- L4 The Drowned Village
const wchar_t *const villageTexts[]={L"Read the last notice",L"The water rises a hand a week. Families to the high ground by midsummer. The bell stays."};
inline void drownedVillage(Build &b){
    recenter(b,12,b.r/2,6,4);
    const int g=b.g0,R=std::min(b.r-6,18);
    for(int v=-R;v<=R;++v)for(int u=-R;u<=R;++u){const float d=std::sqrt(float(u*u+v*v));if(d<float(R)-2.f && !(std::abs(u)<=1 && v>4))b.pool(u,v,g,2);}
    // four stilt huts leaning at angles, a broken boardwalk between them
    static const signed char huts[4][3]={{-8,-6,1},{7,-8,-1},{-9,6,-1},{8,5,1}};
    for(int k=0;k<4;++k)stiltHut(b,huts[k][0],huts[k][1],2,2,g+(k==0?1:0),huts[k][2],k==0);
    for(int v=-6;v<=R-2;++v){if(v%5==2)continue;for(int u=-1;u<=1;++u)if(b.wet(u,v))b.put(u,v,g,b.vary(plank(),u,v,0,6),Wood);}
    for(int u=-7;u<=-1;++u){if(u==-4)continue;for(int v=-7;v<=-5;++v)if(b.wet(u,v))b.put(u,v,g,b.vary(plank(),u,v,1,6),Wood);}
    b.chest(-8,-6,1,0,g+2);
    b.read(1,R-1,45,0);
    b.guard(6,0,0);
}
// ---------------------------------------------------------------- L5 The Great Hanging Tree
inline void hangingTree(Build &b){
    const int room=recenter(b,10,b.r/2,6,5);
    const int g=b.g0;
    hummock(b,0,0,9,2);
    const int G=g+2,H=std::min(room-6,26);
    // a vast black trunk, roots arching down into the water round it, lanterns hung in its limbs
    for(int h=1;h<=H;++h){const float w=3.2f-2.f*float(h)/float(H);
        for(int v=-4;v<=4;++v)for(int u=-4;u<=4;++u)if(float(u*u+v*v)<=w*w)b.put(u,v,G+h,b.vary(bark(),u,v,h,5),Wood);}
    for(int k=0;k<7;++k){
        const float a=float(k)*.898f;const int h0=G+H*2/3+int(k%3)*2;const float len=7.f+b.frac(k,3)*5.f;
        const float eu=std::cos(a)*len,ev=std::sin(a)*len;
        rod(b,0.f,0.f,float(h0),eu,ev,float(h0+3),.6f,bark(),Wood,3);
        lantern(b,int(std::lround(eu)),int(std::lround(ev)),h0,h0+2,rgb(36,34,32),b.shine());
        for(int s=1;s<=3;++s)b.put(int(std::lround(eu*.6f)),int(std::lround(ev*.6f)),h0-s,shade(reed(),-24),Leaf);
    }
    for(int k=0;k<8;++k){const float a=float(k)*.785f+.4f;const float e=11.f;
        rod(b,std::cos(a)*2.f,std::sin(a)*2.f,float(G+5),std::cos(a)*e,std::sin(a)*e,float(gnd(b,int(std::cos(a)*e),int(std::sin(a)*e))),.7f,bark(),Wood,3);}
    // a hollow between two roots holds a small cache
    for(int h=G+1;h<=G+3;++h)for(int u=-1;u<=1;++u)b.hollow(u,3,h);
    b.chest(0,4,1);
}
// ---------------------------------------------------------------- M1 The Witch's Hut
const wchar_t *const hutTexts[]={L"Read the recipe scrap",L"Toadstool, two leeches, a lock of a sleeper's hair. Stir widdershins. Do not taste."};
inline void witchHut(Build &b){
    const int g=b.middle(6);b.flatten(7,g,4);
    stiltHut(b,0,-1,3,3,g+3,1,true);
    for(int s=1;s<=3;++s)for(int u=-1;u<=0;++u)footing(b,u,2+4-s,u,2+4-s,g+s,plank(),Wood,3);
    cauldron(b,5,4,1);
    for(int h=g+1;h<=g+3;++h){b.put(-5,3,h,bark(),Wood);b.put(-5,5,h,bark(),Wood);}
    for(int v=3;v<=5;++v){b.put(-5,v,g+4,bark(),Wood);b.put(-5,v,g+3,(v&1)?reed():witchCloth(),Leaf);}
    b.glow(2,-1,g+6,b.shine());
    b.read(-1,0,46,0,g+4);
    b.chest(1,-3,1,0,g+4);
}
// ---------------------------------------------------------------- M2 The Frogman Hummocks
inline void frogMounds(Build &b){
    const int g=b.middle(8);b.flatten(8,g,4);
    for(int k=0;k<5;++k){const float a=float(k)*1.2566f;const int u=int(std::lround(std::cos(a)*5.f)),v=int(std::lround(std::sin(a)*5.f));
        b.blob(float(u),float(v),float(g),2.5f,2.5f,2.5f,[&](int du,int dv,int h,Rgb &c,unsigned char &){
            if(h<=g)return false;if(h<=g+1 && std::abs(du-u)<=0 && dv-v>=1)return false;c=b.vary(peat(),du,dv,h,8);return true;});}
    // the frog totem: three carved blocks, wide eyes lit at the top
    for(int h=g+1;h<=g+5;++h)box(b,0,0,0,0,h,h,(h%2)?reed():shade(reed(),-20),Built,3);
    b.glow(-1,0,g+5,b.shine());b.glow(1,0,g+5,b.shine());
    b.chest(0,-2,1);
    b.guard(0,3,0);
}
// ---------------------------------------------------------------- M3 The Bog Body
const wchar_t *const bodyTexts[]={L"Read the tag on its wrist",L"Taken by the bog at the hunter's moon. Let the water keep what the village could not."};
inline void bogBody(Build &b){
    const int g=b.middle(6);b.flatten(7,g,4);
    // a cut peat pit stepping down two, the body lying at its bottom, preserved dark
    for(int v=-3;v<=3;++v)for(int u=-4;u<=4;++u){const int d=std::max(std::abs(u),std::abs(v));b.level(u,v,g-(d<=2?2:d<=3?1:0));if(d<=3)b.put(u,v,gnd(b,u,v),b.vary(peat(),u,v,0,6));}
    const Rgb skin=rgb(92,64,44);
    for(int u=-2;u<=2;++u)b.put(u,0,g-1,skin);b.put(-2,0,g,shade(skin,-10));
    for(int k=0;k<6;++k){const int u=-4+k*2,v=-5;b.put(u,v,gnd(b,u,v)+1,shade(peat(),-10));b.put(u,v,gnd(b,u,v)+2,shade(peat(),-4));}
    b.read(0,1,44,0,g-1);
    b.chest(3,-2,1);
}
// ---------------------------------------------------------------- M4 The Crocodile Bank
inline void crocBank(Build &b){
    const int g=b.middle(6);b.flatten(7,g,4);
    // a mud bank sloping into the water at the front, bones strewn on it
    for(int v=0;v<=7;++v)for(int u=-6;u<=6;++u){Cell *c=b.cell(u,v);if(c && (c->flags&Open) && !(c->flags&Wet))b.level(u,v,g-v/3);if(c && !(c->flags&Wet))b.put(u,v,gnd(b,u,v),b.vary(peat(),u,v,0,8));}
    skeleton(b,-3,1,1,boneC());skeleton(b,3,-2,2,boneC());
    for(int k=0;k<5;++k)b.put(-5+k*2,-4,g+1,boneC());
    b.chest(0,-5,0);
    b.guard(0,4,0);
}
// ---------------------------------------------------------------- M5 The Sunken Belfry
const wchar_t *const belfryTexts[]={L"Ring the belfry bell",L"The bell gives a drowned note. Below, something heavy shifts in the water."};
inline void belfry(Build &b){
    const int g=b.middle(5);b.flatten(6,g,4);
    for(int v=-6;v<=6;++v)for(int u=-6;u<=6;++u)if(u*u+v*v>12 && u*u+v*v<=36 && v<3)b.pool(u,v,g,2);
    // the top of a stone tower, sunk to its bell storey: four corner piers, arches, a little spire
    const Rgb st=mix(b.main(),rgb(120,120,110),8);
    for(int su:{-1,1})for(int sv:{-1,1})box(b,2*su,2*sv,2*su,2*sv,g-1,g+5,st,Built,4);
    walls(b,-2,-2,2,2,g+1,g+1,st,Built,4);
    box(b,-2,-2,2,2,g+6,g+6,shade(st,-8));
    for(int k=0;k<4;++k)box(b,-2+k/2,-2+k/2,2-k/2,2-k/2,g+7+k,g+7+k,shade(st,-14+k*2));
    b.put(0,0,g+5,rgb(150,124,70));b.put(0,0,g+4,rgb(150,124,70));
    for(int h=g+1;h<=g+1;++h){b.put(0,2,h,{},Air);}
    b.part(0,3,0,46,0);
    for(int u=-1;u<=1;++u)b.door(u,-2,g+1,st);
    b.chest(0,0,1,Locked,g+1);
}
// ---------------------------------------------------------------- M6 The Fairy Ring
inline void fairyRing(Build &b){
    const int g=b.middle(6);b.flatten(6,g,3);
    hummock(b,0,0,5,1);
    for(int k=0;k<14;++k){const float a=float(k)*.4488f;const int u=int(std::lround(std::cos(a)*4.f)),v=int(std::lround(std::sin(a)*4.f));
        const int G=gnd(b,u,v);b.put(u,v,G+1,rgb(200,196,170));b.put(u,v,G+2,(k%3)?b.shine():rgb(220,240,180),Glow);}
    b.put(0,0,gnd(b,0,0)+1,rgb(200,196,170));b.put(0,0,gnd(b,0,0)+2,rgb(200,196,170));b.glow(0,0,gnd(b,0,0)+3,b.shine());
}
// ---------------------------------------------------------------- M7 The Leech Pools
inline void leechPools(Build &b){
    const int g=b.middle(7);b.flatten(8,g,4);
    for(int k=0;k<4;++k){const int cu=(k%2)?4:-4,cv=(k/2)?4:-4;
        for(int v=-2;v<=2;++v)for(int u=-2;u<=2;++u)if(u*u+v*v<=5)b.pool(cu+u,cv+v,g,2);}
    for(int v=-6;v<=6;v+=3)b.put(0,v,g+1,b.vary(peat(),0,v,0,6));
    for(int k=0;k<6;++k){const int u=(k%2)?4:-4,v=(k%3)*3-3;b.put(u+1,v,gnd(b,u+1,v)+1,rgb(40,30,34));}
    b.chest(4,4,1,0,gnd(b,4,4)+1);
}
// ---------------------------------------------------------------- small finds
inline void effigy(Build &b){
    const int g=b.middle(2);b.flatten(2,g,2);
    for(int h=g+1;h<=g+6;++h)b.put(0,0,h,bark(),Wood);
    for(int u=-2;u<=2;++u)b.put(u,0,g+5,bark(),Wood);
    box(b,-1,0,1,0,g+3,g+4,rgb(150,130,70),Leaf,6);
    b.put(-2,0,g+4,rgb(150,130,70),Leaf);b.put(2,0,g+4,rgb(150,130,70),Leaf);
    b.put(0,0,g+7,rgb(36,34,32));b.glow(0,1,g+7,b.shine());
}
inline void charmPost(Build &b){
    const int g=b.middle(2);b.flatten(2,g,2);
    for(int h=g+1;h<=g+6;++h)b.put(0,0,h,bark(),Wood);
    for(int k=0;k<4;++k){const int du=k%2?1:-1,dv=k/2?1:-1;b.put(du,dv,g+5-k,boneC());b.put(du,dv,g+6-k,rgb(90,80,70));}
    b.glow(0,0,g+7,b.shine());
}
inline void glowReeds(Build &b){
    const int g=b.middle(3);b.flatten(3,g,2);
    for(int k=0;k<9;++k){const int u=int(b.hash(k,1)%5u)-2,v=int(b.hash(k,2)%5u)-2;const int G=gnd(b,u,v),h=2+int(b.hash(k,3)%4u);
        for(int z=1;z<=h;++z)b.put(u,v,G+z,reed(),Leaf);if(k%3==0)b.glow(u,v,G+h+1,b.shine());}
}
inline void punt(Build &b){
    const int g=b.middle(3);b.flatten(4,g,2);
    for(int v=-1;v<=1;++v)for(int u=-4;u<=4;++u){b.pool(u,v,g,2);}
    for(int u=-3;u<=3;++u){b.put(u,0,g-1,plank(),Wood);b.put(u,-1,g,plank(),Wood);if(u<1)b.put(u,1,g,plank(),Wood);}
    b.put(-3,0,g,plank(),Wood);b.put(3,0,g,plank(),Wood);
    rod(b,2.f,2.f,float(g+1),5.f,3.f,float(g+5),.3f,bark(),Wood,2);
}
inline void fungusStump(Build &b){
    const int g=b.middle(2);b.flatten(2,g,2);
    plinth(b,0,0,1.5f,g+4,bark(),Wood,4);
    for(int k=0;k<6;++k){const int su=(k%2)?2:-2,h=g+1+k/2+1;b.put(su,0,h,rgb(170,140,90));b.put(0,su,h+1,rgb(160,130,80));}
    b.glow(0,0,g+5,b.shine());
}
inline void witchBottle(Build &b){
    const int g=b.middle(3);b.flatten(3,g,2);
    for(int v=-2;v<=2;++v)for(int u=-2;u<=2;++u)if(u*u+v*v<=5)b.level(u,v,g+1-(u*u+v*v)/4);
    b.put(0,0,g+2,rgb(60,90,70));b.glow(0,0,g+3,b.shine());
    b.chest(0,2,0);
}
inline void steppingStones(Build &b){
    const int g=b.middle(4);b.flatten(5,g,3);
    for(int v=-4;v<=4;++v)for(int u=-3;u<=3;++u)if(!(u==0 && v>=3))b.pool(u,v,g,2);
    for(int v=4;v>=-2;v-=2){b.put(0,v,g,b.vary(b.main(),0,v,0,6));b.put(0,v-1,g,b.vary(b.main(),0,v,1,6));}
    b.level(0,-3,g);b.level(0,-4,g);
    b.chest(0,-4,0);
}
inline void toadThrone(Build &b){
    const int g=b.middle(2);b.flatten(2,g,2);
    box(b,0,0,0,0,g+1,g+1,bark(),Wood);
    b.put(0,-1,g+1,bark(),Wood);b.put(0,-1,g+2,bark(),Wood);
    b.put(0,0,g+2,rgb(200,170,70));
    b.glow(0,-1,g+3,b.shine());
}
constexpr Def set[]={
    {"bog.coven",L"The Coven Circle","Nine standing stones ring a black cauldron on a hummock, and the coven still keeps it.",
     Large,FitRegion,34,14,10,1,&coven,{},covenTexts},
    {"bog.wallow",L"The Mire Hulk's Wallow","The deepest mud in the bog, and it breathes.",
     Large,FitRegion,34,12,8,2,&wallow,{},nullptr},
    {"bog.causeway",L"The Wisp Causeway","A boardwalk wanders over black water, and wisps hang over its lantern posts.",
     Large,FitRegion,34,12,9,0,&causeway,{PuzzleOrder,3,"012",0,L"The lanterns gutter out together. The wisps rose in a different order.",L"The last lantern catches, and the bar falls from the hut door."},causewayTexts},
    {"bog.village",L"The Drowned Village","A village on stilts is slowly going under the bog.",
     Large,FitRegion,34,14,9,0,&drownedVillage,{},villageTexts},
    {"bog.tree",L"The Great Hanging Tree","A great black tree stands on its hummock, lit from within its branches.",
     Large,FitRegion,34,22,9,0,&hangingTree,{},nullptr},
    {"bog.hut",L"The Witch's Hut","A crooked witch's hut on stilts, the pot outside still warm.",
     Medium,FitFloor,8,12,9,0,&witchHut,{},hutTexts},
    {"bog.frogs",L"The Frogman Mounds","Frogmen nest in the mud mounds round their totem.",
     Medium,FitFloor,9,8,8,0,&frogMounds,{},nullptr},
    {"bog.body",L"The Bog Body","Something the bog kept very well lies in an old peat cutting.",
     Medium,FitFloor,8,6,7,0,&bogBody,{},bodyTexts},
    {"bog.crocs",L"The Crocodile Bank","Crocodiles bask on this mud bank, very still.",
     Medium,FitWater,8,6,7,1,&crocBank,{},nullptr},
    {"bog.belfry",L"The Sunken Belfry","The top of a bell tower stands above the water, its bell still swinging.",
     Medium,FitWater,7,13,8,0,&belfry,{PuzzleAll,1,nullptr,0,nullptr,L"The bell's note rolls out, and the stone under it grinds open."},belfryTexts},
    {"bog.fairyring",L"The Fairy Ring","A ring of glowing toadstools crowns a hummock.",
     Medium,FitFloor,7,6,8,0,&fairyRing,{},nullptr},
    {"bog.leeches",L"The Leech Pools","Tea-dark pools full of leeches, and something at the bottom of one.",
     Medium,FitFloor,8,6,7,0,&leechPools,{},nullptr},
    {"bog.effigy",L"The Lantern Effigy","A straw effigy stands on a pole with a lantern for a head.",
     Small,FitFloor,3,9,8,0,&effigy,{},nullptr},
    {"bog.charms",L"The Charm Post","Bone charms hang from a post to keep something out.",
     Small,FitFloor,3,9,8,0,&charmPost,{},nullptr},
    {"bog.reeds",L"The Witchlight Reeds","A clump of reeds glows green at the tips.",
     Small,FitFloor,3,8,8,0,&glowReeds,{},nullptr},
    {"bog.punt",L"The Sunken Punt","A punt lies half sunk at its mooring.",
     Small,FitFloor,4,7,7,0,&punt,{},nullptr},
    {"bog.stump",L"The Shelf-fungus Stump","An old stump is crowned with shelf fungus.",
     Small,FitFloor,3,7,7,0,&fungusStump,{},nullptr},
    {"bog.bottle",L"The Witch Bottle","A witch bottle is buried in a little mound, its neck glowing.",
     Small,FitFloor,3,6,7,0,&witchBottle,{},nullptr},
    {"bog.stones",L"The Stepping Stones","Stepping stones cross a pool to a little cache.",
     Small,FitFloor,5,6,7,0,&steppingStones,{},nullptr},
    {"bog.toadthrone",L"The Toad Throne","A tiny carved throne, just the size for a toad.",
     Small,FitFloor,2,5,6,0,&toadThrone,{},nullptr},
};
}   // namespace bog
