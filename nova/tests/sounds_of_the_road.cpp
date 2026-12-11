// Standalone fixture: creates no audio device, mastering voice or window.
#include "cube/XAudio2Engine.h"
#include "cube/BytesIO.h"
#include "cube/Database.h"
#include "cube/WaveFile.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
using namespace cube;
static void check(bool ok,const char *name) {
    if(!ok){std::fprintf(stderr,"Failed: %s\n",name);std::exit(1);}
}
class SilentAudio: public XAudio2Engine {
public:
    void useFiles(){delete m_database;m_database=nullptr;}
    const Sound *sound(int id)const {auto i=m_sounds.find(id);return i==m_sounds.end()?nullptr:i->second;}
};
static void u32(BytesIO &b,unsigned n){b.write(&n,4);}
static BytesIO clip() {
    BytesIO b;u32(b,wave_file::riff);u32(b,0);u32(b,wave_file::wave);
    b.write("JUNK",4);u32(b,3);b.write("abc",3);const char pad=0;b.write(&pad,1);
    b.write("fmt ",4);u32(b,16);const unsigned short mono=1,align=2,bits=16;
    b.write(&mono,2);b.write(&mono,2);u32(b,24000);u32(b,48000);b.write(&align,2);b.write(&bits,2);
    b.write("data",4);u32(b,4);b.write("abcd",4);
    const unsigned total=b.size()-8;std::memcpy(b.m_data.data()+4,&total,4);return b;
}
static void save(const char *name,const BytesIO &b) {
    std::ofstream f(name,std::ios::binary);f.write(b.m_data.data(),b.size());
}
int main() {
    SilentAudio stock;
    const int original=stock.soundId("fireball.wav");
    check(original>0 && stock.soundId("fireball.wav")==original && stock.sound(original)->buffer.AudioBytes>0,
          "original Alpha sound, canonical casing and lookup cache");
    auto good=clip();DWORD n=5,at=6;check(FindChunk(good,wave_file::data,n,at)==S_OK && n==4,"odd metadata chunk");
    char bytes[4]{};check(ReadChunkData(good,bytes,n,at)==S_OK && std::memcmp(bytes,"abcd",4)==0,"unaltered samples");
    auto clipped=good;clipped.m_data.resize(clipped.m_data.size()-1);
    check(FindChunk(clipped,wave_file::data,n,at)==S_FALSE && !n && !at,"interrupted RIFF");
    check(FindChunk(good,0x1234,n,at)==S_FALSE && !n && !at,"absent chunk");
    save("effect.wav",good);save("other.wav",clipped);
    SilentAudio disk;disk.useFiles();
    check(!disk.soundId("other.wav"),"incomplete effect silent");
    const auto id=disk.soundId("effect.wav");const auto *sound=disk.sound(id);
    check(sound && sound->voiceFormat()->nChannels==1 && sound->buffer.pAudioData==sound->samples.data() &&
          sound->buffer.AudioBytes==4 && !std::memcmp(sound->samples.data(),"abcd",4),"loose file loader and owned samples");
    short pcm[]={100,-150,17};auto sample=disk.pcmSound("road-tone",pcm,3,32000);pcm[0]=0;
    const auto *road=disk.sound(sample);
    check(road && road->samples.size()==6 && road->samples.front()==100 && road->voiceFormat()->nSamplesPerSec==32000,
          "synthesized cue owns a stable copy");
    save("other.wav",good);SilentAudio restored;restored.useFiles();
    check(restored.soundId("other.wav")>0,"restored cue discoverable by fresh engine");
    std::puts("PASS: original Alpha archive, loose file handles, metadata padding, missing chunks, sample ownership and restored cues.");
    return 0;
}
