// PreviewWidget displays item and skill descriptions.
#pragma once
#include <list>
#include <vector>
#include "plasma/Widget.h"
namespace cube {
class GameController;
struct Item;
class PreviewWidget : public plasma::Widget {
public:
    PreviewWidget(plasma::Engine *engine, plasma::Node *node, GameController *game);
    virtual void draw();

    Item *m_item;
    bool m_itemInfoFlag; // forwarded when drawing equipped items
    int m_skill;         // -1 when unset
    int m_skillLevel;
    int m_specialization;              // -1 when unset
    std::list<Item *> m_equippedItems; // Render's "Currently equipped" list
    GameController *m_game;
    // The card's regions as last drawn (NovaSkin.h draws the cards to them), in pixels from the
    // card's top-left corner: the heights of the item card, of its header and of the "Equipped"
    // card beside it (0: the shape's own), and the model's showcase well (x, y, width, height).
    float m_cardHeight = 0.f;
    float m_headerHeight = 0.f;
    float m_compareHeight = 0.f;
    float m_showcase[4] = {0.f, 0.f, 0.f, 0.f};
};
}
