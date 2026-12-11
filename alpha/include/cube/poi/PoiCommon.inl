// Patch 712 (the player: "I hate that ALL of the 'puzzles' are just find and interact with x things ... There needs to be
// way more pre-made points of interest in these dungeons"): places every designed floor may hold beside its own
// biome's set, each with a way of winning that is not walking up to a thing and pressing the key.
//   The Tread Stones    pressure plates on plinths round a caged chest: stand on all five before the first goes dark.
//   The Count Stones    four plates before four pillars: tread them from the fewest lights to the most.
//   The Keepers' Ring   a ring of standing stones, an elite and its pack, a chest that stays shut while they live.
//   The Leaping Stair   rising stone columns to jump or climb, a chest on the tall one.
// Built from the floor's own palette (FloorDesign.h), so each stands in its biome's colours. Included by CavernPoi.inl
// inside caverns::landscape::poi; setFor() adds them after a biome's own defs, so no def index ever moves.
namespace common {
inline Rgb stone(const Build &b){return mix(b.main(),b.dark(),5);}
inline Rgb pale(const Build &b){return mix(b.main(),rgb(236,232,222),6);}
// The ground levelled and paved in a disc: a dark rim, two tones of flag inside.
inline int pave(Build &b,int rad) {
    const int g=b.g0;
    b.flatten(rad,g,5);
    for(int v=-rad;v<=rad;++v)for(int u=-rad;u<=rad;++u) {
        const int d=u*u+v*v;
        if(d>rad*rad || !b.open(u,v) || b.wet(u,v) || b.ground(u,v)!=g)continue;
        const bool rim=d>(rad-1)*(rad-1);
        const bool tile=(((u+64)/2+(v+64)/2)&1)!=0;
        b.up(u,v,0,b.vary(rim?b.dark():tile?stone(b):pale(b),u,v,0,3));
    }
    return g;
}
// A square plinth `half` round (u, v), `rise` blocks over g, banded lighter toward its top.
inline void plinth(Build &b,int u0,int v0,int g,int rise,int half=1) {
    for(int h=1;h<=rise;++h)for(int v=-half;v<=half;++v)for(int u=-half;u<=half;++u)
        b.put(u0+u,v0+v,g+h,b.vary(h==rise?pale(b):h>=rise-1?stone(b):b.dark(),u0+u,v0+v,h,2));
}
// The chest on a low dais in a cage of bars; the bars and the cap are doors (gone for good when the place is won).
inline void cagedChest(Build &b,int g,int tier) {
    plinth(b,0,0,g,1,2);
    for(int v=-2;v<=2;++v)for(int u=-2;u<=2;++u) {
        const bool edge=std::abs(u)==2 || std::abs(v)==2;
        if(edge && ((u+v)&1)==0)for(int h=g+2;h<=g+5;++h)b.door(u,v,h,b.vary(b.dark(),u,v,h,2));
        b.door(u,v,g+6,b.vary(stone(b),u,v,6,2));
    }
    for(int k=0;k<4;++k){const int u=(k&1)?2:-2,v=(k&2)?2:-2;b.glow(u,v,g+7,b.shine());}
    b.chest(0,0,tier,Locked,g+2);
}
// ---- The Tread Stones
const wchar_t *const treadTexts[]={L"Read the tread stone",L"\"Five stones, one breath. Wake them all before the first goes dark.\""};
inline void treadStones(Build &b) {
    const int g=pave(b,7);
    cagedChest(b,g,1);
    static constexpr int rises[5]={1,2,3,2,1};
    for(int k=0;k<5;++k) {
        const float a=1.5708f+float(k)*1.25664f;
        const int u=int(std::lround(std::cos(a)*5.f)),v=int(std::lround(std::sin(a)*5.f));
        plinth(b,u,v,g,rises[k]);
        b.plate(u,v,k,g+rises[k]+1);
    }
    b.read(3,6,45,0,g+1);
}
// ---- The Count Stones
const wchar_t *const countTexts[]={L"Read the count stone",L"\"Count as the stones count: the fewest lights first, the most lights last.\""};
inline void countStones(Build &b) {
    const int g=pave(b,7);
    // The cage stands at the back; the four pillars in a row before it, dealt to the four counts by the site's chance.
    plinth(b,0,-4,g,1,2);
    for(int v=-2;v<=2;++v)for(int u=-2;u<=2;++u) {
        const bool edge=std::abs(u)==2 || std::abs(v)==2;
        if(edge && ((u+v)&1)==0)for(int h=g+2;h<=g+5;++h)b.door(u,v-4,h,b.vary(b.dark(),u,v,h,2));
        b.door(u,v-4,g+6,b.vary(stone(b),u,v,6,2));
    }
    b.chest(0,-4,1,Locked,g+2);
    int place[4]={0,1,2,3};
    for(int k=3;k>0;--k)std::swap(place[k],place[b.hash(k,0x51)%unsigned(k+1)]);
    static constexpr int column[4]={-6,-3,2,5};
    for(int n=0;n<4;++n) {
        const int u0=column[place[n]];
        // the pillar: n+1 lit bands
        for(int h=1;h<=3+2*n;++h) {
            const bool lit=(h%2)==0 && h/2<=n+1;
            for(int v=4;v<=5;++v)for(int u=u0;u<=u0+1;++u) {
                if(lit)b.glow(u,v,g+h,b.shine());else b.put(u,v,g+h,b.vary(stone(b),u,v,h,2));
            }
        }
        b.plate(u0,2,n,g+1);
    }
    b.read(0,6,45,0,g+1);
}
// ---- The Keepers' Ring
inline void keepersRing(Build &b) {
    const int g=pave(b,7);
    for(int k=0;k<8;++k) {
        const float a=.3927f+float(k)*.7854f;
        const int u=int(std::lround(std::cos(a)*6.6f)),v=int(std::lround(std::sin(a)*6.6f));
        if(!b.open(u,v) || b.wet(u,v))continue;
        const int tall=4+int(b.hash(k,0x4b)%4u);
        for(int h=1;h<=tall;++h)b.put(u,v,g+h,b.vary(h>tall-2?pale(b):stone(b),u,v,h,3));
        if(tall>=5)b.put(u,v+(v>0?-1:1),g+1,b.vary(b.dark(),u,v,0,2));
        b.glow(u,v,g+tall+1,b.shine());
    }
    plinth(b,0,0,g,1,2);
    for(int k=0;k<4;++k){const int u=(k&1)?2:-2,v=(k&2)?2:-2;b.put(u,v,g+2,b.vary(b.dark(),u,v,2,2));b.glow(u,v,g+3,b.accent());}
    b.chest(0,0,2,Guarded,g+2);
    b.guard(0,4,1);
    b.guard(-3,-3,0);
}
// ---- The Leaping Stair
inline void leapingStair(Build &b) {
    const int g=pave(b,6);
    static constexpr int rises[4]={2,4,6,8};
    for(int k=0;k<4;++k) {
        const float a=-2.3562f+float(k)*1.1f;
        const int u=int(std::lround(std::cos(a)*5.f)),v=int(std::lround(std::sin(a)*5.f));
        for(int h=1;h<=rises[k];++h)for(int dv=-1;dv<=1;++dv)for(int du=-1;du<=1;++du) {
            if(h<rises[k]-1 && std::abs(du)+std::abs(dv)==2)continue;   // a slimmer shaft under a full cap
            b.put(u+du,v+dv,g+h,b.vary(h==rises[k]?pale(b):stone(b),u+du,v+dv,h,3));
        }
        b.glow(u,v,g+rises[k],b.shine());
    }
    for(int h=1;h<=10;++h)for(int dv=-2;dv<=2;++dv)for(int du=-2;du<=2;++du) {
        const int reach=std::abs(du)+std::abs(dv);
        if(h<9 && reach>2)continue;
        if(h>=9 && reach>3)continue;
        b.put(du,dv,g+h,b.vary(h>=9?pale(b):stone(b),du,dv,h,3));
    }
    for(int k=0;k<4;++k){const int u=(k&1)?2:-2,v=(k&2)?1:-1;b.glow(u,v,g+11,b.accent());}
    b.chest(0,0,1,Climb,g+11);
}
// ---- Patch 754 (the player: "add damaged walls in the dungeons that you can attack to break them open and find secrets"):
// hidden pockets behind a cracked wall (Size Secret: at most one a floor, on few floors; CavernPoi.inl deals them
// after everything else). Each is a room dug in the rock beside a region's floor (FitNook: the site's middle is the
// room's, +v the way out). Nothing outside says what is within: only the cracked wall shows (CrackedWalls.h).
//   The Walled Vault     a small paved room, two lamps and the floor's great chest.
//   The Hidden Geode     a round hollow grown with crystal, gem ore in its floor and walls (OreBlocks.h: real ore).
//   The Starlit Hollow   a dome of small lights over a still pool. Nothing to take.
// The mouth: three wide from the room's front (v = front) out along +v to the region's floor, dug from the floor
// inward so every roof sits under its open neighbours'; its outer two rows hold the cracked wall. false: the
// floor is not straight ahead at the room's level, or the rock between is not sound (the site is turned down).
inline bool pocketMouth(Build &b,int front,int g) {
    int out=-1;
    for(int v=front+2;v<=b.r+6 && out<0;++v) {
        bool floor=true;
        for(int u=-1;u<=1;++u)if(!b.open(u,v) || b.wet(u,v) || std::abs(b.ground(u,v)-g)>1 || b.roof(u,v)-g<6)floor=false;
        if(floor)out=v;
    }
    if(out<0){b.reject();return false;}
    for(int v=front;v<out;++v)for(int u=-2;u<=2;++u) {
        const Cell *c=b.cell(u,v);
        if(!c || (c->flags&(Open|Kept|Pad|Lair|Tunnel)) || c->more || b.G.art[std::size_t(b.index(u,v))]){b.reject();return false;}
    }
    for(int v=out-1;v>=front;--v)for(int u=-1;u<=1;++u){b.dig(u,v,g,g+5);if(v>=out-2)b.seam(u,v);}
    return true;
}
// The room: top(u, v) is the roof wanted over a cell above g (0: the cell stays rock). Dug outward from the mouth.
template<class Top> void pocketRoom(Build &b,int reach,int front,int g,Top top) {
    std::vector<std::array<int,4>> cells;
    for(int v=-reach;v<=reach;++v)for(int u=-reach;u<=reach;++u){const int t=top(u,v);if(t>0)cells.push_back({u*u+(v-front)*(v-front),u,v,t});}
    std::sort(cells.begin(),cells.end());
    for(const auto &c:cells)b.dig(c[1],c[2],g,g+c[3]);
}
inline void walledVault(Build &b) {
    const int g=b.g0;
    if(!pocketMouth(b,4,g))return;
    pocketRoom(b,3,4,g,[](int u,int v){return std::abs(u)==3 && std::abs(v)==3?0:6;});
    for(int v=-3;v<=3;++v)for(int u=-3;u<=3;++u) {
        if(!b.open(u,v))continue;
        const bool rim=std::max(std::abs(u),std::abs(v))==3;
        const bool tile=(((u+64)/2+(v+64)/2)&1)!=0;
        b.up(u,v,0,b.vary(rim?b.dark():tile?stone(b):pale(b),u,v,0,3));
    }
    plinth(b,0,-1,g,1,1);
    b.chest(0,-1,2,0,g+2);
    for(int u:{-2,2}) {
        b.put(u,-2,g+1,b.vary(b.dark(),u,-2,1,2));b.put(u,-2,g+2,b.vary(stone(b),u,-2,2,2));
        b.glow(u,-2,g+3,b.shine());
    }
    // what the masons left: a few squared blocks by the way in
    b.put(-2,2,g+1,b.vary(stone(b),-2,2,1,3));b.put(-3,2,g+1,b.vary(pale(b),-3,2,1,3));b.put(-3,2,g+2,b.vary(stone(b),-3,2,2,3));
    b.put(2,1,g+1,b.vary(pale(b),2,1,1,3));
}
inline void hiddenGeode(Build &b) {
    const int g=b.g0;
    if(!pocketMouth(b,5,g))return;
    pocketRoom(b,5,5,g,[](int u,int v){const int dd=u*u+v*v;return dd>17?0:dd>10?5:dd>4?6:7;});
    // The gem by the floor's depth, as a rich lode's (DeepVeins.h deposit). The colours are OreBlocks.h's palette to
    // the digit and the type is its OreType less the interior flag the painter adds: these are real ore blocks.
    static constexpr unsigned char gems[4][3][3]={
        {{41,171,87},{63,201,111},{151,253,191}},{{45,85,201},{65,111,231},{151,191,253}},
        {{191,31,49},{221,53,71},{253,151,161}},{{171,227,241},{201,241,251},{249,253,253}}};
    static constexpr int table[4][4]={{64,100,100,100},{36,72,98,100},{14,46,86,100},{0,24,68,100}};
    const int tier=b.floor<=0?0:b.floor<=2?1:b.floor<=4?2:3,roll=int(b.hash(0x6e,0x3)%100u)+22;
    const int gem=roll<table[tier][0]?0:roll<table[tier][1]?1:roll<table[tier][2]?2:3;
    constexpr unsigned char Ore=Rock|0x20;
    auto ore=[&](int u,int v,int h,int salt){
        const unsigned k=b.hash(u*3+h,v*5-h,salt);
        const auto &c=gems[gem][k%7u==0u?2:int(k%2u)];
        b.put(u,v,h,rgb(c[0],c[1],c[2]),Ore);
    };
    const Rgb spar=mix(b.shine(),rgb(250,250,246),7);
    // crystal round the wall's foot, taller at the back, none in the doorway
    for(int k=0;k<11;++k) {
        const float a=float(k)*.5712f+b.frac(k,0x91)*.3f;
        const float rad=3.1f+b.frac(k,0x92)*.7f;
        const int u=int(std::lround(std::cos(a)*rad)),v=int(std::lround(std::sin(a)*rad));
        if(!b.open(u,v) || (v>=2 && std::abs(u)<=2))continue;
        const int tall=1+int(b.hash(k,0x93)%3u)+(v<0?1:0);
        for(int h=1;h<=tall;++h)b.glow(u,v,g+h,h==tall?spar:b.vary(b.shine(),u,v,h,5));
    }
    // the heart: a cluster in the middle
    for(int h=1;h<=3;++h)b.glow(0,-1,g+h,h==3?spar:b.vary(b.shine(),0,-1,h,4));
    b.glow(1,-1,g+1,b.vary(b.shine(),1,-1,1,4));b.glow(0,-2,g+1,b.shine());b.glow(0,-2,g+2,spar);b.glow(-1,0,g+1,b.vary(b.shine(),-1,0,1,4));
    // gem ore in the floor
    for(int k=0;k<5;++k) {
        const float a=b.frac(k,0xa1)*6.2832f,rad=1.4f+b.frac(k,0xa2)*2.2f;
        const int u=int(std::lround(std::cos(a)*rad)),v=int(std::lround(std::sin(a)*rad));
        if(!b.open(u,v) || (v>=2 && std::abs(u)<=1))continue;
        ore(u,v,g,0xa3);
    }
    // and in the wall, low enough to reach
    int set=0;
    for(int k=0;k<40 && set<6;++k) {
        const int u=int(b.hash(k,0xb1)%11u)-5,v=int(b.hash(k,0xb2)%11u)-5,dd=u*u+v*v;
        if(dd<=17 || dd>29 || b.open(u,v) || (v>=3 && std::abs(u)<=2))continue;
        bool beside=false;
        for(int d=0;d<4;++d)if(b.open(u+(d==0)-(d==1),v+(d==2)-(d==3)))beside=true;
        if(!beside)continue;
        const int h=g+1+int(b.hash(k,0xb3)%3u);
        ore(u,v,h,0xb4);
        if(b.hash(k,0xb5)%2u)ore(u,v,h+1,0xb4);
        ++set;
    }
}
inline void starlitHollow(Build &b) {
    const int g=b.g0;
    if(!pocketMouth(b,6,g))return;
    pocketRoom(b,6,6,g,[](int u,int v){const int dd=u*u+v*v;return dd>26?0:dd>17?6:dd>9?8:9;});
    const Rgb star=mix(b.shine(),rgb(250,250,246),9);
    // the pool, lit from its bed
    for(int v=-2;v<=2;++v)for(int u=-2;u<=2;++u)if(u*u+v*v<=5 && b.open(u,v))b.pool(u,v,g,2);
    b.glow(0,0,g-2,b.shine());b.glow(-1,1,g-2,b.vary(b.shine(),-1,1,0,5));
    // the lights: in the roof over every part of the room, thicker over the water, a few low on the walls
    for(int v=-5;v<=5;++v)for(int u=-5;u<=5;++u) {
        const int dd=u*u+v*v;
        if(b.open(u,v)) {
            const unsigned k=b.hash(u,v,0xc1)%100u;
            if(k<(dd<=9?24u:15u))b.glow(u,v,b.roof(u,v),k%4u==0u?star:b.vary(b.shine(),u,v,9,5));
        } else if(dd<=40 && b.hash(u,v,0xc2)%100u<9u) {
            bool beside=false;
            for(int d=0;d<4;++d)if(b.open(u+(d==0)-(d==1),v+(d==2)-(d==3)))beside=true;
            if(beside)b.glow(u,v,g+3+int(b.hash(u,v,0xc3)%4u),b.vary(b.shine(),u,v,3,5));
        }
    }
}
constexpr Def commonSet[]={
    {"common.tread",L"The Tread Stones","Old builders trusted quick feet more than keys.",
     Medium,FitFloor,8,9,12,0,&common::treadStones,
     {PuzzleTimed,5,nullptr,14,L"The stone wakes under your feet. The others wait.",L"The fifth stone wakes, and the cage sinks into the floor."},common::treadTexts},
    {"common.count",L"The Count Stones","Somebody wanted their treasure found only by those who can count.",
     Medium,FitFloor,8,13,12,0,&common::countStones,
     {PuzzleOrder,4,"0123",0,L"The stone wakes under your feet. One counted.",L"The last stone rings, and the cage sinks into the floor."},common::countTexts},
    {"common.keepers",L"The Keepers' Ring","Whatever lies in the ring, its keepers mean to keep it.",
     Medium,FitFloor,8,10,12,0,&common::keepersRing,{},nullptr},
    {"common.leap",L"The Leaping Stair","A stair for those who do not need one.",
     Medium,FitFloor,7,14,12,0,&common::leapingStair,{},nullptr},
    // Patch 754: the hidden pockets (appended: no earlier def's index moves).
    {"common.walled_vault",L"The Walled Vault","Somebody walled this room up and meant to come back for what is in it.",
     Secret,FitNook,5,7,8,0,&common::walledVault,{},nullptr},
    {"common.hidden_geode",L"The Hidden Geode","A hollow in the rock grown full of crystal, with no way in but the one you make.",
     Secret,FitNook,6,8,9,0,&common::hiddenGeode,{},nullptr},
    {"common.starlit_hollow",L"The Starlit Hollow","A roof of small lights over still water, shut in the rock where no one would look.",
     Secret,FitNook,7,10,6,0,&common::starlitHollow,{},nullptr},
};
}
inline Set setCommon(){return {common::commonSet,int(sizeof(common::commonSet)/sizeof(common::commonSet[0]))};}
