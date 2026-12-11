#pragma once
// 2.2.39: the Abyss (notes2239/abyss.md). The World's Scar opens beneath the Crown, the capital at the
// middle of the world. Its first twenty-five landings are the lift crews' working mine (the Upper Scar).
// Below the twenty-fifth, the last landing the crews stamped, the descent has rules of its own:
//   - the weight: every second spent below the Hush adds to a traveler's weight (0..1000), faster the
//     deeper the layer. It shows in the lamp light, the music and the traveler's own words, and from the
//     second stage it takes part of their health. Daylight on the surface lifts it, a sealed shrine rests
//     it, a keeper's fall eases it, and the Ash Archive's lantern and the Abyss relics slow it;
//   - checkpoints are scarce: below the Hush only a sealed rest shrine makes a landing fast (the lift's
//     every-fifth-landing anchor stops at the Hush), and a traveler who falls wakes at the last one;
//   - no resupply: the only stores below are the lift crews' rare supply caches, one take per traveler;
//   - each layer has its own name, light, architecture and music, and from the Wrong Vaults down the
//     geometry, the colours and the creatures stop behaving.
// Everything here is a pure function of the floor number, the Crown key and the traveler's own record;
// host and clients agree without packets. Revision-7 living worlds only (world()).
#include "cube/Item.h"
#include "cube/ItemIds.h"
#include "cube/Equipment.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <list>
#include <map>
#include <string>

namespace cube {
class World; class Creature; class GameController; struct ServerUpdates;
namespace wollay { namespace abyss {

template<class W> inline bool world(const W &w) { return w.m_livingGeography && w.m_marketTerritories>=7; }

constexpr int Start=25;   // the Hush: the Abyss begins at the last stamped landing
constexpr int Layers=9;   // 0 the Upper Scar, 1..8 the Abyss
struct Layer {
    int first;
    const wchar_t *name, *arrival;
    float gain;           // weight per second on this layer (before shelter)
    float hue;            // degrees the palette turns (-1: a fresh turn each landing)
    float grey, bleach;   // the palette's loss of colour, its drift toward bone
    float dim;            // the front light's share
    float decay;          // the soundtrack's wear (AdaptiveMusic Cue::decay)
};
inline constexpr Layer layers[Layers]={
    {1,  L"The Upper Scar",L"",0.f,0.f,0.f,0.f,1.f,0.f},
    {25, L"The Hush",L"The chain stops ringing below the last stamped landing. Nobody has counted the floors from here for a long time.",
         .35f,0.f,.12f,0.f,.96f,0.f},
    {40, L"The Lampless Reach",L"The old crews hung fewer lamps past this landing. Yours still burns, but the dark does not step back as far.",
         .50f,0.f,.22f,0.f,.91f,.08f},
    {60, L"The Hollow Choir",L"Something hums under the floor, a little out of tune with your footsteps.",
         .70f,14.f,.28f,0.f,.88f,.28f},
    {90, L"The Wrong Vaults",L"The ruins here were built from the roof down. Their doors open onto nothing.",
         .90f,32.f,.30f,0.f,.85f,.42f},
    {130,L"The False Sky",L"There are stars in the stone overhead. None of them are the ones over the Crown.",
         1.15f,64.f,.25f,.05f,.84f,.58f},
    {200,L"The Unmade",L"The creatures this deep have not agreed on their shapes.",
         1.45f,125.f,.30f,.10f,.82f,.72f},
    {300,L"The Quiet Below",L"The tune in your head has run out of notes. Only the count of landings is left.",
         1.80f,180.f,.45f,.22f,.80f,.86f},
    {500,L"The Bottomless",L"The landings go on below. From here the count is yours alone.",
         2.30f,-1.f,.35f,.15f,.78f,1.f}};
inline int layerOf(std::int64_t floor)
{
    int l=0;
    for(int i=1;i<Layers;++i) if(floor>=layers[i].first) l=i;
    return l;
}
inline unsigned mix(unsigned a,int b,int c)
{
    unsigned h=a^(unsigned(b)*0x9e3779b9u)^(unsigned(c)*0x85ebca6bu);
    h^=h>>16; h*=0x7feb352du; h^=h>>15; h*=0x846ca68bu; return h^(h>>16);
}

// ---- the landings with something on them (key: CrownPlan::key) -------------------------------------
// A sealed rest shrine stands on the first landing of every layer, every five hundredth landing past the
// thousandth, and on one landing in about every second run of twenty-four (never within four of a layer's
// first). They are the Abyss's only checkpoints.
inline bool shrine(unsigned key,std::int64_t floor)
{
    if(floor<Start) return false;
    for(int i=1;i<Layers;++i) if(floor==layers[i].first) return true;
    if(floor>=1000 && floor%500==0) return true;
    if(floor-layers[layerOf(floor)].first<4 || (floor<layers[Layers-1].first && layerOf(floor+4)!=layerOf(floor)) || (floor>=996 && floor%500>=496)) return false;
    const std::int64_t run=floor/24;
    const unsigned h=mix(key^0x53485249u,int(unsigned(run)^unsigned(run>>32)),7);
    return !(h&1u) && floor%24==int((h>>4)%24u);
}
// A lift crew's supply cache: a few landings into every layer, then on one landing in three runs of sixteen
// out of four; never on a shrine's.
inline bool cache(unsigned key,std::int64_t floor)
{
    if(floor<=Start || shrine(key,floor)) return false;
    for(int i=1;i<Layers;++i) if(floor==layers[i].first+3+int(mix(key^0x43414348u,i,5)%6u)) return true;
    const std::int64_t run=floor/16;
    const unsigned h=mix(key^0x43414348u,int(unsigned(run)^unsigned(run>>32)),11);
    return h%4u!=0 && floor%16==int((h>>5)%16u);
}

// ---- the weight ---------------------------------------------------------------------------------------
constexpr int Most=1000;
constexpr int Stages=5;
inline int stageOf(int weight)
{
    return weight>=850?4:weight>=600?3:weight>=400?2:weight>=200?1:0;
}
// What a shrine leaves on a traveler who rests at it (the deeper, the more stays).
inline int residual(int layer) { return std::clamp(layer,0,Layers-1)*22; }
constexpr float SurfaceRelief=6.f;   // per second in open daylight above the Scar
float skyRelief(World &,const Creature &);
constexpr float UpperRelief=1.5f;    // per second on the Upper Scar's landings
constexpr int KeeperRelief=80;       // when a landing's keeper falls

// ---- the relics: one for each layer, given at that layer's first shrine -----------------------------
constexpr unsigned RelicMark=0x4e415900u;
inline Item relic(int layer,int level)
{
    Item i;
    const bool ring=layer%2==1;
    i.category=static_cast<unsigned char>(ring?ItemCategoryRing:ItemCategoryNeck);
    i.id=0;
    constexpr int materials[Layers]={ItemMaterialSilver,ItemMaterialSilver,ItemMaterialGold,ItemMaterialSilver,ItemMaterialGold,
        ItemMaterialSilver,ItemMaterialGold,ItemMaterialSilver,ItemMaterialGold};
    i.material=static_cast<unsigned char>(materials[std::clamp(layer,0,Layers-1)]);
    i.modifier=RelicMark+unsigned(std::clamp(layer,0,Layers-1));
    i.rarity=ItemRarityYellow;
    i.level=static_cast<short>(std::clamp(level,1,32000));
    return i;
}
inline int relicLayer(const Item &i)
{
    if(i.modifier<=RelicMark || i.modifier>=RelicMark+Layers) return -1;
    const int layer=int(i.modifier-RelicMark);
    const Item pattern=relic(layer,1);
    return i.category==pattern.category && i.id==pattern.id && i.material==pattern.material?layer:-1;
}
inline const wchar_t *relicName(const Item &i)
{
    static constexpr const wchar_t *names[Layers]={L"",L"Hush-Stone Ring",L"Lampless Locket",L"Choir-Bone Ring",
        L"Wrong-Way Compass",L"False-Star Ring",L"Unmade Heart",L"Ring of the Quiet",L"Bottom Stone"};
    const int layer=relicLayer(i);
    return layer>0?names[layer]:nullptr;
}
// How much of the weight still reaches a traveler: the Ash Archive's lantern halves it, and each Abyss
// relic worn (neck and both rings) keeps another fifth of it off.
constexpr unsigned ArchiveLamp=0x41534c50u; // ash::Lamp (AshArchive.h)
inline float shelter(const Equipment &e)
{
    float share=1.f;
    if(e.lamp.category==ItemCategoryLamp && e.lamp.modifier==ArchiveLamp) share*=.5f;
    for(const Item *worn:{&e.neck,&e.ringLeft,&e.ringRight}) if(relicLayer(*worn)>0) share*=.8f;
    return share;
}

// ---- the look ----------------------------------------------------------------------------------------
inline float hueOf(int layer,std::int64_t floor)
{
    const float h=layers[std::clamp(layer,0,Layers-1)].hue;
    return h>=0.f?h:float(mix(0x48554531u,int(floor),int(floor>>31))%360u);
}
// A colour (0..255 channels, any type with operator[]) as this landing shows it.
template<class C> C tint(C c,int layer,std::int64_t floor)
{
    if(layer<=0) return c;
    const auto &l=layers[std::clamp(layer,0,Layers-1)];
    const float a=hueOf(layer,floor)*.0174533f, cs=std::cos(a), sn=std::sin(a)*.57735f, k=(1.f-cs)/3.f;
    const float r=float(c[0]),g=float(c[1]),b=float(c[2]);
    float o[3]={r*(cs+k)+g*(k-sn)+b*(k+sn), r*(k+sn)+g*(cs+k)+b*(k-sn), r*(k-sn)+g*(k+sn)+b*(cs+k)};
    const float grey=.30f*o[0]+.59f*o[1]+.11f*o[2];
    for(int i=0;i<3;++i) {
        o[i]+=(grey-o[i])*l.grey;
        o[i]+=(214.f-o[i])*l.bleach;
        c[i]=static_cast<unsigned char>(std::clamp(int(std::lround(o[i])),0,255));
    }
    return c;
}
// The same turn for a light colour (0..1 floats); dim scales it.
template<class V> void tintLight(V &v,int layer,std::int64_t floor,float dim)
{
    if(layer<=0 && dim>=1.f) return;
    std::array<unsigned char,3> c{};
    for(int i=0;i<3;++i) c[i]=static_cast<unsigned char>(std::clamp(int(v[i]*255.f),0,255));
    c=tint(c,layer,floor);
    for(int i=0;i<3;++i) v[i]=float(c[i])/255.f*dim;
}
// The lamp light a traveler's weight leaves them, and how far they can see.
inline float stageDim(int stage) { static constexpr float d[Stages]={1.f,.96f,.91f,.85f,.78f}; return d[std::clamp(stage,0,Stages-1)]; }
inline float stageReach(int stage) { static constexpr float d[Stages]={1.f,.97f,.92f,.86f,.80f}; return d[std::clamp(stage,0,Stages-1)]; }
inline float musicDecay(int layer,int stage)
{
    if(layer<=0) return 0.f;
    return std::clamp(layers[std::clamp(layer,0,Layers-1)].decay+.06f*float(stage),0.f,1.f);
}
// The traveler's own weight stage as the host last sent it (client view; the frame's light and music).
inline int &viewStage() { static int stage=0; return stage; }

// ---- passages (ServerUpdates::ScarPassage reply, host to one traveler) -------------------------------
// Weight: discoveries the weight, layer the stage, move 1 when the stage changed, depth the landing.
// Shrine: depth the landing, anchor the return anchor, layer the layer, discoveries the weight, archiveDone
//   the relic layer given (0 none); move 0 rested, 1 sealed (keeper still standing), 2 not your landing.
// Cache: depth the landing, move 0 taken, 1 already empty.
// Woke: position where the traveler wakes, depth that landing (move 1).
constexpr int WeightPage=0x4e415901, ShrinePage=0x4e415902, CachePage=0x4e415903, WokePage=0x4e415904,
              StationPage=0x4e415905;
enum StationChoice { TakeDraught=1,TakeBroth,PackStores,RestHere };
constexpr int StationMark=0x41425310,FullStores=7;
inline unsigned stationStamp(std::int64_t floor,int choice,int stores) {
    const auto key=static_cast<std::uint64_t>(floor);
    return mix(unsigned(key)^0x43414348u,int(key>>32),stores*8+choice);
}
// The old one-byte record was 1 when everything had been taken.
inline int remainingStores(unsigned stored) {
    return stored==1?0:(stored&~7u)==0xa0u?int(stored&7u):-1;
}
inline int takeStores(int stock,int choice) {
    if(stock<0 || stock>FullStores)return 0;
    if(choice==TakeDraught)return (stock&3)?1:0;
    if(choice==TakeBroth)return stock&4;
    return choice==PackStores?stock:0;
}
inline bool page(int reply) { return reply>=WeightPage && reply<=StationPage; }
// operateScar marks a Descent passage whose landing is in the Abyss (ScarPassage::layer bit; the strata,
// wing and street tallies stay below it) so scarMessage names the layer.
constexpr int Marked=0x100;

// ---- host (AbyssRules.inl, compiled in WollayScar.cpp) ----
void forget(World &);
void step(World &,const std::list<Creature *> &players,ServerUpdates &);   // WorldUpdate, once a second
// ---- client (AbyssView.inl, compiled in GameController.cpp): abyss::receive(GameController&,passage)
// and abyss::view(GameController&,ms), defined there. ----
}}}
