// Particle packet types and client particle modes.
#pragma once
namespace cube {
enum ParticleType {
    ParticleLitCube = 0,    // world-lit voxel debris
    ParticleFire = 1,       // orange/yellow colour chosen by the receiver
    ParticleGlow = 2,       // packet colour, independent of world light
    ParticleStationary = 3, // ages without integrating motion
    ParticleFishingLine = 6, // endpoints and sag for a single strand
    ParticleFishingRipple = 7, // one spreading crest on an exposed water plane
    ParticleCoilWake = 8,      // two broken foam banks shed by the rising sea serpent
    ParticleRain = 5,       // short-lived falling droplets collide with roofs and terrain
    ParticleLeaf = 4        // canopy colour, no gravity, passes through foliage
};
}
