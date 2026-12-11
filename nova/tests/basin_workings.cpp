// Walk the generated rock at the old closed bend, then examine both living
// works on every dry habitat and hear the source as a two-person expedition.
#include "cube/TownDepths.h"
#include "cube/CavernRelief.h"
#include "cube/BasinCraft.h"
#ifdef NOVA_WORKING_MINE_CAMPS
#include "cube/MineShift.h"
#include "cube/Spawn.h"
#include "cube/Behavior.h"
#endif
#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include "cube/ServerUpdates.h"
#include <cassert>
#include <cstdio>
#include <memory>
#include <queue>
#include <set>

using namespace cube;
int main() {
    auto storage=std::make_unique<World>(nullptr,false);
    auto &w=*storage;
    w.m_spriteManager.loadSprites("");
    // The returning traveler carries layout 04 without a regional-market override.
    w.setup(2015,"stone",LayoutSource::LivingHost);
    assert(w.m_database.open(":memory:"));
    constexpr int cx=8340608,cy=8387712;
    w.generateZone(cx/256,cy/256);
    auto *z=w.zone(cx/256,cy/256);
    assert(z && z->m_depthTownX==cx && z->m_depthTownY==cy && z->m_cavernRelief);
    auto *ash=new Creature(1),*jun=new Creature(2);
    for(auto *player:{ash,jun}){
        w.m_creatures[player->m_id]=player;
        player->m_playerData=new Creature::PlayerData;
        player->m_entityData.hostilityType=HostilityPlayer;
        player->m_entityData.hp=player->maxHP();
    }
#ifdef NOVA_WORKING_MINE_CAMPS
    std::set<town_depths::Role> staff;
    for(auto *spawn:z->m_spawns) {
        using namespace town_depths;
        const int mark=spawn->questZone[2];
        if(!marked(mark) || !spawn->m_behavior)continue;
        auto job=roleOf(mark);
        if(job<Surveyor || job>LakeCook || !staff.insert(job).second)continue;
        const auto pads=mineShift(job).stops;
        const int floor=floorOf(mark),kind=themeOf(mark),sign=floor%2?-1:1;
        auto salt=caverns::hash(unsigned(cx),cy,z->m_depthPlan.salt);
        auto key=caverns::hash(salt,floor,kind);
        const int shape=floor<6 || (key&1)==0?kind:6+int((key>>12)%4);
        const auto rock=caverns::plan(key,kind,shape);
        Creature worker(701);
        worker.m_entityData.appearance=spawn->appearance;
        worker.m_entityData.questZone=spawn->questZone;
        worker.m_entityData.race=spawn->race;
        worker.m_behavior=spawn->m_behavior->clone();
        ServerUpdates cues;
        for(int i=0;i<3;++i) {
            const int x=cx+sign*pads[i][0],y=cy+pads[i][1];
            const int foot=z->m_depthGrade-caverns::toe-floor*caverns::pitch+
                caverns::townColumn(rock,pads[i][0],pads[i][1]).ground+1;
            auto &who=worker.m_entityData;
            who.position={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(foot)+Fixed(who.appearance.size[2]*.5f)};
            assert(w.getBlock(x,y,foot-1,z).isSolid() && w.getBlock(x,y,foot,z).blockType()==BlockAir);
            assert(!w.isBlocked(who.position,who.appearance.size,true));
            worker.m_behavior->Update(&worker,&w,8000,&cues);
        }
        std::set<int> seen;
        for(int beat=0;beat<65;++beat) {
            worker.m_behavior->Update(&worker,&w,100,&cues);
            auto tag=worker.m_entityData.questZone[2];
            assert(roleOf(tag)==job && themeOf(tag)==kind && floorOf(tag)==floor);
            if(int phase=mineShiftPhase(tag))seen.insert(phase);else break;
        }
        assert(seen==std::set<int>({1,2,3}) && cues.sounds.size()==1);
        const auto before=worker.m_entityData.position;
        ash->m_entityData.position=before+Point(1.f,0,0);
        worker.m_behavior->Update(&worker,&w,50,&cues);
        assert(worker.m_entityData.binaryToggles.faceAim && worker.m_entityData.position==before &&
               !mineShiftPhase(worker.m_entityData.questZone[2]) && cues.sounds.size()==1);
        ash->m_entityData.position={0,0,0};
    }
    assert(staff.size()==4);
#endif
    std::set<int> themes,colors;
    int workings=0;
    for(int floor=0;floor<z->m_depthPlan.count;++floor) {
        const int kind=z->m_depthPlan.themes[floor];
        if(kind==2 || !themes.insert(kind).second)continue;
        const int direction=floor%2?-1:1;
        const auto salt=caverns::hash(unsigned(cx),cy,z->m_depthPlan.salt);
        const auto key=caverns::hash(salt,floor,kind);
        const int variant=floor<6 || (key&1)==0?kind:6+int((key>>12)%4);
        const auto rock=caverns::plan(key,kind,variant);
        const int bed=z->m_depthGrade-caverns::toe-floor*caverns::pitch;
        for(int side=0;side<2;++side) {
            const auto site=basin_craft::site(rock.seed,side);
            const int x=cx+direction*site.x,y=cy+site.y;
            const auto source=town_depths::crossingLamp(*z,floor,4+side);
            const int wick=int(source.position[2]-Fixed(1.125f));
            const int ground=bed+caverns::townColumn(rock,site.x,site.y).ground;
            assert(wick==ground+basin_craft::wickHeight[kind]);
            const auto &block=w.getBlock(x,y,wick,z);
            assert(block.isSolid() && block.blockType()==13);
            colors.insert((int(block.color[0])<<16)|(int(block.color[1])<<8)|block.color[2]);
            const auto &stone=w.getBlock(x,y,ground,z);
            assert(stone.isSolid());
            const int interval=17000+int(rock.seed%6900)+side*3500;
            w.m_clock=int((rock.seed/7)%unsigned(interval))+interval;
            auto ear=source.position;ear[0]+=Fixed(4);ear[2]=Fixed(ground+2);
            for(auto *player:{ash,jun})player->m_entityData.position=ear;
            ServerUpdates heard;
            std::set<Zone *> changed;
            town_depths::step(w,*ash,16,heard,changed);
            town_depths::step(w,*jun,16,heard,changed);
            int voices=0;
            for(const auto &s:heard.sounds)if(s.sound==basin_craft::firstSound+kind) {
                ++voices;const auto position=plasma::Vector<3,float>(source.position);
                assert(s.volume>0 && s.volume<.35f && s.position==position);
            }
            assert(voices==1);
            ++workings;
        }
    }
    std::printf("Town count %d, themes %zu, works %d, colors %zu, fifth theme %d.\n",z->m_depthPlan.count,themes.size(),workings,colors.size(),z->m_depthPlan.themes[4]);std::fflush(stdout);
    assert(themes.size()==5 && workings==10 && colors.size()>=5 && z->m_depthPlan.themes[4]==4);
    const int bed=z->m_depthGrade-caverns::toe-4*caverns::pitch;
    // The old north-west corner of waypoint 79 was a solid column. The
    // seeded haulroad has normal headroom on both shoulders of its bend.
    for(int y=34;y<=35;++y)for(int x=-19;x<=-10;++x) {
        assert(w.getBlock(cx+x,cy+y,bed,z).isSolid());
        for(int h=1;h<=4;++h)assert(w.getBlock(cx+x,cy+y,bed+h,z).blockType()==BlockAir);
    }
    // Count two separate routes from the western approaches to the boss
    // side, excluding the alternative central band on each traversal.
    const auto ground=[&](int x,int y) {
        for(int h=bed+8;h>=bed-7;--h) {
            if(!w.getBlock(cx+x,cy+y,h,z).isSolid())continue;
            bool room=true;
            for(int k=1;k<=4;++k)room&=w.getBlock(cx+x,cy+y,h+k,z).blockType()==BlockAir;
            if(room)return h;
        }
        return -1000;
    };
    constexpr int size=101;
    int heights[size][size]{};
    for(int x=-47;x<=47;++x)for(int y=-40;y<=48;++y)heights[x+50][y+45]=ground(x,y);
    for(bool upper:{false,true}) {
        bool seen[size][size]{};
        std::queue<std::pair<int,int>> todo;
        todo.push({-37,16});seen[13][61]=true;
        while(!todo.empty()) {
            const auto [x,y]=todo.front();todo.pop();
            for(const auto [dx,dy]:{std::pair<int,int>{1,0},{-1,0},{0,1},{0,-1}}) {
                const int u=x+dx,v=y+dy;
                if(u< -47 || u>47 || v< -40 || v>48 || seen[u+50][v+45])continue;
                if(u>=-20 && u<=0 && (upper?v<30:v>16))continue;
                if(std::abs(heights[x+50][y+45]-heights[u+50][v+45])>1)continue;
                seen[u+50][v+45]=true;todo.push({u,v});
            }
        }
        assert(seen[90][45]);
    }
    std::printf("Seed 2015: ten excavated mineral faces, axles, root vaults, gill colonies and chain piers. Ten physical lamps and ten localized duplicate-free two-traveler sound events. Floor five old corner passed in both lanes with four blocks of headroom.\n");
}
