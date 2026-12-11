// Footprints, laid by the client the moment each foot lands (2.2.8). Included by
// GameController.cpp inside namespace cube; called once per frame from GameController::update.
//
// Before 2.2.8 the host stamped a trail every 500 ms ambient tick (WollayEcology.cpp ambient)
// and shipped the prints as particles, so they appeared in batches several strides at a time.
// Now each creature's own walk cycle (m_walkPhase, advanced by World::update on the client)
// drives the prints: a foot lands each time the phase passes a half turn, alternating left
// and right, and the print is set under that foot at once. A print holds, then fades out over
// its last few seconds (GameControllerRender.cpp draws ecology::Footprint particles with alpha).
//
// Prints take only on ground that holds them: snow, sand, wet ground, a packed-snow, sand or
// mud track (RoadSurface.h palettes), and any road in the rain away from shelter.
// Cost: at most MaxWalkers creatures within Reach blocks of the player, a few block reads per
// landed foot; nothing is scanned.
namespace foottrail {
constexpr float Reach=30.f;
constexpr int MaxWalkers=24, Lifetime=9000;
using Point=plasma::Vector<3,Fixed>;
struct Gait {
    long long steps=0;
    unsigned seen=0;
    bool known=false;
    int dryingMs=0,wetSteps=0;
    Point previous{0,0,0},lastPlant{0,0,0};
};
struct Trail {std::map<long long,Gait> walkers;unsigned frame=0;};
inline Trail &trail(){static Trail t;return t;}
inline void reset(){trail()=Trail{};}
inline bool wetStone(const Block &ground,float strength,plasma::Vector<4,float> &color) {
    const int t=ground.blockType();
    if(strength<=0.f || (t!=BlockRock && t!=BlockBuilding && t!=BlockRoad && t!=BlockSolid))return false;
    // Keep the quay's stone or timber visible through the drying mark.
    color={ground.color[0]/255.f*(1.f-.33f*strength),ground.color[1]/255.f*(1.f-.30f*strength),
           ground.color[2]/255.f*(1.f-.24f*strength),1.f};
    return true;
}

// A road block whose colour is one of the soft track palettes (packed snow, packed sand, mud).
inline bool softTrack(const Block &b) {
    const int r=b.color[0],g=b.color[1],bl=b.color[2];
    const bool snow=r>178 && g>182 && bl>186 && bl+6>=r;
    const bool sand=r>170 && g>142 && bl<140 && r-bl>42 && r-g<40;
    const bool mud=r<104 && g<92 && bl<72 && r>bl+14;
    return snow || sand || mud;
}

// Returns the print colour, or false when the ground under (x,y,floor) keeps no print.
inline bool takes(World &w,int x,int y,int floor,bool rain,plasma::Vector<4,float> &color) {
    const Block &b=w.getBlock(x,y,floor,nullptr);
    const int t=b.blockType();
    if(t==BlockSnow) { color={.59f,.70f,.77f,1}; return true; }
    if(t==BlockSand) {
        color={b.color[0]/255.f*.78f,b.color[1]/255.f*.74f,b.color[2]/255.f*.70f,1}; return true;
    }
    if(t==BlockWet) { color={.30f,.23f,.16f,1}; return true; }
    if(t!=BlockRoad) return false;
    if(softTrack(b)) {
        const bool snow=b.color[2]>186;
        color=snow?plasma::Vector<4,float>(.58f,.66f,.74f,1):
                   plasma::Vector<4,float>(b.color[0]/255.f*.72f,b.color[1]/255.f*.68f,b.color[2]/255.f*.64f,1);
        return true;
    }
    if(rain && !ecology::sheltered(w,x,y,floor+1) && !wollay::wagonCover(w,x,y,floor+1)) {
        color={.36f,.24f,.16f,1}; return true;
    }
    return false;
}

inline void step(World &w,const Creature *player,std::list<Particle> &parts,int ms) {
    auto &book=trail();const unsigned frame=++book.frame;
    if(!player)return;
    const auto centre=player->m_entityData.position;
    bool rainKnown=false,rain=false;
    int walkers=0;
    auto visit=[&](const Creature *c) {
        if(!c || walkers>=MaxWalkers)return;
        const auto &e=c->m_entityData;
        const float dx=float(e.position[0]-centre[0]),dy=float(e.position[1]-centre[1]);
        if(dx*dx+dy*dy>Reach*Reach || std::abs(float(e.position[2]-centre[2]))>16.f)return;
        auto &g=book.walkers[c->m_id];
        if(g.known && g.seen==frame)return;
        ++walkers;
        const auto movement=plasma::Vector<3,float>(e.position-g.previous);
        if(!g.known || frame-g.seen!=1 || movement.squaredLength()>16.f) {
            g=Gait{};g.lastPlant=e.position;
        }
        g.previous=e.position;
        const bool onFoot=e.hp>0 && e.currentAbility!=AbilityRidePet && e.currentAbility!=AbilitySailBoat &&
                          !e.binaryToggles.gliding && !e.binaryToggles.climbing;
        const bool soaked=onFoot && e.hostilityType==HostilityPlayer && (e.flags&(1u<<CreatureFlagInWater));
        if(soaked) {g.dryingMs=9000;g.wetSteps=6;g.lastPlant=e.position;}
        else g.dryingMs=(std::max)(0,g.dryingMs-(std::max)(0,ms));
        // A foot lands each time the walk phase passes a half turn (the legs' extremes).
        const long long count=(long long)std::floor((double(c->m_walkPhase)+1.5707963)/3.14159265);
        const bool grounded=(e.flags&(1<<CreatureFlagOnGround)) && e.hp>0 &&
            e.currentAbility!=AbilityRidePet && e.currentAbility!=AbilitySailBoat && !e.binaryToggles.gliding &&
            !(e.flags&(1<<CreatureFlagInWater)) && !e.binaryToggles.climbing;
        const long long landed=g.known?count-g.steps:0;
        g.steps=count;g.seen=frame;g.known=true;
        // A reset (the creature stopped) or a long jump of the phase is not a trail.
        if(!grounded || landed<=0 || landed>2)return;
        const auto since=plasma::Vector<3,float>(e.position-g.lastPlant);
        if(since[0]*since[0]+since[1]*since[1]<.012f)return;
        g.lastPlant=e.position;
        const float yaw=e.rotation[2];
        const float rad=yaw*.0174532925f;
        const float fx=-std::sin(rad),fy=std::cos(rad);
        const float stride=(std::max)(.69f,(std::min)(1.55f,e.appearance.size[2]*.77f));
        const Fixed halfHeight(e.appearance.size[2]*.5f);
        for(long long k=count-landed+1;k<=count;++k) {
            const bool left=(k&1)!=0;
            const float side=left?-.18f*stride/.77f:.18f*stride/.77f;
            plasma::Vector<3,Fixed> pos=e.position;
            pos[0]+=Fixed(side*fy);
            pos[1]-=Fixed(side*fx);
            const int sx=ecology::voxelFloor(pos[0]),sy=ecology::voxelFloor(pos[1]);
            const int surface=ecology::voxelFloor(pos[2]-halfHeight);
            int floor=surface;
            for(;floor>=surface-2;--floor) if(w.getBlock(sx,sy,floor,nullptr).isSolid()) break;
            if(floor<surface-2 || w.getBlock(sx,sy,floor+1,nullptr).blockType()!=BlockAir) continue;
            const float damp=onFoot && g.wetSteps && g.dryingMs?
                (std::min)(g.wetSteps/6.f,g.dryingMs/9000.f):0.f;
            if(g.wetSteps>0)--g.wetSteps;
            if(!rainKnown) {
                rainKnown=true;
                if(w.m_hasMarketWard) {
                    const auto s=sky::at(w.m_generationSeed,w.m_day,w.m_time);
                    rain=sky::rainfall(s,w.m_generationSeed,int(centre[0]),int(centre[1]))>=.22f;
                }
            }
            plasma::Vector<4,float> color;
            const bool soft=takes(w,sx,sy,floor,rain,color);
            if(!soft && !wetStone(w.getBlock(sx,sy,floor,nullptr),damp,color))continue;
            const float lateral=(left?-1.f:1.f)*.042f;
            const float size=(std::max)(.26f,(std::min)(.42f,e.appearance.size[2]*.19f));
            // Separated toe and heel let the direction of the trail read after the corner.
            for(int toe=0;toe<=1;++toe) {
                const float forward=toe?.125f:-.128f;
                const float outside=toe?lateral:0.f;
                Particle sole;sole.type=ecology::Footprint;sole.motionDisabled=1;sole.lifetime=soft?Lifetime:1800+int(4200.f*damp);
                sole.position={pos[0],pos[1],Fixed(floor+1)+.025f};
                sole.position+=plasma::Vector<3,Fixed>(outside*std::cos(rad)-forward*std::sin(rad),
                                                       outside*std::sin(rad)+forward*std::cos(rad),0);
                sole.rotation={0,0,yaw};sole.color=color;sole.size=size;
                sole.matrix.scale(toe?.79f:.59f,toe?.72f:.46f,.09f);
                parts.push_front(sole);
            }
        }
    };
    visit(player);
    for(auto id:w.m_fieldTravelers){if(walkers>=MaxWalkers)break;visit(w.creatureByID(id));}
    for(const auto &entry:w.m_creatures){if(walkers>=MaxWalkers)break;visit(entry.second);}
    if(frame%240==0)
        for(auto it=book.walkers.begin();it!=book.walkers.end();)
            if(frame-it->second.seen>240)it=book.walkers.erase(it);else ++it;
}
}
