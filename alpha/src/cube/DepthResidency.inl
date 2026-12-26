// 2.2.6 depth residency (included at the end of TownDepths.cpp, inside namespace
// town_depths). A landscape town's floors share deep columns that hold ~100-130 MB of
// blocks, and the client is a 32-bit process. Every zone is still generated in full
// (spawns, objects and items keep one order whatever the traveler's position), but
// while no traveler is near the town's tower or below it the carved columns are cut
// back to their surface base. When a traveler comes within 180 blocks of the tower, or
// is under the town's land, the zone thread carves them again from the kept surface
// opening, on a copy, and swaps it in under the world locks. A town lets go of its
// floors once every traveler is 200 blocks beyond its land.
namespace residency {
struct Town {int cx=0,cy=0;bool wanted=false;};
struct Visitor {int cx,cy,x,y;};
struct Book {
    const World *world=nullptr; unsigned checked=0; bool any=false;
    std::vector<Town> towns;
    std::vector<Visitor> visitors;
};
std::mutex &guard() {static std::mutex m;return m;}
Book &bookOf(const World &w) {
    static std::vector<Book> books;
    for(auto &b:books)if(b.world==&w)return b;
    books.push_back(Book{});books.back().world=&w;
    return books.back();
}
bool active(const World &w) {return w.m_livingGeography && w.m_marketTerritories>=7;}
bool wanted(const World &w,int cx,int cy) {
    std::lock_guard<std::mutex> hold(guard());
    for(const auto &t:bookOf(w).towns)if(t.cx==cx && t.cy==cy)return t.wanted;
    return false;
}
// The zone's chunks (and the ring round them) are meshed again on the client.
void remesh(World &w,const Zone &z) {
#ifndef CUBE_SERVER
    const int c0=z.m_position[0]*(BlocksPerZone/BlocksPerChunk),r0=z.m_position[1]*(BlocksPerZone/BlocksPerChunk);
    for(int j=-1;j<=BlocksPerZone/BlocksPerChunk;++j)for(int i=-1;i<=BlocksPerZone/BlocksPerChunk;++i)
        if(c0+i>=0 && r0+j>=0 && c0+i<ChunksPerWorld && r0+j<ChunksPerWorld)w.m_journey.renderChunks.emplace(c0+i,r0+j);
#else
    (void)w;(void)z;
#endif
}
// Cut every column back to its surface base (blocks below a column's base read as rock).
// One band of 16 rows (4096 columns); 2.2.17: a published zone is trimmed band by band, each under
// the world locks, so the frame never waits for the whole zone.
void trimBand(Zone &z,int band) {
    for(int i=band*4096;i<(band+1)*4096;++i) {
        Field &f=z.m_fields[i];
        const int base=z.m_depthBase[std::size_t(i)];
        const int cut=base-f.m_baseZ;
        if(cut<=0 || cut>=f.m_size)continue;
        Block *kept=new Block[std::size_t(f.m_size-cut)];
        std::copy(f.m_blocks+cut,f.m_blocks+f.m_size,kept);
        delete[] f.m_blocks;
        f.m_blocks=kept;f.m_size-=cut;f.m_baseZ=base;
    }
}
void trim(Zone &z) {
    for(int i=0;i<256*256;++i) {
        Field &f=z.m_fields[i];
        const int base=z.m_depthBase[std::size_t(i)];
        const int cut=base-f.m_baseZ;
        if(cut<=0 || cut>=f.m_size)continue;
        Block *kept=new Block[std::size_t(f.m_size-cut)];
        std::copy(f.m_blocks+cut,f.m_blocks+f.m_size,kept);
        delete[] f.m_blocks;
        f.m_blocks=kept;f.m_size-=cut;f.m_baseZ=base;
    }
    z.m_depthTrimmed=true;
}
void deepen(World &w,Zone &z) {
    std::vector<int> opening(256*256,1<<30);
    for(int i=0;i<256*256;++i)if(z.m_depthOpening[std::size_t(i)]!=32767)opening[std::size_t(i)]=z.m_depthOpening[std::size_t(i)];
    std::unique_ptr<Field[]> copy(new Field[256*256]);
    // 2.2.17 (freezes walking toward towns): the copy of the town zone's columns (tens of MB) is
    // taken in 16 bands of 16 rows, each under both locks, letting the frame in between. Before, both
    // locks were held for the whole copy and the frame's update and render waited for all of it
    // (world_lock_wait / render_lock_wait) every time a traveler came within 180 blocks of a tower.
    // The host's block writes hold the region lock (the frame's update) or the zones, so each band is
    // consistent; a write between bands is no different from one during the carve below, which has
    // always run off the locks (recorded edits under the surface are laid in again at the swap).
    for(int band=0;band<16;++band) {
        w.enterRegionsAndZones();
        for(int i=band*4096;i<(band+1)*4096;++i) {
            const Field &f=z.m_fields[i];
            Field &c=copy[std::size_t(i)];
            if(f.m_size>0){c.m_blocks=new Block[std::size_t(f.m_size)];std::copy(f.m_blocks,f.m_blocks+f.m_size,c.m_blocks);}
            c.m_size=f.m_size;c.m_baseZ=f.m_baseZ;
        }
        w.leaveZones();w.leaveRegions();
    }
    // The floors are carved off the locks, on the copy, exactly as at generation.
    carveFloors(w,z,copy.get(),opening);
    // Replay only the original seats. The live object, loot and spawn
    // lists can have changed while the traveler was away.
    for(const auto &seat:z.m_depthAmber)seatAmber(copy.get(),seat);
    w.enterRegionsAndZones();
    for(int i=0;i<256*256;++i) {
        Field &f=z.m_fields[i];
        Field &c=copy[std::size_t(i)];
        std::swap(f.m_blocks,c.m_blocks);std::swap(f.m_size,c.m_size);std::swap(f.m_baseZ,c.m_baseZ);
    }
    z.m_depthTrimmed=false;
    // Recorded edits under the surface (gates, survey cuts, digging) are laid in again.
    const int x0=z.m_position[0]*256,y0=z.m_position[1]*256;
    for(const auto &change:z.m_blockChanges) {
        const int lx=change.position[0]-x0,ly=change.position[1]-y0;
        if(lx<0 || ly<0 || lx>255 || ly>255)continue;
        const int i=ly*256+lx;
        if(change.position[2]>=z.m_depthOpening[std::size_t(i)]-2)continue;
        Field &f=z.m_fields[i];
        const int index=change.position[2]-f.m_baseZ;
        if(index>=0 && index<f.m_size)f.m_blocks[index]=change.block;
    }
    if(z.m_depthLedgerReady) {
        Ledger state;state.clear=z.m_depthCleared;state.survey=z.m_depthSurveys;
        for(int f=0;f<MaxFloors;++f)state.stage[f]=z.m_journeyStage[f]|((z.m_journeyPrepared&(1u<<f))?16:0);
        // These are freshly carved columns. Replay recorded openings even if the
        // same floor bits were already set on the surface-only zone.
        z.m_depthCleared=0;
        z.m_depthSurveys=0;
        apply(z,state,nullptr,true);
    }
    secureStair(z);
    remesh(w,z);
    w.leaveZones();w.leaveRegions();
}
}
void settleDepths(World &w,Zone &z) {
    if(!z.m_cavernLandscape || z.m_depthTownX<0 || z.m_depthBase.empty() || !residency::active(w))return;
    if(!residency::wanted(w,z.m_depthTownX,z.m_depthTownY))residency::trim(z);
}
void watchDepths(World &w,const std::list<Creature*> &players) {
    if(!residency::active(w))return;
    const unsigned now=unsigned(w.getClock());
    {
        std::lock_guard<std::mutex> hold(residency::guard());
        auto &book=residency::bookOf(w);
        if(book.any && now-book.checked<1000u)return;
        book.checked=now;book.any=true;
    }
    struct Seen {int cx,cy;bool close,within;};
    std::vector<Seen> seen;
    std::vector<residency::Visitor> visitors;
    for(const auto *p:players) {
        if(!p)continue;
        const auto &e=p->m_entityData;
        const int px=int(e.position[0]),py=int(e.position[1]),pz=int(e.position[2]);
        // Patch 712: a linked town's land reaches several hundred rows from its tower, into the next region; the
        // traveler's own region's town was the only one asked, so a land was put away while someone stood in the
        // part of it under a neighbouring region. Every region about the traveler is asked.
        for(int ry=-1;ry<=1;++ry)for(int rx=-1;rx<=1;++rx) {
            const int gx=px/2048+rx,gy=py/2048+ry;
            if(gx<0 || gy<0)continue;
            const auto *r=w.getRecord(gx,gy);
            if(!r || r->kind!=Region::Record::SceneryCity)continue;
            const int cx=int(r->center[0]),cy=int(r->center[1]);
            if(std::abs(px-cx)>1400 || std::abs(py-cy)>1400)continue;
            const auto townPlan=townPlanAt(w,cx,cy);
            const int floors=townPlan.count;
            if(floors<=0)continue;
            const auto box=landBox(true,true,mine_country::northernTown(cy),floors,townLinkScale(w,*r,townPlan));
            const int dx=px-cx,dy=py-cy,grade=std::max(10,int(r->height));
            const bool inBox=std::abs(dx)<=box.wide && dy>=-box.south && dy<=box.north;
            const bool close=dx*dx+dy*dy<=180*180 || (inBox && pz<grade-8);
            const bool within=std::abs(dx)<=box.wide+200 && dy>=-box.south-200 && dy<=box.north+200;
            if(!close && !within)continue;
            seen.push_back({cx,cy,close,within});
            if(inBox && (pz<grade-8 || dx*dx+dy*dy<52*52)) visitors.push_back({cx,cy,px,py});
        }
    }
    std::lock_guard<std::mutex> hold(residency::guard());
    auto &book=residency::bookOf(w);
    book.visitors.swap(visitors);
    auto &towns=book.towns;
    for(auto &t:towns) {
        bool close=false,within=false;
        for(const auto &s:seen)if(s.cx==t.cx && s.cy==t.cy){close|=s.close;within|=s.within;}
        t.wanted=close || (t.wanted && within);
    }
    for(const auto &s:seen) {
        if(!s.close)continue;
        bool known=false;
        for(const auto &t:towns)if(t.cx==s.cx && t.cy==s.cy)known=true;
        if(!known){residency::Town t;t.cx=s.cx;t.cy=s.cy;t.wanted=true;towns.push_back(t);}
    }
}
// A trimmed zone reads as solid rock at dungeon height. A traveler approaching a zone
// edge needs the other side before distant scenery, even while ordinary streaming is busy.
// Zone lifetime is owned by this same generation thread.
bool serviceNearbyDepths(World &w) {
    if(!residency::active(w))return false;
    std::vector<residency::Visitor> visitors;
    {
        std::lock_guard<std::mutex> hold(residency::guard());
        visitors=residency::bookOf(w).visitors;
    }
    Zone *best=nullptr;
    int bestDistance=48*48+1;
    for(const auto &v:visitors) {
        for(int zy=v.y/256-1;zy<=v.y/256+1;++zy) for(int zx=v.x/256-1;zx<=v.x/256+1;++zx) {
            if(zx<0 || zy<0 || zx>=ZonesPerWorld || zy>=ZonesPerWorld)continue;
            const int dx=v.x-std::clamp(v.x,zx*256,zx*256+255);
            const int dy=v.y-std::clamp(v.y,zy*256,zy*256+255);
            const int distance=dx*dx+dy*dy;
            if(distance>=bestDistance)continue;
            Zone *z=w.zone(zx,zy);
            if(!z || z->m_depthTownX!=v.cx || z->m_depthTownY!=v.cy ||
               !z->m_cavernLandscape || !z->m_depthTrimmed || z->m_depthBase.empty())continue;
            best=z;bestDistance=distance;
        }
    }
    if(!best)return false;
    residency::deepen(w,*best);
    return true;
}
bool serviceDepths(World &w) {
    if(!residency::active(w))return false;
    std::vector<residency::Town> towns;
    {
        std::lock_guard<std::mutex> hold(residency::guard());
        towns=residency::bookOf(w).towns;
    }
    for(const auto &t:towns) {
        Zone *work=nullptr;
        bool deep=false,anyDeep=false;
        sections(w,t.cx,t.cy,[&](Zone &z) {
            if(!z.m_cavernLandscape || z.m_depthBase.empty())return;
            if(!z.m_depthTrimmed)anyDeep=true;
            if(work)return;
            if(t.wanted && z.m_depthTrimmed){work=&z;deep=true;}
            else if(!t.wanted && !z.m_depthTrimmed){work=&z;deep=false;}
        });
        if(work) {
            if(deep)residency::deepen(w,*work);
            else {
                // Marked trimmed with the first band: the floors count as gone from then on.
                for(int band=0;band<16;++band) {
                    w.enterRegionsAndZones();
                    work->m_depthTrimmed=true;
                    residency::trimBand(*work,band);
                    w.leaveZones();w.leaveRegions();
                }
                w.enterRegionsAndZones();
                residency::remesh(w,*work);
                w.leaveZones();w.leaveRegions();
            }
            return true;
        }
        if(!t.wanted && !anyDeep) {
            // Nothing of this town is stored deep any more: forget it.
            std::lock_guard<std::mutex> hold(residency::guard());
            auto &book=residency::bookOf(w).towns;
            book.erase(std::remove_if(book.begin(),book.end(),[&](const residency::Town &o){
                return o.cx==t.cx && o.cy==t.cy && !o.wanted;}),book.end());
        }
    }
    return false;
}
