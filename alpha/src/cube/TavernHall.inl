// The larger ward inns share the shuffled slab of the old inn. Keep every guest
// door, bed and ground-floor seat in place. The hall above the rooms is reached
// from the far landing without passing through a rented room.
namespace tavern_hall {
using M=WardMaterial;
constexpr int Loft=16, Eaves=22, Top=33;
inline bool active(const TownPlan &town) {
    return inns::applies(town) && settlement::tierOf(town)>=settlement::TownTier;
}

inline M hearth(int x,int y,int z) {
    // Two inglenooks on the same flue. Between them the keeper's room has a
    // solid chimney breast. The opening faces the bar and the dice board.
    const int dx=magnitude(x-9),h=z>Loft?z-Loft:z;
    if(z>=28) {
        if(dx==0 && y==-10) return M::Air;
        return z==30 || z==28 ? M::Ash : z>30 ? M::Air : M::Limestone;
    }
    if(y==-9 && h>=1 && h<=5) {
        if(h==5) return M::DarkWood;
        if(h==4) return dx?M::Ashlar:M::Limestone;
        if(h==1) return dx?M::Soot:M::Ember;
        return M::Air;
    }
    if(y==-10 && h>=1 && h<=3) return h==1?M::Ember:M::Soot;
    return z%4==0?M::WeatheredStone:M::Chimney;
}

inline M voxel(const TownPlan &town,WardPoint p,int z,M shell) {
    const int x=p.u-44,y=47-p.v,ax=magnitude(x),ay=magnitude(y+2);
    if(!z) return shell;
    // Keep all walls, brackets and overhangs inside the moving inn parcel.
    if(ax>14 || ay>13) return shell;
    if(magnitude(x-9)<=1 && y>=-11 && y<=-9) return hearth(x,y,z);
    if(x==-14 && (y==-2 || y==-3)) {
        if(z>Top) return M::Air;
        return z==Top ? M::Ash : z%5==0 || z==Top-1 ? M::Limestone : M::Stone;
    }
    if(z<=inns::Upper) {
        // Alpha's square table draws three blocks across and one high. The
        // two leaves meet its outer edges, clear of the stools and aisle.
        if(z==1 && x>=5 && x<=7 && magnitude(y)>=2 && magnitude(y)<=4)
            return x==6 ? M::Canvas : magnitude(y)==4 ? M::Wood : M::Board;
        if(z==1 && magnitude(x-9)<=2 && y==-8) return M::Flagstone;
        if(z<=4 && magnitude(x-9)==2 && y==-9) return z==4?M::Limestone:M::Ashlar;
        if(z==5 && magnitude(x-9)==2 && y==-9) return M::DarkWood;
        // A pair of carved knee braces above the porch, outside the door.
        if(y==11 && ax==3 && z==5) return M::Wood;
        return shell;
    }

    // Turn right off the old stair and climb six three-wide oak treads. Even
    // below the lip of the opening, four full blocks of headroom remain.
    const bool flight=x>=-9 && x<=-4 && y>=-11 && y<=-9;
    if(z<Loft) {
        if(flight) {
            const int tread=inns::Upper+10+x;
            if(z==tread) return M::Wood;
            if(z<tread && y!=-10) return M::DarkWood;
            return M::Air;
        }
        if(z<14) return shell;
        if(ax>13 || ay>12) return M::Air;
        if(ax==13 || ay==12) return z==15 || (ax==13?ay:ax)%3==0 ? M::DarkWood : M::Plaster;
        return inns::wallLine(town,x,y)?M::Plaster:M::Air;
    }
    const bool edge=ax==13 || ay==12;
    if(z==Loft) {
        if(ax>13 || ay>12) return M::DarkWood;
        if(flight && x>=-7) return M::Air;
        if(edge) return M::DarkWood;
        // Woven runners inset flush with the floor. Nothing obstructs the
        // central aisle from the landing or either spectator's route.
        if(x>=-2 && x<=1 && y>=-7 && y<=7)
            return x==-2 || x==1 || magnitude(y)==7 ? M::CanvasLight : M::Canvas;
        if(magnitude(x-9)<=2 && y==-8) return M::Flagstone;
        return M::Board;
    }

    // Main ridge runs along the street. A central cross-gable rises above the
    // porch, leaving the room beneath open to the rafters.
    const int main=Eaves+(13-ay)*3/4;
    const int cross=y>=2 ? Eaves+6-ax : 0;
    const int roof=(std::max)(main,cross);
    if(z>roof) return M::Air;
    if(z==roof) return ax==14 || ay==13 || ay==0 || (cross>=main && ax==0) ? M::TileEdge : M::Roof;
    if(ax>13 || ay>12) return M::Air;
    if(edge) {
        const int along=ax==13 ? ay : ax;
        if(z>=Eaves) {
            const int rise=z-Eaves;
            if(!rise || z==roof-1 || !along || along==rise) return M::DarkWood;
            if(along+magnitude(rise-2)<=2) return M::GlassAmber;
            return M::Plaster;
        }
        if((ax==13 && ay==12) || along%4==0 || z==Eaves-1) return M::DarkWood;
        if(z==Loft+1) return M::Wood;
        if(along%4==2) return M::Plaster;
        if(z==Loft+4) return M::GlassAmber;
        return M::Air;
    }
    if(z==Loft+1 || z==Loft+2) {
        if(x>=-8 && x<=-4 && y>=-12 && y<=-8 && (x==-8 || y==-8 || y==-12)) {
            if(z==Loft+1 || ((x==-8 || x==-4) && y!=-10)) return M::DarkWood;
        }
        if(magnitude(x-9)==2 && y==-9) return M::Ashlar;
    }
    if(z==Loft+1) {
        // Banquet bench and long board on the left, green baize and a brass
        // border for the smaller dice table on the right.
        if(magnitude(y)<=4 && magnitude(x+8)<=1)
            return x==-8?M::CanvasLight:magnitude(y)==4?M::Wood:M::Board;
        if(magnitude(y)<=3 && (x==-11 || x==-5)) return M::Wood;
        if(magnitude(x-6)<=1 && magnitude(y+1)<=1)
            return x==6 && y==-1?M::Patina:x!=6 && y!=-1?M::Bronze:M::Wood;
    }
    if(z==Loft+3 && magnitude(x-9)==2 && y==-9) return M::Ashlar;
    if(z==Loft+4 && magnitude(x-9)==2 && y==-9) return M::Limestone;
    if(z==Loft+5 && magnitude(x-9)==2 && y==-9) return M::DarkWood;
    // Cross ties under the vaulted ceiling, braced and bearing on the posts.
    if(x==-8 || x==0 || x==8) {
        if(z==Eaves+1 || (ay>=9 && z==Eaves+10-ay)) return M::DarkWood;
        if(!ay && z>Eaves+1) return M::Wood;
        if(z==roof-1) return M::DarkWood;
    }
    return M::Air;
}

// Only plants and display wares. Do not insert any object ahead of the ward's
// saved doors or seats. Put owns a point after lot shuffling and town turning.
template<typename Put>
inline void dress(const Put &put) {
    using inns::at;
    for(int floor:{0,Loft}) {
        const auto fire=at(9,-9);
        if(put.owns(fire)) {
            put.plant(PlantTorchYellow,fire,float(floor)+1.68f,.075f,1u<<PlantFlagEmissive,
                      put.town.turn?90.f:0.f);
            put.zone.m_plants.back().color={.99f,.49f,.19f};
        }
        const float table=float(floor)+2.01f;
        const int x=floor?-8:6;
        put.ware(ItemCategoryConsumable,ConsumableGinsengSoup,0,at(x-1,-3),table,.58f);
        put.ware(ItemCategoryConsumable,ConsumableMushroomSpit,0,at(x+1,-2),table,.8f,1);
        put.ware(ItemCategoryConsumable,ConsumablePumpkinMuffin,0,at(x+1,3),table,.55f);
        put.ware(ItemCategoryConsumable,ConsumableCookie,0,at(x-1,3),table,.46f);
    }
    for(int x:{-8,8}) {
        const auto p=at(x,0);
        if(!put.owns(p)) continue;
        put.lamp(p,float(Loft)+4.f);
        put.zone.m_plants.back().color={.70f,.51f,.31f};
    }
    put.ware(ItemCategoryMaterial,MaterialItemCube,ItemMaterialSilver,at(6,-1),Loft+2.01f,.27f,1);
    put.ware(ItemCategoryMaterial,MaterialItemCube,ItemMaterialGold,at(7,0),Loft+2.01f,.25f,2);
    put.ware(ItemCategoryMaterial,MaterialItemNugget,ItemMaterialCopper,at(5,-2),Loft+2.01f,.4f);
}
} // namespace tavern_hall
