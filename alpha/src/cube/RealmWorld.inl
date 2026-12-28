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
    Pixel lawn,stone,leaf,light,beach,water;
    bool ice,hot;
    country::Cover cover;
    int density,form;
    explicit Garden(const Plan &p) {
        using namespace country;
        const auto &t=deep_floors::themes[p.look];
        cover=profile(p.floor).cover;
        struct Biome {unsigned meadow,rock,bough,lagoon;int density,form;};
        // turf, fresh stone, sunlit leaf, water, copse coverage, growth form
        static constexpr Biome tones[]={
            {0x81b851,0x958877,0x569642,0x428fa0,26,0}, // spring uplands
            {0xc3ad59,0xbb7952,0x8f9846,0x54908d,22,6}, // dry veld
            {0x688f56,0x76867b,0x397c5b,0x487980,88,2}, // river forest
            {0x8eb65a,0xc2ac86,0x529952,0x36b1b6,46,7}, // coral shelves
            {0x71a069,0x7b8289,0x386d5b,0x437fa0,66,1}, // alpine
            {0xc69c4a,0xa48571,0xce5b32,0x568b8d,72,0}, // copper fall
            {0x91bf67,0x988c88,0xeb8fab,0x54a8ab,61,9}, // fruit-blossom
            {0xd8e2e5,0x788597,0x497583,0x629ab8,53,1}, // winter
            {0x83794d,0x625b5a,0xa45936,0x555f74,47,5}, // cinder
            {0x82a956,0x857e73,0x699148,0x559486,68,2}, // wetland
            {0x7c9980,0x716f85,0x76bfc8,0x437da4,54,4}, // quartz
            {0x768959,0x816d81,0xac729d,0x537f97,71,3}, // mushrooms
            {0x8f996b,0x968b96,0xa979ab,0x6497ad,36,0}, // heath
            {0xa18d58,0x846853,0x718049,0x73866e,38,6}, // scrub
            {0x536f55,0x62606c,0x375b55,0x3c5268,79,1}, // evergreen
            {0x66a754,0x82816d,0x337549,0x378d8a,84,8}  // old growth
        };
        const auto &tint=tones[cover];
        auto color=[](unsigned v){return Pixel((v>>16)&255,(v>>8)&255,v&255);};
        ice=cover==Snow;hot=cover==Coal;
        light={t.glow[0],t.glow[1],t.glow[2]};
        lawn=blend(color(tint.meadow),{t.ground[0],t.ground[1],t.ground[2]},ice?1:2);
        stone=blend(color(tint.rock),{t.wall[0],t.wall[1],t.wall[2]},3);
        leaf=blend(color(tint.bough),light,1);
        water=blend(color(tint.lagoon),light,1);
        beach=ice?Pixel(185,202,213):cover==Palm?Pixel(240,223,175):blend({213,186,139},stone,4);
        density=tint.density;form=tint.form;
        if(p.floor==3 || p.floor==9 || p.floor==35)density=94;
    }
};

// A patch of bluebells, rushes or low heath appears in small groups along
// the contour. Position and plant family are independent of the view radius.
void meadow(Zone &z,const Plan &p,const Garden &g,int cx,int cy,
            const std::vector<country::Ground> &plot) {
    using namespace country;
    const int groups=g.cover==Blossom || p.floor==1?62:31;
    for(int i=0;i<groups;++i) {
        const unsigned s=dice(p.key+0xac1u+i,cx,cy);
        const int x=8+int(s%240),y=8+int((s>>9)%240);
        for(int k=0;k<4;++k) {
            const int a=x+int((s>>(3*k))&7u)-3,b=y+int((s>>(15+3*k))&7u)-3;
            const auto &t=plot[(b+1)*258+a+1];
            if(t.parcel<10 || t.road || t.causeway || t.top<=t.water || t.top>179)continue;
            const bool rush=t.top<=t.water+2;
            const int flower=rush?PlantReed:g.ice?PlantFrostedSeedheads:g.hot?PlantLavaFlower:
                p.floor==1?PlantCornflower:g.cover==Blossom?PlantTulipsColorful:
                g.cover==Straw || g.cover==Thorn?PlantGrass2:g.cover==Reed?PlantFloweringSedge:
                i%3==0?PlantMeadowBell:i%3==1?PlantFlowers2:PlantGrass;
            Zone::Plant q;
            q.type=flower;q.scale=rush?.105f:.065f+float(s%4)*.008f;q.rotation=float((s+73u*k)%360u);
            q.flags=(1u<<PlantFlagNeedsSupport)|(1u<<PlantFlagSway);q.daylight=255;
            q.position={Fixed(cx+a-128)+.5f,Fixed(cy+b-128)+.5f,Fixed(t.top+1)};
            z.m_plants.push_back(q);
        }
    }
}

void copse(World &w,Zone &z,const Plan &p,const Garden &g,int cx,int cy,int kind,
           const std::vector<country::Ground> &plot) {
    // The winding bands overhang the plaza. Leave enough space for the
    // full sweep so a tall canopy cannot poke through a lower ribbon.
    const int radius=kind==3?architecture::CrownRadius:country::plotSize(kind);
    for(int i=0;i<121;++i) {
        const unsigned seed=dice(p.key+i,cx,cy);
        const int a=12+i%11*22+int(seed%12),b=12+i/11*22+int((seed>>8)%12);
        const int x=cx-128+a,y=cy-128+b;
        if(radius && (std::max)(std::abs(a-128),std::abs(b-128))<=radius+11)continue;
        const auto &land=plot[a+1+(b+1)*258];
        if(land.top<=land.water || land.causeway || land.road || land.top>220 ||
           int((seed>>13)%100)>g.density+land.wet*28)continue;
        const int h=land.top,m=2+int((seed>>19)%5);
        const bool ruin=(p.floor==5 || (p.floor>=65 && p.floor<=67)) && ((seed>>12)&3u)==0;
        const int shape=ruin?10:seed%11==0?5:g.form;
        bool intrudes=false;
        for(int v=-10;v<=10 && !intrudes;++v)for(int u=-10;u<=10;++u) {
            const auto &tile=plot[(a+u+1)+(b+v+1)*258];
            if(tile.road || tile.causeway || tile.parcel<10 ||
               (ruin && std::abs(u)<=7 && std::abs(v)<=5 && (tile.top<=tile.water || std::abs(h-tile.top)>4)) ||
               (std::abs(u)<=2 && std::abs(v)<=2 && std::abs(h-tile.top)>3)){
                intrudes=true;break;
            }
        }
        if(intrudes)continue;
        const Pixel bark=blend(g.stone,{99,68,44},12);
        auto put=[&](int u,int v,int k,const Pixel &t,int type) {
            if(std::abs(u)>10 || std::abs(v)>10)return;
            const auto &floor=plot[(a+u+1)+(b+v+1)*258];
            if(h+k<=floor.top || h+k<=floor.water)return;
            w.setBlock(x+u,y+v,h+k,Block(t,static_cast<unsigned char>(type)),&z);
        };
        if(ruin) {
            // Weathering leaves one surviving arcade, a lower pair of piers
            // and a scatter of coping stones. Mirror the long face at random.
            const Pixel pale=blend(g.stone,{214,203,180},p.floor==5?10:4);
            const int high=9+m,front=seed&1u?1:-1;
            for(int side:{-1,1})for(int end:{-1,1}) {
                const int tall=side==front?high:3+int(dice(seed,end,side)%6);
                for(int k=-4;k<=tall;++k) {
                    const int rad=k<=2 || k==tall?2:1;
                    const auto c=k==tall && side!=front?g.lawn:k%4==0?g.stone:pale;
                    for(int u=-rad;u<=rad;++u)for(int v=-rad;v<=rad;++v)
                        if(std::abs(u)+std::abs(v)<=rad+1)
                            put(end*5+u,side*3+v,k,c,BlockBuilding);
                }
                if(side==front)for(int n=0;n<=2;++n)for(int v=-1;v<=1;++v)
                    put((4-n)*end,side*3+v,high-2+n,pale,BlockBuilding);
            }
            for(int u=-7;u<=7;++u)for(int v=-1;v<=1;++v) {
                put(u,front*3+v,high+1,pale,BlockBuilding);
                if(u+v>-3)put(u,front*3+v,high+2,g.lawn,BlockGrass);
            }
            continue;
        }
        // Shouldered outcrops are anchored into the downhill face. Quartz
        // grows in several tapered fans, foundry stone in fractured steps.
        if(shape==4 || shape==5) {
            for(int sp=0;sp<3;++sp) {
                const int len=shape==4?(sp?m+3:3*m+6):m-sp/2;
                const int width=shape==4?1:1+m/3;
                for(int t=len;t>=-3;--t) {
                    const int r=t==len?0:width;
                    const int dx=sp==0?0:(sp==1?1:-1)*(2+(shape==4?t/4:0));
                    for(int u=-r;u<=r;++u)for(int v=-r;v<=r;++v)if(std::abs(u)+std::abs(v)<=r+1)
                        put(dx+u,v,t,blend(g.stone,g.light,shape==4?7:1,u*6+v*4),BlockRock);
                }
            }
            continue;
        }
        const bool ancient=shape==8,flower=shape==9;
        const int size=(std::min)(9,m+int(ancient || flower || shape==3)+int(p.floor==100 || p.floor==47 || p.floor==50)*2);
        const int trunk=ancient?15+size*(p.floor==100?5:3):shape==7?10+m:5+size*2;
        const int lean=shape==6 || shape==7 || p.floor==35?((seed&1)?1:-1):0;
        const int crown=lean*2;
        for(int k=trunk;k>=-2;--k) {
            const int step=lean*std::clamp((k*3)/trunk,0,2);
            const int thickness=ancient && k<trunk-2?(k<=3?3:2):size>=5 && !lean?1:0;
            for(int u=-thickness;u<=thickness;++u)for(int v=-thickness;v<=thickness;++v) {
                if(u*u+v*v>thickness*thickness)continue;
                if(thickness==1 && (u<0 || v<0))continue;
                put(step+u,v,k,blend(bark,g.stone,0,u*4-v*3),BlockTree);
            }
            if(lean && k>1 && step!=lean*std::clamp(((k-1)*3)/trunk,0,2))
                put(step-lean,0,k,bark,BlockTree);
        }
        if(ancient)for(int dir:{-1,1})for(int n=2;n<=8;++n) {
            const int bend=int((seed>>n)&1u);
            for(int z0=7-n/2;z0>=-3;--z0) {
                put(n*dir,bend,z0,bark,BlockTree);
                put(-bend,n*dir,z0,bark,BlockTree);
            }
        }
        if(shape==7) {
            // Bent palm with eight separate drooping fronds.
            for(int u=-1;u<=1;++u)for(int v=-1;v<=1;++v)if(u || v)
                for(int j=0;j<6;++j) {
                    const int t=trunk+2-(j-2)*(j-2)/2;
                    put(crown+u*j,v*j,t,g.leaf,BlockLeaves);
                    put(crown+u*j+v,v*j-u,t,g.leaf,BlockLeaves);
                    put(crown+u*j,v*j,t-1,g.leaf,BlockLeaves);
                }
            continue;
        }
        if(ancient || flower || shape==6)for(int d:{-1,1})for(int n=0;n<=4;++n) {
            const int k=trunk-5+n;
            put(crown+d*n,0,k,bark,BlockTree);
            put(crown+d*n,0,k+1,bark,BlockTree);
            put(crown,n*d,k,bark,BlockTree);
            put(crown,n*d,k+1,bark,BlockTree);
        }
        const int high=shape==1?size*2:shape==3 || shape==6?3:size;
        const int low=shape==1?-size:shape==3 || shape==6?0:-size/2;
        for(int k=high;k>=low;--k) {
            int r=shape==1?1+(high-k)/4+((high-k)%4)/2:shape==3?size+1-k:
                shape==6?size+1-k:size+1-(k*k/(size+1));
            if(shape==2)r=(std::max)(1,r-1);
            for(int u=-r;u<=r;++u)for(int v=-r;v<=r;++v) {
                const unsigned salt=dice(seed,u,v);
                if(u*u+v*v>r*r+int(salt%4))continue;
                int tint=int(salt%11)-5+2*k;
                Pixel c=shape==3?blend(g.leaf,g.light,(k==0 || salt%11==2)?11:4,tint):
                    blend(g.leaf,g.ice?Pixel(228,238,240):g.lawn,g.ice && (high-k)%4==0?14:2,tint);
                if(flower && salt%4==0)c=blend(g.leaf,{253,224,204},11,tint);
                if(p.floor==10 && salt%3==0)c=blend(g.leaf,{228,148,54},8,tint);
                if(p.floor==100 && salt%29==0)c=blend(g.leaf,{226,244,143},10);
                put(crown+u,v,trunk+k,c,BlockLeaves);
                if((shape==2 || ancient) && k==low && salt%9==0)
                    for(int n=1;n<=size-1;++n)put(crown+u,v,trunk+k-n,c,BlockLeaves);
            }
        }
    }
    meadow(z,p,g,cx,cy,plot);
}

// Every landing has the same world-aligned limestone tower. Evaluate the
// canonical solid once, retaining only runs of contiguous equal masonry.
// These runs are a construction plan. Collision, light, changes and meshes
// all read the ordinary Field blocks stamped into the individual gate zone.
struct GateTower {
    struct Run {
        unsigned short column,low,high;
        Block stone;
    };
    std::vector<Run> runs;
    std::vector<unsigned short> top=std::vector<unsigned short>(256*256);
    GateTower() {
        constexpr int radius=architecture::CrownRadius;
        static_assert(radius<128 && architecture::CrownTop<65536);
        using M=architecture::Material;
        for(int y=-radius;y<=radius;++y)for(int x=-radius;x<=radius;++x) {
            const int edge=(std::max)(std::abs(x),std::abs(y));
            const unsigned short column=static_cast<unsigned short>(128+x+(128+y)*256);
            // The Crown's inner plinth is replaced by the arched bell
            // chamber. Its four outer roots still run all the way to grade.
            const int foot=edge<=17?37:1;
            M prior=M::Air;
            for(int h=architecture::spindle::ceiling(edge);h>=foot;--h) {
                const M m=architecture::crownVoxel(x,y,h);
                if(m==prior) {
                    if(m!=M::Air)--runs.back().low;
                    continue;
                }
                prior=m;
                if(m==M::Air)continue;
                const unsigned rgb=architecture::rgb(m);
                const Pixel color((rgb>>16)&255,(rgb>>8)&255,rgb&255);
                const auto course=static_cast<unsigned short>(h);
                if(!top[column])top[column]=course;
                runs.push_back({column,course,course,Block(color,m==M::Glow?13:BlockBuilding)});
            }
        }
    }
    void build(Zone &z) const {
        for(const auto &r:runs) {
            auto &f=z.m_fields[r.column];
            Block *base=f.m_blocks+(country::Grade-f.m_baseZ);
            std::fill(base+r.low,base+r.high+1,r.stone);
        }
    }
};
const GateTower &gateTower() {
    static const GateTower tower;
    return tower;
}
}
void generate(World &w,Zone &z,int floor) {
    using namespace country;
    using outside::Pixel;
    const int start=(std::max)(21,encounterLevel(w.m_generationSeed,WorldMidpoint,WorldMidpoint,0,false,true)-1);
    const Plan plan(w.m_generationSeed,floor,start);
    const int zx=z.m_position[0],zy=z.m_position[1],cx=zx*256+128,cy=zy*256+128;
    const int kind=plan.parcel(zx,zy);
    z.cell=Region::Cell{};
    z.cell.level=plan.level;
    outside::Garden g(plan);
    const auto *tower=kind==3?&outside::gateTower():nullptr;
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
        const int relief=h-bottom;
        int top=sample.causeway?Grade:(std::max)(sample.water,h);
        // Allocate terrain and tower together, including below a steep
        // hillside at the outer lip. Keep the original groundZ for guards,
        // the arrival point and the upper limit of the natural terrain.
        if(tower && tower->top[a+256*b]) {
            top=(std::max)(top,Grade+tower->top[a+256*b]);
            bottom=(std::min)(bottom,Grade);
        }
        auto &f=z.m_fields[a+256*b];
        f.m_baseZ=bottom;f.m_groundZ=h;f.resize(top-bottom+1,0);
        const bool snow=g.ice || (h>161 && !g.hot);
        f.humidity=std::clamp(.55f+sample.wet*.35f+(h<=sample.water+2?.22f:0.f),.06f,.97f);
        f.temperature=snow?.17f:g.hot?.91f:g.cover==Straw?.74f:g.cover==Cedar?.39f:.54f;
        f.firelands=g.hot?.4f:0.f;
        const bool cliff=relief>3;
        const int hue=int(dice(plan.key,x/5,y/5)%9)-4;
        const bool sand=h<=sample.water+2 || g.cover==Straw && h<69;
        Pixel surface=outside::blend(g.lawn,g.leaf,std::clamp(int(4+sample.wet*7),0,11),hue);
        if(cliff)surface=outside::blend(g.stone,g.beach,3,hue);
        else if(snow)surface=outside::blend({224,232,235},g.stone,1,hue);
        else if(sand)surface=outside::blend(g.beach,g.stone,2,hue);
        // Exposed layers continue over neighbouring columns, with darker
        // undercuts and a light cap beneath the turf.
        for(int k=bottom;k<h;++k) {
            const int band=(k+x/31+y/43)%11;
            const int light=band==0?-15:band<=2?-6:band==6?8:k==h-1?5:0;
            f.m_blocks[k-bottom]=Block(outside::blend(g.stone,g.beach,band==6?4:1,light),BlockRock);
        }
        f.m_blocks[h-bottom]=Block(surface,cliff?BlockRock:snow?BlockSnow:sand?BlockSand:BlockGrass);
        for(int k=h+1;k<=sample.water;++k) {
            const auto water=outside::blend(g.water,g.light,k==sample.water && k<=h+2?3:0,k==sample.water?4:-6);
            f.m_blocks[k-bottom]=Block(water,BlockWater|(1<<BlockFlagUnderwater));
        }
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
    if(tower)tower->build(z);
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
        if(kind<3) {
            station(z,{cx-5,cy+5},Grade,S(Stone),StaticObjectStatue);
            z.m_objects.back().size={2.25f,2.25f,5.f};
            // Pale inset paving gives the stone a clear apron. No raised
            // block is placed beside it or on the landing's return path.
            for(int x=-2;x<=2;++x)for(int y=-2;y<=2;++y) {
                const int r=std::abs(x)+std::abs(y);
                if(r>3)continue;
                w.setBlock(cx-5+x,cy+5+y,Grade,Block(outside::blend(g.stone,g.light,r==3?8:3),BlockRoad),&z);
            }
        }
        for(int d:{-1,1})for(int i=0;i<=6;++i) {
            const int x=kind==3?5*d:8*d,y=kind==3?5:8;
            w.setBlock(cx+x,cy+y,Grade+i,Block(i==6?g.light:g.stone,i==6?13:BlockBuilding),&z);
        }
    }
    if(kind<3)residents(w,z,plan,kind,cx,cy,Grade);
    else if((std::max)(std::abs(zx-plan.origin.x),std::abs(zy-plan.origin.y))<=10)
        wilds(w,z,plan,kind,cx,cy,Grade);
}
}
