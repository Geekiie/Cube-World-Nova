// 2.2.224 CONTENT D: Dead King's Necropolis (78): a city of the dead, mausoleum streets, the Dead King's palace
// (notes2222x\poi-d.md 2). Dressed grey-violet stone, pale statues, violet grave light.
namespace d_necro {
inline Rgb stone(const Build &b){return mix(b.second(),b.accent(),6);}
inline Rgb pale(){return rgb(150,146,160);}
inline Rgb bone(){return rgb(206,198,180);}
inline Rgb candle(const Build &b){return b.shine();}
inline Rgb bronze(){return rgb(128,96,58);}
// A grave candle: a short pale stub with a violet flame.
inline void candleAt(const Build &b,int u,int v,int g){dset::P(b,u,v,g+1,rgb(200,194,180));dset::P(b,u,v,g+2,candle(b),Glow);}
// A kneeling mourner statue facing (fu, fv): a low body, a bowed head.
inline void kneeler(const Build &b,int u,int v,int g,int fu,int fv)
{
    const Rgb c=pale();
    dset::box(b,u,v,u+(fu?0:0),v,g+1,g+3,c);
    dset::P(b,u-fv,v+fu,g+1,c);dset::P(b,u+fv,v-fu,g+1,c);      // knees
    dset::P(b,u+fu,v+fv,g+3,shade(c,6));                        // the bowed head, forward of the body
    dset::P(b,u-fu,v-fv,g+1,shade(c,-10));                      // the heels
}
// A small mausoleum: walls, a stepped roof, its door toward (0, +1) in its own frame turned by `face` (1 or -1 on u).
inline void mausoleum(const Build &b,int u,int v,int g,int face,bool open)
{
    const Rgb c=stone(b),trim=b.dark();
    for(int dv=-2;dv<=2;++dv)for(int du=-2;du<=2;++du) {
        const bool edge=std::abs(du)==2 || std::abs(dv)==2;
        if(!edge)continue;
        const bool door=(du==2*face) && std::abs(dv)<=0;
        dset::S(b,u+du,v+dv,door?g+4:g+1,g+4,c);
    }
    for(int k=0;k<3;++k)for(int dv=-2+k;dv<=2-k;++dv)for(int du=-2-0;du<=2;++du)dset::P(b,u+du,v+dv,g+5+k,b.vary(k==2?trim:c,u+du,v+dv,g+5+k,3));
    dset::P(b,u+2*face,v,g+5,candle(b),Glow);
    if(open)dset::coffin(b,u-face,v-1,g,false,b.dark(),shade(stone(b),-10),true);
}
// ------------------------------------------------------------------------------------------------------- large
const wchar_t *const gateTexts[]={L"Light the soul lantern",L"Light the soul lantern",L"Light the soul lantern",L"Light the soul lantern",
                                  L"Read the gate's inscription",L"The king receives those his servants honour. The servants kneel toward the lamps they keep."};
inline void gate(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    const Rgb c=stone(b),trim=b.dark();
    // The processional, paved, from the front to the gate.
    for(int v=-12;v<=b.r-8;++v)for(int u=-3;u<=3;++u)if(b.open(u,v))b.up(u,v,0,b.vary(std::abs(u)==3?trim:c,u,v,0,3));
    // Kneeling servants either side; each pair bows toward its lamp plinth (the near and far ones), the middle pair
    // toward empty plinths of cracked stone.
    const int rows[4]={10,4,-2,-8};
    for(int k=0;k<4;++k)for(int side:{-1,1}) {
        const bool lit=k==0 || k==3;
        kneeler(b,side*5,rows[k],g,lit?side:-side,0);
        // the plinth it faces
        const int pu=lit?side*9:side*1;
        if(!lit){ if(k==1)dset::P(b,side*2,rows[k],g+1,shade(trim,6)); continue; }
        dset::box(b,pu,rows[k],pu,rows[k],g+1,g+2,trim);
        dset::P(b,pu,rows[k],g+3,shade(c,-10));
        b.part(pu,rows[k]+1,(k==0?0:2)+(side>0?1:0),45,(k==0?0:2)+(side>0?1:0));
    }
    // Decoy plinths across from the middle servants' backs: plain, unlit, no lamp to keep.
    for(int side:{-1,1})for(int k=1;k<=2;++k)dset::box(b,side*9,rows[k],side*9,rows[k],g+1,g+1,shade(trim,-6));
    // The gate: two towers and the sealed bronze doors, the king's tithe vault behind.
    for(int side:{-1,1}){dset::box(b,side*6-1,-15,side*6+1,-13,g+1,g+dset::tallest(b,side*6,-14,13),c);dset::P(b,side*6,-12,g+8,candle(b),Glow);}
    dset::box(b,-5,-14,5,-14,g+9,g+10,trim);
    for(int u=-4;u<=4;++u)for(int h=g+1;h<=g+8;++h)b.door(u,-14,h,bronze());
    dset::walls(b,-7,-23,7,-14,g+1,g+8,c);
    dset::box(b,-7,-23,7,-15,g+9,g+9,trim);
    b.chest(0,-20,2,Locked);
    dset::coffin(b,-4,-20,g,false,trim,pale());dset::coffin(b,3,-20,g,false,trim,pale());
    b.read(4,-10,45,4);
    b.guard(0,-6,0);
}
inline void ossuary(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    // The square: sunk two with a step all round; skull walls on four sides with gaps at the middles.
    for(int v=-17;v<=17;++v)for(int u=-17;u<=17;++u) {
        const int m=std::max(std::abs(u),std::abs(v));
        if(!b.open(u,v) || b.wet(u,v))continue;
        if(m<=12)b.level(u,v,g-2);else if(m==13)b.level(u,v,g-1);
        if(m<=12)b.up(u,v,0,b.vary(((u+v+64)&1)?stone(b):b.second(),u,v,0,3));
        if(m>=15 && m<=16 && std::abs(u)>2 && std::abs(v)>2)
            for(int h=g+1;h<=g+5;++h) {
                // skull niches: a bone face with dark sockets every other block
                const bool niche=((u+v+64)%2==0) && h%2==0;
                dset::P(b,u,v,h,niche?bone():b.vary(b.dark(),u,v,h,4));
            }
    }
    // The dais at the back with the knight's chest.
    dset::box(b,-4,-11,4,-8,g-1,g,stone(b));
    dset::steps(b,-2,2,-7,g-2,2,-1,stone(b));
    for(int u:{-4,4})dset::lamp(b,u,-11,g,5,b.dark(),candle(b));
    b.guard(0,-2,2);
    b.chest(0,-10,2,0,g+1);
}
inline void avenue(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    const int len=std::min(b.r-10,26);
    for(int v=-len;v<=len;++v)for(int u=-3;u<=3;++u)if(b.open(u,v))b.up(u,v,0,b.vary(std::abs(u)==3?b.dark():stone(b),u,v,0,3));
    int n=0;
    for(int v=-len+4;v<=len-4;v+=9)for(int side:{-1,1}) {
        const int u=side*9;
        if(!b.open(u,v) || !b.open(u+2*side,v))continue;
        mausoleum(b,u,v,dset::G(b,u,v),-side,(n%3)==1);
        if(n==2)b.chest(u,v,1);
        if(n==5)b.guard(u-side*4,v,0);
        if(n==1)b.scenery(u-side*3,v+1,45);
        ++n;
        dset::lamp(b,side*4,v+4,g,4,b.dark(),candle(b));
    }
}
inline void gardens(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    // Three tiers at the back, each edge a stair of single steps all round.
    for(int v=-22;v<=12;++v)for(int u=-18;u<=18;++u) {
        if(!b.open(u,v) || b.wet(u,v))continue;
        const float d1=std::hypot(float(u),float(v+6)*1.2f),d2=std::hypot(float(u),float(v+11)*1.2f);
        const int up=std::clamp(int(13.f-d1),0,3)+std::clamp(int(7.f-d2),0,3);
        if(up>0){b.level(u,v,g+up);b.up(u,v,0,b.vary(up>=4?stone(b):rgb(84,82,90),u,v,0,4));}
    }
    // Dead grey trees with violet candles in their roots.
    for(int q=0;q<9;++q) {
        const float a=b.frac(q,1)*6.2832f,d=6.f+b.frac(q,2)*10.f;
        const int u=int(std::lround(std::cos(a)*d)),v=int(std::lround(std::sin(a)*d))-6;
        if(!b.open(u,v))continue;
        const int gg=dset::G(b,u,v),tall=5+int(b.hash(q)%4u);
        const Rgb wood=rgb(104,100,104);
        dset::S(b,u,v,gg+1,gg+tall,wood,Wood,6);
        for(int br=0;br<3;++br){const float ba=b.frac(q,br,3)*6.2832f;
            dset::tube(b,float(u),float(v),float(gg+tall-br),float(u)+std::cos(ba)*2.f,float(v)+std::sin(ba)*2.f,float(gg+tall+1),
                     float(u)+std::cos(ba)*3.5f,float(v)+std::sin(ba)*3.5f,float(gg+tall+2-br),.5f,.4f,wood,Wood);}
        candleAt(b,u+1,v,gg);candleAt(b,u-1,v+1,gg);
    }
    // The bell tower on the top tier.
    const int top=g+6,tv=-11;
    for(int du:{-2,2})for(int dv:{-2,2})dset::S(b,du,tv+dv,top+1,top+8,stone(b));
    dset::box(b,-3,tv-3,3,tv+3,top+9,top+9,b.dark());
    for(int k=1;k<=2;++k)dset::box(b,-2+k,tv-2+k,2-k,tv+2-k,top+9+k,top+9+k,b.dark());
    b.blob(0.f,float(tv),float(top+7),1.4f,1.4f,1.6f,[&](int U,int V,int H,Rgb &c,unsigned char &t){c=b.vary(bronze(),U,V,H,6);t=Built;return true;});
    b.chest(0,tv+1,1,0,top+1);
}
inline void observatory(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    const Rgb c=stone(b);
    dset::inlay(b,0,0,13.f,b.dark(),Built,-1.f,2);
    for(float r:{3.f,6.5f,10.f})dset::inlay(b,0,0,r,b.accent(),Built,r-1.f,3);
    dset::inlay(b,0,0,2.f,b.shine(),Glow,-1.f,0);
    // Twelve columns and a low ring wall with four doors.
    const int H=dset::tallest(b,0,0,16);
    for(int q=0;q<12;++q){const float a=float(q)*.5236f;const int u=int(std::lround(std::cos(a)*12.f)),v=int(std::lround(std::sin(a)*12.f));
        b.pillar(u,v,g+1,g+H,1.2f,c);dset::P(b,u,v,g+H+1,b.dark());}
    dset::ring(b,0,0,14.5f,15.5f,g+1,g+2,c,[](float a){return std::fabs(std::sin(2.f*a))<.25f;});
    // The oculus: a ring of pale light round the roof's middle over the altar.
    for(int q=0;q<20;++q){const float a=float(q)*.3142f;const int u=int(std::lround(std::cos(a)*3.f)),v=int(std::lround(std::sin(a)*3.f));
        const int r=b.roof(u,v);if(r>-999)b.put(u,v,r-1,b.shine(),Glow);}
    dset::plinth(b,0,0,g,1,1,1,b.dark());
    b.guard(0,5,1);
    b.chest(0,-1,1,0,g+2);
}
// ------------------------------------------------------------------------------------------------------ medium
inline void weeping(Build &b)
{
    const int g=b.middle(6);dset::settle(b,7,g,4);
    for(int v=-3;v<=3;++v)for(int u=-4;u<=4;++u){const float d=std::hypot(float(u),float(v)*1.2f);
        if(d<=3.2f)b.pool(u,v,g,2);else if(d<=4.4f)dset::S(b,u,v,g+1,g+1,stone(b));}
    dset::plinth(b,0,-5,g,1,1,2,b.dark());
    dset::figure(b,0,-5,g+2,9,pale(),Built,{},false,true,rgb(190,170,110));
    dset::P(b,-1,-4,g+8,rgb(120,170,220),Water);dset::P(b,1,-4,g+8,rgb(120,170,220),Water);   // tears
}
inline void coffinMaze(Build &b)
{
    const int g=b.middle(7);dset::settle(b,8,g,4);
    static const char *const maze[]={
        "#######",
        "#.....#",
        "#.#.#.#",
        "#.#C#.#",
        "#.###.#",
        "#...#.#",
        "###.###"};
    for(int r=0;r<7;++r)for(int q=0;q<7;++q) {
        const int u=(q-3)*2,v=(3-r)*2;
        const char ch=maze[r][q];
        if(ch=='#')for(int du=0;du<2;++du)for(int dv=0;dv<2;++dv)dset::S(b,u+du,v-dv,g+1,g+4,(du+dv)%2?b.dark():shade(stone(b),-8),Built,3);
        if(ch=='C'){b.chest(u,v,1);candleAt(b,u+1,v-1,g);}
    }
}
const wchar_t *const embalmerTexts[]={L"Read the embalmer's ledger",L"Wrapped nine today. The king wants more servants. I am running out of linen and out of strangers."};
inline void embalmer(Build &b)
{
    const int g=b.middle(5);dset::settle(b,5,g,3);
    const Rgb linen=rgb(196,186,160);
    for(int k=-1;k<=1;++k) {
        const int u=k*3;
        dset::box(b,u,-2,u,0,g+1,g+1,b.dark());
        for(int dv=-2;dv<=0;++dv)dset::P(b,u,dv,g+2,b.vary(linen,u,dv,g,6));
    }
    // shelves of jars against the back
    for(int u=-4;u<=4;++u){dset::S(b,u,-5,g+1,g+4,rgb(80,62,50),Wood,3);if(u%2==0)dset::P(b,u,-4,g+3,rgb(140,120,90));}
    b.read(2,3,30,0);
    b.guard(0,2,0);
    b.chest(-2,3,1);
}
inline void bell(Build &b)
{
    const int g=b.middle(6);dset::settle(b,7,g,4);
    const int H=dset::tallest(b,0,0,10);
    dset::arch(b,0,0,4,g,H,true,2,stone(b));
    b.blob(0.f,0.f,float(g+H-3),1.8f,1.8f,2.2f,[&](int U,int V,int H2,Rgb &c,unsigned char &t){c=b.vary(bronze(),U,V,H2,6);t=Built;return true;});
    dset::S(b,0,0,g+H-1,g+H,b.dark());
    b.scenery(0,3,45);
    b.guard(0,-5,0);
    b.chest(3,-3,1);
}
const wchar_t *const knightTexts[]={L"Read the bier",L"He held the bridge."};
inline void catafalque(Build &b)
{
    const int g=b.middle(6);dset::settle(b,7,g,4);
    dset::box(b,-2,-3,2,3,g+1,g+2,b.dark());
    dset::steps(b,-1,1,4,g,2,-1,stone(b));
    // the effigy lying on its back, hands on the hilt
    for(int v=-2;v<=2;++v)dset::P(b,0,v,g+3,pale());
    dset::P(b,-1,0,g+3,pale());dset::P(b,1,0,g+3,pale());dset::P(b,0,-2,g+4,pale());
    dset::S(b,0,-4,g+1,g+4,rgb(150,150,160));dset::P(b,-1,-4,g+3,rgb(110,110,120));dset::P(b,1,-4,g+3,rgb(110,110,120));   // the sword
    for(int du:{-2,2})for(int dv:{-3,3})candleAt(b,du,dv,g+2);
    b.read(3,4,45,0);
    b.chest(0,-5,1);
}
inline void brickedCrypt(Build &b)
{
    int mg=b.g0;for(int v=b.r;v<=b.r+4;++v)if(b.open(0,v) && !b.wet(0,v)){mg=b.ground(0,v);break;}
    dset::nook(b,4,4,mg,7,3,true);
    for(int v=-3;v<=3;++v)for(int u=-3;u<=3;++u)if(b.open(u,v))b.up(u,v,0,b.vary(stone(b),u,v,0,3));
    dset::coffin(b,-1,-2,mg,false,b.dark(),pale());
    dset::lamp(b,-3,-3,mg,4,b.dark(),candle(b));dset::lamp(b,3,-3,mg,4,b.dark(),candle(b));
    b.chest(2,0,2);
    b.scenery(2,b.r+2,45);
}
const wchar_t *const choirTexts[]={L"Read the hymn on the pulpit",L"Sing, and the king will hear. Stop, and he will come to see why."};
inline void choir(Build &b)
{
    const int g=b.middle(7);dset::settle(b,8,g,4);
    for(int q=0;q<7;++q) {
        const float a=3.14159f+.35f+float(q)*.41f;
        const int u=int(std::lround(std::cos(a)*6.f)),v=int(std::lround(-std::sin(a)*6.f))-1;
        dset::figure(b,u,v,dset::G(b,u,v),6,bone(),Built,b.shine(),true);
    }
    dset::plinth(b,0,-5,g,1,0,3,b.dark());
    b.read(0,-3,45,0);
}
// ------------------------------------------------------------------------------------------------------- small
inline void bench(Build &b)
{
    const int g=b.middle(3);dset::settle(b,3,g,3);
    dset::box(b,-1,-2,1,-2,g+1,g+3,stone(b));dset::P(b,0,-2,g+4,stone(b));
    for(int q=0;q<6;++q){const float a=float(q)*1.047f;dset::P(b,int(std::lround(std::cos(a)*1.2f)),-1+int(std::lround(std::sin(a)*.6f)),g+1,rgb(86,92,70),Leaf);}
    b.scenery(0,1,18);
}
const wchar_t *const robberTexts[]={L"Read the robber's note",L"Lid was lighter than it looked. The one inside was not as dead as it looked."};
inline void robber(Build &b)
{
    const int g=b.middle(3);dset::settle(b,4,g,3);
    dset::coffin(b,-1,-1,g,false,b.dark(),stone(b),true);
    dset::box(b,2,-2,3,0,g+1,g+1,shade(stone(b),-6));      // the lid, pushed off
    dset::skeleton(b,-1,2,g,false,bone(),-1);
    b.read(1,3,44,0);
    b.chest(-3,0,0);
}
inline void obelisk(Build &b)
{
    const int g=b.middle(4);dset::settle(b,5,g,3);
    dset::box(b,-1,-1,1,1,g+1,g+2,b.dark());
    for(int v=0;v<=8;++v){const int w=v<6?1:0;for(int du=-w;du<=w;++du)dset::S(b,du,-2-v+3,g+1,g+1+(w?1:0),stone(b));}
    b.scenery(2,0,45);
}
inline void candles(Build &b)
{
    const int g=b.middle(3);dset::settle(b,4,g,3);
    for(int u=-2;u<=2;++u)for(int v=-4;v<=-2;++v)b.dig(u,v,g,g+6);
    for(int k=0;k<3;++k)for(int u=-2;u<=2;++u)dset::S(b,u,-4+k,g+1,g+3-k,stone(b));
    for(int k=0;k<3;++k)for(int u=-2;u<=2;++u)if((u+k)%2==0 || k==1)candleAt(b,u,-4+k,g+3-k);
    b.chest(0,-1,0);
}
inline void boneGate(Build &b)
{
    const int g=b.middle(4);dset::settle(b,4,g,3);
    dset::arch(b,0,0,3,g,dset::tallest(b,0,0,7),true,1,bone());
    dset::heap(b,-3,-2,g,1.5f,bone(),3);dset::heap(b,3,-2,g,1.4f,bone(),5);
    dset::P(b,0,0,g+dset::tallest(b,0,0,7)+1,shade(bone(),-20));
}
inline void skullWall(Build &b)
{
    const int g=b.middle(3);dset::settle(b,4,g,3);
    for(int u=-3;u<=3;++u) {
        int wv=-999;for(int v=-1;v>=-8;--v)if(!b.open(u,v)){wv=v;break;}
        if(wv==-999)continue;
        for(int h=g+1;h<=g+6;++h)b.put(u,wv,h,((u+h+64)%2)?bone():b.vary(b.dark(),u,h,0,4));
        if(u==0){for(int h=g+1;h<=g+2;++h)b.put(u,wv,h,{},Air);b.chest(u,wv,0,0,g+1);}
    }
}
inline void raven(Build &b)
{
    const int g=b.middle(3);dset::settle(b,3,g,3);
    dset::S(b,0,0,g+1,g+4,b.dark());
    const Rgb black=rgb(30,28,36);
    dset::P(b,0,0,g+5,black);dset::P(b,0,1,g+5,black);dset::P(b,0,1,g+6,black);dset::P(b,0,-1,g+5,black);dset::P(b,0,2,g+6,rgb(60,58,50));
    dset::P(b,-1,0,g+5,black);dset::P(b,1,0,g+5,black);
    dset::P(b,0,1,g+7,b.shine(),Glow);
}
inline void urnWell(Build &b)
{
    const int g=b.middle(3);dset::settle(b,4,g,3);
    for(int v=-1;v<=1;++v)for(int u=-1;u<=1;++u)b.pool(u,v,g-1,3);
    dset::ring(b,0,0,1.6f,2.6f,g+1,g+2,stone(b),[](float){return false;});
    for(int q=0;q<4;++q){const float a=float(q)*1.57f+.78f;dset::P(b,int(std::lround(std::cos(a)*3.2f)),int(std::lround(std::sin(a)*3.2f)),g+1,rgb(140,104,80));}
    b.scenery(0,3,45);
}
}   // namespace d_necro
constexpr Def d_necroSet[]={
    {"necro.gate",L"The Dead King's Gate","Servants of stone kneel along the road to the king's sealed gate, and not all of them toward the same place.",
     Large,FitRegion,32,14,10,0,&d_necro::gate,{PuzzleAll,4,nullptr,0,L"The gate stays shut. Four lamps are kept; the rest are not.",L"The fourth lamp catches and the bronze doors grind open."},d_necro::gateTexts},
    {"necro.ossuary",L"The Ossuary Square","A square walled with skulls, where the dead still drill.",Large,FitRegion,32,10,10,1,&d_necro::ossuary,{},nullptr},
    {"necro.avenue",L"The Avenue of Mausoleums","Every door on the avenue holds somebody, and a few hold more.",Large,FitRegion,32,10,10,0,&d_necro::avenue,{},nullptr},
    {"necro.gardens",L"The Hanging Gardens of Ash","A garden of dead trees is still in bloom with candles, kept by nobody for nobody.",Large,FitRegion,32,22,9,0,&d_necro::gardens,{},nullptr},
    {"necro.observatory",L"The Lich's Observatory","A round temple is open to a sky nobody down here will see again.",Large,FitRegion,32,18,8,1,&d_necro::observatory,{},nullptr},
    {"necro.weeping",L"The Weeping Queen","A queen's statue weeps into her own basin.",Medium,FitFloor,7,13,10,0,&d_necro::weeping,{},nullptr},
    {"necro.coffins",L"The Coffin Maze","Coffins stand on end in rows, and the rows make a maze.",Medium,FitFloor,8,7,9,0,&d_necro::coffinMaze,{},nullptr},
    {"necro.embalmer",L"The Embalmer's Workshop","Stone tables, jars and linen: the dead were made ready here.",Medium,FitWall,5,7,9,0,&d_necro::embalmer,{},d_necro::embalmerTexts},
    {"necro.bell",L"The Bell of Summons","A bronze bell hangs in an arch over the street, waiting to be rung.",Medium,FitFloor,7,12,9,0,&d_necro::bell,{},nullptr},
    {"necro.knight",L"The Unknown Knight","A knight nobody named lies on a bier with a sword nobody took.",Medium,FitFloor,6,7,9,0,&d_necro::catafalque,{},d_necro::knightTexts},
    {"necro.crypt",L"The Bricked Crypt","Somebody walled up a crypt in a hurry, and badly.",Medium,FitNook,5,8,8,0,&d_necro::brickedCrypt,{},nullptr},
    {"necro.choir",L"The Choir of Bones","A choir of bone figures faces an empty pulpit.",Medium,FitFloor,8,9,9,0,&d_necro::choir,{},d_necro::choirTexts},
    {"necro.bench",L"The Mourner's Bench","A stone bench before a grave, worn smooth by somebody's long visits.",Small,FitFloor,3,6,9,0,&d_necro::bench,{},nullptr},
    {"necro.robber",L"The Grave Robber's End","A grave robber got the lid off, and that was as far as he got.",Small,FitFloor,4,5,10,0,&d_necro::robber,{},d_necro::robberTexts},
    {"necro.obelisk",L"The Toppled Obelisk","An obelisk lies where it fell, the king's name scraped off it.",Small,FitFloor,5,5,9,0,&d_necro::obelisk,{},nullptr},
    {"necro.candles",L"The Candle Shrine","Rows of violet candles burn in a niche nobody tends.",Small,FitWall,3,7,10,0,&d_necro::candles,{},nullptr},
    {"necro.bonegate",L"The Bone Gate","An archway of bones stands over nothing at all.",Small,FitFloor,4,10,8,0,&d_necro::boneGate,{},nullptr},
    {"necro.skullwall",L"The Skull Wall","A wall packed with skulls, one niche of it left empty for a reason.",Small,FitWall,4,8,9,0,&d_necro::skullWall,{},nullptr},
    {"necro.raven",L"The Stone Raven","A stone raven on a post watches the street with violet eyes.",Small,FitFloor,3,9,8,0,&d_necro::raven,{},nullptr},
    {"necro.well",L"The Urn Well","A well packed with sealed urns all the way down to the water.",Small,FitFloor,4,5,8,0,&d_necro::urnWell,{},nullptr},
};
