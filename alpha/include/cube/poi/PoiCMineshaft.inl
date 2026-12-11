// 2.2.224 points of interest, CONTENT C: Haunted Mineshaft (look 52). An abandoned mine: timbered galleries, ore
// halls, miners' ghosts. Grey-violet rock, timber, iron, the ghost-teal light; dark.
namespace mineshaft {
using namespace ckit;
inline Rgb timber(){return rgb(92,70,50);}
inline Rgb oldTimber(){return rgb(74,58,44);}
inline Rgb iron(){return rgb(66,64,70);}
inline Rgb ore(){return rgb(176,120,84);}        // copper-bright ore in the rock
inline Rgb silver(){return rgb(190,196,206);}
// a mine prop set: two posts and a cap beam across the way (along u), `half` from the middle
inline void propSet(const Build &b,int u0,int v0,int half,int hgt,int axis=0){
    const Rgb w=timber();
    for(int s:{-half,half}){
        const int U=axis==0?u0+s:u0,V=axis==0?v0:v0+s;
        const int g=gnd(b,U,V),top=under(b,U,V,g+hgt,1);
        for(int h=g+1;h<=top;++h)b.put(U,V,h,b.vary(w,U,V,h,4),Wood);
    }
    const int g=gnd(b,u0,v0),top=under(b,u0,v0,g+hgt,1)+1;
    for(int s=-half-1;s<=half+1;++s){const int U=axis==0?u0+s:u0,V=axis==0?v0:v0+s;b.put(U,V,top,b.vary(w,U,V,top,4),Wood);}
}
// an ore cart on a rail (axis along u or v), its load of ore
inline void cart(const Build &b,int u,int v,int axis,bool loaded,bool tipped=false){
    const int g=gnd(b,u,v);
    for(int a=-1;a<=1;++a)for(int c=-1;c<=1;++c){
        const int U=axis==0?u+a:u+c,V=axis==0?v+c:v+a;
        if(tipped && c==1)continue;
        b.put(U,V,g+1,iron());
        if(std::abs(c)==1 || std::abs(a)==1)b.put(U,V,g+2,shade(iron(),8));
        else if(loaded)b.put(U,V,g+2,b.hash(U,V,7)%2?ore():b.vary(b.main(),U,V,g+2,6));
    }
    if(loaded && !tipped)b.put(u,v,g+3,ore());
}
// a straight rail along u (axis 0) or v from s0 to s1: iron rails on timber sleepers, inlaid
inline void rail(const Build &b,int u0,int v0,int s0,int s1,int axis){
    for(int s=s0;s<=s1;++s){
        for(int c=-1;c<=1;++c){
            const int U=axis==0?u0+s:u0+c,V=axis==0?v0+c:v0+s;
            const int g=b.ground(U,V);if(g<=-999)continue;
            if(c==0)b.put(U,V,g,(s&1)?oldTimber():b.vary(b.second(),U,V,g,4));
            else b.put(U,V,g,iron());
        }
    }
}
// a teal ghost lamp hung on a prop's cap: chain and cage
inline void ghostLamp(const Build &b,int u,int v,int h){b.put(u,v,h+1,iron());b.glow(u,v,h,b.shine());}

// ---------------------------------------------------------------- L1 The Great Headframe
const wchar_t *const headframeTexts[]={L"Read the winding log",L"Last cage up at the change of shift. Nobody rang for it again, and it is still up there."};
inline void headframe(Build &b){
    const Spot2 sp=pick(b,10,b.r/2,4,1);
    const int cu=sp.u,cv=sp.v,g=sp.g;
    room(b,cu-11,cv-11,cu+11,cv+11,g,std::max(14,sp.room));
    b.flatten(10,g,6,cu,cv);
    const Rgb w=timber();
    const int H=std::clamp(lowRoof(b,5,cu,cv)-g-6,12,28);
    // the shaft: a black square ringed by a raised timber collar, a gap where the cage lands
    for(int v=-2;v<=2;++v)for(int u=-2;u<=2;++u)b.put(cu+u,cv+v,g,rgb(12,11,14));
    walls(b,cu-3,cv-3,cu+3,cv+3,g+1,g+1,w,Wood,4);
    // four legs leaning in from the collar's corners to the head
    for(int su:{-1,1})for(int sv:{-1,1})rod(b,float(cu+4*su),float(cv+4*sv),float(g+1),float(cu+2*su),float(cv+2*sv),float(g+H),.6f,w,Wood,4);
    // cross braces every five, and the back stay down to the ground behind
    for(int k=5;k<H-2;k+=5){
        const float t=float(k)/float(H),o=4.f-2.f*t;
        for(int sv:{-1,1})rod(b,float(cu)-o,float(cv)+o*float(sv),float(g+k),float(cu)+o,float(cv)+o*float(sv),float(g+k),.5f,w,Wood,3);
        for(int su:{-1,1})rod(b,float(cu)+o*float(su),float(cv)-o,float(g+k),float(cu)+o*float(su),float(cv)+o,float(g+k),.5f,w,Wood,3);
    }
    const int bu=cu,bv=cv-std::min(14,H/2+4);
    rod(b,float(cu),float(cv-2),float(g+H-1),float(bu),float(bv),float(gnd(b,bu,bv)+1),.8f,oldTimber(),Wood,4);
    // the head: a platform and the sheave wheel standing on it
    box(b,cu-3,cv-3,cu+3,cv+3,g+H,g+H,oldTimber(),Wood,3);
    for(int a=0;a<24;++a){const float t=float(a)*.2618f;b.put(cu+int(std::lround(std::cos(t)*3.f)),cv,g+H+4+int(std::lround(std::sin(t)*3.f)),iron());}
    for(int h=g+H+1;h<=g+H+3;++h)b.put(cu,cv,h,iron());
    // the cage, hung high on its rope
    const int cz=g+H-7;
    for(int h=cz+4;h<g+H;++h)b.put(cu,cv,h,shade(iron(),-10));
    walls(b,cu-1,cv-1,cu+1,cv+1,cz,cz+3,iron(),Built,2);
    box(b,cu-1,cv-1,cu+1,cv+1,cz-1,cz-1,oldTimber(),Wood,2);
    b.glow(cu,cv,cz+1,b.shine());
    for(int su:{-1,1})b.glow(cu+3*su,cv+3,g+H/2,b.shine());
    // the rail out of the cage gate, and carts waiting on it
    rail(b,cu,cv+4,0,12,1);
    cart(b,cu,cv+7,1,true);cart(b,cu,cv+11,1,false);cart(b,cu-4,cv+9,1,true,true);
    // the winding house: a timber shed with its drum, the log on its desk, a chest
    const int hu=cu-9,hv=cv-3;
    b.flatten(4,g,2,hu,hv);
    walls(b,hu-3,hv-3,hu+3,hv+3,g+1,g+4,oldTimber(),Wood,4);
    box(b,hu-4,hv-4,hu+4,hv+4,g+5,g+5,shade(oldTimber(),-8),Wood,3);
    for(int h=g+1;h<=g+3;++h){b.put(hu+3,hv,h,{},Air);b.put(hu+3,hv+1,h,{},Air);}
    rod(b,float(hu-1),float(hv-2),float(g+2),float(hu+1),float(hv-2),float(g+2),.9f,iron());
    b.glow(hu,hv+2,g+4,b.shine());
    b.read(hu-1,hv+1,30,0);
    b.chest(hu+1,hv+1,1);
    b.guard(cu+7,cv+6,0);
}
// ---------------------------------------------------------------- L2 Foreman's Ore Hall
const wchar_t *const oreHallTexts[]={L"Read the foreman's ledger",L"Short again. Docked them all a day. Docked myself two, for letting the lamps go dark."};
inline void oreHall(Build &b){
    const Spot2 sp=pick(b,10,b.r/3,6,2);
    const int cu=sp.u,cv=sp.v,g=sp.g;
    const int R=std::min(14,b.r-12);
    // the hall carved square through whatever stood there
    room(b,cu-R-4,cv-R-4,cu+R+4,cv+R+4,g,12);
    b.flatten(R+3,g,6,cu,cv);
    // rows of props down the hall, a cap beam on each pair, a lamp on every other
    for(int v=-R;v<=R;v+=6)for(int su:{-1,1}){
        const int u=cu+su*(R-3),top=under(b,u,cv+v,g+9,1);
        for(int h=g+1;h<=top;++h)b.put(u,cv+v,h,b.vary(timber(),u,cv+v,h,4),Wood);
        for(int s=-1;s<=1;++s)b.put(u+s,cv+v,top+1,oldTimber(),Wood);
        if(((v+R)/6)%2==0)ghostLamp(b,u-su,cv+v,top-1);
    }
    // ore heaps along both walls, the rail down the middle
    for(int su:{-1,1})for(int k=-1;k<=1;++k)heap(b,cu+su*(R+1),cv+k*9,3.f,3,shade(b.main(),10),ore(),11+k);
    rail(b,cu,cv,-R,R,1);
    cart(b,cu,cv-4,1,true);cart(b,cu,cv+5,1,true,true);
    // the foreman's desk on a low dais at the back: ledger, lamp, hoard
    box(b,cu-4,cv-R-3,cu+4,cv-R+1,g+1,g+1,oldTimber(),Wood,3);
    box(b,cu-2,cv-R-1,cu+2,cv-R-1,g+2,g+2,timber(),Wood,2);
    b.glow(cu+2,cv-R-1,g+3,b.shine());
    b.read(cu-1,cv-R,30,0,g+2);
    b.chest(cu,cv-R-2,2,0,g+2);
    b.guard(cu,cv-R+4,2);
    b.guard(cu-6,cv+4,0);
}
// ---------------------------------------------------------------- L3 The Collapse
inline void collapse(Build &b){
    const int g=b.middle(10);
    b.flatten(std::min(14,b.r-8),g,8);
    // the fallen roof: a long rubble slope across the back half, broken props sticking out of it
    for(int v=-b.r+4;v<=-2;++v)for(int u=-b.r+4;u<=b.r-4;++u){
        const float d=std::hypot(float(u)*.7f,float(v+b.r/2));
        if(d>float(b.r)*.62f)continue;
        const int hh=int(std::lround((1.f-d/(float(b.r)*.62f))*9.f+b.frac(u,v,3)*2.f));
        const int G=gnd(b,u,v),top=under(b,u,v,G+hh,3);
        for(int h=G+1;h<=top;++h)b.put(u,v,h,(b.hash(u,v+h,5)%31u)==0?ore():b.vary(b.main(),u,v,h,7),Rock);
    }
    for(int k=0;k<5;++k){
        const int u=-12+k*6,v=-6-int(b.hash(k,9)%6u);
        rod(b,float(u),float(v),float(gnd(b,u,v)+2),float(u+2-int(b.hash(k,3)%5u)),float(v+3),float(gnd(b,u,v)+9),.5f,oldTimber(),Wood,4);
    }
    // a cart crushed at the slope's foot, a boot sticking out
    cart(b,-6,0,0,true,true);
    // the hoard dug into the rubble foot (in a little cleared mouth)
    for(int u=3;u<=6;++u)for(int v=-4;v<=-2;++v)for(int h=gnd(b,u,v)+1;h<=gnd(b,u,v)+4;++h)b.hollow(u,v,h);
    propSet(b,4,-2,2,4);
    b.chest(5,-3,2);
    b.guard(0,6,2);
}
// ---------------------------------------------------------------- L4 Lantern Procession Gallery (puzzle)
const wchar_t *const galleryTexts[]={L"Light the miner's lantern",L"Light the miner's lantern",L"Light the miner's lantern",
    L"Read the shift board",L"Every lamp lit before the door is opened. Company rule."};
inline void gallery(Build &b){
    const Spot2 sp=pick(b,6,b.r/3,6,3);
    const int cu=sp.u,g=sp.g;
    const int L=std::min(b.r-10,22);
    const int c0=sp.v;
    // the gallery: a timbered avenue carved straight along v, a prop set every four, two rows of lanterns
    room(b,cu-4,c0-L,cu+4,c0+L,g,9);
    int dark=0,n=0;
    const int sets=(2*L-4)/4+1;
    for(int v=-L+2;v<=L-2;v+=4,++n){
        propSet(b,cu,c0+v,4,7);
        const int top=under(b,cu,c0+v,g+7,1);
        const bool unlit=(n==1 || n==sets/2 || n==sets-2);
        for(int su:{-1,1}){
            if(unlit && su==1 && dark<3){b.put(cu+su*3,c0+v,top,iron());b.put(cu+su*3,c0+v,top-1,rgb(30,30,34));b.part(cu+su*3,c0+v+1,dark,46,dark);++dark;}
            else ghostLamp(b,cu+su*3,c0+v,top-1);
        }
    }
    // the sealed pay door at the back: boards across the gallery's end, the pay room beyond dug from the rock
    const int bv=c0-L-1;
    for(int v=bv-6;v<=bv;++v)for(int u=-3;u<=3;++u)b.dig(cu+u,v,g,g+6);
    for(int u=-3;u<=3;++u)for(int h=g+1;h<=g+5;++h)b.door(cu+u,bv,h,(u+h)%3?timber():iron());
    b.chest(cu,bv-4,2,Locked);
    b.glow(cu-2,bv-5,g+3,b.shine());b.glow(cu+2,bv-5,g+3,b.shine());
    b.read(cu+3,bv+2,45,3);
}
// ---------------------------------------------------------------- L5 The Glory Hole
inline void gloryHole(Build &b){
    const Spot2 sp=pick(b,12,b.r/3,8,4);
    const int cu=sp.u,cv=sp.v,g=sp.g;
    const int R=std::min(b.r-8,20);
    room(b,cu-R-2,cv-R-2,cu+R+2,cv+R+2,g,12);
    // an open stope: benches stepping down, one a ring, to a teal-lit sump at the bottom
    for(int v=-R;v<=R;++v)for(int u=-R;u<=R;++u){
        const float d=std::sqrt(float(u*u+v*v));if(d>float(R))continue;
        Cell *c=b.cell(cu+u,cv+v);if(!c || !(c->flags&Open))continue;
        const int step=int((float(R)-d)/2.f);
        if(d<4.f){b.pool(cu+u,cv+v,g-step+1,2);continue;}
        b.level(cu+u,cv+v,g-step);
        // each bench's lip edged in timber cribbing
        if(int((float(R)-d)*2.f)%4==3 && (b.hash(u,v,5)%3u)!=0)b.put(cu+u,cv+v,g-step,oldTimber(),Wood);
    }
    // ore veins glowing teal in the benches, a ladder of timber down one side
    for(int k=0;k<12;++k){
        const float a=float(k)*.5236f;const float d=5.f+float(k%4)*3.5f;
        const int u=cu+int(std::lround(std::cos(a)*d)),v=cv+int(std::lround(std::sin(a)*d));
        b.put(u,v,gnd(b,u,v),k%3?ore():b.shine(),k%3?Built:Glow);
    }
    for(int s=4;s<=R;++s)b.put(cu-s,cv,gnd(b,cu-s,cv),timber(),Wood);
    b.chest(cu+4,cv+3,1);
    b.guard(cu+R-4,cv-R/2,0);
}
// ---------------------------------------------------------------- M1 Payroll Strongroom (seam)
const wchar_t *const strongroomTexts[]={L"Take the paymaster's key",L"A heavy brass key on a chain, stamped PAY."};
inline void strongroom(Build &b){
    const int g=b.middle(4);b.flatten(5,g,4);
    // the company strongroom: a dressed-stone block, its iron door torn off its hinges, the strongbox inside still
    // shut; the paymaster lies a little way off with the key on him
    const Rgb st=shade(b.accent(),-10);
    walls(b,-3,-4,3,1,g+1,g+5,st,Built,4);
    box(b,-4,-5,4,2,g+6,g+6,shade(st,-8),Built,3);
    for(int h=g+1;h<=g+4;++h){b.put(0,1,h,{},Air);b.put(-1,1,h,{},Air);}
    box(b,-3,3,-1,3,g+1,g+1,iron(),Built,2);                 // the door, lying on the floor
    b.glow(2,0,g+4,b.shine());
    heap(b,1,-2,1.5f,1,shade(b.main(),6),silver(),4);
    b.chest(-1,-2,2,KeyLocked);
    skeleton(b,4,5,1,rgb(210,204,186));
    b.key(5,4,3,46,0);
}
// ---------------------------------------------------------------- M2 Ore Cart Junction
inline void junction(Build &b){
    const int g=b.middle(8);b.flatten(8,g,5);
    rail(b,0,0,-9,9,0);rail(b,0,0,0,9,1);
    // the turntable: an iron disc inlaid where they meet
    for(int v=-2;v<=2;++v)for(int u=-2;u<=2;++u)if(u*u+v*v<=5)b.put(u,v,g,shade(iron(),(u+v)&1?6:-4));
    cart(b,-7,0,0,false,true);cart(b,6,2,0,false,true);
    cart(b,0,6,1,true);
    propSet(b,0,-3,6,6);
    ghostLamp(b,0,-3,under(b,0,-3,g+6,1)-1);
    b.chest(0,8,0);
}
// ---------------------------------------------------------------- M3 Shaft Spider Nest
inline void spiderDrift(Build &b){
    const int g=b.middle(3);b.flatten(4,g,3);
    // an old drift running back into the rock, its props webbed from corner to corner overhead
    const int back=wallRoom(b,3,10,g,6);
    const Rgb silk=rgb(218,220,212);
    for(int v=back+1;v<=0;v+=4){
        propSet(b,0,v,3,5);
        rod(b,-3.f,float(v),float(g+5),3.f,float(v+3),float(g+4),.2f,silk,Built,0);
        rod(b,3.f,float(v),float(g+5),-3.f,float(v+3),float(g+4),.2f,silk,Built,0);
        for(int h=g+3;h<=g+5;++h){b.put(-3,v+2,h,silk);b.put(3,v+1,h,silk);}
    }
    for(int k=0;k<4;++k){const int su=(k&1)?2:-2,v=back+1+int(b.hash(k,5)%unsigned(std::max(1,-back)));b.put(su,v,g+1,silk);b.put(su,v,g+2,shade(silk,-12));}
    skeleton(b,1,back+2,1,rgb(210,204,186));
    b.chest(-1,back+1,1);
    b.guard(0,1,0);
}
// ---------------------------------------------------------------- M4 The Bell Station
const wchar_t *const bellTexts[]={L"Ring the signal bell",L"Read the signal card",L"One ring: cage up. Two: cage down. Three: man hurt, send the cage."};
inline void bellStation(Build &b){
    const int g=b.middle(6);b.flatten(6,g,4);
    // a small shaft mouth with a timber collar, the bell on its frame beside it
    for(int v=-6;v<=-3;++v)for(int u=-2;u<=1;++u)b.put(u,v,g,rgb(12,11,14));
    walls(b,-3,-7,2,-2,g+1,g+1,timber(),Wood,4);
    for(int su:{-1,1})for(int h=g+1;h<=g+6;++h)b.put(3+su,0,h,timber(),Wood);
    for(int u=2;u<=4;++u)b.put(u,0,g+7,oldTimber(),Wood);
    b.put(3,0,g+6,rgb(150,120,70));b.put(3,0,g+5,rgb(170,140,80));
    b.part(3,1,0,46,0);
    // the cage waits at the collar, behind its gate: it opens when the bell is answered
    for(int h=g+1;h<=g+3;++h){b.door(-2,-2,h,iron());b.door(1,-2,h,iron());}
    b.chest(-1,-4,1,Locked);
    b.read(-4,1,45,1);
    ghostLamp(b,-3,-1,under(b,-3,-1,g+5,1));
}
// ---------------------------------------------------------------- M5 Powder Magazine
const wchar_t *const powderTexts[]={L"Read the warning board",L"No flame past this board. That means you, Gudrun."};
inline void powder(Build &b){
    const int g=b.middle(3);b.flatten(4,g,3);
    // the powder store cut back into the rock behind a warning board, lined with dressed stone, kegs stacked inside
    const int back=wallRoom(b,4,7,g,5);
    const int w=std::max(b.wall,-(b.r+4));
    for(int v=back;v<=w;++v)for(int u=-4;u<=4;++u)if(std::abs(u)==4 || v==back)b.put(u,v,g+1,b.vary(shade(b.accent(),-8),u,v,g,4));
    const Rgb keg=rgb(112,78,52),hoop=iron();
    for(int k=0;k<6;++k){const int u=-3+k%3,v=back+1+(k/3)*2;
        for(int h=g+1;h<=g+1+int(k%3);++h)b.put(u,v,h,(h-g)%2?keg:hoop,Wood);}
    for(int k=0;k<3;++k)b.put(3,back+1+k*2,g+1,keg,Wood);
    b.glow(0,back+1,g+3,rgb(220,70,60));
    for(int h=g+1;h<=g+3;++h)b.put(3,1,h,timber(),Wood);
    b.put(2,1,g+3,rgb(180,50,40));b.put(4,1,g+3,rgb(180,50,40));
    b.read(3,2,45,0);
    b.chest(1,back+2,1);
    b.guard(0,w,0);
}
// ---------------------------------------------------------------- M6 Flooded Sump
inline void sump(Build &b){
    const int g=b.middle(7);b.flatten(8,g,5);
    for(int v=-5;v<=3;++v)for(int u=-5;u<=5;++u)if(u*u+v*v*1.4f<=28.f)b.pool(u,v-1,g,3);
    // ore glittering on the bottom
    for(int k=0;k<9;++k){const int u=int(b.hash(k,4)%9u)-4,v=int(b.hash(k,8)%7u)-5;if(b.wet(u,v))b.put(u,v,gnd(b,u,v),k%3?ore():b.shine(),k%3?Built:Glow);}
    // the dead pump: a wheel frame at the edge with its rising main
    for(int h=g+1;h<=g+7;++h){b.put(-7,-2,h,timber(),Wood);b.put(-7,2,h,timber(),Wood);}
    for(int a=0;a<20;++a){const float t=float(a)*.314f;b.put(-7,int(std::lround(std::cos(t)*2.5f)),g+5+int(std::lround(std::sin(t)*2.5f)),oldTimber(),Wood);}
    rod(b,-6.f,0.f,float(g+1),-3.f,0.f,float(g),.4f,iron());
    b.chest(6,-4,1);
}
// ---------------------------------------------------------------- M7 Miners' Bunkhouse
const wchar_t *const bunkTexts[]={L"Read the diary",L"Bread's gone hard. Hans swears he hears singing in the east drift. Tomorrow I'll ask for the west."};
inline void bunkhouse(Build &b){
    const int g=b.middle(6);b.flatten(7,g,4);
    // a timber bunkhouse: plank walls, a door at the front, bunks two high inside, the table still set
    walls(b,-5,-4,5,4,g+1,g+4,oldTimber(),Wood,4);
    box(b,-6,-5,6,5,g+5,g+5,shade(oldTimber(),-10),Wood,3);
    for(int h=g+1;h<=g+3;++h){b.put(0,4,h,{},Air);b.put(1,4,h,{},Air);}
    for(int su:{-1,1})for(int v=-3;v<=1;v+=2){
        const int u=su*4;
        b.put(u,v,g+1,timber(),Wood);b.put(u,v+1,g+1,timber(),Wood);b.put(u,v,g+3,timber(),Wood);b.put(u,v+1,g+3,timber(),Wood);
    }
    box(b,-1,-1,1,0,g+1,g+1,timber(),Wood,2);
    box(b,-1,-3,0,-3,g+1,g+2,iron(),Built,3);b.put(-1,-3,g+3,shade(iron(),-12));b.put(-1,-3,g+4,shade(iron(),-12));
    b.glow(0,0,g+4,b.shine());
    b.read(1,1,46,0);
    b.chest(2,-3,1);
    ghostLamp(b,3,5,g+4);
}
// ---------------------------------------------------------------- small finds
const wchar_t *const canaryTexts[]={L"Read the little marker",L"Pip. Warned us twice. Third time we listened."};
inline void canary(Build &b){
    const int g=b.middle(2);b.flatten(2,g,2);
    for(int h=g+1;h<=g+4;++h)b.put(0,-1,h,timber(),Wood);
    walls(b,-1,-2,1,0,g+5,g+6,rgb(170,140,80),Built,0);b.put(0,-1,g+7,rgb(170,140,80));
    b.put(0,1,g+1,shade(b.main(),-6));b.put(1,1,g+1,shade(b.main(),-6));
    b.read(0,2,45,0);
}
inline void tally(Build &b){
    const int g=b.middle(3);b.flatten(3,g,3);
    const int w=std::max(b.wall,-6);
    for(int v=w;v<=-2;++v)for(int u=-3;u<=3;++u)b.dig(u,v,g,g+7);
    for(int u=-3;u<=3;++u)for(int h=g+1;h<=g+6;++h)b.put(u,w-1,h,b.vary(b.main(),u,w-1,h,4),Rock);
    for(int u=-3;u<=3;++u)for(int h=g+2;h<=g+5;h+=2)if((u+3)%5!=4 || h==g+5)b.put(u,w-1,h,shade(b.accent(),24),Rock);
    rod(b,2.f,float(w),float(g+1),2.f,float(w+1),float(g+3),.3f,timber(),Wood,2);
    b.scenery(0,w+1,45);
}
const wchar_t *const lanternMinerTexts[]={L"Read the note in his hand",L"Lamp's still good. Legs aren't. Tell Mother I found the seam."};
inline void lanternMiner(Build &b){
    const int g=b.middle(3);b.flatten(3,g,2);
    const Rgb bone=rgb(210,204,186);
    box(b,-1,-1,1,-1,g+1,g+1,shade(b.main(),-4),Rock,4);           // the rock he leant on
    b.put(0,0,g+1,bone);b.put(0,0,g+2,bone);b.put(0,0,g+3,shade(bone,8));   // sitting: spine and skull
    b.put(-1,1,g+1,bone);b.put(1,1,g+1,bone);
    b.put(1,0,g+2,iron());b.glow(1,1,g+2,b.shine());
    b.read(0,2,44,0);
}
inline void richSeam(Build &b){
    const int g=b.middle(3);b.flatten(3,g,3);
    const int w=std::max(b.wall,-5);
    for(int v=w;v<=-2;++v)for(int u=-3;u<=3;++u)b.dig(u,v,g,g+7);
    // a bright vein snaking across the face, a pick left in it; the lode itself is mineable
    for(int u=-4;u<=4;++u){const int h=g+3+int(std::lround(std::sin(float(u)*.7f)*1.5f));
        for(int z=0;z<2;++z)b.put(u,w-1,h+z,(u+z)%3?ore():silver(),Rock);
        b.put(u,w-2,h,ore(),Rock);}
    rod(b,1.f,float(w),float(g+2),1.f,float(w+2),float(g+4),.3f,timber(),Wood,2);
    Spot q;int x,y;b.at(0,w,x,y);q.x=short(x);q.y=short(y);q.kind=Lode;b.G.spots.push_back(q);
    b.chest(-2,w+1,0);
}
const wchar_t *const propShrineTexts[]={L"Read the carved prayer",L"Hold the roof, hold the lamp, bring us up."};
inline void propShrine(Build &b){
    const int g=b.middle(3);b.flatten(3,g,2);
    propSet(b,0,-1,2,6);
    for(int h=g+2;h<=g+4;++h)b.put(0,-2,h,oldTimber(),Wood);
    b.put(-1,-2,g+3,timber(),Wood);b.put(1,-2,g+3,timber(),Wood);        // a carved pick on the cross piece
    for(int u:{-1,1}){b.put(u,0,g+1,rgb(220,214,190));b.glow(u,0,g+2,b.shine());}
    b.read(0,1,45,0);
}
inline void winze(Build &b){
    const int g=b.middle(3);b.flatten(4,g,3);
    // a narrow pit stepping down in a tight spiral of timber treads to a coin chest at its foot
    for(int k=0;k<6;++k){
        static const signed char path[6][2]={{1,1},{1,0},{1,-1},{0,-1},{-1,-1},{-1,0}};
        b.level(path[k][0],path[k][1],g-1-k);b.put(path[k][0],path[k][1],g-1-k,timber(),Wood);
    }
    b.level(0,0,g-6);b.level(-1,1,g-6);b.level(0,1,g-1);
    ring(b,0,0,g+1,2.f,2.6f,timber(),Wood,4);
    b.put(0,2,g+1,{},Air);b.put(1,2,g+1,{},Air);
    b.chest(-1,1,1,0,g-5);
}
inline void ladderShaft(Build &b){
    const int g=b.middle(3);b.flatten(3,g,2);
    const int w=std::max(b.wall,-4);
    const int top=std::min(g+10,lowRoof(b,2,0,w+1)-3);
    // a stepped ledge up the face (one a block), the ladder rails beside it, a cache on the ledge
    for(int u=-2;u<=2;++u){b.dig(u,w,g,g+12);b.dig(u,w-1,g,g+12);}
    for(int k=1;k<=top-g;++k){const int u=-2+((k-1)%5);const int v=w-((k-1)/5)%2;
        footing(b,u,v,u,v,g+k,shade(b.main(),-4),Rock,4);}
    for(int h=g+1;h<=top;++h){b.put(3,w,h,oldTimber(),Wood);if(h%3==0)b.put(3,w+1,h,timber(),Wood);}
    b.chest(2,w-1,1,0,g+std::min(top-g,5)+1);
}
inline void helmets(Build &b){
    const int g=b.middle(3);b.flatten(3,g,2);
    const Rgb tin=rgb(120,112,96);
    for(int k=0;k<7;++k){const int u=int(b.hash(k,1)%5u)-2,v=int(b.hash(k,6)%5u)-2;const int G=gnd(b,u,v);b.put(u,v,G+1+(k>4?1:0),b.vary(tin,u,v,k,8));}
    b.glow(0,0,g+5,b.shine());
    b.scenery(1,2,45);
}
constexpr Def set[]={
    {"mineshaft.headframe",L"The Great Headframe","A winding tower still stands over the old main shaft, its cage hung where the last shift left it.",
     Large,FitRegion,34,26,10,0,&headframe,{},headframeTexts},
    {"mineshaft.orehall",L"The Foreman's Ore Hall","The foreman still keeps his hall, and his whistle carries a long way down here.",
     Large,FitRegion,34,14,10,1,&oreHall,{},oreHallTexts},
    {"mineshaft.collapse",L"The Collapse","The roof came down on this hall, and something in the rubble is still moving.",
     Large,FitRegion,34,14,8,2,&collapse,{},nullptr},
    {"mineshaft.gallery",L"The Lantern Gallery","The miners' lanterns still burn in two lines down this gallery, all but three.",
     Large,FitRegion,34,10,9,0,&gallery,{PuzzleAll,3,nullptr,0,L"The door does not move. Somewhere in the gallery a lamp is still dark.",L"The last lamp catches, and the boards of the pay door swing in."},galleryTexts},
    {"mineshaft.gloryhole",L"The Glory Hole","An old open stope, worked down in benches until the miners struck water.",
     Large,FitRegion,34,14,8,1,&gloryHole,{},nullptr},
    {"mineshaft.strongroom",L"The Payroll Strongroom","The company's strongroom stands broken open, but the strongbox inside is still locked.",
     Medium,FitFloor,7,9,9,1,&strongroom,{PuzzleNone,3,nullptr,0,nullptr,nullptr},strongroomTexts},
    {"mineshaft.junction",L"Three Rails Junction","Three rail spurs meet at an old turntable where one loaded cart never left.",
     Medium,FitFloor,10,9,8,0,&junction,{},nullptr},
    {"mineshaft.spiderdrift",L"The Webbed Drift","Webs fill an old side drift from prop to prop.",
     Medium,FitWall,5,7,8,0,&spiderDrift,{},nullptr},
    {"mineshaft.bell",L"The Bell Station","A signal bell hangs beside a shaft mouth, and somebody still answers it.",
     Medium,FitFloor,7,9,9,0,&bellStation,{PuzzleAll,1,nullptr,0,nullptr,L"Far below, a chain rattles. The cage gate swings open."},bellTexts},
    {"mineshaft.powder",L"The Powder Magazine","The old powder store, where claim jumpers now sleep among the kegs.",
     Medium,FitWall,5,6,7,1,&powder,{},powderTexts},
    {"mineshaft.sump",L"The Flooded Sump","The pumps stopped and the sump filled; ore still glints under the water.",
     Medium,FitFloor,9,9,7,0,&sump,{},nullptr},
    {"mineshaft.bunkhouse",L"The Miners' Bunkhouse","Bunks for a whole shift in a timbered room, the table still set.",
     Medium,FitFloor,7,8,8,0,&bunkhouse,{},bunkTexts},
    {"mineshaft.canary",L"The Canary's Grave","A tiny grave under an empty birdcage, marked with more care than most.",
     Small,FitFloor,3,9,8,0,&canary,{},canaryTexts},
    {"mineshaft.tally",L"The Tally Wall","Days are counted in scratches across a smooth face of rock.",
     Small,FitWall,4,9,8,0,&tally,{},nullptr},
    {"mineshaft.lanternminer",L"The Last Lantern","A miner sat down here to rest beside his lantern, and it is still lit.",
     Small,FitFloor,3,6,8,0,&lanternMiner,{},lanternMinerTexts},
    {"mineshaft.richseam",L"The Untouched Seam","A bright seam the company never reached runs across the rock.",
     Small,FitWall,4,9,8,0,&richSeam,{},nullptr},
    {"mineshaft.propshrine",L"The Prop Shrine","A miners' shrine carved into a prop, for safe shifts.",
     Small,FitFloor,3,8,8,0,&propShrine,{},propShrineTexts},
    {"mineshaft.winze",L"The Echoing Winze","A narrow winze steps down into the dark, and something echoes back.",
     Small,FitFloor,4,6,7,0,&winze,{},nullptr},
    {"mineshaft.laddershaft",L"The Broken Ladder","A climb up the old face to a ledge the miners used.",
     Small,FitWall,4,12,7,0,&ladderShaft,{},nullptr},
    {"mineshaft.helmets",L"The Lost Shift","The helmets of a lost shift lie where they were left, a ghost light over them.",
     Small,FitFloor,3,7,8,0,&helmets,{},nullptr},
};
}   // namespace mineshaft
