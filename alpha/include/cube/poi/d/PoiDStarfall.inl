// 2.2.224 CONTENT D: Starfall Crater (98): a meteor crater open to the stars, rings descending to the fallen star
// (notes2222x\poi-d.md 8). Ash-grey rock and fused glass, meteorite iron, star-gold crystal and light.
namespace d_starfall {
inline Rgb star(){return rgb(255,222,120);}
inline Rgb starPale(const Build &b){return b.shine();}
inline Rgb meteor(){return rgb(72,64,62);}
inline Rgb glass(){return rgb(112,124,132);}
inline Rgb brass(){return rgb(176,140,70);}
inline Rgb timber(){return rgb(98,76,56);}
inline Rgb ash(){return rgb(100,96,100);}
inline Rgb iron2(){return rgb(84,80,86);}
// A star crystal: a tall gold point, lit at its tip.
inline void crystal(const Build &b,float u,float v,int g,int tall,float r,float lu=0.f,float lv=0.f)
    {dset::spike(b,u,v,g,tall,r,mix(star(),rgb(160,120,60),6),Built,lu,lv,star(),true);}
// A lump of meteorite iron with gold seams.
inline void meteorite(const Build &b,float u,float v,float h,float R,int seams)
{
    b.blob(u,v,h,R,R*.9f,R*.8f,[&](int U,int V,int H,Rgb &c,unsigned char &t){
        const bool seam=((U*3+V*5+H*7+512)%seams)==0;c=seam?star():b.vary(meteor(),U,V,H,8);t=seam?Glow:Built;return true;});
}
// ------------------------------------------------------------------------------------------------------- large
inline void fallenStar(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    // The inner crater: a ring wall of thrown rock, the floor fused to glass, the star itself at its heart.
    for(int v=-17;v<=17;++v)for(int u=-17;u<=17;++u){const float d=std::hypot(float(u),float(v));if(d>17.f || !b.open(u,v) || b.wet(u,v))continue;
        if(d<=11.f){b.level(u,v,g-2+int(d/6.f));b.up(u,v,0,b.vary(d<7.f?glass():ash(),u,v,0,6));}
        else{const int rim=std::clamp(int(4.f-std::fabs(d-14.f)*1.3f),0,4);
             const bool gap=std::fabs(std::atan2(float(v),float(u))-1.5708f)<.25f;
             if(!gap)dset::S(b,u,v,g+1,g+rim,b.vary(b.second(),u,v,g,6),Rock);}}
    meteorite(b,0.f,-2.f,float(g+2),4.f,5);
    for(int q=0;q<6;++q){const float a=float(q)*1.047f;crystal(b,std::cos(a)*6.5f,std::sin(a)*6.5f-2.f,g-1,3+int(b.hash(q)%3u),1.f,std::cos(a)*3.f,std::sin(a)*3.f);}
    b.guard(0,4,2);
    b.chest(0,-8,2);
}
inline void observatory(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    // Terraced rings rising outward like an amphitheatre round the dais; gold stars set in the risers.
    for(int v=-19;v<=19;++v)for(int u=-19;u<=19;++u){const float d=std::hypot(float(u),float(v));if(d>19.f || !b.open(u,v) || b.wet(u,v))continue;
        if(v>4 && std::abs(u)<=2)continue;   // the aisle in from the front
        const int up=std::clamp(int((d-6.f)/3.f),0,4);b.level(u,v,g+up);
        b.up(u,v,0,b.vary(((int(d)%3)==0 && ((u*7+v*3+64)%11)==0)?star():b.second(),u,v,0,4),((int(d)%3)==0 && ((u*7+v*3+64)%11)==0)?Glow:Built);}
    // The telescope: a brass tube on a mount pointing up at the dark.
    dset::plinth(b,0,0,g,2,2,1,b.dark());
    dset::S(b,0,0,g+2,g+4,brass());
    dset::tube(b,-2.f,2.f,float(g+4),0.f,0.f,float(g+6),3.f,-3.f,float(g+10),1.2f,.8f,brass());
    dset::P(b,3,-3,g+11,starPale(b),Glow);
    b.guard(0,-8,0);
    b.chest(0,-3,1);
}
inline void glassBowl(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    for(int v=-18;v<=18;++v)for(int u=-18;u<=18;++u){const float d=std::hypot(float(u),float(v));if(d>18.f || !b.open(u,v) || b.wet(u,v))continue;
        const int down=std::clamp(int((18.f-d)/3.f),0,5);b.level(u,v,g-down);
        b.up(u,v,0,b.vary(mix(glass(),starPale(b),down),u,v,0,4));}
    for(int v=-3;v<=3;++v)for(int u=-3;u<=3;++u)if(u*u+v*v<=9)b.pool(u,v,g-5,1);
    for(int q=0;q<10;++q){const float a=float(q)*.628f+.2f;crystal(b,std::cos(a)*17.f,std::sin(a)*17.f,dset::G(b,int(std::cos(a)*17.f),int(std::sin(a)*17.f)),
        4+int(b.hash(q)%6u),1.4f,-std::cos(a)*2.f,-std::sin(a)*2.f);}
    b.chest(0,5,1);
}
inline void dig(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    // Terraces cut down into the crater floor toward the back, a timber scaffold, carts, a winch over the deepest cut.
    for(int v=-18;v<=6;++v)for(int u=-14;u<=14;++u){if(!b.open(u,v) || b.wet(u,v))continue;
        const int down=std::clamp((2-v)/3,0,6);if(down>0){b.level(u,v,g-down);if(((u+64)%5)==0)b.up(u,v,0,meteor());}}
    for(int k=0;k<3;++k){const int v=-4-k*5;for(int u=-10;u<=10;u+=5){dset::S(b,u,v,g-k*2+1-3,g+3-k,timber(),Wood);}
        for(int u=-10;u<=10;++u)dset::P(b,u,v,g+3-k,timber(),Wood);}
    // the winch
    for(int s:{-1,1})dset::S(b,s*2,-16,dset::G(b,s*2,-16)+1,g+2,timber(),Wood);
    for(int u=-2;u<=2;++u)dset::P(b,u,-16,g+3,timber(),Wood);
    for(int h=g-4;h<=g+2;++h)dset::P(b,0,-15,h,rgb(150,130,90));
    // ore carts
    for(int k=0;k<2;++k){const int u=-6+k*12,v=2;const int gg=dset::G(b,u,v);dset::box(b,u-1,v-1,u+1,v+1,gg+1,gg+2,iron2());dset::P(b,u,v,gg+3,meteor());dset::P(b,u-1,v,gg+3,star(),Glow);}
    b.guard(0,-6,0);
    b.chest(4,-17,1);
}
inline void cometRun(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    // A long trench sunk three along v, its ends ramped; standing stones down both sides.
    for(int v=-20;v<=20;++v)for(int u=-6;u<=6;++u){if(!b.open(u,v) || b.wet(u,v))continue;
        const int down=std::min({3,(20-std::abs(v))/2,6-std::abs(u)+1});if(down>0){b.level(u,v,g-down);b.up(u,v,0,b.vary(ash(),u,v,0,8));}}
    for(int v=-16;v<=16;v+=6)for(int s:{-1,1}){const int gg=dset::G(b,s*8,v);dset::box(b,s*8,v,s*8,v,gg+1,gg+4+int(b.hash(v,s)%3u),b.second(),Rock);
        dset::P(b,s*8,v+1,gg+3,star(),Glow);}
    // a streak of star-glass down the trench's middle, burnt in by the stag
    for(int v=-16;v<=16;++v)if(b.open(0,v) && (v&1))b.up(0,v,0,starPale(b),Glow);
    b.guard(0,-12,1);
    b.chest(0,-20,2);
}
// ------------------------------------------------------------------------------------------------------ medium
const wchar_t *const constellationTexts[]={L"Step on the first star",L"Step on the second star",L"Step on the third star",L"Step on the fourth star",
                                          L"Read the stele",L"The Stag: from its eye, to its heart, along its back, to its tail. The eye is the brightest."};
inline void constellation(Build &b)
{
    const int g=b.middle(7);dset::settle(b,8,g,4);
    dset::inlay(b,0,0,7.f,b.dark(),Built,-1.f,2);
    // Four star plates set in the floor, one brighter; the stele shows the order.
    const int su[4]={-5,1,4,-1},sv[4]={-4,-1,3,4};   // tail, back, heart, eye (slot order)
    for(int k=0;k<4;++k){b.up(su[k],sv[k],0,k==3?star():mix(starPale(b),b.dark(),6),Glow);b.part(su[k],sv[k],k,45,k);}
    // the stele with the stag drawn in lit dots
    dset::box(b,-1,-7,1,-7,g+1,g+6,b.second());
    for(int k=0;k<4;++k)dset::P(b,-1+(k%3),-6,g+2+k,k==0?star():starPale(b),Glow);
    // the vault: a little dome of fused glass
    for(int du=-1;du<=1;++du)for(int dv=-1;dv<=1;++dv)b.door(du+5,dv-5,g+1,glass());
    b.door(5,-5,g+2,glass());
    b.chest(5,-5,2,Locked);
    b.read(0,-5,45,4);
}
inline void shards(Build &b)
{
    const int g=b.middle(8);dset::settle(b,9,g,4);
    for(int q=0;q<12;++q){const float a=b.frac(q)*6.2832f,d=1.f+b.frac(q,1)*7.f;
        dset::spike(b,std::cos(a)*d,std::sin(a)*d,g,3+int(b.hash(q)%5u),1.1f,meteor(),Built,4.f,1.5f,star(),q%3==0);}
    b.chest(0,0,0);
}
inline void crystalGarden(Build &b)
{
    const int g=b.middle(7);dset::settle(b,8,g,4);
    for(int v=-2;v<=2;++v)for(int u=-2;u<=2;++u)if(u*u+v*v<=5)b.pool(u,v,g,1);
    for(int ring=0;ring<2;++ring)for(int q=0;q<(ring?10:6);++q){const float a=float(q)*6.2832f/float(ring?10:6)+ring*.3f,d=ring?6.5f:3.8f;
        crystal(b,std::cos(a)*d,std::sin(a)*d,g,ring?3+int(b.hash(q,ring)%3u):5+int(b.hash(q)%4u),ring?.9f:1.3f,std::cos(a)*1.5f,std::sin(a)*1.5f);}
}
inline void guardNest(Build &b)
{
    const int g=b.middle(7);dset::settle(b,8,g,4);
    // a two-tier shelf: a low rim to step on, the egg bed above it
    for(int v=-9;v<=1;++v)for(int u=-5;u<=5;++u){const int d=std::abs(u)+std::abs(v+4);if(d<=5)dset::S(b,u,v,g+1,d<=3?g+2:g+1,b.second(),Rock);}
    const float eggs[4][2]={{-2.f,-4.f},{2.f,-4.f},{-1.f,-6.f},{1.f,-6.f}};
    for(int q=0;q<4;++q)meteorite(b,eggs[q][0],eggs[q][1],float(g+3),1.f,4);
    b.guard(0,2,0);
    b.chest(0,-3,1,0,g+3);
}
inline void starAltar(Build &b)
{
    const int g=b.middle(6);dset::settle(b,7,g,4);
    dset::plinth(b,0,-3,g,2,1,2,b.second());
    // a falling star drawn in light on the altar's back stone
    dset::box(b,-3,-5,3,-5,g+1,g+7,b.dark());
    for(int k=0;k<5;++k)dset::P(b,-2+k,-4,g+7-k,k==4?star():starPale(b),Glow);
    for(int s:{-1,1})dset::lamp(b,s*4,-1,g,3,brass(),star());
    b.guard(0,2,0);
    b.chest(0,-3,1,0,g+3);
}
inline void glassArch(Build &b)
{
    const int g=b.middle(6);dset::settle(b,7,g,4);
    const int H=dset::tallest(b,0,0,10);
    dset::arch(b,0,0,5,g,H,true,2,glass());
    for(int q=0;q<6;++q)dset::P(b,-5+int(b.hash(q)%11u),int(b.hash(q,1)%2u),g+1+int(b.hash(q,2)%4u),starPale(b),Glow);
}
inline void impactLens(Build &b)
{
    const int g=b.middle(7);dset::settle(b,8,g,4);
    for(int q=0;q<6;++q){const float a=float(q)*1.047f;const int u=int(std::lround(std::cos(a)*6.f)),v=int(std::lround(std::sin(a)*6.f));
        dset::S(b,u,v,g+1,g+4+int(b.hash(q)%3u),b.second(),Rock);}
    dset::S(b,0,-2,g+1,g+3,b.dark());
    for(int du=-1;du<=1;++du)dset::P(b,du,-2,g+4,mix(glass(),starPale(b),8),Glow);
    dset::inlay(b,0,0,1.5f,star(),Glow,-1.f,0);
    b.chest(0,0,1);
}
// ------------------------------------------------------------------------------------------------------- small
inline void telescope(Build &b)
{
    const int g=b.middle(4);dset::settle(b,4,g,3);
    for(int s:{-1,1})dset::P(b,s,0,g+1,brass());dset::P(b,0,1,g+1,brass());
    dset::tube(b,-3.f,-1.f,float(g+1),0.f,-1.f,float(g+1),3.f,-2.f,float(g+2),.9f,.7f,brass());
    dset::inlay(b,0,0,3.5f,rgb(60,56,58),Built,-1.f,8);
}
inline void stardust(Build &b)
{
    const int g=b.middle(3);dset::settle(b,3,g,3);
    for(int v=-1;v<=1;++v)for(int u=-2;u<=2;++u)if(u*u+v*v*2<=5){b.level(u,v,g-1);b.up(u,v,0,b.vary(star(),u,v,0,12),Glow);}
    dset::ring(b,0,0,2.5f,3.2f,g,g,glass(),[](float){return false;});
}
inline void prayerMat(Build &b)
{
    const int g=b.middle(3);dset::settle(b,3,g,3);
    for(int v=-2;v<=1;++v)for(int u=-1;u<=1;++u)b.up(u,v,0,(u+v)&1?rgb(120,40,50):rgb(160,120,60));
    dset::P(b,0,-3,g+1,rgb(40,36,42));dset::P(b,0,-3,g+2,star(),Glow);
    b.scenery(0,2,45);
}
inline void cart(Build &b)
{
    const int g=b.middle(3);dset::settle(b,4,g,3);
    // on its side, its ore spilled
    dset::box(b,-1,-2,1,-2,g+1,g+3,iron2());dset::box(b,-1,-3,1,-1,g+1,g+1,iron2());
    dset::heap(b,0,0,g,1.6f,meteor(),3);dset::P(b,1,0,g+1,star(),Glow);
    b.chest(2,1,0);
}
inline void loneCrystal(Build &b)
{
    const int g=b.middle(3);dset::settle(b,3,g,3);
    crystal(b,0.f,0.f,g,dset::tallest(b,0,0,9),1.4f,.5f,-.3f);
}
inline void ashAngel(Build &b)
{
    const int g=b.middle(4);dset::settle(b,4,g,3);
    auto in=[&](int u,int v){return (std::abs(u)<=1 && v>=-3 && v<=2) || (v==-2 && std::abs(u)<=3) || (v==-1 && std::abs(u)>=2 && std::abs(u)<=4) ||
                              (v>=3 && v<=4 && (u==-1 || u==1)) || (v==-4 && u==0);};
    dset::inlay(b,0,0,4.5f,ash(),Built,-1.f,6);
    for(int v=-5;v<=5;++v)for(int u=-5;u<=5;++u)if(in(u,v)){b.level(u,v,g-1);b.up(u,v,0,mix(ash(),starPale(b),5));}
}
inline void pebbleCairn(Build &b)
{
    const int g=b.middle(3);dset::settle(b,3,g,3);
    for(int k=0;k<4;++k)for(int du=-2+k/2;du<=2-k/2;++du)for(int dv=-2+k/2;dv<=2-k/2;++dv)if(std::abs(du)+std::abs(dv)<=3-k)dset::P(b,du,dv,g+1+k,b.vary(meteor(),du,dv,k,10));
    dset::P(b,0,0,g+5,star(),Glow);
    b.chest(0,3,0);
}
inline void skywardBench(Build &b)
{
    const int g=b.middle(3);dset::settle(b,3,g,3);
    dset::box(b,-2,0,2,0,g+1,g+1,timber(),Wood);dset::box(b,-2,-1,2,-1,g+1,g+1,timber(),Wood);
    for(int u:{-2,2})dset::P(b,u,1,g+1,timber(),Wood);
    b.scenery(0,2,18);
}
}   // namespace d_starfall
constexpr Def d_starfallSet[]={
    {"starfall.star",L"The Fallen Star","The star that made the crater lies in a bowl of glass, and it is still warm.",Large,FitRegion,32,12,10,1,&d_starfall::fallenStar,{},nullptr},
    {"starfall.observatory",L"The Star Cult Observatory","The cult built steps round a telescope to watch the sky that fell on them.",Large,FitRegion,32,16,10,0,&d_starfall::observatory,{},nullptr},
    {"starfall.bowl",L"The Glass Bowl","The impact melted the ground into a bowl of glass round a mirror pond.",Large,FitRegion,32,12,10,0,&d_starfall::glassBowl,{},nullptr},
    {"starfall.dig",L"The Prospectors' Dig","Prospectors cut terraces into the crater to mine the star, and stayed.",Large,FitRegion,32,12,9,0,&d_starfall::dig,{},nullptr},
    {"starfall.comet",L"The Comet Run","A stag runs this trench like the comet it was named for.",Large,FitRegion,32,10,8,1,&d_starfall::cometRun,{},nullptr},
    {"starfall.constellation",L"The Constellation Floor","Star plates are set in the floor, and a stele shows which way to walk them.",Medium,FitFloor,8,8,10,0,&d_starfall::constellation,
     {PuzzleOrder,4,"3210",0,L"The stars go dark. The stele starts at the brightest.",L"The four stars burn together and the glass dome beside them cracks open."},d_starfall::constellationTexts},
    {"starfall.shards",L"The Meteorite Shards","Iron shards stand in the ground all leaning one way, the way they came in.",Medium,FitFloor,9,8,9,0,&d_starfall::shards,{},nullptr},
    {"starfall.garden",L"The Star Crystal Garden","Gold crystals grow in rings round a small pool.",Medium,FitFloor,8,10,9,0,&d_starfall::crystalGarden,{},nullptr},
    {"starfall.nest",L"The Crater Guard Nest","Crater crabs guard a shelf of iron eggs.",Medium,FitFloor,8,6,9,0,&d_starfall::guardNest,{},nullptr},
    {"starfall.altar",L"The Star Altar","An altar where a falling star is drawn in light.",Medium,FitWall,7,9,9,0,&d_starfall::starAltar,{},nullptr},
    {"starfall.arch",L"The Fused Glass Arch","The heat drew the rock up into an arch of glass.",Medium,FitFloor,7,12,9,0,&d_starfall::glassArch,{},nullptr},
    {"starfall.lens",L"The Impact Lens","A ring of stones round a lens of glass that throws gold light on the ground.",Medium,FitFloor,8,8,9,0,&d_starfall::impactLens,{},nullptr},
    {"starfall.telescope",L"The Burnt Telescope","A brass telescope lies toppled in a scorch mark.",Small,FitFloor,4,5,9,0,&d_starfall::telescope,{},nullptr},
    {"starfall.stardust",L"The Stardust Pool","A tiny pool of glowing gold dust.",Small,FitFloor,3,4,9,0,&d_starfall::stardust,{},nullptr},
    {"starfall.mat",L"The Cultist's Prayer Mat","A prayer mat and a star chart, left where somebody knelt.",Small,FitFloor,3,5,9,0,&d_starfall::prayerMat,{},nullptr},
    {"starfall.cart",L"The Overturned Cart","A prospector's cart lies on its side, its ore spilled.",Small,FitFloor,4,6,9,0,&d_starfall::cart,{},nullptr},
    {"starfall.crystal",L"The Lone Star Crystal","A single tall crystal of star-gold.",Small,FitFloor,3,11,9,0,&d_starfall::loneCrystal,{},nullptr},
    {"starfall.angel",L"The Ash Angel","A figure-shaped hollow is pressed into the ash, arms out.",Small,FitFloor,5,4,8,0,&d_starfall::ashAngel,{},nullptr},
    {"starfall.cairn",L"The Meteor Pebble Cairn","Somebody stacked meteorite pebbles into a cairn with a gold one on top.",Small,FitFloor,4,7,8,0,&d_starfall::pebbleCairn,{},nullptr},
    {"starfall.bench",L"The Skyward Bench","A bench set to face straight up, at stars that are not there.",Small,FitFloor,3,5,8,0,&d_starfall::skywardBench,{},nullptr},
};
