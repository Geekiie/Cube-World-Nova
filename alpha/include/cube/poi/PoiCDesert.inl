// 2.2.224 points of interest, CONTENT C: Glass Desert Hollow (look 53). A sunlit desert basin under a skylight:
// dunes, glass spires. Sand and sandstone, sun-gold light, sand-fused glass in pale green-blue; bright.
namespace desert {
using namespace ckit;
inline Rgb glass(){return rgb(178,222,214);}
inline Rgb glassDeep(){return rgb(120,186,182);}
inline Rgb sandstone(const Build &b){return mix(b.accent(),rgb(214,176,118),6);}
inline Rgb cloth(int k){static const unsigned char c[4][3]={{168,58,46},{52,74,140},{196,150,60},{120,52,96}};return rgb(c[k&3]);}
// a low dune ridge: raise the ground along a curve (never more than one a block)
inline void dune(const Build &b,int u0,int v0,int len,int height,float bend,int salt){
    for(int s=-len;s<=len;++s){
        const float t=float(s)/float(len);
        const int cu=u0+s,cv=v0+int(std::lround(std::sin(t*2.2f+float(salt))*bend));
        const int top=int(std::lround(float(height)*(1.f-t*t)));
        for(int d=-top-1;d<=top+1;++d){
            Cell *c=b.cell(cu,cv+d);if(!c || !(c->flags&Open) || (c->flags&Wet))continue;
            const int want=b.g0+std::max(0,top-std::abs(d));
            if(want>c->ground)b.level(cu,cv+d,std::min(want,int(c->ground)+top));
        }
    }
}
// a glass spire: a clear blade with a glowing tip, leaning a little
inline void glassSpire(const Build &b,int u,int v,int height,float rad,int salt){
    const float a=float(b.hash(u,v,salt)%628u)*.01f,l=.06f+.06f*b.frac(u,v,salt);
    spire(b,u,v,gnd(b,u,v)+1,std::min(height,lowRoof(b,2,u,v)-gnd(b,u,v)-3),rad,glass(),b.shine(),Built,Glow,std::cos(a)*l,std::sin(a)*l);
}
// a jackal statue on a plinth, facing +v
inline void jackal(const Build &b,int u,int v,Rgb stone,Rgb eye,int face=1){
    const int g=gnd(b,u,v);
    box(b,u-1,v-1,u+1,v+1,g+1,g+2,stone,Built,3);
    box(b,u-1,v-1,u+1,v,g+3,g+5,shade(stone,-10),Built,3);   // seated body
    box(b,u,v-1,u,v+face,g+6,g+7,shade(stone,-10),Built,2);  // head and snout
    b.put(u,v+face+1,g+6,shade(stone,-18));
    b.put(u-1,v-1,g+8,shade(stone,-10));b.put(u+1,v-1,g+8,shade(stone,-10));  // ears
    b.glow(u,v+face,g+7,eye);
}
// ---------------------------------------------------------------- L1 The Skylight Basin
inline void skylight(Build &b){
    recenter(b,10,b.r/2,4,10);
    const int g=b.middle(10);
    b.flatten(9,g,6);
    const int R=std::min(b.r-6,26);
    // dunes swept round the basin's rim
    for(int k=0;k<5;++k){const float a=float(k)*1.2566f+.3f;dune(b,int(std::cos(a)*float(R)*.75f),int(std::sin(a)*float(R)*.75f),7,3,2.f,k);}
    // the ring of glass spires catching the light, the tallest at the back
    for(int k=0;k<9;++k){
        const float a=float(k)*.698f;
        const int u=int(std::lround(std::cos(a)*7.5f)),v=int(std::lround(std::sin(a)*7.5f));
        glassSpire(b,u,v,10+int((1.f-std::sin(a))*7.f),1.6f,k);
    }
    // the sun disc of gold set in the sand at the middle, and the bright fall of light over it
    for(int v=-3;v<=3;++v)for(int u=-3;u<=3;++u)if(u*u+v*v<=10)b.put(u,v,g,(u*u+v*v)<=2?b.shine():rgb(214,176,84),(u*u+v*v)<=2?Glow:Built);
    // the skylight itself: a ring of light set in the roof over the disc
    for(int v=-4;v<=4;++v)for(int u=-4;u<=4;++u){const float d=std::sqrt(float(u*u+v*v));if(d<2.4f || d>3.4f)continue;
        const int r=b.roof(u,v);if(r>-999 && r>g+14)b.glow(u,v,r-1,shade(b.shine(),-10));}
    b.chest(0,-4,1);
}
// ---------------------------------------------------------------- L2 The Djinn's Pavilion
const wchar_t *const pavilionTexts[]={L"Read the silk banner",L"Three wishes were granted here, and the djinn kept the price of each."};
inline void pavilion(Build &b){
    recenter(b,11,b.r/2,4,11);
    const int g=b.middle(10);b.flatten(11,g,6);
    const Rgb st=sandstone(b);
    // the dais: two courses, steps on the front
    footing(b,-7,-7,7,7,g+1,st);footing(b,-6,-6,6,6,g+2,shade(st,8));
    for(int u=-2;u<=2;++u){b.put(u,8,g+1,shade(st,-6));}
    // carpets on the dais
    for(int v=-4;v<=4;++v)for(int u=-3;u<=3;++u)b.put(u,v,g+2,(std::abs(u)==3 || std::abs(v)==4)?cloth(2):((u+v)&1?cloth(0):shade(cloth(0),-14)));
    // four slender columns and the dome on them
    const int top=std::min(g+14,lowRoof(b,8)-8);
    for(int su:{-1,1})for(int sv:{-1,1}){b.pillar(5*su,5*sv,g+3,top,.8f,st);b.put(5*su,5*sv,top+1,rgb(214,176,84));}
    box(b,-6,-6,6,6,top+1,top+1,st,Built,3);
    b.blob(0.f,0.f,float(top+1),6.f,6.f,6.f,[&](int u,int v,int h,Rgb &c,unsigned char &){
        if(h<=top+1)return false;const float d=std::sqrt(float(u*u+v*v)+float((h-top-1)*(h-top-1)));if(d<4.8f)return false;
        c=(h-top)%3==0?rgb(214,176,84):b.vary(shade(st,12),u,v,h,3);return true;});
    b.put(0,0,top+7,b.shine(),Glow);
    // hanging lamps under the dome, a banner, the hoard on cushions
    for(int su:{-1,1})lantern(b,3*su,0,top-3,top,rgb(214,176,84),b.shine());
    b.read(-4,4,46,0,g+3);
    b.chest(0,-3,2,0,g+3);
    b.guard(0,10,1);
}
// ---------------------------------------------------------------- L3 The Behemoth's Glass Field
inline void glassField(Build &b){
    recenter(b,12,b.r/2,4,12);
    const int g=b.middle(12);b.flatten(14,g,8);
    const int R=std::min(b.r-6,24);
    // craters ploughed through the sand, their rims fused to dark glass
    for(int k=0;k<6;++k){
        const float a=float(k)*1.047f+b.frac(k,1)*.6f;const float d=float(R)*(.35f+.45f*b.frac(k,2));
        const int cu=int(std::cos(a)*d),cv=int(std::sin(a)*d),cr=3+int(b.hash(k,3)%3u);
        for(int v=-cr-1;v<=cr+1;++v)for(int u=-cr-1;u<=cr+1;++u){
            const float dd=std::sqrt(float(u*u+v*v));
            if(dd<=float(cr)-.5f){Cell *c=b.cell(cu+u,cv+v);if(c && (c->flags&Open))b.level(cu+u,cv+v,int(c->ground)-1-int(dd<float(cr)/2.f));}
            else if(dd<=float(cr)+1.f){const int G=b.ground(cu+u,cv+v);if(G>-999){b.put(cu+u,cv+v,G,glassDeep());if((u+v)&1)b.put(cu+u,cv+v,G+1,glass());}}
        }
    }
    // shards of glass standing in the plain
    for(int k=0;k<14;++k){const float a=b.frac(k,7)*6.283f,d=float(R)*b.frac(k,8);
        const int u=int(std::cos(a)*d),v=int(std::sin(a)*d);if(u*u+v*v<64)continue;
        spire(b,u,v,gnd(b,u,v)+1,2+int(b.hash(k,9)%4u),.8f,glass(),glassDeep(),Built,Built,.2f*std::cos(a),.2f*std::sin(a));}
    // the half-buried glass dome at the back, open at the front, the hoard inside
    const int dv=-R/2;
    b.blob(0.f,float(dv),float(g),6.f,6.f,6.f,[&](int u,int v,int h,Rgb &c,unsigned char &){
        if(h<=g)return false;const float d=std::sqrt(float(u*u+(v-dv)*(v-dv)+(h-g)*(h-g)));if(d<5.f)return false;
        if(v>dv+3 && std::abs(u)<=1 && h<=g+3)return false;
        c=((u+h)%4==0)?glassDeep():glass();return true;});
    b.chest(0,dv,2);
    b.guard(0,4,2);
}
// ---------------------------------------------------------------- L4 The Buried Temple (puzzle)
const wchar_t *const templeTexts[]={L"Touch the rising-sun stone",L"Touch the high-sun stone",L"Touch the setting-sun stone",L"Touch the moon stone",
    L"Read the lintel",L"The sun is born, stands high, lies down to sleep, and the moon keeps the door."};
inline void temple(Build &b){
    recenter(b,12,b.r/2,4,12);
    const int g=b.middle(10);b.flatten(12,g,8);
    const Rgb st=sandstone(b);
    // the temple's front rises out of a dune: the sand banked up behind and round it
    for(int v=-16;v<=-6;++v)for(int u=-14;u<=14;++u){Cell *c=b.cell(u,v);if(c && (c->flags&Open) && !(c->flags&Wet))b.level(u,v,g+std::min(6,(-6-v)/2+(14-std::abs(u))/5));}
    // the portico: a stepped plinth, four columns, a heavy lintel and a pediment, the door between
    footing(b,-8,-9,8,-6,g+1,st);
    for(int u:{-6,-3,3,6})b.pillar(u,-7,g+2,g+9,1.f,st);
    box(b,-8,-9,8,-5,g+10,g+11,shade(st,-6));
    for(int k=0;k<4;++k)box(b,-7+k*2,-9,7-k*2,-6,g+12+k,g+12+k,shade(st,4));
    b.glow(0,-5,g+11,b.shine());    // the carved sun on the lintel
    for(int v=-14;v<=-8;++v)for(int u=-2;u<=2;++u)b.dig(u,v,g+1,g+7);
    for(int u=-2;u<=2;++u)for(int h=g+2;h<=g+7;++h)b.door(u,-8,h,(h+u)%2?shade(st,-14):st);
    b.chest(0,-12,2,Locked,g+2);
    b.glow(-2,-13,g+5,b.shine());b.glow(2,-13,g+5,b.shine());
    // four sun stones on plinths before it, in no order: dusk, dawn, moon, noon
    static const int slot[4]={2,0,3,1};
    for(int k=0;k<4;++k){
        const int u=-9+k*6,v=2;
        box(b,u,v,u,v,gnd(b,u,v)+1,gnd(b,u,v)+1,st);
        b.part(u,v+1,slot[k],45,slot[k]);
    }
    b.read(0,-4,45,4);
}
// ---------------------------------------------------------------- L5 The Oasis of Glass Palms
const wchar_t *const oasisTexts[]={L"Read the nomad's slate",L"Drink, rest, and leave the water cleaner than you found it."};
inline void oasis(Build &b){
    recenter(b,14,b.r/2,4,14);
    const int g=b.middle(10);b.flatten(14,g,8);
    // the spring pool, its edge reeds green
    for(int v=-7;v<=7;++v)for(int u=-9;u<=9;++u){const float d=float(u*u)/81.f+float(v*v)/49.f;
        if(d<=1.f)b.pool(u,v,g,d<.4f?3:2);else if(d<=1.35f)b.put(u,v,g,b.vary(rgb(96,140,72),u,v,g,8));}
    // glass palms round it: a curved sandy trunk, glass fronds drooping from the crown
    for(int k=0;k<7;++k){
        const float a=float(k)*.898f+.4f;const int u=int(std::lround(std::cos(a)*12.f)),v=int(std::lround(std::sin(a)*10.5f));
        const int G=gnd(b,u,v),H=std::min(9+int(b.hash(k,1)%5u),lowRoof(b,3,u,v)-G-4);
        const float lu=-std::cos(a)*.18f,lv=-std::sin(a)*.18f;
        for(int h=1;h<=H;++h){const int U=u+int(std::lround(lu*float(h)*float(h)/float(H))),V=v+int(std::lround(lv*float(h)*float(h)/float(H)));
            b.put(U,V,G+h,(h%2)?rgb(150,120,80):rgb(132,104,70),Wood);}
        const int cu=u+int(std::lround(lu*float(H))),cvv=v+int(std::lround(lv*float(H)));
        for(int f=0;f<6;++f){const float fa=float(f)*1.047f+a;
            rod(b,float(cu),float(cvv),float(G+H),float(cu)+std::cos(fa)*4.f,float(cvv)+std::sin(fa)*4.f,float(G+H-2),.3f,f%2?glass():glassDeep(),Built,0);}
        b.glow(cu,cvv,G+H+1,b.shine());
    }
    // two nomad tents at the back
    for(int su:{-1,1}){const int tu=su*8,tv=-12;
        for(int h=0;h<=4;++h)for(int s=-4+h;s<=4-h;++s){b.put(tu+s,tv-2,gnd(b,tu+s,tv-2)+1+h,cloth(su>0?0:1),Built);b.put(tu+s,tv+2,gnd(b,tu+s,tv+2)+1+h,cloth(su>0?0:1),Built);}
        for(int v=-2;v<=2;++v)b.put(tu,tv+v,gnd(b,tu,tv)+5,shade(cloth(2),-10));}
    b.read(0,9,45,0);
    b.chest(8,-9,0);
}
// ---------------------------------------------------------------- M1 The Anubis Gate
const wchar_t *const anubisTexts[]={L"Touch the left jackal's eye",L"Touch the right jackal's eye"};
inline void anubisGate(Build &b){
    const int g=b.middle(3);b.flatten(4,g,3);const Rgb st=sandstone(b);
    // a sandstone gate set in the rock face, a vault dug behind it, a jackal on each side
    const int back=wallRoom(b,2,6,g,6);
    const int w=std::max(b.wall,-(b.r+4));
    for(int u=-4;u<=4;++u)for(int h=g+1;h<=g+7;++h){if(std::abs(u)<=1 && h<=g+5)continue;b.put(u,w+1,h,b.vary(st,u,w+1,h,4));}
    for(int u=-1;u<=1;++u)for(int h=g+1;h<=g+5;++h)b.door(u,w+1,h,shade(st,-16));
    b.glow(0,w+2,g+7,b.shine());
    jackal(b,-3,w+3,st,b.shine());jackal(b,3,w+3,st,b.shine());
    b.part(-3,w+5,0,45,0);b.part(3,w+5,1,45,1);
    b.chest(0,back+1,1,Locked);
    b.guard(0,2,1);
}
// ---------------------------------------------------------------- M2 Caravan Wreck
inline void caravan(Build &b){
    const int g=b.middle(8);b.flatten(8,g,4);
    const Rgb wood=rgb(140,104,66);
    // the wagon on its side, half under a dune
    for(int u=-4;u<=4;++u)for(int h=g+1;h<=g+4;++h){b.put(u,-1,h,b.vary(wood,u,-1,h,6),Wood);if(h==g+1)b.put(u,0,h,wood,Wood);}
    for(int h=g+1;h<=g+4;++h){b.put(-4,0,h,wood,Wood);b.put(4,0,h,wood,Wood);}
    for(int a=0;a<12;++a){const float t=float(a)*.5236f;for(int su:{-3,3})b.put(su+int(std::lround(std::cos(t)*1.6f)),1,g+3+int(std::lround(std::sin(t)*1.6f)),rgb(96,72,50),Wood);}
    dune(b,-2,-5,8,3,1.f,2);
    // spilled crates, torn awning cloth, a camel's bones
    for(int k=0;k<4;++k){const int u=-5+k*3,v=3+int(b.hash(k,2)%3u);box(b,u,v,u,v,gnd(b,u,v)+1,gnd(b,u,v)+1+(k&1),rgb(156,118,74),Wood,5);}
    for(int u=-3;u<=1;++u)b.put(u,5,gnd(b,u,5)+1,cloth(0));
    skeleton(b,6,4,1,rgb(226,214,190));skeleton(b,7,6,1,rgb(226,214,190));
    b.chest(-1,2,1);
}
// ---------------------------------------------------------------- M3 The Mirage Pool
const wchar_t *const mirageTexts[]={L"Read the scratched warning",L"It is sand. It was always sand. Do not follow the lady to the water."};
inline void mirage(Build &b){
    const int g=b.middle(8);b.flatten(9,g,4);
    // a shimmering pool that is only light on sand, a lip of glass round it
    for(int v=-6;v<=6;++v)for(int u=-7;u<=7;++u){const float d=float(u*u)/49.f+float(v*v)/36.f;
        if(d<=1.f)b.put(u,v,g,(b.hash(u,v,3)%5u)==0?rgb(190,240,250):rgb(120,196,220),Glow);
        else if(d<=1.3f)b.put(u,v,g,glass());}
    for(int k=0;k<3;++k)glassSpire(b,-6+k*6,-8,4+int(k%2)*3,.8f,k+5);
    b.read(8,2,45,0);
    b.chest(0,-9,1);
    b.guard(0,0,0);
}
// ---------------------------------------------------------------- M4 The Glass Bloom Garden
inline void blooms(Build &b){
    const int g=b.middle(7);b.flatten(7,g,4);
    static const unsigned char tint[5][3]={{240,190,210},{190,220,250},{250,236,170},{200,250,210},{230,200,250}};
    for(int k=0;k<26;++k){
        const float a=b.frac(k,1)*6.283f,d=2.5f+b.frac(k,2)*4.5f;
        const int u=int(std::lround(std::cos(a)*d)),v=int(std::lround(std::sin(a)*d));
        const int G=gnd(b,u,v),h=1+int(b.hash(k,3)%3u);
        for(int z=1;z<h;++z)b.put(u,v,G+z,rgb(150,200,180));
        b.put(u,v,G+h,rgb(tint[k%5]),(k%3)?Built:Glow);
    }
    // the sun stone at the middle
    box(b,0,0,0,0,g+1,g+1,sandstone(b));b.glow(0,0,g+2,b.shine());
}
// ---------------------------------------------------------------- M5 Sand Archer Watch
inline void watchtower(Build &b){
    const int g=b.middle(6);b.flatten(7,g,4);
    const Rgb st=sandstone(b);
    const int H=std::min(9,lowRoof(b,4)-g-5);
    // a square tower, steps climbing its outside one a block, a crenellated top
    footing(b,-2,-2,2,2,g+H,st);
    int u=-3,v=3,h=g+1;
    static const signed char dirs[4][2]={{1,0},{0,-1},{-1,0},{0,1}};
    for(int d=0;h<=g+H;){footing(b,u,v,u,v,h,shade(st,-6));++h;
        const int nu=u+dirs[d][0],nv=v+dirs[d][1];if(std::abs(nu)>3 || std::abs(nv)>3){d=(d+1)&3;}u+=dirs[d][0];v+=dirs[d][1];}
    for(int s=-2;s<=2;s+=2){b.put(s,-2,g+H+1,st);b.put(s,2,g+H+1,st);b.put(-2,s,g+H+1,st);b.put(2,s,g+H+1,st);}
    b.put(0,0,g+H+1,cloth(0));b.put(0,0,g+H+2,cloth(0));
    b.chest(0,0,1,0,g+H+1);
    b.guard(5,4,0);
}
// ---------------------------------------------------------------- M6 The Sunken Obelisks
const wchar_t *const obeliskTexts[]={L"Pull the loose capstone",L"Read the glyphs",L"Four obelisks name the four winds. The fifth names nothing, and its cap is loose."};
inline void obelisks(Build &b){
    const int g=b.middle(10);b.flatten(10,g,5);
    const Rgb st=sandstone(b);
    for(int k=0;k<5;++k){
        const int u=-10+k*5,lean=(k%2)?1:-1,H=7+int(b.hash(k,2)%4u);
        dune(b,u,1,3,2,.5f,k);
        for(int h=-1;h<=H;++h){const int sh=lean*h/6;const int w=h>H-2?0:1;
            for(int a=-w;a<=w;++a)for(int c=-w;c<=w;++c)b.put(u+a+sh,c,gnd(b,u,0)+h,b.vary(st,u+a,c,h,4));}
        b.glow(u+lean*H/6,1,gnd(b,u,0)+H-2,k==4?rgb(120,110,90):b.shine());
    }
    // the fifth stands hollow: its foot opens when the cap is pulled
    const int u5=10;
    for(int h=gnd(b,u5,0)+1;h<=gnd(b,u5,0)+2;++h)b.door(u5,1,h,shade(st,-12));
    b.part(u5,2,0,9,0);
    b.chest(u5,0,1,Locked);
    b.read(0,3,45,1);
}
// ---------------------------------------------------------------- M7 The Scorpion Pit
inline void scorpionPit(Build &b){
    const int g=b.middle(8);
    // a sand funnel, a ring a step down toward its eye, bones at the bottom
    for(int v=-8;v<=8;++v)for(int u=-8;u<=8;++u){const float d=std::sqrt(float(u*u+v*v));if(d>8.f)continue;
        b.level(u,v,g-int((8.f-d)*.75f));}
    skeleton(b,1,0,2,rgb(226,214,190));
    for(int k=0;k<5;++k){const float a=float(k)*1.25f;const int u=int(std::cos(a)*6.f),v=int(std::sin(a)*6.f);b.put(u,v,gnd(b,u,v)+1,rgb(150,40,30));}
    b.chest(-1,-1,1);
    b.guard(0,0,0);
}
// ---------------------------------------------------------------- small finds
inline void glassTree(Build &b){
    const int g=b.middle(3);b.flatten(3,g,2);
    const int H=std::min(9,lowRoof(b,3)-g-3);
    for(int h=1;h<=H;++h)b.put(0,0,g+h,h<H/2?glassDeep():glass());
    for(int k=0;k<5;++k){const float a=float(k)*1.2566f+.4f;const int h0=g+H/2+int(k%3);
        rod(b,0.f,0.f,float(h0),std::cos(a)*3.f,std::sin(a)*3.f,float(h0+3),.3f,glass(),Built,0);
        b.glow(int(std::lround(std::cos(a)*3.f)),int(std::lround(std::sin(a)*3.f)),h0+4,b.shine());}
}
inline void cairn(Build &b){
    const int g=b.middle(2);b.flatten(2,g,2);
    const Rgb st=sandstone(b);
    box(b,-1,-1,1,1,g+1,g+1,st,Built,8);box(b,-1,-1,0,0,g+2,g+2,shade(st,6),Built,8);b.put(0,0,g+3,st);
    for(int h=g+4;h<=g+7;++h)b.put(0,0,h,rgb(120,96,70),Wood);
    b.put(1,0,g+7,cloth(1));b.put(2,0,g+7,cloth(1));b.put(1,0,g+6,cloth(1));
}
const wchar_t *const jarTexts[]={L"Read the note under the jar",L"For whoever comes after. It's not much, but it's cool."};
inline void waterJar(Build &b){
    const int g=b.middle(2);b.flatten(2,g,2);
    box(b,-1,0,1,0,g+1,g+1,sandstone(b));
    b.put(0,0,g+2,rgb(176,96,62));b.put(0,0,g+3,rgb(160,86,56));
    b.read(0,1,58,0);
}
inline void sunstone(Build &b){
    const int g=b.middle(2);b.flatten(2,g,2);
    footing(b,-1,-1,1,1,g+1,sandstone(b));b.put(0,0,g+2,sandstone(b));
    b.glow(0,0,g+3,rgb(255,190,90));b.glow(0,0,g+4,b.shine());
}
inline void bleachedSkull(Build &b){
    const int g=b.middle(4);b.flatten(4,g,3);
    const Rgb bone=rgb(232,222,198);
    b.blob(0.f,0.f,float(g+1),3.f,2.5f,2.4f,[&](int u,int v,int h,Rgb &c,unsigned char &){
        if(h<=g)return false;if(v>=1 && std::abs(u)==1 && h==g+2)return false;c=b.vary(bone,u,v,h,5);return true;});
    for(int su:{-1,1})rod(b,float(2*su),-1.f,float(g+3),float(5*su),-3.f,float(g+5),.5f,shade(bone,-20));
    dune(b,0,-4,5,2,.5f,1);
}
inline void glassArch(Build &b){
    const int g=b.middle(4);b.flatten(5,g,3);
    arch(b,0,0,3,std::min(9,lowRoof(b,4)-g-3),2,2,glass(),0);
    b.glow(0,0,g+1,b.shine());
}
inline void buriedChest(Build &b){
    const int g=b.middle(3);b.flatten(3,g,2);
    for(int v=-2;v<=2;++v)for(int u=-2;u<=2;++u)if(u*u+v*v<=5)b.level(u,v,g+1-(u*u+v*v)/5);
    rod(b,-1.f,-1.f,float(g+2),1.f,1.f,float(g+2),.2f,rgb(120,96,70),Wood,0);
    rod(b,1.f,-1.f,float(g+2),-1.f,1.f,float(g+2),.2f,rgb(120,96,70),Wood,0);
    b.chest(0,2,0);
}
inline void shardRing(Build &b){
    const int g=b.middle(4);b.flatten(4,g,2);
    for(int k=0;k<10;++k){const float a=float(k)*.628f;const int u=int(std::lround(std::cos(a)*3.5f)),v=int(std::lround(std::sin(a)*3.5f));
        spire(b,u,v,gnd(b,u,v)+1,2+int(k%3),.6f,glass(),k%2?b.shine():glass(),Built,k%2?Glow:Built);}
    b.put(0,0,g+1,sandstone(b));
}
constexpr Def set[]={
    {"desert.skylight",L"The Skylight Basin","Light falls through the roof onto a ring of glass spires in the sand.",
     Large,FitRegion,34,24,10,0,&skylight,{},nullptr},
    {"desert.pavilion",L"The Djinn's Pavilion","A pavilion stands in the sand, kept by a keeper made of wind.",
     Large,FitRegion,34,24,10,1,&pavilion,{},pavilionTexts},
    {"desert.glassfield",L"The Behemoth's Glass Field","The sand here has been melted to glass, and the thing that did it still burrows below.",
     Large,FitRegion,34,14,8,2,&glassField,{},nullptr},
    {"desert.temple",L"The Buried Temple","A temple's front rises out of the dune, its door facing the light.",
     Large,FitRegion,34,18,9,0,&temple,{PuzzleOrder,4,"0123",0,L"The stones go dark again. The sun keeps a different order.",L"The moon stone glows, and the temple door grinds down into the sand."},templeTexts},
    {"desert.oasis",L"The Oasis of Glass Palms","A spring under the skylight, ringed by palms whose fronds are glass.",
     Large,FitRegion,34,16,10,0,&oasis,{},oasisTexts},
    {"desert.anubis",L"The Anubis Gate","Two jackal guards keep a sealed gate, and one of them blinks.",
     Medium,FitWall,7,9,9,1,&anubisGate,{PuzzleAll,2,nullptr,0,L"One eye is lit. The other jackal still stares.",L"Both jackals' eyes burn gold, and the gate sinks into the floor."},anubisTexts},
    {"desert.caravan",L"The Lost Caravan","A caravan wagon lies on its side where it came down the wrong dune.",
     Medium,FitFloor,9,8,9,0,&caravan,{},nullptr},
    {"desert.mirage",L"The Mirage Pool","A pool of water shimmers on the sand, until you walk into it.",
     Medium,FitFloor,9,8,8,0,&mirage,{},mirageTexts},
    {"desert.blooms",L"The Glass Bloom Garden","Flowers of glass grow where lightning once met the sand.",
     Medium,FitFloor,8,6,8,0,&blooms,{},nullptr},
    {"desert.watch",L"The Sand Archers' Watch","A raiders' watchtower of sandstone looks out over the dunes.",
     Medium,FitFloor,7,16,8,0,&watchtower,{},nullptr},
    {"desert.obelisks",L"The Sunken Obelisks","A row of obelisks sinks into the sand, the last one hollow.",
     Medium,FitFloor,12,14,8,1,&obelisks,{PuzzleAll,1,nullptr,0,nullptr,L"The capstone tilts, and a slab in the obelisk's foot drops away."},obeliskTexts},
    {"desert.scorpionpit",L"The Scorpion Pit","A sand funnel with something waiting at the bottom.",
     Medium,FitFloor,9,8,7,0,&scorpionPit,{},nullptr},
    {"desert.glasstree",L"The Glass Tree","A tree of clear glass, struck where it stood.",
     Small,FitFloor,4,12,8,0,&glassTree,{},nullptr},
    {"desert.cairn",L"The Nomad Cairn","A nomad cairn with a cloth flag marks the way.",
     Small,FitFloor,3,9,8,0,&cairn,{},nullptr},
    {"desert.waterjar",L"The Water Jar","Someone left water for the next traveller.",
     Small,FitFloor,2,6,8,0,&waterJar,{},jarTexts},
    {"desert.sunstone",L"The Sunstone","A stone on a plinth holds the skylight's heat long after dark.",
     Small,FitFloor,2,7,8,0,&sunstone,{},nullptr},
    {"desert.skull",L"The Bleached Skull","The great horned skull of something that crossed the sand and didn't.",
     Small,FitFloor,5,8,8,0,&bleachedSkull,{},nullptr},
    {"desert.glassarch",L"The Glass Arch","Wind and heat have bent the sand into an arch of glass.",
     Small,FitFloor,5,11,7,0,&glassArch,{},nullptr},
    {"desert.buried",L"The Marked Mound","An X of sticks over a little mound, the old way.",
     Small,FitFloor,3,6,7,0,&buriedChest,{},nullptr},
    {"desert.shardring",L"The Shard Ring","A ring of glass shards round a stone, for watching the light move.",
     Small,FitFloor,5,7,7,0,&shardRing,{},nullptr},
};
}   // namespace desert
