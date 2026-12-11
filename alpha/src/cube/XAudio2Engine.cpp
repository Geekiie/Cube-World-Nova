#include "Nova.h"
// XAudio2Engine plays sounds and music. The RIFF chunk helpers read either files or database blobs.
#include <windows.h>
#include <algorithm>
#include <set>
#include <cmath>
#include "XAudio2_7.h"
#include "cube/XAudio2Engine.h"
#include "cube/AdaptiveMusic.h"
#include "cube/FieldSound.h"
#include "cube/BytesIO.h"
#include "cube/Database.h"
#include "cube/WaveFile.h"
#include "cube/SoundTrace.h"
#include <memory>

namespace cube {

namespace {
// 2.2.39 (NovaUiFeel.h, Audio::muffle): the low-life muffle, 0 clear .. 1 heavily muffled. Every
// effect and ambience voice is made with a filter (a pass-through while clear) and low-passed from
// about 20 kHz down to about 1.6 kHz as the muffle rises.
float g_muffle = 0.f;
void applyMuffle(IXAudio2Voice *voice, unsigned rate)
{
    if (!voice) return;
    XAUDIO2_FILTER_PARAMETERS filter{LowPassFilter, 1.f, 1.f};
    if (g_muffle > .001f && rate > 0) {
        const float hz = 20000.f * std::pow(.08f, (std::min)(1.f, g_muffle));
        filter.Frequency = (std::min)(1.f, 2.f * std::sin(3.14159265f * (std::min)(hz, float(rate) * .45f) / float(rate)));
    }
    voice->SetFilterParameters(&filter);
}
unsigned voiceRate(IXAudio2Voice *voice)
{
    XAUDIO2_VOICE_DETAILS details{};
    voice->GetVoiceDetails(&details);
    return details.InputSampleRate;
}
}

Music::Music(IXAudio2 *xaudio2)
    : m_xaudio2(xaudio2),
      m_voice(0),
      m_playing(false),
      m_loop(false),
      m_endOfStream(false),
      m_decoderOpen(false),
      m_bufferIndex(0),
      m_volume(1.0f)
{}

XAudio2Engine::XAudio2Engine()
    : m_xaudio2(0),
      m_masteringVoice(0),
      m_music(0),
      m_secondMusic(0),
      m_database(0),
      m_lastSoundId(0)
{
    m_database = new Database;
    m_database->openArchive("data2.db");
}

XAudio2Engine::~XAudio2Engine()
{
    for (auto &slot : m_ambience)
        stopAmbience(slot);
    // Destroy outstanding voices before releasing the sample buffers they reference.
    for(auto *voice:m_voices)voice->DestroyVoice();
    m_voices.clear();
    for (std::map<int, Sound *>::iterator it = m_sounds.begin(); it != m_sounds.end(); ++it)
        delete it->second;
    delete m_music;
    delete m_secondMusic;
    delete m_adaptive; // joins its worker and destroys its voice while XAudio2 still runs
    m_adaptive = nullptr;
    if (m_masteringVoice)
        m_masteringVoice->DestroyVoice();
    if (m_xaudio2)
        m_xaudio2->Release();
    delete m_database;
}

namespace {
constexpr DWORD MaxSoundBytes=0x80000000u; // XAudio2 2.7 source-buffer limit.
bool readAt(HANDLE file,uint64_t offset,void *buffer,DWORD size) {
    LARGE_INTEGER at;at.QuadPart=static_cast<LONGLONG>(offset);
    DWORD got=0;
    return SetFilePointerEx(file,at,nullptr,FILE_BEGIN) && ReadFile(file,buffer,size,&got,nullptr) && got==size;
}
}
HRESULT FindChunk(BytesIO &stream,DWORD id,DWORD &size,DWORD &position)
{
    auto read=[&](uint64_t at,void *out,DWORD n) {
        if(at>stream.m_data.size() || n>stream.m_data.size()-size_t(at))return false;
        if(n)std::memcpy(out,stream.m_data.data()+size_t(at),n);
        return true;
    };
    wave_file::Chunk chunk;
    const bool found=wave_file::find(stream.m_data.size(),read,id,chunk);
    size=chunk.size;position=chunk.offset;
    return found?S_OK:S_FALSE;
}
HRESULT FindChunk(HANDLE file,DWORD id,DWORD &size,DWORD &position)
{
    LARGE_INTEGER length;wave_file::Chunk chunk;
    auto read=[&](uint64_t at,void *out,DWORD n){return readAt(file,at,out,n);};
    const bool found=GetFileSizeEx(file,&length) && length.QuadPart>=0 &&
        wave_file::find(uint64_t(length.QuadPart),read,id,chunk);
    size=chunk.size;position=chunk.offset;
    return found?S_OK:S_FALSE;
}
HRESULT ReadChunkData(BytesIO &stream,void *out,DWORD size,DWORD offset)
{
    if(size_t(offset)>stream.m_data.size() || size>stream.m_data.size()-size_t(offset))return S_FALSE;
    if(size)std::memcpy(out,stream.m_data.data()+offset,size);
    return S_OK;
}
HRESULT ReadChunkData(HANDLE file,void *out,DWORD size,DWORD offset)
{
    return readAt(file,offset,out,size)?S_OK:S_FALSE;
}

void XAudio2Engine::cleanUp()
{
    std::list<std::list<IXAudio2SourceVoice *>::iterator> finished;
    for (std::list<IXAudio2SourceVoice *>::iterator it = m_voices.begin(); it != m_voices.end(); ++it) {
        XAUDIO2_VOICE_STATE state;
        (*it)->GetState(&state);
        if (state.BuffersQueued == 0) {
            (*it)->DestroyVoice();
            finished.push_back(it);
        }
    }
    for (std::list<std::list<IXAudio2SourceVoice *>::iterator>::iterator it = finished.begin(); it != finished.end();
         ++it)
        m_voices.erase(*it);
}

bool XAudio2Engine::initialize()
{
    CoInitializeEx(NULL, COINIT_MULTITHREADED);
    if (FAILED(XAudio2Create(&m_xaudio2)))
        return false;
    if (FAILED(m_xaudio2->CreateMasteringVoice(&m_masteringVoice)))
        return false;
    XAUDIO2_VOICE_DETAILS master{};
    m_masteringVoice->GetVoiceDetails(&master);
    m_outputChannels=master.InputChannels;
    if(sound_trace::on())m_masteringVoice->SetVolume(0.f);   // patch 713: a traced test is silent
    XAUDIO2_DEVICE_DETAILS device{};
    m_frontPair=m_outputChannels==2;
    if(SUCCEEDED(m_xaudio2->GetDeviceDetails(0,&device)) && device.OutputFormat.dwChannelMask)
        m_frontPair=(device.OutputFormat.dwChannelMask&3u)==3u;
    m_music = new Music(m_xaudio2);
    m_secondMusic = new Music(m_xaudio2);
    m_adaptive = new AdaptiveMusic(m_xaudio2);
    return true;
}

bool XAudio2Engine::isMusicPlaying()
{
    return m_music->isPlaying() || m_secondMusic->isPlaying();
}

void XAudio2Engine::play(int sound, float volume, float pan, float frequencyRatio, bool flag)
{
    volume=(float)nova::fire(nova::Sound,volume,{},{{"sound_id",sound}});
    if (volume <= 0.0f)
        return;
    if(sound_trace::on()) {   // patch 713
        std::string name="#"+std::to_string(sound);
        for(const auto &entry:m_soundIds)if(entry.second==sound){name=entry.first;break;}
        sound_trace::line(GetTickCount(),m_echo>.02f?"play+echo":"play",name,volume,pan);
    }
    startVoice(sound,volume,pan,frequencyRatio,0.f);
    // Patch 712: in a wet cave the walls answer, twice, softer and duller each time and from the other side.
    if(m_echo>.02f && volume>.012f && m_echoes.size()<24 && m_sounds[sound]) {
        const unsigned long now=GetTickCount();
        m_echoes.push_back({sound,volume*.36f*m_echo,-pan*.45f,frequencyRatio,3400.f,now+170});
        m_echoes.push_back({sound,volume*.17f*m_echo,pan*.30f,frequencyRatio,2000.f,now+350});
    }
}

void XAudio2Engine::echo(float amount)
{
    m_echo=(std::max)(0.f,(std::min)(1.f,amount));
    if(m_echo<=.02f)m_echoes.clear();
}

void XAudio2Engine::startVoice(int sound, float volume, float pan, float frequencyRatio, float lowPassHz)
{
    Sound *cachedSound = m_sounds[sound];
    if (cachedSound) {
        IXAudio2SourceVoice *voice = 0;
        if(FAILED(m_xaudio2->CreateSourceVoice(&voice,cachedSound->voiceFormat(),XAUDIO2_VOICE_USEFILTER)) || !voice)return;
        if(g_muffle>.001f)applyMuffle(voice,cachedSound->format.Format.nSamplesPerSec); // 2.2.39
        else if(lowPassHz>0.f) {
            const float rate=float(cachedSound->format.Format.nSamplesPerSec);
            if(rate>0.f) {
                XAUDIO2_FILTER_PARAMETERS filter{LowPassFilter,1.f,1.f};
                filter.Frequency=(std::min)(1.f,2.f*std::sin(3.14159265f*(std::min)(lowPassHz,rate*.45f)/rate));
                voice->SetFilterParameters(&filter);
            }
        }
        const unsigned inputs=cachedSound->format.Format.nChannels;
        if(m_frontPair && m_outputChannels>=2 && m_outputChannels<=8 &&
           (inputs==1 || inputs==2) && std::abs(pan)>.001f) {
            float levels[16]{};
            voice->GetOutputMatrix(m_masteringVoice,inputs,m_outputChannels,levels);
            fieldsound::balance(levels,inputs,pan);
            voice->SetOutputMatrix(m_masteringVoice,inputs,m_outputChannels,levels);
        }
        voice->SetVolume(volume);
        voice->SetFrequencyRatio(frequencyRatio);
        if(FAILED(voice->SubmitSourceBuffer(&cachedSound->buffer)) || FAILED(voice->Start(0))) {
            voice->DestroyVoice();
            return;
        }
        m_voices.push_back(voice);
    }
}

void Music::stop()
{
    if(m_voice) {
        m_voice->Stop();
        m_voice->DestroyVoice();
        m_voice=nullptr;
    }
    if(m_decoderOpen) {
        ov_clear(&m_vorbisFile);
        m_decoderOpen=false;
    }
    m_playing=false;m_endOfStream=false;m_bufferIndex=0;
}

bool Music::nextBuffer()
{
    DWORD bytes=0;
    int section=0;
    bool rewound=false;
    while(bytes<BufferSize) {
        const long count=ov_read(&m_vorbisFile,reinterpret_cast<char*>(m_buffers[m_bufferIndex])+bytes,
                                 int(BufferSize-bytes),0,2,1,&section);
        if(count>0) {bytes+=DWORD(count);rewound=false;continue;}
        if(count==0 && m_loop && !rewound && ov_pcm_seek(&m_vorbisFile,0)==0) {
            rewound=true;continue;
        }
        m_endOfStream=true;break;
    }
    if(!bytes)return false;
    XAUDIO2_BUFFER buffer{};
    buffer.Flags=m_endOfStream?XAUDIO2_END_OF_STREAM:0;
    buffer.AudioBytes=bytes;
    buffer.pAudioData=m_buffers[m_bufferIndex];
    if(FAILED(m_voice->SubmitSourceBuffer(&buffer)))return false;
    m_bufferIndex=(m_bufferIndex+1)%BufferCount;
    return true;
}

bool Music::playFile(const std::string &fileName,bool loop)
{
    stop();
    FILE *file=_wfopen(nova::asset(fileName).c_str(),L"rb");
    if(!file)return false;
    if(ov_open(file,&m_vorbisFile,nullptr,0)<0) {fclose(file);return false;}
    m_decoderOpen=true;
    vorbis_info *info=ov_info(&m_vorbisFile,-1);
    if(!info || info->channels<1 || info->channels>8 || info->rate<=0) {stop();return false;}
    WAVEFORMATEX format{};
    format.wFormatTag=WAVE_FORMAT_PCM;
    format.nChannels=WORD(info->channels);
    format.nSamplesPerSec=DWORD(info->rate);
    format.wBitsPerSample=16;
    format.nBlockAlign=WORD(format.nChannels*2);
    format.nAvgBytesPerSec=format.nSamplesPerSec*format.nBlockAlign;
    m_loop=loop;
    if(FAILED(m_xaudio2->CreateSourceVoice(&m_voice,&format)) || !nextBuffer()) {stop();return false;}
    m_voice->SetVolume(m_volume);
    if(FAILED(m_voice->Start())) {stop();return false;}
    m_playing=true;
    return true;
}

bool XAudio2Engine::playMusic(const std::string &fileName, const std::string &secondFileName, bool loop)
{
    // Nova streams no music (2.2.5): Alpha itself never started a track, and
    // the only callers were Nova's field/fight phrases and the Lua nova.music
    // binding. Refusing here keeps every native, mod or Lua path silent.
    // The 2.2.12 adaptive soundtrack does not use these two streams: it has its own stem mixer
    // (AdaptiveMusic, driven by GameController::updateScore).
    constexpr bool NovaStreamsMusic=false;
    if (!NovaStreamsMusic) {
        (void)fileName; (void)loop;
        m_music->stop();
        m_secondMusic->stop();
        return false;
    }
    if (secondFileName.empty())
        m_secondMusic->stop();
    else
        m_secondMusic->playFile(secondFileName, loop);
    return m_music->playFile(fileName, loop);
}

void XAudio2Engine::setMusicVolume(float volume, float secondVolume)
{
    m_music->setVolume(volume);
    m_secondMusic->setVolume(secondVolume);
}

int XAudio2Engine::soundId(const std::string &name)
{
    std::map<std::string, int>::iterator found = m_soundIds.find(name);
    if (found != m_soundIds.end() && found->second != 0)
        return found->second;
    // 2.2.17 (freezes): a name with no sound was looked up in the sound database again on every call
    // (some are asked for each frame or each step); it is now remembered as missing.
    if(m_missingSounds.count(name))return 0;
    auto sound=std::make_unique<Sound>();
    auto load=[&](auto &source) {
        DWORD n=0,at=0,bytes=0,start=0;
        if(FindChunk(source,wave_file::format,n,at)!=S_OK || n<16 || n==17 || n>18+65535 ||
           FindChunk(source,wave_file::data,bytes,start)!=S_OK || !bytes || bytes>MaxSoundBytes)return false;
        if(n>sizeof(sound->format)) {
            sound->extendedFormat.resize(n);
            if(ReadChunkData(source,sound->extendedFormat.data(),n,at)!=S_OK)return false;
            std::memcpy(&sound->format,sound->extendedFormat.data(),sizeof(sound->format));
        } else if(ReadChunkData(source,&sound->format,n,at)!=S_OK)return false;
        const auto &fmt=sound->format.Format;
        if(!fmt.nChannels || !fmt.nSamplesPerSec || !fmt.nBlockAlign ||
           (n>=18 && 18u+fmt.cbSize>n) ||
           (fmt.wFormatTag==WAVE_FORMAT_EXTENSIBLE && fmt.cbSize<22) ||
           ((fmt.wFormatTag==WAVE_FORMAT_PCM || fmt.wFormatTag==WAVE_FORMAT_IEEE_FLOAT) && bytes%fmt.nBlockAlign))
            return false;
        sound->samples.resize(bytes);
        if(ReadChunkData(source,sound->samples.data(),bytes,start)!=S_OK)return false;
        sound->buffer.AudioBytes=bytes;sound->buffer.pAudioData=sound->samples.data();
        sound->buffer.Flags=XAUDIO2_END_OF_STREAM;
        return true;
    };
    bool ok=false;
    if(m_database) {
        BytesIO stream;
        // Vanilla spells Fireball with a capital F. Loose lowercase sounds still take precedence.
        if(m_database->read(name,stream) || (name=="fireball.wav" && m_database->read("Fireball.wav",stream))) {
            stream.descramble();ok=load(stream);
        }
    } else {
        const std::wstring path(name.begin(),name.end());
        HANDLE file=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(file!=INVALID_HANDLE_VALUE) {
            struct Close {HANDLE file;~Close(){CloseHandle(file);}} close{file};
            ok=load(file);
        }
    }
    if(!ok) {
        if(m_missingSounds.size()<4096)m_missingSounds.insert(name);
        return 0;
    }
    const int id=++m_lastSoundId;
    m_soundIds[name]=id;m_sounds[id]=sound.release();
    return id;
}

void XAudio2Engine::stopMusic()
{
    m_music->stop();
    m_secondMusic->stop();
}

void Music::update()
{
    if(!m_playing || !m_voice)return;
    XAUDIO2_VOICE_STATE state;
    m_voice->GetState(&state);
    if(!m_endOfStream && state.BuffersQueued<BufferCount-1) {
        if(!nextBuffer() && !m_endOfStream) {stop();return;}
    }
    if(m_endOfStream && !state.BuffersQueued) {
        m_voice->GetState(&state);
        if(!state.BuffersQueued)stop();
    }
}

void XAudio2Engine::update()
{
    m_music->update();
    m_secondMusic->update();
    // A loop its owner stopped refreshing (menus, world change, a paused
    // update) fades with a 0.6 s time constant and then stops.
    const unsigned long now=GetTickCount();
    const unsigned long step=m_ambienceTick?now-m_ambienceTick:0;
    m_ambienceTick=now;
    for(size_t i=0;i<m_echoes.size();) { // patch 712: the echoes that have come due
        if(long(now-m_echoes[i].due)<0){++i;continue;}
        const Echo e=m_echoes[i];
        m_echoes.erase(m_echoes.begin()+i);
        startVoice(e.sound,e.volume,e.pan,e.ratio,e.lowPassHz);
    }
    for (auto &slot : m_ambience) {
        if (!slot.voice || now-slot.touched<500) continue;
        slot.volume*=std::exp(-float((std::min)(step,1000ul))/600.f);
        if (slot.volume<.0008f) stopAmbience(slot);
        else slot.voice->SetVolume(slot.volume);
    }
}

void XAudio2Engine::stopAmbience(Ambience &slot)
{
    if (slot.voice) {
        slot.voice->Stop(0);
        slot.voice->DestroyVoice();
    }
    slot.voice=nullptr;
    slot.sound=0;
    slot.volume=0.f;
}

int XAudio2Engine::pcmSound(const std::string &name, const short *samples, unsigned frames, unsigned rate)
{
    std::map<std::string, int>::iterator found = m_soundIds.find(name);
    if (found != m_soundIds.end() && found->second != 0)
        return found->second;
    if (!samples || !frames || frames>MaxSoundBytes/2 || !rate || rate>UINT32_MAX/2)
        return 0;
    Sound *sound = new Sound;
    memset(&sound->format, 0, sizeof(sound->format));
    WAVEFORMATEX &format = sound->format.Format;
    format.wFormatTag = WAVE_FORMAT_PCM;
    format.nChannels = 1;
    format.nSamplesPerSec = rate;
    format.wBitsPerSample = 16;
    format.nBlockAlign = 2;
    format.nAvgBytesPerSec = rate * 2;
    sound->samples.resize(size_t(frames)*2);
    memcpy(sound->samples.data(),samples,sound->samples.size());
    memset(&sound->buffer, 0, sizeof(sound->buffer));
    sound->buffer.AudioBytes = frames * 2;
    sound->buffer.pAudioData = sound->samples.data();
    sound->buffer.Flags = XAUDIO2_END_OF_STREAM;
    m_lastSoundId++;
    m_soundIds[name] = m_lastSoundId;
    m_sounds[m_lastSoundId] = sound;
    return m_lastSoundId;
}

void XAudio2Engine::positionedAmbience(int index,int sound,float volume,float pan)
{
    ambience(index,sound,volume);
    if(index<0 || index>=AmbienceSlots || !m_frontPair || m_outputChannels<2 || m_outputChannels>8)return;
    auto &slot=m_ambience[index];
    if(!slot.voice || std::abs(slot.pan-pan)<.01f)return;
    float levels[8];
    std::copy(slot.baseMix,slot.baseMix+8,levels);
    fieldsound::balance(levels,1,pan);
    slot.voice->SetOutputMatrix(m_masteringVoice,1,m_outputChannels,levels);
    slot.pan=pan;
}

void XAudio2Engine::ambience(int index, int sound, float volume)
{
    if (index < 0 || index >= AmbienceSlots || !m_xaudio2)
        return;
    Ambience &slot = m_ambience[index];
    const unsigned long now = GetTickCount();
    const unsigned long since = slot.voice ? (std::min)(now - slot.touched, 1000ul) : 0ul;
    slot.touched = now;
    if (volume <= .0005f || !sound) {
        stopAmbience(slot);
        return;
    }
    if (slot.voice && slot.sound != sound)
        stopAmbience(slot);
    if (!slot.voice) {
        std::map<int, Sound *>::iterator found = m_sounds.find(sound);
        if (found == m_sounds.end() || !found->second)
            return;
        Sound *cached = found->second;
        IXAudio2SourceVoice *voice = 0;
        if (FAILED(m_xaudio2->CreateSourceVoice(&voice, cached->voiceFormat(), XAUDIO2_VOICE_USEFILTER)) || !voice)
            return;
        if (g_muffle > .001f) applyMuffle(voice, cached->format.Format.nSamplesPerSec); // 2.2.39
        XAUDIO2_BUFFER loop = cached->buffer;
        loop.LoopBegin = 0;
        loop.LoopLength = 0; // the whole buffer
        loop.LoopCount = XAUDIO2_LOOP_INFINITE;
        // A fresh loop always enters from silence; the owner's fade lifts it.
        volume = (std::min)(volume, .002f);
        voice->SetVolume(volume);
        if (FAILED(voice->SubmitSourceBuffer(&loop)) || FAILED(voice->Start(0))) {
            voice->DestroyVoice();
            return;
        }
        slot.pan = 0.f;
        if(m_frontPair && m_outputChannels>=2 && m_outputChannels<=8 && cached->format.Format.nChannels==1)
            voice->GetOutputMatrix(m_masteringVoice,1,m_outputChannels,slot.baseMix);
        slot.voice = voice;
        slot.sound = sound;
        slot.volume = volume;
        if(sound_trace::on()) {   // patch 713
            std::string name="#"+std::to_string(sound);
            for(const auto &entry:m_soundIds)if(entry.second==sound){name=entry.first;break;}
            sound_trace::line(now,"bed-start",name,volume,float(index));
        }
        return;
    }
    // Rises are held to 0.35 full scale per second so no caller can jump a
    // loop in (a voice the stale fade stopped comes back the same way).
    volume = (std::min)(volume, slot.volume + .00035f * float(since));
    if(sound_trace::on() && (volume>slot.volume*1.5f+.01f || volume<slot.volume*.6f-.01f || now/4000!=(now-since)/4000)) {   // patch 713
        std::string name="#"+std::to_string(sound);
        for(const auto &entry:m_soundIds)if(entry.second==sound){name=entry.first;break;}
        sound_trace::line(now,"bed",name,volume,float(index));
    }
    if (std::abs(volume - slot.volume) > .0003f) {
        slot.volume = volume;
        slot.voice->SetVolume(volume);
    }
}

// 2.2.39: the low-life muffle (NovaUiFeel.h). Changes under 2% are let go, so a steady muffle sets
// the filters once; a new value reaches the playing effects and the ambience loops at once.
void XAudio2Engine::muffle(float amount)
{
    amount = (std::max)(0.f, (std::min)(1.f, amount));
    if (std::abs(amount - g_muffle) < .02f && !(amount == 0.f && g_muffle != 0.f))
        return;
    g_muffle = amount < .005f ? 0.f : amount;
    for (IXAudio2SourceVoice *voice : m_voices)
        applyMuffle(voice, voiceRate(voice));
    for (Ambience &slot : m_ambience)
        if (slot.voice) applyMuffle(slot.voice, voiceRate(slot.voice));
}

}
