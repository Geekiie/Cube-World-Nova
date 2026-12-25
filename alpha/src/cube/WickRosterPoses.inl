// Included after Nova's pose selection, before its interpolation. The host
// progresses the three wire bytes, so interruptions, late arrivals and spectators
// see the same point in a stroke. Movement across the floor stays in host physics.
float wickWing=0.f;
if(wickBody && m_creature->m_entityData.hp>0) {
    using V=plasma::Vector<3,float>;
    using P=wick::Pose;
    using R=wick::Role;
    const auto &d=m_creature->m_entityData;
    const int k=wick::kind(d.questZone[2]);
    const auto role=wick::role(d.questZone[2]);
    const bool beast=role==R::Beast,drake=k==11 || k==34;
    const auto pose=static_cast<P>(d.buildingModel);
    const float p=d.interactionState;
    auto ease=[](float n) {n=std::clamp(n,0.f,1.f);return n*n*(3.f-2.f*n);};
    const float t=p/255.f, arch=std::sin(3.14159265f*t), shift=ease((p-118.f)/42.f);
    // Anticipation to 110, short hold, contact on frame 160, hang and return.
    const float load=ease(p/96.f)*(1.f-shift);
    const float hit=shift*(1.f-ease((p-180.f)/75.f));
    const float active=load+hit;
    const float breath=std::sin((float(tell::tellNowMs()%90000)*.0036f)+k*.76f);
    const float heavy=role==R::Maul?1.23f:role==R::Shade?.86f:1.f;
    const float curl=d.speechExpression>1?1.16f:1.f;
    const bool attack=pose>=P::Cut && pose<=P::Breath;
    const float flinch=d.stunTime>0?.15f:1.f;
    if(pose!=P::Idle)blendRate=(std::max)(blendRate,attack && p>115.f?.065f:.029f);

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
            const float remain=(1.f-active)*.12f;
            rightHandPosition=V(8.6f,3.5f,-3.9f)*(1.f-remain)+rightHandPosition*remain;
            leftHandPosition=V(-8.6f,3.5f,-3.9f)*(1.f-remain)+leftHandPosition*remain;
        }
    } else {
        headOffset[2]+=(drake?.31f:.19f)*breath;
        tailRotation[2]+=8.f*breath;
        wickWing=5.f*breath;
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
        const float spread=lift*(k==4 || k==12?7.f:3.2f);
        bodyRotation[0]-=24.f*down-9.f*lift;
        headRotation[0]-=21.f*down-12.f*lift;
        if(!beast) {
            rightHandOffset+=V(spread,2.f*lift,-2.f*down+6.f*lift);
            leftHandOffset+=V(-spread,2.f*lift,-2.f*down+6.f*lift);
            rightHandRotation[1]+=46.f*lift;
            leftHandRotation[1]-=46.f*lift;
        } else {
            jawGape+=(drake?37.f:29.f)*lift;
            wickWing=-39.f*lift;
            tailRotation[2]+=28.f*std::sin(t*8.f)*arch;
        }
        // Individual entrance gestures. Keep the grip with the hand through
        // the wake, returning to the same resting position as the motion ends.
        switch(k) {
        case 0:
            rightHandRotation[1]-=52.f*lift;rightHandOffset[2]+=4.f*lift;
            headRotation[0]-=24.f*down;leftHandOffset[1]+=4.f*lift;break;
        case 2:
            leftHandOffset+=V(4.f,5.f,1.f)*lift;
            rightHandRotation[1]+=26.f*lift;bodyRotation[2]+=18.f*lift;break;
        case 3:
            leftHandOffset+=V(-5.f,0,6.f)*lift;rightHandRotation[1]+=29.f*lift;
            headRotation[2]+=29.f*lift;break;
        case 4:
            rightHandRotation[1]-=99.f*lift;leftHandRotation[1]+=99.f*lift;
            leftHandOffset[2]+=3.f*lift;rightHandOffset[2]-=2.f*lift;break;
        case 5:
            headRotation[0]+=8.f*lift;
            rightHandOffset+=V(2.f,-1.f,1.f)*lift;leftHandOffset+=V(-2.f,-1.f,1.f)*lift;
            chestScale*=1.f+.11f*lift;break;
        case 6:
            bodyRotation[1]+=14.f*lift;rightHandRotation[1]+=20.f*lift;
            leftHandOffset+=V(1.8f,0,3.f)*lift;break;
        case 7:
            rightHandRotation[1]+=34.f*lift;leftHandOffset[2]+=7.f*lift;
            headRotation[1]-=12.f*lift;break;
        case 8:
            rightHandRotation[0]-=61.f*lift;bodyRotation[2]-=24.f*lift;
            leftHandOffset+=V(3.f,4.f,-2.f)*lift;break;
        case 9:
            leftHandOffset+=V(5.f,6.f,-3.f)*lift;
            rightHandRotation[0]-=58.f*lift;rightHandRotation[2]+=30.f*lift;break;
        case 10:
            leftHandOffset+=V(-3.f,1.f,7.f)*lift;
            rightHandOffset[2]+=3.5f*lift;headRotation[0]+=9.f*lift;break;
        case 11:
            headRotation[2]-=26.f*lift;headOffset[1]-=1.9f*lift;
            wickWing+=8.f*arch*std::sin(t*12.f);break;
        case 12:
            rightHandRotation[2]+=45.f*lift;leftHandRotation[1]-=27.f*lift;
            headRotation[1]-=17.f*lift;
            if(!waking)bodyOffset[2]+=3.f*lift;
            break;
        }
        specialSquash=.16f*down;
        bodyRotation[2]+=(k%2?-1.f:1.f)*lift*(k==12?49.f:18.f);
    } else if(pose==P::Guard) {
        const float brace=ease(t/.14f)*(1.f-ease((t-.82f)/.18f));
        bodyRotation[0]-=9.f*brace;bodyRotation[2]-=12.f*brace;
        leftHandOffset=V(5.f,5.f,4.6f)*brace;
        leftHandRotation=V(3.f,0.f,12.f)*brace;
        rightHandOffset=V(.7f,-2.4f,3.1f)*brace;
        rightHandRotation[1]+=52.f*brace;
        specialSquash=.07f*brace;
    } else if(pose==P::Displace) {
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
            attackTrail=p>118.f && p<190.f;
        }
        if(beast) {
            if(pose==P::Breath || pose==P::Cast) {
                headRotation[0]+=16.f*load-14.f*hit;
                headOffset[1]+=-1.2f*load+1.6f*hit;
                bodyRotation[0]+=8.f*load-9.f*hit;
                jawGape+=23.f*load+38.f*hit;
                wickWing-=41.f*load+19.f*hit;
                specialSquash=-.11f*load+.09f*hit;
            } else if(pose==P::Leap) {
                const float sail=std::sin(ease((p-65.f)/95.f)*3.14159265f);
                handsTurn[1]+=13.f*sail;
                headRotation[0]+=17.f*load-12.f*hit;
                tailRotation[0]+=39.f*sail;
                rightFootSwing+=40.f*sail;leftFootSwing+=40.f*sail;
                rightHandOffset[1]+=2.f*sail;leftHandOffset[1]+=2.f*sail;
                wickWing-=64.f*sail;jawGape+=27.f*sail;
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
                headRotation[2]+=22.f*recoil;wickWing-=35.f*load;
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
            if(role==R::Blade || k==12) {
                leftHandRotation+=V(-68.f*hit,-44.f*load,36.f*angle);
                leftHandOffset+=V(7.f*hit,8.f*hit,4.1f*hit);
            }
            break;
        }
        case P::Charge: case P::Lunge: {
            const bool rush=pose==P::Charge;
            const float hook=k==8 || k==25?22.f:0.f;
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
            const float flying=leap?std::sin(3.14159265f*ease((p-76.f)/84.f)):0.f;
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
            const bool crank=k==17;
            if(!crank && p>50.f && p<160.f)m_leftWeaponSprite=spriteManager->sprite(SpriteArrow);
            bodyRotation[2]+=19.f*load;
            rightHandOffset+=V(-6.f*active,8.f*active,5.f*active);
            leftHandOffset+=V(7.f*active,(crank?3.f:1.f)*load-3.5f*hit,5.f*active);
            headRotation[2]-=17.f*load;
            rightHandRotation=V((crank?-5.f:0.f)*active,7.f*hit,-32.f*active);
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
        // Each master counterweights a weapon differently, even during a
        // shared attack such as a leap. All paths settle at the end of recovery.
        switch(k) {
        case 0:
            bodyRotation[0]-=13.f*load;bodyOffset[2]-=.9f*hit;
            rightHandRotation[2]+=23.f*recoil;leftHandOffset[2]-=1.7f*load;break;
        case 2:
            headRotation[2]+=11.f*load;leftHandOffset+=V(3.3f,4.9f,3.2f)*hit;
            leftHandRotation[2]+=27.f*recoil;bodyRotation[1]-=9.f*hit;break;
        case 3:
            leftHandOffset+=V(-5.2f,-3.f,4.4f)*load;
            rightHandRotation[1]-=21.f*recoil;bodyRotation[1]+=18.f*hit;break;
        case 4:
            leftHandOffset[2]+=4.f*recoil;
            rightHandRotation[1]-=65.f*recoil;leftHandRotation[1]+=63.f*recoil;
            bodyRotation[2]-=19.f*recoil;break;
        case 5:
            leftHandOffset[0]-=2.f*load;rightHandOffset[0]+=2.f*load;
            chestScale*=1.f+.18f*load;headOffset[2]-=.9f*hit;break;
        case 6:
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
            rightHandRotation[2]+=49.f*recoil;leftFootSwing-=23.f*load;break;
        case 9:
            leftHandOffset+=V(5.f,4.9f,2.7f)*hit;
            bodyRotation[0]-=9.f*hit;rightHandRotation[1]+=34.f*load;break;
        case 10:
            leftHandOffset+=V(-1.6f,0,7.f)*load;bodyOffset[2]+=1.9f*load;
            leftFootLift+=1.9f*load;rightFootLift+=1.9f*load;
            rightHandRotation[2]+=57.f*recoil;break;
        case 11:
            headRotation[2]+=13.f*recoil;tailRotation[2]-=17.f*recoil;
            wickWing+=std::sin(p*.077f)*17.f*active;break;
        case 12:
            bodyRotation[2]+=d.speechExpression>2?48.f*recoil:-16.f*recoil;
            leftHandRotation[1]+=98.f*load;rightHandRotation[1]-=85.f*load;
            headRotation[1]-=17.f*active;leftHandOffset[2]+=5.f*hit;break;
        case 14: rightHandRotation[2]+=10.f*hit;rightFootSwing+=13.f*hit;break;
        case 15: bodyOffset[2]-=1.7f*load;bodyRotation[2]-=17.f*hit;break;
        case 16: leftHandOffset+=V(3.f,3.f,3.f)*hit;break;
        case 17: leftHandRotation[2]+=52.f*load;bodyRotation[1]+=8.f*hit;break;
        case 18: rightHandOffset[2]+=2.f*load;bodyRotation[0]-=13.f*hit;break;
        case 19: rightFootLift+=1.7f*load;bodyOffset[2]-=1.f*hit;break;
        case 20: leftHandRotation[2]-=33.f*recoil;leftFootLift+=1.8f*hit;break;
        case 21: headRotation[1]+=13.f*load;rightHandRotation[1]+=27.f*load;break;
        case 22: headScale*=1.f+.09f*load;bodyOffset[1]+=1.5f*hit;break;
        case 23: leftHandOffset[2]+=5.f*load;rightHandRotation[2]-=29.f*hit;break;
        case 24: bodyRotation[1]-=14.f*load;leftHandOffset[1]+=2.4f*hit;break;
        case 25: bodyRotation[2]+=24.f*load;rightHandRotation[1]+=34.f*hit;break;
        case 26: bodyRotation[2]-=22.f*load;rightHandRotation[1]+=27.f*hit;break;
        case 27: headRotation[2]+=10.f*load;bodyOffset[2]-=1.6f*load;break;
        case 28: rightHandRotation[2]-=31.f*load;bodyRotation[2]-=14.f*hit;break;
        case 29: bodyRotation[0]-=20.f*hit;leftHandOffset[2]-=1.8f*load;break;
        case 30: leftHandRotation[2]-=21.f*hit;rightHandOffset[1]+=2.f*load;break;
        case 31: bodyRotation[0]+=11.f*load;bodyOffset[2]-=1.f*hit;break;
        case 32: rightHandOffset[0]+=1.5f*load;leftHandRotation[2]-=48.f*hit;break;
        case 33: leftHandOffset[2]+=6.f*load;headRotation[0]+=13.f*load;break;
        case 34: wickWing+=std::sin(p*.14f)*13.f*active;tailRotation[2]+=19.f*recoil;break;
        case 35: rightFootLift+=1.6f*load;bodyRotation[1]+=9.f*hit;break;
        case 36: rightHandRotation[2]-=31.f*load;headRotation[1]-=23.f*hit;break;
        case 37: leftHandOffset[2]+=5.f*load;bodyRotation[2]-=25.f*recoil;break;
        case 38: leftHandRotation[0]+=15.f*load;leftHandOffset[2]+=3.f*hit;break;
        case 39: leftHandOffset+=V(5.f,4.f,1.f)*load;bodyRotation[0]-=8.f*hit;break;
        }
    }
    // Resting silhouettes also frame the first and last beats of an attack.
    // Each offset fades to zero at full windup to preserve the contact pose.
    const float ready=attack?1.f-active:pose==P::Idle?1.f:
                      (pose==P::Waken || pose==P::Transform)?1.f-arch:0.f;
    if(ready>0.f) {
        switch(k) {
        case 0:
            rightHandRotation[1]+=24.f*ready;leftHandOffset[1]+=1.8f*ready;break;
        case 2:
            rightHandRotation[1]+=28.f*ready;leftHandOffset+=V(-.7f,2.3f,2.2f)*ready;break;
        case 3:
            rightHandRotation[1]+=27.f*ready;rightHandOffset[0]+=1.f*ready;break;
        case 4:
            rightHandRotation[1]+=47.f*ready;leftHandRotation[1]-=19.f*ready;
            leftHandOffset[2]+=3.8f*ready;bodyRotation[2]-=11.f*ready;break;
        case 6:
            rightHandRotation[1]+=33.f*ready;rightHandOffset+=V(2.8f,2.f,1.f)*ready;
            leftHandOffset[1]+=3.f*ready;break;
        case 7:
            bodyRotation[2]-=19.f*ready;headRotation[1]-=7.f*ready;
            rightHandRotation[1]+=58.f*ready;rightHandOffset+=V(1.7f,2.f,.9f)*ready;
            leftHandOffset+=V(-2.2f,3.f,4.8f)*ready;leftHandRotation[0]-=28.f*ready;
            rightFootSwing+=12.f*ready;break;
        case 8:
            rightHandOffset[0]+=1.7f*ready;rightHandRotation[1]+=27.f*ready;break;
        case 9:
            rightHandRotation[1]+=33.f*ready;leftHandOffset+=V(-1.f,1.f,1.5f)*ready;break;
        case 10:
            rightHandOffset+=V(1.1f,0,1.6f)*ready;leftHandOffset[2]+=2.f*ready;
            leftHandRotation[1]-=35.f*ready;break;
        }
    }
    // Seat the second glove along the moving shaft for overhead blows. The
    // rotation order and grip distance follow the native weapon matrix below.
    if(!beast && pose==P::Slam && (role==R::Maul || role==R::Pike)) {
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
}
