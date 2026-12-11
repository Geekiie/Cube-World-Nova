#include "cube/WeatherBeds.h"
#include "cube/RainSynth.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <vector>
using namespace cube;
static void check(bool ok,const char *why){if(!ok){std::fprintf(stderr,"Failed: %s\n",why);std::exit(1);}}
struct SilentAudio:Audio {
    int loads=0;std::array<float,4> level{};
    void cleanUp() override {}
    bool playMusic(const std::string &,const std::string &,bool) override{return false;}
    void update() override {}
    void stopMusic() override {}
    bool isMusicPlaying() override{return false;}
    void setMusicVolume(float,float) override {}
    void play(int,float,float,float,bool) override{}
    int soundId(const std::string &) override{return ++loads;}
    int pcmSound(const std::string &,const short *,unsigned,unsigned) override{std::abort();}
    void ambience(int i,int,float volume) override{level[i]=volume;}
};
int main(int argc,char **argv) {
    check(argc==2,"sound directory");const std::filesystem::path dir=argv[1];
    for(int i=0;i<8;++i) {
        const auto name=i<4?std::string(weather_audio::names[i]):i==7?std::string("field-heartbeat.wav"):
            std::string("field-hearth-")+std::to_string(i-3)+".wav";
        std::ifstream f(dir/name,std::ios::binary);check(bool(f),name.c_str());
        std::vector<char>b((std::istreambuf_iterator<char>(f)),{});
        auto u32=[&](int n){unsigned v=0;for(int j=0;j<4;++j)v|=unsigned(static_cast<unsigned char>(b[n+j]))<<(8*j);return v;};
        check(b.size()>44 && std::string(b.data(),4)=="RIFF" && std::string(b.data()+8,8)=="WAVEfmt " &&
              std::string(b.data()+36,4)=="data" && u32(24)==22050 && u32(40)==b.size()-44,"PCM wave header");
        const unsigned samples=(unsigned(b.size())-44)/2;
        check(samples==(i<4?22050u*8:i==7?22050u*55/100:unsigned(22050*1.4f)),"original duration");
        if(i<4) {
            const auto old=rainsynth::render(rainsynth::Bed(i));
            const auto word=[&](unsigned n){const auto a=44+2*n;
                return static_cast<short>(static_cast<unsigned char>(b[a])|(unsigned(static_cast<unsigned char>(b[a+1]))<<8));};
            int maxError=0;for(unsigned j=0;j<samples;++j)maxError=(std::max)(maxError,std::abs(int(old[j])-word(j)));
            check(maxError<=1,"canonical weather samples at release optimization");
        }
    }
    SilentAudio sound,next;weather_audio::Mix mix;check(!mix.start(nullptr,0),"absent device");
    check(mix.start(&sound,15),"active sound");for(int i=0;i<10;++i)mix.prepare();check(sound.loads==4,"each bed loaded once");
    auto steps=[&](int count){for(int i=0;i<count;++i)mix.step(50,1.f);};
    mix.weather(1.f,0.f,false,200);steps(100);
    check(sound.level[0]>.32f && sound.level[1]==0 && sound.level[2]>.25f,"open country downpour");
    mix.weather(1.f,0.f,true,200);mix.weather(1.f,0.f,true,200);steps(8);check(!mix.wantsCover,"brief eave");
    mix.weather(1.f,0.f,true,200);steps(200);check(sound.level[1]>.29f && sound.level[0]<.002f,"sheltered mix");
    mix.weather(1.f,1.f,true,200);steps(100);check(sound.level[3]>.09f && sound.level[2]<.002f,"snow replaces rain");
    mix.step(16,0);check(std::all_of(sound.level.begin(),sound.level.end(),[](float v){return v==0.f;}),"immediate mute");
    mix.start(&sound,16);check(mix.first && mix.cover==0.f,"another world starts fresh");
    mix.start(&next,16);mix.prepare();check(next.loads==1,"device owns its sound identifiers");
    mix.weather(0.f,0.f,true,200);steps(3);check(next.level[0]==0.f && mix.cover==1.f,"submerged silence and sheltered arrival");
    mix.stop(&next);check(!mix.active && !mix.device,"closed session");
    std::puts("PASS: eight original PCM effects, rain waveform parity, open country, eaves, winter, mute, dry arrival, world and device changes; no audio device opened.");
}
