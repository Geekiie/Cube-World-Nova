// Alter one entire bay, from its foundation to the slope where its small
// roof meets the main house. The existing center door and the resident's
// table against the right wall keep their exact clearances.
inline WardMaterial workroomVoxel(const WardHouse &h,WardPoint where,int z,unsigned household,unsigned roofKey,
                                  bool rearWalk,WardMaterial old)
{
    using M=WardMaterial;
    const int x=where.u-h.u,y=(where.v-h.v)*h.front;
    const int d=h.halfV,w=h.halfU;
    if(rearWalk && y==-d && magnitude(x)<=2 && z>0 && z<=5)return M::Air;
    const bool bakery=h.kind==WardBuilding::Bakery,stable=h.kind==WardBuilding::Stable;
    if((!bakery && !stable && h.kind!=WardBuilding::Cottage) || h.shop>=0)return old;
    const int bay=2+int((household>>9)%2),seam=-w+bay;
    const int frontHalf=stable?-1:int((household>>4)%3)-1;
    if(x>seam || y<frontHalf || x < -w-1 || y>d+1)return old;
    const bool foot=x>=-w && y<=d,post=x==-w && (y==frontHalf || y==d);
    const int cap=h.eaves-1+(x+w)/2+(stable?2:0);
    const int trade=int(household%3);
    const int form=stable?3:bakery?2:trade==2?0:trade==1?1:2;
    if(!z)return foot ? (form==0 || form==3?M::Board:M::Flagstone) : old;
    if(x==seam && y<=d) {
        // A narrow side door joins the work recess to the dry room.
        if(z<=5 && y>=frontHalf+1 && y<=frontHalf+3)return M::Air;
        if(z<=cap)return z==1?M::Stone:y==d || z==cap?M::DarkWood:M::Plaster;
        if(old==M::Air) {
            const auto shape=frontage(h,roofKey);
            for(int up=z+1;up<=h.eaves+10;++up) {
                const auto roof=frontageVoxel(h,shape,where,up);
                if(roof==M::Roof || roof==M::TileEdge)return z==cap+1?M::Wood:M::Plaster;
            }
        }
        return old;
    }
    if(z>cap) {
        // 2.2.8: the bay's back wall carries on above the lean-to roof as a gable under the main
        // roof, so the house's room and loft are never open to the sky over the work recess
        // (it used to stop at the lean-to, leaving a hole into the house above every bay).
        if(y==frontHalf && x>=-w && x<seam) {
            if(old==M::Roof || old==M::TileEdge)return old;
            const auto shape=frontage(h,roofKey);
            for(int up=z+1;up<=h.eaves+10;++up) {
                const auto roof=frontageVoxel(h,shape,where,up);
                if(roof==M::Roof || roof==M::TileEdge)return M::Plaster;
            }
        }
        return M::Air;
    }
    if(z==cap)return x==-w-1 || y==d+1?M::TileEdge:M::Roof;
    if(!foot)return M::Air;
    if(post)return z==1?M::Stone:M::DarkWood;
    if(z==cap-1 && (x==-w || y==d))return M::Wood;
    if(y==frontHalf && x<seam) return z<=cap-1 ? (z==1?M::Stone:M::Board) : M::Air;
    if(form==0) { // Cleft logs to the rear, the rest of the shelter is walkable.
        if(y<=frontHalf+2 && x<seam && z<=1+(y==frontHalf+1))return x==-w?M::Bronze:M::Wood;
    } else if(form==1) { // Slatted washing stand, water in the trough, drying linen above.
        if(y==frontHalf+1 && x<seam && z<=2)return z==1?M::Wood:M::Patina;
        if(x==-w+1 && y>=frontHalf+1 && y<d && z==cap-2)return M::DarkWood;
        if(x==-w+1 && y>frontHalf+1 && y<d && z==cap-3 && (y&3)!=0)return M::CanvasLight;
    } else if(form==2) { // Cool bake bench or the gardener's potting bench and seed trays.
        if(y==frontHalf+1 && x<seam && z<=2)return z==2?M::Board:M::Stone;
        if(y==frontHalf+1 && x==seam-1 && z==3)return bakery?M::Brass:M::Patina;
        if(!bakery && y==frontHalf+1 && x==-w && z==3)return M::Soil;
    } else {
        if(z==h.eaves-1 && y<d)return M::Board;
        if(z==h.eaves && y<frontHalf+3 && x<seam)return M::Brass;
        if(z==2 && x==-w && y>frontHalf && y<d-1)return M::Wood;
    }
    return M::Air;
}
