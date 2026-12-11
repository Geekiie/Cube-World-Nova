#pragma once
#include <string>

namespace cube {
class AdaptiveMusic;
// Audio defines music streaming, sound loading and playback.
class Audio {
public:
    // Releases finished sound voices.
    virtual void cleanUp() = 0;
    // Starts one or two music streams; an empty second filename disables that stream.
    virtual bool playMusic(const std::string &fileName, const std::string &secondFileName, bool loop) = 0;
    // Refills music stream buffers.
    virtual void update() = 0;
    // Stops both music streams.
    virtual void stopMusic() = 0;
    virtual bool isMusicPlaying() = 0;
    // Sets the volume of each music stream.
    virtual void setMusicVolume(float volume, float secondVolume) = 0;
    // Plays a cached sound with its listener-relative balance.
    virtual void play(int sound, float volume, float pan, float frequencyRatio, bool flag) = 0;
    // Loads a sound once and returns its identifier, or zero on failure.
    virtual int soundId(const std::string &name) = 0;
    // Nova: registers 16-bit mono PCM made in memory under name (once) and
    // returns its id, or the existing id when name is already loaded.
    virtual int pcmSound(const std::string &name, const short *samples, unsigned frames, unsigned rate) = 0;
    // Nova: a continuous ambience voice per slot (0-3) that loops sound without
    // a seam. A new volume changes the level in place; volume 0 stops the
    // voice. A slot not refreshed for half a second fades out by itself, so
    // leaving the game screen never strands a loop.
    virtual void ambience(int slot, int sound, float volume) = 0;
    // Nova (2.2.12): the adaptive soundtrack's stem mixer, or null when there is none. Appended
    // last so the slots above keep their places.
    virtual AdaptiveMusic *adaptiveMusic() { return nullptr; }
    virtual void positionedAmbience(int slot,int sound,float volume,float pan) { ambience(slot,sound,volume); }
    // 2.2.39 (NovaUiFeel.h): low life muffles the world's sounds, 0 clear .. 1 heavily muffled.
    // Appended last; the default does nothing.
    virtual void muffle(float amount) { (void)amount; }
    // Patch 712 (the player: "add some kind of echo to make it sound more like we're in a wet cave"): while
    // amount is above 0, every effect is answered by two soft, dulled repeats a moment later, as
    // from wet rock walls; 0 none .. 1 a hall of wet stone. Appended last; the default does nothing.
    virtual void echo(float amount) { (void)amount; }
};
}
