// 2.2.11 (the player: "Shop signs are still stuck in walls", screenshot c51c44d2: the ward inn's hanging
// INN board flush against its facade). Included by WollayWard.cpp after OrganicFrontage.inl.
//
// Cause: the ward's inn and forge still hung Alpha's plant signs (PlantInnSign, PlantSmithySign)
// from a hook in the porch beam, one block in front of the facade. Alpha's sign model carries its
// own wall plate and arm; its plant rotation was (-1-rotate(r))*90, where rotate() is the
// furniture rule for a turned (transposed) town. A transpose is a reflection, not a rotation, so
// for a plant whose model points along -x at angle 0 the turned angle comes out 180 degrees off:
// in every turned town the arm pointed back into the wall and the board sat in the facade, and in
// the others the porch beam held it a block from the wall, under the porch roof. The street
// counters' own lettered boards (OrganicFrontage.inl hangSign) already compute their direction
// from world columns and hang four blocks out; the ward never used them.
//
// Fix: in a revision-7 ward the Alpha plant signs are not hung. Each ward trade (inn, forge,
// stable, bakery) gets the counters' lettered board on an oak bracket that projects four blocks
// square out of its front corner, above any porch or eave, laid in plan coordinates so the slab
// shuffle and the town's turn cannot bend it, its direction taken from the bracket's own world
// columns (ShopSignModel.inl turns the board along it).
namespace ward_signs {
inline int planX(const TownPlan &t,WardPoint p) { return t.cx+(t.turn ? p.v : p.u); }
inline int planY(const TownPlan &t,WardPoint p) { return t.cy+(t.turn ? p.u : p.v); }

// wall: the facade's corner block (ward point as built); (du,dv): one plan step out of the facade.
static bool hang(World &world,Zone &zone,const TownPlan &town,int base,int trade,WardPoint wall,int du,int dv,int lowZ,int highZ) {
    const WardPoint w0=wardPlan(town,wall);
    const int floor=wardFloor(town,base,wall);
    auto cell=[&](int k){ return WardPoint{w0.u+du*k,w0.v+dv*k}; };
    auto mine=[&](WardPoint q){ return planX(town,q)/256==zone.m_position[0] && planY(town,q)/256==zone.m_position[1]; };
    auto air=[&](WardPoint q,int z){ return world.getBlock(planX(town,q),planY(town,q),floor+z,&zone).blockType()==BlockAir; };
    // The whole bracket is laid by the zone that holds it (a ward building never straddles one
    // across its front corner by more than this; if it does, that zone hangs nothing).
    for(int k=0;k<=4;++k) if(!mine(cell(k))) return false;
    // The lowest height where the facade is solid to hold the arm and the arm and the board under
    // it hang in clear air: under an eave, over a porch roof or an awning.
    // 2.2.16: every course the board reaches (two-line boards hang two blocks), and the board kept
    // inside the arm's last three columns (it reached a fifth column, unchecked, at 3.4 long).
    float length=0.f,height=0.f;
    if(!signs::extent(trade,signs::BracketBoard,length,height)) return false;
    const int drop=int(std::ceil(height-.01f));
    int zb=-1;
    for(int z=lowZ;z<=highZ && zb<0;++z) {
        if(air(cell(0),z)) continue;
        bool clear=true;
        for(int k=1;k<=4 && clear;++k) clear=air(cell(k),z);
        for(int k=2;k<=4 && clear;++k) for(int j=1;j<=drop && clear;++j) clear=air(cell(k),z-j);
        if(clear) zb=z;
    }
    if(zb<0) return false;
    for(int k=1;k<=4;++k) {
        const auto q=cell(k);
        const int x=planX(town,q),y=planY(town,q);
        world.setBlock(x,y,floor+zb,Block(pigment(Material::DarkWood,town,q,zb),BlockBuilding),&zone);
        organic_build::keep(world,zone,x,y,floor);
    }
    const auto mid=cell(3),inner=cell(1),outer=cell(4);
    Zone::ObjectState board;
    board.type=StaticObjectTable;board.unused38=signs::encode(trade);
    board.position={Fixed(planX(town,mid))+.5f,Fixed(planY(town,mid))+.5f,Fixed(floor+zb)};
    board.rotation=0;
    board.size={float(planX(town,outer)-planX(town,inner)),float(planY(town,outer)-planY(town,inner)),signs::BracketBoard};
    zone.m_guildDisplays.push_back(board);
    return true;
}

static void hangAll(World &world,Zone &zone,const TownPlan &town,int base) {
    if(!organic::active(town)) return;
    // The inn: its front (v=37) faces the lane (-v); the corner post at u=32.
    hang(world,zone,town,base,settlement::Innhouse,{32,37},0,-1,8,12);
    // The forge (not in a hamlet, whose plot is a garden): front v=37, corner u=67.
    // 2.2.15: its board names the customization bench inside (43), and the artificer's adapting in a
    // market town and up (44); CustomizationBench.h. Older revisions never reach here.
    if(!hamletWard(town)) hang(world,zone,town,base,settlement::tierOf(town)>=settlement::TownTier?44:43,{67,37},0,-1,6,12);
    // The stable: front v=39, corner u=91.
    // (Patch 725: board 46, "STABLE"; 41 now reads "WAGON RIDES" for the town's one wagon office.)
    hang(world,zone,town,base,46,{91,39},0,-1,5,11);
    // The bakery across the lane: front v=19 faces +v; corner u=38. Above head height.
    hang(world,zone,town,base,40,{38,19},0,1,6,9);
    // Patch 725 (the player, 2026-12-09, two screenshots of the market canopy: "The black thing in these photos
    // is a sign that's, again, stuck in the wall. This was an issue a while back, you were supposed to fix
    // this already"). 2.2.11 moved the inn's and the forge's boards out of their walls and left the third
    // of Alpha's plant signs, the market's, where the first ward put it: at {85,20}, which is the canopy's
    // own corner post, so the sign's plate and arm stood inside the post. That plant sign is no longer made
    // in a revision-7 ward (WollayWard.cpp); the market gets a lettered board on a bracket like the other
    // trades, out from the lane-side corner post along the canopy's front (away from the stall), from the
    // other front post where that side is built on.
    if(!hang(world,zone,town,base,45,{85,20},1,0,4,5)) hang(world,zone,town,base,45,{63,20},-1,0,4,5);
}
}
