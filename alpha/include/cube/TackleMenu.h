#pragma once
#include "cube/WollayFishing.h"
#include <string>
namespace cube { class GameController; namespace tackle_menu {
enum Place { Away,Boat,Line,Net,Shore,Wing };
enum Rig { Plain=0,Glow=1,Braid=2 };
constexpr int OnLine=0x544b4c01,OnWater=0x544b4c02,InNet=0x544b4c03,OnShore=0x544b4c04,OnWing=0x544b4c05;
int stock(World &,Creature &);
bool canLower(World &,const Creature &);
Place place(const World &,const Creature &,bool shore=false,bool sky=false);
long long skyTarget(World &,Creature &);
bool skyInReach(World &,Creature &,const Creature *);
bool accepts(int revision,bool active,bool net);
bool anchor(World &,Creature &,bool lower);
// 2.2.223: R does the one fishing action that fits where the traveler is (SpecialItemUse.inl).
std::wstring verb(GameController &);
bool act(GameController &,const plasma::Vector<3,float> &ray,bool shift,bool relax=false);
} }
