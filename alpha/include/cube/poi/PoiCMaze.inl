// 2.2.224 points of interest, CONTENT C: Minotaur Labyrinth (look 68). A true dressed-stone maze round the minotaur's
// hall: warm brown masonry, paving, bronze, horns, the amber brazier light.
namespace maze {
using namespace ckit;
inline Rgb bronze(){return rgb(178,126,62);}
inline Rgb horn(){return rgb(226,214,184);}
inline Rgb boneC(){return rgb(214,204,180);}
inline Rgb thread(){return rgb(196,40,40);}
inline Rgb fire(){return rgb(250,150,70);}
inline Rgb dressed(const Build &b){return mix(b.accent(),b.second(),6);}
// a square pier of dressed stone with a plain cap
inline void pier(const Build &b,int u,int v,int h1,Rgb c){footing(b,u,v,u+1,v+1,h1,c,Built,3);box(b,u-1,v-1,u+2,v+2,h1+1,h1+1,shade(c,-10),Built,2);}
// a bull's skull with long horns, facing +v, its base at h
inline void bullSkull(const Build &b,int u,int v,int h){
    box(b,u,v,u+1,v,h,h+1,boneC(),Built,4);b.put(u,v+1,h,shade(boneC(),-10));b.put(u+1,v+1,h,shade(boneC(),-10));
    b.put(u,v+1,h+1,rgb(40,32,28));b.put(u+1,v+1,h+1,rgb(40,32,28));
    rod(b,float(u),float(v),float(h+2),float(u-3),float(v),float(h+4),.3f,horn(),Built,3);
    rod(b,float(u+1),float(v),float(h+2),float(u+4),float(v),float(h+4),.3f,horn(),Built,3);
}
// a bronze brazier on a stone foot, burning amber
inline void brazier(const Build &b,int u,int v){
    const int g=gnd(b,u,v);
    b.put(u,v,g+1,dressed(b));b.put(u,v,g+2,bronze());
    for(int a=-1;a<=1;++a)for(int c=-1;c<=1;++c)if(a||c)b.put(u+a,v+c,g+3,shade(bronze(),-14));
    b.glow(u,v,g+3,fire());
}
// a stone figure of a traveler turned to stone (about 6 high), arms raised or a shield up, facing dir (+v when 0)
inline void stoneFigure(const Build &b,int u,int v,int pose,Rgb c){
    const int g=gnd(b,u,v);
    b.put(u,v,g+1,c);b.put(u+1,v,g+1,c);                    // feet
    b.put(u,v,g+2,c);b.put(u+1,v,g+2,c);
    box(b,u,v,u+1,v,g+3,g+4,shade(c,6),Built,3);             // body
    b.put(u,v,g+5,shade(c,10));b.put(u+1,v,g+5,shade(c,10));   // head
    if(pose==0){b.put(u-1,v,g+4,c);b.put(u-1,v,g+5,c);b.put(u+2,v,g+4,c);b.put(u+2,v,g+5,c);}   // arms up
    else if(pose==1){b.put(u-1,v,g+3,c);b.put(u-1,v+1,g+4,c);box(b,u-1,v+1,u,v+1,g+3,g+5,shade(c,-12));}   // shield up
    else {b.put(u+2,v,g+4,c);rod(b,float(u+2),float(v),float(g+4),float(u+3),float(v+3),float(g+6),.3f,shade(c,-8));}   // sword raised
}
// ---------------------------------------------------------------- L1 The Hall of Horns
inline void hallOfHorns(Build &b){
    recenter(b,12,b.r/3,4,1);
    const int g=b.g0;
    room(b,-14,-14,14,14,g,14);
    for(int v=-14;v<=14;++v)for(int u=-14;u<=14;++u)b.up(u,v,0,((u+v+64)%4<2)?dressed(b):shade(dressed(b),-12));
    // a grid of piers, each crowned with a pair of horns, braziers between them
    for(int v=-9;v<=9;v+=6)for(int su:{-1,1}){const int u=su*8;pier(b,u,v,g+7,dressed(b));bullSkull(b,u,v+2,g+5);}
    for(int v=-6;v<=6;v+=6)for(int su:{-1,1})brazier(b,su*4,v);
    // the champion's dais at the back, the tally board, the hoard
    footing(b,-4,-13,4,-10,g+1,shade(dressed(b),-6));
    for(int u=-3;u<=3;u+=3)bullSkull(b,u,-13,g+2);
    b.scenery(-3,-9,45);
    b.chest(0,-11,2,0,g+2);
    b.guard(0,-3,1);
}
// ---------------------------------------------------------------- L2 The Bronze Court
inline void bronzeCourt(Build &b){
    const int room0=recenter(b,12,b.r/3,4,2);
    const int g=b.g0;
    room(b,-14,-14,14,14,g,14);
    for(int v=-14;v<=14;++v)for(int u=-14;u<=14;++u)if(std::abs(u)<=1 || std::abs(v)<=1)b.up(u,v,0,bronze());
    // an empty plinth in the middle: whatever stood on it walks now. Its footprints lead off in bronze
    footing(b,-3,-3,3,3,g+2,dressed(b));footing(b,-2,-2,2,2,g+3,shade(dressed(b),8));
    for(int k=0;k<5;++k){const int u=4+k*2,v=(k%2)?2:-2;b.put(u,v,gnd(b,u,v),shade(bronze(),-20));b.put(u+1,v,gnd(b,u+1,v),shade(bronze(),-20));}
    // four bronze-capped obelisks at the court's corners
    const int H=std::min(12,room0-3);
    for(int su:{-1,1})for(int sv:{-1,1}){spire(b,su*10,sv*10,g+1,H,1.6f,dressed(b),bronze(),Built,Built);brazier(b,su*7,sv*10);}
    b.chest(0,-12,2);
    b.guard(0,6,2);
}
// ---------------------------------------------------------------- L3 The Thread Maze (key)
const wchar_t *const threadTexts[]={L"Take the red spool",L"A spool of red thread, the end of it still tied to the stone. Someone found the way once."};
inline void threadMaze(Build &b){
    recenter(b,12,b.r/3,4,3);
    const int g=b.g0;
    room(b,-14,-14,14,14,g,12);
    // a little maze inside the great one, walls three high: an authored 7x7 grid of cells, the thread along its true way
    static const char *const grid[15]={
        "###############",
        "#.....#.......#",
        "#.###.#.#####.#",
        "#.#...#.#...#.#",
        "#.#.###.#.#.#.#",
        "#.#.....#.#...#",
        "#.#######.###.#",
        "#.......#...#.#",
        "#######.###.#.#",
        "#.....#...#.#.#",
        "#.###.###.#.#.#",
        "#...#...#.#...#",
        "###.###.#.#####",
        "#.....#.......#",
        "#######.#######"};
    // the true way from the gap at the front (row 14, column 7) to the heart (row 1, column 1)
    static const signed char way[][2]={{7,14},{7,13},{8,13},{9,13},{9,12},{9,11},{9,10},{9,9},{8,9},{7,9},{7,8},{7,7},
        {6,7},{5,7},{4,7},{3,7},{2,7},{1,7},{1,6},{1,5},{1,4},{1,3},{1,2},{1,1}};
    const Rgb wall=dressed(b);
    for(int row=0;row<15;++row)for(int col=0;col<15;++col){
        const int u=(col-7)*2,v=(7-row)*2;
        if(grid[row][col]!='#')continue;
        box(b,u,v,u+1,v+1,g+1,g+3,wall,Built,4);
    }
    for(std::size_t k=0;k+1<sizeof(way)/sizeof(*way);++k){
        const int u0=(way[k][0]-7)*2,v0=(7-way[k][1])*2,u1=(way[k+1][0]-7)*2,v1=(7-way[k+1][1])*2;
        for(int s=0;s<=2;++s){const int u=u0+(u1-u0)*s/2,v=v0+(v1-v0)*s/2;b.put(u,v,g,thread());}
    }
    b.key(1,-14,1,46,0);
    const int hu=(1-7)*2,hv=(7-1)*2;
    b.glow(hu+1,hv+1,g+4,fire());
    b.chest(hu,hv,2,KeyLocked);
}
// ---------------------------------------------------------------- L4 The Mirror Court (puzzle)
const wchar_t *const mirrorTexts[]={L"Turn the bronze mirror",L"Turn the bronze mirror",L"Turn the bronze mirror",L"Turn the bronze mirror",
    L"Read the sun disc's rim",L"Bring the fire to me by every mirror, and I will open."};
inline void mirrorCourt(Build &b){
    recenter(b,12,b.r/3,4,4);
    const int g=b.g0;
    room(b,-14,-14,14,14,g,14);
    // a brazier at the front, four mirrors on stands round the court, the sun disc over the gate at the back
    brazier(b,0,10);
    static const signed char at[4][2]={{-9,6},{-9,-5},{9,-5},{9,6}};
    for(int k=0;k<4;++k){const int u=at[k][0],v=at[k][1],G=gnd(b,u,v);
        for(int h=G+1;h<=G+2;++h)b.put(u,v,h,dressed(b));
        box(b,u,v-1,u,v+1,G+3,G+5,bronze(),Built,2);b.put(u,v,G+4,shade(bronze(),40));
        b.part(u+(u<0?1:-1),v,k,0,k);}
    // the gate: a stone frame, the bronze sun over it, the vault behind
    for(int u=-4;u<=4;++u)for(int h=g+1;h<=g+8;++h){if(std::abs(u)<=2 && h<=g+6)continue;b.put(u,-12,h,b.vary(dressed(b),u,-12,h,4));}
    for(int u=-2;u<=2;++u)for(int h=g+1;h<=g+6;++h)b.door(u,-12,h,shade(bronze(),-30));
    for(int a=0;a<16;++a){const float t=float(a)*.3927f;b.put(int(std::lround(std::cos(t)*2.f)),-11,g+10+int(std::lround(std::sin(t)*2.f)),bronze());}
    b.glow(0,-11,g+10,fire());
    room(b,-3,-18,3,-13,g,7);
    b.chest(0,-16,2,Locked);
    b.read(3,-10,45,4);
}
// ---------------------------------------------------------------- L5 The Sunken Arena
inline void arena(Build &b){
    recenter(b,12,b.r/3,4,5);
    const int g=b.g0;
    room(b,-15,-15,15,15,g,14);
    // stone tiers stepping down in rings to a sand floor
    for(int v=-15;v<=15;++v)for(int u=-15;u<=15;++u){
        const float d=std::sqrt(float(u*u+v*v));if(d>14.5f)continue;
        const int step=std::clamp(int((14.5f-d)/2.f),0,4);
        b.level(u,v,g-step);
        b.put(u,v,g-step,step>=4?b.vary(rgb(196,170,120),u,v,0,6):((int(d)%2)?dressed(b):shade(dressed(b),-12)));
    }
    for(int k=0;k<8;++k){const float a=float(k)*.785f;brazier(b,int(std::lround(std::cos(a)*13.f)),int(std::lround(std::sin(a)*13.f)));}
    footing(b,-1,-1,1,1,g-3,dressed(b));
    b.chest(0,0,1,0,g-2);
    b.guard(4,4,0);
}
// ---------------------------------------------------------------- M1 The Cultists' Altar
const wchar_t *const altarTexts[]={L"Read the altar cloth",L"He was a man once, they say, and will be again when the maze is full."};
inline void cultAltar(Build &b){
    const int g=b.middle(3);b.flatten(4,g,3);
    const int back=wallRoom(b,4,8,g,8);
    const int w=std::max(b.wall,-(b.r+4));
    // a chapel cut into the maze wall: the altar against its back, a row of candles before it, a red runner to the door
    footing(b,-3,back,3,back+2,g+1,dressed(b));
    box(b,-2,back,2,back+1,g+2,g+2,shade(dressed(b),-8));
    bullSkull(b,0,back,g+3);
    for(int u=-3;u<=3;++u)if(u)for(int v:{back+4}){b.put(u,v,g+1,rgb(220,210,180));if(u%2)b.glow(u,v,g+2,fire());}
    for(int v=back+3;v<=w;++v)b.put(0,v,g,rgb(130,36,36));
    for(int su:{-1,1})for(int h=g+1;h<=g+8;++h)b.put(su*4,w,h,b.vary(dressed(b),su*4,w,h,4));
    b.read(1,back+3,46,0);
    b.chest(3,back+6,1);
    b.guard(-2,back+6,0);
}
// ---------------------------------------------------------------- M2 The Warden's Post (lever)
const wchar_t *const wardenTexts[]={L"Pull the portcullis lever"};
inline void wardenPost(Build &b){
    const int g=b.middle(3);b.flatten(4,g,3);
    const int w=std::max(b.wall,-(b.r+4));
    bool rock[9];for(int u=-4;u<=4;++u)rock[u+4]=!b.open(u,w);
    const int back=wallRoom(b,4,7,g,7);
    // the gatehouse front closes the cut: a dressed wall, a portcullis in it and the lever beside it on the maze side
    for(int u=-4;u<=4;++u)for(int h=g+1;h<=g+7;++h){if((std::abs(u)<=1 && h<=g+4) || (!rock[u+4] && h<=g+4))continue;b.put(u,w,h,b.vary(dressed(b),u,w,h,4));}
    for(int u=-4;u<=4;++u)b.put(u,w+1,g+6,shade(dressed(b),-12));
    for(int u=-1;u<=1;++u)for(int h=g+1;h<=g+4;++h)b.door(u,w,h,(h%2)?rgb(60,56,52):rgb(80,74,66));
    b.part(3,w+1,0,9,0);
    // the warden's room: a table, a bench, his lamp, the strongbox under the window
    box(b,2,back+2,3,back+3,g+1,g+1,rgb(110,82,58),Wood,3);
    box(b,-3,back+1,-3,back+3,g+1,g+1,rgb(96,72,50),Wood,3);
    b.glow(-3,back,g+4,fire());
    b.chest(0,back,1,Locked);
}
// ---------------------------------------------------------------- M3 The Dead End
inline void deadEnd(Build &b){
    const int g=b.middle(3);b.flatten(4,g,3);
    const int back=wallRoom(b,2,8,g,6);
    for(int v=back;v<=0;++v)for(int su:{-1,1})b.put(su*3,v,g+1,dressed(b));
    for(int k=0;k<3;++k)skeleton(b,-1+k,back+2+k*2,k,boneC());
    b.chest(0,back,1);
    b.glow(0,back-0,g+4,fire());
}
// ---------------------------------------------------------------- M4 The Three Horns Door (timed)
const wchar_t *const hornsDoorTexts[]={L"Pull the horn lever",L"Pull the horn lever",L"Pull the horn lever",
    L"Read the lintel",L"Three ropes, one bull: pull together or not at all."};
inline void hornsDoor(Build &b){
    const int g=b.middle(4);b.flatten(5,g,3);
    const int back=wallRoom(b,2,6,g,6);
    const int w=std::max(b.wall,-(b.r+4));
    for(int u=-5;u<=5;++u)for(int h=g+1;h<=g+7;++h){if(std::abs(u)<=2 && h<=g+5)continue;b.put(u,w+1,h,b.vary(dressed(b),u,w+1,h,4));}
    for(int u=-2;u<=2;++u)for(int h=g+1;h<=g+5;++h)b.door(u,w+1,h,shade(dressed(b),-14));
    bullSkull(b,0,w+1,g+8);
    // three horn levers set wide apart before it
    static const signed char at[3][2]={{-4,2},{0,3},{4,2}};
    for(int k=0;k<3;++k){const int u=at[k][0],v=w+1+at[k][1];b.put(u,v-1,gnd(b,u,v-1)+1,dressed(b));b.part(u,v,k,9,k);}
    b.chest(0,back+1,2,Locked);
    b.read(-4,w+2,45,3);
}
// ---------------------------------------------------------------- M5 The Garden of the Lost
inline void statueGarden(Build &b){
    const int g=b.middle(3);b.flatten(4,g,3);
    const int back=wallRoom(b,5,9,g,8);
    const Rgb st=rgb(150,146,140);
    // a long gallery of the turned: figures down both sides, a brazier at its end
    for(int k=0;k<3;++k){stoneFigure(b,-4,back+1+k*3,k%3,b.vary(st,-4,back+k*3,k,6));stoneFigure(b,3,back+1+k*3,(k+1)%3,b.vary(st,3,back+k*3,k+3,6));}
    brazier(b,0,back+1);
    for(int k=0;k<3;++k){const int u=-1+k,v=back+5+k*2;if(k!=1)b.put(u,v,g+1,shade(st,-10));}
}
// ---------------------------------------------------------------- M6 The Bull Pen
inline void bullPen(Build &b){
    const int g=b.middle(3);b.flatten(4,g,3);
    const int w=std::max(b.wall,-(b.r+4));
    bool rock[11];for(int u=-5;u<=5;++u)rock[u+5]=!b.open(u,w);
    const int back=wallRoom(b,5,8,g,8);
    const Rgb wood=rgb(110,82,58);
    // a pen cut into the wall, fenced across its front, straw on the floor and a trough at the back
    for(int u=-5;u<=5;++u){if(std::abs(u)<=1 || !rock[u+5])continue;b.put(u,w,g+1,wood,Wood);b.put(u,w,g+2,(u%2)?shade(wood,-10):wood,Wood);if(std::abs(u)==5 || std::abs(u)==2)b.put(u,w,g+3,shade(wood,-14),Wood);}
    for(int k=0;k<9;++k){const int u=-4+int((b.seed>>k)%9u),v=back+2+int((b.seed>>(k+4))%5u);b.put(u,v,g+1,rgb(190,170,90),Leaf);}
    for(int su:{-1,1})b.put(su*3,back,g+1,shade(wood,-8),Wood);
    for(int u=-3;u<=3;++u)b.put(u,back+1,g+1,shade(wood,-8),Wood);
    for(int u=-2;u<=2;++u)b.pool(u,back,g+1,1);
    bullSkull(b,-4,back,g+3);
    b.guard(0,back+4,0);
}
// ---------------------------------------------------------------- M7 The Fountain Court
inline void fountain(Build &b){
    const int g=b.middle(4);b.flatten(5,g,3);
    const int w=std::max(b.wall,-6);
    for(int v=w;v<=-1;++v)for(int u=-4;u<=4;++u)b.dig(u,v,g,g+9);
    for(int u=-4;u<=4;++u)for(int h=g+1;h<=g+8;++h)if(!b.open(u,w-1))b.put(u,w-1,h,b.vary(dressed(b),u,w-1,h,4));
    // the bull's head on the wall over a stone basin; the basin holds what water still seeps
    bullSkull(b,0,w,g+5);
    for(int u=-3;u<=3;++u)for(int v=w;v<=w+2;++v){if(std::abs(u)==3 || v==w+2)b.put(u,v,g+1,dressed(b));else b.pool(u,v,g+1,1);}
    b.put(0,w,g+4,rgb(80,140,170),Glow);
}
// ---------------------------------------------------------------- small finds
inline void chalkArrows(Build &b){
    const int g=b.middle(3);b.flatten(3,g,2);
    const int w=std::max(b.wall,-5);
    for(int v=w;v<=-1;++v)for(int u=-3;u<=3;++u)b.dig(u,v,g,g+8);
    for(int u=-3;u<=3;++u)for(int h=g+1;h<=g+6;++h)if(!b.open(u,w-1))b.put(u,w-1,h,b.vary(dressed(b),u,w-1,h,4));
    const Rgb chalk=rgb(236,232,220);
    for(int k=0;k<2;++k){const int u=-2+k*3,h=g+3+k;b.put(u,w,h,chalk);b.put(u+1,w,h,chalk);b.put(u+1,w,h+1,chalk);b.put(u+1,w,h-1,chalk);}
}
inline void brokenHorn(Build &b){
    const int g=b.middle(2);b.flatten(2,g,2);
    footing(b,-1,-1,1,1,g+2,dressed(b));
    rod(b,-1.f,0.f,float(g+3),1.f,0.f,float(g+6),.6f,horn(),Built,4);
    b.glow(0,1,g+2,fire());
}
const wchar_t *const prisonerTexts[]={L"Read the scratched note",L"Fed me through the bars for a year. Then they stopped coming. I think the bull ate the keeper."};
inline void prisoner(Build &b){
    const int g=b.middle(3);b.flatten(3,g,2);
    const int w=std::max(b.wall,-5);
    for(int v=w;v<=-1;++v)for(int u=-2;u<=2;++u)b.dig(u,v,g,g+7);
    for(int u=-2;u<=2;++u)for(int h=g+1;h<=g+6;++h)if(!b.open(u,w-1))b.put(u,w-1,h,b.vary(dressed(b),u,w-1,h,4));
    for(int h=g+3;h<=g+5;++h){b.put(-1,w,h,rgb(70,66,64));b.put(1,w,h,rgb(70,66,64));}
    b.put(0,w,g+1,boneC());b.put(0,w,g+2,boneC());b.put(0,w,g+3,shade(boneC(),8));
    b.read(0,w+1,44,0);
}
inline void shieldNiche(Build &b){
    const int g=b.middle(3);b.flatten(3,g,2);
    const int w=std::max(b.wall,-5);
    for(int v=w;v<=-1;++v)for(int u=-2;u<=2;++u)b.dig(u,v,g,g+7);
    for(int u=-2;u<=2;++u)for(int h=g+1;h<=g+6;++h)if(!(std::abs(u)<=1 && h>=g+2 && h<=g+5) && !b.open(u,w-1))b.put(u,w-1,h,b.vary(dressed(b),u,w-1,h,4));
    for(int a=0;a<12;++a){const float t=float(a)*.5236f;const int U=int(std::lround(std::cos(t)*1.4f));if(!b.open(U,w-1))b.put(U,w-1,g+3+int(std::lround(std::sin(t)*1.4f)),bronze());}
    if(!b.open(0,w-1))b.put(0,w-1,g+3,shade(bronze(),30));
    b.chest(0,w,1);
}
const wchar_t *const brazierShrineTexts[]={L"Read the offering bowl",L"Kept burning for the ones still inside. Add a stick if you pass."};
inline void brazierShrine(Build &b){
    const int g=b.middle(2);b.flatten(3,g,2);
    brazier(b,0,-1);
    box(b,-1,1,1,1,g+1,g+1,shade(dressed(b),-10));
    b.read(0,2,58,0);
}
inline void mapMural(Build &b){
    const int g=b.middle(3);b.flatten(3,g,2);
    const int w=std::max(b.wall,-5);
    for(int v=w;v<=-1;++v)for(int u=-4;u<=4;++u)b.dig(u,v,g,g+9);
    for(int u=-4;u<=4;++u)for(int h=g+1;h<=g+8;++h)if(!b.open(u,w-1))b.put(u,w-1,h,b.vary(dressed(b),u,w-1,h,4));
    // a carved plan of the maze: grooves in a square spiral, a red dot at its heart
    for(int u=-3;u<=3;++u)for(int h=g+2;h<=g+7;++h){const int a=std::max(std::abs(u),std::abs(h-g-4)*1);if(a%2==1 && !(u==a && h==g+4) && !b.open(u,w-1))b.put(u,w-1,h,shade(dressed(b),-28));}
    if(!b.open(0,w-1))b.put(0,w-1,g+4,thread());
}
inline void hoofprints(Build &b){
    // pressed into the paving where it lies: no levelling
    for(int k=0;k<3;++k){const int u=-3+k*2,v=(k%2)?1:-1;for(int a=0;a<2;++a)for(int c=0;c<2;++c)if(a+c<2)b.put(u+a,v+c,gnd(b,u+a,v+c),shade(b.second(),-30));}
}
inline void wallGap(Build &b){
    const int g=b.middle(4);b.flatten(4,g,2);
    heap(b,0,1,3.f,3,dressed(b),b.main(),4);
    for(int u=-4;u<=4;++u)if(std::abs(u)>2)for(int h=g+1;h<=g+5;++h)b.put(u,-2,h,b.vary(dressed(b),u,-2,h,4));
    b.chest(0,-4,0);
}
constexpr Def set[]={
    {"maze.horns",L"The Hall of Horns","Every pillar in this hall carries a pair of horns, and the newest are fresh.",
     Large,FitRegion,34,14,10,1,&hallOfHorns,{},nullptr},
    {"maze.bronze",L"The Bronze Court","An empty plinth stands in a bronze-paved court, and its statue's footprints lead away.",
     Large,FitRegion,34,14,8,2,&bronzeCourt,{},nullptr},
    {"maze.thread",L"The Thread Maze","A small maze inside the great one, a red thread laid along its true way.",
     Large,FitRegion,34,8,9,0,&threadMaze,{PuzzleNone,1,nullptr,0,nullptr,nullptr},threadTexts},
    {"maze.mirrors",L"The Mirror Court","Bronze mirrors stand round a court, all facing different ways.",
     Large,FitRegion,34,14,9,0,&mirrorCourt,{PuzzleAll,4,nullptr,0,L"The mirror turns. Somewhere the light still falls short of the disc.",L"The fire runs mirror to mirror to the sun disc, and the gate opens."},mirrorTexts},
    {"maze.arena",L"The Sunken Arena","An arena where the maze's prisoners once fought, its tiers stepping down to sand.",
     Large,FitRegion,34,14,8,1,&arena,{},nullptr},
    {"maze.altar",L"The Bull Altar","The maze cultists keep an altar to the bull, candles still burning.",
     Medium,FitWall,3,7,8,0,&cultAltar,{},altarTexts},
    {"maze.warden",L"The Warden's Post","A warden's gatehouse is cut into the maze wall, built to keep the maze in.",
     Medium,FitWall,3,7,8,0,&wardenPost,{PuzzleAll,1,nullptr,0,nullptr,L"Chains rattle, and the portcullis rises."},wardenTexts},
    {"maze.deadend",L"The Last Dead End","A dead end where many found the end of the maze before you.",
     Medium,FitWall,4,7,8,0,&deadEnd,{},nullptr},
    {"maze.hornsdoor",L"The Door of Three Horns","A sealed door under a bull's skull, three horn levers set wide apart before it.",
     Medium,FitWall,3,7,8,1,&hornsDoor,{PuzzleTimed,3,nullptr,10,L"The levers creep back up. They must be pulled together.",L"All three horns are down at once, and the door sinks into the floor."},hornsDoorTexts},
    {"maze.statues",L"The Garden of the Lost","Adventurers stand turned to stone in mid-step.",
     Medium,FitWall,3,7,8,1,&statueGarden,{},nullptr},
    {"maze.bullpen",L"The Bull Pen","The skull bulls are penned here on old straw, behind a broken fence.",
     Medium,FitWall,3,7,7,0,&bullPen,{},nullptr},
    {"maze.fountain",L"The Bull Fountain","A bull's head fountain on the wall still drips into its basin.",
     Medium,FitWall,3,7,7,0,&fountain,{},nullptr},
    {"maze.chalk",L"The Chalk Arrows","Chalk arrows on the wall point the wrong way: someone else's mistake.",
     Small,FitWall,4,8,8,0,&chalkArrows,{},nullptr},
    {"maze.horn",L"The Broken Horn","A huge broken horn is kept on a plinth like a relic.",
     Small,FitFloor,2,8,8,0,&brokenHorn,{},nullptr},
    {"maze.prisoner",L"The Prisoner's Cell","A prisoner's bones still hang in their chains, a note scratched beside them.",
     Small,FitWall,3,8,8,0,&prisoner,{},prisonerTexts},
    {"maze.shield",L"The Shield Niche","A bronze shield hangs in a niche in the wall.",
     Small,FitWall,3,8,7,0,&shieldNiche,{},nullptr},
    {"maze.brazier",L"The Kept Brazier","Someone keeps this brazier burning for the ones still inside.",
     Small,FitFloor,3,6,7,0,&brazierShrine,{},brazierShrineTexts},
    {"maze.mural",L"The Maze Map","A plan of the maze is carved in the wall, far too small to use.",
     Small,FitWall,3,7,7,0,&mapMural,{},nullptr},
    {"maze.hoofprints",L"The Hoofprints","Hoofprints the size of shields are pressed into the paving.",
     Small,FitFloor,3,5,7,0,&hoofprints,{},nullptr},
    {"maze.gap",L"The Broken Wall","A gap in a maze wall, and a little cache behind the rubble.",
     Small,FitFloor,4,7,7,0,&wallGap,{},nullptr},
};
}   // namespace maze
