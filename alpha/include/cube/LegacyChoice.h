#pragma once
#include "cube/LivingLegacy.h"
#include <array>
namespace cube { namespace legacy {
constexpr int ExplicitDecision=0x4c434831;
enum ServiceChoice { Shop=300,Bunk };
struct Option {int command=0;Occupation job=Mentor;const wchar_t *label=L"";};
struct Options {
    const wchar_t *title=L"";std::array<Option,5> rows{};int count=0;
    void add(int cmd,Occupation job,const wchar_t *label){if(count<int(rows.size()))rows[count++]={cmd,job,label};}
    bool has(const Option &o)const{
        for(int i=0;i<count;++i)if(rows[i].command==o.command && rows[i].job==o.job)return true;
        return false;
    }
};
inline bool permanent(int cmd){return cmd==Oath || cmd==Retire || cmd==Stand || cmd==Farewell || cmd==Yield;}
struct Selection {
    int row=0;bool review=false;
    void confirm(){review=true;row=0;} // The first button takes the traveler back.
    void move(int by,int count){if(count>0)row=(row+by+count)%count;}
};
Options choices(World &,Creature &player,Creature &target,bool token);
bool showToken(GameController &,Creature &);
bool decisionOpen();
void closeDecision();
bool decisionKey(GameController &,unsigned char);
void decisionClick(GameController &);
void drawDecision(GameController &);
}}
