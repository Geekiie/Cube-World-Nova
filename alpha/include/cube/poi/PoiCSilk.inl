// 2.2.224 points of interest, CONTENT C: Silkweb Hollows (look 71). A web-strung chasm: silk bridges over the drop,
// cocoon nests. Grey rock, bone-white silk, the pale light; dark. Silk is kept to the walls and overhead (or under
// the walking deck) so it never blocks the way.
namespace silk {
using namespace ckit;
inline Rgb silkC(){return rgb(226,226,218);}
inline Rgb oldSilk(){return rgb(196,194,184);}
inline Rgb boneC(){return rgb(206,200,184);}
inline Rgb larva(){return rgb(170,220,150);}
// a cocoon: a spindle of silk, its strand up to the roof (or to `top`); glowing within when lit
inline void cocoon(const Build &b,int u,int v,int bottom,int len,bool lit,int top=-999){
    const int r=b.roof(u,v);
    if(top<=-999 && r>-999 && r-1-(bottom+len)>10)bottom=r-1-len-10;   // under a high roof it hangs high: no long strands
    const int to=top>-999?top:(r>-999?r-1:bottom+len+6);
    for(int h=bottom+len+1;h<=to;++h)b.put(u,v,h,oldSilk());
    for(int h=bottom;h<=bottom+len;++h){
        const int k=h-bottom,w=(k==0 || k==len)?0:1;
        for(int a=-w;a<=w;++a)for(int c=-w;c<=w;++c)if(std::abs(a)+std::abs(c)<=w)b.put(u+a,v+c,h,(lit && a==0 && c==0 && k==len/2)?b.shine():b.vary(silkC(),u+a,v+c,h,6),(lit && a==0 && c==0 && k==len/2)?Glow:Built);
    }
}
// a radial web in a vertical plane along u (axis 0) or v, centre (u0,v0,h0), radius R; skip(u,v,h) keeps a gap
template<class Skip> void radialWeb(const Build &b,int u0,int v0,int h0,int R,int axis,int salt,Skip skip){
    for(int s=-R;s<=R;++s)for(int z=-R;z<=R;++z){
        const float d=std::sqrt(float(s*s+z*z));if(d>float(R)+.4f)continue;
        const float a=std::atan2(float(z),float(s));
        const bool spoke=std::fabs(std::sin(a*4.f))<.12f*std::max(1.f,6.f/std::max(1.f,d));
        const float ringD=std::fmod(d+float(salt%3),3.f);
        const bool ringOn=ringD<.55f && d>1.5f;
        if(!spoke && !ringOn)continue;
        const int U=axis==0?u0+s:u0,V=axis==0?v0:v0+s,H=h0+z;
        if(skip(U,V,H))continue;
        b.put(U,V,H,(b.hash(U,V,H)%23u)==0?b.shine():silkC(),(b.hash(U,V,H)%23u)==0?Glow:Built);
    }
}
// an egg sac: a pale oval with a faint glow at its heart
inline void eggSac(const Build &b,int u,int v){
    const int g=gnd(b,u,v);
    b.blob(float(u),float(v),float(g+1),1.3f,1.3f,1.6f,[&](int du,int dv,int h,Rgb &c,unsigned char &t){
        if(h<=g)return false;if(du==u && dv==v && h==g+2){c=larva();t=Glow;return true;}c=b.vary(silkC(),du,dv,h,5);return true;});
}
// ---------------------------------------------------------------- L1 The Great Web
inline void greatWeb(Build &b){
    const int room0=recenter(b,10,b.r/3,6,1);
    const int g=b.g0;
    // a chasm across the region, a silk-roped plank bridge over it, the great web strung in the chasm under the
    // bridge and on up to the roof either side of it
    for(int v=-3;v<=3;++v)for(int u=-18;u<=18;++u){Cell *c=b.cell(u,v);if(c && (c->flags&Open) && !(c->flags&Wet))b.level(u,v,g-(std::abs(v)==3?5:10));}
    for(int v=-5;v<=5;++v)for(int u=-1;u<=1;++u)b.put(u,v,g,b.vary(rgb(120,104,84),u,v,0,6),Wood);
    for(int v=-5;v<=5;++v)for(int su:{-1,1}){b.put(su*2,v,g+1,oldSilk());if(v%2==0)b.put(su*2,v,g+2,oldSilk());}
    const int R=std::min(14,room0-2);
    radialWeb(b,0,0,g+2,R,0,1,[&](int u,int,int h){return (std::abs(u)<=2 && h>=g-1 && h<=g+5) || h<=gnd(b,u,0) || h>=b.roof(u,0)-1;});
    for(int k=0;k<6;++k){const int u=-10+k*4;if(std::abs(u)<=3)continue;cocoon(b,u,-6+(k%2)*12,gnd(b,u,-6+(k%2)*12)+6,3,k%3==0);}
    b.chest(0,-7,1);
}
// ---------------------------------------------------------------- L2 The Cocoon Nursery
inline void nursery(Build &b){
    recenter(b,12,b.r/3,6,2);
    const int g=b.g0;
    b.flatten(14,g,6);
    // cocoons in their dozens hung from the roof, high over the floor; egg sacs round the walls
    for(int k=0;k<46;++k){
        const float a=b.frac(k,1)*6.283f,d=2.f+b.frac(k,2)*13.f;const int u=int(std::cos(a)*d),v=int(std::sin(a)*d);
        const int r=b.roof(u,v);if(r<=-999 || r-gnd(b,u,v)<12)continue;
        cocoon(b,u,v,gnd(b,u,v)+6+int(b.hash(k,3)%6u),2+int(b.hash(k,4)%3u),k%5==0);
    }
    for(int k=0;k<12;++k){const float a=float(k)*.5236f;eggSac(b,int(std::lround(std::cos(a)*14.f)),int(std::lround(std::sin(a)*14.f)));}
    // the hoard in a broken great cocoon on the floor at the back
    b.blob(0.f,-9.f,float(g+2),3.f,2.5f,3.f,[&](int u,int v,int h,Rgb &c,unsigned char &){
        if(h<=g)return false;const float x=float(u)/3.f,y=float(v+9)/2.5f,z=float(h-g-2)/3.f;if(x*x+y*y+z*z<.5f || (v>-8 && h<=g+3))return false;
        c=b.vary(oldSilk(),u,v,h,6);return true;});
    b.chest(0,-9,2);
    b.guard(0,2,2);
}
// ---------------------------------------------------------------- L3 The Widow's Larder
inline void larder(Build &b){
    recenter(b,12,b.r/3,6,3);
    const int g=b.g0;
    b.flatten(13,g,6);
    // prey wrapped whole and hung in rows from the roof: long bundles, legs and horns poking from some
    for(int k=0;k<18;++k){
        const int u=-12+(k%6)*5,v=-8+(k/6)*7;
        const int r=b.roof(u,v);if(r<=-999 || r-gnd(b,u,v)<11)continue;
        const int bot=std::max(gnd(b,u,v)+5,r-15);
        for(int h=bot+5;h<r;++h)b.put(u,v,h,oldSilk());
        b.blob(float(u),float(v),float(bot+2),1.3f,1.3f,2.6f,[&](int du,int dv,int h,Rgb &c,unsigned char &){c=b.vary(silkC(),du,dv,h,6);return true;});
        if(k%4==1){b.put(u+2,v,bot+2,rgb(120,90,60));b.put(u+3,v,bot+3,rgb(120,90,60));}
    }
    for(int k=0;k<10;++k){const float a=b.frac(k,5)*6.283f,d=b.frac(k,6)*12.f;b.put(int(std::cos(a)*d),int(std::sin(a)*d),gnd(b,int(std::cos(a)*d),int(std::sin(a)*d))+1,boneC());}
    b.chest(0,-12,2);
    b.guard(0,0,1);
}
// ---------------------------------------------------------------- L4 The Silk Mill (puzzle)
const wchar_t *const millTexts[]={L"Turn the spinning wheel",L"Turn the spinning wheel",L"Turn the spinning wheel",
    L"Read the spinner's slate",L"Wind all three, and the bale splits for the carter."};
inline void mill(Build &b){
    recenter(b,12,b.r/3,6,4);
    const int g=b.g0;
    room(b,-12,-12,12,12,g,12);
    // the old spinning floor: wheels in a row, racks of spools along the wall, the great bale wound tight at the back
    for(int k=0;k<3;++k){const int u=-6+k*6;b.part(u,2,k,73,k);for(int h=g+1;h<=g+3;++h){b.put(u-1,0,h,rgb(110,90,70),Wood);b.put(u+1,0,h,rgb(110,90,70),Wood);}
        rod(b,float(u-1),0.f,float(g+3),float(u+1),0.f,float(g+3),.3f,oldSilk(),Built,0);
        rod(b,float(u),0.f,float(g+3),0.f,-7.f,float(g+7),.15f,oldSilk(),Built,0);}
    for(int u=-10;u<=10;u+=2)for(int h=g+1;h<=g+5;h+=2){b.put(u,-11,h,rgb(110,90,70),Wood);b.put(u,-10,h,silkC());}
    // the bale: a shell of silk round the hoard that splits when every wheel has turned
    for(int v=-9;v<=-5;++v)for(int u=-2;u<=2;++u)for(int h=g+1;h<=g+5;++h){
        const float x=float(u)/2.5f,y=float(v+7)/2.5f,z=float(h-g-3)/2.5f;const float d=x*x+y*y+z*z;
        if(d>1.f || d<.45f)continue;b.door(u,v,h,b.vary(silkC(),u,v,h,6));}
    b.chest(0,-7,2,Locked);
    b.read(9,4,45,3);
}
// ---------------------------------------------------------------- L5 The Silk Tunnel
inline void tunnel(Build &b){
    recenter(b,8,b.r/3,6,5);
    const int g=b.g0;
    // a long tunnel lined wall to wall and over the roof with silk, glow worms in the silk overhead
    room(b,-4,-18,4,16,g,8);
    for(int v=-18;v<=16;++v){
        for(int h=g+1;h<=g+7;++h){b.put(-4,v,h,b.vary(silkC(),-4,v,h,6));b.put(4,v,h,b.vary(silkC(),4,v,h,6));}
        for(int u=-4;u<=4;++u){b.put(u,v,g+8,(b.hash(u,v,4)%9u)==0?b.shine():b.vary(oldSilk(),u,v,0,6),(b.hash(u,v,4)%9u)==0?Glow:Built);}
        if(v%6==0)for(int u=-3;u<=3;++u)b.put(u,v,g+7,silkC());
    }
    for(int v=-18;v<=16;v+=2)b.up(0,v,0,shade(b.second(),-10));
    cocoon(b,0,-16,g+3,3,true,g+7);
    b.chest(0,-17,1);
    b.guard(0,-6,0);
}
// ---------------------------------------------------------------- M1 The Hatchery
inline void hatchery(Build &b){
    const int g=b.middle(7);b.flatten(8,g,4);
    for(int k=0;k<14;++k){const float a=b.frac(k,1)*6.283f,d=1.f+b.frac(k,2)*6.f;eggSac(b,int(std::lround(std::cos(a)*d)),int(std::lround(std::sin(a)*d)));}
    for(int k=0;k<6;++k){const float a=float(k)*1.047f;const int u=int(std::lround(std::cos(a)*7.f)),v=int(std::lround(std::sin(a)*7.f));
        rod(b,float(u),float(v),float(gnd(b,u,v)+1),0.f,0.f,float(g+9),.2f,oldSilk(),Built,0);}
    b.chest(0,0,1);
    b.guard(3,4,0);
}
// ---------------------------------------------------------------- M2 The Wrapped Adventurer
const wchar_t *const wrappedTexts[]={L"Read the journal in the pack",L"Third day stuck to this wall. Can still move my fingers. The pack is just out of reach, of course."};
inline void wrapped(Build &b){
    const int g=b.middle(3);b.flatten(4,g,3);
    const int w=std::max(b.wall,-5);
    for(int v=w;v<=-1;++v)for(int u=-3;u<=3;++u)b.dig(u,v,g,g+9);
    for(int u=-3;u<=3;++u)for(int h=g+1;h<=g+8;++h)b.put(u,w-1,h,b.vary(b.main(),u,w-1,h,4),Rock);
    // a figure in silk stuck upright to the face, its sword arm still free
    b.blob(0.f,float(w),float(g+4),1.2f,.8f,3.f,[&](int u,int v,int h,Rgb &c,unsigned char &){if(h<=g)return false;c=b.vary(silkC(),u,v,h,6);return true;});
    rod(b,1.f,float(w),float(g+5),2.f,float(w+1),float(g+4),.2f,rgb(170,170,180),Built,0);
    for(int k=0;k<5;++k){const float a=float(k)*1.25f;rod(b,0.f,float(w),float(g+4),std::cos(a)*3.f,float(w),float(g+4)+std::sin(a)*3.f,.15f,oldSilk(),Built,0);}
    b.read(-2,w+1,24,0);
    b.chest(2,w+2,1);
}
// ---------------------------------------------------------------- M3 The Silk Crossing
inline void crossing(Build &b){
    const int g=b.middle(7);b.flatten(8,g,4);
    // a pit dug in the floor, two silk-roped bridges crossing over it
    for(int v=-5;v<=5;++v)for(int u=-5;u<=5;++u)if(u*u+v*v<=26)b.level(u,v,g-7);
    for(int s=-7;s<=7;++s){b.put(s,0,g,b.vary(rgb(120,104,84),s,0,0,6),Wood);b.put(0,s,g,b.vary(rgb(120,104,84),0,s,1,6),Wood);
        if(s%2==0){b.put(s,1,g+1,oldSilk());b.put(s,-1,g+1,oldSilk());b.put(1,s,g+1,oldSilk());b.put(-1,s,g+1,oldSilk());}}
    for(int a=0;a<4;++a){const float t=float(a)*1.5708f+.785f;rod(b,std::cos(t)*1.4f,std::sin(t)*1.4f,float(g-1),std::cos(t)*5.f,std::sin(t)*5.f,float(g-6),.2f,silkC(),Built,0);}
    b.chest(4,4,0,0,g-6);
}
// ---------------------------------------------------------------- M4 The Moth Lamps
inline void mothLamps(Build &b){
    const int g=b.middle(7);b.flatten(7,g,4);
    // pale stalks with glowing bulbs, silk moths settled on their sides
    for(int k=0;k<6;++k){const float a=float(k)*1.047f+.4f,d=2.f+float(k%3)*2.f;const int u=int(std::lround(std::cos(a)*d)),v=int(std::lround(std::sin(a)*d));
        const int G=gnd(b,u,v),H=5+int(b.hash(k,2)%5u);
        for(int h=G+1;h<=G+H;++h)b.put(u,v,h,rgb(190,196,170));
        b.glow(u,v,G+H+1,b.shine());b.glow(u+1,v,G+H,shade(b.shine(),-40));
        const int mh=G+2+int(b.hash(k,3)%(unsigned)std::max(1,H-3));
        b.put(u+1,v,mh,silkC());b.put(u+1,v+1,mh,shade(silkC(),-12));b.put(u+1,v-1,mh,shade(silkC(),-12));}
}
// ---------------------------------------------------------------- M5 The Hive Wall
inline void hiveWall(Build &b){
    const int g=b.middle(4);b.flatten(5,g,3);
    const int w=std::max(b.wall,-6);
    for(int v=w;v<=-1;++v)for(int u=-5;u<=5;++u)b.dig(u,v,g,g+10);
    // hexagonal cells cut into the face, some sealed with wax-white silk, a few lit by larvae inside
    for(int u=-5;u<=5;++u)for(int h=g+1;h<=g+9;++h){
        const int row=(h-g-1)/2,col=(u+5+(row%2))/2;
        const bool rim=((h-g-1)%2==0) || ((u+5+(row%2))%2==0);
        b.put(u,w-1,h,rim?b.vary(b.accent(),u,w-1,h,5):(((col+row)%3==0)?larva():shade(b.dark(),-6)),(!rim && (col+row)%3==0)?Glow:Rock);
    }
    b.chest(0,w+1,1);
}
// ---------------------------------------------------------------- M6 The Silk Falls
inline void silkFalls(Build &b){
    const int g=b.middle(4);b.flatten(5,g,3);
    const int w=std::max(b.wall,-5);
    for(int v=w;v<=-1;++v)for(int u=-4;u<=4;++u)b.dig(u,v,g,g+12);
    // a ledge high on the face, silk pouring over it in sheets to the floor and pooling in folds
    const int lh=std::min(g+9,lowRoof(b,3,0,w)-2);
    for(int u=-4;u<=4;++u)for(int h=g+1;h<=lh;++h)b.put(u,w-1,h,b.vary(b.main(),u,w-1,h,4),Rock);
    for(int u=-4;u<=4;++u)b.put(u,w,lh,b.vary(b.main(),u,w,0,4),Rock);
    for(int u=-3;u<=3;++u){const int len=lh-g-1-int(b.hash(u,2)%2u);
        for(int k=0;k<=len;++k)b.put(u,w+1,lh-k,(k%4==0)?shade(silkC(),-10):silkC());
        if(u%2==0)b.put(u,w+2,g+1,oldSilk());}
    b.glow(0,w,lh+1,b.shine());
}
// ---------------------------------------------------------------- M7 The Broodguard Gate (puzzle)
const wchar_t *const gateTexts[]={L"Cut the anchor thread",L"Cut the anchor thread"};
inline void broodGate(Build &b){
    const int g=b.middle(4);b.flatten(5,g,3);
    const int back=wallRoom(b,2,7,g,6);
    const int w=std::max(b.wall,-(b.r+4));
    // a wall of silk across the passage's mouth, held by two anchor threads to stakes in the floor
    for(int u=-2;u<=2;++u)for(int h=g+1;h<=g+6;++h)b.door(u,w+1,h,b.vary(silkC(),u,w+1,h,6));
    for(int su:{-1,1}){const int u=su*4,v=w+3;rod(b,float(su*2),float(w+1),float(g+5),float(u),float(v),float(g+1),.2f,oldSilk(),Built,0);
        b.put(u,v,g+1,rgb(110,90,70),Wood);b.part(u,v+1,su>0?1:0,46,su>0?1:0);}
    eggSac(b,0,back+1);
    b.chest(1,back+2,1,Locked);
    b.guard(0,2,0);
}
// ---------------------------------------------------------------- small finds
inline void dewWeb(Build &b){
    const int g=b.middle(3);b.flatten(3,g,2);
    const int w=std::max(b.wall,-4);
    for(int v=w;v<=-1;++v)for(int u=-3;u<=3;++u)b.dig(u,v,g,g+9);
    for(int u=-3;u<=3;++u)for(int h=g+1;h<=g+8;++h)b.put(u,w-1,h,b.vary(b.main(),u,w-1,h,4),Rock);
    radialWeb(b,0,w,g+5,3,0,2,[&](int,int,int h){return h<=g+1;});
    for(int k=0;k<4;++k)b.glow(-2+k,w,g+4+(k%2)*2,b.shine());
}
inline void shedSkin(Build &b){
    const int g=b.middle(5);b.flatten(5,g,2);
    const Rgb sk=rgb(170,164,150);
    b.blob(0.f,0.f,float(g+1),2.f,1.5f,1.2f,[&](int u,int v,int h,Rgb &c,unsigned char &){if(h<=g)return false;c=b.vary(sk,u,v,h,6);return true;});
    for(int k=0;k<8;++k){const float a=float(k)*.785f+.39f;const float ex=std::cos(a)*5.f,ey=std::sin(a)*4.f;
        rod(b,std::cos(a)*1.5f,std::sin(a)*1.f,float(g+2),ex*.6f,ey*.6f,float(g+3),.2f,sk,Built,0);
        rod(b,ex*.6f,ey*.6f,float(g+3),ex,ey,float(g+1),.2f,sk,Built,0);}
}
inline void hammock(Build &b){
    const int g=b.middle(3);b.flatten(4,g,2);
    for(int su:{-1,1})for(int h=g+1;h<=g+5;++h)b.put(su*4,0,h,b.vary(b.accent(),su,0,h,5),Rock);
    for(int u=-3;u<=3;++u){const int sag=g+4-(3-std::abs(u))/2;b.put(u,0,sag,silkC());b.put(u,1,sag,oldSilk());}
    b.put(0,0,g+3,shade(silkC(),-20));
    b.chest(0,-2,0);
}
inline void boneHoard(Build &b){
    const int g=b.middle(3);b.flatten(3,g,2);
    heap(b,0,0,2.5f,2,boneC(),shade(boneC(),-40),3);
    b.put(0,0,gnd(b,0,0)+3,shade(boneC(),10));
}
inline void loneCocoon(Build &b){
    const int g=b.middle(3);b.flatten(3,g,2);
    b.blob(0.f,0.f,float(g+3),1.6f,1.6f,2.8f,[&](int u,int v,int h,Rgb &c,unsigned char &t){
        if(h<=g)return false;if(u==0 && v==0){c=b.shine();t=Glow;return true;}c=((u+h)%3==0)?shade(silkC(),-30):silkC();return true;});
}
inline void tripLine(Build &b){
    const int g=b.middle(4);b.flatten(4,g,2);
    for(int su:{-1,1})for(int h=g+1;h<=g+2;++h)b.put(su*4,0,h,rgb(110,90,70),Wood);
    for(int u=-3;u<=3;++u)b.put(u,0,g+1,oldSilk());
    b.put(4,0,g+3,rgb(150,124,70));
}
inline void cradle(Build &b){
    const int g=b.middle(2);b.flatten(3,g,2);
    ring(b,0,0,g+1,1.2f,2.2f,silkC());ring(b,0,0,g+2,1.6f,2.4f,oldSilk());
    b.chest(0,0,0);
}
inline void anchorStone(Build &b){
    const int g=b.middle(3);b.flatten(3,g,2);
    b.blob(0.f,0.f,float(g+1),2.f,2.f,2.f,[&](int u,int v,int h,Rgb &c,unsigned char &){if(h<=g)return false;c=((u+v+h)%3==0)?silkC():b.vary(b.main(),u,v,h,6);return true;});
    for(int k=0;k<4;++k){const float a=float(k)*1.5708f+.4f;const int u=int(std::lround(std::cos(a)*1.f)),v=int(std::lround(std::sin(a)*1.f));
        const int r=b.roof(u*3,v*3);if(r>-999)rod(b,float(u),float(v),float(g+3),float(u*3),float(v*3),float(r-1),.15f,oldSilk(),Built,0);}
}
constexpr Def set[]={
    {"silk.greatweb",L"The Great Web","A web the size of a hall is strung across the chasm under a silk-roped bridge.",
     Large,FitRegion,34,18,10,0,&greatWeb,{},nullptr},
    {"silk.nursery",L"The Cocoon Nursery","Cocoons hang in their dozens from the roof, and their mother is near.",
     Large,FitRegion,34,16,8,2,&nursery,{},nullptr},
    {"silk.larder",L"The Widow's Larder","The widow's larder: whole prey wrapped and hung in rows.",
     Large,FitRegion,34,14,8,1,&larder,{},nullptr},
    {"silk.mill",L"The Silk Mill","An old spinning floor, its wheels idle, a great bale of silk wound tight at the back.",
     Large,FitRegion,34,12,9,0,&mill,{PuzzleAll,3,nullptr,0,L"The wheel turns, and the bale creaks. Not every spindle is wound yet.",L"The last wheel winds tight, and the bale splits open."},millTexts},
    {"silk.tunnel",L"The Silk Tunnel","A tunnel lined wall to wall with silk, glow worms in its roof.",
     Large,FitRegion,34,10,9,0,&tunnel,{},nullptr},
    {"silk.hatchery",L"The Hatchery","Egg sacs crowd the floor, glowing faintly from within.",
     Medium,FitFloor,8,10,8,0,&hatchery,{},nullptr},
    {"silk.wrapped",L"The Wrapped Adventurer","An adventurer hangs wrapped on the wall, their pack just out of reach.",
     Medium,FitWall,5,10,8,0,&wrapped,{},wrappedTexts},
    {"silk.crossing",L"The Silk Crossing","Two silk-roped bridges cross over a pit in the floor.",
     Medium,FitFloor,8,8,8,0,&crossing,{},nullptr},
    {"silk.moths",L"The Moth Lamps","Silk moths rest on pale stalks that glow like lamps.",
     Medium,FitFloor,8,12,8,0,&mothLamps,{},nullptr},
    {"silk.hivewall",L"The Hive Wall","Hexagonal cells are cut into the rock, a few still lit from within.",
     Medium,FitWall,6,11,7,1,&hiveWall,{},nullptr},
    {"silk.falls",L"The Silk Falls","Silk pours over a ledge like a frozen waterfall.",
     Medium,FitWall,5,12,7,0,&silkFalls,{},nullptr},
    {"silk.gate",L"The Broodguard Gate","A wall of silk seals a passage, held by two anchor threads.",
     Medium,FitWall,6,8,8,1,&broodGate,{PuzzleAll,2,nullptr,0,L"One thread parts with a snap. The silk wall sags but holds.",L"The second thread snaps and the silk wall falls in folds."},gateTexts},
    {"silk.dew",L"The Dewdrop Web","A small web in a corner glitters with drops of light.",
     Small,FitWall,4,10,8,0,&dewWeb,{},nullptr},
    {"silk.skin",L"The Shed Skin","A spider's moult the size of a cart.",
     Small,FitFloor,6,5,8,0,&shedSkin,{},nullptr},
    {"silk.hammock",L"The Silk Hammock","A hammock of silk is slung between two stones, a bundle under it.",
     Small,FitFloor,5,7,7,0,&hammock,{},nullptr},
    {"silk.bones",L"The Bone Hoard","Bones, picked clean and piled with care.",
     Small,FitFloor,3,5,7,0,&boneHoard,{},nullptr},
    {"silk.cocoon",L"The Glowing Cocoon","One cocoon glows from inside.",
     Small,FitFloor,3,7,7,0,&loneCocoon,{},nullptr},
    {"silk.tripline",L"The Trip Line","A taut thread runs across the way to a little bell.",
     Small,FitFloor,5,5,7,0,&tripLine,{},nullptr},
    {"silk.cradle",L"The Web Cradle","A cradle of silk holds something someone meant to come back for.",
     Small,FitFloor,3,5,7,0,&cradle,{},nullptr},
    {"silk.anchor",L"The Anchor Stone","Anchor threads wrap a boulder and run up into the dark.",
     Small,FitFloor,4,8,7,0,&anchorStone,{},nullptr},
};
}   // namespace silk
