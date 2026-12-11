// Walk the generated voxel fields with a standing body. The scored first step
// is the end of the real entry stair on floor one, or the ordinary unlocked
// sleeve landing on later floors. Artificially closing one cut at a time tests
// two independent pedestrian choices without claiming either trip was played.
static bool mineStairWalk(int cx,int cy,int recordSeed,float radius) {
    auto world=std::make_unique<World>(nullptr,false);auto &w=*world;
    w.m_livingGeography=true;w.m_generationSeed=6618;w.m_name="under-the-street";
    Region::Record r{};r.kind=Region::Record::SceneryCity;r.center={cx,cy};r.height=135;r.radius=radius;r.level=1;r.seed=recordSeed;
    const bool north=mine_country::northernTown(cy);
    const int low=north?-49:-mine_country::south,high=north?mine_country::north:underway::north;
    const int ex=mine_country::width,wide=2*ex+1,rows=high-low+1;
    for(int zy=(cy+low)/256;zy<=(cy+high)/256;++zy)
        for(int zx=(cx-ex)/256;zx<=(cx+ex)/256;++zx){
            auto *&region=w.m_regions[zx/64][zy/64];
            if(!region)region=new Region;
            auto *z=new Zone;z->m_position={zx,zy};region->m_zones[zx%64][zy%64]=z;
            town_depths::build(w,*z,r);
        }
    auto &home=*w.zone(cx/256,cy/256);
    town_depths::populate(w,home,r);
    for(int f:{0,home.m_depthPlan.count-1}){
        const int dir=f%2?-1:1,theme=home.m_depthPlan.themes[f];
        const auto key=caverns::hash(caverns::hash(unsigned(cx),cy,home.m_depthPlan.salt),f,theme);
        auto p=caverns::plan(key,theme,f<6 || !(key&1)?theme:6+int((key>>12)%4));
        p.countryNorth=north;
        const auto &land=mine_country::country(key,theme,north);
        const auto den=land.keeper();
        const int bed=home.m_depthGrade-caverns::toe-f*caverns::pitch;
        const int sx=f?-49:18,sy=f?36:3;
        auto at=[&](int x,int y){return (y-low)*wide+x+ex;};
        bool realKeeper=false;
        for(const auto *s:home.m_spawns)if(s && town_depths::townSentinel(s->questZone[2]) && town_depths::floorOf(s->questZone[2])==f)
            realKeeper=int(s->position[0])==cx+dir*den.x && int(s->position[1])==cy+den.y && s->spawnRadius<=35;
        if(!realKeeper)return false;
        int blockedRay=0;
        for(int step=1;step<100;++step){
            const int x=sx+(den.x-sx)*step/100,y=sy+(den.y-sy)*step/100;
            const int wx=cx+dir*x,wy=cy+y;
            const int h=bed+2+(caverns::townColumn(p,den.x,den.y).ground*step)/100;
            if(w.getBlock(wx,wy,h,w.zone(wx/256,wy/256)).isSolid())++blockedRay;
        }
        if(blockedRay<5)return false;
        for(int race:{RaceGoblinMale,RaceHumanMale,RaceOrcMale}){
            Spawn body;fillAppearance(race,body.appearance,nullptr);
            const int head=int(std::ceil(body.appearance.size[2]+.08f));
            const int halfX=int(std::floor(.5f+body.appearance.size[0]*.5f));
            const int halfY=int(std::floor(.5f+body.appearance.size[1]*.5f));
            std::vector<int> heights(wide*rows,-99999);
            for(int y=low;y<=high;++y)for(int x=-ex;x<=ex;++x){
                const auto c=caverns::townColumn(p,x,y);
                if(!c.open || c.water>c.ground || c.roof-c.ground<=head)continue;
                const int h=bed+c.ground;
                const int centerX=cx+dir*x,centerY=cy+y;
                if(!w.getBlock(centerX,centerY,h,w.zone(centerX/256,centerY/256)).isSolid())continue;
                for(int foot=h;foot<=h+1;++foot){
                  bool clear=true,support=false;
                  for(int dy=-halfY;dy<=halfY && clear;++dy)for(int dx=-halfX;dx<=halfX && clear;++dx){
                    const int wx=cx+dir*x+dx,wy=cy+y+dy;
                    auto *z=w.zone(wx/256,wy/256);
                    if(!z){clear=false;break;}
                    support|=w.getBlock(wx,wy,foot,z).isSolid();
                    for(int j=1;j<=head;++j)if(w.getBlock(wx,wy,foot+j,z).blockType()!=BlockAir){clear=false;break;}
                  }
                  if(clear && support){heights[at(x,y)]=foot;break;}
                }
            }
            for(int closure:{-1,1}){
                std::queue<std::pair<int,int>> next;std::vector<int> dist(heights.size(),-1);
                next.emplace(sx,sy);dist[at(sx,sy)]=0;
                while(!next.empty()){
                    auto [x,y]=next.front();next.pop();
                    for(auto delta:{std::pair<int,int>{-1,0},{1,0},{0,-1},{0,1}}){
                        const int u=x+delta.first,v=y+delta.second;
                        if(u< -ex || u>ex || v<low || v>high || (land.depthY(v)==44 && u*closure>0))continue;
                        int i=at(u,v);
                        if(dist[i]>=0 || heights[i]==-99999 || std::abs(heights[i]-heights[at(x,y)])>1)continue;
                        dist[i]=dist[at(x,y)]+1;next.emplace(u,v);
                    }
                }
                const int length=dist[at(den.x,den.y)];
                std::printf("Mine %d,%d radius %.0f floor %d/%d family %d race %d closed branch %+d: stair to actual keeper %d blocks, %d sight samples in rock.\n",
                    cx,cy,radius,f+1,home.m_depthPlan.count,theme,race,closure,length,blockedRay);
                if(length<160 || dist[at(-37,16)]<0 || dist[at(49,-36)]<0)return false;
            }
        }
    }
    return true;
}
