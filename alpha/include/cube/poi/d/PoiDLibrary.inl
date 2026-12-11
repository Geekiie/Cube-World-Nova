// 2.2.224 CONTENT D: The Lich Library (87): a maze of book walls and reading halls (notes2222x\poi-d.md 5).
// Dark wood shelves of many-coloured books on indigo masonry, lavender rune light, brass.
namespace d_library {
inline Rgb wood(){return rgb(78,52,38);}
inline Rgb brass(){return rgb(184,150,72);}
inline Rgb parchment(){return rgb(214,200,160);}
inline Rgb rune(const Build &b){return b.shine();}
inline Rgb book(const Build &b,int a,int k)
{
    static const unsigned char c[7][3]={{120,40,44},{48,70,120},{60,96,58},{130,104,52},{88,56,110},{140,120,96},{50,46,60}};
    const auto &q=c[b.hash(a,k,0x60)%7u];return b.vary(rgb(q[0],q[1],q[2]),a,k,0,8);
}
// A shelf wall along u (alongU) or v from a0 to a1 at the other coordinate `at`: posts at its ends and every 4,
// a plank every third block, books between.
inline void shelves(const Build &b,int a0,int a1,int at,int g,int H,bool alongU,int depth=1)
{
    for(int a=a0;a<=a1;++a)for(int d=0;d<depth;++d)for(int k=1;k<=H;++k) {
        const int u=alongU?a:at+d,v=alongU?at+d:a;
        const bool post=a==a0 || a==a1 || ((a-a0)%4)==0,plank=(k%3)==1 || k==H;
        dset::P(b,u,v,g+k,(post || plank)?b.vary(wood(),u,v,g+k,5):book(b,a*7+d,k));
    }
}
inline void desk(const Build &b,int u,int v,int g,int half,bool alongU,bool candle)
{
    for(int a=-half;a<=half;++a){const int U=alongU?u+a:u,V=alongU?v:v+a;dset::P(b,U,V,g+2,wood());if(std::abs(a)==half)dset::P(b,U,V,g+1,wood());}
    if(candle){dset::P(b,u,v,g+3,parchment());dset::P(b,u,v,g+4,rune(b),Glow);}
}
inline void lectern(const Build &b,int u,int v,int g){dset::S(b,u,v,g+1,g+2,wood());dset::P(b,u,v,g+3,parchment());}
// ------------------------------------------------------------------------------------------------------- large
inline void readingHall(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    const int H=dset::tallest(b,0,0,11);
    // The hall: shelf walls on four sides, each with a doorway at its middle.
    for(int s:{-1,1}){shelves(b,-18,-3,s*18,g,H,true);shelves(b,3,18,s*18,g,H,true);shelves(b,-18,-3,s*18,g,H,false);shelves(b,3,18,s*18,g,H,false);}
    // The gallery along the back wall: a walk six up, its stairs at the east end.
    for(int u=-17;u<=17;++u)for(int v=-17;v<=-15;++v)dset::P(b,u,v,g+6,wood());
    for(int u=-17;u<=12;++u)if(u%3)dset::P(b,u,-14,g+7,brass());
    for(int k=1;k<=5;++k)dset::box(b,12+k,-14+0,12+k,-13,g+1,g+k,wood());
    // Rows of long reading desks with candles.
    for(int v=-8;v<=8;v+=8)for(int s:{-1,1})desk(b,s*8,v,g,4,true,true);
    lectern(b,0,-12,g);
    b.guard(0,-10,1);
    b.chest(0,-16,2,0,g+7);
}
const wchar_t *const orreryTexts[]={L"Turn the red rune stone",L"Turn the green rune stone",L"Turn the blue rune stone",L"Read the orrery's plate",
                                    L"The arms are set innermost first. Wake the stones as the arms are ordered."};
inline void orrery(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    for(float r:{4.f,8.f,12.f})dset::inlay(b,0,0,r,b.accent(),Built,r-1.f,3);
    // The orrery: a brass post with three arms, each a coloured sphere; innermost blue, then green, then red.
    const int H=dset::tallest(b,0,0,10);
    dset::S(b,0,0,g+1,g+H,brass());
    const Rgb sphere[3]={rgb(60,100,230),rgb(70,190,90),rgb(220,60,60)};
    for(int k=0;k<3;++k) {
        const float a=float(k)*2.1f,len=3.f+float(k)*2.5f;const int h=g+H-k*2;
        const int eu=int(std::lround(std::cos(a)*len)),ev=int(std::lround(std::sin(a)*len));
        for(int s=1;s<=int(len);++s)dset::P(b,int(std::lround(std::cos(a)*float(s))),int(std::lround(std::sin(a)*float(s))),h,brass());
        b.blob(float(eu),float(ev),float(h-1),1.f,1.f,1.f,[&](int U,int V,int Hh,Rgb &c,unsigned char &t){c=sphere[k];t=Glow;return true;});
    }
    // Three rune stones on the outer ring, each lit in its colour.
    const Rgb stoneC[3]={rgb(220,60,60),rgb(70,190,90),rgb(60,100,230)};
    for(int k=0;k<3;++k){const float a=1.5708f+float(k-1)*.9f;const int u=int(std::lround(std::cos(a)*11.f)),v=int(std::lround(std::sin(a)*11.f));
        dset::S(b,u,v-1,g+1,g+2,b.dark());dset::P(b,u,v-1,g+3,stoneC[k],Glow);b.part(u,v,k,45,k);}
    // The vault: a rune-sealed alcove behind the orrery.
    dset::walls(b,-4,-17,4,-12,g+1,g+6,b.second());dset::box(b,-4,-17,4,-12,g+7,g+7,b.dark());
    for(int u=-1;u<=1;++u)for(int h=g+1;h<=g+4;++h)b.door(u,-12,h,mix(b.accent(),b.shine(),6));
    b.chest(0,-15,2,Locked);
    b.read(2,4,45,3);
}
inline void codexVault(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    // A pit-hall sunk three among toppled shelves, books spilled everywhere.
    for(int v=-14;v<=14;++v)for(int u=-14;u<=14;++u){const int m=std::max(std::abs(u),std::abs(v));if(!b.open(u,v) || b.wet(u,v))continue;
        if(m<=10)b.level(u,v,g-3);else if(m<=13)b.level(u,v,g-(13-m));}
    for(int q=0;q<8;++q) {
        const float a=float(q)*.785f+b.frac(q)*.3f;
        const int u=int(std::lround(std::cos(a)*15.f)),v=int(std::lround(std::sin(a)*15.f));
        // a shelf fallen on its back, slanting into the pit
        const bool alongU=std::fabs(std::cos(a))<.7f;
        for(int k=-3;k<=3;++k)for(int d=0;d<3;++d){const int U=alongU?u+k:u-int(std::lround(std::cos(a)*d)),V=alongU?v-int(std::lround(std::sin(a)*d)):v+k;
            dset::P(b,U,V,dset::G(b,U,V)+1,(d==0 || std::abs(k)==3)?wood():book(b,k+q*9,d));}
    }
    dset::scatter(b,40,0.f,10.f,7,[&](int u,int v,int gg,int i){dset::P(b,u,v,gg+1,book(b,i,1));});
    b.guard(0,0,2);
    b.chest(0,-9,2);
}
inline void floatingStacks(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    const int top=std::min(12,dset::tallest(b,0,0,16)-4);
    // Book stacks hang in the air, each a block above the last, spiralling to the oldest at the top.
    int u=0,v=8,h=g+1;
    for(int k=0;k<top;++k) {
        const float a=float(k)*.62f;
        u=int(std::lround(std::sin(a)*8.f));v=int(std::lround(std::cos(a)*8.f));h=g+1+k;
        for(int du=-1;du<=1;++du)for(int dv=-1;dv<=1;++dv) {
            dset::P(b,u+du,v+dv,h,book(b,k*5+du,dv));
            if(k%3==0 && du==0 && dv==0)dset::P(b,u,v,h-1,book(b,k,9));
        }
    }
    // the top stack is a broad shelf-island with a lectern
    for(int du=-2;du<=2;++du)for(int dv=-2;dv<=2;++dv){dset::P(b,u+du,v+dv,h,wood());dset::P(b,u+du,v+dv,h-1,book(b,du,dv));}
    b.chest(u,v,2,0,h+1);
    // lavender motes high in the hall
    for(int q=0;q<10;++q){const int mu=int(b.hash(q)%25u)-12,mv=int(b.hash(q,1)%25u)-12,r=b.roof(mu,mv);if(r>-999)b.put(mu,mv,r-1-int(b.hash(q,2)%3u),rune(b),Glow);}
    b.guard(0,-12,0);
}
inline void inkSea(Build &b)
{
    const int g=dset::clearRegion(b,b.r-6,std::min(b.r*3/5,26));
    for(int v=-14;v<=14;++v)for(int u=-14;u<=14;++u){const float d=std::hypot(float(u),float(v));if(d>14.f || !b.open(u,v))continue;
        if(std::abs(u)<=2 && v>0)continue;           // a causeway of fallen shelves out to the lectern
        if(std::hypot(float(u),float(v+2))<=3.f)continue;
        b.pool(u,v,g,3);}
    for(int v=1;v<=14;++v)for(int u=-2;u<=2;++u)if(b.open(u,v))b.up(u,v,0,std::abs(u)==2?wood():book(b,u,v));
    // desks half drowned
    for(int q=0;q<6;++q){const float a=float(q)*1.047f+.3f;desk(b,int(std::lround(std::cos(a)*9.f)),int(std::lround(std::sin(a)*9.f)),g-1,2,q%2==0,false);}
    lectern(b,0,-2,g);
    b.chest(1,-3,1);
    b.guard(-6,6,0);
}
// ------------------------------------------------------------------------------------------------------ medium
const wchar_t *const forbiddenTexts[]={L"Take the brass key",L"A small brass key, tagged in red ink: Forbidden Section. Do not.",L"Read the chained gate",L"Chained shut. Whoever kept the key kept it close, at a desk in sight of the gate."};
inline void forbidden(Build &b)
{
    const int g=b.middle(6);dset::settle(b,7,g,4);
    // a shelf wall with a chained iron gate at its middle, the forbidden shelves behind
    shelves(b,-6,-2,-2,g,6,true);shelves(b,2,6,-2,g,6,true);
    for(int u=-1;u<=1;++u)for(int h=g+1;h<=g+4;++h)b.door(u,-2,h,(h+u)%2?rgb(70,70,78):rgb(140,130,90));
    dset::P(b,-1,-2,g+5,wood());dset::P(b,0,-2,g+5,wood());dset::P(b,1,-2,g+5,wood());
    shelves(b,-6,6,-6,g,6,true);
    for(int s:{-1,1})shelves(b,-5,-3,s*6,g,6,false);
    b.chest(0,-4,2,KeyLocked);
    // the key at a desk in sight of it
    desk(b,4,4,g,1,true,true);
    b.key(4,3,5,46,0);
    b.read(-2,0,45,2);
}
inline void scriptorium(Build &b)
{
    const int g=b.middle(6);dset::settle(b,7,g,4);
    for(int r=-1;r<=1;++r)for(int s:{-1,1}){desk(b,s*3,r*3,g,1,true,r==0);dset::P(b,s*3,r*3+1,g+1,wood());}
    shelves(b,-6,6,-6,g,5,true);
    b.scenery(3,1,30);
}
inline void mapRoom(Build &b)
{
    const int g=b.middle(6);dset::settle(b,7,g,4);
    dset::box(b,-4,-3,4,2,g+1,g+1,wood());
    for(int v=-3;v<=2;++v)for(int u=-4;u<=4;++u){const unsigned k=b.hash(u,v,3);dset::P(b,u,v,g+2,(k%3)?parchment():b.second());if(k%7==0)dset::P(b,u,v,g+3,b.second());}
    dset::P(b,2,-1,g+3,rune(b),Glow);
    for(int s:{-1,1})lectern(b,s*6,0,g);
    b.scenery(0,4,30);
}
inline void wispCircle(Build &b)
{
    const int g=b.middle(7);dset::settle(b,8,g,4);
    for(int q=0;q<8;++q){const float a=float(q)*.7854f;const int u=int(std::lround(std::cos(a)*6.f)),v=int(std::lround(std::sin(a)*6.f));
        dset::S(b,u,v,g+1,g+2,b.dark());dset::P(b,u,v,g+4,rune(b),Glow);}
    dset::inlay(b,0,0,6.5f,b.accent(),Built,5.5f,3);
    for(int q=0;q<6;++q){const float a=float(q)*1.047f;dset::P(b,int(std::lround(std::cos(a)*3.f)),int(std::lround(std::sin(a)*3.f)),g,mix(b.accent(),b.shine(),8),Glow);}
    b.guard(0,0,0);
    b.chest(0,-3,1);
}
inline void bookStair(Build &b)
{
    const int g=b.middle(5);dset::settle(b,6,g,4);
    const int H=std::min(8,dset::tallest(b,0,-4,11)-2);
    dset::alcove(b,-5,5,-5,-3,g,g+H+5);
    shelves(b,-5,5,-5,g,H+3,true);
    // stacked books climbing the shelf face, a block a step
    for(int k=1;k<=H;++k)for(int dv=0;dv<=1;++dv){const int u=-5+k;for(int h=g+1;h<=g+k;++h)dset::P(b,u,-4+dv,h,book(b,u*3+h,dv));}
    for(int u=-5+H;u<=-5+H+2;++u)for(int dv=0;dv<=1;++dv)dset::P(b,u,-4+dv,g+H,wood());
    b.chest(-5+H+2,-4,1,0,g+H+1);
}
const wchar_t *const drawerTexts[]={L"Pull the sticking drawer"};
inline void drawers(Build &b)
{
    const int g=b.middle(5);dset::settle(b,6,g,4);
    // a cabinet of little drawers, brass knobs; one drawer sticks out a little
    for(int u=-4;u<=4;++u)for(int h=g+1;h<=g+6;++h){if(std::abs(u)<=1 && h<=g+3)continue;dset::P(b,u,-4,h,wood());dset::P(b,u,-3,h,(h+u)%2?wood():brass());}
    for(int u=-1;u<=1;++u)for(int h=g+1;h<=g+3;++h)b.door(u,-3,h,wood());
    for(int u=-1;u<=1;++u){b.dig(u,-5,g,g+4);b.dig(u,-6,g,g+4);}
    for(int u=-1;u<=1;++u)for(int h=g+1;h<=g+3;++h)b.put(u,-4,h,{},Air);
    dset::P(b,3,-2,g+3,brass());
    b.part(3,-2,0,9,0,g+1);
    b.chest(0,-5,2,Locked);
}
inline void burnedWing(Build &b)
{
    const int g=b.middle(6);dset::settle(b,7,g,4);
    dset::inlay(b,0,0,7.f,rgb(70,66,70),Built,-1.f,10);
    for(int s:{-1,1})for(int v=-5;v<=5;++v){const int H=2+int(b.hash(v,s)%4u);for(int k=1;k<=H;++k)dset::P(b,s*5,v,g+k,b.vary(rgb(34,30,34),s,v,g+k,6));}
    for(int q=0;q<8;++q)dset::P(b,-3+int(b.hash(q)%7u),-4+int(b.hash(q,3)%9u),g+1,rgb(40,36,40));
    lectern(b,0,-2,g);
    b.scenery(0,0,30);
}
// ------------------------------------------------------------------------------------------------------- small
inline void readingNook(Build &b)
{
    const int g=b.middle(3);dset::settle(b,3,g,3);
    dset::box(b,-1,-2,1,-2,g+1,g+3,rgb(110,40,50));dset::box(b,-1,-1,1,-1,g+1,g+1,rgb(110,40,50));
    for(int k=1;k<=3;++k)dset::P(b,2,-1,g+k,book(b,k,2));
    dset::P(b,2,-1,g+4,rune(b),Glow);
    b.scenery(0,1,18);
}
inline void strayTome(Build &b)
{
    const int g=b.middle(3);dset::settle(b,3,g,3);
    lectern(b,0,-1,g);dset::P(b,0,-1,g+4,rune(b),Glow);
    b.scenery(0,1,45);
}
const wchar_t *const scholarTexts[]={L"Read the scholar's last note",L"One more chapter, then I will rest. One more chapter, then I will rest."};
inline void inkScholar(Build &b)
{
    const int g=b.middle(3);dset::settle(b,4,g,3);
    desk(b,0,-2,g,2,true,true);
    dset::P(b,0,-1,g+1,rgb(200,194,176));dset::P(b,0,-1,g+2,rgb(200,194,176));dset::P(b,0,-2,g+3,rgb(214,206,190));   // slumped
    for(int u=-2;u<=2;++u)b.up(u,0,0,rgb(30,26,40));
    b.read(1,1,44,0);
}
inline void mothLamp(Build &b)
{
    const int g=b.middle(3);dset::settle(b,3,g,3);
    dset::lamp(b,0,0,g,5,brass(),rune(b));
    for(int q=0;q<6;++q){const float a=float(q)*1.047f;dset::P(b,int(std::lround(std::cos(a)*1.6f)),int(std::lround(std::sin(a)*1.6f)),g+5+int(b.hash(q)%2u),parchment());}
}
inline void fallenShelf(Build &b)
{
    const int g=b.middle(4);dset::settle(b,5,g,3);
    for(int u=-4;u<=4;++u)for(int d=0;d<2;++d)dset::P(b,u,-1+d,g+1+(d==0?1:0),(d==0 || std::abs(u)==4)?wood():book(b,u,d));
    dset::scatter(b,10,1.f,4.f,3,[&](int u,int v,int gg,int i){dset::P(b,u,v,gg+1,book(b,i,4));});
    b.chest(0,2,0);
}
inline void globe(Build &b)
{
    const int g=b.middle(3);dset::settle(b,3,g,3);
    dset::S(b,0,0,g+1,g+2,brass());
    b.blob(0.f,0.f,float(g+4),1.6f,1.6f,1.6f,[&](int U,int V,int H,Rgb &c,unsigned char &t){c=(b.hash(U,V+H,4)%3u)?rgb(50,80,140):rgb(80,120,60);t=Built;return true;});
    dset::curve(b,-2.f,0.f,float(g+3),-2.f,0.f,float(g+6),0.f,0.f,float(g+6),.5f,.5f,[&](float,int,int,int,Rgb &c,unsigned char &t){c=brass();t=Built;return true;});
}
inline void quillShrine(Build &b)
{
    const int g=b.middle(3);dset::settle(b,3,g,3);
    dset::plinth(b,0,-1,g,1,1,2,b.dark());
    dset::P(b,0,-1,g+3,rgb(20,20,30));
    dset::P(b,0,-1,g+4,rgb(230,226,220));dset::P(b,1,-1,g+5,rgb(230,226,220));
    for(int s:{-1,1})dset::P(b,s*2,0,g+1,rune(b),Glow);
}
inline void alcove(Build &b)
{
    const int g=b.middle(3);dset::settle(b,3,g,3);
    for(int u=-1;u<=1;++u)for(int v=-5;v<=-2;++v)b.dig(u,v,g,g+6);
    shelves(b,-2,2,-6,g,5,true);
    b.scenery(0,-1,45);
}
}   // namespace d_library
constexpr Def d_librarySet[]={
    {"library.hall",L"The Great Reading Hall","A silent reading hall of tall shelves, and one reader who never left.",Large,FitRegion,32,14,10,0,&d_library::readingHall,{},nullptr},
    {"library.orrery",L"The Orrery of Runes","A brass orrery turns over three rune stones, its arms each a colour.",Large,FitRegion,32,13,10,0,&d_library::orrery,
     {PuzzleOrder,3,"210",0,L"The stones dim. The plate says innermost first.",L"The three stones blaze together and the vault's rune seal fades."},d_library::orreryTexts},
    {"library.codex",L"The Codex Vault","The shelves came down here, and something built itself out of them.",Large,FitRegion,32,12,8,1,&d_library::codexVault,{},nullptr},
    {"library.stacks",L"The Floating Stacks","Stacks of books float in the air, and the higher ones are older.",Large,FitRegion,32,18,9,0,&d_library::floatingStacks,{},nullptr},
    {"library.inksea",L"The Ink Sea","A reading hall flooded with ink, its desks half drowned.",Large,FitRegion,32,10,9,0,&d_library::inkSea,{},nullptr},
    {"library.forbidden",L"The Forbidden Section","A chained gate in a wall of shelves, and a desk with a key in sight of it.",Medium,FitFloor,7,8,10,0,&d_library::forbidden,
     {PuzzleNone,0,nullptr,0,nullptr,L"The chain falls away from the gate.",5},d_library::forbiddenTexts},
    {"library.scriptorium",L"The Scriptorium","Copy desks stand in rows with a page left half written.",Medium,FitFloor,7,7,10,0,&d_library::scriptorium,{},nullptr},
    {"library.map",L"The Map Room","A carved map of the halls covers a whole table.",Medium,FitFloor,7,6,9,0,&d_library::mapRoom,{},nullptr},
    {"library.wisps",L"The Wisp Circle","Rune lamps float in a ring round a lit circle on the floor.",Medium,FitFloor,8,7,9,0,&d_library::wispCircle,{},nullptr},
    {"library.bookstair",L"The Book Stair","Books are stacked into a stair up a shelf to a high nook.",Medium,FitWall,6,10,9,0,&d_library::bookStair,{},nullptr},
    {"library.drawers",L"The Catalogue Drawers","A cabinet of a thousand small drawers, and one that sticks.",Medium,FitWall,6,8,9,0,&d_library::drawers,
     {PuzzleAll,1,nullptr,0,nullptr,L"Something clicks inside the cabinet and its lower drawers swing out together."},d_library::drawerTexts},
    {"library.burned",L"The Burned Wing","Charred shelves and ash, and one book that survived the fire.",Medium,FitFloor,7,7,9,0,&d_library::burnedWing,{},nullptr},
    {"library.nook",L"The Reading Nook","A red chair, a candle and a stack of books.",Small,FitFloor,3,6,10,0,&d_library::readingNook,{},nullptr},
    {"library.tome",L"The Stray Tome","A book lies open on a lectern, its page still lit.",Small,FitFloor,3,6,9,0,&d_library::strayTome,{},nullptr},
    {"library.scholar",L"The Ink-Stained Scholar","A scholar slumped over his desk and never sat up.",Small,FitFloor,4,6,9,0,&d_library::inkScholar,{},d_library::scholarTexts},
    {"library.moths",L"The Moth Lamp","Paper moths circle a lamp that has burned for longer than anyone remembers.",Small,FitFloor,3,8,8,0,&d_library::mothLamp,{},nullptr},
    {"library.fallen",L"The Fallen Shelf","A shelf toppled and spilled its books across the floor.",Small,FitFloor,5,5,9,0,&d_library::fallenShelf,{},nullptr},
    {"library.globe",L"The Globe Stand","A globe of a world nobody here has seen.",Small,FitFloor,3,8,8,0,&d_library::globe,{},nullptr},
    {"library.quill",L"The Quill Shrine","A quill stands in an inkwell on a plinth, as if it were holy.",Small,FitFloor,3,7,8,0,&d_library::quillShrine,{},nullptr},
    {"library.alcove",L"The Whispering Alcove","An alcove of shelves where the books seem to whisper.",Small,FitWall,3,7,9,0,&d_library::alcove,{},nullptr},
};
