#pragma once
#include "cube/WollayHome.h"
#include "cube/ServerUpdates.h"

namespace cube { namespace cottage_card {
// 2.2.223: Read asks a furnishing's page; any other action uses it (the item pickers, 0x4811 and the
// shelf, offer and display pages, went with the card).
constexpr short Read=0x4810;
constexpr int Page=0x484f5047;
enum Access { Guest, Keeper, Unavailable };
#ifndef CUBE_SERVER
void close();
void open(GameController &,const plasma::Vector<3,int> &,const Zone::Object &);
void reply(GameController &,const ServerUpdates::ScarPassage &);
#endif
} }
