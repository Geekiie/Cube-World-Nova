// Fungal Cathedral (49): a nave of giant stalk columns under a gilled vault (CONTENT B, notes2222x\poi-b.md).
namespace fungalB {
using namespace kitB;
inline Rgb stalk(){return rgb(186,172,158);}
inline Rgb cap(const Build &b){return mix(b.accent(),rgb(120,64,150),8);}
inline Rgb gill(){return rgb(206,150,214);}
inline Rgb spore(const Build &b){return b.shine();}
inline Rgb moss(const Build &b){return mix(b.second(),rgb(90,120,80),7);}

// A mushroom: a stalk of radius sr from the ground to `high` (under the roof), a cap of radius cr; the gills under
// the cap lit when lit.
inline void shroom(const Build &b,int u,int v,int high,float sr,float cr,Rgb capC,bool lit) {
    const int g=b.ground(u,v);if(g<=-999 || b.wet(u,v))return;
    const int top=std::min(g+high,b.roof(u,v)-3);
    if(top<=g+2)return;
    b.pillar(u,v,g+1,top,sr,stalk(),Wood,5);
    const int R=int(std::ceil(cr));
    for(int dv=-R;dv<=R;++dv)for(int du=-R;du<=R;++du){const float d=dist(float(du),float(dv));if(d>cr+.3f)continue;
        const int lift=d<cr*.5f?2:d<cr*.85f?1:0;
        b.put(u+du,v+dv,top+lift,b.vary(capC,du,dv,top,6),Leaf);
        if(lift>=1)b.put(u+du,v+dv,top+lift-1,b.vary(capC,du,dv,top,6),Leaf);
        if(d>sr+.5f)b.put(u+du,v+dv,top-1+(lift>0?0:0),lit && ((du+dv)&1)?gill():shade(gill(),-30),lit && ((du+dv)&1)?Glow:Leaf);
    }
}

// L1 The Great Nave: two rows of stalk columns as tall as the vault, their caps meeting overhead like a gilled roof.
inline void nave(Build &b) {
    const int R=b.r;
    const int L=int(float(R)*.85f),side=std::max(8,int(float(R)*.32f));
    for(int v=-L+4;v<=L-4;v+=9)for(int s=-1;s<=1;s+=2){
        const int u=s*side;const int rf=b.roof(u,v),g=b.ground(u,v);if(rf<=-999)continue;
        shroom(b,u,v,rf-g-3,2.2f,7.f,cap(b),true);}
    // a runner of moss down the aisle
    for(int v=-L;v<=L;++v)for(int u=-2;u<=2;++u)if(b.hash(u,v,4)%4u)inlay(b,u,v,moss(b));
}
// L2 The Gilled Choir: tiered rows of small caps in a horseshoe facing a great cap altar, the abbot before it.
inline void choir(Build &b) {
    const int R=b.r;
    const int av=-int(float(R)*.45f);
    for(int t=0;t<3;++t){const float rr=10.f+float(t)*3.f;
        for(int k=0;k<=12;++k){const float a=Pi*.15f+float(k)/12.f*Pi*.7f;int u,v;polar(a,rr,u,v);v=av+v;
            if(std::abs(u)<3)continue;
            const int g=b.ground(u,v);if(g<=-999)continue;
            for(int z=1;z<=t;++z)b.put(u,v,g+z,b.vary(b.main(),u,v,z,5),Built);
            if(k%2==0)shroom(b,u,v,t+3,.6f,1.4f,cap(b),true);}}
    shroom(b,0,av-2,10,1.6f,5.f,cap(b),true);
    const int g=b.ground(-6,av);if(g>-999)b.chest(-6,av,2);
    b.guard(0,av+6,2);
}
// L3 The Spore Reliquary: three reliquary caps on plinths before a curtain of gills; a rose of coloured light
// above says which to open first.
const wchar_t *const reliquaryTexts[]={L"Open the gold reliquary",L"Open the violet reliquary",L"Open the white reliquary",
    L"Read the rose window",L"Violet at the heart, white around it, and gold at the rim."};
inline void reliquary(Build &b) {
    const int R=b.r;
    const int rv=-int(float(R)*.4f);
    const int g=pad(b,7,0,rv,4);
    const Rgb gold=rgb(220,180,90),white=rgb(236,232,240),violet=rgb(170,100,220);
    const Rgb cols[3]={gold,violet,white};
    for(int k=0;k<3;++k){const int u=-6+k*6,v=rv+3;
        box(b,u-1,u+1,v-1,v+1,g+1,g+2,b.main(),Built,4);
        b.pillar(u,v,g+3,g+4,.6f,stalk(),Wood,3);
        disc(u,v,1.8f,[&](int x,int y,float){b.put(x,y,g+5,b.vary(cols[k],x,y,0,6),Leaf);});
        b.part(u,v+3,k,45,k);}
    // the curtain of gills closing the alcove behind, the chest in it
    for(int u=-3;u<=3;++u){const int gg=b.ground(u,rv-4);for(int h=g+1;h<=g+7;++h)b.door(u,rv-4,h,((u+h)&1)?gill():shade(gill(),-30));(void)gg;}
    for(int v=rv-8;v<=rv-5;++v)for(int u=-4;u<=4;++u)if(std::abs(u)==4 || v==rv-8)col(b,u,v,g+1,g+8,b.vary(b.main(),u,v,0,5),Built,5);
    for(int u=-4;u<=4;++u)for(int v=rv-8;v<=rv-4;++v)b.put(u,v,g+9,shade(b.main(),-6),Built);
    b.chest(0,rv-6,2,Locked);
    // the rose window, standing over the alcove
    const int wv=rv-9,wh=g+15;
    for(int dh=-5;dh<=5;++dh)for(int du=-5;du<=5;++du){const float d=dist(float(du),float(dh));if(d>5.3f)continue;
        if(d>4.5f){b.put(du,wv,wh+dh,stalk(),Wood);continue;}
        b.glow(du,wv,wh+dh,d<1.6f?violet:d<3.2f?white:gold);}
    for(int h=g+1;h<=wh-5;++h){b.put(-1,wv,h,stalk(),Wood);b.put(1,wv,h,stalk(),Wood);}
    b.read(4,rv+7,45,3);
}
// L4 The Zealots' Cloister: an arcade of short stalk columns round a square garden of glowing caps.
inline void cloister(Build &b) {
    const int R=b.r;
    const int h=std::clamp(int(float(R)*.36f),9,16);
    for(int k=-h;k<=h;k+=4){
        for(const auto &p:{std::array<int,2>{k,-h},{k,h},{-h,k},{h,k}}){
            if(std::abs(p[0])<=3 || std::abs(p[1])<=3)continue;
            shroom(b,p[0],p[1],6,.9f,2.6f,cap(b),false);}}
    for(int v=-h+2;v<=h-2;++v)for(int u=-h+2;u<=h-2;++u){if(std::abs(u)<=2 || std::abs(v)<=2)continue;
        inlay(b,u,v,moss(b));if(b.hash(u,v,7)%13u==0){const int g=b.ground(u,v);if(g>-999){b.put(u,v,g+1,stalk(),Wood);b.glow(u,v,g+2,spore(b));}}}
    b.chest(h-3,-h+3,1);
    b.guard(-h+4,-h+4,0);b.guard(h-4,h-4,0);
}
// L5 The Mycelial Garden: glowing threads of mycelium wander the floor in rings round soft puffball mounds.
inline void mycelium(Build &b) {
    const int R=b.r;
    for(int k=0;k<9;++k){float a=b.frac(k)*2.f*Pi;float rr=float(R)*(.15f+.5f*b.frac(k,1));
        for(int s=0;s<120;++s){a+=.05f+(b.frac(k,s)-.5f)*.06f;rr+=(b.frac(k,s+200)-.5f)*.6f;
            const int u=int(std::lround(std::cos(a)*rr)),v=int(std::lround(std::sin(a)*rr));
            if(buildable(b,u,v))inlay(b,u,v,(s%3)?rgb(200,236,220):spore(b),Glow);}}
    for(int k=0;k<7;++k){int u,v;polar(b.frac(k,9)*2.f*Pi,float(R)*(.25f+.4f*b.frac(k,10)),u,v);if(std::abs(u)<4 || std::abs(v)<4)continue;
        const int g=b.ground(u,v);if(g<=-999)continue;const float rr=1.5f+b.frac(k,11)*1.5f;
        b.blob(float(u),float(v),float(g)+rr*.7f,rr,rr,rr,[&](int x,int y,int h,Rgb &c,T &t){c=b.vary(rgb(220,212,200),x,y,h,5);t=Leaf;return h>g;});}
    box(b,5,6,5,6,b.middle(1,5,5)+1,b.middle(1,5,5)+1,b.main(),Built,3);
    b.scenery(5,8,45);
}
// M1 The Censer Stalk: a dead hollow stalk with a crossbar, censers hanging from it smoking violet.
inline void censer(Build &b) {
    const int g=pad(b,5);
    const int top=std::min(g+11,b.roof(0,0)-2);
    ring(0,0,1.f,2.f,[&](int u,int v,float){if(v<2)col(b,u,v,g+1,top,shade(stalk(),-30),Wood,6);});
    for(int u=-5;u<=5;++u)b.put(u,0,top,shade(stalk(),-20),Wood);
    for(int k=-1;k<=1;k+=2){const int u=k*4;for(int h=top-3;h<top;++h)b.put(u,0,h,rgb(60,58,64));b.put(u,0,top-4,rgb(80,74,70));b.glow(u,0,top-5,spore(b));}
}
// M2 The Choir Caps: a ring of caps whose gills hum together.
inline void choirCaps(Build &b) {
    const int g=pad(b,5);(void)g;
    for(int k=0;k<7;++k){int u,v;polar(float(k)*.8976f,4.2f,u,v);shroom(b,u,v,3+k%3,.6f,1.6f,cap(b),true);}
    b.scenery(0,0,45);
}
// M3 The Spore Font: a stone basin brimming with glowing spores.
inline void font(Build &b) {
    const int g=pad(b,4);
    ring(0,0,1.2f,2.6f,[&](int u,int v,float){col(b,u,v,g+1,g+3,b.vary(b.main(),u,v,0,5),Built,5);});
    disc(0,0,1.2f,[&](int u,int v,float){b.put(u,v,g+1,b.main());b.put(u,v,g+2,b.main());b.glow(u,v,g+3,spore(b));});
    for(int k=0;k<4;++k){int u,v;polar(float(k)*1.5708f+.78f,3.6f,u,v);shroom(b,u,v,2,.5f,1.f,cap(b),true);}
}
// M4 The Pulpit Cap: a great cap with a stair of shelf fungi up its stalk to a chest on its crown.
inline void pulpit(Build &b) {
    const int g=pad(b,5);
    const int top=std::min(g+9,b.roof(0,0)-4);
    b.pillar(0,0,g+1,top,1.6f,stalk(),Wood,5);
    disc(0,0,5.2f,[&](int u,int v,float d){b.put(u,v,top+1,b.vary(cap(b),u,v,0,6),Leaf);if(d>2.f)b.put(u,v,top,((u+v)&1)?gill():shade(gill(),-30),((u+v)&1)?Glow:Leaf);});
    // a stair of shelf fungi on a mossy root, one up a step, to the cap's rim
    const int n=top-g;
    for(int k=1;k<=n;++k)for(int u=6;u<=7;++u){const int v=n+1-k;footing(b,u,v,g+k-1,rgb(120,100,90),Wood);b.put(u,v,g+k,rgb(176,142,110),Wood);}
    b.chest(0,0,1,0,top+2);
}
// M5 The Moth Window: a tall frame of gill membranes between two stalk posts, pale light through it.
inline void moths(Build &b) {
    const int g=pad(b,4);
    const int top=std::min(g+10,b.roof(0,0)-2);
    for(int k=-1;k<=1;k+=2)b.pillar(k*4,0,g+1,top,.8f,stalk(),Wood,4);
    for(int u=-3;u<=3;++u)for(int h=g+2;h<=top-1;++h)b.glow(u,0,h,((u*2+h)%5)?mix(gill(),rgb(255,240,250),6):spore(b));
    b.guard(0,4,0);
}
// M6 The Beetle Ossuary: a heap of rot-beetle shells and bones, the beetles still at it.
inline void beetles(Build &b) {
    const int g=pad(b,5);
    for(int k=0;k<7;++k){int u,v;polar(b.frac(k)*2.f*Pi,3.f*std::sqrt(b.frac(k,1)),u,v);
        b.blob(float(u),float(v),float(g+1),1.4f,1.8f,.9f,[&](int x,int y,int h,Rgb &c,T &t){c=b.vary(((x+y)&1)?rgb(50,40,60):rgb(80,60,90),x,y,h,6);t=Built;return h>g;});}
    for(int k=0;k<5;++k){int u,v;polar(float(k)*1.25f,4.2f,u,v);leavings(b,u,v,k);}
    b.chest(0,-5,1);
    b.guard(3,3,0);
}
// M7 The Puffball Pews: rows of puffballs facing a little cap pulpit, a hymn scratched on it.
const wchar_t *const pewTexts[]={L"Read the scratched hymn",L"Grow in the dark, give back to the dark. Sing low, so the roof can hear."};
inline void pews(Build &b) {
    const int g=pad(b,6);
    for(int r=0;r<3;++r)for(int k=-2;k<=2;++k){if(k==0)continue;const int u=k*2,v=1+r*2;
        b.blob(float(u),float(v),float(g+1),1.3f,1.3f,1.2f,[&](int x,int y,int h,Rgb &c,T &t){c=b.vary(rgb(220,212,200),x,y,h,4);t=Leaf;return h>g;});}
    shroom(b,0,-4,4,.8f,2.f,cap(b),true);
    b.read(1,-2,45,0);
}
// S1 The Fallen Cap: a giant cap lying on its side, its stalk snapped.
inline void fallenCap(Build &b) {
    const int g=pad(b,5);
    for(int u=-4;u<=0;++u)b.pillar(u,0,g+1,g+1,1.f,stalk(),Wood,4);
    for(int dh=0;dh<=5;++dh)for(int dv=-4;dv<=4;++dv){const float d=dist(float(dv),float(dh)-2.5f);if(d>3.6f)continue;
        b.put(1,dv,g+1+dh,b.vary(cap(b),1,dv,dh,6),Leaf);if(d<3.f)b.put(2,dv,g+1+dh,((dv+dh)&1)?gill():shade(gill(),-30),Leaf);}
}
// S2 The Spore Vent: a crack in the floor breathing glowing spores.
inline void vent(Build &b) {
    const int g=pad(b,3);(void)g;
    for(int u=-2;u<=2;++u)inlay(b,u,(u+4)/3-1,spore(b),Glow);
    for(int k=0;k<5;++k){int u,v;polar(float(k)*1.2566f,2.8f,u,v);shroom(b,u,v,3,.5f,1.f,cap(b),false);}
}
// S3 The Crawler Hole: a hole fringed with gills, something long inside it.
inline void hole(Build &b) {
    const int g=pad(b,3);
    disc(0,0,1.5f,[&](int u,int v,float){b.level(u,v,g-2);});
    ring(0,0,1.6f,2.6f,[&](int u,int v,float){b.put(u,v,g+1,((u+v)&1)?gill():shade(gill(),-30),Leaf);});
    b.guard(0,3,0);
}
// S4 The Glowcap Ring: a fairy ring of tiny glowing caps.
inline void glowRing(Build &b) {
    const int g=pad(b,3);
    for(int k=0;k<12;++k){int u,v;polar(float(k)*.5236f,2.6f,u,v);b.put(u,v,g+1,stalk(),Wood);b.glow(u,v,g+2,spore(b));}
}
// S5 The Acolyte's Robe: a robed body grown over with fungus, a prayer book under it.
const wchar_t *const robeTexts[]={L"Read the prayer book",L"We will be the cathedral."};
inline void robe(Build &b){const int g=pad(b,3);(void)g;b.read(0,0,44,0);for(int k=0;k<4;++k){int u,v;polar(float(k)*1.5708f+.4f,2.2f,u,v);shroom(b,u,v,3+k%2,.5f,1.2f,cap(b),k%2==0);}}
// S6 The Cut Stalk: a stalk felled at the root, its rings showing, a chest on the stump.
inline void stump(Build &b) {
    const int g=pad(b,3);
    b.pillar(0,0,g+1,g+2,2.f,stalk(),Wood,4);
    ring(0,0,0.f,2.f,[&](int u,int v,float d){b.put(u,v,g+2,int(d)%2?rgb(170,150,130):stalk(),Wood);});
    b.chest(0,0,0,0,g+3);
}
// S7 The Hanging Gills: a curtain of gills hanging from the roof, their tips lit.
inline void curtain(Build &b) {
    const int g=pad(b,3);
    for(int u=-3;u<=3;++u){const int rf=b.roof(u,0);if(rf<=-999)continue;const int len=std::min(rf-g-3,3+int(b.frac(u)*5.f));
        for(int z=1;z<=len;++z)b.put(u,0,rf-z,z==len?spore(b):((u+z)&1?gill():shade(gill(),-20)),z==len?Glow:Leaf);}
}
// S8 The Bell Cap: a cap shaped like a bell hung under a little stalk arch.
inline void bellCap(Build &b) {
    const int g=pad(b,3);
    arch(b,0,0,g,2,7,1,1,true,stalk(),Wood);
    for(int z=0;z<3;++z){const float rr=.6f+float(z)*.6f;ring(0,0,z==2?rr-1.f:-1.f,rr,[&](int u,int v,float){b.put(u,v,g+5-z,cap(b),Leaf);});}
    b.glow(0,0,g+2,spore(b));
    b.scenery(0,2,45);
}
constexpr Def set[]={
    {"fungal.nave",L"The Great Nave","Stalks as tall as the vault stand in rows, their caps meeting overhead like a gilled roof.",
     Large,FitRegion,34,20,10,0,&nave,{},nullptr},
    {"fungal.choir",L"The Gilled Choir","Rows of small caps face a great cap altar, and the abbot of the cathedral before it.",
     Large,FitRegion,34,14,9,1,&choir,{},nullptr},
    {"fungal.reliquary",L"The Spore Reliquary","Reliquary caps stand before a curtain of gills under a rose of coloured light.",
     Large,FitRegion,34,22,9,0,&reliquary,{PuzzleOrder,3,"120",0,L"The reliquaries close again.",L"The curtain of gills draws back."},reliquaryTexts},
    {"fungal.cloister",L"The Zealots' Cloister","An arcade of short stalks round a square garden of glowing caps.",
     Large,FitRegion,34,9,10,0,&cloister,{},nullptr},
    {"fungal.mycelium",L"The Mycelial Garden","Glowing threads wander the floor round soft puffball mounds, pulsing slowly.",
     Large,FitRegion,34,8,10,0,&mycelium,{},nullptr},
    {"fungal.censer",L"The Censer Stalk","A dead hollow stalk hung with censers smoking violet.",
     Medium,FitFloor,5,13,9,0,&censer,{},nullptr},
    {"fungal.choircaps",L"The Choir Caps","A ring of caps whose gills hum together.",
     Medium,FitFloor,5,7,10,0,&choirCaps,{},nullptr},
    {"fungal.font",L"The Spore Font","A stone basin brims with glowing spores.",
     Medium,FitFloor,4,6,10,0,&font,{},nullptr},
    {"fungal.pulpit",L"The Pulpit Cap","A great cap with a stair of shelf fungi up to its crown.",
     Medium,FitFloor,8,15,9,0,&pulpit,{},nullptr},
    {"fungal.moths",L"The Moth Window","A tall frame of gill membranes glows between the stalks, moths at the light.",
     Medium,FitFloor,5,12,9,0,&moths,{},nullptr},
    {"fungal.beetles",L"The Beetle Ossuary","A heap of rot-beetle shells and bones, and the beetles still at it.",
     Medium,FitFloor,5,5,8,0,&beetles,{},nullptr},
    {"fungal.pews",L"The Puffball Pews","Rows of puffballs face a little cap pulpit with a hymn scratched on it.",
     Medium,FitFloor,6,7,9,0,&pews,{},pewTexts},
    {"fungal.fallen",L"The Fallen Cap","A giant cap lies on its side, its stalk snapped.",
     Small,FitFloor,5,8,10,0,&fallenCap,{},nullptr},
    {"fungal.vent",L"The Spore Vent","A crack in the floor breathes glowing spores.",
     Small,FitFloor,3,4,10,0,&vent,{},nullptr},
    {"fungal.hole",L"The Crawler Hole","A hole fringed with gills, something long inside it.",
     Small,FitFloor,3,4,8,0,&hole,{},nullptr},
    {"fungal.ring",L"The Glowcap Ring","A fairy ring of tiny glowing caps.",
     Small,FitFloor,3,4,10,0,&glowRing,{},nullptr},
    {"fungal.robe",L"The Acolyte's Robe","A robed body grown over with fungus, a prayer book under it.",
     Small,FitFloor,3,4,9,0,&robe,{},robeTexts},
    {"fungal.stump",L"The Cut Stalk","A stalk felled at the root, its rings showing, something left on the stump.",
     Small,FitFloor,3,5,10,0,&stump,{},nullptr},
    {"fungal.curtain",L"The Hanging Gills","A curtain of gills hangs from the roof, its tips lit.",
     Small,FitFloor,3,8,9,0,&curtain,{},nullptr},
    {"fungal.bell",L"The Bell Cap","A cap shaped like a bell hangs under a little stalk arch.",
     Small,FitFloor,3,8,9,0,&bellCap,{},nullptr},
};
}   // namespace fungalB
