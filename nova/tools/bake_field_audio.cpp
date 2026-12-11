// Bake the original Nova effects offline. Compile with the composed native include directory.
#include "cube/RainSynth.h"
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
namespace fs=std::filesystem;
namespace {
struct Rng {
    unsigned s=0x9e3779b9u;
    unsigned next() { s^=s<<13; s^=s>>17; s^=s<<5; return s; }
    float unit() { return float(next()>>8)*(1.f/16777216.f); }
    float range(float a,float b) { return a+(b-a)*unit(); }
};
std::vector<short> crackle(unsigned seed)
{
    const unsigned rate=22050,frames=unsigned(rate*1.4f);
    std::vector<float> out(frames,0.f);
    Rng r; r.s=seed*2654435761u+12345u;
    float low=0.f;
    for(unsigned i=0;i<frames;++i) {
        const float t=float(i)/rate;
        low+=(r.range(-1.f,1.f)-low)*.06f;
        out[i]=low*.10f*(.75f+.25f*std::sin(t*7.3f+seed));
    }
    const int pops=7+int(r.next()%5);
    for(int p=0;p<pops;++p) {
        const unsigned at=unsigned(r.range(.03f,1.32f)*rate);
        const float amp=r.range(.22f,.70f),tau=r.range(.0005f,.0022f)*rate;
        const int repeats=r.unit()<.3f?2:1;
        for(int k=0;k<repeats;++k) {
            const unsigned start=at+unsigned(k*r.range(.004f,.012f)*rate);
            float hp=0.f,prev=0.f;
            for(unsigned j=0;j<unsigned(tau*8.f) && start+j<frames;++j) {
                const float n=r.range(-1.f,1.f);
                hp=n-prev; prev=n;   // a little brighter than plain noise
                out[start+j]+=hp*amp*std::exp(-float(j)/tau)*(k?.55f:1.f);
            }
        }
    }
    // Fine hiss crackles.
    for(int p=0;p<40;++p) {
        const unsigned at=unsigned(r.range(0.f,1.38f)*rate);
        for(unsigned j=0;j<40 && at+j<frames;++j) out[at+j]+=r.range(-1.f,1.f)*.06f*std::exp(-float(j)/8.f);
    }
    float peak=.001f;
    for(float v:out) peak=(std::max)(peak,std::fabs(v));
    std::vector<short> pcm(frames);
    const unsigned fade=unsigned(.03f*rate);
    for(unsigned i=0;i<frames;++i) {
        float v=out[i]/peak*.62f;
        if(i<fade) v*=float(i)/fade;
        if(i+fade>frames) v*=float(frames-i)/fade;
        pcm[i]=short(std::clamp(v,-1.f,1.f)*32767.f);
    }
    return pcm;
}
std::vector<short> heartbeat() {
    constexpr unsigned Rate = 22050;
    std::vector<short> pcm(Rate * 55 / 100);
    for (size_t i = 0; i < pcm.size(); ++i) {
        const float t = float(i) / Rate;
        float v = 0.f;
        const float beats[2][3] = {{0.f, 58.f, 1.f}, {.24f, 50.f, .72f}};
        for (const auto &b : beats) {
            const float s = t - b[0];
            if (s < 0.f) continue;
            const float env = (std::min)(1.f, s / .008f) * std::exp(-s / .075f) * b[2];
            const float ph = 6.2831853f * b[1] * s;
            v += env * (std::sin(ph) + .35f * std::sin(2.f * ph) + .12f * std::sin(3.f * ph));
        }
        pcm[i] = short((std::max)(-1.f, (std::min)(1.f, v * .42f)) * 32000.f);
    }
    return pcm;
}
void wave(const fs::path &path,const std::vector<short> &pcm) {
    std::ofstream out(path,std::ios::binary);out.exceptions(std::ios::failbit|std::ios::badbit);
    const auto u32=[&](unsigned v){for(unsigned i=0;i<4;++i)out.put(static_cast<char>(v>>(i*8)));};
    const auto u16=[&](unsigned v){out.put(static_cast<char>(v));out.put(static_cast<char>(v>>8));};
    const unsigned bytes=static_cast<unsigned>(pcm.size())*2;
    out.write("RIFF",4);u32(36+bytes);out.write("WAVEfmt ",8);u32(16);u16(1);u16(1);
    u32(22050);u32(44100);u16(2);u16(16);out.write("data",4);u32(bytes);
    for(short sample:pcm)u16(static_cast<std::uint16_t>(sample));
    out.close();
}
}
int main(int argc,char **argv) {
    if(argc!=2){std::cerr<<"Supply the output directory.\n";return 2;}
    try {
        const auto root=fs::u8path(argv[1]);fs::create_directories(root);
        const char *beds[]={"field-rain-open.wav","field-rain-eaves.wav","field-rain-heavy.wav","field-snow-hush.wav"};
        for(int i=0;i<cube::rainsynth::BedCount;++i)wave(root/beds[i],cube::rainsynth::render(cube::rainsynth::Bed(i)));
        for(int i=0;i<3;++i)wave(root/("field-hearth-"+std::to_string(i+1)+".wav"),crackle(i+1));
        wave(root/"field-heartbeat.wav",heartbeat());
    } catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
}
