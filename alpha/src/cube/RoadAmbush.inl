#include "cube/RoadAmbush.h"
#include "cube/SupplyRuns.h"
#include "cube/GratefulAdventurers.h"
namespace cube { namespace roadstory { struct Memory; } namespace ecology { struct DeepMemory; } }
#include "cube/CombatBehavior.h"
#include "cube/WalkPathBehavior.h"
#include "cube/WollayCrown.h"
#include "cube/WollayDifficulty.h"
#include "cube/WollayGoods.h"
#include "cube/NightRoster.h"
#include "cube/NightTrace.h"
#include <map>
#include <set>
#include <vector>
#include <string>
#include <cstdio>
// Road ambushes and roadside bandit camps (2.2.9). Included at the end of WollayEcology.cpp;
// RoadAmbush.h describes the tag and the shared calls, notes229/ambushes.md the design.
//
// Host only, revision-7 living worlds. A traveler on an open road (a road block over natural
// fill: no town street, no bridge deck) rolls once per ten seconds of road travel against a
// hash of the world seed, the game minute and the road cell: 1 in 1300 by day and 1 in 450 at
// night, after at least 45 real minutes and 20 minutes of road travel since the last ambush
// (and 10 road minutes into a session). Never within 640 blocks of the first town, nor within
// 1400 of it below level 5, nor in or near a town. Expected: about once per 2-3 hours of road
// travel. The band (1-5 by the traveler's level, with a leader from level 2) springs from cover
// beside the road: the first spot ahead and to the side whose line from the traveler's eyes is
// broken by trees, rocks or the lie of the land. Rare variants: a staged broken cart whose
// carter calls for help (the bait, 1 in 6 from level 3), archers on higher ground (1 in 4 from
// level 5). Members are runtime creatures (no zone spawn, nothing saved); the cart is runtime
// blocks, taken away when the encounter ends.
namespace cube { namespace ambush {
namespace {
using APos=plasma::Vector<3,Fixed>;
using AVec=plasma::Vector<3,float>;
using Tone=plasma::Vector<3,unsigned char>;
constexpr unsigned Salt=0x726f6262u;            // "robb"
constexpr long long IdBase=0x4142000000000000ll; // runtime ids: IdBase | serial << 8 | member
constexpr int NoGround=-100000;
constexpr int MaxBands=6;

bool hosted(World &w) { return !w.m_client && w.m_livingGeography && w.m_marketTerritories>=7; }
bool nightHours(int ms) { return ms>=19*3600000 || ms<5*3600000; }
bool natural(int t) { return t==BlockGrass || t==BlockGround || t==BlockSand || t==BlockSnow || t==BlockRock; }
long long sq(long long v) { return v*v; }
long long starterDistance2(int x,int y) { return sq((long long)x-wollay::StarterX)+sq((long long)y-wollay::StarterY); }

bool inTown(World &w,int x,int y) {
    if(wollay::crownCivicGround(x,y)) return true;
    const int rx=x/BlocksPerSceneryRecord,ry=y/BlocksPerSceneryRecord;
    for(int dx=-1;dx<=1;++dx) for(int dy=-1;dy<=1;++dy) {
        const auto *r=w.getRecord(rx+dx,ry+dy);
        if(!r || r->kind!=Region::Record::SceneryCity) continue;
        const long long reach=(long long)r->radius+72;
        if(sq((long long)x-int(r->center[0]))+sq((long long)y-int(r->center[1]))<reach*reach) return true;
    }
    return false;
}

// The natural ground of column x,y between z high and low with an open body above it and no
// water at or beside the feet (ShoreSense's rule), else NoGround.
int groundTop(World &w,int x,int y,int high,int low) {
    for(int z=high;z>=low;--z) {
        const Block &b=w.getBlock(x,y,z,nullptr);
        if(b.blockType()==BlockWater || b.blockType()==BlockWet) return NoGround;
        if(!b.isSolid()) continue;
        if(!natural(b.blockType()) || b.isInterior()) return NoGround;
        for(int h=1;h<=3;++h) if(w.getBlock(x,y,z+h,nullptr).blockType()!=BlockAir) return NoGround;
        const int beside[][2]={{1,0},{-1,0},{0,1},{0,-1}};
        for(const auto &s:beside) {
            const int t=w.getBlock(x+s[0],y+s[1],z+1,nullptr).blockType();
            if(t==BlockWater || t==BlockWet) return NoGround;
            if(w.getBlock(x+s[0],y+s[1],z,nullptr).blockType()==BlockWater) return NoGround;
        }
        return z;
    }
    return NoGround;
}

bool hidden(World &w,const APos &eye,const APos &spot) {
    const AVec d(spot-eye);
    const int steps=int(d.length()*2.f)+1;
    for(int i=1;i<steps;++i) {
        const APos p=eye+APos(d*(float(i)/float(steps)));
        if(w.getBlock(p[0],p[1],p[2],nullptr).isSolid()) return true;
    }
    return false;
}

int feetOf(const Creature &c) {
    const auto &e=c.m_entityData;
    return int(e.position[2]-Fixed(e.appearance.size[2]*.5f-.05f));
}

// A road block under the traveler that lies on natural fill: an open country road or footpath,
// never a bridge deck (timber or ashlar beneath) or a street over a cellar.
bool onOpenRoad(World &w,const Creature &p) {
    const auto &e=p.m_entityData;
    const int x=int(e.position[0]),y=int(e.position[1]),feet=feetOf(p);
    for(int z=feet-1;z>=feet-2;--z) {
        const Block &b=w.getBlock(x,y,z,nullptr);
        if(b.blockType()==BlockRoad) {
            const Block &under=w.getBlock(x,y,z-1,nullptr);
            return under.isSolid() && under.blockType()!=BlockBuilding && under.blockType()!=BlockRoad && !under.isInterior();
        }
        if(b.isSolid()) return false;
    }
    return false;
}

void heading(const Creature &p,float &hx,float &hy) {
    const auto &e=p.m_entityData;
    float vx=e.velocity[0],vy=e.velocity[1];
    float len=std::sqrt(vx*vx+vy*vy);
    if(len<.5f) {
        const float r=e.rotation[2]*.0174533f;
        vx=-std::sin(r);vy=std::cos(r);len=1.f;
    }
    hx=vx/len;hy=vy/len;
}

Creature *nearestPlayer(World &w,const std::list<Creature *> &players,const APos &at,float &d2) {
    Creature *best=nullptr;d2=1e30f;
    for(auto *p:players) {
        if(!p || p->m_entityData.hp<=0) continue;
        const float d=AVec(p->m_entityData.position-at).squaredLength();
        if(d<d2){d2=d;best=p;}
    }
    return best;
}

// A bandit fights like any Alpha humanoid (CombatBehavior). A follower with the nerve to run
// breaks off below a fifth of its health and runs from the nearest traveler, then leaves once
// out of sight (despawn at 21 blocks). The bait stands at its cart until the trap is sprung; a
// camper sits by the fire until a traveler comes within 20 blocks or strikes.
class BanditWay final : public Behavior {
public:
    explicit BanditWay(bool mayFlee):fight(22.f),flee(mayFlee) {}
    Behavior *clone() override { return new BanditWay(flee); }
    bool Update(Creature *c,World *w,int ms,ServerUpdates *out) override {
        auto &e=c->m_entityData;
        const int t=e.questZone[2];
        const int role=roleOf(t),phase=phaseOf(t);
        // Patch 733 (SupplyRuns.inl): a robber going for a set-down crate, or making off with it.
        if(role==Robber && e.hp>0 && supply::robberStep(c,w,ms,out)) return true;
        if(phase==Lurking && (role==Bait || role==Camper)) {
            c->clearPath();e.acceleration={0,0,0};
            if(role==Camper) {
                Creature *seen=nullptr;float best=400.f;
                for(auto &entry:w->m_creatures) {
                    auto *p=entry.second;
                    if(!p || p->m_entityData.hostilityType!=HostilityPlayer || p->m_entityData.hp<=0) continue;
                    const float d=AVec(p->m_entityData.position-e.position).squaredLength();
                    if(d<best){best=d;seen=p;}
                }
                if(!c->m_aggro.empty() || seen) {
                    e.questZone[2]=rephase(t,Sprung);
                    if(e.currentAbility==AbilitySit) e.currentAbility=AbilityNone;
                    if(seen) c->m_aggro[seen->m_id]+=2.f;
                    return fight.Update(c,w,ms,out);
                }
                e.currentAbility=AbilitySit;
            }
            if(role==Bait) {
                // 2.2.17 (the player: the one with the cart "just stands still"): the stranded carter works
                // at the broken cart while waiting, a few steps round it every seven seconds or so,
                // turned to it (the crate, the loose wheel, the axle), not a figure frozen at the verge.
                if(!anchored){anchor=e.position;anchored=true;}
                static const float round[][2]={{0.f,0.f},{1.3f,.6f},{-1.1f,1.f},{.5f,-1.2f}};
                const unsigned turn=unsigned(w->getClock()/7000)+unsigned(c->m_id&3);
                const auto &o=round[turn%4u];
                APos spot=anchor;spot[0]+=Fixed(o[0]);spot[1]+=Fixed(o[1]);
                const AVec gap(spot-e.position);
                if(gap[0]*gap[0]+gap[1]*gap[1]>.6f*.6f && !WalkPathBehavior::blocked(c,w,spot)) {
                    WalkPathBehavior walk(.5f);walk.m_timer=0;walk.m_path.push_back(spot);walk.Update(c,w,ms,out);
                } else {
                    const AVec cart(anchor-e.position);
                    if(cart[0]*cart[0]+cart[1]*cart[1]>.04f)
                        e.rotation[2]=float(std::atan2(double(-cart[0]),double(cart[1]))*57.2957795);
                    else e.rotation[2]=float(int(turn%4u)*90);
                }
            }
            return true;
        }
        if(flee && !fleeing && phase!=Fled && e.hp>0 && e.hp<c->maxHP()*.2f) {
            fleeing=true;e.questZone[2]=rephase(t,Fled);c->m_despawnDistance=1.f;
        }
        if(fleeing) {
            c->m_aggro.clear();c->m_opponentId=0;c->clearPath();
            if(e.currentAbility!=AbilityNone && e.currentAbility!=AbilityDrink) e.currentAbility=AbilityNone;
            const Creature *from=nullptr;float best=1e30f;
            for(auto &entry:w->m_creatures) {
                auto *p=entry.second;
                if(!p || p->m_entityData.hostilityType!=HostilityPlayer) continue;
                const float d=AVec(p->m_entityData.position-e.position).squaredLength();
                if(d<best){best=d;from=p;}
            }
            if(!from) return true;
            AVec away(e.position-from->m_entityData.position);away[2]=0;
            if(away.squaredLength()<.01f) away=AVec(1,0,0);
            away.normalize();
            e.acceleration=away*80.f;
            e.binaryToggles.fastMovement=true;
            e.rotation[2]=float(std::atan2(double(-away[0]),double(away[1]))*57.2957795);
            return true;
        }
        return fight.Update(c,w,ms,out);
    }
private:
    CombatBehavior fight;
    bool flee,fleeing=false;
    bool anchored=false; APos anchor{}; // 2.2.17: where the carter waits by the cart
};

// Alpha's road-thief look: a rogue's cotton set (the hooded shoulder piece over a tunic),
// an archer's linen, daggers or a longsword; goblins tie a bandanna over the face. The bait
// wears plain clothes and carries nothing until the trap is sprung.
void outfit(Spawn &s,int role,int level,unsigned h,bool armed) {
    Equipment &e=s.equipment;
    Item *all[]={&e.weaponLeft,&e.weaponRight,&e.chest,&e.shoulder,&e.hands,&e.feet,&e.neck,&e.head,&e.ringLeft,&e.ringRight};
    for(Item *it:all) *it=Item();
    auto piece=[&](Item &it,int category,int material,int id) {
        it=Item();it.category=(unsigned char)category;it.material=(unsigned char)material;it.id=(unsigned char)id;
        it.level=(short)level;it.modifier=int(h>>3);it.rarity=0;
    };
    const bool archer=role==Archer;
    if(role==Bait && !armed) {
        piece(e.chest,ItemCategoryChest,ItemMaterialClothing,0);
        s.classType=ClassRogue;
        return;
    }
    const int cloth=archer?ItemMaterialLinen:ItemMaterialCotton;
    piece(e.chest,ItemCategoryChest,cloth,0);
    piece(e.shoulder,ItemCategoryShoulder,cloth,0);
    piece(e.feet,ItemCategoryFeet,cloth,0);
    if((h>>4)&1) piece(e.hands,ItemCategoryHands,cloth,0);
    if(role==Leader) piece(e.neck,ItemCategoryNeck,(h>>6)&1?ItemMaterialGold:ItemMaterialSilver,0);
    if(wollay::fitsHead(wollay::RiverBandanna,s.race)) { e.head=Item();e.head.category=ItemCategoryHeadgear;e.head.id=wollay::RiverBandanna; }
    if(archer) {
        s.classType=ClassRanger;s.specialization=0;
        piece(e.weaponRight,ItemCategoryWeapon,ItemMaterialWood,(h>>7)%3==0?WeaponCrossbow:WeaponBow);
        return;
    }
    s.classType=ClassRogue;s.specialization=(unsigned char)((h>>8)&1);
    if(role==Leader || (h>>9)%4==0) {
        piece(e.weaponRight,ItemCategoryWeapon,ItemMaterialIron,WeaponLongsword);
    } else {
        piece(e.weaponRight,ItemCategoryWeapon,ItemMaterialIron,WeaponDagger);
        piece(e.weaponLeft,ItemCategoryWeapon,ItemMaterialIron,WeaponDagger);
    }
}

const char *const knives[]={"Road Cutpurse","Highway Knife","Hedge Robber","Footpad","Ditch Knife","Roadside Thief"};
const char *const bows[]={"Ridge Bowman","Hedge Archer","Ditch Archer"};
const char *const given[]={"Nell","Garret","Rook","Tamsin","Corvin","Oswin","Kit","Brann","Hale","Wenna","Mags","Tobin"};
const char *const beasts[]={"Fox","Crow","Weasel","Kite","Stoat","Ferret","Magpie","Badger"};
std::string leaderName(unsigned h) {
    std::string name=std::string(given[h%12])+" the "+beasts[(h>>5)%8];
    if(name.size()>15) name=std::string(given[h%12])+" the Fox";
    return name;
}

Creature *raise(World &w,long long id,int role,int level,const APos &ground,int t,bool hostile,unsigned h,
                const std::string &name,float hpScale,float damageScale,bool mayFlee) {
    if(auto *old=w.creatureByID(id)) return old;
    static const int looks[]={RaceHumanMale,RaceHumanFemale,RaceElfMale,RaceElfFemale,RaceDwarfMale,
                              RaceGoblinMale,RaceGoblinFemale,RaceOrcMale,RaceHumanMale,RaceDwarfFemale};
    Spawn s;s.race=looks[(h>>11)%10];s.level=level;s.hostilityType=hostile?HostilityEnemy:HostilityFriendlyNpc;
    if(role==Bait) s.race=(h>>11)&1?RaceHumanFemale:RaceHumanMale;
    fillAppearance(s.race,s.appearance,nullptr);w.equip(&s,false);
    outfit(s,role,level,h,hostile);
    auto *c=new Creature(id);c->reset();
    auto &d=c->m_entityData;
    d.race=s.race;d.classType=s.classType;d.specialization=s.specialization;d.appearance=s.appearance;
    d.equipment=s.equipment;d.multipliers=s.multipliers;
    d.multipliers.hp*=hpScale;d.multipliers.damage*=damageScale;
    d.level=level;d.hostilityType=s.hostilityType;d.rarity=0;
    d.questZone={-1,-1,t};
    d.position=ground;d.position[2]+=Fixed(d.appearance.size[2]*.5f+.05f);d.origin=d.position;
    d.spawnSlot={int(ground[0])/256,int(ground[1])/256,-2-static_cast<int>((id^(id>>30))&0x3fffffff)};
    strncpy_s(d.name,name.c_str(),_TRUNCATE);
    d.hp=c->maxHP();
    c->m_despawnDistance=90.f;
    c->m_behavior=new BanditWay(mayFlee);
    w.m_creatures[id]=c;
    return c;
}

// The leader's sack: coins by level and, from level 2, one stolen thing of about its level.
void sack(World &w,Creature &leader,int level,unsigned h) {
    int coins=12+level*14+int(h%17)*(1+level/4);
    const int copper=coins%100,silver=coins/100%100,gold=coins/10000;
    const int metals[]={ItemMaterialCopper,ItemMaterialSilver,ItemMaterialGold};
    const int amounts[]={copper,silver,gold};
    for(int i=0;i<3;++i) if(amounts[i]>0) {
        Item coin;coin.category=ItemCategoryCoin;coin.id=CoinCoin;coin.material=(unsigned char)metals[i];coin.level=(short)amounts[i];
        leader.m_inventory.add(coin);
    }
    if(level<2) return;
    const int rarity=(h>>13)%4==0?1:0;
    Item stolen=(h>>15)&1?w.randomWeapon(level,rarity,-1):w.randomArmor(level,rarity,-1);
    leader.m_inventory.add(stolen);
}

// A cover spot near from (ahead along hx,hy and to either side), on natural dry ground at the
// road's level (or 2..10 above it for an archer's ridge), outside towns; preferring one the
// traveler's line of sight cannot reach.
bool cover(World &w,const APos &from,int roadZ,float hx,float hy,unsigned h,int i,bool ridge,const APos &eye,APos &out) {
    bool found=false;APos fallback;
    for(int a=0;a<16;++a) {
        const unsigned k=wollay::landHash(h,i*31+a,0x636f76);
        const float along=ridge?float(int(k%15))-3.f:3.f+float(k%9);
        const float side=((k>>8)&1?1.f:-1.f)*(ridge?9.f+float((k>>9)%8):6.f+float((k>>9)%6));
        const int x=int(from[0])+int(std::lround(hx*along-hy*side)),y=int(from[1])+int(std::lround(hy*along+hx*side));
        const int top=ridge?groundTop(w,x,y,roadZ+11,roadZ+2):groundTop(w,x,y,roadZ+3,roadZ-3);
        if(top==NoGround || inTown(w,x,y)) continue;
        const APos spot(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(top+1));
        APos head=spot;head[2]+=Fixed(1.5f);
        if(hidden(w,eye,head)) { out=spot;return true; }
        if(!found){found=true;fallback=spot;}
    }
    if(found) out=fallback;
    return found;
}

struct Piece { int x,y,z; Block block; };
struct Band {
    long long first=0;int count=0,bait=-1;
    long long target=0;
    APos site;
    int playerLevel=1,level=1,members=0,archers=0;bool leader=false,sprung=false,over=false;
    unsigned seed=0;float hx=0,hy=1;
    int ageMs=0,awayMs=0,resendMs=0,doneMs=0;
    std::vector<Piece> wreck;
};
// beatMs: since this traveler's last road happening of any kind (an ambush, a lost caravan, a beset
// caravan, a rival company); every one of them waits RoadBeat after another, so the road stays quiet
// between them (the player: normal travel is quiet travel).
constexpr int RoadBeat=25*60000;
struct Walker { int sinceMs=2700000-900000,roadSince=1200000-600000,roadMs=0,beatMs=RoadBeat; };
struct Camp { int magic=0x43414d50,fx=0,fy=0,fz=0,found=0,cleared=-1000; };
struct CampState { Camp camp;bool loaded=false;int raisedDay=-1,raised=0,killed=0,resendMs=0,tries=0,lastTry=-1;long long first=0; };
}
struct Roads {
    std::shared_ptr<roadstory::Memory> stories;
    std::shared_ptr<ecology::DeepMemory> deepMimics;
    std::vector<Band> bands;
    std::map<long long,Walker> walkers;
    std::map<long long,CampState> camps;
    unsigned serial=0;
    int lastScan=0;
};
namespace {
Roads &roads(World &w) {
    if(!w.m_roadAmbushes)w.m_roadAmbushes=std::make_shared<Roads>();
    return *w.m_roadAmbushes;
}
// The shared road beat (Walker::beatMs): may a happening start for this traveler, and one did.
bool roadQuietLongEnough(World &w,long long traveler) {
    auto &walkers=roads(w).walkers;auto it=walkers.find(traveler);
    return it==walkers.end() || it->second.beatMs>=RoadBeat;
}
void roadHappened(World &w,long long traveler) { roads(w).walkers[traveler].beatMs=0; }
void sendPiece(const Piece &p,const Block &b,World &w,ServerUpdates &out) {
    Zone::CubeChange change;change.position={p.x,p.y,p.z};change.block=b;change.day=w.m_day;
    out.blocks.push_back(change);
}

// The staged cart: a timber bed on its side at the verge, a wheel off its axle, a spilled crate
// and a torn tarp. Runtime blocks only, laid where there was air on natural ground.
bool stageCart(World &w,Band &b,const APos &from,int roadZ,unsigned h,APos &carter,ServerUpdates &out) {
    const Tone timber(112,82,54),dark(70,52,38),crate(140,106,68),tarp(190,178,146);
    for(int a=0;a<6;++a) {
        const unsigned k=wollay::landHash(h,a,0x63617274);
        const float along=9.f+float(k%5),side=((k>>4)&1?1.f:-1.f)*(3.f+float((k>>5)%2));
        const float s=side>0?1.f:-1.f;
        auto cell=[&](float u,float v,int &x,int &y) {
            x=int(from[0])+int(std::lround(b.hx*(along+u)-b.hy*(side+s*v)));
            y=int(from[1])+int(std::lround(b.hy*(along+u)+b.hx*(side+s*v)));
        };
        std::vector<Piece> plan;bool fit=true;
        auto lay=[&](float u,float v,int lift,const Tone &tone) {
            int x,y;cell(u,v,x,y);
            const int top=groundTop(w,x,y,roadZ+2,roadZ-2);
            if(top==NoGround || inTown(w,x,y)) { fit=false;return; }
            plan.push_back({x,y,top+lift,Block(tone,BlockBuilding)});
        };
        for(int u=0;u<3;++u) for(int v=0;v<2;++v) lay(float(u),float(v)+1.f,1,u==1 && v==1?dark:timber);
        lay(1.f,1.f,2,crate);lay(2.f,2.f,2,tarp);
        lay(3.f,1.f,1,dark);lay(3.f,1.f,2,dark);   // the wheel leaning on the bed
        lay(-1.f,2.f,1,timber);                    // the snapped axle
        lay(4.f,3.f,1,crate);                      // a crate tumbled into the grass
        int cx,cy;cell(1.f,-.5f,cx,cy);
        const int ct=groundTop(w,cx,cy,roadZ+2,roadZ-2);
        if(!fit || ct==NoGround) continue;
        for(const auto &p:plan) if(w.getBlock(p.x,p.y,p.z,nullptr).blockType()!=BlockAir) { fit=false;break; }
        if(!fit) continue;
        for(const auto &p:plan) { w.setBlock(p.x,p.y,p.z,p.block,nullptr);sendPiece(p,p.block,w,out); }
        b.wreck=plan;
        carter=APos(Fixed(cx)+.5f,Fixed(cy)+.5f,Fixed(ct+1));
        return true;
    }
    return false;
}
void clearCart(World &w,Band &b,ServerUpdates &out) {
    const Block air(Tone(0,0,0),BlockAir);
    for(const auto &p:b.wreck) {
        const Block &now=w.getBlock(p.x,p.y,p.z,nullptr);
        if(now.blockType()!=BlockBuilding || !(now.color==p.block.color)) continue;
        w.setBlock(p.x,p.y,p.z,air,nullptr);sendPiece(p,air,w,out);
    }
    b.wreck.clear();
}

void dust(const APos &at,ServerUpdates &out) {
    ServerUpdates::ParticlePacket puff;puff.type=ParticleGlow;puff.count=6;puff.size=.3f;puff.spread=.9f;
    puff.position=at+APos(0,0,Fixed(.4f));puff.color={.42f,.36f,.27f,.55f};puff.acceleration={0,0,.6f};
    out.particles.push_back(puff);
}

// The band springs: each member from its own cover, leaping toward the traveler.
void spring(World &w,Band &b,Creature &p,ServerUpdates &out) {
    const auto &e=p.m_entityData;
    const int roadZ=feetOf(p);
    APos eye=e.position;eye[2]+=Fixed(e.appearance.size[2]*.35f);
    const APos from=b.bait>=0?b.site:e.position;
    const int P=b.playerLevel;
    const float hpScale=P<=2?.75f:P<=5?.9f:1.f,damageScale=P<=2?.55f:P<=5?.8f:1.f;
    int spoken=b.bait>=0?1:0;
    for(int i=0;i<b.members;++i) {
        const long long id=b.first+b.count;
        const unsigned h=wollay::landHash(b.seed,i,0x6d656d);
        const bool isLeader=b.leader && i==0;
        const bool archer=!isLeader && i>=b.members-b.archers;
        APos spot;
        if(!cover(w,from,roadZ,b.hx,b.hy,h,i,archer,eye,spot) &&
           !(archer && cover(w,from,roadZ,b.hx,b.hy,h,i,false,eye,spot))) continue;
        const int role=isLeader?Leader:archer?Archer:Knife;
        bool speak=spoken==0 && (isLeader || i==0);
        if(speak) ++spoken;
        const int level=(std::max)(1,b.level-(isLeader?0:int((h>>3)&1)*(P>2?1:0)));
        std::string name=isLeader?leaderName(h):archer?std::string(bows[h%3]):std::string(knives[h%6]);
        // 2.2.39: line 0x7f is the turned rival's (RoadStories.h bitterLeader); others keep clear of it.
        int line=int(h>>17)&0x7f;if(line==0x7f) line=0x7e;
        if(isLeader && roadstory::bitterLeader(w,name)) { line=0x7f;if(!speak){speak=true;++spoken;} }
        auto *c=raise(w,id,role,level,spot,tag(role,Sprung,speak,line),true,h,name,
                      hpScale*(isLeader && P>=6?1.5f:1.f),damageScale,!isLeader && ((h>>20)&1));
        ++b.count;
        auto &d=c->m_entityData;
        c->m_aggro[p.m_id]=2.f;
        if(isLeader || (!b.leader && i==0)) sack(w,*c,level,h);
        // Out of cover: a leap toward the road (archers hold their ground).
        if(!archer) {
            AVec to(e.position-d.position);to[2]=0;
            if(to.squaredLength()>.01f) to.normalize();
            d.velocity=AVec(to[0]*5.f,to[1]*5.f,11.f);
            d.rotation[2]=float(std::atan2(double(-to[0]),double(to[1]))*57.2957795);
        }
        dust(spot,out);
    }
    b.sprung=true;
}

bool begin(World &w,Creature &p,unsigned roll,ServerUpdates &out) {
    auto &list=roads(w).bands;
    const unsigned h=wollay::landHash(roll,0x62616e,7); // the roll passed a modulus; mix it for the band
    if(int(list.size())>=MaxBands) return false;
    Band b;
    b.seed=h;b.target=p.m_id;b.site=p.m_entityData.position;
    heading(p,b.hx,b.hy);
    const int P=(std::max)(1,int(p.m_entityData.level));
    b.playerLevel=P;
    const unsigned r=h>>3;
    b.members=P<=1?1+int(r%2):P<=4?2+int(r%2):P<=9?2+int(r%3):P<=19?3+int(r%2):3+int(r%3);
    b.leader=P>=2;
    const int variant=int((h>>7)%12);
    const bool bait=P>=3 && variant<2;
    const bool ridge=P>=5 && variant>=2 && variant<5;
    b.archers=ridge?(P>=10?2:1):0;
    if(b.archers>=b.members) b.archers=b.members-1;
    const auto &q=p.m_entityData.position;
    const int region=wollay::encounterLevel(w.m_generationSeed,int(q[0]),int(q[1]),h>>11,w.m_compactSettlements,w.m_livingGeography);
    b.level=std::clamp(region,(std::max)(1,P-3),P<=2?P:P+1);
    b.first=IdBase|(static_cast<long long>(++roads(w).serial&0xffffff)<<8);
    if(bait) {
        APos carter;
        if(stageCart(w,b,q,feetOf(p),h,carter,out)) {
            b.bait=0;b.site=carter;
            raise(w,b.first,Bait,b.level,carter,tag(Bait,Lurking,true,int(h>>17)),false,h,"Stranded Carter",
                  P<=5?.9f:1.f,P<=5?.8f:1.f,false);
            b.count=1;
        }
    }
    if(b.bait<0) spring(w,b,p,out);
    if(b.count==0) { if(!b.wreck.empty()) clearCart(w,b,out); return false; }
    list.push_back(b);
    return true;
}

void endBand(World &w,Band &b) {
    for(int i=0;i<b.count;++i)
        if(auto *c=w.creatureByID(b.first+i)) if(c->m_entityData.hp>0) c->m_despawnDistance=1.f;
    b.over=true;
}

void runBands(World &w,const std::list<Creature *> &players,ServerUpdates &out) {
    auto &list=roads(w).bands;
    for(auto &b:list) {
        b.ageMs+=500;
        float d2;nearestPlayer(w,players,b.site,d2);
        if(b.over) {
            // The cart goes once nobody is close enough to watch it go (or after two minutes).
            b.doneMs+=500;
            if(!b.wreck.empty() && (d2>48.f*48.f || b.doneMs>120000)) clearCart(w,b,out);
            continue;
        }
        if(d2<80.f*80.f) b.awayMs=0; else b.awayMs+=500;
        int alive=0;
        for(int i=0;i<b.count;++i) if(auto *c=w.creatureByID(b.first+i)) if(c->m_entityData.hp>0) ++alive;
        if(!b.sprung && b.bait>=0) {
            auto *carter=w.creatureByID(b.first);
            auto *mark=w.creatureByID(b.target);
            if(!carter || carter->m_entityData.hp<=0) { endBand(w,b);continue; }
            const Creature *close=nullptr;
            for(auto *p:players) if(p && p->m_entityData.hp>0 &&
                AVec(p->m_entityData.position-carter->m_entityData.position).squaredLength()<6.5f*6.5f) close=p;
            if(close) {
                auto &d=carter->m_entityData;
                d.hostilityType=HostilityEnemy;
                d.questZone[2]=rephase(d.questZone[2],Sprung);
                d.classType=ClassRogue;
                Item knife;knife.category=ItemCategoryWeapon;knife.id=WeaponDagger;knife.material=ItemMaterialIron;knife.level=(short)d.level;
                d.equipment.weaponRight=knife;d.equipment.weaponLeft=knife;
                carter->m_aggro[close->m_id]=2.f;
                b.target=close->m_id;
                auto *victim=w.creatureByID(close->m_id);
                if(victim) spring(w,b,*victim,out);
                (void)mark;
            }
        }
        // Late arrivals see the cart too.
        if(!b.wreck.empty() && (b.resendMs+=500)>=10000) {
            b.resendMs=0;
            for(const auto &p:b.wreck)
                if(w.getBlock(p.x,p.y,p.z,nullptr).color==p.block.color) sendPiece(p,p.block,w,out);
        }
        if(b.sprung && alive==0 && b.count>0) roadstory::roadCleared(w,int(b.site[0]),int(b.site[1])); // 2.2.39: a beaten band quiets its road
        if(b.awayMs>45000 || (b.sprung && alive==0) || (!b.sprung && b.ageMs>240000 && d2>60.f*60.f) || b.ageMs>900000) endBand(w,b);
    }
    for(size_t i=0;i<list.size();) {
        if(list[i].over && list[i].wreck.empty()) { list[i]=list.back();list.pop_back(); }
        else ++i;
    }
}

// --- Roadside camps -------------------------------------------------------------------
// One 512-block road cell in 72 keeps a bandit camp somewhere beside its road (seeded by the
// world). The first traveler to pass on that road fixes the spot (saved under
// nova/ambush/v1/camp/<cell>); from then on its fire smokes and its tents stand while anyone
// is near, and three or four bandits sit round it. Killing them all leaves the camp cold: the
// tents stand two more days, the camp is empty for ten, then a new band moves in.
long long cellKey(int cx,int cy){return (static_cast<long long>(cx)<<32)|unsigned(cy);}
std::string campKey(int cx,int cy){char text[48];std::snprintf(text,sizeof(text),"nova/ambush/v1/camp/%d_%d",cx,cy);return text;}
bool campCell(World &w,int cx,int cy){return wollay::landHash(unsigned(w.m_generationSeed)^0x63616d70u^Salt,cx,cy)%72u==0u;}
CampState &campState(World &w,int cx,int cy) {
    auto &s=roads(w).camps[cellKey(cx,cy)];
    if(!s.loaded && w.m_database.isOpen()) {
        s.loaded=true;BytesIO data;bool found=false;
        if(w.m_database.readOptional(campKey(cx,cy),data,found) && found && data.size()==int(sizeof(Camp))) {
            Camp c;data.read(&c,sizeof(c));
            if(c.magic==Camp().magic) s.camp=c;
        }
    }
    return s;
}
void keepCamp(World &w,int cx,int cy,const Camp &c) {
    if(w.m_database.isOpen()) w.m_database.write(campKey(cx,cy),reinterpret_cast<const char*>(&c),sizeof(c));
}

std::vector<Piece> campPieces(World &w,int fx,int fy,int fz,unsigned seed) {
    std::vector<Piece> pieces;
    const Tone stone(118,114,108),charcoal(40,32,28),hideA(126,102,76),hideB(108,86,62),pole(86,64,44),crate(140,106,68);
    // The natural ground under a camp column, looking through the camp's own blocks, so the
    // same pieces come back when the camp is re-laid or struck.
    auto lay=[&](int x,int y,int lift,const Tone &tone) {
        for(int z=fz+4;z>=fz-3;--z) {
            const Block &b=w.getBlock(x,y,z,nullptr);
            if(b.blockType()==BlockWater || b.blockType()==BlockWet) return;
            if(!b.isSolid() || b.blockType()==BlockBuilding) continue;
            if(!natural(b.blockType()) || b.isInterior() || std::abs(z-fz)>2) return;
            pieces.push_back({x,y,z+lift,Block(tone,BlockBuilding)});
            return;
        }
    };
    // The fire ring.
    const int ring[][2]={{2,0},{-2,0},{0,2},{0,-2},{1,1},{-1,1},{1,-1},{-1,-1}};
    for(const auto &r:ring) lay(fx+r[0],fy+r[1],1,stone);
    lay(fx,fy,1,charcoal);
    // Three tents round it, each an A-frame of hides on poles, its mouth to the fire.
    const float turn=float(seed%360)*.0174533f;
    for(int t=0;t<3;++t) {
        const float a=turn+float(t)*2.0944f;
        const float ox=std::cos(a)*6.5f,oy=std::sin(a)*6.5f;
        const float ax=-std::sin(a),ay=std::cos(a); // along the tent
        const float nx=std::cos(a),ny=std::sin(a);  // across (outward)
        for(int u=-1;u<=2;++u) {
            for(int v=-1;v<=1;++v) {
                const int x=fx+int(std::lround(ox+ax*float(u)+nx*float(v))),y=fy+int(std::lround(oy+ay*float(u)+ny*float(v)));
                if(v==0) lay(x,y,2,(u==-1 || u==2)?pole:hideA);
                else lay(x,y,1,(u+t)%2?hideA:hideB);
            }
        }
    }
    // Stolen goods by the first tent.
    const float a=turn+1.0472f;
    lay(fx+int(std::lround(std::cos(a)*4.f)),fy+int(std::lround(std::sin(a)*4.f)),1,crate);
    lay(fx+int(std::lround(std::cos(a)*4.f)),fy+int(std::lround(std::sin(a)*4.f)),2,crate);
    return pieces;
}

void unlayCamp(World &w,int fx,int fy,int fz,unsigned seed,ServerUpdates &out) {
    const Block air(Tone(0,0,0),BlockAir);
    for(const auto &p:campPieces(w,fx,fy,fz,seed)) {
        const Block &now=w.getBlock(p.x,p.y,p.z,nullptr);
        if(now.blockType()==BlockBuilding && now.color==p.block.color) { w.setBlock(p.x,p.y,p.z,air,nullptr);sendPiece(p,air,w,out); }
    }
}

void runCamps(World &w,const std::list<Creature *> &players,ServerUpdates &out) {
    const unsigned seed=unsigned(w.m_generationSeed)^Salt;
    // A traveler on the road of a camp cell fixes the camp's spot.
    for(auto *p:players) {
        if(!p || p->m_entityData.hp<=0 || !onOpenRoad(w,*p)) continue;
        const auto &q=p->m_entityData.position;
        const int x=int(q[0]),y=int(q[1]),cx=x/512,cy=y/512;
        if(!campCell(w,cx,cy) || starterDistance2(x,y)<1400ll*1400ll) continue;
        auto &s=campState(w,cx,cy);
        // A few tries a session, five seconds apart, at different points of the road.
        if(s.camp.found || s.tries>=8 || s.lastTry==w.m_clock/5000) continue;
        s.lastTry=w.m_clock/5000;++s.tries;
        int fx,fy,fz;
        if(campSite(w,x,y,feetOf(*p)-1,wollay::landHash(seed,cx,cy)^unsigned(s.tries),fx,fy,fz)) {
            s.camp.found=1;s.camp.fx=fx;s.camp.fy=fy;s.camp.fz=fz;keepCamp(w,cx,cy,s.camp);
        }
    }
    for(auto &entry:roads(w).camps) {
        auto &s=entry.second;
        if(!s.camp.found) continue;
        const int cx=int(entry.first>>32),cy=int(entry.first&0xffffffff);
        const auto &c=s.camp;
        const APos fire(Fixed(c.fx)+.5f,Fixed(c.fy)+.5f,Fixed(c.fz+1));
        float d2;Creature *closest=nearestPlayer(w,players,fire,d2);
        if(!closest || d2>220.f*220.f) continue;
        const unsigned h=wollay::landHash(seed,cx,cy);
        const bool standing=w.m_day<=c.cleared+2;
        const bool abandoned=c.cleared>=0 && w.m_day<=c.cleared+10;
        if(abandoned && !standing) { if((s.resendMs+=500)>=20000){s.resendMs=0;unlayCamp(w,c.fx,c.fy,c.fz,h,out);} continue; }
        if((s.resendMs+=500)>=20000 || s.resendMs==500) { layCamp(w,c.fx,c.fy,c.fz,h,out,s.resendMs>=20000);if(s.resendMs>=20000)s.resendMs=0; }
        if(abandoned) continue;
        // Smoke over the trees and the glow of the embers.
        if((w.m_clock/500)%2==0) {
            ServerUpdates::ParticlePacket smoke;smoke.type=ParticleGlow;smoke.count=2;smoke.size=.5f;smoke.spread=.7f;
            smoke.position=fire+APos(0,0,Fixed(2+int((w.m_clock/1000)%6)));
            smoke.color={.36f,.34f,.33f,.5f};smoke.acceleration={.2f,.1f,1.6f};out.particles.push_back(smoke);
            ServerUpdates::ParticlePacket ember;ember.type=ParticleFire;ember.count=3;ember.size=.22f;ember.spread=.35f;
            ember.position=fire+APos(0,0,Fixed(.4f));ember.acceleration={0,0,.9f};ember.color={1.f,.5f,.2f,.9f};
            out.particles.push_back(ember);
        }
        if(d2>90.f*90.f) continue;
        // The band: raised once a day while the camp holds; a member killed today stays dead.
        int alive=0;
        for(int i=0;i<s.raised;++i) if(auto *m=w.creatureByID(s.first+i)) if(m->m_entityData.hp>0) ++alive;
        if(alive || (s.raisedDay==w.m_day && s.killed>0)) continue;
        const int P=(std::max)(1,int(closest->m_entityData.level));
        const int region=wollay::encounterLevel(w.m_generationSeed,c.fx,c.fy,h>>9,w.m_compactSettlements,w.m_livingGeography);
        const int level=std::clamp(region,(std::max)(1,P-3),P+1);
        s.first=IdBase|0x0080000000000000ll|(static_cast<long long>(++roads(w).serial&0xffffff)<<8);
        s.raised=raiseCampBand(w,c.fx,c.fy,c.fz,level,P<=2?2:P<=6?3:4,h^unsigned(w.m_day),s.first);
        s.killed=0;s.raisedDay=w.m_day;
    }
}
}

bool campSite(World &w,int x,int y,int z,unsigned seed,int &fx,int &fy,int &fz) {
    for(int a=0;a<12;++a) {
        const unsigned k=wollay::landHash(seed,a,0x73697465);
        const float turn=float(k%360)*.0174533f,reach=14.f+float((k>>9)%17);
        const int cx=x+int(std::lround(std::cos(turn)*reach)),cy=y+int(std::lround(std::sin(turn)*reach));
        const int top=groundTop(w,cx,cy,z+5,z-5);
        if(top==NoGround || inTown(w,cx,cy) || starterDistance2(cx,cy)<1400ll*1400ll) continue;
        bool flat=true;
        for(int i=0;i<12 && flat;++i) {
            const float b=float(i)*.5236f;
            for(float r:{3.f,7.f}) {
                const int px=cx+int(std::lround(std::cos(b)*r)),py=cy+int(std::lround(std::sin(b)*r));
                const int t=groundTop(w,px,py,top+3,top-3);
                if(t==NoGround || std::abs(t-top)>2 || w.getBlock(px,py,t,nullptr).blockType()==BlockRoad) { flat=false;break; }
            }
        }
        if(!flat) continue;
        fx=cx;fy=cy;fz=top;
        return true;
    }
    return false;
}

void layCamp(World &w,int fx,int fy,int fz,unsigned seed,ServerUpdates &out,bool resend) {
    if(w.m_client) return;
    for(const auto &p:campPieces(w,fx,fy,fz,seed)) {
        const Block &now=w.getBlock(p.x,p.y,p.z,nullptr);
        const bool ours=now.blockType()==BlockBuilding && now.color==p.block.color;
        if(!ours && now.blockType()!=BlockAir) continue;
        if(!ours) w.setBlock(p.x,p.y,p.z,p.block,nullptr);
        else if(!resend) continue;
        sendPiece(p,p.block,w,out);
    }
}

int raiseCampBand(World &w,int fx,int fy,int fz,int level,int count,unsigned seed,long long idBase) {
    if(w.m_client) return 0;
    count=std::clamp(count,1,5);
    int raised=0;
    for(int i=0;i<count;++i) {
        const unsigned h=wollay::landHash(seed,i,0x63616d);
        const float a=float(i)*6.2832f/float(count)+float(seed%100)*.0628f;
        const int x=fx+int(std::lround(std::cos(a)*3.5f)),y=fy+int(std::lround(std::sin(a)*3.5f));
        const int top=groundTop(w,x,y,fz+3,fz-3);
        if(top==NoGround) continue;
        const bool isLeader=i==0 && count>=3;
        const std::string name=isLeader?leaderName(h):std::string(knives[h%6]);
        const APos spot(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(top+1));
        auto *c=raise(w,idBase+i,isLeader?Leader:Camper,level,spot,tag(Camper,Lurking,i==0,int(h>>17)),true,h,name,
                      isLeader && level>=6?1.5f:1.f,level<=2?.6f:1.f,!isLeader && ((h>>20)&1));
        if(!c) continue;
        auto &d=c->m_entityData;
        AVec to(APos(Fixed(fx)+.5f,Fixed(fy)+.5f,d.position[2])-d.position);
        d.rotation[2]=float(std::atan2(double(-to[0]),double(to[1]))*57.2957795);
        d.currentAbility=AbilitySit;
        c->m_despawnDistance=110.f;
        if(isLeader || (count<3 && i==0)) sack(w,*c,level,h);
        ++raised;
    }
    return raised;
}

// Host, from ecology::campFallen (a named death): counts a camp's dead toward clearing it.
void fallen(World &w,Creature &c) {
    const int t=c.m_entityData.questZone[2];
    if(!hosted(w) || !actor(t) || (roleOf(t)!=Camper && roleOf(t)!=Leader)) return;
    for(auto &entry:roads(w).camps) {
        auto &s=entry.second;
        if(!s.raised || c.m_id<s.first || c.m_id>=s.first+s.raised) continue;
        if(++s.killed>=s.raised) {
            s.camp.cleared=w.m_day;
            roadstory::roadCleared(w,s.camp.fx,s.camp.fy); // 2.2.39: the road past a cleared camp stays quiet
            keepCamp(w,int(entry.first>>32),int(entry.first&0xffffffff),s.camp);
        }
        return;
    }
}

// 2.2.11: the night's telegraphs (NightRoster.h), host side, once a second.
//  * The dead within 64 blocks of a traveler shed a few pale motes every two seconds.
//  * 2.2.14 (FEEDBACK 11): the leader's groan or growl at 34 blocks and the distant call when a
//    night window opens are gone. Alpha's creatures make no idle calls; the pitched groans
//    sounded foreign. Only Alpha's own hit and death sounds remain.
//  * NOVA_NIGHT_TRACE: a census every five seconds (NightTrace.h).
void nightLife(World &w,const std::list<Creature *> &players,ServerUpdates &out) {
    namespace nt=::cube::night;
    const int clock=w.getClock();
    int &lastScan=roads(w).lastScan;
    if(clock-lastScan<1000 && clock>=lastScan) return;
    lastScan=clock;
    const bool motes=(clock/1000)%2==0;
    int alive=0,close=0,nearestRace=-1;
    float nearest=-1.f;
    for(auto &entry:w.m_creatures) {
        Creature *c=entry.second;
        if(!c || c->m_entityData.hp<=0.f) continue;
        const auto &e=c->m_entityData;
        const int t=e.questZone[2];
        if(!nt::actor(t) || nt::peaceful(e.race)) continue;
        ++alive;
        float gap=-1.f;
        for(Creature *p:players) {
            if(!p || p->m_entityData.hp<=0.f) continue;
            const float d=AVec(p->m_entityData.position-e.position).squaredLength();
            if(gap<0.f || d<gap) gap=d;
        }
        if(gap<0.f) continue;
        if(gap<100.f*100.f) ++close;
        if(nearest<0.f || gap<nearest) { nearest=gap; nearestRace=e.race; }
        const bool dead=nt::undead(e.race);
        if(dead && motes && gap<64.f*64.f) {
            ServerUpdates::ParticlePacket glow;
            glow.type=ParticleGlow; glow.count=2; glow.size=.22f; glow.spread=e.appearance.size[0]*.5f;
            glow.position=e.position+APos(Fixed(0),Fixed(0),Fixed(e.appearance.size[2]*.3f));
            glow.color={.55f,.85f,.95f,.45f};
            glow.acceleration={0,0,.6f};
            out.particles.push_back(glow);
        }
    }
    if(nt::tracing() && (clock/5000)!=((clock-1000)/5000))
        nt::trace("census\t%d\t%d\t%d\t%d\t%.1f\t%d",w.m_day,w.m_time,alive,close,nearest<0.f?-1.f:std::sqrt(nearest),nearestRace);
}

} }
#include "SupplyRuns.inl"
namespace cube { namespace ambush {

void tick(World &w,const std::list<Creature *> &players,ServerUpdates &out) {
    if(!hosted(w)) return;
    supply::tick(w,players,out); // patch 733: a cook's supply run
    // Night groups (NightRoster.h) still out after dawn leave once nobody is near, unless they are
    // fighting; checked every five seconds. 2.2.222 (the player: no creature should pop in or out in view): they
    // leave once out of every traveler's drawn creature range (FoeSpawns.h), not at 21 blocks.
    const float dawnReach=float(::cube::foe_spawn::openSight().load(std::memory_order_relaxed))+::cube::foe_spawn::Held;
    if((w.m_clock/500)%10==0 && ::cube::night::daytime(w.m_time))
        for(auto &entry:w.m_creatures) {
            auto *c=entry.second;
            if(c && c->m_entityData.hp>0 && ::cube::night::actor(c->m_entityData.questZone[2]) && c->m_despawnDistance>dawnReach) {
                c->m_despawnDistance=dawnReach;
                if(::cube::night::tracing())
                    ::cube::night::trace("depart\t%d\t%d\t%lld\t%d",w.m_day,w.m_time,c->m_id,c->m_entityData.race);
            }
        }
    nightLife(w,players,out);
    runBands(w,players,out);
    runCamps(w,players,out);
    auto &walkers=roads(w).walkers;
    if(walkers.size()>64) walkers.clear();
    for(auto *p:players) {
        if(!p || p->m_entityData.hp<=0 || p->m_entityData.hostilityType!=HostilityPlayer) continue;
        auto &k=walkers[p->m_id];
        k.sinceMs+=500;k.beatMs=(std::min)(RoadBeat,k.beatMs+500);
        if(!onOpenRoad(w,*p)) continue;
        k.roadMs+=500;k.roadSince+=500;
        if(k.roadMs%10000) continue;
        bool hunted=false;
        for(const auto &b:roads(w).bands) if(!b.over && b.target==p->m_id) hunted=true;
        if(hunted || k.sinceMs<2700000 || k.roadSince<1200000 || k.beatMs<RoadBeat) continue;
        const auto &e=p->m_entityData;
        const int x=int(e.position[0]),y=int(e.position[1]);
        const long long start=starterDistance2(x,y);
        if(start<640ll*640ll || (start<1400ll*1400ll && e.level<5)) continue;
        if(e.hp<p->maxHP()*.6f || (e.flags&(1<<CreatureFlagInWater)) || inTown(w,x,y)) continue;
        const unsigned h=wollay::landHash(unsigned(w.m_generationSeed)^Salt^unsigned(w.m_day*1440+w.m_time/60000),x/24,y/24);
        if(h%(nightHours(w.m_time)?450u:1300u)) continue;
        if(roadstory::safeRoad(w,x,y)) continue; // 2.2.39: a road a traveler cleared lately stays quiet
        if(begin(w,*p,h,out)) { k.sinceMs=0;k.roadSince=0;k.beatMs=0; }
    }
    roadstory::tick(w,players,out); // 2.2.39: lost caravans, rival companies, wanderers, world memory (RoadStories.inl)
    grateful::tick(w,players,out); // 2.2.225: a helped adventurer's thanks (GratefulAdventurers.inl)
}

} }
