#pragma once
#include "cube/widgets/InventoryWidget.h"
#include "cube/widgets/VoxelWidget.h"
#include "cube/SmithTempers.h"
#include <array>
namespace cube::bench {
inline bool showingKit(InventoryWidget &bag,GameController &g){
    return g.m_player && bag.m_viewMode==InventoryViewBag && bag.m_tabIndex==InventoryTabEquipment &&
           g.m_voxelPanel && g.m_voxelPanel->isVisible() && g.m_voxelWidget;
}
inline std::array<Item *,11> wornPieces(Equipment &eq){
    return {&eq.weaponRight,smithy::separateLeft(eq)?&eq.weaponLeft:nullptr,&eq.head,&eq.chest,&eq.shoulder,
            &eq.hands,&eq.feet,&eq.neck,&eq.ringLeft,&eq.ringRight,&eq.lamp};
}
inline int kitCell(float x,float y,float k) {
    x-=10*k;y-=54*k;
    if(x<0 || y<0 || y>=34*k || x>=407*k)return -1;
    int n=int(x/(37*k));
    return n<11 && x-n*37*k<34*k?n:-1;
}
}
