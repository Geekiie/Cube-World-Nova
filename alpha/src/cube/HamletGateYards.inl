// The plots occupy grass on foot-accessible approaches. Decide from the actual
// completed parcel, before adding any new cubes or furniture. An older house,
// trees, dock, owner-built terrain journal or cross street keeps its place.
static bool freeGateYard(World &world,Zone &zone,const TownPlan &town,const GateYard &lot,int &grade)
{
    int low=100000,high=-100000;
    for(int along=-6;along<=6;++along) for(int across=-1;across<=15;++across) {
        if(across==-1 && magnitude(along-gatePathAlong(lot,across))>1)continue;
        const auto point=lot.at(along,across);
        const int x=wardX(town,point),y=wardY(town,point);
        if(x/256!=zone.m_position[0] || y/256!=zone.m_position[1])return false;
        const auto plan=streetAt(town,x,y);
        if(!plan.within || plan.road || plan.plaza || plan.garden || plan.channel || plan.wall ||
           wardReserved(town,point) || townPublicPlot(point.u,point.v))return false;
        const Field *field=world.getField(x,y,&zone);
        if(!field || !field->m_size)return false;
        int z=field->m_baseZ+field->m_size-1;
        while(z>=field->m_baseZ && world.getBlock(x,y,z,&zone).blockType()==BlockAir)--z;
        if(z<field->m_baseZ)return false;
        const int ground=world.getBlock(x,y,z,&zone).blockType();
        if(ground!=BlockGrass && ground!=BlockGround && ground!=BlockSnow && ground!=BlockSand)return false;
        low=(std::min)(low,z);high=(std::max)(high,z);
        if(high-low>1)return false;
    }
    for(const auto &object:zone.m_objects) {
        const auto at=wardLocal(town,int(object.position[0]),int(object.position[1]));
        if(magnitude(at.u-lot.station)<=8 && at.v*lot.hand>=7 && at.v*lot.hand<=26 &&
           float(object.position[2])>=low-2 && float(object.position[2])<=high+7)return false;
    }
    grade=high;
    return true;
}

static void raiseGateYard(World &world,Zone &zone,const TownPlan &town,const GateYard &lot,int grade)
{
    const Color oak(115,81,53),bark(78,64,46),cut(175,145,97),strap(79,85,80),
        stone(149,145,125),edge(116,118,105),lime(199,191,151),roof=civicRoof(town.key);
    auto set=[&](int along,int across,int z,const Color &color,int type=BlockBuilding) {
        const auto p=lot.at(along,across);
        world.setBlock(wardX(town,p),wardY(town,p),grade+z,Block(color,(unsigned char)type),&zone);
    };
    auto position=[&](int a,int b,int h) {
        const auto p=lot.at(a,b);
        return plasma::Vector<3,Fixed>{Fixed(wardX(town,p))+.5f,Fixed(wardY(town,p))+.5f,Fixed(grade+h)};
    };
    zone.m_plants.remove_if([&](const Zone::Plant &plant) {
        if(plant.type>=PlantInnSign || std::abs(float(plant.position[2])-grade-1)>2.f)return false;
        const auto p=wardLocal(town,int(plant.position[0]),int(plant.position[1]));
        return magnitude(p.u-lot.station)<=6 && p.v*lot.hand>=9 && p.v*lot.hand<=24;
    });
    // A splayed gravel track and a flush step interrupt the original straight
    // kerb. The avenue and the adjoining crossroad keep their original grade.
    for(int a=-6;a<=6;++a) for(int b=-1;b<=15;++b) {
        const auto local=lot.at(a,b);
        const int x=wardX(town,local),y=wardY(town,local);
        const unsigned grain=landHash(town.key,x/2,y/2);
        const int tint=int(grain%15)-7;
        const bool track=magnitude(a-gatePathAlong(lot,b))<=(b<0?1:b<2?3:2);
        const bool apron=!lot.garden && b>=6 && magnitude(a)<=5;
        const bool bed=lot.garden && b>=4 && magnitude(a)>=3;
        if(!track && !apron && !bed)continue;
        const Color surface=bed ? Color(110+tint,86+tint,56+tint) :
            apron ? Color(153+tint,134+tint,104+tint) : Color(165+tint,146+tint,111+tint);
        const int floor=b<2?grade-1:grade;
        int old=world.getBlock(x,y,grade+1,&zone).isSolid()?grade+1:grade;
        if(!world.getBlock(x,y,old,&zone).isSolid())--old;
        for(int z=old;z>floor;--z)world.setBlock(x,y,z,airCube,&zone);
        if(old<floor)set(a,b,floor-grade-1,edge,BlockGround);
        set(a,b,floor-grade,surface,bed?BlockGround:BlockRoad);
    }
    Zone::Object fixture;
    fixture.rotation=town.turn ? (lot.hand>0?1:3) : (lot.hand>0?0:2);
    if(lot.garden) {
        const bool pineapple=(town.key&8)!=0;
        // Each bed starts with a crop in leaf. Near the outer fence two taller
        // rows of sunflowers shelter the store. The path stays open to its lid.
        for(int a:{-5,-3,3,5}) for(int b=5;b<=14;b+=3) {
            const unsigned h=landHash(town.key,a,b);
            Zone::Plant plant;
            const bool flower=b==14 && (a==-5 || a==5);
            plant.type=farm::designated(town)?(flower?PlantCornflower:PlantTulipsColorful):
                       flower?PlantSunflower:pineapple?PlantPineappleLeaves:PlantPumpkinLeaves;
            plant.position=position(a,b,1);plant.rotation=flower?0.f:float(h%360);
            plant.scale=flower?.17f:pineapple?.15f:.105f;
            plant.flags=(1<<PlantFlagNeedsSupport)|(flower?(1<<PlantFlagSway):0);
            plant.daylight=255.f;zone.m_plants.push_back(plant);
        }
        for(int a=-6;a<=6;++a) {
            if(a%3==0){set(a,15,1,oak);set(a,15,2,cut);}
            else set(a,15,1,bark);
        }
        for(int a:{-6,6})for(int b=6;b<15;++b) {
            if(b%4==2){set(a,b,1,oak);set(a,b,2,cut);}
            else set(a,b,1,bark);
        }
        fixture.type=StaticObjectChest;fixture.unused38=GateYardStore;fixture.position=position(0,11,1);
        fixture.size={2.3f,1.65f,1.35f};fixture.active=StaticObjectStockedChest;
        fixture.inventory.m_inventoryTabs.resize(InventoryTabPets+1);
        Item crop;crop.category=ItemCategoryMaterial;crop.id=pineapple?MaterialItemPineapple:MaterialItemPumpkin;
        fixture.inventory.add(crop);
        Item wood;wood.category=ItemCategoryMaterial;wood.id=MaterialItemLog;wood.material=ItemMaterialWood;
        fixture.inventory.add(wood);
    } else {
        // An open-sided saw shelter with low stacked timber and a shingled
        // lean-to. The bench faces the avenue. No post stands on the footpath.
        for(int a=-6;a<=6;++a)for(int b=6;b<=15;++b) {
            int height=6+(b-6)/3;
            set(a,b,height,b==6 || b==15 ? bark : (a+(b/3)*2)%5==0?edge:roof);
            if(a==-5 || a==5)set(a,b,height-1,oak);
            if(b==7 || b==14)set(a,b,height-1,bark);
        }
        for(int a:{-5,5})for(int b:{7,14}) {
            const int beam=6+(b-6)/3-1;
            set(a,b,1,stone);
            for(int z=2;z<beam;++z)set(a,b,z,oak);
            set(a,b,beam-1,strap);set(a+(a<0?1:-1),b,beam-1,oak);
        }
        for(int a=-4;a<5;++a) {
            set(a,14,1,stone);
            if(a%4!=0)set(a,14,2,lime);
            set(a,14,3,oak);
        }
        for(int b=9;b<14;++b)for(int a=3;a<=4;++a) {
            set(a,b,1,b==9?cut:bark);
            if(a==4 && b>=10)set(a,b,2,b==10?cut:oak);
        }
        // Native point light hangs one block below its cleat on the rear upright.
        set(-4,14,5,oak);const auto light=position(-4,14,4);
        addTownLantern(zone,int(light[0]),int(light[1]),grade+4,.075f,true);
        fixture.type=StaticObjectSaw;fixture.unused38=GateYardSaw;fixture.position=position(-1,10,1);
        fixture.size={2.4f,1.7f,1.2f};
    }
    zone.m_objects.push_back(fixture);
}

void furnishHamletGateYards(World &world,Zone &zone,const Region::Record &record)
{
    if(!world.m_hasMarketWard || !world.m_livingGeography || record.kind!=Region::Record::SceneryCity ||
       record.radius!=180.f)return;
    const auto town=townPlan(record.seed,int(record.center[0]),int(record.center[1]),record.radius);
    for(bool garden:{true,false}) {
        const auto lot=gateYard(town,garden);
        int grade=0;
        if(freeGateYard(world,zone,town,lot,grade))raiseGateYard(world,zone,town,lot,grade);
    }
}
