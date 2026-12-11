// A hired companion's fireside conversation (2.2.5). Included by
// GameController.cpp inside its unnamed namespace.
//
// The client keeps a small note of the day's travels: how far the traveler
// walked since dawn, how many fights they came out of, what country they woke
// in and what country they sit in now, whether rain caught them. At a fire, a
// companion who talks that night opens a three- or four-turn exchange about
// the most notable of these (or a wonder that was in the sky), the traveler
// answering in their own bubble. Nothing is written to the HUD.
namespace fireside {
struct Travels {
    int day=-1,fights=0,startBiome=-1;
    float walked=0.f,rain=0.f;
    bool fighting=false,hasLast=false;
    // 2.2.39: the countries walked today (night::Country bits), a long stretch below ground, a great
    // beast in the fight, the open sea: what a pet remembers of the day at the fire.
    unsigned countries=0;
    int belowMs=0;
    bool beast=false,sea=false;
    plasma::Vector<3,Fixed> last;
    unsigned long long tick=0;
};
Travels &travels(){static Travels t;return t;}
struct PetDay {
    long long companion=0;
    int race=-1,modifier=0;
    std::string name;
    Travels trail;
};
PetDay &petDay(){static PetDay day;return day;}
void petWitness(World &w,Creature &player,unsigned long long now,int day) {
    auto &record=petDay();
    auto *pet=w.creatureByID(player.m_companionId);
    const auto &item=player.m_entityData.equipment.pet;
    if(!pet || pet->m_entityData.hp<=0 || pet->m_entityData.hostilityType!=HostilityPet ||
       pet->m_entityData.ownerId!=player.m_id || item.category!=ItemCategoryPet || item.id!=pet->m_entityData.race) {
        record=PetDay{};return;
    }
    auto &e=pet->m_entityData;
    std::string name(e.name,strnlen(e.name,sizeof(e.name)));
    if(record.companion!=pet->m_id || record.race!=e.race || record.modifier!=item.modifier ||
       record.name!=name || record.trail.day!=day) {
        record=PetDay{};record.companion=pet->m_id;record.race=e.race;record.modifier=item.modifier;
        record.name=name;record.trail.day=day;
    }
    auto &trip=record.trail;
    if(player.m_entityData.hp<=0 || !w.interactionLine(player.sightPosition(),pet->sightPosition(),14.f)) {
        trip.hasLast=false;trip.fighting=false;return;
    }
    const auto &at=e.position;
    auto *field=w.getField(int(at[0]),int(at[1]));
    if(!field){trip.hasLast=false;trip.fighting=false;return;}
    const bool continuous=trip.hasLast && now>=trip.tick && now-trip.tick<=1800;
    const int elapsed=continuous?int(now-trip.tick):0;
    if(continuous) {
        const float d=plasma::Vector<3,float>(at-trip.last).length();
        if(d<32.f)trip.walked+=d;
    }
    trip.hasLast=true;trip.last=at;trip.tick=now;
    const int x=int(at[0]),y=int(at[1]),z=int(at[2]);
    if(z+12<field->m_groundZ)trip.belowMs+=elapsed;
    else {
        const auto land=wollay::landAt(w.m_generationSeed,x,y,w.m_compactSettlements,w.m_livingGeography);
        const int country=int(night::countryOf(int(land.biome),field->temperature,field->humidity,field->firelands));
        if(country>=0 && country<8)trip.countries|=1u<<country;
        if(!pet->m_ecoCovered)trip.rain=(std::max)(trip.rain,sky::rainfall(sky::at(w.m_generationSeed,w.m_day,w.m_time),w.m_generationSeed,x,y));
    }
    if(player.m_entityData.currentAbility==AbilitySailBoat && w.getBlock(x,y,0,nullptr).blockType()==BlockWater)
        trip.sea=true;
    bool fighting=false;
    for(const auto &entry:w.m_creatures) {
        auto *foe=entry.second;
        if(!foe || foe->m_entityData.hp<=0 || foe->m_entityData.hostilityType!=HostilityEnemy)continue;
        if(!(foe->m_aggro.count(player.m_id) || foe->m_aggro.count(pet->m_id) ||
             foe->m_opponentId==player.m_id || foe->m_opponentId==pet->m_id))continue;
        if(!w.interactionLine(pet->sightPosition(),foe->sightPosition(),56.f))continue;
        fighting=true;
        if(foe->isBoss())trip.beast=true;
    }
    if(fighting && !trip.fighting)++trip.fights;
    trip.fighting=fighting;
}
int biomeAt(World &w,const plasma::Vector<3,Fixed> &p) {
    return int(wollay::landAt(w.m_generationSeed,int(p[0]),int(p[1]),w.m_compactSettlements,w.m_livingGeography).biome);
}
// Called every frame from the fireside block; it samples once a second.
void note(World &w,Creature &player,unsigned long long now) {
    auto &t=travels();
    if(now-t.tick<1000)return;
    t.tick=now;
    const int dawnDay=w.m_time<5*World::MillisecondsPerHour?w.m_day-1:w.m_day;
    const auto &p=player.m_entityData.position;
    petWitness(w,player,now,dawnDay);
    if(t.day!=dawnDay){t=Travels();t.day=dawnDay;t.tick=now;t.startBiome=biomeAt(w,p);}
    if(t.hasLast) {
        const float step=plasma::Vector<3,float>(p-t.last).length();
        if(step<40.f)t.walked+=step; // A teleport or a flight home is not a walk.
    }
    t.last=p;t.hasLast=true;
    // The guest sees a fight as hostiles that hold the traveler in their aggro (as the music does).
    bool fighting=false;
    for(const auto &entry:w.m_creatures) {
        const auto *c=entry.second;
        if(c && c!=&player && c->m_entityData.hp>0 && c->m_entityData.hostilityType==HostilityEnemy && c->m_aggro.count(player.m_id)){fighting=true;break;}
    }
    if(fighting && !t.fighting)++t.fights;
    t.fighting=fighting;
    {
        const int x=int(p[0]),y=int(p[1]),z=int(p[2]);
        if(Field *f=w.getField(x,y)) {
            if(z+12<f->m_groundZ)t.belowMs+=1000;
            else {
                const auto land=wollay::landAt(w.m_generationSeed,x,y,w.m_compactSettlements,w.m_livingGeography);
                const int c=int(night::countryOf(int(land.biome),f->temperature,f->humidity,f->firelands));
                if(c>=0 && c<8)t.countries|=1u<<c;
            }
        }
        if(player.m_entityData.currentAbility==AbilitySailBoat)t.sea=true;
        for(const auto &entry:w.m_creatures) {
            Creature *c=entry.second;
            if(c && c!=&player && c->m_entityData.hostilityType==HostilityEnemy && c->m_entityData.hp>0 &&
               c->m_aggro.count(player.m_id) && c->isBoss()){t.beast=true;break;}
        }
    }
    const auto overhead=sky::at(w.m_generationSeed,w.m_day,w.m_time);
    t.rain=(std::max)(t.rain,sky::rainfall(overhead,w.m_generationSeed,int(p[0]),int(p[1])));
}
struct Turn { bool companion; std::wstring line; };
struct Conversation {
    unsigned long long next=0;
    long long partner=0;
    int night=-2;
    std::vector<Turn> turns;
};
Conversation &conversation() { static Conversation c; return c; }
void reset() {
    travels()=Travels();petDay()=PetDay{};
    conversation()=Conversation();
    campfire::rest()=campfire::Rest();
}
const wchar_t *const countries[]={L"green country",L"grass plains",L"dead lands",L"marsh",L"mushroom country"};
std::vector<Turn> exchange(World &w,const Creature &player,const Creature &partner,int night) {
    const auto &t=travels();
    const unsigned pick=wollay::landHash(unsigned(night),int(partner.m_id&0x7fffffff),0x66697265);
    const auto overhead=sky::at(w.m_generationSeed,w.m_day,w.m_time);
    const int here=biomeAt(w,player.m_entityData.position);
    std::vector<Turn> talk;
    const int up=wonders::now(unsigned(w.m_generationSeed),w.m_day,w.m_time);
    const int lately=up>=0?up:wonders::carried(unsigned(w.m_generationSeed),night-1);
    if(lately>=0 && wonders::global(lately)) {
        const std::wstring name=wonders::name(lately);
        talk.push_back({true,up>=0?L"Look at that. The "+name+L". I've only seen it once before, years ago.":
                               L"Did you see the "+name+L" the other night? I couldn't sleep for it."});
        talk.push_back({false,up>=0?L"I didn't think it was real.":L"I saw it."});
        talk.push_back({true,L"My mother said such nights are when the world remembers what it used to be. Something always changes."});
        if(pick&1)talk.push_back({false,L"Then let's be awake for it."});
        return talk;
    }
    if(overhead.weather==sky::Weather::RedMoon) {
        talk.push_back({true,L"Keep your blade by you. Nothing good walks under a red moon."});
        talk.push_back({false,L"I'll keep the fire high."});
        talk.push_back({true,L"Good. They don't like the light."});
        return talk;
    }
    if(t.fights>=3) {
        talk.push_back({true,std::to_wstring(t.fights)+L" fights since morning. I've had easier days in a mine."});
        talk.push_back({false,L"You held your side."});
        talk.push_back({true,(pick&2)?L"So did you. Let me look at that arm before you sleep.":L"Barely. Tomorrow I'm walking behind you."});
        return talk;
    }
    if(t.startBiome>=0 && here>=0 && here!=t.startBiome && here<5 && t.startBiome<5) {
        talk.push_back({true,std::wstring(L"We woke up in the ")+countries[t.startBiome]+L" and we're sleeping in the "+countries[here]+L". Strange, the way the land turns."});
        talk.push_back({false,L"It changed under our feet all afternoon."});
        talk.push_back({true,here==2?L"I don't like this place. Nothing grows right.":here==3?L"Mind the water. It's deeper than it looks out here.":
            here==1?L"You can see a storm coming a day off out here.":L"It smells like home here. Or what I remember of it."});
        return talk;
    }
    if(t.walked>2400.f) {
        talk.push_back({true,L"We covered a lot of ground today. More than I'd have tried alone."});
        talk.push_back({false,L"My feet agree."});
        talk.push_back({true,(pick&4)?L"Slower tomorrow. The road will still be there.":L"Take your boots off. Trust me."});
        return talk;
    }
    if(t.rain>.4f) {
        talk.push_back({true,L"I'm still wet from that rain. Everything I own is wet."});
        talk.push_back({false,L"The fire will dry it."});
        talk.push_back({true,L"The fire will smoke it. Not the same thing."});
        return talk;
    }
    // Polish pass: an ordinary day does not need talking over every night. With nothing notable
    // behind them, the companion sits quietly on two nights of three.
    if(pick%3u)return talk;
    static constexpr const wchar_t *quiet[][3]={
        {L"Listen to that. Nothing out there but the wind.",L"It's a good sound.",L"It is, until it stops."},
        {L"I'll take the first watch. Sleep if you can.",L"Wake me if anything moves.",L"Everything moves. I'll wake you if it comes closer."},
        {L"The road was kinder than I expected today.",L"Don't say that out loud.",L"Too late."},
        {L"Where do you think we'll be in a week?",L"Somewhere we haven't seen.",L"Good answer."}};
    const auto &q=quiet[pick%4u];
    talk.push_back({true,q[0]});talk.push_back({false,q[1]});talk.push_back({true,q[2]});
    return talk;
}
// 2.2.39: what a pet says by the night fire. index 0 is the day just walked (the most notable
// thing in it), index 1 its longer memory or the bond itself. Nothing remembered, nothing said.
std::wstring petRemark(World &w,const Creature &player,const Item &pet,int night,int index,unsigned salt) {
    const Travels blank;
    const auto &seen=petDay();
    const auto &t=seen.companion==player.m_companionId && seen.trail.day==night?seen.trail:blank;
    std::vector<std::wstring> today,longer;
    const int here=int(night::countryOf(int(wollay::landAt(w.m_generationSeed,int(player.m_entityData.position[0]),
        int(player.m_entityData.position[1]),w.m_compactSettlements,w.m_livingGeography).biome),
        w.terrainTemperature(int(player.m_entityData.position[0]),int(player.m_entityData.position[1]),nullptr),
        w.terrainHumidity(int(player.m_entityData.position[0]),int(player.m_entityData.position[1]),nullptr),
        w.blendedFirelands(int(player.m_entityData.position[0]),int(player.m_entityData.position[1]))));
    if(!player.m_ecoCovered && wonders::global(wonders::now(unsigned(w.m_generationSeed),w.m_day,w.m_time))) today.push_back(L"Look up. The sky is doing something it shouldn't.");
    if(t.beast) today.push_back(L"That huge one today... I was brave, wasn't I? I was a little brave.");
    if(t.belowMs>=120000) today.push_back(L"It was so dark down there. I stayed close to your light.");
    if(t.sea) today.push_back(L"The ground isn't moving any more. I like that about ground.");
    if(t.fights>=3) today.push_back(L"We fought a lot today. I kept count. Mostly.");
    static const wchar_t *lands[8]={L"The meadow smelled of flowers all day.",L"Sand in my coat. Sand everywhere.",
        L"So many noises in the jungle. Now just the fire.",L"My paws still remember the snow.",
        L"All that tall grass. I could still see you the whole way.",L"I didn't like the grey country. It's better here.",
        L"The marsh stuck to my feet. Can I dry them by the fire?",L"The mushroom woods made my nose itch."};
    for(int c=0;c<8;++c) if((t.countries&(1u<<c)) && c!=here && c!=night::Meadow) today.push_back(lands[c]);
    if(t.rain>.4f) today.push_back(L"I'm still damp. Can I sit a bit nearer?");
    if(t.walked>2400.f) today.push_back(L"My legs are tired. The good kind of tired.");
    if(const wchar_t *m=wollay::firesideMemory(pet,salt)) longer.push_back(m);
    if(const wchar_t *b=wollay::bondLine(pet,salt>>3)) longer.push_back(b);
    auto &first=index==0?today:longer;
    auto &second=index==0?longer:today;
    if(!first.empty()) return first[(salt>>5)%unsigned(first.size())];
    // The second remark never repeats the day's notable thing the first already said.
    if(index==0 && !second.empty()) return second[(salt>>5)%unsigned(second.size())];
    (void)night;
    return {};
}
}
