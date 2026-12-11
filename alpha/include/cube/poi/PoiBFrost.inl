// Frozen Caverns (45): frozen lakes, crevasses with ice bridges, ice pillars (CONTENT B, notes2222x\poi-b.md).
namespace frostB {
using namespace kitB;
inline Rgb ice(){return rgb(172,214,236);}
inline Rgb deepIce(){return rgb(108,156,196);}
inline Rgb snow(){return rgb(236,244,250);}
inline Rgb rime(const Build &b){return mix(b.accent(),snow(),8);}

// A clear ice pillar from the ground to the roof (or `high`), radius rad, its heart a paler blue.
inline void icePillar(const Build &b,int u0,int v0,float rad,int high=999) {
    const int g=b.ground(u0,v0);if(g<=-999)return;
    const int R=int(std::ceil(rad));
    for(int v=-R;v<=R;++v)for(int u=-R;u<=R;++u){const float d=dist(float(u),float(v));if(d>rad+.3f)continue;
        const int rf=b.roof(u0+u,v0+v);const int top=rf>-999?std::min(rf-1,g+high):g+high;
        for(int h=b.ground(u0+u,v0+v)+1;h<=top;++h)b.put(u0+u,v0+v,h,b.vary(d<rad-1.f?mix(ice(),snow(),5):ice(),u,v,h/2,5),Built);}
}
// Icicles hanging from the roof over a cell (length len), their tips lit.
inline void icicle(const Build &b,int u,int v,int len,bool lit) {
    const int rf=b.roof(u,v),g=b.ground(u,v);if(rf<=-999)return;
    len=std::min(len,rf-g-4);
    for(int z=1;z<=len;++z)b.put(u,v,rf-z,z==len && lit?snow():b.vary(ice(),u,v,z,5),z==len && lit?Glow:Built);
}

// L1 The Frozen Lake: a wide sheet of clear ice over dark water, fish caught in it, ice pillars standing out of it.
inline void lake(Build &b) {
    const int R=b.r,g=b.middle(R/3);
    const float lr=float(R)*.62f;
    disc(0,0,lr,[&](int u,int v,float){
        const int gg=b.ground(u,v);if(!buildable(b,u,v) || gg>g+2)return;
        b.pool(u,v,g,4);b.put(u,v,g,b.vary(((u*3+v*5)&7)?ice():mix(ice(),snow(),6),u,v,0,3),Built);});
    for(int k=0;k<9;++k){int u,v;polar(b.frac(k)*2.f*Pi,lr*.85f*std::sqrt(b.frac(k,1)),u,v);
        for(int s=0;s<3;++s)b.put(u+s,v,g-2,rgb(40,52,64));b.put(u+3,v-1,g-2,rgb(40,52,64));b.put(u+3,v+1,g-2,rgb(40,52,64));}
    for(int k=0;k<5;++k){int u,v;polar(float(k)*1.2566f+.4f,lr*.6f,u,v);if(std::abs(u)<4 || std::abs(v)<4)continue;icePillar(b,u,v,1.6f+b.frac(k)*1.2f);}
}
// L2 The Glacier Bear's Den: a round cave of blue ice in the region's middle, bones on its floor, the great bear.
inline void den(Build &b) {
    const int R=b.r;
    const float dr=float(R)*.42f;
    ring(0,0,dr,dr+3.f,[&](int u,int v,float d){
        if(std::abs(u)<=3 || std::abs(v)<=3)return;
        const int g=b.ground(u,v);if(g<=-999)return;
        const int high=int(9.f*std::sin((d-dr)/3.f*Pi))+3;
        col(b,u,v,g+1,g+high,((u+v)&3)?deepIce():ice(),Built,5);});
    for(int k=0;k<10;++k){int u,v;polar(b.frac(k)*2.f*Pi,dr*.7f*b.frac(k,1),u,v);leavings(b,u,v,k);}
    const int cu=-int(dr*.6f),cv=-int(dr*.6f);
    const int cg=b.ground(cu,cv);if(cg>-999)b.chest(cu,cv,2);
    b.guard(0,0,2);
}
// L3 The Frozen Expedition: a camp caught by the ice: tents, a sledge, explorers frozen where they stood; light the
// three warming stones together and the ice over their strongbox melts.
const wchar_t *const expTexts[]={L"Light the warming stone",L"Light the warming stone",L"Light the warming stone",
    L"Read the leader's last entry",L"The cold came down in one night. Warm the stones together, all three, or the ice wins again."};
inline void expedition(Build &b) {
    const int R=b.r;
    const int cv=-int(float(R)*.3f);
    const int g=pad(b,8,0,cv,4);
    const Rgb cloth=mix(rgb(160,120,90),snow(),6),wood=rgb(110,90,70);
    tent(b,-6,cv-3,g,2,4,cloth);tent(b,6,cv-4,g,2,4,cloth);
    for(int v=-2;v<=2;++v){b.put(-1,cv+4+v,g+1,wood,Wood);b.put(1,cv+4+v,g+1,wood,Wood);}box(b,-1,1,cv+3,cv+5,g+2,g+2,wood,Wood,3);
    // two explorers frozen standing, rime on them
    for(int k=-1;k<=1;k+=2){figure(b,k*4,cv+2,g,1,mix(rgb(120,110,120),ice(),9),k<0);b.put(k*4,cv+3,g+6,snow());}
    // the strongbox in a block of ice
    for(int u=-2;u<=2;++u)for(int v=cv-3;v<=cv-1;++v)for(int h=g+1;h<=g+3;++h){const bool inside=std::abs(u)<=1 && v==cv-2 && h<=g+2;if(!inside)b.door(u,v,h,(u+v+h)&1?ice():mix(ice(),snow(),5));}
    b.chest(0,cv-2,2,Locked,g+1);
    for(int k=0;k<3;++k){int u,v;polar(Pi*.25f+float(k)*Pi*.75f,7.5f,u,v);b.part(u,cv+v,k,45,k);b.glow(u,cv+v+1,b.ground(u,cv+v+1)+1,rgb(255,190,110));}
    b.read(3,cv+7,45,3);
}
// L4 The Ice Bridge: a deep crevasse across the region spanned by a natural arch of ice, icicles under it.
inline void crevasse(Build &b) {
    const int R=b.r,g=b.middle(R/3);
    const int half=int(float(R)*.8f);
    for(int u=-half;u<=half;++u)for(int v=-6;v<=6;++v){
        if(!b.open(u,v))continue;
        const int ends=std::max(0,std::min(12,(half-std::abs(u))/2));
        const int depth=std::min(ends,std::abs(v)<=3?12:std::abs(v)==4?8:std::abs(v)==5?4:1);
        if(depth>0)b.level(u,v,g-depth);
    }
    for(int v=-8;v<=8;++v)for(int u=-2;u<=2;++u){
        const float t=float(v)/8.f;const int under=int(std::lround(4.f*(1.f-t*t)));
        b.put(u,v,g,b.vary(std::abs(u)==2?ice():mix(ice(),snow(),6),u,v,0,3),Built);
        for(int z=1;z<=std::max(0,4-under);++z)b.put(u,v,g-z,deepIce(),Built);
        if(std::abs(u)==2 && (v%3)==0)b.put(u,v,g+1,ice(),Built);
        if(std::abs(v)<=5 && ((u+v)&1)==0){const int len=1+int(b.frac(u,v)*3.f);for(int z=1;z<=len;++z)b.put(u,v,g-std::max(1,4-under)-z,ice(),Built);}
    }
}
// L5 The Yeti's Larder: a snowy hollow with heaped snowballs and meat hung to freeze; the yeti that keeps it.
inline void larder(Build &b) {
    const int R=b.r;
    for(int k=0;k<8;++k){int u,v;polar(float(k)*.785f+.3f,float(R)*.55f,u,v);if(std::abs(u)<5 || std::abs(v)<5)continue;
        const int g=b.ground(u,v);if(g<=-999)continue;
        b.blob(float(u),float(v),float(g),4.f,4.f,3.f,[&](int x,int y,int h,Rgb &c,T &t){c=b.vary(snow(),x,y,h,4);t=Built;return h>g;});}
    const int hu=-8,hv=-8,hg=b.ground(hu,hv);
    if(hg>-999)for(int k=0;k<10;++k){const int z=k<5?0:k<8?1:2;const int du=(k%5)%3-1,dv=(k%5)/3-z;
        b.blob(float(hu+du*2),float(hv+dv*2),float(hg+2+z*2),1.1f,1.1f,1.1f,[&](int,int,int,Rgb &c,T &t){c=snow();t=Built;return true;});}
    const int ru=9,rv=-6,rg=b.ground(ru,rv);
    if(rg>-999){col(b,ru-3,rv,rg+1,rg+5,rgb(100,80,64),Wood,2);col(b,ru+3,rv,rg+1,rg+5,rgb(100,80,64),Wood,2);
        for(int u=ru-3;u<=ru+3;++u)b.put(u,rv,rg+6,rgb(100,80,64),Wood);
        for(int u=ru-2;u<=ru+2;u+=2){b.put(u,rv,rg+5,rgb(150,60,60));b.put(u,rv,rg+4,rgb(130,50,50));}}
    b.chest(-12,4,2);
    b.guard(0,-4,1);
}
// M1 The Icefall: a waterfall frozen down the wall into a frozen pool.
inline void icefall(Build &b) {
    const int g=pad(b,4);
    const int w=std::max(b.wall,-b.r-4);
    wallMass(b,w,4,12);
    const int top=std::min(g+16,b.roof(0,w+1)-1);
    for(int h=g+1;h<=top;++h){const int wide=1+(top-h)/5;for(int u=-wide;u<=wide;++u){b.put(u,w+1,h,b.vary(((u+h)&1)?ice():mix(ice(),snow(),5),u,0,h,4),Built);if(h<g+4)b.put(u,w+2,h,ice(),Built);}}
    disc(0,w+5,3.f,[&](int u,int v,float){inlay(b,u,v,mix(ice(),snow(),4));});
}
// M2 The Snow Golem Circle: snow golems standing still in a ring round a stone, one of them not asleep.
inline void golems(Build &b) {
    const int g=pad(b,6);
    for(int k=0;k<5;++k){int u,v;polar(float(k)*1.2566f+.3f,4.6f,u,v);
        for(int s=0;s<3;++s){const float rr=1.4f-float(s)*.3f;b.blob(float(u),float(v),float(g+1)+float(s)*2.f+rr*.5f,rr,rr,rr,[&](int,int,int,Rgb &c,T &t){c=snow();t=Built;return true;});}
        b.put(u,v+1,g+6,rgb(40,40,44));}
    box(b,-1,0,-1,0,g+1,g+2,b.main(),Rock,4);
    b.chest(0,1,1);
    b.guard(2,-2,0);
}
// M3 The Rime Garden: fans of frost plates grown round an ice pillar.
inline void rimeGarden(Build &b) {
    const int g=pad(b,5);
    icePillar(b,0,0,1.2f,9);
    for(int k=0;k<9;++k){const float a=float(k)/9.f*2.f*Pi;for(int s=2;s<=5;++s){int u,v;polar(a+float(s)*.08f,float(s),u,v);
        const int high=std::max(1,4-std::abs(s-3));for(int z=1;z<=high;++z)b.put(u,v,g+z,b.vary(rime(b),u,v,z,5),Built);}
        int tu,tv;polar(a,5.6f,tu,tv);b.glow(tu,tv,g+1,snow());}
}
// M4 The Icicle Hall: icicles hanging from the roof and rising from the floor until they meet.
inline void icicles(Build &b) {
    const int g=pad(b,5);
    for(int k=0;k<22;++k){int u,v;polar(b.frac(k)*2.f*Pi,5.5f*std::sqrt(b.frac(k,1)),u,v);
        const int rf=b.roof(u,v);if(rf<=-999)continue;const int gap=rf-g-1;
        const int down=int(float(gap)*(.3f+.4f*b.frac(k,2)));icicle(b,u,v,down,k%3==0);
        if(k%2==0){const int up=gap-down-(k%4==0?0:2);for(int z=1;z<=up;++z)b.put(u,v,g+z,ice(),Built);}}
}
// M5 The Wolf Den: a hollow under a slab of rock in the wall, bones round it.
inline void wolves(Build &b) {
    const int g=pad(b,4);
    const int w=std::max(b.wall,-b.r-4);
    const int d=std::max(2,std::min(4,rockDepth(b,w,3,4)));
    for(int v=w-d;v<=w;++v)for(int u=-3;u<=3;++u)b.dig(u,v,g,g+4);
    for(int u=-4;u<=4;++u)b.put(u,w+1,g+5,b.vary(b.main(),u,0,0,5),Rock);
    footing(b,-4,w+1,g+4,b.main(),Rock);footing(b,4,w+1,g+4,b.main(),Rock);
    for(int k=0;k<4;++k)leavings(b,-2+k,w+2+(k%2),k);
    b.chest(0,w-d+1,1);
    b.guard(0,w+3,0);
}
// M6 The Frozen Shrine: a stone shrine half swallowed by ice, its statue's hands still free.
const wchar_t *const shrineTexts[]={L"Read the frosted plaque",L"For the ones who walked out onto the ice. The lake keeps them."};
inline void shrine(Build &b) {
    const int g=pad(b,4);
    const int w=std::max(b.wall,-b.r-4);
    wallMass(b,w,4,12);
    box(b,-3,3,w+1,w+3,g+1,g+1,b.main(),Built,4);
    figure(b,0,w+2,g+1,1,mix(b.main(),rgb(150,150,150),6),true);
    b.blob(0.f,float(w+2),float(g+3),3.5f,2.6f,4.f,[&](int u,int v,int h,Rgb &c,T &t){c=b.vary(((u+h)&1)?ice():deepIce(),u,v,h,4);t=Built;return h>g+1 && h<=g+6;});
    b.read(2,w+5,45,0);
}
// M7 The Blue Window: an ice wall in a cleft, lit blue from behind.
inline void window(Build &b) {
    const int g=pad(b,3);
    const int w=std::max(b.wall,-b.r-4);
    wallMass(b,w,4,12);
    const int d=std::max(2,std::min(4,rockDepth(b,w,2,4)));
    for(int u=-1;u<=1;++u)b.dig(u,w,g,g+8);
    for(int v=w-d;v<=w-1;++v)for(int u=-2;u<=2;++u)b.dig(u,v,g,g+8);
    for(int u=-1;u<=1;++u)for(int h=g+1;h<=g+7;++h)b.glow(u,w-1,h,mix(ice(),b.shine(),(u+h)&3));
    for(int h=g+1;h<=g+7;++h){b.put(-2,w-1,h,b.vary(b.main(),-2,0,h,4),Rock);b.put(2,w-1,h,b.vary(b.main(),2,0,h,4),Rock);}
}
// S1 The Frozen Wanderer: a traveller rimed white where he lay down to rest.
inline void wanderer(Build &b) {
    const int g=pad(b,3);
    disc(0,0,2.f,[&](int u,int v,float d){if(d>1.f)b.up(u,v,1,snow());});
    (void)g;b.scenery(0,0,44);
}
// S2 The Ice Plinth: a little chest on a plinth of ice under a fringe of icicles.
inline void plinth(Build &b) {
    const int g=pad(b,3);
    box(b,-1,1,-1,1,g+1,g+1,ice(),Built,4);
    for(int k=0;k<4;++k){int u,v;polar(float(k)*1.5708f+.78f,1.5f,u,v);icicle(b,u,v,3,k==0);}
    b.chest(0,0,0,0,g+2);
}
// S3 The Buried Sledge: a snow drift with the tip of a sledge sticking out of it.
inline void sledge(Build &b) {
    const int g=pad(b,3);
    b.blob(0.f,0.f,float(g),3.f,2.f,2.f,[&](int u,int v,int h,Rgb &c,T &t){c=b.vary(snow(),u,v,h,3);t=Built;return h>g;});
    for(int z=0;z<3;++z){b.put(-1,2+z,g+1+z,rgb(110,90,70),Wood);b.put(1,2+z,g+1+z,rgb(110,90,70),Wood);}
}
// S4 The Twin Pillars: two clear ice pillars standing side by side to the roof.
inline void twins(Build &b) {
    const int g=pad(b,4);(void)g;
    icePillar(b,-2,0,1.3f);icePillar(b,2,0,1.3f);
    b.glow(0,0,b.ground(0,0)+1,snow());
}
// S5 The Beetle Nest: a nest of ice shards and frost beetles.
inline void beetles(Build &b) {
    const int g=pad(b,3);
    for(int k=0;k<8;++k){int u,v;polar(float(k)*.785f,2.f,u,v);crystal(b,float(u),float(v),g,2+k%3,.6f,float(u)*.1f,float(v)*.1f,ice(),snow(),false);}
    b.guard(0,3,0);
}
// S6 The Frozen Lantern: a lantern on a post sealed in ice, still burning.
inline void lantern(Build &b) {
    const int g=pad(b,3);
    col(b,0,0,g+1,g+4,rgb(70,60,52),Wood,2);b.glow(0,0,g+5,rgb(255,210,140));
    b.blob(0.f,0.f,float(g+5),1.5f,1.5f,1.5f,[&](int u,int v,int h,Rgb &c,T &t){if(u==0 && v==0)return false;c=ice();t=Built;return true;});
}
// S7 The Icicle Chime: a ring of icicles over a smooth floor that chime when tapped.
inline void chime(Build &b) {
    const int g=pad(b,3);(void)g;
    for(int k=0;k<8;++k){int u,v;polar(float(k)*.785f,2.6f,u,v);icicle(b,u,v,2+k%4,true);}
    b.scenery(0,0,45);
}
// S8 The Ice Throne: a seat cut from a block of ice, a tall back behind it.
inline void throne(Build &b) {
    const int g=pad(b,3);
    const int w=std::max(b.wall,-b.r-3);
    wallMass(b,w,4,12);
    box(b,-2,2,w+1,w+1,g+1,g+6,ice(),Built,4);box(b,-2,-2,w+2,w+3,g+1,g+3,ice(),Built,4);box(b,2,2,w+2,w+3,g+1,g+3,ice(),Built,4);
    b.glow(0,w+1,g+7,snow());
    b.scenery(0,w+2,16);
}
constexpr Def set[]={
    {"frost.lake",L"The Frozen Lake","A sheet of clear ice over dark water, fish caught in it and pillars standing out of it.",
     Large,FitRegion,34,12,10,0,&lake,{},nullptr},
    {"frost.den",L"The Glacier Bear's Den","A cave of blue ice with a floor of bones, and the great bear that made them.",
     Large,FitRegion,34,12,9,1,&den,{},nullptr},
    {"frost.expedition",L"The Frozen Expedition","A whole camp caught by the ice, its people frozen where they stood.",
     Large,FitRegion,34,10,9,0,&expedition,{PuzzleTimed,3,nullptr,30,L"The ice closes over the stones again.",L"The ice around the strongbox runs to water."},expTexts},
    {"frost.crevasse",L"The Ice Bridge","A deep crevasse spanned by a natural arch of ice.",
     Large,FitRegion,34,10,10,0,&crevasse,{},nullptr},
    {"frost.larder",L"The Yeti's Larder","A snowy hollow with heaped snowballs and meat hung to freeze.",
     Large,FitRegion,34,10,9,0,&larder,{},nullptr},
    {"frost.icefall",L"The Icefall","A waterfall frozen solid down the wall into a frozen pool.",
     Medium,FitWall,4,10,10,0,&icefall,{},nullptr},
    {"frost.golems",L"The Snow Golem Circle","Snow golems stand in a ring round a stone, not all of them asleep.",
     Medium,FitFloor,6,8,9,0,&golems,{},nullptr},
    {"frost.rime",L"The Rime Garden","Fans of frost plates have grown round an ice pillar.",
     Medium,FitFloor,6,10,10,0,&rimeGarden,{},nullptr},
    {"frost.icicles",L"The Icicle Hall","Icicles hang and rise until they meet, lit at their tips.",
     Medium,FitFloor,5,8,10,0,&icicles,{},nullptr},
    {"frost.wolves",L"The Wolf Den","A hollow under a slab of rock, bones scattered at its mouth.",
     Medium,FitWall,5,6,9,0,&wolves,{},nullptr},
    {"frost.shrine",L"The Frozen Shrine","A stone shrine half swallowed by ice, its statue's hands still raised.",
     Medium,FitWall,4,13,9,0,&shrine,{},shrineTexts},
    {"frost.window",L"The Blue Window","An ice wall in a cleft glows blue from somewhere behind it.",
     Medium,FitWall,3,10,9,0,&window,{},nullptr},
    {"frost.wanderer",L"The Frozen Wanderer","A traveller lies rimed white where he lay down to rest.",
     Small,FitFloor,3,5,10,0,&wanderer,{},nullptr},
    {"frost.plinth",L"The Ice Plinth","A little chest sits on a plinth of ice under a fringe of icicles.",
     Small,FitFloor,3,6,10,0,&plinth,{},nullptr},
    {"frost.sledge",L"The Buried Sledge","The runners of a sledge stick out of a snow drift.",
     Small,FitFloor,3,5,10,0,&sledge,{},nullptr},
    {"frost.twins",L"The Twin Pillars","Clear ice pillars stand side by side from floor to roof, like a pair of doorposts.",
     Small,FitFloor,4,6,9,0,&twins,{},nullptr},
    {"frost.beetles",L"The Beetle Nest","A nest of ice shards where frost beetles cluster.",
     Small,FitFloor,3,5,8,0,&beetles,{},nullptr},
    {"frost.lantern",L"The Frozen Lantern","A lantern on a post, sealed in ice and still burning.",
     Small,FitFloor,3,8,9,0,&lantern,{},nullptr},
    {"frost.chime",L"The Icicle Chime","A ring of icicles that chime when tapped.",
     Small,FitFloor,3,6,9,0,&chime,{},nullptr},
    {"frost.throne",L"The Ice Throne","A seat cut from a block of ice, a tall back behind it.",
     Small,FitWall,3,8,9,0,&throne,{},nullptr},
};
}   // namespace frostB
