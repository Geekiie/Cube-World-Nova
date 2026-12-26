#include "CampGround.h"
#include "cube/Fieldcraft.h"
#include "cube/KeeperNames.h"
#include "cube/SkillTreeFx.h"
#include "cube/Mycology.h"
#include "cube/GuildContracts.h"
#include "cube/SettlementVoices.h" // patch 731: who is a monarch (MenuRoyal)
#include "cube/TravelCamp.h"
#include "cube/LootLedger.h"
#include "cube/GuildSurveyFinds.h"
#include "cube/CelestialFarewell.h"
#include "cube/SoundIds.h"
#include "cube/TownGuildGoods.h"
#include "cube/WollayDungeonState.h"
#include "cube/TownDepths.h"
#include "DepthRun.h"
#include "cube/TravelerIdentity.h"
#include "cube/WorldBlocks.h"
#include "cube/Creature.h"
#include "cube/Spawn.h"
#include "cube/CreatureIds.h"
#include "cube/RaceIds.h"
#include "cube/CreatureRarity.h"
#include "cube/MonsterState.h"
#include "cube/WollayLands.h"
#include "cube/OrganicTown.h"
#include "Nova.h"
#include "cube/WollayDifficulty.h"
#include "cube/WollayEcology.h"
#include "cube/RedWatch.h"
#include "cube/CombatBehavior.h"
#include "cube/WalkPathBehavior.h"
#include "cube/CompanionBehavior.h"
#include "cube/SequentialBehavior.h"
#include "cube/Serializer.h"
#include "cube/Interaction.h"
#include <algorithm>
#include <map>
#include <tuple>
#include <cstring>
#include <cstdlib>
#include <limits>

#include "MoonGoods.h"
#include "GuildParty.h"
#include <functional>
namespace cube { namespace guild {
static std::string jobParty(const Job &,int);
static bool readParty(World &,const std::string &,party::Roster &);
namespace {
std::string bookKey(const Creature &p){return traveler::key("nova/guild/v1/",p.m_legacySeal.data());}
std::string claimKey(long long id){return "nova/guild/company/"+std::to_string(id);}
std::string receiptKey(const Creature &p,const Job &j,int desk){
    return bookKey(p)+"/"+std::to_string(j.x)+"_"+std::to_string(j.y)+"/"+std::to_string(j.day)+"/"+std::to_string(desk);
}
// Bits 0..2 already track survey and rescue progress in v1 guild books.
constexpr int ThemeShift=3, PreviousMaterialShift=8;
int contractTheme(const Job &j){return ((j.flags>>ThemeShift)&7)-1;}
bool galleryJob(int kind){return kind==Survey || kind==Rescue || kind==Delve || kind==Remedy;}
bool migrateContract(World &w,Job &j) {
    // A rejoining player may be regions away when the guild book first
    // opens. Recheck carried destinations when their town streams in.
    if(j.progress<j.needed && contractTheme(j)>=0 &&
       (galleryJob(j.kind) || (j.kind==Supply && mineSpecimen(j.subject)>=0))) {
        const int count=town_depths::floorCount(w,j.x,j.y);
        if(count>0) {
            const int target=std::clamp(j.floor,0,count-1);
            const int theme=town_depths::floorTheme(w,j.x,j.y,target);
            if(theme>=0 && theme<GalleryThemeCount && (target!=j.floor || theme!=contractTheme(j))) {
                j.floor=target;
                j.flags=(j.flags&~(7<<ThemeShift))|((theme+1)<<ThemeShift);
                if(j.kind==Survey)j.flags&=~1;
                if(j.kind==Remedy && feverHerb(theme) && j.subject!=feverHerb(theme)) {
                    if(!(j.flags>>PreviousMaterialShift))j.flags|=j.subject<<PreviousMaterialShift;
                    j.subject=feverHerb(theme);
                }
                return true;
            }
        }
    }
    // Honor the small pile already requested in old books as well as the actual local herb.
    if(j.kind==Remedy && contractTheme(j)>=0 && j.progress<j.needed) {
        if(w.m_livingGeography && familyHealth(w,j.x,j.y)==0) {
            const char waiting=1;
            w.m_database.write("nova/guild/fever/"+std::to_string(j.x)+"_"+std::to_string(j.y),&waiting,1);
        }
        const int herb=feverHerb(contractTheme(j));
        if(herb && herb!=j.subject) {
            if(!(j.flags>>PreviousMaterialShift))j.flags|=j.subject<<PreviousMaterialShift;
            j.subject=herb;
            return true;
        }
    }
    if(!galleryJob(j.kind) || contractTheme(j)>=0 || j.progress>=j.needed)return false;
    const int count=town_depths::floorCount(w,j.x,j.y);
    if(count<=0)return false; // Resume when this town's layout is available.
    int target=std::clamp(j.floor,0,count-1);
    int theme=town_depths::floorTheme(w,j.x,j.y,target);
    if(theme<0 || theme>=GalleryThemeCount)return false;
    if((j.kind==Delve || j.kind==Remedy) && j.subject>=galleryMaterial(0,0) && j.subject<FirstGather+GatherCount){
        const int original=j.subject-galleryMaterial(0,0), originalTheme=original/2;
        if(theme!=originalTheme){
            const int priorTarget=target;
            int bestDistance=count;
            for(int f=0;f<count;++f){
                const int distance=std::abs(f-priorTarget);
                if(distance<bestDistance && town_depths::floorTheme(w,j.x,j.y,f)==originalTheme){
                    target=f;theme=originalTheme;bestDistance=distance;
                }
            }
            if(theme!=originalTheme){
                // Honor old stock as well as the replacement that now grows in this town.
                j.flags|=j.subject<<PreviousMaterialShift;
                j.subject=galleryMaterial(theme,original%2);
            }
        }
    }
    if(j.kind==Survey)j.flags&=~1;
    j.floor=target;
    j.flags|=(theme+1)<<ThemeShift;
    return true;
}
bool write(World &w,const Creature &p,const Book &b) {
    return w.m_database.write(bookKey(p),reinterpret_cast<const char*>(&b),sizeof(b));
}
bool read(World &w,const Creature &p,Book &b){
    auto key=bookKey(p);BytesIO bytes;bool found=false;
    if(key.empty() || !w.m_database.readOptional(key,bytes,found))return false;
    if(!found)return true;
    if(bytes.size()!=sizeof(b))return false;
    std::memcpy(&b,bytes.data(),sizeof(b));
    if(b.version!=1 || b.marks<0)return false;
    bool changed=false;
    for(auto &j:b.jobs)if(migrateContract(w,j))changed=true;
    return !changed || write(w,p,b);
}
bool record(World &w,const Creature &p,const Book &b,const std::string &other) {
    BytesIO ledger,claim;ledger.write(&b,sizeof(b));claim.write(p.m_legacySeal.data(),p.m_legacySeal.size());
    return w.m_database.writePair(bookKey(p),ledger,other,claim);
}
std::string civicKey(int x,int y) {
    return "nova/guild/common-roll/"+std::to_string(x)+"_"+std::to_string(y);
}
bool readRoll(World &w,int x,int y,CivicRoll &roll) {
    BytesIO data; bool found=false;
    if (!w.m_database.readOptional(civicKey(x,y),data,found)) return false;
    if (!found) return true;
    if (data.size()!=sizeof(roll)) return false;
    std::memcpy(&roll,data.data(),sizeof(roll));
    if (roll.version!=1 || roll.orders[Vacant]) return false;
    for (int i=Cull;i<=Remedy;++i) if(roll.orders[i]<0 || roll.orders[i]>12) return false;
    return true;
}
// A hall whose roll holds two dozen finished orders has seen its town's
// troubles answered. Its desks still post, but only on about one day in three,
// and the clerks point travellers on toward the harder country.
constexpr int SettledOrders=24;
bool settled(World &w,int x,int y) {
    if(!w.m_livingGeography) return false;
    CivicRoll roll;
    if(!readRoll(w,x,y,roll)) return false;
    int total=0;
    for(int i=Cull;i<=Remedy;++i) total+=roll.orders[i];
    return total>=SettledOrders;
}
#include "GuildExpeditionRoll.inl"
// Town growth. The hall's tier still comes from the finished orders on the
// town's civic roll, but the work a town needs before it grows is weighted by
// its country and circumstances: hard land (dead lands, fen, mushroom wood)
// asks more of it, wealth (a seat or wholesale market, a fertile trade land,
// freight that has really arrived or left, a road the watch has made safe)
// asks less, and a dangerous frontier only grows once the hall has hunted its
// threats. While raiders hold the fields or the red watch is at the gate the
// hall does not grow at all. A reached tier is kept under its own key, so no
// hall ever shrinks; a roll written before this record existed keeps the tier
// it was showing.
std::string growthKey(int x,int y) { return "nova/guild/growth/v1/"+std::to_string(x)+"_"+std::to_string(y); }
bool readReached(World &w,int x,int y,int &tier,bool &present) {
    BytesIO data;present=false;tier=0;
    if(!w.m_database.readOptional(growthKey(x,y),data,present))return false;
    if(!present)return true;
    if(data.size()!=1)return false;
    tier=std::clamp(int(static_cast<unsigned char>(data.data()[0])),0,3);
    return true;
}
int freightLoads(World &w,int x,int y) {
    const auto cell=std::to_string(x/2048)+"_"+std::to_string(y/2048);
    int loads=0;BytesIO data;bool found=false;
    // CityBook {version,lots,...} at a seat; DepotBook {...,issued at word 7,...} at a market.
    if(w.m_database.readOptional("nova/regional-freight/v1/arrivals/"+cell,data,found) && found && data.size()==16)
        loads+=(std::max)(0,reinterpret_cast<const int*>(data.data())[1]);
    BytesIO depot;found=false;
    if(w.m_database.readOptional("nova/regional-freight/v1/dispatch/"+cell,depot,found) && found && depot.size()==40)
        loads+=(std::max)(0,reinterpret_cast<const int*>(depot.data())[7]);
    return loads;
}
int growthTier(World &w,int x,int y,const CivicRoll &roll,bool &held) {
    held=false;
    int trades=0,total=0;
    for(int i=Cull;i<=Remedy;++i){if(roll.orders[i])++trades;total+=roll.orders[i];}
    if(!trades)return 0;
    const auto land=wollay::landAt(w.m_generationSeed,x,y,true,true);
    const int harsh=land.biome==wollay::DeadLands?2:(land.biome==wollay::Swamp || land.biome==wollay::Mushroom)?1:0;
    int wealth=land.biome==wollay::Savanna?1:0;
    const auto *record=w.getRecord(x/2048,y/2048);
    if(record && record->kind==Region::Record::SceneryCity && int(record->center[0])==x && int(record->center[1])==y) {
        const auto plan=wollay::townPlan(record->seed,x,y,record->radius);
        if(plan.size==wollay::Capital || plan.size==wollay::TradingVillage)++wealth;
        const int watch=redwatch::news(w,plan);
        if(watch==1)held=true;
        if(watch==2)++wealth;
    }
    const int loads=freightLoads(w,x,y);
    wealth+=loads>=12?2:loads>=4?1:0;
    const int relieved=ecology::settlementRelief(w,x,y);
    if(relieved>=0 && w.m_day-relieved<=14)++wealth;
    if(ecology::settlementThreat(w,x,y)>=0)held=true;
    wealth=(std::min)(wealth,3);
    const int level=wollay::encounterLevel(w.m_generationSeed,x,y,0,true,true);
    const bool frontier=level>=25,wild=level>=61;
    const int second=std::clamp(3+harsh-wealth,2,6),third=std::clamp(8+2*harsh-wealth,5,14);
    if(trades>=4 && total>=third && (!frontier || roll.orders[Cull]>=2))return 3;
    if(trades>=2 && total>=second && (!wild || roll.orders[Cull]>=1))return 2;
    return 1;
}
int grownView(World &w,int x,int y,const CivicRoll &roll,int reached) {
    bool held=false;
    int tier=growthTier(w,x,y,roll,held);
    if(held)tier=(std::min)(tier,reached);
    return (std::max)(tier,reached)|(roll.view()&~3);
}
bool emptyRoll(const CivicRoll &roll) {
    for(int i=Cull;i<=Remedy;++i)if(roll.orders[i])return false;
    return true;
}
std::string familyKey(int x,int y) {
    return "nova/guild/fever/"+std::to_string(x)+"_"+std::to_string(y);
}
// Patch 739: coin for (or from) the traveler's own purse, which their own game keeps (GuildBoardView.inl
// purseCoin). Copper, never the old points.
void coinPassage(World &w,Creature &p,int words,int copper,ServerUpdates &out,int note=0) {
    if(copper<=0)return;
    ServerUpdates::ScarPassage e{};e.player=p.m_id;e.worldSeed=w.getSeed();e.reply=Reply+words;
    e.anchor=copper;e.layer=note;
    out.scarPassages.push_back(e);
}
static int settle(World &w,Creature &p,Book &b,const Job &j,ServerUpdates &out,const std::function<bool()> &close) {
    if (!w.m_livingGeography)
        return w.m_database.writeAtomically([&]{return close() && write(w,p,b);})?Paid:0;
    if (j.kind<Cull || j.kind>Remedy) return 0;
    CivicRoll roll;
    if (!readRoll(w,j.x,j.y,roll)) return 0;
    int reached=0;bool grown=false;
    if (!readReached(w,j.x,j.y,reached,grown)) return 0;
    if (!grown) reached=emptyRoll(roll)?0:(roll.view()&3);
    int prior=grownView(w,j.x,j.y,roll,reached);
    roll.orders[j.kind]=(std::min)(12,1+roll.orders[j.kind]);
    BytesIO personal,shared;
    personal.write(&b,sizeof b); shared.write(&roll,sizeof roll);
    if(!w.m_database.writeAtomically([&] {
        if(!close() || !w.m_database.write(bookKey(p),personal) || !w.m_database.write(civicKey(j.x,j.y),shared))return false;
        if(!appendReturn(w,p,j))return false;
        if(j.kind==Rescue) {
            // The scouts come home and spend the next evenings at the town's inn (GuildHomes.inl).
            const int home[]={w.m_day,j.day};
            return w.m_database.write(crewHomeKey(j.x,j.y),reinterpret_cast<const char*>(home),sizeof(home));
        }
        if(j.kind!=Remedy)return true;
        const char recovered=2;
        const auto family=familyKey(j.x,j.y);
        if(!w.m_database.write(family,&recovered,1))return false;
        // A migrated order can honor an older non-botanical delivery. Only keep
        // a plant name when every measure had to be the local botanical.
        if((j.flags>>PreviousMaterialShift) || contractTheme(j)<0 ||
           j.subject!=feverHerb(contractTheme(j)))return true;
        const char pressedLeaf=char(contractTheme(j)+1);
        return w.m_database.write(family+"/pressed-leaf",&pressedLeaf,1);
    })) return 0;
    int next=grownView(w,j.x,j.y,roll,reached);
    if (!grown || (next&3)>reached) {
        const char tier=char(next&3);
        w.m_database.write(growthKey(j.x,j.y),&tier,1);
    }
    if (next!=prior) {
        dressHall(w,j.x,j.y,next,out);
        for (auto &entry:w.m_creatures) {
            auto *npc=entry.second;
            if (!npc || !actor(npc->m_entityData.questZone[2])) continue;
            auto &q=npc->m_entityData.questZone;
            if(!dispatchRaven(q[2]) && q[0]==j.x && q[1]==j.y) q[2]=Actor|(next<<8)|(q[2]&255);
        }
        if(j.kind==Rescue && (j.flags&OuterRefuge))return ReturnedCrew;
        if(j.kind==Remedy)return FamilyThanks;
        if((next&3)==3 && (prior&3)<3) return PaidSeat;
        if ((next^prior)&Watch) return PaidWatch;
        if ((next^prior)&Stores) return PaidStores;
        if ((next^prior)&Aid) return PaidAid;
        if ((next^prior)&Maps) return PaidMaps;
    }
    if(j.kind==Rescue && (j.flags&OuterRefuge))return ReturnedCrew;
    return j.kind==Remedy?FamilyThanks:Paid;
}
// The finished job is struck from the book and the hall's rolls, and its reward goes into the traveler's purse.
int pay(World &w,Creature &p,Book &b,const Job &j,ServerUpdates &out,const std::function<bool()> &close) {
    const int result=settle(w,p,b,j,out,close);
    if(result)coinPassage(w,p,CoinPaid,coin(j.reward),out);
    return result;
}
bool reserved(World &w,const std::string &key) {
    BytesIO b;bool found=false;return !w.m_database.readOptional(key,b,found)||found;
}
bool hiring(int role){return role==Guard || role==Scout;}
int slot(int role){return role==Messenger?4:role-Warden;}
// The trophy quarries (TownGuildGoods creatures[]) that really live above
// ground within about a kilometre of a town, as a bit mask. It applies the
// habitat rules of World::randomCreatureRace and wollay::regionalAnimal, and
// adds the region monsters recorded in the town's and neighbouring squares.
// Slimes, gnolls, frighteners and the encounter beasts (oracle, hart, moth)
// have no surface wild habitat; only a region monster can make them present.
// 2.2.11: want >= 0 also reports the first sampled place where that quarry lives (*spotX, *spotY;
// a region monster's square centre), which the guild journal marks on the map for a bounty.
unsigned quarryNear(World &w,int cx,int cy,int want=-1,int *spotX=nullptr,int *spotY=nullptr){
    enum{Wolf,Bat,Hornet,GreenSlime,BlueSlime,Skeleton,Rockling,Crab,Frightener,Gnoll,Ogre,BarkBeetle,
         FireBeetle,Spitter,Crocodile,Zombie,Golem,Lich,Mammoth,EmberGolem};
    static constexpr int compass[8][2]={{1,0},{1,1},{0,1},{-1,1},{-1,0},{-1,-1},{0,-1},{1,-1}};
    unsigned found=0;int px=cx,py=cy;bool spotted=false;
    auto add=[&](int i){
        found|=1u<<i;
        if(i==want && !spotted){spotted=true;if(spotX)*spotX=px;if(spotY)*spotY=py;}
    };
    for(int ring:{420,900})for(const auto &d:compass){
        const int reach=d[0] && d[1]?ring*7/10:ring,x=cx+d[0]*reach,y=cy+d[1]*reach;
        px=x;py=y;
        const float z=w.terrainHeight(x,y,nullptr);
        if(z<0.f)continue;
        const float t=w.blendedTemperature(x,y),wet=w.blendedHumidity(x,y),fire=w.blendedFirelands(x,y);
        if(z>=4.f && fire<=.4f) {
            const auto biome=wollay::landAt(w.m_generationSeed,x,y,w.m_compactSettlements,w.m_livingGeography).biome;
            if(biome==wollay::DeadLands){add(Skeleton);add(Zombie);add(Bat);}
            if(biome==wollay::Swamp){add(Crocodile);add(Spitter);}
            if(biome==wollay::Mushroom){add(Hornet);add(BarkBeetle);}
        }
        if(fire>.1f){add(FireBeetle);add(EmberGolem);continue;}
        add(Ogre);
        if(w.vegetationDensity(x,y,nullptr)>.3f)add(Rockling);
        if(z<4.f){add(Crab);add(Spitter);}
        else if(t>=.2f && t<.8f){add(Wolf);add(Hornet);add(BarkBeetle);}
        else if(t>=.8f && wet<.2f){add(BarkBeetle);add(FireBeetle);}
        else if(t>=.6f && wet>=.6f){add(Crocodile);add(BarkBeetle);}
        else if(t<.2f)add(Wolf);
    }
    for(int i=-1;i<=1;++i)for(int j=-1;j<=1;++j){
        const auto *square=w.getRecord(cx/2048+i,cy/2048+j);
        const int part=square && square->monster.race!=MonsterState::NoRace?trophyForRace(square->monster.race):-1;
        px=(cx/2048+i)*2048+1024;py=(cy/2048+j)*2048+1024;
        if(part>=FirstTrophy)add(part-FirstTrophy);
    }
    return found;
}
// One present quarry as a trophy index (-1 if none). Ordinary work asks for a
// common or uncommon animal; hard work for a rare or very rare one when the
// country has it, else for a common one in larger numbers.
int presentQuarry(unsigned found,unsigned roll,bool hard){
    int pool[TrophyCount];int n=0;
    for(int pass=hard?0:1;pass<2 && !n;++pass)for(int i=0;i<TrophyCount;++i){
        const bool rare=rarity::ofRace(trophyRace(i))>=rarity::Rare;
        if((found>>i&1u) && rare==(pass==0))pool[n++]=i;
    }
    return n?pool[roll%unsigned(n)]:-1;
}
// Rare quarry is asked for in pairs, very rare singly.
int quarryCount(int index,int otherwise){
    const auto tier=rarity::ofRace(trophyRace(index));
    return tier>=rarity::VeryRare?1:tier>=rarity::Rare?2:otherwise;
}
Job offerAt(World &w,int townX,int townY,int role,bool *hardOut=nullptr){
    Job j;j.x=townX;j.y=townY;j.day=w.m_day;
    unsigned day=wollay::landHash(unsigned(w.m_generationSeed)+unsigned(j.day),j.x,j.y);
    unsigned h=wollay::landHash(day,role,0x53);bool hard=(h%13)==0;
    struct Report { bool &hard; bool *out; ~Report(){ if(out)*out=hard; } } report{hard,hardOut};
    if(role==Messenger && day%4==0)return j;
    // Reserve the herbalist's paper for an entry-level delve, even in a settled hall.
    // The survey desk also needs a real fallback when no outdoor expedition fits.
    if(role==Herbalist)hard=false;
    if(role!=Herbalist && role!=Cartographer && w.m_livingGeography && (h>>3)%3u && settled(w,j.x,j.y))return j;
    int theme=-1;
    const bool commission = w.m_livingGeography && hard && role == Factor;
    if(role==Herbalist || role==Cartographer || role==Messenger || commission){
        const int count=town_depths::reachableFloors(w,j.x,j.y);
        if(count<1)return j;
        j.floor=role==Herbalist ? 0 : commission ? count-1 : int((h>>8)%unsigned(count));
        theme=town_depths::floorTheme(w,j.x,j.y,j.floor);
        if(theme<0 || theme>=GalleryThemeCount)return j;
        j.flags=(theme+1)<<ThemeShift;
    }
    j.needed=hard?8:2+int((h>>14)%3);
    j.reward=hard?19:4+int((h>>20)%6);
    switch(role){
        case Warden:{
            // Only an animal that lives within reach of this town is posted.
            const int quarry=presentQuarry(quarryNear(w,j.x,j.y),h>>16,hard);
            if(quarry<0)return Job{};
            j.kind=Cull;j.subject=quarry;j.needed=quarryCount(quarry,j.needed);
            break;
        }
        case Factor:
            j.kind=Supply;
            if (commission) {
                // Horns, striking wings, hooks and grown plates come from
                // the aggressive members of each floor's own population.
                // The floor's tenth animal (colossus, saurian, wight...) is rare
                // or very rare and may be absent; 4, 6 and 8 belong to that
                // theme's own patrol bands (cavern_bands::occupants).
                static constexpr int quarry[]={4,6,8};
                const int species=theme*10+quarry[(h>>8)%3u];
                j.subject=FirstMineSpecimen+species;
                j.needed=1+int((h>>17)&1u);
                j.reward=17+2*j.needed+(std::min)(12,j.floor);
            } else if(w.m_livingGeography && !hard && (h>>22)%5==0) {
                j.subject=CrewSupper;j.needed=2+int((h>>17)&1u);j.reward=4+j.needed*2;
            } else {
                const int trophy=hard?presentQuarry(quarryNear(w,j.x,j.y),h>>8,true):-1;
                if(hard && trophy<0){hard=false;j.reward=4+int((h>>20)%6);}
                j.subject=hard?FirstTrophy+trophy:FirstGather+int((h>>8)%SurfaceGatherCount);
                // 2.2.3 loot thinning: a wild stand is two sprigs in one zone of three, and a
                // trophy falls every kill only while it is wanted. Ordinary orders ask 2-3
                // sprigs; hard ones five trophies, or two from the great beasts (16 and up).
                if(hard) j.needed=quarryCount(trophy,5);
                else j.needed=2+int((h>>14)&1u);
            }
            break;
        case Herbalist:
            j.kind=Delve;j.subject=galleryMaterial(theme,int((h>>18)&1));
            // A floor now holds two of each mine material (regrowing every five minutes).
            j.needed=hard?4:2+int((h>>14)&1u);
            break;
        case Cartographer:j.kind=Survey;j.needed=1;j.reward+=3;break;
        case Messenger:
            j.kind=(day&1)?Rescue:Remedy;j.needed=j.kind==Rescue?1:2;j.reward+=5;
            if(j.kind==Rescue && w.m_livingGeography) {
                j.flags|=OuterRefuge|scoutWound((h>>12)&1u?3:0);
                j.reward+=4+j.floor*2;
            }
            if(j.kind==Remedy && w.m_livingGeography && familyHealth(w,j.x,j.y)==2) {j.kind=Vacant;break;}
            j.subject=j.kind==Remedy?feverHerb(theme):galleryMaterial(theme,int((h>>19)&1));break;
    }
    return j;
}
Job offer(World &w,Creature &npc,int role){
    const auto &q=npc.m_entityData.questZone;
    return offerAt(w,q[0],q[1],role);
}
bool confirm(World &w,Creature &p,long long id){
    bool yes=p.m_guildQuote==id && w.m_clock>=p.m_guildQuoteAt && w.m_clock-p.m_guildQuoteAt<=45000;
    p.m_guildQuote=yes?0:id;p.m_guildQuoteAt=w.m_clock;return yes;
}
bool materials(const Job &j){return j.kind==Supply || j.kind==Delve || j.kind==Remedy;}
void travel(World &w,Creature &owner,Creature &c) {
    c.m_entityData.ownerId=owner.m_id;c.m_entityData.hostilityType=HostilityPet;
    c.m_entityData.spawnSlot={-1,-1,-1};c.m_entityData.questZone={0,0,0};
    c.m_schedule.clear();
    delete c.m_behavior;
    auto *behavior=new SequentialBehavior;
    behavior->m_behaviors.push_back(new CombatBehavior(20.f));
    behavior->m_behaviors.push_back(new CompanionBehavior(owner.m_id));
    c.m_behavior=behavior;c.m_entityData.hp=c.maxHP();
}
// Keep the same body and issued equipment when a contracted resident rejoins.
// The world journal writes these fixed native records alongside the hiring ledger.
struct Uniform {
    int version=1,race=0,summonAppearance=0,skills=0,summons=0;
    unsigned char vocation=0,specialization=0;
    Creature::Appearance appearance;
    Equipment equipment;
    Creature::StatMultipliers multipliers;
};
bool saveUniform(World &w,long long id,const Creature &recruit) {
    const auto &body=recruit.m_entityData;
    Uniform issue;
    issue.race=body.race;issue.vocation=body.classType;issue.specialization=body.specialization;
    issue.appearance=body.appearance;issue.equipment=body.equipment;issue.multipliers=body.multipliers;
    issue.summonAppearance=recruit.m_summonAppearanceMode;
    issue.skills=int(recruit.m_specialSkills.size());issue.summons=int(recruit.m_summonRaces.size());
    BytesIO bytes;bytes.write(&issue,sizeof(issue));
    if(issue.skills)bytes.write(recruit.m_specialSkills.data(),issue.skills*int(sizeof(int)));
    if(issue.summons)bytes.write(recruit.m_summonRaces.data(),issue.summons*int(sizeof(int)));
    return w.m_database.write(claimKey(id)+"/uniform-v1",bytes);
}
bool loadUniform(World &w,long long id,Spawn &outfit,bool &found) {
    BytesIO bytes;
    if(!w.m_database.readOptional(claimKey(id)+"/uniform-v1",bytes,found))return false;
    if(!found)return true;
    Uniform issue;
    if(bytes.size()<int(sizeof(issue)))return false;
    bytes.read(&issue,sizeof(issue));
    if(issue.version!=1 || !(issue.appearance.size[2]>0 && issue.appearance.size[2]<12.f))return false;
    const int available=bytes.size()-int(sizeof(issue));
    if(issue.skills<0 || issue.summons<0 || (static_cast<long long>(issue.skills)+issue.summons)*sizeof(int)!=available)return false;
    outfit.specialSkills.resize(issue.skills);outfit.summonRaces.resize(issue.summons);
    if(issue.skills)bytes.read(outfit.specialSkills.data(),issue.skills*int(sizeof(int)));
    if(issue.summons)bytes.read(outfit.summonRaces.data(),issue.summons*int(sizeof(int)));
    outfit.summonAppearanceMode=issue.summonAppearance;
    outfit.race=issue.race;outfit.classType=issue.vocation;outfit.specialization=issue.specialization;
    outfit.appearance=issue.appearance;outfit.equipment=issue.equipment;outfit.multipliers=issue.multipliers;
    return true;
}
bool companyStanding(World &w,const Creature &owner,const plasma::Vector<3,float> &size,Point &result) {
    const auto &body=owner.m_entityData;
    const int floor=toBlock(body.position[2]-Fixed(body.appearance.size[2]*.5f)+.1f);
    constexpr int pads[][2]={{-3,0},{0,-3},{3,0},{0,3},{-2,-2},{2,-2},{2,2},{-2,2}};
    const int first=int((unsigned(owner.m_id)^unsigned(int(body.position[0])))%8);
    for(int i=0;i<8;++i) {
        const auto &p=pads[(first+i)%8];
        const int x=int(body.position[0])+p[0],y=int(body.position[1])+p[1];
        auto *z=w.zone(x/256,y/256);
        if(!z)continue;
        for(int oz:{0,-1,1,-2}) {
            const int h=floor+oz;
            if(!w.getBlock(x,y,h-1,z).isSolid() || w.getBlock(x,y,h,z).blockType()!=BlockAir)continue;
            Point feet{Fixed(x)+.5f,Fixed(y)+.5f,Fixed(h)+.05f};
            Point center=feet;center[2]+=Fixed(size[2]*.5f);
            if(w.isBlocked(center,size,true) || !w.inRange(body.position,center,true,6.f))continue;
            bool occupied=false;
            for(const auto &entry:w.m_creatures){
                const auto *neighbor=entry.second;
                if(neighbor && neighbor->m_entityData.hp>0 && withinReach(neighbor->m_entityData.position,center,1.65f)){
                    occupied=true;break;
                }
            }
            if(!occupied){result=center;return true;}
        }
    }
    return false;
}
// Patch 725 (the player, of the scout's "Speak again to hire me": "I told you not to have any kind of interaction
// this way where I just have to talk to the npc again ... It's supposed to give me a pop-up where I can
// accept or whatever and pay her for the thing"): speaking to a guard or scout for hire only ever names the
// fee. The traveler's own screen then offers "Hire for 70 copper" and "Not now" (GuildMenuView.inl), and the
// hire is made by that answer (MenuHire), never by speaking twice. Patch 739: the fee is coin from the
// traveler's purse; their own screen only offers the hire when they carry enough.
void hire(World &w,Creature &p,Creature &npc,int role,Book &b,ServerUpdates &out,bool agreed=false){
    Job cost;cost.needed=npc.m_entityData.level;cost.reward=5+2*cost.needed+(role==Scout?2:0);
    if(w.m_livingGeography) {
        const auto &town=npc.m_entityData.questZone;
        cost.kind=role;
        cost.reward+=int(wollay::landHash(w.m_generationSeed,town[0]+role,town[1])%4u);
    }
    const int supplies=(npc.m_entityData.questZone[2]>>8)&63;
    if (supplies&Stores) cost.reward=(std::max)(1,cost.reward-(1+(supplies&3)));
    if(b.hired){say(w,p,npc.m_id,Employed,cost,out);return;}
    if(onPayroll(w,npc.m_id)){say(w,p,npc.m_id,Busy,cost,out);return;}
    if(!agreed){say(w,p,npc.m_id,Quote,cost,out);return;}
    b.hired=npc.m_id;b.level=cost.needed;b.role=role;
    b.hireX=npc.m_entityData.questZone[0];b.hireY=npc.m_entityData.questZone[1];
    const auto claim=claimKey(b.hired);
    if(!w.m_database.writeAtomically([&] {
        return write(w,p,b) && w.m_database.write(claim,reinterpret_cast<const char*>(p.m_legacySeal.data()),int(p.m_legacySeal.size())) &&
               saveUniform(w,b.hired,npc);
    }))return;
    p.m_paidGuildCompanion=b.hired;
    travel(w,p,npc);p.m_guildActive=1;say(w,p,npc.m_id,Joined,cost,out);
    coinPassage(w,p,CoinCharged,coin(cost.reward),out);
}
// Patch 725 (the player: "give me a way to disband/remove party members when I'm back at the guild if I don't want
// them anymore"): the hall strikes the hired hand from the traveler's book. The contract and its uniform
// record go, the companion leaves like a pet set down, and their place at their own hall is free again.
void dismiss(World &w,Creature &p,long long voice,const Job &about,ServerUpdates &out) {
    Book b;if(!read(w,p,b) || !b.hired)return;
    const long long id=b.hired;
    b.hired=0;b.level=0;b.role=0;b.hireX=0;b.hireY=0;
    if(!w.m_database.writeAtomically([&]{return write(w,p,b) && w.m_database.erase(claimKey(id));}))return;
    w.m_database.erase(claimKey(id)+"/uniform-v1");
    p.m_paidGuildCompanion=0;
    if(auto *c=w.creatureByID(id))w.releaseUnwornPet(*c);
    say(w,p,voice,Parted,about,out);
}
void restoreHire(World &w,Creature &p,const Book &b) {
    p.m_paidGuildCompanion=contractedId(b.hired) && hiring(b.role) && b.level>0 ? b.hired : 0;
    if(!p.m_paidGuildCompanion)return;
    auto *c=w.creatureByID(b.hired);
    if(!c){
        Spawn s;
        bool found=false;
        if(!loadUniform(w,b.hired,s,found))return;
        if(!found)gear(w,s,b.role,b.level);
        if(w.m_livingGeography)localName(s,b.hireX,b.hireY,b.role,w.m_generationSeed);
        else if(found)s.setName(b.role==Scout?"Linn Grey":"Dag Flint");
        Point standing;
        if(!companyStanding(w,p,s.appearance.size,standing))return;
        c=new Creature(b.hired);c->reset();
        auto &d=c->m_entityData;d.level=b.level;d.race=s.race;d.appearance=s.appearance;d.equipment=s.equipment;
        d.multipliers=s.multipliers;d.specialization=s.specialization;d.classType=s.classType;
        strncpy_s(d.name,s.name,_TRUNCATE);d.position=standing;
        c->m_specialSkills=s.specialSkills;c->m_summonRaces=s.summonRaces;c->m_summonAppearanceMode=s.summonAppearanceMode;
        if(!found && !saveUniform(w,b.hired,*c)){delete c;return;}
        w.m_creatures[b.hired]=c;travel(w,p,*c);
    }else if(c->m_entityData.hp>0){
        if(c->m_entityData.ownerId!=p.m_id || c->m_entityData.hostilityType!=HostilityPet)travel(w,p,*c);
        if(!withinReach(c->m_entityData.position,p.m_entityData.position,85)){
            Point standing;
            if(companyStanding(w,p,c->m_entityData.appearance.size,standing)){
                c->clearPath();c->m_entityData.position=standing;c->m_entityData.velocity={0,0,0};
            }
        }
    }
}
// Party records already define who shares a single payout. Use the same
// persistent group for the four actors and their trail, including when
// the member who accepted the job is currently offline.
party::Id crewKey(World &w,const Creature &p,const Job &j) {
    party::Roster roster;
    if(readParty(w,jobParty(j,j.kind==Supply?slot(Factor):4),roster)) {
        const auto lead=party::group(roster,p.m_legacySeal);
        if(lead!=party::Id{})return lead;
    }
    return p.m_legacySeal;
}
bool saveProgress(World &w,const Creature &p,const Book &b,int n) {
    const auto &order=b.jobs[n];
    party::Roster roster;
    if(!readParty(w,jobParty(order,n),roster))return false;
    if(party::group(roster,p.m_legacySeal)==party::Id{})return write(w,p,b);
    return w.m_database.writeAtomically([&] {
        if(!write(w,p,b))return false;
        for(const auto &id:party::others(roster,p.m_legacySeal,{})) {
            const auto key=traveler::key("nova/guild/v1/",id.data());
            Book copy;BytesIO bytes;bool found=false;
            if(key.empty() || !w.m_database.readOptional(key,bytes,found))return false;
            if(!found)continue;
            if(bytes.size()!=sizeof(copy))return false;
            std::memcpy(&copy,bytes.data(),sizeof(copy));
            auto &held=copy.jobs[n];
            if(copy.version!=1 || held.kind!=order.kind || held.day!=order.day || held.x!=order.x ||
               held.y!=order.y || held.floor!=order.floor || held.progress>=held.needed)continue;
            if(order.kind==Rescue)held.flags=order.flags;
            held.progress=(std::max)(held.progress,(std::min)(order.progress,held.needed));
            if(!w.m_database.write(key,reinterpret_cast<const char*>(&copy),sizeof(copy)))return false;
        }
        return true;
    });
}
long long rescueId(World &w,const Creature &p,const Job &j,int index) {
    unsigned seal=traveler::stamp(crewKey(w,p,j).data());
    const long long domain=j.kind==Supply?0x4c10000000000000ll:0x4c00000000000000ll;
    return domain|(static_cast<long long>(seal)<<20)|
        ((wollay::landHash(unsigned(j.day),j.x,j.y)&0x3ffff)<<2)|index;
}
Creature *expeditionActor(World &w,Creature &p,const Job &j,int index,int theme,Point at) {
    long long id=rescueId(w,p,j,index);if(auto *c=w.creatureByID(id))return c;
    auto *c=new Creature(id);c->reset();auto &d=c->m_entityData;
    const bool foe=index==1 || index==2;
    const int specimen=j.kind==Supply?mineSpecimen(j.subject):-1;
    unsigned team=wollay::landHash(w.m_generationSeed+j.day,j.x,j.y);
    d.level=std::max(1,p.m_entityData.level)+(foe?2+j.floor:0);
    const int foes[]={RaceRockling,RaceSkeleton,RaceSpitter,RaceBarkBeetle,RaceFireBeetle,RaceFrightener};
    const int scouts[]={RaceHumanFemale,RaceElfMale,RaceGoblinFemale,RaceDwarfMale,RaceLizardmanFemale,RaceFrogmanMale};
    const char *names[]={"Ada Larch","Bram Vale","Nira Pike","Dorrin Ash","Orla Reed","Jory Fen"};
    unsigned identity=(team%6+(index==3?3:0))%6;
    Spawn outfitter;
    outfitter.level=d.level;outfitter.race=foe?foes[theme]:scouts[identity];
    outfitter.classType=foe?ClassWarrior:index==3?ClassWarrior:ClassRanger;
    if(specimen>=0) {
        outfitter.level=d.level=(std::max)(1,p.m_entityData.level);
        outfitter.hostilityType=HostilityEnemy;
        outfitter.questZone={j.x,j.y,town_depths::ActorMark|(j.floor<<8)|((theme+1)<<12)};
        fieldcraft::identify(outfitter,specimen);
    }
    fillAppearance(outfitter.race,outfitter.appearance,nullptr);w.equip(&outfitter,false);
    if(specimen>=0) {
        town_depths::dress(outfitter);fieldcraft::dress(outfitter);
        c->m_specialSkills=outfitter.specialSkills;
        d.specialization=outfitter.specialization;
    }
    d.race=outfitter.race;d.classType=outfitter.classType;d.appearance=outfitter.appearance;
    d.equipment=outfitter.equipment;d.multipliers=outfitter.multipliers;
    d.hostilityType=foe?HostilityEnemy:HostilityFriendlyNpc;d.questZone={j.x,j.y,Actor|(foe?Pursuer:Survivor)};
    d.position=at;d.origin=at;
    const int address=-2-static_cast<int>((id^(id>>30))&0x3fffffff);
    d.spawnSlot={int(at[0])/256,int(at[1])/256,address};
    d.multipliers.hp*=specimen>=0?1.f:foe?2.f:4.f;d.hp=c->maxHP();c->m_despawnDistance=86.f;
    c->m_behavior=new CombatBehavior(18);
    if(specimen>=0) {
        d.questZone=outfitter.questZone;
        strncpy_s(d.name,outfitter.name,_TRUNCATE);
    } else if(foe) {
        c->m_aggro[p.m_id]=1.f;
        c->m_aggro[rescueId(w,p,j,index==1?0:3)]=2.f;
    } else {
        strncpy_s(d.name,names[identity],_TRUNCATE);
        c->m_aggro[rescueId(w,p,j,index==3?2:1)]=1.f;
    }
    w.m_creatures[id]=c;return c;
}
// A commission can name a field species missing from the floor's native
// roster. Let a small group visit the main way for this order only. A
// corpse cannot respawn every guild tick while its sample lies unclaimed.
thread_local std::map<long long,unsigned> nextVisit;
void specimenOrder(World &w,Creature &p,const Job &job) {
    const int specimen=mineSpecimen(job.subject);
    if(specimen<0 || !w.m_livingGeography)return;
    int x,y,f;
    if(!town_depths::locate(w,p.m_entityData.position,x,y,f) || x!=job.x || y!=job.y || f!=job.floor)return;
    const int branch=1-rescueBranch(job.day,x,y);
    Point home;
    if(!town_depths::rescueGuide(w,x,y,f,branch,home) || !withinReach(p.m_entityData.position,home,50.f))return;
    for(int n=1;n<=(std::min)(2,job.needed-job.progress);++n) {
        const auto id=rescueId(w,p,job,n);
        if(w.creatureByID(id))continue;
        const auto prior=nextVisit.find(id);
        if(prior!=nextVisit.end() && unsigned(w.getClock())-prior->second<300000u)continue;
        Point feet;
        if(!town_depths::lostPartyPoint(w,x,y,f,branch,n,feet))continue;
        auto *visitor=expeditionActor(w,p,job,n,specimen/10,feet);
        visitor->m_entityData.position[2]+=Fixed(visitor->m_entityData.appearance.size[2]*.5f);
    }
}
void prepareScout(Creature &scout,const Job &j,int member) {
    if(!needsCare(j,member) || scout.m_entityData.hp<=0.f) return;
    auto &d=scout.m_entityData;
    d.currentAbility=AbilitySleep;d.timeSinceAbility=1800;
    d.velocity={0,0,0};d.acceleration={0,0,0};
    d.hp=std::min(d.hp,scout.maxHP()*.22f);
    scout.m_aggro.clear();scout.clearPath();
    if(scout.m_behavior){delete scout.m_behavior;scout.m_behavior=nullptr;}
    scout.m_guildActive=-1;
}
bool walkToOutpost(World &w,Creature &scout,Job &j,int member) {
    int n=trailStage(j,member);
    if(n==3 || scout.m_entityData.hp<=0 || needsCare(j,member))return false;
    Point next;
    if(!town_depths::departurePoint(w,j.x,j.y,j.floor,n,member,next))return false;
    if(withinReach(scout.m_entityData.position,next,3.2f)) {
        setTrailStage(j,member,n+1);scout.m_guildActive=-1;
        if(n==2) {
            scout.clearPath();scout.m_entityData.acceleration={0,0,0};
            delete scout.m_behavior;scout.m_behavior=nullptr;
            scout.m_entityData.currentAbility=AbilitySit;scout.m_entityData.timeSinceAbility=1400;
        }
        return true;
    }
    if(scout.m_guildActive!=7+n) {
        auto *walk=new WalkPathBehavior(1.7f);
        walk->m_timer=(j.flags&scoutWound(member))?1100:0;
        walk->m_path.push_back(next);
        scout.clearPath();scout.m_aggro.clear();
        delete scout.m_behavior;scout.m_behavior=walk;
        scout.m_entityData.currentAbility=AbilityNone;scout.m_guildActive=7+n;
    }
    return false;
}
std::string rescueFootKey(World &w,const Creature &owner,const Job &j,int member) {
    return traveler::key("nova/guild/v1/",crewKey(w,owner,j).data())+"/"+std::to_string(j.x)+"_"+std::to_string(j.y)+
           "/"+std::to_string(j.day)+"/4/refuge-"+std::to_string(member);
}
bool restoreFoot(World &w,const Creature &p,const Job &j,int member,Point &foot,bool &found) {
    BytesIO bytes;
    if(!w.m_database.readOptional(rescueFootKey(w,p,j,member),bytes,found))return false;
    if(!found)return true;
    int xyz[3]{};
    if(bytes.size()!=sizeof(xyz))return false;
    bytes.read(xyz,sizeof(xyz));
    foot={Fixed(xyz[0])+.5f,Fixed(xyz[1])+.5f,Fixed(xyz[2])+.05f};
    // A saved foot may outlive the cave cell it stood in. Do not discard
    // a valid distant stop merely because its section is still streaming.
    if(auto *z=w.zone(xyz[0]/256,xyz[1]/256); z && z->m_fields && !z->m_depthTrimmed) {
        int x,y,f;
        if(!town_depths::locate(w,foot,x,y,f) || x!=j.x || y!=j.y || f!=j.floor ||
           !w.getBlock(xyz[0],xyz[1],xyz[2]-1,z).isSolid() ||
           w.isBlocked(foot+Point(0,0,1.2f),{.9f,.9f,2.3f},true))found=false;
    }
    return true;
}
void rememberFoot(World &w,const Creature &owner,const Job &j,int member,Creature &scout) {
    const auto &d=scout.m_entityData;
    if(scout.m_hasRescueFoot && withinReach(d.position,scout.m_lastRescueFoot,6.f))return;
    const Point feet=d.position-Point(0,0,Fixed(d.appearance.size[2]*.5f));
    const auto block=toBlock(feet+Point(0,0,.2f));
    auto *zone=w.zone(block[0]/256,block[1]/256);
    int x,y,f;
    if(!zone || !town_depths::locate(w,d.position,x,y,f) || x!=j.x || y!=j.y || f!=j.floor ||
       !w.getBlock(block[0],block[1],block[2]-1,zone).isSolid() ||
       w.getBlock(block[0],block[1],block[2],zone).blockType()!=BlockAir)return;
    const int xyz[]={block[0],block[1],block[2]};
    if(w.m_database.write(rescueFootKey(w,owner,j,member),reinterpret_cast<const char*>(xyz),sizeof(xyz))){
        scout.m_lastRescueFoot=d.position;scout.m_hasRescueFoot=true;
    }
}
class FollowRescuer final : public Behavior {
public:
    FollowRescuer(long long id,const Job &job,int member):owner(id),order(job),which(member),follow(id){}
    Behavior *clone()override{return new FollowRescuer(owner,order,which);}
    bool Update(Creature *scout,World *w,int elapsed,ServerUpdates *out)override{
        auto &d=scout->m_entityData;
        auto *guide=w->creatureByID(owner);
        int x,y,f;
        if(!guide || guide->m_entityData.hp<=0 || !withinReach(d.position,guide->m_entityData.position,28.f) ||
           !town_depths::locate(*w,guide->m_entityData.position,x,y,f) || x!=order.x || y!=order.y || f!=order.floor){
            scout->clearPath();d.acceleration={0,0,0};
            if((retry-=elapsed)<=0) {
                retry=1000;
                for(auto &pair:w->m_creatures) {
                    const auto *ally=pair.second;
                    if(!ally || ally==guide || ally->m_entityData.hostilityType!=HostilityPlayer ||
                       ally->m_entityData.hp<=0 || ally->m_guildActive!=1 ||
                       !withinReach(d.position,ally->m_entityData.position,25.f))continue;
                    Book copy;
                    if(!read(*w,*ally,copy))continue;
                    const auto &job=copy.jobs[4];
                    if(job.kind==Rescue && (job.flags&EscortFlag) && rescueId(*w,*ally,job,which)==scout->m_id) {
                        owner=ally->m_id;follow.m_ownerId=owner;besideCamp=false;waypoint=rest=0;break;
                    }
                }
            }
            return false;
        }
        if(!hasSeat)hasSeat=town_depths::departurePoint(*w,order.x,order.y,order.floor,2,which,seat);
        if(hasSeat && withinReach(guide->m_entityData.position,seat,12.f) && withinReach(d.position,seat,21.f)) {
            if(!besideCamp){scout->clearPath();besideCamp=true;}
            return WalkPathBehavior::advance(scout,w,elapsed,&seat,1,waypoint,rest,1.6f);
        }
        if(besideCamp){scout->clearPath();besideCamp=false;waypoint=rest=0;}
        return follow.Update(scout,w,elapsed,out);
    }
private:
    Point seat;bool hasSeat=false;
    long long owner;Job order;int which;CompanionBehavior follow;
    int waypoint=0,rest=0,retry=0;bool besideCamp=false;
};
// Streaming in the encounter is not discovery. Wait until a party member
// can actually see one of the scouts at close range, even on older jobs.
void seeScout(World &w,Creature &player,Creature &scout,Job &j) {
    if((j.flags&ScoutsSeen) || scout.m_entityData.hp<=0)return;
    const auto from=player.sightPosition();
    const plasma::Vector<3,float> delta(scout.m_entityData.position-from);
    const float range=delta.length();
    if(range<=12.f && (range<.5f || w.interactionRay(from,delta/range,range)>=range-.3f))
        j.flags|=ScoutsSeen;
}
void lostParty(World &w,Creature &owner,Book &book,Job &j,ServerUpdates &out) {
    const int theme=contractTheme(j),branch=rescueBranch(j.day,j.x,j.y);
    if(theme<0 || theme>=GalleryThemeCount)return;
    Point refuge;
    if(!(j.flags&LeftRefuge) && town_depths::rescueGuide(w,j.x,j.y,j.floor,branch,refuge) &&
       !withinReach(owner.m_entityData.position,refuge,64.f))return;
    const int previous=j.flags;
    long long speaker=0;
    for(int member:{0,3}) {
        auto *scout=w.creatureByID(rescueId(w,owner,j,member));
        if(!scout) {
            Point feet;
            bool saved=false;
            if(trailStage(j,member)==3){
                if(!town_depths::departurePoint(w,j.x,j.y,j.floor,2,member,feet))continue;
            }else {
                if((j.flags&LeftRefuge) && !restoreFoot(w,owner,j,member,feet,saved))continue;
                if(!saved && !town_depths::lostPartyPoint(w,j.x,j.y,j.floor,branch,member,feet))continue;
            }
            if(!withinReach(owner.m_entityData.position,feet,48.f))continue;
            const auto *z=w.zone(int(feet[0])/256,int(feet[1])/256);
            if(!z || z->m_depthTrimmed || !z->m_fields)continue;
            scout=expeditionActor(w,owner,j,member,theme,feet);
            scout->m_entityData.position[2]+=Fixed(scout->m_entityData.appearance.size[2]*.5f);
            scout->m_hasRescueFoot=saved;
            scout->m_lastRescueFoot=scout->m_entityData.position;
        }
        if(scout->m_entityData.hp<=0)continue;
        seeScout(w,owner,*scout,j);
        if(needsCare(j,member)){prepareScout(*scout,j,member);continue;}
        if((j.flags&6)!=6)continue;
        auto &body=scout->m_entityData;
        if(trailStage(j,member)==3) {
            if(scout->m_behavior){delete scout->m_behavior;scout->m_behavior=nullptr;}
            scout->clearPath();body.acceleration={0,0,0};
            body.currentAbility=AbilitySit;body.timeSinceAbility=1300;
            continue;
        }
        if(!(j.flags&EscortFlag))continue;
        if(scout->m_guildActive!=31) {
            scout->m_aggro.clear();scout->clearPath();
            delete scout->m_behavior;scout->m_behavior=new FollowRescuer(owner.m_id,j,member);
            body.currentAbility=AbilityNone;scout->m_guildActive=31;
        }
        rememberFoot(w,owner,j,member,*scout);
        Point seat;
        if(town_depths::departurePoint(w,j.x,j.y,j.floor,2,member,seat) &&
           withinReach(owner.m_entityData.position,seat,16.f) && withinReach(body.position,seat,3.1f)) {
            setTrailStage(j,member,3);speaker=scout->m_id;
            delete scout->m_behavior;scout->m_behavior=nullptr;
            scout->clearPath();body.acceleration={0,0,0};
            body.currentAbility=AbilitySit;body.timeSinceAbility=1300;
        }
    }
    for(int i:{1,2}) {
        if(j.flags&(1<<i))continue;
        auto *foe=w.creatureByID(rescueId(w,owner,j,i));
        if(!foe) {
            Point feet;
            if(!town_depths::lostPartyPoint(w,j.x,j.y,j.floor,branch,i,feet) ||
               !withinReach(owner.m_entityData.position,feet,43.f))continue;
            foe=expeditionActor(w,owner,j,i,theme,feet);
            foe->m_entityData.position[2]+=Fixed(foe->m_entityData.appearance.size[2]*.5f);
        }
        if(foe->m_entityData.hp<=0)j.flags|=1<<i;
        else for(int member:{0,3})if(needsCare(j,member))foe->m_aggro.erase(rescueId(w,owner,j,member));
    }
    if(trailStage(j,0)==3 && trailStage(j,3)==3)j.progress=1;
    if((previous!=j.flags || j.progress) && saveProgress(w,owner,book,4) && j.progress && speaker)
        say(w,owner,speaker,Relieved,j,out);
}
void rescue(World &w,Creature &p,Book &b,Job &j,ServerUpdates &out){
    if(j.flags&OuterRefuge){lostParty(w,p,b,j,out);return;}
    Point at;if(!town_depths::rescuePoint(w,j.x,j.y,j.floor,at))return;
    bool journey=w.m_livingGeography && (j.flags&(EscortFlag|scoutWound(0)|scoutWound(3)));
    if(!journey && !withinReach(p.m_entityData.position,at,42))return;
    const int theme=contractTheme(j);
    if(theme<0 || theme>=GalleryThemeCount)return;
    Creature *scouts[2]{};
    for(int member:{0,3}) {
        if(!w.m_livingGeography && member==3)continue;
        Point shelter=at;if(member==3)shelter[1]+=Fixed(2);
        int stage=trailStage(j,member);
        if(stage && !town_depths::departurePoint(w,j.x,j.y,j.floor,stage-1,member,shelter))return;
        auto *scout=expeditionActor(w,p,j,member,theme,shelter);
        scouts[member==3]=scout;
        if(w.m_livingGeography)prepareScout(*scout,j,member);
    }
    int oldFlags=j.flags;
    if(w.m_livingGeography)for(auto *scout:scouts)seeScout(w,p,*scout,j);
    for(int i=1;i<=2;++i){
        if(j.flags&(1<<i))continue;
        Point enemy=at;enemy[0]+=Fixed(i==1?-2:2);
        auto *foe=expeditionActor(w,p,j,i,theme,enemy);
        if(foe->m_entityData.hp<=0)j.flags|=1<<i;
        else if(w.m_livingGeography)for(int member:{0,3})if(needsCare(j,member))
            foe->m_aggro.erase(rescueId(w,p,j,member));
    }
    bool complete=false;
    if(w.m_livingGeography && (j.flags&6)==6) {
        for(int member:{0,3}) {
            auto &scout=*scouts[member==3];
            scout.m_aggro.clear();
            if(j.flags&EscortFlag) walkToOutpost(w,scout,j,member);
            else scout.m_entityData.acceleration={0,0,0};
        }
        if(trailStage(j,0)==3 && trailStage(j,3)==3 && !j.progress) {
            j.progress=1;complete=true;
        }
    } else if(!w.m_livingGeography && scouts[0]->m_entityData.hp>0 && (j.flags&6)==6 &&
              withinReach(p.m_entityData.position,at,6) && !j.progress){j.progress=1;complete=true;}
    if((j.flags!=oldFlags || complete) && saveProgress(w,p,b,4) && complete)
        say(w,p,scouts[0]->m_id,Relieved,j,out);
}
}
Job posting(World &w,Creature &clerk,int role){return offer(w,clerk,role);}
Job postingAt(World &w,int townX,int townY,int role,bool *hard){return offerAt(w,townX,townY,role,hard);}
// ---- 2.2.8: the guild roll and the notice board (revision-7 halls) ----------------------------
static std::string memberKey(const Creature &p){return traveler::key("nova/guild/member/v1/",p.m_legacySeal.data());}
bool writeMember(World &w,const Creature &p,const Member &m) {
    const auto key=memberKey(p);
    return !key.empty() && w.m_database.write(key,reinterpret_cast<const char*>(&m),sizeof(m));
}
bool readMember(World &w,const Creature &p,Member &m,bool &found) {
    found=false;m=Member{};
    const auto key=memberKey(p);
    if(key.empty())return false;
    BytesIO bytes;bool present=false;
    if(!w.m_database.readOptional(key,bytes,present))return false;
    if(present) {
        if(bytes.size()!=int(sizeof(m)))return false;
        std::memcpy(&m,bytes.data(),sizeof(m));
        if(m.version!=1 || m.done<0)return false;
        found=true;return true;
    }
    // A traveler who already worked for a guild before the roll existed is on it already.
    Book b;
    if(!read(w,p,b))return false;
    bool worked=b.marks>0 || b.hired!=0;
    for(const auto &j:b.jobs)if(j.kind)worked=true;
    if(!worked)return true;
    m.joined=w.m_day;
    if(!writeMember(w,p,m))return false;
    found=true;return true;
}
bool frontDesk(World &w,int x,int y) {
    if(!w.m_livingGeography)return false;
    const auto *record=w.getRecord(x/2048,y/2048);
    if(!record || record->kind!=Region::Record::SceneryCity || int(record->center[0])!=x || int(record->center[1])!=y)return false;
    return wollay::organic::active(wollay::townPlan(record->seed,x,y,record->radius));
}
namespace {
int deskRole(int n){return n==4?Messenger:Warden+n;}
// One paper for one desk: the traveler's own job from this hall if they carry one, else today's.
void postNotice(World &w,Creature &p,const Book *book,const Member &m,bool member,int x,int y,int n,ServerUpdates &out) {
    const int role=deskRole(n);
    Job shown;bool hard=false;unsigned state=0;
    const Job *mine=book?&book->jobs[n]:nullptr;
    // 2.2.9: a scenario or an expedition takes the paper unless this desk's own work is in hand here.
    if(!(mine && mine->kind && mine->x==x && mine->y==y) && scenarioNotice(w,p,x,y,n,member,m,out))return;
    if(mine && mine->kind && mine->x==x && mine->y==y) {
        shown=*mine;state|=NoticeYours;
        if(shown.progress>=shown.needed)state|=NoticeReady;
        hard=shown.reward>=17;
    } else {
        shown=offerAt(w,x,y,role,&hard);
        if(shown.kind && book && reserved(w,receiptKey(p,shown,n)))state|=NoticeDoneToday;
        if(mine && mine->kind)state|=NoticeLocked; // this desk's work from another hall is still open
    }
    if(hard)state|=NoticeHard;
    // 2.2.16: the messenger's own plea (overdue scouts, a fevered child) is help asked of anyone; it needs no
    // place on the roll (doing the work puts the traveler on it, readMember).
    if(!member && role!=Messenger)state|=NoticeUnsigned;
    else if(hard && !(state&NoticeYours) && guildRank(m.done)<HardRank)state|=NoticeLocked;
    say(w,p,residentId(x,y,role),Notice,shown,out);
    auto &e=out.scarPassages.back();
    e.position=Point(Fixed(x),Fixed(y),Fixed(shown.day));
    e.anchor=static_cast<long long>(unsigned(shown.reward))|(static_cast<long long>(state&255)<<32)|
             (static_cast<long long>((std::max)(0,shown.needed)&255)<<40)|(static_cast<long long>(n)<<48);
}
}
void postBoard(World &w,Creature &p,int x,int y,ServerUpdates &out) {
    if(w.m_client || p.m_entityData.hostilityType!=HostilityPlayer || p.m_legacySeal==traveler::Seal{})return;
    Book b;const bool haveBook=read(w,p,b);
    Member m;bool member=false;
    if(!readMember(w,p,m,member))member=false;
    for(int n=0;n<NoticeCount;++n)postNotice(w,p,haveBook?&b:nullptr,m,member,x,y,n,out);
    Job standing;standing.x=x;standing.y=y;standing.day=w.m_day;
    standing.kind=member?1+guildRank(m.done):0;standing.subject=m.done;
    say(w,p,residentId(x,y,Clerk),Standing,standing,out);
    // 2.2.11: the roll is one for every hall (each hall is a branch): the day signed and the hall
    // signed at travel with the standing, so every menu shows the same record.
    auto &e=out.scarPassages.back();
    e.anchor=member?m.joined:-1;
    e.depth=member?((static_cast<long long>(m.hallX)<<32)|unsigned(m.hallY)):0;
}
// 2.2.11: taking one notice, from the board's card or from the hall's talk menu (guild::menu).
// 2.2.16: voice is who answers (the person the traveler asked face to face; the clerk by default).
// Nova's co-op roster consists of connected, friendly players in this world.
static bool partyPeer(World &w,Creature &leader,Creature *peer) {
    return peer && peer!=&leader && peer->m_entityData.hostilityType==HostilityPlayer &&
        peer->m_legacySeal!=traveler::Seal{} && peer->m_legacySeal!=leader.m_legacySeal &&
        !w.isHostile(&leader,peer);
}
#include "GuildParty.inl"
static void gatherOrder(World &w,const Job &j,ServerUpdates &out,bool fresh) {
    if((j.kind==Delve || j.kind==Remedy) && j.progress<j.needed)
        town_depths::supplyOrder(w,j.x,j.y,j.floor,j.subject,j.needed-j.progress,out,fresh);
}
static void shareOrder(World &w,Creature &leader,int n,const Job &today,ServerUpdates &out) {
    leader.m_guildActive=1;
    gatherOrder(w,today,out,true);
    for(auto &entry:w.m_creatures) {
        auto *peer=entry.second;
        if(!partyPeer(w,leader,peer))continue;
        Book b;
        if(!read(w,*peer,b) || b.jobs[n].kind)continue;
        auto receipt=receiptKey(*peer,today,n);
        if(reserved(w,receipt))continue;
        b.jobs[n]=today;
        if(!acceptTogether(w,jobParty(today,n),leader,*peer,[&]{return record(w,*peer,b,receipt);}))continue;
        peer->m_guildActive=1;
        say(w,*peer,0,Taken,today,out);
        sendJournal(w,*peer,out);
    }
}
static void acceptNotice(World &w,Creature &p,int x,int y,int n,const plasma::Vector<3,float> &at,ServerUpdates &out,long long voice=0) {
    if(n<0 || n>=NoticeCount)return;
    const int role=deskRole(n);
    const long long clerk=voice?voice:residentId(x,y,Clerk);
    Book b;if(!read(w,p,b))return;
    if(!(b.jobs[n].kind && b.jobs[n].x==x && b.jobs[n].y==y) && scenarioAccept(w,p,x,y,n,out,clerk)){postBoard(w,p,x,y,out);return;}
    Member m;bool member=false;
    if(!readMember(w,p,m,member))return;
    bool hard=false;
    Job today=offerAt(w,x,y,role,&hard);
    Job &j=b.jobs[n];
    if(!member && role!=Messenger) say(w,p,clerk,NotMember,today,out);
    else if(j.kind) say(w,p,clerk,(j.x==x && j.y==y)?Working:DeskTaken,j,out);
    else if(!today.kind) say(w,p,clerk,role==Messenger?NoHelp:NoRoute,today,out);
    else if(reserved(w,receiptKey(p,today,n))) say(w,p,clerk,Already,today,out);
    else if(hard && guildRank(m.done)<HardRank) say(w,p,clerk,RankLow,today,out);
    else {
        if(today.kind==Remedy && familyHealth(w,x,y)==0) {
            const char waiting=1;
            if(!w.m_database.write(familyKey(x,y),&waiting,1))return;
        }
        const std::string receipt=receiptKey(p,today,n);
        j=today;
        if(!acceptTogether(w,jobParty(today,n),p,p,[&]{return record(w,p,b,receipt);}))return;
        shareOrder(w,p,n,j,out);
        p.m_guildActive=1;
        if(j.kind==Survey)town_depths::openSurvey(w,j.x,j.y,j.floor,out);
        say(w,p,clerk,Taken,today,out);
        ServerUpdates::SoundPacket pin;pin.sound=SoundPickup;pin.position=at;
        pin.pitch=.72f;pin.volume=.30f;out.sounds.push_back(pin);
    }
    postBoard(w,p,x,y,out);
}
void readNotice(World &w,Creature &p,const Zone::Object &paper,int mode,ServerUpdates &out) {
    if(w.m_client || !w.m_livingGeography || !notice(paper.unused38) || p.m_entityData.hostilityType!=HostilityPlayer ||
       p.m_entityData.hp<=0 || p.m_legacySeal==traveler::Seal{})return;
    const int x=int(paper.occupantId>>32),y=int(paper.occupantId&0xffffffff);
    if(!frontDesk(w,x,y))return;
    const int n=paper.unused38-NoticeTag;
    if(mode!=NoticeAccept){postBoard(w,p,x,y,out);return;}
    acceptNotice(w,p,x,y,n,plasma::Vector<3,float>(paper.position),out);
}
namespace {
// The roll-keeper by the door: signs travelers on, explains the board, pays finished work.
void clerkTalk(World &w,Creature &p,Creature &npc,ServerUpdates &out) {
    const auto &q=npc.m_entityData.questZone;
    const int x=q[0],y=q[1];
    Job about;about.x=x;about.y=y;about.day=w.m_day;
    Member m;bool member=false;
    if(!readMember(w,p,m,member))return;
    if(!member) {
        if(scenarioPayout(w,p,npc,x,y,m,out)){postBoard(w,p,x,y,out);return;}
        if(!confirm(w,p,npc.m_id)){say(w,p,npc.m_id,SignOffer,about,out);return;}
        m=Member{};m.joined=w.m_day;m.hallX=x;m.hallY=y;
        if(!writeMember(w,p,m))return;
        say(w,p,npc.m_id,Signed,about,out);
        postBoard(w,p,x,y,out);
        return;
    }
    Book b;if(!read(w,p,b))return;
    for(int n=0;n<NoticeCount;++n) {
        Job &j=b.jobs[n];
        if(!j.kind || j.x!=x || j.y!=y || j.progress<j.needed)continue;
        Job done=j;j=Job{};
        const int result=payOrder(w,p,b,n,done,out);
        if(!result)return;
        say(w,p,npc.m_id,result,done,out);
        const int before=guildRank(m.done);
        m.done=credited(m.done,skill_tree::guildCredit(p),rankCeiling(x,y));writeMember(w,p,m); // 2.2.18: Guild Favor (SkillTreeFx.h)
        if(guildRank(m.done)>before){about.kind=1+guildRank(m.done);about.subject=m.done;say(w,p,npc.m_id,RankUp,about,out);}
        else if(atCeiling(m.done,rankCeiling(x,y))){about.kind=1+guildRank(m.done);about.subject=m.done;say(w,p,npc.m_id,RankCeiling,about,out);}
        postBoard(w,p,x,y,out);
        return;
    }
    if(scenarioPayout(w,p,npc,x,y,m,out)){postBoard(w,p,x,y,out);return;}
    about.kind=1+guildRank(m.done);about.subject=m.done;
    say(w,p,npc.m_id,ClerkHow,about,out);
    postBoard(w,p,x,y,out);
}
}
void say(World &w,Creature &p,long long who,int words,const Job &j,ServerUpdates &out){
    ServerUpdates::ScarPassage e{};e.player=p.m_id;e.worldSeed=w.getSeed();e.reply=Reply+words;e.deepest=who;
    e.position=Point(Fixed(j.x),Fixed(j.y),Fixed(j.day));
    e.layer=j.kind;e.discoveries=unsigned(j.subject);e.depth=(std::max)(0,j.needed-j.progress);
    if(j.kind==Survey && w.m_livingGeography)e.discoveries|=SurveyQuestion;
    if(j.kind==Rescue && (j.flags&OuterRefuge)) {
        e.discoveries|=LostPartyHint;
        if(rescueBranch(j.day,j.x,j.y))e.discoveries|=HighShelfHint;
    }
    e.anchor=j.reward;e.archiveDone=j.floor;e.move=contractTheme(j)+1;
    // Patch 712 (the player: "The quest said to get the flower in the root commons, but the level 1 floor is the mudroot
    // burrows"): the floor's own look rides in the second byte, and the words name the floor by it.
    if(contractTheme(j)>=0) {
        // A carried order can predate a new floor deal. Report the floor
        // actually provisioned for it, even if its old crop family changed.
        const int look=town_depths::floorLook(w,j.x,j.y,j.floor);
        if(look>=0 && look<255)e.move|=(look+1)<<8;
    }
    out.scarPassages.push_back(e);
}
void inspectSurvey(World &w,const Zone &zone,Creature &p,const Zone::Object &desk,ServerUpdates &out) {
    if(w.m_client || !zone.m_cavernRelief || !surveyFind(desk.unused38) ||
       p.m_entityData.hostilityType!=HostilityPlayer || p.m_entityData.hp<=0)return;
    const int f=surveyFloor(desk.unused38),theme=surveyTheme(desk.unused38);
    if(zone.m_depthTrimmed || zone.m_depthTownX<0 || f>=zone.m_depthPlan.count ||
       zone.m_depthPlan.themes[f]!=theme || !w.canTouch(p.sightPosition(),desk,5.f))return;

    // Physical readings do not require a guild seal, a contract, or an
    // excavated annex. Only credit a matching order once, on the host.
    Book b;
    if(p.m_legacySeal!=traveler::Seal{} && read(w,p,b)) {
        auto &job=b.jobs[slot(Cartographer)];
        if(job.kind==Survey && job.x==zone.m_depthTownX && job.y==zone.m_depthTownY &&
           job.floor==f && !job.progress) {
            job.progress=1;
            if(saveProgress(w,p,b,slot(Cartographer)))sendJournal(w,p,out);
        }
    }
    Job reading;reading.kind=Survey;reading.floor=f;reading.flags=(theme+1)<<ThemeShift;
    reading.x=zone.m_depthTownX;reading.y=zone.m_depthTownY;
    say(w,p,p.m_id,ReadSurvey,reading,out);
    out.scarPassages.back().discoveries|=SurveyQuestion;
    out.scarPassages.back().position=desk.position;
    const int sounds[]={SoundMagic02,SoundMenuSelect,SoundWatersplash,SoundPickup,SoundDrop,SoundChannelHit};
    ServerUpdates::SoundPacket cue;cue.position=plasma::Vector<3,float>(desk.position);
    cue.pitch=.85f;cue.volume=.33f;cue.sound=sounds[theme];out.sounds.push_back(cue);
}
bool dispatchFor(World &w,int x,int y,Dispatch &paper) {
    return !w.m_client && w.m_livingGeography && loadDispatch(w,x,y,paper);
}
static bool showSignedPage(World &w,Creature &reader,int x,int y,const Point &at,ArchiveDistrict district,
        const std::string &key,int total,int page,const CivicRoll &reputation,const Dispatch *dispatch,ServerUpdates &out) {
    if(page<0 || page>total)return false;
    ReturnedExpedition leaf;
    if(page) {
        BytesIO data;bool found=false;
        if(!w.m_database.readOptional(key+"/"+std::to_string(page),data,found) || !found || data.size()!=sizeof(leaf))return false;
        data.read(&leaf,sizeof(leaf));
        if(!std::memchr(leaf.traveler,0,sizeof(leaf.traveler)) || leaf.day<0 || leaf.kind<Cull ||
           leaf.kind>Remedy || leaf.floor< -1 || leaf.floor>=14 || leaf.theme< -1 || leaf.theme>=GalleryThemeCount) return false;
    }
    if(dispatch) {
        const auto *town=w.getRecord(x/2048,y/2048);
        if(!town || !page || leaf.townSeed!=town->seed || leaf.day!=dispatch->day)return false;
    }
    legacy::NamedPlace label;
    // The blank frontispiece carries the old hall's real public services. Older
    // rolls recorded counts alone, so those pages have no fabricated signatory.
    std::memcpy(label.name,leaf.traveler,sizeof(label.name));
    label.day=page?leaf.day:w.m_day;
    label.x=int(at[0]);label.y=int(at[1]);label.z=int(at[2]);
    auto packet=legacy::namedPlacePage(label,reader.m_id,w.getSeed(),dispatch?DispatchLeaf:ArchiveLeaf);
    // The world has 8192 lands on each axis. Both signed territory indices fit
    // in these halfwords, including the one warped cell beyond an outer edge.
    const unsigned districtId=(unsigned(district.band+1)<<16)|unsigned(district.group+16384);
    packet.move=total;packet.archiveDone=page;
    packet.anchor=(static_cast<long long>(districtId)<<32)|unsigned(leaf.townSeed);
    packet.discoveries=unsigned(leaf.kind)|unsigned(leaf.theme+1)<<3|unsigned(leaf.floor+1)<<6|unsigned(reputation.view())<<10;
    out.scarPassages.push_back(packet);
    return true;
}
static void readDispatch(World &w,Creature &p,Creature &bird,ServerUpdates &out) {
    const auto &e=bird.m_entityData;
    if(e.questZone[2]!=RavenPerched)return;
    const auto hand=p.sightPosition();
    if(!w.inRange(hand,bird.sightPosition(),false,5.f) &&
       !w.inRange(hand,e.origin+Point(0,0,.22f),false,5.f))return;
    const int x=e.questZone[0],y=e.questZone[1];
    if(bird.m_id!=residentId(x,y,RavenRole))return;
    Dispatch paper;if(!dispatchFor(w,x,y,paper) || !paper.page)return;
    const auto age=dispatchAge(paper,w.m_day,w.m_time);
    if(age<RavenLand || age>=RavenLeave)return;
    const auto district=districtOf(w,x,y);const auto key=archiveKey(district);
    CivicRoll reputation;int total;
    if(leafCount(w,key,total) && readRoll(w,x,y,reputation))
        showSignedPage(w,p,x,y,e.position,district,key,total,paper.page,reputation,&paper,out);
}
// The expedition book copies a single surveyed destination. Scenery records are read only if
// resident. An uncharted district still has a real stair under its own town tower.
static void copySurveyRoute(World &w,Creature &reader,const Zone::Object &desk,const Region::Record &town,
                            int returns,ServerUpdates &out) {
    const int cx=int(town.center[0]),cy=int(town.center[1]);
    const Region::Record *target=&town;
    long long closest=4501ll*4501;
    for(int dy=-2;dy<=2;++dy)for(int dx=-2;dx<=2;++dx) {
        const auto *site=w.getRecord(cx/BlocksPerSceneryRecord+dx,cy/BlocksPerSceneryRecord+dy);
        if(!site || !wollay::hasDungeon(site->kind) ||
           (site->mission.kind==MissionDungeon && site->mission.progress==MissionCompleted))continue;
        const long long x=int(site->center[0])-cx,y=int(site->center[1])-cy;
        const long long distance=x*x+y*y;
        if(distance>0 && distance<closest){closest=distance;target=site;}
    }
    ServerUpdates::ScarPassage page{};
    page.reply=AtlasRoute;page.player=reader.m_id;page.worldSeed=w.getSeed();page.position=desk.position;
    page.deepest=int(target->center[0]);page.anchor=int(target->center[1]);page.archiveDone=int(target->height);
    page.layer=target->kind;page.depth=target->style;page.move=returns;
    out.scarPassages.push_back(page);
}
void readArchive(World &w,Creature &reader,const Zone::Object &desk,bool newer,ServerUpdates &out) {
    if(w.m_client || !w.m_livingGeography || reader.m_entityData.hostilityType!=HostilityPlayer ||
       reader.m_entityData.hp<=0 || desk.unused38!=ArchiveDesk ||
       !w.inRange(reader.m_entityData.position+Point(0,0,.7f),desk.position+Point(0,0,1.1f),false,5.f)) return;
    const int x=int(desk.position[0])-(desk.rotation?wollay::townGuildV:wollay::townGuildU-6);
    const int y=int(desk.position[1])-(desk.rotation?wollay::townGuildU-6:wollay::townGuildV);
    const auto district=districtOf(w,x,y);
    const auto key=archiveKey(district);
    int total;
    CivicRoll reputation;
    if(!leafCount(w,key,total))return;
    if(newer && !total) {
        ServerUpdates::ScarPassage e{};e.player=reader.m_id;e.worldSeed=w.getSeed();e.reply=ArchiveEmpty;
        e.position=desk.position;out.scarPassages.push_back(e);return;
    }
    if(!newer) {
        const auto *town=w.getRecord(x/BlocksPerSceneryRecord,y/BlocksPerSceneryRecord);
        if(town && town->kind==Region::Record::SceneryCity)copySurveyRoute(w,reader,desk,*town,total,out);
        return;
    }
    if(!readRoll(w,x,y,reputation))return;
    const long long place=(static_cast<long long>(x)<<24)|y;
    const int clock=w.getClock();
    int page=total;
    const auto since=static_cast<long long>(clock)-reader.m_guildReadingAt;
    if(reader.m_guildReadingDesk==place && since>=0 && since<180000) {
        if(since<220)return;
        const int old=(std::min)(reader.m_guildReadingLeaf,total);
        page=old<=1?total:old-1;
    }
    if(!showSignedPage(w,reader,x,y,desk.position,district,key,total,page,reputation,nullptr,out))return;
    reader.m_guildReadingAt=clock;reader.m_guildReadingDesk=place;reader.m_guildReadingLeaf=page;
}
int civicView(World &w,int x,int y) {
    CivicRoll town;
    if(!readRoll(w,x,y,town))return -1;
    if(!w.m_livingGeography)return town.view();
    int reached=0;bool grown=false;
    if(!readReached(w,x,y,reached,grown))return town.view();
    if(!grown)reached=town.view()&3;
    return grownView(w,x,y,town,reached);
}
int familyHealth(World &w,int x,int y) {
    BytesIO bytes;bool found=false;
    if(!w.m_database.readOptional(familyKey(x,y),bytes,found))return -1;
    if(found)return bytes.size()==1?int(static_cast<unsigned char>(bytes.data()[0])):-1;
    CivicRoll roll;
    return readRoll(w,x,y,roll)?(roll.orders[Remedy]>0?2:0):-1;
}
bool onPayroll(World &w,long long recruit){return reserved(w,claimKey(recruit));}
int materialSubject(const Item &item) {
    const bool supper=wollay::campSupper(item);
    if(!supper && (item.category!=ItemCategoryMaterial || item.level<1))return -1;
    const int specimen=supper?-1:fieldcraft::itemIndex(item);
    const int subject=supper?CrewSupper:specimen>=0 && specimen<GalleryThemeCount*10?FirstMineSpecimen+specimen:item.id;
    if(!supper && mineSpecimen(subject)<0 && !goodsName(subject))return -1;
    return subject;
}
// An item released from the cursor is credited to its sender before it can become public loot.
// Patch 712: the goods are handed over from the bag by the quest card's Finish button, which lets go
// of them here; any of the hall's people within reach will do (the one who asked, the clerk, a desk).
int consignUnits(World &w,Creature &p,const Item &item){
    if(w.m_client || p.m_entityData.hp<=0 || p.m_entityData.hostilityType!=HostilityPlayer ||
       p.m_legacySeal==traveler::Seal{})return 0;
    const bool supper=wollay::campSupper(item);
    const int subject=materialSubject(item);
    if(subject<0)return 0;
    Book b;if(!read(w,p,b))return false;
    for(int i=0;i<5;++i){
        Job &j=b.jobs[i];if(!materials(j)||j.progress>=j.needed)continue;
        if(j.subject!=subject && (j.flags>>PreviousMaterialShift)!=subject)continue;
        bool inReach=false;
        for(int role=Warden;role<=Messenger+1 && !inReach;++role) {
            auto *npc=w.creatureByID(residentId(j.x,j.y,role<=Messenger?role:int(Clerk)));
            inReach=npc && npc->m_entityData.hp>0 && withinReach(p.m_entityData.position,npc->m_entityData.position,6);
        }
        if(!inReach)continue;
        const int units=(std::min)(j.needed-j.progress,supper?1:int(item.level));
        j.progress+=units;
        return saveProgress(w,p,b,i)?units:0;
    }
    return false;
}
void talk(World &w,Creature &p,Creature &npc,ServerUpdates &out){
    if(w.m_client||p.m_entityData.hostilityType!=HostilityPlayer||p.m_entityData.hp<=0||
       npc.m_entityData.hp<=0||!withinReach(p.m_entityData.position,npc.m_entityData.position,5))return;
    int role=npc.m_entityData.questZone[2]&255;
    if(role==RavenRole){readDispatch(w,p,npc,out);return;}
    if(role==FamilyPatient) {
        const auto &q=npc.m_entityData.questZone;
        if(familyHealth(w,q[0],q[1])==2) {
            Job memory;
            BytesIO leaf;bool found=false;
            if(w.m_database.readOptional(familyKey(q[0],q[1])+"/pressed-leaf",leaf,found) &&
               found && leaf.size()==1) {
                const int theme=static_cast<unsigned char>(leaf.data()[0])-1;
                memory.subject=feverHerb(theme);
                if(memory.subject)memory.flags=(theme+1)<<ThemeShift;
            }
            say(w,p,npc.m_id,PatientRecovered,memory,out);return;
        }
        Book field;
        if(!read(w,p,field))return;
        auto &j=field.jobs[4];
        if(j.kind==Remedy && j.x==q[0] && j.y==q[1])say(w,p,npc.m_id,PatientKnown,j,out);
        else say(w,p,npc.m_id,PatientRest,Job{},out);
        return;
    }
    if(role==Survivor){
        Book field;
        Creature *signer=&p;
        auto owns=[&](const Creature &traveler,const Job &order) {
            return order.kind==Rescue && (npc.m_id==rescueId(w,traveler,order,0) || npc.m_id==rescueId(w,traveler,order,3));
        };
        if(!read(w,p,field))return;
        if(!owns(p,field.jobs[4]) && w.m_livingGeography) {
            for(const auto &entry:w.m_creatures) {
                auto *mate=entry.second;
                if(!mate || mate==&p || mate->m_entityData.hostilityType!=HostilityPlayer || mate->m_entityData.hp<=0 ||
                   mate->m_guildActive!=1 || !withinReach(mate->m_entityData.position,npc.m_entityData.position,24.f))continue;
                Book other;
                if(read(w,*mate,other) && (other.jobs[4].flags&OuterRefuge) && owns(*mate,other.jobs[4])) {
                    field=other;signer=mate;break;
                }
            }
        }
        Job &j=field.jobs[4];
        if(owns(*signer,j)){
            if(!(j.flags&ScoutsSeen)) {
                j.flags|=ScoutsSeen;
                saveProgress(w,*signer,field,4);
            }
            if((j.flags&6)==6){
                if(!w.m_livingGeography){
                    if(!j.progress){j.progress=1;if(!saveProgress(w,*signer,field,4))return;}
                    say(w,p,npc.m_id,Relieved,j,out);return;
                }
                int member=(npc.m_id==rescueId(w,*signer,j,0))?0:3;
                if(needsCare(j,member)) {
                    j.flags|=scoutCare(member);
                    if(!saveProgress(w,*signer,field,4))return;
                    npc.m_entityData.currentAbility=AbilitySit;npc.m_entityData.timeSinceAbility=0;
                    npc.m_entityData.hp=std::max(npc.m_entityData.hp,npc.maxHP()*.40f);
                    if(j.flags&OuterRefuge) {
                        // Linen catches the local work light as the scout props up on their hands.
                        ServerUpdates::ParticlePacket lint;lint.position=npc.m_entityData.position;
                        lint.color={.76f,.72f,.56f,.85f};lint.count=3;lint.size=.057f;
                        lint.spread=.24f;lint.acceleration={0,0,.27f};out.particles.push_back(lint);
                        ServerUpdates::SoundPacket pouch;pouch.sound=SoundPickup;pouch.position=plasma::Vector<3,float>(lint.position);
                        pouch.pitch=.77f;pouch.volume=.21f;out.sounds.push_back(pouch);
                    }
                    say(w,p,npc.m_id,Dressing,j,out);return;
                }
                if(needsCare(j,member==0?3:0)){say(w,p,npc.m_id,OtherWounded,j,out);return;}
                if(j.progress){say(w,p,npc.m_id,Relieved,j,out);return;}
                if(j.flags&EscortFlag){say(w,p,npc.m_id,FollowLanterns,j,out);return;}
                j.flags|=EscortFlag;
                if(j.flags&OuterRefuge)j.flags|=LeftRefuge;
                if(!saveProgress(w,*signer,field,4))return;
                if(signer!=&p)say(w,*signer,npc.m_id,TrailHome,j,out);
                say(w,p,npc.m_id,TrailHome,j,out);
            }else say(w,p,npc.m_id,UnderAttack,j,out);
        }else say(w,p,npc.m_id,OnWatch,Job{},out);
        return;
    }
    if(role==Clerk){clerkTalk(w,p,npc,out);return;}
    if(role>=FirstIdler && role<=LastIdler) {
        Job chat;chat.x=npc.m_entityData.questZone[0];chat.y=npc.m_entityData.questZone[1];chat.day=w.m_day;
        Member m;bool member=false;
        chat.kind=readMember(w,p,m,member) && member ? 1 : 0;
        say(w,p,npc.m_id,Idle,chat,out);return;
    }
    if(role<Warden||role>Messenger)return;
    Book b;if(!read(w,p,b))return;p.m_guildActive=1;
    if(hiring(role)){hire(w,p,npc,role,b,out);return;}
    const auto &town=npc.m_entityData.questZone;
    // 2.2.8: a revision-7 hall has a front desk; there work is taken by members of the roll.
    const bool roll=frontDesk(w,town[0],town[1]);
    Member member;bool signed_=false;
    if(roll && !readMember(w,p,member,signed_))return;
    bool hard=false;
    int n=slot(role);Job &j=b.jobs[n];Job today=offerAt(w,town[0],town[1],role,&hard);
    // 2.2.9: when this desk's paper carries a scenario, the desk offers that, as the board does.
    if(roll && !(j.kind && j.x==town[0] && j.y==town[1]) && scenarioDesk(w,p,npc,town[0],town[1],n,out))return;
    if(j.kind){
        if(j.x!=today.x || j.y!=today.y){say(w,p,npc.m_id,Elsewhere,j,out);return;}
        if(j.progress<j.needed){say(w,p,npc.m_id,Working,j,out);return;}
        Job done=j;j=Job{};
        int result=payOrder(w,p,b,n,done,out);
        if(result) {
            say(w,p,npc.m_id,result,done,out);
            if(roll && signed_) {
                const int before=guildRank(member.done);
                member.done=credited(member.done,skill_tree::guildCredit(p),rankCeiling(done.x,done.y));writeMember(w,p,member); // 2.2.18: Guild Favor
                if(guildRank(member.done)>before || atCeiling(member.done,rankCeiling(done.x,done.y))) {
                    Job rank;rank.x=done.x;rank.y=done.y;rank.day=w.m_day;rank.kind=1+guildRank(member.done);rank.subject=member.done;
                    say(w,p,residentId(done.x,done.y,Clerk),guildRank(member.done)>before?RankUp:RankCeiling,rank,out);
                }
            }
        }
        return;
    }
    if(!today.kind){say(w,p,npc.m_id,settled(w,today.x,today.y)?Plateau:role==Messenger?NoHelp:NoRoute,today,out);return;}
    if(roll && !signed_){say(w,p,npc.m_id,NotMember,today,out);return;}
    if(roll && hard && guildRank(member.done)<HardRank){say(w,p,npc.m_id,RankLow,today,out);return;}
    std::string receipt=receiptKey(p,today,n);
    if(reserved(w,receipt)){say(w,p,npc.m_id,Already,today,out);return;}
    if(today.kind==Remedy && w.m_livingGeography && familyHealth(w,today.x,today.y)==0) {
        const char waiting=1;
        if(!w.m_database.write(familyKey(today.x,today.y),&waiting,1))return;
    }
    if(!confirm(w,p,npc.m_id)){say(w,p,npc.m_id,Offer,today,out);return;}
    j=today;if(!acceptTogether(w,jobParty(today,n),p,p,[&]{return record(w,p,b,receipt);}))return;
    shareOrder(w,p,n,j,out);
    if(j.kind==Survey)town_depths::openSurvey(w,j.x,j.y,j.floor,out);
    say(w,p,npc.m_id,Taken,today,out);
}
void casualty(World &w,const Creature &victim) {
    if((victim.m_entityData.questZone[2]&255)!=Survivor) return;
    for(const auto &entry:w.m_creatures) {
        const Creature *owner=entry.second;
        if(!owner || owner->m_entityData.hostilityType!=HostilityPlayer || owner->m_guildActive!=1 ||
           owner->m_legacySeal==traveler::Seal{})continue;
        Book book;if(!read(w,*owner,book))continue;
        auto &j=book.jobs[4];
        if(j.kind!=Rescue || j.progress>=j.needed)continue;
        for(int member:{0,3})if(victim.m_id==rescueId(w,*owner,j,member)) {
            int prior=j.flags;
            j.flags|=scoutWound(member);j.flags&=~(scoutCare(member)|EscortFlag);
            if(j.flags!=prior)saveProgress(w,*owner,book,4);
            return;
        }
    }
}
void spoil(World &w,Creature &creature,Creature *owner,std::set<Zone*> *changed){
    // 2.2.9: a scenario's creatures and things count for their site and leave no guild trophy.
    if(scenarioFallen(w,creature,owner,changed))return;
    if(creature.m_entityData.hostilityType!=HostilityEnemy)return;
    // The Mushroom Woods' creatures leave their own parts, never a native race trophy.
    if(int k=glade::kind(creature.m_entityData.questZone[2]);k>=0){
        if(!w.m_client && k<glade::Pella) {
            auto at=creature.m_entityData.position;
            w.dropReservedItem(glade::good(glade::guide[k].gift),at,0.f,1.f,changed,owner);
            if(k==glade::Duke || k==glade::Mother)
                w.dropReservedItem(glade::good(k==glade::Duke?glade::Hat:glade::Diver),at,0.f,1.f,changed,owner);
        }
        return;
    }
    if(mycology::drop(w,creature,owner,changed))return;
    int part=trophyForRace(creature.m_entityData.race);
    // 2.2.3: trophies and specimen parts fell from every kill. Now they fall
    // one kill in loot::TrophyChance (trophies) or loot::SpecimenChance
    // (specimens), always from elites and boss races, always while the
    // killer's guild book still asks for that material, and a specimen
    // always on its first find, so its patterns are still learnt.
    const bool elite=creature.isBoss() ||
        (creature.m_entityData.appearance.appearanceFlags & (1<<AppearanceFlagTinted));
    const int species=fieldcraft::kind(creature.m_entityData.questZone);
    bool wantedPart=false,wantedSpecimen=false;
    if(owner && owner->m_guildActive==1 && (part>=0 || species>=0)) {
        Book wanted;
        if(read(w,*owner,wanted)) for(const auto &j:wanted.jobs) {
            if(!materials(j) || j.progress>=j.needed) continue;
            const int previous=j.flags>>PreviousMaterialShift;
            if(part>=0 && (j.subject==part || previous==part)) wantedPart=true;
            const int mine=species>=0 && species<GalleryThemeCount*10 ? FirstMineSpecimen+species : -1;
            if(mine>=0 && (j.subject==mine || previous==mine)) wantedSpecimen=true;
        }
    }
    if(species>=0) {
        const bool visiting=(creature.m_id>>52)==0x4c1;
        if(visiting) {
            if(nextVisit.size()>256)nextVisit.clear();
            nextVisit[creature.m_id]=unsigned(w.getClock());
        }
        const bool firstFind=owner && owner->m_playerData &&
            !owner->knowsFormula(fieldcraft::lesson(fieldcraft::FirstPattern+species,owner->m_entityData.classType));
        if(visiting || elite || wantedSpecimen || firstFind || std::rand()%loot::SpecimenChance==0)
            fieldcraft::drop(w,creature,owner,changed);
    }
    if(part>=0 && (elite || wantedPart || std::rand()%loot::TrophyChance==0))
        w.dropReservedItem(goods(part),creature.m_entityData.position,0.f,1.f,changed,owner);
    if(creature.m_entityData.questZone[2]==(Actor|Pursuer)){
        for(const auto &entry:w.m_creatures){
            Creature *traveler=entry.second;
            if(!traveler||traveler->m_entityData.hostilityType!=HostilityPlayer||traveler->m_guildActive!=1)continue;
            Book rescueBook;if(!read(w,*traveler,rescueBook))continue;
            Job &j=rescueBook.jobs[4];if(j.kind!=Rescue)continue;
            for(int i=1;i<=2;++i)if(creature.m_id==rescueId(w,*traveler,j,i)){
                j.flags|=1<<i;saveProgress(w,*traveler,rescueBook,4);break;
            }
        }
    }
    if(!owner || owner->m_guildActive!=1 || part<0)return;
    Book b;if(!read(w,*owner,b))return;bool edited=false;
    for(auto &j:b.jobs){
        if(j.kind==Cull && j.subject==part-FirstTrophy && j.progress<j.needed){
            int x,y,f;if(!town_depths::locate(w,creature.m_entityData.position,x,y,f)){++j.progress;edited=true;}
        }
    }
    if(edited)write(w,*owner,b);
}
Creature *companyThreat(World &world,Creature &owner,Creature &recruit)
{
    // Patch 725 (the player: "make it so pets (and these adventurers for hire) also attack enemies if the enemy
    // attacks me. Currently pets dont do that. They only attack when I attack an enemy"): the traveler's own
    // pet answers the same threats as a hired hand.
    if((owner.m_paidGuildCompanion!=recruit.m_id && owner.m_companionId!=recruit.m_id) || recruit.m_entityData.ownerId!=owner.m_id)return nullptr;
    // A hired scout or guard answers a living assailant that has actually engaged the party.
    // A passerby, a peaceful animal and a fight on the other side of town do not qualify.
    auto pressing=[&](Creature *foe) {
        if(!foe || foe->m_entityData.hp<=0 ||
           !withinReach(foe->m_entityData.position,recruit.m_entityData.position,24.f) || !world.areEnemies(&recruit,foe))return false;
        if(foe->m_opponentId==recruit.m_id || foe->m_opponentId==owner.m_id)return true;
        const auto attacker=foe->maxAggroTarget();
        return attacker==owner.m_id || attacker==recruit.m_id;
    };
    for(long long id:{recruit.m_opponentId,owner.m_opponentId,recruit.maxAggroTarget(),owner.maxAggroTarget()}){
        auto *foe=world.creatureByID(id);
        if(pressing(foe))return foe;
    }
    if(recruit.m_guildTimer>0 && world.m_clock>=recruit.m_guildTimer && world.m_clock-recruit.m_guildTimer<450)return nullptr;
    recruit.m_guildTimer=world.m_clock;
    Creature *nearest=nullptr;
    float distance=24.f*24.f;
    for(const auto &entry:world.m_creatures) {
        auto *foe=entry.second;
        if(!pressing(foe))continue;
        const float gap=plasma::Vector<3,float>(foe->m_entityData.position-recruit.m_entityData.position).squaredLength();
        if(gap>=distance || !world.inRange(recruit.m_entityData.position,foe->m_entityData.position,true,24.f))continue;
        distance=gap;nearest=foe;
    }
    return nearest;
}
// ---- 2.2.11: the hall's talk menu and the guild journal --------------------------------------------
// The player (2.2.10): "no talk to me again to sign"; "no quest menu to see accepted quests"; "accepted a guild
// quest ... no map marker". Speaking to the clerk or a desk keeper of a front-desk hall opens a menu on
// the traveler's client (GuildMenuView.inl); its choices arrive here. The journal lists every held job,
// each with a map marker at its real site, and is sent again whenever it changes.
bool hallVisited(World &w,const Creature &p,int x,int y,bool mark) {
    const auto base=traveler::key("nova/guild/visited/v1/",p.m_legacySeal.data());
    if(base.empty())return false;
    const auto key=base+"/"+std::to_string(x)+"_"+std::to_string(y);
    BytesIO bytes;bool found=false;
    if(!w.m_database.readOptional(key,bytes,found))return false;
    if(!found && mark){const char one=1;w.m_database.write(key,&one,1);}
    return found;
}
// The clerk's welcome, by whether this character is on the roll and has been to this branch before
// (the player: NPCs say "you again" to strangers). Sent when the traveler steps up to the desk and when the
// hall's talk menu opens.
void greet(World &w,Creature &p,long long clerk,int x,int y,ServerUpdates &out) {
    Job hello;hello.x=x;hello.y=y;hello.day=w.m_day;
    Member m;bool member=false;
    if(readMember(w,p,m,member) && member){hello.kind=1+guildRank(m.done);hello.subject=m.done;}
    // Patch 727: a roll entry kept before halls were written down (no hall on it) takes the first hall its
    // traveler walks into as home, rather than calling every hall another branch.
    if(member && m.hallX==0 && m.hallY==0){m.hallX=x;m.hallY=y;writeMember(w,p,m);}
    // A first visit stays a first visit for that day (the desk's greeting, then the menu's).
    static std::map<std::string,int> firstDay;
    const auto key=traveler::key("nova/guild/visited/v1/",p.m_legacySeal.data())+"/"+std::to_string(x)+"_"+std::to_string(y);
    bool before=hallVisited(w,p,x,y,true);
    // Patch 725 (the player: "I got my guild membership at the starting one, I took a quest, left, and when i came
    // back they thought I was a member from another branch"): the hall a traveler signed at is never another
    // branch to them, and neither is a hall they first walked into before they were on the roll. The first
    // visit was held as a first visit for the whole day, so signing and coming back the same day was
    // greeted as a stranger from elsewhere.
    const bool home=member && m.hallX==x && m.hallY==y;
    if(!before){if(firstDay.size()>256)firstDay.clear();if(member && !home)firstDay[key]=w.m_day;}
    else if(auto it=firstDay.find(key);it!=firstDay.end() && it->second==w.m_day && !home)before=false;
    if(home)before=true;
    say(w,p,clerk,Greet,hello,out);
    out.scarPassages.back().move=before?1:2;
}
bool hallDoor(World &w,int x,int y,int &hx,int &hy) {
    hx=x;hy=y;
    const auto *record=w.getRecord(x/2048,y/2048);
    if(!record || record->kind!=Region::Record::SceneryCity)return false;
    const auto t=wollay::townPlan(record->seed,x,y,record->radius);
    const int u=wollay::townGuildU+3,v=wollay::townGuildV+9;
    hx=t.cx+(t.turn?v:u);hy=t.cy+(t.turn?u:v);
    return true;
}
namespace {
// Where a bounty's quarry lives near its town (the first sampled habitat), cached per town and quarry.
bool quarrySpot(World &w,int x,int y,int trophy,int &sx,int &sy) {
    static std::map<std::tuple<int,int,int>,std::pair<int,int>> cache;
    const auto key=std::make_tuple(x,y,trophy);
    auto it=cache.find(key);
    if(it==cache.end()) {
        if(cache.size()>256)cache.clear();
        int px=-1,py=-1;
        quarryNear(w,x,y,trophy,&px,&py);
        it=cache.emplace(key,std::make_pair(px,py)).first;
    }
    if(it->second.first<0)return false;
    sx=it->second.first;sy=it->second.second;
    return true;
}
unsigned mixHash(unsigned h,long long v){
    for(int i=0;i<8;++i){h^=unsigned((v>>(i*8))&255);h*=16777619u;}
    return h;
}
// A compass point names the next reachable objective. On a different
// floor point to the way onward, never to a crew through solid rock.
bool fieldWay(World &w,Creature &p,const Job &j,Point &at,JournalWay &step,bool returning=false) {
    const auto &from=p.m_entityData.position;
    step=JournalWay::Waiting;
    auto *z=w.zone(int(from[0])/256,int(from[1])/256);
    if(!z || z->m_depthTrimmed)return false;
    int x,y,f;
    if(!town_depths::locate(w,from,x,y,f)) {
        // The stair's open upper treads have no ceiling and therefore
        // count as outdoors for lighting. They are already on the route.
        if(!town_depths::onTownStair(w,from)) {
            step=returning?JournalWay::Direct:JournalWay::Entrance;
            return false;
        }
        x=z->m_depthTownX;y=z->m_depthTownY;f=0;
    }
    const int goal=returning || x!=j.x || y!=j.y ? -1 : j.floor;
    if(const int d=town_depths::journalStair(w,from,f,goal,at)) {
        step=d<0?JournalWay::Up:JournalWay::Down;
        return true;
    }
    if(f<goal) {
        int level,count;
        const int tag=town_depths::ActorMark|(f<<8)|town_depths::Sentinel;
        if(!town_depths::keeperWay(w,{x,y,tag},at,level,count))return false;
        step=JournalWay::Down;
        return true;
    }
    if(f!=goal)return false;
    if(j.kind==Survey)return town_depths::surveyPoint(w,x,y,f,at);
    if(!(j.flags&(ScoutsSeen|LeftRefuge|EscortFlag|scoutCare(0)|scoutCare(3)))) {
        step=JournalWay::Search;
        return false;
    }
    if(!(j.flags&OuterRefuge)) {
        if(j.flags&EscortFlag)return town_depths::departurePoint(w,x,y,f,2,0,at);
        return town_depths::rescuePoint(w,x,y,f,at);
    }
    // Seek the live pursuers, a scout who needs care, then the bench.
    // If someone fell behind, guide us back to their last safe footing.
    for(int n:{1,2})if(!(j.flags&(1<<n))) {
        if(const auto *foe=w.creatureByID(rescueId(w,p,j,n));foe && foe->m_entityData.hp>0) {
            at=foe->m_entityData.position;return true;
        }
    }
    for(int n:{0,3}) {
        if(trailStage(j,n)==3 || (!needsCare(j,n) && needsCare(j,n==0?3:0)))continue;
        bool known=false;
        if(const auto *c=w.creatureByID(rescueId(w,p,j,n));c && c->m_entityData.hp>0) {
            at=c->m_entityData.position;known=true;
        } else if(j.flags&LeftRefuge)restoreFoot(w,p,j,n,at,known);
        if(!known)continue;
        if(!(j.flags&EscortFlag) || !withinReach(at,p.m_entityData.position,21.f))return true;
    }
    if(j.flags&EscortFlag)return town_depths::departurePoint(w,x,y,f,2,0,at);
    return town_depths::rescueGuide(w,x,y,f,rescueBranch(j.day,x,y),at);
}
// One desk job (Book slot n) as a journal entry.
void journalBook(World &w,Creature &p,const Job &j,int n,ServerUpdates &out,unsigned &hash) {
    unsigned state=NoticeYours;
    if(j.progress>=j.needed)state|=NoticeReady;
    if(j.reward>=17)state|=NoticeHard;
    int mx=j.x,my=j.y,mz=-32768;
    auto step=JournalWay::Direct;
    auto route=[&](bool returning) {
        Point at;
        if(fieldWay(w,p,j,at,step,returning)) {
            if(step==JournalWay::Waiting)step=JournalWay::Direct;
            mx=int(at[0]);my=int(at[1]);mz=std::clamp(int(at[2]),-32767,32767);
        } else if(step==JournalWay::Search || step==JournalWay::Waiting) {
            // Neither a search area nor an unloaded section has a point
            // target. In particular, do not substitute the street above.
            mx=my=0;
        }
    };
    // Patch 750 (the player: a collect quest "still tells you the steps to find the materials"): goods to be found in
    // the wild are marked only where they are to be brought (the game shows that once the pack holds them).
    // Before, a herb order marked the nearest patch, and parts of a beast marked where the beast lives.
    const bool gathered=materials(j) && j.subject!=CrewSupper;
    if((state&NoticeReady) || gathered) {
        hallDoor(w,j.x,j.y,mx,my);
        // Patch 712: work asked face to face (the messenger's plea) is finished with the one who asked.
        if(n==4)if(const auto *asker=w.creatureByID(residentId(j.x,j.y,Messenger)); asker && asker->m_entityData.hp>0) {
            mx=int(asker->m_entityData.position[0]);my=int(asker->m_entityData.position[1]);
        }
        route(true);
    }
    else if(j.kind==Cull) {
        if(!quarrySpot(w,j.x,j.y,j.subject,mx,my)){mx=j.x;my=j.y;}
    } else if(j.kind==Supply) {
        hallDoor(w,j.x,j.y,mx,my); // a crew's supper: laid at the factor's desk
    } else if(j.kind==Survey || j.kind==Rescue) {
        route(false);
    }
    say(w,p,residentId(j.x,j.y,deskRole(n)),JournalEntry,j,out);
    auto &e=out.scarPassages.back();
    e.position=Point(Fixed(j.x),Fixed(j.y),Fixed(j.day));
    e.deepest=(static_cast<long long>(mx)<<32)|unsigned(my);
    e.depth|=(static_cast<long long>(mz+32768)<<32)|(static_cast<long long>(step)<<48);
    if(materials(j))e.move|=((j.flags>>PreviousMaterialShift)&0x7ff)<<16;
    if(j.kind==Rescue && (j.flags&EscortFlag))e.move|=1<<28;
    e.anchor=static_cast<long long>(unsigned(j.reward))|(static_cast<long long>(state&255)<<32)|
             (static_cast<long long>((std::max)(0,j.needed)&255)<<40)|(static_cast<long long>(n)<<48)|
             (static_cast<long long>(255)<<56);
    for(long long v:{static_cast<long long>(n),static_cast<long long>(j.kind),static_cast<long long>(j.progress),
                     static_cast<long long>(j.needed),e.deepest,e.depth,static_cast<long long>(e.move),static_cast<long long>(state)})hash=mixHash(hash,v);
}
void buildJournal(World &w,Creature &p,const Book *book,ServerUpdates &out,unsigned &hash,int &count) {
    hash=2166136261u;count=0;
    if(book)for(int n=0;n<NoticeCount;++n)if(book->jobs[n].kind){journalBook(w,p,book->jobs[n],n,out,hash);++count;}
    scenarioJournal(w,p,out,hash,count);
    ServerUpdates::ScarPassage e{};e.player=p.m_id;e.worldSeed=w.getSeed();e.reply=Reply+JournalEnd;
    e.position=Point(Fixed(0),Fixed(0),Fixed(w.m_day));e.move=count;
    out.scarPassages.push_back(e);
}
// Sends the journal when it changed (or when forced, and every 30 s so a late client catches up).
void journalTick(World &w,Creature &p,const Book *book,ServerUpdates &out,bool force) {
    static std::map<long long,std::pair<unsigned,int>> sent;
    ServerUpdates scratch;unsigned hash=0;int count=0;
    buildJournal(w,p,book,scratch,hash,count);
    auto &last=sent[p.m_id];
    if(!force && last.first==hash && w.m_clock>=last.second && w.m_clock-last.second<30000)return;
    last={hash,w.m_clock};
    out.scarPassages.splice(out.scarPassages.end(),scratch.scarPassages);
    if(sent.size()>256){const auto keep=sent[p.m_id];sent.clear();sent[p.m_id]=keep;}
}
// Pays every finished job of this hall at once: the desks' work, then scenarios and expeditions.
void handIn(World &w,Creature &p,Creature &npc,int x,int y,ServerUpdates &out) {
    Member m;bool member=false;
    if(!readMember(w,p,m,member))return;
    Book b;if(!read(w,p,b))return;
    bool paid=false;
    for(int n=0;n<NoticeCount;++n) {
        Job &j=b.jobs[n];
        if(!j.kind || j.x!=x || j.y!=y || j.progress<j.needed)continue;
        Job done=j;j=Job{};
        const int result=payOrder(w,p,b,n,done,out);
        if(!result)return;
        say(w,p,npc.m_id,result,done,out);
        paid=true;
        if(!member)continue;
        const int before=guildRank(m.done);
        m.done=credited(m.done,skill_tree::guildCredit(p),rankCeiling(x,y));writeMember(w,p,m); // 2.2.18: Guild Favor (SkillTreeFx.h)
        if(guildRank(m.done)>before || atCeiling(m.done,rankCeiling(x,y))){Job rank;rank.x=x;rank.y=y;rank.day=w.m_day;rank.kind=1+guildRank(m.done);rank.subject=m.done;say(w,p,npc.m_id,guildRank(m.done)>before?RankUp:RankCeiling,rank,out);}
    }
    for(int guard=0;guard<4 && scenarioPayout(w,p,npc,x,y,m,out);++guard)paid=true;
    if(!paid) {
        Job none;none.x=x;none.y=y;none.day=w.m_day;
        for(const auto &j:b.jobs)if(j.kind)++none.subject;
        say(w,p,npc.m_id,NothingDue,none,out);
    }
}
void abandon(World &w,Creature &p,int slot) {
    if(slot>=0 && slot<NoticeCount) {
        Book b;if(!read(w,p,b) || !b.jobs[slot].kind)return;
        b.jobs[slot]=Job{};
        write(w,p,b);
        return;
    }
    if(slot>=8 && slot<12)scenarioAbandon(w,p,slot-8);
}
}
void sendJournal(World &w,Creature &p,ServerUpdates &out) {
    if(w.m_client || p.m_legacySeal==traveler::Seal{})return;
    Book b;const bool have=read(w,p,b);
    journalTick(w,p,have?&b:nullptr,out,true);
}
void menu(World &w,Creature &p,const Interaction &in,ServerUpdates &out) {
    if(w.m_client || !w.m_livingGeography || p.m_entityData.hostilityType!=HostilityPlayer || p.m_entityData.hp<=0 ||
       p.m_legacySeal==traveler::Seal{} || (in.homeRevision&0xffff0000)!=MenuCode)return;
    const int action=(in.homeRevision>>8)&255,arg=in.homeRevision&255;
    if(action==MenuJournal){sendJournal(w,p,out);return;}
    if(action==MenuAbandon) {
        Book held;ServerUpdates pages;unsigned hash=0;int count=0;
        const bool have=read(w,p,held);
        buildJournal(w,p,have?&held:nullptr,pages,hash,count);
        for(const auto &e:pages.scarPassages) {
            if(e.reply==Reply+JournalEntry && journal_page::matches(e,in,arg)){abandon(w,p,arg);break;}
        }
        sendJournal(w,p,out);return;
    }
    if(action==MenuBid){auctionBid(w,p,arg,out);return;} // patch 731: the capital's auction (CapitalAuction.inl)
    if(action==MenuRoyal) { // patch 731: the traveler's "Accept the charge" (QuestScenarios.inl royalAudience)
        for(auto &entry:w.m_creatures) {
            auto *c=entry.second;
            if(!c || c==&p || !settlement_voices::monarch(c->m_entityData.questZone[2]) || !(c->m_entityData.spawnSlot==in.position) ||
               c->m_entityData.hp<=0 || !withinReach(p.m_entityData.position,c->m_entityData.position,9.f))continue;
            royalAudience(w,p,*c,out,true);break;
        }
        return;
    }
    if(action==MenuDuel) { // patch 725: the challenger's "Fight" (QuestScenarios.inl scenarioTalk)
        for(auto &entry:w.m_creatures) {
            auto *c=entry.second;
            if(!c || c==&p || (c->m_id>>56)!=0x71 || !(c->m_entityData.spawnSlot==in.position) || c->m_entityData.hp<=0)continue;
            scenarioTalk(w,p,*c,out,true);break;
        }
        return;
    }
    // Everything else is asked of a hall's clerk or desk keeper, face to face.
    Creature *npc=nullptr;
    for(auto &entry:w.m_creatures) {
        auto *c=entry.second;
        if(!c || c==&p || !(c->m_entityData.spawnSlot==in.position) || c->m_entityData.hp<=0 || !actor(c->m_entityData.questZone[2]))continue;
        if(!withinReach(p.m_entityData.position,c->m_entityData.position,6.5f))continue;
        npc=c;break;
    }
    if(!npc)return;
    const int role=npc->m_entityData.questZone[2]&255;
    if(action==MenuHire) { // patch 725: "Hire for 70 copper", answered on the traveler's screen
        Book b;
        if(hiring(role) && read(w,p,b)) {
            p.m_guildActive=1;hire(w,p,*npc,role,b,out,true);
        }
        return;
    }
    if(role!=Clerk && !(role>=Warden && role<=Cartographer) && role!=Messenger)return;
    const int x=npc->m_entityData.questZone[0],y=npc->m_entityData.questZone[1];
    if(!frontDesk(w,x,y))return;
    p.m_guildActive=1;
    Job about;about.x=x;about.y=y;about.day=w.m_day;
    switch(action) {
    case MenuJoin: {
        Member m;bool member=false;
        if(!readMember(w,p,m,member))return;
        if(member) {
            about.kind=1+guildRank(m.done);about.subject=m.done;
            say(w,p,npc->m_id,Branch,about,out);
        } else {
            m=Member{};m.joined=w.m_day;m.hallX=x;m.hallY=y;
            if(!writeMember(w,p,m))return;
            say(w,p,npc->m_id,Signed,about,out);
            hallVisited(w,p,x,y,true);
        }
        postBoard(w,p,x,y,out);
        break;
    }
    case MenuBoard:
        if(arg==1)greet(w,p,npc->m_id,x,y,out); // the menu opening: the speaker's welcome
        postBoard(w,p,x,y,out);
        break;
    case MenuHandIn: handIn(w,p,*npc,x,y,out);postBoard(w,p,x,y,out);break;
    case MenuStanding: {
        Member m;bool member=false;
        if(!readMember(w,p,m,member))return;
        if(member){about.kind=1+guildRank(m.done);about.subject=m.done;say(w,p,npc->m_id,ClerkHow,about,out);}
        else say(w,p,npc->m_id,NotMember,about,out);
        postBoard(w,p,x,y,out);
        break;
    }
    case MenuAccept: acceptNotice(w,p,x,y,arg,plasma::Vector<3,float>(npc->m_entityData.position),out,npc->m_id);break;
    case MenuDismiss: dismiss(w,p,npc->m_id,about,out);break;
    default: return;
    }
    sendJournal(w,p,out);
}
void tick(World &w,Creature &p,int ms,ServerUpdates &out){
    if(w.m_client||p.m_entityData.hostilityType!=HostilityPlayer||p.m_entityData.hp<=0||p.m_legacySeal==traveler::Seal{}||(p.m_guildActive==0 && p.m_guildRollSent))return;
    if((p.m_guildTimer+=ms)<1500)return;p.m_guildTimer=0;
    Book b;if(!read(w,p,b))return;bool active=b.hired!=0;
    if(!p.m_guildRollSent) {
        // Patch 739: marks earned under the old books are paid out in coin, once.
        if(b.marks>0) {
            const int old=b.marks;b.marks=0;
            if(write(w,p,b))coinPassage(w,p,CoinPaid,coin(old),out,1);else b.marks=old;
        }
        for(int i=0;i<5;++i) {
            const auto &job=b.jobs[i];
            say(w,p,0,job.kind?CarriedOrder:EmptyLine,job,out);
            if(!job.kind)out.scarPassages.back().depth=i;
        }
        // 2.2.11: the traveler's standing on the one guild roll, for the HUD and the character
        // sheet's rank emblem, wherever they are.
        Member m;bool member=false;
        if(w.m_livingGeography && readMember(w,p,m,member) && member) {
            Job standing;standing.x=m.hallX;standing.y=m.hallY;standing.day=w.m_day;
            standing.kind=1+guildRank(m.done);standing.subject=m.done;
            say(w,p,residentId(m.hallX,m.hallY,Clerk),Standing,standing,out);
            auto &e=out.scarPassages.back();
            e.anchor=m.joined;e.depth=(static_cast<long long>(m.hallX)<<32)|unsigned(m.hallY);
        }
        p.m_guildRollSent=true;
    }
    restoreHire(w,p,b);
    for(auto &j:b.jobs){
        if(!j.kind)continue;active=true;
        if(j.progress>=j.needed)continue;
        gatherOrder(w,j,out,false);
        if(j.kind==Supply)specimenOrder(w,p,j);
        if(j.kind==Survey || j.kind==Rescue){
            int x,y,f;if(!town_depths::locate(w,p.m_entityData.position,x,y,f)||x!=j.x||y!=j.y||f!=j.floor)continue;
            if(j.kind==Rescue){rescue(w,p,b,j,out);continue;}
            if(!(j.flags&1) && town_depths::openSurvey(w,x,y,f,out)){j.flags|=1;write(w,p,b);}
            if(!w.m_livingGeography && town_depths::inSurvey(w,p.m_entityData.position,x,y,f)){j.progress=1;write(w,p,b);}
        }
    }
    // 2.2.11: scenario and expedition work keeps the tick running too, and the journal (with its map
    // markers) follows every change: progress, a site settling, a job expiring.
    if(w.m_livingGeography) {
        if(!active && scenarioHeld(w,p))active=true;
        journalTick(w,p,&b,out,false);
    }
    p.m_guildActive=active?1:0;
}
} }
// 2.2.9 guild scenarios and dungeon expeditions (notes229/quest-scenarios.md).
#include "QuestScenarios.inl"
