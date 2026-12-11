// Salt Flats (27): blinding white salt pans, brine terraces, salt pillars (CONTENT B, notes2222x\poi-b.md).
namespace saltB {
using namespace kitB;
inline Rgb salt(const Build &b){return mix(b.accent(),rgb(246,244,238),10);}
inline Rgb crust(const Build &b){return mix(b.second(),rgb(232,228,218),8);}
inline Rgb brineGlow(const Build &b){return mix(rgb(150,214,206),b.shine(),6);}

// L1 The Mirror Pan: a level sheet of brine across the region, halite islands, one crowned salt pillar.
inline void mirror(Build &b) {
    const int R=b.r,g=b.middle(R/2);
    disc(0,0,float(R)*.78f,[&](int u,int v,float){
        const int gg=b.ground(u,v);
        if(!buildable(b,u,v) || gg>g+2)return;
        b.pool(u,v,g,1);
    });
    for(int k=0;k<6;++k) {
        int u,v;polar(float(k)*1.047f+b.frac(k)*.6f,float(R)*(.34f+.24f*b.frac(k,1)),u,v);
        if(std::abs(u)<5 || std::abs(v)<5)continue;
        const float s=1.6f+2.6f*b.frac(k,2);
        tiltCube(b,float(u),float(v),float(g)+s*.35f,s,b.frac(k,3)*3.f,.35f+.4f*b.frac(k,4),salt(b),brineGlow(b),k%2==0);
    }
    // the crowned pillar (beside the middle, so the way passes it)
    const int pu=6,pv=-3,top=std::min(g+18,b.roof(pu,pv)-3);
    b.pillar(pu,pv,g-1,top,2.2f,salt(b),Built,5);
    b.pillar(pu,pv,top+1,top+1,3.2f,crust(b),Built,3);
    tiltCube(b,float(pu),float(pv),float(top+3),1.6f,.7f,.6f,rgb(255,255,255),b.shine(),true);
}
// L2 The Pillar Quarry: ten carved pillars round an arena of cut blocks; the mini-boss and a great chest behind.
inline void quarry(Build &b) {
    const int R=b.r;
    const Rgb s=salt(b),cut=crust(b);
    for(int k=0;k<10;++k) {
        int u,v;polar(float(k)*.6283f+.31f,float(R)*.62f,u,v);
        const int g=b.ground(u,v);if(g<=-999)continue;
        const int top=std::min(g+14,b.roof(u,v)-2);
        box(b,u-2,u+2,v-2,v+2,g-2,top-2,s,Built,6);
        box(b,u-3,u+3,v-3,v+3,top-1,top-1,cut,Built,3);
        box(b,u-1,u+1,v-1,v+1,top,top+1,s,Built,4);
        // a cut block or two at its foot
        const int cu=u+(u>0?-4:4),cv=v+(v>0?-3:3);const int cg=b.ground(cu,cv);
        if(cg>-999 && (k%3)!=1)box(b,cu,cu+1,cv,cv+1,cg+1,cg+2,cut,Built,5);
    }
    b.guard(0,0,2);
    const int cv=-int(float(R)*.78f);
    const int cg=b.ground(0,cv);
    if(cg>-999){box(b,-2,2,cv-1,cv+1,cg-1,cg,cut,Built,3);b.chest(0,cv,2,0,cg+1);}
}
// L3 The Evaporation Stair: rimstone terraces of brine down to a lit pool; three sluice levers opened together
// (within a minute) thin the crust over the chest at the bottom.
const wchar_t *const stairTexts[]={L"Pull the upper sluice",L"Pull the middle sluice",L"Pull the lower sluice",
    L"Read the brine-worker's stone",L"The sluices drain as one, or the crust sets again before you reach the last."};
inline void stair(Build &b) {
    const int R=b.r,g=b.middle(R/3);
    const float span=float(R)*.62f;
    const int steps=6;
    disc(0,0,span,[&](int u,int v,float d){
        if(!buildable(b,u,v))return;
        const int k=std::min(steps,int((span-d)/(span/float(steps)))+1);
        const int lv=g-k+1;
        const float edge=span-float(k)*(span/float(steps));
        if(d-edge<1.2f && k<steps){b.level(u,v,lv);inlay(b,u,v,b.vary(rgb(246,244,238),u,v,lv,3));}   // the rim
        else b.pool(u,v,lv,1);
    });
    // the bottom pool, lit from its bed
    disc(0,0,4.5f,[&](int u,int v,float){b.pool(u,v,g-steps+1,2);b.glow(u,v,g-steps-1,brineGlow(b));});
    // the crust dome over the chest, beside the pool
    const int cu=0,cv=-int(span)+3,cg=g-1;
    b.flatten(3,cg,2,cu,cv);
    disc(cu,cv,3.2f,[&](int u,int v,float d){
        for(int h=cg+1;h<=cg+4;++h){const float z=float(h-cg);if(d*d+z*z*0.9f>11.f)continue;
            if(d*d+z*z*0.9f<5.5f)continue;
            if(v>cv && std::abs(u-cu)<=1 && h<=cg+2)b.door(u,v,h,crust(b));else b.put(u,v,h,b.vary(rgb(240,238,230),u,v,h,4));}
    });
    b.chest(cu,cv,2,Locked,cg+1);
    for(int k=0;k<3;++k){int u,v;polar(1.9f+float(k)*1.15f,span*(.95f-.3f*float(k)),u,v);const int gg=b.ground(u,v);if(gg>-999)b.part(u,v,k,9,k);}
    b.read(5,int(span)+2,45,3);
}
// L4 The Old Salt Cut: a quarried mesa of stepped salt benches, a timber hoist on its top, carts and a cold camp.
inline void cut(Build &b) {
    const int R=b.r;
    const int mu=0,mv=-int(float(R)*.42f);
    const int g=b.middle(6,mu,mv);
    const Rgb s=salt(b),c=crust(b),wood=rgb(104,82,58);
    // the mesa: rising one block every two from its rim (walkable benches on every side), top 8 up
    disc(mu,mv,16.f,[&](int u,int v,float d){
        const int gg=b.ground(u,v);if(gg<=-999 || b.wet(u,v))return;
        const int lift=std::min(8,int((16.f-d)/2.f));
        const int h=std::max(gg,g+lift);
        if(h>gg)col(b,u,v,gg+1,h,(lift%2)?s:c,Built,5);
    });
    const int top=g+8;
    // the hoist: two posts and a beam with a hanging block
    col(b,mu-3,mv-2,top+1,top+7,wood,Wood,3);col(b,mu+3,mv-2,top+1,top+7,wood,Wood,3);
    for(int u=mu-4;u<=mu+4;++u)b.put(u,mv-2,top+8,wood,Wood);
    col(b,mu,mv-2,top+5,top+7,rgb(70,60,50),Wood,0);
    box(b,mu,mu+1,mv-2,mv-1,top+3,top+4,s,Built,4);
    b.chest(mu-1,mv+1,1,0,top+1);
    // carts at the mesa's foot and a cold camp
    for(int k=0;k<2;++k){const int u=mu+(k?11:-11),v=mv+9;const int gg=b.ground(u,v);if(gg<=-999)continue;
        box(b,u-1,u+1,v-2,v+2,gg+2,gg+3,wood,Wood,3);box(b,u-1,u+1,v-1,v+1,gg+4,gg+4,s,Built,4);
        b.put(u-2,v-1,gg+1,rgb(60,52,44),Wood);b.put(u+2,v-1,gg+1,rgb(60,52,44),Wood);b.put(u-2,v+1,gg+1,rgb(60,52,44),Wood);b.put(u+2,v+1,gg+1,rgb(60,52,44),Wood);}
    {const int u=R/2,v=R/4;const int gg=b.ground(u,v);if(gg>-999){tent(b,u,v,gg,3,4,rgb(176,160,128));leavings(b,u-4,v+3,1);}}
    b.guard(-10,mv,0);b.guard(10,mv-4,0);b.guard(mu,mv,1);
}
// L5 Hall of Hexes: a forest of great cubic salt crystals tipped on their corners; a spring with a seat at its heart.
inline void hexes(Build &b) {
    const int R=b.r,g=b.middle(6);
    int made=0;
    for(int k=0;k<40 && made<14;++k) {
        int u,v;polar(b.frac(k)*6.283f,float(R)*(.22f+.62f*std::sqrt(b.frac(k,1))),u,v);
        if(std::abs(u)<5 || std::abs(v)<5)continue;
        const int gg=b.ground(u,v);if(gg<=-999 || b.wet(u,v))continue;
        const float s=2.f+4.5f*b.frac(k,2)*b.frac(k,5)+1.5f*b.frac(k,6);
        if(gg+int(s*2.2f)>=b.roof(u,v)-2)continue;
        tiltCube(b,float(u),float(v),float(gg)+s*.5f,s,b.frac(k,3)*3.14f,.5f+.3f*b.frac(k,4),salt(b),brineGlow(b),s>3.5f);
        ++made;
    }
    disc(0,0,3.5f,[&](int u,int v,float){b.pool(u,v,g,2);b.glow(u,v,g-2,brineGlow(b));});
    ring(0,0,3.6f,4.6f,[&](int u,int v,float){inlay(b,u,v,rgb(246,244,238));});
    box(b,5,6,1,2,g+1,g+1,crust(b),Built,3);
    b.scenery(5,3,15);
}
// M1 Brine Spring Basin: a bubbling round pool in a white lip, plates of salt like lilies on it.
inline void spring(Build &b) {
    const int g=pad(b,6);
    disc(0,0,4.2f,[&](int u,int v,float){b.pool(u,v,g,2);b.glow(u,v,g-2,brineGlow(b));});
    ring(0,0,4.3f,5.6f,[&](int u,int v,float d){inlay(b,u,v,rgb(244,242,236));if(d<5.f && ((u+v)&1))b.up(u,v,1,crust(b));});
    for(int k=0;k<4;++k){int u,v;polar(b.frac(k)*6.28f,1.5f+1.8f*b.frac(k,1),u,v);b.put(u,v,g,rgb(250,250,246));if(k&1)b.put(u+1,v,g,rgb(250,250,246));}
}
// M2 The Saltback Fold: a pen of salt boulders, a cairn of shed horns, the rams that keep it.
inline void fold(Build &b) {
    const int g=pad(b,8);
    for(int k=0;k<11;++k){int u,v;polar(float(k)*.571f+2.0f,7.f,u,v);if(v>4 && std::abs(u)<3)continue;
        b.blob(float(u),float(v),float(g+1),1.8f,1.8f,1.6f,[&](int x,int y,int h,Rgb &c,T &t){c=b.vary(salt(b),x,y,h,6);t=Rock;return h>g;});}
    const Rgb horn=rgb(214,200,170);
    cairn(b,0,-1,3,crust(b));
    for(int k=0;k<5;++k){int u,v;polar(float(k)*1.26f,1.4f,u,v);
        for(int z=0;z<4;++z){int du,dv;polar(float(k)*1.26f+float(z)*.5f,1.4f+float(z)*.5f,du,dv);b.put(du,dv-1,g+3+z/2,horn);}}
    b.chest(0,2,1);
    b.guard(-3,-4,0);
}
// M3 The Three Pillars: carved wave, sun and fish pillars before a sealed niche; a mural says the order.
const wchar_t *const pillarTexts[]={L"Touch the wave pillar",L"Touch the sun pillar",L"Touch the fish pillar",
    L"Read the salt-cutters' mural",L"Painted fish swim toward a sun, and the sun sinks into a wave."};
inline void pillars(Build &b) {
    const int g=pad(b,6);
    const int w=std::max(b.wall,-b.r-4);
    wallMass(b,w,4,12);
    const Rgb s=salt(b),c=crust(b);
    // the niche, dug into the wall, its door a slab of salt
    const int deep=std::max(1,std::min(3,rockDepth(b,w,1,3)));
    for(int v=w-deep;v<=w;++v)for(int u=-1;u<=1;++u)b.dig(u,v,g,g+5);
    for(int u=-1;u<=1;++u)for(int h=g+1;h<=g+3;++h)b.door(u,w,h,c);
    b.chest(0,w-deep+1,2,Locked,g+1);
    const int pv=w+3;
    for(int k=0;k<3;++k){
        const int u=-5+k*5;
        box(b,u-1,u+1,pv-1,pv+1,g+1,g+7,s,Built,5);box(b,u-2,u+2,pv-2,pv+2,g+8,g+8,c,Built,3);
        // the glyph on its front face
        const int f=pv+2;
        if(k==0){for(int du=-1;du<=1;++du)b.glow(u+du,f,g+5+(du==0),b.shine());}
        else if(k==1){b.glow(u,f,g+5,rgb(255,236,170));b.glow(u-1,f,g+5,rgb(255,236,170));b.glow(u+1,f,g+5,rgb(255,236,170));b.glow(u,f,g+6,rgb(255,236,170));b.glow(u,f,g+4,rgb(255,236,170));}
        else {b.glow(u-1,f,g+5,rgb(150,214,206));b.glow(u,f,g+5,rgb(150,214,206));b.glow(u+1,f,g+6,rgb(150,214,206));b.glow(u+1,f,g+4,rgb(150,214,206));}
        b.part(u,pv+3,k,45,k);
    }
    b.read(7,pv+2,45,3);
}
// M4 Stranded Caravan: two salt sledges, an awning fallen in, a tally board.
const wchar_t *const caravanTexts[]={L"Read the tally board",L"Forty blocks loaded. The brine came up in the night and the runners stuck fast. We walk from here."};
inline void caravan(Build &b) {
    const int g=pad(b,7);
    const Rgb wood=rgb(110,86,60),s=salt(b),cloth=rgb(178,150,112);
    for(int k=0;k<2;++k){const int u=k?3:-4,v=k?-2:1;
        for(int dv=-3;dv<=3;++dv){b.put(u-1,v+dv,g+1,wood,Wood);b.put(u+1,v+dv,g+1,wood,Wood);}
        b.put(u-1,v+4,g+2,wood,Wood);b.put(u+1,v+4,g+2,wood,Wood);
        box(b,u-1,u+1,v-3,v+2,g+2,g+2,wood,Wood,3);box(b,u-1,u+1,v-2,v+1,g+3,g+3+k,s,Built,5);}
    // the awning, fallen across poles
    col(b,-6,-5,g+1,g+4,wood,Wood,2);col(b,0,-6,g+1,g+2,wood,Wood,2);
    for(int u=-6;u<=0;++u){const int h=g+4-(u+6)*2/6;b.put(u,-5,h,cloth,Wood);b.put(u,-4,h,cloth,Wood);}
    col(b,5,4,g+1,g+3,wood,Wood,2);
    b.read(5,5,45,0);
    b.chest(-4,5,1);
}
// M5 The Pickled Leviathan: a vast skeleton half sunk in the pan, crusted white.
inline void leviathan(Build &b) {
    const int g=pad(b,8);
    ribcage(b,0,-9,6,g-1,8,6,mix(rgb(236,230,214),salt(b),6),true);
    for(int v=-15;v<-9;++v)b.put(0,v,g+((v+15)/3),rgb(230,226,210));   // the tail into the salt
    for(int k=0;k<5;++k){int u,v;polar(b.frac(k)*6.28f,8.f+2.f*b.frac(k,1),u,v);inlay(b,u,v,rgb(246,244,238));}
}
// M6 The Brine Hag's Circle: standing salt stones round an iron cauldron of brine; fish drying on poles.
const wchar_t *const hagTexts[]={L"Read the scratched stone",L"Salt for the meat, brine for the bones, and nothing for the ones who come asking."};
inline void hag(Build &b) {
    const int g=pad(b,6);
    for(int k=0;k<7;++k){int u,v;polar(float(k)*.8976f,5.f,u,v);if(v>3 && std::abs(u)<2)continue;
        box(b,u,u+1,v,v+1,g+1,g+3+int(b.frac(k)*2.f),salt(b),Built,6);}
    const Rgb iron=rgb(58,56,60);
    ring(0,0,.9f,2.1f,[&](int u,int v,float){col(b,u,v,g+1,g+2,iron,Built,3);});
    disc(0,0,1.f,[&](int u,int v,float){b.put(u,v,g+1,iron);b.glow(u,v,g+2,rgb(120,190,170));});
    const Rgb wood=rgb(100,80,58),fish=mix(b.accent(),rgb(170,150,120),8);
    for(int k=0;k<2;++k){const int u=k?3:-3,v=-3;col(b,u,v,g+1,g+4,wood,Wood,2);b.put(u-1,v,g+4,wood,Wood);b.put(u+1,v,g+4,wood,Wood);
        b.put(u-1,v,g+3,fish,Wood);b.put(u+1,v,g+3,fish,Wood);}
    b.read(0,3,45,0);
    b.chest(2,1,1);
}
// M7 The Salt Garden: branching salt flowers round a shallow pool, their tips alight.
inline void garden(Build &b) {
    const int g=pad(b,7);
    disc(0,0,2.5f,[&](int u,int v,float){b.pool(u,v,g,1);});
    for(int k=0;k<26;++k){int u,v;polar(b.frac(k)*6.283f,3.2f+3.6f*b.frac(k,1),u,v);
        if(!buildable(b,u,v))continue;
        const int hgt=1+int(b.frac(k,2)*4.f);
        col(b,u,v,g+1,g+hgt,rgb(244,242,236),Built,3);
        if(hgt>=3){b.put(u+1,v,g+hgt-1,rgb(240,238,232));b.put(u,v+1,g+hgt-2,rgb(240,238,232));}
        if(k%3==0)b.glow(u,v,g+hgt+1,rgb(236,248,246));}
}
// S1 Salt-lick Shrine: a block worn hollow by tongues, an offering bowl before it.
inline void lick(Build &b) {
    const int g=pad(b,3);
    box(b,-1,1,-2,0,g+1,g+3,salt(b),Built,6);
    b.hollow(0,-1,g+3);b.hollow(0,0,g+3);   // the lick's hollow
    b.scenery(0,2,56);
}
// S2 The Crusted Wanderer: a traveller sat down and the salt grew over him.
inline void wanderer(Build &b) {
    const int g=pad(b,3);
    disc(0,0,2.2f,[&](int u,int v,float d){if(d>1.2f)b.up(u,v,1,rgb(244,242,236));});
    box(b,1,1,-1,0,g+1,g+2,rgb(120,92,64),Wood,3);
    b.scenery(0,0,44);
}
// S3 The Lone Cube: one great tipped crystal, a niche in its foot and a chest in the niche.
inline void lone(Build &b) {
    const int g=pad(b,5);
    tiltCube(b,0.f,-1.f,float(g+3),3.6f,.6f,.62f,salt(b),brineGlow(b),true);
    for(int u=-1;u<=1;++u)for(int v=1;v<=3;++v)for(int h=g+1;h<=g+2;++h)b.hollow(u,v,h);
    b.chest(0,2,1);
}
// S4 The Fly Pool: a stagnant brine pool, a ram's bones at its edge, flies over it.
inline void flies(Build &b) {
    const int g=pad(b,4);
    disc(0,0,2.6f,[&](int u,int v,float){b.pool(u,v,g,1);});
    ring(0,0,2.7f,3.6f,[&](int u,int v,float){inlay(b,u,v,mix(crust(b),rgb(190,180,150),5));});
    bones(b,3,-2,rgb(222,214,196));
    b.guard(0,3,0);
}
// S5 The Pillar of Tallies: a salt pillar scratched with rows of miners' tallies.
inline void tallies(Build &b) {
    const int g=pad(b,3);
    box(b,-1,0,-1,0,g+1,g+9,salt(b),Built,5);
    for(int h=g+2;h<=g+8;h+=2)for(int u=-1;u<=0;++u)if(b.frac(u,h)<.7f)b.put(u,1,h,b.dark(),Built);
    for(int h=g+2;h<=g+8;h+=2)if(b.frac(5,h)<.6f)b.put(1,-1,h,b.dark(),Built);
    b.scenery(0,2,45);
}
// S6 The Cairn of Blocks: cut salt blocks stacked as a waymark, a light set on its top.
inline void cairnB(Build &b) {
    const int g=pad(b,3);
    box(b,-1,1,-1,1,g+1,g+2,salt(b),Built,5);box(b,-1,0,0,1,g+3,g+4,crust(b),Built,4);box(b,0,0,0,0,g+5,g+5,salt(b),Built,3);
    b.glow(0,0,g+6,rgb(250,250,246));
}
// S7 The Salt Chime: a low chamber off the pan hung with thin salt drips that ring when touched.
inline void chime(Build &b) {
    const int g=pad(b,2);
    const int w=std::max(b.wall,-b.r-4);
    wallMass(b,w,4,12);
    const int R=std::min(4,std::max(1,(rockDepth(b,w,4,9)-1)/2)),c=w-R-1;   // a low room behind the wall, a doorway to it
    for(int v=c-R;v<=w;++v)for(int u=-R;u<=R;++u){
        if(v<w-1 && dist(float(u),float(v-c))>float(R)+.3f)continue;
        if(v>=w-1 && std::abs(u)>1)continue;
        b.dig(u,v,g,g+6);
    }
    for(int k=0;k<18;++k){int u,v;polar(b.frac(k)*6.283f,float(R)*b.frac(k,1),u,v);v+=c;if(v>w-2)continue;
        const int len=1+int(b.frac(k,2)*4.f);
        for(int z=0;z<len;++z)b.put(u,v,g+5-z,rgb(244,242,236));
        if(len>=4)b.glow(u,v,g+1,rgb(236,248,246));}
    b.glow(0,c,g+1,rgb(236,248,246));
}
// S8 The Brine Window: a thin wall of salt in a cleft, lit from behind.
inline void window(Build &b) {
    const int g=pad(b,3);
    const int w=std::max(b.wall,-b.r-4);
    wallMass(b,w,4,12);
    // a cleft three wide, the salt pane set a block back in it, a lit pocket behind
    for(int u=-1;u<=1;++u)b.dig(u,w,g,g+7);
    const int deep=std::max(2,std::min(4,rockDepth(b,w,2,4)));
    for(int v=w-deep;v<=w-1;++v)for(int u=-2;u<=2;++u)b.dig(u,v,g,g+7);
    for(int u=-1;u<=1;++u)for(int h=g+1;h<=g+6;++h)b.glow(u,w-1,h,mix(rgb(246,240,226),b.shine(),(u+h)&3));
    for(int h=g+1;h<=g+6;++h){b.put(-2,w-1,h,b.vary(b.main(),-2,w-1,h,4),Rock);b.put(2,w-1,h,b.vary(b.main(),2,w-1,h,4),Rock);}
    b.glow(0,w-deep+1,g+3,rgb(255,240,210));
}
constexpr Def set[]={
    {"salt.mirror",L"The Mirror Pan","A sheet of brine so still and level that the salt islands stand twice over in it.",
     Large,FitRegion,34,12,10,0,&mirror,{},nullptr},
    {"salt.quarry",L"The Pillar Quarry","Carved salt pillars ring a quarry floor where something heavy still keeps the cutters away.",
     Large,FitRegion,34,16,9,1,&quarry,{},nullptr},
    {"salt.stair",L"The Evaporation Stair","Brine terraces step down to a lit pool, their sluices once worked together by the salt-makers.",
     Large,FitRegion,34,8,9,0,&stair,{PuzzleTimed,3,nullptr,60,L"The crust is already setting again.",L"The crust cracks and slides into the pool."},stairTexts},
    {"salt.cut",L"The Old Salt Cut","An abandoned salt working cut into a stepped mesa, its hoist still standing on top.",
     Large,FitRegion,34,14,10,0,&cut,{},nullptr},
    {"salt.hexes",L"Hall of Hexes","Halite crystals the size of houses stand tipped on their corners around a quiet spring.",
     Large,FitRegion,34,16,10,0,&hexes,{},nullptr},
    {"salt.spring",L"The Brine Spring","A round spring bubbles up through a lip of white salt, flat salt plates floating on it.",
     Medium,FitFloor,6,6,10,0,&spring,{},nullptr},
    {"salt.fold",L"The Saltback Fold","Saltback rams keep a pen of boulders around a cairn of their own shed horns.",
     Medium,FitFloor,9,8,9,0,&fold,{},nullptr},
    {"salt.pillars",L"The Three Pillars","Carved pillars of wave, sun and fish stand before a niche sealed with salt.",
     Medium,FitWall,6,10,9,0,&pillars,{PuzzleOrder,3,"210",0,L"The salt slab stays shut.",L"The salt slab sinks into the floor."},pillarTexts},
    {"salt.caravan",L"The Stranded Caravan","Salt sledges sit where their runners froze into the brine.",
     Medium,FitFloor,8,7,10,0,&caravan,{},caravanTexts},
    {"salt.leviathan",L"The Pickled Leviathan","The bones of something huge lie half sunk in the pan, crusted white.",
     Medium,FitFloor,11,12,8,0,&leviathan,{},nullptr},
    {"salt.hag",L"The Brine Hag's Circle","Salt stones stand round an iron cauldron of brine, with fish drying on poles nearby.",
     Medium,FitFloor,7,6,8,0,&hag,{},hagTexts},
    {"salt.garden",L"The Salt Garden","Salt has grown into branching white flowers round a shallow pool.",
     Medium,FitFloor,8,7,10,0,&garden,{},nullptr},
    {"salt.lick",L"The Salt-lick Shrine","A block of salt is worn hollow where beasts come to lick it.",
     Small,FitWall,4,6,10,0,&lick,{},nullptr},
    {"salt.wanderer",L"The Crusted Wanderer","A traveller sat down on the pan and the salt grew over him.",
     Small,FitFloor,3,5,10,0,&wanderer,{},nullptr},
    {"salt.lone",L"The Lone Cube","A great crystal stands alone, tipped on its corner, a niche worn into its foot.",
     Small,FitFloor,5,10,10,0,&lone,{},nullptr},
    {"salt.flies",L"The Fly Pool","A stagnant brine pool hums with flies over an old ram's bones.",
     Small,FitFloor,4,5,8,0,&flies,{},nullptr},
    {"salt.tallies",L"The Pillar of Tallies","A salt pillar is scratched all over with the cutters' daily tallies.",
     Small,FitFloor,3,11,9,0,&tallies,{},nullptr},
    {"salt.cairn",L"The Cairn of Blocks","Cut salt blocks are stacked into a waymark with a light on its top.",
     Small,FitFloor,3,8,10,0,&cairnB,{},nullptr},
    {"salt.chime",L"The Salt Chime","A low side chamber hung with thin salt drips that ring when brushed.",
     Small,FitWall,3,7,9,0,&chime,{},nullptr},
    {"salt.window",L"The Brine Window","A thin wall of salt glows in a cleft, lit from somewhere behind it.",
     Small,FitWall,4,8,9,0,&window,{},nullptr},
};
}   // namespace saltB
