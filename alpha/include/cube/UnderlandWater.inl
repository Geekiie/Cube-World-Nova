// The high bit is private to the water painter. Habitat consumers see the low seven bits.
constexpr unsigned FlowingCell=128;
inline bool hasRun(const Grid &g,int x,int y) {
    if(g.ecology.empty() || !g.inside(x,y))return false;
    const int i=(y-g.y0)*g.w+x-g.x0;
    return (g.ecology[i]&FlowingCell) && (g.cells[i].flags&Wet) && g.cells[i].water>g.cells[i].ground;
}
inline int streamSurface(const Grid &g,int x,int y) {
    const auto &c=g.at(x,y);
    int z=c.water;
    if(!hasRun(g,x,y))return z;
    // The receiving cell directly below the lip contains a column of falling water.
    // A second high bank is rock, not a source. Only connected running water can feed it.
    for(const auto &d:{std::array<int,2>{1,0},{-1,0},{0,1},{0,-1}}) {
        const int nx=x+d[0],ny=y+d[1];
        if(hasRun(g,nx,ny))z=std::max(z,int(g.at(nx,ny).water));
    }
    return std::min(z,int(c.roof)-1);
}
inline int waterRun(const Grid &g,int x,int y) {
    if(!hasRun(g,x,y))return 0;
    return streamSurface(g,x,y)>=g.at(x,y).water+2?2:1;
}
// The travel and secret painters can subsequently lower a single public tread at the edge of
// a pond. Let adjacent water drain to that final lip without raising the newly built route.
inline void sealWaterEdges(Grid &g) {
    if(g.landCover.empty())return;
    const int w=g.w,n=w*g.h;
    std::vector<int> q;
    auto trim=[&](int i) {
        if(i<=w || i>=n-w || i%w<1 || i%w>=w-1)return;
        auto &c=g.cells[i];
        if(!(c.flags&Wet) || c.water<=c.ground || !g.landCover[i] || (c.flags&Kept))return;
        int surface=c.water;
        for(int d:{-1,1,-w,w}){
            const auto &neighbor=g.cells[i+d];
            if(!(neighbor.flags&Open))continue;
            if(neighbor.water<=neighbor.ground)surface=std::min(surface,int(neighbor.ground));
            else if(!(g.ecology[i]&FlowingCell) || !(g.ecology[i+d]&FlowingCell))
                surface=std::min(surface,int(neighbor.water)+1);
        }
        if(surface>=c.water)return;
        if(surface<=c.ground){c.water=-128;c.flags&=static_cast<unsigned char>(~Wet);if(g.landCover[i]==2)g.landCover[i]=3;}
        else c.water=static_cast<signed char>(surface);
        q.push_back(i);
    };
    for(int i=w+1;i<n-w-1;++i)trim(i);
    for(std::size_t j=0;j<q.size();++j)for(int d:{-1,1,-w,w})trim(q[j]+d);
}
// 2.2.225 (the player: a cave chest stood on a single one-block pillar in a shallow pool, wider than its footing):
// every find's chest (a Cache or BonusCache spot; TownDepths and CavernWorksites stand it on its cell's ground)
// gets footing at least as wide as itself. Its own cell is lifted clear of any water, and each open cell of the
// 3x3 round it that lies lower or wet is brought up to that ground and dried: a stone plinth in a pool, a level
// patch on a bank. Higher ground beside it (a rising bank, a wall) is left as it is.
inline void footChests(Grid &g) {
    const int w=g.w;
    for(const auto &q:g.spots) {
        if((q.kind!=Cache && q.kind!=BonusCache) || !g.inside(q.x,q.y))continue;
        const int centre=(q.y-g.y0)*w+(q.x-g.x0);
        auto &c=g.cells[std::size_t(centre)];
        if(!(c.flags&Open) || (c.flags&Kept) || c.under!=-128)continue;
        int h=c.ground;
        if(c.water>c.ground)h=c.water;               // the chest stands out of the water, not in it
        if(c.roof-h<4)continue;                       // no head room to lift into
        for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx) {
            if(!g.inside(q.x+dx,q.y+dy))continue;
            const int i=centre+dy*w+dx;
            auto &n=g.cells[std::size_t(i)];
            if(!(n.flags&Open) || (n.flags&Kept) || n.under!=-128 || n.roof-h<4)continue;
            const bool wet=(n.flags&Wet) && n.water>n.ground;
            if(n.ground>=h && !wet)continue;
            n.ground=static_cast<signed char>(std::max(int(n.ground),h));
            n.water=-128;n.flags&=static_cast<unsigned char>(~Wet);
            if(!g.landCover.empty() && g.landCover[std::size_t(i)]==2)g.landCover[std::size_t(i)]=3;
            if(!g.ecology.empty())g.ecology[std::size_t(i)]&=static_cast<unsigned char>(~FlowingCell);
        }
    }
}
inline void finishWater(Grid &g) {
    footChests(g);
    if(g.ecology.empty())return;
    sealWaterEdges(g);
    // Grading a public ford can detach the last few wet cells of a basin from its
    // former mouth. Keep a quiet receiving pool at the lowest *surviving* end.
    const int count=int(g.cells.size()),w=g.w;
    std::vector<unsigned char> visited(count);
    std::vector<int> reach;
    for(int start=w+1;start<count-w-1;++start) {
        if(visited[start] || !hasRun(g,g.x0+start%w,g.y0+start/w))continue;
        reach.assign(1,start);visited[start]=1;
        int mouth=INT_MAX,low=start;
        for(size_t q=0;q<reach.size();++q) {
            int i=reach[q];
            if(g.cells[i].water<g.cells[low].water ||
               (g.cells[i].water==g.cells[low].water && g.cells[i].ground<g.cells[low].ground))low=i;
            for(int d:{-1,1,-w,w}){
                int j=i+d;if(j<0 || j>=count || std::abs(j%w-i%w)>1)continue;
                const auto &bank=g.cells[j];if(!(bank.flags&Wet) || bank.water<=bank.ground)continue;
                if(!(g.ecology[j]&FlowingCell))mouth=std::min(mouth,int(bank.water));
                else if(!visited[j]){visited[j]=1;reach.push_back(j);}
            }
        }
        if(mouth<=g.cells[low].water+1)continue;
        const int maxLevel=g.cells[low].water+1;
        for(int i:reach) {
            int dx=i%w-low%w,dy=i/w-low/w;
            if(reach.size()<12 || (dx*dx+dy*dy<=12 && g.cells[i].water<=maxLevel))
                g.ecology[i]&=static_cast<unsigned char>(~FlowingCell);
        }
    }
    if(!g.current.empty()) {
        const int across=(g.w+7)/8,rows=(g.h+7)/8;
        g.currentTile.assign(across*rows,0);
        std::vector<int> square(across*rows,INT_MAX);
        for(size_t n=0;n<g.current.size() && n<65535;++n) {
            const auto &v=g.current[n];const int tx=(v[0]-g.x0)/8,ty=(v[1]-g.y0)/8;
            for(int y=std::max(0,ty-2);y<=std::min(rows-1,ty+2);++y)
                for(int x=std::max(0,tx-2);x<=std::min(across-1,tx+2);++x) {
                    int dx=g.x0+x*8+4-v[0],dy=g.y0+y*8+4-v[1],d=dx*dx+dy*dy,i=y*across+x;
                    if(d<square[i]){square[i]=d;g.currentTile[i]=static_cast<unsigned short>(n+1);}
                }
        }
    }
    std::vector<float> distance(g.cells.size(),1e5f);
    for(std::size_t i=0;i<g.cells.size();++i)if((g.cells[i].flags&Wet) && g.cells[i].water>g.cells[i].ground)distance[i]=0;
    chamfer(distance,g.w,g.h);
    for(std::size_t i=0;i<distance.size();++i) {
        g.ecology[i]&=static_cast<unsigned char>(~HabitatBank);
        if((g.cells[i].flags&Open) && distance[i]<=6.f)g.ecology[i]|=HabitatBank;
    }
}
inline void curveShores(Grid &g,const std::vector<float> &reserved,const std::vector<float> &secret,
                        const std::vector<float> &ways) {
    const int w=g.w,n=w*g.h;
    // Cut small coves on the exposed side of low ground and leave short point bars on
    // the opposite bank. Survey first: bank coordinates are independent of loop order.
    std::vector<std::pair<int,int>> cuts,bars;
    for(int pass=0;pass<4;++pass) {
        cuts.clear();bars.clear();
        for(int i=w+2;i<n-w-2;++i) {
            const auto &c=g.cells[i];
            if(i%w<2 || i%w>w-3 || !(c.flags&Open) || c.flags&(Kept|Lair) || !g.landCover[i] ||
               c.under!=-128 || secret[i]<10 || reserved[i]<7 || ways[i]<4)continue;
            const bool wet=c.water>c.ground;
            int level=-128,dry=0;
            for(int d:{-1,1,-w,w}) {
                const auto &other=g.cells[i+d];
                if(!(other.flags&Open))continue;
                if(other.water>other.ground)level=std::max(level,int(other.water));else ++dry;
            }
            if(wet?!dry:level==-128)continue;
            const int x=g.x0+i%w,y=g.y0+i/w;
            const float bend=vnoise(g.seed^0xca7ce1u,float(x)/9.f,float(y)/9.f);
            if(!wet && c.ground>=level && c.ground<=level+3 && bend>.16f+.10f*pass)
                cuts.push_back({i,level});
            else if(wet && c.water-c.ground<=2 && bend<-.25f-.11f*pass)
                bars.push_back({i,c.water});
        }
        for(auto [i,h]:cuts){auto &c=g.cells[i];c.ground=static_cast<signed char>(h-1);c.water=static_cast<signed char>(h);c.flags|=Wet;g.landCover[i]=2;}
        for(auto [i,h]:bars){auto &c=g.cells[i];c.ground=static_cast<signed char>(h);c.water=-128;c.flags&=static_cast<unsigned char>(~Wet);g.landCover[i]=3;}
    }
}
// A long connected swale is the receiving river. Locate its two far banks by walking
// the actual low water, then turn its central run into a broad, asymmetric riverbed.
// Compact isolated tarns retain their standing water. No new wet voxel hangs above land.
inline void cutRiverBeds(Grid &g,const std::vector<float> &reserved,const std::vector<float> &secret,
                         const std::vector<float> &ways) {
    const int w=g.w,n=w*g.h;
    std::vector<unsigned char> visited(n);
    std::vector<int> parent(n,-1),group,path;
    auto suitable=[&](int i) {
        return i>w && i<n-w && i%w>1 && i%w<w-2 && g.landCover[i]==2 &&
            (g.cells[i].flags&Wet) && g.cells[i].water>g.cells[i].ground && reserved[i]>4 && secret[i]>7;
    };
    auto traverse=[&](int start,bool first) {
        group.clear();group.push_back(start);parent[start]=start;
        if(first)visited[start]=1;
        for(size_t j=0;j<group.size();++j){
            int i=group[j];
            for(int d:{-1,w,1,-w}){
                const int k=i+d;
                if(!suitable(k) || parent[k]>=0 || std::abs(int(g.cells[i].water)-g.cells[k].water)>1)continue;
                group.push_back(k);parent[k]=i;if(first)visited[k]=1;
            }
        }
    };
    for(int start=w+2;start<n-w-2;++start){
        if(visited[start] || !suitable(start))continue;
        traverse(start,true);
        const int tip=group.back(),area=int(group.size());
        for(int i:group)parent[i]=-1;
        if(area<135)continue;
        traverse(tip,false);
        path.clear();
        for(int i=group.back();;i=parent[i]){path.push_back(i);if(i==tip)break;}
        for(int i:group)parent[i]=-1;
        // Keep the knuckles at both ends as spring and receiving ponds.
        if(path.size()<42 || area>int(path.size()*path.size()/2))continue;
        if(g.cells[path.front()].water<g.cells[path.back()].water ||
           (g.cells[path.front()].water==g.cells[path.back()].water && g.cells[path.front()].ground<g.cells[path.back()].ground))
            std::reverse(path.begin(),path.end());
        const int length=int(path.size()),margin=std::min(13,length/6);
        for(int j=margin;j<length-margin;++j) {
            const int k=path[j],px=k%w,py=k/w;
            const int downstream=path[std::min(length-1,j+3)],upstream=path[std::max(0,j-3)];
            const int dx=downstream%w-upstream%w,dy=downstream/w-upstream/w;
            if(!dx && !dy)continue;
            const float mag=std::hypot(float(dx),float(dy)),tx=dx/mag,ty=dy/mag;
            const int width=4+int(1.8f+1.8f*std::sin(j*.060f+float(k%11)*.03f));
            const int level=g.cells[k].water;
            for(int y=-width;y<=width;++y)for(int x=-width;x<=width;++x) {
                const float across=x*ty-y*tx,along=x*tx+y*ty;
                if(std::abs(across)>width || std::abs(along)>1.35f)continue;
                const int i=k+y*w+x;if(i<=w || i>=n-w || px+x<2 || px+x>=w-2)continue;
                auto &c=g.cells[i];
                if(!(c.flags&Open) || c.flags&(Kept|Lair) || reserved[i]<5 || secret[i]<8 ||
                   c.under!=-128 || c.roof<level+5 || g.art[i]&(ArtHidden|ArtSeal))continue;
                const bool wet=(c.flags&Wet) && c.water>c.ground;
                if((g.ecology[i]&FlowingCell) && !wet)continue;
                if(!wet && (ways[i]<5 || c.ground<level || c.ground>level+2 || !g.landCover[i]))continue;
                const int surface=wet?int(c.water):level;
                if(std::abs(surface-level)>1)continue;
                const float cut=1.f-std::abs(across)/float(width+1);
                const int depth=ways[i]<4?1:1+int(cut*cut*5.f);
                if(!wet || ways[i]>=4)c.ground=static_cast<signed char>(std::min<int>(c.ground,surface-depth));
                c.water=static_cast<signed char>(surface);c.flags|=Wet;g.landCover[i]=2;g.ecology[i]|=FlowingCell;
            }
            if((j-margin)%4==0)g.current.push_back({short(g.x0+px),short(g.y0+py),
                short(std::lround(8.f*tx)),short(std::lround(8.f*ty))});
        }
    }
}
// Pick a spring in a real hillside above an existing pool and cut its tributary back down
// to that water. The approach must already rise away from the bank, and the entire bank,
// streambed and plunge pool are painted together. No water is suspended from a vault.
inline void carveStreams(Grid &g,const Underland &u,const std::vector<float> &reserved,
                         const std::vector<float> &secret,const std::vector<float> &ways) {
    if(u.water==DryFloor || u.water==HotRock || u.water==FrozenWater)return;
    curveShores(g,reserved,secret,ways);
    const int w=g.w,h=g.h,limit=std::max(4,w*h/39000);
    std::vector<std::array<int,2>> mouths;
    const unsigned salt=g.seed^0x66c291u;
    std::vector<int> springs;
    for(int trial=0;trial<26000 && int(mouths.size())<limit;++trial) {
        const bool narrow=trial>=12000;
        if(narrow && !mouths.empty())break;
        if(trial==12000) {
            // Tight, dry ridges can hide the few viable tributary mouths from a uniform sample.
            for(int y=12;y<h-12;y+=3)for(int x=12;x<w-12;x+=3)
                if((g.cells[y*w+x].flags&Wet) && g.landCover[y*w+x]==2)springs.push_back(y*w+x);
            if(springs.empty())break;
        }
        const unsigned r=hash(salt,trial,37);
        const int start=narrow?springs[r%springs.size()]:(12+int((r>>13)%unsigned(h-24)))*w+12+int(r%unsigned(w-24));
        const int ax=start%w,ay=start/w;
        const auto &pool=g.cells[start];
        if(!(pool.flags&Wet) || pool.water<=pool.ground || g.landCover[start]!=2)continue;
        bool nearMouth=false;
        for(auto mouth:mouths)if((ax-mouth[0])*(ax-mouth[0])+(ay-mouth[1])*(ay-mouth[1])<52*52){nearMouth=true;break;}
        if(nearMouth)continue;
        const unsigned roll=hash(salt,trial,53);
        const int length=narrow?17+int(roll%18u):27+int(roll%35u),alongX=(roll>>7)&1u,dir=(roll&128u)?-1:1;
        const int side=(roll&1024u)?-1:1;
        // Axis and direction must vary independently; the curl gives both banks a bend.
        const int forward=(r&1024u)?-1:1,wiggle=2+int((roll>>13)%4u);
        auto point=[&](int step) {
            const float t=float(step)/float(length);
            const int lateral=int(std::lround(side*(wiggle*std::sin(t*3.14159f)+dir*t*4.f+2.4f*std::sin(t*8.4f+float((roll>>19)%6)))));
            const int shift=lateral-int(std::lround(side*2.4f*std::sin(float((roll>>19)%6))));
            return std::array<int,2>{ax+(alongX?step*forward:shift),ay+(alongX?shift:step*forward)};
        };
        const auto end=point(length);
        if(end[0]<6 || end[1]<6 || end[0]>=w-6 || end[1]>=h-6)continue;
        const int high=g.cells[end[1]*w+end[0]].ground,low=pool.water,drop=high-low;
        if(drop<3 || drop>16)continue;
        const int lip=length/3+int(roll%5),fall=std::min(8,drop-1);
        const int span=narrow?2:3+int((roll>>19)%2u);
        // The water may cut below a shoulder. Never carry it above the native
        // bank in a raised trough. Survey both shores first, then grade downhill.
        std::vector<int> profile(length+1);
        bool perched=false;
        for(int n=length;n>=0;--n) {
            const auto pos=point(n);int bank=127;
            if(pos[0]<span+3 || pos[1]<span+3 || pos[0]>=w-span-3 || pos[1]>=h-span-3){perched=true;break;}
            for(int sideBank:{-1,1})for(int rim=span;rim<=span+2;++rim){
                const auto &c=g.cells[(pos[1]+(alongX?sideBank*rim:0))*w+pos[0]+(alongX?0:sideBank*rim)];
                bank=std::min(bank,std::max<int>(c.ground,c.water));
            }
            profile[n]=std::min(bank,low+(drop-fall)*n/length+(n>=lip?fall:0));
            if(n<length)profile[n]=std::min(profile[n],profile[n+1]);
            if(profile[n]<low){perched=true;break;}
        }
        if(perched || profile[length]<low+2)continue;
        auto level=[&](int n){return profile[n];};
        const int bowlX=ax-(alongX?forward*3:0),bowlY=ay-(alongX?0:forward*3);
        bool suitable=true;
        for(int dy=-4;dy<=4 && suitable;++dy)for(int dx=-4;dx<=4;++dx){
            const int i=(bowlY+dy)*w+bowlX+dx;
            const auto &c=g.cells[i];
            if(!(c.flags&Open) || reserved[i]<6.f || ways[i]<3.f || secret[i]<9.f || c.under!=-128 ||
               g.ecology[i]&FlowingCell || c.ground>low+3 || c.roof<low+5){suitable=false;break;}
        }
        for(int step=0;step<=length && suitable;++step){
            const auto p=point(step);const int z=level(step);
            for(int dy=-span-2;dy<=span+2 && suitable;++dy)for(int dx=-span-2;dx<=span+2;++dx){
                const int j=(p[1]+dy)*w+p[0]+dx;const auto &c=g.cells[j];
                if(!(c.flags&Open) || (c.flags&(Kept|Lair)) || reserved[j]<6.f || secret[j]<9.f ||
                   ways[j]<3.f || c.under!=-128 || c.roof<=z+6 || c.ground>z+7 || c.ground<z-8 ||
                   (g.ecology[j]&FlowingCell)){suitable=false;break;}
            }
        }
        if(!suitable)continue;
        // Banks first; the channel is then excavated through them as one continuous cut.
        for(int step=2;step<=length;++step) {
            const auto p=point(step);const int z=level(step);
            for(int dy=-span-2;dy<=span+2;++dy)for(int dx=-span-2;dx<=span+2;++dx){
                const int ii=(p[1]+dy)*w+p[0]+dx;auto &c=g.cells[ii];
                const int distance=std::max(std::abs(dx),std::abs(dy));
                if(dx*dx+dy*dy>(span+2)*(span+2))continue;
                if(c.water>c.ground || distance<span)continue;
                const int bank=z+std::max(0,distance-span);
                if(c.ground>bank && c.ground<=bank+7){
                    c.ground=static_cast<signed char>(bank);g.landCover[ii]=3;
                }
            }
        }
        for(int step=length;step>=0;--step){
            const auto p=point(step);const int z=level(step);
            const int breadth=step>=length-2?2:step>=lip-2 && step<=lip+1?span-1:span;
            for(int sideStep=-breadth;sideStep<=breadth;++sideStep){
                const int ii=(p[1]+(alongX?sideStep:0))*w+p[0]+(alongX?0:sideStep);
                auto &c=g.cells[ii];
                const float center=1.f-float(std::abs(sideStep))/std::max(1,breadth);
                const int bed=z-1-int(center*(step<lip && step>=lip-4?5.f:3.5f));
                c.ground=static_cast<signed char>(bed);c.water=static_cast<signed char>(z);c.flags|=Wet;
                g.landCover[ii]=2;g.ecology[ii]|=FlowingCell;
            }
        }
        // The last cut opens into a real pool, with a contained lip and a shallow feeding shelf.
        for(int dy=-4;dy<=4;++dy)for(int dx=-4;dx<=4;++dx){
            const int radius=dx*dx+dy*dy;
            if(radius>17)continue;
            const int i=(bowlY+dy)*w+bowlX+dx;auto &c=g.cells[i];
            if(g.ecology[i]&FlowingCell)continue;
            if(radius<=11) {
                c.ground=static_cast<signed char>(std::min(int(c.ground),low-(radius<5?3:2)));
                c.water=static_cast<signed char>(low);c.flags|=Wet;g.landCover[i]=2;
            } else if(c.water<=c.ground && c.ground<low){
                c.ground=static_cast<signed char>(low);g.landCover[i]=3;
            }
        }
        // Seal the final outlet and the outer turns against the existing sloping banks.
        for(int step=0;step<=length;++step){
            const auto p=point(step);
            for(int yy=p[1]-span;yy<=p[1]+span;++yy)for(int xx=p[0]-span;xx<=p[0]+span;++xx){
                const int i=yy*w+xx;const auto &c=g.cells[i];
                if(!(g.ecology[i]&FlowingCell))continue;
                for(int d:{-1,1,-w,w}){
                    auto &bank=g.cells[i+d];
                    if((bank.flags&Open) && bank.water<=bank.ground && bank.ground==c.water-1){
                        bank.ground=c.water;g.landCover[i+d]=3;
                    }
                }
            }
        }
        for(int step=1;step<=length;step+=3){
            const auto a=point(step),b=point(step-1);
            g.current.push_back({short(g.x0+a[0]),short(g.y0+a[1]),short(8*(b[0]-a[0])),short(8*(b[1]-a[1]))});
        }
        mouths.push_back({ax,ay});
    }
    cutRiverBeds(g,reserved,secret,ways);
}
