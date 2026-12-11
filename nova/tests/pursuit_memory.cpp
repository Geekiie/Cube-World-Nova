#include "cube/CombatBehavior.h"
#include <cstdio>
#include <cstdlib>
using namespace cube;
static void check(bool rule,const char *reason){if(!rule){puts(reason);_Exit(1);}}
int main(){
 PlayerPursuit memory; const long long mage=501, rogue=502;
 check(memory.follow(mage,1000)&&memory.follow(rogue,4500),"first notice");
 memory.landed(rogue,17000);
 check(memory.follow(rogue,19000)&&!memory.follow(mage,19000),"separate last hits");
 check(!memory.follow(mage,27000),"changing focus cannot reopen chase");
 auto *lost=memory.find(mage);
 // Polish pass (the player: a lure angler with a red bar "didn't target me at all"): escaped means away (out of notice
 // range or out of sight); a traveler seen within notice range is met again, never left standing beside it.
 check(!PlayerPursuit::leftEncounter(*lost,8*8,30,false),"hidden nearby stays escaped");
 check(PlayerPursuit::leftEncounter(*lost,8*8,30,true),"seen standing nearby is met again");
 check(!PlayerPursuit::leftEncounter(*lost,33*33,30,true),"lingering at the edge");
 check(PlayerPursuit::leftEncounter(*lost,4*4,30,true),"intentional close return");
 check(PlayerPursuit::leftEncounter(*lost,37*37,30,false),"out of sight range");
 memory.provoked(mage,27500);check(memory.follow(mage,27501),"direct challenge");
 memory.provoked(mage,44000);check(!memory.follow(mage,46000),"distant attacks cannot maintain an unbroken chase");
 check(!memory.follow(rogue,35000),"escapes after 18 s");
 memory.landed(rogue,41000);check(memory.follow(rogue,58000),"landed blow renews");
 PlayerPursuit wrap;check(wrap.follow(mage,0xfffffff0u)&&wrap.follow(mage,10000u)&&!wrap.follow(mage,18100u),"wrapping clock");
 check(pursuitAcceleration(400.f,5.f)==80.f && pursuitAcceleration(25.f,5.f)==40.f,"far run, near approach");
 puts("PASS solo escape, multiplayer focus swaps and contacts, hostile response, seen travelers reacquired, far reset, close return, wraparound, pursuit speed");
}
