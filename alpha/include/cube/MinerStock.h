#pragma once
// 2.2.9 (the player: "Can't find a miner shop anywhere"; "a lvl 1 provisioner selling level 60
// bombs"): the stock of the miner's stand in a town's underground settlement. The stand's vendor
// is placed by the settlement layout (a Quartermaster named Miner, see notes229/mining-blocks.md);
// town_depths::populate stocks it here instead of the grocer's shelves. Everything is at the
// vendor's own level (the place's level band), never above it, with no rand() draw:
// - Iron Pickaxes by tier: white and green on the first floor, blue from the third (floor 2),
//   purple from the fifth (floor 4); a legendary pick is only ever found (MiningStrike.h tiers);
// - a miner's lamp, white on the first floor, green below;
// - bombs, the only other thing that takes ore out of the rock (OreMining.h); 2.2.222: by the
//   same tiers as the picks, since a bomb's rarity is its strength against ore (MiningStrike.h).
// Ore and gems sell to the stand at the ordinary trade window, as to any vendor.
#include "cube/Spawn.h"
#include "cube/ItemIds.h"
#include "cube/Item.h"
#include <algorithm>
#include <cstring>

namespace cube { namespace mining {
inline bool minerStand(const Spawn &s) { return std::strncmp(s.name, "Miner", sizeof(s.name)) == 0; }
inline void stockMinerStand(Spawn &s, int floor)
{
    const int level = (std::max)(1, int(s.level));
    const int f = (std::max)(0, floor);
    const int best = (std::min)(int(ItemRarityPurple), 1 + f / 2);
    for (int rarity = ItemRarityWhite; rarity <= best; ++rarity) {
        Item pick;
        pick.category = ItemCategoryWeapon; pick.id = WeaponIronPickaxe; pick.material = ItemMaterialIron;
        pick.level = short(level); pick.rarity = static_cast<unsigned char>(rarity);
        pick.modifier = 1 + int((unsigned(s.creatureId) * 2654435761u + unsigned(rarity) * 40503u + unsigned(f)) % 99u);
        s.inventory.add(pick, 0);
    }
    Item lamp;
    lamp.category = ItemCategoryLamp; lamp.id = LampLamp; lamp.material = ItemMaterialIron;
    lamp.level = short(level); lamp.rarity = static_cast<unsigned char>(f == 0 ? ItemRarityWhite : ItemRarityGreen);
    s.inventory.add(lamp, 0);
    for (int rarity = ItemRarityWhite; rarity <= best; ++rarity) {
        Item bomb;
        bomb.category = ItemCategoryConsumable; bomb.id = ConsumableBomb; bomb.level = short(level);
        bomb.rarity = static_cast<unsigned char>(rarity);
        s.inventory.add(bomb, 0);
    }
}
}} // namespace cube::mining
