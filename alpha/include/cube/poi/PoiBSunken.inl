// Sunken City (47): a drowned city of canals, plazas and a palace under a green-water sky (CONTENT B, poi-b.md).
namespace sunkenB {
using namespace kitB;
inline Rgb marble(){return rgb(164,176,166);}
inline Rgb algae(){return rgb(62,108,82);}
inline Rgb bronze(){return rgb(108,146,112);}
inline Rgb paving(const Build &b){return mix(b.second(),rgb(150,156,140),6);}
inline Rgb wood(){return rgb(84,70,56);}
inline Rgb seaGlass(const Build &b){return b.shine();}

// A column (round, radius 1.2) from the cell's ground up `high`, a square base and capital; broken shorter when
// `broken`.
inline void column(const Build &b,int u,int v,int high,bool broken) {
    const int g=b.ground(u,v);if(g<=-999)return;
    const int top=std::min(g+(broken?high/2:high),b.roof(u,v)-1);
    box(b,u-1,u+1,v-1,v+1,g+1,g+1,shade(marble(),-10),Built,3);
    b.pillar(u,v,g+2,top-1,1.f,marble(),Built,5);
    if(!broken)box(b,u-1,u+1,v-1,v+1,top,top,shade(marble(),8),Built,3);
    else b.put(u,v,top,mix(marble(),algae(),6));
    if(b.hash(u,v,3)%3u==0)b.put(u+1,v,g+2,algae(),Leaf);
}

// L1 The Drowned Plaza: a square sunk a block under the water, a tiered fountain with its statue, broken colonnades.
inline void plaza(Build &b) {
    const int R=b.r,g=b.middle(R/3);
    const int h=std::clamp(openRadius(b,int(float(R)*.65f))-2,10,int(float(R)*.55f));
    for(int v=-h;v<=h;++v)for(int u=-h;u<=h;++u){if(!buildable(b,u,v))continue;
        b.pool(u,v,g,1);if(((u+v)&3)==0 || std::abs(u)==h || std::abs(v)==h)b.put(u,v,g-1,paving(b),Built);}
    // the fountain: three round basins, the statue on top
    const int fu=h/3,fv=-h/3;
    for(int t=0;t<3;++t){const float rr=4.5f-float(t)*1.4f;const int z=g+t*2;
        ring(fu,fv,rr-1.f,rr,[&](int u,int v,float){b.put(u,v,z,marble());b.put(u,v,z+1,marble());});
        disc(fu,fv,rr-1.f,[&](int u,int v,float){b.put(u,v,z,marble());b.put(u,v,z+1,rgb(90,150,160),Water);});}
    figure(b,fu,fv,g+5,1,mix(marble(),bronze(),8),true);
    // colonnades along two sides, some fallen
    for(int k=-h+3;k<=h-3;k+=5){column(b,k,-h+2,12,b.hash(k,1)%3u==0);column(b,-h+2,k,12,b.hash(k,2)%3u==0);}
    for(int k=-h+3;k<=h-8;k+=5)if(b.hash(k,1)%3u!=0 && b.hash(k+5,1)%3u!=0){const int gg=b.ground(k,-h+2);if(gg>-999)for(int u=k;u<=k+5;++u)b.put(u,-h+2,std::min(gg+12,b.roof(u,-h+2)-1),shade(marble(),6));}
}
// L2 The Captain's Wreck: a ship wedged across a canal, its mast leaning, the drowned captain on her deck.
inline void wreck(Build &b) {
    const int R=b.r,g=b.middle(R/3);
    const int cw=int(float(R)*.8f);
    for(int u=-cw;u<=cw;++u)for(int v=-4;v<=4;++v)if(buildable(b,u,v))b.pool(u,v,g,std::abs(v)<=2?3:1);
    // the hull along u, tilted toward +v
    const int L=12,W=4;
    for(int u=-L;u<=L;++u){const float f=float(u)/float(L+1);const int w=int(std::lround(float(W)*std::sqrt(std::max(0.f,1.f-f*f))));
        for(int v=-w;v<=w;++v){const int lift=(v+W)/3;
            b.put(u,v-6,g-1+lift,b.vary(wood(),u,v,0,5),Wood);
            if(std::abs(v)==w || std::abs(u)==L)for(int z=0;z<=3;++z)b.put(u,v-6,g+lift+z,b.vary(z==3?shade(wood(),10):wood(),u,v,z,4),Wood);
        }
        if(u%3==0)for(int v=-w+1;v<=w-1;++v)b.put(u,v-6,g+3+(v+W)/3,shade(wood(),-8),Wood);   // deck beams
    }
    // the mast, leaning, and a rag of sail
    for(int k=0;k<14;++k){const int u=2+k/3,h=g+2+k;b.put(u,-6,h,shade(wood(),-12),Wood);if(k>5 && k<12)b.put(u,-5,h,mix(rgb(170,160,130),algae(),5),Leaf);}
    b.chest(-6,-6,2,0,g+1);
    b.guard(4,4,1);
}
// L3 The Palace Gate: steps up to a portico of six columns under a pediment; three doors, and a mosaic on the steps
// tells which order the tide used them.
const wchar_t *const gateTexts[]={L"Knock at the king's door",L"Knock at the merchants' door",L"Knock at the sea door",
    L"Read the step mosaic",L"The tide came in by the sea door, bowed at the king's, and left by the merchants'."};
inline void gate(Build &b) {
    const int R=b.r;
    const int pv=-std::clamp(openRadius(b,int(float(R)*.6f))-6,8,int(float(R)*.45f));
    const int g=pad(b,8,0,pv,4);
    const Rgb wall=mix(b.main(),marble(),6);
    // the back wall with three doors, the hall behind it
    for(int u=-10;u<=10;++u){col(b,u,pv-4,g+1,g+12,b.vary(wall,u,0,0,4),Built,4);col(b,u,pv-10,g+1,g+12,wall,Built,4);for(int v=pv-10;v<=pv-4;++v)b.put(u,v,g+13,shade(wall,-10));}
    for(int v=pv-10;v<=pv-4;++v){col(b,-10,v,g+1,g+12,wall,Built,4);col(b,10,v,g+1,g+12,wall,Built,4);}
    // the floor of the hall and the portico, two up
    for(int u=-11;u<=11;++u)for(int v=pv-10;v<=pv+2;++v){const int gg=b.ground(u,v);if(gg>-999 && gg<g+2)col(b,u,v,gg+1,g+2,marble(),Built,3);}
    const int du[3]={0,-6,6};
    for(int k=0;k<3;++k){for(int u=du[k]-1;u<=du[k]+1;++u)for(int z=3;z<=7;++z){
        if(k==0)b.door(u,pv-4,g+z,shade(wall,-24));else b.put(u,pv-4,g+z,shade(wall,-30));}
        b.part(du[k],pv-2,k,45,k,g+3);}
    b.chest(0,pv-7,2,Locked,g+3);
    // the portico: six columns and a pediment
    for(int k=0;k<6;++k)column(b,-10+k*4,pv+1,11,false);
    for(int u=-11;u<=11;++u){b.put(u,pv+1,g+12,marble());for(int z=1;z<=5;++z)if(std::abs(u)<=11-z*2)b.put(u,pv+1,g+12+z,shade(marble(),z*3));}
    // the steps and their mosaic
    for(int s=0;s<3;++s)for(int u=-11;u<=11;++u)for(int v=pv+3+s;v<=pv+3+s;++v){const int gg=b.ground(u,v);if(gg>-999 && gg<g+2-s)col(b,u,v,gg+1,g+2-s,marble(),Built,3);}
    for(int u=-4;u<=4;++u)b.put(u,pv+2,g+2,(u+40)%3==0?seaGlass(b):bronze(),(u+40)%3==0?Glow:Built);
    b.read(0,pv+7,45,3);

}
// L4 The Merchant Canal: a canal with stone banks, stall arches along them, a hump bridge, moored boats.
inline void canal(Build &b) {
    const int R=b.r,g=b.middle(R/3);
    const int L=int(float(R)*.8f);
    for(int v=-L;v<=L;++v){for(int u=-3;u<=3;++u)if(buildable(b,u+8,v))b.pool(u+8,v,g,3);
        for(int k=-1;k<=1;k+=2){const int u=8+k*4;if(b.open(u,v)){b.level(u,v,g);b.put(u,v,g,paving(b),Built);if(v%2==0)b.put(u,v,g+1,marble(),Built);}}}
    // stalls along the bank: arches with cloth awnings
    for(int v=-L+6;v<=L-6;v+=9){const int u=2;const int gg=b.ground(u,v);if(gg<=-999)continue;
        arch(b,u,v,gg,2,5,1,1,false,marble(),Built);
        for(int dv=-2;dv<=2;++dv)b.put(u-1,v+dv,gg+5,(dv&1)?rgb(150,70,60):rgb(190,170,120),Wood);
        box(b,u-1,u-1,v-1,v+1,gg+1,gg+1,wood(),Wood,3);}
    // the hump bridge over the canal
    for(int u=3;u<=13;++u){const int rise=3-std::abs(u-8)/2;for(int v=-1;v<=1;++v){b.put(u,v,g+rise,b.vary(marble(),u,v,0,4),Built);if(std::abs(v)==1)b.put(u,v,g+rise+1,marble(),Built);}}
    hull(b,8,12,g-1,3,1,wood());hull(b,8,-14,g-1,3,1,shade(wood(),8));
    b.guard(-4,-10,0);b.guard(-4,10,0);
}
// L5 The Tide Jelly's Cistern: a great round basin inside a ring of columns, the tide jelly drifting over it.
inline void cistern(Build &b) {
    const int R=b.r,g=b.middle(R/3);
    const float br=float(std::clamp(openRadius(b,int(float(R)*.6f))-5,8,int(float(R)*.4f)));
    disc(0,0,br,[&](int u,int v,float d){b.pool(u,v,g,d<br-2.f?4:1);});
    ring(0,0,br,br+1.2f,[&](int u,int v,float){if(b.open(u,v)){b.level(u,v,g);b.put(u,v,g,marble(),Built);}});
    const int n=12;
    int top=g+12;
    for(int k=0;k<n;++k){int u,v;polar(float(k)/float(n)*2.f*Pi+.13f,br+4.f,u,v);column(b,u,v,12,k%5==3);}
    for(int k=0;k<n*8;++k){int u,v;polar(float(k)/float(n*8)*2.f*Pi,br+4.f,u,v);const int rf=b.roof(u,v);if(rf>-999 && b.hash(k/8,9)%5u!=3)b.put(u,v,std::min(top,rf-1),shade(marble(),6));}
    int cu,cv;polar(-2.4f,br+4.f,cu,cv);(void)top;
    const int cg=b.ground(cu+2,cv+2);if(cg>-999)b.chest(cu+2,cv+2,2);
    b.guard(0,0,2);
}
// M1 The Siren's Rock: a rock in a pool with a seat carved like a shell.
inline void siren(Build &b) {
    const int g=pad(b,5);
    disc(0,0,5.f,[&](int u,int v,float d){b.pool(u,v,g,d<3.5f?2:1);});
    b.blob(0.f,0.f,float(g),2.4f,2.4f,2.6f,[&](int u,int v,int h,Rgb &c,T &t){c=b.vary(b.main(),u,v,h,5);t=Rock;return h>g-2;});
    for(int k=0;k<5;++k){const float a=Pi*(.15f+.7f*float(k)/4.f);int u,v;polar(a,1.8f,u,v);b.put(u,-v,g+3,rgb(220,200,190));b.put(u,-v,g+4,rgb(230,212,200));}
    b.guard(0,4,0);
}
// M2 The Hump Bridge: a canal with a stone bridge humped over it.
inline void bridge(Build &b) {
    const int g=pad(b,6);
    for(int u=-7;u<=7;++u)for(int v=-2;v<=2;++v)b.pool(u,v,g,2);
    for(int v=-5;v<=5;++v){const int rise=3-std::abs(v)/2;for(int u=-1;u<=1;++u)b.put(u,v,g+rise,b.vary(marble(),u,v,0,4),Built);
        if(rise>0){b.put(-2,v,g+rise+1,marble());b.put(2,v,g+rise+1,marble());}}
    for(int k=-1;k<=1;k+=2)col(b,k*3,0,g-1,g+1,marble(),Built,3);
}
// M3 The Leaning Tower: a round tower tilted toward the water, windows open, its top broken off.
inline void tower(Build &b) {
    const int g=pad(b,5);
    const int top=std::min(g+18,b.roof(0,0)-2);
    for(int h=g+1;h<=top;++h){const float cu=float(h-g)*.18f;
        ring(0,0,0.f,3.2f,[&](int u,int v,float){const float x=float(u)-cu,d=dist(x,float(v));if(d<2.f || d>3.2f)return;
            const bool win=((h-g)%6==3) && std::abs(v)<=0;if(win)return;
            if(h>top-3 && b.hash(u,v,h)%3u==0)return;
            b.put(u,v,h,b.vary(mix(b.main(),marble(),5),u,v,h,5),Built);});}
    for(int k=0;k<5;++k){const int u=4+int(b.frac(k)*3.f),v=-2+int(b.frac(k,1)*4.f);b.put(u,v,g+1,marble());}
}
// M4 The Mosaic Court: a court floored with a great fish in tiles, a border of waves.
inline void mosaic(Build &b) {
    const int g=pad(b,7);(void)g;
    for(int v=-6;v<=6;++v)for(int u=-6;u<=6;++u){
        const float x=float(u)/5.f,y=float(v)/3.f;
        const bool body=x*x+y*y<=1.f && u<4;
        const bool tail=u>=4 && std::abs(v)<=u-3;
        const bool eye=u==-3 && v==0;
        const bool edge=std::max(std::abs(u),std::abs(v))==6;
        Rgb c=paving(b);T t=Built;
        if(edge)c=((u+v)&1)?bronze():b.accent();
        else if(eye){c=seaGlass(b);t=Glow;}
        else if(body || tail)c=((u*3+v)&3)?mix(b.accent(),rgb(190,150,80),7):rgb(200,170,100);
        inlay(b,u,v,c,t);
    }
    b.scenery(0,7,45);
}
// M5 The Drowned Garden: stone planters full of kelp, sea glass among them.
inline void garden(Build &b) {
    const int g=pad(b,6);
    for(int k=0;k<4;++k){const int u=k%2?3:-3,v=k<2?-3:3;
        ring(u,v,0.f,1.6f,[&](int x,int y,float d){b.put(x,y,g+1,marble());if(d>.8f)b.put(x,y,g+2,marble());});
        for(int s=0;s<3;++s){const int x=u-1+s,hgt=4+int(b.frac(k,s)*5.f);for(int z=2;z<=hgt;++z)b.put(x,v+(z%3==0?1:0)*(s==1?0:1),g+z,b.vary(algae(),x,v,z,8),Leaf);}}
    for(int k=0;k<5;++k){int u,v;polar(b.frac(k,7)*2.f*Pi,2.f,u,v);b.glow(u,v,g+1,seaGlass(b));}
}
// M6 The Fallen Bell: a bell tower's stump, its bronze bell lying on its side in the rubble.
inline void bell(Build &b) {
    const int g=pad(b,6);
    box(b,-6,-3,-6,-3,g+1,g+7,mix(b.main(),marble(),5),Built,5);for(int h=g+5;h<=g+7;++h)b.hollow(-4,-3,h);
    for(int k=0;k<6;++k){const int u=-2+int(b.frac(k)*5.f),v=-5+int(b.frac(k,1)*5.f);b.put(u,v,g+1,mix(b.main(),marble(),5));}
    for(int z=0;z<4;++z){const int r=1+z/2;for(int dv=-r;dv<=r;++dv)for(int dh=-r;dh<=r;++dh)if(dv*dv+dh*dh<=r*r && (z==0 || dv*dv+dh*dh>=(r-1)*(r-1)))b.put(2+z,2+dv,g+1+r+dh,b.vary(bronze(),z,dv,dh,6),Built);}
}
// M7 The Last King: a crowned statue with one hand held out over the water.
const wchar_t *const kingTexts[]={L"Read the plinth",L"He held his hand out to the sea and told it to stop. It did not."};
inline void king(Build &b) {
    const int g=pad(b,4);
    const Rgb stone=mix(marble(),bronze(),6);
    figure(b,0,0,g,2,stone,false);
    for(int u=3;u<=7;++u){b.put(u,0,g+15,stone);b.put(u,1,g+15,stone);}
    for(int u=-1;u<=1;++u){b.put(u,0,g+21,rgb(200,170,90));if(u!=0)b.put(u,0,g+22,rgb(200,170,90));}
    b.read(0,3,45,0);
}
// S1 The Canal Boat: a little boat tied at the water's edge, a chest in it.
inline void boat(Build &b) {
    const int g=pad(b,3);
    disc(0,0,2.6f,[&](int u,int v,float){b.pool(u,v,g,2);});
    hull(b,0,0,g-1,2,1,wood());
    b.chest(0,0,0,0,g+1);
}
// S2 The Drowned Sailor: a sailor's bones with a sealed note.
const wchar_t *const sailorTexts[]={L"Read the sealed note",L"If the palace doors open again, the tide will come back for the city. Keep them shut."};
inline void sailor(Build &b){const int g=pad(b,3);(void)g;b.read(0,0,44,0);bones(b,2,0,rgb(214,204,180));}
// S3 The Amphora Pile: tall jars stacked where a cargo was landed.
inline void amphora(Build &b) {
    const int g=pad(b,3);
    const Rgb clay=rgb(150,96,70);
    for(int k=0;k<4;++k){const int u=-2+k%2*2,v=-1+k/2*2;col(b,u,v,g+1,g+3,clay,Built,6);b.put(u,v,g+4,shade(clay,-14));}
    b.scenery(2,2,57);
}
// S4 The Fallen Column: a column lying where it fell, its capital broken off.
inline void fallen(Build &b) {
    const int g=pad(b,4);
    for(int u=-4;u<=3;++u)b.pillar(u,0,g+1,g+1,1.f,marble(),Built,5);
    for(int u=-4;u<=3;++u)b.put(u,0,g+2,marble());
    box(b,5,6,-1,1,g+1,g+2,shade(marble(),8),Built,4);
}
// S5 The Fountain Head: a fish's head carved on the wall, a thread of water from its mouth into a basin.
inline void spout(Build &b) {
    const int g=pad(b,3);
    const int w=std::max(b.wall,-b.r-3);
    wallMass(b,w,3,10);
    box(b,-1,1,w+1,w+1,g+5,g+6,bronze(),Built,4);b.glow(1,w+1,g+6,seaGlass(b));
    for(int h=g+2;h<=g+4;++h)b.put(0,w+2,h,rgb(100,170,180),Water);
    ring(0,w+3,.6f,1.8f,[&](int u,int v,float){b.put(u,v,g+1,marble());});b.put(0,w+3,g+1,rgb(100,170,180),Water);
}
// S6 The Crab Nest: a heap of shells and sand where the canal crabs gather.
inline void crabs(Build &b) {
    const int g=pad(b,3);
    disc(0,0,2.4f,[&](int u,int v,float){inlay(b,u,v,rgb(170,160,130));if(b.hash(u,v)%3u==0)b.put(u,v,g+1,rgb(220,200,190));});
    b.guard(0,3,0);
}
// S7 The Lamp Post: an old city lamp, green with age, its sea-glass lantern still lit.
inline void lamp(Build &b) {
    const int g=pad(b,3);
    col(b,0,0,g+1,g+6,bronze(),Built,3);b.put(1,0,g+6,bronze());b.put(1,0,g+5,bronze());b.glow(1,0,g+4,seaGlass(b));
    box(b,-1,1,-1,1,g+1,g+1,marble(),Built,3);
}
// S8 The Well: a round well, a crank over it, water far down.
inline void well(Build &b) {
    const int g=pad(b,3);
    ring(0,0,1.f,2.2f,[&](int u,int v,float){col(b,u,v,g+1,g+2,marble(),Built,4);});
    disc(0,0,1.f,[&](int u,int v,float){b.level(u,v,g-3);b.pool(u,v,g-2,1);});
    col(b,-2,0,g+3,g+5,wood(),Wood,2);col(b,2,0,g+3,g+5,wood(),Wood,2);for(int u=-1;u<=1;++u)b.put(u,0,g+5,wood(),Wood);
    b.scenery(0,3,45);
}
constexpr Def set[]={
    {"sunken.plaza",L"The Drowned Plaza","A square sunk under a hand of water, a tiered fountain and its statue at the middle.",
     Large,FitRegion,34,14,10,0,&plaza,{},nullptr},
    {"sunken.wreck",L"The Captain's Wreck","A ship wedged across a canal, her mast leaning and her captain still aboard.",
     Large,FitRegion,34,14,9,0,&wreck,{},nullptr},
    {"sunken.gate",L"The Palace Gate","A portico of columns stands before sealed doors, with a mosaic on the steps.",
     Large,FitRegion,34,20,9,0,&gate,{PuzzleOrder,3,"201",0,L"The doors stay silent.",L"Behind the king's door a bolt slides back."},gateTexts},
    {"sunken.canal",L"The Merchant Canal","A canal of stone banks lined with stall arches, a hump bridge over it.",
     Large,FitRegion,34,8,10,0,&canal,{},nullptr},
    {"sunken.cistern",L"The Tide Cistern","A great round basin inside a ring of columns, something drifting over the water.",
     Large,FitRegion,34,14,9,1,&cistern,{},nullptr},
    {"sunken.siren",L"The Siren's Rock","A rock in a pool with a seat carved like a shell.",
     Medium,FitWater,5,6,9,0,&siren,{},nullptr},
    {"sunken.bridge",L"The Hump Bridge","A stone bridge humps over a short canal.",
     Medium,FitFloor,6,7,10,0,&bridge,{},nullptr},
    {"sunken.tower",L"The Leaning Tower","A round tower leans toward the water, its top broken away.",
     Medium,FitFloor,5,16,9,0,&tower,{},nullptr},
    {"sunken.mosaic",L"The Mosaic Court","A court floored with a great fish in tiles.",
     Medium,FitFloor,7,4,10,0,&mosaic,{},nullptr},
    {"sunken.garden",L"The Drowned Garden","Stone planters full of kelp, sea glass glowing among them.",
     Medium,FitFloor,5,10,10,0,&garden,{},nullptr},
    {"sunken.bell",L"The Fallen Bell","A bell tower's stump, its bronze bell lying on its side.",
     Medium,FitFloor,6,9,9,0,&bell,{},nullptr},
    {"sunken.king",L"The Last King","A crowned statue holds a hand out over the water.",
     Medium,FitFloor,4,24,9,0,&king,{},kingTexts},
    {"sunken.boat",L"The Canal Boat","A little boat tied at the water's edge.",
     Small,FitWater,3,4,10,0,&boat,{},nullptr},
    {"sunken.sailor",L"The Drowned Sailor","A sailor's bones lie beside a sealed note.",
     Small,FitFloor,3,4,10,0,&sailor,{},sailorTexts},
    {"sunken.amphora",L"The Amphora Pile","Tall jars stacked where a cargo was landed.",
     Small,FitFloor,3,6,10,0,&amphora,{},nullptr},
    {"sunken.fallen",L"The Fallen Column","A column lies where it fell, its capital broken off.",
     Small,FitFloor,6,5,10,0,&fallen,{},nullptr},
    {"sunken.spout",L"The Fountain Head","A carved fish on the wall still pours a thread of water.",
     Small,FitWall,3,9,9,0,&spout,{},nullptr},
    {"sunken.crabs",L"The Crab Nest","A heap of shells and sand where the canal crabs gather.",
     Small,FitFloor,3,4,8,0,&crabs,{},nullptr},
    {"sunken.lamp",L"The Lamp Post","An old city lamp, green with age, still lit.",
     Small,FitFloor,3,8,9,0,&lamp,{},nullptr},
    {"sunken.well",L"The Well","A round well with a crank, water far down.",
     Small,FitFloor,3,7,9,0,&well,{},nullptr},
};
}   // namespace sunkenB
