// 2.2.224 CONTENT D: The Kraken Deep (96): a vast black sea cavern with islands and the kraken's lair
// (notes2222x\poi-d.md 7). Wet indigo rock, wreck timber, coral, shells and pearls, lavender lantern light.
namespace d_kraken {
inline Rgb timber(){return rgb(84,62,50);}
inline Rgb oldTimber(){return rgb(62,50,46);}
inline Rgb coral(int k){static const unsigned char c[4][3]={{214,96,120},{230,140,80},{170,110,220},{90,190,190}};const auto &q=c[k&3];return rgb(q[0],q[1],q[2]);}
inline Rgb shell(){return rgb(206,190,214);}
inline Rgb pearl(const Build &b){return mix(b.shine(),rgb(255,255,255),8);}
inline Rgb rope(){return rgb(150,128,90);}
inline Rgb iron(){return rgb(74,64,62);}
// A lantern jelly: a glowing bell on a short dark stalk standing out of the water or ground.
inline void jelly(const Build &b,int u,int v,int base,int tall)
{
    for(int h=base+1;h<base+tall;++h)dset::P(b,u,v,h,b.dark());
    b.blob(float(u),float(v),float(base+tall),1.2f,1.2f,.9f,[&](int,int,int,Rgb &c,unsigned char &t){c=b.shine();t=Glow;return true;});
}
// A coral fan: a flat branching spray (alongU across), its foot on the ground.
inline void fan(const Build &b,int u,int v,int g,int tall,int k,bool alongU)
{
    for(int h=1;h<=tall;++h){const int w=std::min(h/2+1,tall/2);for(int a=-w;a<=w;++a){if(((a+h)&1) && std::abs(a)!=w)continue;
        const int U=alongU?u+a:u,V=alongU?v:v+a;dset::P(b,U,V,g+h,b.vary(coral(k),U,V,h,10));}}
}
// A giant clam, open: two shell halves, a pearl.
inline void clam(const Build &b,int u,int v,int g,float R,bool pearlIn)
{
    b.blob(float(u),float(v),float(g)+.5f,R,R*.8f,R*.45f,[&](int U,int V,int H,Rgb &c,unsigned char &t){if(H<=g)return false;
        const float d=std::hypot(float(U-u),float(V-v)*1.2f);if(d<R-1.2f && H>g+1)return false;c=b.vary(shell(),U,V,H,8);t=Built;return true;});
    // the upper half, lifted at the back
    for(int du=-int(R);du<=int(R);++du){const int h=g+1+int(R*.9f);dset::P(b,u+du,v-int(R*.7f),h,b.vary(shell(),u+du,v,h,6));dset::P(b,u+du,v-int(R*.7f)-1,h+1,b.vary(shell(),u+du,v,h,6));}
    if(pearlIn)dset::P(b,u,v,g+2,pearl(b),Glow);
}
// ------------------------------------------------------------------------------------------------------- large
inline void shipwreck(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    // The island's shore: shallows round it.
    for(int v=-20;v<=20;++v)for(int u=-20;u<=20;++u){const float d=std::hypot(float(u)*.8f,float(v));if(!b.open(u,v))continue;
        if(d>15.f && d<=19.f && std::abs(u)>3)b.pool(u,v,g,2);}
    // The hull: a long keel along v, listing to port; ribs, planks, a hole in its side to walk in.
    for(int v=-12;v<=10;++v) {
        const float t=float(v+1)/12.f,beam=4.6f*(1.f-t*t*.7f);
        for(int k=0;k<=5;++k) {
            const float w=beam*std::sqrt(std::max(0.f,1.f-std::pow(float(5-k)/5.5f,2.f)));
            for(int side:{-1,1}) {
                const int u=int(std::lround(float(side)*w))+(k>=3?-1:0);   // the list
                if(side>0 && k<=3 && v>=-4 && v<=-1)continue;               // the hole
                dset::P(b,u,v,g+k,b.vary(((v+64)%4==0)?oldTimber():timber(),u,v,g+k,6),Wood);
            }
        }
        if(v>-11 && v<9)for(int u=-int(beam)+1;u<=int(beam)-2;++u)dset::P(b,u,v,g,b.vary(timber(),u,v,g,5),Wood);   // the deck inside
    }
    // the stern cabin and the broken mast
    dset::walls(b,-3,-12,2,-8,g+5,g+8,timber(),0,false,Wood);dset::box(b,-3,-12,2,-8,g+9,g+9,oldTimber(),Wood);
    dset::tube(b,0.f,2.f,float(g+1),3.f,4.f,float(g+9),9.f,7.f,float(g+4),.8f,.6f,oldTimber(),Wood);
    for(int k=0;k<5;++k)dset::P(b,4+k,4+k/2,g+7-k/2,rgb(190,180,160));   // a torn sail
    b.chest(-1,-10,2,0,g+5);
    b.guard(0,4,1);
}
inline void tentacleArch(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    for(int v=-9;v<=9;++v)for(int u=-9;u<=9;++u)if(u*u+v*v<=72)b.pool(u,v,g,3);
    const int H=dset::tallest(b,0,0,18);
    // Two petrified tentacles arching over the pool from either bank, their suckers paler underneath.
    for(int s:{-1,1})dset::curve(b,float(s*14),float(s*4),float(g),float(s*4),float(s*2),float(g+H+4),float(-s*6),float(-s*3),float(g+H-6),3.f,.9f,
        [&](float t,int U,int V,int Hh,Rgb &c,unsigned char &ty){
            const bool under=((U*3+V*5+Hh*7+512)%6)==0 && t>.15f;
            c=under?shell():b.vary(mix(b.accent(),b.second(),6),U,V,Hh,6);ty=Built;return true;});
    b.guard(0,0,2);
    b.chest(0,-12,2);
}
inline void lagoon(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    for(int v=-16;v<=16;++v)for(int u=-16;u<=16;++u){const float d=std::hypot(float(u),float(v));if(d>15.f || !b.open(u,v))continue;
        if(std::hypot(float(u),float(v+11))<=4.f)continue;
        b.pool(u,v,g,4);}
    for(int v=-15;v<=-7;++v)for(int u=-4;u<=4;++u)if(std::hypot(float(u),float(v+11))<=4.f)b.up(u,v,0,b.vary(b.second(),u,v,0,5));
    // The lure: one light on a thin stalk out over the black water.
    dset::curve(b,4.f,2.f,float(g-3),5.f,3.f,float(g+4),3.f,1.f,float(g+5),.6f,.5f,[&](float,int U,int V,int Hh,Rgb &c,unsigned char &t){c=b.dark();t=Built;return true;});
    b.blob(3.f,1.f,float(g+6),1.f,1.f,1.f,[&](int,int,int,Rgb &c,unsigned char &t){c=rgb(200,255,220);t=Glow;return true;});
    b.guard(4,2,1);
    b.chest(0,-12,1);
}
const wchar_t *const templeTexts[]={L"Ring the first tide bell",L"Ring the second tide bell",L"Ring the third tide bell",
                                   L"Read the altar's carving",L"When the three bells sound, the sea draws back from the altar."};
inline void drownedTemple(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    // The flooded court with columns rising out of it; a stepped altar island at the back; the bells on the shore.
    for(int v=-16;v<=6;++v)for(int u=-14;u<=14;++u){if(!b.open(u,v))continue;if(std::hypot(float(u),float(v+10))<=5.5f)continue;b.pool(u,v,g,3);}
    for(int k=0;k<3;++k)for(int dk2=0;dk2<=k;++dk2){}
    for(int v=-15;v<=-5;++v)for(int u=-5;u<=5;++u){const float d=std::hypot(float(u),float(v+10));if(d>5.5f)continue;
        const int up=d<2.5f?3:d<4.f?2:1;dset::S(b,u,v,g+1,g+up,b.vary(b.second(),u,v,g,4));}
    for(int q=0;q<8;++q){const int u=(q%2?-1:1)*(6+(q/4)*5),v=-12+(q/2%2)*8;b.pillar(u,v,g-2,g+dset::tallest(b,u,v,9),1.2f,mix(b.second(),b.accent(),5));}
    // the vault on the altar
    dset::walls(b,-2,-12,2,-8,g+4,g+7,mix(b.second(),b.accent(),5));dset::box(b,-2,-12,2,-8,g+8,g+8,b.dark());
    for(int u=-1;u<=1;++u)for(int h=g+4;h<=g+6;++h)b.door(u,-8,h,b.accent());
    b.chest(0,-10,2,Locked,g+4);
    // the three bells on posts at the near shore
    for(int k=0;k<3;++k){const int u=-8+k*8,v=9;dset::S(b,u,v-1,g+1,g+5,timber(),Wood);dset::P(b,u,v,g+5,timber());
        b.blob(float(u),float(v),float(g+4),.9f,.9f,1.f,[&](int,int,int,Rgb &c,unsigned char &t){c=rgb(150,120,70);t=Built;return true;});
        b.part(u,v+1,k,45,k);}
    b.read(3,8,45,3);
}
inline void pearlReef(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    for(int v=-18;v<=18;++v)for(int u=-18;u<=18;++u){const float d=std::hypot(float(u),float(v));if(!b.open(u,v))continue;
        if(d>10.f && d<=17.f && !(std::abs(u)<=2 && v>0))b.pool(u,v,g,1);}
    for(int q=0;q<14;++q){const float a=b.frac(q,1)*6.2832f,d=11.f+b.frac(q,2)*5.f;
        fan(b,int(std::lround(std::cos(a)*d)),int(std::lround(std::sin(a)*d)),g-1,3+int(b.hash(q)%4u),int(b.hash(q,5)),b.hash(q,6)&1u);}
    clam(b,0,-3,g,4.f,true);
    clam(b,-6,3,g,2.4f,true);clam(b,5,4,g,2.2f,false);clam(b,6,-5,g,2.f,true);
    b.chest(0,-3,1,0,g+1);
}
// ------------------------------------------------------------------------------------------------------ medium
inline void leviathan(Build &b)
{
    const int g=b.middle(8);dset::settle(b,9,g,4);
    const Rgb bone=rgb(206,200,190);
    for(int v=-6;v<=6;v+=3)for(int s:{-1,1})dset::curve(b,float(s*5),float(v),float(g),float(s*5),float(v),float(g+7),0.f,float(v),float(g+8),.8f,.6f,
        [&](float,int U,int V,int H,Rgb &c,unsigned char &t){if(H<=g)return false;c=b.vary(bone,U,V,H,6);t=Built;return true;});
    for(int v=-7;v<=7;++v)dset::P(b,0,v,g+8,bone);
    b.blob(0.f,-9.f,float(g+2),3.f,2.5f,2.f,[&](int U,int V,int H,Rgb &c,unsigned char &t){if(H<=g)return false;if(V>-9 && std::abs(U)<=1 && H<=g+2)return false;c=b.vary(bone,U,V,H,6);t=Built;return true;});
    b.guard(2,2,0);
    b.chest(0,-9,1);
}
inline void lighthouse(Build &b)
{
    const int g=b.middle(6);dset::settle(b,7,g,4);
    const int T=std::min(10,dset::tallest(b,0,-2,13)-2);
    b.pillar(0,-2,g+1,g+T,2.2f,rgb(200,196,190));
    for(int h=g+2;h<=g+T;h+=3)for(int q=0;q<8;++q){const float a=float(q)*.785f;dset::P(b,int(std::lround(std::cos(a)*2.2f)),-2+int(std::lround(std::sin(a)*2.2f)),h,rgb(150,40,50));}
    dset::ring(b,0,-2,0.f,1.5f,g+T+1,g+T+1,rgb(60,60,70),[](float){return false;});
    dset::P(b,0,-2,g+T+2,rgb(255,230,160),Glow);dset::P(b,0,-2,g+T+3,rgb(60,60,70));
    for(int u=-1;u<=1;++u)for(int h=g+1;h<=g+3;++h)b.put(u,0,h,{},Air);
    b.chest(0,1,1);
}
inline void inkPools(Build &b)
{
    const int g=b.middle(7);dset::settle(b,8,g,4);
    for(int q=0;q<5;++q){const float a=float(q)*1.2566f,d=q?4.5f:0.f;const int cu=int(std::lround(std::cos(a)*d)),cv=int(std::lround(std::sin(a)*d));
        for(int v=-2;v<=2;++v)for(int u=-2;u<=2;++u)if(u*u+v*v<=4+int(b.hash(q)%3u)){b.level(cu+u,cv+v,g-1);b.up(cu+u,cv+v,0,rgb(14,10,24));}}
    b.guard(0,-6,0);
    b.chest(5,5,0);
}
inline void mermaidGrotto(Build &b)
{
    const int g=b.middle(6);dset::settle(b,7,g,4);
    for(int v=-2;v<=4;++v)for(int u=-5;u<=5;++u)if(u*u+(v-1)*(v-1)<=14)b.pool(u,v,g,2);
    // a shell throne at the back
    dset::box(b,-1,-5,1,-4,g+1,g+1,shell());
    for(int q=0;q<7;++q){const float a=3.14159f*float(q)/6.f;dset::S(b,int(std::lround(std::cos(a)*2.5f)),-5-int(std::lround(std::sin(a)*1.f)),g+1,g+3+int(std::sin(a)*3.f),b.vary(shell(),q,0,g,8));}
    for(int s:{-1,1})jelly(b,s*5,-3,g,4);
    jelly(b,0,3,g-2,3);
    b.guard(0,-2,0);
    b.chest(3,-4,1);
}
inline void anchors(Build &b)
{
    const int g=b.middle(7);dset::settle(b,8,g,4);
    for(int k=0;k<3;++k){const float a=float(k)*2.094f+.5f;const int u=int(std::lround(std::cos(a)*5.f)),v=int(std::lround(std::sin(a)*5.f));
        const int T=6+k;
        dset::S(b,u,v,g+1,g+T,iron());dset::P(b,u-1,v,g+T-1,iron());dset::P(b,u+1,v,g+T-1,iron());
        dset::P(b,u-2,v,g+1,iron());dset::P(b,u+2,v,g+1,iron());dset::P(b,u-2,v,g+2,iron());dset::P(b,u+2,v,g+2,iron());dset::P(b,u-1,v,g+1,iron());dset::P(b,u+1,v,g+1,iron());
        for(int s=1;s<=5;++s)dset::P(b,u+int(std::lround(std::cos(a)*s)),v+int(std::lround(std::sin(a)*s)),g+1,s%2?iron():rgb(110,80,60));}
}
inline void kelp(Build &b)
{
    const int g=b.middle(7);dset::settle(b,8,g,4);
    for(int v=-6;v<=6;++v)for(int u=-6;u<=6;++u)if(u*u+v*v<=34)b.pool(u,v,g,2);
    for(int q=0;q<14;++q){const float a=b.frac(q)*6.2832f,d=2.f+b.frac(q,1)*5.f;const int u=int(std::lround(std::cos(a)*d)),v=int(std::lround(std::sin(a)*d));
        const int T=5+int(b.hash(q)%6u);for(int h=g-1;h<=g+T;++h)dset::P(b,u+((h/3)%2),v,h,b.vary(rgb(70,60,110),u,v,h,10),Leaf);}
    for(int u=-2;u<=2;++u)for(int s:{-1,1})dset::P(b,u,s,g-1,timber(),Wood);
    dset::P(b,-3,0,g-1,timber(),Wood);dset::P(b,3,0,g,timber(),Wood);
    b.chest(0,0,1,0,g);
}
inline void tidePools(Build &b)
{
    const int g=b.middle(7);dset::settle(b,8,g,4);
    // three rock pools stepping down toward the front, each rimmed, anemones bright on their beds
    for(int k=0;k<3;++k){const int cv=-5+k*5,lvl=g+2-k;
        for(int v=-2;v<=2;++v)for(int u=-5;u<=5;++u){if(!b.open(u,cv+v))continue;
            const bool rim=std::abs(u)==5 || std::abs(v)==2;
            if(rim)dset::S(b,u,cv+v,g+1,lvl,b.vary(b.second(),u,v,lvl,5));
            else {b.level(u,cv+v,lvl-2);b.pool(u,cv+v,lvl,2);}}
        for(int q=0;q<4;++q){const int u=-4+int(b.hash(k,q)%9u),v=cv-1+int(b.hash(q,k,3)%3u);dset::P(b,u,v,lvl-1,coral(int(b.hash(q,k))),Glow);}}
}
// ------------------------------------------------------------------------------------------------------- small
const wchar_t *const raftTexts[]={L"Read the castaway's log",L"Day nine. The light on the water moved again. I am not going to follow it. Day ten."};
inline void raft(Build &b)
{
    const int g=b.middle(4);dset::settle(b,4,g,3);
    for(int u=-3;u<=3;++u)for(int v=-2;v<=1;++v)dset::P(b,u,v,g+1,b.vary((u&1)?timber():oldTimber(),u,v,g,6),Wood);
    dset::skeleton(b,-1,-1,g+1,true,rgb(206,200,190));
    dset::S(b,3,1,g+2,g+5,timber(),Wood);
    b.read(0,3,44,0);
}
const wchar_t *const bottleTexts[]={L"Read the message in the bottle",L"If you find this, the island with the wreck is not empty. Do not sleep there."};
inline void bottle(Build &b)
{
    const int g=b.middle(3);dset::settle(b,3,g,3);
    dset::P(b,0,0,g+1,rgb(80,140,120));dset::P(b,1,0,g+1,rgb(80,140,120));dset::P(b,2,0,g+1,rgb(160,120,80));
    b.read(0,1,46,0);
}
inline void sucker(Build &b)
{
    const int g=b.middle(4);dset::settle(b,5,g,3);
    for(int v=-3;v<=3;++v)for(int u=-3;u<=3;++u)if(u*u+v*v<=8)b.pool(u,v,g,2);
    dset::ring(b,0,0,3.f,4.4f,g+1,g+1,mix(b.accent(),shell(),6),[](float){return false;});
    dset::ring(b,0,0,3.6f,4.4f,g+2,g+2,mix(b.accent(),shell(),8),[](float a){return std::cos(a*3.f)>.5f;});
}
inline void barnacleIdol(Build &b)
{
    const int g=b.middle(3);dset::settle(b,3,g,3);
    dset::figure(b,0,-1,g,7,rgb(70,74,90));
    for(int q=0;q<16;++q)dset::P(b,-1+int(b.hash(q)%3u)-(q%2?1:-1),-1+int(b.hash(q,1)%2u),g+1+int(b.hash(q,2)%6u),shell());
    dset::P(b,0,0,g+6,b.shine(),Glow);
}
inline void drownedBell(Build &b)
{
    const int g=b.middle(4);dset::settle(b,4,g,3);
    for(int v=-3;v<=3;++v)for(int u=-3;u<=3;++u)if(u*u+v*v<=10)b.pool(u,v,g,2);
    b.blob(0.f,0.f,float(g),2.f,2.f,2.4f,[&](int U,int V,int H,Rgb &c,unsigned char &t){if(H<g-1)return false;const float d=std::hypot(float(U),float(V));if(d<1.f && H<g+1)return false;
        c=b.vary(rgb(130,110,70),U,V,H,8);t=Built;return true;});
    dset::P(b,0,0,g+3,rgb(100,84,60));
}
inline void jellyPool(Build &b)
{
    const int g=b.middle(4);dset::settle(b,4,g,3);
    for(int v=-3;v<=3;++v)for(int u=-3;u<=3;++u)if(u*u+v*v<=10)b.pool(u,v,g,3);
    for(int q=0;q<3;++q){const float a=float(q)*2.094f;jelly(b,int(std::lround(std::cos(a)*1.6f)),int(std::lround(std::sin(a)*1.6f)),g-2,3+q);}
}
inline void nets(Build &b)
{
    const int g=b.middle(4);dset::settle(b,4,g,3);
    for(int u=-3;u<=3;u+=3)dset::S(b,u,-2,g+1,g+5,timber(),Wood);
    for(int u=-3;u<=3;++u)for(int h=g+2;h<=g+5;++h)if((u+h)%2==0 || h==g+5)dset::P(b,u,-2,h,rope());
    b.scenery(0,1,18);
}
inline void blackPearl(Build &b)
{
    const int g=b.middle(4);dset::settle(b,4,g,3);
    b.blob(0.f,-1.f,float(g)+.6f,2.6f,2.2f,1.4f,[&](int U,int V,int H,Rgb &c,unsigned char &t){if(H<=g)return false;c=b.vary(rgb(70,60,90),U,V,H,8);t=Built;return true;});
    dset::P(b,0,1,g+1,rgb(20,16,30));
    b.chest(2,1,1);
}
}   // namespace d_kraken
constexpr Def d_krakenSet[]={
    {"kraken.wreck",L"The Shipwreck Isle","A ship came all the way down here to break on an island.",Large,FitRegion,32,14,10,0,&d_kraken::shipwreck,{},nullptr},
    {"kraken.tentacles",L"The Tentacle Arch","Two tentacles of stone arch over the water; the third is not stone.",Large,FitRegion,32,22,9,1,&d_kraken::tentacleArch,{},nullptr},
    {"kraken.lagoon",L"The Angler's Lagoon","One light bobs on the black water of the lagoon.",Large,FitRegion,32,10,9,0,&d_kraken::lagoon,{},nullptr},
    {"kraken.temple",L"The Drowned Temple","A temple half under the sea, three bells on its shore.",Large,FitRegion,32,12,10,0,&d_kraken::drownedTemple,
     {PuzzleAll,3,nullptr,0,L"The bells hum, but the altar's door stays shut.",L"The third bell rolls out over the water and the altar's door sinks open."},d_kraken::templeTexts},
    {"kraken.reef",L"The Pearl Reef","Giant clams lie open on a reef, and they glow when nobody is looking.",Large,FitRegion,32,8,10,0,&d_kraken::pearlReef,{},nullptr},
    {"kraken.ribs",L"The Leviathan's Ribs","A whale's skeleton arches over a beach, its skull a cave.",Medium,FitFloor,9,10,10,0,&d_kraken::leviathan,{},nullptr},
    {"kraken.lighthouse",L"The Lighthouse Rock","Someone kept a light down here, on a little tower of red and white.",Medium,FitFloor,7,13,9,0,&d_kraken::lighthouse,{},nullptr},
    {"kraken.ink",L"The Ink Pools","Black ink pools on the rock round an ink spitter's nest.",Medium,FitFloor,8,6,9,0,&d_kraken::inkPools,{},nullptr},
    {"kraken.grotto",L"The Mermaid's Grotto","A shell throne in a sea grotto lit by lantern jellies.",Medium,FitWall,7,8,9,0,&d_kraken::mermaidGrotto,{},nullptr},
    {"kraken.anchors",L"The Anchor Field","Three great anchors are driven into the rock, chains running away from them.",Medium,FitFloor,8,10,9,0,&d_kraken::anchors,{},nullptr},
    {"kraken.kelp",L"The Kelp Forest","Violet kelp stands tall round a sunken boat.",Medium,FitFloor,8,12,9,0,&d_kraken::kelp,{},nullptr},
    {"kraken.tidepools",L"The Tide Pool Terrace","Rock pools step down in terraces, bright with anemones.",Medium,FitFloor,7,6,9,0,&d_kraken::tidePools,{},nullptr},
    {"kraken.raft",L"The Castaway's Raft","A raft of wreck planks, and the castaway still aboard.",Small,FitFloor,4,7,10,0,&d_kraken::raft,{},d_kraken::raftTexts},
    {"kraken.bottle",L"The Message in a Bottle","A bottle lies on the rocks with a note rolled inside.",Small,FitFloor,3,4,9,0,&d_kraken::bottle,{},d_kraken::bottleTexts},
    {"kraken.sucker",L"The Giant Sucker","A single sucker of stone as big as a room, full of water.",Small,FitFloor,5,5,9,0,&d_kraken::sucker,{},nullptr},
    {"kraken.idol",L"The Barnacle Idol","A figure crusted in barnacles stares out over the water.",Small,FitFloor,3,9,8,0,&d_kraken::barnacleIdol,{},nullptr},
    {"kraken.bell",L"The Drowned Bell","A ship's bell lies half under the water.",Small,FitFloor,4,6,8,0,&d_kraken::drownedBell,{},nullptr},
    {"kraken.jellies",L"The Jelly Lamp Pool","Lantern jellies drift in a little pool, lighting it from below.",Small,FitFloor,4,8,9,0,&d_kraken::jellyPool,{},nullptr},
    {"kraken.nets",L"The Net Racks","Fishing nets dry on poles, a long way from any sea.",Small,FitFloor,4,7,8,0,&d_kraken::nets,{},nullptr},
    {"kraken.pearl",L"The Black Pearl Clam","A dark clam sits shut tight on the rocks.",Small,FitFloor,4,5,8,0,&d_kraken::blackPearl,{},nullptr},
};
