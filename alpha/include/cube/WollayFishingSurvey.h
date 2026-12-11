#pragma once
#include "cube/Creature.h"
#include "cube/World.h"
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>

namespace cube::angling {
// Runs in the authoritative angling simulation. An ordinary client never
// receives another angler's private state through the network.
inline void observeLine(World &w,const Creature &player,const char *event,const plasma::Vector<3,Fixed> *cork=nullptr) {
    static const wchar_t *file=_wgetenv(L"NOVA_FIELD_SURVEY");
    if(!file || !*file || w.m_client) return;
    static std::ofstream out(std::filesystem::path(std::wstring(file)+L".angling.tsv"),std::ios::app);
    if(!out) return;
    if(out.tellp()==0) out<<"tick_ms\tseed\tworld\tplayer\tname\tevent\tline_age_ms\tcommand\tcommand_ms\tfloat_x\tfloat_y\tfloat_z\tlure_x\tlure_y\tlure_z\tbiting\thooked\tbite_age_ms\tline_blocks\tstrain\tstamina\tbait\tbraid\tnet\tice\tapproaching\n";
    const auto &l=player.m_line;
    out<<std::fixed<<std::setprecision(3)<<GetTickCount64()<<'\t'<<w.getSeed()<<'\t'<<w.getName()<<'\t'<<player.m_id<<'\t'
       <<std::string(player.m_entityData.name,strnlen_s(player.m_entityData.name,sizeof(player.m_entityData.name)))<<'\t'
       <<event<<'\t'<<l.age<<'\t'<<int(l.command)<<'\t'<<l.commandMs;
    for(int i=0;i<3;++i) {
        out<<'\t';
        if(cork) out<<(*cork)[i].raw/65536.;
    }
    for(int i=0;i<3;++i) out<<'\t'<<l.lure[i].raw/65536.;
    out<<'\t'<<l.biting<<'\t'<<l.hooked<<'\t'<<(l.biting?l.age-l.biteAt:-1)<<'\t'<<l.fight.line<<'\t'<<l.fight.strain
       <<'\t'<<l.fight.stamina<<'\t'<<l.luminous<<'\t'<<l.braided<<'\t'<<l.net<<'\t'<<l.ice<<'\t'<<l.approaching<<'\n';
    out.flush();
}
}
