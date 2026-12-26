// Wild countries. Draw only into open air in the current plot, after
// actors and structures have reserved their positions, before saved edits.
// The same country samples and scatter weights drive the terrain and trees.
namespace frontier_flora {
using Form = wollay::WildForm;
using Tone = plasma::Vector<3,unsigned char>;
constexpr int Gap=-100000;

// The tallest leaf or roof counts as occupied. Never root on a road,
// in a watercourse, on a cave mouth or on top of an older tree.
inline int surface(World &w,Zone &z,int x,int y) {
    const Field *f=w.getField(x,y,&z);
    if(!f || f->firelands>.4f)return Gap;
    int i=f->m_size-1;
    while(i>=0 && f->m_blocks[i].blockType()==BlockAir) {
        if(f->m_blocks[i].isInterior())return Gap;
        --i;
    }
    if(i<0 || i+f->m_baseZ<4)return Gap;
    for(int j=i;j>=0 && j>=i-4;--j) {
        const auto &b=f->m_blocks[j];
        const int t=b.blockType();
        if(b.isInterior() || !b.isAboveWater() ||
           (t!=BlockGrass && t!=BlockSnow && t!=BlockGround && t!=BlockRock &&
            t!=BlockSand && !(j<i && t==BlockSolid)))return Gap;
    }
    return i+f->m_baseZ;
}

struct Grove {
    // One reusable stamp. Store only touched columns and their extent.
    // Stamp from the highest voxel down so a column grows just once.
    static constexpr int R=12,W=2*R+1,H=42;
    struct Column {
        int lo=H,hi=-1,ground=Gap;
        unsigned cell[H]{};
    };
    std::vector<Column> columns=std::vector<Column>(W*W);
    std::vector<int> occupied;
    int turn=0,radius=0,height=0;
    unsigned key=0;
    bool clipped=false;
    void start(unsigned seed) {
        for(int i:occupied)columns[i]=Column{};
        occupied.clear();key=seed;turn=int((seed>>8)&3u);
        radius=height=0;clipped=false;
    }
    unsigned hash(int x,int y)const{return wollay::landHash(key,x,y);}
    void put(int x,int y,int h,unsigned color,int type=BlockLeaves) {
        if(std::abs(x)>R || std::abs(y)>R || h<0 || h>=H){clipped=true;return;}
        const int a=(turn&1)?y:x,b=(turn&1)?-x:y;
        const int i=R+((turn&2)?-a:a)+(R+((turn&2)?-b:b))*W;
        auto &col=columns[i];
        if(col.hi<0)occupied.push_back(i);
        col.lo=(std::min)(col.lo,h);col.hi=(std::max)(col.hi,h);
        radius=(std::max)({radius,std::abs(x),std::abs(y)});
        height=(std::max)(height,h);
        col.cell[h]=(unsigned(type)<<24)|color;
    }
    void wand(int x,int y,int h,int u,int v,int k,unsigned color,int type=BlockTree) {
        const int steps=(std::max)({1,std::abs(u-x),std::abs(v-y),std::abs(k-h)});
        // A corner-only diagonal would fall away in the loose-ground sweep.
        int a=x,b=y,c=h;
        put(a,b,c,color,type);
        for(int i=1;i<=steps;++i) {
            a=x+(u-x)*i/steps;b=y+(v-y)*i/steps;
            put(a,b,c,color,type);
            c=h+(k-h)*i/steps;
            put(a,b,c,color,type);
        }
    }
    void disc(int x,int y,int h,int r,unsigned color,int type=BlockLeaves) {
        for(int a=-r;a<=r;++a)for(int b=-r;b<=r;++b)
            if(a*a+b*b<=r*r+r/2)put(x+a,y+b,h,color,type);
    }
    // A single rooted crown or outcrop with a slightly different growth
    // habit on each exposure. Large and small forms share a palette.
    void landmark(Form kind) {
        const auto &p=wollay::wildLook(kind);
        const int h=12+int(key%5u);
        constexpr int dx[]={1,1,0,-1,-1,-1,0,1},dy[]={0,1,1,1,0,-1,-1,-1};
        switch(kind) {
        case Form::Vale:
            // A flowering frost tree with flat overlapping plates of ice
            // blue leaves. Blush flowers hang from the undersides.
            wand(0,0,0,0,0,h,p.bark);
            for(int j=0;j<7;++j) {
                const int i=(j*3)&7,r=5+int(hash(i,3)%3u),z=h+j-3;
                const int x=dx[i]*r,y=dy[i]*r;
                wand(0,0,h-6+j/2,x/2,y/2,z-3,p.bark);
                wand(x/2,y/2,z-3,x,y,z,p.bark);
                disc(x,y,z,3,p.shade);disc(x,y,z+1,4,p.tips);
                disc(x,y,z+2,2,p.bloom);
                for(int a:{-2,2})wand(x+a,y+1,z,x+a,y+1,z-2,p.bloom,BlockLeaves);
            }
            break;
        case Form::Willows:
            // The Rimewillow bends over its root and sheds long curtains.
            wand(0,0,0,-2,0,h/2,p.bark);wand(-2,0,h/2,1,0,h,p.bark);
            for(int i=0;i<8;++i) {
                int x=1+dx[i]*7,y=dy[i]*7,z=h+int(hash(i,1)%4u);
                wand(1,0,h,x,y,z,p.bark);
                disc(x,y,z,3,p.shade);disc(x,y,z+1,2,p.tips);
                for(int j=-2;j<=2;++j) {
                    const int a=x+j*dy[i],b=y-j*dx[i],low=z-4-int(hash(i,j)%6u);
                    wand(a,b,z,a,b,low,p.tips,BlockLeaves);
                    put(a,b,low,p.bloom);
                }
            }
            break;
        case Form::Winterberry:
            // Climbing, alternating tiers of laden berry branches.
            wand(0,0,0,0,0,h+5,p.bark);
            for(int i=0;i<8;++i) {
                int x=(i&1?1:-1)*(8-i/2),y=(i%3-1)*3,z=5+i*2;
                wand(0,0,z-3,x,y,z,p.bark);
                disc(x,y,z,3,p.shade);disc(x,y,z+1,2,p.tips);
                for(int j:{-2,0,2}) {
                    const int drop=1+int(hash(i,j)%3u);
                    wand(x,y+j,z,x,y+j,z-drop,p.bloom,BlockLeaves);
                    put(x+1,y+j,z-drop,p.bloom);
                }
            }
            break;
        case Form::Sunveil:
            // Wind-bent tree with a long, nearly horizontal sunlit crest.
            wand(0,0,0,-3,0,h-4,p.bark);wand(-3,0,h-4,3,0,h+4,p.bark);
            for(int j=0;j<6;++j) {
                const int z=h-4+j*2,y=(j%3-1)*3,x=6+int(hash(j,3)%3u);
                wand(-3+j,0,(std::min)(h+3,z),x,y,z+1,p.bark);
                for(int u=0;u<6;++u) {
                    disc(x-u,y,z+1,2,p.shade);
                    put(x-u,y-1,z+2,p.tips);put(x-u,y,z+2,p.bloom);
                }
            }
            break;
        case Form::Starwake: case Form::Suncoal: {
            // A broken basalt organ or leaning ice crystal cluster.
            const bool ice=kind==Form::Starwake;
            for(int i=0;i<7;++i) {
                int x=i?dx[i]*5:0,y=i?dy[i]*5:0;
                const int n=i?7+int(hash(i,5)%12u):h+10;
                for(int k=0;k<n;++k) {
                    const int r=(i?2:3)-(k>n-4)-(k>n-2);
                    const int a=x+(ice?k/5:0);
                    disc(a,y,k,r,ice?p.shade:p.bark,BlockRock);
                    for(int j=-r+1;j<r;++j)
                        put(a+j,y+r,k,ice?p.tips:(k%5==0?p.tips:p.shade),BlockRock);
                    if(ice && k>n-4)disc(a,y,k,r,k==n-1?p.bloom:p.tips,BlockRock);
                    if(!ice && k>n-5)put(a,y+r,k,k==n-1?p.bloom:p.tips,BlockRock);
                }
                if(!ice) {
                    disc(x,y,n,1,p.shade,BlockRock);
                    put(x,y,n,p.bloom,BlockRock);
                }
            }
            break;
        }
        case Form::Highlands:
            // A towering pine with bare stretches between sweeping skirts.
            for(int k=0;k<h+16;++k)disc(0,0,k,k<8?1:0,p.bark,BlockTree);
            for(int j=0;j<6;++j) {
                const int z=h-6+4*j,r=8-j;
                for(int i=0;i<8;++i) {
                    const int n=(i&1)?r*3/4:r;
                    wand(0,0,z,dx[i]*n,dy[i]*n,z-3,p.shade,BlockLeaves);
                    disc(dx[i]*n,dy[i]*n,z-3,1,p.tips);
                }
                disc(0,0,z,r-2,p.tips);disc(0,0,z+1,r-3,p.bloom);
            }
            disc(0,0,h+16,1,p.bloom);put(0,0,h+17,p.bloom);
            break;
        case Form::Copperfern:
            // Unfurling fiddleheads rise above a fan of paired leaflets.
            for(int i=0;i<8;++i) {
                const int n=6+int(hash(i,1)%3u);
                for(int j=0;j<=n;++j) {
                    int x=dx[i]*j,y=dy[i]*j,z=j<5?j*2:9-(j-5)/2;
                    if(j)wand(dx[i]*(j-1),dy[i]*(j-1),j<=5?(j-1)*2:9-(j-6)/2,x,y,z,p.bark);
                    if(j>=3)for(int s:{-1,1})
                        wand(x,y,z,x+s*dy[i]*2,y-s*dx[i]*2,z+1,j==n?p.bloom:p.tips,BlockLeaves);
                }
            }
            wand(0,0,0,0,0,h+2,p.shade);
            wand(0,0,h+2,3,0,h+2,p.bloom);wand(3,0,h+2,3,0,h,p.bloom);
            wand(3,0,h,2,0,h,p.bloom);
            break;
        case Form::Redbraid:
            // Two intertwined red trunks loop past one another and part
            // into opposing sprays high above the walking surface.
            for(int s:{-1,1}) {
                int x=0,y=0;
                for(int j=0;j<9;++j) {
                    const int u=s*dx[j&7]*2,v=s*dy[j&7]*2;
                    wand(x,y,j*2,u,v,j*2+2,s>0?p.bark:p.shade);
                    x=u;y=v;
                }
                for(int i=-1;i<=1;++i) {
                    const int a=s*7,b=i*4,z=h+7+i*2;
                    wand(x,y,18,a,b,z,p.bark);
                    disc(a,b,z,4,p.shade);disc(a,b,z+1,3,p.tips);
                    disc(a,b,z+2,1,p.bloom);
                }
            }
            break;
        case Form::Saffron:
            // A fan of golden spears, each with a tuft of seed scales.
            for(int i=-4;i<=4;++i) {
                const int x=i*2,y=(i%2)*2,z=h+6-std::abs(i)*2;
                wand(0,0,0,x,y,z,p.bark);
                for(int k=0;k<6;++k) {
                    disc(x,y,z+k,k==5?0:k<3?2:1,k<3?p.tips:p.bloom);
                }
            }
            break;
        default:break;
        }
    }
    void sprout(Form kind) {
        const auto &p=wollay::wildLook(kind);
        const int h=2+int(key%3u);
        switch(kind) {
        case Form::Vale:
            wand(0,0,0,0,0,h,p.shade);disc(0,0,h,1,p.bloom);put(0,0,h+1,p.tips);break;
        case Form::Willows:
            for(int i=-1;i<=1;++i) {
                wand(0,0,0,i*2,0,h,p.shade);wand(i*2,0,h,i*2+1,0,h-1,p.bloom,BlockLeaves);
            }
            break;
        case Form::Winterberry:
            disc(0,0,0,1,p.shade);disc(0,0,1,1,p.tips);
            for(int i=-1;i<=1;++i)put(i,0,2,p.bloom);break;
        case Form::Sunveil:
            for(int i=-1;i<=1;++i)wand(0,0,0,3,i,h+i,i==0?p.bloom:p.tips,BlockLeaves);
            break;
        case Form::Starwake:
            for(int i=-1;i<=1;++i)wand(0,0,0,2*i,0,h+2-std::abs(i)*2,p.tips,BlockRock);
            put(0,0,h+3,p.bloom,BlockRock);break;
        case Form::Highlands:
            wand(0,0,0,0,0,h+1,p.bark);disc(0,0,h-1,2,p.shade);
            disc(0,0,h,1,p.tips);put(0,0,h+1,p.bloom);break;
        case Form::Copperfern:
            for(int i:{-1,1}) {
                wand(0,0,0,2*i,0,h,p.shade);wand(2*i,0,h,i,0,h+1,p.bloom,BlockLeaves);
                for(int j:{-1,1})put(i,j,1,p.tips);
            }
            break;
        case Form::Redbraid:
            for(int s:{-1,1}) {
                wand(0,0,0,2*s,0,h,p.shade);wand(2*s,0,h,0,0,h+2,p.tips,BlockLeaves);
            }
            put(0,0,h+3,p.bloom);break;
        case Form::Saffron:
            for(int i=-1;i<=1;++i) {
                wand(0,0,0,i,0,h+1,p.tips);put(i,0,h+2,p.bloom);
            }
            break;
        case Form::Suncoal:
            disc(0,0,0,2,p.bark,BlockRock);disc(0,0,1,1,p.shade,BlockRock);
            put(0,0,2,p.bloom,BlockRock);break;
        default:break;
        }
    }

    bool meets(int dx,int dy,int pad,int below,int above)const {
        if(std::abs(dx)>radius+pad || std::abs(dy)>radius+pad)return false;
        for(int x=(std::max)(-R,dx-pad);x<=(std::min)(R,dx+pad);++x)
            for(int y=(std::max)(-R,dy-pad);y<=(std::min)(R,dy+pad);++y) {
                auto &c=columns[x+R+(y+R)*W];
                if(c.hi>=0 && c.hi>=below && c.lo<=above)return true;
            }
        return false;
    }
    bool place(World &w,Zone &z,int x,int y,int ground) {
        if(clipped || occupied.empty() || ground==Gap)return false;
        for(int i:occupied) {
            auto &col=columns[i];
            const int a=x+i%W-R,b=y+i/W-R;
            col.ground=surface(w,z,a,b);
            if(std::abs(col.ground-ground)>(height>10?6:2))return false;
            if(col.ground>ground && col.lo>0 && col.ground>=ground+col.lo)return false;
        }
        auto hitsSpecimen=[&](const auto &at,int r,int span) {
            const int h=int(at[2])-ground-1;
            if(h+span< -6 || h>height+2)return false;
            return meets(int(at[0])-x,int(at[1])-y,r,h-2,h+span);
        };
        for(const auto &o:z.m_objects) {
            const int r=2+int(.5f*(std::max)(o.size[0],o.size[1]));
            if(hitsSpecimen(o.position,r,int(o.size[2])+2))return false;
        }
        for(const auto *s:z.m_spawns)
            if(s && hitsSpecimen(s->position,2+int(s->appearance.size[0]*.5f),4+int(s->appearance.size[2])))return false;
        for(const auto &drop:z.m_items)if(hitsSpecimen(drop.position,1,3))return false;
        for(const auto &plant:z.m_plants)if(hitsSpecimen(plant.position,0,2))return false;

        for(int i:occupied) {
            const auto &col=columns[i];
            const int a=x+i%W-R,b=y+i/W-R;
            const int bottom=col.lo==0?col.ground-ground:col.lo;
            for(int h=col.hi;h>=bottom;--h) {
                const unsigned v=col.cell[(std::max)(0,h)];
                if(!v)continue;
                const int type=int(v>>24);
                const int grain=int(hash(i,h/2)%13u)-6;
                auto component=[&](int shift) {
                    return static_cast<unsigned char>(std::clamp(int((v>>shift)&255u)+grain,1,255));
                };
                const Tone tint(component(16),component(8),component(0));
                const auto block=static_cast<unsigned char>(type|(type==BlockRock?0:1<<BlockFlagDestructible));
                w.setBlock(a,b,ground+1+h,Block(tint,block),&z);
            }
        }
        return true;
    }
};

template<class Road>
void populate(World &w,Zone &z,int baseX,int baseY,const Road &road) {
    if(z.m_wildPlace>=0 || z.m_landmark>=0 || z.m_skyFloor>0 || z.m_pumpAxisY>=0)return;
    const auto sample=[&](int x,int y) {
        return wollay::landAt(w.m_generationSeed,x,y,w.m_compactSettlements,w.m_livingGeography);
    };
    // Avoid allocating the stamp or probing dozens of positions in ordinary
    // countries. Include neighbours in the transition belt of each sample.
    bool habitat=false;
    for(int a:{36,128,220})for(int b:{36,128,220}) {
        if(habitat)break;
        const auto land=sample(baseX+a,baseY+b);
        for(int n=0;n<land.mixCount;++n)habitat|=land.mixWild[n]!=Form::None;
    }
    if(!habitat)return;
    Grove plant;
    const unsigned key=wollay::landHash(unsigned(w.m_generationSeed)^0x7e18f5bdu,baseX,baseY);
    for(int spacing:{64,24}) {
        const bool tall=spacing==64;
        const int pad=tall?Grove::R+2:5;
        for(int a=0;a+spacing<=256;a+=spacing)for(int b=0;b+spacing<=256;b+=spacing) {
            const unsigned pick=wollay::landHash(key^unsigned(spacing),a,b);
            if(!tall && pick%5u==0)continue;
            const int span=spacing-2*pad;
            const int x=baseX+a+pad+int((pick>>8)%unsigned(span));
            const int y=baseY+b+pad+int((pick>>16)%unsigned(span));
            const auto land=sample(x,y);
            const auto kind=land.mixWild[wollay::scatterCountry(land,pick)];
            if(kind==Form::None || (tall && kind!=land.mixWild[0]))continue;
            const int h=surface(w,z,x,y);
            if(h==Gap || glade::at(w.m_generationSeed,x,y).mix>=.25f)continue;
            plant.start(wollay::landHash(pick,x,y));
            if(tall)plant.landmark(kind);else plant.sprout(kind);
            const int r=plant.radius+2;
            if(road(x,y,r,r))continue;
            bool reserved=false;
            for(int i:{-1,1})for(int j:{-1,1})
                reserved|=glade::at(w.m_generationSeed,x+i*r,y+j*r).mix>=.25f;
            if(!reserved)plant.place(w,z,x,y,h);
        }
    }
}
} // namespace frontier_flora
