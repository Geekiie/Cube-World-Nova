// 2.2.224 points of interest, CONTENT C: Void Gardens (look 72). Floating island gardens over a starlit abyss: deep
// violet ground, pale garden stone, star-blue light; star flowers, hedges, orreries.
namespace voidg {
using namespace ckit;
inline Rgb marble(){return rgb(196,190,218);}
inline Rgb hedge(){return rgb(40,74,86);}
inline Rgb hedgeHi(){return rgb(56,98,110);}
inline Rgb gold(){return rgb(214,180,96);}
inline Rgb starWhite(){return rgb(236,246,255);}
// a star flower: a thin stem and a glowing head (blue or white)
inline void bloom(const Build &b,int u,int v,int k){
    const int G=gnd(b,u,v),h=1+int(b.hash(u,v,k)%2u);
    for(int z=1;z<=h;++z)b.put(u,v,G+z,hedge(),Leaf);
    b.glow(u,v,G+h+1,(k%3)?b.shine():starWhite());
}
// a clipped hedge block along a line
inline void hedgeRow(const Build &b,int u0,int v0,int u1,int v1,int h){
    const int n=std::max(std::abs(u1-u0),std::abs(v1-v0));
    for(int s=0;s<=n;++s){const int u=u0+(u1-u0)*s/std::max(1,n),v=v0+(v1-v0)*s/std::max(1,n);
        const int G=gnd(b,u,v);for(int z=1;z<=h;++z)b.put(u,v,G+z,b.vary(z==h?hedgeHi():hedge(),u,v,z,5),Leaf);}
}
// a sphere on a slender pedestal
inline void orb(const Build &b,int u,int v,int ped,float rad,Rgb c,unsigned char t=Built){
    const int G=gnd(b,u,v);
    for(int h=G+1;h<=G+ped;++h)b.put(u,v,h,marble());
    b.blob(float(u),float(v),float(G+ped)+rad,rad,rad,rad,[&](int du,int dv,int h,Rgb &col,unsigned char &tt){col=b.vary(c,du,dv,h,6);tt=t;return true;});
}
// ---------------------------------------------------------------- L1 The Starlit Overlook
inline void overlook(Build &b){
    recenter(b,10,b.r/2,4,1);
    const int g=b.g0;
    b.flatten(10,g,6);
    // a paved terrace with a balustrade round its far side, benches, star lanterns and the brass glass
    for(int v=-9;v<=9;++v)for(int u=-9;u<=9;++u)if(u*u+v*v<=81)b.put(u,v,g,((u+v+64)%3)?b.vary(marble(),u,v,0,4):shade(marble(),-24));
    for(int k=0;k<28;++k){const float a=3.1416f+float(k)*.1164f;const int u=int(std::lround(std::cos(a)*9.f)),v=int(std::lround(std::sin(a)*9.f));
        b.put(u,v,g+1,marble());if(k%3==0){b.put(u,v,g+2,marble());b.put(u,v,g+3,shade(marble(),10));}else b.put(u,v,g+3,shade(marble(),10));}
    for(int su:{-1,1}){box(b,su*5,-4,su*5,-2,g+1,g+1,marble());lampPost(b,su*7,2,6,gold(),b.shine(),0,0);}
    // the glass on its tripod
    for(int k=0;k<3;++k){const float a=float(k)*2.094f;rod(b,std::cos(a)*1.5f,-4.f+std::sin(a)*1.5f,float(g+1),0.f,-4.f,float(g+4),.2f,gold(),Built,0);}
    rod(b,0.f,-3.f,float(g+5),0.f,-6.f,float(g+6),.5f,gold(),Built,2);
    b.scenery(0,-2,46);
    b.chest(4,5,0);
}
// ---------------------------------------------------------------- L2 The Shepherd's Pasture
inline void pasture(Build &b){
    recenter(b,12,b.r/2,6,2);
    const int g=b.g0;
    // a meadow of star flowers inside low walls of pale stone, the shepherd's hut at the back
    for(int k=0;k<90;++k){const float a=b.frac(k,1)*6.283f,d=std::sqrt(b.frac(k,2))*15.f;const int u=int(std::cos(a)*d),v=int(std::sin(a)*d);
        if(b.open(u,v) && !b.wet(u,v))bloom(b,u,v,k);}
    for(int k=0;k<44;++k){const float a=float(k)*.1428f;if(std::fabs(std::sin(a))>.95f)continue;
        const int u=int(std::lround(std::cos(a)*16.f)),v=int(std::lround(std::sin(a)*16.f));if(!b.open(u,v))continue;
        b.put(u,v,gnd(b,u,v)+1,b.vary(marble(),u,v,k,8));if(k%2)b.put(u,v,gnd(b,u,v)+2,b.vary(marble(),u,v,k,8));}
    const int hv=-11;b.flatten(4,g,3,0,hv);
    walls(b,-3,hv-3,3,hv+2,g+1,g+4,marble(),Built,5);
    for(int k=0;k<4;++k)box(b,-4+k,hv-4+k,4-k,hv+3-k,g+5+k,g+5+k,shade(b.accent(),k*8),Built,3);
    for(int h=g+1;h<=g+3;++h)b.put(0,hv+2,h,{},Air);
    b.chest(0,hv-1,2);
    rod(b,4.f,hv+5.f,float(g+1),4.f,hv+5.f,float(g+7),.3f,rgb(110,90,70),Wood,0);b.put(5,hv+5,g+7,rgb(110,90,70),Wood);b.put(5,hv+5,g+6,rgb(110,90,70),Wood);
    b.guard(0,2,2);
}
// ---------------------------------------------------------------- L3 The Orrery Garden (puzzle)
const wchar_t *const orreryTexts[]={L"Wake the planet",L"Wake the planet",L"Wake the planet",L"Wake the planet",
    L"Read the dial",L"Wake the wanderers from the sun outward, the nearest first, and the garden will open its vault."};
inline void orrery(Build &b){
    recenter(b,12,b.r/2,4,3);
    const int g=b.g0;
    b.flatten(14,g,6);
    // rings of gold set in the paving round the sun; four planets on pedestals at different distances, in no order
    for(int k=1;k<=4;++k)ring(b,0,0,g,float(3+k*2)-.3f,float(3+k*2)+.3f,gold(),Built,2);
    orb(b,0,0,2,1.8f,rgb(255,220,140),Glow);
    static const float ang[4]={2.4f,.3f,4.1f,5.5f};static const int dist[4]={9,5,11,7};static const int slot[4]={2,0,3,1};
    static const unsigned char col[4][3]={{90,140,220},{200,110,90},{200,180,120},{140,220,200}};
    for(int k=0;k<4;++k){const int u=int(std::lround(std::cos(ang[k])*float(dist[k]))),v=int(std::lround(std::sin(ang[k])*float(dist[k])));
        orb(b,u,v,2,.9f+float(k%2)*.5f,rgb(col[k]));
        const int pu=u+(u>0?-1:1),pv=v;b.part(pu,pv,slot[k],0,slot[k]);}
    // the vault: a little domed house of pale stone at the back, its door sealed
    const int vv=-13;
    walls(b,-3,vv-3,3,vv+2,g+1,g+5,marble(),Built,4);
    b.blob(0.f,float(vv),float(g+5),4.f,4.f,3.f,[&](int u,int v,int h,Rgb &c,unsigned char &){if(h<=g+5)return false;c=b.vary(b.accent(),u,v,h,6);return true;});
    for(int u=-1;u<=1;++u)for(int h=g+1;h<=g+3;++h)b.door(u,vv+2,h,shade(marble(),-20));
    b.chest(0,vv-1,2,Locked);
    b.read(0,13,45,4);
}
// ---------------------------------------------------------------- L4 The Archipelago
inline void archipelago(Build &b){
    recenter(b,12,b.r/2,6,4);
    const int g=b.g0;
    // the ground falls away into the dark between little islands; narrow stone bridges join them
    // the outermost islands touch the rim, so the way across the garden still runs island to island
    b.flatten(13,g,6);
    static const signed char isl[6][3]={{0,8,3},{-6,3,2},{5,1,2},{-3,-4,2},{5,-6,2},{0,-9,3}};
    for(int v=-11;v<=11;++v)for(int u=-11;u<=11;++u){
        if(u*u+v*v>11*11)continue;
        bool land=false;for(const auto &q:isl)if((u-q[0])*(u-q[0])+(v-q[1])*(v-q[1])<=q[2]*q[2])land=true;
        Cell *c=b.cell(u,v);if(!c || !(c->flags&Open) || (c->flags&Wet))continue;
        b.level(u,v,land?g:g-14);
    }
    static const int links[5][2]={{0,1},{0,2},{1,3},{2,4},{3,5}};
    for(const auto &l:links){const auto &p=isl[l[0]],&q=isl[l[1]];const int n=std::max(std::abs(q[0]-p[0]),std::abs(q[1]-p[1]));
        for(int s=0;s<=n;++s){const int u=p[0]+(q[0]-p[0])*s/n,v=p[1]+(q[1]-p[1])*s/n;
            if(gnd(b,u,v)<g){b.put(u,v,g,b.vary(marble(),u,v,s,5));b.put(u,v,g-1,shade(marble(),-30));}}}
    for(int k=0;k<6;++k){bloom(b,isl[k][0]+1,isl[k][1],k);bloom(b,isl[k][0]-1,isl[k][1]+1,k+1);}
    lampPost(b,isl[5][0]+2,isl[5][1]+1,5,gold(),b.shine(),0,0);
    b.chest(isl[5][0],isl[5][1],1);
    b.chest(isl[4][0],isl[4][1],0);
}
// ---------------------------------------------------------------- L5 The Void Rift
inline void rift(Build &b){
    recenter(b,12,b.r/2,6,5);
    const int g=b.g0;
    b.flatten(14,g,6);
    // a jagged tear across the garden floor, edged with light, shards of violet glass standing at its lips
    for(int u=-14;u<=14;++u){const int c=int(std::lround(std::sin(float(u)*.45f)*2.f));
        for(int v=c-2;v<=c+2;++v){const int depth=std::abs(v-c)<=1?16:6;b.level(u,v,g-depth);}
        b.glow(u,c-3,g,b.shine());b.glow(u,c+3,g,b.shine());}
    for(int k=0;k<8;++k){const int u=-12+k*3,s=(k%2)?1:-1,c=int(std::lround(std::sin(float(u)*.45f)*2.f));
        spire(b,u,c+s*5,gnd(b,u,c+s*5)+1,3+int(k%3)*2,1.f,b.accent(),b.shine(),Built,Glow,0.f,.15f*float(s));}
    // a narrow stone span across it, an obelisk of the cult beside the cache
    for(int v=-6;v<=6;++v)b.put(0,v,g,marble());
    spire(b,6,-8,g+1,9,1.4f,b.main(),b.shine(),Built,Glow);
    b.chest(4,-8,1);
    b.guard(-6,-7,0);
}
// ---------------------------------------------------------------- M1 The Rising Fountain
inline void fountain(Build &b){
    const int g=b.middle(6);b.flatten(7,g,4);
    // a pale stone basin whose water climbs a column into the air and spills outward at the top
    ring(b,0,0,g+1,3.6f,4.5f,marble());
    for(int v=-3;v<=3;++v)for(int u=-3;u<=3;++u)if(u*u+v*v<=12)b.pool(u,v,g+1,1);
    const int H=std::min(9,lowRoof(b,4)-g-4);
    for(int h=g+1;h<=g+H;++h)b.put(0,0,h,rgb(120,200,230),Water);
    for(int a=0;a<8;++a){const float t=float(a)*.785f;b.put(int(std::lround(std::cos(t)*1.5f)),int(std::lround(std::sin(t)*1.5f)),g+H,rgb(140,215,240),Water);}
    b.glow(0,0,g+H+1,b.shine());
}
// ---------------------------------------------------------------- M2 The Starbloom Bed
inline void bloomBed(Build &b){
    const int g=b.middle(6);b.flatten(7,g,4);
    footing(b,-5,-3,5,3,g+1,shade(b.second(),10));
    for(int u=-5;u<=5;++u){b.put(u,-3,g+2,marble());b.put(u,3,g+2,marble());}
    for(int v=-3;v<=3;++v){b.put(-5,v,g+2,marble());b.put(5,v,g+2,marble());}
    // dark soil, low leaves, the blooms coming up at random through them
    for(int v=-2;v<=2;++v)for(int u=-4;u<=4;++u){
        b.put(u,v,g+1,shade(b.dark(),12));
        const unsigned h=b.hash(u,v,9)%7u;
        if(h<3)bloom(b,u,v,u*7+v);else if(h<5)b.put(u,v,g+2,shade(hedge(),int(h)*4-10),Leaf);
    }
}
// ---------------------------------------------------------------- M3 The Hound's Hollow
inline void houndHollow(Build &b){
    const int g=b.middle(7);b.flatten(7,g,4);
    // stones leaning every which way, as if the ground had forgotten which way was down
    for(int k=0;k<6;++k){const float a=float(k)*1.047f;const int u=int(std::lround(std::cos(a)*5.f)),v=int(std::lround(std::sin(a)*5.f));
        rod(b,float(u),float(v),float(gnd(b,u,v)+1),float(u)+std::cos(a+1.3f)*2.f,float(v)+std::sin(a+1.3f)*2.f,float(gnd(b,u,v)+6),.9f,b.accent(),Built,6);}
    for(int k=0;k<7;++k){const int u=int(b.hash(k,1)%7u)-3,v=int(b.hash(k,2)%7u)-3;b.put(u,v,gnd(b,u,v)+1,rgb(200,196,186));}
    b.chest(0,0,1);
    b.guard(2,3,1);
}
// ---------------------------------------------------------------- M4 The Seer's Pavilion
inline void seerPavilion(Build &b){
    const int g=b.middle(6);b.flatten(7,g,4);
    footing(b,-4,-4,4,4,g+1,marble());
    for(int k=0;k<6;++k){const float a=float(k)*1.047f;b.pillar(int(std::lround(std::cos(a)*4.f)),int(std::lround(std::sin(a)*4.f)),g+2,g+7,.6f,marble());}
    b.blob(0.f,0.f,float(g+8),5.f,5.f,3.f,[&](int u,int v,int h,Rgb &c,unsigned char &){if(h<g+8)return false;if(u*u+v*v<12 && h<g+10)return false;c=b.vary(b.accent(),u,v,h,6);return true;});
    for(int u=-4;u<=4;++u)for(int v=-4;v<=4;++v)if(u*u+v*v>=14 && u*u+v*v<=22)b.put(u,v,g+8,marble());
    b.put(0,0,g+2,marble());b.put(0,0,g+3,gold());
    b.glow(0,0,g+4,b.shine());
    b.scenery(0,1,46,g+2);
    b.chest(-2,-2,1,0,g+2);
    b.guard(6,4,0);
}
// ---------------------------------------------------------------- M5 The Upside-down Tree
inline void upsideTree(Build &b){
    const int g=b.middle(5);b.flatten(6,g,4);
    const int H=std::min(12,lowRoof(b,4)-g-5);
    // its crown sits on the ground like a hedge, its trunk rises from it, and its roots spread at the top, reaching
    b.blob(0.f,0.f,float(g+1),4.f,4.f,2.5f,[&](int u,int v,int h,Rgb &c,unsigned char &t){if(h<=g)return false;c=b.vary((h+u)%4?hedgeHi():b.shine(),u,v,h,6);t=(h+u)%4?Leaf:Glow;return true;});
    for(int h=g+3;h<=g+H;++h)for(int a=0;a<2;++a)for(int c=0;c<2;++c)b.put(a,c,h,b.vary(rgb(90,74,96),a,c,h,5),Wood);
    for(int k=0;k<6;++k){const float a=float(k)*1.047f;rod(b,.5f,.5f,float(g+H),.5f+std::cos(a)*4.f,.5f+std::sin(a)*4.f,float(g+H+2),.4f,rgb(90,74,96),Wood,3);
        b.put(int(std::lround(.5f+std::cos(a)*4.6f)),int(std::lround(.5f+std::sin(a)*4.6f)),g+H+3,rgb(120,100,126),Wood);}
}
// ---------------------------------------------------------------- M6 The Constellation Floor
const wchar_t *const constellationTexts[]={L"Read the rim inscription",L"The Shepherd, the Lantern, and the Gate: the three that never set over the gardens."};
inline void constellations(Build &b){
    const int g=b.middle(8);b.flatten(8,g,4);
    for(int v=-7;v<=7;++v)for(int u=-7;u<=7;++u)if(u*u+v*v<=49)b.put(u,v,g,b.vary(shade(b.accent(),-14),u,v,0,4));
    ring(b,0,0,g,6.6f,7.4f,gold(),Built,2);
    // three constellations of lit stars, their lines in gold
    static const signed char stars[][2]={{-5,-1},{-3,-3},{-1,-2},{-2,1},{2,3},{4,4},{5,2},{3,1},{1,-4},{3,-5},{5,-4}};
    static const signed char lines[][2]={{0,1},{1,2},{2,3},{4,5},{5,6},{6,7},{8,9},{9,10}};
    for(const auto &l:lines){const auto &p=stars[l[0]],&q=stars[l[1]];const int n=std::max(std::abs(q[0]-p[0]),std::abs(q[1]-p[1]));
        for(int s=0;s<=n;++s)b.put(p[0]+(q[0]-p[0])*s/std::max(1,n),p[1]+(q[1]-p[1])*s/std::max(1,n),g,shade(gold(),-30));}
    for(const auto &s:stars)b.glow(s[0],s[1],g,starWhite());
    b.read(0,8,45,0);
}
// ---------------------------------------------------------------- M7 The Moon Pool
inline void moonPool(Build &b){
    const int g=b.middle(7);b.flatten(7,g,4);
    ring(b,0,0,g+1,4.5f,5.4f,marble());
    for(int v=-4;v<=4;++v)for(int u=-4;u<=4;++u)if(u*u+v*v<=18)b.pool(u,v,g+1,2);
    // a pale disc set in the pool's bottom: the moon it holds
    for(int v=-2;v<=2;++v)for(int u=-2;u<=2;++u)if(u*u+v*v<=5)b.glow(u,v,g-1,starWhite());
    for(int su:{-1,1})box(b,su*7,-1,su*7,1,g+1,g+1,marble());
}
// ---------------------------------------------------------------- small finds
inline void bench(Build &b){
    const int g=b.middle(2);b.flatten(3,g,2);
    box(b,-2,0,2,0,g+1,g+1,marble());box(b,-2,-1,2,-1,g+1,g+2,marble());
    b.put(-2,1,g+1,marble());b.put(2,1,g+1,marble());
}
inline void starLantern(Build &b){
    const int g=b.middle(2);b.flatten(2,g,2);
    lampPost(b,0,0,6,gold(),b.shine(),0,0);
    for(int a=-1;a<=1;a+=2){b.put(a,0,g+5,gold());b.put(0,a,g+5,gold());}
    bloom(b,1,1,1);bloom(b,-1,-1,2);
}
inline void gardenerTools(Build &b){
    const int g=b.middle(3);b.flatten(3,g,2);
    footing(b,-2,-1,0,0,g+1,marble());
    bloom(b,-1,0,1);bloom(b,-2,-1,2);
    rod(b,1.f,0.f,float(g+1),2.f,-1.f,float(g+4),.2f,rgb(110,90,70),Wood,0);b.put(2,-1,g+5,rgb(160,160,170));
    rod(b,2.f,1.f,float(g+1),2.f,1.f,float(g+3),.2f,rgb(110,90,70),Wood,0);b.put(2,1,g+4,rgb(160,160,170));b.put(1,1,g+4,rgb(160,160,170));
    b.put(-1,2,g+1,rgb(120,90,70),Wood);
}
inline void mothShrine(Build &b){
    const int g=b.middle(2);b.flatten(2,g,2);
    footing(b,-1,-1,1,1,g+1,marble());box(b,0,0,0,0,g+2,g+3,marble());
    b.glow(0,0,g+4,b.shine());
    for(int k=0;k<4;++k){const int du=k%2?1:-1,dv=k/2?1:-1;b.put(du,dv,g+3+k%2,starWhite());}
}
inline void comet(Build &b){
    const int g=b.middle(3);b.flatten(3,g,2);
    for(int v=-2;v<=2;++v)for(int u=-2;u<=2;++u)if(u*u+v*v<=5)b.level(u,v,g-1);
    ring(b,0,0,gnd(b,3,0),2.6f,3.4f,shade(b.main(),20));
    b.blob(0.f,0.f,float(g),1.2f,1.2f,1.2f,[&](int u,int v,int h,Rgb &c,unsigned char &t){c=(u+v+h)&1?b.shine():rgb(150,110,200);t=Glow;return true;});
}
inline void edgeCairn(Build &b){
    const int g=b.middle(2);b.flatten(2,g,2);
    box(b,-1,-1,1,1,g+1,g+1,marble(),Built,8);box(b,-1,-1,0,0,g+2,g+2,marble(),Built,8);b.put(0,0,g+3,marble());b.glow(0,0,g+4,b.shine());
}
inline void spiralHedge(Build &b){
    const int g=b.middle(4);b.flatten(5,g,2);
    for(int k=0;k<60;++k){const float t=float(k)*.2f,r=.8f+t*.55f;if(r>4.5f)break;
        const int u=int(std::lround(std::cos(t)*r)),v=int(std::lround(std::sin(t)*r));hedgeRow(b,u,v,u,v,2);}
    bloom(b,0,0,3);
}
inline void starDial(Build &b){
    const int g=b.middle(3);b.flatten(3,g,2);
    footing(b,-1,-1,1,1,g+1,marble());
    for(int k=0;k<8;++k){const float a=float(k)*.785f;b.put(int(std::lround(std::cos(a)*2.5f)),int(std::lround(std::sin(a)*2.5f)),g,(k%2)?gold():starWhite());}
    rod(b,0.f,0.f,float(g+2),0.f,1.f,float(g+4),.2f,gold(),Built,0);
    b.glow(0,1,g+5,b.shine());
}
constexpr Def set[]={
    {"void.overlook",L"The Starlit Overlook","A paved terrace looks out where the ground stops and the stars go on below.",
     Large,FitRegion,34,10,10,0,&overlook,{},nullptr},
    {"void.pasture",L"The Shepherd's Pasture","A meadow of star flowers inside pale stone walls, and its shepherd.",
     Large,FitRegion,34,10,8,2,&pasture,{},nullptr},
    {"void.orrery",L"The Orrery Garden","Planets stand on pedestals round a sun, and a dial says where they belong.",
     Large,FitRegion,34,10,9,0,&orrery,{PuzzleOrder,4,"0123",0,L"The planets dim together. The wanderers wake from the sun outward.",L"The farthest planet glows, and the vault's door slides open."},orreryTexts},
    {"void.archipelago",L"The Little Islands","Little islands stand over the dark, joined by narrow stone bridges.",
     Large,FitRegion,34,10,9,1,&archipelago,{},nullptr},
    {"void.rift",L"The Rift","A tear in the garden floor is edged with light, and the cult watches it.",
     Large,FitRegion,34,10,8,1,&rift,{},nullptr},
    {"void.fountain",L"The Rising Fountain","A fountain whose water climbs instead of falling.",
     Medium,FitFloor,7,13,8,0,&fountain,{},nullptr},
    {"void.bloombed",L"The Starbloom Bed","A raised bed of flowers that glow like stars.",
     Medium,FitFloor,7,6,8,0,&bloomBed,{},nullptr},
    {"void.hound",L"The Hound's Hollow","Stones lean every which way round a hound's den, as if down had changed its mind.",
     Medium,FitFloor,7,9,8,1,&houndHollow,{},nullptr},
    {"void.seer",L"The Seer's Pavilion","A pale pavilion holds a crystal ball that shows the garden from far away.",
     Medium,FitFloor,7,13,8,0,&seerPavilion,{},nullptr},
    {"void.tree",L"The Upside-down Tree","A tree with its crown on the ground and its roots in the air.",
     Medium,FitFloor,6,14,7,0,&upsideTree,{},nullptr},
    {"void.constellations",L"The Constellation Floor","Stars are set in the paving, joined in their old shapes.",
     Medium,FitFloor,8,5,7,0,&constellations,{},constellationTexts},
    {"void.moonpool",L"The Moon Pool","A still pool holds a pale moon in its depths.",
     Medium,FitFloor,8,6,7,0,&moonPool,{},nullptr},
    {"void.bench",L"The Garden Bench","A pale stone bench, placed for the view.",
     Small,FitFloor,3,5,8,0,&bench,{},nullptr},
    {"void.lantern",L"The Star Lantern","A lantern lit with starlight stands among the flowers.",
     Small,FitFloor,2,8,8,0,&starLantern,{},nullptr},
    {"void.tools",L"The Gardener's Tools","A gardener's tools are left out beside a planter.",
     Small,FitFloor,3,6,7,0,&gardenerTools,{},nullptr},
    {"void.mothshrine",L"The Moth Shrine","Pale moths gather at a little shrine.",
     Small,FitFloor,2,6,7,0,&mothShrine,{},nullptr},
    {"void.comet",L"The Comet Fragment","A fragment that fell into the garden, still warm and glowing.",
     Small,FitFloor,4,5,7,0,&comet,{},nullptr},
    {"void.cairn",L"The Edge Cairn","A cairn at the edge of everything.",
     Small,FitFloor,2,6,7,0,&edgeCairn,{},nullptr},
    {"void.spiral",L"The Hedge Spiral","A hedge spiral, kept neat by someone.",
     Small,FitFloor,5,5,7,0,&spiralHedge,{},nullptr},
    {"void.dial",L"The Star Dial","A dial with a star for a gnomon tells a time that isn't the sun's.",
     Small,FitFloor,3,7,7,0,&starDial,{},nullptr},
};
}   // namespace voidg
