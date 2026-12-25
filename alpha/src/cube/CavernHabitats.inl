// The physical terrain masks belong to the painted grid. The encounter name is significant:
// a Bog Frog borrows an Onionling rig and a Root Shellback borrows a Wolf rig.
namespace habitat_land = caverns::landscape;
// Expedition tents out in the Warrens have been commandeered. Leave the
// signed landing, its turn and the approach to the waystone in peace.
constexpr float CampWatchRadius=71.f;
bool warrenCamp(const Zone &z,int f,const caverns::Plan &p,const habitat_land::Spot &fire) {
    if(!f || !p.linked || p.look!=24)return false; // Goblin Warrens
    const auto &g=habitat_land::grid(p,false);
    const auto &c=g.at(fire.x,fire.y);
    return (c.flags&habitat_land::Open) && !(c.more&(habitat_land::Haven|habitat_land::Town)) &&
        stairAlong(z,f,fire.y)>caverns::grand_stair::Foot+caverns::grand_stair::Reach;
}
unsigned preferredHabitat(const Spawn &s) {
    using namespace habitat_land;
    const std::string_view title=s.fullTitle.empty()?std::string_view(s.name):std::string_view(s.fullTitle);
    auto named=[&](std::initializer_list<const char*> words) {
        for(const char *word:words)if(title.find(word)!=std::string_view::npos)return true;
        return false;
    };
    if(named({"Moth","moth"," Bat","Pipistrelle","Fly","fly","Wasp","Hornet","Mosquito","Swarm of Bats","Drone"}))
        return HabitatFlight;
    if(named({"Clockwork Crab","Prism Crab","Calcite Crab","Limpet","Glasscoil"}))return HabitatCrevice;
    if(named({"Frog","Toad","Newt","Crocodile","Leech","Turtle","Crab","Eel","Angler","Salamander","Reef",
              "Lagoon","Mermaid","Merman","Rimpool","Wallow","Mud Slime","Mud Grub","Mudslinger","Sluice","Pool "}))
        return HabitatBank;
    if(named({"Root","root","Treant","Ent","Fern","Sap Slime","Sapling","Bramble","Vine","vine","Thicket",
              "Stalkwalker","Mycelium","Puffball","Moss Crawler","Walking Pollard"}))return HabitatRoots;
    if(named({"Burrow","Crawler","Spider","Weaver","Scorpion","Rockling","Rubble","Fossil","Mole","Stalactite",
              "Lurker","Grub","Mite","Glowworm","Dangler","Spinner","Cocoon","Shale","Gorgon"}))return HabitatCrevice;
    switch(s.race) {
    case RaceBat: case RaceCrow: case RaceSeagull: case RaceHornet: case RaceFly: case RaceMidge:
    case RaceOwl: case RaceMosquito: case RaceBumblebee: case RaceLumenMoth:return HabitatFlight;
    case RaceFrog: case RaceCrocodile: case RaceTurtle: case RaceSeaCrab:return HabitatBank;
    default:return HabitatDry;
    }
}
unsigned feedingCover(std::string_view name) {
    using namespace habitat_land;
    auto has=[&](std::initializer_list<const char*> words) {
        for(const char *word:words)if(name.find(word)!=name.npos)return true;
        return false;
    };
    if(has({"Firefly","Mosquito","Willow Wisp","Dangler","Leech","Lantern Toad","Newt","Reed","Mist Jelly"}))
        return HabitatBank;
    if(has({"Moth","Glowbeetle","Honey","Boar","Spore","Pollen","Capling","Grub","Fern","Bloom","Willow","Wasp","Hart","Gloam Bear"}))
        return HabitatRoots;
    if(has({" Bat","Wolf","Hound","Prowler","Stalker","Shellback","Scorpion","Spider","Golem","Gargoyle","Geode","Bone","Fossil","Crag","Stone","Ore "}))
        return HabitatCrevice;
    return 0;
}
bool habitatFoot(const habitat_land::Grid &g,int x,int y,unsigned kind) {
    using namespace habitat_land;
    const unsigned bits=habitatsAt(g,x,y);
    if(!(bits&kind) || bits&HabitatHaven)return false;
    const auto &c=g.at(x,y);
    const int depth=int(c.water)-c.ground;
    if(c.roof-std::max<int>(c.water,c.ground)<5)return false;
    if(kind==HabitatFlight)return true;
    return kind==HabitatBank?depth<=2:depth<=0;
}
// Project the selected encounter onto physical habitat, close enough for a traveler at the site
// to activate it. A bank species on a dry mesa can shelter in a dry crevice. Never disable a slot.
bool settleHabitat(Zone &z,Spawn &s,int floor,const caverns::Plan &p,int targetX,int targetY,int radius,
                   std::vector<cavern_social::Neighbor> &neighbors,bool camp=false) {
    using namespace habitat_land;
    const auto &g=grid(p,false);
    if(g.ecology.empty())return false;
    const auto social=cavern_social::group(s.name);
    const unsigned cover=feedingCover(s.fullTitle.empty()?std::string_view(s.name):std::string_view(s.fullTitle));
    const unsigned kind=preferredHabitat(s);
    const unsigned key=caverns::hash(p.seed,int(s.creatureId&0xfffffff),floor);
    const int ox=targetX,oy=targetY;
    int bestX=ox,bestY=oy,best=-1000000;
    auto weigh=[&](int x,int y) {
        if(!g.inside(x,y))return;
        const auto mask=habitatsAt(g,x,y);
        const auto &c=g.at(x,y);
        if(!mask || mask&HabitatHaven || (!g.art.empty() && (g.art[(y-g.y0)*g.w+x-g.x0]&ArtSeal)))return;
        if(camp) {
            // Outside the tent and crate footprints, on the same open shelf.
            // Keep a view of the fire even on a camp cut into a winding route.
            const int dx=x-ox,dy=y-oy,d=dx*dx+dy*dy;
            if(d<64 || d>169 || !(mask&HabitatDry) || std::abs(c.ground-g.at(ox,oy).ground)>2 ||
               stairAlong(z,floor,y)<caverns::grand_stair::Foot+caverns::grand_stair::Reach+12)return;
            for(int t=1;t<8;++t) {
                const auto &step=g.at(ox+dx*t/8,oy+dy*t/8);
                if(!(step.flags&Open) || std::abs(step.ground-c.ground)>3 || step.more&(Town|Haven))return;
            }
        }
        const int depth=int(c.water)-c.ground;
        const int head=c.roof-std::max<int>(c.water,c.ground);
        if(head<5 || (depth>0 && kind!=HabitatFlight && (kind!=HabitatBank || depth>2)))return;
        const int wx=ax(z,floor,x),wy=z.m_depthTownY+y;
        if(std::abs(wx/256-z.m_position[0])>1 || std::abs(wy/256-z.m_position[1])>1)return;
        if(!cavern_social::fits(neighbors,x,y,social))return;
        int affinity=((mask&kind)?640:0)+((mask&cover)?360:0);
        if(kind==HabitatBank && mask&HabitatRoots && p.look==12)affinity+=110;
        const int slope=std::abs(g.at(x+1,y).ground-g.at(x-1,y).ground)+std::abs(g.at(x,y+1).ground-g.at(x,y-1).ground);
        const int quality=affinity-12*slope-3*(std::abs(x-ox)+std::abs(y-oy))+int(caverns::hash(key,x,y)%23);
        if(quality>best){best=quality;bestX=x;bestY=y;}
    };
    weigh(ox,oy);
    // The offset scatters a brood through cover while retaining its shared territory.
    if(camp)for(int d=8;d<=12;d+=2)for(int j=-6;j<=6;j+=2)for(int side:{-1,1}) {
        weigh(ox+side*d,oy+j);
        weigh(ox+j,oy+side*d);
    }
    const int samples=radius>30?240:100;
    for(int i=0;i<samples;++i) {
        const unsigned h=caverns::hash(key,i,141);
        const int r=i<36?std::min(radius,8):radius;
        weigh(ox+int(h%unsigned(2*r+1))-r,oy+int((h>>12)%unsigned(2*r+1))-r);
    }
    if(best==-1000000)return false;
    const auto &c=g.at(bestX,bestY);
    s.position={Fixed(ax(z,floor,bestX))+.5f,Fixed(z.m_depthTownY+bestY)+.5f,Fixed(base(z,floor)+c.ground+1)};
    neighbors.push_back({bestX,bestY,social});
    return true;
}

void settleFloorBands(Zone &z,int first,int end,int floor,const caverns::Plan &p) {
    using namespace habitat_land;
    const auto &g=grid(p,false);
    if(g.ecology.empty())return;
    std::vector<Spawn*> residents;
    for(int i=first;i<end;++i) {
        auto *s=z.m_spawns[i];
        if(marked(s->questZone[2]) && roleOf(s->questZone[2])==Wanderer && floorOf(s->questZone[2])==floor)
            residents.push_back(s);
    }
    if(residents.empty())return;
    std::vector<cavern_social::Neighbor> neighbors;
    neighbors.reserve(residents.size());
    auto assign=[&](int x,int y,int members,float radius) {
        const bool camp=radius==CampWatchRadius;
        cavern_social::Group lead{};
        int homeX=x,homeY=y;
        for(int k=0;k<members && !residents.empty();++k) {
            auto best=residents.end();
            int lowest=1000000000;
            for(auto it=residents.begin();it!=residents.end();++it) {
                const auto &s=**it;
                const int dx=(int(s.position[0])-z.m_depthTownX)*sign(floor)-x,dy=int(s.position[1])-z.m_depthTownY-y;
                const unsigned home=preferredHabitat(s);
                const auto social=cavern_social::group(s.name);
                if(k && (k>=lead.size || social.family!=lead.family))continue;
                // Nestmates share their roost or cover. A den keeps its hunter by its own feeding ground.
                // Use the floor's own raiders and missile troops first.
                const bool goblin=camp && std::strncmp(s.name,"Goblin ",7)==0;
                const bool ranged=goblin && (std::strncmp(s.name,"Goblin Archer",13)==0 ||
                                              std::strncmp(s.name,"Goblin Slinger",14)==0);
                const int score=dx*dx+dy*dy-((habitatsAt(g,x,y)&home)?1800:0)-
                                (goblin?4000000:0)-(goblin && ranged==(k==1)?1000000:0);
                if(score<lowest){best=it;lowest=score;}
            }
            if(best==residents.end())break;
            Spawn &s=**best;
            const int radiusAtSite=k?13:22;
            if(!settleHabitat(z,s,floor,p,homeX,homeY,radiusAtSite,neighbors,camp))break;
            if(!k) {
                lead=cavern_social::group(s.name);
                if(!camp){homeX=neighbors.back().x;homeY=neighbors.back().y;}
            }
            s.spawnRadius=radius;
            residents.erase(best);
        }
    };
    // Many outer reaches belong to sectors which have never owned a creature slot. The server
    // already streams nine sectors. Reserve existing slots from the nearest populated neighbor.
    struct Ground {int zx,zy,x,y,free;};
    std::vector<Ground> ground;
    auto supply=[&](int x,int y,int count) {
        const int zx=ax(z,floor,x)/256,zy=(z.m_depthTownY+y)/256;
        auto gnd=std::find_if(ground.begin(),ground.end(),[&](const Ground &s){return s.zx==zx && s.zy==zy;});
        if(gnd==ground.end())ground.push_back({zx,zy,x,y,count});
        else gnd->free+=count;
    };
    std::vector<const Spot*> posts;
    for(const auto &spot:g.spots) {
        if(spot.kind==Post)posts.push_back(&spot);
        if(spot.kind==Nest)supply(spot.x,spot.y,3);
    }
    // Enrollment reserves seven residents and five extra pack members at these exact posts.
    // The first thirty ordinary posts always fit in the ninety-member floor allocation.
    if(!posts.empty())for(int i=0;i<12;++i) {
        const auto &spot=*posts[(i*3+floor)%posts.size()];
        supply(spot.x,spot.y,1);
    }
    for(size_t i=0;i<posts.size() && i<30;++i)supply(posts[i]->x,posts[i]->y,2);
    auto guard=[&](int x,int y,int members,float radius) {
        const int zx=ax(z,floor,x)/256,zy=(z.m_depthTownY+y)/256;
        {
            // One owning sector selects the social group even when two sectors can reach this site.
            Ground *best=nullptr;int distance=INT_MAX;
            for(auto &s:ground) {
                const int dx=s.x-x,dy=s.y-y;
                if(!s.free || std::abs(s.zx-zx)>1 || std::abs(s.zy-zy)>1)continue;
                const int score=dx*dx+dy*dy+(s.zx==zx && s.zy==zy?0:1600);
                if(score<distance){distance=score;best=&s;}
            }
            if(!best)return;
            const int band=std::min(members,best->free);
            best->free-=band;
            if(best->zx==z.m_position[0] && best->zy==z.m_position[1])assign(x,y,band,radius);
        }
    };
    // Borrow a patrol from the nearest enrolled post before other sites lay
    // claim to it. No new spawn ordinals, equipment rolls or respawn keys.
    if(p.look==24 && floor>0 && p.linked) {
        const auto actual=postsFor(z,floor);
        if(!actual.empty()) {
            ground.clear();
            for(int n=0;n<7;++n) {
                const auto &post=actual[(3*n+floor)%actual.size()];
                supply(post[0],post[1],1);
            }
            for(size_t n=0;n<actual.size() && n<30;++n)supply(actual[n][0],actual[n][1],2);
            for(const auto &spot:g.spots)if(spot.kind==Nest)supply(spot.x,spot.y,3);
            for(int i=0;i<g.camps;++i) {
                const auto &camp=g.camp[i];
                if(warrenCamp(z,floor,p,camp))guard(camp.x,camp.y,2,CampWatchRadius);
            }
        }
    }
    for(const auto &reach:g.journey)guard(reach.x,reach.y,2+(reach.kind%3==2),80.f+reach.kind);
    for(const auto &site:g.approach)guard(site.x,site.y,2,76.f);
    // Keep moving scouts and feeding pairs part-way along the long walks between the signal fires.
    for(size_t i=0;i<g.legs.size();++i) {
        const auto &turns=g.legs[i].turns;
        if(turns.size()<4)continue;
        const size_t n=(turns.size()-1)*(35+caverns::hash(p.seed,int(i),96)%31u)/100;
        guard(turns[n].x,turns[n].y,1+int(i%3==1),73.f);
    }
    for(auto *s:residents) {
        const int x=(int(s->position[0])-z.m_depthTownX)*sign(floor),y=int(s->position[1])-z.m_depthTownY;
        // Old posts are enrollment coordinates; a beetle colony, a wolf den and a lone golem
        // assigned there occupy different territories in the finished land.
        if(!settleHabitat(z,*s,floor,p,x,y,34,neighbors) &&
           !settleHabitat(z,*s,floor,p,x,y,76,neighbors))
            settleHabitat(z,*s,floor,p,x,y,132,neighbors);
    }
}
