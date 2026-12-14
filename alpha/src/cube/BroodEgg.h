#pragma once
namespace cube {
class World;
class Creature;
struct BulletPacket;
namespace foe::arts {
void eggShot(World &, Creature &, const BulletPacket &);
}
}
