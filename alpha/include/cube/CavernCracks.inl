// Included by CavernPoi.inl at the end of caverns::landscape. Patch 754 (the player: "add damaged walls in the dungeons
// that you can attack to break them open and find secrets"): the cracked walls of a designed floor.
//
// A cracked wall is a run of cells marked ArtSeal: the mouth of a floor's hidden room (CavernRoute.inl, fitSeams),
// of a place's sealed nook (Build::seam), and since this patch a shortcut through a thin wall of rock (crackShortcut
// below) and the mouth of a hidden pocket (poi/PoiCommon.inl, the Secret places). The painter fills such a cell
// with the wall's blocks (CavernLandscapeRender.inl), which any blow wears down and breaks (CrackedWalls.h).
//
// crackOf: the wall a sealed cell belongs to, for its face (one jagged fissure down the middle of the wall, a short
// branch off it, crumbled lips). Read from the cells as they are, so every column of one wall agrees.
// crackShortcut: on some floors one thin wall between two places a traveler walks to anyway, where going through
// saves a long way round, is tunnelled three wide and plugged. Nothing new is reached by it.
// crackSpalls: stone chips on the floor at the foot of every cracked wall (the floor's own tell, G.spalls).
struct Crack {bool found=false;int x=0,y=0,lx=1,ly=0,ground=0;unsigned key=0;};
inline Crack crackOf(const Grid &G,int x,int y) {
    Crack k;
    if(G.art.empty() || !G.inside(x,y))return k;
    const int W=G.w,N=W*G.h,first=(y-G.y0)*W+(x-G.x0);
    if(!(G.art[std::size_t(first)]&ArtSeal))return k;
    int cells[160],count=1;cells[0]=first;
    for(int n=0;n<count;++n) {
        const int i=cells[n];
        for(int d:{-W,W,-1,1}) {
            const int j=i+d;
            if(j<0 || j>=N || std::abs(i%W-j%W)>1 || !(G.art[std::size_t(j)]&ArtSeal) || count>=160)continue;
            if(std::find(cells,cells+count,j)==cells+count)cells[count++]=j;
        }
    }
    long sx=0,sy=0;int low=999,alongX=0,alongY=0;
    for(int n=0;n<count;++n) {
        const int i=cells[n];
        sx+=i%W;sy+=i/W;
        if(G.cells[std::size_t(i)].flags&Open)low=std::min(low,int(G.cells[std::size_t(i)].ground));
        // the open floor before and behind the wall says which way the passage runs
        for(int d:{-W,W,-1,1}) {
            const int j=i+d;
            if(j<0 || j>=N || std::abs(i%W-j%W)>1 || (G.art[std::size_t(j)]&ArtSeal) || !(G.cells[std::size_t(j)].flags&Open))continue;
            ++(d==-1 || d==1?alongX:alongY);
        }
    }
    k.found=true;
    k.x=G.x0+int((sx*2+count)/(2*count));k.y=G.y0+int((sy*2+count)/(2*count));
    k.ground=low==999?0:low;
    if(alongX>alongY){k.lx=0;k.ly=1;}   // the passage runs along x: the wall's face spans y
    k.key=caverns::hash(G.seed^0x754c4au,k.x,k.y);
    return k;
}
// What a block of a cracked wall shows: 2 the fissure, 1 its crumbled lip, 0 the wall's own dusty stone.
inline int crackShade(const Crack &k,int x,int y,int h) {
    if(!k.found)return 0;
    const int t=(x-k.x)*k.lx+(y-k.y)*k.ly,row=h-k.ground;
    static constexpr signed char zig[8]={0,0,1,0,0,-1,0,0};   // down the middle, a jog to either side
    const int phase=int(k.key%8u),flip=(k.key>>3)&1u?-1:1;
    auto mid=[&](int r){return flip*int(zig[std::size_t((r+phase)&7)]);};
    const int m=mid(row);
    if(t==m)return 2;
    // one branch, two blocks long, climbing away from the way the fissure bends next
    const int fork=2+int((k.key>>4)%2u);
    int side=(k.key>>6)&1u?1:-1;
    if(mid(fork+1)-mid(fork)==side)side=-side;
    if((row==fork && t==mid(fork)+side) || (row==fork+1 && t==mid(fork)+2*side))return 2;
    if(std::abs(t-m)==1 && caverns::hash(k.key,x*5+h,y*3-h)%4u==0u)return 1;
    return 0;
}
inline void crackSpalls(Grid &G) {
    if(G.art.empty())return;
    const int W=G.w,N=W*G.h;
    const std::size_t had=G.spalls.size();
    for(int i=W+1;i<N-W-1;++i) {
        if(!(G.art[std::size_t(i)]&ArtSeal))continue;
        for(int d:{-W,W,-1,1}) {
            const int j=i+d;
            const auto &c=G.cells[std::size_t(j)];
            if(std::abs(i%W-j%W)>1 || (G.art[std::size_t(j)]&(ArtSeal|ArtPool|ArtWaymark)) || !(c.flags&Open) || (c.flags&(Wet|Kept|Pad|Lair)) ||
               c.more || c.under!=-128)continue;
            G.spalls.push_back(j);
            // a second chip now and then, a step out or to the side
            for(int e:{-W,W,-1,1}) {
                const int q=j+e;
                if(q<=W || q>=N-W || std::abs(j%W-q%W)>1)continue;
                const auto &n=G.cells[std::size_t(q)];
                if((G.art[std::size_t(q)]&(ArtSeal|ArtPool|ArtWaymark)) || !(n.flags&Open) || (n.flags&(Wet|Kept|Pad|Lair)) || n.more ||
                   n.under!=-128 || n.ground!=c.ground)continue;
                if(caverns::hash(G.seed^0x5ba11u,q%W,q/W)%5u<2u)G.spalls.push_back(q);
            }
        }
    }
    if(G.spalls.size()==had)return;
    std::sort(G.spalls.begin(),G.spalls.end());
    G.spalls.erase(std::unique(G.spalls.begin(),G.spalls.end()),G.spalls.end());
}
#ifdef NOVA_CRACK_DEBUG
struct CrackReport {int made=0,ax=0,ay=0,bx=0,by=0,length=0,gain=0,candidates=0,whole=0;bool forced=false;int stage[6]={};int best=0;};
inline CrackReport &crackReport(){static CrackReport r;return r;}
inline bool &crackAlways(){static bool always=false;return always;}   // an offline survey: every floor looks for one
#endif
inline void crackShortcut(Grid &G,const Plan &p) {
#ifdef NOVA_CRACK_DEBUG
    crackReport()=CrackReport{};
#endif
    if(G.look<0 || G.scar || !G.valid || p.wide<=0 || G.regions.empty() || G.art.empty())return;
    if(!floor_design::of(G.look))return;
    const unsigned s=caverns::hash(p.seed^0x754c0deu,G.look,p.depth);
    const bool wanted=s%100u<60u;   // three floors in five look for one; about one in three of those has such a wall
#ifdef NOVA_CRACK_DEBUG
    if(crackAlways())crackReport().forced=!wanted;else
#endif
    if(!wanted)return;
    const int W=G.w,H=G.h,N=W*H;
    const bool grand=(p.top || G.linked) && p.landscape;
    const int ax=grand?0:p.top?18:-49,ay=grand?rowAt(G,grand_stair::Foot+4):p.top?0:36;
    if(!G.inside(ax,ay))return;
    const int start=(ay-G.y0)*W+(ax-G.x0);
    // Where a traveler stands on each cell, and how long the walk there is from the arrival.
    std::vector<short> foot(static_cast<std::size_t>(N),short(-999));
    for(int i=0;i<N;++i) {
        const auto range=poi::voxelsAt(G,G.x0+i%W,G.y0+i/W);
        foot[std::size_t(i)]=poi::footAt(G,i,range.first,range.second);
    }
    std::vector<int> walked(static_cast<std::size_t>(N),-1),q;
    for(int dy=-3;dy<=3;++dy)for(int dx=-3;dx<=3;++dx) {
        const int X=start%W+dx,Y=start/W+dy;if(X<0 || Y<0 || X>=W || Y>=H)continue;
        const int i=Y*W+X;if(foot[std::size_t(i)]!=-999){walked[std::size_t(i)]=0;q.push_back(i);}
    }
    for(std::size_t n=0;n<q.size();++n) {
        const int i=q[n];
        for(int d:{-W,W,-1,1}) {
            const int j=i+d;
            if(j<0 || j>=N || std::abs(i%W-j%W)>1 || walked[std::size_t(j)]>=0 || foot[std::size_t(j)]==-999 ||
               std::abs(foot[std::size_t(j)]-foot[std::size_t(i)])>1)continue;
            walked[std::size_t(j)]=walked[std::size_t(i)]+1;q.push_back(j);
        }
    }
    const int lair=(G.lairY-G.y0)*W+(G.lairX-G.x0);
    const int whole=lair>=0 && lair<N?walked[std::size_t(lair)]:-1;
    // The way saved: a long way round, never more than two fifths of the walk to the keeper.
    const int least=90,most=whole>0?std::min(340,whole*40/100):340;
#ifdef NOVA_CRACK_DEBUG
    crackReport().whole=whole;
#endif
    if(most<least)return;
    auto plain=[&](int i)->bool{   // floor a mouth may open on
        const auto &c=G.cells[std::size_t(i)];
        const int x=G.x0+i%W,y=G.y0+i/W;
        return (c.flags&Open) && !(c.flags&Wet) && c.under==-128 && walked[std::size_t(i)]>=0 && foot[std::size_t(i)]==c.ground &&
               c.roof-c.ground>=6 && !poi::reserved(G,x,y);
    };
    auto rock=[&](int i)->bool{
        const auto &c=G.cells[std::size_t(i)];
        return !(c.flags&Open) && !(c.flags&(Kept|Pad|Lair|Tunnel)) && !c.more && !c.deco && !G.art[std::size_t(i)];   // the land's own rock, nothing built or grown
    };
    // floor beside the tunnel that it may brush past: open, dry, about level with it, and on the given side of the wall
    auto beside=[&](int i,int g,int from)->bool{
        const auto &c=G.cells[std::size_t(i)];
        return (c.flags&Open) && !(c.flags&(Wet|Kept|Pad|Lair)) && c.under==-128 && !G.art[std::size_t(i)] && std::abs(int(c.ground)-g)<=2 &&
               walked[std::size_t(i)]>=0 && std::abs(walked[std::size_t(i)]-from)<=30;
    };
    struct Way {int a,dir,side,length,gain;bool nearEnd;};
    std::vector<Way> ways;
    for(int y=8;y<H-8;++y)for(int x=8;x<W-8;++x) {
        const int a=y*W+x;
        if(!plain(a))continue;
        for(int dir:{-W,W,-1,1}) {
            const int side=dir==-1 || dir==1?W:1;
            int length=0;
            while(length<8 && rock(a+dir*(length+1)))++length;
            if(length<2 || length>7)continue;
            const int b=a+dir*(length+1);
            if(!plain(b) || walked[std::size_t(a)]>=walked[std::size_t(b)])continue;   // each wall once, from its near side
            const int gain=walked[std::size_t(b)]-walked[std::size_t(a)]-(length+1);
#ifdef NOVA_CRACK_DEBUG
            ++crackReport().stage[0];crackReport().best=std::max(crackReport().best,gain);
            if(gain>=least)++crackReport().stage[1];
            if(gain>=least && gain<=most)++crackReport().stage[2];
            if(gain>=least && gain<=most && std::abs(foot[std::size_t(a)]-foot[std::size_t(b)])<=2)++crackReport().stage[3];
#endif
            if(gain<least || gain>most || std::abs(foot[std::size_t(a)]-foot[std::size_t(b)])>2)continue;
            // The plug's rows: sound rock five wide (the plug and a jamb either side). A thin wall is plugged right
            // through; a thicker one two deep at one end, and the rest of its tunnel may brush open floor of its own side.
            auto solid=[&](int n){for(int o=-2;o<=2;++o)if(!rock(a+dir*n+side*o))return false;return true;};
            const int ga=foot[std::size_t(a)],gb=foot[std::size_t(b)];
            auto loose=[&](int n,int from){
                const int g=ga+int(std::lround(float(gb-ga)*float(n)/float(length+1)));
                for(int o:{-2,-1,1,2}){const int i=a+dir*n+side*o;if(!rock(i) && !beside(i,g,from))return false;}
                return true;
            };
            bool fits[2]={true,true};   // plugged at the near end, at the far end
            if(length<=3){for(int n=1;n<=length;++n)if(!solid(n))fits[0]=fits[1]=false;}
            else for(int n=1;n<=length;++n) {
                if(n<=2?!solid(n):!loose(n,walked[std::size_t(b)]))fits[0]=false;
                if(n>length-2?!solid(n):!loose(n,walked[std::size_t(a)]))fits[1]=false;
            }
            if(!fits[0] && !fits[1])continue;
            const bool wish=(caverns::hash(s,a%W,a/W)>>5)&1u;
            ways.push_back({a,dir,side,length,gain,fits[0] && fits[1]?wish:fits[0]});
        }
    }
#ifdef NOVA_CRACK_DEBUG
    crackReport().candidates=int(ways.size());
#endif
    if(ways.empty())return;
    std::sort(ways.begin(),ways.end(),[](const Way &l,const Way &r){return l.gain!=r.gain?l.gain>r.gain:l.a<r.a;});
    auto clearOf=[&](int i)->bool{   // away from the floor's own places and its other cracked walls
        const int x=G.x0+i%W,y=G.y0+i/W;
        if(districts::square(x-ax,y-ay)<36*36)return false;
        if(districts::square(x-G.lairX,y-G.lairY)<(G.lairR+14)*(G.lairR+14))return false;
        if(poi::siteAt(G,x,y,5)>=0)return false;
        for(int c=0;c<G.camps;++c)if(districts::square(x-G.camp[c].x,y-G.camp[c].y)<26*26)return false;
        for(const auto &spot:G.spots)if((spot.kind==ReturnGate || spot.kind==Lift) && districts::square(x-spot.x,y-spot.y)<16*16)return false;
        for(int dy=-18;dy<=18;++dy)for(int dx=-18;dx<=18;++dx) {
            const int X=x+dx,Y=y+dy;
            if(G.inside(X,Y) && (G.art[std::size_t((Y-G.y0)*W+(X-G.x0))]&(ArtSeal|ArtHidden|ArtLow|ArtWaymark)))return false;
        }
        return true;
    };
    for(const Way &way:ways) {
        const int a=way.a,b=a+way.dir*(way.length+1);
        if(!clearOf(a) || !clearOf(b))continue;
        const int ga=foot[std::size_t(a)],gb=foot[std::size_t(b)];
        for(int n=1;n<=way.length;++n) {
            const int g=ga+int(std::lround(float(gb-ga)*float(n)/float(way.length+1)));
            const bool sealed=way.length<=3 || (way.nearEnd?n<=2:n>way.length-2);
            for(int o=-1;o<=1;++o) {
                const int i=a+way.dir*n+way.side*o;
                auto &c=G.cells[std::size_t(i)];
                if(c.flags&Open)continue;   // floor the tunnel brushes past stays as it is
                c.flags=Open;c.biome=G.cells[std::size_t(a)].biome;c.more=0;c.deco=0;c.water=-128;c.under=-128;
                c.ground=static_cast<signed char>(g);c.roof=static_cast<signed char>(g+5);
                G.art[std::size_t(i)]|=sealed?ArtSeal:ArtLow;
            }
        }
#ifdef NOVA_CRACK_DEBUG
        crackReport().made=1;crackReport().ax=G.x0+a%W;crackReport().ay=G.y0+a/W;crackReport().bx=G.x0+b%W;crackReport().by=G.y0+b/W;
        crackReport().length=way.length;crackReport().gain=way.gain;
#endif
        return;
    }
}
