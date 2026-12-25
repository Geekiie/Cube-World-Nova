// Included in cube::town_depths. No landscape reconstruction in the render
// pass. The zone owning the seam supplies both leaves even over a zone edge.
namespace shutter {
bool nearDoor(World &w,int x,int y,int z,Frame &door) {
    if(x<0 || y<0)return false;
    for(int j=-1;j<=1;++j)for(int i=-1;i<=1;++i) {
        const int sx=x/256+i,sy=y/256+j;
        if(sx<0 || sy<0 || sx>=65536 || sy>=65536)continue;
        auto *zone=w.zone(sx,sy);
        if(!zone || !zone->m_fields || zone->m_depthTrimmed || zone->m_depthTownX<0 ||
           zone->m_depthTownX/256!=sx || std::abs(zone->m_depthTownX-x)>170)continue;
        for(int f=0;f<zone->m_depthPlan.count;++f) {
            const int cy=zone->m_keeperRows[f];
            if(!cy || cy/256!=sy || std::abs(cy-y)>170)continue;
            const int bed=base(*zone,f);
            if(z<bed-26 || z>bed+Height+20)continue;
            const int cx=zone->m_depthTownX;
            const int type=w.getBlock(cx,cy,bed+1,zone).blockType();
            int done=0;
            if(!movingPanel(type)) {
                // Cleared strips are normal interior air. In a joining client's
                // snapshot the first remaining panel is the exact solid edge.
                if(!movingPanel(w.getBlock(ax(*zone,f,-Half),cy,bed+1,nullptr).blockType()))continue;
                while(done<Travel && !movingPanel(w.getBlock(ax(*zone,f,-done),cy,bed+1,nullptr).blockType()))++done;
                if(done>=Travel)continue;
            }
            const auto plan=relief(*zone,f);
            const auto &palette=paletteOf(plan);
            door.x=cx;door.y=cy;door.bed=bed;door.sign=sign(f);
            door.columns=done;door.seed=plan.seed;door.wall=palette.wall;door.glow=palette.glow;
            door.awake=type==Wake || done>0;
            door.elapsed=door.awake?unsigned(w.getClock())-zone->m_vaultClock[f]:0;
            return true;
        }
    }
    return false;
}
void sculpt(const Frame &door,int side,int width,Paint *rock,Paint *inlay) {
    Gallery g{};g.wall=door.wall;g.glow=door.glow;
    for(int z=0;z<Height;++z)for(int y=0;y<Layers;++y)for(int x=0;x<width;++x) {
        const int o=side*door.sign>0?x:width-1-x;
        const int a=side<0?-o:o+1;
        const auto paint=keeper_gate::tile(g,a,z+1,y,door.seed);
        auto *dest=(y!=1 && keeper_gate::rune(o,z+1))?inlay:rock;
        dest[(z*Layers+y)*width+x]=paint;
    }
}
}
