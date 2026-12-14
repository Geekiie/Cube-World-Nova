#pragma once
namespace cube {
class World;
class Creature;
struct ServerUpdates;
namespace smoke_cover {
constexpr unsigned char Cast = 178, Veil = 179;
constexpr int Puff = 0x534d4b, Duration = 8000;
constexpr float Radius = 5.f;
inline bool contains(float x, float y, float z)
{
    return x*x + y*y <= Radius*Radius && z >= -2.4f && z <= 2.4f;
}
inline bool allied(int relation) { return relation != 1 && relation != 2; }
template<class C> inline bool hidden(const C &c)
{
    for (const auto &b : c.m_buffs) if (b.type == Veil && b.timeRemaining > 0) return true;
    return false;
}
void release(World &, Creature &, int, ServerUpdates &);
}
}
