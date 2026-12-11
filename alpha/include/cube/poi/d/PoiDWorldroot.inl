// 2.2.224 CONTENT D: The Worldroot (99): the root of the world tree, trunk-size roots, canopy decks, root bridges
// (notes2222x\poi-d.md 9). Bark and giant roots on moss, leaves, golden sap and heartwood light, blossoms.
namespace d_worldroot {
inline Rgb bark(){return rgb(98,74,52);}
inline Rgb darkBark(){return rgb(70,54,40);}
inline Rgb moss(const Build &b){return mix(b.second(),b.accent(),8);}
inline Rgb leaf(const Build &b){return b.accent();}
inline Rgb sap(){return rgb(244,190,64);}
inline Rgb heart(const Build &b){return mix(b.shine(),sap(),8);}
inline Rgb plank(){return rgb(130,100,66);}
inline Rgb blossom(){return rgb(236,214,230);}
// A great root: a bark tube along a curve, ridged.
inline void root(const Build &b,float u0,float v0,float h0,float u1,float v1,float h1,float u2,float v2,float h2,float r0,float r1)
{
    dset::curve(b,u0,v0,h0,u1,v1,h1,u2,v2,h2,r0,r1,[&](float,int U,int V,int H,Rgb &c,unsigned char &t){
        c=((U*3+V*5+H/2+512)%5==0)?darkBark():b.vary(bark(),U,V,H,6);t=Wood;return true;});
}
// A leafy crown: a squashed ball of leaves.
inline void crown(const Build &b,float u,float v,float h,float R)
{
    b.blob(u,v,h,R,R,R*.6f,[&](int U,int V,int H,Rgb &c,unsigned char &t){if(((U*5+V*3+H*7+512)%7)==0)return false;c=b.vary(leaf(b),U,V,H,10);t=Leaf;return true;});
}
// A deck of planks at height h over a rectangle, posts at its corners to the ground.
inline void deck(const Build &b,int u0,int v0,int u1,int v1,int h)
{
    for(int v=v0;v<=v1;++v)for(int u=u0;u<=u1;++u)dset::P(b,u,v,h,b.vary(plank(),u,v,h,6),Wood);
    for(int u:{u0,u1})for(int v:{v0,v1})dset::S(b,u,v,dset::G(b,u,v)+1,h-1,darkBark(),Wood);
}
// ------------------------------------------------------------------------------------------------------- large
inline void heartwood(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    const int H=dset::tallest(b,0,-4,20);
    // The hollow: a ring of trunk-size roots closing overhead into a dome, a doorway at the front.
    for(int q=0;q<14;++q) {
        const float a=float(q)*.4488f;
        if(std::fabs(a-1.5708f)<.3f)continue;   // the doorway
        const float u0=std::cos(a)*14.f,v0=std::sin(a)*14.f-4.f;
        root(b,u0,v0,float(g),std::cos(a)*13.f,std::sin(a)*13.f-4.f,float(g+H),std::cos(a)*3.f,std::sin(a)*3.f-4.f,float(g+H+1),2.4f,1.2f);
    }
    // The heartwood: a pillar glowing gold through its rings of bark.
    for(int h=g+1;h<=g+H;++h)for(int dv=-3;dv<=3;++dv)for(int du=-3;du<=3;++du){const float d=std::hypot(float(du),float(dv));if(d>2.8f)continue;
        const bool ringBark=d>2.f && ((h+du+dv+64)%3)!=0;dset::P(b,du,dv-4,h,ringBark?darkBark():heart(b),ringBark?Wood:Glow);}
    dset::inlay(b,0,-4,9.f,moss(b),Built,3.f,8);
    b.guard(0,2,2);
    b.chest(0,0,2);
}
inline void canopyVillage(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    // Three decks on root columns at rising heights, joined by plank ramps; huts of leaf thatch on them.
    const int du[3]={-9,0,9},dv[3]={2,-8,2},dh[3]={4,8,12};
    const int top=std::min(12,dset::tallest(b,0,-8,16)-4);
    for(int k=0;k<3;++k) {
        const int h=g+std::min(dh[k],top);
        root(b,float(du[k]-4),float(dv[k]+4),float(g),float(du[k]-3),float(dv[k]+3),float(h-2),float(du[k]-3),float(dv[k]+3),float(h),1.6f,1.4f);
        deck(b,du[k]-3,dv[k]-3,du[k]+3,dv[k]+3,h);
        // a hut
        dset::walls(b,du[k]-2,dv[k]-2,du[k]+1,dv[k]+1,h+1,h+3,bark(),2,false,Wood);
        for(int t=0;t<2;++t)dset::box(b,du[k]-2+t,dv[k]-2+t,du[k]+1-t,dv[k]+1-t,h+4+t,h+4+t,b.vary(leaf(b),k,t,h,8),Leaf);
    }
    // ramps: from the ground up to the first deck, between the decks
    auto ramp=[&](int u0,int v0,int h0,int u1,int v1,int h1){
        const int n=std::max(std::abs(h1-h0),1),steps=std::max(std::abs(u1-u0),std::abs(v1-v0));
        for(int s=0;s<=steps;++s){const int u=u0+(u1-u0)*s/std::max(1,steps),v=v0+(v1-v0)*s/std::max(1,steps),h=h0+(h1-h0)*s/std::max(1,steps);
            (void)n;for(int w=-1;w<=1;++w){const bool alongU=std::abs(u1-u0)>=std::abs(v1-v0);dset::P(b,alongU?u:u+w,alongU?v+w:v,h,plank(),Wood);}}};
    const int h0=g+std::min(dh[0],top),h1=g+std::min(dh[1],top),h2=g+std::min(dh[2],top);
    ramp(-9,10,g+1,-9,6,h0-1);
    ramp(-6,-1,h0,-3,-5,h1);
    ramp(3,-5,h1,6,-1,h2);
    b.guard(0,4,0);
    b.chest(9,2,1,0,h2+1);
}
inline void rootFalls(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    const int H=dset::tallest(b,0,-16,22);
    // Three terraced pools stepping down toward the front.
    for(int k=0;k<3;++k){const int cv=-14+k*7,lvl=g+4-k*2;
        for(int v=-3;v<=3;++v)for(int u=-8+k;u<=8-k;++u){if(!b.open(u,cv+v))continue;
            b.level(u,cv+v,lvl-1);const bool rim=std::abs(v)==3 || std::abs(u)==8-k;
            if(rim){b.up(u,cv+v,0,moss(b));dset::S(b,u,cv+v,lvl,lvl,moss(b));}else b.pool(u,cv+v,lvl,1);}}
    // Hanging roots over the back, water falling through them into the top pool.
    for(int q=0;q<12;++q){const int u=-9+int(b.hash(q)%19u),v=-18+int(b.hash(q,1)%3u),r=b.roof(u,v);if(r==-999)continue;
        for(int h=r-1;h>=r-6-int(b.hash(q,2)%(unsigned(std::max(1,H-8))));--h)b.put(u,v,h,b.vary(bark(),u,v,h,8),Wood);}
    for(int u=-2;u<=2;++u)for(int h=g+5;h<=g+H;++h)dset::P(b,u,-18,h,rgb(120,170,220),Water);
    // A chest on the middle terrace, behind the spill.
    b.chest(6,-9,1,0,g+3);
    for(int q=0;q<8;++q){const int u=-10+int(b.hash(q,7)%21u),v=-4+int(b.hash(q,8)%10u);if(b.open(u,v))dset::P(b,u,v,dset::G(b,u,v)+1,blossom());}
}
const wchar_t *const seedTexts[]={L"Pull the first root lever",L"Pull the second root lever",L"Pull the third root lever",L"Pull the fourth root lever",
                                  L"Read the glowing husk",L"Its husk is scored with marks: two, then four, then one, then three."};
inline void seedVault(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    // A ring of bark round the chamber, open at the front; five seeds in cradles; the vault door at the back.
    for(int q=0;q<22;++q){const float a=float(q)*.2856f;if(std::fabs(a-1.5708f)<.4f)continue;
        const int u=int(std::lround(std::cos(a)*13.f)),v=int(std::lround(std::sin(a)*13.f));b.pillar(u,v,g+1,g+dset::tallest(b,u,v,9),1.6f,bark(),Wood,6);}
    for(int k=0;k<5;++k){const float a=3.4f+float(k)*.65f;const float u=std::cos(a)*8.f,v=std::sin(a)*8.f*.8f+2.f;
        dset::ring(b,int(std::lround(u)),int(std::lround(v)),1.f,2.2f,g+1,g+1,darkBark(),[](float){return false;},Wood);
        b.blob(u,v,float(g+3),1.7f,1.7f,2.f,[&](int U,int V,int H,Rgb &c,unsigned char &t){
            if(k==2){c=((U+V+H)&1)?heart(b):sap();t=Glow;}else{c=b.vary(rgb(130,96,54),U,V,H,8);t=Built;}return true;});}
    b.read(int(std::lround(std::cos(3.4f+1.3f)*8.f)),int(std::lround(std::sin(3.4f+1.3f)*6.4f+2.f))+3,45,4);
    for(int k=0;k<4;++k)b.part(-6+k*4,6,k,9,k);
    dset::walls(b,-3,-13,3,-9,g+1,g+6,darkBark(),0,false,Wood);dset::box(b,-3,-13,3,-9,g+7,g+7,b.vary(leaf(b),0,0,g,6),Leaf);
    for(int u=-1;u<=1;++u)for(int h=g+1;h<=g+4;++h)b.door(u,-9,h,bark());
    b.chest(0,-11,2,Locked);
}
inline void tuskGlade(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    dset::inlay(b,0,0,16.f,moss(b),Built,-1.f,10);
    // Trampled ground, bark stumps round the glade, roots gouged by tusks.
    dset::scatter(b,60,0.f,14.f,11,[&](int u,int v,int gg,int){b.up(u,v,0,b.vary(rgb(90,70,50),u,v,0,10));});
    for(int q=0;q<12;++q){const float a=float(q)*.5236f;const int u=int(std::lround(std::cos(a)*17.f)),v=int(std::lround(std::sin(a)*17.f));
        if(!b.open(u,v))continue;b.pillar(u,v,dset::G(b,u,v)+1,dset::G(b,u,v)+2+int(b.hash(q)%3u),2.f,bark(),Wood,6);
        dset::P(b,u,v,dset::G(b,u,v)+2,rgb(200,170,110));}
    for(int q=0;q<4;++q){const float a=float(q)*1.5708f+.7f;root(b,std::cos(a)*20.f,std::sin(a)*20.f,float(g),std::cos(a)*12.f,std::sin(a)*12.f,float(g+4),std::cos(a)*7.f,std::sin(a)*7.f,float(g),1.8f,1.f);}
    b.guard(0,-4,1);
    b.guard(5,5,0);
    b.chest(0,-12,2);
}
// ------------------------------------------------------------------------------------------------------ medium
inline void sapSpring(Build &b)
{
    const int g=b.middle(6);dset::settle(b,7,g,4);
    for(int v=-4;v<=4;++v)for(int u=-4;u<=4;++u){const float d=std::hypot(float(u),float(v));if(d<=3.6f){b.level(u,v,g-1);b.up(u,v,0,b.vary(sap(),u,v,0,10),Glow);}
        else if(d<=4.6f)b.up(u,v,0,moss(b));}
    for(int q=0;q<5;++q){const float a=float(q)*1.2566f;const int u=int(std::lround(std::cos(a)*5.f)),v=int(std::lround(std::sin(a)*5.f));
        dset::P(b,u,v,g+1,rgb(200,140,50));dset::P(b,u,v,g+2,rgb(40,30,30));}
    root(b,-7.f,-5.f,float(g),-3.f,-6.f,float(g+5),2.f,-5.f,float(g),1.6f,1.f);
    b.chest(5,-3,0);
}
inline void rootBridge(Build &b)
{
    const int g=b.middle(8);dset::settle(b,9,g,4);
    // a stream under a living root that bows over it
    for(int v=-1;v<=1;++v)for(int u=-8;u<=8;++u)b.pool(u,v,g,2);
    root(b,0.f,-8.f,float(g),.5f,0.f,float(g+9),0.f,8.f,float(g),2.2f,2.2f);
    crown(b,-4.f,-5.f,float(g+6),2.f);
    for(int q=0;q<5;++q)dset::P(b,-3+int(b.hash(q)%7u),3+int(b.hash(q,1)%3u),g+1,blossom());
    b.chest(3,-2,1);
}
inline void blossomRing(Build &b)
{
    const int g=b.middle(7);dset::settle(b,8,g,4);
    dset::inlay(b,0,0,4.f,moss(b),Built,-1.f,6);
    for(int q=0;q<9;++q){const float a=float(q)*.698f;const int u=int(std::lround(std::cos(a)*6.f)),v=int(std::lround(std::sin(a)*6.f));
        const int T=4+int(b.hash(q)%3u);dset::S(b,u,v,g+1,g+T,rgb(90,140,60),Leaf,4);
        for(int du=-1;du<=1;++du)for(int dv=-1;dv<=1;++dv)if(du||dv)dset::P(b,u+du,v+dv,g+T+((du&&dv)?1:0),blossom(),Leaf);
        dset::P(b,u,v,g+T+1,sap(),Glow);}
    b.scenery(0,0,18);
}
inline void webbedHollow(Build &b)
{
    const int g=b.middle(6);dset::settle(b,7,g,4);
    const Rgb silk=rgb(220,220,214);
    for(int q=0;q<3;++q){const float a=float(q)*2.094f;root(b,std::cos(a)*7.f,std::sin(a)*7.f,float(g),std::cos(a)*5.f,std::sin(a)*5.f,float(g+8),std::cos(a)*2.f,std::sin(a)*2.f,float(g+9),1.4f,.8f);}
    for(int q=0;q<18;++q){const float a=float(q)*.349f;for(int s=2;s<=6;s+=2)dset::P(b,int(std::lround(std::cos(a)*s)),int(std::lround(std::sin(a)*s)),g+8-s/2,silk);}
    b.blob(3.f,-3.f,float(g+2),.9f,.9f,1.6f,[&](int,int,int,Rgb &c,unsigned char &t){c=silk;t=Built;return true;});
    b.scenery(3,-1,44);
    b.guard(-2,2,0);
    b.chest(-3,-3,1);
}
inline void barkFaces(Build &b)
{
    const int g=b.middle(5);dset::settle(b,6,g,4);
    // three faces on a root wall behind
    for(int k=-1;k<=1;++k)for(int du=-1;du<=1;++du)for(int h=g+2;h<=g+6;++h)dset::P(b,k*4+du,-5,h,bark(),Wood);
    for(int k=-1;k<=1;++k){const int u=k*4;
        dset::P(b,u-1,-4,g+5,heart(b),Glow);dset::P(b,u+1,-4,g+5,heart(b),Glow);dset::P(b,u,-4,g+4,darkBark(),Wood);
        for(int du=-1;du<=1;++du)dset::P(b,u+du,-4,g+3,k==0?rgb(60,40,30):darkBark(),Wood);
        dset::P(b,u,-5,g+7,b.vary(leaf(b),u,0,g,8),Leaf);}
    dset::plinth(b,0,-2,g,1,0,1,darkBark());
    b.scenery(0,0,45);
    b.chest(3,-2,0);
}
inline void runnerTrail(Build &b)
{
    const int g=b.middle(8);dset::settle(b,9,g,4);
    // stepping roots in a loop through tall ferns
    for(int q=0;q<16;++q){const float a=float(q)*.3927f;const int u=int(std::lround(std::cos(a)*6.f)),v=int(std::lround(std::sin(a)*5.f));
        dset::P(b,u,v,g+1,bark(),Wood);}
    dset::scatter(b,24,0.f,8.5f,5,[&](int u,int v,int gg,int i){const float d=std::hypot(float(u)/6.f,float(v)/5.f);if(std::fabs(d-1.f)<.25f)return;
        dset::S(b,u,v,gg+1,gg+2+int(b.hash(i)%2u),b.vary(leaf(b),u,v,i,10),Leaf);});
    b.guard(0,0,0);
    b.chest(-6,0,1);
}
inline void spitterThicket(Build &b)
{
    const int g=b.middle(7);dset::settle(b,8,g,4);
    for(int q=0;q<14;++q){const float a=b.frac(q)*6.2832f,d=3.f+b.frac(q,1)*4.f;
        dset::spike(b,std::cos(a)*d,std::sin(a)*d,g,3+int(b.hash(q)%3u),.9f,rgb(80,110,50),Leaf,std::cos(a)*3.f,std::sin(a)*3.f);}
    dset::S(b,0,0,g+1,g+3,bark(),Wood);crown(b,0.f,0.f,float(g+4),1.5f);dset::P(b,0,0,g+5,heart(b),Glow);
    b.guard(2,-3,0);
    b.chest(-1,2,1);
}
// ------------------------------------------------------------------------------------------------------- small
inline void acorns(Build &b)
{
    const int g=b.middle(3);dset::settle(b,3,g,3);
    for(int q=0;q<4;++q){const float a=float(q)*1.5708f+.4f;const float u=std::cos(a)*1.4f,v=std::sin(a)*1.4f-1.f;
        b.blob(u,v,float(g+1)+.5f,.9f,.9f,1.1f,[&](int,int,int H,Rgb &c,unsigned char &t){c=H>=g+2?rgb(110,80,46):rgb(160,120,60);t=Built;return true;});}
    b.chest(2,1,0);
}
inline void lanternBloom(Build &b)
{
    const int g=b.middle(3);dset::settle(b,3,g,3);
    dset::S(b,0,0,g+1,g+5,rgb(90,140,60),Leaf,4);
    for(int du=-1;du<=1;++du)for(int dv=-1;dv<=1;++dv)if(du||dv)dset::P(b,du,dv,g+5,b.vary(leaf(b),du,dv,g,8),Leaf);
    dset::P(b,0,0,g+6,sap(),Glow);dset::P(b,0,0,g+7,heart(b),Glow);
}
inline void leafBed(Build &b)
{
    const int g=b.middle(3);dset::settle(b,4,g,3);
    for(int v=-2;v<=2;++v)for(int u=-3;u<=3;++u)if(u*u+v*v*2<=10)dset::P(b,u,v,g+1,b.vary(rgb(150,140,70),u,v,g,12),Leaf);
    b.scenery(0,3,18);
}
inline void initials(Build &b)
{
    const int g=b.middle(3);dset::settle(b,3,g,3);
    root(b,-4.f,-3.f,float(g),0.f,-3.f,float(g+4),4.f,-3.f,float(g),1.8f,1.8f);
    dset::P(b,-1,-1,g+3,heart(b),Glow);dset::P(b,1,-1,g+3,heart(b),Glow);dset::P(b,0,-1,g+2,heart(b),Glow);
    b.scenery(0,1,45);
}
inline void logTunnel(Build &b)
{
    const int g=b.middle(5);dset::settle(b,5,g,3);
    dset::shell(b,0.f,0.f,float(g+2),2.6f,5.f,2.6f,1.2f,bark(),[&](int,int v,int h){return h<=g || std::abs(v)>=5;},Wood);
    for(int v=-4;v<=4;v+=2)dset::P(b,0,v,g+5,b.vary(moss(b),0,v,g,8),Leaf);
}
inline void beetleHusk(Build &b)
{
    const int g=b.middle(3);dset::settle(b,4,g,3);
    b.blob(0.f,-1.f,float(g)+.6f,2.6f,3.f,1.8f,[&](int U,int V,int H,Rgb &c,unsigned char &t){if(H<=g)return false;
        c=(U==0)?rgb(30,40,30):b.vary(((V+H)&1)?rgb(50,110,90):rgb(70,60,120),U,V,H,10);t=Built;return true;});
    for(int u=-1;u<=1;++u)for(int h=g+1;h<=g+2;++h)b.put(u,2,h,{},Air);
    b.chest(0,-1,0);
}
inline void rootSeat(Build &b)
{
    const int g=b.middle(3);dset::settle(b,3,g,3);
    root(b,-2.f,-2.f,float(g),-2.f,0.f,float(g+3),0.f,0.f,float(g+1),.9f,.9f);
    root(b,2.f,-2.f,float(g),2.f,0.f,float(g+3),0.f,0.f,float(g+1),.9f,.9f);
    dset::box(b,-1,-2,1,-2,g+1,g+4,bark(),Wood);
    b.scenery(0,2,18);
}
inline void swing(Build &b)
{
    const int g=b.middle(3);dset::settle(b,3,g,3);
    const int T=std::min(dset::tallest(b,0,0,10),9);
    for(int s:{-1,1})dset::S(b,s*3,0,g+1,g+T,bark(),Wood);
    for(int u=-3;u<=3;++u)dset::P(b,u,0,g+T,bark(),Wood);
    for(int s:{-1,1})for(int h=g+3;h<T+g;++h)dset::P(b,s,0,h,rgb(110,90,60),Leaf);
    for(int u=-1;u<=1;++u)dset::P(b,u,0,g+2,plank(),Wood);
}
}   // namespace d_worldroot
constexpr Def d_worldrootSet[]={
    {"worldroot.heartwood",L"The Heartwood Hollow","Inside the great root the wood glows like a hearth.",Large,FitRegion,32,22,10,1,&d_worldroot::heartwood,{},nullptr},
    {"worldroot.village",L"The Canopy Deck Village","Someone lived up in the roots once; the monkeys live there now.",Large,FitRegion,32,18,10,0,&d_worldroot::canopyVillage,{},nullptr},
    {"worldroot.falls",L"The Root Falls","Water finds its way down through hanging roots, terrace by terrace.",Large,FitRegion,32,20,10,0,&d_worldroot::rootFalls,{},nullptr},
    {"worldroot.seeds",L"The Seed Vault","The tree kept its seeds sealed away; one of them still remembers the way in.",Large,FitRegion,32,12,9,0,&d_worldroot::seedVault,
     {PuzzleOrder,4,"1302",0,L"The levers spring back. The glowing husk shows the order.",L"Roots draw back from the vault door like curtains."},d_worldroot::seedTexts},
    {"worldroot.glade",L"The Tusk Glade","The roots round this glade are gouged waist-high by tusks.",Large,FitRegion,32,10,8,1,&d_worldroot::tuskGlade,{},nullptr},
    {"worldroot.sap",L"The Sap Spring","Golden sap pools here and keeps whatever wanders in.",Medium,FitFloor,7,8,10,0,&d_worldroot::sapSpring,{},nullptr},
    {"worldroot.bridge",L"The Living Root Bridge","A root bows over a stream like a bridge somebody grew.",Medium,FitFloor,9,12,9,0,&d_worldroot::rootBridge,{},nullptr},
    {"worldroot.blossoms",L"The Blossom Ring","Nine giant blossoms stand in a ring, and inside it nothing feels tired.",Medium,FitFloor,8,9,9,0,&d_worldroot::blossomRing,{},nullptr},
    {"worldroot.webs",L"The Webbed Hollow","Silk is strung between the roots round a cocooned traveller.",Medium,FitFloor,7,11,9,0,&d_worldroot::webbedHollow,{},nullptr},
    {"worldroot.faces",L"The Bark Faces","Three faces are carved into a root over a bowl of offerings.",Medium,FitWall,6,9,9,0,&d_worldroot::barkFaces,{},nullptr},
    {"worldroot.trail",L"The Leaf Runner Trail","A loop of stepping roots runs through tall ferns.",Medium,FitFloor,9,6,9,0,&d_worldroot::runnerTrail,{},nullptr},
    {"worldroot.thicket",L"The Seed Spitter Thicket","Thorny shoots crowd round a sapling of light.",Medium,FitFloor,8,8,9,0,&d_worldroot::spitterThicket,{},nullptr},
    {"worldroot.acorns",L"The Giant Acorn Cache","Something heaped acorns the size of barrels in a root crook.",Small,FitFloor,3,5,9,0,&d_worldroot::acorns,{},nullptr},
    {"worldroot.bloom",L"The Lantern Bloom","A gold flower on a tall stalk lights the roots round it.",Small,FitFloor,3,9,9,0,&d_worldroot::lanternBloom,{},nullptr},
    {"worldroot.leaves",L"The Fallen Leaf Bed","A heap of soft leaves as big as blankets.",Small,FitFloor,4,4,9,0,&d_worldroot::leafBed,{},nullptr},
    {"worldroot.initials",L"The Carved Initials","Two sets of initials are cut in a heart on a root.",Small,FitFloor,4,7,8,0,&d_worldroot::initials,{},nullptr},
    {"worldroot.log",L"The Hollow Log","A fallen log hollow enough to walk through.",Small,FitFloor,5,7,8,0,&d_worldroot::logTunnel,{},nullptr},
    {"worldroot.husk",L"The Beetle Husk","A giant beetle left its shell behind, green and violet.",Small,FitFloor,4,6,9,0,&d_worldroot::beetleHusk,{},nullptr},
    {"worldroot.seat",L"The Root Seat","A root has grown into the shape of a chair.",Small,FitFloor,3,6,8,0,&d_worldroot::rootSeat,{},nullptr},
    {"worldroot.swing",L"The Root Swing","Someone hung a plank swing from a root arch.",Small,FitFloor,4,11,8,0,&d_worldroot::swing,{},nullptr},
};
