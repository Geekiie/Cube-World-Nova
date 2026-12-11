// Included by CavernLandscape.inl inside caverns::landscape, before build().
// 2.2.8 underground ferry: on a Stillwater land (revision-7 town floors) the
// punt no longer shuttles across the old cup's sluice. It crosses the floor's
// great lake from a pier near the way in to a landing on the far shore, where
// travellers have pitched a small camp. The route is a pure function of the
// finished grid (client and server build the same one). A land whose water has
// no clear straight crossing gets no ferry.
#define NOVA_FERRY_ROUTE 1
// Cell::more bits: the channel and the piers; the far landing's camp ground.
enum : unsigned char {Ferry=32,Landing=64};
namespace ferry {
constexpr int HalfLength=8;   // the punt's half length, with a block of slack
constexpr int Beam=5;         // carved half width of the channel
constexpr int Pier=5;         // a pier runs this far out from the shore
constexpr int Headroom=11;    // clear blocks over the water for the hull and its riders
}
inline void ferryRoute(Grid &G,int hubX,int hubY) {
    G.ferry=false;
    const int W=G.w,H=G.h,N=W*H;
    if(W<=0 || H<=0 || int(G.cells.size())!=N)return;
    auto X=[&](int i){return G.x0+i%W;};
    auto Y=[&](int i){return G.y0+i/W;};
    auto id=[&](int x,int y){return (y-G.y0)*W+(x-G.x0);};
    auto cell=[&](int i)->Cell &{return G.cells[std::size_t(i)];};
    // 1. The largest standing water body (4-connected wet cells at one level).
    std::vector<int> label(std::size_t(N),-1),queue;
    int best=-1,bestCount=0,count=0;signed char lv=0;
    for(int i=0;i<N;++i) {
        const auto &c=cell(i);
        if(!(c.flags&Open) || !(c.flags&Wet) || (c.flags&Kept) || label[std::size_t(i)]>=0)continue;
        const int comp=count++;
        queue.assign(1,i);label[std::size_t(i)]=comp;
        for(std::size_t q=0;q<queue.size();++q) {
            const int k=queue[q],kx=k%W,ky=k/W;
            const int next[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
            for(const auto &d:next) {
                const int nx=kx+d[0],ny=ky+d[1];
                if(nx<0 || ny<0 || nx>=W || ny>=H)continue;
                const int j=ny*W+nx;
                const auto &n=cell(j);
                if(label[std::size_t(j)]>=0 || !(n.flags&Open) || !(n.flags&Wet) || (n.flags&Kept) || n.water!=c.water)continue;
                label[std::size_t(j)]=comp;queue.push_back(j);
            }
        }
        if(int(queue.size())>bestCount){bestCount=int(queue.size());best=comp;lv=c.water;}
    }
    if(best<0 || bestCount<1500)return;
    // The channel never goes below the lowest ground already in its row (the rock
    // between stacked floors is kept as the land was made).
    std::vector<int> rowMin(std::size_t(H),127);
    for(int i=0;i<N;++i)if(cell(i).flags&Open)rowMin[std::size_t(i/W)]=std::min<int>(rowMin[std::size_t(i/W)],cell(i).ground);
    // 2. Cells the channel may use: the lake itself and its low beaches, under a high roof,
    // clear of the settlement, the camps, the kept columns and the keeper's den.
    std::vector<unsigned char> ok(std::size_t(N),0);
    std::vector<float> clear(std::size_t(N),0.f);
    for(int i=0;i<N;++i) {
        const auto &c=cell(i);
        if(!(c.flags&Open) || (c.flags&(Kept|Pad|Tunnel|Lair)) || (c.more&(Town|Street|Rail|Camp)))continue;
        if(c.roof<lv+ferry::Headroom)continue;
        if((c.flags&Wet) ? label[std::size_t(i)]==best : ((c.flags&Shore) && c.ground>=lv+1 && c.ground<=lv+3))ok[std::size_t(i)]=1;
        clear[std::size_t(i)]=ok[std::size_t(i)]?1e6f:0.f;
    }
    chamfer(clear,W,H);
    const int keeperGap=std::max(G.territory,G.lairR+30)+16;
    auto farFromKeeper=[&](int x,int y){return districts::square(x-G.lairX,y-G.lairY)>(long long)keeperGap*keeperGap;};
    // 3. Landing places: dry beach cells of this lake, one in each 12-block square.
    struct Shoreline {int x,y;};
    std::vector<Shoreline> landings;
    {
        const int bw=(W+11)/12,bh=(H+11)/12;
        std::vector<unsigned char> taken(std::size_t(bw*bh),0);
        for(int i=0;i<N;++i) {
            const auto &c=cell(i);
            if(!(c.flags&Open) || (c.flags&(Wet|Kept|Pad|Tunnel|Lair)) || (c.more&(Town|Street|Rail|Camp)))continue;
            if(!(c.flags&Shore) || c.ground<lv+1 || c.ground>lv+2 || c.roof-c.ground<8)continue;
            const int x=i%W,y=i/W;
            if(x<8 || y<8 || x>=W-8 || y>=H-8)continue;
            const int b=(y/12)*bw+x/12;
            if(taken[std::size_t(b)])continue;
            bool lake=false;
            for(int j:{i-1,i+1,i-W,i+W})if((cell(j).flags&Wet) && label[std::size_t(j)]==best)lake=true;
            if(!lake || !farFromKeeper(X(i),Y(i)))continue;
            taken[std::size_t(b)]=1;landings.push_back({X(i),Y(i)});
        }
        // Keep the search bounded on a very large lake.
        if(landings.size()>180) {
            std::vector<Shoreline> thin;
            const std::size_t stride=(landings.size()+179)/180;
            for(std::size_t n=0;n<landings.size();n+=stride)thin.push_back(landings[n]);
            landings.swap(thin);
        }
    }
    if(landings.size()<2)return;
    auto pierFits=[&](float ax,float ay,float ux,float uy) {
        for(int t=-1;t<=ferry::Pier;++t)for(int s=-2;s<=2;++s) {
            const int x=int(std::lround(ax+ux*float(t)-uy*float(s))),y=int(std::lround(ay+uy*float(t)+ux*float(s)));
            if(!G.inside(x,y))return false;
            const auto &c=G.at(x,y);
            if(!(c.flags&Open) || (c.flags&(Kept|Lair|Tunnel)) || (c.more&(Town|Street|Rail|Camp)) || c.roof<lv+ferry::Headroom-2)return false;
        }
        return true;
    };
    // 4. The longest clear straight crossing, preferring one that starts near the way
    // in and ends in another part of the land (a different habitat if it can).
    float bestScore=-1e9f;int pick[2]={-1,-1};
    for(std::size_t a=0;a<landings.size();++a)for(std::size_t b=a+1;b<landings.size();++b) {
        const float dx=float(landings[b].x-landings[a].x),dy=float(landings[b].y-landings[a].y);
        const float L=std::sqrt(dx*dx+dy*dy);
        if(L<70.f || L>300.f)continue;
        const float ux=dx/L,uy=dy/L;
        const float da=std::hypot(float(landings[a].x-hubX),float(landings[a].y-hubY));
        const float db=std::hypot(float(landings[b].x-hubX),float(landings[b].y-hubY));
        const float nearD=std::min(da,db),farD=std::max(da,db);
        const bool habitat=G.at(landings[a].x,landings[a].y).biome!=G.at(landings[b].x,landings[b].y).biome;
        const float score=L*.6f+farD*.3f-nearD+(habitat?45.f:0.f);
        if(score<=bestScore)continue;
        bool fits=true;
        for(int t=ferry::Pier;t<=int(L)-ferry::Pier && fits;++t) {
            const int x=int(std::lround(float(landings[a].x)+ux*float(t))),y=int(std::lround(float(landings[a].y)+uy*float(t)));
            if(!G.inside(x,y) || clear[std::size_t(id(x,y))]<float(ferry::Beam)+.5f)fits=false;
        }
        if(!fits || !pierFits(float(landings[a].x),float(landings[a].y),ux,uy) ||
           !pierFits(float(landings[b].x),float(landings[b].y),-ux,-uy))continue;
        bestScore=score;pick[0]=int(a);pick[1]=int(b);
    }
    if(pick[0]<0)return;
    // The home pier is the one nearer the way in.
    Shoreline A=landings[std::size_t(pick[0])],B=landings[std::size_t(pick[1])];
    if(std::hypot(float(A.x-hubX),float(A.y-hubY))>std::hypot(float(B.x-hubX),float(B.y-hubY)))std::swap(A,B);
    const float dx=float(B.x-A.x),dy=float(B.y-A.y),L=std::sqrt(dx*dx+dy*dy),ux=dx/L,uy=dy/L;
    // 5. Carve: a deep channel the whole way, piers flush with the water at both ends.
    const int minX=std::min(A.x,B.x)-ferry::Beam-3,maxX=std::max(A.x,B.x)+ferry::Beam+3;
    const int minY=std::min(A.y,B.y)-ferry::Beam-3,maxY=std::max(A.y,B.y)+ferry::Beam+3;
    std::vector<int> carved;
    for(int y=minY;y<=maxY;++y)for(int x=minX;x<=maxX;++x) {
        if(!G.inside(x,y))continue;
        const int i=id(x,y);
        const float rx=float(x-A.x),ry=float(y-A.y);
        const float t=rx*ux+ry*uy,s=std::fabs(-rx*uy+ry*ux);
        auto &c=cell(i);
        if(t>=float(ferry::Pier)+.5f && t<=L-float(ferry::Pier)-.5f && s<=float(ferry::Beam) && ok[std::size_t(i)]) {
            const int bed=std::max<int>(lv-3,rowMin[std::size_t(i/W)]);
            c.ground=static_cast<signed char>(std::min<int>(c.ground,std::min<int>(lv-1,bed)));
            c.water=lv;
            c.flags=static_cast<unsigned char>((c.flags|Wet)&~Shore);
            c.more|=Ferry;
            carved.push_back(i);
        }
    }
    auto pier=[&](float ax,float ay,float px,float py) {
        for(int t=-1;t<=ferry::Pier;++t)for(int s=-2;s<=2;++s) {
            const int x=int(std::lround(ax+px*float(t)-py*float(s))),y=int(std::lround(ay+py*float(t)+px*float(s)));
            if(!G.inside(x,y))continue;
            auto &c=cell(id(x,y));
            c.ground=lv;c.water=-128;
            c.flags=static_cast<unsigned char>((c.flags|Pad)&~Wet);
            c.more|=Ferry;
        }
    };
    pier(float(A.x),float(A.y),ux,uy);
    pier(float(B.x),float(B.y),-ux,-uy);
    // Dry ground beside the newly cut water is shore.
    for(int i:carved) {
        const int x=X(i),y=Y(i);
        for(int oy=-2;oy<=2;++oy)for(int ox=-2;ox<=2;++ox) {
            if(!G.inside(x+ox,y+oy))continue;
            auto &n=cell(id(x+ox,y+oy));
            if((n.flags&Open) && !(n.flags&(Wet|Kept)))n.flags|=Shore;
        }
    }
    // Nothing stands in the channel or on the piers.
    auto inWay=[&](int x,int y,int r) {
        const float rx=float(x-A.x),ry=float(y-A.y);
        const float t=rx*ux+ry*uy,s=std::fabs(-rx*uy+ry*ux);
        return t>=-2.f-float(r) && t<=L+2.f+float(r) && s<=float(ferry::Beam+r+1);
    };
    G.marks.erase(std::remove_if(G.marks.begin(),G.marks.end(),[&](const Mark &m){
        return inWay(m.x,m.y,std::max<int>(m.radius,m.stalk)+2);}),G.marks.end());
    auto good=[&](int x,int y,int level,int head) {
        if(!G.inside(x,y))return false;
        const auto &c=G.at(x,y);
        return (c.flags&Open) && !(c.flags&(Wet|Kept|Lair|Tunnel)) && !(c.more&(Town|Street|Rail|Camp|Ferry)) &&
               std::abs(c.ground-level)<=1 && c.roof-c.ground>=head && !inWay(x,y,0);
    };
    auto lamp=[&](int x,int y) {
        if(!G.inside(x,y))return;
        const auto &c=G.at(x,y);
        Mark m;m.kind=LampPost;m.x=short(x);m.y=short(y);m.ground=c.ground;
        m.top=static_cast<signed char>(c.ground+4);m.light=true;m.lx=m.x;m.ly=m.y;m.lz=m.top;
        G.marks.push_back(m);
    };
    // A lamp at the outer corner of each pier, where the punt ties up.
    for(int end=0;end<2;++end) {
        const float ax=float(end?B.x:A.x),ay=float(end?B.y:A.y),px=end?-ux:ux,py=end?-uy:uy;
        const int x=int(std::lround(ax+px*float(ferry::Pier)+py*2.f)),y=int(std::lround(ay+py*float(ferry::Pier)-px*2.f));
        lamp(x,y);
    }
    // The far landing: a travellers' camp a few blocks up the beach.
    {
        int fx=int(std::lround(float(B.x)+ux*8.f)),fy=int(std::lround(float(B.y)+uy*8.f));
        int level=G.inside(fx,fy)?G.at(fx,fy).ground:0;
        for(int back=8;back<=16 && !good(fx,fy,level,8);back+=2) {
            fx=int(std::lround(float(B.x)+ux*float(back)));fy=int(std::lround(float(B.y)+uy*float(back)));
            level=G.inside(fx,fy)?G.at(fx,fy).ground:0;
        }
        if(good(fx,fy,level,8)) {
            for(int oy=-6;oy<=6;++oy)for(int ox=-6;ox<=6;++ox) {
                if(ox*ox+oy*oy>36 || !G.inside(fx+ox,fy+oy))continue;
                auto &n=cell(id(fx+ox,fy+oy));
                if((n.flags&Open) && !(n.flags&(Wet|Kept|Lair)) && !(n.more&(Town|Street|Camp|Ferry)))n.more|=Landing;
            }
            const unsigned h=hash(G.seed^0xfe77u,fx,fy);
            auto place=[&](unsigned char kindOf,int x,int y,int hx,int hy,int height,int look,bool light) {
                if(!good(x,y,level,height+3))return;
                for(const auto &o:G.marks) {
                    const int r=o.radius+hx+1;
                    if(districts::square(o.x-x,o.y-y)<r*r)return;
                }
                const auto &c=G.at(x,y);
                Mark m;m.kind=kindOf;m.x=short(x);m.y=short(y);m.radius=static_cast<unsigned char>(hx);
                m.stalk=static_cast<unsigned char>(hy);m.style=static_cast<unsigned char>(look);
                m.ground=c.ground;m.top=static_cast<signed char>(c.ground+height);m.light=light;m.lx=m.x;m.ly=m.y;
                m.lz=short(c.ground+std::max(2,height-1));
                G.marks.push_back(m);
            };
            const int px=int(std::lround(-uy*4.f)),py=int(std::lround(ux*4.f));
            const int bx=int(std::lround(ux*3.f)),by=int(std::lround(uy*3.f));
            const bool along=std::fabs(ux)>std::fabs(uy);
            place(Fire,fx,fy,1,1,1,1,true);   // 2.2.9: a hearth under an Alpha campfire (TownDepths)
            place(Tent,fx+px+bx,fy+py+by,along?1:2,along?2:1,3,int(h%3u),false);
            place(Tent,fx-px+bx,fy-py+by,along?1:2,along?2:1,3,int((h>>3)%3u),false);
            place(Crate,fx-px/2-bx,fy-py/2-by,0,0,2,1,false);
            place(Crate,fx+px/2-bx,fy+py/2-by,0,0,1,0,false);
        }
    }
    // A worn trail from the way in down to the home pier.
    {
        const int sx=hubX,sy=hubY,ex=int(std::lround(float(A.x)-ux*2.f)),ey=int(std::lround(float(A.y)-uy*2.f));
        const float tx=float(ex-sx),ty=float(ey-sy),length=std::sqrt(tx*tx+ty*ty);
        const int steps=int(length);
        for(int t=0;t<=steps;++t) {
            const float u=steps?float(t)/float(steps):0.f;
            const float sway=3.f*std::sin(u*6.28318f+float(sx&7));
            const int px=sx+int(tx*u-ty/std::max(1.f,length)*sway),py=sy+int(ty*u+tx/std::max(1.f,length)*sway);
            for(int oy=-1;oy<=1;++oy)for(int ox=-1;ox<=1;++ox) {
                if(!G.inside(px+ox,py+oy))continue;
                auto &c=cell(id(px+ox,py+oy));
                if(!(c.flags&Open) || (c.flags&(Wet|Kept|Lair)) || (c.more&(Town|Camp|Ferry)))continue;
                c.more|=Trail;
            }
        }
    }
    G.ferry=true;G.ferryWater=lv;
    const float stop=float(ferry::Pier+ferry::HalfLength);
    G.ferryA[0]=short(std::lround(float(A.x)+ux*stop));G.ferryA[1]=short(std::lround(float(A.y)+uy*stop));
    G.ferryB[0]=short(std::lround(float(B.x)-ux*stop));G.ferryB[1]=short(std::lround(float(B.y)-uy*stop));
}
