#pragma once
#include "cube/PilgrimFreight.h"

namespace cube::wollay {
constexpr int ReadRoadAccord=0x50476101,GateRoadNews=0x50476102,CourtWorksReply=0x50476103;
constexpr unsigned CourierMask=0x3ff;
inline unsigned courierMark(int site,int goods,bool attesting=false) {
    if((site!=0 && site!=1) || goods<Glass || goods>Seal || (attesting && goods!=Seal))return 0;
    return 1u<<(site*5+(attesting?4:goods-1));
}
inline const wchar_t *accordWords(int site) {
    return site?L"Glass Reach binds its blue seal to Alder Fold. Quarry carts may pass both gates without toll. Each court shall give shelter to stranded drivers.":
        L"Alder Fold binds its red seal to Glass Reach. Both courts shall guard the wagon road, receive the other's signed freight, and give aid after a wreck.";
}
inline const wchar_t *gateWords(unsigned credit,int seats,bool distant=false) {
    const unsigned west=courierMark(0,Seal),east=courierMark(1,Seal);
    // A guard in another town knows the deed only by carters' word.
    if(distant) {
        if(credit&(west|east))return L"Carters say you carried a court's seal on the Crown road. You're welcome at this gate.";
        if(credit&(courierMark(0,Freight)|courierMark(1,Freight)))return L"The drivers talk about Bram's freight and who brought it back. That was you, wasn't it?";
        return L"Carters from the Crown road know your courier mark. Go safely.";
    }
    if((credit&(west|east))==(west|east))return L"You carried both seals. I have your courier mark on my gate roll. Take the broad road in; the night watch keeps it open.";
    if(credit&west)return L"You brought the blue seal to Alder Fold. The watch has your name from the western court. Come through.";
    if(credit&east)return L"You carried the red seal to Glass Reach. Word reached this gate with the quarry carts. Welcome home.";
    if(credit&(courierMark(0,Seal,true)|courierMark(1,Seal,true)))return L"I recognize the witness mark you brought back from the charter road. Both councils stand behind that copy.";
    if(credit&(courierMark(0,Drawing)|courierMark(1,Drawing)))return L"The masons named you with the plan rolls. The court those plans raised keeps the Crown road open.";
    if(credit&(courierMark(0,Freight)|courierMark(1,Freight)))return L"Bram named you as the one who brought his freight back. The court put a watch on the wagon road.";
    if(credit&(courierMark(0,Glass)|courierMark(1,Glass)))return L"I know your mark from the quarry crates. The drivers say you brought their first load all the way to the other council.";
    return seats==3?L"Red wax from Alder Fold, blue from Glass Reach. Both courts have signed. I keep this gate open for the quarry carts.":
        seats==1?L"The western court has sealed its roll. We are still waiting for the eastern return.":
        L"Glass Reach has sealed its roll. The riders still wait on Alder Fold.";
}
}
