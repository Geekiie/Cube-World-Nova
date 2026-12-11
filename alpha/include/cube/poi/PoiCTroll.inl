// 2.2.224 points of interest, CONTENT C: Troll Kingdom (look 67). The crude megalith city of the troll king: moss-grey
// stone too big for anyone else to lift, bones underfoot, the pale green light; orc warbands and goblin thralls.
namespace troll {
using namespace ckit;
inline Rgb moss(){return rgb(92,118,64);}
inline Rgb boneC(){return rgb(214,206,182);}
inline Rgb wood(){return rgb(96,74,52);}
inline Rgb hide(){return rgb(132,104,76);}
inline Rgb warRed(){return rgb(150,44,36);}
inline Rgb ember(){return rgb(236,110,50);}
// a megalith: a rough block, moss on its head
inline void stone(const Build &b,int u,int v,int w,int d,int h,int lean=0){
    menhir(b,u,v,w,d,h,b.vary(b.accent(),u,v,h,6),lean);
    const int g=gnd(b,u,v);
    for(int a=-w/2;a<w-w/2;++a)b.put(u+a,v,g+h,b.vary(moss(),u+a,v,h,8),Leaf);
}
// a trilithon: two uprights and a lintel across them (along u)
inline void trilithon(const Build &b,int u,int v,int gap,int h){
    stone(b,u-gap,v,2,2,h);stone(b,u+gap,v,2,2,h);
    const int g=std::max(gnd(b,u-gap,v),gnd(b,u+gap,v));
    box(b,u-gap-1,v,u+gap+1,v+1,g+h+1,g+h+2,b.accent(),Built,6);
    for(int a=-gap;a<=gap;a+=2)b.put(u+a,v,g+h+3,moss(),Leaf);
}
// a skull of bone, a block and a half across
inline void skull(const Build &b,int u,int v,int h){
    b.put(u,v,h,boneC());b.put(u,v,h+1,shade(boneC(),8));b.put(u,v+1,h,shade(boneC(),-30));
}
// a fire pit: a ring of stones round embers
inline void firePit(const Build &b,int u0,int v0){
    const int g=gnd(b,u0,v0);
    for(int k=0;k<8;++k){const float a=float(k)*.785f;b.put(u0+int(std::lround(std::cos(a)*1.6f)),v0+int(std::lround(std::sin(a)*1.6f)),g+1,b.vary(b.main(),k,0,0,6));}
    b.glow(u0,v0,g+1,ember());
}
// ---------------------------------------------------------------- L1 The Troll King's Court
const wchar_t *const courtTexts[]={L"Read the throne carving",L"Big king. Strong king. King who ate the last king. Bow low."};
inline void court(Build &b){
    recenter(b,12,b.r/3,4,1);
    const int g=b.g0;
    room(b,-14,-14,14,14,g,14);b.flatten(14,g,6);
    // a ring of trilithons round the court, a gap at the front to come in by
    for(int k=0;k<7;++k){
        const float a=float(k)*.8976f+.45f+1.57f;
        const int u=int(std::lround(std::cos(a)*12.f)),v=int(std::lround(std::sin(a)*12.f));
        if(v>9)continue;
        stone(b,u,v,3,2,8+int(k%2)*2);
        if(k%2==0){const int u2=int(std::lround(std::cos(a+.45f)*12.f)),v2=int(std::lround(std::sin(a+.45f)*12.f));
            stone(b,u2,v2,3,2,8);rod(b,float(u),float(v),float(gnd(b,u,v)+9),float(u2),float(v2),float(gnd(b,u2,v2)+9),1.f,b.accent(),Built,5);}
    }
    // the dais, two broad steps, and the bone throne on it
    footing(b,-5,-9,5,-3,g+1,b.main());footing(b,-4,-9,4,-5,g+2,shade(b.main(),6));
    box(b,-2,-8,2,-7,g+3,g+3,b.accent());
    box(b,-2,-9,2,-9,g+3,g+9,b.accent(),Built,5);
    for(int su:{-1,1})box(b,2*su,-8,2*su,-6,g+3,g+5,b.accent());
    for(int u=-2;u<=2;u+=2)skull(b,u,-9,g+10);
    for(int su:{-1,1}){rod(b,float(3*su),-9.f,float(g+9),float(5*su),-9.f,float(g+13),.6f,boneC(),Built,4);}
    for(int su:{-1,1})firePit(b,6*su,-4);
    b.read(0,-5,45,0,g+3);
    b.chest(3,-6,1,0,g+3);
    b.guard(0,4,0);
}
// ---------------------------------------------------------------- L2 The Megalith Quarry
inline void quarry(Build &b){
    recenter(b,12,b.r/3,6,2);
    const int g=b.g0;
    room(b,-16,-16,16,14,g,14);
    // a quarry worked down in three broad steps toward the back face, cut blocks lying where they were dressed
    for(int v=-16;v<=14;++v)for(int u=-16;u<=16;++u){
        const int step=v<-10?3:v<-4?2:v<2?1:0;
        b.level(u,v,g-step);
    }
    for(int u=-16;u<=16;++u)for(int h=g-3;h<=g+8;++h)b.put(u,-16,h,b.vary(b.accent(),u,-16,h,6),Rock);
    for(int u=-12;u<=12;u+=6)box(b,u,-15,u+2,-15,g-2,g+1+int(b.hash(u,1)%4u),shade(b.accent(),8),Rock,4);   // half-cut blocks still in the face
    for(int k=0;k<5;++k){const int u=-11+k*5,v=-8+int(b.hash(k,2)%5u);   // menhirs lying dressed on the benches
        box(b,u,v,u+1,v+5,gnd(b,u,v)+1,gnd(b,u,v)+2,b.vary(b.accent(),u,v,k,6),Built,6);}
    // the quarryman's shed: a lean-to of timber and hide, the hoard in it
    for(int su:{-1,1})for(int h=g+1;h<=g+5;++h)b.put(10+su*3,8,h,wood(),Wood);
    for(int u=6;u<=14;++u)for(int v=5;v<=9;++v)b.put(u,v,g+6-(9-v)/2,b.vary(hide(),u,v,0,6),Wood);
    b.chest(10,7,2);
    b.guard(0,-2,2);
}
// ---------------------------------------------------------------- L3 The Menhir Avenue (puzzle)
const wchar_t *const avenueTexts[]={L"Knock on the leaning stone",L"Knock on the leaning stone",L"Knock on the leaning stone",
    L"Read the tomb's carving",L"Small first, then bigger, then biggest. That is how the stones were brought, and how they wake."};
inline void avenue(Build &b){
    recenter(b,10,b.r/3,6,3);
    const int g=b.g0;
    room(b,-8,-18,8,16,g,13);
    // an avenue of paired standing stones running back to a dolmen tomb
    for(int v=14;v>=-6;v-=5)for(int su:{-1,1})stone(b,su*6,v,2,2,6+(v+6)/6);
    // the dolmen: three uprights and a capstone, its front stopped with a slab
    const int tv=-13;
    stone(b,-3,tv,2,3,6);stone(b,3,tv,2,3,6);stone(b,0,tv-3,4,2,6);
    for(int v=tv-3;v<=tv+2;++v)for(int u=-4;u<=4;++u)b.put(u,v,gnd(b,0,tv)+7,b.vary(b.accent(),u,v,7,6));
    for(int v=tv-3;v<=tv+2;v+=2)b.put(0,v,gnd(b,0,tv)+8,moss(),Leaf);
    for(int u=-1;u<=1;++u)for(int h=g+1;h<=g+6;++h)b.door(u,tv+2,h,shade(b.accent(),-6));
    b.chest(0,tv,2,Locked);
    // three leaning stones beside the avenue, three heights, in no order
    static const int hts[3]={7,3,5},slot[3]={2,0,1};
    for(int k=0;k<3;++k){const int u=k==1?-3:3,v=8-k*7;stone(b,u*2,v,2,1,hts[k],(u>0)?1:-1);b.part(u*2-(u>0?2:-2),v,slot[k],45,slot[k]);}
    b.read(0,tv+4,45,3);
}
// ---------------------------------------------------------------- L4 The Feast Pit
inline void feastPit(Build &b){
    recenter(b,12,b.r/3,6,4);
    const int g=b.g0;
    room(b,-15,-15,15,15,g,14);
    // a pit stepping down two to the feasting floor
    for(int v=-14;v<=14;++v)for(int u=-14;u<=14;++u){const int d=std::max(std::abs(u),std::abs(v));b.level(u,v,g-(d<10?2:d<12?1:0));}
    const int G=g-2;
    // the spit over the fire: two forked posts, the bar, a roast on it
    firePit(b,0,-4);
    for(int su:{-1,1})for(int h=G+1;h<=G+6;++h)b.put(su*4,-4,h,wood(),Wood);
    for(int u=-4;u<=4;++u)b.put(u,-4,G+6,shade(wood(),-10),Wood);
    b.blob(0.f,-4.f,float(G+5),2.5f,1.5f,1.3f,[&](int u,int v,int h,Rgb &c,unsigned char &){c=b.vary(rgb(140,70,46),u,v,h,8);return true;});
    // the long stone table and the bone heaps
    box(b,-7,3,7,4,G+1,G+2,b.main(),Built,5);
    for(int u=-6;u<=6;u+=3)box(b,u,6,u+1,6,G+1,G+1,b.accent());
    for(int k=0;k<4;++k){const int u=(k%2)?11:-11,v=(k/2)?9:-9;heap(b,u,v,2.5f,2,boneC(),shade(boneC(),-40),k);}
    b.chest(0,8,1,0,G+1);
    b.guard(0,0,0);
}
// ---------------------------------------------------------------- L5 The Boulder Bridge
inline void boulderBridge(Build &b){
    recenter(b,10,b.r/3,6,5);
    const int g=b.g0;
    room(b,-15,-14,15,14,g,14);
    // a gorge across the court, steps down into it at one end, a single great slab laid across it for a bridge
    for(int v=-3;v<=3;++v)for(int u=-15;u<=15;++u){const int depth=std::abs(v)==3?4:8;b.level(u,v,g-depth);}
    for(int s=0;s<7;++s)for(int v=-3;v<=3;++v)b.level(-15+s,v,g-1-s);
    for(int v=-5;v<=5;++v)for(int u=-3;u<=3;++u){const int h=g;b.put(u,v,h,b.vary(b.accent(),u,v,0,7));if(std::abs(u)==3 && (v&1))b.put(u,v,h+1,moss(),Leaf);}
    for(int su:{-1,1})stone(b,su*5,-7,3,2,7);
    heap(b,8,-9,3.f,4,b.main(),moss(),3);
    b.chest(-9,-10,1);
    b.guard(0,-10,0);
}
// ---------------------------------------------------------------- M1 The Dark Troll's Den
inline void darkDen(Build &b){
    const int g=b.middle(7);b.flatten(8,g,4);
    // a shelter of two upright slabs and a great capstone, bones round its mouth
    stone(b,-4,-2,2,6,6);stone(b,4,-2,2,6,6);
    for(int v=-6;v<=2;++v)for(int u=-5;u<=5;++u)b.put(u,v,g+7,b.vary(b.accent(),u,v,7,6));
    box(b,-3,-5,3,-5,g+1,g+6,b.main(),Built,6);
    for(int k=0;k<10;++k){const int u=int(b.hash(k,1)%9u)-4,v=1+int(b.hash(k,2)%5u);b.put(u,v,gnd(b,u,v)+1,boneC());}
    skull(b,0,-4,g+1);
    b.chest(2,-3,1);
    b.guard(0,4,1);
}
// ---------------------------------------------------------------- M2 The Orc Warband Camp
inline void orcCamp(Build &b){
    const int g=b.middle(8);b.flatten(9,g,4);
    // a palisade of sharpened stakes, a gate gap at the front, two hide tents, the war banner
    for(int k=0;k<40;++k){const float a=float(k)*.157f;const int u=int(std::lround(std::cos(a)*8.f)),v=int(std::lround(std::sin(a)*8.f));
        if(v>5 && std::abs(u)<=2)continue;const int G=gnd(b,u,v);for(int h=G+1;h<=G+4;++h)b.put(u,v,h,wood(),Wood);b.put(u,v,G+5,shade(wood(),20),Wood);}
    for(int su:{-1,1}){const int tu=su*4,tv=-3;
        for(int h=0;h<=3;++h)for(int s=-3+h;s<=3-h;++s)for(int dv=-2;dv<=2;dv+=4)b.put(tu+s,tv+dv,g+1+h,hide(),Built);
        for(int v=-2;v<=2;++v)b.put(tu,tv+v,g+4,shade(hide(),-14));}
    for(int h=g+1;h<=g+9;++h)b.put(0,-5,h,wood(),Wood);
    for(int u=1;u<=3;++u)for(int h=g+6;h<=g+8;++h)b.put(u,-5,h,warRed());
    b.put(2,-5,g+7,boneC());
    firePit(b,0,1);
    b.chest(-4,-3,1);
    b.guard(3,2,0);
}
// ---------------------------------------------------------------- M3 The Shaman's Totems
const wchar_t *const totemTexts[]={L"Read the bone tablet",L"Smoke from the green stone shows where the king will walk tomorrow."};
inline void totems(Build &b){
    const int g=b.middle(6);b.flatten(7,g,4);
    for(int k=0;k<6;++k){const float a=float(k)*1.047f;const int u=int(std::lround(std::cos(a)*5.f)),v=int(std::lround(std::sin(a)*5.f));
        const int G=gnd(b,u,v);for(int h=G+1;h<=G+4+int(k%2);++h)b.put(u,v,h,wood(),Wood);skull(b,u,v,G+5+int(k%2));}
    box(b,-1,-1,1,1,g+1,g+1,b.dark(),Built,3);b.put(0,0,g+2,b.dark());
    b.glow(0,0,g+3,b.shine());
    b.read(0,2,45,0);
}
// ---------------------------------------------------------------- M4 The Giant's Seat
inline void giantSeat(Build &b){
    const int g=b.middle(6);b.flatten(7,g,4);
    // an enormous stone chair looking at a carving of the first king on a standing slab
    footing(b,-3,-4,3,0,g+4,b.accent());
    box(b,-3,-5,3,-5,g+1,g+12,b.accent(),Built,6);
    for(int su:{-1,1})box(b,3*su,-4,3*su,0,g+5,g+7,shade(b.accent(),-8));
    for(int u=-3;u<=3;u+=2)b.put(u,-5,g+13,moss(),Leaf);
    box(b,-3,6,3,6,g+1,g+9,b.main(),Built,5);
    for(int h=g+3;h<=g+8;++h)b.put(0,5,h,shade(b.main(),-24));
    for(int u=-2;u<=2;++u)b.put(u,5,g+7,shade(b.main(),-24));
    b.put(-1,5,g+8,b.shine(),Glow);b.put(1,5,g+8,b.shine(),Glow);
}
// ---------------------------------------------------------------- M5 The Thrall Pens (lever)
const wchar_t *const pensTexts[]={L"Pull the pen lever"};
inline void thrallPens(Build &b){
    const int g=b.middle(7);b.flatten(8,g,4);
    // three stone-walled pens with wooden bars, the lever on a post that drops their bars
    for(int k=-1;k<=1;++k){
        const int u0=k*5;
        walls(b,u0-2,-4,u0+2,0,g+1,g+3,b.main(),Built,5);
        for(int u=u0-1;u<=u0+1;++u)for(int h=g+1;h<=g+3;++h)b.door(u,0,h,wood());
        b.put(u0,-2,g+1,rgb(150,140,90),Leaf);
    }
    b.chest(5,-2,1,Locked);
    for(int h=g+1;h<=g+3;++h)b.put(-8,3,h,wood(),Wood);
    b.part(-8,4,0,9,0);
    skeleton(b,0,-2,1,boneC());
}
// ---------------------------------------------------------------- M6 The Toll Dolmen
inline void tollDolmen(Build &b){
    const int g=b.middle(6);b.flatten(7,g,4);
    stone(b,-3,0,2,2,5);stone(b,3,0,2,2,5);stone(b,0,-3,3,2,5);
    for(int v=-4;v<=2;++v)for(int u=-4;u<=4;++u)b.put(u,v,g+6,b.vary(b.accent(),u,v,6,6));
    // the tribute piled under it: coins, a goblet, small skulls
    heap(b,0,-1,1.6f,1,rgb(190,150,70),rgb(220,190,90),5);
    b.chest(0,0,1);
    b.guard(6,4,0);
}
// ---------------------------------------------------------------- M7 The Hound Kennels
inline void kennels(Build &b){
    const int g=b.middle(7);b.flatten(8,g,4);
    for(int k=-1;k<=1;++k){const int u0=k*5;
        walls(b,u0-2,-3,u0+2,1,g+1,g+3,b.accent(),Built,5);
        box(b,u0-2,-3,u0+2,1,g+4,g+4,shade(b.accent(),-8),Built,4);
        for(int h=g+1;h<=g+2;++h)b.put(u0,1,h,{},Air);
        b.put(u0,-1,g+1,rgb(150,140,90),Leaf);}
    for(int k=0;k<8;++k){const int u=int(b.hash(k,1)%13u)-6,v=3+int(b.hash(k,2)%3u);b.put(u,v,gnd(b,u,v)+1,boneC());}
    b.guard(0,4,0);
}
// ---------------------------------------------------------------- small finds
inline void idol(Build &b){
    const int g=b.middle(2);b.flatten(2,g,2);
    footing(b,-1,-1,1,1,g+3,b.accent());box(b,-1,-1,1,1,g+4,g+5,shade(b.accent(),-6));
    b.glow(-1,1,g+5,b.shine());b.glow(1,1,g+5,b.shine());b.put(0,1,g+4,moss(),Leaf);
}
inline void clubRack(Build &b){
    const int g=b.middle(3);b.flatten(3,g,2);
    for(int su:{-1,1})for(int h=g+1;h<=g+5;++h)b.put(su*3,-1,h,wood(),Wood);
    for(int u=-3;u<=3;++u)b.put(u,-1,g+5,wood(),Wood);
    for(int k=-2;k<=2;k+=2){rod(b,float(k),0.f,float(g+1),float(k),-1.f,float(g+5),.4f,b.main(),Built,4);b.put(k,0,g+1,b.main());b.put(k,0,g+2,b.main());}
}
inline void skullCairn(Build &b){
    const int g=b.middle(2);b.flatten(2,g,2);
    for(int k=0;k<9;++k){const int u=(k%3)-1,v=(k/3)-1;skull(b,u,v,g+1);}
    for(int k=0;k<4;++k)skull(b,(k%2)?0:-1,(k/2)?0:-1,g+3);
    skull(b,0,0,g+5);
}
inline void handprints(Build &b){
    const int g=b.middle(3);b.flatten(3,g,2);
    b.blob(0.f,0.f,float(g+1),3.f,2.f,3.f,[&](int u,int v,int h,Rgb &c,unsigned char &){if(h<=g)return false;c=b.vary(b.accent(),u,v,h,6);return true;});
    for(int k=0;k<3;++k){const int u=-2+k*2,h=g+2+k%2;b.put(u,2,h,rgb(120,170,70));b.put(u,2,h+1,rgb(120,170,70));b.put(u+1,2,h+1,rgb(120,170,70));}
}
inline void cookpot(Build &b){
    const int g=b.middle(2);b.flatten(3,g,2);
    firePit(b,0,0);
    for(int k=0;k<3;++k){const float a=float(k)*2.094f;b.put(int(std::lround(std::cos(a)*2.f)),int(std::lround(std::sin(a)*2.f)),g+1,b.main());}
    b.blob(0.f,0.f,float(g+3),1.6f,1.6f,1.2f,[&](int,int,int h,Rgb &c,unsigned char &t){if(h>=g+4){c=rgb(110,90,50);t=Built;return true;}c=rgb(34,32,30);return true;});
    skull(b,2,1,g+1);
}
inline void toppled(Build &b){
    const int g=b.middle(4);b.flatten(4,g,2);
    // a standing stone fallen on its side, the hollow it stood in still open at its foot
    for(int u=-4;u<=3;++u)for(int v=-1;v<=0;++v)for(int h=g+1;h<=g+2;++h)b.put(u,v,h,b.vary(b.accent(),u,v,h,6));
    for(int u=-4;u<=3;u+=2)b.put(u,-1,g+3,moss(),Leaf);
    for(int v=2;v<=3;++v)for(int u=3;u<=4;++u)b.level(u,v,g-1);
    b.chest(4,3,0,0,g);
}
inline void lookout(Build &b){
    const int g=b.middle(3);b.flatten(4,g,2);
    const int H=std::min(9,lowRoof(b,3)-g-4);
    footing(b,-1,-1,1,1,g+H,b.accent());
    // notches cut up its side: footholds, one a block
    for(int k=1;k<=H;++k){static const signed char ring[8][2]={{2,1},{2,0},{2,-1},{1,-2},{0,-2},{-1,-2},{-2,-1},{-2,0}};
        const int u=ring[(k-1)%8][0],v=ring[(k-1)%8][1];footing(b,u,v,u,v,g+k-1,shade(b.accent(),-10));}
    b.chest(0,0,1,0,g+H+1);
}
inline void mossRing(Build &b){
    const int g=b.middle(3);b.flatten(3,g,2);
    for(int k=0;k<7;++k){const float a=float(k)*.8976f;const int u=int(std::lround(std::cos(a)*2.5f)),v=int(std::lround(std::sin(a)*2.5f));
        b.put(u,v,gnd(b,u,v)+1,b.vary(b.accent(),u,v,k,6));b.put(u,v,gnd(b,u,v)+2,moss(),Leaf);}
    b.put(0,0,g+1,moss(),Leaf);
}
constexpr Def set[]={
    {"troll.court",L"The Troll King's Court","The troll king's court, built of stones no one else could lift.",
     Large,FitRegion,34,16,10,0,&court,{},courtTexts},
    {"troll.quarry",L"The Megalith Quarry","Where the kingdom's stones are cut, and the quarryman is one of them.",
     Large,FitRegion,34,14,8,2,&quarry,{},nullptr},
    {"troll.avenue",L"The Menhir Avenue","An avenue of standing stones leads to a sealed tomb.",
     Large,FitRegion,34,14,9,0,&avenue,{PuzzleOrder,3,"012",0,L"The stones settle back, sullen. That was not the order they were brought.",L"The slab across the tomb's mouth grinds aside."},avenueTexts},
    {"troll.feast",L"The Feast Pit","The trolls' feasting pit, its spit big enough for an ox.",
     Large,FitRegion,34,14,9,1,&feastPit,{},nullptr},
    {"troll.bridge",L"The Boulder Bridge","A single slab of rock was dropped across the gorge for a bridge.",
     Large,FitRegion,34,14,8,0,&boulderBridge,{},nullptr},
    {"troll.darkden",L"The Dark Troll's Den","A dark troll's den under a great capstone, bones round its mouth.",
     Medium,FitFloor,8,10,8,1,&darkDen,{},nullptr},
    {"troll.orccamp",L"The Warband Camp","An orc warband has camped in the troll king's shadow.",
     Medium,FitFloor,9,11,8,0,&orcCamp,{},nullptr},
    {"troll.totems",L"The Shaman's Totems","Totems of bone and skull stand round a smoking green stone.",
     Medium,FitFloor,7,8,8,0,&totems,{},totemTexts},
    {"troll.seat",L"The Giant's Seat","An enormous stone seat faces the carving of the first king.",
     Medium,FitFloor,8,15,7,0,&giantSeat,{},nullptr},
    {"troll.pens",L"The Thrall Pens","Stone pens for goblin thralls, their bars dropped by a lever.",
     Medium,FitFloor,9,6,8,0,&thrallPens,{PuzzleAll,1,nullptr,0,nullptr,L"The lever drops, and every pen's bars swing down together."},pensTexts},
    {"troll.toll",L"The Toll Dolmen","Tribute is left under this stone, and the trolls notice who takes it.",
     Medium,FitFloor,7,9,7,0,&tollDolmen,{},nullptr},
    {"troll.kennels",L"The Hound Kennels","Stone kennels where the troll hounds sleep on their bones.",
     Medium,FitFloor,8,7,7,0,&kennels,{},nullptr},
    {"troll.idol",L"The Crude Idol","A squat troll god, roughly made, with moss for a mouth.",
     Small,FitFloor,2,8,8,0,&idol,{},nullptr},
    {"troll.clubs",L"The Club Rack","Troll clubs lean on a rack, each heavier than a cart.",
     Small,FitFloor,3,8,8,0,&clubRack,{},nullptr},
    {"troll.skulls",L"The Skull Cairn","A cairn of skulls stacked with care.",
     Small,FitFloor,2,8,8,0,&skullCairn,{},nullptr},
    {"troll.hands",L"The Handprint Rock","Huge green handprints are painted on a boulder.",
     Small,FitFloor,4,7,7,0,&handprints,{},nullptr},
    {"troll.cookpot",L"The Troll Cookpot","A troll cookpot sits on three stones over old embers.",
     Small,FitFloor,3,7,7,0,&cookpot,{},nullptr},
    {"troll.toppled",L"The Toppled Menhir","A standing stone that didn't, and the hollow where it stood.",
     Small,FitFloor,5,6,7,0,&toppled,{},nullptr},
    {"troll.lookout",L"The Lookout Stone","A tall stone notched for climbing, with something left on top.",
     Small,FitFloor,4,14,7,0,&lookout,{},nullptr},
    {"troll.mossring",L"The Moss Garden","A little ring of mossy stones, tended by someone very large.",
     Small,FitFloor,3,6,7,0,&mossRing,{},nullptr},
};
}   // namespace troll
