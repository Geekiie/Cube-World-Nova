// Included after Nova's pose selection, before its interpolation. The host
// progresses the three wire bytes, so interruptions, late arrivals and spectators
// see the same point in a stroke. Movement across the floor stays in host physics.
float vigilWing=0.f,vigilPhase=float(m_creature->m_entityData.interactionState);
if(vigilBody && vigil::foe(m_creature->m_entityData.questZone[2]) && m_creature->m_entityData.hp>0) {
    using V=plasma::Vector<3,float>;
    using P=vigil::Pose;
    using R=vigil::Role;
    const auto &d=m_creature->m_entityData;
    const int k=vigil::kind(d.questZone[2]);
    const auto role=vigil::role(d.questZone[2]);
    using F=vigil::atelier::Form;
    using G=vigil::atelier::Grip;
    using M=vigil::fight::Move;
    const auto &a=vigil::atelier::castList[k];
    const auto shape=a.form;
    const bool beast=role==R::Beast && (k!=43 || d.speechExpression>1);
    const bool drake=shape==F::Wyvern || shape==F::Prince || shape==F::Briarback;
    const auto pose=static_cast<P>(d.buildingModel);
    const M move=unsigned(d.xp)<M::MoveCount?M(d.xp):M::Wait;
    const int tag=d.questZone[2],stage=int(d.speechExpression);
    const bool saddle=(k==169 && stage>=2) || (k==170 && stage==1);
    const int source=saddle?vigil::tag(vigil::area(tag),vigil::Boss):tag;
    // A second rush, a cold demon and a guard break can have very
    // different timings from the opening move. Respect the current host
    // interval even on the first frame for a late observer.
    const auto fallback=vigil::fight::duration(source,stage,move,1,true);
    const auto timing=d.hostilityType==HostilityEnemy && stage>0 && move!=M::Wait
        ? vigil::fight::readSpan(d.manaCubeCount,fallback):fallback;
    // One tiny interpolation record per stable post on the rendering
    // thread. No actor pointers are dereferenced from the record. The
    // combat byte stays intact for hit checks, late joins and spectators.
    static thread_local vigil::fight::MotionTrack tracks[vigil::Count][vigil::LastActorSlot+1]{};
    auto &clock=tracks[vigil::area(tag)][vigil::slot(tag)];
    const auto now=tell::tellNowMs();
    const bool continuous=clock.owner==m_creature && now>=clock.stamp && now-clock.stamp<=180;
    const float p=vigil::fight::frame(clock,m_creature,now,milliseconds,stage,move,d.interactionState,timing);
    vigilPhase=p;
    auto ease=[](float n) {n=std::clamp(n,0.f,1.f);return n*n*(3.f-2.f*n);};
    constexpr float pi=3.14159265f;
    const float t=p/255.f;
    const bool attack=pose>=P::Cut && pose<=P::Breath;
    const bool blow=attack && timing.rest>0;
    const bool club=pose==P::Slam || pose==P::Leap;
    const bool cut=pose==P::Cut || pose==P::Sweep || pose==P::Reverse;
    const bool drawBow=pose==P::Shoot && (a.right==G::Bow || a.right==G::Greatbow);
    const bool shooting=pose==P::Shoot;
    const bool channel=pose==P::Cast || pose==P::Breath;
    const auto beats=vigil::fight::repeats(vigil::kind(source),stage,move);
    // Release is measured in milliseconds, not a fixed proportion of a
    // boss's anticipation. Feet set before the shoulder begins to unwind.
    const float release=shooting?103.f:pose==P::Sweep?205.f:club?194.f:channel?188.f:
                        move==M::Kick || move==M::Bite?112.f:pose==P::Lunge?133.f:154.f;
    const float pre=timing.wind*(p/160.f-1.f);
    const float post=(std::max)(0.f,(p-160.f)*timing.rest/95.f);
    const float led=(std::min)(release,timing.wind*.47f);
    const float start=(std::max)(1.f,timing.wind-led);
    const float phase=blow?(p<160.f?pre:post):0.f;
    const float liftTime=timing.wind+pre;
    const float coil=blow?ease(liftTime/start):0.f;
    const float shift=blow?ease(1.f+pre/(std::max)(1.f,led)):0.f;
    const float cycle=beats.count?std::clamp(post/beats.spacing,0.f,float(beats.count)):0.f;
    const float beat=cycle-std::floor(cycle);
    const float last=float(beats.spacing*beats.count);
    const float releaseMs=(std::max)(64.f,timing.rest-last);
    const float settle=blow?ease((post-last)/releaseMs):0.f;
    const float weight=shift*(1.f-settle);
    const float swingBack=std::sin(pi*beat);
    const float repeated=swingBack*swingBack;
    const float rebound=weight*repeated;
    const float contactMs=phase<0.f?phase:post-beats.spacing*std::round(cycle);
    const float jolt=blow?ease(1.f-std::abs(contactMs)/(contactMs<0?54.f:128.f)):0.f;
    const float follow=blow?ease(post/98.f)*(1.f-ease((post-last)/releaseMs)):0.f;
    const float load=blow?coil*(1.f-shift)+rebound*(cut?.78f:shooting?.56f:.23f):
                     move==M::Hallow?ease(t*2.8f)*(1.f-ease((t-.76f)/.24f)):0.f;
    const float hit=blow?weight-rebound*(cut?.78f:shooting?.56f:.23f):
                    move==M::Hallow?ease((t-.63f)/.25f)*(1.f-ease((t-.89f)/.11f)):0.f;
    const float active=(std::min)(1.f,load+hit);
    const float arch=pose==P::Recoil?
        ease(t/.16f)*(1.f-ease((t-.24f)/.76f)):std::sin(pi*t);
    const float air=blow && vigil::fight::travel(move)?
        std::clamp(1.f+pre/vigil::fight::flightTime(move),0.f,1.f):0.f;
    const float flight=4.f*air*(1.f-air);
    // Exact periodic waves do not jump at a timer wrap. The slot offset
    // breaks up groups of the same model standing on adjacent posts.
    const float breath=std::sin(float(now%2100)*(2.f*pi/2100.f)+k*.76f+vigil::slot(tag)*.93f);
    const float heavy=role==R::Maul?1.23f:role==R::Shade?.86f:1.f;
    const float curl=d.speechExpression>1?1.16f:1.f;
    const float flinch=d.stunTime>0?.15f:1.f;
    const float anchor=attack?active:(pose==P::Guard)?ease(t/.14f)*(1.f-ease((t-.82f)/.18f)):arch;
    // Nova blends offsets and angles exponentially per elapsed millisecond.
    // Stay responsive through impact, softer on entry and exit. Do not let
    // guard, weapon or native race pose defaults choose the campaign rate.
    blendRate=.024f+.023f*anchor+.035f*jolt;

    if(!beast) {
        // Shoulder sash and counterpoise, relaxed wrist at the native grip.
        bodyRotation[2]+=(role==R::Blade?-13.f:role==R::Pike?13.f:role==R::Archer?18.f:0.f);
        rightHandRotation[0]-=role==R::Pike?38.f:role==R::Mage?9.f:18.f;
        rightHandOffset[2]+=.38f*breath;
        leftHandOffset[2]-=.25f*breath;
        if(role==R::Shade) {
            bodyRotation[0]-=13.f;
            rightHandOffset+=V(.3f,-2.7f,1.4f);leftHandOffset+=V(-.7f,1.6f,1.7f);
            rightHandRotation[1]+=103.f;
        }
        if(attack || pose==P::Guard || pose==P::Waken || pose==P::Transform) {
            // A running leg must not drag the held weapon past the target.
            const float remain=1.f-anchor;
            rightHandPosition=V(8.6f,3.5f,-3.9f)*(1.f-remain)+rightHandPosition*remain;
            leftHandPosition=V(-8.6f,3.5f,-3.9f)*(1.f-remain)+leftHandPosition*remain;
        }
    } else {
        headOffset[2]+=(drake?.31f:.19f)*breath;
        tailRotation[2]+=8.f*breath;
        vigilWing=5.f*breath;
        jawGape=2.f+1.8f*breath;
        if(drake) {
            headRotation[2]+=4.f*breath;
            tailRotation[0]-=5.f+4.f*breath;
            chestScale*=1.f+.024f*breath;
        } else {
            bodyOffset[2]-=.22f*(1.f+breath);
            jawGape+=3.4f*(breath+1.f);
        }
    }
    headRotation[0]+=1.8f*breath;
    if(pose==P::Waken || pose==P::Transform) {
        const bool waking=pose==P::Waken;
        const float down=waking?1.f-ease(t*1.6f):arch*std::cos(t*4.f);
        const float lift=waking?arch:arch*1.38f;
        const float spread=lift*(k==7 || k==13?7.f:3.2f);
        bodyRotation[0]-=24.f*down-9.f*lift;
        headRotation[0]-=21.f*down-12.f*lift;
        if(!beast) {
            rightHandOffset+=V(spread,2.f*lift,-2.f*down+6.f*lift);
            leftHandOffset+=V(-spread,2.f*lift,-2.f*down+6.f*lift);
            rightHandRotation[1]+=46.f*lift;
            leftHandRotation[1]-=46.f*lift;
        } else {
            jawGape+=(drake?37.f:29.f)*lift;
            vigilWing=-39.f*lift;
            tailRotation[2]+=28.f*std::sin(t*8.f)*arch;
        }
        // Motions are built on the same recovery frame as the idle stance.
        // Each master opens on a different silhouette. The two mounted pairs
        // retain the host's shared root instead of drifting independently.
        switch(k) {
        case 0:
            rightHandRotation[1]-=62.f*lift;headRotation[0]-=18.f*down;
            rightHandOffset+=V(2.f,-1.f,-1.8f)*down;
            leftHandOffset+=V(7.f*down,4.f*lift,3.f*down);
            bodyOffset[2]-=3.7f*down;leftFootSwing+=51.f*down;
            if(waking) {
                // Leave breathing room over the central plate for the hilt.
                // The leading foot braces while the other knee is down.
                const float planted=1.f-ease((t-.24f)*1.72f);
                bodyRotation[0]+=14.f*down;headRotation[0]+=17.f*down;
                bodyOffset[2]+=1.75f*down;bodyOffset[1]-=.90f*planted;
                rightHandOffset+=V(3.2f,4.f,1.8f)*planted;
                leftHandOffset+=V(-6.6f,2.3f,-3.7f)*planted;
                rightHandRotation[1]+=40.f*planted;
                rightHandRotation[0]-=23.f*planted;
                rightFootSwing-=18.f*planted;leftFootLift+=2.f*planted;
                bodyRotation[1]+=6.f*planted;
            } else {bodyRotation[1]+=24.f*lift;jawGape+=31.f*lift;}
            break;
        case 2:
            leftHandOffset+=V(3.4f,2.f,-1.f)*lift;rightHandOffset[2]+=1.2f*lift;
            rightHandRotation[0]-=37.f*lift;headRotation[0]+=9.f*lift;
            headOffset[2]+=.8f*lift;
            if(waking) {
                const float step=std::sin(t*pi*5.f)*arch;
                rightHandOffset+=V(.4f,3.7f*step,2.6f*std::abs(step));
                leftHandOffset+=V(-.4f,-3.7f*step,2.6f*std::abs(step));
                leftFootSwing+=31.f*step;rightFootSwing-=31.f*step;
                headOffset[1]+=2.1f*arch;bodyRotation[1]+=6.f*step;
                bodyOffset[2]-=1.7f*arch;headRotation[0]-=14.f*arch;
            }
            break;
        case 3:
            bodyRotation[2]+=27.f*lift;rightHandOffset+=V(4.f,2.f,6.f)*lift;
            leftHandOffset+=V(-4.f,3.f,5.f)*lift;bodyOffset[2]-=2.1f*down;break;
        case 4: case 160: case 161: case 162:
            bodyOffset[2]+=2.7f*lift;rightHandOffset[2]+=4.f*lift;
            leftHandRotation[0]-=79.f*lift;headRotation[1]-=13.f*lift;break;
        case 5: case 163: case 164: case 165:
            rightHandRotation[1]-=43.f*lift;leftHandRotation[1]+=45.f*lift;
            rightHandOffset[0]-=6.f*lift;leftHandOffset[0]+=6.f*lift;break;
        case 6: case 166: case 167:
            rightHandRotation+=V(-76.f,56.f,30.f)*lift;
            leftHandOffset+=V(2.f,5.f,-3.f)*lift;bodyRotation[1]-=17.f*lift;break;
        case 7:
            bodyOffset[2]-=7.f*down;rightHandOffset+=V(1.f,5.f,3.f)*lift;
            leftHandOffset+=V(-1.f,7.f,4.f)*lift;headRotation[1]-=17.f*lift;break;
        case 8:
            rightHandRotation[0]-=61.f*lift;bodyRotation[2]-=24.f*lift;
            leftHandOffset+=V(3.f,4.f,-2.f)*lift;bodyOffset[2]-=3.f*down;break;
        case 9: case 168:
            leftHandOffset+=V(3.f,5.f,-4.f)*lift;
            rightHandOffset+=V(2.f,2.f,1.f)*lift;
            rightHandRotation+=V(-13.f,-5.f,8.f)*lift;vigilWing-=46.f*lift;break;
        case 10:
            leftHandOffset+=V(-3.f,1.f,7.f)*lift;tailRotation[2]+=39.f*lift;
            rightHandOffset[2]+=3.5f*lift;headRotation[0]+=9.f*lift;break;
        case 12:
            rightHandRotation[2]+=45.f*lift;leftHandRotation[1]-=27.f*lift;
            bodyOffset[2]-=3.2f*down;bodyRotation[1]-=14.f*down;break;
        case 13:
            bodyRotation[1]+=31.f*down;leftHandOffset[2]-=11.f*down;
            leftHandRotation[0]-=55.f*down;headRotation[1]+=28.f*lift;break;
        case 14: case 190:
            leftHandOffset+=V(4.f,5.f,-3.f)*lift;rightHandOffset[2]+=7.f*lift;
            rightHandRotation[0]+=28.f*lift;break;
        case 15: case 169:
            leftHandOffset+=V(4.f,3.f,-8.f)*lift;bodyRotation[1]-=23.f*lift;
            if(!waking)bodyOffset[2]+=1.4f*lift;
            break;
        case 16:
            leftHandOffset+=V(4.f,4.f,4.f)*lift;bodyRotation[0]+=11.f*lift;
            headRotation[0]+=7.f*lift;jawGape+=10.f*lift;break;
        case 17:
            rightHandRotation[1]-=106.f*lift;rightHandOffset[2]+=2.f*lift;
            leftHandOffset+=V(-3.f,5.f,4.f)*lift;bodyRotation[2]-=21.f*lift;break;
        case 18:
            headRotation[2]-=26.f*lift;headOffset[1]-=1.9f*lift;
            vigilWing+=17.f*arch*std::sin(t*12.f);break;
        case 170:
            headRotation[2]-=31.f*lift;headRotation[0]+=8.f*lift;
            vigilWing+=16.f*lift+13.f*arch*std::sin(t*12.f);break;
        case 19:
            leftHandOffset+=V(-2.f,6.f,4.f)*lift;rightHandRotation[0]-=58.f*down;
            rightHandOffset[2]+=7.f*lift;bodyRotation[2]+=47.f*lift;break;
        case 20:
            rightHandRotation[1]-=47.f*lift;rightHandOffset+=V(-7.f,3.f,3.f)*lift;
            headRotation[0]-=21.f*down;bodyOffset[2]-=2.4f*down;break;
        case 22: case 171: case 172: case 173:
            leftHandOffset+=V(1.f,4.f,1.f)*lift;rightHandRotation[0]-=44.f*lift;
            headRotation[0]+=23.f*lift;tailRotation[2]+=29.f*lift;break;
        case 23:
            leftHandRotation[1]+=19.f*lift;rightHandRotation[1]-=21.f*lift;
            rightHandRotation[0]+=16.f*lift;leftHandRotation[0]-=8.f*lift;
            rightHandOffset+=V(3.f,1.f,-3.f)*lift;leftHandOffset+=V(-2.f,1.f,-2.f)*lift;
            bodyOffset[2]+=3.4f*lift;bodyRotation[2]+=(waking?16.f:-9.f)*lift;break;
        case 25: case 175:
            chestScale*=1.f+.06f*lift;headRotation[0]+=13.f*lift;
            rightHandOffset+=V(4.f,3.f,4.f)*lift;leftHandOffset+=V(-4.f,3.f,4.f)*lift;
            vigilWing-=25.f*lift;break;
        case 27: case 176: case 177:
            rightHandRotation[1]+=64.f*lift;leftHandOffset[2]-=3.5f*lift;
            headRotation[2]-=17.f*lift;leftFootSwing-=17.f*lift;break;
        case 28:
            tailRotation[2]-=47.f*lift;headRotation[0]+=11.f*lift;
            headRotation[2]+=19.f*lift;
            vigilWing-=25.f*std::sin(t*15.f)*arch;headOffset[2]+=1.1f*lift;break;
        case 29:
            headRotation[0]-=23.f*down;bodyOffset[2]-=3.9f*down;
            leftHandOffset+=V(3.f,1.f,-7.f)*down;rightHandRotation[0]-=73.f*lift;
            if(!waking)bodyRotation[1]+=17.f*lift;
            break;
        case 43: bodyRotation[1]+=34.f*lift;headRotation[0]+=22.f*lift;break;
        case 48: jawGape+=36.f*lift;bodyRotation[0]+=22.f*lift;break;
        case 62: vigilWing-=38.f*lift;headOffset[2]+=1.9f*lift;break;
        case 174: headRotation[0]+=16.f*lift;break;
        }
        specialSquash=.15f*down;
        bodyRotation[2]+=(k%2?-1.f:1.f)*lift*12.f;
    } else if(pose==P::Guard) {
        const float brace=ease(t/.14f)*(1.f-ease((t-.82f)/.18f));
        bodyRotation[0]-=9.f*brace;bodyRotation[2]-=12.f*brace;
        leftHandOffset+=(V(5.f,5.f,4.6f)-leftHandOffset)*brace;
        leftHandRotation+=(V(3.f,0.f,12.f)-leftHandRotation)*brace;
        rightHandOffset+=(V(.7f,-2.4f,3.1f)-rightHandOffset)*brace;
        rightHandRotation[1]+=52.f*brace;
        specialSquash=.07f*brace;
    } else if(pose==P::Displace) {
        if(d.xp==M::Blink) {
            specialSquash=.27f*arch;bodyOffset[2]-=3.f*arch;
            bodyRotation[2]+=65.f*arch;headRotation[0]-=17.f*arch;
        }
        rightHandOffset+=V(1.2f,-3.6f,2.f)*arch;leftHandOffset+=V(-2.5f,1.f,3.2f)*arch;
        bodyRotation[1]+=15.f*arch;headRotation[2]-=11.f*arch;
    } else if(pose==P::Recoil) {
        bodyRotation[0]+=24.f*arch;headRotation[0]-=36.f*arch;
        bodyOffset[1]-=1.7f*arch;bodyRotation[1]-=12.f*arch;
        rightFootLift+=1.2f*arch;
        if(!beast) {
            rightHandOffset+=V(3.f,-2.f,-1.f)*arch;leftHandOffset+=V(-3.f,-2.f,-1.f)*arch;
        } else jawGape+=21.f*arch;
    } else if(attack && d.stunTime<=0) {
        const float recoil=load-hit;
        if(!beast && pose<=P::Leap) {
            pairedStrike=true;
            attackTrail=blow && ((phase>-led*.80f && phase<68.f) || (cycle>.4f && contactMs>-111.f && contactMs<55.f));
        }
        if(beast) {
            if(pose==P::Breath || pose==P::Cast) {
                headRotation[0]+=16.f*load-14.f*hit;
                headOffset[1]+=-1.2f*load+1.6f*hit;
                bodyRotation[0]+=8.f*load-9.f*hit;
                jawGape+=23.f*load+38.f*hit;
                vigilWing-=41.f*load+19.f*hit;
                specialSquash=-.11f*load+.09f*hit;
            } else if(pose==P::Leap) {
                const float sail=flight;
                handsTurn[1]+=13.f*sail;
                headRotation[0]+=17.f*load-12.f*hit;
                tailRotation[0]+=39.f*sail;
                rightFootSwing+=40.f*sail;leftFootSwing+=40.f*sail;
                rightHandOffset[1]+=2.f*sail;leftHandOffset[1]+=2.f*sail;
                vigilWing-=64.f*sail;jawGape+=27.f*sail;
                specialSquash=.21f*load-.32f*sail+.27f*hit;
                if(!drake) {
                    // The jaws and forefeet retract before the jump and
                    // reach past the shoulders just before the landing.
                    const float crouch=load*(1.f-sail);
                    headOffset+=V(0,-2.2f,-1.65f)*crouch;
                    headOffset+=V(0,1.4f,.7f)*sail;
                    rightHandOffset+=V(1.3f,3.5f,1.3f)*sail;
                    leftHandOffset+=V(-1.3f,3.5f,1.3f)*sail;
                    rightFootSwing-=27.f*crouch;leftFootSwing-=27.f*crouch;
                    headRotation[0]-=32.f*crouch;
                }
            } else if(pose==P::Sweep || pose==P::Reverse) {
                tailRotation[2]+=76.f*recoil;bodyRotation[2]-=39.f*recoil;
                headRotation[2]+=22.f*recoil;vigilWing-=35.f*load;
            } else {
                jawGape+=39.f*load;
                headOffset[1]+=2.8f*hit-1.3f*load;
                headRotation[0]+=22.f*load-19.f*hit;
                bodyRotation[0]+=11.f*recoil;
                specialSquash=.09f*load;
            }
            if(!drake) {
                headScale*=1.f+.08f*load;
                rightHandOffset[0]+=1.5f*load;leftHandOffset[0]-=1.5f*load;
            }
        } else switch(pose) {
        case P::Cut: case P::Reverse: case P::Sweep: {
            const bool reverse=pose==P::Reverse;
            const float sign=reverse?-1.f:1.f;
            const float sweep=pose==P::Sweep?1.44f:1.f;
            const float angle=sign*recoil*curl;
            bodyRotation[2]-=32.f*angle*sweep;
            headRotation[2]+=21.f*angle;
            rightHandOffset+=V(3.f*angle-6.f*hit,-1.8f*load+7.8f*hit,5.f*load+2.1f*hit);
            rightHandRotation+=V(15.f*load-61.f*hit,sign*(51.f*load-28.f*hit),-41.f*angle);
            leftHandOffset+=V(-2.6f*load,3.5f*load-2.1f*hit,3.4f*load+1.f*hit);
            leftFootSwing+=17.f*angle;
            if(a.left!=G::Bare && a.left!=G::Kite && a.left!=G::Tower && a.left!=G::Round) {
                leftHandRotation+=V(-68.f*hit,-44.f*load,36.f*angle);
                leftHandOffset+=V(7.f*hit,8.f*hit,4.1f*hit);
            }
            break;
        }
        case P::Charge: case P::Lunge: {
            const bool rush=pose==P::Charge;
            const float hook=a.right==G::Scythe || a.right==G::Sickle?22.f:0.f;
            bodyRotation[0]-=(rush?29.f:17.f)*hit-7.f*load;
            bodyRotation[2]+=19.f*recoil;
            rightHandOffset+=V(-5.f*hit,-4.f*load+10.f*hit,3.7f*active);
            rightHandRotation[0]=rightHandRotation[0]*(1.f-active)-66.f*load-89.f*hit;
            rightHandRotation[2]+=hook*recoil;
            leftHandOffset+=V(1.f*hit,5.f*load-3.8f*hit,3.f*active);
            rightFootLift+=1.4f*hit;leftFootSwing+=14.f*hit;
            break;
        }
        case P::Leap: case P::Slam: {
            const bool leap=pose==P::Leap;
            const float flying=leap?flight:0.f;
            rightHandOffset+=V(-1.3f*load-4.4f*hit,1.f*load+7.6f*hit,12.f*load-1.6f*hit);
            rightHandRotation[0]=rightHandRotation[0]*(1.f-active)+53.f*load-102.f*hit;
            rightHandRotation[1]+=17.f*load;
            leftHandOffset+=V(-1.f*load+2.f*hit,3.f*load+4.f*hit,6.f*load-1.f*hit);
            bodyRotation[0]+=17.f*load-22.f*hit;headRotation[0]-=15.f*load;
            rightFootLift+=2.f*flying;leftFootSwing+=34.f*flying;
            specialSquash=heavy*(.07f*load+.13f*hit)-.13f*flying;
            break;
        }
        case P::Shoot: {
            if(a.left==G::Crossbow) {
                bodyRotation[2]-=18.f*load;
                headRotation[2]+=13.f*load;
                leftHandOffset+=V(5.f*active,9.f*active-2.f*hit,5.f*active);
                leftHandRotation=leftHandRotation*(1.f-active)+V(-5.f*active,-6.f*hit,31.f*active);
                rightHandOffset+=V(2.f,-2.f,-4.f)*active;
                rightHandRotation[1]+=43.f*active;
                bodyOffset[1]-=1.2f*hit;
                break;
            }
            const bool crank=a.right==G::Crossbow;
            if(drawBow && p>42.f && p<160.f)m_leftWeaponSprite=spriteManager->sprite(SpriteArrow);
            bodyRotation[2]+=19.f*load;
            rightHandOffset+=V(-6.f*active,8.f*active,5.f*active);
            leftHandOffset+=V(7.f*active,(crank?3.f:1.f)*load-3.5f*hit,5.f*active);
            headRotation[2]-=17.f*load;
            rightHandRotation=rightHandRotation*(1.f-active)+V((crank?-5.f:0.f)*active,7.f*hit,-32.f*active);
            bodyOffset[1]-=1.4f*hit;
            break;
        }
        case P::Breath: case P::Cast:
            bodyRotation[0]+=12.f*load-17.f*hit;
            rightHandOffset+=V(-1.2f*hit,-1.6f*load+6.f*hit,10.f*load+3.7f*hit);
            rightHandRotation[0]+=28.f*load-55.f*hit;
            leftHandOffset+=V(-1.6f*load+5.f*hit,2.f*load+7.2f*hit,4.f*active);
            leftHandRotation[2]+=44.f*recoil;
            headRotation[0]+=8.f*load-17.f*hit;
            break;
        default:break;
        }
        // Each move has a second, replicated identity. A shove and a thrust
        // can share their contact timing without sharing a silhouette.
        const float draw=load*(1.f-hit);
        switch(d.xp) {
        case M::Slash: rightHandRotation[2]-=21.f*load;leftFootSwing+=14.f*hit;break;
        case M::Backcut: bodyRotation[1]+=11.f*load;rightHandRotation[2]+=32.f*hit;break;
        case M::Pierce: rightHandOffset[1]+=1.3f*hit;rightFootSwing-=14.f*draw;break;
        case M::Rush: leftHandOffset[1]+=2.f*hit;bodyRotation[0]-=9.f*hit;break;
        case M::Wheel: bodyRotation[2]+=46.f*recoil;rightHandOffset[0]+=2.f*draw;break;
        case M::Crush: headRotation[0]-=17.f*hit;leftFootSwing+=19.f*load;break;
        case M::Bite: jawGape+=19.f*load-9.f*hit;headOffset[1]+=2.1f*hit;break;
        case M::Pounce: headOffset[2]-=1.7f*load;leftFootSwing-=31.f*load;break;
        case M::Reprisal: leftHandOffset+=V(7.f,5.f,4.f)*load;rightHandOffset[0]-=2.f*hit;break;
        case M::Arrow: headRotation[1]+=11.f*load;if(a.left!=G::Crossbow)leftHandOffset[1]-=1.9f*load;break;
        case M::Draw: bodyRotation[2]+=(a.left==G::Crossbow?-14.f:14.f)*load;
            if(a.left!=G::Crossbow)leftHandOffset[1]-=3.1f*draw;
            break;
        case M::Volley: rightHandRotation[0]+=26.f*load;bodyRotation[0]+=12.f*load;break;
        case M::Hex: leftHandOffset[2]+=3.7f*load;rightHandRotation[1]+=21.f*recoil;break;
        case M::Fog: headRotation[0]-=14.f*load;jawGape+=23.f*hit;chestScale*=1.f+.11f*load;break;
        case M::Torrent: bodyRotation[2]+=39.f*recoil;jawGape+=17.f*hit;break;
        case M::Grave: bodyOffset[2]-=3.4f*hit;leftHandOffset[2]+=4.5f*load;break;
        case M::Coin: rightHandRotation[2]+=57.f*hit;leftHandOffset[1]+=3.f*hit;break;
        case M::Seams: leftHandRotation[0]-=56.f*hit;bodyRotation[2]+=21.f*recoil;break;
        case M::Dive: bodyRotation[0]+=25.f*recoil;vigilWing-=31.f*load;leftFootSwing+=43.f*load;break;
        case M::Hook:
            rightHandRotation[2]+=53.f*recoil;
            rightHandOffset+=V(-4.f*hit,4.f*load-3.f*hit,3.f*load);
            bodyRotation[1]-=13.f*hit;break;
        case M::Fork: rightHandRotation[1]+=47.f*load;leftHandRotation[1]-=47.f*load;break;
        case M::Rime: chestScale*=1.f+.07f*load;headOffset[2]-=1.6f*hit;vigilWing-=23.f*load;break;
        case M::Halo: leftHandOffset[2]+=8.f*draw;rightHandRotation[1]-=41.f*load;break;
        case M::Inward: leftHandOffset[0]+=5.f*hit;rightHandOffset[0]-=5.f*hit;bodyOffset[2]+=2.f*load;break;
        case M::Cell: rightHandOffset[2]+=2.f*load;leftHandOffset[1]+=5.f*hit;break;
        case M::Hammerfall: rightHandRotation[0]+=27.f*draw;bodyOffset[2]-=1.8f*hit;break;
        case M::Bell: rightHandRotation[1]+=56.f*recoil;leftHandRotation[0]+=34.f*load;break;
        case M::Choir: leftHandOffset[2]+=8.f*load;headRotation[0]+=17.f*draw;break;
        case M::Flame: jawGape+=11.f*active;bodyRotation[2]-=23.f*hit;headOffset[1]+=1.3f*load;break;
        case M::Eclipse: leftHandOffset+=V(-3.f,4.f,8.f)*load;headRotation[0]+=18.f*load;bodyOffset[2]+=2.2f*draw;break;
        case M::Tail: tailRotation[2]+=42.f*recoil;bodyRotation[2]-=54.f*recoil;headRotation[2]-=19.f*hit;break;
        case M::Blink: specialSquash+=.31f*draw;bodyOffset[2]+=2.2f*hit;break;
        case M::Talons: rightHandOffset+=V(4.f,-2.f,6.f)*load;rightHandOffset+=V(-5.f,6.f,-2.f)*hit;
                       leftHandOffset+=V(-1.f,4.f,3.f)*hit;break;
        case M::Hail: leftHandOffset[2]+=6.f*load;rightHandRotation[0]+=44.f*load;break;
        case M::Maelstrom: bodyRotation[2]+=122.f*recoil;leftHandRotation[0]-=76.f*hit;rightFootLift+=2.f*hit;break;
        case M::Lightning: rightHandRotation[0]+=46.f*load;rightHandOffset[2]+=6.f*draw;leftFootSwing+=21.f*hit;break;
        case M::VolleyFire: leftHandOffset+=V(4.f,7.f,2.f)*active;leftHandRotation[0]-=7.f*active;
                            bodyRotation[2]-=24.f*load;rightHandOffset[2]-=4.f*draw;break;
        case M::Grasp: leftHandOffset+=V(-4.f,3.f,8.f)*load;leftHandOffset+=V(8.f,10.f,1.f)*hit;
                       bodyRotation[1]-=18.f*hit;break;
        case M::Lance: headOffset[1]+=2.f*hit;rightHandOffset[1]+=2.4f*hit;leftFootLift+=1.2f*load;break;
        case M::Kick: rightFootLift+=3.f*load;rightFootSwing+=81.f*hit-22.f*draw;
                      rightHandOffset+=V(4.f,-5.f,3.f)*active;bodyRotation[0]+=32.f*hit;break;
        case M::Howl: headRotation[0]+=36.f*draw;jawGape+=22.f*active;bodyRotation[0]+=16.f*hit;break;
        case M::Sigils: rightHandRotation[2]+=69.f*recoil;leftHandOffset[2]+=5.7f*draw;break;
        case M::Rampage: bodyRotation[0]-=21.f*hit;headRotation[2]+=19.f*recoil;tailRotation[2]-=27.f*load;break;
        case M::Sunder: rightHandOffset[2]-=3.f*hit;bodyRotation[0]-=16.f*hit;specialSquash+=.17f*hit;break;
        case M::Cinders: leftHandOffset[2]+=4.f*load;rightHandRotation[1]-=42.f*recoil;break;
        case M::Uppercut: rightHandOffset[2]+=9.f*hit-7.f*load;rightHandRotation[0]+=59.f*hit-45.f*load;
                          bodyRotation[0]+=24.f*hit;break;
        case M::Flail: bodyRotation[1]-=31.f*recoil;rightHandRotation[2]-=47.f*hit;break;
        case M::Hallow: leftHandOffset+=V(6.f,5.f,6.f)*load;headRotation[0]-=24.f*draw;break;
        case M::Frenzy: bodyRotation[2]-=47.f*recoil;leftHandOffset[1]+=6.f*hit;break;
        case M::Ashfall: headRotation[0]+=34.f*draw;leftHandOffset[2]+=8.f*load;vigilWing-=26.f*load;break;
        case M::Shards: rightHandOffset[0]+=3.f*load;leftHandOffset[0]-=3.f*load;chestScale*=1.f+.13f*draw;break;
        case M::Wingbeat: vigilWing+=29.f*hit-46.f*load;headRotation[0]+=12.f*hit;bodyOffset[2]+=1.7f*draw;break;
        case M::Rain: headRotation[0]+=31.f*load;rightHandRotation[0]+=42.f*load;bodyRotation[0]+=16.f*hit;break;
        case M::Siphon: leftHandOffset+=V(6.f,9.f,3.f)*draw;bodyRotation[0]+=19.f*hit;break;
        default:break;
        }
        // Distinct chains of motion run over the authored grips. Weight moves
        // first, the shoulders turn next and the tool passes the center line
        // last. Pitch the return past the attack line before settling the feet.
        if(blow) {
            const float across=pose==P::Reverse || move==M::Hook?-1.f:1.f;
            const float drive=phase<0.f?ease(1.f+phase/(led+75.f)):1.f;
            const float lead=(drive-shift)*active;
            const float elbow=std::sin(pi*shift)+rebound;
            const float settleStep=std::sin(pi*settle);
            const float trail=follow*(1.f-.72f*repeated);
            const float brake=weight*ease(post/72.f)*(1.f-ease((post-72.f)/155.f));
            const float step=std::sin(pi*coil)*(1.f-shift);
            const float planted=coil*(1.f-settle);
            const float stride=(pose==P::Charge?flight:0.f);
            if(!beast) {
                const bool rooted=k==15 || k==169 || k==7 || k==174 || (k==19 && stage==1);
                if(!rooted) {
                    const float pivot=across*(cut?1.f:pose==P::Lunge?.63f:.35f);
                    bodyOffset+=V(pivot*(.72f*load-.88f*hit),-1.1f*load+1.26f*hit+.56f*lead,
                                  -.72f*step-.5f*load-.92f*jolt+.32f*settleStep);
                    bodyRotation[1]+=pivot*(5.f*load-6.f*trail);
                    headRotation[2]-=pivot*(9.f*lead+6.f*trail);
                    leftFootLift+=1.32f*step+.84f*settleStep;
                    rightFootLift+=1.13f*trail+.83f*elbow;
                    leftFootSwing+=13.f*load-18.f*trail;
                    rightFootSwing+=13.f*trail-9.f*load;
                    // The weapon advances before the trailing foot catches up.
                    bodyRotation[0]-=5.f*lead+4.f*brake;
                    headOffset[1]+=.58f*jolt-.44f*lead;
                }
                if(cut && move!=M::Kick) {
                    const bool broad=pose==P::Sweep;
                    const float radius=broad?1.28f:1.f;
                    rightHandOffset+=V(across*(4.1f*elbow-3.8f*trail),radius*(4.3f*elbow-2.2f*trail),
                                       (broad?1.2f:3.1f)*elbow-1.7f*brake);
                    rightHandRotation+=V(-13.f*elbow+11.f*brake,across*17.f*trail,across*(18.f*lead+26.f*trail));
                    bodyRotation[2]+=across*(36.f*lead+13.f*trail);
                    leftHandOffset+=V(-across*1.4f*elbow,-2.7f*trail,1.2f*step);
                    if(a.left!=G::Bare && a.left!=G::Tower && a.left!=G::Kite && a.left!=G::Round) {
                        leftHandOffset+=V(-2.6f*lead,3.3f*trail,2.6f*elbow);
                        leftHandRotation[2]-=across*28.f*(elbow+trail);
                    }
                } else if(move==M::Kick) {
                    attackTrail=false;
                    rightHandOffset+=V(5.f,-8.f,1.f)*hit;
                    rightHandRotation[0]+=39.f*hit;
                    rightFootLift+=1.8f*elbow+1.2f*hit;
                    rightFootSwing-=13.f*trail;
                    bodyRotation[1]-=9.f*hit;
                } else if(club) {
                    // A two-hand lift bends the trunk ahead of the wrists.
                    // Continue the arc in front of the face on the way down.
                    rightHandOffset+=V(1.7f*step,4.5f*elbow,3.7f*elbow+1.45f*brake);
                    rightHandRotation[0]+=17.f*step-21.f*elbow+14.f*brake;
                    bodyRotation[0]-=21.f*lead+4.f*jolt;
                    headRotation[0]+=8.f*lead+8.f*brake;
                    specialSquash+=.036f*jolt-.035f*elbow;
                } else if(pose==P::Lunge || pose==P::Charge) {
                    const bool sickle=a.right==G::Scythe || a.right==G::Sickle;
                    const float reach=sickle?3.4f:1.7f;
                    rightHandOffset+=V((sickle?5.f:-1.5f)*elbow,reach*(jolt-trail)+1.2f*lead,1.8f*elbow);
                    rightHandRotation[2]+=(sickle?-29.f:11.f)*trail;
                    leftHandOffset[1]+=1.3f*elbow-2.1f*stride;
                    bodyRotation[0]-=8.f*stride+7.f*lead;
                    if(!rooted && stride>0.f) {
                        const float feet=std::sin(air*pi*3.f)*stride;
                        leftFootSwing+=31.f*feet;rightFootSwing-=31.f*feet;
                        leftFootLift+=(std::max)(0.f,feet)*2.f;
                        rightFootLift-=(std::min)(0.f,feet)*2.f;
                    }
                } else if(shooting) {
                    // String draw and crossbow recoil stay visible after the
                    // projectile has left. Only the string hand snaps forward.
                    if(drawBow) {
                        leftHandOffset+=V(-1.8f*load,-3.f*load+4.f*elbow,1.f*elbow);
                        rightHandOffset[1]+=1.6f*load-.72f*jolt;
                        rightHandRotation[0]+=8.f*jolt-6.f*brake;
                        leftHandRotation[1]+=26.f*load-15.f*trail;
                    } else if(a.left==G::Crossbow) {
                        leftHandRotation[0]+=18.f*jolt-8.f*brake;
                        leftHandOffset[1]-=2.45f*jolt;
                    } else {
                        rightHandRotation[0]+=15.f*jolt-6.f*brake;
                        rightHandOffset[1]-=2.1f*jolt;
                    }
                    bodyRotation[0]+=5.f*jolt-2.2f*brake;
                } else if(channel) {
                    const float swirl=std::sin(pi*2.f*(coil+cycle))*planted;
                    leftHandOffset+=V(2.2f*swirl,1.6f*lead,2.1f*rebound-.8f*jolt);
                    rightHandRotation[2]+=15.f*swirl-16.f*jolt;
                    rightHandOffset[2]+=1.4f*lead+2.4f*rebound-1.6f*jolt;
                    headRotation[0]+=6.f*swirl+7.f*jolt;
                }
            } else {
                // Chest bearings lead the head and tail. Avoid taking the
                // mount out from under the rider when crossing the floor.
                const float mass=saddle?.35f:1.f;
                bodyOffset+=V(0,mass*(1.25f*hit-.78f*load),mass*(-.65f*load-.74f*jolt+.7f*flight));
                headOffset+=V(1.1f*elbow,1.32f*lead+.88f*jolt,.95f*trail-.9f*brake);
                headRotation[0]-=11.f*lead-7.f*brake;
                tailRotation[2]+=across*(15.f*step-19.f*trail);
                tailRotation[0]+=16.f*lead-9.f*brake;
                rightHandOffset[1]+=1.9f*step-1.5f*brake;
                leftHandOffset[1]+=2.1f*trail-1.2f*step;
                if(drake) {
                    vigilWing+=(14.f*elbow-8.f*brake-17.f*rebound);
                    headRotation[2]+=9.f*lead-8.f*rebound;
                    jawGape+=12.f*jolt+6.f*trail;
                } else if(move==M::Bite) {
                    jawGape=(std::max)(0.f,jawGape-16.f*jolt+9.f*brake);
                    headOffset[1]+=1.8f*jolt;
                } else if(pose==P::Charge) {
                    const float bound=std::sin(air*pi*4.f)*stride;
                    bodyOffset[2]+=.76f*bound;
                    rightFootSwing+=34.f*bound;leftFootSwing+=31.f*bound;
                    rightHandOffset[1]-=1.95f*bound;leftHandOffset[1]-=1.8f*bound;
                }
            }
            // Continuations use the same spacing as Fight::signature. The
            // repeating attacks have a visible second action for every stamp.
            if(move==M::Maelstrom) {
                const float turn=cycle+.043f*std::sin(2.f*pi*beat);
                creatureRotation[2]+=360.f*turn;
                bodyRotation[1]+=14.f*weight*std::sin(pi*cycle);
                const float reach=weight*std::cos(pi*cycle);
                rightHandOffset+=V(2.f*weight,1.6f*reach,3.1f*reach);
                leftHandOffset+=V(-2.f*weight,-1.6f*reach,-3.1f*reach);
                leftFootLift+=1.85f*rebound;
                rightFootSwing+=24.f*reach;
                leftHandRotation[0]+=29.f*reach;
            } else if(move==M::Flail || move==M::Frenzy) {
                const float pass=weight*std::sin(2.f*pi*cycle);
                bodyRotation[2]+=37.f*pass;
                rightHandOffset+=V(4.f*pass,2.f*jolt,2.f*rebound);
                leftHandOffset+=V(-3.f*pass,2.f*rebound,1.2f*jolt);
                headRotation[2]-=16.f*pass;
            } else if(k==29 && beats.count && (move==M::Slash || move==M::Backcut)) {
                // The second hit is the trailing cloak following the blade.
                bodyRotation[1]+=13.f*rebound;
                leftHandOffset+=V(-4.f*rebound,3.4f*jolt,3.3f*rebound);
                leftHandRotation[1]-=48.f*rebound;
            } else if(move==M::Lance && k==28) {
                headRotation[2]+=31.f*weight*std::sin(1.5f*pi*cycle);
                jawGape+=14.f*weight;
                vigilWing-=24.f*rebound;
            } else if(move==M::Hammerfall || move==M::Lightning || move==M::Inward) {
                bodyOffset[2]+=.35f*rebound-.48f*jolt;
                headRotation[0]+=6.f*rebound-4.f*jolt;
                rightHandRotation[0]+=9.f*rebound;
                leftHandOffset[2]+=2.1f*rebound;
            } else if(move==M::Hail || move==M::Rain || move==M::Ashfall) {
                leftHandOffset+=V(2.5f*weight*std::sin(pi*cycle),1.35f*rebound,3.4f*rebound);
                leftHandRotation[1]+=34.f*rebound;
                bodyRotation[2]+=13.f*weight*std::sin(pi*cycle);
            }
            if(k==23 && move==M::Hook) {
                // The scythe blade catches on the return stroke.
                rightHandOffset+=V(2.2f*lead,-3.4f*trail,-1.8f*trail);
                rightHandRotation[1]+=33.f*trail;
                bodyRotation[2]+=26.f*trail;
            }
            if(k==0 || k==17) {
                const float heft=stage>1 && k==0?1.5f:1.f;
                rightHandRotation[1]-=12.f*lead;
                bodyRotation[1]+=heft*(7.f*lead-4.f*trail);
                leftHandOffset+=V(-1.8f*heft*trail,2.4f*lead,1.f*step);
            }
        }
        // Local secondary motion. Handedness, armor and ground posture
        // remain recognizable between the shared combat gestures.
        switch(k) {
        case 0:
            bodyRotation[0]-=13.f*load;bodyOffset[2]-=.9f*hit;
            rightHandRotation[2]+=23.f*recoil;leftHandOffset[2]-=1.7f*load;
            if(d.speechExpression>1){jawGape+=29.f*hit;bodyRotation[1]+=23.f*recoil;}
            break;
        case 2:
            headRotation[2]+=11.f*load;leftHandOffset+=V(2.3f,2.9f,2.2f)*hit;
            rightHandRotation[1]+=29.f*recoil;bodyRotation[1]-=12.f*hit;
            if(pose==P::Slam) {rightHandRotation[0]+=31.f*hit;rightHandOffset[2]+=2.8f*hit;}
            break;
        case 3:
            leftHandOffset+=V(-6.f,4.f,5.f)*load;rightHandOffset+=V(6.f,4.f,5.f)*load;
            bodyRotation[1]+=23.f*recoil;bodyOffset[2]-=2.1f*hit;break;
        case 4: case 160: case 161: case 162:
            leftHandOffset[2]+=4.f*recoil;rightHandRotation[1]-=35.f*recoil;
            leftHandRotation[1]+=63.f*recoil;bodyRotation[2]-=19.f*recoil;break;
        case 5: case 163: case 164: case 165:
            leftHandOffset[0]+=3.f*load;rightHandOffset[0]-=3.f*load;
            headRotation[0]+=23.f*load;headOffset[2]-=.9f*hit;break;
        case 6: case 166: case 167:
            bodyRotation[1]+=17.f*recoil;bodyOffset[1]-=1.1f*load;
            leftHandOffset+=V(3.8f,3.f,-1.7f)*hit;
            rightHandRotation[2]-=29.f*load;
            rightHandOffset[0]+=3.f*load;rightHandRotation[1]+=24.f*load;break;
        case 7:
            headRotation[1]+=14.f*load;bodyRotation[2]+=24.f*recoil;
            leftHandOffset+=V(-4.1f,2.f,6.f)*load;rightHandRotation[1]+=39.f*load;
            rightHandOffset[2]-=6.f*load;leftHandRotation[0]-=37.f*load;break;
        case 8:
            bodyRotation[2]+=16.f*load;bodyOffset[2]-=1.3f*load;
            rightHandRotation[2]+=49.f*recoil;leftFootSwing-=23.f*load;
            // Pull a breath into the throat before the blow, then open
            // the jaw. Leave the hammer and its collision clock alone.
            chestScale*=1.f+.043f*load;
            jawGape+=14.f*hit;
            headRotation[0]+=6.f*load-4.f*hit;
            // Keep the hot cheek of the hammer at grade. During Hammerfall
            // the whole body drops, while Sunder adds another 16 degrees of
            // forward pitch and brings the wrist three units lower.
            if(pose==P::Slam) {
                const bool sunder=d.xp==M::Sunder;
                rightHandRotation[0]+=(sunder?43.f:24.f)*hit;
                rightHandOffset[2]+=(sunder?8.2f:d.xp==M::Hammerfall?4.4f:2.6f)*hit;
            }
            break;
        case 9: case 168:
            leftHandOffset+=V(5.f,4.9f,2.7f)*hit;
            bodyRotation[0]-=9.f*hit;rightHandRotation[1]+=34.f*load;
            leftHandRotation[1]-=43.f*hit;vigilWing-=23.f*load;break;
        case 10:
            leftHandOffset+=V(-1.6f,0,7.f)*load;bodyOffset[2]+=1.9f*load;
            tailRotation[2]+=33.f*hit;rightHandRotation[2]+=57.f*recoil;
            jawGape+=17.f*draw;headRotation[1]-=13.f*recoil;break;
        case 12:
            bodyRotation[1]+=13.f*load;rightHandRotation[1]-=49.f*draw;
            headRotation[1]-=17.f*active;leftHandOffset[2]+=5.f*hit;break;
        case 13:
            bodyRotation[2]-=37.f*recoil;leftHandRotation[1]+=62.f*recoil;
            leftHandOffset+=V(-3.f,1.f,3.f)*draw;rightFootLift+=2.f*hit;break;
        case 14:
            leftHandOffset+=V(3.f,7.f,4.f)*active;rightHandRotation[1]+=18.f*load;
            leftHandRotation[2]+=25.f*recoil;break;
        case 15: leftHandOffset+=V(2.f,4.f,-4.f)*hit;rightHandRotation[2]+=34.f*draw;break;
        case 16:
            if(d.speechExpression<2)rightHandOffset+=V(2.f,4.f,6.f)*load;
            else {tailRotation[2]-=44.f*recoil;headOffset[1]+=1.5f*hit;}
            break;
        case 17: leftHandOffset[1]+=5.f*hit;rightHandRotation[2]+=34.f*recoil;
                 bodyRotation[1]-=13.f*load;rightFootLift+=1.f*load;break;
        case 18: case 47:
            headRotation[2]+=15.f*recoil;tailRotation[2]-=17.f*recoil;
            vigilWing+=std::sin(p*.077f)*17.f*active;break;
        case 19:
            rightHandRotation[1]-=54.f*draw;rightHandOffset[2]+=6.f*load;
            leftHandOffset+=V(-1.f,2.f,3.f)*hit;bodyRotation[1]-=14.f*hit;break;
        case 20:
            rightHandRotation[2]+=37.f*load;leftHandOffset[2]+=4.f*draw;
            bodyRotation[0]-=(d.speechExpression>1?18.f:8.f)*hit;break;
        case 22:
            leftHandOffset+=V(3.f,3.f,3.f)*draw;
            bodyRotation[1]+=17.f*hit;leftFootLift+=1.f*load;break;
        case 23:
            rightHandRotation[2]+=33.f*recoil;
            leftHandRotation[1]-=47.f*load;leftHandOffset[2]+=5.f*hit;
            rightHandRotation[1]+=25.f*load;rightHandOffset[0]+=3.f*load;
            bodyRotation[2]+=d.speechExpression>2?37.f*recoil:13.f*recoil;break;
        case 25: case 175:
            leftHandOffset+=V(-2.f,3.f,5.f)*load;
            rightHandOffset+=V(3.f,5.f,4.f)*hit;tailRotation[2]+=34.f*recoil;
            vigilWing-=26.f*load;break;
        case 27:
            leftHandOffset+=V(2.f,4.f,3.f)*hit;rightHandRotation[1]-=49.f*draw;
            bodyRotation[2]+=23.f*load;break;
        case 28: case 135:
            headRotation[0]+=17.f*recoil;headOffset[1]+=.6f*hit;
            headOffset[0]+=1.7f*hit;headRotation[2]-=11.f*hit;
            tailRotation[2]-=24.f*recoil;vigilWing+=std::sin(t*9.f)*28.f*active;break;
        case 29:
            leftHandOffset[2]+=d.speechExpression==1?-3.f*hit:4.f*hit;
            bodyRotation[1]+=23.f*recoil;rightHandRotation[2]-=48.f*load;
            rightFootSwing+=24.f*draw;break;
        case 69: bodyRotation[1]+=16.f*draw;leftHandOffset[2]-=2.f*hit;break;
        case 86: leftHandRotation[1]-=27.f*load;rightHandRotation[0]+=31.f*hit;break;
        case 169: leftHandOffset+=V(1.f,4.f,7.f)*load;rightHandOffset[2]+=4.f*hit;break;
        case 170: vigilWing-=28.f*load;headRotation[2]-=21.f*hit;break;
        case 171: headRotation[2]+=24.f*recoil;headOffset[1]+=2.f*hit;tailRotation[0]+=47.f*load;break;
        case 174: bodyRotation[2]+=9.f*load;headRotation[0]+=13.f*load;break;
        case 176: case 177: bodyRotation[2]-=38.f*draw;leftHandRotation[2]+=21.f*hit;break;
        case 178: case 179: vigilWing-=56.f*draw;bodyRotation[0]-=24.f*hit;break;
        case 180:
            leftHandOffset+=V(1.f,4.f,2.f)*draw;rightHandRotation[1]-=43.f*load;
            leftHandRotation[2]-=21.f*hit;break;
        case 181:
            leftHandOffset+=V(-1.f,3.f,5.f)*load;rightHandRotation[2]+=36.f*recoil;
            bodyRotation[1]+=13.f*hit;break;
        case 182:
            bodyRotation[0]-=17.f*hit;leftHandOffset+=V(2.f,6.f,3.f)*hit;
            leftHandRotation[1]-=31.f*draw;break;
        case 183:
            rightHandOffset[2]+=6.f*draw;bodyRotation[0]-=9.f*hit;
            leftHandRotation[2]+=46.f*active;break;
        case 184:
            leftHandOffset+=V(5.f,2.f,3.f)*load;rightHandOffset+=V(-3.f,3.f,2.f)*hit;
            leftHandRotation[2]-=55.f*recoil;break;
        case 185: rightFootSwing+=23.f*draw;bodyRotation[1]+=18.f*hit;break;
        case 186:
            rightHandOffset[2]+=5.f*draw;leftHandRotation[1]-=27.f*load;
            leftHandOffset+=V(2.f,5.f,1.f)*hit;break;
        case 187: rightHandRotation[2]-=38.f*recoil;leftFootSwing-=31.f*hit;break;
        case 188:
            bodyRotation[1]-=19.f*load;bodyOffset[2]-=2.1f*hit;
            rightHandOffset[2]+=4.f*draw;leftHandOffset+=V(7.f,1.f,4.f)*draw;break;
        case 189:
            leftHandOffset+=V(1.f,4.f,2.f)*draw;bodyRotation[2]+=31.f*recoil;
            headRotation[0]+=9.f*load;break;
        case 190:
            leftHandOffset+=V(2.f,5.f,3.f)*hit;leftHandRotation[2]+=28.f*recoil;
            rightHandOffset[2]+=2.3f*load;bodyRotation[0]-=11.f*hit;break;
        case 191:
            rightHandRotation[2]-=36.f*draw;rightHandOffset[2]+=4.f*load;
            leftHandOffset+=V(4.f,3.f,1.f)*active;bodyRotation[1]+=13.f*hit;break;
        case 192:
            rightHandOffset[2]+=4.2f*draw;rightHandRotation[1]-=19.f*load;
            bodyRotation[2]+=22.f*recoil;leftHandOffset[1]+=4.f*hit;break;
        default:
            switch(shape) {
            case F::Hound: case F::Wolf: case F::Lycan:
                tailRotation[0]+=19.f*hit;headRotation[2]+=14.f*recoil;break;
            case F::Rat: case F::Basilisk:
                headScale*=1.f+.09f*draw;headOffset[1]+=1.6f*hit;break;
            case F::Palm: case F::Crab:
                leftHandOffset+=V(3.f,5.f,2.f)*hit;rightHandOffset+=V(-3.f,6.f,3.f)*hit;break;
            case F::Lizard: case F::Rock: case F::Boulder: case F::Wheel: case F::Cage:
                bodyRotation[0]+=111.f*recoil;headRotation[0]+=111.f*recoil;break;
            case F::Worm: case F::Grub: case F::Slug: case F::Serpent:
                bodyRotation[1]+=19.f*recoil;headOffset[2]+=2.6f*load;bodyOffset[1]+=1.9f*hit;break;
            case F::Raven: case F::Angel: case F::Fly: case F::Gargoyle: case F::Winged:
                vigilWing-=37.f*draw;leftFootSwing-=23.f*load;headRotation[1]-=17.f*hit;break;
            case F::Giant: case F::Judicator: case F::ClayLegion: case F::Flint:
                rightHandOffset[2]+=4.f*load;bodyOffset[2]-=1.7f*hit;break;
            default:
                if(a.left==G::Tower || a.left==G::Kite)leftHandOffset+=V(3.f,3.f,4.f)*draw;
                if(a.right==G::Spear || a.right==G::Halberd)rightHandRotation[2]+=19.f*load;
                if(a.right==G::Dagger || a.right==G::Kukri)leftFootSwing-=34.f*recoil;
                if(a.style==R::Mage)leftHandOffset[2]+=4.f*draw;
                break;
            }
        }
    }
    // Signature locomotion and burden. Blend wrist attitudes out over the
    // anticipation but retain crouching, riding and slithering through contact.
    const float ready=1.f-anchor;
    switch(shape) {
    case F::Rusk:
        rightHandRotation[1]-=68.f*ready;leftHandOffset[1]+=2.8f*ready;
        rightHandOffset+=V(1.f,1.2f,-1.f)*ready;
        if(k==0 && d.speechExpression>1)bodyRotation[1]+=11.f;
        break;
    case F::Frostwolf:
        rightHandRotation[0]-=48.f*ready;rightHandOffset+=V(2.f,1.f,2.f)*ready;
        rightHandRotation[1]+=19.f*ready;headRotation[0]-=6.f*ready;
        if(d.speechExpression>1)headOffset[2]-=.7f;
        break;
    case F::OldRoot:
        rightHandOffset+=V(2.f,3.f,-3.f)*ready;leftHandOffset+=V(-2.f,3.f,-3.f)*ready;
        headRotation[1]+=5.f*breath;
        bodyRotation[1]-=3.f*breath*ready;break;
    case F::Sage:
        rightHandRotation[1]+=34.f*ready;leftHandRotation[1]-=29.f*ready;
        rightHandOffset[2]+=4.2f*ready;bodyRotation[2]-=10.f*ready;break;
    case F::Watcher:
        rightHandRotation[1]+=57.f*ready;rightHandOffset+=V(2.8f,-2.f,1.f)*ready;
        leftHandOffset[1]+=3.f*ready;leftHandRotation[1]-=106.f*ready;
        bodyRotation[0]-=13.f*ready;break;
    case F::Marrowbinder:
        bodyOffset[2]-=.85f;leftHandOffset+=V(-3.f,4.f,2.f)*ready;
        rightHandOffset+=V(3.f,5.f,1.f)*ready;headRotation[1]-=7.f*ready;break;
    case F::Demon:
        bodyRotation[0]-=16.f*ready;rightHandRotation[1]+=31.f*ready;
        leftHandOffset+=V(-1.f,3.f,-3.f)*ready;
        if(k==8) {
            jawGape+=(5.f+3.f*breath)*ready;
            chestScale*=1.f+.027f*breath*ready;
        }
        break;
    case F::Vey: case F::Dancer: case F::GlassGuard: case F::Outrider:
        rightHandRotation[1]+=48.f*ready;leftHandRotation[1]-=51.f*ready;
        if(shape==F::Vey)rightHandOffset[2]+=5.f*ready;
        else {
            bodyRotation[0]-=(shape==F::Dancer?28.f:14.f)*ready;
            bodyRotation[1]+=9.f*breath*ready;leftHandOffset[1]+=4.f*ready;
            headOffset[2]-=1.1f*ready;
        }
        break;
    case F::Orra:
        bodyOffset[2]+=.5f*breath;tailRotation[2]+=19.f*breath;
        headRotation[2]-=7.f*breath*ready;
        jawGape+=(5.f+3.f*breath)*ready;
        rightHandRotation[1]+=33.f*ready;rightHandOffset[2]+=3.2f*ready;break;
    case F::Brann: case F::ClayLegion:
        rightHandRotation[1]+=46.f*ready;rightHandRotation[0]-=49.f*ready;
        leftHandOffset[2]-=1.9f*ready;bodyRotation[0]-=12.f*ready;break;
    case F::Slayer:
        rightHandRotation[0]-=57.f*ready;rightHandRotation[1]+=39.f*ready;
        leftHandOffset+=V(2.f,5.f,3.f)*ready;break;
    case F::Tovin:
        leftHandOffset+=V(1.7f,3.f,-4.f)*ready;bodyRotation[0]-=15.f;
        rightHandRotation[1]+=51.f*ready;bodyOffset[2]-=1.8f;
        leftFootSwing=leftFootSwing*.2f-35.f;rightFootSwing=rightFootSwing*.2f-35.f;break;
    case F::PrinceChild:
        leftHandOffset+=V(2.f,4.f,1.f);rightHandOffset+=V(-2.f,4.f,1.f);bodyRotation[0]-=13.f;break;
    case F::Briarback:
        if(d.speechExpression<2) {
            bodyRotation[0]+=19.f;leftHandOffset+=V(3.f,4.f,6.f)*ready;
            rightHandOffset[2]+=4.2f*ready;rightHandRotation[1]+=37.f*ready;
        } else {headOffset[2]-=1.2f;tailRotation[0]+=13.f*breath;}
        break;
    case F::King:
        if(d.speechExpression==1) {
            leftFootSwing=39.f;rightFootSwing=39.f;
            rightHandRotation[1]-=42.f*ready;leftHandOffset[1]+=3.5f*ready;
        } else rightHandRotation[1]+=66.f*ready;
        break;
    case F::Wyvern:
        if(k==170) {
            // Preserve the saddle's seat while the long neck dips. The
            // head socket tracks the end of the upturned feathered collar.
            armSwing*=.12f;bodyTurn*=.15f;swing*=.35f;
            bodyRotation[0]*=.56f;
            headPosition=V(0.f,10.15f,4.1f);
            headScale=.55f;
            headOffset[1]*=.27f;
            headOffset[2]+=.22f*breath;
            tailRotation[2]+=7.f*breath;
            if(pose==P::Leap) {
                headRotation[0]-=8.f*hit;
                specialSquash*=.52f;
            }
        }
        break;
    case F::Prince:
        if(k==25 && stage>1) {
            // Four beats per respiratory cycle. The alar stroke leads
            // the thorax, which settles on the upstroke.
            const float beat=float(now%2100)*(8.f*pi/2100.f);
            vigilWing+=std::sin(beat)*24.f*ready;
            bodyOffset[2]-=.51f*std::cos(beat)*ready;
            headRotation[1]+=4.f*breath*ready;
        }
        break;
    case F::Cinder:
        rightHandRotation[1]+=51.f*ready;bodyRotation[0]-=13.f*ready;
        if(d.speechExpression>1)leftHandOffset[2]+=3.5f*ready;
        break;
    case F::Sella:
        bodyRotation[2]+=11.f*ready;rightHandRotation[1]+=35.f*ready;
        leftHandRotation[1]-=37.f*ready;headRotation[0]-=12.f*ready;
        rightHandOffset+=V(2.f,1.f,3.f)*ready;leftHandOffset+=V(-2.f,0,1.f)*ready;
        rightWeaponScale*=1.15f;leftWeaponScale*=1.12f;
        break;
    case F::Fenric:
        if(d.speechExpression<2) {
            bodyRotation[0]-=31.f*ready;headOffset[2]-=2.2f*ready;
            leftHandOffset+=V(2.f,5.f,-4.f)*ready;rightHandRotation[0]-=59.f*ready;
        } else {
            bodyRotation[0]-=11.f*ready;rightHandRotation[1]+=61.f*ready;
            leftHandRotation[0]-=27.f*ready;
        }
        break;
    case F::Mimic:
        if(d.speechExpression==0) {
            m_chestSprite=m_handsSprite=m_feetSprite=nullptr;
            headOffset[2]-=12.4f;headRotation={0.f,0.f,0.f};jawGape=0.f;
        } else {
            jawGape+=11.f+6.f*breath;
            if(pose==P::Waken)headOffset[2]-=12.4f*(1.f-ease(t*2.4f));
        }
        break;
    case F::Serpent:
        if(d.speechExpression<2) {
            headScale*=.62f;chestScale*=.67f;handsScale*=.69f;feetScale*=.76f;
            headOffset[2]-=7.f;bodyOffset[2]-=2.6f;
            leftHandOffset+=V(3.f,0,-4.f);rightHandOffset+=V(-3.f,0,-4.f);
        } else jawGape+=7.f*breath;
        break;
    case F::Olav: {
        // Two rigid handles. Share the pitch and travel of the rim even
        // during the walk cycle. Pour the embers forward only for Flame.
        const bool pour=attack && d.xp==M::Flame;
        const float up=attack?load:pose==P::Waken?arch*.48f:0.f;
        const float contact=attack?hit:0.f;
        const float hoist=pour?5.f:d.xp==M::Sunder?11.f:8.f;
        const float tilt=pour?47.f:4.f;
        pairedStrike=true;attackTrail=false;
        bodyRotation[0]=-12.f+16.f*up-4.f*contact;
        rightHandPosition=V(9.f,12.f,-2.5f);leftHandPosition=V(-9.f,12.f,-2.5f);
        rightHandAngles=leftHandAngles=V(0.f,0.f,0.f);
        rightHandRotation=leftHandRotation=V(6.f+4.f*up-tilt*contact,0.f,0.f);
        rightHandOffset=leftHandOffset=V(0.f,3.f*up+2.f*contact,
            .4f*breath+hoist*up+(pour?5.f-breath:-1.1f)*contact);
        break;
    }
    case F::Wynn:
        headRotation[1]+=14.f*ready;bodyRotation[0]-=11.f*ready;
        leftHandOffset[2]-=2.f*ready;rightHandRotation[1]+=44.f*ready;break;
    case F::Lars:
        rightHandRotation[1]-=26.f*ready;leftHandOffset+=V(1.f,1.f,3.f)*ready;break;
    case F::Worm: case F::Grub: case F::Slug:
        headRotation[1]+=16.f*breath;bodyRotation[1]-=11.f*breath;break;
    case F::Angel: case F::Butterfly: case F::Fly: case F::Orb:
        bodyOffset[2]+=5.f+.85f*breath;vigilWing+=19.f*breath;break;
    case F::Pilgrim: case F::Murk: case F::Thrall: case F::Husk: case F::Slave:
        bodyRotation[0]-=22.f*ready;headRotation[1]+=8.f*ready;break;
    default:
        if(a.left==G::Tower || a.left==G::Kite || a.left==G::Round)leftHandOffset+=V(.6f,2.1f,2.8f)*ready;
        if(a.right==G::Spear || a.right==G::Halberd || a.right==G::Scythe)
            rightHandRotation[1]+=31.f*ready;
        if(a.right==G::Staff || a.right==G::Crook)rightHandOffset[2]+=2.3f*ready;
        if(a.right==G::Greatsword || a.right==G::Axe)rightHandRotation[1]+=49.f*ready;
        break;
    }
    // Seat the second glove along the moving shaft for overhead blows. The
    // rotation order and grip distance follow the native weapon matrix below.
    if(!beast && pose==P::Slam && a.right!=G::Bare && a.right!=G::Bowl && a.left==G::Bare &&
       (role==R::Maul || role==R::Pike)) {
        rightHandOffset+=V(-3.7f,7.2f,0.f)*load;
        const float pitch=rightHandRotation[0]*.0174532925f;
        const float roll=rightHandRotation[1]*.0174532925f;
        const float yaw=rightHandRotation[2]*.0174532925f;
        const float x=std::cos(pitch)*std::sin(roll),y=-std::sin(pitch);
        const V grip(x*std::cos(yaw)-y*std::sin(yaw),x*std::sin(yaw)+y*std::cos(yaw),
                     std::cos(pitch)*std::cos(roll));
        const V support=rightHandPosition+rightHandOffset+grip*(5.6f*rightWeaponScale);
        leftHandOffset+=(support-leftHandPosition-leftHandOffset)*active;
        leftHandRotation+=(rightHandRotation-leftHandRotation)*active;
    }
    if(d.stunTime>0) {
        rightHandOffset*=flinch;leftHandOffset*=flinch;
        rightHandRotation*=flinch;leftHandRotation*=flinch;
    }
    // The native blend already covers torso and weapon rotations. These
    // auxiliary channels otherwise bypass it completely. Carry their previous
    // values through interruptions, including an early guard break.
    struct Limbs {
        float swingL=0,swingR=0,heelL=0,heelR=0,wing=0,jaw=0,squash=0;
        V handL{0.f,0.f,0.f},handR{0.f,0.f,0.f};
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
    carry(vigilWing,prior.wing);carry(jawGape,prior.jaw);
    carry(specialSquash,prior.squash);
    carry(leftHandPosition,prior.handL);carry(rightHandPosition,prior.handR);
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
