// Kept with the cave builder so its interior air, stone and mesh agree with the mine.
struct PumpBay {
    int x,y,bed;
    static PumpBay from(const Zone &zone) {
        return {zone.m_position[0]*256+heights::rooms[heights::Machine],zone.m_pumpAxisY-9,zone.m_pumpBed};
    }
    static int step(int dx) {return (std::min)(3,5-std::abs(dx));}
    // The side recess is cut below the southern apron. Its grating is the
    // only entrance. A three-wide original aisle remains level on either side.
    template<class Visit> void wetCells(Visit visit)const {
        for(int dx=-4;dx<=4;++dx)for(int dy=-7;dy<=-5;++dy)
            for(int k=1;k<=step(dx);++k)visit(x+dx,y+dy,bed+1-k,k,false);
        for(int dx=-1;dx<=1;++dx)for(int dz=-2;dz<=0;++dz)
            visit(x+dx,y-8,bed+dz,3,true);
    }
};
const Block sumpWater(Color(52,101,137),BlockWater|inside);
const Block sumpBars(Color(111,119,104),BlockBuilding|inside);

void pumpGallery(Zone &z,const PumpBay &p) {
    // Two descending sides lead back to the ordinary foundry floor. The
    // ledge behind the grate has a full three blocks of usable standing room.
    for(int dx=-5;dx<=5;++dx)for(int dy=-7;dy<=-5;++dy) {
        const int foot=p.bed-PumpBay::step(dx);
        Column col(z,p.x+dx,p.y+dy,foot,p.bed+3);
        col.at(foot)=Block(Color(102,99,91),BlockRoad|inside);
        for(int h=foot+1;h<=p.bed+3;++h)col.at(h)=dry;
    }
    // The grate remains the only entrance. Give the horn and its operator
    // room for a side view of the work, leaving both upright gate jambs intact.
    for(int dx=-5;dx<=5;++dx)for(int dy=-17;dy<=-8;++dy) {
        const bool gate=dy==-8 && std::abs(dx)<=1;
        const bool wall=std::abs(dx)==5 || dy==-17 || (dy==-8 && !gate);
        Column col(z,p.x+dx,p.y+dy,p.bed-3,p.bed+4);
        col.at(p.bed-3)=Block(Color(113,105,94),BlockRoad|inside);
        for(int dz=-2;dz<=4;++dz) {
            const bool enclosure=wall || dz==4 || (gate && dz>=1);
            Color rock=dz==-1?Color(81,103,108):Color(92,89,86);
            col.at(p.bed+dz)=enclosure?Block(rock,BlockRock|inside):dry;
        }
        if(dx==-4 && dy==-16) {
            col.at(p.bed-2)=bridge;col.at(p.bed-1)=bridge;
            col.at(p.bed)=Block(Color(199,145,84),13|inside);
            col.at(p.bed+1)=bridge;
        }
        if(std::abs(dx)==5 && (dy==-13 || dy==-11))
            col.at(p.bed-1)=Block(Color(125,142,142),BlockRock|inside);
    }
    p.wetCells([&](int x,int y,int zed,int,bool grate) {
        Column col(z,x,y,zed,zed);col.at(zed)=grate?sumpBars:sumpWater;
    });
    // Approach the near bearing from its west side. These are fixed iron
    // treads and a low platform, separate from the moving part's hit surface.
    for(int dx=-8;dx<=8;++dx)for(int dy=0;dy<=3;++dy) {
        const int axis=heights::rooms[heights::Machine];
        int local=p.bed+heights::tunnelFloor(0,axis+dx)-heights::tunnelFloor(0,axis);
        int tread=cinder_crossing::pumpTop(p.bed,local,dx,dy);
        Column col(z,p.x+dx,p.y+dy,(std::min)(p.bed,local)-1,tread+5);
        for(int h=(std::min)(p.bed,local)-1;h<=tread;++h) {
            Color tint=h<tread?Color(89,87,79):dy==1 || std::abs(dx)==6?Color(160,135,91):Color(123,119,104);
            col.at(h)=Block(tint,BlockBuilding|inside);
        }
        for(int h=tread+1;h<=tread+5;++h)col.at(h)=dry;
    }
}
std::string pumpKey(const Zone &z) {
    return "nova/cave-pump/v1/"+std::to_string(z.m_position[0])+"_"+std::to_string(z.m_position[1]);
}
struct PumpReceipt {int seed,x,y,bed;traveler::Seal hand;};
static_assert(sizeof(PumpReceipt)==32,"fixed width foundry receipt");
bool readPump(World &w,const Zone &z,bool &latched) {
    BytesIO bytes;latched=false;
    bool found=false;
    if(!w.m_database.readOptional(pumpKey(z),bytes,found))return false;
    if(!found)return true;
    if(bytes.size()!=sizeof(PumpReceipt))return false;
    PumpReceipt old{};bytes.read(&old,sizeof(old));
    const auto bay=PumpBay::from(z);
    latched=old.seed==w.m_generationSeed && old.x==bay.x && old.y==bay.y && old.bed==bay.bed &&
            old.hand!=traveler::Seal{};
    return latched;
}
void movePumpWater(World &w,Zone &z,int stage,ServerUpdates *out,bool snapshot=false) {
    PumpBay::from(z).wetCells([&](int x,int y,int h,int threshold,bool grate) {
        const auto was=w.getBlock(x,y,h,&z);
        // Preserve a player's existing cut or construction. A late join
        // receives the actual cell, including that edit, in its zone snapshot.
        if(!snapshot) {
            // Lighting rewrites all three channels on non-solid water. Iron
            // remains identifiable by its casting color. Never refill an edit.
            if(stage<threshold || (grate ? was.type!=sumpBars.type || !(was.color==sumpBars.color) :
                                            was.type!=sumpWater.type))return;
            w.setBlock(x,y,h,dry,&z);
        }
        if(out) {
            Zone::CubeChange cell;cell.position={x,y,h};cell.block=snapshot?was:dry;cell.day=w.m_day;
            out->blocks.push_back(cell);
        }
    });
}
