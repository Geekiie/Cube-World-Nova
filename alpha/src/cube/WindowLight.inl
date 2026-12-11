// Light entering an actual opening reaches the furniture and faces beside it.
struct RoomWindow {
    plasma::Vector<3,Fixed> sill;
    float strength=0;
};
struct WindowStudy {
    const World* world=nullptr;
    int seed=0,x=0,y=0,z=0;
    unsigned sampled=0;
    std::array<RoomWindow,2> openings{};
};
// 2.2.20 (the player: "The insides of buildings are still super dim", the adventurers' guild at noon): a building
// block within 24 blocks over the cell (was 13). The revision-7 guild hall's roof rises to 21 blocks over its
// floor (19 over the eye), so under most of its open hall nothing counted as overhead: no window light and no
// indoor eye there.
static bool timberOverhead(World &w,int x,int y,int z) {
    auto *zone=w.zone(x/BlocksPerZone,y/BlocksPerZone);
    if(!zone)return false;
    for(int h=1;h<=24;++h)
        if(w.getBlock(x,y,z+h,zone).blockType()==BlockBuilding)return true;
    return false;
}
// 2.2.17: open to the sky above (leaves and trunks aside) for 48 blocks.
static bool openSky(World &w,int x,int y,int z) {
    for(int k=1;k<=48;++k) {
        const Block b=w.getBlock(x,y,z+k,nullptr);
        if(b.isSolid() && b.blockType()!=BlockLeaves && b.blockType()!=BlockTree)return false;
    }
    return true;
}
static std::array<RoomWindow,2> readRoomWindows(World &w,Creature &traveler) {
    const auto eye=traveler.sightPosition();
    const int x=int(eye[0]),y=int(eye[1]),z=int(eye[2]);
    static thread_local WindowStudy study;
    const unsigned now=unsigned(w.m_clock);
    if(study.world==&w && study.seed==w.getSeed() && std::abs(study.x-x)<2 && std::abs(study.y-y)<2 &&
       std::abs(study.z-z)<2 && now-study.sampled<450)return study.openings;
    study={&w,w.getSeed(),x,y,z,now,{}};
    if(x<20 || y<20 || x>=BlocksPerWorld-20 || y>=BlocksPerWorld-20 || !timberOverhead(w,x,y,z))return study.openings;
    // 2.2.17 (the player: "The staircase light is still there with no source"; "Walking through the town gate
    // made lights at the gate flash breifly"): this daylight came in wherever the traveler stood under
    // building blocks and some cell along a line was not, so under the tower the stair's own lamplight
    // (baked into the lane's air) and the open cut read as a window, and a pale 12.5-block light hung
    // beside a traveler with no lamp; under a gate arch both mouths did the same for a moment. Now only
    // a window counts: the traveler is not under the ground (cellars, the tower stair), the opening has
    // wall under it (a door, a gate or an open hall side has none) and open sky over it.
    if(const Field *ground=w.getField(x,y))
        if(z<ground->m_groundZ-4)return study.openings;
    const int feet=(std::min)(z-1,int(std::floor(float(traveler.m_entityData.position[2])-
                                                 traveler.m_entityData.appearance.size[2]*.5f+.25f)));
    constexpr int directions[][2]={{1,0},{0,1},{-1,0},{0,-1},{1,1},{-1,1},{-1,-1},{1,-1}};
    for(const auto &dir:directions) {
        const int dx=dir[0],dy=dir[1];
        RoomWindow opening;
        // 2.2.20: 20 cells out (was 13): a hall's windows lie up to 16 blocks from its middle.
        for(int level=0;level<=2;++level)for(int d=1;d<=20;++d) {
            const int a=x+dx*d,b=y+dy*d,h=z+level;
            auto *zone=w.zone(a/BlocksPerZone,b/BlocksPerZone);
            if(!zone || w.getBlock(a,b,h,zone).isSolid())break;
            if(timberOverhead(w,a,b,h))continue;
            bool sill=false;
            for(int back=0;back<=3 && back<d && !sill;++back)
                for(int k=feet;k<h && !sill;++k)
                    sill=w.getBlock(a-dx*back,b-dy*back,k,nullptr).isSolid();
            if(!sill || !openSky(w,a,b,h))break;
            const plasma::Vector<3,Fixed> outside{Fixed(a)+Fixed(.5),Fixed(b)+Fixed(.5),Fixed(h)+Fixed(.5)};
            plasma::Vector<3,float> line(outside-eye);
            const float length=line.length();
            if(length>.1f && w.rayLength(eye,line/length,length,false,true)<length-.55f)break;
            const float sky=float(w.cubeLight(a,b,h,zone,0))/255.f;
            const float strength=sky*(1.f-.019f*(std::min)(length,20.f));
            if(strength>opening.strength) {
                opening.sill={Fixed(a-dx)+Fixed(.5),Fixed(b-dy)+Fixed(.5),Fixed(h)+Fixed(.5)};
                opening.strength=strength;
            }
            break;
        }
        if(opening.strength<.12f)continue;
        auto &first=study.openings[0],&second=study.openings[1];
        if(first.strength>0 && plasma::Vector<3,float>(opening.sill-first.sill).squaredLength()<25.f) {
            if(opening.strength>first.strength)first=opening;
        } else if(opening.strength>first.strength) {second=first;first=opening;}
        else if(opening.strength>second.strength)second=opening;
    }
    return study.openings;
}
// 2.2.18 (the player: "The insides of houses are super dark now"): how much the traveler stands in a
// building's room, 0..1, for the eye's indoor adaptation (GameControllerRender.cpp).
// 2.2.20 (the player: "The insides of buildings are still super dim"; the adventurers' guild at 12:54): the 2.2.18
// rule looked 13 blocks up for the roof and 16 blocks out, at eye height only, for six walls of eight. The
// guild hall (32 x 22, an open hall to a roof 21 blocks up, a loft, windows every few blocks, two doors)
// failed it almost everywhere: the roof over the hall's middle lies 15 to 19 blocks over the eye, and its
// diagonals run more than 16 blocks to a wall. So the hall never counted as a room and its eye never adapted.
// Now, studied every 300 ms or 2 blocks:
// - the eye's column must have a building block within 32 blocks over it, and not lie more than 4 blocks
//   under the land's own ground (a cellar, the tower stair, a cave);
// - each of 8 directions is marched out at eye height for up to 40 blocks while the cells stay roofed (a
//   building block within 32 over each): it is walled when it meets a wall, or when it leaves through an
//   opening that has wall under or over it at the opening (a window); it is open when it leaves through a
//   door or an open side (no wall under or over the opening), or meets nothing;
// - 6 walled directions or more make a room (cover 1), 5 make .75, 4 make .4 (a hall with an open side);
// - a through passage (two opposite directions leaving through floor-high openings, with the side walls
//   within 9 blocks together: a gate arch, a covered street) counts a quarter;
// - dim (0..1) is how dark the room's own baked light is along the marched cells: 1 at an average of
//   .40 of the sky's light or less, 0 at .80 or more.
struct RoomStudy { float cover=0.f, dim=0.f; };
static RoomStudy studyRoom(World &w,Creature &traveler) {
    struct Kept { const World *world=nullptr; int x=0,y=0,z=0; unsigned sampled=0; RoomStudy room; };
    static thread_local Kept kept;
    const auto eye=traveler.sightPosition();
    const int x=int(eye[0]),y=int(eye[1]),z=int(eye[2]);
    const unsigned now=unsigned(w.m_clock);
    if(kept.world==&w && std::abs(kept.x-x)<2 && std::abs(kept.y-y)<2 && std::abs(kept.z-z)<2 &&
       now-kept.sampled<300)return kept.room;
    kept={&w,x,y,z,now,{}};
    if(x<48 || y<48 || x>=BlocksPerWorld-48 || y>=BlocksPerWorld-48)return kept.room;
    if(!w.zone(x/BlocksPerZone,y/BlocksPerZone))return kept.room;
    if(const Field *ground=w.getField(x,y)) { if(z<ground->m_groundZ-4)return kept.room; }
    else return kept.room;
    constexpr int RoofReach=32,WallReach=40;
    auto roofed=[&](int a,int b) {
        for(int h=1;h<=RoofReach;++h)
            if(w.getBlock(a,b,z+h,nullptr).blockType()==BlockBuilding)return true;
        return false;
    };
    if(!roofed(x,y))return kept.room;
    constexpr int directions[8][2]={{1,0},{1,1},{0,1},{-1,1},{-1,0},{-1,-1},{0,-1},{1,-1}};
    bool walled[8]={},floorGap[8]={};
    int reach[8]={};
    float lightSum=float(w.cubeLight(x,y,z,nullptr,0))/255.f;
    int lightCount=1;
    for(int k=0;k<8;++k) {
        const int dx=directions[k][0],dy=directions[k][1];
        int d=1;
        for(;d<=WallReach;++d) {
            const int a=x+dx*d,b=y+dy*d;
            if(!w.zone(a/BlocksPerZone,b/BlocksPerZone)) { d=WallReach+1; break; }
            if(w.getBlock(a,b,z,nullptr).isSolid()) { walled[k]=true; break; }
            if(!roofed(a,b)) {
                // Out under the open sky at eye height: a window if the opening (this cell or the one
                // before it, the wall's thickness) has wall under or over it, otherwise a door or an open side.
                bool under=false,over=false;
                for(int back=0;back<=1;++back) {
                    const int pa=a-dx*back,pb=b-dy*back;
                    under=under || w.getBlock(pa,pb,z-1,nullptr).isSolid();
                    over=over || w.getBlock(pa,pb,z+2,nullptr).isSolid();
                }
                walled[k]=under || over;
                floorGap[k]=!under; // a door, a gate or an open side reaches the floor
                break;
            }
            lightSum+=float(w.cubeLight(a,b,z,nullptr,0))/255.f;
            ++lightCount;
        }
        reach[k]=d;
        if(d>WallReach) { walled[k]=false; floorGap[k]=true; }
    }
    int walls=0;
    for(bool b:walled) walls+=b?1:0;
    float cover=walls>=6?1.f:walls==5?.75f:walls==4?.4f:0.f;
    for(int k=0;k<4 && cover>0.f;++k)
        if(floorGap[k] && floorGap[k+4]) {
            const int side=(k+2)&7,other=(k+6)&7;
            if(walled[side] && walled[other] && reach[side]+reach[other]<=9) cover*=.25f;
        }
    const float light=lightSum/float(lightCount);
    const float t=std::clamp((.80f-light)/.40f,0.f,1.f);
    kept.room.cover=cover;
    kept.room.dim=t*t*(3.f-2.f*t);
    return kept.room;
}
// The 2.2.18 share for the eye's exposure: a room, as dim as it is.
static float indoorCover(World &w,Creature &traveler) {
    const RoomStudy room=studyRoom(w,traveler);
    return room.cover*room.dim;
}
