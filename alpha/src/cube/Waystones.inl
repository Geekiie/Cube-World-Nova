// Patch 712 (the player, 2026-12-07: "Put teleport runestones at the bottoms of the staircases for each floor including
// the entrance that get connected/activated when you interact with them to make them available (the first floor
// one at the entrance being active from the start.) Make a special menu for those teleport stones to teleport
// between the floors, switching between the floor maps as you select different stones to teleport to. When you
// teleport, make a cool effect around and on your character before teleporting.")
//
// A waystone stands on every linked floor's Landing, at the foot of its stair (an expedition fixture, slot 16:
// CavernWorksites.h Waystone). The first floor's is awake from the start; a deeper one is woken by the first
// traveler to touch it, for the whole town (the town ledger's two spare bytes hold the floors woken). A woken
// stone opens the waystone menu (WaystoneView.inl) with every woken floor and the town above; the traveler's
// choice comes back as a use of the same stone (WaystoneTravel) and carries them to that floor's stone, or to
// the head of the town's stair. Also here: the chest in the hall behind each keeper's doors.
// Included in town_depths before ExpeditionFixtures.inl.
// Where floor f's stone stands (floor-local x, town-relative row, height over the floor's bed), and where a
// traveler arrives before it.
struct StoneFrame {caverns::Plan plan;bool north=false,flip=false;int origin=0;};
StoneFrame stoneFrame(const Zone &z,int f) {return {relief(z,f),northOf(z,f),sign(f)<0,originOf(z,f)};}
// (Of the frame alone, so the menu's chart can be drawn on a worker thread.)
bool spotIn(const StoneFrame &s,int &x,int &y,int &h,bool arrival) {
    namespace S=caverns::grand_stair;
    const auto &G=caverns::landscape::grid(s.plan,false);
    auto row=[&](int v){return s.origin+S::yAt(s.north,v);};
    // Beside the way out of the Landing, past its stands, crates and cart and short of its far lamps (the first
    // seats stood inside the provisioner's stand: a traveler arrived on its awning). Nothing built or grown may
    // stand within two blocks of the stone or of where a traveler arrives.
    static constexpr int seats[][2]={{7,22},{-6,26},{6,25},{9,25},{0,26},{-5,23},{4,19},{-4,19},{0,21},{0,16}};
    auto clear=[&](int cx,int cy) {
        if(!G.inside(cx,cy))return false;
        const auto &c=G.at(cx,cy);
        if(!(c.flags&caverns::landscape::Open) || (c.flags&caverns::landscape::Wet) || c.roof-c.ground<6)return false;
        for(const auto &m:G.marks) {
            const int reach=int(m.radius)+2;
            if(std::abs(int(m.x)-cx)<=reach && std::abs(int(m.y)-cy)<=reach)return false;
        }
        return true;
    };
    for(const auto &seat:seats) {
        const int sx=seat[0],sy=row(S::Foot+seat[1]);
        if(!clear(sx,sy))continue;
        x=sx;y=sy;h=G.at(sx,sy).ground;
        if(arrival) {
            // Three paces toward the middle of the way (or the other side of a stone that stands in it), on open ground.
            const int ax2=sx+(sx>0?-3:3),ay2=row(S::Foot+seat[1]+2);
            if(clear(ax2,ay2)){x=ax2;y=ay2;h=G.at(ax2,ay2).ground;}
            else if(G.inside(sx,row(S::Foot+seat[1]+3)) && (G.at(sx,row(S::Foot+seat[1]+3)).flags&caverns::landscape::Open))
                {y=row(S::Foot+seat[1]+3);h=G.at(sx,y).ground;}
        }
        return true;
    }
    return false;
}
bool waystoneSpot(const Zone &z,int f,int &x,int &y,int &h,bool arrival=false) {
    if(!linked(z) || f<0 || f>=z.m_depthPlan.count)return false;
    return spotIn(stoneFrame(z,f),x,y,h,arrival);
}
// The fixtures of a linked town in this zone: each floor's waystone, and the keeper's chest in the door hall.
void furnishLinked(World &w,Zone &z) {
    namespace K=caverns::link_stair;
    for(int f=0;f<z.m_depthPlan.count;++f) {
        int x=0,y=0,h=0;
        if(waystoneSpot(z,f,x,y,h)) {
            const int wx=ax(z,f,x),wy=z.m_depthTownY+y;
            if(owns(z,wx,wy)) {
                Zone::Object o;o.type=StaticObjectRuneStone;o.rotation=0;o.size={2.25f,2.25f,5.f};
                o.active=f==0?1:0;o.unused38=ExpeditionMark|(f<<8)|Waystone;
                o.position={Fixed(wx)+.5f,Fixed(wy)+.5f,Fixed(base(z,f)+h+1)};
                z.m_objects.push_back(o);
            }
        }
        const auto gate=gateSite(z,f);
        if(!gate.valid)continue;
        const int cx=ax(z,f,f+1==z.m_depthPlan.count?-6:0),cy=z.m_depthTownY+gateRow(z,f,gate,K::LegTop+3);
        if(!owns(z,cx,cy))continue;
        const auto p=relief(z,f);
        Zone::Object o;o.type=StaticObjectChest;o.rotation=northOf(z,f)?2:0;o.size={3.f,2.f,2.f};
        o.unused38=ExpeditionMark|(f<<8)|VaultChest;
        o.position={Fixed(cx)+.5f,Fixed(cy)+.5f,Fixed(base(z,f)+1)};
        const int level=std::max(1,int(z.cell.level))+3*f+2;
        const auto key=caverns::hash(p.seed,gate.gateW,f);
        o.active=StaticObjectStockedChest;o.inventory.m_inventoryTabs.resize(5);
        Item coat;coat.category=ItemCategoryChest;coat.id=0;
        static constexpr int cloth[]={ItemMaterialIron,ItemMaterialLinen,ItemMaterialCotton};
        coat.material=static_cast<unsigned char>(cloth[key%3u]);coat.level=static_cast<short>(level);
        coat.rarity=f+1==z.m_depthPlan.count?ItemRarityYellow:ItemRarityPurple;
        coat.modifier=int((key>>8)%1000u);o.inventory.add(coat);
        Item ring;ring.category=ItemCategoryRing;ring.id=0;ring.material=ItemMaterialSilver;
        ring.rarity=ItemRarityPurple;ring.modifier=int(key%1000u);ring.level=coat.level;o.inventory.add(ring);
        Item cube;cube.category=ItemCategoryMaterial;cube.id=MaterialItemSpirit;
        cube.material=static_cast<unsigned char>(ItemMaterialFireSpirit+((key>>10)%4u));
        cube.rarity=ItemRarityBlue;cube.level=coat.level;o.inventory.add(cube);
        o.inventory.add(w.randomItem(level+1,f+1==z.m_depthPlan.count?ItemRarityPurple:ItemRarityBlue));
        z.m_objects.push_back(o);
    }
}
std::wstring waystonePrompt(const Zone::Object &o) {return o.active?L"Teleport from the waystone":L"Attune the waystone";}
// A touch on a waystone: a sleeping one wakes (for the town); a woken one shows the traveler where it can send them.
void touchWaystone(World &w,Zone &z,Creature &player,int index,ServerUpdates &out) {
    const auto &o=z.m_objects[index];
    const int f=(o.unused38>>8)&15;
    Ledger state;
    if(!readLedger(w,z.m_depthTownX,z.m_depthTownY,state))return;
    const auto &g=paletteOf(relief(z,f));
    if(!(waystoneMask(state)&(1u<<f))) {
        if(f<8)state.reserved[0]|=static_cast<unsigned char>(1u<<f);
        else state.reserved[1]|=static_cast<unsigned char>(1u<<(f-8));
        if(!saveLedger(w,z.m_depthTownX,z.m_depthTownY,state))return;
        sections(w,z.m_depthTownX,z.m_depthTownY,[&](Zone &s){syncWaystones(s,state,&out);});
        burst(out,o.position+Point(Fixed(0),Fixed(0),Fixed(2)),g.glow,34,SoundMagic02,1.12f,2.4f);
        ServerUpdates::SoundPacket chime;
        chime.position=plasma::Vector<3,float>(o.position);chime.sound=SoundLevelUp2;chime.pitch=1.3f;chime.volume=.6f;
        out.sounds.push_back(chime);
    }
    ServerUpdates::ScarPassage page{};
    page.reply=WaystonePage;page.player=player.m_id;page.worldSeed=w.getSeed();page.position=o.position;
    page.layer=f;page.move=index;page.depth=z.m_depthPlan.count;page.discoveries=waystoneMask(state);
    page.archiveDone=state.clear;page.anchor=(static_cast<long long>(z.m_position[0])<<32)|unsigned(z.m_position[1]);
    out.scarPassages.push_back(page);
}
// The traveler's choice at a woken waystone (WorldUpdate.cpp, a use of the stone with WaystoneTravel): destination
// 0 is the head of the town's stair, f+1 floor f's stone.
bool waystoneTravel(World &w,Zone &z,Creature &player,int index,int destination,ServerUpdates &out) {
    if(w.m_client || index<0 || index>=int(z.m_objects.size()))return false;
    const auto &o=z.m_objects[index];
    if(!expeditionFixture(o.unused38) || (o.unused38&255)!=Waystone || !o.active || !linked(z) ||
       player.m_entityData.hostilityType!=HostilityPlayer || player.m_entityData.hp<=0.f)return false;
    Ledger state;
    if(!readLedger(w,z.m_depthTownX,z.m_depthTownY,state))return false;
    const int from=(o.unused38>>8)&15;
    Point to;
    if(destination==0) {
        const int lip=caverns::grand_stair::yAt(mine_country::northernTown(z.m_depthTownY),caverns::grand_stair::Head-3);
        to={Fixed(z.m_depthTownX)+.5f,Fixed(z.m_depthTownY+lip)+.5f,Fixed(z.m_depthGrade+1)};
    } else {
        const int f=destination-1;
        int x=0,y=0,h=0;
        if(f<0 || f>=z.m_depthPlan.count || f==from || !(waystoneMask(state)&(1u<<f)) || !waystoneSpot(z,f,x,y,h,true))return false;
        to={Fixed(ax(z,f,x))+.5f,Fixed(z.m_depthTownY+y)+.5f,Fixed(base(z,f)+h+1)};
    }
    const auto &g=paletteOf(relief(z,from));
    burst(out,player.m_entityData.position+Point(Fixed(0),Fixed(0),Fixed(1)),g.glow,40,SoundMagic02,.7f,1.6f);
    ServerUpdates::ScarPassage cue{};
    cue.worldSeed=w.getSeed();cue.player=player.m_id;cue.reply=WaystoneArrive;cue.position=to;cue.layer=destination;
    out.scarPassages.push_back(cue);
    player.m_entityData.position=to;
    player.m_entityData.velocity={0.f,0.f,0.f};player.m_entityData.acceleration={0.f,0.f,0.f};
    player.m_fallStartHeight=float(to[2]);
    const auto &there=destination?paletteOf(relief(z,destination-1)):g;
    burst(out,to+Point(Fixed(0),Fixed(0),Fixed(1)),there.glow,40,SoundLevelUp2,1.5f,1.8f);
    return true;
}
std::wstring waystoneFloorName(World &w,int viewerX,int viewerY,int floor) {
    const Zone *z=w.zone(viewerX/256,viewerY/256);
    if(!z || z->m_depthTownX<0 || !linked(*z) || floor<0 || floor>=z->m_depthPlan.count)return {};
    const int look=lookOf(*z,floor);
    const char *title=look>=0?deep_floors::themes[look].name:galleries[z->m_depthPlan.themes[floor]].name;
    return std::wstring(title,title+std::strlen(title));
}
// What the waystone menu shows of a floor (WaystoneView.inl): a small chart of its land drawn from the floor's
// own grid: 0 rock, 1 open ground, 2 water, 3 the Landing and the stair, 4 the keeper's arena, 5 the halls behind
// its doors. px,py: the cell of the floor's stone; kx,ky: of the keeper's arena. The job is made on the game's
// thread and run on a worker: it lays the floor out if it has not been yet.
std::function<bool(WaystoneChart &)> waystoneChartJob(World &w,int viewerX,int viewerY,int floor,int side) {
    const Zone *z=w.zone(viewerX/256,viewerY/256);
    if(!z || z->m_depthTownX<0 || !linked(*z) || floor<0 || floor>=z->m_depthPlan.count || side<16)return {};
    const StoneFrame frame=stoneFrame(*z,floor);
    const auto &tone=paletteOf(frame.plan);
    const int glow=(int(tone.glow[0])<<16)|(int(tone.glow[1])<<8)|int(tone.glow[2]);
    const int townX=z->m_depthTownX,townY=z->m_depthTownY,bed=base(*z,floor);
    return [frame,glow,side,townX,townY,bed](WaystoneChart &chart) {
        namespace L=caverns::landscape;
        namespace S=caverns::grand_stair;
        const auto &G=L::grid(frame.plan,false);
        const float step=float(std::max(G.w,G.h))/float(side);
        const float ox=float(G.x0)-(float(side)*step-float(G.w))*.5f,oy=float(G.y0)-(float(side)*step-float(G.h))*.5f;
        chart.glow=glow;chart.side=side;
        // Patch 713: column c of the chart runs east from worldX0 (an odd floor's grid is mirrored across x).
        chart.step=step;chart.worldY0=float(townY)+oy;
        chart.worldX0=frame.flip?float(townX)-ox-float(side)*step:float(townX)+ox;
        chart.zLow=bed-36;chart.zHigh=bed+55;
        chart.cells.assign(std::size_t(side*side),0);
        for(int j=0;j<side;++j)for(int i=0;i<side;++i) {
            // The best of the cells this square covers (so thin passages still show).
            unsigned char best=0;
            const int x0=int(std::floor(ox+float(i)*step)),x1=int(std::floor(ox+float(i+1)*step));
            const int y0=int(std::floor(oy+float(j)*step)),y1=int(std::floor(oy+float(j+1)*step));
            for(int y=y0;y<=y1 && best<4;y+=std::max(1,(y1-y0)/3))for(int x=x0;x<=x1 && best<4;x+=std::max(1,(x1-x0)/3)) {
                if(!G.inside(x,y))continue;
                const auto &c=G.at(x,y);
                if(!(c.flags&L::Open))continue;
                unsigned char v=1;
                if(c.flags&L::Wet)v=2;
                if(c.more&L::Haven)v=3;
                if(c.flags&L::Lair)v=4;
                if((c.flags&L::Pad) && (c.more&L::Street) && S::along(frame.north,y-frame.origin)>S::Foot+S::Reach)v=5;
                best=std::max(best,v);
            }
            // World east is +x; an odd floor's grid is mirrored across x.
            chart.cells[std::size_t(j*side+(frame.flip?side-1-i:i))]=best;
        }
        auto cellOf=[&](int x,int y,int &cx,int &cy) {
            cx=std::clamp(int((float(x)-ox)/step),0,side-1);cy=std::clamp(int((float(y)-oy)/step),0,side-1);
            if(frame.flip)cx=side-1-cx;
        };
        int sx=0,sy=0,sh=0;
        if(spotIn(frame,sx,sy,sh,false))cellOf(sx,sy,chart.px,chart.py);else{chart.px=chart.py=-1;}
        cellOf(G.lairX,G.lairY,chart.kx,chart.ky);
        return true;
    };
}
