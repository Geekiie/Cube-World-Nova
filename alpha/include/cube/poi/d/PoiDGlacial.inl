// 2.2.224 CONTENT D: Glacial Citadel (95): an ice fortress, blue ice halls, frozen courtyards, a garrison
// (notes2222x\poi-d.md 6). Ice brick and blue ice on steel-blue stone, garrison blue and white, cold white light.
namespace d_glacial {
inline Rgb brick(const Build &b){return mix(b.second(),b.accent(),6);}
inline Rgb ice(){return rgb(150,206,240);}
inline Rgb deepIce(){return rgb(96,160,214);}
inline Rgb snow(){return rgb(232,240,246);}
inline Rgb banner(){return rgb(40,70,140);}
inline Rgb wood(){return rgb(96,78,62);}
inline Rgb light(const Build &b){return b.shine();}
// A battlement wall run along u or v: solid to `top`, merlons every other block above it.
inline void battlement(const Build &b,int a0,int a1,int at,int g,int top,bool alongU,int thick=2)
{
    for(int a=a0;a<=a1;++a)for(int d=0;d<thick;++d){const int u=alongU?a:at+d,v=alongU?at+d:a;
        dset::S(b,u,v,g+1,g+top,brick(b),Built,5);
        if(d==0 && (a&1))dset::P(b,u,v,g+top+1,brick(b));}
}
inline void tower(const Build &b,int u,int v,int g,int tall,float rad=2.6f)
{
    b.pillar(u,v,g+1,g+tall,rad,brick(b));
    for(int q=0;q<8;++q){const float a=float(q)*.785f;if(q%2)dset::P(b,u+int(std::lround(std::cos(a)*rad)),v+int(std::lround(std::sin(a)*rad)),g+tall+1,brick(b));}
    dset::P(b,u,v,g+tall+1,light(b),Glow);
}
// An icicle hanging from the roof over (u, v).
inline void icicle(const Build &b,int u,int v,int len)
{
    const int r=b.roof(u,v);if(r==-999)return;
    for(int k=1;k<=len;++k)b.put(u,v,r-k,k==len?rgb(220,244,255):ice(),k==len?Glow:Built);
}
// ------------------------------------------------------------------------------------------------------- large
inline void courtyard(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    const int H=std::min(7,dset::tallest(b,0,0,9));
    // Four walls with gates at their middles, a tower at each corner.
    for(int s:{-1,1}){battlement(b,-16,-4,s*17,g,H,true);battlement(b,4,16,s*17,g,H,true);
        battlement(b,-16,-4,s*17,g,H,false);battlement(b,4,16,s*17,g,H,false);}
    for(int su:{-1,1})for(int sv:{-1,1})tower(b,su*17,sv*17,g,H+4);
    for(int s:{-1,1})for(int t:{-1,1}){dset::P(b,s*4,t*17,g+H+1,banner());dset::P(b,s*4,t*17,g+H+2,banner());}
    // The frozen fountain: a basin of ice and a column frozen mid-splash.
    for(int v=-4;v<=4;++v)for(int u=-4;u<=4;++u){const float d=std::hypot(float(u),float(v));
        if(d<=3.4f)b.up(u,v,0,b.vary(deepIce(),u,v,0,6));else if(d<=4.4f)dset::S(b,u,v,g+1,g+1,brick(b));}
    dset::spike(b,0.f,0.f,g,6,1.6f,ice(),Built,0.f,0.f,light(b),true);
    for(int q=0;q<4;++q){const float a=float(q)*1.5708f+.785f;dset::curve(b,0.f,0.f,float(g+5),std::cos(a)*2.f,std::sin(a)*2.f,float(g+6),std::cos(a)*3.f,std::sin(a)*3.f,float(g+2),.6f,.5f,
        [&](float,int U,int V,int Hh,Rgb &c,unsigned char &t){c=ice();t=Built;return true;});}
    b.guard(0,-10,0);
    b.guard(0,10,1);
    b.chest(5,-5,1);
}
inline void frozenKings(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    const int H=dset::tallest(b,0,0,13);
    for(int s:{-1,1})for(int v=-20;v<=12;++v)dset::S(b,s*11,v,g+1,g+H,brick(b),Built,5);
    for(int v=-20;v<=12;++v)for(int u=-10;u<=10;++u)if(b.open(u,v))b.up(u,v,0,b.vary(std::abs(u)<=2?deepIce():b.second(),u,v,0,4));
    // Six kings, crowned, standing in pillars of ice open at the front.
    for(int k=0;k<3;++k)for(int s:{-1,1}) {
        const int u=s*7,v=8-k*9;
        dset::figure(b,u,v,g,8,rgb(70,80,96),Built,{},false,true,rgb(200,176,90));
        for(int h=g+1;h<=g+10;++h)for(int du=-2;du<=2;++du)for(int dv=-2;dv<=2;++dv){
            if(std::abs(du)<2 && std::abs(dv)<2)continue;
            if(dv==2*(-s*0+1) && std::abs(du)<=1 && h<=g+9)continue;   // the front, open
            if(du*du+dv*dv<=6)dset::P(b,u+du,v+dv,h,b.vary(ice(),u+du,v+dv,h,6));}
    }
    // The throne at the end on its dais.
    dset::box(b,-4,-19,4,-16,g+1,g+2,brick(b));
    dset::box(b,-1,-19,1,-19,g+3,g+9,deepIce());dset::box(b,-1,-18,1,-18,g+3,g+3,deepIce());
    for(int s:{-1,1})dset::P(b,s*2,-18,g+4,deepIce());
    for(int u=-8;u<=8;u+=4)icicle(b,u,-4,3);
    b.guard(0,-14,1);
    b.chest(0,-21,2);
}
inline void glacierHeart(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    const int H=dset::tallest(b,0,-4,26);
    // The heart: a great prism of blue ice, lit from within, shards crowding its foot; a split up its front.
    for(int k=0;k<=H;++k) {
        const float rr=6.f*(1.f-std::pow(float(k)/float(H+1),1.6f))+.6f;
        const int R=int(std::ceil(rr));
        for(int dv=-R;dv<=R;++dv)for(int du=-R;du<=R;++du) {
            const float ax=float(std::abs(du)),ay=float(std::abs(dv));
            if(std::max(ax,ay*.866f+ax*.5f)>rr)continue;
            if(du==0 && dv>0 && k<=4)continue;   // the split
            const bool rim=std::max(ax,ay*.866f+ax*.5f)>rr-1.f;
            dset::P(b,du,dv-4,g+1+k,rim?b.vary(ice(),du,dv,k,6):mix(light(b),ice(),6),rim?Built:Glow);
        }
    }
    for(int du=-1;du<=1;++du)for(int dv=-3;dv<=1;++dv)for(int h=g+1;h<=g+4;++h)b.put(du,dv-4,h,{},Air);   // the hollow inside
    b.chest(0,-5,1);
    for(int q=0;q<9;++q){const float a=b.frac(q,2)*6.2832f,d=8.f+b.frac(q,3)*6.f;
        dset::spike(b,std::cos(a)*d,std::sin(a)*d-4.f,g,3+int(b.hash(q)%6u),1.4f,ice(),Built,std::cos(a)*2.f,std::sin(a)*2.f,light(b),q%3==0);}
}
inline void bastionGate(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    const int H=dset::tallest(b,0,-16,13);
    // A gatehouse across the back: two towers and a wall, its arch barred by icicles; the killing court before it.
    battlement(b,-15,-4,-17,g,H-2,true,3);battlement(b,4,15,-17,g,H-2,true,3);
    for(int s:{-1,1})tower(b,s*5,-16,g,H,3.f);
    dset::box(b,-3,-17,3,-15,g+8,g+H-2,brick(b));
    for(int u=-2;u<=2;++u)for(int h=g+1;h<=g+7;++h)if(h>=g+8-((u+2)%3)-2)dset::P(b,u,-16,h,ice(),Built);
    for(int u=-2;u<=2;u+=2)for(int h=g+3;h<=g+7;++h)dset::P(b,u,-16,h,ice());
    for(int v=-14;v<=10;++v)for(int u=-12;u<=12;++u)if(b.open(u,v))b.up(u,v,0,b.vary(((u+64)/3+(v+64)/3)%2?b.second():brick(b),u,v,0,4));
    b.guard(0,-6,2);
    b.chest(0,-13,2);
}
inline void auroraLake(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    // The frozen lake, its ice glassy, fishing holes in it, a hut in the middle.
    for(int v=-18;v<=18;++v)for(int u=-18;u<=18;++u){const float d=std::hypot(float(u),float(v));if(d>18.f || !b.open(u,v) || b.wet(u,v))continue;
        b.up(u,v,0,b.vary(d<16.f?deepIce():ice(),u,v,0,5));}
    for(int q=0;q<4;++q){const float a=float(q)*1.5708f+.4f;const int u=int(std::lround(std::cos(a)*9.f)),v=int(std::lround(std::sin(a)*9.f));
        b.pool(u,v,g,2);b.pool(u+1,v,g,2);}
    dset::walls(b,-3,-3,3,3,g+1,g+3,wood(),1,false,Wood);
    for(int k=0;k<3;++k)dset::box(b,-3+k,-3,3-k,3,g+4+k,g+4+k,k==2?snow():wood(),Wood);
    b.chest(0,-1,1);
    // The aurora: bands of green and violet light hung along the roof.
    for(int band=0;band<3;++band)for(int s=-18;s<=18;++s) {
        const float t=float(s)/18.f;
        const int u=s,v=-10+band*9+int(std::lround(std::sin(t*3.f+float(band))*4.f));
        const int r=b.roof(u,v);if(r==-999)continue;
        const Rgb c=band==1?rgb(170,110,240):rgb(90,240,160);
        b.put(u,v,r-1,c,Glow);if((s+band)%3==0)b.put(u,v,r-2,c,Glow);
    }
}
// ------------------------------------------------------------------------------------------------------ medium
inline void armoury(Build &b)
{
    const int g=b.middle(6);dset::settle(b,7,g,4);
    battlement(b,-6,6,-6,g,5,true,1);battlement(b,-6,-1,-6,g,5,false,1);
    // racks of spears, ice-crusted, along the back and the side
    for(int u=-4;u<=4;u+=2){dset::S(b,u,-5,g+1,g+5,rgb(110,112,120));dset::P(b,u,-5,g+6,rgb(160,164,176));dset::P(b,u,-5,g+2,ice());}
    for(int v=-4;v<=0;v+=2){dset::P(b,-5,v,g+2,banner());dset::P(b,-5,v,g+3,banner());dset::P(b,-5,v,g+4,snow());}
    dset::box(b,-4,-4,4,-4,g+1,g+1,wood(),Wood);
    b.chest(3,-2,1);
}
const wchar_t *const wardTexts[]={L"Touch the frost rune",L"Touch the frost rune",L"Touch the frost rune",L"Read the ward plate",L"The ward holds while the frost holds. Wake all three before it closes again."};
inline void runeWard(Build &b)
{
    const int g=b.middle(7);dset::settle(b,8,g,4);
    // a strongroom sealed by a wall of ice, three frost runes round it
    dset::walls(b,-3,-7,3,-3,g+1,g+5,brick(b));dset::box(b,-3,-7,3,-3,g+6,g+6,b.dark());
    for(int u=-1;u<=1;++u)for(int h=g+1;h<=g+4;++h)b.door(u,-3,h,ice());
    const int pu[3]={-6,0,6},pv[3]={-2,3,-2};
    for(int k=0;k<3;++k){dset::S(b,pu[k],pv[k]-1,g+1,g+2,b.dark());dset::P(b,pu[k],pv[k]-1,g+3,light(b),Glow);b.part(pu[k],pv[k],k,45,k);}
    b.read(3,4,45,3);
    b.chest(0,-5,2,Locked);
}
inline void mageRoom(Build &b)
{
    const int g=b.middle(6);dset::settle(b,7,g,4);
    dset::ring(b,0,0,5.5f,6.5f,g+1,g+4,brick(b),[](float a){return std::fabs(a-1.5708f)<.35f;});
    for(float r:{2.f,4.f})dset::inlay(b,0,0,r,light(b),Glow,r-.8f,0);
    dset::S(b,0,-3,g+1,g+2,wood());
    b.blob(0.f,-3.f,float(g+4),1.2f,.6f,1.2f,[&](int U,int V,int H,Rgb &c,unsigned char &t){c=rgb(200,236,255);t=Glow;return true;});
    b.guard(2,1,0);
    b.chest(-3,-3,1);
}
inline void yetiDen(Build &b)
{
    const int mg=b.g0;
    dset::nook(b,4,4,mg,7,4);
    for(int v=-4;v<=4;++v)for(int u=-4;u<=4;++u)if(b.open(u,v))b.up(u,v,0,b.vary((u+v)&1?snow():rgb(150,130,110),u,v,0,10));
    dset::heap(b,-2,-3,mg,1.6f,rgb(210,200,180),5);
    b.guard(0,0,0);
    b.chest(2,-3,1);
}
inline void frozenFalls(Build &b)
{
    const int g=b.middle(6);dset::settle(b,7,g,4);
    dset::alcove(b,-5,5,-9,-1,g,g+14);   // the face may stand close: open the ledge, the pool and the room behind
    const int lip=g+dset::tallest(b,0,-5,12);
    for(int u=-3;u<=3;++u){dset::S(b,u,-7,g+1,lip,brick(b));dset::P(b,u,-6,lip,brick(b));}
    // the falls, frozen in a curtain, thinning at its sides; a frozen pool at its foot
    for(int u=-2;u<=2;++u)for(int h=g+1;h<=lip-1;++h)if(std::abs(u)<2 || (h+u)%3)dset::P(b,u,-5,h,b.vary(ice(),u,h,0,8),(h%4==0 && std::abs(u)<2)?Glow:Built);
    for(int v=-4;v<=-1;++v)for(int u=-4;u<=4;++u)if(u*u+(v+3)*(v+3)<=12)b.up(u,v,0,deepIce());
    // the room behind
    for(int u=-5;u<=5;++u)for(int v=-9;v<=-6;++v)if(!(std::abs(u)<=3 && v==-7))b.dig(u,v,g,g+5);
    for(int u=-3;u<=3;++u)b.dig(u,-8,g,g+5);
    b.chest(0,-8,1);
}
const wchar_t *const beaconTexts[]={L"Light the beacon"};
inline void beacon(Build &b)
{
    const int g=b.middle(6);dset::settle(b,7,g,4);
    const int T=std::min(8,dset::tallest(b,0,-2,12)-3);
    // a square tower, a stair winding up its outside to the beacon basin; the garrison cache in its foot
    dset::box(b,-2,-4,2,0,g+1,g+T,brick(b));
    // the stair runs the tower's outside without a gap at the corner: up the east face, then along the back
    for(int k=1;k<=T;++k){const int s=k-1;const int u=s<=6?3:3-(s-6),v=s<=6?1-s:-5;dset::S(b,u,v,g+1,g+k,b.dark());}
    for(int du=-1;du<=1;++du)for(int dv=-3;dv<=-1;++dv)if(du||dv!=-2)dset::P(b,du,dv,g+T+1,b.dark());
    b.part(0,-2,0,45,0,g+T+1);
    for(int u=-1;u<=1;++u)for(int h=g+1;h<=g+3;++h){b.put(u,-1,h,{},Air);b.put(u,-2,h,{},Air);b.door(u,0,h,wood());}
    b.chest(0,-2,2,Locked);
}
inline void kennels(Build &b)
{
    const int g=b.middle(6);dset::settle(b,7,g,4);
    for(int k=-1;k<=1;++k){const int u=k*4;
        for(int dv=-5;dv<=-1;++dv){dset::S(b,u-2,dv,g+1,g+3,ice());}
        for(int du=-2;du<=2;du+=2)dset::S(b,u+du,-1,g+1,g+3,ice());
        dset::box(b,u-2,-5,u+2,-5,g+1,g+3,brick(b));
        dset::heap(b,u,-3,g,1.f,snow(),k);}
    dset::S(b,6,-5,g+1,g+3,ice());
    b.guard(0,2,0);
    b.chest(-5,2,0);
}
// ------------------------------------------------------------------------------------------------------- small
const wchar_t *const sentryTexts[]={L"Read the sentry's orders",L"Hold the gate until relieved."};
inline void sentry(Build &b)
{
    const int g=b.middle(3);dset::settle(b,3,g,3);
    dset::figure(b,0,-1,g,7,rgb(60,76,104),Built,{},false);
    for(int h=g+1;h<=g+7;++h){dset::P(b,1,-2,h,ice());if(h<g+5)dset::P(b,-1,-2,h,ice());}
    dset::S(b,2,-1,g+1,g+7,rgb(110,112,120));
    dset::brazier(b,-3,0,g,b.dark(),rgb(60,60,66),1);
    b.read(0,2,45,0);
}
inline void swan(Build &b)
{
    const int g=b.middle(3);dset::settle(b,3,g,3);
    dset::plinth(b,0,0,g,1,1,1,brick(b));
    b.blob(0.f,0.f,float(g+3),1.4f,2.f,1.f,[&](int U,int V,int H,Rgb &c,unsigned char &t){c=ice();t=Built;return true;});
    dset::curve(b,0.f,1.5f,float(g+3),0.f,3.f,float(g+5),0.f,1.f,float(g+7),.6f,.5f,[&](float,int U,int V,int H,Rgb &c,unsigned char &t){c=snow();t=Built;return true;});
    dset::P(b,0,2,g+7,rgb(220,150,60));
}
inline void hearth(Build &b)
{
    const int g=b.middle(3);dset::settle(b,3,g,3);
    dset::ring(b,0,-1,1.f,2.f,g+1,g+1,brick(b),[](float){return false;});
    dset::P(b,0,-1,g+1,rgb(255,140,60),Glow);
    dset::box(b,-1,2,1,2,g+1,g+1,wood(),Wood);
    b.scenery(0,1,18);
}
inline void sled(Build &b)
{
    const int g=b.middle(4);dset::settle(b,4,g,3);
    for(int u=-3;u<=3;++u){dset::P(b,u,-2,g+1,wood(),Wood);dset::P(b,u,0,g+1,wood(),Wood);}
    dset::P(b,4,-2,g+2,wood());dset::P(b,4,0,g+2,wood());
    for(int u=-2;u<=2;u+=2)dset::box(b,u,-2,u,0,g+2,g+3,rgb(130,104,70),Wood);
    for(int u=-3;u<=3;++u)dset::P(b,u,-1,g+4,ice());
    b.chest(-1,2,0);
}
inline void icicleRing(Build &b)
{
    const int g=b.middle(3);dset::settle(b,3,g,3);
    for(int q=0;q<10;++q){const float a=float(q)*.628f;icicle(b,int(std::lround(std::cos(a)*2.6f)),int(std::lround(std::sin(a)*2.6f)),3+int(b.hash(q)%4u));}
    const int r=b.roof(0,0);if(r>-999)for(int k=1;k<=3;++k)b.put(0,0,r-k,k==3?light(b):ice(),k==3?Glow:Built);
    (void)g;
}
inline void crevasseNiche(Build &b)
{
    const int g=b.middle(3);dset::settle(b,3,g,3);
    for(int v=-6;v<=-2;++v)for(int u=0;u<=1;++u)b.dig(u,v,g,g+8);
    for(int v=-6;v<=-2;++v)for(int h=g+2;h<=g+7;++h)if((v+h)%2)b.put(-1,v,h,ice());
    b.chest(0,-5,0);
}
inline void tornBanner(Build &b)
{
    const int g=b.middle(3);dset::settle(b,3,g,3);
    int wv=-999;for(int v=-1;v>=-8;--v)if(!b.open(0,v)){wv=v;break;}
    if(wv==-999)wv=-4;
    for(int u=-1;u<=1;++u)for(int h=g+3;h<=g+8;++h){if(h<g+5 && ((u+h)&1))continue;b.put(u,wv+1,h,(u==0 && h>=g+6)?snow():banner());}
    for(int u=-2;u<=2;++u)b.put(u,wv+1,g+9,wood());
}
inline void snowman(Build &b)
{
    const int g=b.middle(3);dset::settle(b,3,g,3);
    b.blob(0.f,0.f,float(g+2),1.8f,1.8f,1.6f,[&](int,int,int,Rgb &c,unsigned char &t){c=snow();t=Built;return true;});
    b.blob(0.f,0.f,float(g+5),1.2f,1.2f,1.2f,[&](int,int,int,Rgb &c,unsigned char &t){c=snow();t=Built;return true;});
    for(int du=-1;du<=1;++du)for(int dv=-1;dv<=1;++dv)dset::P(b,du,dv,g+7,rgb(110,112,120));
    dset::P(b,0,1,g+5,rgb(220,130,50));
    dset::P(b,2,0,g+4,wood());dset::P(b,3,0,g+5,wood());dset::P(b,-2,0,g+4,wood());
}
}   // namespace d_glacial
constexpr Def d_glacialSet[]={
    {"glacial.courtyard",L"The Frozen Courtyard","The citadel fell long ago, and its garrison still holds the courtyard.",Large,FitRegion,32,12,10,0,&d_glacial::courtyard,{},nullptr},
    {"glacial.kings",L"The Hall of Frozen Kings","Six kings stand sealed in ice, and a yeti sits where they sat.",Large,FitRegion,32,15,10,1,&d_glacial::frozenKings,{},nullptr},
    {"glacial.heart",L"The Glacier Heart","The heart of the glacier is a prism of ice clear enough to see the light inside.",Large,FitRegion,32,22,10,0,&d_glacial::glacierHeart,{},nullptr},
    {"glacial.bastion",L"The Bastion Gate","An icicle-barred gate, held by a wall that walks.",Large,FitRegion,32,15,8,1,&d_glacial::bastionGate,{},nullptr},
    {"glacial.aurora",L"The Aurora Lake","A frozen lake under bands of green and violet light, an ice-fisher's hut in the middle.",Large,FitRegion,32,12,10,0,&d_glacial::auroraLake,{},nullptr},
    {"glacial.armoury",L"The Garrison Armoury","The spears froze in their racks before anyone could take them.",Medium,FitWall,7,8,10,0,&d_glacial::armoury,{},nullptr},
    {"glacial.ward",L"The Frost Ward","A strongroom is sealed by ice that three frost runes hold shut.",Medium,FitFloor,8,8,9,0,&d_glacial::runeWard,
     {PuzzleTimed,3,nullptr,12,L"The first rune fades before the last wakes.",L"The ice wall cracks from top to bottom and slumps away."},d_glacial::wardTexts},
    {"glacial.mage",L"The Ice Mage's Room","A ring of frost runes round a lens of clear ice.",Medium,FitFloor,7,7,9,0,&d_glacial::mageRoom,{},nullptr},
    {"glacial.yeti",L"The Yeti Den","A den lined with furs and gnawed bones.",Medium,FitNook,5,8,9,0,&d_glacial::yetiDen,{},nullptr},
    {"glacial.falls",L"The Frozen Falls","A waterfall froze mid-fall, and there is a room behind it.",Medium,FitWall,7,10,9,0,&d_glacial::frozenFalls,{},nullptr},
    {"glacial.beacon",L"The Signal Beacon","An unlit beacon crowns a tower the old garrison used to call for help.",Medium,FitFloor,7,13,9,0,&d_glacial::beacon,
     {PuzzleAll,1,nullptr,0,nullptr,L"The beacon roars up, and down below a bar slides back."},d_glacial::beaconTexts},
    {"glacial.kennels",L"The Kennels","Frost hound pens of ice bars along a run.",Medium,FitFloor,7,6,9,0,&d_glacial::kennels,{},nullptr},
    {"glacial.sentry",L"The Snowed-In Sentry","A sentry froze at his post beside a dead brazier.",Small,FitFloor,4,9,10,0,&d_glacial::sentry,{},d_glacial::sentryTexts},
    {"glacial.swan",L"The Ice Swan","Somebody carved a swan of ice and left it here.",Small,FitFloor,3,9,9,0,&d_glacial::swan,{},nullptr},
    {"glacial.hearth",L"The Last Hearth","A hearth that is still, somehow, warm.",Small,FitFloor,3,5,9,0,&d_glacial::hearth,{},nullptr},
    {"glacial.sled",L"The Frozen Sled","A supply sled is frozen to the floor with its crates still on it.",Small,FitFloor,4,5,9,0,&d_glacial::sled,{},nullptr},
    {"glacial.icicles",L"The Icicle Chandelier","Icicles hang in a ring round a frost-lit drop.",Small,FitFloor,3,10,8,0,&d_glacial::icicleRing,{},nullptr},
    {"glacial.niche",L"The Crevasse Niche","A narrow crack in the ice opens on a niche.",Small,FitWall,3,9,8,0,&d_glacial::crevasseNiche,{},nullptr},
    {"glacial.banner",L"The Torn Banner","A garrison banner hangs frozen and torn on the wall.",Small,FitWall,3,11,8,0,&d_glacial::tornBanner,{},nullptr},
    {"glacial.snowman",L"The Snowman Sentry","Somebody in the garrison built a snowman and gave it a helmet.",Small,FitFloor,3,9,8,0,&d_glacial::snowman,{},nullptr},
};
