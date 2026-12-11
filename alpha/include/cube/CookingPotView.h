#pragma once
// 2.2.223 the cooking pot screen (the player: interacting with a cooking pot "should just open up the cooking pot
// screen"). Client only; drawn by CookingPotView.inl (included by GameControllerRender.cpp) with the menus'
// own NovaSkin card, wells and buttons. The interact key on a real cooking pot (an inn's stew pot, the camp
// kettle) opens it straight away; a plain campfire opens Alpha's Cooking tab. Left: the bag's foods and oddments.
// Right: up to five ingredients in the pot, the dish they make (named once it has been cooked before), Cook.
// A known recipe of Alpha's or Nova's (ginseng soup, a fish dish, a mushroom stew...) cooks as that recipe;
// anything else cooks by the pot's rules (CookingPot.h).
#include "plasma/Vector.h"
namespace cube {
class GameController;
namespace cook_pot {
void open(GameController &, const plasma::Vector<3, int> &address);
void close();
bool isOpen();
bool key(GameController &, unsigned char key);
bool click(GameController &);
bool wheel(GameController &, int delta);
void draw(GameController &);
}
}
