#pragma once
// 2.2.16: Nova's client-only particle effects (NovaFx.inl, the Particle effects option). Their
// Particle::type ids, clear of Alpha's (0..8), ecology's (21..24), the ford parts (0x4af0..), the
// spring vapour (0x4c5650) and the hatch (0x4854..). The update loop (GameController.cpp) gives
// gravity only to Spark and Splash; the others drift on their own velocity.
namespace cube { namespace fx {
enum Kind {
    Smoke = 0x4e4658,   // a grey puff rising from a fire, growing and fading
    Ember,              // a glowing speck rising from a fire, flickering out
    Spark,              // a hot speck thrown from a hit, falling
    Dust,               // a ground-coloured puff kicked up by a step, spreading and fading
    Splash,             // a water droplet thrown by a wade or a rain drop, falling
    Haze,               // a faint shimmering wisp rising over lava or a fire
    Mote,               // a drifting speck of the land's air: dust, pollen, ice glitter
    Breath,             // a faint puff of breath in the cold
    Ring,               // a rain drop's ring on the ground, widening and fading
    // 2.2.18: spell impacts (NovaFx.inl impact).
    Flash,              // a bright self-lit burst where a spell goes off, swelling and fading fast
    Scorch,             // a dark mark a spell leaves on the ground or a wall (or a wet one), lingering
    Shock,              // a blast's shockwave ring, self-lit, widening fast
    Steam,              // a white puff of steam (fire meeting water), rising quickly
    Arc,                // a jagged spark of a chain spell, flickering
    // 2.2.19: the schools' own impacts (NovaFx.inl impact): water splashes, earth breaks, lightning arcs.
    Crown,              // a water splash's crown: a ring of drops thrown up and out, collapsing
    Shard,              // a rock shard thrown out of an earth impact, tumbling and falling
    Crack,              // cracks split into the ground by an earth impact, lingering
    Bolt,               // a jagged lightning stroke from its position to its startPosition, flickering
    Ripple,             // a wet ring spreading on the ground or the water round a splash
    Droplet,            // a big water drop arcing out of a splash and falling
    Last = 0x4e466b // = Droplet (literal: the SDK id table parses *Ids.h)
};
inline bool kind(int type) { return type >= Smoke && type <= Last; }
inline bool falls(int type) { return type == Spark || type == Splash || type == Shard || type == Droplet; }
} }
