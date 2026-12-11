// 2.2.224 points of interest, CONTENT A: The Brass Works (look 17). A dwarf-made brass factory: pillared halls, pipe
// galleries, gear rooms, a great engine keep. notes2222x\poi-a.md section 5.
namespace brassworks {
using namespace content_a;
inline Rgb iron(){return rgb(70,68,66);}
inline Rgb ironL(){return rgb(104,100,96);}
inline Rgb copper(){return rgb(178,104,64);}
inline Rgb molten(){return rgb(255,150,50);}
inline Rgb steam(){return rgb(220,224,226);}
inline Rgb masonry(){return rgb(118,100,80);}
// a gear standing upright in the plane c of frame f, its hub at (a0, h0): rim, teeth, spokes, hub; two thick
inline void gear(K &k,const K::Fr &f,int a0,int c,int h0,float R,int teeth,Rgb col,Rgb hub) {
    const int Ri=int(R)+2;
    for(int dh=-Ri;dh<=Ri;++dh)for(int da=-Ri;da<=Ri;++da){
        const float d=std::sqrt(float(da*da+dh*dh));
        const float ang=std::atan2(float(dh),float(da));
        const float tooth=std::fmod(ang+6.2832f,6.2832f/float(teeth))/(6.2832f/float(teeth));
        bool on=(d>=R-1.6f && d<=R+.3f) || (d>R+.3f && d<=R+1.4f && tooth<.45f) || d<=1.6f;
        for(int s=0;s<4 && !on;++s){const float sa=float(s)*.785f;if(std::fabs(-std::sin(sa)*float(da)+std::cos(sa)*float(dh))<.7f && d<R)on=true;}
        if(!on)continue;
        const Rgb c2=d<=1.6f?hub:col;
        for(int t=0;t<2;++t)k.put(f.U(a0+da,c+t),f.V(a0+da,c+t),h0+dh,k.b.vary(c2,a0+da,c+t,h0+dh,5));
    }
}
inline void chain(K &k,int u,int v,int h0,int h1){for(int h=h0;h<=h1;++h)k.put(u+((h&1)?0:0),v,h,(h&1)?iron():ironL());}
// a vertical cylinder (a boiler, a crucible, a pipe) on its ground
inline void drum(K &k,int u,int v,float r,int h0,int h1,Rgb c,Rgb band){
    const int R=int(std::ceil(r));
    for(int dv=-R;dv<=R;++dv)for(int du=-R;du<=R;++du)if(float(du*du+dv*dv)<=r*r+.3f)for(int h=h0;h<=h1;++h)k.put(u+du,v+dv,h,((h-h0)%4==0)?band:k.b.vary(c,u+du,v+dv,h,4));
}
// ---- L1 The Great Gear Hall (three colossal gears meshed along the wall, chains hanging)
inline void gearHall(Build &b) {
    K k(b);
    K::Fr f;bool free=false;
    if(!k.wallSpot(f,8,6,8) || k.spanClear(f,f.face-3,-1,22)+k.spanClear(f,f.face-3,1,22)<16){int u=0,v=0,rad=9;if(!k.findLoose(u,v,rad,b.r-6,6))return;f.ou=u;f.ov=v+2;f.au=1;f.av=0;f.cu=0;f.cv=-1;f.face=3;free=true;}
    const int g=k.middle(5,f.ou,f.ov);
    const int room=std::max(14,k.room(f.ou,f.ov,3));
    const int c=f.face-3;
    // size the train to the clear stretch of wall: three gears, each meshing with the next
    const int L=k.spanClear(f,c,-1,22),Rr=k.spanClear(f,c,1,22);
    const float R1=std::clamp(std::min(float(room)/2.f-2.f,(float(L+Rr)-6.f)/4.44f),3.f,10.f),R2=R1*.72f,R3=R1*.5f;
    const int a1=-L+int(R1)+2,a2=a1+int(R1+R2)+2,a3=a2+int(R2+R3)+2;
    gear(k,f,a1,c,g+int(R1)+2,R1,14,brass(),brassD());
    gear(k,f,a2,c,g+int(R2)+2,R2,10,brassD(),iron());
    gear(k,f,a3,c,g+int(R3)+2,R3,8,brass(),iron());
    // the walkway over them, on brackets
    const int wh=g+int(2*R1)+4,w0=a1-int(R1)-1,w1=a3+int(R3)+2;
    for(int a=w0;a<=w1;++a){k.put(f.U(a,c-1),f.V(a,c-1),wh,iron());k.put(f.U(a,c-2),f.V(a,c-2),wh,ironL());if(a%3==0)k.put(f.U(a,c-2),f.V(a,c-2),wh+1,iron());}
    for(int a=w0+2;a<=w1;a+=6){const int U=f.U(a,c-5),V=f.V(a,c-5);const int top=k.rf(U,V);if(top>-999)chain(k,U,V,std::max(k.gr(U,V)+5,top-12),top-1);}
    if(free)for(int a=w0-1;a<=w1+1;++a)for(int t=0;t<2;++t){const int U=f.U(a,c+2+t),V=f.V(a,c+2+t);if(b.open(U,V))for(int h=k.gr(U,V)+1;h<=g+int(2*R1)+5;++h)k.put(U,V,h,b.vary(masonry(),U,V,h,5));}
    const int ca=std::clamp(0,w0,w1);
    b.chest(f.U(ca,c-3),f.V(ca,c-3),1,0);
}
// ---- L2 The Foundry Floor (arena: the Gearwright Engine among the crucibles)
inline void foundryFloor(Build &b) {
    K k(b);
    int u=0,v=0,rad=12;
    if(!k.findLoose(u,v,rad,b.r-6,5))return;
    const int g=k.flat(u,v,rad,5);
    // molten channels in brass-lipped gutters, crossing the floor
    for(int t=-rad;t<=rad;++t){for(int s:{-1,1}){
        const int U=u+t,V=v+s*5;if(k.ok(U,V)){b.level(U,V,g-1);k.glow(U,V,g-1,molten());k.put(U,V+1,g+1,brassD());k.put(U,V-1,g+1,brassD());}}}
    // crucibles on stands, glowing at their mouths
    for(int q=0;q<4;++q){const int cu=u-8+q*5+(q>1?1:0),cv=v+(q&1?-9:9);if(!k.clearDisc(cu,cv,2,5))continue;
        drum(k,cu,cv,2.2f,k.gr(cu,cv)+1,k.gr(cu,cv)+4,iron(),ironL());for(int du=-1;du<=1;++du)for(int dv=-1;dv<=1;++dv)k.glow(cu+du,cv+dv,k.gr(cu,cv)+4,molten());}
    // the pouring ladle on chains over the middle
    const int top=k.rf(u,v);
    for(int s:{-2,2})chain(k,u+s,v,g+10,top-1);
    for(int du=-2;du<=2;++du)for(int dv=-2;dv<=2;++dv)if(du*du+dv*dv<=5)k.put(u+du,v+dv,g+8,iron());
    k.ring(u,v,1.6f,2.4f,g+9,g+9,iron());k.glow(u,v,g+9,molten());
    b.chest(u+rad-3,v,2,0);
    b.guard(u,v-2,2);
    b.guard(u-6,v+2,0);
}
// ---- L3 The Pressure Vault (puzzle: turn the valves in the order their gauges show, one tick to three)
const wchar_t *const vaultTexts[]={L"Turn the valve wheel",L"Read the brass plaque",L"\"Open in order of pressure, least to most.\" Each gauge's needle rests on a mark."};
inline void pressureVault(Build &b) {
    K k(b);
    int u=0,v=0,rad=10;
    if(!k.findLoose(u,v,rad,b.r-6,5))return;
    const int g=k.flat(u,v,rad,4);
    // the vault: a masonry block with a round brass door in its face (+v), a room behind
    k.walls(u-6,v-12,u+6,v-3,g+1,g+9,masonry());
    k.box(u-6,v-12,u+6,v-3,g+10,g+10,brassD());
    for(int dh=-4;dh<=4;++dh)for(int da=-4;da<=4;++da){const int d=da*da+dh*dh;if(d>18)continue;
        const bool bolt=d>=13 && ((da+dh)&1);
        if(std::abs(da)<=1 && dh>=-3 && dh<=0)b.door(u+da,v-3,g+5+dh,bolt?iron():brass());
        else k.put(u+da,v-3,g+5+dh,bolt?iron():k.b.vary(brass(),u+da,v,dh,4));}
    b.chest(u-2,v-8,2,Locked,g+1);b.chest(u+2,v-8,1,Locked,g+1);
    // three valve wheels with gauges above them, dealt round
    const int turn=int(b.hash(6)%3u);
    for(int q=0;q<3;++q){const int pu=u-6+q*6,pv=v+3,slot=(q+turn)%3;
        k.col(pu,pv-1,g+1,g+3,brassD());
        k.ring(pu,pv-1,1.4f,2.f,g+5,g+5,brass());   // the gauge's rim (flat)
        for(int dh=-1;dh<=1;++dh)for(int da=-1;da<=1;++da)k.put(pu+da,pv-1,g+5+dh,steam());
        const int nu=slot==0?-1:slot==1?0:1;k.put(pu+nu,pv-2,g+6,b.dark());k.put(pu,pv-2,g+5,b.dark());   // the needle
        b.part(pu,pv,slot,9,0);}
    b.read(u+8,v+3,45,1);
    // pipes from the valves into the vault wall
    for(int q=0;q<3;++q)k.line(float(u-6+q*6),float(v+2),float(g+3),float(u-6+q*6),float(v-3),float(g+8),.5f,copper());
}
// ---- L4 The Organ Gallery
inline void organGallery(Build &b) {
    K k(b);
    K::Fr f;bool free=false;
    if(!k.wallSpot(f,7,6,8) || k.spanClear(f,f.face-2,-1,13)+k.spanClear(f,f.face-2,1,13)<14){int u=0,v=0,rad=8;if(!k.findLoose(u,v,rad,b.r-6,6))return;f.ou=u;f.ov=v+2;f.au=1;f.av=0;f.cu=0;f.cv=-1;f.face=3;free=true;}
    const int g=k.middle(5,f.ou,f.ov);
    const int room=std::max(12,k.room(f.ou,f.ov,2)-2);
    const int L=std::min(13,k.spanClear(f,f.face-2,-1,13)),Rr=std::min(13,k.spanClear(f,f.face-2,1,13));
    const float mid=float(Rr-L)/2.f,half=std::max(3.f,float(L+Rr)/2.f+1.f);
    for(int a=-L;a<=Rr;a+=2){
        const float x=std::fabs(float(a)-mid)/half;
        const int hgt=std::min(room,6+int(float(room-6)*(1.f-x)*(1.f-x)+.5f*std::fabs(std::sin(float(a)))));
        const int U=f.U(a,f.face-2),V=f.V(a,f.face-2);
        for(int h=g+3;h<=g+hgt;++h)k.put(U,V,h,(h==g+hgt)?brassD():k.b.vary(brass(),U,V,h,3));
        k.put(U,V,g+4,b.dark());   // the mouth
        k.box(f.U(a,f.face-1),f.V(a,f.face-1),f.U(a+1,f.face-1),f.V(a+1,f.face-1),g+1,g+2,woodD(),Wood);
    }
    if(free)for(int a=-L-1;a<=Rr+1;++a){const int U=f.U(a,f.face-1),V=f.V(a,f.face-1);if(b.open(U,V))for(int h=g+3;h<=g+room;++h)k.put(U,V,h,masonry());}
    // the console with its keys
    for(int a=-3;a<=3;++a){k.col(f.U(a,f.face-6),f.V(a,f.face-6),g+1,g+2,woodC(),Wood,0);k.put(f.U(a,f.face-6),f.V(a,f.face-6),g+3,(a&1)?b.dark():steam());}
    k.put(f.U(0,f.face-8),f.V(0,f.face-8),g+1,woodD(),Wood);
}
// ---- L5 The Tinkers' Den
inline void tinkersDen(Build &b) {
    K k(b);
    int u=0,v=0,rad=10;
    if(!k.findLoose(u,v,rad,b.r-6,5))return;
    const int g=k.flat(u,v,rad,4);
    // benches
    for(int q=0;q<3;++q){const int bu=u-7+q*6,bv=v-6;k.box(bu-1,bv,bu+1,bv+1,g+1,g+2,woodC(),Wood);k.put(bu,bv,g+3,q==1?copper():iron());}
    // the half-built automaton on its stand
    k.box(u-1,v-1,u+1,v+1,g+1,g+1,iron());
    k.col(u-1,v,g+2,g+5,brassD());k.col(u+1,v,g+2,g+5,brassD());
    k.box(u-2,v-1,u+2,v+1,g+6,g+9,brass());
    k.put(u,v+2,g+8,rgb(120,220,255),Glow);
    k.col(u-3,v,g+7,g+9,brassD());
    // scrap heaps
    for(int q=0;q<4;++q){const float a=float(q)*1.6f+.5f;const int pu=u+int(std::lround(std::cos(a)*8.f)),pv=v+int(std::lround(std::sin(a)*7.f));
        if(!k.ok(pu,pv))continue;k.blob(float(pu),float(pv),float(k.gr(pu,pv)),2.4f,2.f,2.f,[&](int U,int V,int H,Rgb &c,unsigned char &t){
            const unsigned h=k.hs(U*5+H,V);c=h%3==0?brass():h%3==1?iron():copper();c=k.b.vary(c,U,V,H,6);t=Built;return H>k.gr(U,V);});}
    b.chest(u+6,v-6,2,0);
    b.guard(u,v+4,1);
    b.guard(u-5,v+2,0);
}
// ---- M6 The Stopped Line
inline void stoppedLine(Build &b) {
    K k(b);
    const int g=k.flat(0,0,b.r-1,3);
    for(int du=-b.r+1;du<=b.r-1;++du){for(int dv=-1;dv<=1;++dv)k.put(du,dv,g+2,iron());if(du%2==0){k.put(du,-2,g+1,ironL());k.put(du,2,g+1,ironL());}}
    for(int q=0;q<3;++q)k.crate(-5+q*4,0,g+3);
    for(int s:{-b.r+2,b.r-2}){k.col(s,-3,g+1,g+8,brassD());k.col(s,3,g+1,g+8,brassD());for(int dv=-3;dv<=3;++dv)k.put(s,dv,g+9,brassD());}
    b.chest(2,-4,0);
}
// ---- M7 The Cooling Cistern
inline void coolingCistern(Build &b) {
    K k(b);
    const int g=k.middle(b.r);
    for(int dv=-4;dv<=4;++dv)for(int du=-4;du<=4;++du){if(!k.ok(du,dv))continue;
        if(std::abs(du)==4||std::abs(dv)==4){b.level(du,dv,g);k.put(du,dv,g+1,brassD());}else b.pool(du,dv,g,3);}
    for(int s=0;s<3;++s)k.put(0,4+s,g-s+1,masonry());
    k.line(-4.f,-4.f,float(g+5),-1.f,-3.f,float(g+2),.5f,copper());
    k.line(4.f,-4.f,float(g+6),1.f,-3.f,float(g+2),.5f,copper());
}
// ---- M8 The Fallen Sentinel
inline void fallenSentinel(Build &b) {
    K k(b);
    const int g=k.flat(0,0,b.r-1,3);
    k.box(-6,-2,2,2,g+1,g+4,brass());              // the body lying on its back
    k.box(-5,-1,-2,1,g+5,g+5,brassD());            // the open chest plate
    for(int du=-4;du<=-3;++du)k.put(du,0,g+4,{},Air);
    k.box(3,-1,7,1,g+1,g+2,brassD());k.box(-10,-1,-7,1,g+1,g+2,brassD());   // a leg, an arm
    k.box(5,3,7,5,g+1,g+3,brass());k.put(6,6,g+2,rgb(60,60,60));          // the head, rolled off
    b.chest(-4,0,1,0,g+4);
}
// ---- M9 The Boiler Room
inline void boilerRoom(Build &b) {
    K k(b);
    const int g=k.flat(0,0,b.r-1,3);
    for(int q=-1;q<=1;++q){drum(k,q*5,-2,2.2f,g+1,g+7,copper(),brassD());k.glow(q*5,1,g+1,molten());k.put(q*5,1,g+2,iron());
        k.line(float(q*5),-2.f,float(g+8),float(q*5),-2.f,float(g+11),.5f,iron());}
    k.line(-5.f,-2.f,float(g+11),5.f,-2.f,float(g+11),.5f,iron());
    b.chest(7,3,1,0);
    b.guard(0,4,0);
}
// ---- M10 The Tube Post (puzzle: the hatch whose rune matches the plaque's)
const wchar_t *const tubeTexts[]={L"Open the tube hatch",L"Read the plaque",L"A brass plaque with one rune stamped deep: the one for the strongroom."};
inline void tubePost(Build &b) {
    K k(b);
    const int g=k.middle(2);
    const int right=int(b.hash(7)%5u);
    for(int q=0;q<5;++q){const int a=-4+q*2;const int w=k.wallAt(a);if(w<=-999)continue;
        for(int h=g+3;h<=g+5;++h)k.put(a,w,h,brassD(),Rock);
        k.put(a,w,g+4,b.dark(),Rock);
        const unsigned rune=(unsigned(q)*7u+3u)%5u;   // a different mark over each hatch
        k.put(a,w,g+6+int(rune&1u),steam(),Rock);if(rune>1)k.put(a,w,g+7+int(rune>2),steam(),Rock);
        b.part(a,w+1,q==right?0:1+(q<right?q:q-1),45,0);}
    // the plaque repeats the right rune
    const unsigned rr=(unsigned(right)*7u+3u)%5u;
    const int wp=k.wallAt(6);
    if(wp>-999){k.put(6,wp,g+3,brass(),Rock);k.put(6,wp,g+4+int(rr&1u),steam(),Rock);if(rr>1)k.put(6,wp,g+5+int(rr>2),steam(),Rock);}
    // the strongroom box under the right hatch
    const int a=-4+right*2;const int w=k.wallAt(a);
    if(w>-999){k.dig(a,w,g,g+4);b.door(a,w,g+1,brass());b.chest(a,w,1,Locked,g+1);}
    b.read(6,(wp>-999?wp:-3)+1,45,1);
}
// ---- M11 The Chain Lift
inline void chainLift(Build &b) {
    K k(b);
    const int g=k.middle(b.r);
    for(int dv=-3;dv<=3;++dv)for(int du=-3;du<=3;++du){if(!k.ok(du,dv))continue;
        if(std::abs(du)==3||std::abs(dv)==3){k.put(du,dv,g+1,iron());}else b.level(du,dv,g-14);}
    for(int du=-2;du<=2;++du)for(int dv=-2;dv<=2;++dv)k.put(du,dv,g-6,woodC(),Wood);   // the platform, stopped half way
    const int top=k.rf(0,0);
    for(int s:{-2,2})chain(k,s,0,g-5,top-1);
    k.box(5,-2,7,2,g+1,g+4,masonry());k.ring(6,0,0.f,1.5f,g+5,g+5,brassD());
    b.chest(5,4,0);
}
// ---- M12 The Assay Office
const wchar_t *const assayTexts[]={L"Read the ledger",L"\"Short by three bars. Again.\""};
inline void assayOffice(Build &b) {
    K k(b);
    const int g=k.flat(0,0,b.r-1,3);
    k.box(-5,-3,5,-3,g+1,g+2,woodC(),Wood);
    for(int s:{-3,3}){k.put(s,-3,g+3,brassD());k.put(s-1,-3,g+4,brass());k.put(s,-3,g+4,brass());k.put(s+1,-3,g+4,brass());}
    for(int q=0;q<6;++q)k.put(-1+q%3,2+q/3,g+1+(q/3==1&&q%3==1),brass());
    k.box(3,2,5,3,g+1,g+2,woodD(),Wood);
    b.chest(4,4,1,0);
    b.read(0,-1,46,0);
}
// ---- small ones
const wchar_t *const lunchTexts[]={L"Read the note",L"\"Back after the bell. Don't touch the cheese, Borri.\""};
inline void lunchTin(Build &b) {
    K k(b);
    const int g=k.middle(2);
    k.crate(-1,-1,g+1);k.put(-1,-1,g+3,ironL());k.put(0,0,g+3,steam());
    b.read(1,1,46,0);
}
inline void memorialPlaque(Build &b) {
    K k(b);
    const int g=k.middle(2);
    for(int a=-2;a<=2;++a){const int w=k.wallAt(a);if(w<=-999)continue;for(int h=g+3;h<=g+6;++h)k.put(a,w,h,((a+h)&1)?brass():brassD(),Rock);}
    k.candle(-2,-1,g+1);k.candle(0,-1,g+1);k.candle(2,-1,g+1);
    b.scenery(0,0,45);
}
inline void cogPile(Build &b) {
    K k(b);
    const int g=k.middle(b.r);
    for(int q=0;q<7;++q){const int du=int(k.hs(q)%5u)-2,dv=int(k.hs(q,1)%5u)-2;k.ring(du,dv,.9f,1.6f,g+1+q/3,g+1+q/3,q%2?brass():brassD());}
    b.chest(0,0,0,0,g+4);
}
inline void gaugeWall(Build &b) {
    K k(b);
    const int g=k.middle(2);
    for(int q=0;q<6;++q){const int a=-4+(q%3)*4,h=g+3+(q/3)*4;const int w=k.wallAt(a);if(w<=-999)continue;
        for(int dh=-1;dh<=1;++dh)for(int da=-1;da<=1;++da)k.put(a+da,w,h+dh,(da==0&&dh==0)?steam():brass(),Rock);
        k.put(a+(q%2?1:0),w,h+1,b.dark(),Rock);}
}
inline void lampNiche(Build &b) {
    K k(b);
    const int g=k.middle(2);
    const int w=k.wallAt(0);if(w<=-999)return;
    k.put(0,w,g+4,{},Air);k.glow(0,w-1,g+4,b.shine());k.put(0,w,g+3,brassD(),Rock);
    k.box(-2,w+2,2,w+2,g+1,g+1,woodC(),Wood);
}
inline void anvil(Build &b) {
    K k(b);
    const int g=k.middle(2);
    k.col(0,0,g+1,g+1,iron());k.box(-1,0,1,0,g+2,g+2,iron());k.put(2,0,g+2,ironL());
    k.put(0,1,g+3,woodC(),Wood);k.put(0,2,g+3,iron());
    k.put(-1,0,g+3,rgb(220,140,80));k.put(0,0,g+3,ironL());
}
inline void toolRack(Build &b) {
    K k(b);
    int w[7];for(int a=-3;a<=3;++a)w[a+3]=k.wallAt(a);
    if(k.alcove(-3,3,2,8)<=-999 || w[3]<=-999)return;
    const int g=k.gr(0,w[3]-1);if(g<=-999)return;
    // a rack of pegs along the back of a shallow niche: tools hang from it, one peg empty
    for(int a=-3;a<=3;++a){if(w[a+3]<=-999)continue;const int V=w[a+3]-1;k.put(a,V,g+6,woodD(),Wood);
        if(a!=1){k.col(a,V,g+3,g+5,woodC(),Wood,0);k.put(a,V,g+2,a&1?iron():brassD());}}
    k.box(-2,w[3],2,w[3],g+1,g+1,woodC(),Wood,3);
}
inline void oilSeep(Build &b) {
    K k(b);
    const int g=k.middle(b.r);
    for(int dv=-2;dv<=2;++dv)for(int du=-2;du<=2;++du)if(du*du+dv*dv<=5){b.level(du,dv,g-1);k.put(du,dv,g-1,rgb(24,22,20));}
    k.glow(0,0,g+3,rgb(140,220,255));
}
}   // namespace brassworks
constexpr Def brassSet[]={
    {"brass.gears",L"The Great Gear Hall","Three wheels that turned the whole works.",
     Large,FitRegion,24,16,10,0,&brassworks::gearHall,{},nullptr},
    {"brass.foundry",L"The Foundry Floor","The foundry still runs. Its foreman saw to that.",
     Large,FitRegion,24,14,9,1,&brassworks::foundryFloor,{},nullptr},
    {"brass.vault",L"The Pressure Vault","The dwarves trusted gauges more than keys.",
     Large,FitRegion,24,12,9,0,&brassworks::pressureVault,
     {PuzzleOrder,3,"012",0,L"Steam hisses out of a vent, and the wheels spin back.",L"The needles settle, and the round door rolls aside."},brassworks::vaultTexts},
    {"brass.organ",L"The Organ Gallery","The works had a voice once. It played every shift change.",
     Large,FitRegion,24,14,9,0,&brassworks::organGallery,{},nullptr},
    {"brass.tinkers",L"The Tinkers' Den","The tinkers took over what the dwarves left.",
     Large,FitRegion,24,12,8,1,&brassworks::tinkersDen,{},nullptr},
    {"brass.line",L"The Stopped Line","Everything stopped mid-shift.",
     Medium,FitFloor,8,10,10,0,&brassworks::stoppedLine,{},nullptr},
    {"brass.cistern",L"The Cooling Cistern","Water for the quench, and for tired hands.",
     Medium,FitFloor,6,8,9,0,&brassworks::coolingCistern,{},nullptr},
    {"brass.sentinel",L"The Fallen Sentinel","Even the guards were made of brass.",
     Medium,FitFloor,8,7,10,0,&brassworks::fallenSentinel,{},nullptr},
    {"brass.boilers",L"The Boiler Room","The boilers are still warm.",
     Medium,FitFloor,8,13,9,0,&brassworks::boilerRoom,{},nullptr},
    {"brass.tubes",L"The Tube Post","A message still waiting to be delivered.",
     Medium,FitWall,5,9,9,0,&brassworks::tubePost,
     {PuzzleOrder,5,"0",0,L"The hatch rattles open on an empty tube.",L"A capsule drops out of the tube with a thump."},brassworks::tubeTexts},
    {"brass.lift",L"The Chain Lift","The lift went down further than this floor.",
     Medium,FitFloor,7,12,9,0,&brassworks::chainLift,{},nullptr},
    {"brass.assay",L"The Assay Office","Every ingot weighed and written down.",
     Medium,FitFloor,7,6,9,0,&brassworks::assayOffice,{},brassworks::assayTexts},
    {"brass.lunch",L"The Lunch Tin","Lunch, left for a break that never ended.",
     Small,FitFloor,3,5,10,0,&brassworks::lunchTin,{},brassworks::lunchTexts},
    {"brass.plaque",L"The Memorial Plaque","Names of the workers, in brass.",
     Small,FitWall,3,8,9,0,&brassworks::memorialPlaque,{},nullptr},
    {"brass.cogs",L"The Cog Pile","Spare parts, and something under them.",
     Small,FitFloor,3,6,9,0,&brassworks::cogPile,{},nullptr},
    {"brass.gauges",L"The Gauge Wall","One needle still moves.",
     Small,FitWall,5,9,9,0,&brassworks::gaugeWall,{},nullptr},
    {"brass.lamp",L"The Lamp Niche","A bench by the lamp, for the tea break.",
     Small,FitWall,3,6,9,0,&brassworks::lampNiche,{},nullptr},
    {"brass.anvil",L"The Abandoned Anvil","The smith set down the hammer and left.",
     Small,FitFloor,3,5,9,0,&brassworks::anvil,{},nullptr},
    {"brass.rack",L"The Tool Rack","One tool is missing from its peg.",
     Small,FitWall,4,8,9,0,&brassworks::toolRack,{},nullptr},
    {"brass.oil",L"The Oil Seep","The oil remembers every spark.",
     Small,FitFloor,3,5,9,0,&brassworks::oilSeep,{},nullptr},
};
