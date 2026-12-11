#include <cassert>
#include <string_view>
#include <vector>
#include "cube/Item.h"
#include "cube/SpriteIds.h"
#include "cube/WollayAngling.h"
#include "cube/WollaySwim.h"
#include "cube/WollayOldVoices.h"
#include "cube/Zone.h"

namespace fixture {
using namespace cube;
struct Sprite { int id; };

namespace nova {
    constexpr int hornSlot = 3100;
    bool hornInstalled = true;
    int modelSlot(std::string_view mod, std::string_view file, int fallback)
    {
        if (hornInstalled && mod == "wollay-quests" && file == "zzzz-caern-horn.cub")
            return hornSlot;
        return fallback;
    }
}

namespace angling {
using namespace cube::angling;
#include "fish_part.inc"
}

struct Zone {
    using ZoneItem = cube::Zone::ZoneItem;
    int m_position[2]{};
    std::vector<ZoneItem> m_items;
};

using namespace cube::voices;
using Point = plasma::Vector<3, Fixed>;
#include "generated_items.inc"

struct SpriteManager {
    Sprite selected;
    Sprite *sprite(int id) { selected.id = id; return &selected; }
    Sprite *itemSprite(const Item *item) {
        switch (item->category) {
#include "material_sprites.inc"
        default: return nullptr;
        }
    }
};

struct World { SpriteManager m_spriteManager; };

std::vector<int> visibleItems(Zone *zone)
{
    World m_world;
    std::vector<int> drawn;
    // The include opens the actual render loop and ends just before the first size lookup.
#include "ground_item_selection.inc"
        assert(sprite != nullptr);
        drawn.push_back(index);
    }
    return drawn;
}

void run()
{
    Item ore;
    ore.category = ItemCategoryMaterial;
    ore.id = MaterialItemNugget;
    SpriteManager manager;
    auto expectSprite = [&](const Item &item, int id) {
        auto *model = manager.itemSprite(&item);
        assert(model && model->id == id);
    };
    expectSprite(ore, SpriteIronNugget); // Existing untyped world drops.
    ore.material = ItemMaterialIron;
    expectSprite(ore, SpriteIronNugget);
    ore.material = ItemMaterialSilver;
    expectSprite(ore, SpriteSilverNugget);

    Item horn;
    horn.category = ItemCategoryMaterial;
    horn.id = MaterialItemHorn;
    expectSprite(horn, nova::hornSlot);
    nova::hornInstalled = false;
    expectSprite(horn, SpriteQuestItemAmulet01);

    Zone zone;
    assert(visibleItems(&zone).empty());
    gather(zone, 111, 68, 3, MaterialItemWaterFlask);
    gather(zone, 145, 68, 3, MaterialItemNugget);
    assert(zone.m_items.size() == 2);
    assert(zone.m_items[1].item.id == MaterialItemNugget);
    assert(zone.m_items[1].item.material == ItemMaterialIron);
    assert((visibleItems(&zone) == std::vector<int>{0, 1}));
    const auto plan = wollay::crownPlan(17);
    for (auto culture : {Giants, Dwarven}) {
        const auto q = site(plan, culture);
        zone.m_position[0] = q.u / 256;
        zone.m_position[1] = q.v / 256;
        artifact(zone, plan, culture, 0, 0, 100);
    }
    assert(zone.m_items.size() == 4);
    assert(zone.m_items[2].item.id == MaterialItemHorn);
    assert(zone.m_items[3].item.id == MaterialItemNugget && zone.m_items[3].item.material == ItemMaterialIron);
    assert((visibleItems(&zone) == std::vector<int>{0, 1, 2, 3}));

    Item unknown;
    unknown.category = ItemCategoryMaterial;
    unknown.id = 255;
    zone.m_items.clear();
    for (const auto &item : {unknown, ore, horn, unknown, horn, unknown}) {
        zone.m_items.emplace_back();
        zone.m_items.back().item = item;
    }
    zone.m_items[2].hiddenTimeRemaining = 50;
    assert((visibleItems(&zone) == std::vector<int>{1, 4}));
    assert(zone.m_items.size() == 6);
}
}

int main() { fixture::run(); }
