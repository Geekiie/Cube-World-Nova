#pragma once
#include "cube/CottageStudy.h"
#include "cube/GameController.h"
#include "cube/Creature.h"
#include "cube/WorldBlocks.h"
#include "plasma/Node.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <string>
#include <vector>

namespace cube::baseline211 {
inline const wchar_t *directory()
{
    static const wchar_t *path = _wgetenv(L"NOVA_BASELINE_CAPTURE");
    return path;
}
inline std::ofstream output(const wchar_t *name)
{
    return std::ofstream(std::filesystem::path(directory()) / name, std::ios::app);
}
inline int road(World &world, int x, int y)
{
    Field *field = world.getField(x,y);
    if (!field || !field->m_blocks) return -1;
    for (int i = field->m_size-1; i >= 0; --i) {
        int type = field->m_blocks[i].blockType();
        if (type == BlockAir) continue;
        return type == BlockRoad && field->m_baseZ+i > 0 ? field->m_baseZ+i : -1;
    }
    return -1;
}
// Only for the separately labelled route-discovery session. Inspect the top
// of every column once, then measure contiguous three-column-wide walkways.
inline void findRoads(GameController &g, unsigned long long now)
{
    static const bool requested = _wgetenv(L"NOVA_BASELINE_SCAN") != nullptr;
    static unsigned long long next = 0;
    if (!requested || now < next || g.m_loadedMeshRadius < 24.f) return;
    next = now + 30000;
    constexpr int radius = 192, width = radius*2+1;
    const auto &e = g.m_player->m_entityData;
    int x0 = int(e.position[0])-radius, y0 = int(e.position[1])-radius;
    std::vector<int> heights(width*width,-1);
    for (int y=0; y<width; ++y) for (int x=0; x<width; ++x)
        heights[x+y*width] = road(g.m_world,x+x0,y+y0);
    auto height = [&](int x,int y) { return heights[x+y*width]; };
    auto out = output(L"roads.tsv");
    if (out.tellp()==0) out<<"tick_ms\tseed\tworld\tx\ty\tz\tdx\tdy\tblocks\tend_x\tend_y\tstart_road_z\tend_road_z\n";
    for (int axis=0; axis<2; ++axis) {
        for (int line=2; line<width-2; line+=2) {
            int first=-1,previous=-1;
            for (int i=1; i<width-1; ++i) {
                int x=axis?line:i, y=axis?i:line, h=height(x,y);
                bool clear=h>=0;
                for (int side : {-1,1}) {
                    int edge=height(x+(axis?side:0),y+(axis?0:side));
                    clear=clear && edge>=0 && std::abs(edge-h)<=1;
                }
                if (first>=0 && (!clear || std::abs(h-previous)>1 || i==width-2)) {
                    int last=i-1, count=last-first+1;
                    if (count>=16) {
                        int sx=axis?line:first,sy=axis?first:line;
                        int ex=axis?line:last,ey=axis?last:line;
                        out<<std::fixed<<std::setprecision(3)<<now<<'\t'<<g.m_world.getSeed()<<'\t'<<g.m_world.getName()
                           <<'\t'<<sx+x0+.5<<'\t'<<sy+y0+.5<<'\t'<<height(sx,sy)+1.05+e.appearance.size[2]*.5
                           <<'\t'<<1-axis<<'\t'<<axis<<'\t'<<count<<'\t'<<ex+x0+.5<<'\t'<<ey+y0+.5
                           <<'\t'<<height(sx,sy)<<'\t'<<height(ex,ey)<<'\n';
                    }
                    first=-1;
                }
                if (clear && first<0) first=i;
                previous=h;
            }
        }
    }
}
// Called under the unmodified region lock in GameController::update. Each
// cohort uses the same elapsed-millisecond input as the original update loop.
inline void frame(GameController &g,int milliseconds)
{
    cottage211::frame(g);
    if (!directory() || !g.m_player || !g.m_gameScreen->isVisible() || g.worldChangePending() || g.m_world.getName().empty()) return;
    static auto out=output(L"walk.tsv");
    static bool wroteOptions=false;
    if(!wroteOptions) {
        auto config=output(L"display.tsv");
        config<<"width\theight\tfullscreen\taa\trender_distance\tmin_time_step\tcamera_speed\tinvert_y\n"
              <<g.m_windowWidth<<'\t'<<g.m_windowHeight<<'\t'<<g.m_options.fullscreen<<'\t'<<g.m_options.antiAliasing
              <<'\t'<<g.m_options.renderDistance<<'\t'<<g.m_options.minTimeStep<<'\t'<<g.m_options.cameraSpeed<<'\t'<<g.m_options.invertY<<'\n';
        wroteOptions=true;
    }
    static std::vector<int> times;
    static unsigned long long due=0;
    auto now=GetTickCount64();
    times.push_back(milliseconds);
    if (now<due) return;
    due=now+180;
    if (out.tellp()==0) out<<"tick_ms\tseed\tworld\tx\ty\tz\tfeet_type\tfeet_z\tyaw\tpitch\thp\txp\tgrounded\tmesh_radius\tframes\tsum_ms\tmedian_ms\tp95_ms\tmax_ms\tframe_ms\tcopper\tcursor\ttrade\n";
    auto &e=g.m_player->m_entityData;
    int x=int(e.position[0]),y=int(e.position[1]);
    auto *zone=g.m_world.zone(x/256,y/256);
    int foot=int(e.position[2]-Fixed(e.appearance.size[2]*.5f)+Fixed(.07f))-1;
    auto durations=times;
    std::sort(durations.begin(),durations.end());
    unsigned long long total=0;
    for (int ms:times) total+=ms;
    out<<std::fixed<<std::setprecision(3)<<now<<'\t'<<g.m_world.getSeed()<<'\t'<<g.m_world.getName()
       <<'\t'<<e.position[0].raw/65536.<<'\t'<<e.position[1].raw/65536.<<'\t'<<e.position[2].raw/65536.
       <<'\t'<<(zone?g.m_world.getBlock(x,y,foot,zone).blockType():-1)<<'\t'<<foot
       <<'\t'<<g.m_cameraRotation[2]<<'\t'<<g.m_cameraRotation[0]<<'\t'<<e.hp<<'\t'<<e.xp<<'\t'<<int(bool(e.flags&(1u<<CreatureFlagOnGround)))
       <<'\t'<<g.m_loadedMeshRadius<<'\t'<<times.size()<<'\t'<<total<<'\t'<<durations[durations.size()/2]
       <<'\t'<<durations[(durations.size()*95-1)/100]<<'\t'<<durations.back()<<'\t';
    for (size_t i=0;i<times.size();++i) { if(i) out<<','; out<<times[i]; }
    out<<'\t'<<g.m_player->m_inventory.m_copperBalance<<'\t'<<g.isCursorVisible()<<'\t'<<g.m_tradePanel->isVisible()<<'\n';
    out.flush();
    times.clear();
    findRoads(g,now);
}
inline void itemEvent(GameController &g,const char *kind,int category,int id,unsigned modifier,int price,bool merchant)
{
    if (!directory()) return;
    static auto out=output(L"transactions.tsv");
    if(out.tellp()==0) out<<"tick_ms\tkind\tseed\tworld\tx\ty\tz\tmerchant_id\tmerchant\tcategory\titem_id\tmodifier\tunit_copper\tbalance_after\n";
    const auto &p=g.m_player->m_entityData.position;
    const auto *npc=merchant?g.m_tradeCreature:nullptr;
    out<<std::fixed<<std::setprecision(3)<<GetTickCount64()<<'\t'<<kind<<'\t'<<g.m_world.getSeed()<<'\t'<<g.m_world.getName()
       <<'\t'<<p[0].raw/65536.<<'\t'<<p[1].raw/65536.<<'\t'<<p[2].raw/65536.<<'\t'<<(npc?npc->m_id:0)<<'\t'
       <<(npc?std::string(npc->m_entityData.name,strnlen_s(npc->m_entityData.name,sizeof(npc->m_entityData.name))):"")
       <<'\t'<<category<<'\t'<<id<<'\t'<<modifier<<'\t'<<price<<'\t'<<g.m_player->m_inventory.m_copperBalance<<'\n';
    out.flush();
}
// Four success branches in the native vendor handler call this immediately
// after the actual balance change and before invalidating the inventory item.
inline void trade(GameController &g,const char *kind,const Item &item)
{
    itemEvent(g,kind,int(item.category),int(item.id),item.modifier,item.price(),true);
}
}
