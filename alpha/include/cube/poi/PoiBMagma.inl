// Magma Depths (44): lava rivers between basalt banks, fords and stone bridges (CONTENT B, notes2222x\poi-b.md).
namespace magmaB {
using namespace kitB;
inline Rgb basalt(const Build &b){return mix(b.dark(),rgb(46,42,44),8);}
inline Rgb obsidian(){return rgb(30,24,36);}
inline Rgb ember(){return rgb(255,124,44);}
inline Rgb ash(){return rgb(92,86,84);}

// A cell of lava: the floor's own molten ground (DecoLava), level h.
inline void lava(const Build &b,int u,int v,int h) {
    Cell *c=b.cell(u,v);if(!c || !(c->flags&Open) || (c->flags&Wet))return;
    b.level(u,v,h);
    c->deco=static_cast<unsigned char>((c->deco&~DecoMaterial)|DecoLava);
}
// A hexagonal basalt column from the cell's ground up `high`, radius rad, a lighter cap.
inline void hexcol(const Build &b,int u0,int v0,int high,float rad) {
    const int g=b.ground(u0,v0);if(g<=-999)return;
    const int R=int(std::ceil(rad));
    for(int v=-R;v<=R;++v)for(int u=-R;u<=R;++u){
        const float x=std::fabs(float(u)),y=std::fabs(float(v));
        if(x*.866f+y*.5f>rad*.9f+.2f || y>rad)continue;
        const int top=std::min(g+high,b.roof(u0+u,v0+v)-1);
        for(int h=g+1;h<=top;++h)b.put(u0+u,v0+v,h,h==top?shade(basalt(b),18):b.vary(basalt(b),u0+u,v0+v,(h-g)/3,6),Rock);
    }
}

// L1 The Lava Falls: lava pours down a basalt cliff into a glowing lake, hexagonal columns framing it.
inline void falls(Build &b) {
    const int R=b.r,g=b.middle(R/3);
    const int cv=-int(float(R)*.6f);
    // the cliff: columns rising toward the back, a lava channel down its middle
    for(int v=cv-8;v<=cv+3;++v)for(int u=-10;u<=10;++u){
        const int gg=b.ground(u,v);if(gg<=-999)continue;
        const int high=std::min(16,(cv+4-v)*2-std::abs(u)/3);
        if(high<=0)continue;
        const int top=std::min(gg+high,b.roof(u,v)-3);
        if(std::abs(u)<=1){col(b,u,v,gg+1,top-1,basalt(b),Rock,4);b.glow(u,v,top,ember());}
        else col(b,u,v,gg+1,top,((u+v)&1)?basalt(b):shade(basalt(b),10),Rock,5);
    }
    // the lake below it
    disc(0,cv+9,7.5f,[&](int u,int v,float){lava(b,u,v,g-1);});
    for(int k=0;k<8;++k){int u,v;polar(float(k)*.785f+.2f,9.5f,u,v);hexcol(b,u,cv+9+v,2+k%3,1.4f);}
}
// L2 The Slag Pit: a ring of slag pools round a stump of basalt, the slag golem's hoard on it.
inline void slag(Build &b) {
    const int R=b.r;
    for(int k=0;k<7;++k){int u,v;polar(float(k)/7.f*2.f*Pi+.3f,float(R)*.38f,u,v);if(std::abs(u)<4 || std::abs(v)<4)continue;
        const int g=b.ground(u,v);if(g<=-999)continue;
        disc(u,v,2.6f,[&](int x,int y,float){lava(b,x,y,g-1);});
        ring(u,v,2.7f,3.6f,[&](int x,int y,float){if(b.hash(x,y)%2u)b.up(x,y,1,shade(basalt(b),-6),Rock);});}
    for(int k=0;k<12;++k){int u,v;polar(float(k)/12.f*2.f*Pi,float(R)*.62f,u,v);if(std::abs(u)<4 || std::abs(v)<4)continue;hexcol(b,u,v,2+int(b.frac(k)*4.f),1.6f);}
    const int su=8,sv=-8;hexcol(b,su,sv,2,2.4f);
    const int g=b.ground(su,sv);if(g>-999)b.chest(su,sv,2,0,g+3);
    b.guard(0,0,2);
}
// L3 The Basalt Organ: a bank of basalt pipes in an arc; strike three carved ones from the deepest note to the
// highest and the grate over the chest drops.
const wchar_t *const organTexts[]={L"Strike the flame pipe",L"Strike the flame pipe",L"Strike the flame pipe",
    L"Read the smelters' rule",L"The tallest throat sings lowest. Low to high, as the fire rises."};
inline void organ(Build &b) {
    const int R=b.r;
    const int cv=-int(float(R)*.3f);
    const int g=pad(b,5,0,cv,3);
    const int pipes=13;
    const int carved[3]={3,6,10};const int carvedH[3]={14,8,18};
    for(int k=0;k<pipes;++k){
        const float a=Pi+float(k)/float(pipes-1)*Pi;
        int u,v;polar(a,9.f,u,v);v+=cv;
        int high=4+int(8.f*std::sin(float(k)/float(pipes-1)*Pi))+int(b.frac(k)*3.f);
        int slot=-1;for(int q=0;q<3;++q)if(carved[q]==k){slot=q;high=carvedH[q];}
        hexcol(b,u,v,high,1.5f);
        if(slot>=0){const int gg=b.ground(u,v);
            int fu,fv;polar(a,7.6f,fu,fv);fv+=cv;
            b.glow(fu,fv,gg+3,ember());b.glow(fu,fv,gg+4,rgb(255,190,90));
            int pu,pv;polar(a,6.4f,pu,pv);b.part(pu,pv+cv,slot,45,slot);}
    }
    ring(0,cv,.5f,1.7f,[&](int u,int v,float){b.door(u,v,g+1,basalt(b));b.door(u,v,g+2,basalt(b));});
    b.door(0,cv,g+3,basalt(b));
    b.chest(0,cv,2,Locked);
    b.read(3,cv+4,45,3);
}
// L4 Cinder Hart Ford: a lava river across the region, a line of basalt stepping stones, a fallen stone bridge.
inline void ford(Build &b) {
    const int R=b.r,g=b.middle(R/3);
    const int half=int(float(R)*.8f);
    for(int u=-half;u<=half;++u){const int w=std::min(3,(half-std::abs(u))/3);for(int v=-w;v<=w;++v)if(buildable(b,u,v))lava(b,u,v,g-1);}
    for(int k=-1;k<=1;++k){const int u=k*3;for(int v=-3;v<=3;v+=2){hexcol(b,u,v,1,1.2f);}}
    // the bridge's broken piers and a span on one side
    for(int k=-1;k<=1;k+=2){const int u=12,v=k*6;for(int du=-2;du<=2;++du){const int gg=b.ground(u+du,v);if(gg>-999)col(b,u+du,v,gg+1,g+5,mix(basalt(b),b.accent(),3),Built,5);}}
    for(int v=-6;v<=-2;++v)for(int du=-2;du<=2;++du)b.put(12+du,v,g+5,mix(basalt(b),b.accent(),3),Built);
    for(int k=0;k<3;++k){const int gg=b.ground(11+k,1);if(gg>-999)b.put(11+k,1,gg+1,mix(basalt(b),b.accent(),3),Built);}
    const int cg=b.ground(15,9);if(cg>-999)b.chest(15,9,2);
    b.guard(-8,7,1);
}
// L5 The Cooled Sanctum: a floor of black glass veined with glowing cracks, a clear hot spring, warm and quiet.
inline void sanctum(Build &b) {
    const int R=b.r,g=b.middle(R/3);
    const float fr=float(R)*.5f;
    disc(0,0,fr,[&](int u,int v,float){if(buildable(b,u,v))inlay(b,u,v,b.vary(obsidian(),u,v,0,4));});
    for(int k=0;k<7;++k){float a=b.frac(k)*2.f*Pi;float x=float(4)*std::cos(a),y=float(4)*std::sin(a);
        for(int s=0;s<18;++s){a+=(b.frac(k,s)-.5f)*.7f;x+=std::cos(a);y+=std::sin(a);if(dist(x,y)>fr)break;inlay(b,int(x),int(y),ember(),Glow);}}
    disc(-6,-6,3.5f,[&](int u,int v,float){b.pool(u,v,g,2);});
    ring(-6,-6,3.6f,4.6f,[&](int u,int v,float){inlay(b,u,v,obsidian());});
    for(int k=0;k<5;++k){int u,v;polar(b.frac(k,3)*2.f*Pi,fr*.8f,u,v);if(std::abs(u)<4 || std::abs(v)<4)continue;
        const int gg=b.ground(u,v);if(gg>-999)crystal(b,float(u),float(v),gg,6+int(b.frac(k,4)*6.f),1.4f,0.f,0.f,obsidian(),rgb(70,50,80),false,Rock);}
    box(b,-1,0,-11,-10,g+1,g+1,obsidian(),Rock,3);
    b.scenery(0,-9,45);
}
// M1 The Ember Chimney: a hollow basalt flue up to the roof, ash and embers on its floor, bats in its throat.
inline void chimney(Build &b) {
    const int g=pad(b,4);
    ring(0,0,2.4f,3.5f,[&](int u,int v,float){if(v>2 && std::abs(u)<=1)return;col(b,u,v,g+1,b.roof(u,v),b.vary(basalt(b),u,v,0,5),Rock,5);});
    disc(0,0,2.3f,[&](int u,int v,float d){if(d<1.2f)b.up(u,v,1,ash());b.glow(u,v,g,d<1.f?ember():rgb(200,80,30));});
    b.guard(0,5,0);
}
// M2 The Basking Rocks: flat rocks round a lava puddle where the salamanders lie.
inline void basking(Build &b) {
    const int g=pad(b,5);
    disc(0,0,2.2f,[&](int u,int v,float){lava(b,u,v,g-1);});
    for(int k=0;k<3;++k){int u,v;polar(float(k)*2.094f+.5f,4.f,u,v);
        b.blob(float(u),float(v),float(g+1),2.2f,2.2f,.9f,[&](int x,int y,int h,Rgb &c,T &t){c=b.vary(basalt(b),x,y,h,5);t=Rock;return h>g;});}
    b.chest(0,-4,1);
    b.guard(3,3,0);
}
// M3 The Lava Tube: a run of smooth round tube with a glassy floor and glowing cracks overhead.
inline void tube(Build &b) {
    const int g=pad(b,6);
    arch(b,0,0,g,4,7,2,11,false,basalt(b),Rock);
    for(int v=-5;v<=5;++v)for(int u=-3;u<=3;++u)inlay(b,u,v,b.vary(obsidian(),u,v,0,4));
    for(int k=0;k<6;++k){const int v=-5+k*2,u=(k%2)?2:-2;b.glow(u,v,g+6,ember());}
}
// M4 The Imp Altar: a basalt altar on three steps against the wall, horn candles, offerings.
inline void altar(Build &b) {
    const int g=pad(b,4);
    const int w=std::max(b.wall,-b.r-4);
    wallMass(b,w,4,12);
    for(int s=0;s<3;++s)box(b,-3+s,3-s,w+1,w+4-s,g+1+s,g+1+s,shade(basalt(b),s*6),Built,4);
    box(b,-1,1,w+1,w+2,g+4,g+5,mix(basalt(b),b.accent(),4),Built,4);
    for(int k=-1;k<=1;k+=2){b.put(k*2,w+1,g+4,rgb(214,200,170));b.put(k*2,w+1,g+5,rgb(214,200,170));b.glow(k*2,w+1,g+6,ember());}
    b.chest(0,w+5,1);
    b.guard(3,w+6,0);
}
// M5 The Obsidian Garden: spikes of black glass growing out of the ash, glinting orange.
inline void glass(Build &b) {
    const int g=pad(b,5);
    disc(0,0,5.f,[&](int u,int v,float){inlay(b,u,v,b.vary(ash(),u,v,0,6));});
    for(int k=0;k<16;++k){int u,v;polar(b.frac(k)*2.f*Pi,5.f*std::sqrt(b.frac(k,1)),u,v);
        crystal(b,float(u),float(v),g,2+int(b.frac(k,2)*5.f),.8f+b.frac(k,3)*.6f,(b.frac(k,4)-.5f)*.3f,(b.frac(k,5)-.5f)*.3f,obsidian(),rgb(80,60,90),false,Rock);
        if(k%4==0)b.glow(u,v,g+1,ember());}
}
// M6 The Ash Statues: three stone figures buried to the waist in an ash drift, their arms raised.
inline void statues(Build &b) {
    const int g=pad(b,5);
    b.blob(0.f,0.f,float(g),6.f,4.f,2.6f,[&](int u,int v,int h,Rgb &c,T &t){c=b.vary(ash(),u,v,h,6);t=Rock;return h>g;});
    for(int k=-1;k<=1;++k)figure(b,k*4,k==0?-1:0,g-3,1,mix(basalt(b),rgb(110,100,96),6),true);
}
// M7 The Dwarf Smelter: a ruined stone furnace, a crucible still glowing, ingot moulds, a broken bellows.
inline void smelter(Build &b) {
    const int g=pad(b,6);
    const Rgb brick=mix(b.main(),rgb(120,80,60),6),iron=rgb(60,58,62);
    box(b,-5,-1,-4,0,g+1,g+5,brick,Built,5);for(int u=-4;u<=-2;++u)for(int h=g+1;h<=g+2;++h)b.hollow(u,0,h);
    b.glow(-3,-1,g+1,ember());
    col(b,-4,-3,g+6,std::min(g+11,b.roof(-4,-3)-1),brick,Built,4);
    ring(3,-1,.5f,1.6f,[&](int u,int v,float){b.put(u,v,g+1,iron);b.put(u,v,g+2,iron);});b.glow(3,-1,g+2,ember());
    for(int k=0;k<4;++k){b.put(-2+k*2,4,g+1,iron);b.put(-2+k*2,4,g+2,k%2?rgb(200,160,70):rgb(160,150,140));}
    box(b,5,6,3,4,g+1,g+1,rgb(100,76,56),Wood,3);b.put(6,5,g+1,rgb(90,60,40),Wood);
    disc(-5,5,1.5f,[&](int u,int v,float){b.level(u,v,g-1);inlay(b,u,v,ash());});
    b.chest(-5,5,1,0,g);
}
// S1 The Scorched Explorer: a charred skeleton and a melted shield.
inline void explorer(Build &b) {
    const int g=pad(b,3);
    b.scenery(0,0,44);
    b.blob(2.f,-1.f,float(g+1),1.4f,1.2f,.5f,[&](int u,int v,int h,Rgb &c,T &t){c=rgb(110,108,112);t=Built;return h>g;});
}
// S2 The Glass Bubble: a hollow bubble of obsidian, cracked open, something tucked inside.
inline void bubble(Build &b) {
    const int g=pad(b,3);
    b.blob(0.f,0.f,float(g+2),2.6f,2.6f,2.6f,[&](int u,int v,int h,Rgb &c,T &t){
        const float d=std::sqrt(float(u*u+v*v)+float((h-g-2)*(h-g-2)));
        if(d<1.6f || h<=g || (v>=1 && std::abs(u)<=1 && h<=g+3))return false;
        c=b.vary(obsidian(),u,v,h,5);t=Rock;return true;});
    b.chest(0,0,0);
}
// S3 The Lava Fountain: a little cone vent that wells lava at its lip.
inline void fountain(Build &b) {
    const int g=pad(b,3);
    for(int z=1;z<=3;++z)ring(0,0,0.f,3.f-float(z)*.8f,[&](int u,int v,float d){if(z==3 && d<.6f)b.glow(u,v,g+z,ember());else b.put(u,v,g+z,b.vary(basalt(b),u,v,z,6),Rock);});
    b.glow(1,0,g+1,ember());b.glow(1,1,g+1,rgb(220,90,30));
}
// S4 The Cooling Pool: a pool of steaming water in black rock.
inline void cooling(Build &b) {
    const int g=pad(b,3);
    disc(0,0,2.2f,[&](int u,int v,float){b.pool(u,v,g,2);});
    ring(0,0,2.3f,3.2f,[&](int u,int v,float){inlay(b,u,v,obsidian());if(b.hash(u,v)%3u==0)b.up(u,v,1,basalt(b),Rock);});
}
// S5 The Basalt Cairn: hexagonal stones stacked into a waymark.
inline void cairnB(Build &b) {
    const int g=pad(b,3);
    for(int k=0;k<4;++k){const int du=k%2,dv=(k/2)%2;box(b,du-1,du,dv-1,dv,g+1+k,g+1+k,shade(basalt(b),k*5),Rock,4);}
    b.glow(0,0,g+5,ember());
}
// S6 The Steam Vent: a crack in the floor breathing heat inside a ring of stones.
inline void vent(Build &b) {
    const int g=pad(b,3);
    for(int u=-2;u<=2;++u)inlay(b,u,u/2,rgb(255,150,70),Glow);
    for(int k=0;k<6;++k){int u,v;polar(float(k)*1.047f,3.f,u,v);b.put(u,v,g+1,basalt(b),Rock);}
}
// S7 The Fire-opal Vein: a crack in the wall shot with a vein of glowing opal.
inline void opal(Build &b) {
    const int g=pad(b,2);
    const int w=std::max(b.wall,-b.r-3);
    wallMass(b,w,4,12);
    const Rgb ops[3]={rgb(255,120,60),rgb(255,200,90),rgb(220,80,140)};
    for(int k=0;k<8;++k){const int u=-2+k/2,h=g+1+k;b.glow(u,w,h,ops[k%3]);b.hollow(u,w+0,h);b.glow(u,w,h,ops[k%3]);}
    footing(b,0,w+1,g+1,basalt(b),Rock);
}
// S8 The Slime Puddle: a crust ring of cooling slag, magma slimes in it.
inline void puddle(Build &b) {
    const int g=pad(b,3);
    disc(0,0,2.f,[&](int u,int v,float){lava(b,u,v,g-1);});
    ring(0,0,2.1f,3.f,[&](int u,int v,float){inlay(b,u,v,shade(basalt(b),-8));});
    b.guard(0,3,0);
}
constexpr Def set[]={
    {"magma.falls",L"The Lava Falls","Lava pours down a basalt cliff into a glowing lake, columns standing round it.",
     Large,FitRegion,34,18,10,0,&falls,{},nullptr},
    {"magma.slag",L"The Slag Pit","A ring of slag pools round a basalt stump where something heavy keeps its hoard.",
     Large,FitRegion,34,8,9,1,&slag,{},nullptr},
    {"magma.organ",L"The Basalt Organ","An arc of basalt pipes, some carved with flames, stands over a grated chest.",
     Large,FitRegion,34,20,9,0,&organ,{PuzzleOrder,3,"201",0,L"The pipes fall quiet.",L"The pipes roar together, and the grate sinks into the floor."},organTexts},
    {"magma.ford",L"Cinder Hart Ford","Stepping stones cross a river of lava beside a fallen stone bridge.",
     Large,FitRegion,34,8,10,0,&ford,{},nullptr},
    {"magma.sanctum",L"The Cooled Sanctum","A floor of black glass veined with fire round a clear hot spring.",
     Large,FitRegion,34,10,10,0,&sanctum,{},nullptr},
    {"magma.chimney",L"The Ember Chimney","A hollow basalt flue rises to the roof over a floor of embers.",
     Medium,FitFloor,4,14,9,0,&chimney,{},nullptr},
    {"magma.basking",L"The Basking Rocks","Flat rocks round a lava puddle, warm enough for salamanders to lie on.",
     Medium,FitFloor,6,5,10,0,&basking,{},nullptr},
    {"magma.tube",L"The Lava Tube","A smooth round tube of old lava with a glassy floor and fire in its cracks.",
     Medium,FitFloor,6,10,10,0,&tube,{},nullptr},
    {"magma.altar",L"The Imp Altar","A stepped basalt altar with horn candles burning on it.",
     Medium,FitWall,5,8,9,0,&altar,{},nullptr},
    {"magma.glass",L"The Obsidian Garden","Spikes of black glass grow out of the ash, glinting orange.",
     Medium,FitFloor,5,8,10,0,&glass,{},nullptr},
    {"magma.statues",L"The Ash Statues","Stone figures stand buried to the waist in ash, their arms raised.",
     Medium,FitFloor,6,10,9,0,&statues,{},nullptr},
    {"magma.smelter",L"The Dwarf Smelter","A ruined furnace with its crucible still glowing and the moulds laid out.",
     Medium,FitFloor,6,12,9,0,&smelter,{},nullptr},
    {"magma.explorer",L"The Scorched Explorer","A charred skeleton lies beside a melted shield.",
     Small,FitFloor,3,5,10,0,&explorer,{},nullptr},
    {"magma.bubble",L"The Glass Bubble","A bubble of obsidian cracked open, something tucked inside.",
     Small,FitFloor,3,6,10,0,&bubble,{},nullptr},
    {"magma.fountain",L"The Lava Fountain","A little cone of basalt wells lava at its lip.",
     Small,FitFloor,3,5,10,0,&fountain,{},nullptr},
    {"magma.cooling",L"The Cooling Pool","A pool of steaming water lies in black rock.",
     Small,FitFloor,3,4,9,0,&cooling,{},nullptr},
    {"magma.cairn",L"The Basalt Cairn","Hexagonal stones stacked into a waymark with an ember on top.",
     Small,FitFloor,3,7,9,0,&cairnB,{},nullptr},
    {"magma.vent",L"The Steam Vent","A crack in the floor breathes heat inside a ring of stones.",
     Small,FitFloor,3,4,9,0,&vent,{},nullptr},
    {"magma.opal",L"The Fire-opal Vein","A crack in the wall is shot through with glowing opal.",
     Small,FitWall,3,10,9,0,&opal,{},nullptr},
    {"magma.puddle",L"The Slime Puddle","A crust of cooling slag rings a puddle where magma slimes bubble.",
     Small,FitFloor,3,4,8,0,&puddle,{},nullptr},
};
}   // namespace magmaB
