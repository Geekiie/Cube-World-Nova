// AdaptionWidget displays equipment adaptation controls.
#pragma once
#include "plasma/Widget.h"
#include "cube/BenchPiece.h"
namespace cube {
class GameController;
struct Item;
class AdaptionWidget : public plasma::Widget {
public:
    AdaptionWidget(plasma::Engine *engine, plasma::Node *node, GameController *game, plasma::Node *itemFrame,
                   plasma::Node *rightArrow);
    virtual void draw();
    virtual void resized();
    bool fit();
    Item *getItem();
    bool isPointerOverGoodbye();
    bool isPointerOverUpgrade();
    void offer(int tab,int index,Item *worn=nullptr);
    bench::Piece m_piece;
    GameController *m_game;
    plasma::Node *m_itemFrame;
    plasma::Node *m_rightArrow;
};
}
