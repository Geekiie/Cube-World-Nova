// The landing and its villages use ordinary above-ground columns, native
// water, collision, ambient light, weather and persistence. No resident
// copy of any distant floor is required by the renderer or the server.
namespace realms {
#include "RealmHamlets.inl"
#include "RealmLandmarks.inl"
#include "RealmLife.inl"

std::wstring name(int f) {
    static constexpr const wchar_t *names[]={
        L"Briarwater",L"Bellcap Vale",L"Mossmere",L"Fernlight",L"Chalkstep",L"The High Roots",L"Puffball Fields",L"Lichenfell",L"Firefly Strand",L"Morel Meadow",
        L"Limestone Reach",L"Lamplarva Fen",L"Mudroot",L"Amberstrand",L"Rainspore",L"The Quiet Seam",L"Prismwater",L"Brass Country",L"Stillwater",L"The Root Commons",
        L"Cinder Downs",L"Midnight Vale",L"The Drowned Steps",L"Parasol Wood",L"Goblin March",L"Wingfall",L"Honeycomb Coast",L"Saltwind",L"Sunless River",L"Amberwild",
        L"Rustwater",L"Troll Country",L"Gnobold Hills",L"The Thornweald",L"Geode Garden",L"Rainstone",L"The Long Mire",L"Waspwatch",L"Ochre Valley",L"Echofall",
        L"Shale Steps",L"Glimmerwater",L"The Barrow Downs",L"Moonmilk Heath",L"Furnace Lake",L"Rimewood",L"Bonefields",L"The Sunken Court",L"Clockwork Hills",L"The Tall Caps",
        L"Adderfen",L"Obsidian Rise",L"Ghost Ore",L"Glasswind",L"Stormbight",L"The Red Forge",L"Wispwatch",L"Stonewood",L"Shadow Warren",L"Firemouth",
        L"Mirror Lake",L"Ironroot",L"The Blighted Shore",L"Golem's Hearth",L"Coral Strand",L"Witchlight",L"Lost Pillars",L"Trollhold",L"Hornwall",L"The Ogre March",
        L"Saltglass",L"Silken Vale",L"Night Garden",L"The Great Rift",L"Whitewater",L"The Sunless Sea",L"Quartzspire",L"The Burning Heart",L"The King's Graves",L"Devil's Kiln",
        L"The Great Wheel",L"Titan's Rest",L"Elderwood",L"Runewell",L"Saffron Court",L"Thornblood",L"The Howling Moors",L"Ashen Pages",L"Coalblack Reach",L"Starwheel",
        L"Firstwater",L"Broken Lands",L"Dreaming Wood",L"Ivory Throne",L"Embercrest",L"Glacier Crown",L"Kraken Sound",L"Hollow Night",L"The Fallen Star",L"The Worldroot"};
    static_assert(sizeof(names)/sizeof(*names)==Count);
    return f>=1 && f<=Count?names[f-1]:L"World's Scar";
}
namespace outside {
using Pixel=plasma::Vector<3,unsigned char>;
Pixel blend(const Pixel &a,const Pixel &b,int n,int shade=0) {
    Pixel r;
    for(int k=0;k<3;++k)r[k]=static_cast<unsigned char>(std::clamp((a[k]*(16-n)+b[k]*n)/16+shade,0,255));
    return r;
}
struct Garden {
    Pixel lawn,stone,leaf,light,beach;
    bool ice,hot;
    int form;
    explicit Garden(const Plan &p) {
        const auto &t=deep_floors::themes[p.look];
        ice=p.floor==46 || p.floor==75 || p.floor==96;
        hot=t.base==4 && t.trees==0 && t.glow[0]>t.glow[2];
        Pixel vein(t.vein[0],t.vein[1],t.vein[2]),ground(t.ground[0],t.ground[1],t.ground[2]);
        light={t.glow[0],t.glow[1],t.glow[2]};
        stone=blend({t.wall[0],t.wall[1],t.wall[2]},vein,6,13);
        static const Pixel greens[]={{112,150,118},{171,154,84},{68,159,122},{104,171,66},{149,114,81},{102,117,142}};
        lawn=ice?Pixel(208,222,230):blend(greens[t.base%6],ground,5,5);
        beach=ice?Pixel(163,187,199):blend({209,190,137},vein,5);
        leaf=blend(lawn,light,4,-20);
        form=ice?1:(t.trees?int((p.key>>6)%3):3+int(p.key%3));
        if(p.floor==1 || p.floor==100)form=0;
        if(p.floor==2 || p.floor==10 || p.floor==24 || p.floor==50)form=3;
    }
};
// A grove has a mixture of adults and young trees, with cover changing
// from hill to tide line. Use soil for roots and leave bridge decks clear.
void copse(World &w,Zone &z,const Plan &p,const Garden &g,int cx,int cy,int kind,
           const std::vector<country::Ground> &plot) {
    const int radius=country::plotSize(kind);
    for(int i=0;i<100;++i) {
        const unsigned seed=dice(p.key+i,cx,cy);
        int a=10+i%10*24+int(seed%16),b=10+i/10*24+int((seed>>8)%16);
        int x=cx-128+a,y=cy-128+b;
        if(radius && (std::max)(std::abs(a-128),std::abs(b-128))<=radius+13)continue;
        const auto &land=plot[a+1+(b+1)*258];
        if(land.top<=country::Sea || land.causeway || land.road || land.top>177 ||
           int((seed>>13)%100)>45+land.wet*43)continue;
        bool intrudes=false;
        for(int v=-9;v<=9 && !intrudes;++v)for(int u=-9;u<=9;++u) {
            const auto &tile=plot[(a+u+1)+(b+v+1)*258];
            if(tile.road || tile.causeway || tile.parcel<10){intrudes=true;break;}
        }
        if(intrudes)continue;
        const int h=land.top, m=2+int((seed>>19)%5),shape=(seed%9==0?5:g.form);
        const int size=p.floor==100?m+2:m;
        Pixel bark=blend(g.stone,{104,70,45},12);
        auto put=[&](int u,int v,int k,const Pixel &t,int type) {
            w.setBlock(x+u,y+v,h+k,Block(t,static_cast<unsigned char>(type)),&z);
        };
        // A rock fan, or a small outcrop with a brighter core.
        if(shape>=4) {
            for(int sp=0;sp<3;++sp) {
                const int len=shape==4?(sp?size+2:2*size+5):size-sp/2;
                const int width=shape==4?1:1+size/3;
                for(int t=len;t>0;--t) {
                    int r=t==len?0:width;
                    const int dx=sp==0?0:sp==1?2+t/4:-2-t/4;
                    for(int u=-r;u<=r;++u)for(int v=-r;v<=r;++v)if(std::abs(u)+std::abs(v)<=r+1)
                        put(dx+u,v,t,blend(g.stone,g.light,shape==4?7:1,u*6+v*4),BlockRock);
                }
            }
            continue;
        }
        const int trunk=3+size*2;
        for(int k=trunk;k>=1;--k) {
            put(0,0,k,bark,BlockTree);
            if(size>=5){put(1,0,k,bark,BlockTree);put(0,1,k,bark,BlockTree);put(1,1,k,bark,BlockTree);}
        }
        const int high=shape==1?size*2:shape==3?3:size, low=shape==1?-size:shape==3?0:-size/2;
        for(int k=high;k>=low;--k) {
            int r=shape==1?1+(high-k)/4+((high-k)%4)/2:shape==3?size+1-k:
                size+1-(k*k/(size+1));
            if(shape==2)r=(std::max)(1,r-2);
            for(int u=-r;u<=r;++u)for(int v=-r;v<=r;++v) {
                if(u*u+v*v>r*r+1)continue;
                const unsigned salt=dice(seed,u,v);
                const int tint=int(salt%11)-5+2*k;
                auto c=shape==3?blend(g.leaf,g.light,salt%11==2?14:6,tint):
                    blend(g.leaf,g.ice?Pixel(232,237,239):g.lawn,g.ice && (high-k)%4==0?14:2,tint);
                put(u,v,trunk+k,c,BlockLeaves);
                if(shape==2 && k==low && salt%8==0)
                    for(int n=1;n<=size-1;++n)put(u,v,trunk+k-n,c,BlockLeaves);
            }
        }
    }
}
}
void generate(World &w,Zone &z,int floor) {
    using namespace country;
    using outside::Pixel;
    const int start=(std::max)(80,encounterLevel(w.m_generationSeed,WorldMidpoint,WorldMidpoint,0,false,true)-1);
    const Plan plan(w.m_generationSeed,floor,start);
    const int zx=z.m_position[0],zy=z.m_position[1],cx=zx*256+128,cy=zy*256+128;
    const int kind=plan.parcel(zx,zy);
    z.cell=Region::Cell{};
    z.cell.level=plan.level;
    outside::Garden g(plan);
    // One-cell halo preserves exposed cliff faces exactly on streamed seams.
    std::vector<Ground> plot(258*258);
    for(int b=-1;b<=256;++b)for(int a=-1;a<=256;++a)
        plot[a+1+(b+1)*258]=ground(plan,(zx-plan.origin.x)*256+a-128,(zy-plan.origin.y)*256+b-128);
    for(int b=0;b<256;++b)for(int a=0;a<256;++a) {
        const int n=a+1+(b+1)*258;
        const auto &sample=plot[n];
        const int x=cx+a-128,y=cy+b-128,h=sample.top;
        const unsigned bits=dice(plan.key,x,y);
        int bottom=h-2;
        for(int step:{1,-1,258,-258})bottom=(std::min)(bottom,plot[n+step].top);
        const int top=sample.causeway?Grade:(std::max)(Sea,h);
        auto &f=z.m_fields[a+256*b];
        f.m_baseZ=bottom;f.m_groundZ=h;f.resize(top-bottom+1,0);
        f.humidity=std::clamp(.56f+sample.wet*.36f,.06f,.97f);
        f.temperature=g.ice?.09f:g.hot?.91f:.51f;
        f.firelands=g.hot?.4f:0.f;
        const bool cliff=h-bottom>3;
        const int hue=int(dice(plan.key,x/5,y/5)%9)-4;
        const Pixel surface=cliff?g.stone:h<=Sea+2?g.beach:
            outside::blend(g.lawn,g.leaf,std::clamp(int(3+sample.wet*5),0,10),hue);
        for(int k=bottom;k<h;++k)f.m_blocks[k-bottom]=Block(g.stone,BlockRock);
        f.m_blocks[h-bottom]=Block(surface,cliff?BlockRock:h<=Sea+2?BlockSand:BlockGrass);
        for(int k=h+1;k<=Sea;++k)f.m_blocks[k-bottom]=Block({66,132,170},BlockWater|(1<<BlockFlagUnderwater));
        if(sample.causeway) {
            for(int k=Sea+1;k<Grade;++k)f.m_blocks[k-bottom]=Block({0,0,0},BlockAir);
            f.m_blocks[Grade-bottom]=Block((x+y)%5==0?Pixel(111,81,56):Pixel(153,116,76),BlockBuilding);
            if(x%11==0 && y%11==0)for(int k=h+1;k<Grade;++k)f.m_blocks[k-bottom]=Block(g.stone,BlockBuilding);
        } else if(sample.road) {
            auto c=sample.road==2?Pixel(210,175,109):Pixel(166,148,123);
            f.m_blocks[h-bottom]=Block(outside::blend(c,g.stone,int(bits%4),hue),BlockRoad);
        }
    }
    outside::copse(w,z,plan,g,cx,cy,kind,plot);
    if(kind<3)hamlet(w,z,plan,kind,cx,cy,Grade);
    else if(kind<10)landmark(w,z,plan,kind,cx,cy,Grade);
    if(kind<=3) {
        // A windlass stands to one side of the crossing. Its near curb and
        // opposite curb are free for traveler's arrival and party clearance.
        station(z,{cx,cy},Grade,S(kind==0?Home:kind==3?Gate:Ferry),StaticObjectLever);
        if(kind==0) {
            station(z,{cx-5,cy-5},Grade,S(Guide),StaticObjectStoneTable);
            if(floor>1)station(z,{cx+5,cy-5},Grade,S::Back,StaticObjectStatue);
        }
        for(int d:{-1,1})for(int i=0;i<=6;++i)
            w.setBlock(cx+5*d,cy+5,Grade+i,Block(i==6?g.light:g.stone,i==6?13:BlockBuilding),&z);
    }
    if(kind<3)residents(w,z,plan,kind,cx,cy,Grade);
    else if((std::max)(std::abs(zx-plan.origin.x),std::abs(zy-plan.origin.y))<=10)
        wilds(w,z,plan,kind,cx,cy,Grade);
}
}
