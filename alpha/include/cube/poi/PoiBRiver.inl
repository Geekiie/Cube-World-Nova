// Sunless River (28): a great river gorge, ledges, rope bridges, lizardfolk banks (CONTENT B, notes2222x\poi-b.md).
namespace riverB {
using namespace kitB;
inline Rgb wood(){return rgb(92,74,56);}
inline Rgb reed(){return rgb(120,124,74);}
inline Rgb gravel(const Build &b){return mix(b.second(),rgb(150,146,128),7);}
inline Rgb cyan(const Build &b){return b.shine();}

// L1 The Thousand Steps: the river comes down a long stair of lips at the back of the region into a plunge pool;
// ledges climb beside it.
inline void steps(Build &b) {
    const int R=b.r,g=b.middle(R/3);
    const int v0=-int(float(R)*.28f),v1=-int(float(R)*.86f);
    const Rgb rock=b.main(),wet=mix(b.main(),b.accent(),6);
    for(int v=v1;v<=v0;++v) {
        const int rise=v0-v;                            // one up a block back, each lip skinned with water
        for(int u=-9;u<=9;++u) {
            const int gg=b.ground(u,v);if(gg<=-999)continue;
            const int rf=b.roof(u,v);
            const int lip=std::min(std::max(g+rise,gg+1),rf-6);
            if(lip<=gg)continue;
            const int au=std::abs(u);
            if(au<=4) {                                 // the falls: rock under, a skin of water over each lip
                if(lip>gg)col(b,u,v,gg+1,lip-1,wet,Rock,5);
                b.put(u,v,lip,rgb(120,190,210),Water);
            } else {                                    // the ledges beside: one up every two back (walkable)
                const int h=std::min(std::max(gg,g+std::min((v0-v)/2+(au-5),(v0-v)/2+2)),rf-5);
                if(h>gg)col(b,u,v,gg+1,h,rock,Rock,6);
            }
        }
    }
    disc(0,v0+7,7.5f,[&](int u,int v,float d){b.pool(u,v,g,d<4.f?4:2);});
    for(int k=0;k<10;++k){int u,v;polar(b.frac(k)*3.14f+3.14f,6.f+2.f*b.frac(k,1),u,v);b.glow(u,v0+7+v,g+1,mix(cyan(b),rgb(255,255,255),8));}
    b.guard(10,v0+10,0);
}
// L2 Old Rivermaw's Pool: a deep green pool in the middle of the region, a beach of bones, a ledge over the water
// with the old one's hoard.
inline void maw(Build &b) {
    const int R=b.r,g=b.middle(R/3);
    const float pr=float(R)*.42f;
    disc(0,0,pr,[&](int u,int v,float d){b.pool(u,v,g,d<pr-4.f?6:2);});
    ring(0,0,pr,pr+3.5f,[&](int u,int v,float){inlay(b,u,v,b.vary(gravel(b),u,v,0,6));});
    for(int k=0;k<9;++k){int u,v;polar(b.frac(k)*6.283f,pr+2.f,u,v);leavings(b,u,v,k);}
    // the ledge: a slab of rock on two piers out over the far side of the pool
    const int lv=-int(pr)-1;
    const int lg=g+3;
    for(int u=-3;u<=3;++u)for(int v=lv;v<=lv+5;++v){b.put(u,v,lg,b.vary(b.main(),u,v,lg,5),Rock);}
    for(int k=-1;k<=1;k+=2){const int gg=b.ground(k*3,lv+5);if(gg>-999)col(b,k*3,lv+5,gg-6,lg-1,b.dark(),Rock,4);}
    for(int v=lv-4;v<lv;++v)for(int u=-1;u<=1;++u){const int gg=b.ground(u,v);if(gg>-999 && gg<lg)col(b,u,v,gg+1,std::min(lg,gg+(lv-v)),b.main(),Rock,5);}
    b.chest(0,lv+2,2,0,lg+1);
    b.guard(0,int(pr)+2,2);
}
// L3 The Lizardfolk Moot: reed huts on stilts round a bank, a totem, drying racks, the shaman's fire.
inline void moot(Build &b) {
    const int R=b.r;
    const Rgb wall=reed(),thatch=rgb(140,128,80);
    for(int k=0;k<5;++k) {
        int u,v;polar(float(k)*1.2566f+1.5708f+.63f,float(R)*.55f,u,v);
        const bool chief=k==2;
        const int gg=b.middle(4,u,v);if(gg<=-999)continue;
        const int deck=gg+3,hr=chief?4:3;
        // stilts and a plank deck
        for(int dv=-hr-1;dv<=hr+1;++dv)for(int du=-hr-1;du<=hr+1;++du){
            if(dist(float(du),float(dv))>float(hr)+1.6f)continue;
            b.put(u+du,v+dv,deck,b.vary(wood(),du,dv,deck,5),Wood);
            if((std::abs(du)==hr+1 || std::abs(dv)==hr+1) && ((du+dv)&1)==0)footing(b,u+du,v+dv,deck-1,shade(wood(),-12),Wood);
        }
        // the plank stair toward the middle
        const float a=std::atan2(-float(v),-float(u));
        for(int s=1;s<=3;++s){const int su=u+int(std::lround(std::cos(a)*float(hr+1+s))),sv=v+int(std::lround(std::sin(a)*float(hr+1+s)));
            footing(b,su,sv,deck-s,wood(),Wood);footing(b,su+1,sv,deck-s,wood(),Wood);}
        hut(b,u,v,deck,hr,wall,thatch,3);
        if(chief)b.chest(u,v-1,1,0,deck+1);
    }
    // the totem: carved blocks, a glowing eye, two wings
    const int tu=5,tv=2,tg=b.ground(tu,tv);
    if(tg>-999){
        for(int h=1;h<=10;++h)b.put(tu,tv,tg+h,(h/2)%2?b.vary(b.accent(),tu,tv,h,6):b.vary(wood(),tu,tv,h,4),Wood);
        b.glow(tu,tv+1,tg+8,cyan(b));b.put(tu-1,tv,tg+9,reed(),Wood);b.put(tu+1,tv,tg+9,reed(),Wood);b.put(tu-2,tv,tg+10,reed(),Wood);b.put(tu+2,tv,tg+10,reed(),Wood);
    }
    // drying racks
    for(int k=0;k<2;++k){const int u=k?-9:9,v=-8;const int gg=b.ground(u,v);if(gg<=-999)continue;
        col(b,u-2,v,gg+1,gg+3,wood(),Wood,2);col(b,u+2,v,gg+1,gg+3,wood(),Wood,2);
        for(int du=-2;du<=2;++du){b.put(u+du,v,gg+4,wood(),Wood);if(du!=0)b.put(u+du,v,gg+3,mix(b.accent(),rgb(160,140,100),8),Leaf);}}
    fire(b,-4,4);
    b.guard(0,0,1);b.guard(-8,-6,0);
}
// L4 The Smugglers' Landing: a slow channel with a plank footbridge, a dock with moored boats, a stone store whose
// strongbox opens to the key hidden on one of the boats.
const wchar_t *const landingTexts[]={L"Take the smuggler's key",L"A brass key, tied to the oarlock where nobody looks.",
    L"Read the dock ledger",L"No names. Thirty crates in, eleven out, the rest under the floor where they belong."};
inline void landing(Build &b) {
    const int R=b.r,g=b.middle(R/3);
    const int cw=int(float(R)*.85f);
    // the channel across the region
    for(int v=3;v<=8;++v)for(int u=-cw;u<=cw;++u){
        if(!b.open(u,v))continue;
        const int taper=cw-std::abs(u);
        b.pool(u,v,g,taper>4?(v>=4 && v<=7?3:1):1);
    }
    // the footbridge
    for(int v=2;v<=9;++v)for(int u=-1;u<=1;++u){b.put(u,v,g,b.vary(wood(),u,v,g,4),Wood);if(std::abs(u)==1 && (v==2 || v==9 || v==5))b.put(u,v,g+1,wood(),Wood);}
    // the dock along the near bank, two boats tied up
    for(int u=5;u<=cw-4;++u){b.put(u,2,g,b.vary(wood(),u,2,g,4),Wood);b.put(u,3,g,b.vary(wood(),u,3,g,4),Wood);if(u%4==1)col(b,u,4,g-3,g+1,shade(wood(),-14),Wood,2);}
    hull(b,9,6,g-1,3,1,shade(wood(),6));hull(b,16,6,g-1,3,1,wood());
    b.key(16,6,0,46,0,g+1);
    // the store at the back: a stone shell with a door gap, crates inside, the strongbox
    const int sv=-int(float(R)*.5f),sg=b.middle(5,0,sv);
    b.flatten(6,sg,3,0,sv);
    for(int v=sv-5;v<=sv+5;++v)for(int u=-6;u<=6;++u){
        const bool edge=std::abs(u)==6 || std::abs(v)==5;
        if(edge && !(v==sv+5 && std::abs(u)<=1))col(b,u,v,sg+1,sg+5,b.vary(b.main(),u,v,0,5),Built,5);
        b.put(u,v,sg+6,b.vary(wood(),u,v,0,4),Wood);
    }
    box(b,-5,-4,sv-4,sv-3,sg+1,sg+2,wood(),Wood,5);box(b,3,5,sv-4,sv-2,sg+1,sg+1,wood(),Wood,5);box(b,4,5,sv-4,sv-3,sg+2,sg+2,wood(),Wood,5);
    lamp(b,0,sv-4,sg+4,rgb(255,200,120));
    b.chest(0,sv-3,2,KeyLocked,sg+1);
    b.read(3,sv+6,45,2);
    b.guard(-8,sv+9,0);b.guard(12,-4,0);
}
// L5 The Drowned Bridge: an old arched stone bridge over a gorge cut across the region, its middle span fallen
// and mended with planks.
inline void bridge(Build &b) {
    const int R=b.r,g=b.middle(R/3);
    const int half=int(float(R)*.8f);
    // the gorge along u, its ends rising to the floor
    for(int u=-half;u<=half;++u)for(int v=-7;v<=7;++v){
        if(!b.open(u,v))continue;
        const int ends=std::max(0,std::min(9,(half-std::abs(u))/2));
        const int depth=std::min(ends,std::abs(v)<=4?9:std::abs(v)==5?6:std::abs(v)==6?3:1);
        if(depth<=0)continue;
        if(std::abs(v)<=4 && ends>=4)b.pool(u,v,g-depth+2,2);else b.level(u,v,g-depth);
    }
    // the bridge along v: piers, arches, a deck with parapets; the middle span broken and planked
    const Rgb stone=mix(b.main(),b.accent(),5);
    for(int v=-10;v<=10;++v)for(int u=-2;u<=2;++u){
        const bool broken=std::abs(v)<=1;
        const Rgb c=broken?b.vary(wood(),u,v,g,4):b.vary(stone,u,v,g,5);
        b.put(u,v,g,c,broken?Wood:Built);
        if(std::abs(u)==2 && !broken)b.put(u,v,g+1,b.vary(stone,u,v,g+1,5),Built);
        if(std::abs(u)==2 && broken && v==0)b.put(u,v,g+1,wood(),Wood);
        const int gg=b.ground(u,v);
        if(gg>-999 && gg<g-1 && std::abs(v)>=7)col(b,u,v,gg+1,g-1,stone,Built,5);   // abutments
    }
    for(int k=-1;k<=1;k+=2) {   // two piers
        const int pv=k*4;
        for(int u=-2;u<=2;++u)for(int v=pv-1;v<=pv+1;++v){const int gg=b.ground(u,v);if(gg>-999)col(b,u,v,gg-2,g-1,b.dark(),Built,5);}
    }
    // arches under the deck between abutment and pier, the fallen blocks of the middle in the river
    for(int u=-2;u<=2;u+=4)for(int k=-1;k<=1;k+=2)for(int v=k*5;std::abs(v)<=6;v+=k)b.put(u,v,g-1,stone,Built);
    for(int k=0;k<4;++k){const int u=-3+int(b.frac(k)*7.f),v=-2+int(b.frac(k,1)*5.f);const int gg=b.ground(u,v);if(gg>-999)box(b,u,u+1,v,v,gg+1,gg+2,stone,Built,6);}
}
// M1 The Eel Shallows: a braided ford of gravel bars in shallow water.
inline void shallows(Build &b) {
    const int g=pad(b,7);
    disc(0,0,7.f,[&](int u,int v,float){
        const float bar=std::sin(float(u)*.55f+float(v)*.2f)+std::sin(float(v)*.7f-float(u)*.3f);
        if(bar>.9f)inlay(b,u,v,b.vary(gravel(b),u,v,0,7));else b.pool(u,v,g,1);
    });
    b.guard(0,0,0);
}
// M2 The Ferryman's Rope: a raft on a line across a pool, two posts, the ferry bell.
inline void ferry(Build &b) {
    const int g=pad(b,8);
    disc(0,0,6.f,[&](int u,int v,float d){b.pool(u,v,g,d<4.f?3:1);});
    for(int k=-1;k<=1;k+=2){col(b,0,k*7,g+1,g+5,wood(),Wood,3);}
    for(int v=-6;v<=6;++v)b.put(0,v,g+4,rgb(66,58,48),Wood);   // the rope, post to post
    box(b,-2,2,-1,2,g,g,wood(),Wood,4);   // the raft, floating at the waterline
    b.put(-2,-1,g+1,wood(),Wood);b.put(2,2,g+1,wood(),Wood);
    // the bell on its own post by the landing
    col(b,3,7,g+1,g+4,wood(),Wood,3);b.put(2,7,g+4,wood(),Wood);b.put(2,7,g+3,rgb(176,146,70));
    b.scenery(3,8,45);
}
// M3 The Tide Stones: three stones stand in the water carved with one, two and three waves; the ford-keepers'
// mural says the order; the stone strongbox on the bank opens.
const wchar_t *const tideTexts[]={L"Touch the stone of one wave",L"Touch the stone of two waves",L"Touch the stone of three waves",
    L"Read the ford-keepers' carving",L"Two waves for the rising, three for the flood, one for the river going home."};
inline void tide(Build &b) {
    const int g=pad(b,7);
    disc(0,-1,4.5f,[&](int u,int v,float){b.pool(u,v,g,2);});
    for(int k=0;k<3;++k){
        const int u=-4+k*4,v=-2;
        box(b,u,u+1,v,v+1,g-1,g+5,b.vary(b.main(),u,v,0,5),Rock,5);
        for(int w=0;w<=k;++w){b.glow(u,v+2,g+2+w*1,cyan(b));b.glow(u+1,v+2,g+2+w,cyan(b));}
        b.part(u,v+4,k,45,k);
    }
    // the strongbox: a stone box with a lid of a door
    box(b,5,7,3,5,g+1,g+3,b.dark(),Built,4);
    for(int h=g+1;h<=g+2;++h)b.door(6,3,h,b.accent());
    b.hollow(6,4,g+1);b.hollow(6,4,g+2);
    b.chest(6,4,2,Locked,g+1);
    b.read(-6,4,45,3);
}
// M4 The Shaman's Grotto: a small cave behind a curtain of drips, blue bowls on its ledges, a herb rack.
inline void grotto(Build &b) {
    const int g=pad(b,3);
    const int w=std::max(b.wall,-b.r-4);
    // the room behind the wall (its middle 5 back), a doorway through it
    const int R=std::min(4,std::max(1,(rockDepth(b,w,4,9)-1)/2)),c=w-R-1;
    for(int v=c-R;v<=w;++v)for(int u=-R;u<=R;++u){
        if(v<w-1 && dist(float(u),float(v-c)*1.2f)>float(R)+.3f)continue;
        if(v>=w-1 && std::abs(u)>1)continue;
        b.dig(u,v,g,g+6);
    }
    for(int u=-1;u<=1;++u){b.put(u,w,g+5,rgb(110,180,200),Water);b.put(u,w-1,g+5,rgb(110,180,200),Water);}
    for(int k=0;k<4;++k){const int u=k<2?-R+1:R-1,v=c+(k%2?1:-1);b.put(u,v,g+2,b.dark(),Rock);b.glow(u,v,g+3,cyan(b));}
    col(b,-2,c-R+1,g+1,g+4,wood(),Wood,2);col(b,2,c-R+1,g+1,g+4,wood(),Wood,2);
    for(int u=-2;u<=2;++u){b.put(u,c-R+1,g+4,wood(),Wood);if(u&1)b.put(u,c-R+1,g+3,mix(reed(),rgb(90,140,80),8),Leaf);}
    b.scenery(0,c-R+2,45);
    b.chest(R-2,c+1,1);
}
// M5 The Turtle Bank: a sandbar of shells round a clutch of eggs, the turtles that keep it.
inline void turtles(Build &b) {
    const int g=pad(b,7);
    disc(0,0,6.f,[&](int u,int v,float){inlay(b,u,v,b.vary(mix(gravel(b),rgb(190,176,140),8),u,v,0,6));});
    const Rgb shell=rgb(78,88,62);
    for(int k=0;k<5;++k){int u,v;polar(float(k)*1.25f+.4f,4.5f,u,v);
        b.blob(float(u),float(v),float(g+1),1.6f,2.f,1.f,[&](int x,int y,int h,Rgb &c,T &t){c=b.vary(((x+y)&1)?shell:shade(shell,-14),x,y,h,4);t=Built;return h>g;});}
    for(int k=0;k<7;++k){int u,v;polar(float(k)*.9f,1.6f,u,v);b.put(u,v,g+1,rgb(236,230,210));}
    b.chest(0,0,1);
    b.guard(3,-3,0);
}
// M6 The Hanging Weir: a line of stakes across a channel, fish traps on the bank, a torn net.
inline void weir(Build &b) {
    const int g=pad(b,8);
    for(int v=-2;v<=4;++v)for(int u=-7;u<=7;++u)b.pool(u,v,g,std::abs(v-1)<=1?2:1);
    for(int u=-7;u<=7;u+=2){col(b,u,1,g-1,g+2+(u%4==1),wood(),Wood,3);if(std::abs(u)<5)b.put(u+1,1,g+1,rgb(70,64,52),Wood);}
    for(int k=0;k<3;++k){const int u=-5+k*5,v=-5;
        b.blob(float(u),float(v),float(g+1),1.4f,2.2f,1.2f,[&](int x,int y,int h,Rgb &c,T &t){if((x+y+h)&1)return false;c=rgb(132,110,70);t=Wood;return h>g;});}
}
// M7 The Lizard Kings' Steps: carved steps up to a ledge altar against the wall, a lizard king in stone over it.
inline void kings(Build &b) {
    const int g=pad(b,4);
    const int w=std::max(b.wall,-b.r-4);
    const int o=std::max(w+1,-b.r+1);   // the back step, kept inside the site
    wallMass(b,w,3,12);
    const Rgb stone=mix(b.main(),b.accent(),6);
    for(int v=o;v<=o+2;++v){const int h=g+(o+3-v);box(b,-2,2,v,v,g+1,h,stone,Built,4);}
    for(int v=w+1;v<o;++v)box(b,-2,2,v,v,g+1,g+3,stone,Built,4);
    // the king: a lizard figure with a tail curling down the steps
    figure(b,0,o,g+3,1,mix(stone,b.shine(),3),true);
    for(int k=0;k<3;++k)b.put(2,o+k,g+3-k,stone,Built);
    b.glow(0,o+1,g+12,cyan(b));
    b.scenery(-2,o+4,45);
    b.chest(2,o+3,1);
}
// S1 The Rope Bridge Remnant: a crack across the floor, two anchors and a frayed rope hanging in.
inline void remnant(Build &b) {
    const int g=pad(b,4);
    for(int u=-4;u<=4;++u)for(int v=-1;v<=1;++v)if(std::abs(u)<4 || v==0)b.pool(u,v,g-3,2);
    for(int k=-1;k<=1;k+=2){col(b,k*2,-3,g+1,g+3,wood(),Wood,2);}
    for(int h=0;h<4;++h)b.put(-2,-1+(h>1),g+2-h,rgb(70,62,50),Wood);
    for(int u=-1;u<=1;u+=2)b.put(u,0,g,wood(),Wood);   // two planks still across
}
// S2 The Drowned Boat: a hull capsized on the bank, a chest under its gunwale.
inline void boat(Build &b) {
    const int g=pad(b,4);
    b.blob(0.f,0.f,float(g),2.2f,4.f,2.2f,[&](int u,int v,int h,Rgb &c,T &t){c=b.vary(((v+40)%3)?wood():shade(wood(),-16),u,v,h,4);t=Wood;return h>g && !(u>=1 && h<=g+1);});
    b.chest(2,0,1);
}
// S3 The River Idol: a little carved lizard on a rock, shells left round it.
inline void idol(Build &b) {
    const int g=pad(b,3);
    b.blob(0.f,0.f,float(g+1),1.8f,1.8f,1.2f,[&](int u,int v,int h,Rgb &c,T &t){c=b.vary(b.main(),u,v,h,5);t=Rock;return h>g;});
    col(b,0,0,g+2,g+4,b.accent(),Built,4);b.put(0,1,g+4,b.accent());b.put(0,-1,g+2,b.accent());b.put(0,-2,g+2,b.accent());
    b.glow(0,1,g+5,cyan(b));
    for(int k=0;k<5;++k){int u,v;polar(float(k)*1.25f,2.6f,u,v);b.put(u,v,g+1,rgb(232,226,206));}
}
// S4 The Glowing Eddy: a still side pool lit from below.
inline void eddy(Build &b) {
    const int g=pad(b,4);
    disc(0,0,3.f,[&](int u,int v,float){b.pool(u,v,g,2);b.glow(u,v,g-2,mix(cyan(b),rgb(255,255,255),3));});
    ring(0,0,3.1f,4.f,[&](int u,int v,float){if(((u+v)&1)==0)b.up(u,v,1,b.vary(b.main(),u,v,0,5),Rock);});
}
// S5 The Fisher's Camp: a cold fire, a rod propped, a basket, a note.
const wchar_t *const fisherTexts[]={L"Read the fisher's note",L"Blind white fish bite best at the turn of the current. Do not eat the ones that glow."};
inline void fisher(Build &b) {
    const int g=pad(b,4);
    leavings(b,0,0,2);
    for(int k=0;k<5;++k)b.put(2+k/2,-1,g+1+k,wood(),Wood);
    box(b,-3,-2,-1,0,g+1,g+1,rgb(140,116,72),Wood,4);b.put(-3,-1,g+2,rgb(140,116,72),Wood);b.put(-2,0,g+2,rgb(140,116,72),Wood);
    b.read(-2,2,45,0);
}
// S6 The Skull Cairn: crocodile skulls stacked into a lizardfolk boundary mark.
inline void skulls(Build &b) {
    const int g=pad(b,3);
    const Rgb bone=rgb(222,214,192);
    // three long-snouted skulls stacked crosswise, eye sockets dark
    for(int k=0;k<3;++k){const int h=g+1+k*2;const bool across=k%2;
        const int su=across?1:0,sv=across?0:1;
        box(b,-1,1,-1,1,h,h+1,bone,Built,5);
        for(int s2=2;s2<=4;++s2)b.put(su*s2*(k==1?-1:1),sv*s2,h,shade(bone,-6),Built);
        b.put(su*2*(k==1?-1:1)+sv,sv*2+su,h+1,b.dark(),Built);b.put(su*2*(k==1?-1:1)-sv,sv*2-su,h+1,b.dark(),Built);}
    b.glow(0,0,g+7,cyan(b));
}
// S7 The Spitter Rocks: frog-shaped rocks round a puddle, the frogs that sit on them.
inline void frogs(Build &b) {
    const int g=pad(b,4);
    disc(0,0,1.8f,[&](int u,int v,float){b.pool(u,v,g,1);});
    for(int k=0;k<4;++k){int u,v;polar(float(k)*1.5708f+.4f,3.2f,u,v);
        b.blob(float(u),float(v),float(g+1),1.3f,1.3f,1.1f,[&](int x,int y,int h,Rgb &c,T &t){c=b.vary(mix(b.main(),rgb(80,110,70),7),x,y,h,5);t=Rock;return h>g;});
        b.put(u,v,g+3,rgb(150,170,90));b.glow(u+1,v,g+3,rgb(200,220,110));}
    b.guard(0,3,0);
}
// S8 The Bat Ledge: a shelf of rock up the wall, white with guano, the bats overhead.
inline void ledge(Build &b) {
    const int g=pad(b,3);
    const int w=std::max(b.wall,-b.r-4);
    wallMass(b,w,4,12);
    // a buttress of rock against the wall, its flat top white with guano
    for(int u=-2;u<=2;++u)for(int v=w+1;v<=w+2;++v){
        const int top=g+6-(std::abs(u)==2?1:0);
        footing(b,u,v,top,b.main(),Rock);b.put(u,v,top+1,b.vary(rgb(220,216,200),u,v,1,8),Built);}
    for(int k=0;k<6;++k){const int u=-2+int(b.frac(k)*5.f),v=w+1+int(b.frac(k,1)*3.f);inlay(b,u,v,rgb(214,210,196));}
    b.guard(0,w+4,0);
}
constexpr Def set[]={
    {"river.steps",L"The Thousand Steps","The river comes down a long stair of stone lips into a pool loud with spray.",
     Large,FitRegion,34,18,10,0,&steps,{},nullptr},
    {"river.maw",L"Old Rivermaw's Pool","A deep green pool with a beach of bones, and a hoard on the ledge above the water.",
     Large,FitRegion,34,10,9,1,&maw,{},nullptr},
    {"river.moot",L"The Lizardfolk Moot","Reed huts on stilts stand round a totem where the river folk gather.",
     Large,FitRegion,34,14,10,0,&moot,{},nullptr},
    {"river.landing",L"The Smugglers' Landing","A hidden dock on a slow channel, its store kept locked by a key nobody carries.",
     Large,FitRegion,34,10,9,0,&landing,{PuzzleNone,0,nullptr,0,L"The strongbox is locked.",L"The key turns in the strongbox."},landingTexts},
    {"river.bridge",L"The Drowned Bridge","An old arched bridge crosses a gorge, its fallen middle mended with planks.",
     Large,FitRegion,34,12,10,0,&bridge,{},nullptr},
    {"river.shallows",L"The Eel Shallows","Gravel bars braid a shallow ford where eels hunt between the stones.",
     Medium,FitWater,7,5,10,0,&shallows,{},nullptr},
    {"river.ferry",L"The Ferryman's Rope","A raft still hangs on its rope across a pool, the ferry bell by the landing.",
     Medium,FitWater,8,7,9,0,&ferry,{},nullptr},
    {"river.tide",L"The Tide Stones","Standing stones in the water are carved with waves.",
     Medium,FitWater,7,8,9,0,&tide,{PuzzleOrder,3,"120",0,L"The stones fall quiet. The strongbox stays shut.",L"The strongbox lid grinds open."},tideTexts},
    {"river.grotto",L"The Shaman's Grotto","A little cave behind a curtain of drips, lit by blue bowls.",
     Medium,FitWall,4,7,9,0,&grotto,{},nullptr},
    {"river.turtles",L"The Turtle Bank","A sandbar of old shells round a clutch of eggs the turtles guard.",
     Medium,FitWater,7,5,9,0,&turtles,{},nullptr},
    {"river.weir",L"The Hanging Weir","A line of stakes across the channel, fish traps left on the bank.",
     Medium,FitWater,8,5,8,0,&weir,{},nullptr},
    {"river.kings",L"The Lizard Kings' Steps","Carved steps lead up to a stone lizard king holding the river in his hands.",
     Medium,FitWall,5,13,9,0,&kings,{},nullptr},
    {"river.remnant",L"The Rope Bridge Remnant","Stone anchors and a frayed rope are all that is left of a bridge over the crack.",
     Small,FitFloor,4,5,9,0,&remnant,{},nullptr},
    {"river.boat",L"The Capsized Boat","A boat lies keel up on the bank where the river left it.",
     Small,FitWater,4,5,10,0,&boat,{},nullptr},
    {"river.idol",L"The River Idol","A little carved lizard sits on a rock, shells left round it.",
     Small,FitWater,3,6,10,0,&idol,{},nullptr},
    {"river.eddy",L"The Glowing Eddy","A still side pool glows blue from somewhere under its bed.",
     Small,FitWater,4,4,10,0,&eddy,{},nullptr},
    {"river.fisher",L"The Fisher's Camp","A cold fire, a rod propped on a stone, a basket of nothing.",
     Small,FitWater,4,7,9,0,&fisher,{},fisherTexts},
    {"river.skulls",L"The Skull Cairn","Crocodile skulls stacked into a lizardfolk boundary mark.",
     Small,FitFloor,3,10,9,0,&skulls,{},nullptr},
    {"river.frogs",L"The Spitter Rocks","Frog-shaped rocks sit round a puddle, some of them not rocks.",
     Small,FitFloor,4,5,8,0,&frogs,{},nullptr},
    {"river.ledge",L"The Bat Ledge","A shelf high on the wall, white with the leavings of the bats above it.",
     Small,FitWall,3,10,8,0,&ledge,{},nullptr},
};
}   // namespace riverB
