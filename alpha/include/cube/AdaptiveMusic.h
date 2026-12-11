#pragma once
// The adaptive soundtrack's player (2.2.12). One XAudio2 source voice (48 kHz stereo, 16-bit) fed by a
// worker thread that decodes every stem of the playing track with the bundled Vorbis decoder and mixes
// them itself, so the explore, combat and boss stems of a track stay sample-locked: an intensity
// change only moves their volumes, the music never restarts or cuts. A change of track crossfades two
// decks (on the outgoing track's next bar line when it declares a tempo).
//
// The game thread only describes what it wants (cue); the thread owns all decoding, timing and fades
// in audio time. 2.2.14: the last cue holds until the game sends another (an empty track is the
// explicit silence); a game thread that hitches, loads or is held by a device reset while tabbed out no
// longer fades the music out and restarts it. Stems are read whole into memory off the mixer thread,
// so loops and track changes never wait on the disk. A track asked for again within three minutes
// resumes where it was left.
#include <string>

struct IXAudio2;

namespace cube {

class AdaptiveMusic {
public:
    // A stem group's own clock: its tempo grid and loop (sample frames at the stems' rate; loopEnd 0 =
    // the end of the group's first stem).
    struct Timing {
        float bpm = 0.f, beatsPerBar = 4.f, firstBeat = 0.f;
        long long loopStart = 0, loopEnd = 0;
    };
    struct Track {
        std::string id;           // identity (the folder); empty for silence
        std::wstring stems[3];    // explore, combat, boss: resolved file paths, empty when absent
        // 1: lockstep (one clock for all three stems, timing[0]). 0: independent (explore runs on
        // timing[0]; combat and boss are a lockstep pair on timing[1]). -1: decide from the files
        // (independent when the combat stem's length differs from explore's by more than 0.5 %).
        int lockstep = -1;
        Timing timing[2];
        float gain = 1.f;
        // Patch 739: two arrangements of one piece (the same length, tempo and bars) name the same word here;
        // a change from one to the other carries on from the bar the first has reached, not from the top.
        std::string sync;
    };
    struct Cue {
        Track track;
        int intensity = 0;        // 0 explore, 1 combat, 2 boss
        float volume = 0.f;       // the music option times any ducking, 0..1
        float fadeUp = 2.5f;      // seconds for a rise of one intensity step (independent: explore -> pair)
        float fadeDown = 6.f;     // seconds for a fall of one intensity step (lockstep; boss -> combat)
        float battleReturn = 4.f; // independent tracks: seconds for the pair -> explore crossfade
        float crossfade = 4.f;    // seconds for a track change
        // 2.2.39 (the Abyss, Abyss.h): 0..1, how worn the music sounds. It eases in over a few seconds:
        // the mix is heard through rock (a low pass), draws toward the middle, sags and wavers in pitch
        // like a stretched tape and, near 1, loses resolution. 0 is the music as written.
        float decay = 0.f;
    };
    struct Status {
        std::string playing;      // the audible deck's track id
        float level = 0.f;        // 0..2, the stem blend
        float battle = 0.f;       // independent tracks: 0 explore .. 1 the combat/boss pair
        bool lockstep = true;     // the audible deck's mode
        long long explorePos = 0; // the audible deck's explore clock, in its sample frames (diagnostics)
        float volume = 0.f;
        bool underrun = false;    // the queue ran dry at least once since the last status
    };

    explicit AdaptiveMusic(IXAudio2 *xaudio2);
    ~AdaptiveMusic();
    AdaptiveMusic(const AdaptiveMusic &) = delete;
    AdaptiveMusic &operator=(const AdaptiveMusic &) = delete;

    // Game thread, about once a frame.
    void cue(const Cue &cue);
    Status status();

private:
    struct Impl;
    Impl *m_impl;
};

}
