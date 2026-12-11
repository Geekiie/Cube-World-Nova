// Link against the corrected production dedicated-server objects. The native
// world supplies both the terrain and the ordinary hit/owner receive paths.
#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include "cube/WollayCaves.h"
#include "cube/WollayHeights.h"
#include "cube/CreatureIds.h"
#include "cube/RaceIds.h"
#include "cube/ServerUpdates.h"
#include "cube/SoundIds.h"
#include <cmath>
#include <cstdio>
#include <memory>
#include <stdexcept>

#if __has_include("cube/CinderCrossing.h")
#include "cube/CinderCrossing.h"
#endif
using namespace cube;

static void require(bool value,const char *message) {
    if (!value) throw std::runtime_error(message);
}
static bool closeValue(double a,double b) { return std::abs(a-b)<.012; }

static Creature &traveler(World &w,int id,int race) {
    auto *c=new Creature(id);
    c->m_playerData=new Creature::PlayerData;
    w.m_creatures[id]=c;
    auto &e=c->m_entityData;
    e.hostilityType=HostilityPlayer;e.race=race;e.classType=ClassMage;e.level=180;
    fillAppearance(race,e.appearance,nullptr);
    e.hp=c->maxHP();
    return *c;
}

static void placeSole(Creature &c,int x,int y,double sole) {
    auto &e=c.m_entityData;
    e.position={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(sole+.5*e.appearance.size[2])};
    e.origin=e.position;e.velocity={0.f,0.f,0.f};e.acceleration={0.f,0.f,0.f};
}

static void testBanks(World &w,Zone &z,const wollay::CaveSite &s) {
    const int ox=z.m_position[0]*256,gy=s.blastY,f=s.floorZ;
    auto checkTread=[&](int x,int y,int h,bool hot) {
        const Block support=w.getBlock(ox+x,gy+y,h,&z);
        require(support.isSolid() && wollay::isCaveLava(support)==hot,"Incorrect material at a physical foothold");
        // Three free blocks clear the tallest of the actual playable bodies.
        for (int k=1;k<=3;k++)
            require(w.getBlock(ox+x,gy+y,h+k,&z).blockType()==BlockAir,"A shelf blocks standing headroom");
        return support.blockType();
    };
#if __has_include("cube/CinderCrossing.h")
    bool visited[40][25]{};
    std::vector<std::pair<int,int>> fresh={{162,0}};
    visited[0][12]=true;
    for(size_t i=0;i<fresh.size();++i) {
        const auto [x,y]=fresh[i];
        auto road=cinder_crossing::at(x,y);
        checkTread(x,y,f+road.relative,false);
        for(auto move:{std::pair<int,int>{1,0},{-1,0},{0,1},{0,-1}}) {
            int a=x+move.first,b=y+move.second;
            if(a<162 || a>201 || std::abs(b)>12 || visited[a-162][b+12])continue;
            auto step=cinder_crossing::at(a,b);
            if(step.face==cinder_crossing::Melt || std::abs(step.relative-road.relative)>1)continue;
            visited[a-162][b+12]=true;fresh.emplace_back(a,b);
        }
    }
    require(visited[39][12] && visited[20][3] && visited[20][21],"The two graded banks did not reach the far span");
    checkTread(181,0,f-5,true);
    for(auto fall:{std::pair<int,int>{182,-11},{164,4},{178,-3}}) {
        int nearest=999;
        for(auto safe:fresh) {
            auto road=cinder_crossing::at(safe.first,safe.second);
            if(road.relative!=-4)continue;
            int a=safe.first-fall.first,b=safe.second-fall.second;
            nearest=std::min(nearest,a*a+b*b);
        }
        auto here=cinder_crossing::at(fall.first,fall.second);
        require(here.face!=cinder_crossing::Melt || nearest<=16,"A historical fall lacks a reachable first step");
    }
#else
    for (const int direction:{-1,1}) {
        const int base=direction==-1?179:183;
        const int side=-direction;
        checkTread(base-direction,side*4,f-5,true);
        int last=f-5;
        for (int step=0;step<=9;step++) {
            const int x=base+step*direction;
            const int expected=f-4+step/2;
            require(expected-last<=1 && expected>=last,"Climb exceeded a single block");
            // Adjacent columns are wide enough for both travelers to turn.
            for (const int lane:{3,4}) {
                require(checkTread(x,lane*side,expected,false)==BlockRock,"Missing basalt tread");
            }
            last=expected;
        }
        const int end=base+direction*9;
        require(checkTread(end,side*2,f,false)==BlockBuilding,"Springer does not rejoin the bridge");
        checkTread(end,side,f,false);
        std::printf("%s bank climbs from %d to %d over ten basalt columns and continues on the dry span.\n",
                    direction==-1?"West":"East",f-5,f);
    }
    for (int x=180;x<=182;x++)for(int y=-2;y<=2;y++)checkTread(x,y,f-5,true);
#endif
    checkTread(176,0,f,false);checkTread(186,0,f,false);
}

struct Receipt {
    int hits=0,sparks=0,sizzles=0;
    HitPacket hit;
};

static Receipt read(const ServerUpdates &out,const Creature &c,int x,int y,double sole) {
    Receipt r;
    for (const auto &hit:out.hits) {
        if(hit.attackerId==0 && hit.targetId==c.m_id && hit.hitType==HitTypeDamage) {
            ++r.hits;r.hit=hit;
        }
    }
    for(const auto &p:out.particles) {
        if(p.count==3 && closeValue(p.color[0],1.f) && closeValue(p.color[1],.42f) &&
           closeValue(p.color[2],.075f) && closeValue(toBlocks(p.position[0]),x+.5) &&
           closeValue(toBlocks(p.position[1]),y+.5) && closeValue(toBlocks(p.position[2]),sole+.1))++r.sparks;
    }
    for(const auto &s:out.sounds) {
        // Sound positions use native floats, which round half-block offsets in this tile range.
        if(s.sound==SoundFireHit && closeValue(s.volume,.29f) && closeValue(s.pitch,1.23f) &&
           std::abs(s.position[0]-(x+.5))<=.51 && std::abs(s.position[1]-(y+.5))<=.51 &&
           closeValue(s.position[2],sole+.1))++r.sizzles;
    }
    return r;
}

static void contact(World &w,Zone &z,const wollay::CaveSite &site,Creature &subject,Creature &peer,
                    int race,float height) {
    auto &e=subject.m_entityData;e.race=race;
    fillAppearance(race,e.appearance,nullptr);
    require(closeValue(e.appearance.size[2],height),"Expected native traveler body height");
    const int ox=z.m_position[0]*256,gy=site.blastY,f=site.floorZ;
    const int bedX=8341160,bedY=8389213;
    const double surface=f-4;
    require(wollay::isCaveLava(w.getBlock(bedX,bedY,f-5,&z)),"Captured molten support was lost");
    const float hp=subject.maxHP();
#if __has_include("cube/CinderCrossing.h")
    subject.m_skillCooldowns.erase(cinder_crossing::heatMemory);
    const float harm=hp*.10f;
#else
    const float harm=hp*.22f;
#endif
    e.hp=hp;
    placeSole(peer,ox+176,gy,f+1);peer.m_entityData.hp=peer.maxHP();
    const float peerHP=peer.m_entityData.hp;
    auto tick=[&](int x,int y,double foot,int before) {
        placeSole(subject,x,y,foot);
        w.m_clock=before;
        ServerUpdates out;w.update(1,&out,nullptr);
        return read(out,subject,x,y,foot);
    };
    w.m_client=false;w.m_localPlayer=nullptr;
    const auto quiet=tick(bedX,bedY,surface,1498);
    require(!quiet.hits && !quiet.sparks && !quiet.sizzles,"Heat fired before the cadence boundary");
    const auto delivered=tick(bedX,bedY,surface,1499);
    require(delivered.hits==1 && delivered.sparks==1 && delivered.sizzles==1 &&
            closeValue(delivered.hit.damage,harm),"Missing or duplicated authoritative contact");
    require(closeValue(e.hp,hp) && closeValue(peer.m_entityData.hp,peerHP),"Dedicated host changed remote HP");
    // The other client also receives the broadcast. Only the owner takes the damage.
    std::set<Zone*> changed;ServerUpdates response;
    w.m_client=true;w.m_localPlayer=&peer;
    w.applyHit(delivered.hit,&response,&changed);
    require(closeValue(e.hp,hp) && closeValue(peer.m_entityData.hp,peerHP),"Bystander applied another guest's burn");
    w.m_localPlayer=&subject;
    const auto clientTick=tick(bedX,bedY,surface,1499);
    require(!clientTick.hits && !clientTick.sparks && !clientTick.sizzles,"Client created a second environmental hit");
    w.applyHit(delivered.hit,&response,&changed);
    require(closeValue(e.hp,hp-harm),"Owning peer failed to spend the relayed HP exactly once");

    w.m_client=false;w.m_localPlayer=nullptr;e.hp=hp;
    const auto next=tick(bedX,bedY,surface,1999);
    require(next.hits==1 && next.sparks==1 && !next.sizzles,"Incorrect half-second damage or sound repetition");
#if __has_include("cube/CinderCrossing.h")
    require(closeValue(next.hit.damage,hp*.195f),"Sustained stationary contact did not intensify");
#endif
    // A foot lifted by the observed jump was 0.365 block above the bed.
    const auto jump=tick(bedX,bedY,surface+.365,1499);
    require(!jump.hits && !jump.sparks && !jump.sizzles,"Jumping clear still burns");
    const auto bridge=tick(ox+176,gy,f+1,1499);
    require(!bridge.hits && !bridge.sparks && !bridge.sizzles,"Dry bridge burns");
    const int waterX=ox+84,waterY=gy+13;
    require(w.getBlock(waterX,waterY,f,&z).blockType()==BlockWater,"Water control moved");
    const auto water=tick(waterX,waterY,f+1,1499);
    require(!water.hits && !water.sparks && !water.sizzles,"Clear cave water burns");
    w.m_localPlayer=&subject;e.hp=hp;
    tick(bedX,bedY,surface,1499);
    require(closeValue(e.hp,hp-harm),"Solo authority did not spend one burn");
    std::printf("Race %d, native height %.2f: one %.2f burn, sparks and sizzle; clean jump, bridge and water.\n",race,height,harm);
}

static void naturalVoices(World &w,Zone &z,const wollay::CaveSite &s,Creature &listener) {
    require(z.m_deepLane==s.blastY+56,"Remote hearing needs the generated lower gallery datum");
    const int ox=z.m_position[0]*256,gy=z.m_deepLane;
    auto listen=[&](unsigned clock) {
        w.m_clock=int(clock);ServerUpdates out;
        heights::atmosphere(w,listener,34,out);
        std::vector<ServerUpdates::SoundPacket> tones;
        for(const auto &q:out.sounds)
            if(q.sound>=heights::FirstNaturalVoice && q.sound<heights::FirstNaturalVoice+4)tones.push_back(q);
        return tones;
    };
    for(int b=0;b<4;b++) {
        const int u=heights::rooms[b],x=ox+u;
        const float high=float(heights::tunnelFloor(s.floorZ,u)+1);
        const unsigned start=50000u*(b+1);
        placeSole(listener,x,gy,high);
        require(listen(start).empty(),"Room sounded at the instant of entry");
        auto first=listen(start+2300);
        require(first.size()==1 && first[0].sound==heights::FirstNaturalVoice+b,
                "New arrival missed the room's own first cue");
        const auto peak=first[0].volume;
        require(peak>0.f && peak<.33f,"Local room cue has invalid gain");
        require(listen(start+3000).empty(),"Rapidly repeated room sound");
        placeSole(listener,x,gy+36,high);
        require(listen(start+4000).empty(),"Sound leaked into another gallery");
        placeSole(listener,x,gy,high);
        require(listen(start+4100).empty() && listen(start+6800).empty(),"Re-entry retriggered the room early");
        auto later=listen(start+24000);
        require(later.size()==1 && later[0].sound==first[0].sound,"Room never spoke again");
        if(b==heights::Machine) {
            require(z.m_pumpIndex>=0 && z.m_pumpIndex<int(z.m_objects.size()),"Missing operational pump");
            auto &pump=z.m_objects[z.m_pumpIndex];
            const auto active=pump.active;
            const auto transition=pump.transitionTime;
            pump.active=StaticObjectActive;pump.transitionTime=1400;
            require(listen(start+48000).empty(),"Bearing masked the operated handwheel");
            pump.transitionTime=wollay::PumpRunMs;
            require(listen(start+49000).size()==1,"Bearing remained silent after the handwheel stopped");
            pump.active=active;pump.transitionTime=transition;
        }
        std::printf("Natural room %d: cue %d, physical source %.1f,%.1f,%.1f, requested gain %.3f; entry, quiet gap and return.\n",
            b,first[0].sound,first[0].position[0],first[0].position[1],first[0].position[2],peak);
    }
}

int main() {
    try {
        auto world=std::make_unique<World>(nullptr,false);
        auto &w=*world;w.m_spriteManager.loadSprites("");
        // The actual old dedicated save has layout 04 and no territory-version blob.
        w.setup(2015,"cinder-bank",LayoutSource::LivingHost);
        w.generateZone(32582,32770);
        auto *z=w.zone(32582,32770);require(z!=nullptr,"Missing R52 cave");
        auto s=wollay::caveSite(w,*z);
        require(s.valid && s.floorZ==81,"Unexpected physical R52 cave datum");
        testBanks(w,*z,s);
        auto &subject=traveler(w,1,RaceHumanMale),&peer=traveler(w,2,RaceHumanFemale);
        naturalVoices(w,*z,s,subject);
        contact(w,*z,s,subject,peer,RaceGoblinMale,1.80f);
        contact(w,*z,s,subject,peer,RaceDwarfFemale,1.80f);
        contact(w,*z,s,subject,peer,RaceHumanFemale,2.16f);
        contact(w,*z,s,subject,peer,RaceOrcMale,2.34f);
        return 0;
    } catch(const std::exception &e) {
        std::fprintf(stderr,"Cinder bank: %s\n",e.what());return 1;
    }
}
