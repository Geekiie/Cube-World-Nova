#pragma once
// 2.2.11 (the player: "Inns: only 1 bed is dumb. An innkeeper at a front desk you talk to; pay to get a
// room, go upstairs to the room you bought, sleep in the bed -> it becomes day and restores
// health"): the ward inn of a revision-7 town is a real inn. Its ground storey is the common
// room (the hearth, the stew pot, two tables, the road map) with the keeper's front desk inside
// the door; a stair along the left wall climbs to the upper floor (the shell's boards at z9),
// where a hall leads to four numbered guest rooms along the front and the keeper's own room at
// the back. Each guest bed carries its room number in its tag; the keeper lets a room for the
// night (LocalConversation.inl, InnRental.inl), and a night in that bed passes to the morning
// and restores health (WorldUpdate.cpp). The old instant pay-to-make-it-day is gone there.
//
// Everything here is in the ward inn's own frame (TradeShells.h voxel): x = u - 44 runs along
// the front, y = 47 - v points to the street (front wall y = 10, back wall y = -10), z is height
// above the ward floor. Ward point of a frame point: {44 + x, 47 - y}.
#include "cube/WollayWard.h"
#include "cube/SettlementTier.h"

namespace cube::wollay::inns {
constexpr int BedTag=0x494E4200;                  // 'INB' | room (1..Rooms); KeeperBed has no room
constexpr int KeeperBed=BedTag|0x7F;
constexpr int Resting=0x80;                       // set by the host while a guest sleeps out the night
constexpr int WaitingForParty=0x40;                 // already rested; still waiting to pass the night
constexpr int RentToken=0x494E5200;               // Interaction::homeRevision when the bed is the guest's own
constexpr int PlaqueTrade=60;                     // signs::encode(PlaqueTrade+room): the door's number
constexpr int Rooms=4;
constexpr int Upper=9;                            // the shell's upper floor boards (TradeShells inn: f1 for the ward)
// Patch 732 (the player, 2026-12-10: "The front desk for the inn is waayyyy too close to the front door. The design
// looks like it should be at a back wall. To do that, you'll need to move the stairs"): the stair stood in the
// middle of the back wall (first step at x=1). It now climbs in the back left corner (first step at x=-4, the
// top tread at x=-11, a landing one block wide against the left wall), which leaves the middle of the back wall
// to the front desk and its key cabinet (deskPlan).
// Patch 737 (the player, 2026-12-10: "The stairs to go to the rooms in the inn are behind the reception desk which is
// weird. The stairs also go up into a wall which feels really cramped and unnatural"): the flight leaves the back
// wall altogether. It climbs along the left wall now, two blocks wide (x -12 and -11), its first tread just inside
// the line of the guest rooms' hall wall (y 3) and its eighth at y -4, toward the back of the house. It comes up
// through the left end of the upstairs hall onto the open floor at the back left, eight clear blocks ahead of the
// top step, the hall and the four doors to the right. The desk keeps the middle of the back wall to itself.
constexpr int StairX0=-12, StairX1=-11, StairRail=-10;
inline bool bed(int tag) { return (tag&0xFFFFFF00)==BedTag; }
inline int room(int tag) { const int r=tag&0x3F; return bed(tag) && r>=1 && r<=Rooms ? r : 0; }
inline bool guestBed(int tag) { return room(tag)>0; }
inline bool resting(int tag) { return bed(tag) && (tag&Resting)!=0; }
inline bool applies(const TownPlan &town) { return organic::active(town); }
inline WardPoint at(int x,int y) { return {44+x,47-y}; }

// Keep a refitted door in its original save zone. On the rare boundary running
// through one wall, the opposite wall can still move and provide four clear rows.
inline int hallWall(const TownPlan &town,int oldY,int nextY) {
    const auto a=at(3,oldY),b=at(3,nextY);
    return wardX(town,a)/256==wardX(town,b)/256 && wardY(town,a)/256==wardY(town,b)/256?nextY:oldY;
}
inline int guestWall(const TownPlan &town) { return hallWall(town,0,2); }
inline int keeperWall(const TownPlan &town) { return hallWall(town,-3,-6); }
// The stair's first tread (row y), one row on the room side of the hall wall, so its opening lies in the hall.
inline int stairFoot(const TownPlan &town) { return guestWall(town)+1; }
// The walls upstairs: the hall wall along the front rooms, the partitions between them, and the keeper's room.
inline bool wallLine(const TownPlan &town,int x,int y) {
    const int guest=guestWall(town),keeper=keeperWall(town);
    return y==guest || ((x==-6 || x==0 || x==6) && y>guest) || (y==keeper && x>=0) || (x==0 && y<keeper);
}

// Each guest room along the front: columns a..a+4, the door in the hall wall (y==0) at door,door+1.
struct Room { int a,door,bedX,tableX; };
constexpr Room rooms[Rooms]={{-11,-9,-10,-8},{-5,-3,-4,-2},{1,2,2,4},{7,8,8,10}};
// The guest's night: a room for one night, priced to the town.
inline int fee(const TownPlan &town) {
    switch(settlement::tierOf(town)) {
    case settlement::HamletTier: return 20;
    case settlement::VillageTier: return 35;
    case settlement::TownTier: return 80;
    case settlement::CityTier: return 150;
    default: return 250;
    }
}

// The stair, the opening, the rails and the upstairs walls, laid over the inn shell (layColumn).
// The ground storey is 1..8 under the boards at 9; upstairs is 10..13 under the wall plate (14).
// underRoof: the shell has something built over this cell (the caller looks, for a cell above the plate on a
// wall's line): the walls upstairs are closed up to the roof there.
inline WardMaterial voxel(const TownPlan &town,int x,int y,int z,WardMaterial m,bool underRoof=false) {
    using M=WardMaterial;
    const int ax=magnitude(x),ay=magnitude(y);
    if(ax>12 || y< -13 || y>9) return m;                   // the shell's walls and everything outside
    // Eight two-block-wide treads climb along the left wall from y=foot toward the back (patch 737).
    const bool stairCol=x>=StairX0 && x<=StairX1;
    const int k=stairFoot(town)+1-y;              // step number at this row (1..8)
    if(stairCol && k>=1 && k<=8) {
        if(z==k) return M::Wood;
        if(z==k-1 && x==StairX0) return M::DarkWood;   // the string under the wall side
        if(z<k-1) return m;
    }
    if(z==Upper) {
        // The opening over every step a traveller climbs with their head above the boards.
        if(stairCol && k>=3 && k<=8) return M::Air;
        return m;
    }
    if(z<Upper+1) return m;
    // Patch 737 (the player: "the wall doesn't extend up, so you can easily just jump in"): the rooms' walls stopped at
    // their plate, four blocks up, under an open roof. They are closed from the plate up to the roof.
    if(z>Upper+4) return underRoof && m==M::Air && wallLine(town,x,y) ? M::Plaster : m;
    const int u=z-Upper;                          // 1..4 above the boards
    // A rail along the opening's open side, newels at its ends (the hall wall closes its front end, the house
    // wall its far side; the top step is at its back end).
    if(x==StairRail && k>=3 && k<=8) {
        if(u==1) return M::DarkWood;
        if(u==2 && (k==3 || k==8)) return M::DarkWood;
        return m;
    }
    // The hall wall along the front rooms, the partitions between them, and the keeper's room.
    const int guest=guestWall(town),keeper=inns::keeperWall(town);
    const bool hallWall=y==guest;
    const bool partition=(x==-6 || x==0 || x==6) && y>guest;
    const bool keeperWall=(y==keeper && x>=0) || (x==0 && y<keeper);
    if(!hallWall && !partition && !keeperWall) return m;
    bool door=false;
    if(hallWall) for(const auto &r:rooms) door|=x==r.door || x==r.door+1;
    if(keeperWall && y==keeper) door=x==3 || x==4;
    if(door && u<=3) return M::Air;
    const bool jamb=hallWall && !door && [&]{ for(const auto &r:rooms) if(x==r.door-1 || x==r.door+2) return true; return false; }();
    const bool post=(hallWall && (x==-6 || x==0 || x==6)) || (keeperWall && (x==0 || x==12 || (y==keeper && (x==2 || x==5))));
    if(u==4 || post || jamb || door) return M::DarkWood;
    return M::Plaster;
}

// Where the ward's own inn furnishings stand in a revision-7 inn (WollayWard.cpp furnish). The
// objects keep their order (saved slots); only their places change. lift is the height of the
// floor they stand on, rotation in Alpha's furniture sense (-v 0, +u 1, +v 2, -u 3), tag their
// unused38 (0 to keep). Returns false for anything that is not one of them.
// size: the drawn and colliding size (0: keep the ward's own).
struct Refit { WardPoint at; int lift,rotation,tag; float size[3]; };
// 2.2.222 (the player: "the front desk isn't forward from the entrance ... It's behind the door. It also
// doesn't look like a receptionist desk, it just looks like a regular table"): the desk stood at
// (-6,6), left of the door, where the open left leaf (hinged at x -2.5, lying from y 9.5 to 7) hid
// it from the doorway, and it was Alpha's low plank counter. It now stands square ahead of the door,
// four blocks in (front face y 5.6, the open leaves end at y 7, so there is a clear step between),
// drawn as the reception counter (DeskTag: a panelled front, the guest ledger, a bell and a lamp,
// tools/inn_reception.py). The ward's shelf becomes the key cabinet behind the keeper (KeyRackTag:
// the four room keys on their hooks over the letter cubbies). Both keep their saved slots.
constexpr int DeskTag=0x494E4401, KeyRackTag=0x494E4402;
constexpr int DeskVoxels=7;                       // the models' voxels per block (Alpha's counter is 6.5)
constexpr float DeskSize[3]={31.f/DeskVoxels,8.f/DeskVoxels,1.3f};
constexpr float RackSize[3]={25.f/DeskVoxels,6.f/DeskVoxels,19.f/DeskVoxels};
// Saved slots: a zone's objects are restored by index, so a moved piece must stay in the zone it
// stood in under 2.2.221 (the desk at (-6,6), the shelf on the left wall at (-11,0)). Where a zone
// edge runs between, the desk takes the nearest place ahead of the door on the old side (to the
// left, a block or more), and as a last resort its old place; the cabinet stands behind it or keeps
// the left wall.
struct DeskPlan { int x,y; int rackX,rackY,rackRotation; };
inline bool sameZone(const TownPlan &town,WardPoint a,WardPoint b) {
    return wardX(town,a)/256==wardX(town,b)/256 && wardY(town,a)/256==wardY(town,b)/256;
}
inline DeskPlan deskPlan(const TownPlan &town) {
    DeskPlan d{-6,6,-11,0,1};
    const WardPoint oldDesk=at(-6,6),oldShelf=at(-11,0);
    static const int xs[]={0,1,-1,2,-2,-3,-4,-5,-6};
    bool found=false;
    // Patch 732: the desk stands at the back wall, straight ahead of the door across the whole common room: its
    // front at y -8.4, the keeper behind it and the key cabinet on the wall at his back (a three-block booth
    // between the stair's foot at x -4 and the hearth at x 8). Where a zone edge runs through the room and the
    // desk's saved slot keeps it out of the back, it stands as far back as its zone reaches, still ahead of the
    // door; only then does the 2.2.222 place inside the door remain.
    for(int y:{-9,-8,-7,-6,-5,-4,-3}) {
        for(int x:{0,1,-1,2}) if(sameZone(town,at(x,y),oldDesk)){d.x=x;d.y=y;found=true;break;}
        if(found) break;
    }
    if(found) {
        const int wall=d.y==-9?-13:d.y-4;       // on the back wall, or a two-block booth behind the keeper
        for(int y:{wall,wall+1}) for(int dx:{0,1,-1,2,-2})
            if(y<=d.y-3 && sameZone(town,at(d.x+dx,y),oldShelf)){d.rackX=d.x+dx;d.rackY=y;d.rackRotation=0;return d;}
        return d;                                  // the cabinet keeps the left wall
    }
    for(int y:{5,6}) {
        for(int x:xs) if(sameZone(town,at(x,y),oldDesk)){d.x=x;d.y=y;found=true;break;}
        if(found) break;
    }
    // The cabinet a row behind the keeper (a two-block booth), or a row further back.
    for(int dy:{3,4}) for(int dx:{0,1,-1,2,-2}) {
        const int y=d.y-dy;
        if(found && sameZone(town,at(d.x+dx,y),oldShelf)){d.rackX=d.x+dx;d.rackY=y;d.rackRotation=0;return d;}
    }
    return d;
}
inline bool refit(const TownPlan &town,WardPoint original,Refit &out) {
    // The counter becomes the front desk ahead of the door, facing it; the keeper works behind it.
    if(original.u==37 && original.v==52){
        const auto d=deskPlan(town);
        out={at(d.x,d.y),1,0,DeskTag,{DeskSize[0],DeskSize[1],DeskSize[2]}};return true;
    }
    // The shelf is the key cabinet behind the keeper, its front to the door.
    if(original.u==43 && original.v==54){
        const auto d=deskPlan(town);
        out={at(d.rackX,d.rackY),1,d.rackRotation,KeyRackTag,{RackSize[0],RackSize[1],RackSize[2]}};return true;
    }
    // The ward's one bed is now room 1's, upstairs, its head to the front wall.
    if(original.u==51 && original.v==53){out={at(rooms[0].bedX,8),Upper+1,2,BedTag|1,{0.f,0.f,0.f}};return true;}
    return false;
}
// The keeper's place behind the desk, facing the door (WollayResidents Keeper routine): two rows
// behind it, one block left of its middle, at the ledger. In the usual inn that is (-1,3), not
// wardInn (0,3), whose arrival publishes AtWork (the bowl pose).
inline bool oldDesk(const DeskPlan &d) { return d.x==-6 && d.y==6; }
inline WardPoint deskSide(const TownPlan &town) { const auto d=deskPlan(town); return oldDesk(d)?at(-6,4):at(d.x-1,d.y-2); }
// The space between the desk and the key cabinet is the keeper's. Any other resident whose routine
// stop falls there (the apprentice's rainy-day wardInn, the merchant's and lampwright's {46,43..44},
// their small day shifts) stands at the desk's end instead.
inline WardPoint clearOfDesk(const TownPlan &town,int role,int keeperRole,WardPoint p) {
    if(role==keeperRole || !applies(town)) return p;
    const auto d=deskPlan(town);
    if(oldDesk(d)) return p;                      // the 2.2.221 desk: nothing stood behind it
    const int x=p.u-44,y=47-p.v;
    if(x<d.x-2 || x>d.x+2 || y<d.y-4 || y>d.y) return p;
    // Patch 732: a desk at the back wall: a step out in front of its right end.
    if(d.y<2) return at(d.x+4,d.y+2);
    // Right of the desk's end (the map desk stands at the left wall), clear of the table at (6,0).
    return at(d.x+4,y<2?2:y>d.y-1?d.y-1:y);
}
// 2.2.222 (the player: "place a lot more boots depending on the amount of people in the inn"): the boots
// plant marks the boot mats along the inside of the front wall right of the door. The client draws
// one pair per person inside the inn (at least two, at most BootPairs), five mats to a row along the
// wall (frame x from BootRowX, a mat every BootStep), a second row one block in. The open right leaf
// lies at x 2.5 (y 7..9.5); the supper stops at (3,6) and (9,6) stay clear of the second row.
constexpr int BootRowX=5,BootRowY=9,BootPairs=10,BootsPerRow=5;
constexpr float BootStep=1.25f,BootFirst=4.6f,BootRowGap=1.1f;
// Frame point of the n-th pair's mat centre (x along the front, y toward the street).
inline void bootSpot(int n,float &x,float &y) {
    x=BootFirst+BootStep*float(n%BootsPerRow);
    y=float(BootRowY)-BootRowGap*float(n/BootsPerRow);
}
// Whether a frame point lies inside the inn's walls (both storeys share the plan).
inline bool insideInn(float x,float y) { return x>-12.6f && x<12.6f && y>-13.6f && y<9.6f; }
}
