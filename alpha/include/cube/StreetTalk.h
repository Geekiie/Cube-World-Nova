#pragma once
// Playback of a host-paired conversation. The host reserves both residents and sends
// the same exchange, bearing and verified site to each traveler within earshot.
#include "cube/GameController.h"
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/Speech.h"
#include "cube/SpeechBubbleFrame.h"
#include "cube/World.h"
#include "cube/TownRumors.h"
#include "cube/StreetExchanges.h"
#include "cube/DeepwayVoices.h"
#include "cube/widgets/SpeechWidget.h"
#include "plasma/Engine.h"
#include "plasma/Node.h"
#include "plasma/Transformation.h"
#include <algorithm>
#include <cmath>
#include <cwchar>
#include <string>
#include <vector>

namespace cube { namespace street_talk {

constexpr int Bubbles=2, MaxTalks=2, MaxPeople=2;
// 2.2.224 (the player: the box disappears as soon as one stops to listen): shown out to 36 blocks, kept to 44.
constexpr float ShowReach=36.f, KeepReach=44.f;

struct Line { int who=0; std::wstring text; int point=-1; };
struct Talk {
    bool on=false;
    long long ids[MaxPeople]={0,0};
    int count=0;
    std::vector<Line> lines;
    int elapsed=0;
    int at=-1;          // the line showing (-1: before the first)
    float yaw[MaxPeople]={0,0};
    bool turned[MaxPeople]={false,false};
    int bubble=-1;
};
struct Release { long long id=0; float yaw=0.f; int ms=0; };
struct State {
    std::vector<plasma::Node *> nodes;
    std::vector<SpeechWidget *> widgets;
    Talk talks[MaxTalks];
    std::vector<Release> releases;
};
inline State &state() { static State s; return s; }

// ---- the bubbles ------------------------------------------------------------------------------------
// Additional instances of Alpha's "speech" node, beside GameController's five (whose last slot is the
// proximity voice), so a conversation never takes a bubble the traveler's own talk needs.
inline void makeBubbles(GameController &g, plasma::Node *speech) {
    auto &s=state();
    if(!speech || !s.nodes.empty()) return;
    for(int i=0;i<Bubbles;++i) {
        plasma::Node *node=speech->instance(g.m_gameScreen);
        node->setDisplay(node->display()->clone());
        node->setTransformation(node->transformation()->clone());
        auto *voice=new SpeechWidget(g.m_engine,node,&g);
        voice->m_voiceVolume=.3f;   // overheard: quieter than someone talking to the traveler
        node->setVisible(false);
        s.nodes.push_back(node);
        s.widgets.push_back(voice);
    }
}

// ---- who talks ---------------------------------------------------------------------------------------
inline float flatSpeed(const Creature &c) {
    const auto &v=c.m_entityData.velocity;
    return float(v[0]*v[0]+v[1]*v[1]);
}
// The traveler is dealing with this person (talking, trading, the topics card): not theirs to borrow.
inline bool withTraveler(GameController &g, const Creature &c) {
    if(c.m_id==g.m_boundMerchantId || c.m_id==g.m_livingSpeaker) return true;
    if(c.m_id==g.m_interactionCreatureId && g.m_tradePanel && g.m_tradePanel->isVisible()) return true;
    if(rumors::talkOpen() && rumors::talkSpeaker()==c.m_id) return true;
    for(SpeechWidget *voice:g.m_speechWidgets) if(voice && voice->m_creature==&c) return true;
    if(g.m_dialogWidget && g.m_dialogWidget->m_creature==&c) return true;
    return false;
}
inline bool inTalk(long long id) {
    for(const auto &t:state().talks) if(t.on) for(int i=0;i<t.count;++i) if(t.ids[i]==id) return true;
    return false;
}

// ---- running a conversation --------------------------------------------------------------------------
inline Creature *member(GameController &g, const Talk &t, int i) {
    return i>=0 && i<t.count ? g.m_world.creatureByID(t.ids[i]) : nullptr;
}
inline void endTalk(GameController &g, Talk &t) {
    auto &s=state();
    for(int i=0;i<t.count;++i) {
        if(Creature *c=member(g,t,i)) {
            c->m_streetTalk=0;
            // Turn back to the way the world has them facing over a moment instead of snapping.
            if(t.turned[i] && s.releases.size()<16) s.releases.push_back({t.ids[i],t.yaw[i],600});
        }
    }
    if(t.bubble>=0 && t.bubble<int(s.widgets.size())) {
        s.widgets[size_t(t.bubble)]->m_creature=nullptr;
        s.widgets[size_t(t.bubble)]->m_dialogs.clear();
        s.nodes[size_t(t.bubble)]->setVisible(false);
    }
    t=Talk{};
}
// Drops any conversation with this creature (the traveler spoke to them, for one).
inline void end(GameController &g, long long id) {
    for(auto &t:state().talks) if(t.on) for(int i=0;i<t.count;++i) if(t.ids[i]==id) { endTalk(g,t); break; }
}
inline bool speaking(const Creature *c) {
    const auto &s=state();
    for(const auto &t:s.talks) {
        if(!t.on || t.at<0 || t.at>=int(t.lines.size()) || t.bubble<0) continue;
        if(t.ids[t.lines[size_t(t.at)].who]==(c?c->m_id:0) && s.nodes[size_t(t.bubble)]->isVisible()) return true;
    }
    return false;
}

inline float yawTo(const Creature &from, const plasma::Vector<3,Fixed> &to) {
    const plasma::Vector<3,float> gap(to-from.m_entityData.position);
    return std::atan2(-gap[0],gap[1])*57.29578f;
}
inline float easeYaw(float yaw, float target, int ms) {
    float gap=std::fmod(target-yaw,360.f);
    if(gap>180.f) gap-=360.f;
    if(gap<-180.f) gap+=360.f;
    float step=gap*(std::min)(1.f,float(ms)*.008f);
    const float cap=.3f*float(ms);
    step=std::clamp(step,-cap,cap);
    return std::fmod(yaw+step+540.f,360.f)-180.f;
}

inline void startLine(GameController &g, Talk &t) {
    auto &s=state();
    const Line &line=t.lines[size_t(t.at)];
    SpeechWidget *voice=s.widgets[size_t(t.bubble)];
    Creature *speaker=member(g,t,line.who);
    voice->m_creature=speaker;
    voice->m_dialogs.clear();
    voice->m_dialogs.emplace_back();
    voice->m_dialogs.back().write(line.text,{1.f,1.f,1.f,1.f});
    voice->m_readTime=voice->m_textUncovered=voice->m_dialogIndex=0;
    voice->m_choices.clear();
    voice->m_hoveredChoice=0;
    if(speaker) voice->m_anchorPosition=speaker->m_drawnPosition;
    if(speaker && line.point>=0 && speaker->m_entityData.currentAbility==AbilityNone) {
        // Along the compass way the line names (0 north, clockwise; north is -y).
        const float a=float(line.point)*.7853982f;
        speaker->m_pointMs=1;
        speaker->m_pointYaw=std::atan2(-std::sin(a),-std::cos(a))*57.29578f;
    }
}

inline void place(GameController &g, Talk &t, plasma::Node *node, SpeechWidget *voice) {
    Creature *speaker=voice->m_creature;
    if(!speaker) { node->setVisible(false); return; }
    const auto foot=speaker->m_drawnPosition-plasma::Vector<3,Fixed>(0,0,Fixed(speaker->m_stepOffset));
    voice->m_anchorPosition=foot;
    const float rise=speaker->m_entityData.appearance.size[2]*.5f+1.f;
    plasma::Vector<3,float> view=g.m_viewMatrix*plasma::Vector<3,float>(
        voice->m_anchorPosition+plasma::Vector<3,Fixed>(g.m_drawOriginX,g.m_drawOriginY,Fixed(rise)));
    if(view[2]<=0.f) { node->setVisible(false); return; }
    node->setVisible(true);
    g.m_projectionMatrix.transform(view);
    const float width=float(g.m_engine->viewportWidth()), height=float(g.m_engine->viewportHeight());
    view*=.5f*plasma::Vector<3,float>(width,-height,1.f);
    view+=.5f*plasma::Vector<3,float>(width,height,0.f);
    const plasma::Vector<2,float> origin(view[0]-speech_frame::tipX,view[1]-speech_frame::tipY);
    auto *transform=node->transformation();
    transform->m_translation=origin-transform->m_pivot.value();
    transform->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
    (void)t;
}

// The traveler is busy with someone (a conversation, a trade, a menu): no new street talk starts.
inline bool travelerBusy(GameController &g) {
    return !g.m_player || g.m_player->m_entityData.hp<=0 || g.m_mapOpen || !g.m_gameScreen->isVisible() ||
           g.isCursorVisible() || rumors::talkOpen() || g.m_conversationWidget ||
           (g.m_livingDeliberate && g.m_livingSpeaker) || (g.m_tradePanel && g.m_tradePanel->isVisible());
}

inline bool receive(GameController &g,const ServerUpdates::ScarPassage &cue) {
    if(cue.reply==street_exchange::End) { end(g,cue.deepest); return true; }
    if(cue.reply!=street_exchange::Begin) return false;
    if(travelerBusy(g) || cue.move<0 || cue.move>=street_exchange::Count+deepway_voices::Count) return true;
    auto &s=state();
    int slot=0;
    while(slot<MaxTalks && s.talks[slot].on) ++slot;
    if(slot==MaxTalks || slot>=int(s.widgets.size())) return true;
    const long long ids[]={cue.deepest,cue.anchor};
    for(long long id:ids) {
        const auto *c=g.m_world.creatureByID(id);
        if(!c || withTraveler(g,*c) || inTalk(id)) return true;
    }
    Talk &t=s.talks[slot];
    t=Talk{};
    t.on=true; t.count=2; t.bubble=slot;
    t.ids[0]=ids[0]; t.ids[1]=ids[1];
    if(cue.move>=street_exchange::Count) {
        const auto &scene=deepway_voices::scenes[cue.move-street_exchange::Count];
        for(int turn=0;turn<street_exchange::Turns;++turn) t.lines.push_back({turn%2,scene.say[turn],-1});
        return true;
    }
    const auto &exchange=street_exchange::stories[cue.move];
    const int sector=int(cue.discoveries&7);
    static constexpr const wchar_t *way[]={L"south",L"southeast",L"east",L"northeast",L"north",L"northwest",L"west",L"southwest"};
    std::wstring site;
    if(exchange.subject==street_exchange::Legend) {
        static constexpr const wchar_t *look[]={L"a whale swimming through the clouds",L"a turtle with towers on its back",
            L"a fox giving off light",L"a black dragon",L"a hill pick itself up",L"a serpent in the water"};
        if(cue.archiveDone>=0 && cue.archiveDone<6) site=look[cue.archiveDone];
    } else if(cue.layer>=0 && cue.layer<rumors::LeadKinds) {
        rumors::Lead checked; checked.kind=cue.layer; checked.detail=cue.archiveDone;
        site=rumors::overheardPlace(checked);
    }
    for(int turn=0;turn<street_exchange::Turns;++turn) {
        Line line; line.who=turn%2; line.text=exchange.line[turn];
        auto insert=[&](const wchar_t *key,const std::wstring &value) {
            const auto off=line.text.find(key);
            if(off!=std::wstring::npos) line.text.replace(off,std::wcslen(key),value);
        };
        if(line.text.find(L"{way}")!=std::wstring::npos) line.point=sector;
        insert(L"{way}",way[sector]); insert(L"{site}",site); insert(L"{steps}",std::to_wstring(cue.depth));
        t.lines.push_back(std::move(line));
    }
    return true;
}

// Each frame, after the world moved (GameController::update, beside updateNearbySpeech).
inline void update(GameController &g, int ms) {
    auto &s=state();
    if(s.widgets.empty() || !g.m_player) return;
    // Turning back after a conversation.
    for(size_t i=0;i<s.releases.size();) {
        auto &r=s.releases[i];
        Creature *c=g.m_world.creatureByID(r.id);
        r.ms-=ms;
        if(!c || r.ms<=0 || inTalk(r.id)) { s.releases.erase(s.releases.begin()+long(i)); continue; }
        r.yaw=easeYaw(r.yaw,c->m_entityData.rotation[2],ms);
        c->m_drawnRotation[2]=r.yaw;
        ++i;
    }
    // Hidden (not ended) while the map, a menu or the traveler's own talk card is up, as the nearby voice is.
    const bool hidden=g.m_mapOpen || !g.m_gameScreen->isVisible() || g.m_player->m_entityData.hp<=0 || g.isCursorVisible();
    const auto &me=g.m_player->m_entityData.position;
    for(auto &t:s.talks) {
        if(!t.on) continue;
        // Still together, idle, near enough and not wanted by the traveler?
        bool keep=true;
        plasma::Vector<3,Fixed> centre=me;
        for(int i=0;i<t.count && keep;++i) {
            Creature *c=member(g,t,i);
            if(!c || c->m_entityData.hp<=0 || c->m_opponentId || c->m_entityData.currentAbility==AbilitySleep ||
               flatSpeed(*c)>.7f || withTraveler(g,*c)) { keep=false; break; }
            const plasma::Vector<3,float> gap(c->m_entityData.position-me);
            if(gap[0]*gap[0]+gap[1]*gap[1]>KeepReach*KeepReach) keep=false;
            if(i==0) centre=c->m_entityData.position;
            else {
                const plasma::Vector<3,float> apart(c->m_entityData.position-centre);
                if(apart[0]*apart[0]+apart[1]*apart[1]>6.f*6.f) keep=false;
            }
        }
        if(!keep) { endTalk(g,t); continue; }
        t.elapsed+=ms;
        if(t.elapsed>=street_exchange::Duration) { endTalk(g,t); continue; }
        SpeechWidget *voice=s.widgets[size_t(t.bubble)];
        plasma::Node *node=s.nodes[size_t(t.bubble)];
        const int age=t.elapsed-street_exchange::LeadIn;
        const int span=street_exchange::LineMs+street_exchange::PauseMs;
        const int turn=age<0 ? -1 : age/span;
        if(turn!=t.at) { t.at=turn; startLine(g,t); }
        const int lineAge=age>=0 ? age%span : 0;
        if(lineAge>=street_exchange::LineMs) voice->m_creature=nullptr;
        voice->m_readTime=voice->m_creature ? lineAge : 0;
        // Who speaks, who listens; each standing one turns to the speaker (the speaker to the others).
        const int who=t.at>=0 && t.at<int(t.lines.size()) ? t.lines[size_t(t.at)].who : -1;
        Creature *speaker=member(g,t,who);
        for(int i=0;i<t.count;++i) {
            Creature *c=member(g,t,i);
            if(!c) continue;
            c->m_streetTalk=voice->m_creature && i==who ? 1 : 2;
            if(c->m_entityData.currentAbility==AbilitySit || flatSpeed(*c)>.1f) { t.turned[i]=false; t.yaw[i]=c->m_drawnRotation[2]; continue; }
            plasma::Vector<3,Fixed> look;
            if(speaker && c!=speaker) look=speaker->m_entityData.position;
            else {
                plasma::Vector<3,float> sum(0.f,0.f,0.f);int n=0;
                for(int k=0;k<t.count;++k) if(k!=i) if(Creature *o=member(g,t,k)) {
                    sum+=plasma::Vector<3,float>(o->m_entityData.position-c->m_entityData.position);++n;
                }
                if(!n) continue;
                look=c->m_entityData.position+plasma::Vector<3,Fixed>(sum*(1.f/float(n)));
            }
            if(!t.turned[i]) { t.turned[i]=true; t.yaw[i]=c->m_drawnRotation[2]; }
            t.yaw[i]=easeYaw(t.yaw[i],yawTo(*c,look),ms);
            c->m_drawnRotation[2]=t.yaw[i];
        }
        // The bubble shows above the speaker's head only near the traveler and while the view is clear.
        if(hidden || !voice->m_creature) { node->setVisible(false); continue; }
        const plasma::Vector<3,float> gap(voice->m_creature->m_entityData.position-me);
        if(gap.squaredLength()>ShowReach*ShowReach) { node->setVisible(false); continue; }
        place(g,t,node,voice);
    }
}

} }
