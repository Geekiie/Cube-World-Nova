#pragma once
// Patch 736 (the player, 2026-12-10, of a shop's display stands: "instead of it being instant purchase with
// e, it should like open a window with more details on the item with the spinning model so you can
// see the power level, class, stats, and such. Do that for all items on display at all shops."): the
// card of a ware on display. Client only. The pickup key on a shop's display ware (ShopWares.h
// ForSale) or on a stand's priced produce (MarketProduceDisplay.h standPrice) opens it; the card
// shows the piece turning in a well, what it is, its power, who can use it, its statistics against
// what is worn, the price and the purse, and its Buy button pays. Drawn by WareCardView.inl
// (included by GameController.cpp) with the menus' own NovaSkin pieces on the glass card.
namespace cube {
class GameController;
namespace ware_card {
bool isOpen();
// Open, or closed within the last moment (the key that answered the card is still held).
bool busy();
void close();
bool key(GameController &, unsigned char key);
bool click(GameController &);
void draw(GameController &);
}
}
