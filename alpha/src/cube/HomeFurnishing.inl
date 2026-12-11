// 2.2.9 (house-interiors; the player: "Please stop making all houses inside just feel like boxes with
// people standing inside and some stuff along the walls"): a revision-7 home's furniture, laid out
// by HomeInteriors.h as groupings in its rooms. Included by OrganicFrontage.inl before build(),
// which calls furnishRooms for every home of the zone after all its lots are built, so these
// objects are appended after the zone's other objects. The voxels of the rooms (partitions, the
// stair, the hearth, worktops, rugs, beams, hangings) are laid with the shell by layColumn.

// The layout is kept from when the house was laid, so it is not planned twice.
struct RoomsToFurnish { WardHouse house; int floor; unsigned seed,lot; interiors::Layout rooms; };

static int roomObject(const interiors::Piece &p) {
    using namespace interiors;
    switch(p.kind) {
    case Bed: return StaticObjectBed;
    case BedTable: return StaticObjectBedTable;
    case Chest: return StaticObjectChest;
    case Table: return StaticObjectTable;
    case Stool: return StaticObjectStool;
    case Bench: return StaticObjectBench;
    case Shelf: {
        // Alpha's shelf sets: wood, sandstone (savanna), stone (ash country), castle (a seat's townhouse).
        const int set=p.variant/3,i=p.variant%3;
        return set==1 ? StaticObjectSandstoneShelf1+i : set==2 ? StaticObjectStoneShelf1+i :
               set==3 ? StaticObjectCastleShelf1+i : StaticObjectShelf1+i;
    }
    case Cupboard: return StaticObjectCupboard;
    case Barrel: return StaticObjectBarrel;
    case Sack: return StaticObjectSack;
    case Crate: return StaticObjectCrate;
    case OpenCrate: return StaticObjectOpenCrate;
    case Vase: return StaticObjectVase1+(p.variant%StaticObjectVaseCount);
    case SpinningWheel: return StaticObjectSpinningWheel;
    case Loom: return StaticObjectLoom;
    case Desk: return StaticObjectDesktop;
    default: return -1;
    }
}

static void furnishRooms(const Site &s,const interiors::Layout &L,unsigned seed) {
    if(!L.active) return;
    // The house frame in world blocks: frame cell (a,b) spans one block; its centre is a+.5,b+.5.
    const interiors::Frame frame(s.town,s.house);
    auto world=[&](float fx,float fy,Fixed &wx,Fixed &wy) {
        wx=Fixed(frame.x0)+frame.ox(fx,fy);
        wy=Fixed(frame.y0)+frame.oy(fx,fy);
    };
    // Alpha furniture faces -y at rotation 0, +x at 1, +y at 2, -x at 3 (House.cpp interiors).
    auto rotation=[&](int fx,int fy) {
        const float dx=frame.dx(fx,fy),dy=frame.dy(fx,fy);
        return dy<-.5f ? 0 : dx>.5f ? 1 : dy>.5f ? 2 : 3;
    };
    // A thing belongs to the zone that holds the cell its centre is in.
    auto owned=[&](float fx,float fy) {
        return s.owns(s.plan(int(std::floor(fx)),int(std::floor(fy))));
    };
    auto height=[&](int level) { return s.floor+(level ? L.low : 0)+1; };
    for(const auto &p:L.pieces) {
        const int type=roomObject(p);
        if(type<0 || !owned(p.x,p.y)) continue;
        Zone::Object o;
        o.type=type;o.rotation=rotation(p.fx,p.fy);
        world(p.x,p.y,o.position[0],o.position[1]);
        o.position[2]=Fixed(height(p.level));
        o.size={p.sx,p.sy,p.sz};
        // 2.2.16 (the player: "Some things still spawn in walls"): Alpha draws a piece at size[0] / its
        // model's width, so its depth follows the model (a 2.5-wide cupboard drew 1.25 deep in a
        // one-cell row, a 1.2 barrel overhung the next cell, a spinning wheel 1.33 deep): each
        // piece is drawn no larger than the cells it was laid in (FurnitureModels.h).
        {
            const float across=float(p.fy!=0 ? p.x1-p.x0+1 : p.y1-p.y0+1),deep=float(p.fy!=0 ? p.y1-p.y0+1 : p.x1-p.x0+1);
            o.size[0]=furniture::fit(type,p.sx,across-.04f,deep-.04f);
        }
        s.zone.m_objects.push_back(o);
    }
    for(const auto &w:L.wares) {
        if(!owned(w.x,w.y)) continue;
        Zone::ObjectState d;
        d.type=StaticObjectTable;d.unused38=wares::encode(w.category,w.id,w.material);
        world(w.x,w.y,d.position[0],d.position[1]);
        d.position[2]=Fixed(float(s.floor)+w.z);
        d.rotation=int((seed>>7)&3u);d.size={w.length,w.length,w.length};
        s.zone.m_guildDisplays.push_back(d);
    }
    for(const auto &g:L.glows) {
        if(!owned(g.x,g.y)) continue;
        Zone::Plant lamp;lamp.type=PlantLantern02;
        world(g.x,g.y,lamp.position[0],lamp.position[1]);
        lamp.position[2]=Fixed(float(s.floor)+g.z);
        lamp.rotation=0.f;lamp.scale=g.scale;lamp.daylight=255.f;lamp.flags=1<<PlantFlagEmissive;
        lamp.color=plasma::Vector<3,float>(g.r,g.g,g.b);
        s.zone.m_plants.push_back(lamp);
    }
    for(const auto &f:L.flora) {
        if(!owned(f.x,f.y)) continue;
        static const int flowers[]={PlantTulipsColorful,PlantFlowers,PlantCornflower};
        static const int herbs[]={PlantEchinacea2,PlantFlowers};
        Zone::Plant q;
        q.type=f.kind==interiors::PottedHerbs ? herbs[(seed>>12)%2u] : flowers[(seed>>12)%3u];
        world(f.x,f.y,q.position[0],q.position[1]);
        q.position[2]=Fixed(float(s.floor)+f.z);
        q.scale=f.scale;q.rotation=float((seed>>5)%360u);q.daylight=255.f;q.flags=1u<<PlantFlagNeedsSupport;
        s.zone.m_plants.push_back(q);
    }
}
