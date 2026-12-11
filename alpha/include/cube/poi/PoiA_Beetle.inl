// 2.2.224 points of interest, CONTENT A: Beetle Hive (look 26). Resin comb chambers of an insect hive: hex cells,
// brood halls, the queen's chamber; dim gold. notes2222x\poi-a.md section 9.
namespace beetle {
using namespace content_a;
inline Rgb wax(){return rgb(196,160,84);}
inline Rgb waxD(){return rgb(150,118,60);}
inline Rgb waxL(){return rgb(224,196,120);}
inline Rgb honey(){return rgb(250,190,60);}
inline Rgb jelly(){return rgb(255,236,150);}
inline Rgb capC(){return rgb(214,190,140);}
inline Rgb chitin(){return rgb(70,58,44);}
inline Rgb chitinL(){return rgb(110,92,64);}
inline Rgb trail(){return rgb(200,255,140);}
// the hex distance of (du, dv) from a hex's middle (flat sides along u)
inline float hexD(int du,int dv){return std::max(float(std::abs(dv))*1.f,float(std::abs(du))*.866f+float(std::abs(dv))*.5f);}
// a hex cell standing on the ground: walls of radius r (one thick) from h0 to h1; `cap` closes its top, `fill` fills it
inline void cell(K &k,int u0,int v0,float r,int h0,int h1,bool cap,int fill,Rgb fillC,unsigned char fillT=Built){
    const int R=int(r)+1;
    for(int dv=-R;dv<=R;++dv)for(int du=-R;du<=R;++du){const float d=hexD(du,dv);if(d>r+.4f)continue;const int U=u0+du,V=v0+dv;
        const bool wall=d>r-.6f;
        for(int h=h0;h<=h1;++h){
            if(wall)k.put(U,V,h,k.b.vary(((h-h0)%3==0)?waxD():wax(),U,V,h,4),Built);
            else if(h-h0<fill)k.put(U,V,h,fillC,fillT);}
        if(cap && !wall)k.put(U,V,h1,k.b.vary(capC(),U,V,h1,5),Built);}
}
// a hex pillar of wax from the ground to `top`
inline void hexPillar(K &k,int u0,int v0,float r,int top){
    const int R=int(r)+1;
    for(int dv=-R;dv<=R;++dv)for(int du=-R;du<=R;++du){if(hexD(du,dv)>r+.4f)continue;const int U=u0+du,V=v0+dv;const int g=k.gr(U,V);if(g<=-999)continue;
        for(int h=g+1;h<=top;++h)k.put(U,V,h,k.b.vary(((h+du)%5==0)?waxL():wax(),U,V,h,5),Built);}
}
// a dead beetle or hornet shape on its side: body ovals and legs
inline void insect(K &k,int u,int v,int g,Rgb body,Rgb band,bool wings){
    k.blobC(float(u),float(v),float(g+2),1.6f,2.f,1.4f,body,Built,4);
    k.blobC(float(u),float(v+3),float(g+2),1.2f,1.2f,1.2f,body,Built,3);
    k.blob(float(u),float(v-4),float(g+2),1.8f,2.8f,1.6f,[&](int U,int V,int H,Rgb &c,unsigned char &t){(void)U;c=((V+H)&1)?band:body;t=Built;return true;});
    for(int s:{-1,1})for(int l=0;l<3;++l){k.put(u+s*2,v+1-l*2,g+1,chitin());k.put(u+s*3,v+1-l*2,g+1,chitin());}
    if(wings)for(int s:{-1,1})for(int t=0;t<5;++t){k.put(u+s*(2+t/2),v-1-t,g+4,rgb(210,220,226));}
}
// ---- L1 The Royal Jelly Chamber (arena: a hex hall round a glowing jelly pool; the Brood Warden)
inline void jellyChamber(Build &b) {
    K k(b);
    int u=0,v=0,rad=12;
    if(!k.findLoose(u,v,rad,b.r-6,5))return;
    const int g=k.flat(u,v,rad,5);
    // the jelly pool: a sunk hex, its floor glowing
    for(int dv=-4;dv<=4;++dv)for(int du=-5;du<=5;++du){const float d=hexD(du,dv);if(d>4.4f)continue;const int U=u+du,V=v+dv;if(!k.ok(U,V))continue;
        if(d>3.6f){k.put(U,V,g+1,waxD());continue;}b.level(U,V,g-1);k.glow(U,V,g-1,k.hs(U,V)%4u?jelly():honey());}
    // six hex pillars round it
    const int top=g+std::min(12,k.room(u,v,3)-3);
    for(int q=0;q<6;++q){const float a=float(q)*1.0472f+.5236f;hexPillar(k,u+int(std::lround(std::cos(a)*8.f)),v+int(std::lround(std::sin(a)*8.f)),1.5f,top);}
    // the sealed cell at the back: open toward the pool, the chest inside
    cell(k,u,v-9,2.4f,g+1,g+4,true,0,{});
    for(int h=g+1;h<=g+2;++h)k.put(u,v-7,h,{},Air);
    b.chest(u,v-9,2,0,g+1);
    b.guard(u,v-6,2);
    b.guard(u+6,v,0);
    b.guard(u-6,v,0);
}
// ---- L2 The Honeycomb Cliff (a wall of open hex cells against the rock, some full of glowing honey)
inline void honeycombCliff(Build &b) {
    K k(b);
    K::Fr f;bool free=false;
    if(!k.wallSpot(f,7,6,8)){int u=0,v=0,rad=8;if(!k.findLoose(u,v,rad,b.r-6,6))return;f.ou=u;f.ov=v+2;f.au=1;f.av=0;f.cu=0;f.cv=-1;f.face=3;free=true;}
    const int g=k.middle(4,f.ou,f.ov);
    const int high=std::clamp(k.room(f.ou,f.ov,2)-4,10,24);
    const int c=f.face;   // the cells' back against the rock
    // the comb: cells in a hex lattice in the (a, h) plane, three deep (c-3 .. c-1), rims one deeper
    for(int row=0;row*4<high;++row)for(int col=-3;col<=3;++col){
        const int a0=col*5+(row&1?2:0),h0=g+3+row*4;if(h0+2>g+high)continue;
        const unsigned w=k.hs(row,col,7)%5u;
        for(int da=-3;da<=3;++da)for(int dh=-3;dh<=3;++dh){
            const float d=std::max(float(std::abs(dh)),float(std::abs(da))*.866f+float(std::abs(dh))*.5f);if(d>2.6f)continue;
            const bool rim=d>1.6f;
            for(int t=1;t<=3;++t){const int U=f.U(a0+da,c-t),V=f.V(a0+da,c-t);
                if(rim)k.put(U,V,h0+dh,k.b.vary(t==3?waxL():wax(),U,V,h0+dh,4),Built);
                else if(t==1){if(w==0)k.glow(U,V,h0+dh,honey());else k.put(U,V,h0+dh,waxD(),Built);}
                else if(t==2 && w==1)k.put(U,V,h0+dh,capC(),Built);}}}
    // the base step: a ledge of wax to climb onto the lowest rims
    for(int a=-16;a<=16;++a)for(int t=1;t<=4;++t){const int U=f.U(a,c-t),V=f.V(a,c-t);const int G=k.gr(U,V);if(G<=-999)continue;for(int h=G+1;h<=g+1;++h)k.put(U,V,h,waxD(),Built);}
    if(free)for(int a=-17;a<=17;++a){const int U=f.U(a,c),V=f.V(a,c);if(b.open(U,V))for(int h=k.gr(U,V)+1;h<=g+high;++h)k.put(U,V,h,k.b.vary(b.main(),U,V,h,5),Rock);}
    b.chest(f.U(0,c-5),f.V(0,c-5),1,0);
}
// ---- L3 The Brood Nursery (a long hall of capped brood cells, nurses tending; a chest at the end)
inline void broodNursery(Build &b) {
    K k(b);
    int u=0,v=0,rad=11;
    if(!k.findLoose(u,v,rad,b.r-6,5))return;
    const int g=k.flat(u,v,rad,5);
    // two rows of capped cells either side of an aisle running along v
    for(int side:{-1,1})for(int q=0;q<5;++q){const int cu=u+side*5,cv=v-8+q*4;if(!k.clearDisc(cu,cv,2,4))continue;
        cell(k,cu,cv,2.2f,g+1,g+3+(q&1),true,1,rgb(240,230,200));
        if(k.hs(q,side+3)%3u==0)k.glow(cu,cv,g+4+(q&1),rgb(255,240,200));}
    // a few uncapped: a grub showing
    for(int q=0;q<3;++q){const int cu=u+(q&1?-5:5),cv=v-8+(int(k.hs(q,9)%5u))*4;k.put(cu,cv,g+3+((cv-v+8)/4&1),rgb(246,240,220));}
    hexPillar(k,u,v+9,1.2f,g+3);
    b.chest(u,v-10,1,0,g+1);
    b.guard(u,v-3,0);
    b.guard(u,v+4,0);
}
// ---- L4 The Wax Seal Vault (puzzle: glowing worker trails lead to three of seven capped cells; break those)
const wchar_t *const vaultTexts[]={L"Break the wax cap",L"Read the scratches",L"Scratched in the wax by some earlier thief: \"Follow the workers. They only go where the hive opens.\""};
inline void waxSealVault(Build &b) {
    K k(b);
    int u=0,v=0,rad=11;
    if(!k.findLoose(u,v,rad,b.r-6,5))return;
    const int g=k.flat(u,v,rad,5);
    // the vault: a hex room of wax at the back (-v), its door the middle cell
    const int vu=u,vv=v-7;
    for(int dv=-4;dv<=4;++dv)for(int du=-5;du<=5;++du){const float d=hexD(du,dv);if(d>4.4f)continue;const int U=vu+du,V=vv+dv;if(!k.ok(U,V))continue;
        if(d>3.5f)k.col(U,V,g+1,g+7,b.vary(wax(),U,V,0,5),Built,4);else k.put(U,V,g+8,waxD());}
    for(int h=g+1;h<=g+3;++h)for(int a=-1;a<=1;++a)b.door(vu+a,vv+4,h,capC());
    b.chest(vu,vv-1,2,Locked,g+1);
    // seven capped cells in a hex flower in front of it; three of them are the parts, trails lead to those
    const int ou[7]={0,-4,4,-6,6,-2,2},ov[7]={4,2,2,5,5,7,7};
    int order[7]={0,1,2,3,4,5,6};
    for(int i=6;i>0;--i){const int j=int(k.hs(i,0x5e)%unsigned(i+1));std::swap(order[i],order[j]);}
    int slot=0;
    for(int i=0;i<7;++i){const int q=order[i];const int cu=u+ou[q],cv=v+ov[q];const bool real=i<3;
        cell(k,cu,cv,1.4f,g+1,g+2,true,0,{});
        if(real){b.part(cu,cv+2,slot++,46,0,g+1);
            // the trail: glowing dots from the front edge to this cell
            for(int t=2;t<=6;++t){const int U=cu+int(k.hs(q,t)%3u)-1,V=cv+1+t;if(k.ok(U,V) && (t&1))k.inlay(U,V,trail());}}}
    b.read(u+8,v+9,45,1,g+1);
}
// ---- L5 The Old Queen's Husk (the shed shell of a long-dead queen, hollow like a cathedral, light through its cracks)
inline void queensHusk(Build &b) {
    K k(b);
    int u=0,v=0,rad=12;
    if(!k.findLoose(u,v,rad,b.r-6,6))return;
    const int g=k.flat(u,v,rad,5);
    const float L=float(std::min(11,rad)),W=6.f;const float H=float(std::clamp(k.room(u,v,3)-4,7,11));
    k.blob(float(u),float(v),float(g),W+.8f,L+.8f,H+.8f,[&](int U,int V,int Hh,Rgb &c,unsigned char &t){
        if(Hh<=g)return false;
        const float x=float(U-u)/W,y=float(V-v)/L,z=float(Hh-g)/H;const float d=x*x+y*y+z*z;
        if(d<.82f)return false;                                                   // hollow
        if(std::abs(V-v)>int(L)-2 && std::abs(U-u)<=2 && Hh<=g+4)return false;    // the mouths, front and back
        if(k.hs(U,V,Hh)%11u==0)return false;                                       // cracks
        const bool rib=((V-v)%3+3)%3==0;
        c=k.b.vary(rib?chitinL():chitin(),U,V,Hh,4);t=Built;return true;});
    // light through the cracks: a few glow shards inside the shell
    for(int q=0;q<6;++q)k.glow(u+int(k.hs(q,1)%5u)-2,v+int(k.hs(q,2)%13u)-6,g+int(H)-1,rgb(255,230,150));
    b.chest(u,v-2,1,0,g+1);
    b.guard(u+1,v+3,0);
}
// ---- M6 The Pollen Store
inline void pollenStore(Build &b) {
    K k(b);
    const int g=k.flat(0,0,b.r-1,4);
    const int cu[5]={-4,0,4,-2,2},cv[5]={-2,-4,-2,2,2};
    for(int q=0;q<5;++q)cell(k,cu[q],cv[q],1.6f,g+1,g+2+(q<3),false,2,rgb(240,200,40),Leaf);
    b.chest(0,0,1,0,g+1);
    b.guard(4,4,0);
}
// ---- M7 The Lancer's Nest (a paper wasp nest hanging from the roof)
inline void lancersNest(Build &b) {
    K k(b);
    const int g=k.middle(b.r);
    const int roof=k.rf(0,0);const int top=roof>-999?std::min(roof-1,g+14):g+12;
    const float c=float(top-g-5)/2.f;
    k.blob(0.f,0.f,float(top)-c,3.f,3.f,c,[&](int U,int V,int H,Rgb &col,unsigned char &t){col=((H/2)%2)?rgb(170,160,140):rgb(140,130,112);t=Built;return !(U==0 && V==0 && H<top-int(2*c)+2);});
    k.col(0,0,top-1,top+2,rgb(120,110,96),Built,0);
    b.chest(2,2,1,0,g+1);
    b.guard(0,0,1);
    b.guard(-3,3,0);
}
// ---- M8 The Acid Pit
inline void acidPit(Build &b) {
    K k(b);
    const int g=k.middle(b.r);
    k.pool(0,0,3.f,g-1,2,rgb(90,110,50),1);
    for(int q=0;q<10;++q){const float a=float(q)*.63f;const int U=int(std::lround(std::cos(a)*3.6f)),V=int(std::lround(std::sin(a)*3.6f));if(k.ok(U,V) && q%2)k.glow(U,V,k.gr(U,V)+1,rgb(150,240,60));}
    for(int q=0;q<3;++q)k.glow(int(k.hs(q)%3u)-1,int(k.hs(q,1)%3u)-1,g,rgb(130,230,60));
    b.guard(4,4,0);
}
// ---- M9 The Fungus Garden
inline void fungusGarden(Build &b) {
    K k(b);
    const int g=k.flat(0,0,b.r-1,4);
    for(int row=-1;row<=1;++row)for(int t=-5;t<=5;++t){const int U=t,V=row*3;if(!k.ok(U,V))continue;k.inlay(U,V,rgb(80,62,40));
        if((t+row)%2==0)k.shroom(U,V,1+int(k.hs(U,V)%2u),.7f,rgb(230,224,200),rgb(220,214,196));}
    insect(k,6,4,g,chitinL(),chitin(),false);
}
// ---- M10 Wax Pillar Grove
inline void waxPillars(Build &b) {
    K k(b);
    const int g=k.middle(b.r);
    const int top=g+std::min(14,k.room(0,0,2)-2);
    for(int q=0;q<7;++q){const float a=float(q)*.8976f+float(k.hs(q)%10u)*.03f,d=q==6?0.f:4.5f;const int U=int(std::lround(std::cos(a)*d)),V=int(std::lround(std::sin(a)*d));
        if(!k.clearDisc(U,V,1,5))continue;
        const int h=q==6?top:top-2-int(k.hs(q,2)%5u)-(q%2)*3;
        k.pil(U,V,k.gr(U,V)+1,h,1.1f,waxL(),Built,4);k.put(U+2,V,k.gr(U+2,V)+1,wax());k.put(U,V+2,k.gr(U,V+2)+1,waxD());   // a column, its drips pooled at the foot
        for(int t=0;t<2;++t){const int du=t?-1:1;k.col(U,V+du*2,h-2-t*3,h-1-t*3,wax(),Built,3);}}
}
// ---- M11 The Stuck Camp (half swallowed by resin)
const wchar_t *const campTexts[]={L"Read the journal",L"\"Day four. The wall by the tent is closer. Day five. The tent is in the wall. They don't stop building.\""};
inline void stuckCamp(Build &b) {
    K k(b);
    const int g=k.flat(0,0,b.r-1,4);
    for(int t=0;t<=2;++t)for(int dv=-2;dv<=2;++dv){k.put(-3+t,dv,g+1+t,rgb(170,150,110),Leaf);k.put(1-t,dv,g+1+t,rgb(170,150,110),Leaf);}
    k.crate(3,-2,g+1);
    k.blob(-3.f,0.f,float(g+1),3.f,4.f,4.f,[&](int U,int V,int H,Rgb &c,unsigned char &t){if(U>-1)return false;c=k.b.vary(rgb(220,150,50),U,V,H,8);t=Built;return H>g;});
    k.glow(-4,1,g+2,honey());
    b.read(2,2,44,0,g+1);
    b.chest(3,1,0,0,g+1);
}
// ---- M12 The Hex Mosaic (puzzle: one hex in the pattern is wrong; press it)
const wchar_t *const mosaicTexts[]={L"Press the tile"};
inline void hexMosaic(Build &b) {
    K k(b);
    const int g=k.flat(0,0,b.r-1,4);
    // tiles: hexes laid in a lattice, two colours by (column + row) % 2, except the odd one; three plain tiles carry
    // decoy stones too, so the stone alone gives nothing away
    const int oddC=int(b.hash(2)%3u)-1,oddR=int(b.hash(3)%2u);
    int plain[20],n=0;
    for(int row=-1;row<=2;++row)for(int col=-2;col<=2;++col)if(!(col==oddC && row==oddR))plain[n++]=(row+1)*5+(col+2);
    for(int i=n-1;i>0;--i){const int j=int(b.hash(i,0x6d)%unsigned(i+1));std::swap(plain[i],plain[j]);}
    for(int row=-1;row<=2;++row)for(int col=-2;col<=2;++col){
        const int cu=col*3+((row&1)?1:0),cv=row*3;
        const bool odd=col==oddC && row==oddR;
        const bool dark=((col+row)&1)!=0;
        const Rgb c=odd?(dark?waxL():waxD()):(dark?waxD():waxL());
        for(int dv=-1;dv<=1;++dv)for(int du=-1;du<=1;++du){const int U=cu+du,V=cv+dv;if(k.ok(U,V))k.inlay(U,V,c);}
        if(odd)b.part(cu,cv,0,45,0,g+1);
        for(int d=0;d<3;++d)if(plain[d]==(row+1)*5+(col+2))b.part(cu,cv,1+d,45,0,g+1);
    }
    // the hatch: a little wax room behind the mosaic, its door toward it
    k.walls(-2,-8,2,-6,g+1,g+3,wax(),Built,4);
    k.box(-2,-8,2,-6,g+4,g+4,waxD(),Built,3);
    b.door(0,-6,g+1,capC());b.door(0,-6,g+2,capC());
    b.chest(0,-7,1,Locked,g+1);
}
// ---- small ones
inline void discardedWing(Build &b) {
    K k(b);
    int w[7];for(int a=-3;a<=3;++a)w[a+3]=k.wallAt(a);
    if(k.alcove(-3,3,2,11)<=-999 || w[3]<=-999)return;
    const int g=k.gr(0,w[3]);if(g<=-999)return;
    // a long clear wing leaning in the alcove, its root on the floor, its tip against the back wall; dark veins
    for(int t=0;t<10;++t){const int half=t<2?1:t<7?2:1;for(int a=-half;a<=half;++a){const int A=a+(t>5?1:0);if(A<-3||A>3||w[A+3]<=-999)continue;
        const int V=w[A+3]-(t>=5?1:0);const bool vein=a==0||t%3==0||std::abs(a)==half;
        k.put(A,V,g+1+t,vein?rgb(140,130,110):rgb(206,222,230),Built);}}
}
inline void honeyCell(Build &b) {
    K k(b);
    const int g=k.middle(2);
    cell(k,0,0,1.6f,g+1,g+2,false,1,honey(),Glow);
    b.chest(2,1,0,0,g+1);
}
inline void shellShrine(Build &b) {
    K k(b);
    const int g=k.middle(2);
    k.box(-1,-1,1,1,g+1,g+1,b.second(),Rock,4);
    k.blobC(0.f,0.f,float(g+2),1.4f,1.8f,1.f,rgb(60,90,80),Built,4);k.put(0,0,g+3,rgb(90,140,120));
    for(int s:{-2,2})k.candle(s,1,g+1,1);
}
const wchar_t *const trappedTexts[]={L"Read the note",L"\"They don't stop building.\""};
inline void trappedExplorer(Build &b) {
    K k(b);
    const int g=k.middle(3);
    k.skeleton(0,0,g+1);
    k.blob(-1.f,0.f,float(g+1),2.f,2.5f,2.f,[&](int U,int V,int H,Rgb &c,unsigned char &t){if(U>0)return false;c=k.b.vary(rgb(220,150,50),U,V,H,8);t=Built;return H>g;});
    b.read(2,1,44,0,g+1);
    b.chest(2,-2,0,0,g+1);
}
inline void waxCandles(Build &b) {
    K k(b);
    const int g=k.middle(2);
    for(int q=0;q<5;++q){const int du=int(k.hs(q)%3u)-1+(q>2?2:0),dv=int(k.hs(q,1)%3u)-1;k.col(du,dv,g+1,g+1+int(k.hs(q,2)%3u),waxL(),Built,2);k.glow(du,dv,g+2+int(k.hs(q,2)%3u),flame());}
    k.box(-3,2,-2,2,g+1,g+1,waxD(),Built,3);
}
inline void cocoon(Build &b) {
    K k(b);
    const int g=k.middle(2);
    k.col(0,0,g+1,g+3,rgb(120,104,70),Built,3);
    k.blobC(0.f,0.f,float(g+6),1.6f,1.6f,2.6f,rgb(226,214,186),Built,5);
    k.glow(0,1,g+6,rgb(255,230,170));
}
inline void deadHornet(Build &b) {
    K k(b);
    const int g=k.middle(3);
    insect(k,0,1,g,rgb(70,56,30),rgb(220,170,40),true);
}
inline void trailMarker(Build &b) {
    K k(b);
    int w[5];for(int a=-2;a<=2;++a)w[a+2]=k.wallAt(a);
    if(k.alcove(-2,2,1,6)<=-999 || w[2]<=-999)return;
    const int g=k.gr(0,w[2]);
    for(int a=-1;a<=1;++a)if(w[a+2]>-999)k.glow(a,w[a+2],g+3+(a==0),trail());
    for(int t=2;t<=6;t+=2)if(k.ok(0,w[2]+t))k.inlay(0,w[2]+t,rgb(170,230,110));
}
}   // namespace beetle
constexpr Def beetleSet[]={
    {"beetle.jelly",L"The Royal Jelly Chamber","The jelly makes queens. The warden makes sure nobody else gets any.",
     Large,FitRegion,24,12,10,1,&beetle::jellyChamber,{},nullptr},
    {"beetle.cliff",L"The Honeycomb Cliff","A wall of cells as tall as a tower.",
     Large,FitRegion,24,16,9,0,&beetle::honeycombCliff,{},nullptr},
    {"beetle.nursery",L"The Brood Nursery","The nurses never rest.",
     Large,FitRegion,24,8,10,0,&beetle::broodNursery,{},nullptr},
    {"beetle.vault",L"The Wax Seal Vault","The workers' trails lead to the cells that open.",
     Large,FitRegion,24,11,9,0,&beetle::waxSealVault,
     {PuzzleAll,3,nullptr,0,L"The cap cracks, and something inside clicks.",L"The last cap splits, and the vault's wax door folds back."},beetle::vaultTexts},
    {"beetle.husk",L"The Old Queen's Husk","The old queen left her shell behind when she grew.",
     Large,FitRegion,24,12,9,0,&beetle::queensHusk,{},nullptr},
    {"beetle.pollen",L"The Pollen Store","The hive's larder.",
     Medium,FitFloor,7,6,10,0,&beetle::pollenStore,{},nullptr},
    {"beetle.lancer",L"The Lancer's Nest","The wasps built their own nest inside the hive.",
     Medium,FitFloor,6,14,9,1,&beetle::lancersNest,{},nullptr},
    {"beetle.acid",L"The Acid Pit","The acid smells sour and eats through stone.",
     Medium,FitFloor,6,6,9,0,&beetle::acidPit,{},nullptr},
    {"beetle.garden",L"The Fungus Garden","The beetles farm their own food.",
     Medium,FitFloor,8,6,10,0,&beetle::fungusGarden,{},nullptr},
    {"beetle.pillars",L"Wax Pillar Grove","Wax columns, built one layer at a time.",
     Medium,FitFloor,7,12,9,0,&beetle::waxPillars,{},nullptr},
    {"beetle.camp",L"The Stuck Camp","The hive grew over their camp while they slept.",
     Medium,FitFloor,6,6,9,0,&beetle::stuckCamp,{},beetle::campTexts},
    {"beetle.mosaic",L"The Hex Mosaic","One hex in the pattern is wrong.",
     Medium,FitFloor,8,5,9,0,&beetle::hexMosaic,
     {PuzzleOrder,4,"0",0,L"The tile sinks, then rises again.",L"The odd tile sinks with a click, and the wax hatch opens."},beetle::mosaicTexts},
    {"beetle.wing",L"Discarded Wing","A wing, shed and forgotten.",
     Small,FitWall,3,11,9,0,&beetle::discardedWing,{},nullptr},
    {"beetle.honey",L"Single Honey Cell","One cell, still full.",
     Small,FitFloor,3,5,9,0,&beetle::honeyCell,{},nullptr},
    {"beetle.shrine",L"Shell Shrine","Someone honoured a beetle.",
     Small,FitFloor,3,5,9,0,&beetle::shellShrine,{},nullptr},
    {"beetle.trapped",L"The Trapped Explorer","The hive built around them.",
     Small,FitFloor,4,5,10,0,&beetle::trappedExplorer,{},beetle::trappedTexts},
    {"beetle.candles",L"Wax Candles","Candles from the hive's own wax.",
     Small,FitFloor,3,5,9,0,&beetle::waxCandles,{},nullptr},
    {"beetle.cocoon",L"The Cocoon","Something is still growing in there.",
     Small,FitFloor,3,10,9,0,&beetle::cocoon,{},nullptr},
    {"beetle.hornet",L"Dead Hornet","Even in the hive, things die.",
     Small,FitFloor,5,6,9,0,&beetle::deadHornet,{},nullptr},
    {"beetle.trail",L"Trail Marker","The workers mark their trails.",
     Small,FitWall,3,7,9,0,&beetle::trailMarker,{},nullptr},
};
