#pragma once
namespace cube::spellsound {
// SoundPacket.sound ids (clear of Alpha's sounds, the cries at 0x6c40 and the other Nova voices).
enum Sound {
    WaterSlosh = 0x6d00, // a heavy water blast breaking: a wet slap and a falling slosh
    WaterPatter,         // drops raining back down after a splash crown
    EarthCast,           // a stone scrape and a low heave as earth is torn up
    EarthCrunch,         // a rock bursting: a thump and a gravel crunch
    EarthRumble,         // the ground heaving: a long low rumble with stones knocking
    ElectricCast,        // a dry static snap
    ElectricZap,         // a short discharge
    ElectricThunder,     // a thunder crack rolling away
    FireWhoomp,          // a fire blast's deep whoomp and crackle
    StormRoll, Waystone, Waygate,
    Last
};
}
