#pragma once
#include <algorithm>

namespace cube { namespace campmusic {
enum Weather { Quiet, Wind, Rain };
struct Note { int atMs; float pitch, gain; };
constexpr Note windNotes[] = {
    {0,1.f,.30f},{820,1.189207f,.22f},{1920,1.498307f,.23f},{3380,1.33484f,.17f}
};
constexpr Note rainNotes[] = {
    {0,1.f,.27f},{540,1.25992f,.18f},{1570,.890899f,.22f},{2780,1.122462f,.19f},{4020,.749154f,.16f}
};
struct Voice { Weather weather=Quiet; float pitch=1, gain=0; };
inline Weather weather(bool wet,float gust) { return wet?Rain:gust>=1.02f?Wind:Quiet; }
inline bool bedside(bool markedBed,bool markedFire,int bedRevision,int hearthRevision,bool self,bool nearBed,bool nearFire) {
    return markedBed && markedFire && bedRevision==hearthRevision && self && nearBed && nearFire;
}

struct Player {
    int rest=0,quiet=0,phase=0,next=0;
    Weather playing=Quiet;
    unsigned anchor=0;
    bool seated=false;
    Voice advance(int elapsed,bool atHearth,unsigned camp,Weather air) {
        Voice silent;
        const int ms=(std::max)(0,elapsed);
        quiet=(std::max)(0,quiet-ms);
        if(!atHearth || (seated && anchor!=camp)) {
            playing=Quiet; rest=0; phase=0; next=0; seated=false;
            return silent;
        }
        seated=true; anchor=camp;
        if(ms>1200) { playing=Quiet; rest=0; return silent; }
        rest=(std::min)(12000,rest+ms);
        if(playing!=Quiet && ((playing==Rain)!=(air==Rain))) {
            playing=Quiet; next=0; return silent;
        }
        if(playing==Quiet) {
            if(quiet || rest<2800 || air==Quiet) return silent;
            playing=air; phase=0; next=0;
            quiet=95000+int(camp%36000u);
        } else phase+=ms;
        const auto *score=playing==Rain?rainNotes:windNotes;
        const int length=playing==Rain?5:4;
        if(phase<score[next].atMs) return silent;
        // Skip missed notes after a slow frame. Never emit a backlog together.
        while(next+1<length && phase>=score[next+1].atMs) ++next;
        Voice note{playing,score[next].pitch,score[next].gain};
        if(++next==length) playing=Quiet;
        return note;
    }
};
} }

