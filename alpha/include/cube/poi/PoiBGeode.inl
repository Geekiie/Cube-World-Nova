// Geode Hollows (34): giant amethyst geode bubbles linked by crystal throats (CONTENT B, notes2222x\poi-b.md).
namespace geodeB {
using namespace kitB;
inline Rgb ame(){return rgb(140,86,190);}
inline Rgb lilac(){return rgb(206,168,236);}
inline Rgb deep(){return rgb(84,54,124);}
inline Rgb rind(const Build &b){return mix(b.main(),rgb(120,110,104),8);}
inline Rgb iron(){return rgb(70,68,76);}

// A crystal point from the ground at (u,v), leaning toward (tu,tv) by `lean` a level.
inline void point(const Build &b,int u,int v,int height,float rad,float lean,float tu,float tv,bool lit,Rgb c=ame()) {
    const int g=b.ground(u,v);if(g<=-999 || b.wet(u,v))return;
    const float dx=tu-float(u),dy=tv-float(v),L=std::max(1.f,dist(dx,dy));
    const int top=std::min(height,b.roof(u,v)-g-3);
    if(top<2)return;
    crystal(b,float(u),float(v),g,top+1,rad,dx/L*lean,dy/L*lean,c,lilac(),lit);
}

// L1 The Great Geode: a bowl whose rim bristles with crystal points leaning in, banded like agate, a cluster in it.
inline void great(Build &b) {
    const int R=b.r,g=b.middle(R/3);
    const float bowl=float(R)*.62f;
    disc(0,0,bowl,[&](int u,int v,float d){
        if(!buildable(b,u,v))return;
        const int sink=int((1.f-d/bowl)*4.f);
        b.level(u,v,std::min(b.ground(u,v),g-sink));
        const int band=int(d/2.2f)%4;
        inlay(b,u,v,b.vary(band==0?deep():band==1?ame():band==2?rind(b):mix(ame(),lilac(),8),u,v,0,5));
    });
    for(int k=0;k<46;++k){int u,v;polar(float(k)/46.f*2.f*Pi+b.frac(k)*.1f,float(R)*(.7f+.14f*b.frac(k,1)),u,v);
        if(std::abs(u)<5 || std::abs(v)<5)continue;
        point(b,u,v,5+int(b.frac(k,2)*10.f),1.2f+b.frac(k,3)*1.4f,.35f,0.f,0.f,k%3==0);}
    for(int k=0;k<5;++k){int u,v;polar(float(k)*1.2566f,2.2f,u,v);point(b,u+6,v+6,6+k*2,1.3f,.15f,float(u+6)*2.f,float(v+6)*2.f,true);}
}
// L2 The Resonant Chamber: rings of shards round a cradle of crystal; the Geode Heart pulses at its middle.
inline void heart(Build &b) {
    const int R=b.r;
    for(int ringN=0;ringN<3;++ringN){const float rr=float(R)*(.3f+.2f*float(ringN));const int n=10+ringN*6;
        for(int k=0;k<n;++k){int u,v;polar(float(k)/float(n)*2.f*Pi+float(ringN)*.2f,rr,u,v);
            if(std::abs(u)<4 || std::abs(v)<4)continue;
            point(b,u,v,2+ringN*2+int(b.frac(k,ringN)*3.f),.8f+.3f*float(ringN),.2f,0.f,0.f,ringN==0);}}
    // the cradle: crystals curling round a hollow, the hoard in it
    const int cu=-int(float(R)*.18f),cv=-int(float(R)*.18f)-6;
    for(int k=0;k<6;++k){int u,v;polar(float(k)*1.047f,3.2f,u,v);point(b,cu+u,cv+v,7,1.1f,.35f,float(cu),float(cv),k%2==0);}
    b.chest(cu,cv,2);
    b.guard(0,0,2);
}
// L3 The Prism Array: four prisms of different heights round a dais; light them from the shortest to the tallest
// and the crystal cage over the dais's chest shatters.
const wchar_t *const prismTexts[]={L"Light the first prism",L"Light the second prism",L"Light the third prism",L"Light the fourth prism",
    L"Read the dais inscription",L"The small light wakes the great. Begin with the least of them."};
inline void prisms(Build &b) {
    const int R=b.r;
    const int du=0,dv=-int(float(R)*.4f);
    const int g=pad(b,8,du,dv,4);
    const Rgb stone=mix(b.main(),rgb(150,140,160),6);
    disc(du,dv,7.5f,[&](int u,int v,float d){b.put(u,v,g+1,b.vary(d>6.5f?shade(stone,-10):stone,u,v,g,4),Built);});
    const int heights[4]={10,6,13,8};
    for(int k=0;k<4;++k){
        const int u=du+((k==1 || k==2)?6:-6),v=dv+(k<2?-6:6);
        b.pillar(u,v,g+2,g+1+heights[k],1.5f,ame(),Built,6);
        b.glow(u,v,g+2+heights[k],lilac());
        b.part(u+(u>du?-1:1),v+(v>dv?-1:1),k,45,k,g+2);
    }
    // the cage over the chest
    ring(du,dv,1.2f,2.3f,[&](int u,int v,float){for(int h=g+2;h<=g+4;++h)b.door(u,v,h,lilac());});
    for(int u=du-2;u<=du+2;++u)for(int v=dv-2;v<=dv+2;++v)b.door(u,v,g+5,lilac());
    b.chest(du,dv,2,Locked,g+2);
    b.read(du,dv+9,45,4);
}
// L4 The Rockling Quarry: cut faces with bare veins, crates of cut gems, a rail and its cart.
inline void quarry(Build &b) {
    const int R=b.r;
    const Rgb wood=rgb(104,82,60);
    // three cut faces: stepped rock mounds with crystal veins
    for(int k=0;k<3;++k){int u,v;polar(float(k)*2.094f+.6f,float(R)*.5f,u,v);const int g=b.ground(u,v);if(g<=-999)continue;
        for(int dv=-4;dv<=4;++dv)for(int dU=-4;dU<=4;++dU){const int gg=b.ground(u+dU,v+dv);if(gg<=-999)continue;
            const int h=g+std::max(0,5-std::max(std::abs(dU),std::abs(dv)));
            if(h>gg)col(b,u+dU,v+dv,gg+1,h,b.hash(u+dU,v+dv,k)%5u==0?ame():b.main(),Rock,5);}
        point(b,u,v,4,1.f,0.f,0.f,0.f,true);}
    // the rail along u, a cart on it
    for(int u=-int(float(R)*.6f);u<=int(float(R)*.6f);++u){inlay(b,u,-3,iron());inlay(b,u,-1,iron());if(u%3==0)inlay(b,u,-2,wood);}
    {const int g=b.ground(6,-2);if(g>-999){box(b,5,8,-3,-1,g+2,g+3,iron(),Built,3);box(b,6,7,-2,-2,g+4,g+4,ame(),Built,6);
        b.put(5,-3,g+1,rgb(40,40,44));b.put(8,-3,g+1,rgb(40,40,44));b.put(5,-1,g+1,rgb(40,40,44));b.put(8,-1,g+1,rgb(40,40,44));}}
    // crates of cut gems
    for(int k=0;k<3;++k){const int u=-8+k*3,v=6;const int g=b.ground(u,v);if(g<=-999)continue;
        box(b,u,u+1,v,v+1,g+1,g+2,wood,Wood,4);b.glow(u,v,g+3,lilac());if(k!=1)b.glow(u+1,v+1,g+3,ame());}
    b.chest(-9,9,1);
    b.guard(-10,-8,0);b.guard(10,8,0);
}
// L5 The Dark Geode: a geode where the crystals barely glow, like a night sky, round a still mirror pool.
inline void dark(Build &b) {
    const int R=b.r,g=b.middle(R/3);
    disc(0,-8,7.5f,[&](int u,int v,float d){b.pool(u,v,g,d<5.f?3:1);});
    ring(0,-8,7.6f,8.8f,[&](int u,int v,float){inlay(b,u,v,b.vary(deep(),u,v,0,4));});
    for(int k=0;k<36;++k){int u,v;polar(b.frac(k)*2.f*Pi,float(R)*(.6f+.25f*b.frac(k,1)),u,v);
        if(std::abs(u)<4 || std::abs(v)<4)continue;
        point(b,u,v,3+int(b.frac(k,2)*8.f),1.f+b.frac(k,3),.25f,0.f,0.f,false,deep());}
    // faint points on the roof
    for(int k=0;k<70;++k){int u,v;polar(b.frac(k,7)*2.f*Pi,float(R)*.85f*std::sqrt(b.frac(k,8)),u,v);
        const int rf=b.roof(u,v);if(rf<=-999)continue;b.glow(u,v,rf-1,k%4?mix(deep(),lilac(),9):lilac());}
    box(b,9,10,-6,-5,g+1,g+1,b.dark(),Rock,3);
    b.scenery(9,-3,45);
}
// M1 The Crystal Throat: a run of crystal ribs arching over the floor, their crowns lit.
inline void throat(Build &b) {
    const int g=pad(b,6);
    for(int k=-1;k<=2;++k){const int v=-5+k*3;arch(b,0,v,g,4,7+(k==0||k==1?1:0),1,1,true,ame(),Built);b.glow(0,v,g+7+(k==0||k==1?1:0),lilac());}
}
// M2 The Amethyst Garden: beds of small crystals in bands of colour.
inline void garden(Build &b) {
    const int g=pad(b,6);(void)g;
    for(int k=0;k<46;++k){int u,v;polar(b.frac(k)*2.f*Pi,6.f*std::sqrt(b.frac(k,1)),u,v);
        const float d=dist(float(u),float(v));
        const Rgb c=d<2.f?lilac():d<4.f?ame():deep();
        point(b,u,v,1+int(b.frac(k,2)*3.f),.6f,0.f,0.f,0.f,k%5==0,c);}
}
// M3 The Hound's Den: a hollow in the wall scattered with shards, the amethyst hound curled in it.
inline void den(Build &b) {
    const int g=pad(b,4);
    const int w=std::max(b.wall,-b.r-4);
    const int deep2=std::max(2,std::min(5,rockDepth(b,w,3,5)));
    for(int v=w-deep2;v<=w;++v)for(int u=-3;u<=3;++u)if(dist(float(u),float(v-w)*1.2f)<=float(deep2)+1.f)b.dig(u,v,g,g+6);
    for(int k=0;k<9;++k){int u,v;polar(b.frac(k)*2.f*Pi,2.f+3.f*b.frac(k,1),u,v);b.put(u,v+w,g+1,k%3?ame():lilac());}
    leavings(b,2,w+2,1);
    b.chest(0,w-deep2+1,2);
    b.guard(0,w+3,1);
}
// M4 The Split Geode: a stone egg as tall as a man, broken open, its lining glittering.
inline void split(Build &b) {
    const int g=pad(b,5);
    const float c=float(g)+3.5f;
    b.blob(0.f,0.f,c,4.5f,4.5f,4.5f,[&](int u,int v,int h,Rgb &col2,T &t){
        if(h<=g || u>1)return false;
        const float d=std::sqrt(float(u*u+v*v)+(float(h)-c)*(float(h)-c));
        if(d<2.8f)return false;
        if(d<3.7f){col2=(b.hash(u,v,h)%4u==0)?lilac():b.vary(ame(),u,v,h,8);t=(b.hash(u,v,h)%9u==0)?Glow:Built;return true;}
        col2=b.vary(rind(b),u,v,h,6);t=Rock;return true;});
    // the other half lying broken beside it
    b.blob(5.f,1.f,float(g),2.4f,3.f,1.6f,[&](int u,int v,int h,Rgb &col2,T &t){if(h<=g)return false;col2=h==g+1?ame():rind(b);t=Rock;return true;});
    b.glow(-1,0,g+1,lilac());
}
// M5 The Singing Stones: a ring of crystal columns of graded heights; strike them from the lowest note to the
// highest (the tallest sings lowest) and the shard cage over the chest falls.
const wchar_t *const singTexts[]={L"Strike the crystal",L"Strike the crystal",L"Strike the crystal",L"Strike the crystal",L"Strike the crystal",
    L"Read the scratched plinth",L"Low to high, as the miners sang going home."};
inline void sing(Build &b) {
    const int g=pad(b,6);
    const int heights[5]={7,3,9,5,11};
    for(int k=0;k<5;++k){int u,v;polar(float(k)*1.2566f+1.5708f,5.f,u,v);
        b.pillar(u,v,g+1,g+heights[k],1.1f,k%2?ame():mix(ame(),lilac(),6),Built,5);b.glow(u,v,g+heights[k]+1,lilac());
        int pu,pv;polar(float(k)*1.2566f+1.5708f,3.4f,pu,pv);b.part(pu,pv,k,45,k);}
    b.put(0,0,g+1,rind(b),Rock);
    ring(0,0,.5f,1.6f,[&](int u,int v,float){b.door(u,v,g+1,lilac());b.door(u,v,g+2,lilac());});
    b.door(0,0,g+3,lilac());
    b.chest(0,0,2,Locked,g+2);
    b.read(0,7,45,5);
}
// M6 The Prism Eye's Perch: a tall crystal spire, a floating eye keeping watch from its top.
inline void eye(Build &b) {
    const int g=pad(b,4);
    point(b,0,0,16,2.2f,0.f,0.f,0.f,true);
    for(int k=0;k<4;++k){int u,v;polar(float(k)*1.5708f+.5f,2.5f,u,v);point(b,u,v,5,1.f,.2f,float(u)*3.f,float(v)*3.f,false);}
    (void)g;
    b.guard(2,3,0);
}
// M7 The Shattered Expedition: a collapsed tent, a broken sledge spilling crystal, a journal.
const wchar_t *const expTexts[]={L"Read the journal",L"The singing woke something in the big hollow. We ran and left the sledge. Whoever finds this: do not hum."};
inline void expedition(Build &b) {
    const int g=pad(b,6);
    const Rgb cloth=rgb(150,130,110),wood=rgb(104,82,60);
    for(int v=-2;v<=2;++v)for(int u=-3;u<=0;++u){const int h=g+1+std::max(0,1-std::abs(u+1));b.put(u-2,v,h,b.vary(cloth,u,v,h,5),Wood);}
    col(b,-1,-3,g+1,g+2,wood,Wood,2);
    for(int v=-2;v<=3;++v){b.put(3,v,g+1,wood,Wood);b.put(5,v+1,g+1,wood,Wood);}
    box(b,3,5,0,1,g+2,g+2,wood,Wood,3);
    for(int k=0;k<5;++k){const int u=4+int(b.frac(k)*4.f),v=3+int(b.frac(k,1)*3.f);b.put(u,v,g+1,k%2?ame():lilac());}
    b.read(0,4,45,0);
    b.chest(-4,4,1);
}
// S1 The Gem Niche: a niche behind a curtain of thin hanging crystals, a little chest in it.
inline void niche(Build &b) {
    const int g=pad(b,2);
    const int w=std::max(b.wall,-b.r-3);
    wallMass(b,w,4,12);
    const int d=std::max(1,std::min(2,rockDepth(b,w,1,2)));
    for(int v=w-d;v<=w;++v)for(int u=-1;u<=1;++u)b.dig(u,v,g,g+5);
    for(int u=-1;u<=1;++u){b.put(u,w+1,g+5,lilac());if(u!=0)b.put(u,w+1,g+4,ame());b.put(u,w+1,g+6,lilac());}
    footing(b,-2,w+1,g+6,b.main(),Rock);footing(b,2,w+1,g+6,b.main(),Rock);
    b.chest(0,w-d+1,0);
}
// S2 The Mite Burrow: a crystal-fringed hole in the floor, mites stirring in it.
inline void burrow(Build &b) {
    const int g=pad(b,3);
    disc(0,0,1.6f,[&](int u,int v,float){b.level(u,v,g-2);});
    for(int k=0;k<8;++k){int u,v;polar(float(k)*.785f,2.4f,u,v);point(b,u,v,1+(k%3),.5f,.3f,0.f,0.f,k%4==0);}
    b.guard(0,3,0);
}
// S3 The Fallen Spike: a giant crystal point lying where it broke from the roof, in two pieces.
inline void spike(Build &b) {
    const int g=pad(b,5);
    for(int k=0;k<=10;++k){const float rr=std::max(.6f,2.2f-float(k)*.16f);const int u=-5+k+(k>5?1:0),v=(k>5?1:0);
        b.pillar(u,v,g+1,g+1+int(rr*1.5f),rr,k>8?lilac():ame(),Built,6);}
}
// S4 The Cracked Egg: a stone geode egg split along a glowing seam, a few coins inside.
inline void egg(Build &b) {
    const int g=pad(b,3);
    b.blob(0.f,0.f,float(g+2),2.2f,2.f,2.2f,[&](int u,int v,int h,Rgb &c,T &t){
        if(h<=g)return false;
        if(u==0 && v>=0){c=lilac();t=Glow;return true;}
        if(u==0)return false;
        c=b.vary(rind(b),u,v,h,6);t=Rock;return true;});
    b.chest(0,3,0);
}
// S5 The Crystal Roost: a crown of crystals hanging from the roof, bats among them.
inline void roost(Build &b) {
    const int g=pad(b,3);(void)g;
    for(int k=0;k<9;++k){int u,v;polar(b.frac(k)*2.f*Pi,3.f*std::sqrt(b.frac(k,1)),u,v);
        const int rf=b.roof(u,v);if(rf<=-999)continue;
        const int len=2+int(b.frac(k,2)*5.f);
        for(int z=1;z<=len;++z)b.put(u,v,rf-z,z==len?lilac():ame(),z==len?Glow:Built);}
    b.guard(0,0,0);
}
// S6 The Echo Bowl: a little bowl lined with crystal that answers every sound.
inline void echo(Build &b) {
    const int g=pad(b,4);
    disc(0,0,3.f,[&](int u,int v,float d){b.level(u,v,g-int(3.f-d));inlay(b,u,v,d<1.f?lilac():int(d)%2?ame():deep());});
    b.glow(0,0,b.ground(0,0),lilac());
    b.scenery(0,4,45);
}
// S7 The Cut Gem: a great faceted gem on a pedestal, set there by someone with a plaque.
const wchar_t *const gemTexts[]={L"Read the plaque",L"Cut by the hollow's last gemwright. Too heavy to steal. Please try."};
inline void gem(Build &b) {
    const int g=pad(b,3);
    box(b,-1,1,-1,1,g+1,g+2,rind(b),Built,3);
    for(int h=0;h<5;++h){const int r=h<2?h:4-h;for(int v=-r;v<=r;++v)for(int u=-r;u<=r;++u)if(std::abs(u)+std::abs(v)<=r)b.put(u,v,g+3+h,(u+v+h)&1?lilac():ame(),Glow);}
    b.read(0,2,45,0);
}
// S8 The Miner's Mark: a chalk cross on the wall and a pick dropped below it.
inline void mark(Build &b) {
    const int g=pad(b,2);
    const int w=std::max(b.wall,-b.r-3);
    wallMass(b,w,4,12);
    for(int k=-1;k<=1;++k){b.put(k,w,g+3+k,rgb(236,232,226));b.put(k,w,g+3-k,rgb(236,232,226));}
    b.put(0,w,g+1,rgb(236,232,226));
    b.put(1,w+2,g+1,rgb(104,82,60),Wood);b.put(2,w+2,g+1,rgb(104,82,60),Wood);b.put(3,w+2,g+1,rgb(150,150,156));b.put(3,w+3,g+1,rgb(150,150,156));
    b.scenery(-1,w+2,45);
}
constexpr Def set[]={
    {"geode.great",L"The Great Geode","A bowl banded like agate, its rim bristling with crystal points that lean in over it.",
     Large,FitRegion,34,16,10,0,&great,{},nullptr},
    {"geode.heart",L"The Resonant Chamber","Rings of crystal shards hum round a cradle of crystal, and something at the middle hums back.",
     Large,FitRegion,34,10,9,1,&heart,{},nullptr},
    {"geode.prisms",L"The Prism Array","Crystal prisms of different heights stand round a dais with a caged chest.",
     Large,FitRegion,34,16,9,0,&prisms,{PuzzleOrder,4,"1302",0,L"The prisms dim again.",L"The light runs prism to prism, and the cage shatters."},prismTexts},
    {"geode.quarry",L"The Rockling Quarry","Cut faces, a rail and crates of gems, worked now by the rocklings.",
     Large,FitRegion,34,10,10,0,&quarry,{},nullptr},
    {"geode.dark",L"The Dark Geode","A hollow where the crystals barely glow, held in a still pool like a night sky.",
     Large,FitRegion,34,10,10,0,&dark,{},nullptr},
    {"geode.throat",L"The Crystal Throat","Crystal ribs arch over the floor like the ribs of a throat, their crowns lit.",
     Medium,FitFloor,6,10,10,0,&throat,{},nullptr},
    {"geode.garden",L"The Amethyst Garden","Small crystals grow in beds of colour, pale at the middle and deep at the rim.",
     Medium,FitFloor,6,5,10,0,&garden,{},nullptr},
    {"geode.den",L"The Hound's Den","A hollow in the wall scattered with shards, where an amethyst hound sleeps on its hoard.",
     Medium,FitWall,5,7,8,1,&den,{},nullptr},
    {"geode.split",L"The Split Geode","A stone egg as tall as a man lies broken open, its lining glittering.",
     Medium,FitFloor,6,10,10,0,&split,{},nullptr},
    {"geode.sing",L"The Singing Stones","A ring of crystal columns, each a different height, round a caged chest.",
     Medium,FitFloor,6,13,9,0,&sing,{PuzzleOrder,5,"42031",0,L"The notes jar and fall silent.",L"The ring sings, and the shards over the chest fall away."},singTexts},
    {"geode.eye",L"The Prism Eye's Perch","A tall crystal spire where a floating eye keeps watch.",
     Medium,FitFloor,4,18,8,0,&eye,{},nullptr},
    {"geode.expedition",L"The Shattered Expedition","A collapsed tent and a sledge spilling crystal, left in a hurry.",
     Medium,FitFloor,6,5,9,0,&expedition,{},expTexts},
    {"geode.niche",L"The Gem Niche","A curtain of thin crystals hangs over a little niche in the wall.",
     Small,FitWall,3,7,10,0,&niche,{},nullptr},
    {"geode.burrow",L"The Mite Burrow","A hole in the floor fringed with crystal, something stirring in it.",
     Small,FitFloor,3,4,9,0,&burrow,{},nullptr},
    {"geode.spike",L"The Fallen Spike","A giant crystal point broke from the roof and lies snapped across the floor.",
     Small,FitFloor,5,6,10,0,&spike,{},nullptr},
    {"geode.egg",L"The Cracked Egg","A stone geode egg split along a glowing seam.",
     Small,FitFloor,3,6,10,0,&egg,{},nullptr},
    {"geode.roost",L"The Crystal Roost","A crown of crystals hangs from the roof, bats folded among them.",
     Small,FitFloor,3,10,8,0,&roost,{},nullptr},
    {"geode.echo",L"The Echo Bowl","A little bowl lined with crystal answers every sound.",
     Small,FitFloor,4,4,9,0,&echo,{},nullptr},
    {"geode.gem",L"The Cut Gem","A great faceted gem sits on a pedestal with a plaque.",
     Small,FitFloor,3,9,9,0,&gem,{},gemTexts},
    {"geode.mark",L"The Miner's Mark","A chalk cross on the wall, and a pick dropped below it.",
     Small,FitWall,3,6,9,0,&mark,{},nullptr},
};
}   // namespace geodeB
