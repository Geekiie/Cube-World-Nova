// Independent scurry and sniff. The rear feet drive the rump together,
// while the forepaws land a fraction apart. Spine and tail counter-rotate.
if(rodent && denActor.hp>0.f && denActor.stunTime<=0 && !denActor.rollTime) {
    const float phase=float(m_creature->m_walkPhase)*2.f;
    const float running=std::clamp(float(m_creature->m_walkAmplitude)*1.9f,0.f,1.f);
    const float clock=float(tell::tellNowMs()%10000)*.00062831853f;
    const float sniff=std::sin(clock*63.f)*(.5f+.5f*std::sin(clock*7.f));
    const float nose=std::sin(clock*13.f);
    const auto &a=denActor.appearance;
    armSwing=0.f;
    float gather=0.f,reach=0.f;
    if(ratBody) {
        // Native Claw telegraphs the spring, JawSnap travels with the bite.
        // Both are the ordinary replicated tell, including on a guest.
        const float age=float(tell::tellNowMs()-gesture.poseStart);
        const float t=age/float((std::max)(80,gesture.poseLead));
        if(t>=0.f && t<=1.f) {
            if(gesture.poseGesture==tell::Claw)gather=t*t*(3.f-2.f*t);
            if(gesture.poseGesture==tell::JawSnap)reach=std::sin(t*3.14159265f);
        }
        if(ability==AbilityBite) {
            const float portion=std::clamp(float(denActor.timeSinceAbility)/
                float((std::max)(1,int(m_creature->attackDuration()))),0.f,1.f);
            reach=(std::max)(reach,std::sin(portion*3.14159265f));
        }
        const float w=1.f-(std::max)(reach,gather);
        bodyOffset={0.f,-.72f*gather+1.18f*reach,-.62f*gather+.32f*reach};
        bodyRotation={-6.f*gather+8.f*reach,0.f,0.f};
        headRotation={-10.f*gather+12.f*reach,0.f,0.f};
        headOffset={0.f,-.45f*gather+1.07f*reach,.44f*reach};
        jawGape=5.f+15.f*gather+28.f*reach;
        specialSquash=.09f*gather;
        leftHandOffset=rightHandOffset={0.f,0.f,0.f};
        leftHandRotation=rightHandRotation={0.f,0.f,0.f};
        leftFootPosition={-a.feetPosition[0],a.feetPosition[1],a.feetPosition[2]};
        rightFootPosition=a.feetPosition;
        leftFootLift=rightFootLift=0.f;
        tailRotation={-11.f*reach,0.f,9.f*nose*w};
        vigilGait=w;
    }
    const float weight=running*vigilGait;
    const float stride=std::sin(phase)*weight;
    bodyOffset[2]+=.49f*std::abs(stride);
    bodyRotation[2]+=3.8f*stride;
    headOffset[1]+=.32f*sniff*vigilGait;
    headRotation[0]+=(3.1f*sniff+2.8f*nose)*vigilGait;
    tailRotation[2]+=18.f*std::sin(phase-.89f)*weight+6.f*nose*vigilGait;
    tailRotation[0]+=9.f*std::cos(phase)*weight;
    leftHandPosition={-a.handsPosition[0],a.handsPosition[1],a.handsPosition[2]};
    rightHandPosition=a.handsPosition;
    for(int side:{-1,1}) {
        auto &front=side<0?leftHandPosition:rightHandPosition;
        auto &rear=side<0?leftFootPosition:rightFootPosition;
        auto &lift=side<0?leftFootLift:rightFootLift;
        const float beat=phase+.42f*side;
        front[1]+=1.69f*std::sin(beat)*weight+1.25f*reach;
        front[2]+=1.24f*(std::max)(0.f,std::cos(beat))*weight+1.1f*reach+.51f*gather;
        rear[1]-=1.84f*std::sin(beat-.58f)*weight+1.18f*reach;
        if(!ratBody)lift*=1.f-vigilGait;
        lift+=1.18f*(std::max)(0.f,-std::cos(beat-.58f))*weight+.77f*reach;
    }
    // Fore and hind sockets above already encode the entire step.
    leftFootSwing=rightFootSwing=0.f;
    vigilGait=0.f;
}
