// World-owned Spawn records, with the same merchants and behavior trees as the
// mainland. Keep a fixed slot for each person, animal and guard. Skipping an
// unsafe position must never give a later actor that slot's saved death time.
namespace realm_life {
enum Duty { Citizen, Watch, DefenderDuty, Grazing };
using Spot=plasma::Vector<3,Fixed>;

struct Colony {
    World &w;
    Zone &z;
    const Plan &plan;
    int cx,cy,grade;
    unsigned key;

    Colony(World &world,Zone &zone,const Plan &p,int x,int y,int h)
        : w(world),z(zone),plan(p),cx(x),cy(y),grade(h),key(dice(p.key,x/256,y/256)) {}

    // Read only this completed zone, never stream neighbouring terrain while
    // populating. Buildings have been placed already, so test under their roofs.
    bool ground(int x,int y,int &h)const {
        if(std::abs(x)>125 || std::abs(y)>125)return false;
        const auto &f=z.m_fields[(128+y)*256+128+x];
        h=f.m_groundZ;
        const int k=h-f.m_baseZ;
        if(h<=0 || k<0 || k>=f.m_size || !f.m_blocks[k].isSolid())return false;
        const int base=f.m_blocks[k].type&BlockTypeMask;
        if(base==BlockTree || base==BlockLeaves)return false;
        for(int i=1;i<=4 && k+i<f.m_size;++i)
            if((f.m_blocks[k+i].type&BlockTypeMask)!=BlockAir)return false;
        return true;
    }
    Spot at(int x,int y,int h)const {
        return {Fixed(cx+x)+.5f,Fixed(cy+y)+.5f,Fixed(h+1)};
    }
    // A cleared straight lane, even on the uneven wild slopes. Stop short
    // of water, walls and cliffs rather than sending a patrol across them.
    void route(WalkPathBehavior &walk,int x,int y,int h,int dx,int dy)const {
        int n=(std::max)(std::abs(dx),std::abs(dy)),last=0;
        for(int i=1;i<=n;++i) {
            int next=0;
            if(!ground(x+i*dx/n,y+i*dy/n,next) || std::abs(next-h)>1)break;
            h=next;last=i;
        }
        if(last>=4)walk.m_path.push_back(at(x+last*dx/n,y+last*dy/n,h));
    }
    Spawn *place(int slot,Duty duty,int race,int job,const std::string &name,
                 int x,int y,int dx=0,int dy=0,int scale=100)const {
        int h=0;
        if(!ground(x,y,h) || (slot<64 && h!=grade))return nullptr;
        // 16-bit prefix, floor, both 16-bit world zone coordinates, local slot.
        const long long id=0x524c000000000000LL | (static_cast<long long>(plan.floor)<<40) |
            (static_cast<long long>(z.m_position[0]&65535)<<24) |
            (static_cast<long long>(z.m_position[1]&65535)<<8) | slot;
        for(const auto *old:z.m_spawns)if(old && (old->creatureId==id ||
            (std::abs(int(old->position[0])-cx-x)<3 && std::abs(int(old->position[1])-cy-y)<3)))return nullptr;
        const unsigned seed=dice(key,slot,91);
        auto *s=new Spawn;
        s->position=at(x,y,h);
        s->creatureId=id;
        s->race=race;
        s->classType=static_cast<unsigned char>(job);
        s->hostilityType=(duty==Citizen || duty==Watch)?HostilityFriendlyNpc:HostilityEnemy;
        s->level=duty==Grazing?1+plan.level/4:(std::max)(1,plan.level+(duty==DefenderDuty?int(seed%3)-1:0));
        s->spawnRadius=100.f;
        s->rotation=float(seed%360);
        if(!name.empty())s->setName(name.c_str());
        if(duty==DefenderDuty)s->questZone={plan.floor,plan.look,depth_encounter::RealmGuard};
        fillAppearance(s->race,s->appearance,nullptr);
        w.equip(s,false);
        s->appearance.size*=std::clamp(scale*.01f,.50f,3.f);
        s->appearance.appearanceFlags&=~(1<<AppearanceFlagMissionLevel);
        if(duty==Grazing)s->appearance.appearanceFlags&=~((1<<AppearanceFlagSummoned)|(1<<AppearanceFlagTinted));
        auto *walk=new WalkPathBehavior(1.f);
        walk->m_timer=0;
        walk->m_path.push_back(s->position);
        route(*walk,x,y,h,dx,dy);
        if(duty==Citizen)s->m_behavior=walk;
        else {
            auto *orders=new SequentialBehavior;
            orders->m_behaviors.push_back(new CombatBehavior(duty==Grazing?8.f:22.f));
            orders->m_behaviors.push_back(walk);
            s->m_behavior=orders;
        }
        z.m_spawns.push_back(s);
        return s;
    }

    int localRace(int slot)const {
        static constexpr int folk[]={RaceHumanMale,RaceDwarfFemale,RaceGoblinMale,RaceHumanFemale,
            RaceFrogmanFemale,RaceOrcMale,RaceElfFemale,RaceLizardmanMale,RaceDwarfMale,RaceGoblinFemale};
        return folk[dice(key,slot,22)%10];
    }
    void native(int slot,int which,int x,int y,int dx,int dy)const {
        const auto &foe=deep_floors::themes[plan.look].foes[which];
        place(slot,DefenderDuty,foe.race,ClassNone,foe.name,x,y,dx,dy,foe.scale);
    }

    void site(int kind)const {
        if(kind==3) {
            // Leave the lift, the keeper and its battle space to the gate.
            native(32,1,-49,16,0,17);
            native(33,2,49,-16,0,-17);
            return;
        }
        struct Pair {int leader,second; const char *firstName,*secondName;};
        static constexpr Pair guards[]={
            {RaceInsectGuard,RaceHornet,"Brood Guard","Nectar Hornet"},
            {RaceSkeleton,RaceWitch,"Arcade Sentinel","Dust Witch"},
            {RaceBiter,RaceMole,"Bone Gnawer","Fossil Mole"},
            {RaceGoblinMale,RaceGoblinFemale,"Lookout","Redcap Scout"},
            {RaceRockling,RaceBarkBeetle,"Shale Crawler","Flint Beetle"},
            {RaceGnobold,RaceLeafRunner,"Fruit Thief","Briar Runner"}
        };
        const auto &g=guards[kind-4];
        // Match the rotation of the sheltered cache and its approach lanes.
        auto turn=[&](int x,int y) {
            const int n=int((plan.key+unsigned(kind)+unsigned(plan.style))&3u);
            for(int i=0;i<n;++i){int t=x;x=-y;y=t;}
            return XY{x,y};
        };
        const auto a=turn(35,16),b=turn(16,35),c=turn(-16,-32),d=turn(-32,16);
        const auto u=turn(-11,0),v=turn(0,-14);
        place(32,DefenderDuty,g.leader,kind==7?ClassWarrior:ClassNone,g.firstName,a.x,a.y,u.x,u.y);
        place(33,DefenderDuty,g.second,kind==7?ClassRanger:ClassNone,g.secondName,b.x,b.y,v.x,v.y);
        native(34,int(key%3),c.x,c.y,-v.x*2,-v.y*2);
        if((key&4u) || kind==4)native(35,0,d.x,d.y,-u.x,-u.y);
    }

    // Search separate quadrants for a small hunting group and for grazing
    // animals. Banks have their own wildlife, without stranding fish on land.
    bool dry(int x,int y,bool &shore)const {
        int h=0;
        // The bank probe below looks six cells beyond the chosen feet.
        if(std::abs(x)>121 || std::abs(y)>121 || !ground(x,y,h))return false;
        shore=false;
        for(int axis=0;axis<4;++axis) {
            const int dx=axis<2?(axis?1:-1):0,dy=axis>=2?(axis==2?1:-1):0;
            int neighborHeight=0;
            if(!ground(x+dx,y+dy,neighborHeight) || std::abs(neighborHeight-h)>1)return false;
            const auto &f=z.m_fields[(128+y+dy*6)*256+128+x+dx*6];
            const int k=f.m_groundZ+1-f.m_baseZ;
            shore|=f.m_groundZ<=0 || (k>=0 && k<f.m_size && (f.m_blocks[k].type&BlockTypeMask)==BlockWater);
        }
        return true;
    }
    void roam()const {
        static constexpr int fauna[][2]={
            {RaceBunny,RaceSheep},{RaceAlpaca,RaceOwl},{RaceBrownAlpaca,RaceHorse},
            {RaceParrot,RaceTurtle},{RaceAlpaca,RaceCrow},{RaceFrog,RaceSeagull},
            {RaceMole,RaceCrow},{RaceKoala,RaceLumenMoth},{RaceBrownAlpaca,RaceOwl},
            {RaceOwl,RaceBunny}
        };
        static constexpr int banks[]={RaceDuckbill,RaceFrog,RaceTurtle,RaceCrab,RaceSeagull};
        for(int group=0;group<3;++group) {
            if(group==2 && (key&3u)!=0)continue;
            const int corner=(int(key>>30)+group)&3;
            const int sx=corner&1?1:-1,sy=corner&2?1:-1;
            for(int attempt=0;attempt<10;++attempt) {
                const unsigned s=dice(key,group,attempt);
                const int x=sx*(24+int(s%75)),y=sy*(24+int((s>>8)%75));
                bool shore=false;
                if(!dry(x,y,shore))continue;
                if(group==1) {
                    const auto &habitat=z.m_fields[(128+y)*256+128+x];
                    const int race=habitat.temperature<.3f?(shore?RacePenguin:RaceMammothCalf):
                        shore?banks[(s>>18)%5]:habitat.firelands>.2f?RaceCrow:fauna[plan.style][(s>>18)&1];
                    place(68,Grazing,race,ClassNone,"",x,y,-14*sx,0);
                    if((s&0x10000u) && dry(x,y+6*sy,shore))
                        place(69,Grazing,race,ClassNone,"",x,y+6*sy,-11*sx,0);
                } else {
                    const int role=int((s>>18)%3);
                    native(64+group,role,x,y,0,-16*sy);
                    if(!group && role!=2 && dry(x+6*sx,y,shore))
                        native(65,0,x+6*sx,y,0,-14*sy);
                }
                break;
            }
        }
    }
};
}

void residents(World &w,Zone &z,const Plan &plan,int kind,int cx,int cy,int grade) {
    if(!enabled(w) || kind<0 || kind>2)return;
    using namespace realm_life;
    const Colony town(w,z,plan,cx,cy,grade);
    // Keep the trade order paired with the four front halls and four outer
    // shops in RealmHamlets. Each stall owns its own seeded, purchasable stock.
    struct Trade { int job,stock; const char *title; };
    static constexpr Trade shops[]={
        {ClassInnkeeper,settlement::NoShop,"Innkeeper"},{ClassItemVendor,settlement::Grocer,"Grocer"},
        {ClassWeaponVendor,settlement::Weaponsmith,"Smith"},{ClassItemVendor,settlement::Herbalist,"Herbalist"},
        {ClassArmorVendor,settlement::Armourer,"Armourer"},{ClassItemVendor,settlement::Tailor,"Tailor"},
        {ClassItemVendor,StockBakery,"Baker"},{ClassItemVendor,settlement::Jeweller,"Jeweller"}
    };
    const int tier=kind==0?settlement::CityTier:kind==1?settlement::TownTier:settlement::HamletTier;
    static constexpr int climate[]={Native,Native,Savanna,Native,Native,Swamp,DeadLands,Mushroom,Native,Swamp};
    for(int i=0;i<(kind==2?4:8);++i) {
        const auto &t=shops[i];
        const auto r=hamlet_build::parcel(plan,kind,i);
        auto shop=town;
        shop.grade+=r.rise;
        auto *s=shop.place(i,Citizen,town.localRace(i),t.job,wardKinName(town.key,i,true)+" "+t.title,
                           r.X(0,1),r.Y(0,1));
        if(!s)continue;
        s->rotation=float((2-r.turn)*90);
        if(t.stock!=settlement::NoShop)
            stockShop(w,*s,t.stock,tier,climate[plan.style],z.m_fields[128*256+128].temperature<.3f,s->level,dice(town.key,i,71));
    }
    for(int i=0;i<2;++i) {
        const int sign=i?1:-1;
        town.place(8+i,Citizen,town.localRace(8+i),i?ClassTailor:ClassCarpenter,wardKinName(town.key,8+i),
                   14*sign,9*sign,15*sign,0);
        if(kind!=2) {
            const auto r=hamlet_build::parcel(plan,kind,10-i);
            auto hearth=town;
            hearth.grade+=r.rise;
            hearth.place(10+i,Citizen,town.localRace(10+i),i?ClassSmith:ClassTailor,wardKinName(town.key,10+i),
                         r.x,r.y,r.X(0,9)-r.x,r.Y(0,9)-r.y);
        }
        if(kind==0)
            town.place(12+i,Citizen,town.localRace(12+i),ClassCarpenter,wardKinName(town.key,12+i),
                       41*sign,-9*sign,17*sign,0);
        if(kind!=2 || i==0)
            town.place(14+i,Watch,town.localRace(14+i),i?ClassRanger:ClassWarrior,"Road Warden",
                       3*sign,sign*(kind==0?69:36),0,-23*sign);
    }
}

void wilds(World &w,Zone &z,const Plan &plan,int kind,int cx,int cy,int grade) {
    if(!enabled(w) || kind<3 || kind>10)return;
    const realm_life::Colony field(w,z,plan,cx,cy,grade);
    if(kind==10)field.roam();
    else field.site(kind);
}
