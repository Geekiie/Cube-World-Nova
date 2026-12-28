namespace country_horizon {
using Color=plasma::Vector<3,unsigned char>;
using V3=plasma::Vector<3,int>;
using namespace country_view;

static bool outdoors(World &w,const plasma::Vector<3,Fixed> &eye) {
    const int x=int(eye[0]),y=int(eye[1]),z=int(eye[2]);
    auto *f=w.getField(x,y);
    if(!f)return false;
    if(z>=f->m_groundZ-8)return true;
    // A switchback road or river can cut much lower than the original column.
    // Look through actual air and crowns before treating that cut as a cave.
    for(const auto &off:std::array<std::pair<int,int>,5>{{{0,0},{4,0},{-4,0},{0,4},{0,-4}}}) {
        auto *column=w.getField(x+off.first,y+off.second);
        if(!column)continue;
        bool roof=false;
        for(int i=column->m_size-1;i>=0 && column->m_baseZ+i>z+1;--i) {
            const auto &b=column->m_blocks[i];
            if(b.isSolid() && b.blockType()!=BlockTree && b.blockType()!=BlockLeaves) {roof=true;break;}
        }
        if(!roof)return true;
    }
    return false;
}

static Vertex point(const Mesh &mesh,V3 p,int normal,const Color &rgb,float light=1.f) {
    static const V3 faces[5]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1}};
    return Vertex({p[0]/2,p[1]/2,(p[2]-mesh.low)/mesh.zScale},faces[normal],
                  {rgb[0]*light/255.f,rgb[1]*light/255.f,rgb[2]*light/255.f,1.f});
}
static void face(std::vector<Vertex> &out,const Mesh &m,V3 a,V3 b,V3 c,V3 d,
                 int normal,const Color &rgb,float light=1.f) {
    Vertex v[]={point(m,a,normal,rgb,light),point(m,b,normal,rgb,light),
                point(m,c,normal,rgb,light),point(m,d,normal,rgb,light)};
    out.insert(out.end(),{v[0],v[1],v[2],v[0],v[2],v[3]});
}
static bool upload(IDirect3DDevice9 *device,Mesh &mesh,const std::vector<Vertex> &vertices) {
    if(vertices.empty())return false;
    const UINT bytes=UINT(vertices.size()*sizeof(Vertex));
    IDirect3DVertexBuffer9 *raw=nullptr;
    if(FAILED(device->CreateVertexBuffer(bytes,D3DUSAGE_WRITEONLY | plasma::managedBufferUsage(device),0,plasma::managedPool(device),&raw,nullptr)))return false;
    std::unique_ptr<IDirect3DVertexBuffer9,DropBuffer> buffer(raw);
    void *dest=nullptr;
    if(FAILED(raw->Lock(0,bytes,&dest,0)))return false;
    memcpy(dest,vertices.data(),bytes);
    if(FAILED(raw->Unlock()))return false;
    mesh.count=unsigned(vertices.size());mesh.buffer=std::move(buffer);
    return true;
}
static int ridge(const Region &r,int zx,int zy,int dx,int dy) {
    const int i=(zx%64)*2+dx/128,j=(zy%64)*2+dy/128;
    return r.m_countryRidges[size_t(j)*regionSide+i];
}
static void groundSample(GameController &g,const Region *region,int zx,int zy,int dx,int dy,int &height,Color &color) {
    const int x=zx*256+dx,y=zy*256+dy;
    if(const int floor=wollay::realms::atZone(g.m_world,zx,zy)) {
        namespace land=wollay::realms::country;
        const wollay::realms::Plan p(g.m_world.m_generationSeed,floor);
        const auto q=land::ground(p,x-p.origin.x*256-128,y-p.origin.y*256-128);
        height=1+(q.causeway?land::Grade:(std::max)(q.top,q.water));
        // Keep the low-detail sky line in the same basin, including the
        // terraces of high lakes, until the actual coloured voxels arrive.
        constexpr unsigned turf[]={0x81b851,0xc3ad59,0x688f56,0x8eb65a,0x71a069,0xc69c4a,0x91bf67,0xd8e2e5,
                                   0x83794d,0x82a956,0x7c9980,0x768959,0x8f996b,0xa18d58,0x536f55,0x66a754};
        static_assert(sizeof(turf)/sizeof(*turf)==land::Ancient+1);
        if(floor==1) {
            if(q.causeway)color=Color(145,111,75);
            else if(q.top<q.water)color=Color(24,83,164);
            else if(q.road)color=Color(155,134,92);
            else if(q.top<=q.water+2)color=Color(g.m_world.beachColor(x,y));
            else if(q.top>161)color=Color(g.m_world.snowColor(x,y));
            else {
                const auto soil=g.m_world.soilColor(x,y);
                const float shade=q.parcel<10?0.f:std::clamp(.24f+.24f*q.wet,0.f,.54f);
                color=Color(soil*(1.f-shade)+plasma::Vector<3,float>(50,105,60)*shade);
            }
            return;
        }
        const auto cover=land::profile(floor).cover;
        const unsigned rgb=q.causeway?0x96714a:q.top<q.water?(cover==land::Palm?0x36a6b9:0x467ea5):
            q.road?0xbca27c:q.top<=q.water+2 && cover!=land::Snow?0xbfa782:turf[cover];
        color=Color((rgb>>16)&255,(rgb>>8)&255,rgb&255);
        return;
    }
    const bool border=x%BlocksPerRegion==0 || y%BlocksPerRegion==0;
    const bool sampled=region && !region->m_countryRidges.empty() && !border && dx%128==0 && dy%128==0;
    const int z=sampled?ridge(*region,zx,zy,dx,dy):int(g.m_world.terrainHeight(x,y,nullptr));
    height=(std::max)(1,z+1);
    if(z<=0)color=Color(64,114,164);
    else {
        const float humidity=g.m_world.blendedHumidity(x,y);
        color=g.m_world.terrainBlock(x,y,z,humidity,g.m_world.blendedTemperature(x,y),nullptr).color;
        auto *record=g.m_world.getRecord(x/BlocksPerSceneryRecord,y/BlocksPerSceneryRecord);
        if(record && record->kind==Region::Record::SceneryForest) {
            // Sub-pixel canopy cover follows the very same falloff used by the
            // native 14x14 tree-placement grid. Open country, roads and banks
            // keep their own colours. Individual crowns come from real voxels.
            const float inside=(std::max)(0.f,1.f-record->shapeDistance(Fixed(x),Fixed(y)));
            const auto land=wollay::landAt(g.m_world.m_generationSeed,x,y,g.m_world.m_compactSettlements,true);
            const Color crowns[]={Color(50,105,60),Color(104,123,68),Color(82,71,84),Color(48,97,67),Color(132,100,72)};
            const float road=(std::clamp)(g.m_world.roadDistance(x,y,nullptr)*3.f,0.f,1.f);
            const float wet=(std::clamp)(g.m_world.riverDistance(x,y,nullptr)*9.f,0.f,1.f);
            const float cover=(land.biome==wollay::DeadLands?.12f:.64f)*inside*inside*road*wet*(.6f+.4f*humidity);
            const auto &look=wollay::wildLook(land.mixWild[0]);
            for(int k=0;k<3;++k) {
                const float leaf=look.kind==wollay::NoWildBiome?float(crowns[land.biome][k]):
                    .55f*wollay::wildChannel(look.shade,k)+.45f*wollay::wildChannel(look.tips,k);
                color[k]=static_cast<unsigned char>(color[k]+cover*(leaf-color[k]));
            }
        }
    }
}
static bool makeGround(GameController &g,Tile &tile,const Region *region,int zx,int zy,bool fine) {
    // Both levels have one draw range per native chunk. The first level only
    // samples nine terrain positions; subdivision follows those same two triangles.
    constexpr int step=32,n=8;
    std::array<int,81> height{};
    std::array<Color,81> color{};
    if(!fine)for(int j=0;j<3;++j)for(int i=0;i<3;++i) {
        const int k=j*3+i;
        groundSample(g,region,zx,zy,i*128,j*128,tile.roughHeights[k],tile.roughPaints[k]);
    }
    int low=32767,high=-32768;
    for(int j=0;j<=n;++j)for(int i=0;i<=n;++i) {
        const int k=j*(n+1)+i;
        if(fine) {height[k]=tile.heights[k];color[k]=tile.paints[k];}
        else {
            const int col=(std::min)(1,i/4),row=(std::min)(1,j/4);
            const int a=row*3+col,u=i-col*4,v=j-row*4,b=a+(u>=v?1:3);
            const int diagonal=(std::min)(u,v),middle=std::abs(u-v),corner=4-middle-diagonal;
            auto mix=[&](int h0,int h1,int h2){return (corner*h0+middle*h1+diagonal*h2+2)/4;};
            height[k]=mix(tile.roughHeights[a],tile.roughHeights[b],tile.roughHeights[a+4]);
            for(int ch=0;ch<3;++ch)
                color[k][ch]=static_cast<unsigned char>(mix(tile.roughPaints[a][ch],tile.roughPaints[b][ch],tile.roughPaints[a+4][ch]));
        }
        low=(std::min)(low,height[k]);high=(std::max)(high,height[k]);
    }
    Mesh mesh;
    mesh.low=low-32;mesh.zScale=(std::max)(1,(high-mesh.low+254)/255);
    std::vector<Vertex> vertices;
    vertices.reserve(n*n*30);
    for(int j=0;j<n;++j)for(int i=0;i<n;++i) {
        const int k=j*(n+1)+i;
        mesh.offset[j*n+i]=unsigned(vertices.size());
        const int a=height[k],b=height[k+1],c=height[k+n+2],d=height[k+n+1];
        // Diffuse shading follows the measured rise. It keeps a distant
        // saddle legible without painting a ridge into the sky.
        const float shade=(std::clamp)(.96f+float((a-b)+(d-c))*.18f/step,.78f,1.10f);
        auto vertex=[&](int dx,int dy,int sample) {
            const auto &rgb=color[sample];
            Color lit;
            for(int ch=0;ch<3;++ch)lit[ch]=static_cast<unsigned char>((std::min)(255.f,rgb[ch]*shade));
            return point(mesh,{(i+dx)*step,(j+dy)*step,height[sample]},4,lit);
        };
        Vertex v[]={vertex(0,0,k),vertex(1,0,k+1),vertex(1,1,k+n+2),vertex(0,1,k+n+1)};
        vertices.insert(vertices.end(),{v[0],v[1],v[2],v[0],v[2],v[3]});
        const int x=i*step,y=j*step;
        auto skirt=[&](V3 p,V3 q,int normal) {
            auto downP=p,downQ=q;downP[2]=downQ[2]=mesh.low;
            face(vertices,mesh,p,q,downQ,downP,normal,color[k]);
        };
        skirt({x,y,a},{x,y+step,d},1);
        skirt({x,y,a},{x+step,y,b},3);
        skirt({x+step,y,b},{x+step,y+step,c},0);
        skirt({x,y+step,d},{x+step,y+step,c},2);
    }
    mesh.offset[64]=unsigned(vertices.size());
    if(!upload(g.m_device,mesh,vertices))return false;
    tile.ground=std::move(mesh);return true;
}

static bool makeCover(IDirect3DDevice9 *device,const Surface &surface,Mesh &dest) {
    int low=32767,high=-32768;
    for(const auto &c:surface.columns) {
        low=(std::min)(low,(std::min)(c.foot,c.top-16));high=(std::max)(high,c.top);
    }
    Mesh mesh;mesh.low=low;mesh.zScale=(std::max)(1,(high-low+254)/255);
    std::vector<Vertex> vertices;
    vertices.reserve(samples*samples*12);
    for(int chunk=0;chunk<64;++chunk) {
        mesh.offset[chunk]=unsigned(vertices.size());
        const int x0=chunk%8*4,y0=chunk/8*4;
        for(int j=y0;j<y0+4;++j)for(int i=x0;i<x0+4;++i) {
            const auto &c=surface.columns[i+j*samples];
            const Color rgb(c.red,c.green,c.blue);
            const int x=i*pitch,y=j*pitch,z=c.top;
            face(vertices,mesh,{x,y,z},{x+pitch,y,z},{x+pitch,y+pitch,z},{x,y+pitch,z},4,rgb);
            auto edge=[&](int u,int v,V3 a,V3 b,int normal) {
                const bool inside=u>=0 && v>=0 && u<samples && v<samples;
                int level=inside?surface.columns[u+v*samples].top:z-16;
                // A rooftop drops into its wall; a crown stops at its real underside.
                if(c.kind==BlockLeaves || c.kind==BlockTree)level=(std::max)(level,c.foot);
                if(level>=z)return;
                level=(std::max)(level,low);
                V3 d=a,e=b;d[2]=e[2]=level;
                face(vertices,mesh,a,b,e,d,normal,Color(c.sideRed,c.sideGreen,c.sideBlue),.92f);
            };
            edge(i-1,j,{x,y,z},{x,y+pitch,z},1);
            edge(i+1,j,{x+pitch,y,z},{x+pitch,y+pitch,z},0);
            edge(i,j-1,{x,y,z},{x+pitch,y,z},3);
            edge(i,j+1,{x,y+pitch,z},{x+pitch,y+pitch,z},2);
        }
    }
    mesh.offset[64]=unsigned(vertices.size());
    if(!upload(device,mesh,vertices))return false;
    dest=std::move(mesh);return true;
}
// Sparse 8x8 cover cannot represent a spiralling overhang. Retain the
// platform and the city, but leave the upper ribs to HighTowers.inl.
// This copy is used only while building the four cached courtyard tiles.
static bool skylineCover(GameController &g,const Surface &src,Mesh &dest,int zx,int zy) {
    int x=zx*256-wollay::WorldMidpoint,y=zy*256-wollay::WorldMidpoint,level;
    if(const int floor=wollay::realms::atZone(g.m_world,zx,zy)) {
        const auto gate=wollay::realms::Plan(g.m_world.m_generationSeed,floor).site(4,2);
        if(gate.x!=zx || gate.y!=zy)return makeCover(g.m_device,src,dest);
        x=y=-128;
        level=wollay::realms::country::Grade+55;
    } else {
        if(!g.m_world.m_livingGeography || !g.m_world.m_hasMarketWard ||
           (x!=0 && x!=-256) || (y!=0 && y!=-256))return makeCover(g.m_device,src,dest);
        const auto p=wollay::crownPlan(g.m_world.m_generationSeed,true);
        level=wollay::crownGrade(p,p.cx,p.cy)+55;
    }
    auto clipped=src;
    for(int j=0;j<samples;++j)for(int i=0;i<samples;++i) {
        auto &column=clipped.columns[i+j*samples];
        if(column.top<=level || std::abs(x+i*pitch+pitch/2)>architecture::CrownRadius+pitch ||
           std::abs(y+j*pitch+pitch/2)>architecture::CrownRadius+pitch)continue;
        column.top=level;column.foot=level-12;
    }
    return makeCover(g.m_device,clipped,dest);
}
static void drawMesh(GameController &g,const Mesh &m,int x,int y,
                     const plasma::Matrix<float> &view,unsigned long long missing) {
    if(!m.buffer || !missing)return;
    plasma::Matrix<float> model;model.identity();
    model.translate(float(Fixed(x*256)+g.m_drawOriginX),float(Fixed(y*256)+g.m_drawOriginY),float(m.low));
    model.scale(2.f,2.f,float(m.zScale));
    g.m_shader->setMatrices(model,view,g.m_projectionMatrix);
    g.m_device->SetStreamSource(0,m.buffer.get(),0,sizeof(Vertex));
    if(missing==~0ull || m.offset[64]==0) {
        g.m_device->DrawPrimitive(D3DPT_TRIANGLELIST,0,m.count/3);
        ::cube::nova_perf::countDraw();
        return;
    }
    for(int i=0;i<64;) {
        if(!(missing&(1ull<<i))){++i;continue;}
        int end=i+1;
        while(end<64 && (missing&(1ull<<end)))++end;
        g.m_device->DrawPrimitive(D3DPT_TRIANGLELIST,m.offset[i],(m.offset[end]-m.offset[i])/3);
        ::cube::nova_perf::countDraw();
        i=end;
    }
}

// Vector's default constructor does not write its components. In
// particular every light radius must be zero, including the trailing ones
// that setPointLights scans when packing a sparse lamp list.
static void clearLocalLights(GameController &g) {
    plasma::Vector<4,float> positions[PointLightSourceCount];
    plasma::Vector<3,float> colors[PointLightSourceCount];
    for(auto &p:positions)p={0.f,0.f,0.f,0.f};
    for(auto &c:colors)c={0.f,0.f,0.f};
    g.m_shader->setPointLights(positions,colors);
}

static bool drawTower(GameController &g,int zx,int zy,const plasma::Matrix<float> &view) {
    if(wollay::realms::atZone(g.m_world,zx,zy))return false;
    auto *site=g.m_world.getRecord(zx/8,zy/8);
    if(!site || site->kind!=Region::Record::SceneryCity)return false;
    const int x=int(site->center[0]),y=int(site->center[1]);
    if(x/256!=zx || y/256!=zy || wollay::crownCivicGround(x,y))return false;
    const auto key=wollay::landHash(g.m_world.m_generationSeed,x,y);
    const auto profile=town_depths::skylineProfile(g.m_world,x,y,site->radius==704.f && wollay::grandWide());
    const int height=profile.top+1;
    unsigned cityColor=0;
    if(profile.grand) {
        const auto roof=wollay::grandRoof(wollay::townPlan(g.m_world.m_generationSeed,x,y,704.f).key);
        cityColor=(unsigned(roof[0])<<16)|(unsigned(roof[1])<<8)|roof[2];
    }
    const int backY=g.m_world.m_marketTerritories>=7?(mine_country::northernTown(y)?-1:1):0;
    // Keep GPU ownership in the view (cleared on reset). A colour alone no
    // longer identifies a silhouette, nor which face has the stair opening.
    struct Shape { unsigned long long id=0; std::weak_ptr<Sprite> mesh; };
    static thread_local std::array<Shape,4> held{};
    static thread_local unsigned next=0;
    const unsigned long long id=(static_cast<unsigned long long>(cityColor)<<24)
        | (unsigned(profile.grand)<<22) | (unsigned(backY+1)<<20)
        | (unsigned(profile.rank)<<16) | (unsigned(height)<<8) | (key%4);
    auto &models=g.m_countryView.towers;
    unsigned at=0;
    for(;at<held.size();++at)if(models[at] && held[at].id==id && held[at].mesh.lock()==models[at])break;
    if(at==held.size()) {
        at=next++%held.size();
        auto model=std::make_shared<Sprite>(g.m_device,false);
        model->resize(25,25,height);
        Field column;column.resize(height,0);
        for(int j=0;j<25;++j)for(int i=0;i<25;++i) {
            town_depths::surfaceTowerColumn(column,i-12,j-12,key,profile,cityColor,backY);
            for(int k=0;k<height;++k) {
                const auto &b=column.m_blocks[k];
                model->voxel(i,j,k)=b.isSolid()?b.color:Color(0,0,0);
            }
        }
        model->updateMesh();models[at]=std::move(model);
        held[at]={id,models[at]};
    }
    const int grade=wollay::townPublicFloor(wollay::townPlan(g.m_world.m_generationSeed,x,y,site->radius),int(site->height));
    plasma::Matrix<float> model;model.identity();
    model.translate(float(Fixed(x-12)+g.m_drawOriginX),float(Fixed(y-12)+g.m_drawOriginY),float(grade));
    g.m_shader->setMatrices(model,view,g.m_projectionMatrix);
    models[at]->draw();return true;
}

static void draw(GameController &g,const plasma::Matrix<float> &view,
                 const std::vector<Chunk*> &visible,const plasma::Vector<4,float> &tint,
                 const plasma::Vector<4,float> &moon,float worldSight) {
    auto &scene=g.m_countryView;
    ++scene.frame;scene.paintedAt=GetTickCount64();
    scene.drawnReach=scene.chartSight=0;scene.terrainTiles=scene.voxelTiles=scene.outlinedTowns=0;
    // Nothing past the fog's end can show (the sky term is complete there), so the stand-ins are
    // built and drawn only for zones that reach inside it: the missing chunks of the meshed
    // surround, never a coarse skyline beyond it (2.2.6).
    const int extent=(std::min)(sight(g.m_options.renderDistance),int(worldSight)+1);
    const int x=int(g.m_cameraPosition[0]),y=int(g.m_cameraPosition[1]),zx=x/256,zy=y/256;
    const int rings=(extent+436)/256;
    const auto now=GetTickCount64();
    if(now>=scene.nextSweep) {
        scene.nextSweep=now+850;
        for(auto it=scene.tiles.begin();it!=scene.tiles.end();) {
            if(it->first.first==-1 && now-it->second.appeared<20000){++it;continue;}
            if(std::abs(it->first.first-zx)>rings+1 || std::abs(it->first.second-zy)>rings+1)it=scene.tiles.erase(it);
            else ++it;
        }
    }
    for(auto *chunk:visible) {
        const int cx=chunk->drawPosition[0],cy=chunk->drawPosition[1];
        auto &tile=scene.tiles[{cx/8,cy/8}];
        if(tile.nativeFrame!=scene.frame) {
            tile.nativeFrame=scene.frame;
            tile.nativeMask=0;
        }
        tile.nativeMask|=1ull<<((cx%8)+(cy%8)*8);
        const float dx=float(cx*32+16-x),dy=float(cy*32+16-y);
        scene.chartSight=(std::max)(scene.chartSight,std::sqrt(dx*dx+dy*dy)+22.7f);
    }
    const auto cone=stream_sight::View::camera(g.m_cameraRotation[2],g.m_cameraRotation[0],g.m_cameraRotation[1],
                              float(g.m_windowWidth)/(std::max)(1,g.m_windowHeight),128.f);
    struct Place {int x,y;float squared;unsigned long long full;Tile *tile;};
    // The sweep above is the only erase. Inserting another std::map
    // element leaves tile addresses stable for all passes of this draw.
    static thread_local std::vector<Place> places;
    places.clear();
    places.reserve((2*rings+1)*(2*rings+1));
    for(int j=(std::max)(0,zy-rings);j<=(std::min)(65535,zy+rings);++j) {
        for(int i=(std::max)(0,zx-rings);i<=(std::min)(65535,zx+rings);++i) {
            const float dx=float(i*256+128-x),dy=float(j*256+128-y);
            const float dist=stream_sight::nearEdgeSquared(dx,dy,128.f);
            if(dist<=float(extent*extent) && cone.sees(dx,dy,dist)) {
                auto &tile=scene.tiles[{i,j}];
                places.push_back({i,j,dist,tile.nativeFrame==scene.frame?tile.nativeMask:0ull,&tile});
            }
        }
    }
    std::sort(places.begin(),places.end(),[](const Place &a,const Place &b){return a.squared<b.squared;});
    clearLocalLights(g);
    g.m_shader->setMoonBounce(moon);
    g.m_shader->setAlpha(1.f);g.m_shader->setFogScale(worldSight);g.m_shader->setMaterialColor(tint);
    g.m_device->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE);
    // Supply every missing native footprint before spending the frame's budget on
    // detail. A new region's cached ridges may still be baking; its seeded terrain
    // profile is already usable at the nine parent positions.
    for(const auto &p:places) {
        if(p.full==~0ull)continue;
        auto &tile=*p.tile;
        if(!tile.cover.buffer && !tile.ground.buffer)
            makeGround(g,tile,g.m_world.getRegion(p.x/64,p.y/64),p.x,p.y,false);
    }
    unsigned surfaceJobs=0;
    // Keep an expensive table or dense skyline out of the foreground draw budget.
    // A camera turn starts with the broad regional profile; fine data persists on return.
    const auto deadline=std::chrono::steady_clock::now()+std::chrono::microseconds(1300);
    for(const auto &p:places) {
        auto *region=g.m_world.getRegion(p.x/64,p.y/64);
        if(!region)continue;
        auto *zone=g.m_world.zone(p.x,p.y);
        auto &tile=*p.tile;
        if(zone && zone->m_countrySurface) {
            const auto changed=zone->m_countryDirty.exchange(0,std::memory_order_relaxed);
            if(changed) {
                for(int i=0;i<64;++i)if(changed&(1ull<<i))
                    refreshChunk(*zone->m_countrySurface,zone->m_fields,i);
                ++zone->m_countrySurface->revision;
            }
            if(tile.surface!=zone->m_countrySurface) {
                tile.surface=zone->m_countrySurface;tile.revision=~0u;
            }
        }
        if(p.full==~0ull)continue;
        if(tile.surface && (!tile.cover.buffer || tile.revision!=tile.surface->revision) &&
           surfaceJobs<1 && std::chrono::steady_clock::now()<deadline) {
            ++surfaceJobs;
            const bool first=!tile.cover.buffer;
            if(skylineCover(g,*tile.surface,tile.cover,p.x,p.y)) {
                tile.drawnSurface=tile.surface;tile.revision=tile.surface->revision;
                if(first && tile.ground.buffer)tile.appeared=now;
            }
        }
    }
    // Spend the remaining slice sharpening one visible tile at a time. Several
    // frames may contribute samples before a finished mesh replaces its parent.
    unsigned queries=0;
    for(const auto &p:places) {
        if(queries>=12)break;
        auto &tile=*p.tile;
        if(tile.refined || !tile.ground.buffer || tile.surface)continue;
        if(std::chrono::steady_clock::now()>=deadline)break;
        auto *r=g.m_world.getRegion(p.x/64,p.y/64);
        if(!r || r->m_countryRidges.empty())continue;
        while(tile.prepared<81 && queries<12 && std::chrono::steady_clock::now()<deadline) {
            const unsigned k=tile.prepared++;
            groundSample(g,r,p.x,p.y,int(k%9)*32,int(k/9)*32,tile.heights[k],tile.paints[k]);++queries;
        }
        if(tile.prepared==81)tile.refined=makeGround(g,tile,r,p.x,p.y,true);
    }
    // Submission time is outside the construction slice. A busy nearby
    // treeline cannot starve the next valley of its first geometry.
    for(const auto &p:places) {
        if(p.full==~0ull)continue;
        auto &tile=*p.tile;
        if(!tile.ground.buffer && !tile.cover.buffer)++flash_trace::state().uncovered;
        const float appearance=tile.appeared?(std::min)(1.f,float(now-tile.appeared)/520.f):1.f;
        if(tile.ground.buffer && (!tile.cover.buffer || appearance<1.f)) {
            drawMesh(g,tile.ground,p.x,p.y,view,~p.full);++scene.terrainTiles;
            tile.groundFrame=scene.frame;scene.chartSight=(std::max)(scene.chartSight,std::sqrt(p.squared)+362.f);
        }
        if(tile.cover.buffer) {
            g.m_shader->setAlpha(appearance);
            drawMesh(g,tile.cover,p.x,p.y,view,~p.full);++scene.voxelTiles;
            if(appearance>.20f)tile.coverFrame=scene.frame;
            g.m_shader->setAlpha(1.f);
            scene.chartSight=(std::max)(scene.chartSight,std::sqrt(p.squared)+362.f);
        } else if(!p.full && !tile.surface && drawTower(g,p.x,p.y,view))++scene.outlinedTowns;
        if(tile.cover.buffer || tile.ground.buffer)
            scene.drawnReach=(std::max)(scene.drawnReach,std::sqrt(p.squared));
    }
    scene.chartSight=(std::min)(scene.chartSight,worldSight);
}
}
