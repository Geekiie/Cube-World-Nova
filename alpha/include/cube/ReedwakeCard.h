#pragma once
#include "cube/WollayLocal.h"
#include "cube/ServerUpdates.h"

namespace cube {class GameController;namespace reedwake {
constexpr int Read=0x52445710,Confirm=0x52445720,Page=0x52445750;
enum Action { Recipe=1,Meal,Story,Listen,Fair,Weave,Simmer,Bathe,Play };
constexpr int Speaker=10;
struct Scene {bool holiday=false,singing=false,under=false,food=false,fiber=false,pool=false,wolf=false,busy=false;};
inline unsigned options(int role,const local::Memory &m,const Scene &s) {
    auto bit=[](int action){return 1u<<action;};
    switch(role) {
    case Speaker+local::Cook:return bit(Recipe)|(s.holiday?bit(Meal):0)|
        ((m.bits&local::Title)?bit(Story):0);
    case Speaker+local::Minstrel:return (s.holiday || s.singing)?bit(Listen):0;
    case Speaker+local::WeaverGuest:return bit(Fair)|(s.holiday && s.under && s.fiber?bit(Weave):0);
    case local::Pot:return s.food && (m.bits&local::Recipe)?bit(Simmer):0;
    case local::Bath:return s.pool?bit(Bathe):0;
    case local::ReedPipe:return !s.busy && (m.bits&local::Song)?bit(Play):0;
    case local::Weaver:return s.holiday && !s.under && s.fiber?bit(Weave):0;
    default:return 0;
    }
}
inline local::Reply decide(int role,int action,const Scene &s,int day,local::Memory &m) {
    if(action<Recipe || action>Play || !(options(role,m,s)&(1u<<action)))return local::Quiet;
    if(s.holiday)m.bits|=local::Festival;
    switch(action) {
    case Recipe:m.bits|=local::Recipe;return local::Taught;
    case Meal:if(m.lastFeast==day)return local::AlreadyServed;m.lastFeast=day;m.bits|=local::AteAtFeast;return local::FullBowl;
    case Story:m.bits|=local::Story;return local::OldStory;
    case Listen:m.bits|=local::Song;return local::Learned;
    case Fair:return s.holiday?local::Invitation:local::OutOfSeason;
    case Weave:return local::service(m,local::Weaver,s.holiday,false,s.fiber,false);
    case Simmer:return local::service(m,local::Pot,s.holiday,s.food,false,false);
    case Bathe:return local::service(m,local::Bath,s.holiday,false,false,false);
    case Play:return local::service(m,local::ReedPipe,s.holiday,false,false,s.wolf);
    default:return local::Quiet;
    }
}
#ifndef CUBE_SERVER
bool isOpen();
void close();
void person(GameController &,Creature &);
void object(GameController &,const plasma::Vector<3,int> &,const Zone::Object &);
void reply(GameController &,const ServerUpdates::ScarPassage &);
bool key(GameController &,unsigned char);
void click(GameController &);
void draw(GameController &);
#endif
} }
