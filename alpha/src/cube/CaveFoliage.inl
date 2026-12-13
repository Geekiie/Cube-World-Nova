// 2.2.226 (the player: "there's no foliage or things growing out of the ground in any of the dungeons ... make unique
// foliage for every single dungeon biome"). Included by TownDepths.cpp inside namespace town_depths. Each designed
// floor look has six growths of its own (CaveFoliage.h, models zz-nova-fieldcraft/cave-growth): a ground cover
// laid in drifts, a flower or fruiting head through the drifts, and a taller accent at wall feet and banks. They
// stand on open natural floor only: never on a walking lane, a road, paving, a deck, water, lava or ice, in a
// settlement or camp, in the keeper's den, or within two blocks of a chest, door or other fixture. Zone plants
// are rebuilt with the zone and never saved; a dug-out footing drops its plant (removeUnsupportedPlants).
void growFoliage(World &w,Zone &z) {
    if(!w.m_livingGeography || w.m_marketTerritories<7 || !z.m_cavernLandscape || z.m_depthTownX<0)return;
    namespace L=caverns::landscape;
    namespace CF=cave_foliage;
    const int zx=z.m_position[0]*256,zy=z.m_position[1]*256;
    // Fixtures keep a clear ring.
    std::vector<unsigned char> busy(256*256,0);
    for(const auto &o:z.m_objects) {
        const int ox=int(std::floor(double(o.position[0])))-zx,oy=int(std::floor(double(o.position[1])))-zy;
        for(int dy=-2;dy<=2;++dy)for(int dx=-2;dx<=2;++dx) {
            const int x=ox+dx,y=oy+dy;
            if(x>=0 && y>=0 && x<256 && y<256)busy[std::size_t(y*256+x)]=1;
        }
    }
    for(int f=0;f<z.m_depthPlan.count;++f) {
        const auto p=relief(z,f);
        const auto &G=L::grid(p,false);
        const int li=G.look>=0?CF::indexOf(G.look):-1;
        if(li<0 || G.cells.empty())continue;
        const int bed=base(z,f);
        const unsigned seed=caverns::hash(G.seed^0xf011a9eu,f,G.look);
        for(int ly=0;ly<256;ly+=3)for(int lx=0;lx<256;lx+=3) {
            const unsigned h=caverns::hash(seed,zx+lx,zy+ly);
            const int ux=std::min(255,lx+int(h%3u)),uy=std::min(255,ly+int((h>>2)%3u));
            if(busy[std::size_t(uy*256+ux)])continue;
            const int wx=zx+ux,wy=zy+uy;
            const int sx=(wx-z.m_depthTownX)*sign(f),sy=wy-z.m_depthTownY;
            if(!G.inside(sx,sy))continue;
            const std::size_t i=std::size_t((sy-G.y0)*G.w+(sx-G.x0));
            const auto &c=G.cells[i];
            if(!(c.flags&L::Open) || (c.flags&(L::Kept|L::Wet|L::Lair|L::Pad)) || c.water!=-128 ||
               (c.more&(L::Town|L::Street|L::Rail|L::Camp|L::Trail|L::Haven)))continue;
            if((c.deco&L::DecoMaterial)!=L::DecoNone || c.under!=-128 || c.roof-c.ground<7)continue;
            if(!G.lanes.empty() && G.lanes[i])continue;
            if(!G.art.empty() && (G.art[i]&(L::ArtWaymark|L::ArtPool)))continue;
            const int cover=G.landCover.empty()?1:G.landCover[i];
            if(cover!=1 && cover!=3 && cover!=4)continue;
            // Drifts a dozen blocks across; flowers mostly within them; accents by walls and water.
            const float drift=L::vnoise(seed^0x5eedu,float(sx)/13.f,float(sy)/13.f);
            const unsigned roll=(h>>8)%1000u;
            const bool edge=cover==4 || cover==3 || (c.flags&L::Shore);
            // Guard the shoulders of the lane too. Outcrops cluster along
            // an exposed seam, with open ground between clusters.
            bool lane=false;
            if(!G.lanes.empty())for(int dy=-2;dy<=2 && !lane;++dy)for(int dx=-2;dx<=2;++dx)
                if(G.inside(sx+dx,sy+dy) && G.lanes[std::size_t((sy+dy-G.y0)*G.w+sx+dx-G.x0)]){lane=true;break;}
            if(lane)continue;
            const bool stone=CF::mineral(G.look);
            const bool seam=stone && std::abs(L::vnoise(seed^0xcee1u,sx/23.f,sy/19.f))<.115f;
            const unsigned variety=caverns::hash(seed^0x314be9u,wx,wy)%100u;
            const int kind=CF::choose(stone,edge,seam,int(c.roof)-int(c.ground),drift,roll,variety);
            if(kind<0)continue;
            // The footing must really be there: a natural top block with two blocks of air over it.
            const int top=bed+c.ground;
            const Block &ground=w.getBlock(wx,wy,top,&z);
            if(!ground.isSolid() || ground.blockType()==BlockRoad || ground.blockType()==13 ||
               w.getBlock(wx,wy,top+1,&z).blockType()!=BlockAir || w.getBlock(wx,wy,top+2,&z).blockType()!=BlockAir)continue;
            const auto &g=CF::growth[li*CF::Kinds+kind];
            Zone::Plant plant;
            plant.type=PlantCaveGrowth+li*CF::Kinds+kind;
            plant.position={Fixed(wx)+.5f,Fixed(wy)+.5f,Fixed(top+1)};
            plant.rotation=float((h>>12)%360u);
            plant.scale=g.scale*(kind>=4?.9f+.3f*float((h>>21)%64u)/63.f:.72f+.56f*float((h>>21)%64u)/63.f);   // patch 712: a wider spread of sizes
            if(g.sway)plant.flags|=1<<PlantFlagSway;
            if(g.glow)plant.flags|=1<<PlantFlagEmissive;
            plant.daylight=stone?158.f:178.f;
            z.m_plants.push_back(plant);
        }
    }
}
