// 2.2.224 points of interest, CONTENT B (notes2222x\poi-b.md): Salt Flats (27), Sunless River (28), Thornroot
// Tangle (33), Geode Hollows (34), Dripping Catacombs (35), Magma Depths (44), Frozen Caverns (45), Sunken City (47),
// Fungal Cathedral (49); twenty each. Included by CavernPoi.inl inside caverns::landscape::poi. The shared shape kit
// (namespace kitB) is below; each biome's builders and Def table are in poi/PoiB*.inl. Pure function of the plan.
namespace kitB {
using T=unsigned char;
constexpr float Pi=3.14159265f;
// A voxel column from h0 to h1 (kept under the roof where the cell is open), speckled.
inline void col(const Build &b,int u,int v,int h0,int h1,Rgb c,T t=Built,int sp=4) {
    const int rf=b.roof(u,v);
    if(rf>-999)h1=std::min(h1,rf-1);
    for(int h=h0;h<=h1;++h)b.put(u,v,h,sp?b.vary(c,u,v,h,sp):c,t);
}
// A solid box.
inline void box(const Build &b,int u0,int u1,int v0,int v1,int h0,int h1,Rgb c,T t=Built,int sp=4) {
    for(int v=v0;v<=v1;++v)for(int u=u0;u<=u1;++u)col(b,u,v,h0,h1,c,t,sp);
}
// Fill from a cell's own ground up to h (a footing: nothing stands over air).
inline void footing(const Build &b,int u,int v,int h,Rgb c,T t=Built) {
    const int g=b.ground(u,v);
    if(g>-999 && g+1<=h)col(b,u,v,g+1,h,c,t);
}
// Replace a cell's top ground block (an inlay in the floor); dry cells only.
inline void inlay(const Build &b,int u,int v,Rgb c,T t=Built) {if(b.open(u,v) && !b.wet(u,v))b.up(u,v,0,c,t);}
inline float dist(float u,float v){return std::sqrt(u*u+v*v);}
// A level pad of radius rad at the ground under it; returns its height.
// The pad and its blend stay inside the site (the walk proof wants every cell beyond r+3 as it was).
inline int pad(const Build &b,int rad,int u0=0,int v0=0,int blend=5) {
    const int reach=b.r+1-std::max(std::abs(u0),std::abs(v0));
    rad=std::max(1,std::min(rad,reach-2));
    blend=std::max(1,std::min(blend,reach-rad));
    const int g=b.middle(rad,u0,v0);
    b.flatten(rad,g,blend,u0,v0);
    return g;
}
// A light: a glowing voxel (Alpha's lit block keeps its colour).
inline void lamp(const Build &b,int u,int v,int h,Rgb c){b.glow(u,v,h,c);}
// A camp fire (the floor's own fire mark, lit).
inline void fire(const Build &b,int u,int v) {
    const int g=b.ground(u,v);if(g<=-999)return;
    Mark m;m.kind=Fire;m.ground=static_cast<signed char>(g);m.radius=1;m.top=static_cast<signed char>(g+1);m.light=true;m.lz=short(g+1);
    b.mark(m,u,v);
}
inline void brazier(const Build &b,int u,int v) {
    const int g=b.ground(u,v);if(g<=-999)return;
    Mark m;m.kind=Brazier;m.ground=static_cast<signed char>(g);m.radius=1;m.top=static_cast<signed char>(g+3);m.light=true;m.lz=short(g+3);
    b.mark(m,u,v);
}
inline void leavings(const Build &b,int u,int v,int style=0) {
    const int g=b.ground(u,v);if(g<=-999)return;
    Mark m;m.kind=Leavings;m.ground=static_cast<signed char>(g);m.radius=1;m.top=static_cast<signed char>(g+1);m.style=static_cast<unsigned char>(style&3);
    b.mark(m,u,v);
}
// A tapering crystal (or spike, or stalagmite) from h0, `height` tall, base radius rad, leaning (lu,lv) a level;
// the top fifth `tip` (lit when glowTip).
inline void crystal(const Build &b,float u0,float v0,int h0,int height,float rad,float lu,float lv,Rgb c,Rgb tip,bool glowTip,T t=Built) {
    for(int k=0;k<height;++k) {
        const float f=float(k)/float(std::max(1,height));
        const float rr=std::max(.45f,rad*(f<.55f?1.f:1.f-(f-.55f)/.45f*.85f));
        const float cu=u0+lu*float(k),cv=v0+lv*float(k);
        const int R=int(std::ceil(rr));
        for(int dv=-R;dv<=R;++dv)for(int du=-R;du<=R;++du) {
            const int u=int(std::lround(cu))+du,v=int(std::lround(cv))+dv;
            if(dist(float(u)-cu,float(v)-cv)>rr+.2f)continue;
            const bool top=f>.8f;
            if(top && glowTip)b.glow(u,v,h0+k,tip);
            else b.put(u,v,h0+k,b.vary(top?tip:c,u,v,h0+k,5),t);
        }
    }
}
// A cube of half side s, turned `yaw` about the vertical and tipped `tilt` about its own u axis, centred at
// (u0,v0,h0): a halite crystal, a fallen block. Its heart lit when core.
inline void tiltCube(const Build &b,float u0,float v0,float h0,float s,float yaw,float tilt,Rgb c,Rgb heart,bool core,T t=Built) {
    const float cy=std::cos(yaw),sy=std::sin(yaw),ct=std::cos(tilt),st=std::sin(tilt);
    const int R=int(std::ceil(s*1.8f));
    for(int dh=-R;dh<=R;++dh)for(int dv=-R;dv<=R;++dv)for(int du=-R;du<=R;++du) {
        const float x=float(du)*cy+float(dv)*sy,y0=-float(du)*sy+float(dv)*cy,z0=float(dh);
        const float y=y0*ct+z0*st,z=-y0*st+z0*ct;
        const float m=std::max(std::fabs(x),std::max(std::fabs(y),std::fabs(z)));
        if(m>s)continue;
        const int u=int(std::lround(u0))+du,v=int(std::lround(v0))+dv,h=int(std::lround(h0))+dh;
        if(core && m<s*.45f)b.glow(u,v,h,heart);
        else b.put(u,v,h,b.vary(m>s-1.f?c:mix(c,heart,6),u,v,h,4),t);
    }
}
// An arch across the frame: its legs at s=+-half along u (alongU) or v, `deep` thick the other way, rising `rise`
// over g, the stone `thick` wide.
inline void arch(const Build &b,int u0,int v0,int g,int half,int rise,int thick,int deep,bool alongU,Rgb c,T t=Built) {
    const float oa=float(half+thick)+.5f,ob=float(rise)+.5f,ia=float(half)-.5f,ib=float(rise-thick)-.5f;
    for(int s=-half-thick;s<=half+thick;++s)for(int d=-deep/2;d<=(deep-1)/2;++d)for(int z=1;z<=rise;++z) {
        const float x=float(s),y=float(z);
        const bool out=(x*x)/(oa*oa)+(y*y)/(ob*ob)<=1.f;
        const bool in=(x*x)/(ia*ia)+(y*y)/(ib*ib)<=1.f;
        if(!out || in)continue;
        const int u=alongU?u0+s:u0+d,v=alongU?v0+d:v0+s;
        b.put(u,v,g+z,b.vary(c,u,v,g+z,4),t);
        if(z==1){const int gg=b.ground(u,v);if(gg>-999 && gg<g)col(b,u,v,gg+1,g,c,t);}   // its feet reach the ground
    }
}
// A great creature's ribcage: a spine along v (v0..v1) at height top, ribs arching to the ground both sides.
inline void ribcage(const Build &b,int u0,int v0,int v1,int g,int top,int wide,Rgb bone,bool skull) {
    for(int v=v0;v<=v1;++v)b.put(u0,v,g+top,b.vary(bone,u0,v,g+top,5),Built);
    for(int v=v0+1;v<v1;v+=3)for(int side=-1;side<=1;side+=2)for(int k=0;k<=24;++k) {
        const float a=float(k)/24.f*Pi*.5f;
        const int u=u0+side*int(std::lround(std::sin(a)*float(wide))),h=g+int(std::lround(std::cos(a)*float(top)));
        if(h>g)b.put(u,v,h,b.vary(bone,u,v,h,5),Built);
    }
    if(skull) {
        const float sv=float(v1)+3.f;
        b.blob(float(u0),sv,float(g+3),3.f,3.5f,2.6f,[&](int u,int v,int h,Rgb &c,T &t){
            const bool eye=(h==g+4) && std::abs(u-u0)==1 && v>=int(sv)+1;
            if(eye)return false;
            c=b.vary(bone,u,v,h,5);t=Built;return h>g;});
    }
}
// A small lying skeleton along v (head at +v).
inline void bones(const Build &b,int u0,int v0,Rgb bone) {
    const int g=b.ground(u0,v0);if(g<=-999)return;
    for(int v=v0-2;v<=v0+1;++v)b.put(u0,v,g+1,bone,Built);
    b.put(u0-1,v0,g+1,bone,Built);b.put(u0+1,v0,g+1,bone,Built);b.put(u0-1,v0-1,g+1,bone,Built);b.put(u0+1,v0-1,g+1,bone,Built);
    b.put(u0,v0+2,g+1,shade(bone,8),Built);b.put(u0,v0+2,g+2,shade(bone,8),Built);
    b.put(u0-1,v0-3,g+1,bone,Built);b.put(u0+1,v0-3,g+1,bone,Built);
}
// A cairn of stacked stones (each course smaller).
inline void cairn(const Build &b,int u0,int v0,int high,Rgb c) {
    const int g=b.ground(u0,v0);if(g<=-999)return;
    for(int k=0;k<high;++k) {
        const int R=k<high/3?1:0;
        for(int dv=-R;dv<=R;++dv)for(int du=-R;du<=R;++du)b.put(u0+du,v0+dv,g+1+k,b.vary(c,u0+du,v0+dv,k,7),Built);
    }
}
// A figure (a statue): legs, a robed body, arms (raised when `raised`), a head; scale k (1 a man, 2 a giant).
inline void figure(const Build &b,int u0,int v0,int g,int k,Rgb c,bool raised,T t=Built) {
    box(b,u0-k,u0+k,v0-k,v0+k,g+1,g+k,shade(c,-10),t);                 // plinth
    box(b,u0-k,u0-k+std::max(0,k-1),v0,v0+std::max(0,k-1),g+k+1,g+k*4,c,t);          // legs
    box(b,u0+k-std::max(0,k-1),u0+k,v0,v0+std::max(0,k-1),g+k+1,g+k*4,c,t);
    box(b,u0-k,u0+k,v0-std::max(0,k-1),v0+std::max(0,k-1),g+k*4+1,g+k*8,c,t);    // body
    if(raised){box(b,u0-k-1,u0-k-1,v0,v0,g+k*7,g+k*10,c,t);box(b,u0+k+1,u0+k+1,v0,v0,g+k*7,g+k*10,c,t);}
    else {box(b,u0-k-1,u0-k-1,v0,v0,g+k*5,g+k*8,c,t);box(b,u0+k+1,u0+k+1,v0,v0,g+k*5,g+k*8,c,t);}
    {const int hw=k-1;box(b,u0-hw,u0+hw,v0-hw,v0+hw,g+k*8+1,g+k*10,shade(c,6),t);}   // head
}
// A round hut: wall ring radius R, a door gap toward +v, a cone roof of thatch.
inline void hut(const Build &b,int u0,int v0,int g,int R,Rgb wall,Rgb roofC,int wallH=3) {
    for(int v=-R-1;v<=R+1;++v)for(int u=-R-1;u<=R+1;++u) {
        const float d=dist(float(u),float(v));
        if(d<=float(R)+.5f && d>float(R)-.6f && !(v>0 && std::abs(u)<=1 && d>float(R)-1.5f))col(b,u0+u,v0+v,g+1,g+wallH,wall,Wood);
        for(int z=0;z<=R+1;++z){const float rr=float(R+1)-float(z);if(d<=rr+.4f && d>rr-1.1f)b.put(u0+u,v0+v,g+wallH+1+z,b.vary(roofC,u,v,z,6),Leaf);}
    }
}
// An A-frame tent along v (half length L, height H), cloth colour c.
inline void tent(const Build &b,int u0,int v0,int g,int L,int H,Rgb c) {
    for(int v=-L;v<=L;++v)for(int z=1;z<=H;++z){const int w=H-z;
        b.put(u0-w,v0+v,g+z,b.vary(c,u0-w,v,z,3),Wood);b.put(u0+w,v0+v,g+z,b.vary(c,u0+w,v,z,3),Wood);}
}
// A boat's hull along v (half length L, half beam W) with its keel at g.
inline void hull(const Build &b,int u0,int v0,int g,int L,int W,Rgb wood) {
    for(int v=-L;v<=L;++v){
        const float f=float(v)/float(L+1);const int w=int(std::lround(float(W)*std::sqrt(std::max(0.f,1.f-f*f))));
        for(int u=-w;u<=w;++u){b.put(u0+u,v0+v,g,b.vary(wood,u,v,g,4),Wood);if(std::abs(u)==w || std::abs(v)==L){b.put(u0+u,v0+v,g+1,wood,Wood);b.put(u0+u,v0+v,g+2,shade(wood,-10),Wood);}}
    }
}
// Cells of a ring (r0 <= d <= r1) about (u0,v0).
template<class F> void ring(int u0,int v0,float r0,float r1,F fn) {
    const int R=int(std::ceil(r1));
    for(int v=-R;v<=R;++v)for(int u=-R;u<=R;++u){const float d=dist(float(u),float(v));if(d>=r0 && d<=r1)fn(u0+u,v0+v,d);}
}
template<class F> void disc(int u0,int v0,float r,F fn){ring(u0,v0,-1.f,r,fn);}
// Is the cell free to build on (open, dry, not a lane through a region)? A region site keeps the lanes the way
// crosses: a cross of half width `lane` through its middle.
inline bool buildable(const Build &b,int u,int v,int lane=0) {
    if(!b.open(u,v) || b.wet(u,v))return false;
    if(lane>0 && (std::abs(u)<=lane || std::abs(v)<=lane))return false;
    return true;
}
// The wall behind a wall site is only known rock along its middle: fill the open cells of rows w-2..w across
// |u| <= half with the floor's rock (up to `high` over their ground) so a carving or window always has a face.
inline void wallMass(const Build &b,int w,int half,int high) {
    for(int v=w-2;v<=w;++v)for(int u=-half;u<=half;++u){
        if(dist(float(u),float(v))>float(b.r)+2.f)continue;   // the walk proof keeps everything past r+3 as it was
        const int g=b.ground(u,v);if(g<=-999 || b.wet(u,v))continue;
        const int top=std::min(g+high,b.roof(u,v)-1);
        for(int h=g+1;h<=top;++h)b.put(u,v,h,b.vary(b.main(),u,v,h,5),Rock);
    }
}
// How far back from the wall row w a room of half width `half` can be dug and still keep two blocks of rock
// round it (never breaking into another open place: no shortcut); at most `most`.
inline int rockDepth(const Build &b,int w,int half,int most) {
    for(int d=0;d<=most;++d)
        for(int u=-half-2;u<=half+2;++u)if(b.open(u,w-d-2))return std::max(0,d-1);
    return most;
}
// The radius of the open court round the site's middle (a built region's maze or a city's blocks stand round it):
// the largest disc at most `most` whose cells are four fifths open.
inline int openRadius(const Build &b,int most) {
    int best=4;
    for(int r=4;r<=most;r+=2){int all=0,open=0;
        ring(0,0,float(r-2),float(r),[&](int u,int v,float){++all;if(b.open(u,v))++open;});
        if(open*5<all*4)break;best=r;}
    return best;
}
// A spot on a ring at angle a (radians) and radius rr.
inline void polar(float a,float rr,int &u,int &v){u=int(std::lround(std::cos(a)*rr));v=int(std::lround(std::sin(a)*rr));}
}   // namespace kitB
#include "cube/poi/PoiBSalt.inl"
#include "cube/poi/PoiBRiver.inl"
#include "cube/poi/PoiBThorn.inl"
#include "cube/poi/PoiBGeode.inl"
#include "cube/poi/PoiBCrypt.inl"
#include "cube/poi/PoiBMagma.inl"
#include "cube/poi/PoiBFrost.inl"
#include "cube/poi/PoiBSunken.inl"
#include "cube/poi/PoiBFungal.inl"
inline Set setB(int look) {
    switch(look) {
    case 27:return {saltB::set,int(sizeof(saltB::set)/sizeof(*saltB::set))};
    case 28:return {riverB::set,int(sizeof(riverB::set)/sizeof(*riverB::set))};
    case 33:return {thornB::set,int(sizeof(thornB::set)/sizeof(*thornB::set))};
    case 34:return {geodeB::set,int(sizeof(geodeB::set)/sizeof(*geodeB::set))};
    case 35:return {cryptB::set,int(sizeof(cryptB::set)/sizeof(*cryptB::set))};
    case 44:return {magmaB::set,int(sizeof(magmaB::set)/sizeof(*magmaB::set))};
    case 45:return {frostB::set,int(sizeof(frostB::set)/sizeof(*frostB::set))};
    case 47:return {sunkenB::set,int(sizeof(sunkenB::set)/sizeof(*sunkenB::set))};
    case 49:return {fungalB::set,int(sizeof(fungalB::set)/sizeof(*fungalB::set))};
    default:return {};
    }
}
