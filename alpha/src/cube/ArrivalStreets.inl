// Only used when a normal starting road fails after loading the finished terrain.
namespace arrival_streets {
using Point=plasma::Vector<3,Fixed>;
inline bool bodyFits(World &world,int x,int y,int floor,bool stepping=false)
{
    // Center the ordinary standing hull above the support. The head and both
    // shoulders must fit, including furniture, grilles and closed doors.
    const Point center={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(floor)+2.44f};
    if(!stepping)return !world.isBlocked(center,{1.20f,1.20f,2.78f},true);
    // The soles may touch an adjoining one-block step. The full shoulders
    // and head must still clear the surrounding terrain one step higher.
    return !world.isBlocked(center,{.90f,.90f,2.78f},true) &&
           !world.isBlocked(center+Point(0,0,.50f),{1.20f,1.20f,1.78f},true);
}

bool gateWalk(World &world,const wollay::TownPlan &town,int elevation,Point &arrival)
{
    constexpr int nearEdge=-32,farEdge=30,sideLimit=15,width=sideLimit*2+1;
    // Revision 7 gates face the town's roads (organic::Gate): walk out along each gate's own
    // bearing; older towns walk their axis and avenue gates.
    const bool organicGates=wollay::organic::active(town);
    const int exits=organicGates?int(wollay::organic::net(town).gates.size()):4;
    auto gateLocal=[&](int side,int avenue,int out,int across)->wollay::WardPoint {
        if(!organicGates) return wollay::gatePoint(side,town.extent+out,avenue+across);
        const auto q=wollay::organic::gateFrame(town,wollay::organic::net(town).gates[size_t(side)],out,across);
        return {q.u,q.v};
    };
    for(int avenue:{0,-town.spacing,town.spacing})for(int side=0;side<exits;++side) {
        if(organicGates && avenue)break;
        auto point=[&](int out,int across) {
            const auto p=gateLocal(side,avenue,out,across);
            return wollay::WardPoint{wollay::wardX(town,p),wollay::wardY(town,p)};
        };
        // Cache each end-state walkable height. No edit, object or map
        // discovery gets written while considering a candidate.
        int heights[farEdge-nearEdge+1][width];
        for(auto &row:heights)std::fill(row,row+width,-2);
        auto ground=[&](int out,int across) {
            int &saved=heights[out-nearEdge][across+sideLimit];
            if(saved!=-2)return saved;
            saved=-1;
            const auto p=point(out,across);
            if(!world.zone(p.u/256,p.v/256))world.generateZone(p.u/256,p.v/256);
            auto *field=world.getField(p.u,p.v);
            if(!field)return saved;
            const auto local=gateLocal(side,avenue,out,across);
            const int grade=wollay::townPublicFloor(town,elevation)+wollay::terraceAt(town,local.u,local.v);
            const int top=surface_shrines::exterior(field);
            if(top>=1 && std::abs(top-grade)<=6 && bodyFits(world,p.u,p.v,top,true))return saved=top;
            // The gate lintel itself may have a roof. Read its true paved
            // surface and clearance; the final arrival still faces open sky.
            for(int z=grade+3;z>=grade-3;--z) {
                const auto &paving=world.getBlock(p.u,p.v,z,nullptr);
                if(z<1 || paving.blockType()!=BlockRoad || !paving.isAboveWater())continue;
                bool free=true;
                for(int head=1;head<=4;++head) {
                    const auto &b=world.getBlock(p.u,p.v,z+head,nullptr);
                    if(b.blockType()!=BlockAir || !b.isAboveWater()){free=false;break;}
                }
                if(free && bodyFits(world,p.u,p.v,z,true))return saved=z;
            }
            return saved;
        };
        std::vector<wollay::WardPoint> walk;
        bool visited[farEdge-nearEdge+1][width]={};
        // Seeds are real interior paving at least 20 blocks inside the gate.
        for(int out=nearEdge;out<=-20;out+=4)for(int across=-4;across<=4;++across) {
            int z=ground(out,across);const auto p=point(out,across);
            if(z>=1 && world.getBlock(p.u,p.v,z,nullptr).blockType()==BlockRoad) {
                walk.push_back({out,across});visited[out-nearEdge][across+sideLimit]=true;
            }
        }
        for(size_t n=0;n<walk.size();++n) {
            const auto cell=walk[n],p=point(cell.u,cell.v);
            const int z=ground(cell.u,cell.v);
            if(cell.u>=14 && std::abs(cell.v)<sideLimit && cell.u<farEdge &&
               world.getBlock(p.u,p.v,z,nullptr).blockType()==BlockRoad &&
               surface_shrines::exterior(world.getField(p.u,p.v))==z) {
                bool shoulders=true;
                for(int a=-1;a<=1 && shoulders;++a)for(int b=-1;b<=1 && shoulders;++b) {
                    int h=ground(cell.u+a,cell.v+b);shoulders=h>=1 && std::abs(h-z)<=1;
                }
                if(shoulders && bodyFits(world,p.u,p.v,z)){arrival={Fixed(p.u)+.5f,Fixed(p.v)+.5f,Fixed(z+1)};return true;}
            }
            for(const auto d:{wollay::WardPoint{-1,0},{1,0},{0,-1},{0,1}}) {
                const int u=cell.u+d.u,v=cell.v+d.v;
                if(u<nearEdge || u>farEdge || std::abs(v)>sideLimit || visited[u-nearEdge][v+sideLimit])continue;
                const int next=ground(u,v);
                if(next<1 || std::abs(next-z)>1)continue;
                visited[u-nearEdge][v+sideLimit]=true;walk.push_back({u,v});
            }
        }
    }
    return false;
}

template<class Surface>
bool outdoorWalk(World &world,int x,int y,int ground,Surface &surface,bool paved)
{
    constexpr int reach=22,width=reach*2+1;
    // Once the chosen bank can reach a real point 22 blocks away, the traveler
    // can leave a saved obstruction without climbing, flying or swimming.
    struct Step {int u,v,z;};
    int heights[width][width];for(auto &row:heights)std::fill(row,row+width,-2);
    bool seen[width][width]={};seen[reach][reach]=true;
    std::vector<Step> walk{{0,0,ground}};
    for(size_t n=0;n<walk.size();++n) {
        const Step at=walk[n];
        if(std::abs(at.u)==reach || std::abs(at.v)==reach)return true;
        for(const auto d:{wollay::WardPoint{1,0},{-1,0},{0,1},{0,-1}}) {
            int u=at.u+d.u,v=at.v+d.v;
            if(seen[u+reach][v+reach])continue;
            int &z=heights[u+reach][v+reach];
            if(z==-2) {
                z=surface(x+u,y+v);
                if(z>=1 && ((paved && world.getBlock(x+u,y+v,z,nullptr).blockType()!=BlockRoad) ||
                            !bodyFits(world,x+u,y+v,z,true)))z=-1;
            }
            if(z<1 || std::abs(z-at.z)>1)continue;
            seen[u+reach][v+reach]=true;walk.push_back({u,v,z});
        }
    }
    return false;
}
} // namespace arrival_streets
