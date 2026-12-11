#pragma once
#include "cube/Creature.h"
#include "cube/World.h"
#include "cube/Zone.h"
#include <filesystem>
#include <fstream>
#include <iomanip>

namespace cube::playtest {
// Only the authority has the consumed zone index and validated ground key.
// The owner's ordinary client receives the accepted ItemPickupPacket.
inline void acceptedGroundItem(World &w,const Creature &taker,const Zone &zone,int index,const Zone::ZoneItem &ground) {
    static const wchar_t *file=_wgetenv(L"NOVA_FIELD_SURVEY");
    if(!file || !*file) return;
    static std::ofstream out(std::filesystem::path(std::wstring(file)+L".ground-pickups.tsv"),std::ios::app);
    if(!out) return;
    if(out.tellp()==0) out<<"tick_ms\tseed\tworld\tplayer\tname\tzone_x\tzone_y\tindex\tpickup_key\tground_x\tground_y\tground_z\tcategory\titem_id\tmodifier\tlevel\trarity\tmaterial\treservation\n";
    const auto &p=ground.position;
    const auto &item=ground.item;
    out<<std::fixed<<std::setprecision(4)<<GetTickCount64()<<'\t'<<w.getSeed()<<'\t'<<w.getName()<<'\t'
       <<taker.m_id<<'\t'<<std::string(taker.m_entityData.name,strnlen_s(taker.m_entityData.name,sizeof(taker.m_entityData.name)))<<'\t'
       <<zone.m_position[0]<<'\t'<<zone.m_position[1]<<'\t'<<index<<'\t'<<ground.pickupKey()<<'\t'
       <<p[0].raw/65536.<<'\t'<<p[1].raw/65536.<<'\t'<<p[2].raw/65536.<<'\t'
       <<int(item.category)<<'\t'<<int(item.id)<<'\t'<<item.modifier<<'\t'<<item.level<<'\t'
       <<int(item.rarity)<<'\t'<<int(item.material)<<'\t'<<ground.reservedId<<'\n';
    out.flush();
}
}
