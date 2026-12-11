// Guild work that comes home to the town (2.2.5). Included by
// TownGuildHall.cpp inside cube::guild's unnamed namespace.
//
// The fevered relative lies in a real house: the ward's cottage by the
// square, where the town's mender lives, instead of a cot by the hall desk.
// Rescued scouts come home: for three days after a rescue is paid, the two
// of them spend the evening (17:00-24:00) at the town's inn tables. Both are
// runtime actors made only while a traveler is near; nothing is saved but
// the one crew-home record written when the rescue is paid.
struct WardHome { wollay::TownPlan town;int base=10; };
bool wardHome(World &w,int x,int y,WardHome &home) {
    auto *r=w.getRecord(x/2048,y/2048);
    if(!r || r->kind!=Region::Record::SceneryCity || int(r->center[0])!=x || int(r->center[1])!=y)return false;
    home.town=wollay::townPlan(r->seed,x,y,r->radius);
    if(!home.town.compact && home.town.size==wollay::Village)return false;
    home.base=(std::max)(10,int(r->height));
    return true;
}
Point wardSpot(const WardHome &h,wollay::WardPoint p) {
    return Point(Fixed(wollay::wardX(h.town,p))+.5f,Fixed(wollay::wardY(h.town,p))+.5f,Fixed(wollay::wardFloor(h.town,h.base,p)+1));
}
// The cottage (wardHouses: 19,47, 7 x 8): a bed against the back wall and a stool by the door.
bool cottageBeds(World &w,int x,int y,Point &cot,Point &seat) {
    WardHome h;
    if(!wardHome(w,x,y,h))return false;
    cot=wardSpot(h,{15,51});seat=wardSpot(h,{22,45});
    return true;
}
long long crewId(int x,int y,int member) {
    return 0x4352000000000000ll|(static_cast<long long>(unsigned(x/8)&0xfffffu)<<28)|
           (static_cast<long long>(unsigned(y/8)&0xfffffu)<<8)|(member&255);
}
void crewEvening(World &w,int x,int y) {
    struct Home { int read=-1000,day=-1000,contract=0; };
    static std::map<long long,Home> homes;
    auto &known=homes[crewId(x,y,0)];
    if(known.read!=w.m_day) {
        known=Home();known.read=w.m_day;
        int home[2]{};BytesIO data;bool found=false;
        if(w.m_database.readOptional(crewHomeKey(x,y),data,found) && found && data.size()==int(sizeof(home))) {
            data.read(home,sizeof(home));known.day=home[0];known.contract=home[1];
        }
    }
    const int hour=w.m_time/World::MillisecondsPerHour;
    if(w.m_day<known.day || w.m_day>known.day+3 || hour<17)return;
    WardHome h;
    if(!wardHome(w,x,y,h))return;
    // The same two faces the rescue knew (TownGuild.cpp expeditionActor).
    static const char *const names[]={"Ada Larch","Bram Vale","Nira Pike","Dorrin Ash","Orla Reed","Jory Fen"};
    static const int scouts[]={RaceHumanFemale,RaceElfMale,RaceGoblinFemale,RaceDwarfMale,RaceLizardmanFemale,RaceFrogmanMale};
    const unsigned team=wollay::landHash(w.m_generationSeed+known.contract,x,y);
    const wollay::WardPoint seats[]={{40,51},{42,53}};
    for(int member=0;member<2;++member) {
        const long long id=crewId(x,y,1+member);
        if(auto *seated=w.creatureByID(id)){seated->m_entityData.currentAbility=AbilitySit;seated->m_entityData.timeSinceAbility=1200;continue;}
        const unsigned identity=(team%6+(member?3:0))%6;
        Spawn outfit;outfit.race=scouts[identity];outfit.level=1;outfit.classType=member?ClassWarrior:ClassRanger;
        fillAppearance(outfit.race,outfit.appearance,nullptr);w.equip(&outfit,false);
        auto *c=new Creature(id);c->reset();
        auto &d=c->m_entityData;
        d.race=outfit.race;d.classType=outfit.classType;d.appearance=outfit.appearance;d.equipment=outfit.equipment;
        d.level=3;d.hostilityType=HostilityFriendlyNpc;d.questZone={x,y,CrewTag|member};
        const Point seat=wardSpot(h,seats[member]);
        d.position=d.origin=seat;d.position[2]+=Fixed(d.appearance.size[2]*.5f);
        d.spawnSlot={int(seat[0])/256,int(seat[1])/256,-2-static_cast<int>((id^(id>>30))&0x3fffffff)};
        strncpy_s(d.name,names[identity],_TRUNCATE);
        d.hp=c->maxHP();d.currentAbility=AbilitySit;d.timeSinceAbility=1200;
        c->m_despawnDistance=75.f;
        w.m_creatures[id]=c;
    }
}
