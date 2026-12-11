// A finished natural shelf has a wall or shoulder at the back, a drop ahead,
// and a landing where the traveler can see the animal from its own elevation.
bool ledgeFacing(const Zone &zone,int x,int y,int &foot,float &yaw) {
    if(!sleepingShelf(zone,x,y,foot))return false;
    constexpr int directions[][2]={{1,0},{0,1},{-1,0},{0,-1},{1,1},{-1,1},{-1,-1},{1,-1}};
    int best=0;
    for(const auto &dir:directions) {
        const int dx=dir[0],dy=dir[1],span=dx && dy?23:32;
        const int front=openMountainColumn(zone,x+span*dx,y+span*dy);
        if(front<0 || foot-front<13)continue;
        const int rear=openMountainColumn(zone,x-span*dx,y-span*dy);
        const int flank=openMountainColumn(zone,x+span*dy,y-span*dx);
        const int other=openMountainColumn(zone,x-span*dy,y+span*dx);
        const int shoulder=(std::max)({rear,flank,other});
        if(shoulder<foot+6)continue;
        const int score=(foot-front)*2+(std::min)(24,shoulder-foot);
        if(score>best){best=score;yaw=float(std::atan2(float(-dx),float(dy))*57.2957795);}
    }
    return best!=0;
}

bool farFromTraffic(World &w,const Zone &zone,const std::vector<RoadReach> &roads,int x,int y) {
    // Settlement footprints are contained by their authoring region. Stay
    // inside our own region's surveyed interior regardless of neighbor loads.
    for(int coordinate:{x,y}) {
        const int local=coordinate%BlocksPerRegion;
        if(local<TownClearance+128 || local>=BlocksPerRegion-TownClearance-128)return false;
    }
    // A new traveler's first hours are spent well below dragon country.
    const double fromArrivalX=x-double(w.m_spawnPoint[0]),fromArrivalY=y-double(w.m_spawnPoint[1]);
    if(fromArrivalX*fromArrivalX+fromArrivalY*fromArrivalY<double(ArrivalClearance)*ArrivalClearance)return false;
    const int regionX=x/BlocksPerRegion,regionY=y/BlocksPerRegion;
    auto *region=w.getRegion(regionX,regionY);
    if(!region)return false;
    for(const auto &rec:region->m_records) {
        if(rec.kind!=Region::Record::SceneryCity)continue;
        const int cx=int(rec.center[0]),cy=int(rec.center[1]);
        const auto town=wollay::townPlan(rec.seed,cx,cy,rec.radius,w.m_livingGeography);
        if(!clearOfTown(x,y,cx,cy,(std::max)(int(rec.radius),town.extent+48)))return false;
    }
    if(w.m_livingGeography) {
        const auto crown=wollay::crownPlan(w.m_generationSeed,true);
        const auto local=wollay::crownLocal(crown,x,y);
        if(!clearOfTown(x,y,crown.cx,crown.cy,wollay::CrownWallRadius+32) ||
            wollay::pilgrimEdge(crown,local)<=TownClearance || voices::occupiesProcession(crown,x,y))return false;
        // Crown crossroads have settlements of their own and no city record.
        for(int ring=1;ring<=3;++ring)for(int sign:{-1,1}) {
            const int along=sign*ring*wollay::CrownRing;
            if(!clearOfTown(local.u,local.v,along,0,112) || !clearOfTown(local.u,local.v,0,along,112))return false;
        }
        for(int dx=-64;dx<=64;dx+=8)for(int dy=-64;dy<=64;dy+=8) {
            const auto surface=wollay::crownColumn(crown,x+dx,y+dy).ground;
            if(surface!=wollay::RoadSurface::Wild && surface!=wollay::RoadSurface::Shoulder)return false;
        }
    }
    for(const auto &road:roads)if(road.close(x,y))return false;
    // Old maps have no generated route polylines. Their finished paved blocks,
    // isolated houses and roof terraces must also stay outside the hunting range.
    const int u=x&255,v=y&255;
    if(!w.m_livingGeography && (u<78 || u>177 || v<78 || v>177))return false;
    for(int dx=-120;dx<=120;dx+=3)for(int dy=-120;dy<=120;dy+=3) {
        if(dx*dx+dy*dy>120*120 || unsigned(u+dx)>=256 || unsigned(v+dy)>=256)continue;
        if(zone.roadParcel(x+dx,y+dy))return false;
        const auto &column=zone.m_fields[(v+dy)*256+u+dx];
        for(int j=column.m_size-1;j>=0;--j) {
            const auto kind=column.m_blocks[j].blockType();
            if(kind==BlockAir || kind==BlockTree || kind==BlockLeaves)continue;
            if(kind==BlockRoad || column.m_blocks[j].isInterior())return false;
            break;
        }
    }
    return true;
}

Route aboveCliff(unsigned seed,int day,int time,float facing) {
    auto r=route(Dragon,seed,day,time);
    const float angle=facing*.01745329252f,c=std::cos(angle),s=std::sin(angle);
    return {c*r.x-s*r.y,s*r.x+c*r.y,r.z,facing+r.yaw};
}
bool clearWyrmCircuit(const Zone &zone,int x,int y,int nest,float facing) {
    const float a=facing*.01745329252f,c=std::cos(a),s=std::sin(a);
    for(float lift:{.35f,.65f,1.f})for(int sample=0;sample<18;++sample) {
        const float phase=sample*.34906585f;
        const float side=14.f*std::sin(phase),ahead=19.f+14.f*std::cos(phase);
        const int bx=int(std::floor(.5f+(side*c-ahead*s)*lift*lift))+x;
        const int by=int(std::floor(.5f+(side*s+ahead*c)*lift*lift))+y;
        const float feet=nest+(14.f+3.f*std::sin(phase))*lift;
        for(const auto &offset:{std::pair<int,int>{0,0},{-3,0},{3,0},{0,-3},{0,3}}) {
            const int wx=bx+offset.first,wy=by+offset.second;
            if(wx/256!=zone.m_position[0] || wy/256!=zone.m_position[1])return false;
            const auto &field=zone.m_fields[(wy&255)*256+(wx&255)];
            if(!field.m_size || flightFoot(field,nest)>feet+1.f)return false;
        }
    }
    return true;
}
