// 2.2.11: the ward's inn, bakery and hamlet garden in a revision-7 town, included by
// WollayWard.cpp inside its anonymous namespace before furnish(), which calls furnishWardRefit at
// the end of its revision-7 object list (every object here is appended after the existing ones,
// so no earlier saved slot moves). No rand() draw.
//  - The inn (InnRooms.h): three more guest beds, the keeper's bed, a bedside table in every
//    guest room, a second table with stools in the common room, lamps upstairs, and each room's
//    number on the hall wall beside its door.
//  - The bakery (the player: "This building looks empty but she's supposed to be a cook"): a kitchen and
//    eatery: the stew pot at the oven's mouth, a work table with the day's baking, a bread shelf on
//    the back wall, a serving counter with loaves inside the front, a table with stools to eat at,
//    and a barrel by the flour sack.
//  - The hamlet garden (the player: "Idk what this land is supposed to be. If it's a farm or something"):
//    the fenced plot where a hamlet has no forge is a kitchen garden in crop, two crops in the
//    dug rows, with Alpha's scarecrow in the middle and seed and water by the gate.
namespace ward_refit {
struct Put {
    Zone &zone; const TownPlan &town; int base;
    bool owns(WardPoint p) const {
        return wardX(town,p)/256==zone.m_position[0] && wardY(town,p)/256==zone.m_position[1];
    }
    plasma::Vector<3,Fixed> at(WardPoint p,float dz) const {
        return {Fixed(wardX(town,p))+.5f,Fixed(wardY(town,p))+.5f,Fixed(wardFloor(town,base,p))+dz};
    }
    int turn(int rotation) const { return town.turn ? (3-rotation)&3 : rotation; }
    void object(int type,WardPoint p,float lift,float w,float d,float h,int rotation,int tag=0) const {
        if(!owns(p)) return;
        Zone::Object o;
        o.type=type;o.size={w,d,h};o.position=at(p,lift);o.rotation=turn(rotation);o.unused38=tag;
        zone.m_objects.push_back(o);
    }
    void lamp(WardPoint p,float lift) const {
        if(!owns(p)) return;
        Zone::Plant l;
        l.type=PlantLantern02;l.position=at(p,lift);l.scale=.075f;l.daylight=255.f;l.rotation=0.f;
        l.flags=1<<PlantFlagEmissive;l.color=plasma::Vector<3,float>(.68f,.48f,.28f);
        zone.m_plants.push_back(l);
    }
    void plant(int type,WardPoint p,float lift,float scale,unsigned flags,float rotation=0.f) const {
        if(!owns(p)) return;
        Zone::Plant q;
        q.type=type;q.position=at(p,lift);q.scale=scale;q.rotation=rotation;q.daylight=255.f;q.flags=flags;
        zone.m_plants.push_back(q);
    }
    void ware(int category,int id,int material,WardPoint p,float lift,float length,int rotation=0) const {
        if(!owns(p)) return;
        Zone::ObjectState d;
        d.type=StaticObjectTable;d.unused38=wares::encode(category,id,material);
        d.position=at(p,lift);d.rotation=turn(rotation);d.size={length,length,length};
        zone.m_guildDisplays.push_back(d);
    }
    // A render-only board (ShopSignModel.inl) whose top edge is at lift, its face across axis.
    void board(int tag,WardPoint p,float lift,float du,float dv,float offU,float offV,float limit) const {
        if(!owns(p)) return;
        Zone::ObjectState d;
        d.type=StaticObjectTable;d.unused38=tag;
        auto pos=at(p,lift);
        // Plan direction (u,v) to world (x,y): the ward is transposed in a turned town.
        const float ox=town.turn?offV:offU,oy=town.turn?offU:offV;
        pos[0]+=Fixed(ox);pos[1]+=Fixed(oy);
        d.position=pos;d.rotation=0;
        d.size={town.turn?dv:du,town.turn?du:dv,limit};
        zone.m_guildDisplays.push_back(d);
    }
};

inline void inn(const Put &put) {
    using namespace inns;
    // Rooms 2..4 (room 1's bed is the ward's own, refitted), heads to the front wall.
    for(int r=1;r<Rooms;++r) put.object(StaticObjectBed,at(rooms[r].bedX,8),Upper+1,2.f,3.f,1.f,2,BedTag|(r+1));
    // The keeper's room at the back, beside the warm chimney breast.
    const int bedY=inns::hallWall(put.town,-8,-11);
    // If the deeper row belongs to a different saved zone, rotate the keeper's bed away from the leaf.
    put.object(StaticObjectBed,at(2,bedY),Upper+1,2.f,3.f,1.f,bedY==-8?1:0,KeeperBed);
    // Patch 733 (the player: "This back room in the inn that doesn't have a room number doesn't have the wardrobe
    // against the wall"): the cupboard stood at (6,-9), in the middle of the keeper's floor. It stands with its
    // back to the back wall now (the wall's inner row is y -13), its doors to the room, between the bed and the
    // chimney breast. Where a zone edge runs between the two places it keeps the old one, so the object stays in
    // the zone it was generated in.
    const auto wardrobe=inns::sameZone(put.town,at(6,-9),at(6,-13))?at(6,-13):at(6,-9);
    put.object(StaticObjectCupboard,wardrobe,Upper+1,1.8f,1.f,2.f,0);
    // A bedside table at every guest bed's head.
    for(int r=0;r<Rooms;++r) put.object(StaticObjectBedTable,at(rooms[r].tableX,9),Upper+1,1.f,1.f,1.f,2);
    // A second table in the common room with a stool each side, by the stew pot.
    put.object(StaticObjectTable,at(-3,-3),1,3.f,2.f,1.2f,0);
    put.object(StaticObjectStool,at(-5,-3),1,1.f,1.f,.8f,1);
    put.object(StaticObjectStool,at(-1,-3),1,1.f,1.f,.8f,3);
    // Lamps upstairs: over every room, the hall and the keeper's room (put out by day, as the
    // street lamps, by burningPlantLamp).
    for(const auto &r:rooms) put.lamp(at(r.a+2,5),float(Upper)+3.6f);
    put.lamp(at(-6,-4),float(Upper)+3.6f);
    put.lamp(at(6,-1),float(Upper)+3.6f);
    put.lamp(at(5,-6),float(Upper)+3.6f);
    // 2.2.222: the front desk's lamp, ledger and bell are part of its model (InnRooms.h DeskTag); the
    // loose candle that stood on the old desk at (-7,6) would now hang in the air.
    // The room's number on the hall wall beside its door, facing the hall (the frame's -y, the
    // ward's +v). The wall block's hall face is half a block from its centre; the plaque stands
    // just clear of it, its face along the wall (u).
    for(int r=0;r<Rooms;++r)
        put.board(signs::encode(PlaqueTrade+r+1),at(rooms[r].door-1,guestWall(put.town)),float(Upper)+3.5f,1.f,0.f,0.f,.64f,.75f);
}

inline void bakery(const Put &put) {
    // The ward bakery (46,13), front +v; frame x=u-46, y=v-13. The oven's mouth is at y=-3
    // (x 4..6), the baker's own place is the room's middle (wardOven), the door at y=6.
    auto b=[](int x,int y){ return WardPoint{46+x,13+y}; };
    // The stew pot on the hearth stones in front of the oven's mouth.
    // 2.2.16 (the player: "the big pot at the bakery merged into the wall"): the pot model is 34 x 28
    // voxels, 3.3 x 2.7 blocks at the inn's scale: one row out from the oven's mouth it sank a block
    // into the oven's face, and in a turned town its long side ran into it. Now 2.6 x 2.1, a row
    // further out, its long side along the oven in every town.
    put.plant(PlantInnStewPot,b(5,-1),1,.076f,0,put.town.turn ? 270.f : 180.f);
    // Serving counter inside the front, right of the door, loaves on it.
    put.object(StaticObjectCounter,b(4,3),1,3.f,1.f,1.1f,2);
    put.ware(ItemCategoryConsumable,ConsumablePumpkinMuffin,0,b(3,3),2.1f,.45f);
    put.ware(ItemCategoryConsumable,ConsumableCookie,0,b(4,3),2.1f,.4f);
    put.ware(ItemCategoryConsumable,ConsumablePumpkinMuffin,0,b(5,3),2.1f,.45f);
    // Work table by the oven with the day's baking and a pumpkin waiting.
    put.object(StaticObjectTable,b(2,-3),1,3.f,1.5f,1.2f,0);   // 2.2.16: 2 wide, the muffin stood off its edge
    put.ware(ItemCategoryMaterial,MaterialItemPumpkin,0,b(2,-3),2.22f,.6f);
    put.ware(ItemCategoryConsumable,ConsumablePumpkinMuffin,0,b(3,-3),2.22f,.45f);
    // Bread shelf on the back wall, between the windows, loaves on its top.
    put.object(StaticObjectShelf1,b(-1,-5),1,2.4f,.8f,2.2f,2);   // 2.2.16: 3.2 drew 1.6 deep, into the wall
    put.ware(ItemCategoryConsumable,ConsumablePumpkinMuffin,0,b(-2,-5),3.22f,.45f);
    put.ware(ItemCategoryConsumable,ConsumableCookie,0,b(0,-5),3.22f,.4f);
    // A table with stools to eat at, on the left.
    put.object(StaticObjectTable,b(-4,-1),1,2.f,2.f,1.2f,0);
    put.object(StaticObjectStool,b(-6,-1),1,1.f,1.f,.8f,1);
    put.object(StaticObjectStool,b(-2,-1),1,1.f,1.f,.8f,3);
    put.ware(ItemCategoryConsumable,ConsumableGinsengSoup,0,b(-4,-1),2.22f,.5f);
    // A barrel in the back-left corner, by the flour sack.
    put.object(StaticObjectBarrel,b(-6,-5),1,1.4f,1.4f,1.7f,0);
    // A lamp over the counter.
    put.lamp(b(4,2),6.f);
}

// Patch 725 (the player, 2026-12-09, of the ward cottage by night, its keeper at home: "This is also just a house
// with a bed and a shop keep inside of it selling food and it feels out of place ... the house is so
// boring ... if it's a house for aethsetics, it shouldnt look so dumb"). The cottage was one bare room
// fifteen by thirteen with a bed and a cupboard. It is the market grill keeper's home and is furnished as
// one: a table laid for supper under the side window with two stools, a shelf of crockery between the
// back windows, a blanket crate at the bed's foot and a stool beside it, her stores inside the door
// (a barrel, a sack and an open crate of the day's mushrooms), a jar of flowers and a hanging lamp. The
// way from the door to her standing place (wardHome) and on to the bed stays clear. Appended after the
// ward's other pieces, so no earlier object's place in the zone changes.
inline void cottage(const Put &put) {
    // The ward cottage (19,47), front -v (the door at v=39); frame x=u-19, y=v-47, the back wall at y=+8.
    auto c=[](int x,int y){ return WardPoint{19+x,47+y}; };
    put.object(StaticObjectTable,c(4,-3),1,2.f,3.f,1.2f,1);
    put.object(StaticObjectStool,c(2,-3),1,1.f,1.f,.8f,1);
    put.object(StaticObjectStool,c(4,-6),1,1.f,1.f,.8f,2);
    put.ware(ItemCategoryConsumable,ConsumableGinsengSoup,0,c(4,-3),2.22f,.5f);
    put.ware(ItemCategoryConsumable,ConsumableCookie,0,c(4,-2),2.22f,.4f);
    put.object(StaticObjectShelf1,c(0,7),1,2.4f,.8f,2.2f,0);
    put.ware(ItemCategoryConsumable,ConsumablePumpkinMuffin,0,c(0,7),3.22f,.45f);
    put.object(StaticObjectCrate,c(-5,0),1,1.4f,1.4f,1.1f,0);
    put.object(StaticObjectStool,c(-2,4),1,1.f,1.f,.8f,1);
    put.object(StaticObjectBarrel,c(-6,-6),1,1.4f,1.4f,1.7f,0);
    put.object(StaticObjectSack,c(-4,-6),1,1.4f,1.2f,1.2f,0);
    put.object(StaticObjectOpenCrate,c(-6,-4),1,1.5f,1.5f,1.2f,1);
    put.object(StaticObjectVase3,c(6,6),1,1.f,1.f,1.2f,0);
    put.object(StaticObjectBench,c(6,2),1,1.f,3.f,.8f,3);
    put.lamp(c(0,1),6.f);
}

inline void garden(const Put &put) {
    // The forge plot (76,47), 9 x 10, fenced at 10 / 11 with its gate toward the lane (-v).
    // Ash furrows every third column (wardVoxel); the crops stand in the soil rows between them.
    static const int crops[]={PlantPumpkinLeaves,PlantWheat,PlantCorn,PlantBeanTendril,PlantPineappleLeaves};
    const unsigned key=put.town.key;
    const int first=crops[(key>>13)%5u],second=crops[((key>>13)%5u+2u)%5u];
    auto scale=[](int crop){ return crop==PlantPumpkinLeaves?.1f:crop==PlantPineappleLeaves?.15f:.2f; };
    auto sway=[](int crop){ return crop==PlantWheat || crop==PlantCorn ? (1u<<PlantFlagSway) : 0u; };
    for(int du=-9;du<=9;++du) for(int dv=-9;dv<=9;++dv) {
        if(du%3==0) continue;                          // the furrow
        if(magnitude(du)<=1 && magnitude(dv)<=1) continue; // the scarecrow's ground
        if((dv&1)==0) continue;                        // one plant every other block along the row
        const bool gateWalk=dv<=-7 && magnitude(du)<=2;
        if(gateWalk) continue;
        // The garden hand's four work stops (villagers.md: {71,42},{81,44},{72,52},{80,52}) stay clear.
        bool stop=false;
        for(const WardPoint s:{WardPoint{71,42},WardPoint{81,44},WardPoint{72,52},WardPoint{80,52}})
            stop|=76+du==s.u && magnitude(47+dv-s.v)<=1;
        if(stop) continue;
        const int crop=farm::designated(put.town)?((du+dv)&2?PlantCornflower:PlantTulipsColorful):dv<0?first:second;
        const unsigned spin=landHash(key,du,dv);
        put.plant(crop,{76+du,47+dv},1,scale(crop),(1u<<PlantFlagNeedsSupport)|sway(crop),float(spin%360u));
    }
    // Alpha's scarecrow (its creature model, drawn as a fitting: ShopSignModel.inl) in the middle.
    if(!farm::designated(put.town) && put.owns({76,47})) {
        Zone::ObjectState d;
        d.type=StaticObjectTable;d.unused38=signs::Scarecrow;
        d.position=put.at({76,47},1);d.rotation=put.turn(0);d.size={2.8f,0.f,0.f};
        put.zone.m_guildDisplays.push_back(d);
    }
    // A sack of seed and a water barrel inside the gate.
    put.object(StaticObjectSack,{72,39},1,1.4f,1.2f,1.2f,0);
    put.object(StaticObjectBarrel,{80,39},1,1.4f,1.4f,1.7f,0);
}

// Patch 733 (the player: "for being a market, there's literally only 1 table, and there's only ever like 1 crop
// on it. Fix that"). The ward market was a roofed slab with the grill, one counter and one crate. It now
// holds nine produce stalls, each laid full with three of one kind of crop that can be bought where it
// lies (ShopWares.h ForSale, "Purchase (E)"): five along the back under the roof, one at each end, and two
// in the open at the front corners. The ways the grill keeper and the hauler walk (wardMarket 74,20,
// wardStock 69,15, wardShelter 68,17, the grill 75,17, the counter 78..82,18) stay clear, and the hauler
// still lays the day's load on the old counter (MarketProduceDisplay.h). Appended after every earlier
// piece, so no earlier object's place in the zone changes.
inline void market(const Put &put) {
    struct Stall { WardPoint at; int rotation; int goods[3]; float length; };
    static const Stall stalls[]={
        {{66,10},0,{MaterialItemPumpkin,MaterialItemPumpkin,MaterialItemPumpkin},.62f},
        {{70,10},0,{farm::Cabbage,farm::Cabbage,farm::Cabbage},.55f},
        {{74,10},0,{farm::Melon,farm::Melon,farm::Melon},.62f},
        {{78,10},0,{farm::Carrot,farm::Carrot,farm::Carrot},.55f},
        {{82,10},0,{farm::CornCob,farm::CornCob,farm::CornCob},.55f},
        {{64,15},1,{farm::Berries,farm::Berries,farm::Berries},.5f},
        {{84,15},3,{MaterialItemPineapple,MaterialItemPineapple,MaterialItemPineapple},.62f},
        {{66,22},2,{MaterialItemMushroom,MaterialItemGinsengRoot,MaterialItemMushroom},.5f},
        {{84,22},2,{MaterialItemOnionSlice,MaterialItemRadishSlice,MaterialItemPricklyPear},.5f},
    };
    int n=0;
    for(const Stall &s:stalls) {
        const int type=StaticObjectMarketStand1+n++%3;
        put.object(type,s.at,1,3.f,1.5f,2.7f,s.rotation);
        // Three wares along the stall's board, a block apart, resting on it (the renderer seats them).
        for(int k=-1;k<=1;++k) {
            const WardPoint p=(s.rotation&1)?WardPoint{s.at.u,s.at.v+k}:WardPoint{s.at.u+k,s.at.v};
            if(!put.owns(p)) continue;
            Zone::ObjectState d;
            d.type=StaticObjectTable;
            d.unused38=wares::encode(ItemCategoryMaterial,s.goods[k+1],0)|wares::ForSale;
            d.position=put.at(p,1.f+furniture::top(type,3.f)+.12f);d.rotation=put.turn((s.rotation+k+4)&3);
            d.size={s.length,s.length,s.length};
            put.zone.m_guildDisplays.push_back(d);
        }
    }
}
}

void furnishWardRefit(Zone &zone,const TownPlan &town,int base) {
    if(!inns::applies(town)) return;
    const ward_refit::Put put{zone,town,base};
    ward_refit::inn(put);
    ward_refit::bakery(put);
    if(hamletWard(town)) ward_refit::garden(put);
    ward_refit::cottage(put);   // patch 725: last, after every earlier piece
    // Patch 725: two lanterns over the ward stable's aisle (98,47), so its boxes and horses can be seen
    // from the door at noon (plants, so no object's place changes).
    put.lamp(WardPoint{98,44},6.f);
    put.lamp(WardPoint{98,51},6.f);
    ward_refit::market(put);    // patch 733: last
}
