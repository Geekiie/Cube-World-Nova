// Outlying ruins: the four old cultures built more than their courts on the
// Crown procession. In confluence worlds (m_marketTerritories >= 5) a rare
// wild zone holds a weathered fragment of one culture's masonry, half sunk
// into the ground with fallen courses around it. It carries no station,
// relic, guard or text: an unexplained sight in ordinary country.
// Included by WollayOldVoices.cpp inside its anonymous namespace.

constexpr unsigned OutlierOneIn=900; // one wild zone in 900 before the site filters: about two per region
constexpr int OutlierReach=31;

struct Outlier { bool valid=false; int culture=0,cx=0,cy=0,flip=1,swap=0,standing=0; unsigned key=0; };

Outlier outlierSite(World &w,const Zone &z) {
    Outlier o;
    if(!w.m_livingGeography || w.m_marketTerritories<5 || z.cell.kind!=Region::Cell::StructureNone)return o;
    const int zx=z.m_position[0],zy=z.m_position[1];
    const unsigned key=wollay::landHash(unsigned(w.m_generationSeed)^0x4f555452u,zx,zy);
    if(key%OutlierOneIn)return o;
    o.key=wollay::landHash(key,zx+7,zy-3);
    o.culture=int((o.key>>3)%4u);
    // Keep the whole fragment inside this zone so no neighbour has to agree on it.
    o.cx=zx*256+128+int((o.key>>6)%61u)-30;o.cy=zy*256+128+int((o.key>>12)%61u)-30;
    o.flip=(o.key>>18)&1?1:-1;o.swap=int((o.key>>19)&1);
    o.standing=int((o.key>>20)%4u);
    if(wollay::crownCivicGround(o.cx,o.cy) || w.recordInfluence(o.cx,o.cy)>0.f ||
       w.roadNetworkDistance(o.cx,o.cy)<1.2f || 1.f-w.riverDistance(o.cx,o.cy,nullptr)*50.f>-.6f)return o;
    float low=1e9f,high=-1e9f;
    for(int dx=-OutlierReach;dx<=OutlierReach;dx+=OutlierReach)for(int dy=-OutlierReach;dy<=OutlierReach;dy+=OutlierReach) {
        const float h=w.terrainHeight(o.cx+dx,o.cy+dy,nullptr);
        low=(std::min)(low,h);high=(std::max)(high,h);
    }
    o.valid=low>4.f && high-low<=9.f;
    return o;
}

// Ground surface under open sky, or -1 where water, paving or a building lies there.
int outlierFloor(World &w,Zone &z,int x,int y) {
    auto *f=w.getField(x,y,&z);if(!f)return -1;
    for(int h=f->m_baseZ+f->m_size-1;h>=f->m_baseZ;--h) {
        const Block b=w.getBlock(x,y,h,&z);const int t=b.blockType();
        if(t==BlockAir || t==BlockLeaves || t==BlockTree)continue;
        if(t==BlockWater || t==BlockWet || t==BlockRoad || t==BlockBuilding || b.isInterior())return -1;
        return h;
    }
    return -1;
}

void outlier(World &w,Zone &z) {
    const auto o=outlierSite(w,z);
    if(!o.valid)return;
    const int k=o.culture;
    auto local=[&](int u,int v){return WardPoint{o.cx+(o.swap?v:u)*o.flip,o.cy+(o.swap?u:v)};};
    // A built-over or flooded footprint is left alone entirely.
    int blocked=0;
    for(int u=-29;u<=29;u+=4)for(int v=-23;v<=23;v+=4) {
        const auto q=local(u,v);
        if(outlierFloor(w,z,q.u,q.v)<0 && ++blocked>3)return;
    }
    // One corner of the old hall still stands; the far side has fallen to its footings.
    // Stones are gathered first and only those still joined to the ground are
    // placed: a lost course must not leave a block hanging in the air.
    struct Course { int h=0; Color c; };
    constexpr int Wide=59,Deep=47;
    std::vector<int> grounds(size_t(Wide*Deep),-1);
    std::vector<std::vector<Course>> columns(size_t(Wide*Deep));
    const int su=o.standing&1?18:-18,sv=o.standing&2?14:-14;
    for(int u=-29;u<=29;++u)for(int v=-23;v<=23;++v) {
        const auto q=local(u,v);
        if(q.u/256!=z.m_position[0] || q.v/256!=z.m_position[1])continue;
        const int ground=outlierFloor(w,z,q.u,q.v);if(ground<0)continue;
        const size_t cell=size_t((u+29)*Deep+v+23);
        grounds[cell]=ground;
        const int reach=(std::abs(u-su)+std::abs(v-sv))/3;
        const int ceiling=(std::max)(2,(k==Giants?24:12)-reach);
        const int sink=1+int(wollay::landHash(o.key,u/5,v/5)%3u);
        for(int j=1;j<=23;++j) {
            Stone s=dressedStone(k,u,v,j);
            if(s==Empty || j>ceiling)continue;
            const unsigned grain=wollay::landHash(o.key^0x9e37u,u*31+v,j);
            // Higher courses have lost more of their stones; glow stones went dark long ago.
            if(int(grain%100u)<12+j*3)continue;
            if(s==Glow)s=grain&64u?Metal:Blockwork;
            Color c=palette[k][s-1];
            const int moss=(std::max)(0,6-j)*int(grain%5u);
            const int age=-int(grain%18u);
            c=Color(static_cast<unsigned char>(std::clamp(int(c[0])+age-moss,0,255)),
                    static_cast<unsigned char>(std::clamp(int(c[1])+age+moss,0,255)),
                    static_cast<unsigned char>(std::clamp(int(c[2])+age-moss,0,255)));
            const int h=ground-sink+j;
            if(h<=ground)continue;
            columns[cell].push_back({h,c});
        }
    }
    auto stoneAt=[&](int a,int b,int h)->int {
        if(a<0 || a>=Wide || b<0 || b>=Deep)return -1;
        const auto &col=columns[size_t(a*Deep+b)];
        for(size_t i=0;i<col.size();++i)if(col[i].h==h)return int(i);
        return -1;
    };
    std::vector<std::vector<char>> held(columns.size());
    std::vector<std::array<int,3>> open;
    for(int a=0;a<Wide;++a)for(int b=0;b<Deep;++b) {
        const size_t cell=size_t(a*Deep+b);
        held[cell].assign(columns[cell].size(),0);
        for(size_t i=0;i<columns[cell].size();++i) {
            const int h=columns[cell][i].h;
            bool rests=h-1<=grounds[cell];
            for(int d=0;d<4 && !rests;++d) {
                const int na=a+(d==0)-(d==1),nb=b+(d==2)-(d==3);
                rests=na>=0 && na<Wide && nb>=0 && nb<Deep && grounds[size_t(na*Deep+nb)]>=h;
            }
            if(rests){held[cell][i]=1;open.push_back({a,b,int(i)});}
        }
    }
    while(!open.empty()) {
        const auto at=open.back();open.pop_back();
        const int h=columns[size_t(at[0]*Deep+at[1])][size_t(at[2])].h;
        const int step[6][3]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
        for(const auto &d:step) {
            const int na=at[0]+d[0],nb=at[1]+d[1],i=stoneAt(na,nb,h+d[2]);
            if(i<0)continue;
            auto &mark=held[size_t(na*Deep+nb)][size_t(i)];
            if(!mark){mark=1;open.push_back({na,nb,i});}
        }
    }
    for(int u=-29;u<=29;++u)for(int v=-23;v<=23;++v) {
        const size_t cell=size_t((u+29)*Deep+v+23);
        const int ground=grounds[cell];if(ground<0)continue;
        const auto q=local(u,v);
        for(size_t i=0;i<columns[cell].size();++i)
            if(held[cell][i])put(w,z,q,columns[cell][i].h,columns[cell][i].c,BlockBuilding);
        const int reach=(std::abs(u-su)+std::abs(v-sv))/3;
        // Fallen blocks lie beside the broken walls.
        const unsigned rubble=wollay::landHash(o.key^0x52554253u,u,v);
        if(rubble%37u==0 && dressedStone(k,u,v,1)==Empty && reach>3)
            put(w,z,q,ground+1,palette[k][rubble&64u?1:0],BlockBuilding);
    }
}
