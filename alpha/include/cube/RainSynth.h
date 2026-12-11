#pragma once
// Nova 2.2.6: the rain ambience is synthesised once in memory instead of
// chaining 3.85 s takes. Each bed is an 8 s seamless loop: circularly
// filtered noise (the filters run twice around the buffer, so the last sample
// leads into the first), a slow swell with whole cycles per loop, and soft
// drop ticks whose tails wrap around the end. Levels sit near -22 dBFS RMS
// with peaks held under -6 dBFS; the game mixes them far lower still.
#include <algorithm>
#include <cmath>
#include <vector>

namespace cube {
namespace rainsynth {

constexpr unsigned Rate=22050;
constexpr unsigned Frames=Rate*8;
enum Bed { Open, Sheltered, Heavy, Snow, BedCount };

struct Shape {
    float highPass, lowPass;   // Hz
    float dropsPerSecond;
    float dropLow, dropHigh;   // tick frequency range, Hz
    float decayLow, decayHigh; // tick decay, s
    float dropLevel, swell;
    unsigned seed;
};

inline Shape shape(Bed bed)
{
    switch (bed) {
    // Open country: a soft hiss rolled off above 2.6 kHz with light ticks on leaves.
    case Open: return {260.f,2600.f,34.f,1100.f,2900.f,.0018f,.0040f,.55f,.05f,0x5eed1u};
    // Under a roof, tent or canopy: muffled, with slow low taps on the cover.
    case Sheltered: return {110.f,1000.f,16.f,260.f,640.f,.006f,.012f,.75f,.04f,0x5eed2u};
    // A downpour's dark wash, layered under the others when rain is heavy.
    case Heavy: return {70.f,650.f,60.f,500.f,1400.f,.003f,.006f,.30f,.06f,0x5eed3u};
    // Snowfall: a low, slowly breathing hush of wind with no drops at all.
    default: return {90.f,420.f,0.f,0.f,0.f,.001f,.001f,0.f,.11f,0x5eed4u};
    }
}

inline std::vector<short> render(Bed bed)
{
    const Shape s=shape(bed);
    unsigned state=s.seed;
    auto uniform=[&state]() {
        state^=state<<13; state^=state>>17; state^=state<<5;
        return float(state)*(1.f/4294967296.f);
    };
    std::vector<float> noise(Frames),out(Frames);
    for (auto &v:noise) v=uniform()*2.f-1.f;
    const float pi2=6.2831853f;
    const float hp=1.f-std::exp(-pi2*s.highPass/float(Rate));
    const float lp=1.f-std::exp(-pi2*s.lowPass/float(Rate));
    float h=0.f,l1=0.f,l2=0.f;
    for (int pass=0;pass<2;++pass)
        for (unsigned n=0;n<Frames;++n) {
            const float x=noise[n];
            h+=hp*(x-h); const float y=x-h;
            l1+=lp*(y-l1); l2+=lp*(l1-l2);
            if (pass) out[n]=l2;
        }
    auto rms=[&out]() {
        double sum=0; for (float v:out) sum+=double(v)*v;
        return float(std::sqrt(sum/double(Frames)))+1e-9f;
    };
    float scale=1.f/rms();
    for (unsigned n=0;n<Frames;++n) {
        const float phase=pi2*float(n)/float(Frames);
        out[n]*=scale*(1.f+s.swell*std::sin(2.f*phase+1.3f)+s.swell*.7f*std::sin(5.f*phase+4.1f));
    }
    const unsigned drops=unsigned(s.dropsPerSecond*8.f);
    const int attack=(std::max)(1,int(.0006f*float(Rate)));
    for (unsigned i=0;i<drops;++i) {
        const unsigned at=unsigned(uniform()*float(Frames))%Frames;
        const float r=uniform();
        const float amplitude=s.dropLevel*(.2f+.8f*r*r)*3.f;
        const float frequency=s.dropLow+(s.dropHigh-s.dropLow)*uniform();
        const float decay=(s.decayLow+(s.decayHigh-s.decayLow)*uniform())*float(Rate);
        const float start=uniform()*pi2;
        const int length=int(decay*5.f);
        for (int k=0;k<length;++k) {
            const float envelope=(k<attack?float(k)/float(attack):1.f)*std::exp(-float(k)/decay);
            out[(at+unsigned(k))%Frames]+=amplitude*envelope*std::sin(start+pi2*frequency*float(k)/float(Rate));
        }
    }
    scale=.085f/rms();
    std::vector<short> pcm(Frames);
    for (unsigned n=0;n<Frames;++n) {
        const float v=.5f*std::tanh(out[n]*scale/.5f);
        pcm[n]=short(std::lround(v*32767.f));
    }
    return pcm;
}

inline const char *name(Bed bed)
{
    static const char *names[]={"nova:rain-open","nova:rain-sheltered","nova:rain-heavy","nova:snow-hush"};
    return names[bed];
}

}
}
