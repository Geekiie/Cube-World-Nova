// 2.2.224 points of interest, CONTENT C: Crystal Cathedral (look 76). A cathedral of living crystal: nave, aisles,
// choir, apse. Deep violet stone, lilac crystal, pale paving, the lilac light; templars, a choir, rune giants.
namespace cathedral {
using namespace ckit;
inline Rgb crystal(const Build &b){return mix(b.accent(),b.shine(),7);}
inline Rgb paleStone(){return rgb(176,170,196);}
inline Rgb gold(){return rgb(212,178,98);}
inline Rgb pane(int k){static const unsigned char c[5][3]={{190,120,240},{120,170,250},{240,150,200},{160,230,240},{250,220,150}};return rgb(c[((k%5)+5)%5]);}
// a crystal pillar: a cluster of three blades rising together, lit at the top
inline void crystalPillar(const Build &b,int u,int v,int h1,int salt){
    const int g=gnd(b,u,v);
    b.pillar(u,v,g+1,h1,1.2f,crystal(b),Built,6);
    for(int k=0;k<3;++k){const float a=float(k)*2.094f+float(salt);const int du=int(std::lround(std::cos(a)*1.6f)),dv=int(std::lround(std::sin(a)*1.6f));
        for(int h=g+1;h<=g+(h1-g)*2/3-k;++h)b.put(u+du,v+dv,h,b.vary(b.accent(),u+du,v+dv,h,6));}
    b.glow(u,v,h1+1,b.shine());
}
// a pew of pale stone along u
inline void pew(const Build &b,int u0,int u1,int v){
    for(int u=u0;u<=u1;++u){const int g=gnd(b,u,v);b.put(u,v,g+1,paleStone());b.put(u,v-1,g+1,shade(paleStone(),-10));b.put(u,v-1,g+2,shade(paleStone(),-10));}
}
// a crystal bell hung in a frame along u at h, radius rad
inline void bell(const Build &b,int u,int v,int h,int rad){
    for(int k=0;k<=rad+1;++k){const int w=std::min(k,rad);for(int a=-w;a<=w;++a)for(int c=-w;c<=w;++c)if(a*a+c*c<=w*w && (a*a+c*c>=(w-1)*(w-1) || k==rad+1))b.put(u+a,v+c,h-k,crystal(b));}
    b.glow(u,v,h-rad-1,b.shine());
}
// ---------------------------------------------------------------- L1 The Rose Window
inline void roseWindow(Build &b){
    const int room0=recenter(b,10,b.r/2,4,1);
    const int g=b.g0;
    room(b,-12,-12,12,10,g,std::max(16,room0));
    // the apse: a curved wall of violet stone at the back, the great round window of coloured crystal set in it
    const int R=std::min(9,(lowRoof(b,6,0,-9)-g-4)/2);
    // (the curve's middle is left out: the window's own flat wall stands there)
    for(int k=0;k<40;++k){const float a=3.1416f+float(k)*.0785f;const int u=int(std::lround(std::cos(a)*11.f)),v=int(std::lround(std::sin(a)*7.f))-3;
        if(std::abs(u)<=R+1)continue;
        for(int h=g+1;h<=g+2*R+4;++h)b.put(u,v,h,b.vary(b.main(),u,v,h,4));}
    const int wc=g+R+3;
    for(int u=-R-1;u<=R+1;++u)for(int h=g+1;h<=g+2*R+4;++h){
        const float d=std::sqrt(float(u*u+(h-wc)*(h-wc)));
        if(d>float(R)+.4f){b.put(u,-10,h,b.vary(b.main(),u,-10,h,4));continue;}
        const float a=std::atan2(float(h-wc),float(u));
        const bool lead=d>float(R)-1.f || std::fabs(std::sin(a*4.f))<.16f || std::fabs(d-float(R)*.5f)<.5f;
        const int petal=int((a+3.1416f)/.7854f)+int(d>float(R)*.5f)*3;
        b.put(u,-10,h,lead?b.vary(b.main(),u,-10,h,4):pane(petal),lead?Built:Glow);
    }
    // the altar and its rail before the window
    box(b,-3,-7,3,-6,g+1,g+2,paleStone(),Built,3);b.put(0,-7,g+3,gold());b.glow(0,-7,g+4,b.shine());
    for(int u=-6;u<=6;++u)if(std::abs(u)>1)b.put(u,-3,g+1,shade(paleStone(),-12));
    for(int v=0;v<=8;v+=3)pew(b,-7,-2,v),pew(b,2,7,v);
    b.chest(4,-6,1);
}
// ---------------------------------------------------------------- L2 The Choir
inline void choir(Build &b){
    recenter(b,10,b.r/2,4,2);
    const int g=b.g0;
    room(b,-12,-14,12,12,g,16);
    for(int v=-14;v<=12;++v)for(int u=-12;u<=12;++u)b.up(u,v,0,((u+v+64)%2)?paleStone():shade(paleStone(),-20));
    // two banks of crystal stalls facing across the choir, a lectern in the middle, pillars behind them
    for(int su:{-1,1}){
        for(int v=-9;v<=7;++v){const int u=su*8;b.put(u,v,g+1,crystal(b));b.put(u+su,v,g+1,crystal(b));b.put(u+su,v,g+2,crystal(b));b.put(u+su,v,g+3,(v%3==0)?b.shine():crystal(b),(v%3==0)?Glow:Built);}
        for(int v=-9;v<=7;v+=8)crystalPillar(b,su*11,v,g+12,v);
    }
    b.put(0,4,g+1,gold());b.put(0,4,g+2,gold());box(b,-1,4,1,4,g+3,g+3,gold());
    b.chest(0,-11,2);
    b.guard(0,-3,2);
}
// ---------------------------------------------------------------- L3 The Bell Tower (puzzle)
const wchar_t *const bellsTexts[]={L"Ring the great bell",L"Ring the small bell",L"Ring the middle bell",
    L"Read the hymn on the lectern",L"Great, then small, then the one between: so the hymn begins."};
inline void bellTower(Build &b){
    const int room0=recenter(b,10,b.r/2,4,3);
    const int g=b.g0;
    room(b,-12,-12,12,10,g,std::max(16,room0));
    // a frame of crystal beams with three bells of three sizes hung from it, the reliquary at the back
    const int top=std::min(g+14,lowRoof(b,8)-2);
    for(int su:{-1,1})b.pillar(su*9,0,g+1,top,1.f,crystal(b));
    for(int u=-9;u<=9;++u)b.put(u,0,top,crystal(b));
    // the bells by name: 0 the great, 1 the small, 2 the middle; laid out middle, great, small from the left
    static const int at[3]={-5,0,5},size[3]={3,1,2};
    static const int which[3]={2,0,1};
    for(int k=0;k<3;++k){const int s=size[which[k]];
        for(int h=top-1;h>=top-2;--h)b.put(at[k],0,h,shade(crystal(b),-20));
        bell(b,at[k],0,top-3,s+1);
        b.part(at[k],3,which[k],46,which[k]);}
    // the reliquary: a little crystal house, sealed
    walls(b,-3,-11,3,-7,g+1,g+5,b.main(),Built,4);
    box(b,-4,-12,4,-6,g+6,g+6,crystal(b),Built,4);
    for(int u=-1;u<=1;++u)for(int h=g+1;h<=g+4;++h)b.door(u,-7,h,crystal(b));
    b.chest(0,-9,2,Locked);
    box(b,6,5,6,5,g+1,g+2,gold());
    b.read(6,6,45,3);
}
// ---------------------------------------------------------------- L4 The Rune Giant's Crypt
inline void crypt(Build &b){
    recenter(b,10,b.r/2,4,4);
    const int g=b.g0;
    room(b,-13,-13,13,13,g,14);
    // a crypt sunk under the floor: a stair down at the front, crystal tombs in rows, rune glyphs lit in the paving
    for(int v=-11;v<=8;++v)for(int u=-10;u<=10;++u)b.level(u,v,g-4);
    for(int s=0;s<4;++s)for(int u=-2;u<=2;++u)b.level(u,9+s,g-3+s);
    for(int v=-11;v<=8;++v)for(int u=-10;u<=10;++u)b.put(u,v,g-4,((u+v+64)%3)?shade(paleStone(),-30):b.main());
    for(int row=-1;row<=1;row+=2)for(int k=-1;k<=1;++k){const int u=row*6,v=-6+k*6;
        box(b,u-1,v-2,u+1,v+2,g-3,g-2,crystal(b),Built,5);b.glow(u,v,g-1,b.shine());}
    static const signed char glyphs[][2]={{0,-8},{-2,-6},{2,-6},{0,-4},{-1,0},{1,0},{0,2},{-2,4},{2,4},{0,6}};
    for(const auto &q:glyphs)b.glow(q[0],q[1],g-4,b.shine());
    b.chest(0,-10,2,0,g-3);
    b.guard(0,0,1);
}
// ---------------------------------------------------------------- L5 The Nave of Pillars
inline void nave(Build &b){
    const int room0=recenter(b,8,b.r/2,4,5);
    const int g=b.g0;
    room(b,-10,-18,10,16,g,std::max(18,room0));
    // two rows of crystal pillars down a long nave, ribs of crystal arching across between them, pews in the aisle
    const int top=std::min(g+16,lowRoof(b,8)-2);
    for(int v=-15;v<=13;v+=7){
        for(int su:{-1,1})crystalPillar(b,su*7,v,top-4,v+su);
        for(int u=-7;u<=7;++u){const int h=top-4+int(std::lround(std::sqrt(std::max(0.f,49.f-float(u*u)))*.55f));b.put(u,v,h,crystal(b));}
    }
    for(int v=-12;v<=12;v+=3)if(v%7!=0)pew(b,-5,-2,v),pew(b,2,5,v);
    for(int v=-18;v<=16;++v)b.up(0,v,0,shade(b.accent(),-30));
    b.chest(0,-17,1);
}
// ---------------------------------------------------------------- M1 The Prism Altar
inline void prismAltar(Build &b){
    const int g=b.middle(6);b.flatten(7,g,4);
    box(b,-2,-4,2,-3,g+1,g+2,paleStone(),Built,3);
    spire(b,0,-3,g+3,4,1.2f,crystal(b),b.shine(),Built,Glow);
    // its light breaks into colour across the floor in a fan of bands
    for(int k=0;k<5;++k){const float a=-.6f+float(k)*.3f+1.5708f;
        for(int s=2;s<=7;++s){const int u=int(std::lround(std::cos(a)*float(s))),v=-2+int(std::lround(std::sin(a)*float(s)));b.glow(u,v,gnd(b,u,v),pane(k));}}
}
// ---------------------------------------------------------------- M2 The Reliquary
const wchar_t *const reliquaryTexts[]={L"Read the reliquary plate",L"The finger bone of the first singer, who taught the crystal to hum."};
inline void reliquary(Build &b){
    const int g=b.middle(5);b.flatten(6,g,4);
    footing(b,-2,-2,2,2,g+1,paleStone());
    // a casket of crystal in a gold frame: gold at its corners and rims, each face a pane lit from the relic within
    for(int u=-2;u<=2;++u)for(int v=-2;v<=2;++v)for(int h=g+2;h<=g+4;++h){
        if(std::abs(u)<2 && std::abs(v)<2)continue;
        const bool edge=(std::abs(u)==2 && std::abs(v)==2) || h==g+2;
        const bool lit=(u==0 || v==0) && h==g+3;
        b.put(u,v,h,edge?gold():lit?b.shine():b.vary(crystal(b),u,v,h,6),lit?Glow:Built);}
    for(int u=-2;u<=2;++u)for(int v=-2;v<=2;++v)b.put(u,v,g+5,(std::abs(u)==2 || std::abs(v)==2)?gold():crystal(b));
    box(b,-1,-1,1,1,g+6,g+6,shade(gold(),-12));b.put(0,0,g+7,gold());b.glow(0,0,g+8,b.shine());
    b.put(0,0,g+2,gold());b.put(0,0,g+3,rgb(226,216,196));
    b.read(0,3,45,0);
    b.chest(4,-1,1);
}
// ---------------------------------------------------------------- M3 The Templars' Barracks
inline void barracks(Build &b){
    const int g=b.middle(7);b.flatten(8,g,4);
    walls(b,-6,-5,6,3,g+1,g+5,b.main(),Built,4);
    for(int h=g+1;h<=g+3;++h)for(int u=-1;u<=1;++u)b.put(u,3,h,{},Air);
    for(int k=0;k<4;++k){const int u=-5+k*3;box(b,u,-4,u+1,-4,g+1,g+1,paleStone());b.put(u,-4,g+2,pane(1));}
    // armour stands: a post with a breastplate and a crystal helm
    for(int k=0;k<3;++k){const int u=-4+k*4,v=1;b.put(u,v,g+1,rgb(110,90,70),Wood);b.put(u,v,g+2,rgb(150,150,170));b.put(u,v,g+3,rgb(170,170,190));b.put(u,v,g+4,crystal(b));}
    b.glow(5,-4,g+4,b.shine());
    b.chest(4,-3,1);
    b.guard(0,6,0);
}
// ---------------------------------------------------------------- M4 The Font
inline void font(Build &b){
    const int g=b.middle(5);b.flatten(6,g,4);
    for(int v=-3;v<=3;++v)for(int u=-3;u<=3;++u){const int d=std::max(std::abs(u),std::abs(v))+(std::abs(u)+std::abs(v))/3;if(d<=3)b.put(u,v,g+1,paleStone());if(d==3)b.put(u,v,g+2,paleStone());}
    for(int v=-2;v<=2;++v)for(int u=-2;u<=2;++u)if(std::max(std::abs(u),std::abs(v))+(std::abs(u)+std::abs(v))/3<=2)b.put(u,v,g+2,(u==0 && v==0)?b.shine():rgb(150,200,240),(u==0 && v==0)?Glow:Water);
    for(int su:{-1,1})crystalPillar(b,su*5,0,g+6,su);
}
// ---------------------------------------------------------------- M5 The Crystal Organ
inline void organ(Build &b){
    const int g=b.middle(4);b.flatten(5,g,3);
    const int w=std::max(b.wall,-5);
    for(int v=w;v<=-1;++v)for(int u=-5;u<=5;++u)b.dig(u,v,g,g+14);
    // pipes of crystal against the wall, tallest in the middle, the console before them
    for(int u=-5;u<=5;++u){const int H=std::max(g+3,std::min(g+4+(6-std::abs(u))*2,b.roof(u,w)-2));
        for(int h=g+1;h<=H;++h)b.put(u,w,h,(u%2)?crystal(b):b.accent());b.glow(u,w,H+1,b.shine());}
    box(b,-2,w+2,2,w+2,g+1,g+2,b.main(),Built,3);for(int u=-2;u<=2;++u)b.put(u,w+2,g+3,(u&1)?rgb(30,26,40):paleStone());
    b.scenery(0,w+3,46);
}
// ---------------------------------------------------------------- M6 The Cloister Garth
inline void cloister(Build &b){
    const int g=b.middle(8);b.flatten(8,g,4);
    // an arcade on four sides round a square garden of crystal shrubs
    for(int k=-6;k<=6;k+=3)for(int s:{-6,6}){
        b.pillar(k,s,g+1,g+5,.5f,paleStone());b.pillar(s,k,g+1,g+5,.5f,paleStone());}
    for(int k=-6;k<=6;++k)for(int s:{-6,6}){b.put(k,s,g+6,b.main());b.put(s,k,g+6,b.main());}
    for(int v=-4;v<=4;++v)for(int u=-4;u<=4;++u)b.put(u,v,g,shade(b.second(),8));
    for(int k=0;k<5;++k){const int u=(k%3-1)*3,v=(k/3)*4-2;crystals(b,u,v,3,3+int(k%2),crystal(b),b.shine(),k);}
}
// ---------------------------------------------------------------- M7 The Ossuary Chapel
inline void ossuary(Build &b){
    const int g=b.middle(4);b.flatten(5,g,3);
    const int w=std::max(b.wall,-5);
    for(int v=w;v<=-1;++v)for(int u=-5;u<=5;++u)b.dig(u,v,g,g+10);
    // shelves of skulls in the wall behind panes of crystal
    for(int u=-5;u<=5;++u)for(int h=g+1;h<=g+8;++h){
        const bool shelf=(h-g)%3==0;
        b.put(u,w-1,h,shelf?b.main():rgb(214,204,180));
        if(!shelf)b.put(u,w,h,(u+h)%2?crystal(b):shade(crystal(b),12));
    }
    b.glow(0,w+1,g+8,b.shine());
    b.chest(3,w+1,1);
}
// ---------------------------------------------------------------- small finds
inline void votives(Build &b){
    const int g=b.middle(2);b.flatten(3,g,2);
    box(b,-2,0,2,0,g+1,g+1,paleStone());
    for(int u=-2;u<=2;++u){b.put(u,0,g+2,rgb(236,230,214));b.glow(u,0,g+3,b.shine());}
}
inline void geode(Build &b){
    const int g=b.middle(3);b.flatten(3,g,2);
    b.blob(0.f,0.f,float(g+1),2.5f,2.5f,2.f,[&](int u,int v,int h,Rgb &c,unsigned char &t){
        if(h<=g)return false;const float d=std::sqrt(float(u*u+v*v)+float((h-g-1)*(h-g-1)));
        if(v>0 && d<2.2f)return false;if(d<1.6f){c=b.shine();t=Glow;return true;}c=d<2.f?crystal(b):b.vary(b.main(),u,v,h,6);return true;});
}
const wchar_t *const lecternTexts[]={L"Read the open book",L"Sing to the stone and the stone will grow. Sing badly, and it grows anyway, but crooked."};
inline void lectern(Build &b){
    const int g=b.middle(2);b.flatten(2,g,2);
    b.put(0,0,g+1,crystal(b));b.put(0,0,g+2,crystal(b));box(b,-1,0,1,0,g+3,g+3,b.accent());
    b.read(0,1,46,0);
}
inline void chandelier(Build &b){
    const int g=b.middle(4);b.flatten(4,g,2);
    ring(b,0,0,g+1,2.f,3.f,gold(),Built,2);
    for(int k=0;k<8;++k){const float a=float(k)*.785f;const int u=int(std::lround(std::cos(a)*2.5f)),v=int(std::lround(std::sin(a)*2.5f));
        if(k%3==0)b.glow(u,v,g+2,b.shine());else spire(b,u,v,g+2,2,.5f,crystal(b),crystal(b),Built,Built,std::cos(a)*.4f,std::sin(a)*.4f);}
    for(int k=0;k<5;++k){const int u=int(b.hash(k,1)%9u)-4,v=int(b.hash(k,2)%9u)-4;if(u*u+v*v>4)b.put(u,v,gnd(b,u,v)+1,crystal(b));}
}
inline void saint(Build &b){
    const int g=b.middle(3);b.flatten(3,g,2);
    footing(b,-1,-1,1,1,g+1,paleStone());
    box(b,0,0,0,0,g+2,g+5,paleStone());b.put(-1,0,g+4,paleStone());b.put(1,0,g+4,paleStone());b.put(0,0,g+6,shade(paleStone(),10));
    for(int a=0;a<12;++a){const float t=float(a)*.5236f;b.put(int(std::lround(std::cos(t)*1.6f)),-1,g+6+int(std::lround(std::sin(t)*1.6f)),crystal(b),(a%3)?Built:Glow);}
}
inline void stoup(Build &b){
    const int g=b.middle(2);b.flatten(2,g,2);
    b.put(0,0,g+1,paleStone());b.put(0,0,g+2,paleStone());
    for(int a=-1;a<=1;++a)for(int c=-1;c<=1;++c)b.put(a,c,g+3,(a==0 && c==0)?b.shine():paleStone(),(a==0 && c==0)?Glow:Built);
}
inline void tuningFork(Build &b){
    const int g=b.middle(2);b.flatten(2,g,2);
    b.put(0,0,g+1,b.main());b.put(0,0,g+2,crystal(b));
    for(int su:{-1,1})for(int h=g+3;h<=g+7;++h)b.put(su,0,h,crystal(b));
    b.put(0,0,g+3,crystal(b));b.glow(-1,0,g+8,b.shine());b.glow(1,0,g+8,b.shine());
    b.scenery(0,1,45);
}
inline void bellRope(Build &b){
    const int g=b.middle(2);b.flatten(2,g,2);
    const int r=b.roof(0,0);if(r<=-999)return;
    for(int h=g+3;h<r;++h)b.put(0,0,h,rgb(150,110,170));
    b.put(0,0,g+2,gold());b.put(1,0,g+2,gold());b.put(-1,0,g+2,gold());
    b.glow(0,0,r-1,b.shine());
}
constexpr Def set[]={
    {"cathedral.rose",L"The Rose Window","A round window of living crystal fills the apse with coloured light.",
     Large,FitRegion,34,20,10,0,&roseWindow,{},nullptr},
    {"cathedral.choir",L"The Crystal Choir","Choir stalls of crystal face a singer that is crystal too.",
     Large,FitRegion,34,14,8,2,&choir,{},nullptr},
    {"cathedral.bells",L"The Bell Frame","Three crystal bells hang in a frame, a hymn carved on the lectern beside them.",
     Large,FitRegion,34,16,9,0,&bellTower,{PuzzleOrder,3,"012",0,L"The bells clash and fall silent. The hymn begins another way.",L"The hymn rings out, and the reliquary's crystal door melts away."},bellsTexts},
    {"cathedral.crypt",L"The Rune Giant's Crypt","A crypt sunk under the floor, its glyphs lit, a giant keeping it.",
     Large,FitRegion,34,12,8,1,&crypt,{},nullptr},
    {"cathedral.nave",L"The Nave of Pillars","A long nave of crystal pillars, ribs of crystal arching between them.",
     Large,FitRegion,34,18,10,0,&nave,{},nullptr},
    {"cathedral.prism",L"The Prism Altar","An altar breaks its light into bands of colour across the floor.",
     Medium,FitFloor,8,9,8,0,&prismAltar,{},nullptr},
    {"cathedral.reliquary",L"The Reliquary","A sealed crystal case keeps a relic of the first singer.",
     Medium,FitFloor,6,9,8,0,&reliquary,{},reliquaryTexts},
    {"cathedral.barracks",L"The Templars' Barracks","The templars' cots and armour stands, their helms of crystal.",
     Medium,FitFloor,8,8,8,1,&barracks,{},nullptr},
    {"cathedral.font",L"The Glowing Font","A font of glowing water between two crystal pillars.",
     Medium,FitFloor,6,9,8,0,&font,{},nullptr},
    {"cathedral.organ",L"The Crystal Organ","Organ pipes of crystal stand against the wall.",
     Medium,FitWall,5,8,7,0,&organ,{},nullptr},
    {"cathedral.cloister",L"The Cloister Garth","A square garden of crystal shrubs inside a little arcade.",
     Medium,FitFloor,8,8,7,0,&cloister,{},nullptr},
    {"cathedral.ossuary",L"The Ossuary Chapel","A side chapel of skulls kept behind panes of crystal.",
     Medium,FitWall,6,11,7,1,&ossuary,{},nullptr},
    {"cathedral.votives",L"The Votive Candles","Candles burn with a lilac flame on a stone rack.",
     Small,FitFloor,3,5,8,0,&votives,{},nullptr},
    {"cathedral.geode",L"The Singing Geode","A geode split open, humming quietly to itself.",
     Small,FitFloor,3,6,8,0,&geode,{},nullptr},
    {"cathedral.lectern",L"The Crystal Lectern","A lectern holds a book still open at its page.",
     Small,FitFloor,2,5,8,0,&lectern,{},lecternTexts},
    {"cathedral.chandelier",L"The Fallen Chandelier","A crystal chandelier lies where it fell.",
     Small,FitFloor,4,5,7,0,&chandelier,{},nullptr},
    {"cathedral.saint",L"The Haloed Saint","A stone saint wears a halo of crystal.",
     Small,FitFloor,3,9,7,0,&saint,{},nullptr},
    {"cathedral.stoup",L"The Stoup","A stoup of glowing water stands on a stone stem.",
     Small,FitFloor,2,5,7,0,&stoup,{},nullptr},
    {"cathedral.fork",L"The Tuning Stone","A crystal fork stands in the floor, waiting to be struck.",
     Small,FitFloor,2,10,7,0,&tuningFork,{},nullptr},
    {"cathedral.rope",L"The Bell Rope","A rope hangs from somewhere high in the vault.",
     Small,FitFloor,2,8,7,0,&bellRope,{},nullptr},
};
}   // namespace cathedral
