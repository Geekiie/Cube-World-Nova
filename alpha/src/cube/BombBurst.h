#pragma once
namespace cube::bomb_burst {
constexpr int Packet = 0x424d42;
template<class Updates,class Position>
inline void emit(Updates *out, const Position &center, float radius)
{
    if (!out) return;
    typename Updates::ParticlePacket packet;
    packet.position = center;
    packet.color = {1.f,.53f,.12f,1.f};
    packet.type = Packet;
    packet.size = radius;
    packet.acceleration = {0.f,0.f,0.f};
    packet.spread = 0.f;
    packet.count = 1;
    out->particles.push_back(packet);
}
}
