// The survey follows the same forward, bending valley that generated the land. Wider
// stretches offer optional side basins and discoveries beside the way to the next fire.
inline void expeditionStops(Grid &g,const std::vector<int> &height,const std::vector<unsigned char> &seen) {
    if(g.landCover.empty())return;
    const int dir=g.lairY<0?-1:1;
    const auto &section=countrySection(g.look);
    const int arrivalY=g.top?grand_stair::yAt(g.north,grand_stair::Foot+4):36;
    std::vector<int> candidates;
    for(int j=4;j<g.h-4;j+=4)for(int i=4;i<g.w-4;i+=4) {
        int k=j*g.w+i;
        const auto &c=g.cells[k];
        if(!seen[k] || height[k]!=c.ground || c.water>c.ground || c.roof-c.ground<5)continue;
        const int x=g.x0+i,y=g.y0+j;
        if((i%12==4) && (j%12==4))g.landings.push_back({short(x),short(y),short(height[k])});
        if(c.more&Haven || c.flags&Lair || (std::abs(x)<60 && std::abs(y)<110))continue;
        if(!seen[k-1] || !seen[k+1] || !seen[k-g.w] || !seen[k+g.w])continue;
        candidates.push_back(k);
    }
    for(int i=0;i<10;++i) {
        const float t=(i+.76f)/10.9f;
        const int shoulder=(i%3==1?1:i%3==2?-1:0)*int(countryBay(section,t)*.37f);
        const int gx=int(std::lround(countrySpine(g,section,t)))+shoulder;
        const int gy=arrivalY+int(std::lround((g.lairY-arrivalY)*t));
        int best=-1,score=INT_MAX;
        for(int k:candidates) {
            int x=g.x0+k%g.w,y=g.y0+k/g.w;
            if(std::any_of(g.journey.begin(),g.journey.end(),[&](const JourneyStop &s){
                const int dx=x-s.x,dy=y-s.y;return dx*dx+dy*dy<32*32;}))continue;
            const int beyond=std::max(0,(gy-y)*dir);
            const int d=(x-gx)*(x-gx)+(y-gy)*(y-gy)*3+beyond*beyond;
            if(d<score){score=d;best=k;}
        }
        if(best>=0)g.journey.push_back({short(g.x0+best%g.w),short(g.y0+best/g.w),static_cast<unsigned char>(i)});
    }
}
// Connected traversable bearings between the camps. The cached path keeps only a sample
// every twelve paces. No terrain search runs from the renderer or while a traveler moves.
inline void expeditionTrail(Grid &g,int start,const std::vector<int> &height,const std::vector<unsigned char> &seen) {
    if(g.journey.empty())return;
    const int w=g.w,count=int(g.cells.size()),offset[]={-1,1,-w,w,-w-1,-w+1,w-1,w+1};
    if(!seen[start])for(int dy=-3;dy<=3;++dy)for(int dx=-3;dx<=3;++dx)if(seen[start+dy*w+dx]){
        start+=dy*w+dx;dy=4;break;
    }
    std::vector<int> cost(count,INT_MAX);
    std::vector<unsigned char> back(count);
    std::vector<int> visited;
    using Node=std::pair<int,int>;
    for(int n=0;n<=int(g.journey.size());++n) {
        g.legs.emplace_back();auto &leg=g.legs.back();
        const int x=n<int(g.journey.size())?g.journey[n].x:g.lairX;
        const int y=n<int(g.journey.size())?g.journey[n].y:g.lairY;
        const int goal=(y-g.y0)*w+x-g.x0;
        const int gx=goal%w,gy=goal/w;
        auto heuristic=[&](int i){
            const int dx=std::abs(i%w-gx),dy=std::abs(i/w-gy);return 10*std::max(dx,dy)+4*std::min(dx,dy);
        };
        std::priority_queue<Node,std::vector<Node>,std::greater<Node>> open;
        cost[start]=0;visited.push_back(start);open.emplace(heuristic(start),start);
        while(!open.empty()) {
            const auto top=open.top();open.pop();const int i=top.second;
            if(i==goal)break;
            if(top.first!=cost[i]+heuristic(i))continue;
            for(int d=0;d<8;++d) {
                const int j=i+offset[d];
                if(j<0 || j>=count || std::abs(i%w-j%w)>1 || !seen[j] || std::abs(height[j]-height[i])>1)continue;
                if(d>=4) {
                    // Both orthogonal shoulders must join the same tread. Never round a blind solid corner.
                    const int a=i+(j%w-i%w),b=j-(j%w-i%w);
                    if(!seen[a] || !seen[b] || std::abs(height[a]-height[i])>1 || std::abs(height[b]-height[i])>1 ||
                       std::abs(height[a]-height[j])>1 || std::abs(height[b]-height[j])>1)continue;
                }
                const int distance=cost[i]+(d<4?10:14);
                if(distance>=cost[j])continue;
                if(cost[j]==INT_MAX)visited.push_back(j);
                cost[j]=distance;back[j]=static_cast<unsigned char>(d);
                open.emplace(distance+heuristic(j),j);
            }
        }
        if(cost[goal]<INT_MAX) {
            leg.tenths=cost[goal];
            int last=-150;
            for(int i=goal;;i-=offset[back[i]]) {
                if(i==start || i==goal || last-cost[i]>=120) {
                    leg.turns.push_back({short(g.x0+i%w),short(g.y0+i/w),short(height[i])});last=cost[i];
                }
                if(i==start)break;
            }
            std::reverse(leg.turns.begin(),leg.turns.end());
        }
        for(int i:visited)cost[i]=INT_MAX;visited.clear();start=goal;
    }
}
inline int fieldKitIndex(const Grid &g,int reach) {
    if(reach<0 || reach>=int(g.legs.size()) || (reach!=2 && reach!=5 && reach!=8))return -1;
    const auto &turns=g.legs[reach].turns;
    const int end=int(turns.size())-1;
    auto dryApproach=[&](int i){
        const auto &t=turns[i];const auto &c=g.at(t.x,t.y);
        return t.h==c.ground && c.water<=c.ground && !(c.flags&Lair) && c.roof-c.ground>4;
    };
    for(int i=end-3;i>0;--i)if(dryApproach(i))return i;
    // A short reach may have only one or two intermediate turns. Reserve a dry
    // approach here too, leaving both survey fires and their interaction radii clear.
    for(int i=end-1;i>0 && i>=end-2;--i)if(dryApproach(i)){
        const auto &t=turns[i];
        if(districts::square(t.x-turns.front().x,t.y-turns.front().y)>=36 &&
           districts::square(t.x-turns.back().x,t.y-turns.back().y)>=36)return i;
    }
    return -1;
}
struct Vault {
    int x=0,y=0,h=0,dir=1,apron=0; // town-relative, before adding the town's base height
    int footX=0,footY=0,footH=0,run=0;
    bool onward=false,valid=false;
};
inline Vault expeditionVault(const Grid &g,int mirror,const Grid *below,int pitch) {
    Vault v;if(g.journey.empty())return v;
    v.valid=true;v.x=mirror*g.lairX;v.dir=g.lairY<0?-1:1;
    v.apron=std::max(11,std::min(25,g.lairR-7));
    v.y=g.lairY+v.dir*v.apron;v.h=g.at(g.lairX,g.lairY).ground;
    if(!below)return v;
    const int headX=v.x+12,headY=v.y+v.dir*10;
    int best=INT_MAX;
    for(const auto &a:below->landings) {
        const int dx=-mirror*a.x-headX,run=(headY-a.y)*v.dir,drop=v.h+pitch-a.h;
        if(drop<1 || run<drop+4 || std::abs(dx)*2>run)continue;
        const int score=(run-drop)*(run-drop)+dx*dx*2;
        if(score>=best)continue;
        best=score;v.footX=headX+dx;v.footY=a.y;v.footH=a.h-pitch;v.run=run;v.onward=true;
    }
    return v;
}
inline int stairCenter(const Vault &v,int t){return v.x+12+int(std::lround(float(v.footX-v.x-12)*t/v.run));}
inline int stairLevel(const Vault &v,int t){return v.h-(v.h-v.footH)*t/v.run;}
