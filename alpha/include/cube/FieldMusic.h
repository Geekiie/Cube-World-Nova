#pragma once
#include <algorithm>

namespace cube::fieldmusic {
enum class Theme { None, Meadow, Hearth, Water, Hollow, Rain, Peril, Wonder };
inline const char *stem(Theme theme) {
    const char *names[]={"","meadow","hearth","water","hollow","rain","peril","wonder"};
    return names[int(theme)];
}
inline Theme choose(bool danger,bool rare,bool depth,bool wet,bool water,bool settlement) {
    if(danger)return Theme::Peril;
    if(rare)return Theme::Wonder;
    if(depth)return Theme::Hollow;
    if(wet)return Theme::Rain;
    if(water)return Theme::Water;
    return settlement?Theme::Hearth:Theme::Meadow;
}

struct Score {
    Theme last=Theme::None;
    int untilListen=1800,rest=0,phrase=0,elapsed=0,settledFor=0;
    Theme candidate=Theme::None;
    int seed=0;bool started=false;
    bool listen(int ms,int worldSeed) {
        if(!started || seed!=worldSeed) {
            last=candidate=Theme::None; started=true;seed=worldSeed;phrase=0;rest=0;elapsed=0;settledFor=0;untilListen=1800;
        }
        rest=(std::max)(0,rest-ms);
        settledFor=(std::min)(120000,settledFor+(std::min)(120000,ms));
        elapsed=(std::min)(60000,elapsed+(std::min)(60000,ms));
        untilListen-=ms;
        if(untilListen>0)return false;
        untilListen=1150;return true;
    }
    bool available(Theme theme) {
        if(candidate!=theme)settledFor=0;
        candidate=theme;
        if(theme==last)return rest==0;
        // Crossing a wet bank or a doorstep should not start a fresh phrase at every step.
        if(theme==Theme::Peril || theme==Theme::Wonder)return true;
        return rest==0 && settledFor>=24000;
    }
    void heard(Theme theme,unsigned landKey) {
        last=candidate=theme;elapsed=0;++phrase;
        const unsigned rhythm=(landKey+unsigned(phrase)*977u)%17000u;
        if(theme==Theme::Peril)rest=14500+int(rhythm/2);
        else if(theme==Theme::Wonder)rest=53000+int(rhythm);
        else rest=134000+3*int(rhythm);
    }
    void reset() {started=false;}
};
}
