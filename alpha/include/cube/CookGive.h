#pragma once
// 2.2.11: the give slot of a village cook's conversation (CookOrders.h). Client only. The panel is
// drawn by CookGiveView.inl (included by GameControllerRender.cpp) with the menus' own NovaSkin
// pieces; the conversation (LocalConversation.inl) opens it from the cook's "Bake / Cook / Roast
// something for me" topic. Choosing an ingredient takes one from the bag and sends
// InteractionGiveItem; the host walks the cook to the station and hands the dish back.
namespace cube {
class GameController;
class Creature;
namespace cook_give {
// True when this person cooks for travelers and is at work now.
bool canOffer(GameController &, const Creature &cook);
void open(GameController &, const Creature &cook);
void close();
bool isOpen();
// Once after an ingredient was handed over (the conversation closes and the cook goes to work).
bool consumeGiven(long long &cook);
bool key(GameController &, unsigned char key);
bool click(GameController &);
void draw(GameController &);
}
}
