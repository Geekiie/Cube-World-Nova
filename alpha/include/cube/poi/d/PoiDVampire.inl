// 2.2.224 CONTENT D: Vampire Court (85): a gothic palace, ballrooms, galleries, crypts (notes2222x\poi-d.md 4).
// Wine-dark dressed stone, crimson carpet and roses, gold trim, rose candlelight.
namespace d_vampire {
inline Rgb stone(const Build &b){return mix(b.second(),rgb(96,84,92),8);}
inline Rgb crimson(){return rgb(138,22,40);}
inline Rgb gold(){return rgb(206,166,72);}
inline Rgb ebony(){return rgb(40,28,30);}
inline Rgb marble(){return rgb(176,168,172);}
inline Rgb flame(const Build &b){return b.shine();}
// A candelabrum: a stem and three to five candle flames.
inline void candelabrum(const Build &b,int u,int v,int g,int tall=4)
{
    dset::S(b,u,v,g+1,g+tall,gold(),Built,3);
    for(int du=-1;du<=1;du+=2)dset::P(b,u+du,v,g+tall,gold());
    dset::P(b,u,v,g+tall+1,flame(b),Glow);dset::P(b,u-1,v,g+tall+1,flame(b),Glow);dset::P(b,u+1,v,g+tall+1,flame(b),Glow);
}
// A chandelier hung from the roof over (u, v): a chain and a ring of candles.
inline void chandelier(const Build &b,int u,int v,int drop=6)
{
    const int r=b.roof(u,v);if(r==-999)return;
    const int ring=r-drop;
    for(int h=ring+1;h<r;++h)b.put(u,v,h,gold());
    for(int q=0;q<8;++q){const float a=float(q)*.7854f;const int du=int(std::lround(std::cos(a)*2.f)),dv=int(std::lround(std::sin(a)*2.f));
        b.put(u+du,v+dv,ring,gold());if(q%2==0)b.put(u+du,v+dv,ring+1,flame(b),Glow);}
}
// A gargoyle statue: a hunched dark figure with folded wings, on a block.
inline void gargoyle(const Build &b,int u,int v,int g,Rgb c)
{
    dset::box(b,u-1,v-1,u+1,v+1,g+1,g+1,stone(b));
    dset::box(b,u,v,u,v,g+2,g+3,c);
    dset::P(b,u-1,v,g+3,c);dset::P(b,u+1,v,g+3,c);dset::P(b,u-1,v-1,g+4,c);dset::P(b,u+1,v-1,g+4,c);   // wings
    dset::P(b,u,v+1,g+4,c);dset::P(b,u,v+1,g+5,shade(c,8));                                        // the head, peering forward
    dset::P(b,u,v+2,g+4,b.shine(),Glow);
}
// A tall window in a wall: lead lines and coloured glass that glows.
inline void window(const Build &b,int u0,int v,int g,int w,int tall,bool alongU=true)
{
    static const unsigned char glass[4][3]={{190,30,60},{60,40,150},{200,150,50},{40,120,90}};
    for(int a=0;a<w;++a)for(int k=0;k<tall;++k) {
        const int U=alongU?u0+a:u0,V=alongU?v:v+a;
        const bool lead=a==0 || a==w-1 || k%3==0 || (a==w/2);
        const bool top=k>=tall-2 && (a==0 || a==w-1);
        if(top)continue;
        const auto &c=glass[(a+k/3)%4];
        if(lead)b.put(U,V,g+1+k,ebony());else b.put(U,V,g+1+k,rgb(c[0],c[1],c[2]),Glow);
    }
}
// ------------------------------------------------------------------------------------------------------- large
inline void ballroom(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    // The chequered floor.
    for(int v=-16;v<=12;++v)for(int u=-16;u<=16;++u)if(b.open(u,v) && !b.wet(u,v))b.up(u,v,0,((u+v+64)/2)%2?marble():ebony());
    // The gallery along the back: a deck six up on columns, its balustrade, stairs at both ends.
    for(int u=-14;u<=14;++u){dset::P(b,u,-17,g+6,stone(b));dset::P(b,u,-18,g+6,stone(b));dset::P(b,u,-19,g+6,stone(b));
        if(u%2==0)dset::P(b,u,-16,g+7,gold());}
    for(int u=-14;u<=14;u+=4)dset::S(b,u,-16,g+1,g+5,stone(b));
    for(int s:{-1,1})for(int k=0;k<6;++k)dset::S(b,s*(15+k),-18,g+1,g+5-k,stone(b));
    // The dais with its chair before the gallery.
    dset::box(b,-3,-15,3,-12,g+1,g+1,crimson());
    dset::box(b,-1,-15,1,-15,g+2,g+5,ebony());dset::P(b,0,-15,g+6,gold());
    for(int x:{-9,0,9})chandelier(b,x,0,7);
    for(int x:{-9,9})chandelier(b,x,-9,6);
    for(int s:{-1,1})candelabrum(b,s*16,6,g,4);
    b.guard(0,-12,1);
    b.guard(0,2,0);
    b.chest(0,-17,2,0,g+7);
}
inline void roseGarden(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    const Rgb hedge=rgb(46,62,40),rose=rgb(178,18,40),gravel=rgb(122,112,110);
    // Gravel paths in a cross, hedges in the four beds, roses on them.
    for(int v=-16;v<=16;++v)for(int u=-16;u<=16;++u) {
        if(!b.open(u,v) || b.wet(u,v))continue;
        const bool path=std::abs(u)<=2 || std::abs(v)<=2 || std::abs(std::abs(u)+std::abs(v)-20)<=1;
        if(path){b.up(u,v,0,b.vary(gravel,u,v,0,8));continue;}
        const int m=std::max(std::abs(u),std::abs(v));
        if(m<=14 && (std::abs(u)==4 || std::abs(v)==4 || m==14 || std::abs(u)==9 || std::abs(v)==9)) {
            dset::S(b,u,v,g+1,g+2,b.vary(hedge,u,v,g,6),Leaf);
            if(((u*7+v*3+64)%3)==0)dset::P(b,u,v,g+3,b.vary(rose,u,v,g,12),Leaf);
        }
    }
    // The fountain: a basin, a column, a bowl that spills red.
    for(int v=-4;v<=4;++v)for(int u=-4;u<=4;++u){const float d=std::hypot(float(u),float(v));
        if(d<=3.5f)dset::P(b,u,v,g+1,b.vary(crimson(),u,v,g,8));else if(d<=4.5f)dset::S(b,u,v,g+1,g+2,marble());}
    dset::S(b,0,0,g+2,g+5,marble());
    dset::ring(b,0,0,0.f,1.9f,g+6,g+6,marble(),[](float){return false;});
    dset::P(b,0,0,g+7,crimson());
    for(int s:{-1,1}){dset::P(b,s*2,0,g+5,crimson());dset::P(b,0,s*2,g+5,crimson());}
    for(int s:{-1,1})for(int t:{-1,1})candelabrum(b,s*15,t*15,g,3);
    b.chest(3,-6,1);
}
const wchar_t *const galleryTexts[]={L"Pull the candle sconce",L"Read the portrait's plate",L"The Countess Ysolde. Her hand rests on the candle sconce, and she is smiling at something behind the wall."};
inline void gallery(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    const int H=dset::tallest(b,0,0,10);
    // A long gallery along v: dressed walls with portraits between columns, busts on plinths down the middle.
    for(int s:{-1,1}) {
        for(int v=-18;v<=14;++v)dset::S(b,s*7,v,g+1,g+H,stone(b));
        for(int v=-16;v<=12;v+=6) {
            // a portrait: a gold frame round a dark canvas with a pale face
            for(int dv=-1;dv<=1;++dv)for(int k=3;k<=6;++k){const bool frame=std::abs(dv)==1 || k==3 || k==6;
                dset::P(b,s*6,v+dv,g+k,frame?gold():(k==5 && dv==0?rgb(200,170,160):rgb(60,24,34)));}
        }
    }
    for(int v=-12;v<=10;v+=6){dset::plinth(b,0,v,g,0,0,2,marble());dset::P(b,0,v,g+3,marble());dset::P(b,0,v,g+4,shade(marble(),10));}
    for(int v=-18;v<=14;++v)if(b.open(0,v))for(int u=-2;u<=2;++u)if(std::abs(u)==2 || v%6)b.up(u,v,0,crimson());
    // The hidden study behind the west wall: its door a stretch of wall that slides when the sconce is pulled.
    dset::walls(b,-15,-9,-8,-1,g+1,g+6,stone(b));
    dset::box(b,-15,-9,-8,-1,g+7,g+7,ebony());
    for(int v=-6;v<=-4;++v)for(int h=g+1;h<=g+4;++h)b.door(-7,v,h,stone(b));
    b.part(-6,-8,0,9,0);
    dset::P(b,-6,-8,g+4,flame(b),Glow);
    b.read(-5,-2,45,1);
    b.chest(-12,-5,2,Locked);
    dset::coffin(b,-13,-7,g,true,ebony(),crimson());
}
inline void countessCrypt(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    for(int v=-12;v<=12;++v)for(int u=-12;u<=12;++u)if(b.open(u,v) && u*u+v*v<=144)b.up(u,v,0,b.vary(((u+v+64)%2)?stone(b):b.dark(),u,v,0,3));
    // Eight coffins round the raised red sarcophagus.
    for(int q=0;q<8;++q){const float a=float(q)*.7854f;const int u=int(std::lround(std::cos(a)*8.f)),v=int(std::lround(std::sin(a)*8.f));
        dset::coffin(b,u,v,g,std::fabs(std::cos(a))<.5f,ebony(),stone(b));}
    dset::box(b,-2,-3,2,3,g+1,g+2,stone(b));
    dset::coffin(b,-1,-1,g+2,false,crimson(),shade(crimson(),20));
    dset::P(b,0,2,g+5,gold());
    // The gargoyle's pillar behind it.
    dset::box(b,-1,-8,1,-6,g+1,g+6,stone(b));
    gargoyle(b,0,-7,g+6,rgb(60,40,48));
    for(int q=0;q<4;++q){const float a=float(q)*1.5708f+.785f;candelabrum(b,int(std::lround(std::cos(a)*5.f)),int(std::lround(std::sin(a)*5.f)),g,3);}
    b.guard(0,5,2);
    b.chest(0,4,2);
}
inline void throneHall(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    const int H=dset::tallest(b,0,-10,14);
    // The carpet from the door to the dais.
    for(int v=-14;v<=b.r-10;++v)for(int u=-2;u<=2;++u)if(b.open(u,v))b.up(u,v,0,std::abs(u)==2?gold():b.vary(crimson(),u,v,0,4));
    // Side walls of tall windows.
    for(int s:{-1,1}){for(int v=-18;v<=10;++v)dset::S(b,s*12,v,g+1,g+H,stone(b));
        for(int v=-14;v<=6;v+=7)window(b,s*12,v,g+1,4,std::min(H-2,10),false);}
    // The dais and the throne of thorns.
    dset::box(b,-5,-18,5,-14,g+1,g+2,stone(b));
    dset::box(b,-2,-17,2,-16,g+3,g+3,crimson());
    dset::box(b,-2,-18,2,-18,g+3,g+11,ebony());
    for(int k=0;k<5;++k){dset::P(b,-3,-18,g+4+k*2,ebony());dset::P(b,3,-18,g+5+k*2,ebony());}
    for(int u=-2;u<=2;u+=2)dset::spike(b,float(u),-18.f,g+11,3,.8f,ebony());
    dset::P(b,-2,-16,g+4,ebony());dset::P(b,2,-16,g+4,ebony());
    for(int s:{-1,1})candelabrum(b,s*4,-13,g,4);
    b.chest(0,-20,1);
}
// ------------------------------------------------------------------------------------------------------ medium
inline void banquet(Build &b)
{
    const int g=b.middle(7);dset::settle(b,8,g,4);
    dset::box(b,-1,-5,1,5,g+2,g+2,rgb(78,44,36));
    for(int v=-5;v<=5;v+=5)for(int u:{-1,1})dset::P(b,u,v,g+1,rgb(60,34,30));
    for(int v=-4;v<=4;v+=2){dset::P(b,(v%4)?-1:1,v,g+3,gold());}
    for(int v=-3;v<=3;v+=6)candelabrum(b,0,v,g+2,1);
    for(int v=-4;v<=4;v+=2)for(int s:{-1,1}){const int u=s*(3+((v+8)%3==0?1:0));dset::P(b,u,v,g+1,ebony());dset::P(b,u+s,v,g+1,ebony());dset::P(b,u+s,v,g+2,ebony());}
    b.chest(0,-7,1);
}
inline void mirrors(Build &b)
{
    const int g=b.middle(6);dset::settle(b,7,g,4);
    const Rgb glass=rgb(170,180,196);
    for(int s:{-1,1})for(int v=-6;v<=6;++v) {
        const bool frame=(v+6)%4==0;
        for(int h=g+1;h<=g+6;++h)dset::P(b,s*3,v,h,frame || h==g+1 || h==g+6?gold():glass);
    }
    for(int v=-5;v<=5;++v)for(int u=-2;u<=2;++u)if(b.open(u,v))b.up(u,v,0,crimson());
    b.scenery(-2,0,45,-999,1);
}
inline void stage(Build &b)
{
    const int g=b.middle(6);dset::settle(b,7,g,4);
    dset::box(b,-4,-5,4,-1,g+1,g+2,rgb(84,52,40));
    dset::box(b,-1,0,1,0,g+1,g+1,rgb(84,52,40));   // the step up
    for(int u=-4;u<=4;++u)dset::S(b,u,-6,g+1,g+9,u==-4||u==4?gold():b.vary(crimson(),u,-6,g,6));
    for(int s:{-1,1})for(int v=-5;v<=-1;++v)if(v<=-4)dset::S(b,s*5,v,g+1,g+9,b.vary(crimson(),s,v,g,6));
    for(int u=-5;u<=5;++u)dset::P(b,u,-1,g+9,gold());
    for(int s:{-1,1})dset::P(b,s*3,0,g+1,flame(b),Glow);
    b.guard(0,-3,0);
    b.chest(5,1,0);
}
const wchar_t *const cellarTexts[]={L"Turn the cask's tap"};
inline void cellar(Build &b)
{
    const int mg=b.g0;
    dset::nook(b,4,4,mg,6,3);
    // Racks of casks along both sides, one with a brass tap.
    for(int s:{-1,1})for(int v=-3;v<=2;v+=2)for(int dv=0;dv<=1;++dv) {
        for(int h=mg+1;h<=mg+2;++h)dset::P(b,s*3,v+dv,h,b.vary(rgb(96,60,40),s,v+dv,h,8),Wood);
        dset::P(b,s*3,v+dv,mg+3,rgb(70,70,74));
    }
    dset::P(b,2,-1,mg+2,gold());
    b.part(2,-1,0,9,0,mg+1,0);
    // The back niche, walled with a cask-end that swings aside.
    for(int u=-1;u<=1;++u){b.dig(u,-5,mg,mg+4);b.dig(u,-6,mg,mg+4);for(int h=mg+1;h<=mg+3;++h)b.door(u,-4,h,rgb(96,60,40));}
    b.chest(0,-6,2,Locked);
}
inline void balcony(Build &b)
{
    const int g=b.middle(5);dset::settle(b,6,g,4);
    // A balcony against the wall, four up, a balustrade with gargoyles at the corners and the middle.
    for(int u=-5;u<=5;++u)for(int v=-5;v<=-3;++v)dset::P(b,u,v,g+4,stone(b));
    for(int u=-5;u<=5;u+=5)dset::S(b,u,-3,g+1,g+3,stone(b));
    for(int u=-5;u<=5;++u)if(u%5)dset::P(b,u,-2,g+5,gold());
    for(int k=1;k<=3;++k)dset::box(b,6+k-1,-4,6+k-1,-3,g+1,g+4-k,stone(b));
    for(int u:{-4,0,4})gargoyle(b,u,-4,g+4,rgb(58,44,50));
    b.guard(0,1,0);
    b.chest(-2,-4,1,0,g+5);
}
inline void musicRoom(Build &b)
{
    const int g=b.middle(6);dset::settle(b,6,g,4);
    dset::box(b,-3,-3,1,-2,g+2,g+2,ebony());
    for(int u=-3;u<=1;++u){dset::P(b,u,-1,g+2,(u&1)?ebony():marble());dset::P(b,u,-3,g+1,ebony());}
    dset::S(b,-3,-2,g+1,g+1,ebony());dset::S(b,1,-2,g+1,g+1,ebony());
    dset::curve(b,4.f,-3.f,float(g+1),5.f,-3.f,float(g+5),3.f,-3.f,float(g+7),.6f,.6f,[&](float,int U,int V,int H,Rgb &c,unsigned char &t){c=gold();t=Built;return true;});
    for(int h=g+2;h<=g+6;++h)dset::P(b,3,-3,h,rgb(220,210,190));
    dset::P(b,-1,0,g+1,crimson());candelabrum(b,-5,-3,g,4);
    b.scenery(-1,1,12);
}
inline void laboratory(Build &b)
{
    const int g=b.middle(6);dset::settle(b,7,g,4);
    for(int v=-3;v<=0;++v)for(int u=-2;u<=2;++u)if(u*u+(v+1)*(v+1)<=5){b.level(u,v,g-1);b.up(u,v,0,b.vary(crimson(),u,v,0,10),Glow);}
    for(int s:{-1,1}){dset::box(b,s*5,-3,s*5,1,g+1,g+2,rgb(70,46,40));
        for(int v=-3;v<=1;v+=2){dset::P(b,s*5,v,g+3,rgb(150,190,200));dset::P(b,s*5,v,g+4,b.shine(),Glow);}}
    for(int u=-4;u<=4;++u)dset::S(b,u,-6,g+1,g+5,(u&1)?rgb(80,56,44):rgb(110,40,50),Wood,4);
    b.guard(0,2,0);
    b.chest(4,3,1);
}
// ------------------------------------------------------------------------------------------------------- small
inline void chaise(Build &b)
{
    const int g=b.middle(3);dset::settle(b,3,g,3);
    dset::box(b,-2,-1,1,-1,g+1,g+1,crimson());dset::box(b,-2,-2,1,-2,g+1,g+2,crimson());dset::P(b,-2,-1,g+2,crimson());
    candelabrum(b,3,-2,g,3);
    b.scenery(0,1,18);
}
const wchar_t *const letterTexts[]={L"Read the torn letter",L"Come to the ball, he wrote. You will never grow old, he wrote. He did not say I would never leave."};
inline void letter(Build &b)
{
    const int g=b.middle(3);dset::settle(b,4,g,3);
    dset::skeleton(b,-1,-1,g,false,rgb(206,198,184));
    for(int v=0;v<=4;++v)for(int u=-2;u<=0;++u)if(v>=2)dset::P(b,u,-1+v,g+1,b.vary(crimson(),u,v,g,10));
    b.read(1,2,44,0);
}
inline void batChandelier(Build &b)
{
    const int g=b.middle(3);dset::settle(b,3,g,3);
    chandelier(b,0,0,6);
    const int r=b.roof(0,0);
    for(int q=0;q<6;++q){const float a=float(q)*1.047f+.5f;const int u=int(std::lround(std::cos(a)*2.f)),v=int(std::lround(std::sin(a)*2.f));
        if(r>-999){b.put(u,v,r-7,rgb(30,22,28));b.put(u,v,r-8,rgb(30,22,28));}}
    (void)g;
}
inline void uprightCoffin(Build &b)
{
    const int g=b.middle(3);dset::settle(b,3,g,3);
    for(int u=-1;u<=1;++u)for(int h=g+1;h<=g+5;++h) {
        const bool side=std::abs(u)==1 || h==g+5;
        dset::P(b,u,-2,h,side?ebony():crimson());
        if(side)dset::P(b,u,-1,h,ebony());
    }
    dset::box(b,2,-1,2,0,g+1,g+5,ebony());   // the lid, leaning aside
    b.chest(0,-1,0);
}
inline void petals(Build &b)
{
    const int mg=b.g0;
    dset::nook(b,2,2,mg,5,3,true);
    for(int v=-2;v<=b.r+6;++v)for(int k=0;k<2;++k){const int u=int(b.hash(v,k)%3u)-1;if(b.open(u,v) && (v+k)%2==0)b.up(u,v,0,rgb(170,20,44));}
    b.chest(0,-1,1);
}
inline void stainedGlass(Build &b)
{
    const int g=b.middle(3);dset::settle(b,4,g,3);
    // set into the face behind
    int wv=-999;for(int v=-1;v>=-8;--v)if(!b.open(0,v)){wv=v;break;}
    if(wv==-999)wv=-4;
    window(b,-2,wv,g+1,5,8,true);
    for(int u=-3;u<=3;++u)dset::P(b,u,wv+1,g+1,stone(b));
}
inline void silverCandelabrum(Build &b)
{
    const int g=b.middle(3);dset::settle(b,3,g,3);
    const Rgb silver=rgb(190,190,200);
    dset::box(b,-1,-1,1,1,g+1,g+1,silver);
    dset::S(b,0,0,g+2,g+6,silver);
    for(int s:{-1,1}){dset::P(b,s,0,g+5,silver);dset::P(b,s*2,0,g+5,silver);dset::P(b,s*2,0,g+6,silver);dset::P(b,s*2,0,g+7,flame(b),Glow);
        dset::P(b,0,s,g+4,silver);dset::P(b,0,s*2,g+4,silver);dset::P(b,0,s*2,g+5,flame(b),Glow);}
    dset::P(b,0,0,g+7,flame(b),Glow);
    b.chest(2,2,0);
}
inline void servantStair(Build &b)
{
    const int g=b.middle(4);dset::settle(b,5,g,3);
    const int H=std::min(6,dset::tallest(b,0,-3,8)-2);
    for(int k=1;k<=H;++k)dset::box(b,-4+k,-4,-4+k,-3,g+1,g+k,stone(b));
    dset::box(b,-4+H,-4,-4+H+2,-3,g+H,g+H,stone(b));
    for(int u=-3;u<=-3+H+2;++u)dset::P(b,u,-2,g+H+1,ebony());
    b.chest(-4+H+2,-4,1,0,g+H+1);
}
}   // namespace d_vampire
constexpr Def d_vampireSet[]={
    {"vampire.ballroom",L"The Grand Ballroom","A ballroom of chandeliers and black and white marble, where the dancers wait for someone to join them.",
     Large,FitRegion,32,16,10,0,&d_vampire::ballroom,{},nullptr},
    {"vampire.garden",L"The Blood Rose Garden","A walled night garden of red roses round a fountain that runs red.",Large,FitRegion,32,10,10,0,&d_vampire::roseGarden,{},nullptr},
    {"vampire.gallery",L"The Gallery of Portraits","A long gallery of portraits, one of a countess who is smiling at the wall.",Large,FitRegion,32,12,9,0,&d_vampire::gallery,
     {PuzzleAll,1,nullptr,0,nullptr,L"Stone slides on stone, and part of the wall swings inward."},d_vampire::galleryTexts},
    {"vampire.crypt",L"The First Countess's Crypt","The first countess sleeps in red under the watch of her gargoyle.",Large,FitRegion,32,12,8,1,&d_vampire::countessCrypt,{},nullptr},
    {"vampire.throne",L"The Throne of Thorns","A throne of black thorns stands empty under tall windows of coloured glass.",Large,FitRegion,32,16,10,0,&d_vampire::throneHall,{},nullptr},
    {"vampire.banquet",L"The Banquet Table","A feast table is set with goblets and candles, the chairs pushed back as if everyone left at once.",Medium,FitFloor,7,8,10,0,&d_vampire::banquet,{},nullptr},
    {"vampire.mirrors",L"The Mirror Hall","A corridor of tall mirrors that show the room and not who stands in it.",Medium,FitFloor,7,8,9,0,&d_vampire::mirrors,{},nullptr},
    {"vampire.stage",L"The Jester's Stage","A little stage with red curtains, the show long over.",Medium,FitFloor,7,11,9,0,&d_vampire::stage,{},nullptr},
    {"vampire.cellar",L"The Wine Cellar","Casks of wine in racks, one of them fitted with a brass tap that is not for wine.",Medium,FitNook,5,7,9,0,&d_vampire::cellar,
     {PuzzleAll,1,nullptr,0,nullptr,L"The tap turns with a clunk and a cask-end swings away from the wall."},d_vampire::cellarTexts},
    {"vampire.balcony",L"The Gargoyle Balcony","Three gargoyles keep watch from a balcony, and one of them is breathing.",Medium,FitWall,6,9,9,0,&d_vampire::balcony,{},nullptr},
    {"vampire.music",L"The Music Room","A harpsichord and a gilded harp wait in a quiet room.",Medium,FitFloor,6,9,9,0,&d_vampire::musicRoom,{},nullptr},
    {"vampire.lab",L"The Blood Mage's Laboratory","Glass vessels and a glowing red pool: a blood mage's workroom.",Medium,FitWall,7,8,9,1,&d_vampire::laboratory,{},nullptr},
    {"vampire.chaise",L"The Velvet Chaise","A red velvet couch by a candelabrum, for whoever waits here.",Small,FitFloor,3,8,9,0,&d_vampire::chaise,{},nullptr},
    {"vampire.letter",L"The Torn Love Letter","A guest in a ball gown never left the court.",Small,FitFloor,4,5,9,0,&d_vampire::letter,{},d_vampire::letterTexts},
    {"vampire.batchandelier",L"The Bat Chandelier","A chandelier hangs heavy with sleeping bats.",Small,FitFloor,3,10,8,0,&d_vampire::batChandelier,{},nullptr},
    {"vampire.coffin",L"The Upright Coffin","An open coffin stands against the wall, empty but for a ring.",Small,FitWall,3,7,9,0,&d_vampire::uprightCoffin,{},nullptr},
    {"vampire.petals",L"The Rose Petal Trail","Red petals lead to a crack in the wall.",Small,FitNook,3,6,8,0,&d_vampire::petals,{},nullptr},
    {"vampire.window",L"The Stained-Glass Window","A window of coloured glass glows in the rock with no sky behind it.",Small,FitWall,4,10,9,0,&d_vampire::stainedGlass,{},nullptr},
    {"vampire.candelabrum",L"The Silver Candelabrum","A silver candelabrum still burns in an empty corner.",Small,FitFloor,3,9,8,0,&d_vampire::silverCandelabrum,{},nullptr},
    {"vampire.stair",L"The Servants' Stair","A narrow stair climbs the wall to a landing the servants used.",Small,FitWall,5,10,8,0,&d_vampire::servantStair,{},nullptr},
};
