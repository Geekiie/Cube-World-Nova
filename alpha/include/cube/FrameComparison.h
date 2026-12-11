#pragma once
#include "cube/Creature.h"
#include "cube/GameController.h"
#include "cube/World.h"
#include "plasma/Node.h"
#include "plasma/Widget.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <psapi.h>
#pragma comment(lib,"Psapi.lib")

namespace cube::playtest {
inline void recordComparisonFrame(GameController &game) {
    static const wchar_t *prefix=_wgetenv(L"NOVA_COMPARE_FRAMES");
    if (!prefix || !*prefix) return;
    static ULONGLONG previous=0,nextField=0;
    if (!game.m_player || !game.m_gameScreen->isVisible() || game.m_world.getName().empty()) {
        previous=0;
        return;
    }
    const auto now=GetTickCount64();
    static std::ofstream frames(std::filesystem::path(std::wstring(prefix)+L".frames.tsv"));
    static std::ofstream field(std::filesystem::path(std::wstring(prefix)+L".field.tsv"));
    if (!frames || !field) return;
    if (!previous && frames.tellp()==std::streampos(0)) {
        frames<<"tick_ms\tinterval_ms\n";
        field<<"tick_ms\tx\ty\tz\thp\tyaw\twidth\theight\tmesh_radius\tnearby\tworking_bytes\n";
    }
    if (previous) frames<<now<<'\t'<<now-previous<<'\n';
    previous=now;
    if (now<nextField) return;
    nextField=now+500;
    game.m_world.enterRegions();
    const auto position=game.m_player->m_entityData.position;
    const float hp=game.m_player->m_entityData.hp;
    int nearby=0;
    for (const auto &entry:game.m_world.m_creatures) {
        const auto *actor=entry.second;
        if (actor && actor!=game.m_player && actor->m_entityData.hp>0 &&
            plasma::Vector<3,float>(actor->m_entityData.position-position).squaredLength()<6400) ++nearby;
    }
    game.m_world.leaveRegions();
    PROCESS_MEMORY_COUNTERS memory{};
    memory.cb=sizeof(memory);
    GetProcessMemoryInfo(GetCurrentProcess(),&memory,sizeof(memory));
    field<<now<<std::fixed<<std::setprecision(3)<<'\t'<<double(position[0].raw)/65536.
         <<'\t'<<double(position[1].raw)/65536.<<'\t'<<double(position[2].raw)/65536.
         <<'\t'<<hp<<'\t'<<game.m_cameraRotation[2]<<'\t'<<game.m_windowWidth<<'\t'<<game.m_windowHeight
         <<'\t'<<game.m_loadedMeshRadius<<'\t'<<nearby<<'\t'<<memory.WorkingSetSize<<'\n';
    field.flush();
    frames.flush();
}
}
