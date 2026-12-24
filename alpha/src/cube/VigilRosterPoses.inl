// Included after Nova's pose selection, before its interpolation. The host
// progresses the three wire bytes, so interruptions, late arrivals and spectators
// see the same point in a stroke. Movement across the floor stays in host physics.
float vigilWing=0.f;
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
    const bool drake=shape==F::Wyvern || shape==F::Prince || shape==F::Oceiros;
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
            if(!waking){bodyRotation[1]+=24.f*lift;jawGape+=31.f*lift;}
            break;
        case 2:
            leftHandOffset+=V(3.4f,2.f,-1.f)*lift;rightHandOffset[2]+=1.2f*lift;
            rightHandRotation[0]-=37.f*lift;headRotation[0]+=9.f*lift;
            headOffset[2]+=.8f*lift;break;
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
        leftHandOffset=V(5.f,5.f,4.6f)*brace;
        leftHandRotation=V(3.f,0.f,12.f)*brace;
        rightHandOffset=V(.7f,-2.4f,3.1f)*brace;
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
            attackTrail=p>118.f && p<190.f;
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
                const float sail=std::sin(ease((p-65.f)/95.f)*3.14159265f);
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
            if(a.left==G::Crossbow) {
                bodyRotation[2]-=18.f*load;
                headRotation[2]+=13.f*load;
                leftHandOffset+=V(5.f*active,9.f*active-2.f*hit,5.f*active);
                leftHandRotation=V(-5.f*active,-6.f*hit,31.f*active);
                rightHandOffset+=V(2.f,-2.f,-4.f)*active;
                rightHandRotation[1]+=43.f*active;
                bodyOffset[1]-=1.2f*hit;
                break;
            }
            const bool crank=a.right==G::Crossbow;
            if((a.right==G::Bow || a.right==G::Greatbow) && p>50.f && p<160.f)m_leftWeaponSprite=spriteManager->sprite(SpriteArrow);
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
            tailRotation[2]+=33.f*hit;rightHandRotation[2]+=57.f*recoil;break;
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
            case F::Giant: case F::Judicator: case F::Harald: case F::Havel:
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
    const float ready=attack?1.f-active:pose==P::Idle?1.f:
                      (pose==P::Waken || pose==P::Transform)?1.f-arch:0.f;
    switch(shape) {
    case F::Gundyr:
        rightHandRotation[1]-=68.f*ready;leftHandOffset[1]+=2.8f*ready;
        rightHandOffset+=V(1.f,1.2f,-1.f)*ready;
        if(k==0 && d.speechExpression>1)bodyRotation[1]+=11.f;
        break;
    case F::Frostwolf:
        rightHandRotation[0]-=48.f*ready;rightHandOffset+=V(2.f,1.f,2.f)*ready;
        rightHandRotation[1]+=19.f*ready;headRotation[0]-=6.f*ready;
        if(d.speechExpression>1)headOffset[2]-=.7f;
        break;
    case F::Greatwood:
        rightHandOffset+=V(2.f,3.f,-3.f)*ready;leftHandOffset+=V(-2.f,3.f,-3.f)*ready;
        headRotation[1]+=5.f*breath;break;
    case F::Sage:
        rightHandRotation[1]+=34.f*ready;leftHandRotation[1]-=29.f*ready;
        rightHandOffset[2]+=4.2f*ready;bodyRotation[2]-=10.f*ready;break;
    case F::Watcher:
        rightHandRotation[1]+=57.f*ready;rightHandOffset+=V(2.8f,-2.f,1.f)*ready;
        leftHandOffset[1]+=3.f*ready;leftHandRotation[1]-=106.f*ready;
        bodyRotation[0]-=13.f*ready;break;
    case F::Wolnir:
        bodyOffset[2]-=.85f;leftHandOffset+=V(-3.f,4.f,2.f)*ready;
        rightHandOffset+=V(3.f,5.f,1.f)*ready;headRotation[1]-=7.f*ready;break;
    case F::Demon:
        bodyRotation[0]-=16.f*ready;rightHandRotation[1]+=31.f*ready;
        leftHandOffset+=V(-1.f,3.f,-3.f)*ready;break;
    case F::Pontiff: case F::Dancer: case F::PontiffKnight: case F::Outrider:
        rightHandRotation[1]+=48.f*ready;leftHandRotation[1]-=51.f*ready;
        if(shape==F::Pontiff)rightHandOffset[2]+=5.f*ready;
        else {
            bodyRotation[0]-=(shape==F::Dancer?28.f:14.f)*ready;
            bodyRotation[1]+=9.f*breath*ready;leftHandOffset[1]+=4.f*ready;
            headOffset[2]-=1.1f*ready;
        }
        break;
    case F::Aldrich:
        bodyOffset[2]+=.5f*breath;tailRotation[2]+=19.f*breath;
        rightHandRotation[1]+=33.f*ready;rightHandOffset[2]+=3.2f*ready;break;
    case F::Yhorm: case F::Harald:
        rightHandRotation[1]+=46.f*ready;rightHandRotation[0]-=49.f*ready;
        leftHandOffset[2]-=1.9f*ready;bodyRotation[0]-=12.f*ready;break;
    case F::Slayer:
        rightHandRotation[0]-=57.f*ready;rightHandRotation[1]+=39.f*ready;
        leftHandOffset+=V(2.f,5.f,3.f)*ready;break;
    case F::Lorian:
        leftHandOffset+=V(1.7f,3.f,-4.f)*ready;bodyRotation[0]-=15.f;
        rightHandRotation[1]+=51.f*ready;bodyOffset[2]-=1.8f;
        leftFootSwing=leftFootSwing*.2f-35.f;rightFootSwing=rightFootSwing*.2f-35.f;break;
    case F::PrinceChild:
        leftHandOffset+=V(2.f,4.f,1.f);rightHandOffset+=V(-2.f,4.f,1.f);bodyRotation[0]-=13.f;break;
    case F::Oceiros:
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
    case F::Cinder:
        rightHandRotation[1]+=51.f*ready;bodyRotation[0]-=13.f*ready;
        if(d.speechExpression>1)leftHandOffset[2]+=3.5f*ready;
        break;
    case F::Friede:
        bodyRotation[2]+=11.f*ready;rightHandRotation[1]+=35.f*ready;
        leftHandRotation[1]-=37.f*ready;headRotation[0]-=12.f*ready;
        rightHandOffset+=V(2.f,1.f,3.f)*ready;leftHandOffset+=V(-2.f,0,1.f)*ready;
        rightWeaponScale*=1.15f;leftWeaponScale*=1.12f;
        break;
    case F::Gael:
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
    case F::Ariandel: {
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
    case F::Horace:
        headRotation[1]+=14.f*ready;bodyRotation[0]-=11.f*ready;
        leftHandOffset[2]-=2.f*ready;rightHandRotation[1]+=44.f*ready;break;
    case F::Vilhelm:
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
}
