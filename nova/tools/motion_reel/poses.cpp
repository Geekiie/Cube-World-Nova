// Standalone offline exporter. No game library, renderer, assets, network or world.
#include "cube/AttackPose.h"
#include "cube/Animation.h"
#include "cube/CombatCombos.h"
#include "cube/DualBladePose.h"
#include <cstdio>
#include <cmath>
using namespace cube;
using namespace cube::attack_motion;
// Only equipment, flags, class and currentAbility are read by ComboPoses.inl.
cube::Creature::EntityData::EntityData() {}
struct Preview {
    Creature::EntityData m_entityData;
    Creature::AnimationState::NovaSwing m_novaSwing;
    V m_rightHandRotation{0,0,0}, m_leftHandRotation{0,0,0};
    const combo::Move *move=nullptr;
    int anticipationTime() const { return move->a; }
    int strikeTime() const { return move->s; }
    int attackDuration() const { return move->a+move->s+move->h; }
    Preview(){
        m_entityData.equipment.weaponRight=starter::piece(starter::RibGreatblade);
        m_entityData.classType=ClassWarrior;
        m_entityData.flags=1<<CreatureFlagOnGround;
    }
    Pose great(int id,int m_animationTime,int milliseconds,V &shift){
        move=combo::find(id);
        m_entityData.currentAbility=(unsigned char)id;
        auto *m_creature=this;
        int m_animation=AnimationNovaCombo;
        V leftHandOffset{},rightHandOffset{},leftHandPosition{-5,3,-3},rightHandPosition{5,3,-3};
        V leftHandRotation{},rightHandRotation{},leftFootPosition{},rightFootPosition{},bodyRotation{},creatureRotation{};
        V leftShoulderPosition{},bodyOffset{},creatureOffset{},headRotation{};
        for(auto *v : {&leftFootPosition,&rightFootPosition,&bodyRotation,&creatureRotation,&bodyOffset,&creatureOffset,&headRotation,&leftShoulderPosition})*v=V(0,0,0);
        bool pairedStrike=false;
        float blendRate=0,leftFootSwing=0,rightFootSwing=0,leftFootLift=0,rightFootLift=0;
        do {
#include "ComboPoses.inl"
        } while(false);
        Pose p;
        p.weight=1;
        p.right=rightHandOffset+rightHandPosition;p.left=leftHandOffset+leftHandPosition;
        p.wrist=rightHandRotation;p.off=leftHandRotation;
        p.twist=bodyRotation[2];p.turn=creatureRotation[2];p.bank=creatureRotation[1];
        p.lean=bodyRotation[0]+creatureRotation[0];p.dip=bodyOffset[2];p.stride=rightFootPosition[1]/2.6f;
        p.lift=rightFootLift;p.trail=m_animationTime>=move->a && m_animationTime<=move->a+move->s;
        p.grip=true;shift=creatureOffset;
        m_novaSwing.sinceMs+=milliseconds;
        return p;
    }
};
static void emit(FILE *f,Pose p,V shift,int beat){
    const float data[]={p.right[0],p.right[1],p.right[2],p.left[0],p.left[1],p.left[2],
        p.wrist[0],p.wrist[1],p.wrist[2],p.off[0],p.off[1],p.off[2],
        p.weight,p.twist,p.turn,p.lean,p.dip,p.stride,p.lift,p.bank,float(p.trail),float(p.arrow),float(p.grip),
        shift[0],shift[1],shift[2],float(beat)};
    fwrite(data,sizeof(data),1,f);
}
int main(){
    using namespace skill_tree;
    for(int key=0;key<5000;key++) {
        Profile m=profile(key);
        const bool great=key==1 || key==2;
        const int art=key>=4000?key-4000:0;
        int clock=0,prep=art>=journey::ConcordCircle?0:850;
        int duration=art==journey::HolyHammer?480:art==journey::CometShot?380:
            art==journey::GreatOrb || art==journey::AwakenedWave?520:art==journey::SpiritArt?620:420;
        if(art)m=journeyProfile(art,false,0,duration,clock);
        if(!m && !great)continue;
        Technique t;
        if(key>=TechniqueFirst && key<TechniqueFirst+TechniqueTotal)t=technique(key-TechniqueFirst);
        const int finish=great?combo::greatStep(combo::GreatReturn,key==2):0;
        const int moves[]={combo::GreatCross,combo::GreatReturn,finish};
        int length=art?duration+prep:m.length;
        if(great)for(int id:moves){auto a=combo::find(id);length+=a->a+a->s+(id==finish?a->h:0);}
        printf("%d %d %d %d %d %d %d %d %d %d %.3f %.3f %.3f %d %d %d %d %d %d %d\n",
            key,length,int(m.action),int(m.accent),art?prep+m.release-clock:m.release,m.period,m.beats,t.look,t.delayMs,t.pulses,
            t.r,t.g,t.b,t.pulseMs,t.then<0?0:tid(t.then),t.thenMs,t.shape,int(t.flags),int(t.leap),prep);
        for(int two=0;two<=(great?0:1);two++){
            char name[64];sprintf_s(name,"%d-%d.bin",key,two);
            FILE *f=nullptr;fopen_s(&f,name,"wb");if(!f)return 2;
            Preview preview;
            int prev=-8;
            for(int frame=0;frame*1000<length*120;frame++){
                const int ms=frame*1000/120;
                V shift(0,0,0);
                Pose p;
                int beat=0;
                if(great){
                    int local=ms;
                    for(int id:moves){
                        auto a=combo::find(id);
                        if(local<a->a+a->s || id==finish){p=preview.great(id,local,ms-prev,shift);break;}
                        local-=a->a+a->s;beat++;
                    }
                }else if(art){
                    int at=0;
                    auto cue=journeyProfile(art,ms<prep,ms<prep?ms:ms-prep,ms<prep?2000:duration,at);
                    p=sample(cue,at,two!=0,true,false);
                }else p=sample(m,ms,two!=0,true,false);
                emit(f,p,shift,beat);prev=ms;
            }
            fclose(f);
        }
    }
}
