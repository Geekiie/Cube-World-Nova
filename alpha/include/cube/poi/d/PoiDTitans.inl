// 2.2.224 CONTENT D: Titans' Graveyard (81): colossal domes where titans fell, rib-cage arches and skull hills
// (notes2222x\poi-d.md 3). Ivory bone on tan rock; gnoll hide and bone camps.
namespace d_titans {
inline Rgb ivory(){return rgb(222,210,178);}
inline Rgb oldBone(){return rgb(188,174,142);}
inline Rgb hide(){return rgb(150,112,74);}
inline Rgb marrow(){return rgb(236,224,170);}
// Bone, speckled and weathered darker toward its foot.
inline Rgb boneAt(const Build &b,int u,int v,int h,int g){return b.vary(h-g<3?oldBone():ivory(),u,v,h,6);}
// A giant rib: from its foot on the ground at (u0, v0) bowing up and over to (u1, v1, h1).
inline void rib(const Build &b,float u0,float v0,int g,float u1,float v1,int h1,float bulge,float r0,float r1)
{
    const float mu=(u0+u1)*.5f+(u0-u1)*bulge,mv=(v0+v1)*.5f+(v0-v1)*bulge*.2f;
    dset::curve(b,u0,v0,float(g),mu,mv,float(h1)+2.f,u1,v1,float(h1),r0,r1,[&](float,int U,int V,int H,Rgb &c,unsigned char &t){
        if(H<=g)return false;c=boneAt(b,U,V,H,g);t=Built;return true;});
}
// ------------------------------------------------------------------------------------------------------- large
inline void skullHill(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    const int sv=-6;
    const int A=std::min(12,dset::tallest(b,0,sv,24)/2+2);
    const float hc=float(g)+float(A)*.45f;   // half sunk
    // The cranium: a shell with its jaw open at the front and two great sockets above it.
    dset::shell(b,0.f,float(sv),hc,float(A)+1.f,float(A),float(A),2.2f,ivory(),[&](int u,int v,int h){
        if(h<=g)return true;
        const float fv=float(v-sv);
        if(fv>float(A)*.45f && std::abs(u)<=3 && h<=g+5)return true;                        // the mouth
        for(int e:{-1,1}){const float eu=float(u-e*A/2),eh=float(h)-(hc+float(A)*.25f);if(fv>0.f && eu*eu+eh*eh<=5.5f)return true;}   // sockets
        return false;});
    // Teeth hanging over the mouth.
    for(int u=-3;u<=3;u+=2)dset::S(b,u,sv+A-1,g+4,g+5,marrow());
    // The face: a heavy brow over the sockets, cheekbones jutting either side, the lower jaw lying open before it.
    const int eyeH=int(std::lround(hc+float(A)*.25f));
    for(int u=-A/2-3;u<=A/2+3;++u)dset::P(b,u,sv+A-1,eyeH+3,b.vary(ivory(),u,0,eyeH,5));
    for(int u=-A/2-3;u<=A/2+3;++u)dset::P(b,u,sv+A,eyeH+2,b.vary(oldBone(),u,0,eyeH,5));
    for(int e:{-1,1})b.blob(float(e*(A-1)),float(sv+A/2+1),float(eyeH-3),2.2f,2.6f,1.6f,[&](int U,int V,int H,Rgb &c,unsigned char &t){
        if(H<=g)return false;c=boneAt(b,U,V,H,g);t=Built;return true;});
    for(int e:{-1,1})dset::curve(b,float(e*(A-2)),float(sv+A/2),float(g+1),float(e*(A-3)),float(sv+A+6),float(g+1),0.f,float(sv+A+8),float(g+1),.8f,.8f,
        [&](float,int U,int V,int H,Rgb &c,unsigned char &t){if(H<=g)return false;c=boneAt(b,U,V,H,g);t=Built;return true;});
    for(int u=-4;u<=4;u+=2)dset::P(b,u,sv+A+7-std::abs(u)/2,g+2,marrow());
    // The brain-case floor: worn smooth, a chest where the mind was.
    dset::inlay(b,0,sv,float(A)-3.f,oldBone(),Built,-1.f,6);
    b.chest(0,sv-2,2);
    b.guard(0,sv+A+5,0);
    // Bones of the titan's neck trailing behind into the ground.
    for(int k=0;k<4;++k)b.blob(0.f,float(sv-A-3-k*4),float(g)+1.f,2.6f,1.6f,2.2f-float(k)*.3f,[&](int U,int V,int H,Rgb &c,unsigned char &t){
        if(H<=g)return false;c=boneAt(b,U,V,H,g);t=Built;return true;});
}
inline void ribCathedral(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    const int H=dset::tallest(b,0,0,20);
    // The spine along the nave's crown, the ribs from it to the ground either side.
    for(int v=-18;v<=14;v+=4) {
        for(int s:{-1,1})rib(b,float(s*10),float(v),g,0.f,float(v),g+H,.55f,1.3f,.8f);
    }
    for(int v=-19;v<=15;++v)dset::P(b,0,v,g+H+1,b.vary(ivory(),0,v,g+H,6));
    for(int v=-19;v<=15;v+=2){dset::P(b,-1,v,g+H+1,oldBone());dset::P(b,1,v,g+H+1,oldBone());dset::P(b,0,v,g+H+2,oldBone());}
    // The nave floor: a causeway of vertebra slabs.
    for(int v=-18;v<=14;++v)for(int u=-2;u<=2;++u)if(b.open(u,v))b.up(u,v,0,b.vary((v&3)==0?oldBone():ivory(),u,v,0,5));
    b.guard(0,-16,2);
    b.chest(0,-20,2);
}
inline void hand(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    // The palm: a low bone floor, the fingers curling up from its far edge, the thumb from its side.
    b.blob(0.f,-4.f,float(g),10.f,8.f,1.6f,[&](int U,int V,int H,Rgb &c,unsigned char &t){if(H<=g)return false;c=boneAt(b,U,V,H,g);t=Built;return true;});
    for(int u=-9;u<=9;++u)for(int v=0;v<=4;++v)if(b.open(u,v))dset::S(b,u,v,g+1,g+1,oldBone());   // the heel of the hand, a ramp in
    const int H=dset::tallest(b,0,-12,18);
    for(int f=0;f<4;++f) {
        const float u0=-7.5f+float(f)*5.f,top=float(g+H-(f==0||f==3?4:0));
        dset::curve(b,u0,-11.f,float(g+1),u0,-16.f,top,u0*.8f,-11.f,top-3.f,1.8f,1.1f,[&](float,int U,int V,int Hh,Rgb &c,unsigned char &t){
            if(Hh<=g)return false;c=boneAt(b,U,V,Hh,g);t=Built;return true;});
        for(int k=1;k<=2;++k)dset::P(b,int(u0),-16+k,int(top)-2*k,oldBone());   // the knuckles
    }
    dset::curve(b,10.f,-4.f,float(g+1),15.f,-2.f,float(g+8),12.f,2.f,float(g+11),1.8f,1.1f,[&](float,int U,int V,int Hh,Rgb &c,unsigned char &t){
        if(Hh<=g)return false;c=boneAt(b,U,V,Hh,g);t=Built;return true;});
    // The gnolls' camp in the palm: hide shelters on bone poles, a fire ring.
    for(int s:{-1,1}) {
        const int cu=s*5,cv=-5;
        for(int du:{-2,2})for(int dv:{-1,1})dset::S(b,cu+du,cv+dv,g+3,g+5,oldBone());
        for(int du=-2;du<=2;++du)for(int dv=-1;dv<=1;++dv)dset::P(b,cu+du,cv+dv,g+6,b.vary(hide(),cu+du,cv+dv,g,8));
    }
    dset::ring(b,0,-2,1.f,2.f,g+3,g+3,b.dark(),[](float){return false;});
    dset::P(b,0,-2,g+3,rgb(255,150,60),Glow);
    b.guard(0,-6,0);
    b.chest(0,-9,1,0,g+3);
}
inline void sword(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    const int H=std::min(dset::tallest(b,0,-14,16),14);
    const Rgb steel=rgb(120,122,130),rust=rgb(128,86,60);
    // The blade: a long wedge from the ground at the front rising toward the hilt, a block higher every two.
    for(int v=14;v>=-14;--v) {
        const int top=g+std::clamp((14-v)/2,0,H);
        for(int u=-2;u<=2;++u) {
            for(int h=g+1;h<=top;++h)dset::P(b,u,v,h,(std::abs(u)==2 || ((u*3+v+h+64)%9)==0)?b.vary(rust,u,v,h,8):b.vary(steel,u,v,h,5));
        }
        dset::P(b,0,v,top+((v&1)?0:0),shade(steel,14));   // the fuller's line
    }
    const int top=g+std::clamp(28/2,0,H);
    // The crossguard and grip at the high end; the pommel a rusty ball.
    dset::box(b,-7,-15,7,-16,top-1,top+1,rust);
    dset::box(b,-1,-16,1,-17,top+2,top+8,rgb(90,64,48));
    b.blob(0.f,-16.5f,float(top+10),2.f,2.f,2.f,[&](int U,int V,int Hh,Rgb &c,unsigned char &t){c=b.vary(rust,U,V,Hh,8);t=Built;return true;});
    // The broken tip lying off to one side.
    for(int k=0;k<8;++k)for(int w=-1;w<=1;++w)if(std::abs(w)<=1-k/6)dset::S(b,-12+k,6+w+k/3,g+1,g+1+(k<4?1:0),steel);
    b.chest(0,-14,1,0,top+2);
}
inline void marrowPits(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    // The pit, sunk six, with a femur across it on the way's line.
    for(int v=-12;v<=12;++v)for(int u=-12;u<=12;++u) {
        const float d=std::hypot(float(u),float(v));if(d>12.f || !b.open(u,v) || b.wet(u,v))continue;
        if(std::abs(u)<=1)continue;   // the bridge's line keeps the ground under it
        const int down=std::clamp(int(12.f-d)+1,0,6);
        b.level(u,v,g-down);
        if(down>=5 && ((u*7+v*3+64)%5)==0)b.up(u,v,0,marrow(),Glow);
    }
    dset::tube(b,0.f,13.f,float(g),.5f,0.f,float(g)+.4f,0.f,-13.f,float(g),1.6f,1.6f,ivory());
    for(int e:{-1,1})b.blob(0.f,float(e*14),float(g)+1.f,2.6f,2.2f,2.f,[&](int U,int V,int Hh,Rgb &c,unsigned char &t){if(Hh<=g)return false;c=boneAt(b,U,V,Hh,g);t=Built;return true;});
    b.guard(5,5,0);
    b.guard(0,-17,1);
    b.chest(0,-19,2);
}
// ------------------------------------------------------------------------------------------------------ medium
inline void vertebraStair(Build &b)
{
    const int g=b.middle(7);dset::settle(b,8,g,4);
    const int H=dset::tallest(b,0,-3,12);
    // A post of bone, vertebra discs spiralling up it, a block a step, to a ledge.
    dset::S(b,0,-3,g+1,g+H,oldBone());
    int k=0;
    for(;k<H-1;++k) {
        const float a=float(k)*.75f;
        const float cu=std::cos(a)*2.6f,cv=-3.f+std::sin(a)*2.6f;
        b.blob(cu,cv,float(g+1+k),1.6f,1.6f,.5f,[&](int U,int V,int Hh,Rgb &c,unsigned char &t){if(Hh!=g+1+k)return false;c=boneAt(b,U,V,Hh,g);t=Built;return true;});
    }
    for(int du=-2;du<=2;++du)for(int dv=-6;dv<=-4;++dv)dset::P(b,du,dv,g+H,ivory());
    b.chest(0,-5,1,0,g+H+1);
}
const wchar_t *const toothTexts[]={L"Press the cracked tooth",L"Read the carving on the capstone",L"Eight teeth stand round the stone, and one of them is cracked down the middle."};
inline void toothCircle(Build &b)
{
    const int g=b.middle(8);dset::settle(b,9,g,4);
    for(int q=0;q<8;++q) {
        const float a=float(q)*.7854f+.39f;
        const float u=std::cos(a)*7.f,v=std::sin(a)*7.f;
        b.blob(u,v,float(g)+3.f,1.6f,1.6f,3.2f,[&](int U,int V,int Hh,Rgb &c,unsigned char &t){
            if(Hh<=g)return false;
            if(q==5 && std::abs(int(std::lround(float(U)-u)))==0 && Hh>g+2)return false;   // the crack
            c=b.vary(Hh>g+5?ivory():oldBone(),U,V,Hh,6);t=Built;return true;});
        if(q==5)b.part(int(std::lround(u*.8f)),int(std::lround(v*.8f)),0,45,0);
    }
    // The capstone over the chest: a lid that lifts when the cracked tooth is pressed.
    for(int du=-1;du<=1;++du)for(int dv=-1;dv<=1;++dv){if(du||dv)dset::S(b,du,dv,g+1,g+1,b.dark());b.door(du,dv,g+2,ivory());}
    b.chest(0,0,2,Locked);
    b.read(0,2,45,1);
}
inline void moonPool(Build &b)
{
    const int g=b.middle(7);dset::settle(b,8,g,4);
    for(int v=-5;v<=5;++v)for(int u=-5;u<=5;++u){const float d=std::hypot(float(u),float(v));if(d<=4.6f)b.pool(u,v,g,2);
        else if(d<=6.f)b.up(u,v,0,b.vary(oldBone(),u,v,0,6));}
    for(int q=0;q<10;++q){const float a=float(q)*.628f;const int u=int(std::lround(std::cos(a)*5.4f)),v=int(std::lround(std::sin(a)*5.4f));if(q%2==0)dset::P(b,u,v,g+1,marrow(),Glow);}
    // The light falling on it: a pale ring on the roof above.
    for(int q=0;q<16;++q){const float a=float(q)*.3927f;const int u=int(std::lround(std::cos(a)*2.f)),v=int(std::lround(std::sin(a)*2.f));
        const int r=b.roof(u,v);if(r>-999)b.put(u,v,r-1,marrow(),Glow);}
    b.guard(0,-7,0);
}
inline void boneMarket(Build &b)
{
    const int g=b.middle(8);dset::settle(b,9,g,4);
    for(int k=0;k<3;++k) {
        const float a=-1.57f+float(k-1)*1.1f;
        const int cu=int(std::lround(std::cos(a)*6.f)),cv=int(std::lround(std::sin(a)*6.f));
        for(int du:{-1,1})for(int dv:{-1,1})dset::S(b,cu+du*2,cv+dv,g+1,g+4,oldBone());
        for(int du=-2;du<=2;++du)for(int dv=-1;dv<=1;++dv)dset::P(b,cu+du,cv+dv,g+5,b.vary(hide(),cu+du,cv+dv,g,10));
        dset::box(b,cu-1,cv,cu+1,cv,g+1,g+1,b.dark());
        dset::heap(b,cu,cv,g+1,1.f,ivory(),k);
    }
    // The bone throne of the market boss.
    dset::box(b,-1,3,1,4,g+1,g+1,oldBone());dset::box(b,-1,4,1,4,g+2,g+4,ivory());dset::P(b,-1,4,g+5,ivory());dset::P(b,1,4,g+5,ivory());
    b.guard(0,0,0);
    b.chest(0,-6,1);
}
inline void eyeSocket(Build &b)
{
    const int g=b.middle(6);dset::settle(b,7,g,4);
    // A great socket of bone set in the wall, a glowing pool in its hollow.
    for(int u=-5;u<=5;++u)for(int v=-9;v<=-3;++v)if(!b.open(u,v))b.dig(u,v,g,g+9);
    for(int u=-6;u<=6;++u)for(int h=g+1;h<=g+10;++h){const float e=std::hypot(float(u)/6.f,float(h-g-5)/5.f);
        if(e>=.82f && e<=1.08f)dset::P(b,u,-3,h,b.vary(ivory(),u,-3,h,6));}
    for(int u=-3;u<=3;++u)for(int v=-8;v<=-5;++v)b.pool(u,v,g,2);
    for(int q=0;q<5;++q)dset::P(b,-3+int(b.hash(q)%7u),-8+int(b.hash(q,1)%4u),g+1,marrow(),Glow);
    b.chest(4,-6,0);
}
inline void carrionRoost(Build &b)
{
    const int g=b.middle(7);dset::settle(b,8,g,4);
    // The pelvis: two great curved blades of bone round a bowl of sticks.
    for(int s:{-1,1})dset::curve(b,float(s*2),4.f,float(g+1),float(s*9),-1.f,float(g+7),float(s*3),-6.f,float(g+2),1.6f,1.2f,[&](float,int U,int V,int Hh,Rgb &c,unsigned char &t){
        if(Hh<=g)return false;c=boneAt(b,U,V,Hh,g);t=Built;return true;});
    for(int v=-4;v<=2;++v)for(int u=-4;u<=4;++u)if(u*u+(v+1)*(v+1)<=12 && (u*5+v*3+64)%3)dset::P(b,u,v,g+1,b.vary(rgb(98,76,56),u,v,g,10),Wood);
    b.guard(0,-2,0);
    b.chest(0,-1,1,0,g+2);
}
inline void footprint(Build &b)
{
    const int g=b.middle(8);dset::settle(b,9,g,4);
    auto inside=[&](int u,int v){
        const float heel=std::hypot(float(u)/3.5f,float(v-5)/3.f),sole=std::hypot(float(u)/4.5f,float(v+1)/5.f);
        if(heel<=1.f || sole<=1.f)return true;
        for(int t=0;t<5;++t){const float tu=-4.f+float(t)*2.f,tv=-7.5f+std::fabs(float(t)-1.f)*.6f;if(std::hypot(float(u)-tu,float(v)-tv)<=1.2f)return true;}
        return false;};
    for(int v=-9;v<=9;++v)for(int u=-6;u<=6;++u)if(inside(u,v))b.pool(u,v,g-1,2);
    // Pale flowers grow along its rim.
    for(int q=0;q<14;++q){const int u=-6+int(b.hash(q)%13u),v=-9+int(b.hash(q,1)%19u);
        if(!inside(u,v) && (inside(u+1,v)||inside(u-1,v)||inside(u,v+1)||inside(u,v-1)) && b.open(u,v)){dset::P(b,u,v,g+1,rgb(80,110,60),Leaf);dset::P(b,u,v,g+2,marrow(),Glow);}}
}
// ------------------------------------------------------------------------------------------------------- small
inline void carver(Build &b)
{
    const int g=b.middle(3);dset::settle(b,4,g,3);
    dset::box(b,-3,-1,0,-1,g+1,g+2,hide());dset::box(b,-3,-1,-3,-1,g+1,g+1,b.dark());
    // the idol: a squat titan head of bone, its face cut only as far as the teeth
    dset::box(b,1,-3,3,-2,g+1,g+5,ivory());
    dset::P(b,1,-1,g+4,rgb(40,36,32));dset::P(b,3,-1,g+4,rgb(40,36,32));
    for(int u=1;u<=3;++u)dset::P(b,u,-1,g+2,(u&1)?marrow():oldBone());
    dset::heap(b,0,1,g,1.4f,oldBone(),3);
    b.scenery(-1,1,12);
}
inline void fingernail(Build &b)
{
    const int g=b.middle(3);dset::settle(b,4,g,3);
    for(int u=-3;u<=3;++u){const int bow=int(std::lround(float(u*u)*.25f));for(int h=g+1;h<=g+6-std::abs(u)/2;++h)dset::P(b,u,bow-1,h,b.vary(h>g+4?marrow():ivory(),u,0,h,5));}
}
inline void cairn(Build &b)
{
    const int g=b.middle(3);dset::settle(b,3,g,3);
    // a mound of small skulls: pale domes, a dark socket now and then facing out
    for(int k=0;k<4;++k)for(int du=-2;du<=2;++du)for(int dv=-2;dv<=2;++dv){if(du*du+dv*dv>(4-k)*(4-k)/2+1)continue;
        const bool socket=k<3 && (du*du+dv*dv>=(3-k)) && ((du*3+dv*5+k*7+64)%4)==0;
        dset::P(b,du,dv-1,g+1+k,socket?rgb(40,36,32):b.vary(ivory(),du,dv,k,8));}
    b.chest(0,2,0);
}
inline void tuskArch(Build &b)
{
    const int g=b.middle(4);dset::settle(b,5,g,3);
    const int H=dset::tallest(b,0,0,9);
    for(int s:{-1,1})dset::curve(b,float(s*4),0.f,float(g+1),float(s*3),0.f,float(g+H),float(-s),0.f,float(g+H-1),1.4f,.6f,[&](float t,int U,int V,int Hh,Rgb &c,unsigned char &ty){
        if(Hh<=g)return false;c=b.vary(t>.8f?marrow():ivory(),U,V,Hh,5);ty=Built;return true;});
}
inline void marrowSpring(Build &b)
{
    const int g=b.middle(3);dset::settle(b,4,g,3);
    dset::tube(b,-4.f,-1.f,float(g+1),0.f,-1.f,float(g+2),4.f,-1.f,float(g+1),1.4f,1.4f,oldBone());
    for(int u=-1;u<=1;++u){b.put(u,-1,g+2,marrow(),Glow);}
    for(int v=0;v<=2;++v)for(int u=-1;u<=1;++u)b.up(u,v,0,marrow(),Glow);
    b.scenery(2,2,45);
}
const wchar_t *const lineTexts[]={L"Read the measurer's tag",L"Forty-one paces from knuckle to wrist. I have stopped trying to guess how tall it stood."};
inline void measuringLine(Build &b)
{
    const int g=b.middle(4);dset::settle(b,5,g,3);
    dset::tube(b,-5.f,-1.f,float(g+1),0.f,-1.f,float(g+1),5.f,-1.f,float(g+1),1.2f,1.2f,ivory());
    for(int u=-5;u<=5;u+=5){dset::S(b,u,1,g+1,g+2,rgb(96,72,52),Wood);}
    for(int u=-5;u<=5;++u)dset::P(b,u,1,g+2,rgb(170,140,90));
    b.read(0,2,45,0);
}
inline void hammock(Build &b)
{
    const int g=b.middle(3);dset::settle(b,4,g,3);
    for(int s:{-1,1})rib(b,float(s*4),-1.f,g,float(s)*1.5f,-1.f,g+6,.35f,.9f,.6f);
    for(int u=-2;u<=2;++u)dset::P(b,u,-1,g+2+(std::abs(u)==2?1:0),b.vary(hide(),u,0,g,8));
    b.scenery(0,1,18);
}
inline void shield(Build &b)
{
    const int g=b.middle(3);dset::settle(b,4,g,3);
    dset::tube(b,-4.f,-1.f,float(g+1),0.f,-1.f,float(g+2),4.f,-1.f,float(g+1),1.6f,1.4f,ivory());
    for(int u=-1;u<=1;++u)for(int h=g+3;h<=g+5;++h)dset::P(b,u,-1,h,(u==0 && h==g+4)?rgb(200,170,80):rgb(140,40,40));
    b.chest(0,1,0);
}
}   // namespace d_titans
constexpr Def d_titansSet[]={
    {"titans.skull",L"The Skull Hill","A titan's skull lies half buried, and the way in is through its teeth.",Large,FitRegion,32,24,10,0,&d_titans::skullHill,{},nullptr},
    {"titans.ribs",L"The Ribcage Cathedral","A titan's ribs make a cathedral nobody built.",Large,FitRegion,32,22,10,0,&d_titans::ribCathedral,{},nullptr},
    {"titans.hand",L"The Fallen Hand","Gnolls have made a camp in a dead titan's open palm.",Large,FitRegion,32,20,9,0,&d_titans::hand,{},nullptr},
    {"titans.sword",L"The Titan's Sword","A titan's sword lies broken in the ground, and its blade is a hill to climb.",Large,FitRegion,32,20,9,0,&d_titans::sword,{},nullptr},
    {"titans.pits",L"The Marrow Pits","A thighbone bridges a pit of grubs, and the cyclops waits at the end of it.",Large,FitRegion,32,12,8,1,&d_titans::marrowPits,{},nullptr},
    {"titans.vertebrae",L"The Vertebra Stair","Vertebrae as big as tables spiral up a post of bone to a ledge.",Medium,FitFloor,8,14,9,0,&d_titans::vertebraStair,{},nullptr},
    {"titans.teeth",L"The Tooth Circle","Eight great teeth stand in a ring round a capstone, one of them cracked.",Medium,FitFloor,9,9,10,0,&d_titans::toothCircle,
     {PuzzleAll,1,nullptr,0,L"The capstone will not shift.",L"The cracked tooth sinks with a grind and the capstone lifts."},d_titans::toothTexts},
    {"titans.moonpool",L"The Moon Pool","The werewolves come to drink where a pale light falls on the water.",Medium,FitFloor,8,10,9,0,&d_titans::moonPool,{},nullptr},
    {"titans.market",L"The Bone Market","The gnolls trade in bones here, under hides on bone poles.",Medium,FitFloor,9,8,9,0,&d_titans::boneMarket,{},nullptr},
    {"titans.socket",L"The Eye Socket Grotto","A titan's eye socket is set in the wall, with a glowing pool where the eye was.",Medium,FitWall,7,12,8,0,&d_titans::eyeSocket,{},nullptr},
    {"titans.roost",L"The Carrion Roost","Carrion bats nest in the bowl of a titan's hip.",Medium,FitFloor,8,9,9,0,&d_titans::carrionRoost,{},nullptr},
    {"titans.footprint",L"The Last Footprint","A titan's last step is pressed into the floor, full of water and flowers.",Medium,FitFloor,9,6,9,0,&d_titans::footprint,{},nullptr},
    {"titans.carver",L"The Bone Carver's Bench","A gnoll was carving an idol from titan bone and never finished.",Small,FitFloor,4,6,9,0,&d_titans::carver,{},nullptr},
    {"titans.nail",L"The Giant Fingernail","A curved plate of ivory stands in the rubble: one fingernail.",Small,FitFloor,4,8,9,0,&d_titans::fingernail,{},nullptr},
    {"titans.cairn",L"The Ossuary Cairn","Somebody piled small skulls into a cairn, an offering to the big ones.",Small,FitFloor,4,6,9,0,&d_titans::cairn,{},nullptr},
    {"titans.tusks",L"The Crossed Tusks","Two tusks lean together over the path like an arch.",Small,FitFloor,5,11,9,0,&d_titans::tuskArch,{},nullptr},
    {"titans.marrow",L"The Marrow Seep","Pale marrow still seeps glowing from a cracked bone.",Small,FitFloor,4,5,8,0,&d_titans::marrowSpring,{},nullptr},
    {"titans.line",L"The Measuring Line","Somebody pegged a line along a bone to measure the titan, and gave up.",Small,FitFloor,5,5,8,0,&d_titans::measuringLine,{},d_titans::lineTexts},
    {"titans.hammock",L"The Rib Hammock","A hide hammock hangs between two small ribs.",Small,FitFloor,4,8,8,0,&d_titans::hammock,{},nullptr},
    {"titans.shield",L"The Shield in the Bone","A knight's shield is stuck fast in a titan's bone.",Small,FitFloor,4,7,8,0,&d_titans::shield,{},nullptr},
};
