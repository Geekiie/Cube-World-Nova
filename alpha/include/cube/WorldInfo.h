// WorldInfo holds a saved-world name, seed, explored area and preview model for the selection
// screen. Destruction releases the preview and name.
#pragma once
#include <string>
#include "cube/Sprite.h"
#include "cube/WorldCard.h"

namespace cube {

struct WorldInfo {
    WorldInfo()
        : m_preview(0),
          m_exploredArea(0)
    {}
    virtual ~WorldInfo() { delete m_preview; }

    Sprite *m_preview; // owned
    std::string m_name;
    int m_seed;         // not set by the constructor
    int m_exploredArea; // 0
    int m_difficulty = 1; // 2.2.20: WorldDifficulty.h level (the catalog row's copy; Normal for older rows)
    world_card::Visit m_visit;
    world_card::Layout m_previewLayout=world_card::Seas;
    int m_previewSeed=0;
    bool m_travelerPin=false;
    int m_previewX = -1, m_previewY = -1;
};

}
