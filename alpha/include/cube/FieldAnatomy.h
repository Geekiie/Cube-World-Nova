#pragma once

namespace cube::field_anatomy {

enum class Joint { None, Head, Chest };
struct Mount {
    Joint joint;
    float fore, lift, breadth, length, height;
};
inline bool headStudy(int species) {
    const int shape=species%10;
    return shape==0 || shape==3 || shape==4 || shape==7;
}
inline bool headKeepsake(int work) {
    return work==0 || work==2 || work==4 || work==5 || work==9;
}
#define NOVA_FITTED_FIELD_SHELLS 1
// These single-volume Alpha bodies contain both face and thorax. Each rise
// was measured against the occupied native voxels at the same articulated joint.
inline float singleBodyLift(int species) {
    switch(species) {
    case 7: return 0.58f; // Quarry Lamprey
    case 9: return 0.51f; // Cathedral Rockling
    case 11: return 0.53f; // Ratchet Scarab
    case 17: return 0.53f; // Valve Spitter
    case 27: return 0.58f; // Cistern Newt
    case 35: return 0.61f; // Hearth Grub
    case 37: return 0.49f; // Brierbell Toad
    case 55: return 0.53f; // Parchment Mite
    case 57: return 0.48f; // Ink Sac Polyp
    case 59: return 0.61f; // Candle Wight
    case 81: return 0.57f; // Sunplate Scarab
    case 87: return 0.44f; // Seepback Lizard
    case 89: return 0.60f; // Glassdune Warden
    case 99: return 0.53f; // Old Stumpwalker
    default: return .43f;
    }
}
inline Mount native(bool head,int headModel,int chestModel,bool keepsake=false,int species=-1) {
    const Joint preferred=head?Joint::Head:Joint::Chest;
    if((head?headModel:chestModel)>=0) {
        if(keepsake)return {preferred,head?-.08f:-.18f,.43f,1.10f,.73f,.69f};
        return {preferred,head?.18f:-.05f,.50f,1.12f,.92f,.72f};
    }
    // Some Alpha animals have a single body sprite that contains both head
    // and thorax. Its breathing, head turn and attack use this same joint.
    if(head && chestModel>=0)return {Joint::Chest,.22f,singleBodyLift(species),.85f,.58f,.54f};
    if(!head && headModel>=0)return {Joint::Head,-.19f,singleBodyLift(species),.91f,.65f,.52f};
    return {Joint::None,0,0,0,0,0};
}
}
