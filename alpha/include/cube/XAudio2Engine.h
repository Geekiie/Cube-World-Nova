#pragma once
#include <list>
#include <map>
#include <string>
#include <set>
#include <vector>
#include "XAudio2_7.h"
#include "cube/Audio.h"
#include "cube/Music.h"

namespace cube {

class Database;
class BytesIO;

HRESULT FindChunk(BytesIO &stream, DWORD fourcc, DWORD &size, DWORD &position);
HRESULT FindChunk(HANDLE file, DWORD fourcc, DWORD &size, DWORD &position);
HRESULT ReadChunkData(BytesIO &stream, void *buffer, DWORD size, DWORD offset);
HRESULT ReadChunkData(HANDLE file, void *buffer, DWORD size, DWORD offset);

// XAudio2 implementation of Audio. Sounds load from data2.db or individual RIFF/WAVE files, are cached by identifier, and play on separate source voices. It also streams two music tracks.
class XAudio2Engine : public Audio {
public:
    // The source buffers and any extended codec format live for the duration of all their voices.
    struct Sound {
        WAVEFORMATEXTENSIBLE format{};
        XAUDIO2_BUFFER buffer{};
        std::vector<BYTE> samples,extendedFormat;
        const WAVEFORMATEX *voiceFormat() const {
            return extendedFormat.empty()?&format.Format:reinterpret_cast<const WAVEFORMATEX *>(extendedFormat.data());
        }
        Sound()=default;
        Sound(const Sound &)=delete;
        Sound &operator=(const Sound &)=delete;
        virtual ~Sound()=default;
    };

    XAudio2Engine();

    virtual void cleanUp();
    // M_music plays fileName; m_secondMusic plays secondFileName or is stopped when it is empty.
    virtual bool playMusic(const std::string &fileName, const std::string &secondFileName, bool loop);
    virtual void update();
    virtual void stopMusic();
    virtual bool isMusicPlaying();
    virtual void setMusicVolume(float volume, float secondVolume);
    // For volume > 0: creates a source voice for the sound's format, sets the volume, submits the
    // buffer, starts it, sets the frequency ratio and adds the voice to m_voices.
    virtual void play(int sound, float volume, float pan, float frequencyRatio, bool flag);
    // Returns the id of name, loading it on first use: from m_database's blob of that key when
    // m_database is set, else from the file. Parses "RIFF" / "WAVE" / "fmt " / "data" and assigns the
    // next id.
    virtual int soundId(const std::string &name);
    virtual int pcmSound(const std::string &name, const short *samples, unsigned frames, unsigned rate);
    virtual void ambience(int slot, int sound, float volume);
    void positionedAmbience(int slot,int sound,float volume,float pan) override;
    virtual AdaptiveMusic *adaptiveMusic() { return m_adaptive; }
    void muffle(float amount) override; // 2.2.39: the low-life low-pass on effects and ambience
    void echo(float amount) override;   // patch 712: a wet cave's answering echoes
    virtual ~XAudio2Engine();

    // CoInitializeEx, XAudio2Create, CreateMasteringVoice and the two Musics; false on failure.
    bool initialize();

protected:
    IXAudio2 *m_xaudio2;                       // XAudio2Create (initialize); released by the destructor
    IXAudio2MasteringVoice *m_masteringVoice;  // CreateMasteringVoice (initialize)
    std::list<IXAudio2SourceVoice *> m_voices; // playing sound voices (play adds, cleanUp removes)
    std::map<int, Sound *> m_sounds;           // by id
    std::map<std::string, int> m_soundIds;     // by name
    unsigned m_outputChannels=0;
    bool m_frontPair=false;
    Music *m_music;                            // (initialize; deleted by the destructor)
    Music *m_secondMusic;                      // (initialize; deleted by the destructor)
    Database *m_database;                      // "data2.db", opened by the constructor
    std::set<std::string> m_missingSounds;
    int m_lastSoundId;                         // soundId pre-increments it for each new sound
    // Nova looping ambience voices (rain beds); update() fades a stale slot.
    struct Ambience {
        IXAudio2SourceVoice *voice=nullptr;
        int sound=0;
        float volume=0.f;
        float baseMix[8]{};
        float pan=0.f;
        unsigned long touched=0; // timeGetTime of the last ambience() call
    };
    static constexpr int AmbienceSlots=14;   // 9..11: the trickle, stream and rough-water beds; 12, 13: a cave's drips and insects (patch 712)
    Ambience m_ambience[AmbienceSlots];
    unsigned long m_ambienceTick=0;
    // The adaptive soundtrack (2.2.12): created by initialize, destroyed before the XAudio2 engine.
    AdaptiveMusic *m_adaptive=nullptr;
    void stopAmbience(Ambience &slot);
    // Patch 712: the echoes still to sound (play queues them, update starts them when due).
    struct Echo { int sound; float volume,pan,ratio,lowPassHz; unsigned long due; };
    std::vector<Echo> m_echoes;
    float m_echo=0.f;
    void startVoice(int sound,float volume,float pan,float frequencyRatio,float lowPassHz);
};

}
