#pragma once
// Patch 713: a list of every sound the game plays, for the hidden test harness (no one can listen to a hidden
// test, and the player's "ambience sound effects that sound like things breaking" had to be found by name). With the
// environment variable NOVA_SOUND_TRACE set to a file path, the audio engine writes one line for each effect it
// starts and each ambience bed that starts, stops or changes level, and keeps its output silent, so a test can
// run with the sound option up. Without the variable nothing is written and nothing changes.
#include <cstdio>
#include <cstdlib>
#include <string>
namespace cube { namespace sound_trace {
inline std::FILE *file() {
    static std::FILE *f=[]{
        const char *path=std::getenv("NOVA_SOUND_TRACE");
        return path && *path?std::fopen(path,"w"):static_cast<std::FILE *>(nullptr);
    }();
    return f;
}
inline bool on() { return file()!=nullptr; }
inline void line(unsigned long tick,const char *kind,const std::string &name,float volume,float extra) {
    if(std::FILE *f=file()){std::fprintf(f,"%lu\t%s\t%s\t%.3f\t%.2f\n",tick,kind,name.c_str(),volume,extra);std::fflush(f);}
}
} }
