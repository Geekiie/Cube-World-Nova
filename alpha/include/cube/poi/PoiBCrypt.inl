// Dripping Catacombs (35): tomb corridors and burial halls, crypt chapels, the restless dead (CONTENT B, poi-b.md).
namespace cryptB {
using namespace kitB;
inline Rgb bone(){return rgb(214,204,180);}
inline Rgb flame(){return rgb(255,206,120);}
inline Rgb wax(){return rgb(228,220,194);}
inline Rgb coffinWood(){return rgb(72,54,42);}
inline Rgb stone(const Build &b){return mix(b.main(),b.accent(),6);}
inline Rgb iron(){return rgb(58,58,64);}

// A candle: a wax stub and its flame.
inline void candle(const Build &b,int u,int v,int h){b.put(u,v,h,wax());b.glow(u,v,h+1,flame());}
// A coffin lying along v (half length 2) with its lid; open shows the bones inside.
inline void coffin(const Build &b,int u,int v,int h,bool open,bool alongV=true) {
    for(int k=-2;k<=2;++k)for(int s=0;s<=1;++s){const int cu=alongV?u+s:u+k,cv=alongV?v+k:v+s;
        b.put(cu,cv,h,b.vary(coffinWood(),cu,cv,h,4),Wood);
        if(!open)b.put(cu,cv,h+1,b.vary(shade(coffinWood(),8),cu,cv,h,4),Wood);
        else if((k+s)%2==0)b.put(cu,cv,h+1,bone());}
}
// A stone tomb chest with a lid (and an effigy lying on it).
inline void tomb(const Build &b,int u,int v,int g,bool effigy,Rgb c) {
    box(b,u-1,u+1,v-3,v+3,g+1,g+2,c,Built,4);
    box(b,u-1,u+1,v-3,v+3,g+3,g+3,shade(c,8),Built,3);
    if(effigy){col(b,u,v+2,g+4,g+5,shade(c,14),Built,2);box(b,u,u,v-2,v+1,g+4,g+4,shade(c,12),Built,2);
        b.put(u-1,v,g+4,shade(c,12));b.put(u+1,v,g+4,shade(c,12));b.put(u,v-3,g+4,iron());b.put(u,v+3,g+4,iron());}
}
inline void skull(const Build &b,int u,int v,int h){b.put(u,v,h,bone());}

// L1 The Ossuary Hall: a square hall whose walls are stacked bones with skulls in niches; a bone chandelier over an
// altar; the ossuary's master.
inline void ossuary(Build &b) {
    const int R=b.r;
    const int h=std::clamp(openRadius(b,int(float(R)*.6f))-1,9,int(float(R)*.5f));
    for(int v=-h;v<=h;++v)for(int u=-h;u<=h;++u){
        if(std::max(std::abs(u),std::abs(v))!=h || std::min(std::abs(u),std::abs(v))<=3)continue;
        const int g=b.ground(u,v);if(g<=-999 || b.wet(u,v))continue;
        for(int z=1;z<=6;++z){const unsigned q=b.hash(u,v,z);
            const bool niche=(z==3 || z==5) && (u+v+40)%3==0;
            b.put(u,v,g+z,niche?b.dark():b.vary(((q%3u)?bone():shade(bone(),-26)),u,v,z,6),Built);
            if(niche)b.put(u+(u>0?-1:u<0?1:0)*(std::abs(u)==h),v+(v>0?-1:v<0?1:0)*(std::abs(v)==h),g+z,bone());}
        b.put(u,v,g+7,stone(b),Built);
    }
    // the altar and the chandelier over the middle
    const int au=0,av=-h+4,ag=b.ground(au,av);
    if(ag>-999){box(b,-2,2,av-1,av+1,ag+1,ag+2,stone(b),Built,4);candle(b,-2,av,ag+3);candle(b,2,av,ag+3);b.chest(0,av,2,0,ag+3);}
    const int rf=b.roof(0,0),g0=b.ground(0,0);
    if(rf>-999 && g0>-999){const int low=std::max(g0+8,rf-10);
        for(int z=low+1;z<rf;++z)b.put(0,0,z,iron());
        ring(0,0,1.5f,2.6f,[&](int u,int v,float){b.put(u,v,low,bone());if((u+v)&1)b.glow(u,v,low+1,flame());});}
    b.guard(0,4,2);
}
// L2 The Chapel of Candles: pews either side of an aisle, racks of candles, a window of coloured light behind the
// altar.
inline void chapel(Build &b) {
    const int R=b.r;
    const int O=openRadius(b,int(float(R)*.7f));
    const int L=std::clamp(O,12,int(float(R)*.6f)),W=std::clamp(O-3,6,13);
    for(int v=-L+6;v<=L-4;v+=3)for(int side=-1;side<=1;side+=2){
        for(int u=3;u<=W-4;++u){const int uu=side*u;const int g=b.ground(uu,v);if(g<=-999)continue;
            b.put(uu,v,g+1,b.vary(coffinWood(),uu,v,g,4),Wood);b.put(uu,v-1,g+1,coffinWood(),Wood);b.put(uu,v-1,g+2,coffinWood(),Wood);}}
    // candle racks along the sides
    for(int v=-L+4;v<=L-4;v+=6)for(int side=-1;side<=1;side+=2){const int u=side*W;const int g=b.ground(u,v);if(g<=-999)continue;
        for(int t=0;t<3;++t)for(int du=-t;du<=t;++du){b.put(u,v+du,g+3-t,iron());if(((du+t)&1)==0)candle(b,u,v+du,g+4-t);}
        col(b,u,v,g+1,g+3,iron(),Built,0);}
    // the altar and the window
    const int av=-L+2,g=b.ground(0,av);
    if(g>-999){
        box(b,-3,3,av,av+1,g+1,g+2,stone(b),Built,4);candle(b,-3,av,g+3);candle(b,3,av,g+3);
        b.chest(0,av-2,1);
        const Rgb panes[4]={rgb(150,60,60),rgb(60,90,160),rgb(190,160,70),rgb(70,130,90)};
        for(int u=-5;u<=5;++u)for(int z=1;z<=11;++z){
            const bool frame=std::abs(u)==5 || z==1 || z==11 || (u==0) || (z==6);
            const int vv=av-4;
            if(frame)b.put(u,vv,g+z,stone(b),Built);
            else b.glow(u,vv,g+z,panes[std::size_t((u>0?1:0)+(z>6?2:0))]);
        }
        footing(b,-5,av-4,g,stone(b));footing(b,5,av-4,g,stone(b));
    }
    b.guard(-6,0,0);b.guard(6,-8,0);
}
// L3 The Sealed Tomb: a mausoleum of a mother and her three sons; touch the lids in the order the epitaph tells and
// the inner crypt's slab grinds open.
const wchar_t *const tombTexts[]={L"Touch the mother's lid",L"Touch the eldest son's lid",L"Touch the middle son's lid",L"Touch the youngest son's lid",
    L"Read the epitaph",L"She went first, and her sons followed: the eldest, then the youngest, and last the one between."};
inline void sealed(Build &b) {
    const int R=b.r;
    const int mv=-std::clamp(openRadius(b,int(float(R)*.6f))-6,7,int(float(R)*.42f));
    const int g=pad(b,9,0,mv,4);
    const Rgb wall=stone(b);
    // the mausoleum: walls, a door gap at the front, a roof slab, a sealed inner crypt at the back
    for(int v=mv-6;v<=mv+6;++v)for(int u=-8;u<=8;++u){
        const bool edge=std::abs(u)==8 || std::abs(v-mv)==6;
        if(edge && !(v==mv+6 && std::abs(u)<=1))col(b,u,v,g+1,g+7,b.vary(wall,u,v,0,4),Built,4);
        b.put(u,v,g+8,b.vary(shade(wall,-8),u,v,8,3),Built);
        b.put(u,v,g,b.vary(shade(b.second(),6),u,v,0,3),Built);
    }
    box(b,-9,9,mv-7,mv+7,g+9,g+9,shade(wall,-14),Built,3);
    for(int u=-2;u<=2;++u)for(int z=1;z<=4;++z){if(std::abs(u)==2 || z==4)b.put(u,mv+7,g+z,shade(wall,10));}
    // the inner crypt behind a slab
    for(int u=-7;u<=7;++u)if(std::abs(u)>1)col(b,u,mv-3,g+1,g+7,wall,Built,4);
    for(int u=-1;u<=1;++u)for(int z=1;z<=3;++z)b.door(u,mv-3,g+z,shade(wall,-20));
    b.chest(0,mv-5,2,Locked,g+1);
    // four tombs, a part at each
    const int tu[4]={-5,5,-5,5},tv[4]={mv+1,mv+1,mv+4,mv+4};
    for(int k=0;k<4;++k){for(int du=-1;du<=1;++du)for(int dv=-1;dv<=1;++dv)b.put(tu[k]+du,tv[k]+dv,g+1,wall);
        b.put(tu[k],tv[k],g+2,shade(wall,12));b.part(tu[k]+(tu[k]<0?2:-2),tv[k],k,45,k,g+1);}
    candle(b,-7,mv+5,g+1);candle(b,7,mv+5,g+1);
    b.read(3,mv+8,45,4);
}
// L4 The Weeping Cistern: a flooded burial vault, coffins half under black water, candles on the ledges.
inline void cistern(Build &b) {
    const int R=b.r,g=b.middle(R/3);
    const float pr=float(std::clamp(openRadius(b,int(float(R)*.6f))-2,9,int(float(R)*.5f)));
    disc(0,0,pr,[&](int u,int v,float d){if(std::abs(u)<=2 || std::abs(v)<=2){if(buildable(b,u,v))b.pool(u,v,g,1);return;}b.pool(u,v,g,d<pr-3.f?3:1);});
    // a causeway of flagstones along the lanes, columns in the water
    for(int k=-1;k<=1;k+=2)for(int j=-1;j<=1;j+=2){const int u=k*int(pr*.55f),v=j*int(pr*.55f);
        for(int du=-1;du<=1;++du)for(int dv=-1;dv<=1;++dv){const int gg=b.ground(u+du,v+dv);if(gg>-999)col(b,u+du,v+dv,gg+1,b.roof(u+du,v+dv)-1,stone(b),Built,4);}}
    for(int k=0;k<7;++k){int u,v;polar(b.frac(k)*2.f*Pi,pr*(.3f+.5f*b.frac(k,1)),u,v);if(std::abs(u)<4 || std::abs(v)<4)continue;
        coffin(b,u,v,g,k%3==0,k%2==0);}
    for(int k=0;k<14;++k){int u,v;polar(float(k)/14.f*2.f*Pi,pr+1.5f,u,v);const int gg=b.ground(u,v);if(gg<=-999)continue;
        b.put(u,v,gg+1,stone(b),Built);candle(b,u,v,gg+2);}
}
// L5 The Lich's Study: a walled crypt room of shelves and a desk, a summoning circle burned into its floor.
inline void study(Build &b) {
    const int R=b.r;
    const int h=std::clamp(openRadius(b,int(float(R)*.55f))-1,8,int(float(R)*.42f));
    const Rgb wall=stone(b),book1=rgb(110,50,40),book2=rgb(50,70,110),book3=rgb(120,100,60);
    for(int v=-h;v<=h;++v)for(int u=-h;u<=h;++u){
        if(std::max(std::abs(u),std::abs(v))!=h || std::min(std::abs(u),std::abs(v))<=2)continue;
        const int g=b.ground(u,v);if(g<=-999)continue;
        for(int z=1;z<=6;++z){const bool shelf=z>=2 && z<=5 && (z%2==0);
            const unsigned q=b.hash(u,v,z);
            b.put(u,v,g+z,shelf?(q%3u==0?book1:q%3u==1?book2:book3):b.vary(wall,u,v,z,4),Built);}
    }
    // the circle
    ring(0,-3,4.f,4.8f,[&](int u,int v,float){inlay(b,u,v,rgb(150,220,190),Glow);});
    for(int k=0;k<5;++k){const float a=float(k)*1.2566f;for(int s=1;s<=3;++s){int u,v;polar(a,float(s),u,v);inlay(b,u,v-3,rgb(110,180,150),Glow);}}
    // the desk, a candle and an open book
    const int du=-h+4,dv=h-4,g=b.ground(du,dv);
    if(g>-999){box(b,du-1,du+1,dv-1,dv,g+1,g+2,coffinWood(),Wood,3);b.put(du,dv,g+3,rgb(230,224,200));candle(b,du+1,dv-1,g+3);}
    b.chest(h-3,-h+3,2);
    b.guard(0,-3,1);
}
// M1 The Coffin Stack: coffins stacked against the wall like crates, one fallen open.
inline void stack(Build &b) {
    const int g=pad(b,5);
    const int w=std::max(b.wall,-b.r-4);
    wallMass(b,w,4,12);
    for(int layer=0;layer<3;++layer)for(int k=-1;k<=1;++k){if(layer==2 && k==1)continue;
        coffin(b,k*3-1,w+3,g+1+layer*2,false,true);}
    coffin(b,3,w+7,g+1,true,false);
    b.chest(-3,w+7,1);
}
// M2 The Hall of Effigies: stone tombs in a row, each with a knight lying on its lid.
inline void effigies(Build &b) {
    const int g=pad(b,7);
    for(int k=0;k<4;++k)tomb(b,-6+k*4,0,g,true,stone(b));
    for(int k=0;k<4;++k)candle(b,-6+k*4,5,g+1);
}
// M3 The Crawler Pit: a pit lined with bones, a ramp down, something in the bones.
inline void pit(Build &b) {
    const int g=pad(b,5);
    disc(0,0,3.5f,[&](int u,int v,float){b.level(u,v,g-3);inlay(b,u,v,b.vary(bone(),u,v,0,10));});
    for(int k=1;k<=2;++k)for(int u=-1;u<=1;++u)b.level(u,3+k,g-3+k);
    for(int k=0;k<6;++k){int u,v;polar(b.frac(k)*2.f*Pi,2.4f,u,v);skull(b,u,v,g-2);}
    b.chest(0,-2,1,0,g-2);
    b.guard(0,0,0);
}
// M4 The Mourner's Garden: grave mounds and leaning headstones, pale flowers glowing on them.
inline void garden(Build &b) {
    const int g=pad(b,6);
    for(int k=0;k<6;++k){const int u=-5+(k%3)*5,v=k<3?-2:3;
        box(b,u-1,u+1,v-1,v+1,g+1,g+1,mix(b.second(),rgb(80,70,60),7),Built,5);
        box(b,u,u,v-2,v-2,g+1,g+3,stone(b),Built,4);
        b.glow(u+(k%2?1:-1),v,g+2,rgb(200,214,190));}
}
// M5 The Gravedigger's Room: a little room dug into the wall: shovels, a cot, a lantern, a note.
const wchar_t *const diggerTexts[]={L"Read the gravedigger's note",L"Dug forty this year. Filled thirty-nine. The fortieth climbed out and I have not slept since."};
inline void digger(Build &b) {
    const int g=pad(b,3);
    const int w=std::max(b.wall,-b.r-3);
    const int d=std::max(2,std::min(5,rockDepth(b,w,3,5)));
    for(int v=w-d;v<=w;++v)for(int u=-3;u<=3;++u)b.dig(u,v,g,g+5);
    box(b,-3,-2,w-d,w-d+2,g+1,g+1,coffinWood(),Wood,3);b.put(-3,w-d,g+2,rgb(180,170,150),Wood);
    for(int k=0;k<2;++k){col(b,3,w-d+k,g+1,g+3,coffinWood(),Wood,2);b.put(3,w-d+k,g+1,iron());}
    b.glow(0,w-d,g+3,flame());b.put(0,w-d,g+2,iron());
    b.read(1,w,45,0);
    b.chest(-1,w-d,0);
}
// M6 The Drowned Crypt: a pooled crypt with one tomb on a dais above the water.
inline void drowned(Build &b) {
    const int g=pad(b,6);
    disc(0,0,5.5f,[&](int u,int v,float){b.pool(u,v,g,1);});
    box(b,-2,2,-4,4,g,g,stone(b),Built,3);
    tomb(b,0,0,g,false,stone(b));
    candle(b,-2,-4,g+1);candle(b,2,4,g+1);
    b.chest(0,5,1);
}
// M7 The Bell Crypt: a great bronze bell in a timber frame; ringing it wakes the dead.
inline void bell(Build &b) {
    const int g=pad(b,5);
    const int top=std::min(g+12,b.roof(0,0)-1);
    for(int k=-1;k<=1;k+=2){col(b,k*4,0,g+1,top,coffinWood(),Wood,3);col(b,k*4,1,g+1,g+2,coffinWood(),Wood,3);col(b,k*4,-1,g+1,g+2,coffinWood(),Wood,3);}
    for(int u=-4;u<=4;++u)b.put(u,0,top,coffinWood(),Wood);
    b.put(0,0,top-1,iron());
    const Rgb bronze=rgb(150,110,60);
    for(int z=0;z<5;++z){const float rr=1.f+float(z)*.5f;const int zz=top-2-z;
        ring(0,0,z==0?0.f:rr-1.f,rr,[&](int u,int v,float){b.put(u,v,zz,b.vary(bronze,u,v,zz,6),Built);});}
    b.scenery(2,3,45);
    b.guard(0,-4,0);
}
// S1 The Votive Niche: a niche of candles round a skull.
inline void votive(Build &b) {
    const int g=pad(b,2);
    const int w=std::max(b.wall,-b.r-3);
    wallMass(b,w,4,12);
    for(int u=-1;u<=1;++u)for(int z=2;z<=4;++z)b.hollow(u,w,g+z);
    for(int u=-1;u<=1;++u)b.put(u,w,g+1,stone(b));
    candle(b,-1,w,g+2);candle(b,1,w,g+2);skull(b,0,w,g+2);
    footing(b,0,w+1,g+1,stone(b));
}
// S2 The Open Coffin: a coffin with its lid leaning beside it, nothing inside.
inline void open(Build &b) {
    const int g=pad(b,3);
    for(int k=-2;k<=2;++k)for(int s=0;s<=1;++s){b.put(s,k,g+1,coffinWood(),Wood);}
    for(int k=-2;k<=2;++k){b.put(-1,k,g+2,coffinWood(),Wood);b.put(2,k,g+2,coffinWood(),Wood);}
    for(int k=-2;k<=2;++k)for(int z=1;z<=3;++z)if(z==1 || k%2==0)b.put(-3,k,g+z,shade(coffinWood(),10),Wood);
}
// S3 The Last Letter: a skeleton sat against a pillar with a letter.
const wchar_t *const letterTexts[]={L"Read the letter",L"Mother, the passages go round and round. I can hear water, but I can't find it. If someone brings this home, tell her I tried."};
inline void letter(Build &b) {
    const int g=pad(b,3);
    box(b,0,1,-2,-1,g+1,g+6,stone(b),Built,4);
    b.read(0,0,44,0);
}
// S4 The Bone Cairn: bones and skulls heaped and stacked by careful hands.
inline void cairnB(Build &b) {
    const int g=pad(b,3);
    b.blob(0.f,0.f,float(g),2.2f,2.2f,2.4f,[&](int u,int v,int h,Rgb &c,T &t){c=b.vary(bone(),u,v,h,12);t=Built;return h>g;});
    skull(b,0,0,g+3);b.put(0,1,g+3,b.dark());
}
// S5 The Rat Nest: a heap of rags and bones that squeaks.
inline void rats(Build &b) {
    const int g=pad(b,3);
    b.blob(0.f,0.f,float(g),2.f,2.f,1.6f,[&](int u,int v,int h,Rgb &c,T &t){c=(b.hash(u,v,h)%3u)?b.vary(rgb(110,96,80),u,v,h,8):bone();t=Built;return h>g;});
    b.guard(2,2,0);
}
// S6 The Collapsed Passage: fallen roof blocks heaped against the wall, a hand among them.
inline void rubble(Build &b) {
    const int g=pad(b,3);
    const int w=std::max(b.wall,-b.r-3);
    wallMass(b,w,4,12);
    for(int k=0;k<9;++k){const int u=-3+int(b.frac(k)*7.f),v=w+1+int(b.frac(k,1)*3.f);const int gg=b.ground(u,v);if(gg<=-999)continue;
        box(b,u,u,v,v,gg+1,gg+1+int(b.frac(k,2)*3.f)-(v-w)/2,stone(b),Built,6);}
    b.put(1,w+4,g+1,bone());b.put(1,w+5,g+1,bone());
}
// S7 The Epitaph Stone: a leaning headstone with a line someone still reads.
const wchar_t *const epitaphTexts[]={L"Read the epitaph",L"Here lies Old Wick, who kept the candles lit. Light one for him."};
inline void epitaph(Build &b) {
    const int g=pad(b,3);
    box(b,-1,1,0,0,g+1,g+3,stone(b),Built,4);b.put(0,0,g+4,stone(b));
    candle(b,0,2,g);
    b.read(1,2,45,0);
}
// S8 The Dripping Font: a stone basin filling drop by drop from a stalactite.
inline void font(Build &b) {
    const int g=pad(b,3);
    ring(0,0,.6f,1.8f,[&](int u,int v,float){col(b,u,v,g+1,g+2,stone(b),Built,3);});
    b.put(0,0,g+1,stone(b));b.put(0,0,g+2,rgb(90,110,120),Water);
    const int rf=b.roof(0,0);
    if(rf>-999)for(int z=1;z<=std::min(6,rf-g-6);++z)b.put(0,0,rf-z,b.vary(stone(b),0,0,z,5),Rock);
}
constexpr Def set[]={
    {"crypt.ossuary",L"The Ossuary Hall","A hall walled with stacked bones and skulls, a chandelier of candles over its altar.",
     Large,FitRegion,34,12,9,1,&ossuary,{},nullptr},
    {"crypt.chapel",L"The Chapel of Candles","A crypt chapel of pews and candle racks, a window of coloured light behind the altar.",
     Large,FitRegion,34,14,10,0,&chapel,{},nullptr},
    {"crypt.sealed",L"The Sealed Tomb","A family mausoleum whose inner crypt is sealed with a heavy slab.",
     Large,FitRegion,34,12,9,0,&sealed,{PuzzleOrder,4,"0132",0,L"The lids are cold. Nothing moves.",L"Somewhere inside, a slab grinds open."},tombTexts},
    {"crypt.cistern",L"The Weeping Cistern","A flooded burial vault where coffins float in black water among the columns.",
     Large,FitRegion,34,10,10,0,&cistern,{},nullptr},
    {"crypt.study",L"The Lich's Study","A crypt room of shelves and a desk, a circle still burning in its floor.",
     Large,FitRegion,34,8,9,1,&study,{},nullptr},
    {"crypt.stack",L"The Coffin Stack","Coffins are stacked against the wall like crates, the lowest burst open.",
     Medium,FitWall,5,8,10,0,&stack,{},nullptr},
    {"crypt.effigies",L"The Hall of Effigies","Stone knights lie on their tombs in a row, candles at their feet.",
     Medium,FitFloor,7,7,10,0,&effigies,{},nullptr},
    {"crypt.pit",L"The Crawler Pit","A pit lined with bones, and something moving under them.",
     Medium,FitFloor,5,5,9,0,&pit,{},nullptr},
    {"crypt.garden",L"The Mourner's Garden","Pale flowers glow on the grave mounds between leaning headstones.",
     Medium,FitFloor,6,5,10,0,&garden,{},nullptr},
    {"crypt.digger",L"The Gravedigger's Room","A little room dug into the wall with shovels, a cot and a cold lantern.",
     Medium,FitWall,4,6,9,0,&digger,{},diggerTexts},
    {"crypt.drowned",L"The Drowned Crypt","A lone tomb stands on a dais above the water that filled its crypt.",
     Medium,FitFloor,6,7,9,0,&drowned,{},nullptr},
    {"crypt.bell",L"The Bell Crypt","A great bronze bell hangs in a timber frame among the tombs.",
     Medium,FitFloor,5,13,9,0,&bell,{},nullptr},
    {"crypt.votive",L"The Votive Niche","Candles burn in a niche round a skull someone still tends.",
     Small,FitWall,3,6,10,0,&votive,{},nullptr},
    {"crypt.open",L"The Open Coffin","A coffin with its lid leaning beside it, and nothing inside.",
     Small,FitFloor,3,5,10,0,&open,{},nullptr},
    {"crypt.letter",L"The Last Letter","A skeleton sits against a pillar with a letter it never sent.",
     Small,FitFloor,3,8,10,0,&letter,{},letterTexts},
    {"crypt.cairn",L"The Bone Cairn","Bones and skulls heaped and stacked by careful hands.",
     Small,FitFloor,3,6,9,0,&cairnB,{},nullptr},
    {"crypt.rats",L"The Rat Nest","A heap of rags and bones that squeaks.",
     Small,FitFloor,3,4,8,0,&rats,{},nullptr},
    {"crypt.rubble",L"The Collapsed Passage","Fallen roof blocks are heaped against the wall, bones among them.",
     Small,FitWall,3,6,9,0,&rubble,{},nullptr},
    {"crypt.epitaph",L"The Epitaph Stone","A leaning headstone with a line someone still reads.",
     Small,FitFloor,3,6,10,0,&epitaph,{},epitaphTexts},
    {"crypt.font",L"The Dripping Font","A stone basin fills drop by drop from the stalactite above it.",
     Small,FitFloor,3,8,9,0,&font,{},nullptr},
};
}   // namespace cryptB
