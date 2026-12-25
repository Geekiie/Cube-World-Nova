// Included between native pose selection and the common matrix blend.
// The host owns all travel. Here a district and post select one local
// interpolation clock, including after-images and spectator cameras.
float vigilGait=1.f,vigilWing=0.f,vigilPhase=float(m_creature->m_entityData.interactionState);
if(vigilBody && vigil::foe(m_creature->m_entityData.questZone[2]) && m_creature->m_entityData.hp>0) {
    using V=plasma::Vector<3,float>;
    using P=vigil::Pose;
    using M=vigil::fight::Move;
    using F=vigil::atelier::Form;
    const auto &d=m_creature->m_entityData;
    const int tag=d.questZone[2],k=vigil::kind(tag),stage=int(d.speechExpression);
    const auto form=vigil::atelier::castList[k].form;
    const bool low=vigil::atelier::crawler(form),winged=bool(vigilBody->wings);
    const bool fore=vigil::atelier::hasHands(form),hind=vigil::atelier::hasLegs(form);
    const bool linked=(k==169 && stage>=2) || (k==170 && stage==1);
    const int source=linked?vigil::tag(vigil::area(tag),vigil::Boss):tag;
    const auto pose=static_cast<P>(d.buildingModel);
    const M move=unsigned(d.xp)<M::MoveCount?M(d.xp):M::Wait;
    const auto fallback=vigil::fight::duration(source,stage,move,1,true);
    const auto timing=d.hostilityType==HostilityEnemy && stage>0 && move!=M::Wait
        ? vigil::fight::readSpan(d.manaCubeCount,fallback):fallback;
    const auto beats=vigil::fight::repeats(vigil::kind(source),stage,move);
    static thread_local vigil::fight::MotionTrack tracks[vigil::Count][vigil::LastActorSlot+1]{};
    auto &clock=tracks[vigil::area(tag)][vigil::slot(tag)];
    const auto now=tell::tellNowMs();
    const bool continuous=clock.owner==m_creature && now>=clock.stamp && now-clock.stamp<=180;
    const bool changed=!continuous || clock.move!=move || clock.stage!=stage;
    vigilPhase=vigil::fight::frame(clock,m_creature,now,milliseconds,stage,move,d.interactionState,timing,beats);
    const float t=vigilPhase/255.f;
    const bool attack=pose>=P::Cut && pose<=P::Breath && d.stunTime<=0;
    const auto strike=attack?vigil::fight::strikePose(k,stage,move,vigilPhase,timing,beats):vigil::fight::Stroke{};
    auto ease=[](float n){n=std::clamp(n,0.f,1.f);return n*n*(3.f-2.f*n);};
    constexpr float pi=3.14159265f;
    const float arch=std::sin(pi*t);
    const float brace=ease(t/.16f)*(1.f-ease((t-.81f)/.19f));
    const float anchor=attack?strike.active:pose==P::Guard?brace:arch;
    const float quiet=1.f-anchor;
    const float offset=k*.76f+vigil::slot(tag)*.93f;
    const float breath=std::sin(float(now%2100)*(2.f*pi/2100.f)+offset);
    const float pulse=std::sin(float(now%940)*(2.f*pi/940.f)+offset);
    const bool flutter=form==F::Moth || form==F::Wasp || form==F::Fly || form==F::Butterfly || form==F::Bat;
    // Keep the normal gait until the foot plants. A sleeping creature
    // or a moving decoy must not inherit another actor's last contact.
    float inflation=.019f*breath*quiet;
    headOffset[2]+=(low?.19f:.27f)*breath*quiet;
    headRotation[0]+=2.f*breath*quiet;
    if(vigil::atelier::longTail(form))tailRotation[2]+=(9.f*breath-4.f*pulse)*quiet;
    jawGape=(3.8f+3.f*breath)*quiet;
    if(winged) {
        const float flap=flutter?std::sin(float(now%360)*(2.f*pi/360.f)+offset):breath;
        vigilWing=(flutter?-11.f+21.f*flap:7.f*flap)*quiet;
        if(flutter)bodyOffset[2]+=2.2f+.64f*pulse*quiet;
    }
    if(form==F::Orb)bodyOffset[2]+=3.6f+.81f*breath*quiet;
    if(form==F::Toad)inflation+=.044f*breath*quiet;
    if(form==F::Mantis) {
        rightHandOffset+=V(-.6f,1.f,2.f+.44f*pulse)*quiet;
        leftHandOffset+=V(.6f,1.f,2.f-.44f*pulse)*quiet;
    }
    // A rapid release tracks the actual hit. Entry into a new action
    // remains softer so a guard break or phase cut carries momentum.
    blendRate=.025f+.024f*anchor+.066f*strike.impact;
    if(changed && continuous && !strike.impact)blendRate=.022f;
    if(!continuous && attack && vigilPhase>12.f)blendRate=.18f;
    if(pose==P::Waken || pose==P::Transform) {
        const bool waking=pose==P::Waken;
        const float down=waking?1.f-ease(t*1.6f):arch*std::cos(t*4.f);
        const float lift=waking?arch:arch*1.24f;
        const float wave=std::sin(4.f*pi*t)*arch;
        const float shuffle=std::sin(5.f*pi*t)*arch;
        bodyRotation[0]+=11.f*lift-17.f*down;
        headRotation[0]+=14.f*lift-19.f*down;
        if(winged)vigilWing-=32.f*lift-9.f*wave;
        if(vigil::atelier::longTail(form))tailRotation[2]+=24.f*wave;
        jawGape+=24.f*lift;
        inflation+=.042f*lift;
        if(fore) {
            rightHandOffset+=V(1.4f,1.3f,1.6f)*lift;
            leftHandOffset+=V(-1.4f,1.3f,1.6f)*lift;
        }
        specialSquash=.12f*down;
        switch(k) {
        case 0:
            inflation+=.1f*lift;headOffset[1]+=1.3f*lift;
            jawGape+=13.f*lift;bodyOffset[2]-=1.34f*down;break;
        case 2:
            rightHandOffset+=V(.4f,3.7f*shuffle,2.6f*std::abs(shuffle));
            leftHandOffset+=V(-.4f,-3.7f*shuffle,2.6f*std::abs(shuffle));
            leftFootSwing+=31.f*shuffle;rightFootSwing-=31.f*shuffle;
            headOffset[1]+=2.1f*arch;bodyRotation[1]+=6.f*shuffle;
            bodyOffset[2]-=1.7f*arch;headRotation[0]-=14.f*arch;break;
        case 3:
            bodyRotation[2]+=27.f*lift;rightHandOffset+=V(4.f,2.f,6.f)*lift;
            leftHandOffset+=V(-4.f,3.f,5.f)*lift;bodyOffset[2]-=2.1f*down;break;
        case 4:case 160:case 161:case 162:
            bodyOffset[2]+=1.4f*lift;rightHandOffset[2]+=2.1f*lift;
            leftHandRotation[0]-=42.f*lift;headRotation[1]-=13.f*lift;break;
        case 5:case 163:case 164:case 165:
            inflation+=.124f*lift;jawGape+=13.f*wave;headRotation[0]+=11.f*wave;break;
        case 6:case 166:case 167:
            rightHandOffset+=V(1.f,1.f,2.f)*lift;
            leftHandOffset+=V(1.f,3.f,-1.f)*lift;bodyRotation[1]-=11.f*lift;break;
        case 7:
            bodyOffset[2]-=6.f*down;rightHandOffset+=V(1.f,5.f,3.f)*lift;
            leftHandOffset+=V(-1.f,7.f,4.f)*lift;headRotation[1]-=17.f*lift;break;
        case 8:inflation+=.137f*lift;bodyRotation[2]-=19.f*lift;bodyOffset[2]-=1.3f*down;break;
        case 9:case 168:bodyRotation[1]+=16.f*wave;vigilWing-=12.f*wave;break;
        case 10:headOffset[0]+=1.73f*wave;tailRotation[2]+=31.f*lift;headRotation[0]+=9.f*lift;break;
        case 12:headRotation[2]+=27.f*wave;bodyOffset[2]-=1.4f*down;bodyRotation[1]-=9.f*down;break;
        case 13:bodyRotation[1]+=17.f*down;leftHandOffset[2]+=3.f*lift;rightHandRotation[0]-=51.f*lift;break;
        case 14:case 190:bodyOffset[2]-=1.1f*down;headRotation[0]-=18.f*down;specialSquash+=.04f*down;break;
        case 15:case 169:headRotation[2]-=48.f*wave;vigilWing+=13.f*shuffle;break;
        case 16:bodyRotation[0]+=11.f*lift;headRotation[0]+=7.f*lift;jawGape+=10.f*lift;break;
        case 17:headRotation[0]-=19.f*down;rightFootSwing-=21.f*shuffle;break;
        case 18:case 170:headRotation[2]-=26.f*lift;headOffset[1]-=1.9f*lift;vigilWing+=17.f*wave;break;
        case 19:vigilWing-=9.f*lift;headRotation[2]-=29.f*wave;bodyRotation[2]+=25.f*lift;break;
        case 20:tailRotation[2]+=27.f*lift;headRotation[0]-=11.f*down;bodyOffset[2]-=1.3f*down;break;
        case 22:case 171:case 172:case 173:
            rightHandOffset[1]+=1.2f*shuffle;rightHandOffset[2]+=1.8f*lift;headRotation[0]+=15.f*lift;break;
        case 23:headOffset[2]+=1.81f*lift;bodyOffset[2]+=1.65f*lift;bodyRotation[2]+=(waking?16.f:-9.f)*lift;break;
        case 25:case 175:inflation+=.06f*lift;headRotation[0]+=13.f*lift;vigilWing-=14.f*shuffle;break;
        case 27:case 176:case 177:headRotation[2]-=17.f*lift;bodyRotation[1]+=19.f*wave;break;
        case 28:tailRotation[2]-=39.f*lift;headRotation[2]+=19.f*lift;vigilWing-=14.f*wave;headOffset[2]+=1.1f*lift;break;
        case 29:headRotation[0]-=14.f*down;bodyOffset[2]-=1.38f*down;bodyRotation[1]+=13.f*wave;break;
        case 43:bodyRotation[1]+=24.f*lift;headRotation[0]+=17.f*lift;break;
        case 48:jawGape+=23.f*lift;bodyRotation[0]+=18.f*lift;break;
        }
    } else if(pose==P::Guard) {
        // Brace the carapace or forepaws along the guard heading.
        bodyRotation[0]-=8.f*brace;headRotation[0]-=15.f*brace;
        headOffset[1]-=1.1f*brace;bodyOffset[2]-=.63f*brace;
        if(fore) {
            rightHandOffset+=V(-1.85f,2.6f,1.23f)*brace;
            leftHandOffset+=V(1.85f,2.6f,1.23f)*brace;
            leftHandRotation[1]-=32.f*brace;rightHandRotation[1]+=32.f*brace;
        }
        if(winged)vigilWing-=22.f*brace;
        specialSquash=.13f*brace;
    } else if(pose==P::Displace) {
        if(move==M::Blink) {
            const float fold=ease(t*2.1f)*(1.f-ease((t-.64f)/.36f));
            specialSquash=.26f*fold;bodyOffset[2]-=1.5f*fold;
            bodyRotation[2]+=54.f*fold;headRotation[0]-=17.f*fold;
        }
        if(winged)vigilWing-=33.f*arch;
        bodyRotation[1]+=16.f*arch;headRotation[2]-=11.f*arch;
    } else if(pose==P::Recoil) {
        const float rock=ease(t/.14f)*(1.f-ease((t-.17f)/.83f));
        const float returnStep=std::sin(pi*ease((t-.24f)/.76f));
        bodyRotation[0]+=21.f*rock-6.f*returnStep;headRotation[0]-=29.f*rock;
        bodyOffset[1]-=1.6f*rock;bodyRotation[1]-=11.f*rock;
        if(hind)rightFootLift+=1.27f*rock;
        if(winged)vigilWing-=16.f*rock;
        jawGape+=21.f*rock;
    } else if(attack) {
        // Use the exact joints inspected by the server motion survey.
        // Native running feet and paws fade as weight leaves the stride.
        // Alpha's trot adds opposite-leg pitch twice to each forepaw
        // and repeats hind-leg pitch about each foot. Release both extra
        // rotations as the authored strike takes over the planted gait.
        vigilGait=1.f-strike.active;
        const float gait=1.f-.88f*strike.active;
        pairedStrike=true;attackTrail=false;
        bodyOffset+=strike.root;bodyRotation+=strike.body;
        headOffset+=strike.neck;headRotation+=strike.head;
        tailRotation+=strike.tail;creatureRotation[2]+=strike.spin;
        if(fore) {
            rightHandOffset=rightHandOffset*gait+strike.right;
            leftHandOffset=leftHandOffset*gait+strike.left;
            rightHandRotation=rightHandRotation*gait+strike.turnR;
            leftHandRotation=leftHandRotation*gait+strike.turnL;
        }
        if(hind) {
            leftFootPosition+=strike.rearL;rightFootPosition+=strike.rearR;
            leftFootLift=leftFootLift*gait+strike.heelL;
            rightFootLift=rightFootLift*gait+strike.heelR;
            leftFootSwing=leftFootSwing*gait+strike.swingL;
            rightFootSwing=rightFootSwing*gait+strike.swingR;
        }
        jawGape+=strike.jaw;
        if(winged)vigilWing+=strike.wing;
        specialSquash+=strike.squash;inflation+=strike.inflate;
    }
    // The native blend covers offsets and rotations. The following
    // channels normally bypass it, including the independently drawn jaw.
    struct Limbs {
        float swingL=0,swingR=0,heelL=0,heelR=0,wing=0,jaw=0,squash=0,volume=0,gait=1;
        V handL{0.f,0.f,0.f},handR{0.f,0.f,0.f};
        V rearL{0.f,0.f,0.f},rearR{0.f,0.f,0.f};
    };
    static thread_local Limbs cache[vigil::Count][vigil::LastActorSlot+1]{};
    auto &prior=cache[vigil::area(tag)][vigil::slot(tag)];
    const float gain=continuous?1.f-std::exp(-float((std::max)(0,milliseconds))*blendRate):1.f;
    auto carry=[&](auto &current,auto &last) {
        current=last+(current-last)*gain;
        if(milliseconds>0)last=current;
    };
    carry(leftFootSwing,prior.swingL);carry(rightFootSwing,prior.swingR);
    carry(leftFootLift,prior.heelL);carry(rightFootLift,prior.heelR);
    carry(vigilGait,prior.gait);
    if(form==F::Toad) {
        carry(leftFootPosition,prior.rearL);carry(rightFootPosition,prior.rearR);
    }
    carry(vigilWing,prior.wing);carry(jawGape,prior.jaw);
    carry(specialSquash,prior.squash);carry(inflation,prior.volume);
    carry(leftHandPosition,prior.handL);carry(rightHandPosition,prior.handR);
    chestScale*=1.f+inflation;
}
// Story speakers use the same body blend. Their hands return to the
// native stride when moving. These occupations never trigger combat events.
if(vigilBody && vigil::marked(m_creature->m_entityData.questZone[2]) &&
   vigil::slot(m_creature->m_entityData.questZone[2])>=vigil::FirstNPC &&
   vigil::slot(m_creature->m_entityData.questZone[2])<=vigil::FirstNPC+6 &&
   m_creature->m_entityData.hp>0 && m_creature->m_entityData.currentAbility==AbilityNone) {
    using V=plasma::Vector<3,float>;
    using Visitor=vigil::art::Friend;
    const int tag=m_creature->m_entityData.questZone[2];
    const auto now=tell::tellNowMs()+unsigned(257*vigil::slot(tag)+91*vigil::area(tag));
    auto ease=[](float n){n=std::clamp(n,0.f,1.f);return n*n*(3.f-2.f*n);};
    auto loop=[&](int period){return float(now%period)/period;};
    const float quiet=1.f-ease(float(m_creature->m_walkAmplitude)*1.6f);
    const float air=std::sin(loop(2780)*6.2831853f);
    const float glance=std::sin(loop(7860)*6.2831853f);
    const float moment=loop(6470);
    const float offer=ease((moment-.35f)/.15f)*(1.f-ease((moment-.67f)/.21f));
    bodyOffset[2]+=.25f*air*quiet;
    headRotation[2]+=5.f*glance*quiet;
    blendRate=(std::max)(blendRate,.022f);
    switch(vigil::art::traveler(tag)) {
    case Visitor::Smith: {
        const float phase=loop(4170)*4170.f;
        float raised=0,hit=0,bounce=0;
        // Two close taps, a firmer third stroke, then inspect the work.
        for(float start:{0.f,920.f,1850.f}) {
            const float age=phase-start;
            const float down=ease((age-412.f)/162.f);
            raised+=ease(age/405.f)*(1.f-down)*(start>1800.f?1.f:.79f);
            hit+=down*(1.f-ease((age-640.f)/270.f));
            bounce+=ease((age-574.f)/74.f)*(1.f-ease((age-648.f)/174.f));
        }
        rightHandOffset+=V(-3.6f,6.6f+1.8f*hit,-1.6f+9.3f*raised+1.5f*bounce)*quiet;
        leftHandOffset+=V(3.3f,6.f,-3.4f+.25f*air)*quiet;
        rightHandRotation[0]+=(-51.f+94.f*raised-44.f*hit+18.f*bounce)*quiet;
        rightHandRotation[1]+=11.f*raised*quiet;
        bodyRotation[0]+=(-13.f+13.f*raised-7.f*hit)*quiet;
        bodyRotation[2]+=(8.f*hit-13.f*raised)*quiet;
        headRotation[0]+=(-16.f+5.f*raised-5.f*hit)*quiet;
        break;
    }
    case Visitor::Keeper:
        rightHandOffset+=V(-6.f,4.5f,1.5f+.4f*air+2.5f*offer)*quiet;
        leftHandOffset+=V(6.f,4.f,1.25f+.4f*air+2.5f*offer)*quiet;
        leftHandRotation[1]+=53.f*quiet;rightHandRotation[1]-=53.f*quiet;
        headRotation[0]-=(7.f+12.f*offer)*quiet;break;
    case Visitor::Painter: {
        const float turn=std::sin(loop(1340)*6.2831853f);
        const float arc=std::cos(loop(1340)*6.2831853f);
        rightHandOffset+=V(-3.f+turn*2.f*offer,2.f+6.f*offer,1.4f+offer*(4.f+1.4f*arc))*quiet;
        rightHandRotation+=V(-42.f-19.f*offer,13.f*turn*offer,-12.f*arc)*quiet;
        leftHandOffset+=V(3.5f,4.f,1.3f+.4f*air)*quiet;
        headRotation[1]+=(7.f+turn*offer*6.f)*quiet;break;
    }
    case Visitor::Knight:
        rightHandOffset+=V(-3.2f-3.f*offer,3.3f+1.9f*offer,2.f+5.7f*offer)*quiet;
        rightHandRotation[0]+=(-5.f+32.f*offer)*quiet;
        leftHandOffset+=V(2.f,3.f,1.f+.35f*air)*quiet;
        headRotation[0]+=(-4.f+19.f*offer)*quiet;break;
    case Visitor::Thief:
        bodyRotation[0]-=15.f*quiet;
        rightHandRotation+=V(-39.f,22.f*offer,31.f)*quiet;
        rightHandOffset+=V(-1.f,1.f,-.5f+.45f*air)*quiet;
        leftHandOffset+=V(2.9f,3.4f,1.7f+2.f*offer)*quiet;
        headRotation[2]+=11.f*glance*quiet;break;
    case Visitor::Elsa:
        rightHandOffset+=V(-5.3f,5.6f,1.8f+.34f*air)*quiet;
        leftHandOffset+=V(4.7f,5.4f,1.4f+.34f*air+1.3f*offer)*quiet;
        rightHandRotation[0]-=47.f*quiet;
        headRotation[0]-=(13.f-9.f*offer)*quiet;break;
    case Visitor::Orrin:
        bodyRotation[0]-=10.f*quiet;
        rightHandOffset+=V(-3.7f,5.4f,1.9f+2.2f*offer)*quiet;
        rightHandRotation[0]-=(51.f+14.f*offer)*quiet;
        leftHandOffset+=V(3.4f,3.f,1.f+.36f*air)*quiet;break;
    case Visitor::Pilgrim:case Visitor::Handmaid:
        bodyRotation[0]-=8.f*quiet;
        rightHandOffset+=V(-1.4f,4.5f,.74f+.28f*air)*quiet;
        rightHandRotation[1]+=9.f*quiet;
        leftHandOffset+=V(3.7f,2.2f+4.f*offer,1.7f+2.1f*offer)*quiet;
        leftHandRotation[0]-=41.f*offer*quiet;break;
    case Visitor::Skye:case Visitor::Nella:
        rightHandOffset+=V(-4.f,4.1f,3.5f+.32f*air)*quiet;
        bodyRotation[2]+=9.f*quiet;headRotation[0]-=7.f*offer*quiet;break;
    case Visitor::Wynn:case Visitor::Reeve:
        bodyRotation[1]+=3.f*glance*quiet;
        leftHandOffset+=V(2.f,4.f,2.5f+.4f*air)*quiet;
        rightHandOffset[1]+=2.f*quiet;break;
    case Visitor::Fenric:case Visitor::Jackdaw:case Visitor::Hag:
        bodyRotation[0]-=(17.f+2.8f*air)*quiet;
        leftHandOffset+=V(3.f,4.2f,1.f+.6f*air)*quiet;
        rightHandOffset+=V(-2.7f,2.5f+3.f*offer,.62f+3.f*offer)*quiet;
        headRotation[0]+=11.f*offer*quiet;break;
    case Visitor::Buckle:
        bodyRotation[2]+=15.f*quiet;headRotation[1]+=9.f*offer*quiet;
        leftHandOffset+=V(2.5f,2.f+5.f*offer,.3f+5.f*offer)*quiet;
        leftHandRotation[0]-=64.f*offer*quiet;break;
    }
}
