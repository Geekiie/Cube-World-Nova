// 2.2.39 the Abyss (Abyss.h, notes2239/abyss.md): what the deeper layers do to a carved Scar floor, and
// the two things that stand on a rare landing below the Hush (a sealed rest shrine, a lift crew's cache).
// Included in WollayScar.cpp's anonymous namespace before basin. Every choice is a hash of the floor's rock
// seed, so host and clients carve the same floor. Nothing here hangs lower than eight blocks over a floor,
// nothing touches the winding house, the levers or the keeper's bay, and only air is ever filled.
namespace abyss_vaults {
// The winding house and every lever and keeper's stand keep clear air over them.
inline bool kept(int x,int y)
{
    if(scar_gear::chamber(x,y) || std::abs(x)>102 || std::abs(y)>86) return true;
    constexpr int points[][2]={{-76,42},{-65,35},{84,0},{-54,51},{54,48},{78,0},{72,12},{72,-12},{64,6},{64,-6}};
    for(const auto &p:points) if(std::abs(x-p[0])<=9 && std::abs(y-p[1])<=9) return true;
    return false;
}
inline Field &column(Zone &z,int x,int y) { return z.m_fields[(128+y)*256+128+x]; }
// Fills one block of open air (absolute height h) with b.
inline void fill(Zone &z,int x,int y,int h,const Block &b)
{
    Field &f=column(z,x,y);
    const int i=h-f.m_baseZ;
    if(i<0 || i>=f.m_size || f.m_blocks[i].blockType()!=BlockAir) return;
    f.m_blocks[i]=b;
}
inline Block stone(Color c,int grain)
{
    for(int k=0;k<3;++k) c[k]=static_cast<unsigned char>(std::clamp(int(c[k])+grain,0,255));
    return Block(c,BlockBuilding|(1<<BlockFlagInterior));
}
inline Block glow(Color c) { return Block(c,13|(1<<BlockFlagInterior)); }

struct Vault { int layer=0; std::int64_t floor=0; bool on=false; };
inline Vault of(const Zone &z,std::int64_t floor)
{
    Vault v;
    v.on=z.m_scarLandscape;
    v.floor=floor;
    v.layer=v.on?abyss::layerOf(floor):0;
    return v;
}

// The False Sky: stars set in the vault, one roof block in about thirty. Called from basin's column loop.
inline void ceiling(Field &field,int bed,const caverns::Column &c,int x,int y,unsigned seed)
{
    if(kept(x,y)) return;
    const unsigned h=caverns::hash(seed^0x53544152u,x,y);
    if(h%31u) return;
    const int i=bed+c.roof-field.m_baseZ;
    if(i<0 || i>=field.m_size || !field.m_blocks[i].isSolid()) return;
    static const Color stars[]={{226,232,255},{255,236,204},{204,222,255},{255,214,226}};
    field.m_blocks[i]=glow(stars[(h>>8)%4u]);
}

// The Wrong Vaults: towers built from the roof down. Each stands in a cell of fourteen blocks, widest
// against the stone and narrowing to a point, with a lit slit in every fifth course.
inline void spires(Zone &z,const caverns::ScarBasin &area,int bed,const Color *colors,unsigned seed)
{
    for(int gy=-7;gy<=6;++gy) for(int gx=-8;gx<=7;++gx) {
        const unsigned h=caverns::hash(seed^0x57524f4eu,gx,gy);
        if(h%5u>=2u) continue;
        const int ox=gx*14+3+int((h>>4)%8u),oy=gy*14+3+int((h>>8)%8u);
        const auto c=caverns::scarColumn(area,ox,oy);
        if(!c.open || kept(ox,oy) || c.roof-c.ground<18) continue;
        const int length=(std::min)(c.roof-c.ground-9,5+int((h>>12)%10u));
        const int r=1+int((h>>16)&1u);
        for(int dy=-r;dy<=r;++dy) for(int dx=-r;dx<=r;++dx) {
            const int x=ox+dx,y=oy+dy;
            const auto cc=caverns::scarColumn(area,x,y);
            if(!cc.open || kept(x,y)) continue;
            const int edge=(std::max)(std::abs(dx),std::abs(dy));
            const int len=(std::min)(edge==0?length:edge==1?length-3:length-6,cc.roof-cc.ground-8);
            for(int k=0;k<len;++k) {
                const int at=bed+cc.roof-1-k;
                const bool slit=edge==r && k%5==2 && ((dx+dy)&1)==0;
                fill(z,x,y,at,slit?glow(colors[3]):stone(k%4==3?colors[1]:colors[2],int((h>>(k%8))&7u)-3));
            }
        }
    }
}

// The False Sky and below: a stair that starts in the air and climbs into the roof.
inline void stairs(Zone &z,const caverns::ScarBasin &area,int bed,const Color *colors,unsigned seed)
{
    for(int n=0;n<2;++n) for(int probe=0;probe<40;++probe) {
        const unsigned h=caverns::hash(seed^0x53544149u,n,probe);
        const int sx=int(h%150u)-75,sy=int((h>>8)%140u)-70;
        const auto c=caverns::scarColumn(area,sx,sy);
        if(!c.open || kept(sx,sy) || c.roof-c.ground<20) continue;
        const int base=c.ground+6,top=c.roof-2;
        const float turn=float((h>>20)%8u)*.785398f;
        for(int t=0;base+t<top;++t) {
            const float a=turn+float(t)*.785398f;
            const int px=sx+int(std::lround(2.6f*std::cos(a))),py=sy+int(std::lround(2.6f*std::sin(a)));
            const int hh=base+t;
            const auto cc=caverns::scarColumn(area,px,py);
            if(!cc.open || kept(px,py) || hh<=cc.ground+5 || hh>=cc.roof) continue;
            fill(z,px,py,bed+hh,t%6==5?glow(colors[3]):stone(colors[2],12));
        }
        break;
    }
}

// The Unmade: stones that have forgotten to fall, each with a glowing seed on its crown.
inline void drift(Zone &z,const caverns::ScarBasin &area,int bed,const Color *colors,unsigned seed)
{
    for(int n=0;n<3;++n) for(int probe=0;probe<32;++probe) {
        const unsigned h=caverns::hash(seed^0x44524946u,n,probe);
        const int fx=int(h%160u)-80,fy=int((h>>8)%150u)-75;
        const auto c=caverns::scarColumn(area,fx,fy);
        if(!c.open || kept(fx,fy) || c.roof-c.ground<17) continue;
        const int crown=c.ground+(c.roof-c.ground)/2+2;
        const int r=2+int((h>>20)&1u);
        for(int dy=-r;dy<=r;++dy) for(int dx=-r;dx<=r;++dx) {
            const float d=std::sqrt(float(dx*dx+dy*dy));
            if(d>float(r)+.3f) continue;
            const auto cc=caverns::scarColumn(area,fx+dx,fy+dy);
            if(!cc.open || kept(fx+dx,fy+dy)) continue;
            const int below=int((float(r)-d)*1.6f)+1;
            for(int k=0;k<=below;++k) {
                const int hh=crown-k;
                if(hh<=cc.ground+6 || hh>=cc.roof-1) continue;
                fill(z,fx+dx,fy+dy,bed+hh,stone(k==0?colors[1]:colors[0],int((h>>(k+dx+3))&7u)-3));
            }
        }
        const auto top=caverns::scarColumn(area,fx,fy);
        if(crown+1<top.roof-1) fill(z,fx,fy,bed+crown+1,glow(colors[3]));
        break;
    }
}

// A dry, level patch five blocks across with three blocks of air over it: room for a shrine or a cache.
inline bool level(Zone &z,const caverns::ScarBasin &area,int bed,int x,int y)
{
    const auto c=caverns::scarColumn(area,x,y);
    if(!c.open || c.ground<c.water || kept(x,y) || caverns::station(x/2,y/2) || c.roof-c.ground<7) return false;
    for(int dy=-2;dy<=2;++dy) for(int dx=-2;dx<=2;++dx) {
        const auto n=caverns::scarColumn(area,x+dx,y+dy);
        if(!n.open || n.ground<n.water || std::abs(n.ground-c.ground)>1 || kept(x+dx,y+dy)) return false;
        const Field &f=column(z,x+dx,y+dy);
        for(int k=1;k<=3;++k) {
            const int i=bed+n.ground+k-f.m_baseZ;
            if(i<0 || i>=f.m_size || f.m_blocks[i].blockType()!=BlockAir) return false;
        }
    }
    return true;
}
inline bool find(Zone &z,const caverns::ScarBasin &area,int bed,unsigned seed,int salt,int &x,int &y)
{
    for(int pass=0;pass<2;++pass) for(int probe=0;probe<96;++probe) {
        const unsigned h=caverns::hash(seed^unsigned(salt),pass,probe);
        // The first pass keeps to the middle of the floor, away from the arrival and the keeper's bay.
        const int sx=pass?int(h%170u)-85:int(h%100u)-50,sy=pass?int((h>>9)%150u)-75:int((h>>9)%110u)-55;
        if(std::abs(sx+73)<16 && std::abs(sy-42)<16) continue;
        if(level(z,area,bed,sx,sy)) { x=sx; y=sy; return true; }
    }
    return false;
}
// The sealed rest shrine: a ring of pale stone, four lit posts, and a rune stone at its heart. It keeps the
// same quiet colours on every layer, the one thing down here that the deep has not turned.
inline void shrineStones(Zone &z,const caverns::ScarBasin &area,int bed,int x,int y)
{
    const Color pale{186,181,170},post{150,147,141},lamp{158,196,236};
    for(int dy=-2;dy<=2;++dy) for(int dx=-2;dx<=2;++dx) {
        const auto n=caverns::scarColumn(area,x+dx,y+dy);
        Field &f=column(z,x+dx,y+dy);
        const int i=bed+n.ground-f.m_baseZ;
        if(i>=0 && i<f.m_size && (std::abs(dx)==2 || std::abs(dy)==2 || ((dx+dy)&1)))
            f.m_blocks[i]=stone(pale,((dx*3+dy)&3)-1);
        if(std::abs(dx)==2 && std::abs(dy)==2) {
            fill(z,x+dx,y+dy,bed+n.ground+1,stone(post,0));
            fill(z,x+dx,y+dy,bed+n.ground+2,stone(post,6));
            fill(z,x+dx,y+dy,bed+n.ground+3,glow(lamp));
        }
    }
}
}
