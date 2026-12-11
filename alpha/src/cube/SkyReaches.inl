// 2.2.40 the upper reaches of a revision-7 sky cluster (WollayHeights.h reaches[], drafts[];
// notes2240\sky-islands.md). Included by WollayHeights.cpp after its anonymous helpers (place, gather,
// stairWorld), inside namespace cube::heights.
//
// The meridian astronomers' myths (AncientLayers.inl) say that where they worked longest the stones forgot
// which way was down. Above the sanctuary their last work still floats: the Halo Steps (a great standing
// halo, broken, on a stepped dais), the Choir Court (a ring of white pillars, open to the west, where three
// winged figures stand looking west), the Halo Crown (a gold halo floating over four slender pillars, and a
// star-well in its floor that drops into a grotto in the keel, its walls seamed with sun opal) and, off the
// chain where the statues look, the Whale's Rest: the bones of a sky whale on a broad turf island.
// No stair reaches them. Between each pair a draft column, marked by a floating broken ring, lifts a
// glider to the next; a fall inside a column is gentle. Blocks, plants, pickups, two chests and two
// inscription stones, from hashes only (no rand()), appended after every older object of the zone.
namespace {
const Color ReachPearl(219,223,206),ReachLedge(191,203,194),ReachShade(151,174,183),ReachGilt(219,201,145);
const Color ReachBone(226,221,203),ReachBoneShade(203,197,178),ReachMoss(164,178,132);
// One dais stone of the Halo Crown says the reaches stand (reachesStand); nothing else is this colour there.
const Color ReachMarker(221,224,207);
constexpr int KeelDepth[ReachCount]={9,11,16,10};

int reachFloor(const Zone &z,int i) { return z.m_skyFloor+reaches[i].h; }
int worldX(const Zone &z,int u) { return z.m_position[0]*256+u; }
int worldY(const Zone &z,int v) { return z.m_position[1]*256+v; }
unsigned reachHash(const World &w,int a,int b) { return wollay::landHash(unsigned(w.m_generationSeed)^0x52454143u,a,b); }

// The cluster's ground stays well below every reach and its keel (a cluster under a mountain shoulder has none).
bool reachRoom(World &w,Zone &z) {
    for(int i=0;i<ReachCount;++i) {
        const auto &s=reaches[i];
        const int keel=reachFloor(z,i)-KeelDepth[i]-6;
        for(int dx=-s.r;dx<=s.r;dx+=3) for(int dy=-s.r;dy<=s.r;dy+=3) {
            const int u=s.u+dx,v=s.v+dy;
            if(u<0 || v<0 || u>255 || v>255 || dx*dx+dy*dy>s.r*s.r) continue;
            if(z.m_fields[u+v*256].m_groundZ+24>keel) return false;
        }
    }
    return true;
}
// The island: a flat turf shelf over a deep stone keel, scalloped like the cluster below it.
void reachIsle(World &w,Zone &z,int i,unsigned key) {
    const auto &s=reaches[i];
    const int datum=reachFloor(z,i),limit=s.r+3;
    for(int dx=-limit;dx<=limit;++dx) for(int dy=-limit;dy<=limit;++dy) {
        const int u=s.u+dx,v=s.v+dy;
        if(u<1 || v<1 || u>254 || v>254) continue;
        const int rim=s.r*s.r-dx*dx-dy*dy+caverns::wave(dx+2*dy+int((key>>(i*5))&15),18)*s.r/2;
        if(rim<0) continue;
        const unsigned grain=reachHash(w,worldX(z,u),worldY(z,v));
        // The high turf is a little paler and cooler than the meadow islands below.
        place(w,z,u,v,datum,Color(146+grain%11,174+grain%12,128),BlockGrass);
        const int depth=2+(std::min)(rim,s.r*s.r)*KeelDepth[i]/(s.r*s.r)+int((grain>>8)%3==0);
        const int seam=2+(dx+dy+60)%3;
        for(int h=1;h<=depth;++h) {
            Color c(139,155,165);
            if(h==1) c=Color(163,175,150);
            else if(h==seam) c=Color(184,194,186);
            else if(h>=depth-1) c=Color(112,134,156);
            place(w,z,u,v,datum-h,c,BlockRock);
        }
    }
}
// Open turf at (u,v) on reach i: the grass at the reach's datum with two clear blocks above.
bool openTurf(World &w,Zone &z,int i,int u,int v) {
    if(u<1 || v<1 || u>254 || v>254) return false;
    const int datum=reachFloor(z,i),x=worldX(z,u),y=worldY(z,v);
    return w.getBlock(x,y,datum,&z).blockType()==BlockGrass && !w.getBlock(x,y,datum+1,&z).isSolid() &&
           !w.getBlock(x,y,datum+2,&z).isSolid();
}
bool hasTurf(World &w,Zone &z,int i,int u,int v) {
    if(u<1 || v<1 || u>254 || v>254) return false;
    return w.getBlock(worldX(z,u),worldY(z,v),reachFloor(z,i),&z).isSolid();
}
void plant(Zone &z,int x,int y,int h,int type,float scale,float turn,bool sway) {
    Zone::Plant p; p.type=type;
    p.position={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(h)};
    p.rotation=turn; p.scale=scale; p.daylight=255.f;
    if(sway) p.flags|=1<<PlantFlagSway;
    z.m_plants.push_back(p);
}
// A Wind-plume where the wind settles it, in a tuft of pale plume grass; tried at a few nearby spots.
void plumeStand(World &w,Zone &z,int i,int u,int v,bool herb) {
    static const int tries[][2]={{0,0},{2,1},{-2,1},{1,-2},{-1,3},{3,-1}};
    for(const auto &t:tries) {
        const int pu=u+t[0],pv=v+t[1];
        if(!openTurf(w,z,i,pu,pv)) continue;
        const int x=worldX(z,pu),y=worldY(z,pv),h=reachFloor(z,i)+1;
        if(herb) fieldcraft::harvest(z,x,y,h,7); // blue edelweiss, the highland herb
        else gather(z,pu,pv,h,87);              // Wind-plume
        const unsigned k=reachHash(w,x,y);
        for(int n=0;n<4;++n) {
            const int tu=pu+(n&1?1:-1)*(1+int((k>>(n*3))%2)),tv=pv+(n&2?1:-1)*int((k>>(n*3+1))%2);
            if(!openTurf(w,z,i,tu,tv)) continue;
            plant(z,worldX(z,tu),worldY(z,tv),h,herb?PlantCornflower:PlantWheat,herb?.08f:.075f+.01f*float(n%2),
                  float((k>>(n*4))%360),true);
        }
        return;
    }
}
// Blue cornflowers scattered on the turf, never on the stonework.
void skyFlowers(World &w,Zone &z,int i,int count) {
    const auto &s=reaches[i];
    for(int n=0;n<count;++n) {
        const unsigned k=reachHash(w,worldX(z,s.u)+n*31,worldY(z,s.v)-n*17);
        const int u=s.u+int(k%unsigned(2*s.r-1))-(s.r-1),v=s.v+int((k>>8)%unsigned(2*s.r-1))-(s.r-1);
        if(!openTurf(w,z,i,u,v)) continue;
        plant(z,worldX(z,u),worldY(z,v),reachFloor(z,i)+1,n%3?PlantCornflower:PlantGrass3,.07f+.01f*float(n%3),
              float((k>>16)%360),true);
    }
}
void reachChest(World &w,Zone &z,int u,int v,int h,const Item *goods,int count,int turn) {
    Zone::Object chest;
    chest.type=StaticObjectChest;
    chest.rotation=turn;
    chest.position=plasma::Vector<3,Fixed>(Fixed(worldX(z,u))+.5f,Fixed(worldY(z,v))+.5f,Fixed(h));
    chest.size=plasma::Vector<3,float>(3.f,2.f,2.f);
    chest.active=StaticObjectStockedChest;
    chest.inventory.m_inventoryTabs.resize(5);
    for(int n=0;n<count;++n) chest.inventory.add(goods[n]);
    z.m_objects.push_back(chest);
}
void reachStone(Zone &z,int u,int v,int h,int role) {
    Zone::Object o;
    o.type=StaticObjectStoneTable;
    o.position=plasma::Vector<3,Fixed>(Fixed(worldX(z,u))+.5f,Fixed(worldY(z,v))+.5f,Fixed(h));
    o.rotation=1; o.size={2.f,2.f,2.5f};
    o.unused38=ReachMark|role;
    z.m_objects.push_back(o);
}
Item skyGood(int id) { Item i; i.category=ItemCategoryMaterial; i.id=static_cast<unsigned char>(id); i.level=1; return i; }
// A plain piece of jewellery at the land's level (Alpha builds its look and power from these fields).
Item skyTrinket(int category,int material,int rarity,int level) {
    Item i; i.category=static_cast<unsigned char>(category); i.id=0; i.material=static_cast<unsigned char>(material);
    i.rarity=static_cast<unsigned char>(rarity); i.level=static_cast<short>(level); return i;
}
int landLevel(World &w,int x,int y) {
    return (std::max)(1,wollay::landAt(w.m_generationSeed,x,y,w.m_compactSettlements,true).power);
}

// A winged figure on a plinth, looking west (-u), its wings spread behind it. form 1 has lost its left wing,
// its head and its halo (the pieces lie at its feet); form 2 is the leader, its wings a block higher.
void wingedFigure(World &w,Zone &z,int u,int v,int floor,int form) {
    auto put=[&](int du,int dv,int h,const Color &c){place(w,z,u+du,v+dv,floor+h,c,BlockBuilding);};
    for(int du=-1;du<=1;++du) for(int dv=-1;dv<=1;++dv) put(du,dv,1,ReachShade);
    put(0,-1,2,ReachPearl); put(0,0,2,ReachPearl); put(0,1,2,ReachPearl);
    put(0,0,3,ReachPearl); put(0,0,4,ReachPearl);
    put(0,0,5,ReachPearl); put(0,1,5,ReachLedge);
    if(form!=1) {
        put(0,-1,5,ReachLedge); put(0,0,6,ReachPearl);
        // The halo: four gold stones round an open middle over the head.
        put(-1,0,7,ReachGilt); put(1,0,7,ReachGilt); put(0,-1,7,ReachGilt); put(0,1,7,ReachGilt);
    } else {
        put(-2,-2,1,ReachPearl); put(-2,-1,1,ReachLedge); put(-3,-3,1,ReachGilt); // head, shoulder, halo stone
    }
    static const int lo[]={4,4,5,6},hi[]={6,7,8,9};
    const int lift=form==2?1:0;
    for(int side:{-1,1}) {
        if(form==1 && side<0) continue;
        for(int k=1;k<=4;++k) for(int h=lo[k-1]+lift;h<=hi[k-1]+lift;++h)
            put(1,side*k,h,h==hi[k-1]+lift?(k==4?ReachGilt:ReachLedge):ReachPearl);
    }
}
// A ring of stones about (u,v) at height h, lying flat; the arc between gapFrom and gapTo degrees is gone.
void flatRing(World &w,Zone &z,int u,int v,int h,float inner,float outer,int gapFrom,int gapTo,bool studs) {
    const int reach=int(outer)+1;
    for(int du=-reach;du<=reach;++du) for(int dv=-reach;dv<=reach;++dv) {
        const float d=std::sqrt(float(du*du+dv*dv));
        if(d<inner || d>outer) continue;
        int a=int(std::lround(std::atan2(float(dv),float(du))*57.29578f));
        if(a<0) a+=360;
        if(a>=gapFrom && a<=gapTo) continue;
        const bool stud=studs && (du==0 || dv==0) && d>(inner+outer)*.5f;
        place(w,z,u+du,v+dv,h,stud?ReachGilt:d>(inner+outer)*.5f?ReachGilt:ReachPearl,BlockBuilding);
    }
}

// ------------------------------------------------------------------------- the Halo Steps
void haloSteps(World &w,Zone &z,unsigned key) {
    const auto &s=reaches[HaloSteps];
    const int F=reachFloor(z,HaloSteps),cu=s.u,cv=s.v;
    // A stepped round dais.
    for(int du=-5;du<=5;++du) for(int dv=-5;dv<=5;++dv) {
        const int d=du*du+dv*dv;
        if(d<=26) place(w,z,cu+du,cv+dv,F+1,d>=20?ReachLedge:ReachPearl,BlockBuilding);
        if(d<=10) place(w,z,cu+du,cv+dv,F+2,d>=6?ReachGilt:ReachPearl,BlockBuilding);
    }
    // The great halo stands on it edge-on to the east and west, one stone thick, gold outside. Its upper
    // western arc has fallen; the pieces lie in the grass to the south-west.
    for(int du=-8;du<=8;++du) for(int dz=-8;dz<=8;++dz) {
        const float d=std::sqrt(float(du*du+dz*dz));
        if(d<6.f || d>7.6f) continue;
        const int a=int(std::lround(std::atan2(float(dz),float(du))*57.29578f));
        if(a>=104 && a<=150) continue;
        place(w,z,cu+du,cv,F+10+dz,d>=6.9f?ReachGilt:ReachPearl,BlockBuilding);
    }
    // A keystone hangs alone in the middle of the ring.
    place(w,z,cu,cv,F+10,ReachGilt,BlockBuilding);
    static const int fallen[][3]={{-6,-4,0},{-7,-4,1},{-5,-5,0},{-8,-3,0},{-7,-6,1},{-6,-6,0}};
    for(const auto &f:fallen)
        if(hasTurf(w,z,HaloSteps,cu+f[0],cv+f[1])) {
            place(w,z,cu+f[0],cv+f[1],F+1,f[2]?ReachGilt:ReachPearl,BlockBuilding);
            if(f[2]) place(w,z,cu+f[0],cv+f[1],F+2,ReachPearl,BlockBuilding);
        }
    // Two broken pillars by the dais.
    for(int side:{-1,1}) {
        const int pu=cu+side*5,pv=cv-7,top=side<0?4:2+int(key%2);
        if(!hasTurf(w,z,HaloSteps,pu,pv)) continue;
        for(int h=1;h<=top;++h) place(w,z,pu,pv,F+h,h==1?ReachShade:ReachPearl,BlockBuilding);
    }
    // A winged figure lies on its face in the grass, its plinth empty, its wings flat beside it.
    const int fv=cv+7;
    if(hasTurf(w,z,HaloSteps,cu+5,fv)) {
        for(int du=-1;du<=1;++du) for(int dv=-1;dv<=1;++dv)
            if(hasTurf(w,z,HaloSteps,cu-4+du,fv+dv)) place(w,z,cu-4+du,fv+dv,F+1,ReachShade,BlockBuilding);
        place(w,z,cu+2,fv,F+1,ReachPearl,BlockBuilding);
        for(int du=3;du<=5;++du) place(w,z,cu+du,fv,F+1,ReachPearl,BlockBuilding);
        for(int side:{-1,1}) for(int k=1;k<=3;++k) {
            const int pv=fv+side*k;
            if(hasTurf(w,z,HaloSteps,cu+4,pv)) place(w,z,cu+4,pv,F+1,k==3?ReachGilt:ReachLedge,BlockBuilding);
            if(k<3 && hasTurf(w,z,HaloSteps,cu+5,pv)) place(w,z,cu+5,pv,F+1,ReachPearl,BlockBuilding);
        }
        if(hasTurf(w,z,HaloSteps,cu+1,fv+1)) place(w,z,cu+1,fv+1,F+1,ReachGilt,BlockBuilding);
    }
    plumeStand(w,z,HaloSteps,cu-6,cv+5,true);
    skyFlowers(w,z,HaloSteps,7);
}

// ------------------------------------------------------------------------- the Choir Court
void choirCourt(World &w,Zone &z,unsigned key) {
    const auto &s=reaches[ChoirCourt];
    const int F=reachFloor(z,ChoirCourt),cu=s.u,cv=s.v;
    // Flagstones, a few lost to the turf; the outer course in the shadow stone.
    for(int du=-11;du<=11;++du) for(int dv=-11;dv<=11;++dv) {
        const int d=du*du+dv*dv;
        if(d>121 || !hasTurf(w,z,ChoirCourt,cu+du,cv+dv)) continue;
        const unsigned k=reachHash(w,worldX(z,cu+du),worldY(z,cv+dv));
        if(d>64 && k%9==0) continue;
        const Color c=d>=100?ReachShade:(du%4==0 && dv%4==0)?ReachGilt:((du+dv)&1)?ReachPearl:ReachLedge;
        place(w,z,cu+du,cv+dv,F,c,BlockBuilding);
    }
    // Ten places for pillars round the court; the western one was never built, so the court opens
    // toward the bones the figures are looking at. Joined pillars carry a lintel.
    int heights[10];
    for(int k=0;k<10;++k) {
        heights[k]=0;
        if(k==5) continue;
        const unsigned h=caverns::hash(key^0x43484f52u,k,7);
        heights[k]=h%3==0?2+int((h>>4)%4):8;
        const float a=float(k)*.6283185f;
        const int pu=cu+int(std::lround(9.f*std::cos(a))),pv=cv+int(std::lround(9.f*std::sin(a)));
        for(int z1=1;z1<=heights[k];++z1)
            place(w,z,pu,pv,F+z1,z1==1?ReachShade:z1==8?ReachGilt:ReachPearl,BlockBuilding);
        if(heights[k]<8) {
            // The fallen drums lie outward.
            const int ou=cu+int(std::lround(11.f*std::cos(a))),ov=cv+int(std::lround(11.f*std::sin(a)));
            if(hasTurf(w,z,ChoirCourt,ou,ov)) place(w,z,ou,ov,F+1,ReachPearl,BlockBuilding);
        }
    }
    for(int k=0;k<10;++k) {
        const int n=(k+1)%10;
        if(heights[k]!=8 || heights[n]!=8) continue;
        for(int step=0;step<=12;++step) {
            const float a=(float(k)+float(step)/12.f)*.6283185f;
            place(w,z,cu+int(std::lround(9.f*std::cos(a))),cv+int(std::lround(9.f*std::sin(a))),F+9,
                  step==6?ReachGilt:ReachPearl,BlockBuilding);
        }
    }
    // Three winged figures in a shallow arc on the east side, all looking west through the open side.
    wingedFigure(w,z,cu+1,cv-7,F,0);
    wingedFigure(w,z,cu+4,cv,F,2);
    wingedFigure(w,z,cu+1,cv+7,F,1);
    // The inscription before the leader.
    reachStone(z,cu+1,cv,F+1,ChoirWords);
    // A crag of sky rock at the northern edge, seamed with sun opal.
    static const int crag[][3]={{-1,12,2},{0,12,3},{1,12,2},{0,13,2},{-1,13,1},{1,13,1},{0,11,1}};
    for(const auto &c:crag) {
        if(!hasTurf(w,z,ChoirCourt,cu+c[0],cv+c[1])) continue;
        for(int h=1;h<=c[2];++h) place(w,z,cu+c[0],cv+c[1],F+h,h==c[2]?Color(150,164,160):Color(128,141,146),BlockRock);
    }
    static const int seams[][4]={{0,12,3,2},{-1,12,1,0},{1,12,2,1},{0,13,2,0},{1,13,1,1},{0,11,1,0}};
    for(const auto &o:seams) {
        const int u=cu+o[0],v=cv+o[1];
        if(!hasTurf(w,z,ChoirCourt,u,v) || !w.getBlock(worldX(z,u),worldY(z,v),F+o[2],&z).isSolid()) continue;
        w.setBlock(worldX(z,u),worldY(z,v),F+o[2],ore_blocks::block(ore_blocks::SunOpal,o[3]),&z);
    }
    plumeStand(w,z,ChoirCourt,cu-6,cv-12,false);
}

// ------------------------------------------------------------------------- the Halo Crown
void haloCrown(World &w,Zone &z,unsigned key) {
    const auto &s=reaches[HaloCrown];
    const int F=reachFloor(z,HaloCrown),cu=s.u,cv=s.v;
    // The grotto first: a stone shell in the keel under the dais, hollowed, with a mouth to the west.
    for(int du=-4;du<=4;++du) for(int dv=-4;dv<=4;++dv) {
        if(du*du+dv*dv>26) continue;
        for(int h=F-10;h<=F-4;++h) place(w,z,cu+du,cv+dv,h,h==F-10?Color(112,134,156):Color(139,155,165),BlockRock);
    }
    for(int du=-3;du<=3;++du) for(int dv=-3;dv<=3;++dv) {
        if(du*du+dv*dv>12) continue;
        for(int h=F-8;h<=F-5;++h) place(w,z,cu+du,cv+dv,h,{0,0,0},BlockAir);
    }
    for(int du=-10;du<=-4;++du) for(int dv=-1;dv<=0;++dv)
        for(int h=F-8;h<=F-6;++h) place(w,z,cu+du,cv+dv,h,{0,0,0},BlockAir);
    // Sun opal seams in the grotto's east and north walls.
    static const int seams[][4]={{4,-1,-7,0},{4,0,-6,2},{4,1,-7,1},{4,0,-8,0},{3,2,-6,1},{2,3,-7,0},
                                 {1,4,-6,2},{0,4,-8,1},{-1,4,-7,0},{3,-2,-5,1}};
    for(const auto &o:seams) {
        const int x=worldX(z,cu+o[0]),y=worldY(z,cv+o[1]);
        if(w.getBlock(x,y,F+o[2],&z).isSolid())
            w.setBlock(x,y,F+o[2],ore_blocks::block(ore_blocks::SunOpal,o[3]),&z);
    }
    // A small pale lamp burns on the grotto floor.
    {
        Zone::Plant lamp; lamp.type=PlantLantern02; lamp.flags=1<<PlantFlagEmissive;
        lamp.rotation=0; lamp.scale=.10f; lamp.daylight=255.f;
        lamp.position={Fixed(worldX(z,cu-2))+.5f,Fixed(worldY(z,cv+2))+.5f,Fixed(F-8)};
        lamp.color={.96f,.86f,.60f};
        z.m_plants.push_back(lamp);
    }
    // The dais, gold-rimmed, with the star-well open in its middle down into the grotto.
    for(int du=-5;du<=5;++du) for(int dv=-5;dv<=5;++dv) {
        const int d=du*du+dv*dv;
        if(d>26) continue;
        const bool well=du>=0 && du<=1 && dv>=0 && dv<=1;
        const bool lip=!well && du>=-1 && du<=2 && dv>=-1 && dv<=2;
        if(well) {
            for(int h=F-4;h<=F+1;++h) place(w,z,cu+du,cv+dv,h,{0,0,0},BlockAir);
            continue;
        }
        place(w,z,cu+du,cv+dv,F+1,lip || d>=20?ReachGilt:ReachPearl,BlockBuilding);
    }
    place(w,z,cu-4,cv,F+1,ReachMarker,BlockBuilding);
    // Four slender pillars; the halo floats over them and touches none.
    for(int k=0;k<4;++k) {
        const float a=(45.f+90.f*float(k))*.0174533f;
        const int pu=cu+int(std::lround(8.5f*std::cos(a))),pv=cv+int(std::lround(8.5f*std::sin(a)));
        if(!hasTurf(w,z,HaloCrown,pu,pv)) continue;
        for(int h=1;h<=7;++h) place(w,z,pu,pv,F+h,h==1?ReachShade:h==7?ReachGilt:ReachPearl,BlockBuilding);
    }
    flatRing(w,z,cu,cv,F+9,6.2f,7.6f,200,236,false);
    // A few stones hang near it, waiting for the sums to be finished.
    static const int drift[][3]={{-9,4,11},{8,-7,12},{3,10,13}};
    for(const auto &d:drift) place(w,z,cu+d[0],cv+d[1],F+d[2],(key>>(d[2]&7))&1?ReachGilt:ReachPearl,BlockBuilding);
    // The grotto's chest, behind the lamp.
    const int level=landLevel(w,worldX(z,cu),worldY(z,cv));
    const Item goods[]={skyTrinket(ItemCategoryRing,ItemMaterialGold,ItemRarityPurple,level),skyGood(88),skyGood(88)};
    reachChest(w,z,cu+2,cv-2,F-8,goods,3,0);
    plumeStand(w,z,HaloCrown,cu+2,cv+8,false);
    plumeStand(w,z,HaloCrown,cu-7,cv-5,true);
    skyFlowers(w,z,HaloCrown,9);
}

// ------------------------------------------------------------------------- the Whale's Rest
int spineV(int cv,int du) { return cv+int(std::lround(1.5f*std::sin(float(du)*.21f))); }
void bone(World &w,Zone &z,int u,int v,int h,int floor,unsigned salt) {
    if(!hasTurf(w,z,WhaleRest,u,v)) return;
    const unsigned k=caverns::hash(salt,u*7+h,v);
    const Color c=h<=floor+2 && k%3==0?ReachMoss:(k>>4)%4==0?ReachBoneShade:ReachBone;
    place(w,z,u,v,h,c,BlockBuilding);
}
void whaleRest(World &w,Zone &z,unsigned key) {
    const auto &s=reaches[WhaleRest];
    const int F=reachFloor(z,WhaleRest),cu=s.u,cv=s.v;
    const unsigned salt=key^0x57484c45u;
    // The spine along the ground, a knuckle on every second bone, tail to the west.
    for(int du=-14;du<=5;++du) {
        bone(w,z,cu+du,spineV(cv,du),F+1,F,salt);
        if(!(du&1)) bone(w,z,cu+du,spineV(cv,du),F+2,F,salt);
    }
    // Five pairs of ribs stand as arches over the spine, some broken, one fallen.
    static const int ribU[]={-9,-6,-3,0,3},ribW[]={4,5,6,6,5},ribH[]={5,7,8,8,7};
    for(int r=0;r<5;++r) {
        const int u=cu+ribU[r],vs=spineV(cv,ribU[r]);
        for(int side:{-1,1}) {
            const unsigned k=caverns::hash(salt,r,side);
            const int steps=2*(ribW[r]+ribH[r]);
            int stop=steps;
            if(k%6==0) stop=steps*3/5;
            if(k%6==1) {
                stop=steps/4;
                for(int n=1;n<=3;++n) bone(w,z,u+1+n/2,vs+side*(ribW[r]+1+n),F+1,F,salt);
            }
            for(int a=0;a<=stop;++a) {
                const float t=float(a)/float(steps)*1.5707963f;
                bone(w,z,u,vs+side*int(std::lround(float(ribW[r])*std::cos(t))),F+1+int(std::lround(float(ribH[r])*std::sin(t))),F,salt);
            }
        }
    }
    // Flippers splayed on the turf beside the chest of it.
    for(int side:{-1,1}) {
        const int vs=spineV(cv,1);
        for(int n=0;n<5;++n) bone(w,z,cu+1-n,vs+side*(7+n),F+1,F,salt);
        bone(w,z,cu-4,vs+side*11,F+1,F,salt); bone(w,z,cu-4,vs+side*12,F+1,F,salt); bone(w,z,cu-3,vs+side*12,F+1,F,salt);
    }
    // The tail's flukes.
    for(int side:{-1,1}) {
        const int vs=spineV(cv,-14);
        bone(w,z,cu-15,vs+side,F+1,F,salt); bone(w,z,cu-16,vs+side*2,F+1,F,salt);
        bone(w,z,cu-17,vs+side*3,F+1,F,salt); bone(w,z,cu-17,vs+side*4,F+1,F,salt);
    }
    // The skull: a long hollow vault of bone, its jaw open to the east, eye sockets on both sides and the
    // blowhole open in its crown. Something was left inside.
    const int sv=spineV(cv,8);
    for(int du=6;du<=11;++du) for(int dv=-3;dv<=3;++dv) for(int h=1;h<=5;++h) {
        const bool shell=du==6 || du==11 || dv==-3 || dv==3 || h==5;
        if(!shell) continue;
        if(h==5 && (dv==-3 || dv==3 || du==6)) continue;                  // the rounded crown
        if(du==11 && dv>=-1 && dv<=1 && h<=3) continue;                    // the mouth
        if((dv==-3 || dv==3) && du==9 && (h==3 || h==4)) continue;         // the eye sockets
        if(du==8 && dv==0 && h==5) continue;                               // the blowhole
        bone(w,z,cu+du,sv+dv,F+h,F,salt);
    }
    for(int side:{-1,1}) {
        for(int du=12;du<=14;++du) bone(w,z,cu+du,sv+side*2,F+1,F,salt);
        bone(w,z,cu+13,sv+side*2,F+2,F,salt);
    }
    const int level=landLevel(w,worldX(z,cu),worldY(z,cv));
    const Item goods[]={skyTrinket(ItemCategoryNeck,ItemMaterialSilver,ItemRarityPurple,level),skyGood(87),skyGood(87)};
    reachChest(w,z,cu+7,sv,F+1,goods,3,1);
    // A small cairn of the astronomers' white stone beside the skull, words cut at its foot.
    const int tu=cu+8,tv=sv-6;
    if(hasTurf(w,z,WhaleRest,tu,tv) && hasTurf(w,z,WhaleRest,tu,tv-1)) {
        place(w,z,tu,tv,F+1,ReachPearl,BlockBuilding); place(w,z,tu,tv,F+2,ReachLedge,BlockBuilding);
        place(w,z,tu,tv,F+3,ReachGilt,BlockBuilding);
        reachStone(z,tu,tv-1,F+1,BoneWords);
    }
    plumeStand(w,z,WhaleRest,cu-5,cv+11,false);
    plumeStand(w,z,WhaleRest,cu+4,cv-12,false);
    skyFlowers(w,z,WhaleRest,6);
}
// The draft rings: broken, lying flat in the middle of each column, gold-studded at the four winds.
void draftRings(World &w,Zone &z) {
    for(int n=0;n<3;++n) {
        const auto &d=drafts[n];
        flatRing(w,z,d.u,d.v,z.m_skyFloor+d.ring,4.3f,5.6f,(n*97+30)%360,(n*97+30)%360+58,true);
    }
}
// Where a traveler stands among the reaches.
int reachAt(const Zone &z,int u,int v,int h) {
    for(int i=0;i<ReachCount;++i) {
        const auto &s=reaches[i];
        const int du=u-s.u,dv=v-s.v,dz=h-reachFloor(z,i);
        if(du*du+dv*dv<=(s.r+4)*(s.r+4) && dz>=-12 && dz<=26) return i;
    }
    return -1;
}
} // namespace

void buildReaches(World &w,Zone &z) {
    if(!z.m_skyFloor || !stairWorld(w) || !reachRoom(w,z)) return;
    const unsigned key=caverns::hash(unsigned(w.m_generationSeed)^0x55505052u,z.m_position[0],z.m_position[1]);
    for(int i=0;i<ReachCount;++i) reachIsle(w,z,i,key);
    draftRings(w,z);
    haloSteps(w,z,key);
    choirCourt(w,z,key);
    haloCrown(w,z,key);
    whaleRest(w,z,key);
}
bool reachesStand(World &w,const Zone &z) {
    if(!z.m_skyFloor || !w.m_livingGeography) return false;
    const auto &s=reaches[HaloCrown];
    const Block &b=w.getBlock(z.m_position[0]*256+s.u-4,z.m_position[1]*256+s.v,z.m_skyFloor+s.h+1,nullptr);
    return b.blockType()==BlockBuilding && b.color[0]==ReachMarker[0] && b.color[1]==ReachMarker[1] && b.color[2]==ReachMarker[2];
}
bool reachPlace(World &w,const plasma::Vector<3,Fixed> &at,std::wstring &title,std::wstring &detail) {
    const int x=int(at[0]),y=int(at[1]),h=int(at[2]);
    if(x<0 || y<0) return false;
    Zone *z=w.zone(x/256,y/256);
    if(!z || !reachesStand(w,*z)) return false;
    const int u=x%256,v=y%256,i=reachAt(*z,u,v,h);
    if(i<0) return false;
    static const wchar_t *const names[]={L"The Halo Steps",L"The Choir Court",L"The Halo Crown",L"The Whale's Rest"};
    static const wchar_t *const details[]={L"High above the hanging stones",L"Ruin of the meridian astronomers",
                                           L"Ruin of the meridian astronomers",L"Where a sky whale came down"};
    const auto &c=reaches[HaloCrown];
    if(i==HaloCrown && h<reachFloor(*z,HaloCrown)-2 && (u-c.u)*(u-c.u)+(v-c.v)*(v-c.v)<=110) {
        title=L"The Star-Well"; detail=L"Beneath the Halo Crown"; return true;
    }
    title=names[i]; detail=details[i];
    return true;
}
const wchar_t *reachLabel(int tag) {
    return (tag&0xffff)==BoneWords?L"Read the words beside the bones":L"Read the astronomers' inscription";
}
// The same words stand in the Chronicle (monument_studies.lua, meridian myths 6 and 7).
const wchar_t *reachWords(int tag,int &myth) {
    myth=-1;
    if(!reachMarked(tag)) return nullptr;
    if((tag&0xffff)==ChoirWords) {
        myth=6;
        return L"The last astronomers climbed the floating stones to finish their sums under the open sky, and "
               L"the sky lent them wings for the final stair. Their figures still look toward the one that came down before them.";
    }
    myth=7;
    return L"The great whales are the sky's own slow sums. When one is finished it comes down on the highest stone "
           L"it can find. The astronomers kept its bones as a calendar: one rib for every age it swam.";
}
