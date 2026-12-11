#pragma once
// 2.2.17 (the player: "NPCs standing ... They dont do anything"): a person waiting at one place (a
// stranded wagon's driver, a pilgrim at a ring, a ranger at a post) works about it instead of
// standing frozen: every few seconds they step to another spot a little way round their place,
// turn to it (the wagon, the stone, the view), and stand a moment. Host only; anchored on the
// creature's origin unless given an anchor.
#include "cube/Behavior.h"
#include "cube/Creature.h"
#include "cube/WalkPathBehavior.h"
#include "cube/World.h"
#include <cmath>

namespace cube {
class TendRound final : public Behavior {
public:
    explicit TendRound(float reach=1.4f,int beatMs=8000):reach(reach),beat(beatMs) {}
    Behavior *clone() override { return new TendRound(reach,beat); }
    bool Update(Creature *c,World *w,int ms,ServerUpdates *out) override {
        if(w->m_client || !c) return true;
        step(*c,*w,c->m_entityData.origin,ms,out);
        return true;
    }
    // One step of the round about anchor (also usable from another behaviour).
    void step(Creature &c,World &w,const plasma::Vector<3,Fixed> &anchor,int ms,ServerUpdates *out) const {
        auto &e=c.m_entityData;
        static const float round[][2]={{0.f,0.f},{1.f,.45f},{-.8f,.75f},{.35f,-.9f},{-.6f,-.55f}};
        // 2.2.21: each keeps a round of their own: a hashed phase and a beat 70-130% of the set one,
        // so people tending side by side never step off together.
        unsigned h=unsigned(c.m_id)^unsigned(c.m_id>>32)^0x74656e64u;
        h^=h>>16;h*=0x7feb352du;h^=h>>15;h*=0x846ca68bu;h^=h>>16;
        const unsigned own=unsigned(beat)*(70u+h%61u)/100u+1u;
        const unsigned turn=(unsigned(w.getClock())+(h>>8)%own)/own+(h>>20);
        const auto &o=round[turn%5u];
        plasma::Vector<3,Fixed> spot=anchor;
        spot[0]+=Fixed(o[0]*reach);spot[1]+=Fixed(o[1]*reach);
        const plasma::Vector<3,float> gap(spot-e.position);
        if(gap[0]*gap[0]+gap[1]*gap[1]>.55f*.55f && !WalkPathBehavior::blocked(&c,&w,spot)) {
            if(e.currentAbility==AbilitySit) e.currentAbility=AbilityNone;
            WalkPathBehavior walk(.5f);walk.m_timer=0;walk.m_path.push_back(spot);walk.Update(&c,&w,ms,out);
            return;
        }
        c.clearPath();
        e.acceleration=plasma::Vector<3,float>(0.f,0.f,0.f);
        const plasma::Vector<3,float> toward(anchor-e.position);
        if(toward[0]*toward[0]+toward[1]*toward[1]>.04f)
            e.rotation[2]=std::atan2(-toward[0],toward[1])*57.29578f;
        else e.rotation[2]=float(int(turn%8u)*45-180);
    }
private:
    float reach;
    int beat;
};
}
