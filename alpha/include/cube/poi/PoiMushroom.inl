// 2.2.224 points of interest: Mushroom Meadow (look 9). Included by poi/PoiFramework.inl inside
// caverns::landscape::poi. notes2222x\poi-framework.md (interface), notes2218\dungeons.md (the biome: wide violet
// meadows under giant glowing caps, spore drifts and puffball fields). Twenty authored places: five that take a whole
// region, seven set pieces, eight small finds. Every shape below is laid out by hand in the site's frame; b.hash only
// picks small speckles. Caps always stand on stalks that reach the ground, puffballs sit sunk into flattened ground.
namespace mushroom {
using T=unsigned char;
// ---- colours (the floor's own palette comes from b.main/second/accent/shine/dark) ----
inline Rgb cream(){return rgb(232,220,202);}      // stalks
inline Rgb capRed(){return rgb(198,60,72);}
inline Rgb capGold(){return rgb(224,158,60);}
inline Rgb capViolet(){return rgb(150,98,190);}
inline Rgb capPink(){return rgb(230,128,196);}
inline Rgb spotC(){return rgb(250,236,240);}
inline Rgb gillPink(){return rgb(244,150,226);}    // glowing gills: pink and violet, never yellow
inline Rgb gillViolet(){return rgb(186,130,246);}
inline Rgb myc(){return rgb(224,192,228);}         // mycelium
inline Rgb ruin(){return rgb(152,140,160);}        // old lilac-grey stone
inline Rgb bark(){return rgb(104,78,70);}
inline Rgb puffC(){return rgb(226,214,190);}
inline Rgb moss(const Build &b){return mix(b.second(),rgb(150,104,170),7);}

template<class F> inline void disc(int u0,int v0,float R,F fn){
    const int k=int(std::ceil(R));
    for(int v=-k;v<=k;++v)for(int u=-k;u<=k;++u){const float d=std::sqrt(float(u*u+v*v));if(d<=R+.01f)fn(u0+u,v0+v,d);}
}
inline bool dry(const Build &b,int u,int v){return b.ground(u,v)>-999 && !b.wet(u,v);}
// every cell of the disc open (nothing of the shape would sit in rock)
inline bool clearDisc(const Build &b,int u0,int v0,float R){bool ok=true;disc(u0,v0,R,[&](int u,int v,float){if(!b.open(u,v))ok=false;});return ok;}
inline int lowRoof(const Build &b,int u0,int v0,float R){int lo=999;disc(u0,v0,R,[&](int u,int v,float){const int r=b.roof(u,v);if(r>-999)lo=std::min(lo,r);});return lo;}
inline void box(const Build &b,int u0,int u1,int v0,int v1,int h0,int h1,Rgb c,T t=Built,int sp=5){
    for(int v=v0;v<=v1;++v)for(int u=u0;u<=u1;++u)for(int h=h0;h<=h1;++h)b.put(u,v,h,sp?b.vary(c,u,v,h,sp):c,t);
}
// a column from the cell's own ground up to top (a foundation that always reaches the floor)
inline void column(const Build &b,int u,int v,int top,Rgb c,T type=Built,int sp=4){
    const int g=b.ground(u,v);if(g<=-999)return;
    for(int h=g;h<=top;++h)b.put(u,v,h,sp?b.vary(c,u,v,h,sp):c,type);
}
// Gills run out from the stalk in lines: every other wedge round a big cap's underside is a darker furrow.
inline bool gillDark(int du,int dv,float R){const int n=std::max(8,int(R*2.2f))*2;
    return (int(std::floor((std::atan2(float(dv),float(du))+3.1416f)/6.2832f*float(n)))&1)!=0;}
// A cap whose underside (the gills) is the layer `under`, radius R, dome H high; its stalk (radius S) meets it.
inline void capAt(const Build &b,int u0,int v0,int under,float R,float S,Rgb skin,Rgb gill,bool glow,float H,bool spots){
    disc(u0,v0,R,[&](int u,int v,float d){
        if(d<=S+.5f)b.put(u,v,under,cream());
        else if(d>R-.9f)b.put(u,v,under,b.vary(skin,u,v,under,5));
        else if(R>=4.f && glow && gillDark(u-u0,v-v0,R))b.put(u,v,under,mix(gill,skin,9));   // the gills' furrows
        else b.put(u,v,under,gill,glow?Glow:Built);
        if(R>=3.f && d>R-.8f)b.put(u,v,under-1,b.vary(skin,u,v,under-1,5));   // the lip, hung from the rim
    });
    const int Hn=int(std::ceil(H));
    for(int z=1;z<=Hn;++z) {
        const float t=float(z)/(H+1.f),rr=R*std::sqrt(std::max(0.f,1.f-t*t));
        const float tn=float(z+1)/(H+1.f),rn=z<Hn?R*std::sqrt(std::max(0.f,1.f-tn*tn)):-1.f;
        disc(u0,v0,rr,[&](int u,int v,float d){
            Rgb c=b.vary(skin,u,v,under+z,5);
            if(spots && d>rn-.5f && b.hash(u*3+z,v*5-z,0x5b)%6u==0)c=spotC();
            b.put(u,v,under+z,c);
        });
    }
}
inline void toadstool(const Build &b,int u0,int v0,int top,float R,float S,Rgb skin,Rgb gill,bool glow=true,bool spots=false,float H=-1.f){
    if(H<0.f)H=std::max(1.f,R*.45f);
    disc(u0,v0,S,[&](int u,int v,float){column(b,u,v,top,cream(),Built,5);});
    capAt(b,u0,v0,top+1,R,S,skin,gill,glow,H,spots);
}
// a button mushroom: a stalk voxel and a cap voxel on the cell's ground
inline void button(const Build &b,int u,int v,Rgb c,bool glow){
    if(!dry(b,u,v))return;const int g=b.ground(u,v);
    b.put(u,v,g+1,cream());b.put(u,v,g+2,c,glow?Glow:Built);
}
// A tall toadstool on its own little levelled patch, sized to the roof and kept out of the rock. False: no room.
inline bool giant(const Build &b,int u,int v,int want,float R,float S,Rgb skin,Rgb gill,bool spots=false) {
    if(!dry(b,u,v))return false;
    while(R>=2.5f && !clearDisc(b,u,v,R+.5f))R-=1.f;
    if(R<2.5f)return false;
    const int sr=int(std::ceil(S))+1;
    const int g=b.middle(sr,u,v);
    const float H=std::max(1.f,R*.45f);
    const int top=std::min(g+want,lowRoof(b,u,v,R+.5f)-int(std::ceil(H))-3);
    if(top<g+5)return false;
    b.flatten(sr,g,2,u,v);
    toadstool(b,u,v,top,R,S,skin,gill,true,spots,H);
    return true;
}
// A bracket (shelf) fungus: a half disc out of a column or wall at (u0,v0) toward (du,dv), gills glowing beneath.
inline void bracket(const Build &b,int u0,int v0,int h,float du,float dv,float R,Rgb skin,Rgb gill) {
    disc(u0,v0,R,[&](int u,int v,float d){
        const float a=float(u-u0)*du+float(v-v0)*dv;
        if(a<-.35f*d)return;
        b.put(u,v,h,b.vary(skin,u,v,h,5));
        if(d>=1.f && d<=R-1.f)b.put(u,v,h-1,gill,Glow);
    });
}
// A puffball sunk into level ground at g: speckled, a few soft glowing pores near its crown.
inline void puffball(const Build &b,int u0,int v0,int g,float R,Rgb c,bool pores) {
    const float zc=float(g)+R*.7f;
    b.blob(float(u0),float(v0),zc,R,R,R*.92f,[&](int u,int v,int h,Rgb &col,T &t){
        if(h<g-1)return false;
        col=b.vary(c,u,v,h,6);
        const unsigned q=b.hash(u*7+h,v*11-h,0x9f)%19u;
        if(q==0)col=shade(c,-36);
        else if(pores && q==1 && float(h)>zc+R*.3f){col=gillPink();t=Glow;}
        return true;
    });
}
// a hollow puffball shell (a burst husk when `cut` is under its crown)
inline void husk(const Build &b,int u0,int v0,int g,float R,Rgb c,float cut) {
    const float zc=float(g)+R*.6f;
    b.blob(float(u0),float(v0),zc,R,R,R*.92f,[&](int u,int v,int h,Rgb &col,T &){
        const float x=float(u-u0)/R,y=float(v-v0)/R,z=(float(h)-zc)/(R*.92f);
        if(x*x+y*y+z*z<std::pow(1.f-1.3f/R,2.f))return false;
        if(h<g)return false;
        if(float(h)>zc+cut+float(b.hash(u,v,0x31)%3u))return false;   // the torn rim
        col=b.vary(shade(c,-12),u,v,h,6);return true;
    });
}
// inlay the floor (the cell's top block)
inline void inlay(const Build &b,int u,int v,Rgb c,T t=Built){if(dry(b,u,v))b.put(u,v,b.ground(u,v),c,t);}
// A cream-walled cap-house: a round wall `wr` with a doorway toward (du,dv), a cap roof with glowing gills inside.
// Returns its floor. door: 0 open doorway, 1 a door voxel fill (opened by the site's puzzle).
inline int capHouse(const Build &b,int u0,int v0,float wr,float du,float dv,Rgb skin,int g,int door,int wallH=4) {
    const float L=std::max(.01f,std::hypot(du,dv));du/=L;dv/=L;
    b.flatten(int(wr)+1,g,3,u0,v0);
    disc(u0,v0,wr+.5f,[&](int u,int v,float d){
        if(d<wr-.5f)return;
        const float cu=float(u-u0)/std::max(.1f,d),cv=float(v-v0)/std::max(.1f,d);
        const float face=cu*du+cv*dv;
        const bool gap=face>(wr<3.5f?.8f:.88f);
        for(int h=g+1;h<=g+wallH;++h) {
            if(gap && h<g+wallH){if(door)b.door(u,v,h,shade(skin,-30));continue;}
            if(h==g+wallH-1 && face<-.9f){b.glow(u,v,h,gillPink());continue;}   // a little window at the back
            b.put(u,v,h,b.vary(cream(),u,v,h,5));
        }
    });
    capAt(b,u0,v0,g+wallH+1,wr+2.f,0.f,skin,gillPink(),true,std::max(2.f,wr*.6f),true);
    return g;
}
// An oval room dug back into the wall behind a FitWall site: the floor in front levelled to g, a corridor (|u|<=1)
// `corr` deep from the wall's face (b.wall), then the room (half-widths ru, rv), `height` high. Dug from the face inward so
// each new cell takes its roof from the one before. Returns the room's middle (v).
inline int wallRoom(const Build &b,int g,int ru,int rv,int corr,int height) {
    const int w=b.wall;
    for(int v=w+1;v<=0;++v)for(int u=-1;u<=1;++u){if(b.open(u,v))b.level(u,v,g);else b.dig(u,v,g,g+5);}
    for(int v=w;v>w-corr;--v)for(int u=-1;u<=1;++u)b.dig(u,v,g,g+5);
    const int cv=w-corr-rv;
    for(int v=cv+rv;v>=cv-rv;--v)for(int u=-ru;u<=ru;++u)
        if(float(u*u)/float(ru*ru)+float((v-cv)*(v-cv))/float(rv*rv)<=1.15f)b.dig(u,v,g,g+height);
    return cv;
}
// When the rock does not suit a dug room (too deep to stay inside the site's frame, or not solid), the builder turns
// the site down: an open chest walled in to the roof fails the walk proof, and the framework takes the whole site
// back (cells, voxels, fixtures) and tries another. (There is no Build::reject; this has the same effect.)
inline void refuse(const Build &b) {
    for(int v=-2;v<=2;++v)for(int u=-2;u<=2;++u){const int g=b.ground(u,v);if(g>-999)b.stack(u,v,g,b.roof(u,v),ruin());}
    b.chest(0,0,0);
}
// ======================================================================================================= LARGE
// L1 The Capwood Nave: rows of towering glowing caps meet over a carpeted aisle; a great cap ends it like an apse.
const wchar_t *const naveTexts[]={L"Read the altar stone",L"Go softly under the caps, for they are listening."};
inline void nave(Build &b) {
    const int R=b.r;
    const int v0=int(float(R)*.5f),v1=-int(float(R)*.45f);
    int row=0;
    for(int v=v0;v>=v1;v-=9,++row) {
        for(int s=-1;s<=1;s+=2) {
            const bool vi=((row+(s>0?1:0))&1)!=0;
            giant(b,s*10,v,14+(row%2)*2,6.5f,1.6f,vi?capViolet():capPink(),vi?gillPink():gillViolet());
            giant(b,s*20,v-4,9+((row*3+s+3)%4),4.5f,1.2f,(row&1)?capRed():capGold(),gillPink(),true);
        }
        for(int s=-1;s<=1;s+=2)for(int dv=0;dv<9;dv+=3)button(b,s*5,v-dv,((dv/3)&1)?gillPink():gillViolet(),true);
    }
    // the aisle's spore carpet
    const Rgb carpet=moss(b);
    for(int v=v1-6;v<=v0+4;++v)for(int u=-3;u<=3;++u){if(std::abs(u)==3 && (v&1))continue;inlay(b,u,v,b.vary(std::abs(u)==3?shade(carpet,22):carpet,u,v,0,4));}
    // the apse: one great cap, an altar before it
    const int va=-int(float(R)*.72f);
    giant(b,0,va,18,9.f,2.4f,capViolet(),gillPink(),true);
    const int ga=b.ground(0,va+7);
    if(ga>-999){box(b,-2,2,va+6,va+7,ga+1,ga+1,ruin());b.read(-3,va+8,45,0);b.chest(0,va+5,1);}
}
// L2 The Puffmother's Hollow: a ring of giant puffballs round a trampled floor, burst husks, the champion's nest.
const wchar_t *const puffTexts[]={L"Read the scratched stone",L"The big one breathes out her children when she is hurt."};
inline void puffmother(Build &b) {
    const int R=b.r,g=b.middle(R/3);
    b.flatten(int(float(R)*.42f),g,6);
    for(int k=0;k<12;++k) {
        const float a=float(k)*.5236f+.26f;
        const int u=int(std::lround(std::cos(a)*float(R)*.62f)),v=int(std::lround(std::sin(a)*float(R)*.62f));
        if(std::abs(u)<8)continue;   // the way in and out stays open
        const float pr=3.f+2.5f*b.frac(k,1);
        if(!clearDisc(b,u,v,pr+1.f))continue;
        const int gg=b.middle(int(pr),u,v);
        if(lowRoof(b,u,v,pr)-gg<int(pr*1.8f)+3)continue;
        b.flatten(int(pr)+1,gg,2,u,v);
        puffball(b,u,v,gg,pr,(k&1)?puffC():mix(puffC(),capPink(),4),true);
    }
    // burst husks where her brood broke out
    for(int k=0;k<5;++k) {
        const float a=float(k)*1.2566f+.7f;
        const int u=int(std::lround(std::cos(a)*float(R)*.33f)),v=int(std::lround(std::sin(a)*float(R)*.33f));
        if(std::abs(u)<4 || !clearDisc(b,u,v,3.f))continue;
        const int gg=b.ground(u,v);husk(b,u,v,gg,2.6f,puffC(),.4f);
    }
    // trampled rings of spore dust
    const Rgb dust=mix(b.shine(),myc(),10);
    for(int v=-R;v<=R;++v)for(int u=-R;u<=R;++u) {
        const float d=std::sqrt(float(u*u+v*v));
        if((d>8.f && d<9.f) || (d>15.f && d<16.f && ((u+v)&3)!=0))inlay(b,u,v,b.vary(dust,u,v,0,5));
    }
    // her nest at the back: a low ring of mycelium round a great chest
    const int nv=-int(float(R)*.4f),ng=b.ground(0,nv);
    if(ng>-999) {
        disc(0,nv,3.6f,[&](int u,int v,float d){
            if(d<2.6f){inlay(b,u,v,b.vary(myc(),u,v,0,6));return;}
            if(v>nv+2 && std::abs(u)<=1)return;
            const int gg=b.ground(u,v);if(gg>-999)b.put(u,v,gg+1,b.vary(myc(),u,v,gg+1,6));
        });
        for(int k=0;k<6;++k){const float a=float(k)*1.047f;button(b,int(std::lround(std::cos(a)*5.f)),nv+int(std::lround(std::sin(a)*5.f)),gillPink(),true);}
        b.chest(0,nv,2);
    }
    b.read(-5,int(float(R)*.5f),45,0);
    b.guard(0,-4,2);
}
// L3 The Sporehall Ruin: a roofless hall overgrown with shelf fungus; three painted caps wake its vault in order.
const wchar_t *const hallTexts[]={L"Tap the red cap",L"Tap the gold cap",L"Tap the violet cap",
    L"Read the faded inscription",L"Gold to wake the hall, red to warm it, and violet to close its eyes."};
inline void hall(Build &b) {
    const int R=b.r;
    // The hall's footprint must lie on open floor (no wall stuck in rock): slide it from the back toward the middle
    // until its vault is wholly open and its hall nearly so.
    int hc=-999;
    for(int k=0;k<9 && hc==-999;++k) {
        const int c=-int(float(R)*.3f)+k*3;
        bool ok=true;int miss=0;
        for(int v=c-14;v<=c+9 && ok;++v)for(int u=-12;u<=12;++u)if(!b.open(u,v)){
            if(std::abs(u)<=4 && v<=c-7){ok=false;break;}
            ++miss;}
        if(ok && miss<=12)hc=c;
    }
    if(hc==-999){refuse(b);return;}
    const int gh=b.middle(8,0,hc);
    b.flatten(14,gh,4,0,hc);
    const Rgb st=ruin();
    // flagstones and moss inside
    for(int v=hc-7;v<=hc+7;++v)for(int u=-10;u<=10;++u) {
        const unsigned q=b.hash(u/2,(v-hc)/2,0x44)%5u;
        inlay(b,u,v,q==0?b.vary(moss(b),u,v,0,5):b.vary(shade(st,((u/2+v/2)&1)?-10:6),u,v,0,3));
    }
    // the broken walls: gaps on every side so the way passes through
    auto wallAt=[&](int u,int v,int hi){const int g=b.ground(u,v);if(g<=-999)return;for(int h=g+1;h<=hi;++h)b.put(u,v,h,b.vary(st,u,v,h,6));};
    auto jag=[&](int u,int v){return gh+2+int(b.hash(u/2,v/2,0x77)%5u);};
    for(int u=-11;u<=11;++u) {
        if(std::abs(u)>3)wallAt(u,hc+8,jag(u,hc+8));                                          // the front, a wide entrance
        if(std::abs(u)>3 && (std::abs(u)<6 || std::abs(u)>8))wallAt(u,hc-8,jag(u,hc-8));       // the back, gaps beside the vault
    }
    for(int v=hc-8;v<=hc+8;++v)if(std::abs(v-hc)>1)for(int s=-1;s<=1;s+=2)wallAt(s*11,v,jag(s*11,v));
    // fallen blocks
    for(int k=0;k<7;++k){const int u=int(b.hash(k,1,0x12)%25u)-12,v=hc+int(b.hash(k,2,0x12)%21u)-10;if(std::abs(u)<4)continue;const int g=b.ground(u,v);if(g>-999)b.put(u,v,g+1,b.vary(st,u,v,g+1,8));}
    // the vault behind the back wall
    for(int v=hc-13;v<=hc-8;++v)for(int u=-3;u<=3;++u) {
        const bool edge=std::abs(u)==3 || v==hc-13 || v==hc-8;
        if(!edge)continue;
        const int g=b.ground(u,v);if(g<=-999)continue;
        for(int h=g+1;h<=gh+5;++h) {
            if(v==hc-8 && std::abs(u)<=1 && h<=gh+3){b.door(u,v,h,shade(st,-24));continue;}
            b.put(u,v,h,b.vary(st,u,v,h,5));
        }
    }
    box(b,-3,3,hc-13,hc-8,gh+6,gh+6,shade(st,-8));
    for(int u=-2;u<=2;++u)b.put(u,hc-13,gh+7,b.vary(moss(b),u,hc-13,gh+7,6));
    toadstool(b,2,hc-12,gh+7,2.2f,0.f,capPink(),gillViolet(),true,false,1.3f);   // a cap grown from the vault's roof
    b.chest(0,hc-11,2,Locked);
    // columns wrapped in shelf fungus
    for(int s=-1;s<=1;s+=2)for(int k=0;k<2;++k) {
        const int u=s*8,v=hc+(k?4:-5),g=b.ground(u,v);if(g<=-999)continue;
        const int top=g+(k?9:5);
        b.pillar(u,v,g,top,1.f,st,Built,6);
        bracket(b,u,v,g+3,float(-s),0.f,2.2f,capGold(),gillPink());
        bracket(b,u,v,g+(k?7:5),0.f,k?1.f:-1.f,2.f,capRed(),gillViolet());
    }
    for(int s=-1;s<=1;s+=2){const int g=b.ground(s*11,hc+5);if(g>-999)bracket(b,s*10,hc+5,std::min(g+4,jag(s*11,hc+5)),float(-s),0.f,2.4f,capViolet(),gillPink());}
    // the three caps (left violet, middle red, right gold) and their tapping stones
    const Rgb skins[3]={capViolet(),capRed(),capGold()};const int slots[3]={2,0,1};
    for(int k=0;k<3;++k) {
        const int u=-5+k*5,v=hc-3,g=b.ground(u,v);if(g<=-999)continue;
        toadstool(b,u,v,g+3,2.1f,0.f,skins[k],gillPink(),true,k==1,1.5f);
        b.part(u,v+2,slots[k],45,slots[k]);
    }
    b.read(-5,hc+10,45,3);
    // the meadow takes the ruin back: great caps over its corners
    giant(b,-17,hc-11,13,6.f,1.4f,capPink(),gillViolet(),false);
    giant(b,17,hc+12,11,5.f,1.2f,capRed(),gillPink(),true);
    giant(b,18,hc-9,9,4.f,1.f,capGold(),gillPink(),true);
    for(int k=0;k<10;++k){const int u=-11+int(b.hash(k,5,0x19)%23u),v=hc+((k&1)?9:-9);button(b,u,v,(k%3)?capRed():gillPink(),(k%3)==0);}
}
// L4 The Capling Village: cap-houses round a green with a lamp-cap, little garden rows of buttons, the elder's house.
inline void village(Build &b) {
    const int R=b.r,g=b.middle(8);
    b.flatten(9,g,6);
    const Rgb skins[4]={capRed(),capViolet(),capGold(),capPink()};
    struct Placed{int u,v;float r;};std::vector<Placed> placed;
    auto house=[&](int u,int v,float wr,Rgb skin,int wallH)->bool{
        for(const auto &q:placed)if(std::hypot(float(u-q.u),float(v-q.v))<wr+q.r+5.f)return false;
        if(!clearDisc(b,u,v,wr+2.5f) || !dry(b,u,v))return false;
        const int gg=b.middle(int(wr),u,v);
        if(lowRoof(b,u,v,wr+2.f)-gg<wallH+int(wr*.6f)+6)return false;
        capHouse(b,u,v,wr,-float(u),-float(v),skin,gg,0,wallH);
        placed.push_back({u,v,wr+2.f});return true;};
    // the elder's house at the back (or wherever there is room), its keepsake inside
    bool elder=false;
    const float ec[4][2]={{0.f,-.66f},{0.f,-.54f},{-.6f,-.3f},{.6f,-.3f}};
    for(int k=0;k<4 && !elder;++k){const int u=int(ec[k][0]*float(R)),v=int(ec[k][1]*float(R));
        if(house(u,v,5.f,capViolet(),5)){elder=true;b.chest(u,v,1);}}
    // houses round the green, each with a garden of button caps
    for(int k=0;k<4;++k) {
        const float a=.785f+float(k)*1.5708f;
        const int u=int(std::lround(std::cos(a)*float(R)*.42f)),v=int(std::lround(std::sin(a)*float(R)*.42f));
        const float wr=3.5f+float(k&1)*.5f;
        if(!house(u,v,wr,skins[k],4))continue;
        if(!elder){b.chest(u,v,1);elder=true;}
        const int gu=u+(u>0?-1:1)*int(wr+3.f),gv=v;
        for(int r=0;r<3;++r)for(int c=0;c<4;++c){const int pu=gu+(c-2)*(u>0?-1:1),pv=gv-3+r*2;
            inlay(b,pu,pv,b.vary(b.dark(),pu,pv,0,4));if(((r+c)&1)==0)button(b,pu,pv,skins[(k+r)&3],false);}
    }
    // little houses further out
    const float outer[5]={.35f,2.79f,3.49f,5.93f,1.2f};
    for(int k=0;k<5;++k){const int u=int(std::lround(std::cos(outer[k])*float(R)*.72f)),v=int(std::lround(std::sin(outer[k])*float(R)*.72f));
        house(u,v,2.6f,skins[(k+2)&3],3);}
    // the green: a fairy ring and a lamp-cap
    for(int k=0;k<14;++k){const float a=float(k)*.4488f;button(b,int(std::lround(std::cos(a)*6.5f)),int(std::lround(std::sin(a)*6.5f)),(k&1)?gillPink():gillViolet(),true);}
    {const int gg=b.ground(3,-2);if(gg>-999 && lowRoof(b,3,-2,2.f)-gg>12){column(b,3,-2,gg+6,cream());capAt(b,3,-2,gg+7,1.8f,0.f,gillPink(),gillViolet(),true,1.2f,false);}}
    b.scenery(-3,2,45);
    b.guard(-int(float(R)*.3f),0,0);
    b.guard(int(float(R)*.3f),-int(float(R)*.2f),0);
}
// L5 The Mycelium Heart: a hollow mound of living threads with a glowing heart inside, its veins lit across the floor.
inline void heart(Build &b) {
    const int R=b.r,g=b.middle(8);
    b.flatten(15,g,6);
    const float s=std::clamp(float(lowRoof(b,0,0,14.f)-g-2)/10.f,.7f,1.f);
    const float A=13.5f*s,C=10.f*s,Ai=11.f*s,Ci=8.4f*s;
    const float zc=float(g)-1.f;
    b.blob(0.f,0.f,zc,A,A,C,[&](int u,int v,int h,Rgb &c,T &t){
        if(h<=g)return false;
        const float x=float(u)/Ai,y=float(v)/Ai,z=(float(h)-zc)/Ci;
        if(x*x+y*y+z*z<1.f)return false;                                   // the chamber
        if(std::abs(u)<=1 && h<=g+3)return false;                          // the passage through, front to back
        if(std::abs(v)<=1 && h<=g+3)return false;                          // and side to side
        c=b.vary(myc(),u,v,h,7);
        const float ang=std::atan2(float(v),float(u));
        if(std::fabs(std::sin(ang*6.f+float(h)*.45f))<.1f){c=gillPink();t=Glow;}   // its veins
        else if(b.hash(u*3+h,v,0x5e)%5u==0)c=mix(myc(),capViolet(),4);
        return true;
    });
    // the heart on a knot of threads
    disc(0,0,1.3f,[&](int u,int v,float){column(b,u,v,g+2,myc(),Built,6);});
    b.blob(0.f,0.f,float(g+4),1.8f,1.8f,2.f,[&](int u,int v,int h,Rgb &c,T &t){c=((u+v+h)&1)?gillPink():mix(gillPink(),gillViolet(),8);t=Glow;return true;});
    disc(0,0,Ai-1.f,[&](int u,int v,float d){if(d>2.f && ((u*3+v*5+64)%7)==0)inlay(b,u,v,mix(myc(),gillPink(),5),Glow);});
    b.scenery(3,3,46);
    b.chest(-5,-4,1);
    // the threads out across the floor
    for(int k=0;k<12;++k) {
        const float a=float(k)*.5236f+.2f;
        const float ca=std::cos(a),sa=std::sin(a);
        for(float t=A+1.f;t<float(R)*.85f;t+=.7f) {
            const float w=std::sin(t*.3f+float(k))*1.6f;
            const int u=int(std::lround(ca*t-sa*w)),v=int(std::lround(sa*t+ca*w));
            inlay(b,u,v,(int(t)%5==0)?gillPink():mix(myc(),gillPink(),6),(int(t)%5==0)?Glow:Built);
            if(int(t*10.f)%60==0)button(b,u+((k&1)?1:-1),v,(k&1)?capViolet():gillViolet(),(k&1)==0);
        }
    }
    // small caps sprouting round its foot
    for(int k=0;k<9;++k){const float a=float(k)*.698f+.35f;const int u=int(std::lround(std::cos(a)*(A+2.f))),v=int(std::lround(std::sin(a)*(A+2.f)));
        if(std::abs(u)<=2 || std::abs(v)<=2)continue;const int gg=b.ground(u,v);if(gg>-999)toadstool(b,u,v,gg+2+(k%3),1.5f,0.f,(k&1)?capViolet():capPink(),gillPink(),true,false,1.f);}
}
// ====================================================================================================== MEDIUM
// M1 The Painted Ring: four coloured caps in a fairy ring; tapped in the rhyme's order, the little cap-house opens.
const wchar_t *const ringTexts[]={L"Tap the red cap",L"Tap the gold cap",L"Tap the violet cap",L"Tap the pink cap",
    L"Read the ring-keeper's rhyme",L"Red for the fire, then pink for the dawn, gold for the noon, and violet to sleep."};
inline void ring(Build &b) {
    const int g=b.middle(9);b.flatten(9,g,4);
    // the fairy ring itself
    for(int k=0;k<24;++k){const float a=float(k)*.2618f;const int u=int(std::lround(std::cos(a)*8.6f)),v=int(std::lround(std::sin(a)*8.6f));
        if(v>6 && std::abs(u)<=2)continue;button(b,u,v,(k&1)?gillPink():spotC(),(k&1)!=0);}
    disc(0,0,8.f,[&](int u,int v,float d){if(d>7.4f)inlay(b,u,v,b.vary(moss(b),u,v,0,4));});
    // the cap-house vault at the back
    capHouse(b,0,-5,2.6f,0.f,1.f,capViolet(),g,1,3);
    b.chest(0,-5,2,Locked);
    // the four caps on an arc in front of it: red, gold, violet, pink round from the right
    const float ang[4]={.35f,1.13f,2.01f,2.79f};
    const Rgb skins[4]={capRed(),capGold(),capViolet(),capPink()};
    for(int k=0;k<4;++k) {
        const int u=int(std::lround(std::cos(ang[k])*6.f)),v=int(std::lround(std::sin(ang[k])*6.f));
        toadstool(b,u,v,g+3+(k&1),1.9f,0.f,skins[k],gillPink(),true,k==0,1.4f);
        b.part(int(std::lround(std::cos(ang[k])*3.4f)),int(std::lround(std::sin(ang[k])*3.4f)),k,45,k);
    }
    b.read(0,0,45,4);
}
// M2 The Spore Pool: a still round pool lit pink from its bed, caps leaning over its rim.
inline void pool(Build &b) {
    const int g=b.middle(8);b.flatten(8,g,4);
    disc(0,0,4.6f,[&](int u,int v,float d){b.pool(u,v,g,2);if(d<3.6f)b.glow(u,v,g-2,((u+v)&1)?gillPink():gillViolet());});
    disc(0,0,5.7f,[&](int u,int v,float d){if(d>4.6f)inlay(b,u,v,b.vary(myc(),u,v,0,6));});
    const float ang[4]={.5f,1.9f,3.5f,5.2f};const int hs[4]={6,4,7,5};const float rs[4]={3.f,2.2f,3.4f,2.4f};
    const Rgb skins[4]={capViolet(),capPink(),capViolet(),capRed()};
    for(int k=0;k<4;++k){const int u=int(std::lround(std::cos(ang[k])*6.6f)),v=int(std::lround(std::sin(ang[k])*6.6f));
        const int gg=b.ground(u,v);if(gg<=-999)continue;toadstool(b,u,v,gg+hs[k],rs[k],.7f,skins[k],k&1?gillViolet():gillPink(),true,k==3);}
    for(int k=0;k<9;++k){const float a=float(k)*.698f+.2f;button(b,int(std::lround(std::cos(a)*5.3f)),int(std::lround(std::sin(a)*5.3f)),gillPink(),true);}
    b.scenery(0,6,46);
}
// M3 The Fallen Giant: a great mushroom fallen against the floor, its cap's rim in the moss, gills glowing overhead.
inline void fallen(Build &b) {
    const int g=b.middle(9);b.flatten(9,g,4);
    // The cap leans back (-v) with its rim in the moss; its gills face the way in, a glowing roof over the stalk,
    // which runs down toward the front (+v) to the root ball it tore out of the floor.
    const float th=.7f,ct=std::cos(th),stn=std::sin(th);
    float Rc=8.f;const float H=3.4f;
    const int roof=lowRoof(b,0,-2,9.f);
    while(Rc>4.5f && float(g)+2.f*Rc*ct+H*stn+2.f>float(roof-2))Rc-=.5f;
    const float Cv=-2.f,Ch=float(g)+Rc*ct+.6f;
    const int span=int(Rc+H+2.f);
    for(int h=g;h<=int(Ch+Rc+H)+1;++h)for(int v=int(Cv)-span;v<=int(Cv)+span;++v)for(int u=-span;u<=span;++u) {
        const float pu=float(u),pv=float(v)-Cv,ph=float(h)-Ch;
        const float along=-pv*ct+ph*stn;
        const float r=std::sqrt(std::max(0.f,pu*pu+pv*pv+ph*ph-along*along));
        if(r>Rc+.3f || h<=b.ground(u,v))continue;
        const float dome=H*std::sqrt(std::max(0.f,1.f-(r/(Rc+.5f))*(r/(Rc+.5f))));
        if(along>=0.f && along<=dome+.3f){Rgb c=b.vary(capRed(),u,v,h,6);if(b.hash(u*5+h,v*3,0x61)%7u==0)c=spotC();b.put(u,v,h,c);}
        else if(along<0.f && along>=-1.4f){
            if(r<=1.8f)b.put(u,v,h,cream());else if(r>Rc-.7f)b.put(u,v,h,b.vary(capRed(),u,v,h,6));
            else if(gillDark(int(std::lround(pu*2.f)),int(std::lround((pv*stn+ph*ct)*2.f)),Rc))b.put(u,v,h,mix(gillPink(),capRed(),9));
            else b.glow(u,v,h,gillPink());}
    }
    // the stalk
    float fv=Cv;
    for(float t=1.f;t<30.f;t+=.5f) {
        const float sv=Cv+t*ct,sh=Ch-t*stn;
        if(sh<float(g)-1.f)break;
        fv=sv;
        for(int du=-2;du<=2;++du)for(int dh=-2;dh<=2;++dh)for(int dv=-1;dv<=1;++dv){
            if(float(du*du+dh*dh)>3.4f)continue;
            const int v=int(std::lround(sv))+dv,h=int(std::lround(sh))+dh;if(h<=b.ground(du,v))continue;
            b.put(du,v,h,b.vary(cream(),du,v,h,5));
        }
    }
    // the root ball where it tore out of the meadow
    b.blob(0.f,fv+1.f,float(g)+.5f,2.8f,2.6f,2.f,[&](int u,int v,int h,Rgb &c,T &){if(h<=b.ground(u,v))return false;c=(b.hash(u,v+h,0x29)%4u)?b.vary(b.dark(),u,v,h,6):myc();return true;});
    b.chest(3,int(Cv)+2,1);
    b.scenery(-3,int(Cv)+4,45);
    button(b,-6,-1,gillPink(),true);button(b,5,5,capRed(),false);button(b,6,-4,capRed(),false);
}
// M4 The Swallowed Statue: an old stone figure sunk to the waist in mycelium, a cap on its head and one in its hand.
inline void statue(Build &b) {
    const int g=b.middle(6);b.flatten(6,g,4);
    const Rgb st=mix(ruin(),b.second(),3);
    box(b,-2,-1,-2,-1,g,g+4,st);box(b,1,2,-2,-1,g,g+4,st);           // legs
    box(b,-2,2,-2,-1,g+5,g+8,st);box(b,-3,3,-2,-1,g+9,g+9,st);        // body and shoulders
    box(b,-3,-3,-2,-1,g+5,g+8,st);                                    // the arm at its side
    box(b,3,3,-1,-1,g+6,g+8,st);box(b,3,3,0,2,g+6,g+6,st);           // the arm held out
    box(b,-1,1,-2,0,g+10,g+12,st);                                    // the head
    b.put(-1,0,g+11,b.dark());b.put(1,0,g+11,b.dark());
    capAt(b,0,-1,g+13,2.6f,0.f,capViolet(),gillPink(),true,1.6f,true);      // its hat
    b.put(3,2,g+7,cream());capAt(b,3,2,g+8,1.2f,0.f,capRed(),gillPink(),true,1.f,false);   // the cap in its hand
    // the mycelium that swallowed it
    auto mass=[&](float u0,float v0,float a,float bb,float c){b.blob(u0,v0,float(g)+.5f,a,bb,c,[&](int u,int v,int h,Rgb &col,T &t){
        if(h<=b.ground(u,v))return false;col=b.vary(myc(),u,v,h,7);
        if(b.hash(u*3+h,v*7,0x3c)%9u==0){col=gillPink();t=Glow;}return true;});};
    mass(0.f,-1.5f,4.6f,4.f,5.f);mass(-3.f,1.f,2.6f,2.4f,2.6f);mass(3.f,-3.f,2.2f,2.2f,2.f);
    bracket(b,-3,-2,g+8,-1.f,0.f,2.2f,capGold(),gillPink());
    bracket(b,0,-2,g+7,0.f,-1.f,2.4f,capViolet(),gillViolet());
    b.scenery(-2,4,45);
    b.chest(4,-4,0);
}
// M5 The Elder's Hoard: a rotted stump crowned with caps, roots round a heap of gold, and the Mycelium Elder keeping it.
inline void hoard(Build &b) {
    const int g=b.middle(8);b.flatten(8,g,4);
    const int su=0,sv=-3;
    disc(su,sv,3.3f,[&](int u,int v,float d){for(int h=g;h<=g+5;++h)b.put(u,v,h,(h==g+5 && d<2.6f)?b.vary(rgb(150,116,96),u,v,h,4):b.vary(bark(),u,v,h,6));});
    for(int k=0;k<6;++k){const float a=float(k)*1.047f+.3f;
        for(int t=3;t<=6;++t){const int u=su+int(std::lround(std::cos(a)*float(t))),v=sv+int(std::lround(std::sin(a)*float(t)));
            const int gg=b.ground(u,v);if(gg<=-999)continue;b.put(u,v,gg+1,b.vary(t<5?bark():myc(),u,v,gg+1,5));if(t==3)b.put(u,v,gg+2,b.vary(bark(),u,v,gg+2,5));}}
    // caps on the stump
    toadstool(b,su-1,sv-1,g+8,2.6f,.6f,capRed(),gillPink(),true,true);   // its stalk stands on the stump top
    {const int uu=su+2,vv=sv+1;column(b,uu,vv,g+7,cream());capAt(b,uu,vv,g+8,1.8f,0.f,capGold(),gillViolet(),true,1.2f,false);}
    bracket(b,su-3,sv,g+3,-1.f,0.f,2.2f,capViolet(),gillPink());
    bracket(b,su+3,sv-1,g+4,1.f,0.f,2.f,capPink(),gillViolet());
    // the hoard heap
    const Rgb gold=rgb(230,186,72);
    b.blob(-1.f,2.f,float(g),2.4f,1.8f,1.6f,[&](int u,int v,int h,Rgb &c,T &){if(h<=b.ground(u,v))return false;c=(b.hash(u,v,h)%5u)?b.vary(gold,u,v,h,10):rgb(246,214,120);return true;});
    b.chest(2,2,1);
    b.guard(0,5,1);
}
// M6 The Forager's Camp: a sagging tent, a cold fire ring, a drying rack of caps; the forager is long gone.
const wchar_t *const campTexts[]={L"Read the forager's journal",L"The violet ones sell best in town. The big caps hum when I cut them, and by morning they have grown back.",
    L"Look in the basket",L"Dried caps, every one of them pushing out fresh gills again."};
inline void camp(Build &b) {
    const int g=b.middle(7);b.flatten(7,g,4);
    const Rgb canvas=rgb(190,160,120),stripe=rgb(170,96,92),wood=rgb(112,84,62);
    // the tent: low walls and a steep roof along v, its open end to the front, striped canvas
    const int tu=-3;
    for(int v=-6;v<=-1;++v) {
        const Rgb c=((v&1)?canvas:stripe);
        for(int s=-1;s<=1;s+=2){b.put(tu+s*3,v,g+1,b.vary(c,tu+s*3,v,g+1,4),Wood);b.put(tu+s*3,v,g+2,b.vary(c,tu+s*3,v,g+2,4),Wood);
            b.put(tu+s*2,v,g+3,b.vary(c,tu+s*2,v,g+3,4),Wood);b.put(tu+s*1,v,g+4,b.vary(c,tu+s,v,g+4,4),Wood);}
        b.put(tu,v,g+5,wood,Wood);
    }
    for(int u=tu-2;u<=tu+2;++u)for(int h=g+1;h<=g+4;++h)if(std::abs(u-tu)<=(h<=g+2?2:h==g+3?1:0))b.put(u,-6,h,b.vary(canvas,u,-6,h,4),Wood);
    for(int h=g+1;h<=g+5;++h)b.put(tu,0,h,wood,Wood);              // the front pole
    b.put(tu,-1,g+5,wood,Wood);
    for(int v=-5;v<=-2;++v)inlay(b,tu,v,rgb(120,70,80));            // a bedroll
    b.put(tu-1,-6,g+6,cream());b.put(tu-1,-6,g+7,capViolet());     // caps already sprouting on the canvas
    b.put(tu,-3,g+6,cream());b.put(tu,-3,g+7,gillPink(),Glow);
    b.read(tu,-4,30,0);
    // the fire ring, long cold
    disc(3,1,1.6f,[&](int u,int v,float d){if(d>1.f){const int gg=b.ground(u,v);if(gg>-999)b.put(u,v,gg+1,b.vary(rgb(120,112,120),u,v,gg+1,8));}else inlay(b,u,v,rgb(58,52,56));});
    b.put(3,1,g+1,rgb(70,54,44),Wood);b.put(2,1,g+1,rgb(60,46,40),Wood);
    // the drying rack, caps strung under its bar
    for(int h=g+1;h<=g+4;++h){b.put(1,-5,h,wood,Wood);b.put(6,-5,h,wood,Wood);}
    for(int u=1;u<=6;++u)b.put(u,-5,g+5,wood,Wood);
    for(int u=2;u<=5;++u){b.put(u,-5,g+4,(u&1)?rgb(160,104,74):rgb(130,96,120));if(u!=4)b.put(u,-5,g+3,(u&1)?rgb(150,98,70):rgb(140,100,130));}
    // a crate and a woven basket heaped with caps
    box(b,5,6,-2,-1,g+1,g+1,wood,Wood,6);b.put(5,-2,g+2,wood,Wood);
    disc(-1,3,1.5f,[&](int u,int v,float d){if(d>.9f){const int gg=b.ground(u,v);if(gg>-999)b.put(u,v,gg+1,b.vary(rgb(150,116,74),u,v,gg+1,6),Wood);}});
    b.put(-1,3,g+1,capViolet());b.put(-1,3,g+2,capViolet());b.put(-2,3,g+2,capRed());b.put(0,3,g+2,capGold());
    b.scenery(-1,5,27);
    b.chest(5,3,0);
}
// M7 The Spore Geysers: three breathing puffballs; squeezed together quickly, the great puffball vault splits open.
const wchar_t *const geyserTexts[]={L"Squeeze the left puffball",L"Squeeze the near puffball",L"Squeeze the right puffball",
    L"Read the scratched note",L"Squeezed one, then the next, but the first had filled again before I reached the last. Too slow."};
inline void geysers(Build &b) {
    const int g=b.middle(8);b.flatten(8,g,4);
    // the vault: a great hollow puffball, its seam toward the front
    const float Rv=4.6f,Ri=3.3f,zc=float(g)+3.2f;const int cv=-3;
    b.blob(0.f,float(cv),zc,Rv,Rv,Rv,[&](int u,int v,int h,Rgb &c,T &t){
        if(h<g)return false;
        const float x=float(u)/Ri,y=float(v-cv)/Ri,z=(float(h)-zc)/Ri;
        if(x*x+y*y+z*z<1.f)return false;
        if(v>cv && std::abs(u)<=1 && h>=g+1 && h<=g+3){b.door(u,v,h,shade(puffC(),-34));return false;}
        c=b.vary(mix(puffC(),capPink(),3),u,v,h,6);
        if(std::abs(u)<=0 && v>cv && h>g+3)c=shade(c,-30);                 // the seam line up its face
        else if(b.hash(u*7+h,v*11-h,0x9f)%17u==0){c=gillPink();t=Glow;}
        return true;
    });
    b.chest(0,cv,2,Locked);
    // the three vents
    const int pu[3]={-5,0,5},pv[3]={2,6,2};
    for(int k=0;k<3;++k) {
        puffball(b,pu[k],pv[k],g,2.6f,puffC(),false);
        b.glow(pu[k],pv[k],g+4,gillPink());b.glow(pu[k],pv[k],g+3,gillPink());   // its open pore, at the crown
        const int du=k==1?0:(pu[k]<0?1:-1),dv=k==1?-3:2;
        b.plate(pu[k]+du*3,pv[k]+dv,k);
    }
    // spore drifts
    for(int k=0;k<20;++k){const int u=int(b.hash(k,0,0x55)%17u)-8,v=int(b.hash(k,1,0x55)%17u)-8;inlay(b,u,v,mix(myc(),b.shine(),4));}
    b.read(7,6,45,3);
}
// ======================================================================================================= SMALL
// S1 The Capling Shrine: a little stone capling in a wall niche, tiny caps laid in a row before it.
inline void shrine(Build &b) {
    const int g=b.middle(3);b.flatten(3,g,3);
    const int w=std::max(b.wall,-6);
    for(int v=w-2;v<=-1;++v)for(int u=-2;u<=2;++u)if(v>=w-1 || std::abs(u)<=1)b.dig(u,v,g,g+8);
    const int iv=w-1;
    const Rgb st=mix(ruin(),capViolet(),5);
    box(b,-1,1,iv-1,iv,g+1,g+3,st);
    b.glow(-1,iv,g+3,gillPink());b.glow(1,iv,g+3,gillPink());
    capAt(b,0,iv,g+4,2.4f,0.f,mix(capViolet(),ruin(),4),gillViolet(),true,1.5f,false);
    for(int u=-2;u<=2;u+=2)button(b,u,iv+2,u==0?gillPink():capRed(),u==0);
    b.scenery(0,iv+3,45);
}
// S2 The Sleeper in the Spores: a traveler who lay down here and never rose, caps grown up all round.
const wchar_t *const sleeperTexts[]={L"Read the note in its coat",L"Lay down a moment till the spores settle. They are so soft, and the light is so pretty."};
inline void sleeper(Build &b) {
    const int g=b.middle(4);b.flatten(4,g,3);
    disc(0,0,2.8f,[&](int u,int v,float){inlay(b,u,v,b.vary(moss(b),u,v,0,6));});
    b.read(0,0,44,0);
    const int bu[7]={-2,-1,2,2,0,-2,1},bv[7]={-1,2,1,-2,-3,1,3};
    for(int k=0;k<7;++k)button(b,bu[k],bv[k],(k%3)==0?gillPink():(k&1)?capViolet():capRed(),(k%3)==0);
    b.chest(3,0,0);
}
// S3 The Lantern Morel: a tall honeycombed morel whose pits glow like a lantern.
inline void morel(Build &b) {
    const int g=b.middle(3);b.flatten(3,g,3);
    disc(0,0,1.f,[&](int u,int v,float){column(b,u,v,g+3,cream(),Built,5);});
    const float rad[7]={2.f,2.6f,2.8f,2.7f,2.3f,1.7f,1.f};
    const Rgb ridge=rgb(170,120,86);
    for(int k=0;k<7;++k) {
        const int h=g+4+k;
        const float rn=k<6?rad[k+1]:-1.f;
        disc(0,0,rad[k],[&](int u,int v,float d){
            const bool surf=d>rn-.6f || k==6;
            if(surf && ((u+v+k)&1)==0 && ((u*3+k)%4)!=0)b.glow(u,v,h,(k&1)?gillPink():gillViolet());
            else b.put(u,v,h,b.vary(ridge,u,v,h,7));
        });
    }
    b.scenery(2,2,46);
    button(b,-2,1,gillPink(),true);button(b,1,-2,capViolet(),false);
}
// S4 The Spore-Painted Wall: a smoothed rock face painted with a ring of little figures under a great glowing cap.
inline void mural(Build &b) {
    const int g=b.middle(3);
    const int F=b.wall;
    if(F<-7){refuse(b);return;}
    b.flatten(3,g,3);
    // smooth the face: rock standing proud of the wall's line is cut back; where the wall falls back, the painting
    // follows it (no column is ever stood out on open floor)
    for(int u=-5;u<=5;++u)for(int v=F+1;v<=-1;++v)if(!b.open(u,v))b.dig(u,v,g,g+11);
    b.flatten(4,g,3,0,F+2);   // the floor before the painting, level with its foot
    int face[11];int room=999;
    for(int u=-5;u<=5;++u){face[u+5]=-999;for(int v=F;v>=F-3;--v)if(!b.open(u,v)){face[u+5]=v;break;}
        if(face[u+5]>-999){const int r=b.roof(u,face[u+5]+1);if(r>-999)room=std::min(room,r);}}
    const int avail=room-1-g;
    int flat=0;for(int u=-4;u<=4;++u)if(face[u+5]>-999 && face[u+5]>=F-1 && b.ground(u,face[u+5]+1)<=g+1)++flat;
    if(avail<6 || flat<7){refuse(b);return;}
    static const char *const large[8]={
        "..VVVVV..",
        ".VVSVVVV.",
        "VVVVVVSVV",
        "VPPPPPPPV",
        "...CCC...",
        "o..CCC..o",
        "dd.CCC.dd",
        "d.dCCCd.d"};
    static const char *const little[6]={
        ".VVSVVVV.",
        "VVVVVVSVV",
        "PPPPPPPPP",
        "o..CCC..o",
        "dd.CCC.dd",
        "d.dCCCd.d"};
    const bool big=avail>=10;
    const int rows=big?8:6,edge=(avail>=rows+2)?1:0;
    const char *const *art=big?large:little;
    const Rgb stone=mix(ruin(),b.main(),4),frame=shade(stone,-26);
    for(int u=-5;u<=5;++u) {
        const int fv=face[u+5];if(fv<=-999)continue;
        for(int row=0;row<rows+2*edge;++row) {
            const int h=g+rows+2*edge-row;
            Rgb c=stone;T t=Built;
            const int ar=row-edge;
            if(std::abs(u)==5 || ar<0 || ar>=rows)c=frame;
            else {
                const char ch=art[ar][u+4];
                if(ch=='V')c=capViolet();else if(ch=='S')c=spotC();else if(ch=='P'){c=gillPink();t=Glow;}
                else if(ch=='C')c=cream();else if(ch=='o')c=rgb(220,170,150);else if(ch=='d')c=b.dark();
            }
            b.put(u,fv,h,c,t);
        }
    }
    b.scenery(0,F+3,45);
}
// S5 The Puffball Cache: a sealed hollow behind the rock, two pink caps outside it; a bomb opens it.
inline void cache(Build &b) {
    const int g=b.middle(3);
    // The seal goes on the first row behind the face where the whole mouth is still rock (a seam over an open cell
    // would stand to that cell's high roof), and the room behind it must be solid rock all round.
    const int w=b.wall;
    int sv=w;
    auto mouthOpen=[&](int v){return b.open(-1,v) || b.open(0,v) || b.open(1,v);};
    while(sv>w-3 && mouthOpen(sv))--sv;
    const int ru=3,rv=2,cv=sv-1-rv;
    bool solid=!mouthOpen(sv) && cv-rv>=-(b.r+7);
    for(int v=cv-rv-1;v<=cv+rv+1 && solid;++v)for(int u=-ru-1;u<=ru+1;++u)if(b.open(u,v)){solid=false;break;}
    if(!solid){refuse(b);return;}
    b.flatten(3,g,3);
    for(int v=sv+1;v<=0;++v)for(int u=-1;u<=1;++u){if(b.open(u,v))b.level(u,v,g);else b.dig(u,v,g,g+5);}
    for(int u=-1;u<=1;++u)b.dig(u,sv,g,g+5);
    for(int v=cv+rv;v>=cv-rv;--v)for(int u=-ru;u<=ru;++u)if(float(u*u)/9.f+float((v-cv)*(v-cv))/4.f<=1.15f)b.dig(u,v,g,g+6);
    for(int u=-1;u<=1;++u)b.seam(u,sv);
    for(int v=cv-2;v<=cv+2;++v)for(int u=-3;u<=3;++u)if(u*u*4+(v-cv)*(v-cv)*9<=36+4)inlay(b,u,v,b.vary(moss(b),u,v,0,6));
    puffball(b,-2,cv-1,g,1.3f,puffC(),true);puffball(b,2,cv-1,g,1.1f,mix(puffC(),capPink(),4),true);
    button(b,-3,cv,gillPink(),true);button(b,3,cv,gillViolet(),true);
    b.chest(0,cv,2);
    button(b,-2,w+1,gillPink(),true);button(b,2,w+1,capPink(),false);
}
// S6 The Toadstool Seats: three squat toadstools round a lamp-cap, a quiet place to sit.
inline void seats(Build &b) {
    const int g=b.middle(4);b.flatten(4,g,3);
    disc(0,0,1.f,[&](int u,int v,float){inlay(b,u,v,b.vary(moss(b),u,v,0,5));});
    column(b,0,0,g+4,cream());capAt(b,0,0,g+5,1.6f,0.f,gillPink(),gillViolet(),true,1.f,false);
    const int su[3]={-3,3,0},sv[3]={-1,-1,-3};const Rgb sk[3]={capRed(),capGold(),capViolet()};
    for(int k=0;k<3;++k){column(b,su[k],sv[k],g+1,cream());capAt(b,su[k],sv[k],g+2,1.5f,0.f,sk[k],gillPink(),false,.6f,k==0);}
    b.scenery(0,3,15);
}
// S7 The Humming Gills: a round chamber in the rock lined with glowing shelf fungus that hums one low note.
inline void gills(Build &b) {
    const int g=b.middle(4);
    if(b.wall<-6){refuse(b);return;}
    b.flatten(4,g,3);
    const int cv=wallRoom(b,g,4,3,1,8);
    for(int v=cv-3;v<=cv+3;++v)for(int u=-4;u<=4;++u) {
        const float e=float(u*u)/16.f+float((v-cv)*(v-cv))/9.f;
        if(e>1.15f)continue;
        inlay(b,u,v,b.vary(moss(b),u,v,0,5));
        if(e<.55f || (std::abs(u)<=1 && v>cv))continue;
        // shelves round the wall, two tiers
        const unsigned q=b.hash(u,v,0x71)%3u;
        if(q==0)continue;
        b.put(u,v,g+3,b.vary(capGold(),u,v,g+3,6));b.put(u,v,g+2,gillPink(),Glow);
        if(q==2){b.put(u,v,g+6,b.vary(capViolet(),u,v,g+6,6));b.put(u,v,g+5,gillViolet(),Glow);}
    }
    b.scenery(0,cv,45);
    b.chest(2,cv-1,0);
}
// S8 The Shelfcap Stair: a stone pillar with shelf fungus spiralling up it, a keepsake on its crown.
inline void stair(Build &b) {
    const int g=b.middle(4);b.flatten(4,g,3);
    const int top=std::min(g+13,lowRoof(b,0,0,3.f)-4);
    b.pillar(0,0,g,top,1.6f,mix(ruin(),b.main(),5),Built,6);
    const Rgb sk[3]={capGold(),capRed(),capViolet()};
    int k=0;
    for(int h=g+3;h<=top-1;h+=2,++k){const float a=float(k)*1.0472f;bracket(b,0,0,h,std::cos(a),std::sin(a),3.1f,sk[k%3],gillPink());}
    capAt(b,0,0,top+1,3.f,1.6f,capViolet(),gillPink(),true,.5f,false);
    b.chest(0,0,1,0,top+2);
}
}   // namespace mushroom
constexpr Def mushroomSet[]={
    // ---- large: whole regions ----
    {"mushroom.nave",L"The Capwood Nave","Rows of towering caps meet overhead like the roof of a hall, glowing all the way down the aisle.",
     Large,FitRegion,36,16,6,0,&mushroom::nave,{},mushroom::naveTexts},
    {"mushroom.puffmother",L"The Puffmother's Hollow","Giant puffballs ring a trampled hollow where the Old Puffmother broods.",
     Large,FitRegion,36,14,5,1,&mushroom::puffmother,{},mushroom::puffTexts},
    {"mushroom.sporehall",L"The Sporehall Ruin","An old roofless hall is slowly turning into a mushroom bed, and its painted caps still wake the vault.",
     Large,FitRegion,36,12,7,0,&mushroom::hall,
     {PuzzleOrder,3,"102",0,L"The caps dim, and the spores settle back to the floor.",L"Behind the back wall, stone grinds aside."},mushroom::hallTexts},
    {"mushroom.village",L"The Capling Village","Caplings live in cap-roofed houses round a little green with a lamp-cap in the middle.",
     Large,FitRegion,36,14,6,0,&mushroom::village,{},nullptr},
    {"mushroom.heart",L"The Mycelium Heart","A hollow mound of living threads holds a glowing heart, and its veins light the meadow floor.",
     Large,FitRegion,34,12,5,0,&mushroom::heart,{},nullptr},
    // ---- medium: set pieces ----
    {"mushroom.ring",L"The Painted Ring","Painted caps stand in a fairy ring before a little cap-house with its door shut.",
     Medium,FitFloor,10,9,8,0,&mushroom::ring,
     {PuzzleOrder,4,"0312",0,L"The caps dim together, as if waiting for the rhyme.",L"The little door of the cap-house slides open."},mushroom::ringTexts},
    {"mushroom.pool",L"The Spore Pool","A round pool glows pink from its bed while caps lean over it to drop their spores.",
     Medium,FitFloor,8,9,8,0,&mushroom::pool,{},nullptr},
    {"mushroom.fallen",L"The Fallen Giant","A giant mushroom has fallen with its cap's rim in the moss, and its gills glow like a roof overhead.",
     Medium,FitFloor,10,13,8,0,&mushroom::fallen,{},nullptr},
    {"mushroom.statue",L"The Swallowed Statue","An old stone figure stands sunk to the waist in mycelium, a cap on its head and one in its hand.",
     Medium,FitFloor,7,15,8,0,&mushroom::statue,{},nullptr},
    {"mushroom.hoard",L"The Elder's Hoard","A Mycelium Elder keeps a heap of gold under a rotted stump crowned with caps.",
     Medium,FitFloor,8,11,6,1,&mushroom::hoard,{},nullptr},
    {"mushroom.camp",L"The Forager's Camp","A forager's tent still stands beside a cold fire, with caps drying on the rack.",
     Medium,FitFloor,8,8,9,0,&mushroom::camp,{},mushroom::campTexts},
    {"mushroom.geysers",L"The Spore Geysers","Breathing puffballs guard a great hollow puffball sealed along its seam.",
     Medium,FitFloor,8,10,7,0,&mushroom::geysers,
     {PuzzleTimed,3,nullptr,10,L"Step on all three plates within ten seconds to open the puffball.",L"The great puffball coughs and splits open along its seam."},mushroom::geyserTexts},
    // ---- small: little finds ----
    {"mushroom.shrine",L"The Capling Shrine","A little stone capling sits in a wall niche with tiny caps laid before it.",
     Small,FitWall,4,9,10,0,&mushroom::shrine,{},nullptr},
    {"mushroom.sleeper",L"The Sleeper in the Spores","A traveler lay down in the soft spores here and the caps grew up all round.",
     Small,FitFloor,4,6,10,0,&mushroom::sleeper,{},mushroom::sleeperTexts},
    {"mushroom.morel",L"The Lantern Morel","A tall morel glows from every pit of its honeycomb like a lantern.",
     Small,FitFloor,3,12,9,0,&mushroom::morel,{},nullptr},
    {"mushroom.mural",L"The Spore-Painted Wall","A smoothed rock face shows little figures dancing in a ring under a great glowing cap.",
     Small,FitWall,4,8,9,0,&mushroom::mural,{},nullptr},
    {"mushroom.cache",L"The Puffball Cache","A sealed hollow behind the rock held puffballs and a forgotten keepsake.",
     Small,FitWall,4,6,6,0,&mushroom::cache,{},nullptr},
    {"mushroom.seats",L"The Toadstool Seats","Squat toadstools sit round a lamp-cap like stools round a fire.",
     Small,FitFloor,4,7,10,0,&mushroom::seats,{},nullptr},
    {"mushroom.gills",L"The Humming Gills","A round chamber lined with glowing shelf fungus hums one low note.",
     Small,FitWall,5,8,8,0,&mushroom::gills,{},nullptr},
    {"mushroom.stair",L"The Shelfcap Stair","Shelf fungus climbs a stone pillar like a stair up to a cap on its crown.",
     Small,FitFloor,4,16,8,0,&mushroom::stair,{},nullptr},
};
inline Set setMushroom(){return {mushroomSet,int(sizeof(mushroomSet)/sizeof(*mushroomSet))};}
