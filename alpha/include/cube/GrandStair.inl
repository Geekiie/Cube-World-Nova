// Included by CavernRelief.h inside namespace cube::caverns, before CavernLandscape.inl.
// 2.2.9 (the player on 2.2.8: "coming down the staircase you face a wall"; "a single super-wide
// staircase that does NOT spiral, straight down into the cave"): on a landscape town's first
// floor the tower holds the head of one straight stair, 11 wide, that runs down toward the
// land (the way the country opens past the cup's mouth: -y for a southern town, +y for a
// northern one) and comes out level on the Landing, a broad open floor the traveler walks
// straight on into. Floor-local, first floor only (never mirrored).
//
// v is the distance along the stair from the tower's centre toward the land, a the offset
// across it (x). The head tread is at the grade, inside the tower's back arch (v -9); the
// stair drops one block a row while it is under the tower (to v 12), then four blocks every
// five rows, and reaches the first floor's bed (landToe below the grade) at v Foot. Its
// ceiling is thirteen above the tread (2.2.11; was twelve), never higher than Ceiling over the bed
// (the surface cover, DepthCover.h, keeps the ten blocks under the town's ground as they were).
namespace grand_stair {
constexpr int Half=5;                 // the lane: |a| <= 5
constexpr int Wall=2;                 // rock walls beside it: |a| 6..7
constexpr int Head=-9;                // the top tread, at the grade
constexpr int Tower=12;               // the last row under the tower's footprint
constexpr int Steep=Tower-Head;       // depth at the tower's edge (one block a row)
constexpr int Foot=Tower+((landToe-Steep)*5+3)/4;   // 76: the last tread, at the bed
// 2.2.11 (the player on 2.2.10: "the ceiling going down the tower stairs is still super low"): the deck
// was open over the first five treads only, so from the sixth the stair ran under the tower's floor
// with five blocks of air (depth-1). Now the deck is open over the whole lane inside the tower's
// walls (v -8..8, depth <= 17), so those treads have the tower's own height over them (20+); under
// the wall (v 9..12) the deck is 17-20 over the tread. Beyond the tower the ceiling is thirteen over
// the tread, up to the cover's first block (grade-10): ten clear at the tower's edge, 11-12 below.
constexpr int Room=13;                // ceiling over a tread (the first solid block)
constexpr int Ceiling=landToe-10;     // the highest ceiling over the bed (grade-10, the cover's base)
constexpr int Opening=17;             // the tower's deck is open over treads at depth <= 17 (v <= 8)
// The Landing: open floor at the bed's level ahead of the foot, rows Foot+1 .. Foot+Reach.
constexpr int Reach=34,Spread=26;
inline int along(bool north,int y) {return north?y:-y;}
inline int yAt(bool north,int v) {return north?v:-v;}
// Blocks under the grade of the tread at v.
inline int depth(int v) {
    if(v<=Head)return 0;
    if(v<=Tower)return v-Head;
    return std::min(landToe,Steep+(v-Tower)*4/5);
}
// The tread's height over the first floor's bed.
inline int tread(int v) {return landToe-depth(v);}
inline int ceiling(int v) {return std::min(tread(v)+Room,Ceiling);}
inline bool lane(int a,int v) {return std::abs(a)<=Half && v>=Head && v<=Foot;}
// The rock the stair is cut through, walls included (open ground ends at the foot).
inline bool band(int a,int v) {return std::abs(a)<=Half+Wall && v>=Head && v<Foot;}
inline bool underTower(int a,int v) {return std::abs(a)<=11 && v>=-11 && v<=11;}
// The Landing's open floor: a broad clearing with rounded far corners.
inline bool landing(int a,int v) {
    const int u=v-Foot;
    if(u<1 || u>Reach)return false;
    const int edge=Spread-std::max(0,12-u);      // it widens from the portal
    const int beyond=std::max(0,u-(Reach-10));
    return std::abs(a)<=edge-beyond*beyond/6;
}
// Wall lamps along the lane, every eight rows on both walls, four over the tread.
inline bool wallLamp(int a,int v) {return std::abs(a)==Half+1 && v>Tower && v<Foot && (v-Tower)%8==4;}
}
// Patch 712 (the player, 2026-12-07: "insanely massive custom modeled stone double doors that open when you kill the
// boss"; "the boss room always spawns furthest from the staircase entrance"; the stairs down "back by the
// entrance ... green and lame"): the floors of a town are linked end to end. A floor's keeper holds an arena at the
// far end of its land. In the arena's far wall stand the keeper's doors (KeeperGate.inl), fifteen wide and twenty
// tall; behind them is a door hall, from which two stairs (the upper legs, one each side) go down half a floor to a
// turning hall, and from that hall the same straight stair as the first floor's (grand_stair's lane from its row
// 31) runs back the other way, down to the next floor's Landing. So each floor's land runs back under the floor
// over it, and the floors of a town zigzag.
//
// All of it is laid out in the LOWER floor's frame: w is the distance along that floor's stair from its origin
// (grand_stair's v), a the offset across. The lower floor holds the turning hall and the lane; the floor above
// holds the upper legs, the door hall, the doors and the passage to its arena, whose centre is at w ArenaGap+R
// (R the arena's radius). Heights here are over the lower floor's bed; the floor above is landPitch higher.
namespace link_stair {
constexpr int LegLevel=landPitch/2;          // the turning hall's floor: half a floor over the lower bed
constexpr int TurnFar=19,TurnNear=30;        // the turning hall's rows
constexpr int LegIn=9,LegOut=19;             // the upper legs: |a| 9..19
constexpr int FootRows=3;                    // level rows where an upper leg meets the hall (w 31..33)
constexpr int LegStart=grand_stair::Tower+((LegLevel-grand_stair::Steep)*5+3)/4;   // 31: the lane's first tread
constexpr int LegTop=TurnNear+FootRows+(landPitch-LegLevel)*5/4;                   // 78: the legs reach the floor above
constexpr int HallDeep=15;                   // the door hall: w 79..93
constexpr int DoorNear=LegTop+HallDeep+1;    // 94: the doors' face toward the stair
constexpr int DoorThick=3;                   // rows 94..96
constexpr int DoorHalf=10,DoorTall=28,HallTall=34;        // the opening: |a| <= 10, twenty-eight high, in a hall thirty-four high
constexpr int ArenaGap=DoorNear+DoorThick+3; // 100: the arena's rim is three rows past the doors
constexpr int LinkRows=ArenaGap-TurnFar+5;   // rows a floor keeps past its arena's rim for the way down (86)
constexpr int LastRows=ArenaGap-LegTop+4;    // the same on a town's last floor: the doors and the treasury (26)
constexpr int NearRow=12;                    // a lower floor's land starts here (rock behind the turning hall)
inline int legRise(int w) {
    return w<=TurnNear+FootRows?LegLevel:std::min<int>(landPitch,LegLevel+(w-(TurnNear+FootRows))*4/5);
}
inline bool leg(int a,int w) {return std::abs(a)>=LegIn && std::abs(a)<=LegOut && w>TurnNear && w<=LegTop;}
inline bool turnHall(int a,int w) {return std::abs(a)<=LegOut && w>=TurnFar && w<=TurnNear;}
inline bool lane(int a,int w) {return std::abs(a)<=grand_stair::Half && w>TurnNear && w<=grand_stair::Foot;}
inline bool doorHall(int a,int w) {return std::abs(a)<=LegOut && w>LegTop && w<DoorNear;}
inline bool doorRow(int w) {return w>=DoorNear && w<DoorNear+DoorThick;}
// The rock the lower floor keeps solid round the stair (its own lane and hall are laid in afterward).
inline bool rock(int a,int w) {return std::abs(a)<=LegOut+3 && w>=TurnFar-3 && w<grand_stair::Foot;}
// Wall lamps of the turning hall and the door hall (both sides, four over the floor).
inline bool hallLamp(int a,int w) {
    return std::abs(a)==LegOut+1 && ((w>=TurnFar && w<=TurnNear && (w-TurnFar)%5==2) || (w>LegTop && w<DoorNear && (w-LegTop)%5==3));
}
}
