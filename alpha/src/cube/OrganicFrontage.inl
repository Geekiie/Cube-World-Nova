// Revision 7 (organic towns) house builder. Included by WollayWard.cpp inside its namespace,
// after dressShop/lightWindows and before buildFrontages, which hands revision-7 towns here.
//
// Each lot (OrganicTown.h) faces its own street. The house stands level on a pad cut into or
// raised from the real hillside, with a dressed retaining wall where the ground rises behind it
// and a coursed plinth where it is built up; a door path steps to the street one block per
// column. Counters get their trade's building (TradeFronts.h) and its outdoor fittings; small
// places keep a worked field behind the cottages.
namespace organic_build {
using Lot=organic::Lot;

// Buildings are authoritative. As each revision-7 zone finishes its houses, the voxels of every
// house it owns (its pad and storeys, layColumn's 22 levels) are recorded; once every later
// pass of World::generateZone has run (caves, roads, brooks, banks, fittings), anything that
// cut into or filled over them is put back (reassertTownBuildings). Per thread, per zone.
struct Kept { int x,y,z; Block block; };
struct KeptZone { const Zone *zone=nullptr; std::vector<Kept> cells; };
inline KeptZone &kept() { thread_local KeptZone store; return store; }
static void keep(World &world,Zone &zone,int x,int y,int floor) {
    if(x/256!=zone.m_position[0] || y/256!=zone.m_position[1]) return;
    auto &store=kept();
    if(store.zone!=&zone){store.zone=&zone;store.cells.clear();}
    for(int dz=0;dz<=21;++dz) store.cells.push_back({x,y,floor+dz,world.getBlock(x,y,floor+dz,&zone)});
}

struct Site {
    World &world; Zone &zone; const TownPlan &town; const WardHouse &house; int floor; WardPoint low;
    // A point in the house's own frame: plan point, world column and zone ownership.
    WardPoint plan(int a,int b) const { return houseSpot(house,{house.u+a,house.v+house.front*b}); }
    bool owns(WardPoint p) const { return p.u>=low.u && p.u<=low.u+255 && p.v>=low.v && p.v<=low.v+255; }
    int x(WardPoint p) const { return wardX(town,p); }
    int y(WardPoint p) const { return wardY(town,p); }
    // The open ground top of a column, or a sentinel when it is road, building or water.
    int ground(WardPoint p) const {
        const int wx=x(p),wy=y(p);
        const auto c=streetAt(town,wx,wy);
        if(c.road || c.plaza || c.channel || c.crossing || c.wall || zone.roadParcel(wx,wy)) return -100000;
        auto *f=world.getField(wx,wy,&zone);
        if(!f || f->m_size<=0) return -100000;
        int z=f->m_baseZ+f->m_size-1;
        while(z>f->m_baseZ && world.getBlock(wx,wy,z,&zone).blockType()==BlockAir) --z;
        const int t=world.getBlock(wx,wy,z,&zone).blockType();
        if(t==BlockBuilding || t==BlockWater || t==BlockRoad || t==BlockTree || t==BlockLeaves) return -100000;
        return z;
    }
    void block(WardPoint p,int z,Material m,unsigned lot,int type=BlockBuilding) const {
        world.setBlock(x(p),y(p),z,Block(pigment(m,town,p,z-floor,lot),static_cast<unsigned char>(type)),&zone);
    }
    // toward +1: the object's working face looks toward the house front (the street), -1
    // toward its back wall. Alpha furniture faces -y at rotation 0 (+x 1, +y 2, -x 3); the
    // house front points along world x when houseTurned, else along y, signed by house.front.
    // (2.2.6: this was houseTurned?1:0 for every house, so on half the lots the furnace,
    // counter and benches stood with their backs to the room.)
    void movedSlot(bool hadSlot,int a,int b) const {
        zone.m_shopSlots.moved(int(zone.m_objects.size()),hadSlot,owns(plan(a,b)));
    }
    void movedSlot(int oldA,int oldB,int a,int b) const { movedSlot(owns(plan(oldA,oldB)),a,b); }
    int facing(int toward) const {
        const bool positive=house.front*toward>0;
        return houseTurned(town,house) ? (positive?1:3) : (positive?2:0);
    }
    void object(int type,int a,int b,int z,float w,float d,float h,int toward=1,float inset=0.f) const {
        const auto p=plan(a,b);
        if(!owns(p)) return;
        Zone::Object o;
        o.type=type;o.rotation=facing(toward);
        o.position={Fixed(x(p))+.5f,Fixed(y(p))+.5f,Fixed(z)};
        // 2.2.16: inset moves the piece that far along the way it faces (off the wall behind it).
        if(inset!=0.f) {
            const auto q=plan(a,b+(toward>0?1:-1));
            o.position[0]+=Fixed(float(x(q)-x(p))*inset);o.position[1]+=Fixed(float(y(q)-y(p))*inset);
        }
        o.size={w,d,h};
        zone.m_objects.push_back(o);
    }
    // 2.2.16: a piece whose working face looks along the frame's x (fx +1 toward +x, -1 toward -x),
    // its long side along the frame's y: Alpha's rotation from the world direction of that face.
    void sideways(int type,int a,int b,int z,float w,float d,float h,int fx,float inset=0.f) const {
        const auto p=plan(a,b),q=plan(a+fx,b);
        if(!owns(p)) return;
        const int dx=x(q)-x(p),dy=y(q)-y(p);
        Zone::Object o;
        o.type=type;o.rotation=dy<0 ? 0 : dx>0 ? 1 : dy>0 ? 2 : 3;
        o.position={Fixed(x(p))+.5f+float(dx)*inset,Fixed(y(p))+.5f+float(dy)*inset,Fixed(z)};
        o.size={w,d,h};
        zone.m_objects.push_back(o);
    }
    // 2.2.16: whether a piece of furniture facing the front (or the back) at cell (a,b) on height z
    // draws in open air: every block its drawn model covers (FurnitureModels.h) that this zone holds.
    bool clear(int type,float size0,int a,int b,int z) const {
        const float hw=furniture::halfWidth(type,size0),hd=furniture::halfDepth(type,size0);
        const auto *m=furniture::model(type);
        const int tall=m ? int(std::ceil(size0*float(m->h)/float(m->w)-.05f)) : 1;
        for(int x=int(std::floor(a+.5f-hw+.05f));x<=int(std::floor(a+.5f+hw-.05f));++x)
            for(int y=int(std::floor(b+.5f-hd+.05f));y<=int(std::floor(b+.5f+hd-.05f));++y) {
                const auto p=plan(x,y);
                if(!owns(p)) continue;
                for(int k=0;k<(std::max)(1,tall);++k) if(world.getBlock(this->x(p),this->y(p),z+k,&zone).blockType()!=BlockAir) return false;
            }
        return true;
    }
    // 2.2.8: one of the goods for sale, drawn as its item model (ShopWares.h), render only.
    // Patch 700: sale marks a display-stand ware the traveler can buy where it stands (ShopWares.h).
    // Patch 736: whole marks one of the keeper's own pieces (its rarity, level and look travel with the
    // display, ShopWares.h pack); turns is the display's rotation (facing for loose goods, showing for
    // a piece with a front).
    void ware(const Item &piece,bool whole,int a,int b,float z,float length,int turns,bool sale=false) const {
        const auto p=plan(a,b);
        if(!owns(p)) return;
        Zone::ObjectState d;
        d.type=StaticObjectTable;d.unused38=wares::encode(piece.category,piece.id,piece.material)|(sale?wares::ForSale:0);
        if(whole) d.occupantId=wares::pack(piece);
        d.position={Fixed(x(p))+.5f,Fixed(y(p))+.5f,Fixed(z)};
        d.rotation=turns;d.size={length,length,length};
        zone.m_guildDisplays.push_back(d);
    }
    // A plain ware by its kind. toward +1 shows it to the house front (the street), -1 to the back wall.
    void ware(int category,int id,int material,int a,int b,float z,float length,int toward=1,bool sale=false) const {
        Item piece;
        piece.category=static_cast<unsigned char>(category);piece.id=static_cast<unsigned char>(id);
        piece.material=static_cast<unsigned char>(material);
        ware(piece,false,a,b,z,length,wares::fronted(category) ? showing(category,a,b,0,toward) : facing(toward),sale);
    }
    // Patch 736 (the player, in the armourer's: "the armor on display isn't facing the right way"): the
    // quarter turns that show a ware's front along the frame direction (fa, fb) from cell (a, b). A
    // worn piece's front is its model's +y (drawn at rotation 0 it looks along world +y, at 1 along
    // -x, at 2 along -y, at 3 along +x); a weapon's broad side lies across its model's x. Before, a
    // stand's piece took a furniture rotation toward the door or the back wall, so a customer
    // facing the side wall saw every chest piece edge on.
    int showing(int category,int a,int b,int fa,int fb) const {
        const auto p=plan(a,b),q=plan(a+fa,b+fb);
        const int dx=x(q)-x(p),dy=y(q)-y(p);
        if(category==ItemCategoryWeapon) return dx ? 0 : 1;
        return dy>0 ? 0 : dx<0 ? 1 : dy<0 ? 2 : 3;
    }
    void plant(int type,int a,int b,int z,float scale,unsigned flags,float turn=0.f) const {
        const auto p=plan(a,b);
        if(!owns(p)) return;
        Zone::Plant q;
        q.type=type;q.position={Fixed(x(p))+.5f,Fixed(y(p))+.5f,Fixed(z)};
        q.scale=scale;q.rotation=turn;q.daylight=255.f;q.flags=flags;
        zone.m_plants.push_back(q);
    }
};

// Coursed stone for plinths and retaining walls.
inline Material course(int z) { return (z&1) ? Material::Ashlar : Material::Stone; }

// Retaining walls where the hillside stands above the pad: on the sides and back, and across
// the front either side of the door path. The town ground is flush with the pad where it is
// level (OrganicStreets.inl), so a wall rises only where the slope actually needs one.
static void retain(const Site &s,unsigned lot) {
    const int w=s.house.halfU,d=s.house.halfV;
    const bool dwelling=s.house.shop<0 && s.house.board<0 && s.house.kind==WardBuilding::Cottage;
    const int margin=dwelling?4:2;
    for(int a=-w-margin;a<=w+margin;++a) for(int b=-d-margin;b<=d+margin;++b) {
        const int ring=(std::max)(magnitude(a)-w,magnitude(b)-d);
        if(ring<2 || (b>=d+2 && (magnitude(a)<=2 || s.house.shop>=0)))continue;
        const auto p=s.plan(a,b);
        if(!s.owns(p))continue;
        const int top=s.ground(p);
        if(top<=-100000)continue;
        if(dwelling) {
            // Keep a visible sill and a walkable shoulder before rising into the bank.
            // The field's material is left on top of its new terrace.
            const int grade=(std::min)(top,s.floor+ring-3);
            const auto cover=s.world.getBlock(s.x(p),s.y(p),top,&s.zone);
            for(int z=top;z>grade;--z)s.world.setBlock(s.x(p),s.y(p),z,Block(Color(0,0,0),BlockAir),&s.zone);
            if(grade<top)s.world.setBlock(s.x(p),s.y(p),grade,cover,&s.zone);
        } else if(top>s.floor && top<=s.floor+12) {
            for(int z=s.floor+1;z<=top;++z)s.block(p,z,course(z),lot);
        }
    }
}

// The door path: five wide, from the door step to the street, one block per column.
static void doorPath(const Site &s,const Lot &lot,int common,unsigned key) {
    const int perpU=lot.dirV?1:0,perpV=lot.dirU?1:0;
    for(int k=0;k<=lot.path;++k) for(int lat=-2;lat<=2;++lat) {
        const WardPoint p{lot.door.u+lot.dirU*k+perpU*lat,lot.door.v+lot.dirV*k+perpV*lat};
        if(!s.owns(p)) continue;
        const int wx=s.x(p),wy=s.y(p);
        const auto c=streetAt(s.town,wx,wy);
        if(c.channel || c.crossing || ((k>1 || magnitude(lat)>1) &&
            (c.road || c.plaza || wardReserved(s.town,p) || townPublicPlot(p.u,p.v)))) continue;
        {
            // 2.2.16: the door step now lies under the house's own eaves (OrganicTown.h buildLots):
            // it is flagged on the house floor, and nothing above it (the eave, a door hood) is cut.
            const auto f=houseSpot(s.house,p);
            if(magnitude(f.u-s.house.u)<=s.house.halfU+1 && magnitude((f.v-s.house.v)*s.house.front)<=s.house.halfV+1) {
                if(magnitude(lat)<=1) {
                    for(int dz=1;dz<=3;++dz) {
                        const int t=s.world.getBlock(wx,wy,s.floor+dz,&s.zone).blockType();
                        if(t==BlockGround || t==BlockRock || t==BlockGrass || t==BlockRoad || t==BlockSnow || t==BlockSand)
                            s.world.setBlock(wx,wy,s.floor+dz,Block(Color(0,0,0),BlockAir),&s.zone);
                    }
                    s.world.setBlock(wx,wy,s.floor,Block(pigment(Material::Flagstone,s.town,p,0,key),BlockRoad),&s.zone);
                }
                continue;
            }
        }
        int grade=common+terraceAt(s.town,p.u,p.v);
        grade=std::clamp(grade,s.floor-std::max(0,k-1),s.floor+std::max(0,k-1));
        auto *f=s.world.getField(wx,wy,&s.zone);
        if(!f || f->m_size<=0) continue;
        const int existing=f->m_baseZ+f->m_size-1;
        if(existing>grade+10 || existing<grade-10) continue;
        const int type=s.world.getBlock(wx,wy,existing,&s.zone).blockType();
        if(type==BlockBuilding || type==BlockWater) continue;
        for(int z=existing+1;z<grade;++z) s.world.setBlock(wx,wy,z,Block(pigment(course(z),s.town,p,0,key),BlockRock),&s.zone);
        for(int z=existing;z>grade;--z) s.world.setBlock(wx,wy,z,Block(Color(0,0,0),BlockAir),&s.zone);
        const auto material=magnitude(lat)<2?Material::Flagstone:Material::Road;
        s.world.setBlock(wx,wy,grade,Block(pigment(material,s.town,p,0,key),BlockRoad),&s.zone);
    }
}

// 2.2.17: a designated field in the farmland quarter (FarmPlots.h): tilled rows of one crop for the
// whole lane side, a rail fence with a gate toward the house, a watering ditch inside the back fence,
// a scarecrow in the larger fields and one or two produce ripe on the ground to pick.
static int harvestCells(const farm::Plot &plot,unsigned seed,int farRow,WardPoint (&picks)[2]) {
    const int ripe=farm::look(plot.crop).produce>=0?1+((seed>>21)%3u==0):0;

    for(int k=0;k<ripe;++k) {
        const unsigned h=landHash(seed^0x72697065u,k,plot.crop);
        int a=-plot.half+2+int(h%unsigned((std::max)(1,2*plot.half-3)));
        if(((a+plot.half)&1)==0) ++a;                           // a ridge, not a furrow
        picks[k]={a,farRow+2+int((h>>9)%unsigned((std::max)(1,plot.depth-3)))};
    }
    return ripe;
}

static void rememberOldHarvest(const Site &s,const Lot &lot) {
    if(s.house.kind!=WardBuilding::Cottage || s.house.shop>=0 || organic::lotDistrict(s.town,lot)!=organic::Farmland)return;
    farm::Plot old;old.half=s.house.halfU+2;old.depth=12+int((lot.seed>>3)%6);
    const unsigned key=landHash(s.town.key^0x6661726du,lot.way,lot.dirU*3+lot.dirV);
    old.crop=farm::cropFor(s.town.workshopLand,key>>3);
    WardPoint picks[2];
    const int count=harvestCells(old,lot.seed,-s.house.halfV-4-old.depth,picks);
    for(int i=0;i<count;++i) {
        const auto at=s.plan(picks[i].u,picks[i].v);
        if(s.owns(at))s.zone.m_oldFarmProduce.push_back({s.x(at),s.y(at),farm::look(old.crop).produce});
    }
}

static void farmField(const Site &s,const farm::Plot &plot,unsigned seed,unsigned lot) {
    const int half=plot.half,nearRow=plot.depth/2,farRow=nearRow-plot.depth;
    const auto look=farm::look(plot.crop);
    const unsigned sway=look.sway?(1u<<PlantFlagSway):0u;
    const int midRow=(nearRow+farRow)/2;
    const bool scarecrow=plot.depth>=14;
    // The produce: one, and a second in one field in three, on ridge columns picked by the lot.
    WardPoint picks[2];const int ripe=harvestCells(plot,seed,farRow,picks);
    for(int b=nearRow;b>=farRow;--b) for(int a=-half;a<=half;++a) {
        const auto p=s.plan(a,b);
        if(!s.owns(p)) continue;
        const int top=s.ground(p);
        if(top<=-100000) continue;
        const int ground=s.world.getBlock(s.x(p),s.y(p),top,&s.zone).blockType();
        if(ground!=BlockGrass && ground!=BlockGround && ground!=BlockSnow && ground!=BlockSand) continue;
        const bool edge=magnitude(a)==half || b==nearRow || b==farRow;
        if(edge) {
            // The gate toward the house stays open; posts at the corners and every third block,
            // a rail between them.
            if(b==nearRow && magnitude(a)<=1) continue;
            const bool corner=magnitude(a)==half && (b==nearRow || b==farRow);
            const bool post=corner || (b==nearRow || b==farRow ? (a+half)%3==0 : (nearRow-b)%3==0);
            s.block(p,top+1,post?Material::DarkWood:Material::Wood,lot);
            if(post) s.block(p,top+2,Material::DarkWood,lot);
            continue;
        }
        // The watering ditch along the back, where the ground lies level with the field.
        if(b==farRow+1 && magnitude(top-s.floor)<=1) {
            s.world.setBlock(s.x(p),s.y(p),top,Block(Color(52,92,148),BlockWater),&s.zone);
            continue;
        }
        const bool furrow=((a+half)&1)==0;
        s.world.setBlock(s.x(p),s.y(p),top,Block(furrow?Color(92,68,44):Color(116,90,58),BlockGround),&s.zone);
        if(furrow) continue;
        if(scarecrow && a==((half&1)?0:1) && magnitude(b-midRow)<=1) {
            if(b==midRow && s.owns(p)) {
                Zone::ObjectState o;
                o.type=StaticObjectTable;o.unused38=signs::Scarecrow;
                o.position={Fixed(s.x(p))+.5f,Fixed(s.y(p))+.5f,Fixed(top+1)};
                o.rotation=s.facing(1);o.size={2.8f,0.f,0.f};
                s.zone.m_guildDisplays.push_back(o);
            }
            continue;
        }
        bool ripeHere=false;
        for(int k=0;k<ripe;++k) ripeHere|=picks[k].u==a && picks[k].v==b;
        if(ripeHere) {
            Zone::ZoneItem item;
            item.item.category=ItemCategoryMaterial;
            item.item.id=static_cast<unsigned char>(look.produce);
            item.item.level=1;
            item.position={Fixed(s.x(p))+.5f,Fixed(s.y(p))+.5f,Fixed(top+1)};
            item.rotation=float(landHash(seed,a,b)%360u);
            item.scale=.1f;
            item.flags=(1<<ZoneItemFlagGeneratedMaterial)|(1<<ZoneItemFlagVillageCrop);
            s.zone.m_items.push_back(item);
            continue;
        }
        if(look.dense || (b&1))
            s.plant(look.plant,a,b,top+1,look.scale,(1u<<PlantFlagNeedsSupport)|sway,float(landHash(seed,a,b)%4u)*90.f);
    }
}

// A ploughed strip behind a hamlet or village cottage, its rows in crop.
static void field(const Site &s,unsigned seed,unsigned lot) {
    const int w=s.house.halfU,d=s.house.halfV;
    const int depth=8+int((seed>>3)%6),half=w+1;
    static const int crops[]={PlantPumpkinLeaves,PlantWheat,PlantBeanTendril,PlantCorn,PlantPineappleLeaves};
    const int crop=crops[(seed>>11)%5u];
    const float scale=crop==PlantPumpkinLeaves?.1f:crop==PlantPineappleLeaves?.15f:.2f;
    const unsigned sway=(crop==PlantWheat || crop==PlantCorn)?(1u<<PlantFlagSway):0u;
    for(int b=-d-4;b>=-d-4-depth;--b) for(int a=-half;a<=half;++a) {
        const auto p=s.plan(a,b);
        if(!s.owns(p)) continue;
        const int top=s.ground(p);
        if(top<s.floor-4 || top>s.floor+4) continue;
        const auto *f=s.world.getField(s.x(p),s.y(p),&s.zone);
        if(!f || s.world.getBlock(s.x(p),s.y(p),top,&s.zone).blockType()!=BlockGrass) continue;
        const bool edge=magnitude(a)==half || b==-d-4 || b==-d-4-depth;
        if(edge) {
            if((a+b)%3==0) s.block(p,top+1,Material::DarkWood,lot);
            continue;
        }
        const bool furrow=(a&1)==0;
        s.world.setBlock(s.x(p),s.y(p),top,Block(furrow?Color(96,72,48):Color(118,92,60),BlockGround),&s.zone);
        if(!furrow && (b&1)) s.plant(crop,a,b,top+1,scale,(1u<<PlantFlagNeedsSupport)|sway,float((seed>>(a&7))%360u));
    }
}

static std::vector<Item> keeperStock(const Site &s,unsigned household);
static float wareLength(const Item &piece);

// The counter's outdoor fittings between its front wall and the street.
static void fittings(const Site &s,unsigned lot,unsigned household) {
    using namespace settlement;
    const auto &h=s.house;
    const int w=h.halfU,d=h.halfV,y0=d+2;
    auto open=[&](int a,int b,int &top) {
        const auto p=s.plan(a,b);
        if(!s.owns(p)) return false;
        top=s.ground(p);
        return top>=s.floor-2 && top<=s.floor+2;
    };
    auto put=[&](int a,int b,int z,Material m) {
        int top;if(!open(a,b,top)) return;
        s.block(s.plan(a,b),top+z,m,lot);
    };
    // 2.2.16: only where its drawn model stands in open air (the probe found outdoor pieces drawn
    // into a rising bank, a yard's soil and a retaining wall beside the cell they stood on).
    auto thing=[&](int type,int a,int b,float sw,float sd,float sh) {
        int top;if(!open(a,b,top) || !s.clear(type,sw,a,b,top+1)) return;
        s.object(type,a,b,top+1,sw,sd,sh);
    };
    // Preserve the old on-disk slot when moving a workbench or stall indoors. A road,
    // bank or zone boundary could previously have excluded the fixture from this zone.
    auto fromYard=[&](int type,int oldA,int oldB,float oldWidth,int a,int b) {
        int top;
        s.movedSlot(open(oldA,oldB,top) && s.clear(type,oldWidth,oldA,oldB,top+1),a,b);
    };
    auto flower=[&](int type,int a,int b,float scale) {
        int top;if(!open(a,b,top)) return;
        s.plant(type,a,b,top+1,scale,1u<<PlantFlagNeedsSupport,float(lot%360u));
    };
    switch(h.shop) {
    case Weaponsmith: case Armourer:
        // The smith works under cover in the left bay. Finished work hangs from the frontage.
        // 2.2.16: Alpha's anvil model is twice as long as it is wide (2 x 4 at size 2): it stood
        // with its horn through the forge's front wall; a smaller one a step further out.
        fromYard(StaticObjectAnvil,-(w-3),y0+1,1.4f,-w+2,1);
        s.object(StaticObjectAnvil,-w+2,1,s.floor+1,1.f,1.f,1.f);   // Alpha's own anvil size
        thing(StaticObjectBarrel,-(w-1),y0,1.4f,1.4f,1.7f);
        for(int a=w-3;a<=w;++a) {
            const bool post=a==w-3 || a==w;
            for(int z=1;z<=3;++z) {
                if(post) put(a,y0,z,Material::DarkWood);
                else if(z==3) put(a,y0,z,Material::Wood);
                else put(a,y0,z,h.shop==Armourer ? (z==2?Material::Limestone:Material::IronBand) : (z==1?Material::IronBand:Material::Limestone));
            }
        }
        // 2.2.8: finished work laid along the rack's top rail.
        {
            // Patch 736: two of the keeper's own pieces (keeperStock), taken from the end of the shelf so
            // they differ from the stands inside, and turned to show their front to the street.
            int top;
            const bool arms=h.shop==Weaponsmith;
            const std::vector<Item> stock=keeperStock(s,household);
            const Item *first=nullptr,*second=nullptr;
            for(size_t i=stock.size();i-->0;) {
                const Item &k=stock[i];
                if(arms ? k.category!=ItemCategoryWeapon :
                   (k.category!=ItemCategoryChest && k.category!=ItemCategoryShoulder && k.category!=ItemCategoryHands && k.category!=ItemCategoryFeet)) continue;
                if(!first) first=&k;
                else if(!second && (k.category!=first->category || k.id!=first->id || k.modifier%5u!=first->modifier%5u || k.rarity!=first->rarity)) second=&k;
            }
            auto hang=[&](const Item *own,int a,int category,int id,float length) {
                if(!open(a,y0,top)) return;
                if(own) s.ware(*own,true,a,y0,float(top)+4.02f,wareLength(*own),s.showing(own->category,a,y0,0,1),true);
                else s.ware(category,id,ItemMaterialIron,a,y0,float(top)+4.02f,length,1,true);
            };
            hang(first,w-2,arms?ItemCategoryWeapon:ItemCategoryChest,arms?WeaponSword:0,arms?1.3f:1.f);
            hang(second,w-1,arms?ItemCategoryWeapon:ItemCategoryShoulder,arms?WeaponAxe:0,arms?1.2f:.9f);
        }
        // The hearth's glow, lit day and night.
        {
            const auto p=s.plan(-w+2,-d+3);
            if(s.owns(p)) {
                Zone::Plant glow;glow.type=PlantLantern02;
                glow.position={Fixed(s.x(p))+.5f,Fixed(s.y(p))+.5f,Fixed(s.floor)+2.2f};
                glow.scale=.05f;glow.daylight=255.f;glow.flags=1<<PlantFlagEmissive;
                glow.color=plasma::Vector<3,float>(.95f,.42f,.12f);
                s.zone.m_plants.push_back(glow);
            }
        }
        break;
    case Apothecary:
        for(int a=3;a<=w;a+=2) thing(StaticObjectVase1+int((lot>>a)%9u),a,y0,1.f,1.f,1.2f);
        thing(StaticObjectFlowerBox2,-(w-2),y0,2.f,1.f,1.f);
        break;
    case Herbalist:
        // A herb bed along the front: dark soil, mixed flowers and roots.
        for(int a=3;a<=w;++a) for(int b=y0;b<=y0+1;++b) {
            int top;if(!open(a,b,top)) continue;
            s.world.setBlock(s.x(s.plan(a,b)),s.y(s.plan(a,b)),top,Block(Color(90,70,46),BlockGround),&s.zone);
            static const int herbs[]={PlantTulipsColorful,PlantCornflower,PlantEchinacea2,PlantFlowers};
            flower(herbs[(a+b+int(lot>>5))%4],a,b,.09f);
        }
        thing(StaticObjectFlowerBox1,-(w-2),y0,2.f,1.f,1.f);
        thing(StaticObjectVase3,-(w-1),y0+1,1.f,1.f,1.2f);
        break;
    case Grocer:
        // 2.2.16: the stand and the open crate stood in the barrel and the crate beside them.
        fromYard(StaticObjectMarketStand1,w-2,y0+2,3.f,w-2,0);
        s.sideways(StaticObjectMarketStand1,w-2,0,s.floor+1,2.5f,1.3f,1.7f,-1);
        s.ware(ItemCategoryLamp,LampLamp,ItemMaterialIron,w-2,0,float(s.floor)+1.f+furniture::top(StaticObjectMarketStand1,2.5f),.6f,1,true);
        thing(StaticObjectCrate,-(w-1),y0,1.6f,1.6f,1.3f);
        thing(StaticObjectSack,-(w-3),y0,1.4f,1.2f,1.2f);
        thing(StaticObjectOpenCrate,-(w-1),y0+2,1.6f,1.6f,1.3f);
        thing(StaticObjectBarrel,3,y0,1.4f,1.4f,1.7f);
        break;
    case FarmStall:
        // Pumpkins in leaf, a hay bale and a sheaf of wheat at the barn door.
        // Produce for sale is on the indoor stand. The frontage stores bales.
        if(!farm::designated(s.town))for(int a=3;a<=w;a+=2) {
            put(a,y0,1,Material::Pumpkin);
            flower(PlantPumpkinLeaves,a,y0+1,.1f);
        }
        for(int a=-w;a<=-w+1;++a) for(int z=1;z<=2;++z) put(a,y0,z,Material::Hay);
        if(!farm::designated(s.town))flower(PlantWheat,-(w-3),y0,.2f);
        fromYard(StaticObjectMarketStand2,-(w-3),y0+1,3.f,-w+2,1);
        s.sideways(StaticObjectMarketStand2,-w+2,1,s.floor+1,2.5f,1.3f,1.7f,1);
        s.ware(ItemCategoryMaterial,MaterialItemPumpkin,0,-w+2,1,float(s.floor)+1.f+furniture::top(StaticObjectMarketStand2,2.5f),.7f,1,true);
        break;
    case Tailor:
        // Bolts at the front show the cloth. The wheel is under cover by the side window.
        for(int a=3;a<=w-1;++a) {
            put(a,y0,1,Material::Wood);
            put(a,y0,2,a%3==0?Material::Cloth1:a%3==1?Material::Cloth2:Material::Cloth3);
        }
        fromYard(StaticObjectSpinningWheel,-(w-2),y0,1.5f,w-2,1);
        s.object(StaticObjectSpinningWheel,w-2,1,s.floor+1,1.5f,1.5f,1.f);
        break;
    case Materials:
        // Stacked logs with their sawn ends out, and dressed stone.
        for(int a=3;a<=w;++a) for(int b=y0;b<=y0+1;++b) for(int z=1;z<=2;++z)
            put(a,b,z,(a==3 || a==w)?Material::LogEnd:Material::Log);
        for(int a=-w;a<=-w+1;++a) put(a,y0,1,Material::Ashlar);
        // The saw works across the back bay of the drying shed.
        fromYard(StaticObjectSaw,-(w-3),y0+1,1.5f,-w+3,-d+2);
        s.sideways(StaticObjectSaw,-w+3,-d+2,s.floor+1,1.5f,1.5f,1.f,1);
        break;
    case Jeweller: case Identifier:   // 2.2.17: the identifier keeps the same tidy front
        thing(StaticObjectFlowerBox3,-(w-1),y0,2.f,1.f,1.f);
        thing(StaticObjectFlowerBox3,w-1,y0,2.f,1.f,1.f);
        break;
    case Innhouse:
        // Tables and benches out front, casks by the door.
        thing(StaticObjectTable,-(w-2),y0+2,3.f,2.f,1.2f);   // 2.2.16: the tables stood on their benches
        thing(StaticObjectBench,-(w-2),y0,3.f,1.f,.8f);
        thing(StaticObjectTable,w-2,y0+2,3.f,2.f,1.2f);
        thing(StaticObjectBench,w-2,y0,3.f,1.f,.8f);
        thing(StaticObjectBarrel,3,y0,1.4f,1.4f,1.7f);
        break;
    default: break;
    }
}

// 2.2.8: the goods on show, as their real item models (ShopWares.h). 2.2.9 (the player: "Display items
// float above the table. Wanted display cases etc., organized and consistent"): every trade keeps
// one layout recipe. Its counter carries a symmetric row of its small goods; one side wall carries
// the trade's own display furniture with one kind of goods resting on it (weapons on a rack, armour
// and clothes on stands, rings, amulets and potions in glass-topped cases, herbs and produce in
// open crates, provisions on barrel heads); the grocer and apothecary also keep the back shelf.
// Every ware rests on the top face of what holds it (the renderer seats the model's lowest voxel).
// Patch 736 (the player, 2026-12-10, in the armourer's: "it's all just the same iron armor"): what this
// counter's keeper sells. It is the shelf placeHousehold stocks for them (WollayResidents.cpp: the
// same trade, tier, land, level and key, so the same pieces), less the written lessons and what a
// counter does not retail (MerchantBrowse.h gatheredStock). The stands, racks and cases show pieces
// of it, so what is set out is what the keeper has, each piece with its own make, grade and price.
static std::vector<Item> keeperStock(const Site &s,unsigned household) {
    std::vector<Item> stock;
    const auto &h=s.house;
    if(!s.world.m_livingGeography || h.shop<0 || !settlement::tiered(s.town) || !settlement::isShop(h.shop)) return stock;
    const int x=wardX(s.town,{h.u,h.v}),y=wardY(s.town,{h.u,h.v});
    Spawn keeper;
    stockShop(s.world,keeper,h.shop,int(settlement::tierOf(s.town)),int(s.town.workshopLand),
              s.world.blendedTemperature(s.town.cx,s.town.cy)<.3f,(std::max)(1,s.world.levelAt(Fixed(x),Fixed(y))),
              landHash(household^unsigned(s.town.key),h.u,h.v));
    const bool retail=s.world.m_marketTerritories>=7;
    for(const auto &tab:keeper.inventory.m_inventoryTabs) for(const auto &lot:tab)
        if(lot.quantity>0 && lot.item.category!=ItemCategoryFormula && !(retail && shopping::gatheredStock(lot.item)))
            stock.push_back(lot.item);
    return stock;
}
// The drawn length of one of the keeper's pieces on show (its model's longest side, in blocks).
static float wareLength(const Item &piece) {
    switch(piece.category) {
    case ItemCategoryWeapon:
        switch(piece.id) {
        case WeaponDagger: case WeaponFist: case WeaponBracelet: return .7f;
        case WeaponBoomerang: return .8f;
        case WeaponShield: case WeaponWand: return 1.f;
        default: return piece.isTwoHanded() ? 1.5f : 1.25f;
        }
    case ItemCategoryChest: return piece.material==ItemMaterialIron ? 1.1f : 1.f;
    case ItemCategoryShoulder: return 1.2f;
    case ItemCategoryHands: return piece.material==ItemMaterialIron ? .8f : .7f;
    case ItemCategoryFeet: return .8f;
    case ItemCategoryHeadgear: return .7f;
    case ItemCategoryRing: return .35f;
    case ItemCategoryNeck: return .45f;
    case ItemCategoryMaterial: return piece.id==MaterialItemPumpkin ? .6f : piece.id==MaterialItemCube ? .45f : .5f;
    default: return .45f;
    }
}

static void shopWares(const Site &s,unsigned household) {
    using namespace settlement;
    const auto &h=s.house;
    const int w=h.halfU,d=h.halfV,c=trade::counterRow(h);
    // 2.2.16 (the player: "Display objects still float above tables in shops"): on the surface each model
    // draws (FurnitureModels.h): the counter's top is 0.81 over its foot, not 1.1; the shelf's lower
    // board at 1.6 (the boards above it leave cubbies too low for the goods). The renderer then
    // seats each ware's lowest voxel on whatever it finds there.
    const float onCounter=float(s.floor)+1.f+furniture::top(StaticObjectCounter,3.f),onShelf=float(s.floor)+2.6f;
    struct Ware { int category,id,material; float length; };
    constexpr int W=ItemCategoryWeapon,M=ItemCategoryMaterial,C=ItemCategoryConsumable;
    const int sign=h.shop>=0?h.shop:h.board;
    const bool forge=trade::smithy(h.shop);
    const unsigned lot=1u|landHash(s.town.key,h.u,h.v);
    enum Show { NoShow, Case, Rack, Stand, Crate, Barrel };
    static const Ware none[]={{0,0,0,0.f}};
    const Ware *front=none,*side=none,*other=none,*shelf=none;int fn=0,sn=0,hn=0;Show show=NoShow;
    Ware storeFront[3],storeSide[3],storeShelf[2];   // the general store's, by the town's tier (below)
    switch(sign) {
    case Weaponsmith: {
        static const Ware a[]={{W,WeaponBow,ItemMaterialWood,1.3f}};
        static const Ware b[]={{W,WeaponSword,ItemMaterialIron,1.3f},{W,WeaponLongsword,ItemMaterialIron,1.5f},{W,WeaponAxe,ItemMaterialIron,1.2f}};
        front=a;fn=1;side=b;sn=3;show=Rack;break;
    }
    case Armourer: {
        static const Ware a[]={{ItemCategoryHands,0,ItemMaterialIron,.8f},{ItemCategoryFeet,0,ItemMaterialIron,.8f}};
        static const Ware b[]={{ItemCategoryChest,0,ItemMaterialIron,1.1f},{ItemCategoryShoulder,0,ItemMaterialIron,1.f},{ItemCategoryChest,0,ItemMaterialIron,1.1f}};
        front=a;fn=2;side=b;sn=3;show=Stand;break;
    }
    case Tailor: {
        static const Ware a[]={{ItemCategoryHands,0,ItemMaterialLinen,.7f},{M,MaterialItemYarn,ItemMaterialLinen,.5f}};
        static const Ware b[]={{ItemCategoryChest,0,ItemMaterialLinen,1.f},{ItemCategoryChest,0,ItemMaterialCotton,1.f},{ItemCategoryChest,0,ItemMaterialSilk,1.f}};
        front=a;fn=2;side=b;sn=3;show=Stand;break;
    }
    case Jeweller: {
        static const Ware a[]={{ItemCategoryRing,0,ItemMaterialSilver,.35f},{ItemCategoryNeck,0,ItemMaterialSilver,.45f},{ItemCategoryRing,0,ItemMaterialSilver,.35f}};
        static const Ware b[]={{ItemCategoryRing,0,ItemMaterialGold,.35f},{ItemCategoryRing,0,ItemMaterialGold,.35f},{ItemCategoryRing,0,ItemMaterialGold,.35f}};
        static const Ware n[]={{ItemCategoryNeck,0,ItemMaterialGold,.45f},{ItemCategoryNeck,0,ItemMaterialGold,.45f},{ItemCategoryNeck,0,ItemMaterialGold,.45f}};
        front=a;fn=3;side=b;other=n;sn=3;show=Case;break;
    }
    case Identifier: {
        // 2.2.17: the identifier's finds: two Leftovers on the board (Alpha's digested-leftovers models,
        // by rarity) and a glass case of them, a crystal between, on the side wall.
        static const Ware a[]={{ItemCategoryLeftovers,0,0,.5f},{ItemCategoryLeftovers,0,0,.5f}};
        static const Ware b[]={{ItemCategoryLeftovers,0,0,.5f},{M,MaterialItemCrystal,0,.4f},{ItemCategoryLeftovers,0,0,.5f}};
        front=a;fn=2;side=b;sn=3;show=Case;break;
    }
    case Apothecary: {
        static const Ware a[]={{C,ConsumableCactusPotion,0,.45f},{C,ConsumableCactusPotion,0,.45f}};
        static const Ware b[]={{C,ConsumableLifePotion,0,.45f},{C,ConsumableLifePotion,0,.45f},{C,ConsumableLifePotion,0,.45f}};
        front=a;fn=2;side=b;sn=3;show=Case;shelf=b;hn=2;break;
    }
    case Herbalist: {
        static const Ware a[]={{M,MaterialItemHeartflower,0,.5f},{M,MaterialItemHeartflower,0,.5f}};
        static const Ware b[]={{M,MaterialItemGinsengRoot,0,.5f},{M,MaterialItemMushroom,0,.45f},{M,MaterialItemSoulflower,0,.5f}};
        front=a;fn=2;side=b;sn=3;show=Crate;break;
    }
    case Grocer: {
        // Patch 725 (the player: "You also made the only things on display shelves just lanterns and the camp
        // roll. That's pretty lame."): the store shows its range (SettlementCounters.inl Grocer): a water
        // flask, the reed pipe and a pet's treat on the counter; the camp roll, the hand drum (a village's
        // and up, a hamlet's a second flask) and the cane rod on the barrels; a lamp and the lute (a town's
        // and up, else a jar of glowcap bait) on the back shelf. Ids: TravelCamp.h 202 camp kit, 203 reed
        // pipe; LifewayRecord.h 214 lute, 215 drum; WollayAngling.h 28 rod, 198 glowcap paste.
        const auto tier=settlement::tierOf(s.town);
        storeFront[0]={M,MaterialItemWaterFlask,ItemMaterialGlass,.4f};
        storeFront[1]={ItemCategorySpecial,203,ItemMaterialWood,.7f};
        storeFront[2]={ItemCategoryPetFood,PetFoodBananaSplit,0,.45f};
        storeSide[0]={ItemCategorySpecial,wollay::CampKit,ItemMaterialWood,.9f};
        storeSide[1]=tier>=settlement::VillageTier?Ware{ItemCategorySpecial,215,ItemMaterialWood,.8f}:Ware{M,MaterialItemFlask,ItemMaterialGlass,.4f};
        storeSide[2]={ItemCategorySpecial,28,ItemMaterialWood,1.3f};
        storeShelf[0]={ItemCategoryLamp,LampLamp,ItemMaterialIron,.6f};
        storeShelf[1]=tier>=settlement::TownTier?Ware{ItemCategorySpecial,214,ItemMaterialWood,1.1f}:Ware{M,198,0,.4f};
        front=storeFront;fn=3;side=storeSide;sn=3;show=Barrel;shelf=storeShelf;hn=2;break;
    }
    case FarmStall: {
        static const Ware a[]={{M,MaterialItemOnionSlice,0,.45f},{M,MaterialItemRadishSlice,0,.45f}};
        static const Ware b[]={{M,MaterialItemPumpkin,0,.6f},{M,MaterialItemPumpkin,0,.6f},{M,MaterialItemPumpkin,0,.6f}};
        front=a;fn=2;side=b;sn=3;show=Crate;break;
    }
    case Materials: {
        static const Ware a[]={{M,MaterialItemNugget,ItemMaterialCopper,.4f},{M,MaterialItemNugget,ItemMaterialIron,.4f}};
        static const Ware b[]={{M,MaterialItemLog,ItemMaterialWood,.8f},{M,MaterialItemCube,ItemMaterialIron,.45f},{M,MaterialItemLog,ItemMaterialWood,.8f}};
        front=a;fn=2;side=b;sn=3;show=Crate;break;
    }
    case Innhouse: {
        static const Ware a[]={{C,ConsumableGinsengSoup,0,.5f},{C,ConsumablePumpkinMuffin,0,.45f}};
        front=a;fn=2;break;
    }
    case trade::BakeryBoard: {
        static const Ware a[]={{C,ConsumablePumpkinMuffin,0,.45f},{C,ConsumableCookie,0,.4f},{C,ConsumablePumpkinMuffin,0,.45f}};
        front=a;fn=3;break;
    }
    case trade::StableBoard: {
        static const Ware a[]={{ItemCategoryPetFood,PetFoodCarrot,0,.45f},{ItemCategoryPetFood,PetFoodAppleRing,0,.4f}};
        front=a;fn=2;break;
    }
    default: break;
    }
    // Patch 736: each place shows an item. A recipe's kind of thing that is on the keeper's shelf is
    // the keeper's own (its level and price); the smith's, armourer's, tailor's and jeweller's stands,
    // the farm stall's and the timber yard's crates and the apothecary's case and shelf are then laid
    // with different pieces of that shelf: one not yet on show before one that is, and of those the
    // one least like what is already out (another kind of piece, another make, another grade).
    struct Shown { Item item; float length=0.f; bool whole=false; };
    const std::vector<Item> stock=keeperStock(s,household);
    auto plain=[&](const Ware &g) {
        Shown o;
        o.item.category=static_cast<unsigned char>(g.category);o.item.id=static_cast<unsigned char>(g.id);
        o.item.material=static_cast<unsigned char>(g.material);o.length=g.length;
        for(const Item &k:stock) if(k.category==o.item.category && k.id==o.item.id && k.material==o.item.material) {
            o.item=k;o.whole=true;break;
        }
        return o;
    };
    Shown frontRow[3],sideRow[3],otherRow[3],shelfRow[2];
    for(int i=0;i<fn;++i) frontRow[i]=plain(front[i]);
    for(int i=0;i<sn;++i) sideRow[i]=plain(side[i]);
    if(sign==Jeweller) for(int i=0;i<3;++i) otherRow[i]=plain(other[i]);
    for(int i=0;i<hn;++i) shelfRow[i]=plain(shelf[i]);
    if(!stock.empty()) {
        std::vector<int> uses(stock.size(),0);
        std::vector<Item> out;
        auto apart=[](const Item &a,const Item &b) {
            return (a.category!=b.category || a.id!=b.id ? 16 : 0)+(a.material!=b.material ? 8 : 0)+
                   (a.modifier%5u!=b.modifier%5u ? 4 : 0)+(a.rarity!=b.rarity ? 2 : 0)+(a.level!=b.level ? 1 : 0);
        };
        auto pick=[&](std::initializer_list<int> kinds,bool fresh) -> const Item * {
            int best=-1;long most=-1;
            for(size_t i=0;i<stock.size();++i) {
                if(std::find(kinds.begin(),kinds.end(),int(stock[i].category))==kinds.end() || (fresh && uses[i])) continue;
                long unlike=40;
                for(const Item &o:out) unlike=(std::min)(unlike,long(apart(stock[i],o)));
                const long score=long(100-(std::min)(uses[i],99))*10000+unlike*100+long(stock[i].rarity)*10;
                if(score>most) { most=score;best=int(i); }
            }
            if(best<0) return nullptr;
            ++uses[size_t(best)];out.push_back(stock[size_t(best)]);
            return &stock[size_t(best)];
        };
        auto piece=[&](std::initializer_list<int> first,std::initializer_list<int> then) -> const Item * {
            if(const Item *p=pick(first,true)) return p;
            if(const Item *p=pick(then,true)) return p;
            if(const Item *p=pick(first,false)) return p;
            return pick(then,false);
        };
        auto set=[&](Shown &o,const Item *p) { if(p) { o.item=*p;o.whole=true;o.length=wareLength(*p); } };
        constexpr int Ch=ItemCategoryChest,Sh=ItemCategoryShoulder,Ha=ItemCategoryHands,Fe=ItemCategoryFeet,
                      He=ItemCategoryHeadgear,Ri=ItemCategoryRing,Ne=ItemCategoryNeck;
        switch(sign) {
        case Weaponsmith:
            for(int i=0;i<3;++i) set(sideRow[i],piece({W},{}));
            set(frontRow[0],piece({W},{}));
            break;
        case Armourer:
            for(int i=0;i<3;++i) set(sideRow[i],piece({Ch,Sh},{Ha,Fe}));
            for(int i=0;i<2;++i) set(frontRow[i],piece({Ha,Fe},{Ch,Sh}));
            break;
        case Tailor:
            for(int i=0;i<3;++i) set(sideRow[i],piece({Ch,Sh,He},{Ha,Fe}));
            set(frontRow[0],piece({Ha,Fe},{Ch,Sh,He}));   // the yarn stays beside it
            break;
        case Jeweller:
            for(int i=0;i<3;++i) set(sideRow[i],piece({Ri},{Ne}));
            for(int i=0;i<3;++i) set(otherRow[i],piece({Ne},{Ri}));
            set(frontRow[0],piece({Ri},{Ne}));set(frontRow[1],piece({Ne},{Ri}));set(frontRow[2],piece({Ri},{Ne}));
            break;
        case FarmStall: case Materials:
            for(int i=0;i<3;++i) set(sideRow[i],piece({M},{}));
            break;
        case Apothecary:
            for(int i=0;i<3;++i) set(sideRow[i],piece({C},{}));
            for(int i=0;i<hn;++i) set(shelfRow[i],piece({C},{}));
            break;
        default: break;
        }
    }
    // A piece with a front (ShopWares.h fronted) is turned to show it along the frame direction
    // (fa, fb); loose goods keep the rotation they always had.
    auto lay=[&](const Shown &g,int a,int b,float z,int fa,int fb,int toward,bool sale) {
        if(g.item.category==ItemCategoryNone) return;
        s.ware(g.item,g.whole,a,b,z,g.length,
               wares::fronted(g.item.category) ? s.showing(g.item.category,a,b,fa,fb) : s.facing(toward),sale);
    };
    // The counter row, symmetric about the door axis: one at the centre, two at its ends, three across.
    // Its pieces look toward the door, where the customer stands.
    static const int slots[4][3]={{0,0,0},{0,0,0},{-1,1,0},{-1,0,1}};
    for(int i=0;i<fn;++i) lay(frontRow[i],slots[fn][i],c,onCounter,0,1,1,false);
    // The side wall's display furniture: three places along the wall, two apart (one apart on a
    // shallow house), clear of the counter walk, the forge's hearth corner and the alchemist's tower.
    if(show!=NoShow && sn && w>=5) {
        // The forge's hearth and the barn's silo stand in the back-left corner: their displays go right.
        const int sx=(forge || sign==FarmStall) ? w-1 : sign==Apothecary ? shells::lean(lot)*(w-1) : -(w-1);
        const int gap=d>=5 ? 2 : 1;
        auto place=[&](int x,const Shown *row) {
            const int toward=x>0?-1:1;   // the goods face into the room
            auto put=[&](const Shown &g,int b,float z,bool sale) { lay(g,x,b,z,toward,0,toward,sale); };
            const bool sale=sign!=Identifier;   // the identifier's finds are not stock
            for(int i=0;i<3;++i) {
                const int b=(i-1)*gap;
                const auto at=s.plan(x,b);
                if(!s.owns(at)) continue;
                const Shown &g=row[i];
                switch(show) {
                case Case:
                    // A glass-topped case on a dark plinth; the goods lie on the glass.
                    s.block(at,s.floor+1,Material::DarkWood,lot);
                    s.block(at,s.floor+2,Material::GlassBlue,lot);
                    put(g,b,float(s.floor)+3.f,sale);
                    break;
                case Rack:
                    // An oak rack: posts either side and a rail at chest height, the blade along it.
                    for(int z=1;z<=3;++z) {
                        const auto lo=s.plan(x,b-1),hi=s.plan(x,b+1);
                        if(i==0 && s.owns(lo)) s.block(lo,s.floor+z,Material::DarkWood,lot);
                        if(s.owns(hi) && (i==2 || gap==2)) s.block(hi,s.floor+z,Material::DarkWood,lot);
                    }
                    s.block(at,s.floor+3,Material::Wood,lot);
                    put(g,b,float(s.floor)+4.f,sale);
                    break;
                case Stand:
                    // A stand: a post on a foot, the piece set on its head.
                    s.block(at,s.floor+1,Material::Stone,lot);
                    s.block(at,s.floor+2,Material::DarkWood,lot);
                    put(g,b,float(s.floor)+3.f,sale);
                    break;
                case Crate:
                    s.object(StaticObjectOpenCrate,x,b,s.floor+1,1.f,1.f,1.1f,toward);
                    put(g,b,float(s.floor)+1.f+furniture::top(StaticObjectOpenCrate,1.f),sale);
                    break;
                case Barrel:
                    s.object(StaticObjectBarrel,x,b,s.floor+1,1.f,1.f,1.3f,toward);
                    put(g,b,float(s.floor)+1.f+furniture::top(StaticObjectBarrel,1.f),sale);
                    break;
                default: break;
                }
            }
        };
        place(sx,sideRow);
        // The jeweller keeps a matching case on the other wall, amulets in it.
        if(sign==Jeweller) place(-sx,otherRow);
    }
    if(hn && !forge && h.board<0) {
        // On the back shelf's top, one at each end.
        const int a0=(w+1)/2;
        lay(shelfRow[0],a0-1,-(d-1),onShelf,0,1,1,true);
        if(hn>1) lay(shelfRow[1],a0+1,-(d-1),onShelf,0,1,1,true);
    }
}

// 2.2.9: the trade's lettered board (ShopWares.h signs) hangs from an oak bracket that projects
// four blocks from the front corner of the house, square to the facade and above head height, so
// it reads from down the street. The bracket hangs under the first solid course of that corner
// (the eave, porch roof, jetty or lintel) at 8 to 11 blocks; where nothing is there it stands at 9.
static void hangSign(const Site &s,unsigned lot) {
    const auto &h=s.house;
    const int trade=h.shop>=0?h.shop:h.board;
    // 2.2.16 (the player: "There's still signs on buildings that're glitched into the wall"): the height was
    // chosen from the world's blocks of this zone only (a column across a zone seam counted as open,
    // whatever the house built there: an awning, a porch roof, a jetty), from the two courses under
    // the bracket only, and from four columns while a 3.4-block board reached a fifth. Now the board
    // is at most 2.9 long (inside the bracket's last three columns, ShopWares.h BracketBoard), every
    // course and column it covers is tested against the house's own shell (a pure function, the same
    // in every zone) and against the world where this zone owns it, the bracket must meet a solid
    // facade, and the other front corner is tried when the first has no clear height.
    float length=0.f,height=0.f;
    if(!signs::extent(trade,signs::BracketBoard,length,height)) return;
    const int w=h.halfU,d=h.halfV;
    const auto family=shells::family(s.town,h);
    const int drop=int(std::ceil(height-.01f));           // courses under the bracket the board reaches
    auto solid=[&](int a,int b2,int z) {
        const WardPoint frame{h.u+a,h.v+h.front*b2};
        Material m=shells::voxel(s.town,h,family,frame,z,lot);
        if(h.shop>=0 || h.board>=0) m=trade::voxel(h,frame,z,m);
        if(m!=Material::Air) return true;
        const auto at=s.plan(a,b2);
        return s.owns(at) && s.world.getBlock(s.x(at),s.y(at),s.floor+z,&s.zone).blockType()!=BlockAir;
    };
    // The alchemist's tower stands on one front corner: its sign hangs from the other first.
    // Patch 725: the wagon office is a stable, whose walls end at their seventh course under a low eave,
    // so no bracket ever found a solid corner at the eighth course or above and, where its yard is the
    // street (no room for the signpost of homeFittings), the office had no sign at all (Kurdar Village on
    // The player's world). Its board hangs from the stout post beside the great doorway (three columns from the
    // door's middle, either side), the arm at the wall's top course or the one under it, the board's foot
    // three blocks over the ground.
    const bool stable=h.shop<0 && h.board==trade::StableBoard && family==shells::Family::Stable;
    const int first=stable ? -3 : h.shop==settlement::Apothecary ? shells::lean(lot)*w : -w;
    int sx=first,zb=-1;
    for(int corner=0;corner<2 && zb<0;++corner) {
        sx=corner ? -first : first;
        for(int i=0;i<(stable?2:6) && zb<0;++i) {
            const int z=stable ? 7-i : 8+i;
            if(!solid(sx,d,z)) continue;                    // the arm is fixed to the facade
            bool clear=true;
            for(int b2=d+1;b2<=d+4 && clear;++b2) clear=!solid(sx,b2,z);
            for(int b2=d+2;b2<=d+4 && clear;++b2) for(int k=1;k<=drop && clear;++k) clear=!solid(sx,b2,z-k);
            if(clear) zb=z;
        }
    }
    if(zb<0) return;
    for(int b2=d+1;b2<=d+4;++b2) {
        const auto at=s.plan(sx,b2);
        if(s.owns(at)) s.block(at,s.floor+zb,Material::DarkWood,lot);
    }
    const auto mid=s.plan(sx,d+3);
    if(!s.owns(mid)) return;
    const auto inner=s.plan(sx,d+1),outer=s.plan(sx,d+4);
    Zone::ObjectState board;
    board.type=StaticObjectTable;board.unused38=signs::encode(trade);
    board.position={Fixed(s.x(mid))+.5f,Fixed(s.y(mid))+.5f,Fixed(s.floor+zb)};
    board.rotation=0;
    board.size={float(s.x(outer)-s.x(inner)),float(s.y(outer)-s.y(inner)),signs::BracketBoard};
    s.zone.m_guildDisplays.push_back(board);
}

// 2.2.9 (the player: "All buildings are multiple stories tall, but they're only 1 floor"): a two-storey
// shop's upper floor is a real floor. A straight stair (two wide on a deep house) climbs the back
// wall from the left corner one block per column through an opening cut in the floor boards, and
// the room above is the keeper's quarters and store: a bed and a chest at the back right, crates
// and sacks at the front. Clear of the counter, the keeper's walk, the display wall's places
// (two and more columns in from the back) and the back shelf, which stands under the stair's top.
static void upperFloor(const Site &s,unsigned lot) {
    using F=shells::Family;
    const auto &h=s.house;
    const F family=shells::family(s.town,h);
    if(!h.lowEaves || !(family==F::Store || family==F::Alchemist || family==F::Tailor || family==F::Jeweller || family==F::Inn)) return;
    const int w=h.halfU,d=h.halfV,up=h.lowEaves;
    if(w<5 || d<4) return;
    const int x0=-w+1;                        // first step, in the back-left corner
    const int rows=family==F::Inn ? 3 : d>=5 ? 2 : 1;
    for(int r=0;r<rows;++r) {
        const int y=-(d-1)+r;
        for(int k=1;k<up;++k) {
            const auto at=s.plan(x0+k-1,y);
            if(!s.owns(at)) continue;
            // A continuous stepped stringer joins the treads instead of leaving a row of
            // floating cubes. The lower corners stay open over the shelves beneath.
            if(k>1) s.block(at,s.floor+k-1,Material::DarkWood,lot);
            s.block(at,s.floor+k,r==rows-1 ? Material::Wood : Material::Board,lot);
            // The opening over every step a traveller climbs with their head above the boards.
            // 2.2.16: only those (the last four): the tailor's narrow upper core stood over a hole.
            if(k>=up-4) s.world.setBlock(s.x(at),s.y(at),s.floor+up,Block(Color(0,0,0),BlockAir),&s.zone);
        }
    }
    // A rail along the opening's open side, upstairs.
    if(rows<d-1) for(int k=(std::max)(2,up-4);k<up;++k) {
        const auto at=s.plan(x0+k-1,-(d-1)+rows);
        if(s.owns(at) && k<up-1) {
            if(k==up-4 || k==up-2) s.block(at,s.floor+up+1,Material::DarkWood,lot);
            s.block(at,s.floor+up+2,Material::Wood,lot);
        }
    }
    const int z=s.floor+up+1;
    // 2.2.16: inside the upper storey's own walls (the probe found the tailor's bed, chest, crate and
    // sack in the walls of its narrow core, and the alchemist's bed in its leaning wall).
    int xl=-w+1,xr=w-1;
    if(family==F::Tailor) { xl=-w+3;xr=w-3; }
    if(family==F::Alchemist) { if(shells::lean(lot)>0) { xl=-w+2;xr=w; } else { xl=-w;xr=w-2; } }
    s.object(StaticObjectBed,xr-1,-(d-2),z,2.f,3.f,1.f,1);
    s.object(StaticObjectChest,xr-1,d-2,z,1.4f,1.f,1.f,-1);
    // The keeper's work stands opposite the sleeping alcove. Refit the three former
    // storage slots in-place so later fixed objects keep their saved indices.
    const int desk=family==F::Tailor?StaticObjectLoom:StaticObjectDesktop;
    s.object(desk,xl+1,d-2,z,1.8f,1.f,1.4f,-1);
    s.object(StaticObjectStool,xl+1,d-4,z,1.f,1.f,.6f,1);
    s.object(StaticObjectShelf2,0,d-2,z,1.5f,1.f,1.6f,-1);
    const int sample=family==F::Alchemist?MaterialItemFlask:family==F::Jeweller?MaterialItemNugget:
                     family==F::Tailor?MaterialItemYarn:family==F::Inn?MaterialItemPumpkin:MaterialItemWaterFlask;
    s.ware(ItemCategoryMaterial,sample,0,0,d-2,float(z)+furniture::top(StaticObjectShelf2,1.5f),.45f);
    if(desk==StaticObjectDesktop)
        s.ware(ItemCategoryMaterial,sample,0,xl+1,d-2,float(z)+furniture::top(desk,1.8f),.38f);
    // A woven mat runs from the work bay to the sleeping alcove, flush with the boards.
    for(int a=xl+1;a<=xr-1;++a) for(int b=-1;b<=1;++b) {
        const auto at=s.plan(a,b);
        if(!s.owns(at) || s.world.getBlock(s.x(at),s.y(at),z-1,&s.zone).blockType()!=BlockBuilding)continue;
        s.block(at,z-1,b==0?Material::Cloth2:(a==xl+1 || a==xr-1)?Material::Board:Material::Cloth1,lot);
    }
}

// Patch 744 (the player, 2026-12-11: "I think I remember seeing a blacksmith that didn't have the weapon customizer
// station in the building. Fix that. All blacksmiths should have that station."): only the ward forge kept a
// customization bench (CustomizationBench.h). A street forge (the armourer's, the weaponsmith's: the Smithy
// family, an anvil, a furnace and a lit hearth) had none. Every street forge keeps one now, inside its bay
// at the front left beside the door, where the ward forge keeps its own: against the side wall, turned into
// the room. As drawn it is 1.4 across and 2.6 deep (FurnitureModels.h bench2 at Alpha's 1.8): x -w+1.2 to
// -w+3.8, y d-2.2 to d-0.8, clear of the anvil (y 0.5 to 2.5), the door (x -1 to 2), the counter and the
// keeper's walk round its right end. It adapts gear by the town's tier, as the ward's. A new fixed object
// among older ones, so it takes no slot on disk (TownFixtureSlots.h): a zone saved before it keeps every
// other object's state.
static void smithyBench(const Site &s) {
    const int a=-s.house.halfU+2,b=s.house.halfV-2;
    if(!s.owns(s.plan(a,b))) return;
    s.movedSlot(false,a,b);
    s.sideways(StaticObjectCustomizationBench,a,b,s.floor+1,1.8f,1.8f,1.2f,1);
    s.zone.m_objects.back().unused38=::cube::bench::Tag|
        (settlement::tierOf(s.town)>=settlement::TownTier ? ::cube::bench::AdaptFlag : 0);
}

// Inside the counter: the board, a shelf and the trade's station, and the hanging lettered sign.
static void counterRoom(const Site &s,unsigned lot,unsigned household) {
    using namespace settlement;
    const auto &h=s.house;
    const int w=h.halfU,d=h.halfV;
    // The counter stands behind the centre of the room, facing the entrance, and the
    // keeper works behind it (TradeFronts.h counterRow/keeperRow; the household walk stands
    // the keeper there through opening hours). It used to stand against the front wall while
    // the keeper waited outside on the step.
    s.movedSlot(0,d-3,0,trade::counterRow(h));
    s.object(StaticObjectCounter,0,trade::counterRow(h),s.floor+1,3.f,1.f,1.1f,1);
    // 2.2.9 (the player: "Shop owners still aren't sitting inside their shop"): a keeper whose work is
    // sitting work has a stool behind the counter, facing the door (WollayResidents seats them on
    // it through opening hours); smiths, the timber yard, the farm stall and the inn stand.
    if(trade::seated(h.shop)) {
        s.movedSlot(0,d-4,0,trade::keeperRow(h));
        s.object(StaticObjectStool,0,trade::keeperRow(h),s.floor+1,1.f,1.f,.8f,1);
    }
    shopWares(s,household);
    if(h.shop==Innhouse) {
        s.movedSlot(-2,0,-w+2,0);
        s.object(StaticObjectTable,-w+2,0,s.floor+1,3.f,2.f,1.2f);
        s.movedSlot(-2,2,-w+2,2);
        s.object(StaticObjectStool,-w+2,2,s.floor+1,1.f,1.f,.8f,-1);  // both stools face the table
        s.movedSlot(-2,-2,-w+2,-2);
        s.object(StaticObjectStool,-w+2,-2,s.floor+1,1.f,1.f,.8f,1);
        s.object(StaticObjectBarrel,-w+2,d-2,s.floor+1,1.4f,1.4f,1.7f,-1);
    } else if(!trade::smithy(h.shop)) s.object(StaticObjectShelf1,(w+1)/2,-(d-1),s.floor+1,3.2f,.8f,2.2f,1,.35f);   // 2.2.16: off the back wall
    switch(h.shop) {
    case Tailor: s.object(StaticObjectLoom,-w+2,d-2,s.floor+1,2.f,1.5f,1.5f,-1); break;
    // 2.2.16: the furnace (2.4 square) stood in the hearth's stack beside it; the workbench model is
    // half again as deep as it is wide (3.3 deep at 2.5) and stood through the back (and the timber
    // yard's front) wall: now 1.6 wide, its length along the wall a row in.
    case Weaponsmith: case Armourer: s.object(StaticObjectFurnace,-w+4,-d+2,s.floor+1,2.4f,2.f,2.f);
        s.sideways(StaticObjectWorkbench,w-3,-(d-2),s.floor+1,1.6f,1.4f,1.f,-1);
        smithyBench(s); break;   // patch 744
    case Materials: s.sideways(StaticObjectWorkbench,w-2,d-3,s.floor+1,1.6f,1.4f,1.f,-1); break;   // across from its crates
    case Herbalist: s.object(StaticObjectDesktop,-w+2,d-2,s.floor+1,2.f,1.3f,1.f,-1); break;
    // 2.2.9: the apothecary's second shelf stood where the stair now climbs the back wall.
    case Apothecary: s.object(StaticObjectDesktop,-w+2,d-2,s.floor+1,2.f,1.3f,1.f,-1); break;
    case Jeweller: s.object(StaticObjectDesktop,-w+2,d-2,s.floor+1,2.f,1.3f,1.f,-1); break;
    // 2.2.17: the identifier's desk, where finds are opened and looked over (Alpha's analyzer house).
    case Identifier: s.object(StaticObjectDesktop,-w+2,d-2,s.floor+1,2.f,1.3f,1.f,-1); break;
    case FarmStall: s.object(StaticObjectOpenCrate,-w+2,d-2,s.floor+1,1.6f,1.6f,1.3f,-1); break;
    case Innhouse: break;
    default: s.object(StaticObjectSack,-w+2,d-2,s.floor+1,1.4f,1.2f,1.2f,-1); break;
    }
    upperFloor(s,lot);
    hangSign(s,lot);
}

// 2.2.8: outside a trading bakery, a bread table and flour sacks; outside a trading stable, feed sacks
// and a hay bale by the door.
// Patch 725 (the player, 2026-12-09: "I found the wagon/town fast travel building, and it doesn't even have a sign
// outside to say what it is. I thought it was a random house ... There's also this random wall in front that
// idk what it is but it probably shouldn't be here"): the board trough with water in it is gone, and the
// stable, which is the wagon office, has a tall oak post in its yard with the WAGON RIDES board hung square
// to the street under its arm and a lamp on its head. Returns whether that post was raised (else the caller
// hangs the board from the facade as every counter does).
static bool homeFittings(const Site &s,unsigned lot) {
    const auto &h=s.house;
    const int w=h.halfU,d=h.halfV,y0=d+2;
    auto top=[&](int a,int b,int &z) {
        const auto p=s.plan(a,b);
        if(!s.owns(p)) return false;
        z=s.ground(p);
        return z>=s.floor-2 && z<=s.floor+2;
    };
    int z=0;
    if(h.kind==WardBuilding::Bakery) {
        if(top(w-2,y0,z) && s.clear(StaticObjectTable,2.f,w-2,y0,z+1)) {
            s.object(StaticObjectTable,w-2,y0,z+1,2.f,1.5f,1.2f);
            s.ware(ItemCategoryConsumable,ConsumablePumpkinMuffin,0,w-2,y0,float(z)+1.f+furniture::top(StaticObjectTable,2.f),.45f,1,true);
        }
        if(top(-(w-2),y0,z) && s.clear(StaticObjectSack,1.4f,-(w-2),y0,z+1)) s.object(StaticObjectSack,-(w-2),y0,z+1,1.4f,1.2f,1.2f);
        return false;
    }
    bool posted=false;
    {
        float length=0.f,height=0.f;
        const bool lettered=signs::extent(trade::StableBoard,signs::BracketBoard,length,height);
        constexpr int Tall=7;   // the arm's course over the yard: the board's foot clears a tall traveler's head
        // The post stands at the right front corner of the yard (then a column in), two to four columns out
        // from the facade; its arm reaches three columns back toward the door. Every block of the post, the
        // arm and the air the board hangs in must be this zone's and open.
        for(int b=y0;b<=y0+2 && !posted && lettered;++b) for(int a0:{w,w+1}) {   // patch 735: past the carriage door
            int zp=0;
            if(!top(a0,b,zp)) continue;
            bool open=true;
            for(int a=a0-3;a<=a0 && open;++a) {
                const auto p=s.plan(a,b);
                open=s.owns(p);
                for(int k=(a==a0?1:2);k<=Tall+1 && open;++k) open=s.world.getBlock(s.x(p),s.y(p),zp+k,&s.zone).blockType()==BlockAir;
            }
            if(!open) continue;
            for(int k=1;k<=Tall;++k) s.block(s.plan(a0,b),zp+k,Material::DarkWood,lot);
            for(int a=a0-3;a<a0;++a) s.block(s.plan(a,b),zp+Tall,Material::DarkWood,lot);
            const auto mid=s.plan(a0-2,b),inner=s.plan(a0,b),outer=s.plan(a0-3,b);
            Zone::ObjectState board;
            board.type=StaticObjectTable;board.unused38=signs::encode(trade::StableBoard);
            board.position={Fixed(s.x(mid))+.5f,Fixed(s.y(mid))+.5f,Fixed(zp+Tall)};
            board.rotation=0;
            board.size={float(s.x(outer)-s.x(inner)),float(s.y(outer)-s.y(inner)),signs::BracketBoard};
            s.zone.m_guildDisplays.push_back(board);
            Zone::Plant lamp;lamp.type=PlantLantern02;
            lamp.position={Fixed(s.x(inner))+.5f,Fixed(s.y(inner))+.5f,Fixed(zp+Tall)+1.f};
            lamp.rotation=0.f;lamp.scale=.06f;lamp.daylight=255.f;lamp.flags=1<<PlantFlagEmissive;
            lamp.color=plasma::Vector<3,float>(0.86f,0.60f,0.28f);
            s.zone.m_plants.push_back(lamp);
            posted=true;
            break;
        }
    }
    if(top(-(w-2),y0,z) && s.clear(StaticObjectSack,1.5f,-(w-2),y0,z+1)) s.object(StaticObjectSack,-(w-2),y0,z+1,1.5f,1.2f,1.3f);
    if(top(-w,y0,z)) for(int dz=1;dz<=2;++dz) s.block(s.plan(-w,y0),z+dz,Material::Hay,lot);
    return posted;
}

// A lived-in room, sized to the house: stools at the table, a cupboard and a shelf on the back
// wall, a stone stove with its embers (the bakery has its oven), a woven rug in the middle of
// the floor, a chest by the door; a stable keeps feed sacks and a water barrel instead. Every
// piece stays inside the walls and clear of the door, the bed and the work bay (HouseWorkrooms).
static void furnishHome(const Site &s,unsigned lot,unsigned seed) {
    const auto &h=s.house;
    const int w=h.halfU,d=h.halfV;
    if(w<5 || d<4) return;
    const int f=s.floor;
    if(h.kind==WardBuilding::Stable) {
        // Patch 725: a trading stable's feed stands at the back of its aisle, clear of the loose boxes
        // (TradeShells.h stallVoxel) and of the keeper behind the counter.
        if(h.board>=0 && shells::stalled(w,d)) {
            s.object(StaticObjectSack,-2,-(d-1),f+1,1.2f,1.f,1.3f);
            s.object(StaticObjectSack,2,-(d-1),f+1,1.2f,1.f,1.3f);
            s.object(StaticObjectBarrel,-2,-(d-2),f+1,1.2f,1.2f,1.6f);
            return;
        }
        s.object(StaticObjectSack,1,-(d-1),f+1,1.5f,1.2f,1.3f);
        s.object(StaticObjectSack,w-2,-(d-1),f+1,1.5f,1.2f,1.3f);
        s.object(StaticObjectBarrel,w-1,d-2,f+1,1.4f,1.4f,1.7f);
        return;
    }
    // 2.2.16: a bakery's oven fills x w-4..w-2 of the back three rows (TradeShells.h home): the probe
    // found its shelf and cupboard inside the oven and a stool on its embers.
    const bool oven=h.kind==WardBuilding::Bakery;
    s.object(StaticObjectStool,w-3,3,f+1,1.f,1.f,.8f);
    if(!oven || -1>-(d-3)) s.object(StaticObjectStool,w-3,-1,f+1,1.f,1.f,.8f);
    s.object(StaticObjectCupboard,oven ? (std::min)(0,w-6) : 0,-(d-1),f+1,1.8f,1.f,2.f,1,.05f);
    if(w>=6 && !oven) s.object((seed>>5)&1u?StaticObjectShelf1:StaticObjectShelf2,2,-(d-1),f+1,3.2f,.8f,2.2f,1,.35f);
    s.object(StaticObjectChest,w-1,d-2,f+1,1.4f,1.f,1.f);
    // The rug: three dyed bands across the middle of the floor.
    for(int a=-1;a<=1;++a) for(int b=-1;b<=1;++b) {
        const auto p=s.plan(a,b);
        if(!s.owns(p)) continue;
        const Material band=((seed>>9)&1u)?(b==0?Material::Cloth2:Material::Cloth1):(a==0?Material::Cloth3:Material::Cloth2);
        s.block(p,f,band,lot);
    }
    if(h.kind==WardBuilding::Cottage) {
        // A stone stove in the back corner, its embers lit day and night.
        const auto p=s.plan(w-1,-(d-1));
        if(s.owns(p)) {
            s.block(p,f+1,Material::Stone,lot);
            s.block(p,f+2,Material::Ember,lot);
            s.block(p,f+3,Material::Stone,lot);
            Zone::Plant glow;glow.type=PlantLantern02;
            glow.position={Fixed(s.x(p))+.5f,Fixed(s.y(p))+.5f,Fixed(f)+2.5f};
            glow.rotation=0.f;glow.scale=.035f;glow.daylight=255.f;glow.flags=1<<PlantFlagEmissive;
            glow.color=plasma::Vector<3,float>(.9f,.45f,.16f);
            s.zone.m_plants.push_back(glow);
        }
    }
}

// 2.2.8: the yard that belongs to the trade's building family (TradeShells.h), behind the house
// (or on its apron), only on open ground within a step of the floor that no other lot, door
// path, street or civic plot uses: the inn's stable yard, the alchemist's herb garden, the
// herbalist's cold frame and beds, the barn's and stable's paddock, the tailor's drying line,
// the timber yard's log piles and the smithy's flagged anvil yard.
static void shellYard(const Site &s,const Lot &self,shells::Family family,unsigned lot) {
    using F=shells::Family;
    if(family==F::None || family==F::Store || family==F::Jeweller || family==F::Townhouse || family==F::Farmhouse || family==F::Home) return;
    const auto &h=s.house;
    const int w=h.halfU,d=h.halfV;
    std::vector<const Lot *> nearby;
    for(const auto &other:organic::lots(s.town).lots)
        if(other.index!=self.index && magnitude(other.house.u-h.u)<=48 && magnitude(other.house.v-h.v)<=48) nearby.push_back(&other);
    auto taken=[&](WardPoint p) {
        if(organic::civicLot(s.town,p.u,p.v,0) || wardReserved(s.town,p) || townPublicPlot(p.u,p.v)) return true;
        for(const Lot *o:nearby) {
            if(p.u>=o->lo[0]-1 && p.u<=o->hi[0]+1 && p.v>=o->lo[1]-1 && p.v<=o->hi[1]+1) return true;
            // Its door path, five wide.
            const int along=o->dirU ? (p.u-o->door.u)*o->dirU : (p.v-o->door.v)*o->dirV;
            const int across=o->dirU ? p.v-o->door.v : p.u-o->door.u;
            if(along>=-1 && along<=o->path+1 && magnitude(across)<=3) return true;
        }
        return false;
    };
    auto open=[&](int a,int b,int &top) {
        const auto p=s.plan(a,b);
        if(!s.owns(p) || taken(p)) return false;
        top=s.ground(p);
        if(top<s.floor-1 || top>s.floor+1) return false;
        for(int z=1;z<=4;++z) if(s.world.getBlock(s.x(p),s.y(p),top+z,&s.zone).blockType()!=BlockAir) return false;
        return true;
    };
    auto stack=[&](int a,int b,int z0,int z1,Material m) {
        int top;if(!open(a,b,top)) return;
        for(int k=z0;k<=z1;++k) s.block(s.plan(a,b),top+k,m,lot);
    };
    auto put=[&](int a,int b,int z,Material m) { stack(a,b,z,z,m); };
    auto earth=[&](int a,int b,Color c) {
        int top;if(!open(a,b,top)) return false;
        s.world.setBlock(s.x(s.plan(a,b)),s.y(s.plan(a,b)),top,Block(c,BlockGround),&s.zone);
        return true;
    };
    auto pave=[&](int a,int b) {
        int top;if(!open(a,b,top)) return;
        const auto p=s.plan(a,b);
        s.world.setBlock(s.x(p),s.y(p),top,Block(pigment(Material::Flagstone,s.town,p,0,lot),BlockRoad),&s.zone);
    };
    auto water=[&](int a,int b) {
        int top;if(!open(a,b,top)) return;
        const auto p=s.plan(a,b);
        s.world.setBlock(s.x(p),s.y(p),top+1,Block(Color(64,112,168),BlockWater),&s.zone);
    };
    auto grow=[&](int a,int b,int type,float scale) {
        int top;if(!open(a,b,top)) return;
        s.plant(type,a,b,top+1,scale,1u<<PlantFlagNeedsSupport,float((lot>>((a+b)&7))%360u));
    };
    // A fenced pen behind the house: posts at the corners and every third column, a rail between.
    auto pen=[&](int a0,int a1,int b0,int b1) {
        for(int a=a0;a<=a1;++a) for(int b=b0;b<=b1;++b) {
            if(a!=a0 && a!=a1 && b!=b0 && b!=b1) continue;
            const bool post=((a==a0 || a==a1) && (b==b0 || b==b1)) || ((a+b+300)%3==0);
            if(post) stack(a,b,1,2,Material::DarkWood); else put(a,b,2,Material::Wood);
        }
    };
    const int back=-d-2;   // the first column behind the back wall's eave
    switch(family) {
    case F::Inn: {
        // The stable yard: a hitching rail, a trough and hay on trodden earth inside a fence.
        for(int a=-w+2;a<=w-2;++a) for(int b=back-5;b<=back-1;++b) earth(a,b,Color(118,96,68));
        pen(-w+1,w-1,back-6,back);
        for(int a=-3;a<=3;++a) {
            if(magnitude(a)==3) stack(a,back-2,1,2,Material::DarkWood); else put(a,back-2,2,Material::Wood);
        }
        put(-2,back-4,1,Material::Stone);put(2,back-4,1,Material::Stone);
        for(int a=-1;a<=1;++a) water(a,back-4);
        stack(w-3,back-1,1,2,Material::Hay);
        break;
    }
    case F::Alchemist: {
        // A herb garden: a box hedge round dark beds either side of a flagged path.
        for(int a=-w+1;a<=w-1;++a) for(int b=back-5;b<=back;++b) {
            if(magnitude(a)==w-1 || b==back-5) { put(a,b,1,Material::Herb); continue; }
            if(a==0) { pave(a,b); continue; }
            if(earth(a,b,Color(84,64,44)) && (b&1)) {
                static const int herbs[]={PlantEchinacea2,PlantCornflower,PlantFlowers,PlantTulipsColorful};
                grow(a,b,herbs[(a+16+b*3+64)%4],.08f);
            }
        }
        break;
    }
    case F::Herbal: {
        // A glazed cold frame on a board kerb, and beds of flowers and roots beyond it.
        for(int a=-3;a<=3;++a) for(int b=back-2;b<=back-1;++b) {
            if(magnitude(a)==3) stack(a,b,1,2,Material::Wood);
            else if(b==back-2) put(a,b,1,Material::Wood);
        }
        for(int a=-2;a<=2;++a) stack(a,back-1,1,2,a==0?Material::Wood:Material::GlassGreen);
        for(int a=-w+1;a<=w-1;++a) for(int b=back-5;b<=back-4;++b) if(earth(a,b,Color(90,70,46)) && (a&1)) {
            static const int herbs[]={PlantTulipsColorful,PlantCornflower,PlantEchinacea2,PlantFlowers};
            grow(a,b,herbs[(a+16+int(lot>>5))%4],.09f);
        }
        break;
    }
    case F::Barn: case F::Stable: {
        // A paddock: trodden earth, a trough and hay inside a post-and-rail fence.
        const int deep=family==F::Barn ? 7 : 6;
        for(int a=-w+1;a<=w-1;++a) for(int b=back-deep+1;b<=back-1;++b) earth(a,b,Color(122,102,70));
        pen(-w,w,back-deep,back);
        put(1,back-2,1,Material::Wood);put(3,back-2,1,Material::Wood);water(2,back-2);
        stack(-w+2,back-deep+2,1,2,Material::Hay);
        stack(-w+3,back-deep+2,1,1,Material::Hay);
        break;
    }
    case F::Tailor: {
        // A drying line between two posts, dyed lengths pegged along it.
        stack(-w+1,back-2,1,4,Material::DarkWood);
        stack(w-1,back-2,1,4,Material::DarkWood);
        for(int a=-w+2;a<=w-2;++a) {
            int top;if(!open(a,back-2,top)) continue;
            s.block(s.plan(a,back-2),top+4,Material::Wood,lot);
            if(a&1) s.block(s.plan(a,back-2),top+3,(a+30)%3==0?Material::Cloth1:(a+30)%3==1?Material::Cloth2:Material::Cloth3,lot);
        }
        break;
    }
    case F::TimberYard: {
        // Log piles behind the shed, sawn ends showing.
        for(int a=-w+1;a<=w-1;++a) for(int b=back-3;b<=back-1;++b) {
            if(magnitude(a)<=1) continue;
            stack(a,b,1,1+((a+b+64)&1),(magnitude(a)==w-1 || magnitude(a)==2)?Material::LogEnd:Material::Log);
        }
        break;
    }
    case F::Smithy: {
        // The anvil yard before the bay: flags underfoot; scrap iron and charcoal by the wall.
        for(int a=-w;a<=w;++a) for(int b=d+2;b<=d+3;++b) pave(a,b);
        put(w+2,-d+1,1,Material::Soot);stack(w+2,-d+2,1,2,Material::IronBand);
        break;
    }
    default: break;
    }
}

// 2.2.16 (the player: "Houses need doors ... if it's a building as a shop, then it probably needs a door"):
// a door (HouseDoors.h) in the front doorway of every home and shop building (the open timber shed
// keeps its open front), and in each doorway of a home's partitions. The doorways are measured in
// the house's own voxels (shell, rooms, trade dressing: pure functions, the same in every zone), so
// a leaf always fills its opening between its jambs; the zone that holds a leaf's centre keeps it.
static void houseDoors(const Site &s,shells::Family family,unsigned lot,const interiors::Layout *rooms) {
    using F=shells::Family;
    if(family==F::None || family==F::TimberYard) return;
    const auto &h=s.house;
    auto solid=[&](int a,int b,int z) {
        const WardPoint frame{h.u+a,h.v+h.front*b};
        Material m=shells::voxel(s.town,h,family,frame,z,lot);
        if(rooms) m=rooms->at(a,b,z,m);
        if(h.shop>=0 || h.board>=0) m=trade::voxel(h,frame,z,m);
        return m!=Material::Air;
    };
    // A doorway measured in the frame, hung in the world.
    auto hang=[&](const house_doors::Doorway &f) {
        const auto p=s.plan(f.x,f.y),along=s.plan(f.x+f.stepX,f.y+f.stepY),in=s.plan(f.x+f.inX,f.y+f.inY);
        house_doors::Doorway w=f;
        w.x=s.x(p);w.y=s.y(p);
        w.stepX=s.x(along)-w.x;w.stepY=s.y(along)-w.y;
        w.inX=s.x(in)-w.x;w.inY=s.y(in)-w.y;
        w.floor=s.floor+f.floor;
        std::vector<Zone::Object> made;
        house_doors::leaves(w,made);
        house_doors::add(s.zone,made);
    };
    // Which way a leaf turns, so that it opens over open floor: the cells it sweeps from its hinge
    // into the room that are solid or under a piece of furniture. In the frame a leaf's width axis
    // is the room direction turned a quarter clockwise where the frame keeps the world's
    // handedness, else counter-clockwise (HouseDoors.h leaves(): model +y into the room).
    const int hand=(s.town.turn?-1:1)*(h.across?-1:1)*h.front;
    auto conflicts=[&](const house_doors::Doorway &f,int level) {
        const float W=float(f.width);
        const bool pair=f.width>=f.pairFrom;
        const float leaf=pair ? W*.5f : W;
        const int nx=f.inX,ny=f.inY,ax=hand>0?ny:-ny,ay=hand>0?-nx:nx;
        const float cx=float(f.x)+.5f+float(f.stepX)*(W-1.f)*.5f,cy=float(f.y)+.5f+float(f.stepY)*(W-1.f)*.5f;
        int bad=0;
        auto sweep=[&](float hx,float hy) {
            // Test the whole parked leaf including its free edge. The old point samples
            // stopped short of the latch and tied cases where a table corner met one jamb.
            if(f.interior && rooms) {
                const float lx=(std::min)(hx,hx+nx*leaf)-std::abs(ax)*.5f;
                const float ly=(std::min)(hy,hy+ny*leaf)-std::abs(ay)*.5f;
                const float ux=(std::max)(hx,hx+nx*leaf)+std::abs(ax)*.5f;
                const float uy=(std::max)(hy,hy+ny*leaf)+std::abs(ay)*.5f;
                for(const auto &p:rooms->pieces)if(p.level==level) {
                    const float ox=(std::min)(ux,float(p.x1+1))-(std::max)(lx,float(p.x0));
                    const float oy=(std::min)(uy,float(p.y1+1))-(std::max)(ly,float(p.y0));
                    if(ox>.04f && oy>.04f)bad+=1000+int(100.f*ox*oy);
                }
            }
            for(float t=.6f;t<leaf-.05f;t+=.25f) for(float side=-.4f;side<=.41f;side+=.4f) {
                const int x=int(std::floor(hx+float(nx)*t+float(ax)*side)),y=int(std::floor(hy+float(ny)*t+float(ay)*side));
                if(solid(x,y,f.floor+1) || solid(x,y,f.floor+2)) { bad+=f.interior?10000:1;continue; }
                if(rooms) for(const auto &p:rooms->pieces)
                    if(p.level==level && x>=p.x0 && x<=p.x1 && y>=p.y0 && y<=p.y1) { ++bad;break; }
            }
        };
        const float hx=float(ax)*W*.5f,hy=float(ay)*W*.5f;
        if(pair) { sweep(cx-hx,cy-hy);sweep(cx+hx,cy+hy); }
        else if(f.farEnd) sweep(cx+hx,cy+hy);
        else sweep(cx-hx,cy-hy);
        return bad;
    };
    // The best of the ways it can hang (a pair hangs one way; a single leaf from either jamb, and a
    // room door into either room).
    auto best=[&](house_doors::Doorway f,int level,bool eitherRoom) {
        house_doors::Doorway chosen=f;int least=1<<20;
        for(int flip=0;flip<(eitherRoom?2:1);++flip) for(int end=0;end<2;++end) {
            house_doors::Doorway g=f;
            if(flip) { g.inX=-f.inX;g.inY=-f.inY; }
            g.farEnd=end!=0;
            const int n=conflicts(g,level);
            if(n<least) { least=n;chosen=g; }
            if(g.width>=g.pairFrom) break;
        }
        // The best hinge clears masonry but its long leaf crosses furniture. Fold
        // two panels back onto this same jamb, retaining the original interaction slot.
        chosen.compactPair=eitherRoom && f.width<f.pairFrom && least>=1000 && least<10000;
        return chosen;
    };
    house_doors::Doorway d;
    // The front door: the opening through the front wall's middle, turning into the room. A shop's
    // three-wide door is a pair, so its leaves clear the counter two rows in.
    d.pairFrom=(h.shop>=0 || h.board>=0) ? 3 : 4;
    if(house_doors::measure(solid,0,h.halfV,1,1,0,0,-1,6,false,d)) { d.pairFrom=(h.shop>=0 || h.board>=0) ? 3 : 4; hang(best(d,0,false)); }
    if(rooms && rooms->active) for(const auto &door:rooms->doors) {
        house_doors::Doorway e;
        const int z=door.level ? rooms->low+1 : 1;
        if(house_doors::measure(solid,door.x,door.y,z,door.alongX?1:0,door.alongX?0:1,door.inX,door.inY,3,true,e)) hang(best(e,door.level,true));
    }
}

#include "HomeFurnishing.inl"

// Patch 735: the ground before the wagon office's carriage door (TradeShells.h carriageBay), the door's width,
// is levelled with the office floor and flagged out to the street, so the wagon drives out on the level and no
// bank of earth, working yard or tree stands in its way. A neighbour's building is left alone.
static void carriageWay(const Site &s,const Lot &lot,unsigned key) {
    const auto &h=s.house;
    const int w=h.halfU,d=h.halfV;
    for(int a=shells::bayFrom(w);a<=w-1;++a) for(int b=d+1;b<=d+2+lot.path;++b) {
        const auto p=s.plan(a,b);
        if(!s.owns(p)) continue;
        const int x=s.x(p),y=s.y(p);
        const auto c=streetAt(s.town,x,y);
        if(c.road || c.plaza || c.crossing || c.channel || c.wall || s.zone.roadParcel(x,y)) break;   // the street
        auto *f=s.world.getField(x,y,&s.zone);
        if(!f || f->m_size<=0) continue;
        bool built=false;
        for(int z=s.floor+1;z<=s.floor+5 && !built;++z) built=s.world.getBlock(x,y,z,&s.zone).blockType()==BlockBuilding;
        if(built) continue;
        for(int z=f->m_baseZ+f->m_size-1;z>s.floor;--z)
            if(s.world.getBlock(x,y,z,&s.zone).blockType()!=BlockBuilding) s.world.setBlock(x,y,z,Block(Color(0,0,0),BlockAir),&s.zone);
        for(int z=s.floor-1;z>=s.floor-8;--z) {
            if(s.world.getBlock(x,y,z,&s.zone).isSolid()) break;
            s.world.setBlock(x,y,z,Block(pigment(course(z),s.town,p,0,key),BlockRock),&s.zone);
        }
        s.world.setBlock(x,y,s.floor,Block(pigment(Material::Flagstone,s.town,p,0,key),BlockRoad),&s.zone);
    }
}

static void build(World &world,Zone &zone,const TownPlan &town,int base,WardPoint low)
{
    const int common=townPublicFloor(town,base);
    const auto fronts=shopFronts(town,town.workshopLand);
    const auto &all=organic::lots(town).lots;
    const auto tier=settlement::tierOf(town);
    std::vector<Kept> finished;
    std::vector<RoomsToFurnish> furnished;
    frontageSeats(town,low,0,[&](const FrontageSeat &seat) {
        const Lot &lot=all[size_t(seat.lot)];
        WardHouse house=lot.house;
        const unsigned h=lot.seed;
        const int u=house.u,v=house.v,hw=house.halfU,hd=house.halfV;
        if(house.kind==WardBuilding::Cottage) house.shop=shopAt(fronts,u,v);
        if(house.shop==settlement::Innhouse) house.kind=WardBuilding::Inn;
        // 2.2.8: the town's one (a city's two) trading bakery and stable carry their board.
        if((house.kind==WardBuilding::Bakery || house.kind==WardBuilding::Stable) && homeTradeLot(town,u,v)) {
            house.board=house.kind==WardBuilding::Bakery?trade::BakeryBoard:trade::StableBoard;
            if(house.eaves<8) house.eaves=8;
        }
        if(trade::smithy(house.shop)) house.eaves=8;           // a low, wide forge under its stack
        // 2.2.9 (house-interiors, the player #70: "All buildings are multiple stories tall, but they're
        // only 1 floor"): a two-storey home has a shop-height ground room and a real upper floor
        // reached by its stair (HomeInteriors.h); a house too shallow for the stair stays one storey.
        else if(interiors::applies(town,house))
            interiors::storeys(house,house.kind==WardBuilding::Cottage && settlement::storeys(town,h,false)>1);
        else if(house.kind==WardBuilding::Cottage && settlement::storeys(town,h,house.shop>=0)>1) {
            house.lowEaves=house.eaves;house.eaves+=4;
        } else if(house.shop>=0 && house.eaves<8) house.eaves=8; // room for the board over the door
        // 2.2.8: each trade's building family has its own storeys (TradeShells.h), which also
        // set where its board hangs.
        const auto family=shells::family(town,house);
        shells::storeys(family,house);
        // The pad: the town ground under the house itself (its centre on the smooth hillside),
        // within the steps its door path can climb. No seeded plinth: on level ground a house
        // stands flush with its garden and street; on a slope the downhill side shows its
        // coursed footing and the uphill side a retaining wall.
        const int street=terraceAt(town,lot.street.u,lot.street.v);
        int lift=terraceAt(town,u,v)-street;
        lift=std::clamp(lift,0,std::max(0,lot.path-1));
        if(house.shop>=0 || house.board>=0 || house.kind==WardBuilding::Inn ||
           house.kind==WardBuilding::Bakery || house.kind==WardBuilding::Stable)lift=0;
        const int floor=common+street+lift;
        const int tradeId=house.shop>=0?house.shop:house.board==trade::BakeryBoard?int(orders::OvenTrade):-1;
        if(tradeId>=0) {
            const WardPoint centre{house.u,house.v};
            if(wardX(town,centre)/256==zone.m_position[0] && wardY(town,centre)/256==zone.m_position[1])
                zone.m_shopRoofs.push_back({wardX(town,centre),wardY(town,centre),floor+house.eaves+3,tradeId});
        }
        const Site site{world,zone,town,house,floor,low};
        for(int a=-hw-1;a<=hw+1;++a) for(int b=-hd-1;b<=hd+1;++b) {
            const WardPoint pt{u+a,v+b};
            if(site.owns(houseSpot(house,pt))) layColumn(world,zone,town,base,pt,&house,floor,false,false,h);
        }
        const unsigned lotKey=1u|landHash(town.key,u,v);
        retain(site,lotKey);
        doorPath(site,lot,common,h);
        if(house.board==trade::StableBoard && family==shells::Family::Stable) carriageWay(site,lot,lotKey);
        if(world.m_livingGeography && house.shop<0) {
            // The working yard beside the door, on open ground only.
            const auto form=frontage(house,lotKey);
            const int hand=house.board==trade::StableBoard ? -1 : (h&2)?1:-1;   // patch 735: clear of the carriage door
            for(int a=-2;a<=2;++a) for(int b=0;b<=3;++b) {
                const int ca=hand*(hw-1)+a;
                if(magnitude(ca)<3) continue;
                const auto at=site.plan(ca,hd+2+b);   // 2.2.16: past the eaves, now over the door step
                if(!site.owns(at)) continue;
                const int top=site.ground(at);
                if(top<floor-1 || top>floor+1) continue;
                bool vacant=true;
                for(int z=1;z<=4 && vacant;++z) vacant=world.getBlock(site.x(at),site.y(at),top+z,&zone).blockType()==BlockAir;
                if(!vacant) continue;
                for(int z=0;z<=4;++z) {
                    const Material m=yardVoxel(form,a,b,z,lotKey);
                    if(m!=Material::Air) world.setBlock(site.x(at),site.y(at),top+z,
                        Block(pigment(m,town,at,z,lotKey),m==Material::Soil?BlockGround:BlockBuilding),&zone);
                }
            }
            // 2.2.17: the fields lie in the farmland quarter only, one crop to a lane side (FarmPlots.h).
            if(farm::designated(town))rememberOldHarvest(site,lot);
            else if(house.kind==WardBuilding::Cottage && tier<=settlement::VillageTier && ((h>>19)%3u)!=0) field(site,h,lotKey);
        }
        if(house.shop<0 && house.board>=0) {
            // A trading bakery or stable: the counter across the room with the keeper behind it.
            // (Patch 725: the stable's water butt stands at the back of the aisle, not in a loose box.)
            if(house.kind==WardBuilding::Stable && shells::stalled(hw,hd)) site.object(StaticObjectBarrel,0,-(hd-1),floor+1,1.5f,1.5f,1.6f);
            else site.object(StaticObjectBarrel,-hw+3,-(hd-2),floor+1,2.f,3.f,1.1f);
            site.movedSlot(0,hd-3,0,trade::counterRow(house));
            site.object(StaticObjectCounter,0,trade::counterRow(house),floor+1,3.f,1.f,1.1f,1);
            shopWares(site,h);
            furnishHome(site,lotKey,h);
            if(!homeFittings(site,lotKey)) hangSign(site,lotKey);
        } else if(house.shop<0 && interiors::applies(town,house)) {
            // 2.2.9: a home's rooms (HomeInteriors.h) are furnished after every lot of the zone,
            // so their objects are appended after the zone's others.
            furnished.push_back({house,floor,h,lotKey,interiors::layout(town,house,lotKey,h)});
        } else if(house.shop<0) {
            // 2.2.8: a bakery or stable lot that does not trade is a family home with a bed.
            site.object(StaticObjectBed,-hw+3,-(hd-2),floor+1,2.f,3.f,1.1f);
            site.object(StaticObjectTable,hw-3,1,floor+1,2.f,1.5f,1.1f,-1);
            furnishHome(site,lotKey,h);
        } else {
            counterRoom(site,lotKey,h);
            fittings(site,lotKey,h);
        }
        // 2.2.16: the house's doors (HouseDoors.h), appended as the zone's last objects.
        houseDoors(site,family,lotKey,interiors::applies(town,house) ? &interiors::layout(town,house,lotKey,h) : nullptr);
        if(world.m_livingGeography) shellYard(site,lot,family,lotKey);
        // A stack of cloth or a full shelf may conceal the room behind a
        // display window from the later street survey. Use the authored
        // tailor bays now, before keep() records the finished frontage.
        if(family==shells::Family::Tailor) {
            const int axis=site.x(site.plan(0,hd))==site.x(site.plan(1,hd))?1:0;
            for(int a=4;a<hw;++a)if(shells::tailorPane(a,hw))for(int side:{-1,1}) {
                const auto pt=site.plan(side*a,hd);
                if(!site.owns(pt))continue;
                const int x=site.x(pt),y=site.y(pt);
                if(auto *field=world.getField(x,y,&zone))
                    window_panes::mark(zone,*field,x,y,floor+2,floor+6,axis);
            }
        }
        if(family==shells::Family::Inn) {
            // The inn's warm windows: a lamp on each upper floor at both ends of the house.
            for(float level:{10.6f,14.6f}) for(int end:{-1,1}) {   // 2.2.9: floors at 8 and 12
                const auto at=site.plan(end*(hw-2),0);
                if(!site.owns(at)) continue;
                Zone::Plant lamp;lamp.type=PlantLantern02;
                lamp.position={Fixed(site.x(at))+.5f,Fixed(site.y(at))+.5f,Fixed(floor)+level};
                lamp.rotation=0.f;lamp.scale=.06f;lamp.daylight=255.f;lamp.flags=1<<PlantFlagEmissive;
                lamp.color=plasma::Vector<3,float>(0.78f,0.52f,0.26f);
                zone.m_plants.push_back(lamp);
            }
        }
        // A lamp in the upper room (every counter, three houses in four). 2.2.9: a home with rooms
        // hangs its own lamps over its table and in its upper rooms (HomeInteriors.h).
        if(house.shop>=0 || !interiors::applies(town,house)) {
            const auto at=site.plan(((h>>3)&1u)?1:-1,0);
            if(site.owns(at)) {
                Zone::Plant lamp;lamp.type=PlantLantern02;
                lamp.position={Fixed(site.x(at))+.5f,Fixed(site.y(at))+.5f,Fixed(floor)+float(house.eaves)-1.4f};
                lamp.rotation=0.f;lamp.scale=.06f;lamp.daylight=255.f;lamp.flags=1<<PlantFlagEmissive;
                lamp.color=plasma::Vector<3,float>(0.68f,0.48f,0.28f);
                zone.m_plants.push_back(lamp);
            }
        }
        // 2.2.9: a two-storey shop's ground room gets its own lamp, so the counter and the goods
        // are lit to the door (the lamp above hangs in the upper room).
        if((house.shop>=0 || house.board>=0) && house.lowEaves) {
            const auto at=site.plan(0,0);
            if(site.owns(at)) {
                Zone::Plant lamp;lamp.type=PlantLantern02;
                lamp.position={Fixed(site.x(at))+.5f,Fixed(site.y(at))+.5f,Fixed(floor)+float(house.lowEaves)-1.4f};
                lamp.rotation=0.f;lamp.scale=.06f;lamp.daylight=255.f;lamp.flags=1<<PlantFlagEmissive;
                lamp.color=plasma::Vector<3,float>(0.74f,0.54f,0.30f);
                zone.m_plants.push_back(lamp);
            }
        }
        if(world.m_livingGeography && site.owns({u,v}))
            placeHousehold(world,zone,town,house,0,floor,h,700u+unsigned(lot.index),lift);
        // 2.2.9: the house as its own lot finished it (shell, pad, its own fittings). A later lot's
        // door path, field, yard or retaining wall that reaches into this envelope is undone below.
        for(int a=-hw-1;a<=hw+1;++a) for(int b=-hd-1;b<=hd+1;++b) {
            const WardPoint at=houseSpot(house,{u+a,v+b});
            if(!site.owns(at)) continue;
            const int wx=wardX(town,at),wy=wardY(town,at);
            for(int dz=0;dz<=21;++dz) finished.push_back({wx,wy,floor+dz,world.getBlock(wx,wy,floor+dz,&zone)});
        }
    });
    for(const auto &k:finished) {
        const Block &now=world.getBlock(k.x,k.y,k.z,&zone);
        if(now.type!=k.block.type || now.color!=k.block.color) world.setBlock(k.x,k.y,k.z,k.block,&zone);
    }
    for(const auto &r:furnished) {
        const Site site{world,zone,town,r.house,r.floor,low};
        furnishRooms(site,r.rooms,r.seed);
    }
    if(world.m_livingGeography && farm::designated(town)) {
        const auto district=farm::fields(town);
        if(district.half)for(int side:{-1,1}) {
            WardHouse fieldHouse{};
            fieldHouse.u=district.u+side*(district.half+2);fieldHouse.v=district.v;fieldHouse.front=district.front;
            const unsigned seed=landHash(town.key^0x6669656cu,fieldHouse.u,fieldHouse.v);
            farm::Plot plot;plot.has=true;plot.half=district.half;plot.depth=2*district.depth;
            plot.crop=farm::cropFor(town.workshopLand,seed);
            const int grade=common+terraceAt(town,fieldHouse.u,fieldHouse.v);
            farmField({world,zone,town,fieldHouse,grade,low},plot,seed,seed);
        }
        if(district.half) {
            WardHouse gates{};gates.u=district.u;gates.v=district.v;gates.front=district.front;
            const Site site{world,zone,town,gates,common,low};
            auto flag=[&](int x,int y) {
                const auto p=site.plan(x,y);if(!site.owns(p))return;
                const int z=site.ground(p);if(z<=-100000)return;
                const Color path((x+y)%2?144:150,125,98);
                world.setBlock(site.x(p),site.y(p),z,Block(path,BlockRoad),&zone);
            };
            for(int x=-district.half-2;x<=district.half+2;++x)for(int k=1;k<=2;++k)flag(x,district.depth+k);
            for(int k=2;k<=district.track;++k)for(int offset=-1;offset<=1;++offset) {
                if(district.turn)flag(district.turn*k,district.depth+2+offset);
                else flag(offset,district.depth+k);
            }
        }
    }
    // Record every house this zone owns, after all of its lots are built.
    frontageSeats(town,low,0,[&](const FrontageSeat &seat) {
        const Lot &lot=all[size_t(seat.lot)];
        const WardHouse &house=lot.house;
        const int street=terraceAt(town,lot.street.u,lot.street.v);
        int lift=std::clamp(terraceAt(town,house.u,house.v)-street,0,std::max(0,lot.path-1));
        if(shopAt(fronts,house.u,house.v)>=0 || house.kind==WardBuilding::Inn ||
           house.kind==WardBuilding::Bakery || house.kind==WardBuilding::Stable)lift=0;
        const int floor=common+street+lift;
        for(int a=-house.halfU-1;a<=house.halfU+1;++a) for(int b=-house.halfV-1;b<=house.halfV+1;++b) {
            const WardPoint at=houseSpot(house,{house.u+a,house.v+b});
            if(at.u<low.u || at.u>low.u+255 || at.v<low.v || at.v>low.v+255) continue;
            keep(world,zone,wardX(town,at),wardY(town,at),floor);
        }
    });
}
}
