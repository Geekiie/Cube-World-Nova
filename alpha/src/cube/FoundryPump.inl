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

// The stair starts at the back wall of the drained bay. Everything
// beyond the landing is below the existing mine, including its lava bed.
void floodvault(Zone &z,const PumpBay &p) {
    const unsigned key=landHash(0x2c86,p.x,p.y);
    const Block abyss(Color(33,96,122),BlockWater|inside);
    const Block iron(Color(57,70,76),BlockBuilding|inside);
    const Block copper(Color(169,103,62),BlockBuilding|inside);
    const Block light(Color(104,232,211),13|inside);
    const Block glow(Color(244,163,78),13|inside);
    for(int d=17;d<=131;++d)for(int x=-52;x<=149;++x) {
        const auto c=reservoir::shape(x,d,key);
        if(!c.open)continue;
        const int wx=p.x+x,wy=p.y-d;
        const int grain=int(landHash(key,wx/2,wy/2)%12);
        Column col(z,wx,wy,p.bed+c.floor,p.bed+c.ceiling);
        auto at=[&](int h)->Block&{return col.at(p.bed+h);};
        at(c.floor)=c.road?
            Block(Color(89+grain,100+grain,101+grain),BlockRoad|inside):
            Block(Color(47+grain,70+grain,81+grain),BlockRock|inside);
        // The machine room reaches over the first treads. Its exposed cap
        // must not qualify as a vein of breakable ore in the next pass.
        at(c.ceiling)=d<=31?iron:roof;
        for(int h=c.floor+1;h<c.ceiling;++h)at(h)=h<=c.water?abyss:dry;
        // A burnished drainage strip leads down from the wheel. Light
        // wells border the switchback, set flush so a pet can walk it too.
        if(c.road && d<=47) {
            if(std::abs(x)==2)at(c.floor)=d%7==1?light:copper;
            else if(d%4==1)at(c.floor)=bridge;
        }
        if(c.pier>=0) {
            const auto core=reservoir::pipes[c.pier];
            const int dx=std::abs(core.x-x),dy=std::abs(core.d-d);
            for(int h=c.floor+1;h<c.ceiling;++h) {
                const int lip=std::min(h-c.floor,c.ceiling-h);
                const int span=2+c.pier%2+std::max(0,6-lip)/2;
                const int ring=std::max(dx,dy)+(std::min(dx,dy)+1)/2;
                if(ring<=span)at(h)=(lip==3 || lip==5)?copper:iron;
                if(ring==span && (!dx || !dy) && lip>5)at(h)=h%6==0?light:bridge;
            }
        }
        if(c.shard>0) {
            int cap=std::min(c.ceiling-2,c.floor+c.shard+3);
            for(int h=c.floor+1;h<=cap;++h)
                at(h)=h==cap?light:Block(Color(52+grain,103+(h-c.floor)*4,129+grain),BlockRock|inside);
        }
        // The two surviving pressure bells stand on three pairs of
        // buttresses. The smaller one is broken open above the west cache.
        for(int which=0;which<2;++which) {
            auto center=reservoir::caches[which];
            const int dx=x-center.x,dy=d-center.d,rr=dx*dx+dy*dy;
            if(rr>169)continue;
            const int dist=int(std::sqrt(float(rr)));
            const bool post=(std::abs(dx)>=8 && std::abs(dx)<=10 && std::abs(dy)<=1) ||
                (std::abs(std::abs(dx)-5)<=1 && std::abs(std::abs(dy)-8)<=1);
            const bool broken=!which && dx>1 && dy<3;
            if(dist==11 || dist==6)at(c.floor)=((dx+dy)%7==0)?glow:copper;
            for(int h=c.floor+1;h<c.ceiling;++h) {
                const int k=h+33;
                if(post && k<=16 && (!broken || k<6))at(h)=k==4?glow:k%5==0?copper:iron;
                if(broken)continue;
                if(dist>=8 && dist<=10 && k>=14 && k<=16)at(h)=k==15?copper:iron;
                if(k>=7 && k<=17) {
                    const int radius=k<=9?6:k<=14?5:18-k;
                    if(dist==radius)at(h)=k==8 || k==13?glow:copper;
                    if(dist==0 || (dist<=1 && k==7))at(h)=iron;
                }
                if(k>17 && dist==0)at(h)=k%3==0?copper:iron;
                if(k==16 && (!dx || !dy) && dist<=9)at(h)=iron;
            }
        }
    }
}
void pumpGallery(Zone &z,const PumpBay &p) {
    // Two descending sides lead back to the ordinary foundry floor. The
    // ledge behind the grate has a full three blocks of usable standing room.
    for(int dx=-5;dx<=5;++dx)for(int dy=-7;dy<=-5;++dy) {
        // The old gallery slopes west. Its floor at -6 is two below
        // datum, so meet it with a half landing at -5 on all three rows.
        const int foot=p.bed-(dx==-5?1:PumpBay::step(dx));
        Column col(z,p.x+dx,p.y+dy,foot,p.bed+3);
        col.at(foot)=Block(Color(102,99,91),BlockRoad|inside);
        for(int h=foot+1;h<=p.bed+3;++h)col.at(h)=dry;
    }
    // The grate and its upright jambs separate the upper room from the new stair.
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
    // Close the sides of the stair where it passes the old room's
    // far lip. A mineable seam can extend two cells into ordinary stone
    // here from above the cap. Leave any occupied upper gallery untouched.
    for(int dx:{-3,3})for(int d=18;d<=20;++d) {
        Column cheek(z,p.x+dx,p.y-d,p.bed-2,p.bed+3);
        for(int h=p.bed-2;h<=p.bed+3;++h) {
            auto &b=cheek.at(h);
            if(b.type==roof.type)b=Block(Color(92,89,86),BlockRock|inside);
        }
    }
    floodvault(z,p);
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
