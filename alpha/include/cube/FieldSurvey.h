#pragma once
#include "cube/GuardianSubstance.h"
#include "cube/GameController.h"
#include "cube/Creature.h"
#include "cube/World.h"
#include "cube/Zone.h"
#include "plasma/Node.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <vector>

namespace cube::playtest {
inline void zoneReady(GameController &g,int x,int y,int objects,bool receipt) {
    static const wchar_t *file=_wgetenv(L"NOVA_FIELD_SURVEY");
    if(!file || !*file)return;
    static std::ofstream out(std::filesystem::path(std::wstring(file)+L".zones.tsv"),std::ios::app);
    if(!out)return;
    if(out.tellp()==0)out<<"tick_ms\tseed\tzone_x\tzone_y\tobjects\thost_receipt\n";
    out<<GetTickCount64()<<'\t'<<g.m_world.getSeed()<<'\t'<<x<<'\t'<<y<<'\t'<<objects<<'\t'<<receipt<<'\n';out.flush();
}
inline void inventoryEvent(GameController &g,const char *kind,int category,int id,unsigned modifier,int price,bool atMerchant) {
    static const wchar_t *file=_wgetenv(L"NOVA_FIELD_SURVEY");
    if(!file || !*file || !g.m_player) return;
    static std::ofstream out(std::filesystem::path(std::wstring(file)+L".transactions.tsv"),std::ios::app);
    if(!out) return;
    if(out.tellp()==0) out<<"tick_ms\tseed\tworld\tplayer\tkind\tx\ty\tz\tmerchant\tmerchant_name\tcategory\titem_id\tmodifier\tcopper_price\tbalance_after\n";
    const auto &point=g.m_player->m_entityData.position;
    const auto *npc=atMerchant?g.m_tradeCreature:nullptr;
    out<<std::fixed<<std::setprecision(3)<<GetTickCount64()<<'\t'<<g.m_world.getSeed()<<'\t'<<g.m_world.getName()<<'\t'
       <<g.m_player->m_id<<'\t'<<kind<<'\t'<<point[0].raw/65536.<<'\t'<<point[1].raw/65536.<<'\t'<<point[2].raw/65536.
       <<'\t'<<(npc?npc->m_id:0)<<'\t'<<(npc?std::string(npc->m_entityData.name,strnlen_s(npc->m_entityData.name,sizeof(npc->m_entityData.name))):"")
       <<'\t'<<category<<'\t'<<id<<'\t'<<modifier<<'\t'<<price<<'\t'<<g.m_player->m_inventory.m_copperBalance<<'\n';
    out.flush();
}
// These are ordinary glow particles accepted by the render list. A matching
// ambient particle is intentionally indistinguishable. Presence does not imply
// the pixel survived depth-testing; compare the timestamp with the backbuffer.
inline void recordCavernGlow(const wchar_t *path,GameController &g,const ServerUpdates::ParticlePacket &burst,
                             const Particle &drawn,bool received,unsigned long long tick) {
    if(!g.m_player)return;
    const bool mineWarning=burst.count==1 && std::abs(burst.spread-.24f)<.001f &&
        std::abs(burst.size-.23f)<.001f && std::abs(burst.color[3]-.84f)<.001f;
    const bool mineStrike=(burst.count==2 || burst.count==3) && std::abs(burst.spread-.56f)<.001f &&
        std::abs(burst.color[3]-.98f)<.001f;
    if(mineWarning || mineStrike) {
        static std::ofstream mine(std::filesystem::path(std::wstring(path)+L".crossings.tsv"),std::ios::app);
        if(!mine)return;
        const auto &body=g.m_player->m_entityData;
        if(mine.tellp()==0)mine<<"tick_ms\tobserver\tsource\tphase\ttype\tx\ty\tz\tplayer_x\tplayer_y\tplayer_z\thp\n";
        mine<<tick<<'\t'<<g.m_player->m_id<<'\t'<<(received?"received":"local")<<'\t'<<(mineWarning?"warning":"strike")
            <<'\t'<<burst.type<<std::fixed<<std::setprecision(3)<<'\t'<<drawn.position[0].raw/65536.
            <<'\t'<<drawn.position[1].raw/65536.<<'\t'<<drawn.position[2].raw/65536.
            <<'\t'<<body.position[0].raw/65536.<<'\t'<<body.position[1].raw/65536.<<'\t'<<body.position[2].raw/65536.
            <<'\t'<<body.hp<<'\n';
        mine.flush();
        return;
    }
    if(burst.type>=guardian_substance::First && burst.type<=guardian_substance::Imprint) {
        static std::ofstream impacts(std::filesystem::path(std::wstring(path)+L".material.tsv"),std::ios::app);
        if(impacts) {
            if(impacts.tellp()==0)impacts<<"tick_ms\tobserver\tpacket\tsource\tx\ty\tz\tsize\tvx\tvy\tvz\n";
            impacts<<tick<<'\t'<<g.m_player->m_id<<'\t'<<burst.type<<'\t'<<(received?"network":"local")
                <<std::fixed<<std::setprecision(3)<<'\t'<<drawn.position[0].raw/65536.
                <<'\t'<<drawn.position[1].raw/65536.<<'\t'<<drawn.position[2].raw/65536.<<'\t'<<drawn.size
                <<'\t'<<drawn.velocity[0]<<'\t'<<drawn.velocity[1]<<'\t'<<drawn.velocity[2]<<'\n';
            impacts.flush();
        }
        return;
    }
    const bool glow=burst.type==ParticleGlow, lit=burst.type==ParticleLitCube;
    const bool ordinary=glow && std::abs(burst.color[3]-.78f)<=.002f;
    const bool workedCourt=glow && std::abs(burst.color[3]-.92f)<=.002f;
    const bool district=(glow || lit) && std::abs(burst.color[3]-.90f)<=.002f;
    const bool deepEcho=lit && std::abs(burst.color[3]-.94f)<=.002f;
    if(burst.count!=1 || std::abs(burst.spread-.28f)>.001f || !(ordinary || workedCourt || district || deepEcho))return;
    static std::ofstream out(std::filesystem::path(path),std::ios::app);
    if(!out)return;
    if(out.tellp()==0)out<<"tick_ms\tseed\tworld\tobserver\tsource\tx\ty\tz\tred\tgreen\tblue\tsize\tup\tplayer_x\tplayer_y\tplayer_z\troll_ms\tability\thp\tmp\n";
    const auto &e=g.m_player->m_entityData;
    out<<std::fixed<<std::setprecision(3)<<tick<<'\t'<<g.m_world.getSeed()<<'\t'<<g.m_world.getName()
       <<'\t'<<g.m_player->m_id<<'\t'<<(received?"network":"local")
       <<'\t'<<(double(drawn.position[0].raw)/65536.)<<'\t'<<(double(drawn.position[1].raw)/65536.)<<'\t'<<(double(drawn.position[2].raw)/65536.)
       <<'\t'<<drawn.color[0]<<'\t'<<drawn.color[1]<<'\t'<<drawn.color[2]<<'\t'<<drawn.size<<'\t'<<burst.acceleration[2]
       <<'\t'<<(double(e.position[0].raw)/65536.)<<'\t'<<(double(e.position[1].raw)/65536.)<<'\t'<<(double(e.position[2].raw)/65536.)
       <<'\t'<<e.rollTime<<'\t'<<int(e.currentAbility)<<'\t'<<e.hp<<'\t'<<e.mp<<'\n';
    // A last partial physical line can be safely skipped by a live observer.
    out.flush();
}
inline void tradeEvent(GameController &g,const char *kind,const Item &item) {
    inventoryEvent(g,kind,int(item.category),int(item.id),item.modifier,item.price(),true);
}
// Only collected when a playtest has requested a file. Both routines run on the
// main thread. The caller holds the world lock while reading loaded actors.
inline std::vector<int> &frameDurations()
{
    static std::vector<int> values;
    return values;
}
inline void observeFrame(int milliseconds)
{
    frameDurations().push_back(milliseconds);
}
inline void observeScene(GameController &game,const wchar_t *file,unsigned long long now)
{
    static std::ofstream frame(std::filesystem::path(std::wstring(file)+L".frames.tsv"),std::ios::app);
    static std::ofstream actors(std::filesystem::path(std::wstring(file)+L".actors.tsv"),std::ios::app);
    if (frame.tellp()==0)
        frame<<"tick_ms\tpitch\tyaw\trange\tcursor\tmap\tselected_npc\tobject_zone_x\tobject_zone_y\tobject_index\thp\txp\tframes\tmedian_ms\tp95_ms\tmax_ms\tloaded_mesh_radius\tactual_camera_distance\tjourney_pose\tpose_ms\tvx\tvy\tvz\tmana\tstamina\tblock_power\tmana_shield\tability\tvisible_terrain_sight\tfirst_street_target\tfirst_street_release\thorizon_geometry_reach\thorizon_terrain_tiles\thorizon_voxel_tiles\thorizon_towers\n";
    if (actors.tellp()==0)
        actors<<"tick_ms\tkind\tid\tname_or_type\tdx\tdy\tdz\tlevel_or_state\thp\thostility\trace\tbody_height\tsole_z\tability\tchest_model\n";
    auto &times=frameDurations();
    std::sort(times.begin(),times.end());
    if (!times.empty()) {
        const auto &e=game.m_player->m_entityData;
        float shield=0;
        for(const auto &buff:game.m_player->m_buffs) if(buff.type==BuffManashield)shield+=buff.strength;
        frame<<now<<'\t'<<game.m_cameraRotation[0]<<'\t'<<game.m_cameraRotation[2]<<'\t'<<game.m_cameraDistance
             <<'\t'<<game.isCursorVisible()<<'\t'<<game.m_mapOpen<<'\t'<<game.m_interactionCreatureId
             <<'\t'<<game.m_hoveredObject[0]<<'\t'<<game.m_hoveredObject[1]<<'\t'<<game.m_hoveredObject[2]
             <<'\t'<<e.hp<<'\t'<<e.xp<<'\t'<<times.size()<<'\t'<<times[times.size()/2]
             <<'\t'<<times[(times.size()*95-1)/100]<<'\t'<<times.back()<<'\t'<<game.m_loadedMeshRadius
             <<'\t'<<game.m_actualCameraDistance<<'\t'<<game.m_player->m_journey.pose<<'\t'<<game.m_player->m_journey.poseMs
             <<'\t'<<e.velocity[0]<<'\t'<<e.velocity[1]<<'\t'<<e.velocity[2]<<'\t'<<e.mp<<'\t'<<game.m_player->m_stamina<<'\t'<<e.blockPower
             <<'\t'<<shield<<'\t'<<int(e.currentAbility)<<'\t'<<game.m_visibleTerrainSight<<'\t'<<game.m_previousStreetTarget<<'\t'<<game.m_streetReleaseReason
             <<'\t'<<game.m_countryView.drawnReach<<'\t'<<game.m_countryView.terrainTiles
             <<'\t'<<game.m_countryView.voxelTiles<<'\t'<<game.m_countryView.outlinedTowns<<'\n';
        frame.flush();
        times.clear();
    }
    static unsigned long long nextActors=0;
    if (now<nextActors) return;
    nextActors=now+3000;
    const auto &origin=game.m_player->m_entityData.position;
    for (const auto &entry:game.m_world.m_creatures) {
        const auto *creature=entry.second;
        if (!creature || creature==game.m_player) continue;
        const auto &e=creature->m_entityData;
        plasma::Vector<3,float> d(e.position-origin);
        if (d.squaredLength()>128.f*128.f) continue;
        actors<<now<<"\tactor\t"<<entry.first<<'\t'<<std::string(e.name,strnlen_s(e.name,sizeof(e.name)))
              <<'\t'<<d[0]<<'\t'<<d[1]<<'\t'<<d[2]<<'\t'<<e.level<<'\t'<<e.hp
              <<'\t'<<int(e.hostilityType)<<'\t'<<e.race<<'\t'<<e.appearance.size[2]
              <<'\t'<<(double(e.position[2].raw)/65536.)-e.appearance.size[2]*.5<<'\t'<<int(e.currentAbility)<<'\t'<<int(e.appearance.chestModel)<<'\n';
    }
    int zx=int(origin[0])/256,zy=int(origin[1])/256;
    for (int x=zx-1;x<=zx+1;++x) for (int y=zy-1;y<=zy+1;++y) {
        if (x<0 || y<0 || x>=65536 || y>=65536) continue;
        auto *zone=game.m_world.zone(x,y);
        if (!zone) continue;
        for (size_t i=0;i<zone->m_objects.size();++i) {
            const auto &obj=zone->m_objects[i];
            plasma::Vector<3,float> d(obj.position-origin);
            if (d.squaredLength()>48.f*48.f) continue;
            actors<<now<<"\tobject\t"<<x<<','<<y<<','<<i<<'\t'<<obj.type<<'\t'<<d[0]<<'\t'<<d[1]
                  <<'\t'<<d[2]<<'\t'<<int(obj.active)<<"\t\t\t\t\t\t\t\n";
        }
    }
    actors.flush();
}
}
