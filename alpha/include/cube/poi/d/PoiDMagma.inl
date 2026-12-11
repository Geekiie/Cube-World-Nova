// 2.2.224 CONTENT D: Heart of Magma (77): the molten heart, a lava sea with basalt islands (notes2222x\poi-d.md 1).
// Basalt and obsidian on ash; the lava is the floor's glowing basalt-orange, never water.
namespace d_magma {
inline Rgb basalt(const Build &b){return b.main();}
inline Rgb obsidian(){return rgb(26,20,32);}
inline Rgb ash(){return rgb(92,82,78);}
inline Rgb lava(){return rgb(255,112,34);}
inline Rgb ember(const Build &b){return b.shine();}
// Lava across a cell: the ground a block down, its top glowing.
inline void lavaAt(const Build &b,int u,int v,int g){if(!b.open(u,v) || b.wet(u,v))return;b.level(u,v,g-1);b.up(u,v,0,b.vary(lava(),u,v,0,10),Glow);}
// A hexagonal basalt column (Alpha's columnar basalt), top at `top`, a glowing seam now and then.
inline void hexColumn(const Build &b,int u,int v,int g,int top,float rad=1.6f)
{
    const int R=int(std::ceil(rad));
    for(int dv=-R;dv<=R;++dv)for(int du=-R;du<=R;++du) {
        const float ax=float(std::abs(du)),ay=float(std::abs(dv));
        if(std::max(ax,ay*.866f+ax*.5f)>rad+.2f)continue;
        for(int h=g+1;h<=top;++h) {
            const bool rim=std::max(ax,ay*.866f+ax*.5f)>rad-.9f;
            Rgb c=(rim && ((du*2+dv+512)%3)==0)?b.dark():b.vary(basalt(b),u+du,v+dv,h,5);
            if(h==top)c=shade(b.second(),-2);
            dset::P(b,u+du,v+dv,h,c);
        }
    }
}
// ------------------------------------------------------------------------------------------------------- large
const wchar_t *const throneTexts[]={L"Read the throne's inscription",L"Whoever sits here rules the fire. Whoever stands here burns."};
inline void throne(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    // The lake: a ring of lava round the island at the back, the near shore left dry.
    const int lu=0,lv=-std::min(10,b.r/4);
    for(int v=-15;v<=15;++v)for(int u=-15;u<=15;++u) {
        const float d=std::sqrt(float(u*u+v*v));
        if(d>13.5f || d<4.5f)continue;
        // three basalt stepping stones in from the front
        const bool stone=(u>=-1 && u<=1) && v>0 && ((v+1)%3)!=0;
        if(stone){dset::S(b,lu+u,lv+v,g,g,b.second());continue;}
        lavaAt(b,lu+u,lv+v,g);
    }
    // The island and its black glass throne.
    for(int v=-4;v<=4;++v)for(int u=-4;u<=4;++u)if(u*u+v*v<=18)dset::S(b,lu+u,lv+v,g+1,g+1,basalt(b));
    const Rgb glass=obsidian();
    dset::box(b,lu-2,lv-3,lu+2,lv-2,g+2,g+2,glass,Built,2);              // the dais
    dset::box(b,lu-1,lv-3,lu+1,lv-3,g+3,g+8,glass,Built,2);              // the back
    dset::S(b,lu-2,lv-2,g+3,g+4,glass);dset::S(b,lu+2,lv-2,g+3,g+4,glass);  // the arms
    dset::P(b,lu,lv-2,g+3,shade(glass,8));                               // the seat
    dset::P(b,lu-1,lv-3,g+9,lava(),Glow);dset::P(b,lu+1,lv-3,g+9,lava(),Glow);dset::P(b,lu,lv-3,g+10,lava(),Glow);
    // The ring of columns behind the lake, rising toward the back.
    for(int q=0;q<11;++q) {
        const float a=3.14159f+float(q)*3.14159f/10.f;   // the back half
        const float R=17.f+b.frac(q,3)*2.f;
        const int u=int(std::lround(std::cos(a)*R)),v=lv+int(std::lround(std::sin(a)*R));
        if(!b.open(u,v))continue;
        const int gg=dset::G(b,u,v);
        hexColumn(b,u,v,gg,gg+dset::tallest(b,u,v,8+int(10.f*std::fabs(std::sin(a)))+int(b.hash(q)%4u)));
    }
    b.guard(lu,lv,1);
    b.chest(lu,lv-1,2,0,g+2);
    b.read(lu+3,lv+2,45,0);
}
inline void organ(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r/2,22));
    // The organ: a row of hexagonal pipes across the back, each a block higher than the last, so they climb like a stair.
    const int back=-std::min(b.r-10,22);
    int top=g;
    for(int i=0;i<16;++i) {
        const int u=-15+i*2,v=back+int(std::lround(std::fabs(float(i)-7.5f)*.6f));
        if(!b.open(u,v) && !b.open(u,v+1))continue;
        const int gg=dset::G(b,u,v);
        top=std::max(gg+1,g+1+i);
        if(top>b.roof(u,v)-4)top=b.roof(u,v)-4;
        hexColumn(b,u,v,gg,top,1.5f);
        // the tall ones behind each step, the organ's pipes proper
        hexColumn(b,u,v-2,gg,std::min(dset::G(b,u,v)+dset::tallest(b,u,v-2,top-gg+6+int(b.hash(i)%5u)),b.roof(u,v)-3),1.5f);
    }
    // Lava pooled at their feet, crossed where the climb begins.
    for(int u=-16;u<=16;++u)for(int dv=2;dv<=3;++dv){const int v=back+int(std::lround(std::fabs(float(u+15)/2.f-7.5f)*.6f))+dv;
        if(u>=-16 && u<=-12)continue;lavaAt(b,u,v,g);}
    b.chest(15,back+5,1,0,top+1);   // on the highest step
}
const wchar_t *const forgeTexts[]={L"Pull the west channel lever",L"Pull the middle channel lever",L"Pull the east channel lever"};
inline void forge(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,24));
    const Rgb wall=b.second(),trim=b.dark();
    // The hall: basalt walls six high, gates front and back so the way runs through.
    dset::walls(b,-14,-14,14,8,g+1,g+6,wall,5,true);
    for(int u=-14;u<=14;u+=7){dset::S(b,u,-14,g+7,g+7,trim);dset::S(b,u,8,g+7,g+7,trim);}
    // The crucible on the left: a stone bowl, cold until the channels run.
    for(int v=-12;v<=-6;++v)for(int u=-12;u<=-6;++u){const float d=std::hypot(float(u+9),float(v+9));
        if(d<=3.6f && d>=2.4f)dset::S(b,u,v,g+1,g+3,trim);else if(d<2.4f)dset::P(b,u,v,g+1,rgb(70,40,32));}
    // Three channels from the levers to the crucible.
    const int lu[3]={-4,2,8};
    for(int k=0;k<3;++k) {
        for(int u=-6;u<=lu[k];++u)b.up(u,-9+k*2-2,0,shade(trim,-4));
        b.part(lu[k],-9+k*2-2+1,k,9,k);
    }
    // The anvil plinth in the middle.
    dset::plinth(b,0,0,g,1,1,1,trim);dset::box(b,-2,0,2,0,g+2,g+2,rgb(64,60,66));
    // The vault on the right: walled and lidded, its door opens when the three run.
    dset::walls(b,7,-13,13,-7,g+1,g+5,wall);
    dset::box(b,7,-13,13,-7,g+6,g+6,trim);
    for(int u=9;u<=11;++u)for(int h=g+1;h<=g+4;++h){b.door(u,-7,h,rgb(150,62,30));}
    b.chest(10,-11,2,Locked);
    // Braziers at the gates.
    dset::brazier(b,-4,7,g,trim,ember(b));dset::brazier(b,4,7,g,trim,ember(b));
    b.guard(0,-4,0);
}
inline void hellmouth(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    // The bowl: sunk three, its sides stepped a block at a time.
    for(int v=-20;v<=20;++v)for(int u=-20;u<=20;++u) {
        const float d=std::hypot(float(u),float(v));
        if(d>20.f || !b.open(u,v) || b.wet(u,v))continue;
        if(d<=12.f)b.level(u,v,g-3);
        else if(d<=13.f)b.level(u,v,g-2);
        else if(d<=14.f)b.level(u,v,g-1);
        // the moat on the rim, crossed by four land bridges
        const float a=std::atan2(float(v),float(u));
        const bool bridge=std::fabs(std::sin(2.f*a))<.16f;
        if(d>15.f && d<=18.f && !bridge)lavaAt(b,u,v,g);
    }
    // A ring of black teeth round the bowl.
    for(int q=0;q<14;++q) {
        const float a=float(q)*.4488f+.2f;
        const int u=int(std::lround(std::cos(a)*19.5f)),v=int(std::lround(std::sin(a)*19.5f));
        if(std::fabs(std::sin(2.f*a))<.2f || !b.open(u,v))continue;
        dset::spike(b,float(u),float(v),dset::G(b,u,v),dset::tallest(b,u,v,6+int(b.hash(q)%6u)),1.8f,obsidian(),Built,-std::cos(a)*2.f,-std::sin(a)*2.f,lava(),true);
    }
    // Cracks of fire across the bowl's floor.
    for(int q=0;q<5;++q) {
        const float a=b.frac(q,9)*6.2832f;
        for(int s=2;s<11;++s){const int u=int(std::lround(std::cos(a+float(s)*.05f)*float(s))),v=int(std::lround(std::sin(a+float(s)*.05f)*float(s)));
            if(b.open(u,v))b.up(u,v,0,lava(),Glow);}
    }
    b.guard(0,-3,2);
    b.chest(0,-9,2);
}
const wchar_t *const seaTexts[]={L"Read the marker stone",L"The sea crusted over in my grandfather's day. Walk on the black, never on the bright."};
inline void coolingSea(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    // Black crust plates parted by bright cracks.
    const int R=std::min(b.r-6,26);
    for(int v=-R;v<=R;++v)for(int u=-R;u<=R;++u) {
        const float d=std::hypot(float(u),float(v));
        if(d>float(R) || !b.open(u,v) || b.wet(u,v))continue;
        // the plates: a coarse cell pattern, cracks on their edges
        const int cu=(u+64)/7,cv=(v+64)/7;
        float best=99.f,next=99.f;
        for(int j=-1;j<=1;++j)for(int i=-1;i<=1;++i) {
            const float px=float((cu+i)*7-64)+b.frac(cu+i,cv+j,4)*6.f,py=float((cv+j)*7-64)+b.frac(cu+i,cv+j,5)*6.f;
            const float dd=std::hypot(float(u)-px,float(v)-py);
            if(dd<best){next=best;best=dd;}else if(dd<next)next=dd;
        }
        const bool crack=next-best<1.1f && d>4.f;
        if(crack)b.up(u,v,0,b.vary(lava(),u,v,0,12),Glow);
        else b.up(u,v,0,b.vary(d<4.f?basalt(b):shade(b.dark(),6),u,v,0,4));
    }
    // The spire in the middle, an ember lamp at its crown.
    const int top=g+dset::tallest(b,0,0,14);
    dset::spike(b,0.f,0.f,g,top-g,2.6f,basalt(b),Built,.3f,-.2f);
    dset::P(b,0,0,top+1,ember(b),Glow);
    b.chest(0,3,1);
    b.read(2,4,45,0);
}
// ------------------------------------------------------------------------------------------------------ medium
inline void mirror(Build &b)
{
    const int g=b.middle(7);dset::settle(b,8,g,4);
    dset::inlay(b,0,0,6.f,obsidian(),Built,-1.f,2);
    dset::inlay(b,0,0,7.f,b.dark(),Built,6.f,3);
    for(int q=0;q<6;++q){const float a=float(q)*1.0472f;const int u=int(std::lround(std::cos(a)*8.f)),v=int(std::lround(std::sin(a)*8.f));
        if(b.open(u,v))dset::brazier(b,u,v,dset::G(b,u,v),b.dark(),ember(b),2);}
}
inline void nest(Build &b)
{
    const int g=b.middle(7);dset::settle(b,8,g,4);
    for(int v=-6;v<=6;++v)for(int u=-6;u<=6;++u){const float d=std::hypot(float(u),float(v));if(d>6.f)continue;
        if(d<4.5f)b.level(u,v,g-1);b.up(u,v,0,b.vary(ash(),u,v,0,8));}
    // A rim of heaped basalt.
    dset::ring(b,0,0,6.f,7.2f,g+1,g+1,b.second(),[](float a){return std::sin(a)>.92f;});
    for(int q=0;q<7;++q) {
        const float a=float(q)*.8976f+b.frac(q)*.4f,d=q==0?0.f:2.6f+b.frac(q,1);
        const float u=std::cos(a)*d,v=std::sin(a)*d;
        b.blob(u,v,float(g)+.6f,1.2f,1.2f,1.6f,[&](int U,int V,int H,Rgb &c,unsigned char &t){
            c=((U*3+V*5+H*7+512)%5==0)?lava():b.vary(b.accent(),U,V,H,8);t=((U*3+V*5+H*7+512)%5==0)?Glow:Built;return true;});
    }
    b.guard(0,-3,0);
    b.chest(4,-4,1);
}
inline void falls(Build &b)
{
    const int g=b.middle(8);dset::settle(b,8,g,4);
    dset::alcove(b,-5,5,-9,-1,g,g+14);   // the face may stand close: open the ledge, the pool and the room behind
    // The lip high on the wall at the back, and the falling sheet.
    const int lip=g+dset::tallest(b,0,-5,13);
    for(int u=-3;u<=3;++u){dset::S(b,u,-7,g+1,lip,basalt(b));dset::S(b,u,-6,lip-1,lip,b.second());}
    for(int u=-2;u<=2;++u)for(int h=g+1;h<=lip-2;++h)dset::P(b,u,-5,h,b.vary(lava(),u,h,0,14),Glow);
    // The plunge pool, and the dry ledge behind the fire (round its ends).
    for(int v=-4;v<=-1;++v)for(int u=-4;u<=4;++u)if(u*u+(v+3)*(v+3)<=14)lavaAt(b,u,v,g);
    for(int u=-6;u<=6;++u)for(int v=-9;v<=-6;++v)if(!(std::abs(u)<=3 && v==-7))b.dig(u,v,g,g+5);
    for(int u=-3;u<=3;++u)b.dig(u,-8,g,g+5);
    b.chest(0,-8,1);
    dset::brazier(b,-6,0,g,b.dark(),ember(b));
}
inline void chimneys(Build &b)
{
    const int g=b.middle(9);dset::settle(b,9,g,4);
    for(int q=0;q<5;++q) {
        const float a=float(q)*1.2566f+.3f,d=q==0?0.f:6.f;
        const int u=int(std::lround(std::cos(a)*d)),v=int(std::lround(std::sin(a)*d));
        const int tall=3+int(b.hash(q)%4u);
        for(int k=1;k<=tall;++k){const float rr=2.4f-float(k)*.3f;
            for(int dv=-2;dv<=2;++dv)for(int du=-2;du<=2;++du){const float dd=std::hypot(float(du),float(dv));
                if(dd>rr+.2f)continue;
                if(dd<.8f && k>=tall-1)dset::P(b,u+du,v+dv,g+k,lava(),Glow);
                else dset::P(b,u+du,v+dv,g+k,b.vary(dd<rr-1.f?b.second():b.dark(),u+du,v+dv,g+k,6));}}
        // scorch round its foot
        dset::inlay(b,u,v,3.6f,shade(ash(),-30),Built,2.4f,6);
    }
    b.chest(0,-8,1);
}
inline void golems(Build &b)
{
    const int g=b.middle(9);dset::settle(b,9,g,4);
    // Three fallen shells sunk in the ash, cracks still lit.
    for(int q=0;q<3;++q) {
        const float a=float(q)*2.0944f+b.frac(q)*.6f;
        const float u0=std::cos(a)*5.5f,v0=std::sin(a)*5.5f;
        b.blob(u0,v0,float(g)+.5f,3.2f,2.2f,2.0f,[&](int U,int V,int H,Rgb &c,unsigned char &t){
            const bool crack=((U*2+V+H*3+512)%7)==0;c=crack?lava():b.vary(obsidian(),U,V,H,6);t=crack?Glow:Built;return true;});
        // the head beside it
        b.blob(u0+std::cos(a)*3.8f,v0+std::sin(a)*3.8f,float(g)+.8f,1.4f,1.4f,1.3f,[&](int U,int V,int H,Rgb &c,unsigned char &t){c=b.vary(obsidian(),U,V,H,5);t=Built;return true;});
        dset::P(b,int(std::lround(u0+std::cos(a)*4.6f)),int(std::lround(v0+std::sin(a)*4.6f)),g+1,lava(),Glow);
    }
    b.guard(0,0,1);
    b.chest(0,-2,1);
}
inline void ashGarden(Build &b)
{
    const int g=b.middle(10);dset::settle(b,10,g,5);
    dset::inlay(b,0,0,10.f,ash(),Built,-1.f,10);
    for(int q=0;q<10;++q) {
        const float a=b.frac(q,1)*6.2832f,d=2.f+b.frac(q,2)*7.f;
        const int u=int(std::lround(std::cos(a)*d)),v=int(std::lround(std::sin(a)*d));
        if(!b.open(u,v))continue;
        const int gg=dset::G(b,u,v),tall=4+int(b.hash(q)%4u);
        dset::S(b,u,v,gg+1,gg+tall,obsidian(),Built,2);
        for(int du=-1;du<=1;++du)for(int dv=-1;dv<=1;++dv)if(std::abs(du)+std::abs(dv)==1)dset::P(b,u+du,v+dv,gg+tall,shade(obsidian(),10));
        dset::P(b,u,v,gg+tall+1,ember(b),Glow);
    }
}
const wchar_t *const altarTexts[]={L"Light the first brazier",L"Light the second brazier",L"Light the third brazier",L"Light the fourth brazier",
                                   L"Read the altar steps",L"Steps are cut round the plinth, each higher than the last, from the smallest flame to the tallest."};
inline void altar(Build &b)
{
    const int g=b.middle(8);dset::settle(b,8,g,4);
    const Rgb sulphur=rgb(214,186,64);
    dset::inlay(b,0,-1,7.5f,sulphur,Built,5.5f,14);
    dset::plinth(b,0,-4,g,2,1,2,b.second());
    dset::box(b,-3,-6,3,-6,g+1,g+4,b.dark());                                    // the altar's back stone
    for(int k=0;k<4;++k)dset::P(b,-3+k*2,-6,g+1+k,ember(b),Glow);              // its glyph steps, rising left to right
    dset::steps(b,-2,2,-2,g,2,-1,b.dark());
    // Four braziers of different heights (2, 1, 4, 3 high from left to right): light them from the shortest up.
    const int tall[4]={2,1,4,3};
    for(int k=0;k<4;++k) {
        const int u=-6+k*4;
        dset::S(b,u,-1,g+1,g+tall[k],b.dark());
        dset::P(b,u-1,-1,g+tall[k]+1,b.second());dset::P(b,u+1,-1,g+tall[k]+1,b.second());
        b.part(u,1,k,45,k);
    }
    b.read(3,4,45,4);
    b.chest(0,-4,2,Locked,g+3);
}
// ------------------------------------------------------------------------------------------------------- small
inline void tubeNook(Build &b)
{
    int mg=b.g0;for(int v=b.r;v<=b.r+4;++v)if(b.open(0,v) && !b.wet(0,v)){mg=b.ground(0,v);break;}
    dset::nook(b,3,4,mg,5,3);
    for(int v=-4;v<=4;++v)for(int u=-3;u<=3;++u)if(b.open(u,v))b.up(u,v,0,b.vary(obsidian(),u,v,0,4));
    for(int q=0;q<4;++q)dset::P(b,-2+int(b.hash(q)%5u),-3+int(b.hash(q,1)%7u),mg+4,ember(b),Glow);
    b.scenery(0,-3,18);
}
const wchar_t *const prospectorTexts[]={L"Read the scorched note",L"Too hot. Too far. The cracks moved while I slept. Turn back, whoever finds this."};
inline void prospector(Build &b)
{
    const int g=b.middle(3);dset::settle(b,4,g,3);
    dset::skeleton(b,-1,-1,g,false,rgb(196,184,160));
    dset::S(b,2,-2,g+1,g+3,rgb(96,72,52),Wood,3);dset::P(b,1,-2,g+3,rgb(90,90,96));dset::P(b,3,-2,g+3,rgb(90,90,96));   // a pick
    dset::inlay(b,0,0,3.f,shade(ash(),-36),Built,-1.f,8);
    b.read(0,2,44,0);
    b.chest(2,1,0);
}
inline void emberCluster(Build &b)
{
    const int g=b.middle(3);dset::settle(b,4,g,3);
    for(int q=0;q<5;++q) {
        const float a=3.14159f+float(q)*.7f-.2f;
        dset::spike(b,std::cos(a)*1.6f,-2.f+std::sin(a)*1.2f,g,3+int(b.hash(q)%4u),1.1f,b.accent(),Built,std::cos(a)*2.5f,std::sin(a)*2.f,ember(b),true);
    }
    b.chest(0,1,0);
}
inline void spear(Build &b)
{
    const int g=b.middle(4);dset::settle(b,4,g,3);
    for(int v=-4;v<=4;++v)for(int u=-4;u<=4;++u)if(u*u+v*v<=15)lavaAt(b,u,v,g);
    dset::ring(b,0,0,3.9f,4.6f,g,g,b.dark(),[](float){return false;});
    dset::spike(b,0.f,0.f,g-1,dset::tallest(b,0,0,12),1.3f,obsidian(),Built,.8f,.4f,ember(b),true);
}
inline void graffiti(Build &b)
{
    const int g=b.middle(3);dset::settle(b,4,g,3);
    // Find the face behind, then scratch it with glowing soot marks.
    for(int u=-4;u<=4;++u) {
        int wv=-999;for(int v=-1;v>=-8;--v)if(!b.open(u,v)){wv=v;break;}
        if(wv==-999)continue;
        for(int h=g+2;h<=g+6;++h){const unsigned k=b.hash(u,h,3);if(k%4u==0)b.put(u,wv,h,(k>>4)%3u?shade(b.dark(),-8):ember(b),(k>>4)%3u?Built:Glow);}
        if(u==0){b.hollow(u,wv,g+1);b.hollow(u,wv,g+2);}
    }
    b.scenery(-2,0,45);
    b.chest(1,-1,0);
}
inline void cinderStone(Build &b)
{
    const int g=b.middle(4);dset::settle(b,5,g,3);
    for(int v=-4;v<=4;++v)for(int u=-4;u<=4;++u)if(u*u+v*v<=14)lavaAt(b,u,v,g);
    b.blob(0.f,0.f,float(g),3.f,2.6f,1.6f,[&](int U,int V,int H,Rgb &c,unsigned char &t){
        if(((U*5+V*3+H*7+512)%6)==0)return false;   // porous
        c=b.vary(rgb(120,104,98),U,V,H,8);t=Built;return true;});
    dset::S(b,0,0,g,g+1,rgb(120,104,98));
    b.chest(0,0,0,0,g+2);
}
inline void shedSkin(Build &b)
{
    const int g=b.middle(4);dset::settle(b,5,g,3);
    dset::curve(b,-4.f,2.f,float(g)+1.f,0.f,-3.f,float(g)+1.5f,4.f,1.f,float(g)+1.f,1.2f,.5f,[&](float t,int U,int V,int H,Rgb &c,unsigned char &ty){
        if(H<=g)return false;
        c=((U+V+H)&1)?b.vary(b.accent(),U,V,H,10):shade(b.accent(),-30);ty=t>.9f?Built:Built;return true;});
    b.chest(1,2,0);
}
inline void spring(Build &b)
{
    const int g=b.middle(4);dset::settle(b,5,g,3);
    for(int v=-2;v<=2;++v)for(int u=-3;u<=3;++u)if(u*u+v*v*2<=10)b.pool(u,v,g,2);
    dset::ring(b,0,0,3.6f,4.4f,g+1,g+1,b.second(),[](float a){return std::sin(a)>.7f;});
    b.scenery(0,4,18);
}
}   // namespace d_magma
constexpr Def d_magmaSet[]={
    {"magma.throne",L"The Caldera Throne","A throne of black glass stands on an island in a lake of fire, and something heavy sits on it.",
     Large,FitRegion,32,16,10,0,&d_magma::throne,{},d_magma::throneTexts},
    {"magma.organ",L"The Basalt Organ","Columns of basalt rise like the pipes of an organ only the fire plays.",
     Large,FitRegion,32,22,9,0,&d_magma::organ,{},nullptr},
    {"magma.forge",L"The First Smith's Forge","Someone forged here with the mountain's own blood; three channels still lead to the crucible.",
     Large,FitRegion,30,12,9,0,&d_magma::forge,{PuzzleAll,3,nullptr,0,L"The channels are dry. All three gates are shut.",L"Fire runs down all three channels and the vault door cracks open."},d_magma::forgeTexts},
    {"magma.hellmouth",L"The Hellmouth","A sunken bowl behind a moat of fire, where the ground breathes heat like a mouth.",
     Large,FitRegion,32,14,8,1,&d_magma::hellmouth,{},nullptr},
    {"magma.sea",L"The Cooling Sea","The lava sea has crusted black, but the cracks between the plates still glow.",
     Large,FitRegion,32,16,10,0,&d_magma::coolingSea,{},d_magma::seaTexts},
    {"magma.mirror",L"The Obsidian Mirror","A pool of glass so black it shows the fire overhead.",Medium,FitFloor,9,8,10,0,&d_magma::mirror,{},nullptr},
    {"magma.nest",L"The Salamander Nest","Warm eggs lie in a bowl of ash, and something is coming back for them.",Medium,FitFloor,8,6,10,0,&d_magma::nest,{},nullptr},
    {"magma.falls",L"The Fire Falls","Lava pours from a lip high on the wall, and there is a dry ledge behind it.",Medium,FitWall,8,10,8,0,&d_magma::falls,{},nullptr},
    {"magma.chimneys",L"The Slag Chimneys","Five squat chimneys breathe fire out of the floor.",Medium,FitFloor,10,9,9,0,&d_magma::chimneys,{},nullptr},
    {"magma.golems",L"The Golem Graves","Obsidian golems sank into the ash where they stood, and one of them did not.",Medium,FitFloor,10,8,9,1,&d_magma::golems,{},nullptr},
    {"magma.ashgarden",L"The Ash Garden","Black glass blooms in the pale ash, each tipped with a coal.",Medium,FitFloor,10,10,9,0,&d_magma::ashGarden,{},nullptr},
    {"magma.altar",L"The Brimstone Altar","Four braziers stand before an altar whose steps rise from the smallest flame to the tallest.",
     Medium,FitFloor,8,9,9,0,&d_magma::altar,{PuzzleOrder,4,"1032",0,L"The flames gutter out. The steps say smallest to tallest.",L"The four flames rise together and the altar's lid slides aside."},d_magma::altarTexts},
    {"magma.tube",L"The Cooled Lava Tube","A tube where lava once ran, cool now and glassy.",Small,FitNook,4,6,9,0,&d_magma::tubeNook,{},nullptr},
    {"magma.prospector",L"The Charred Prospector","A prospector came this far with a pick and a pack, and no farther.",Small,FitFloor,4,6,10,0,&d_magma::prospector,{},d_magma::prospectorTexts},
    {"magma.embers",L"The Ember Crystals","Crystals grow out of the rock here with coals for tips.",Small,FitWall,4,8,10,0,&d_magma::emberCluster,{},nullptr},
    {"magma.spear",L"The Black Glass Spear","One spear of glass stands up out of a pool of fire.",Small,FitFloor,4,13,9,0,&d_magma::spear,{},nullptr},
    {"magma.graffiti",L"The Imp Wall","Imps scratched their faces all over this wall in soot.",Small,FitWall,4,8,8,0,&d_magma::graffiti,{},nullptr},
    {"magma.cinder",L"The Floating Cinder","A lump of pumice floats on the lava with something tied on top.",Small,FitFloor,5,6,8,0,&d_magma::cinderStone,{},nullptr},
    {"magma.skin",L"The Shed Skin","A salamander left its skin here, longer than a cart.",Small,FitFloor,5,6,8,0,&d_magma::shedSkin,{},nullptr},
    {"magma.spring",L"The Warm Spring","A spring of clear water steams in the basalt, a good place to rest.",Small,FitFloor,5,6,9,0,&d_magma::spring,{},nullptr},
};
