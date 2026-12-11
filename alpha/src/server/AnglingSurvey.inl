// Included inside expedition_survey after its native standing/shore helpers.
struct AnglerFamily { const char *query; angling::Species kind; angling::WaterHome home; };
constexpr AnglerFamily anglerFamilies[]={
    {"shore-perch",angling::Perch,angling::Shore},{"ice-perch",angling::Perch,angling::IceHole},
    {"lantern-koi",angling::Lantern,angling::LitFountain},{"abyss-fish",angling::Abyss,angling::CaveLake},
    {"storm-fish",angling::Storm,angling::HighTarn},{"sky-fish",angling::Sky,angling::SkyIsle},
    {"deep-char",angling::Deep,angling::Offshore},{"tide-leviathan",angling::Leviathan,angling::Offshore}
};
struct AnglerSite {
    Location bank,fish,current;
    const Spawn *spawn=nullptr;
    int bottom=0,surface=0,cap=0,thermal=-1;
    const char *access="";
    Location lamp;
    int lit=0;
};
inline bool clearCast(World &w,Zone &z,Location bank,Location surface,int reach) {
    using P=plasma::Vector<3,Fixed>;
    using V=plasma::Vector<3,float>;
    const P from(Fixed(bank.x)+.5f,Fixed(bank.y)+.5f,Fixed(bank.z)+1.35f);
    const P to(Fixed(surface.x)+.5f,Fixed(surface.y)+.5f,Fixed(surface.z)+.5f);
    const V delta(to-from);
    const float length=delta.length();
    if(length>reach || length<2.f) return false;
    const int steps=int(std::ceil(length*4));
    for(int n=1;n<=steps;++n) {
        const P p=from+P(delta*(float(n)/steps));
        if(!inside(z,int(p[0]),int(p[1]))) return false;
        const auto &cell=w.getBlock(int(p[0]),int(p[1]),int(p[2]),&z);
        if(cell.blockType()==BlockAir) continue;
        const bool hole=angling::fishingIce(cell);
        return (cell.blockType()==BlockWater || hole) && std::hypot(float(int(p[0])-surface.x),float(int(p[1])-surface.y))<3.f;
    }
    return false;
}
inline bool castingBank(World &w,Zone &z,Location surface,bool ice,Location &bank) {
    // Prefer the nearest bank with a real unobstructed throw and room to stand, at most the rod's reach.
    const int radius=ice?6:31;
    for(int r=2;r<=radius;++r) for(int dx=-r;dx<=r;++dx) for(int dy=-r;dy<=r;++dy) {
        if((std::max)(std::abs(dx),std::abs(dy))!=r) continue;
        for(int dz=1;dz<=7;++dz) {
            Location candidate={surface.x+dx,surface.y+dy,surface.z+dz};
            if(standing(w,z,candidate) && clearCast(w,z,candidate,surface,ice?8:40)) {
                bank=candidate;
                return true;
            }
        }
    }
    return false;
}
inline bool fishSite(World &w,Zone &z,const AnglerFamily &family,AnglerSite &site) {
    for(const auto *s:z.m_spawns) {
        if(!s || s->questZone[2]!=(angling::FishTag|int(family.kind)) || s->questZone[0]!=int(family.home)) continue;
        site.spawn=s; site.fish=blockPoint(s->position);
        const auto p=site.fish;
        if(!inside(z,p.x,p.y)) continue;
        if(family.home==angling::SkyIsle) {
            if(!z.m_skyFloor || w.getBlock(p.x,p.y,p.z,&z).blockType()!=BlockAir) continue;
            const auto &shelf=heights::islands[3];
            const int u=shelf.u-shelf.r-5,v=shelf.v;
            site.current={z.m_position[0]*256+u,z.m_position[1]*256+v,z.m_skyFloor+shelf.h+4};
            site.thermal=heights::thermal(u,v,site.current.z-z.m_skyFloor);
            if(site.thermal<0 || w.getBlock(site.current.x,site.current.y,site.current.z,&z).blockType()!=BlockAir) continue;
            site.access="glider-launch";
            if(dryArrival(w,z,p,18,14,site.bank)) return true;
            continue;
        }
        auto wet=[&](int x,int y,int h) {return inside(z,x,y) && w.getBlock(x,y,h,&z).blockType()==BlockWater;};
        if(!wet(p.x,p.y,p.z) || (!angling::connectedWater(p.x,p.y,p.z,wet) && !angling::connectedWater(p.x,p.y,p.z-1,wet))) continue;
        int top=p.z,bottom=p.z;
        while(top<p.z+48 && wet(p.x,p.y,top+1)) ++top;
        while(bottom>p.z-96 && wet(p.x,p.y,bottom-1)) --bottom;
        site.surface=top;site.bottom=bottom;
        const auto &cap=w.getBlock(p.x,p.y,top+1,&z);
        site.cap=cap.blockType();
        const bool ice=family.home==angling::IceHole;
        if(ice) {if(!angling::fishingIce(cap)) continue;}
        else if(site.cap!=BlockAir) continue;
        if(family.home==angling::Offshore) {
            if(top-bottom+1<10) continue;
            site.access="boat-water";site.bank={p.x,p.y,top+1};
            return true;
        }
        if(family.home==angling::LitFountain) {
            const auto *city=w.getRecord(z.m_position[0]/8,z.m_position[1]/8);
            if(!city || city->kind!=Region::Record::SceneryCity) continue;
            const auto town=wollay::townPlan(city->seed,int(city->center[0]),int(city->center[1]),city->radius);
            const wollay::WardPoint point=town.compact?wollay::WardPoint{8,wollay::watersideLanternV(town)}:wollay::WardPoint{12,8};
            site.lamp={wollay::wardX(town,point),wollay::wardY(town,point),int(city->height)};
            site.lamp.z=town.compact?wollay::townPublicFloor(town,int(city->height))+5:
                (std::max)(10,int(city->height))+wollay::terrace(town,point.v)+6;
            if(!inside(z,site.lamp.x,site.lamp.y)) continue;
            site.lit=angling::hasCanalLamp(z.m_plants,PlantLantern02,1<<PlantFlagEmissive,site.lamp.x,site.lamp.y,site.lamp.z)?2:
                w.getBlock(site.lamp.x,site.lamp.y,site.lamp.z,&z).blockType()==13?1:0;
            if(!site.lit) continue;
        }
        if(ice) ++top;
        if(castingBank(w,z,{p.x,p.y,top},ice,site.bank)) {
            site.access=ice?"ice-shelf":"dry-bank";
            return true;
        }
    }
    return false;
}
inline void anglerSuppliers(World &w,Zone &zone,std::ostream &stock,std::set<std::string> &found) {
    struct Stock {int category,id;const char *name;};
    constexpr Stock tools[]={{ItemCategorySpecial,angling::ReedRod,"reed-rod"},
        {ItemCategoryMaterial,angling::GlowPaste,"glowcap-bait"},{ItemCategoryMaterial,MaterialItemFiber,"fiber"},
        {ItemCategorySpecial,SpecialItemBoat,"boat"},{ItemCategorySpecial,SpecialItemHangGlider,"hang-glider"}};
    for(const auto *merchant:zone.m_spawns) {
        if(!merchant || merchant->classType!=ClassItemVendor) continue;
        auto pos=blockPoint(merchant->position);
        Location approach;
        if(!dryArrival(w,zone,pos,6,4,approach))continue;
        for(const auto &wanted:tools) {
            const std::string key=std::to_string(merchant->creatureId)+"/"+wanted.name;
            if(found.count(key))continue;
            bool listed=false;
            for(const auto &tab:merchant->inventory.m_inventoryTabs) for(const auto &slot:tab) {
                if(listed || slot.quantity<=0 || slot.item.category!=wanted.category || slot.item.id!=wanted.id)continue;
                stock<<w.getSeed()<<'\t'<<zone.m_position[0]<<'\t'<<zone.m_position[1]<<'\t'<<merchant->creatureId<<'\t'
                     <<std::string(merchant->name,std::find(merchant->name,merchant->name+sizeof(merchant->name),'\0'))<<'\t'
                     <<wanted.name<<'\t'<<wanted.category<<'\t'<<wanted.id<<'\t'<<slot.quantity<<'\t'<<slot.item.price()
                     <<'\t'<<pos.x<<'\t'<<pos.y<<'\t'<<pos.z<<'\t'<<approach.x<<'\t'<<approach.y<<'\t'<<approach.z<<std::endl;
                listed=true;found.insert(key);
            }
        }
    }
}

// Rank native immutable terrain samples only to select a bounded set of zones to generate.
// A prospect becomes evidence only after fishSite reads its finished spawns and blocks.
struct WaterProspect {int zx,zy;float score;};
inline std::vector<WaterProspect> anglerProspects(World &w,const std::string &kind,int originX,int originY,int radius,int stride) {
    std::vector<WaterProspect> result;
    std::set<std::pair<int,int>> ready;
    for(int zy=originY-radius;zy<=originY+radius;zy+=stride) for(int zx=originX-radius;zx<=originX+radius;zx+=stride) {
        if(zx<64 || zy<64 || zx>=65472 || zy>=65472)continue;
        const unsigned key=wollay::landHash(unsigned(w.m_generationSeed),zx,zy);
        float score=0;
        if(kind=="prospect-sky") {
            if(!heights::skyZone(w.m_generationSeed,zx,zy) || key%4)continue;
        } else {
            if(kind=="prospect-sea" && (key>>22)%9)continue;
            if(kind=="prospect-storm" && ((key>>19)&7u))continue;
            const int rx=zx/ZonesPerRegion,ry=zy/ZonesPerRegion;
            if(ready.emplace(rx,ry).second) {
                for(int a=-1;a<=1;++a)for(int b=-1;b<=1;++b)w.generateRegionRecord(rx+a,ry+b);
            }
            const int x=zx*256+64+int(key%128),y=zy*256+64+int((key>>8)%128);
            const float h=w.terrainHeight(x,y,nullptr);
            if(kind=="prospect-storm") {
                if(h<38)continue;
                float slope=0;
                for(int dx:{-8,0,8})for(int dy:{-7,0,7}) {
                    const float neighbor=w.terrainHeight(x+dx,y+dy,nullptr);
                    slope=(std::max)(slope,std::abs(h-neighbor));
                }
                if(slope>4.f)continue;
                score=slope*35.f;
            } else {
                if(h>-3.f)continue;
                if(kind=="prospect-ice" && w.blendedTemperature(x,y)>=.2f)continue;
                score=(std::max)(0.f,h+12.f)*4.f;
            }
        }
        score+=std::hypot(float(zx-originX),float(zy-originY))*.1f;
        result.push_back({zx,zy,score});
    }
    std::stable_sort(result.begin(),result.end(),[](const WaterProspect &a,const WaterProspect &b) {return a.score<b.score;});
    return result;
}
