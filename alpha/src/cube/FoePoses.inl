// Model-space anticipation, release and recovery. All joints remain seated in the original
// rig; a body-only creature uses the whole-body pitch / squash where it has no limbs.
float specialSquash = 0.f;
const auto &gesture = m_creature->m_foe;
if (gesture.poseGesture && m_creature->m_entityData.hp > 0.f && m_creature->m_entityData.stunTime <= 0) {
    const float age = float(tell::tellNowMs() - gesture.poseStart);
    const float lead = float((std::max)(80, gesture.poseLead));
    if (age >= 0.f && age < lead + 420.f) {
        const float prepare = std::clamp(age / (.65f * lead), 0.f, 1.f);
        const float strike = std::clamp((age - lead + 60.f) / 100.f, 0.f, 1.f);
        const float recover = std::clamp(1.f - (age - lead - 65.f) / 350.f, 0.f, 1.f);
        const float back = prepare * (1.f - strike) * gesture.poseForce;
        const float hit = strike * recover * gesture.poseForce;
        const float beat = std::sin(age * .027f) * back;
        const float height = m_creature->m_entityData.appearance.size[2];
        using namespace tell;
        switch (gesture.poseGesture) {
        case JawSnap:
            headRotation[0] += 31.f*back - 46.f*hit;
            headOffset[1] += -3.f*back + 5.f*hit;
            headOffset[2] += 2.f*back - 2.f*hit;
            bodyRotation[0] += 16.f*back - 22.f*hit;
            rightFootSwing += 22.f*back; leftFootSwing += 22.f*back;
            specialSquash = .15f*back - .08f*hit;
            break;
        case TailLash:
            tailRotation[2] += -69.f*back + 83.f*hit;
            bodyRotation[2] += -28.f*back + 42.f*hit;
            headRotation[2] += 33.f*back - 44.f*hit;
            break;
        case ShoulderDrive:
            creatureRotation[1] += 22.f*back - 36.f*hit;
            bodyRotation[0] += 18.f*back - 31.f*hit;
            rightHandOffset[0] -= 3.f*back; leftFootSwing += 36.f*hit;
            break;
        case Peck:
            headRotation[0] += 42.f*back - 54.f*hit;
            headOffset[1] += 5.f*hit; bodyRotation[0] += 20.f*back - 29.f*hit;
            rightFootLift += 2.f*back;
            break;
        case Puff: // throat inflation followed by a forward exhale
            specialSquash = -.11f * back + .12f * hit;
            headOffset[1] += 3.f * hit; bodyRotation[0] += 14.f * back - 19.f * hit; break;
        case Claw: case Rend:
            if(crab_strike::large(denActor)) {
                // A two-claw snap supplies both arms below.
                if(gesture.poseArt==foe::arts::PincerSnap)break;
                clawAim=true;
                const float drive=(std::min)(1.f,hit);
                const float z=crab_strike::snapHeight(height)*11.2f/denActor.appearance.size[0];
                bodyRotation[2]+=24.f*back-12.f*drive;
                rightHandOffset[0]+=3.f*back-4.f*drive;
                rightHandOffset[1]+=7.f*drive;
                rightHandOffset[2]+=3.f*back+(z-rightHandPosition[2])*drive;
                leftHandOffset[1]-=2.f*drive;
                break;
            }
            bodyRotation[2] += 32.f * back - 29.f * hit;
            rightHandOffset[0] += 4.f * back; rightHandOffset[1] += 6.f * hit;
            headRotation[2] -= 12.f * back; break;
        case Tuck:
            headOffset[1] -= 3.f * back; leftHandOffset[0] += 3.f * back;
            rightHandOffset[0] -= 3.f * back; specialSquash = .22f * back; break;
        case SpinSilk: case Lay:
            bodyRotation[0] += -26.f * back + 11.f * hit;
            tailRotation[0] += 38.f * back - 18.f * hit;
            leftFootSwing += 18.f * back; rightFootSwing += 18.f * back;
            if (gesture.poseGesture == Lay) specialSquash = .17f * hit;
            break;
        case Roll: case Burrow:
            creatureRotation[0] += (gesture.poseGesture == Roll ? 32.f : -37.f) * back;
            leftHandOffset[1] += 4.f * beat; rightHandOffset[1] -= 4.f * beat;
            specialSquash = .13f * hit; break;
        case Fan: case Beat:
            bodyRotation[0] += 12.f * beat - 14.f * hit;
            leftHandOffset[0] -= 4.f * back; rightHandOffset[0] += 4.f * back;
            creatureOffset[2] += height * (.09f * beat + .14f * hit);
            break;
        case Discharge: case Bristle:
            creatureRotation[1] += 9.f * beat;
            specialSquash = .15f * back - .11f * hit;
            tailRotation[2] += 19.f * beat;
            break;
        case HurlStone: case Toss: case Scatter: case Sow:
            rightHandOffset[2] += (gesture.poseGesture == HurlStone ? 9.f : 5.f) * back;
            rightHandOffset[1] -= 4.f * back - 7.f * hit;
            bodyRotation[2] += 24.f * back - (gesture.poseGesture == Scatter ? 48.f : 25.f) * hit;
            bodyRotation[0] += 16.f * back - 16.f * hit;
            if (gesture.poseGesture == HurlStone) leftHandOffset[2] += 7.f * back;
            break;
        case SlimeLanding:
            specialSquash = .32f * std::clamp(1.f - age / 235.f, 0.f, 1.f);
            break;
        case SlimeDrop: case LeapBody:
            specialSquash = .31f * back - .13f * hit;
            leftFootLift += 3.f * back; rightFootLift += 3.f * back;
            // Actual airtime comes from the server's jump, not a second visual translation.
            break;
        case Cry: case Call: case Breathe: case SpitGlob: case Gulp:
            headRotation[0] += (gesture.poseGesture == Cry || gesture.poseGesture == Call ? 36.f : 21.f) * back - 25.f * hit;
            bodyRotation[0] += 13.f * back - 16.f * hit;
            headOffset[1] += (gesture.poseGesture == Gulp ? 7.f : 3.f) * hit;
            if (gesture.poseGesture == Call) rightHandOffset[2] += 5.f * back;
            break;
        case Sprint: case Rush: case Stab:
            bodyRotation[0] += 22.f * back - 32.f * hit;
            leftFootSwing += 27.f * back; rightFootSwing -= 27.f * back;
            rightHandOffset[1] += 6.f * hit; tailRotation[0] -= 20.f * back;
            break;
        case CastDown: case tell::Plant: case Stamp: case Raise:
            leftHandOffset[2] += 6.f * back - 3.f * hit;
            rightHandOffset[2] += 8.f * back - 4.f * hit;
            bodyRotation[0] += 19.f * back - 29.f * hit;
            if (gesture.poseGesture == Stamp) { rightFootLift += 6.f * back; specialSquash = .16f * hit; }
            if (gesture.poseGesture == Raise) creatureOffset[2] += height * .14f * back;
            break;
        case Draw: case Channel: case DrainBody:
            leftHandOffset[1] += 5.f * back; rightHandOffset[1] -= 4.f * back - 7.f * hit;
            bodyRotation[2] += (gesture.poseGesture == Draw ? 38.f : 13.f) * back - 12.f * hit;
            headRotation[0] += 14.f * back; break;
        case Scoop:
            headRotation[0] -= 33.f * back - 44.f * hit;
            bodyRotation[0] -= 15.f * back - 17.f * hit; break;
        case Vanish:
            creatureRotation[2] += 42.f * back - 44.f * hit; specialSquash = .24f * back; break;
        case SweepBody:
            bodyRotation[2] += 55.f * back - 62.f * hit;
            headRotation[2] += 21.f * back - 18.f * hit;
            rightHandOffset[0] += 5.f * back; rightHandOffset[1] += 6.f * hit;
            break;
        default: break;
        }
        // The prop, mouth or leading limb determines the line of action on a shared rig.
        using namespace foe::arts;
        switch (gesture.poseArt) {
        case ShellBrace: case ShellRam:
            headOffset[1] -= 4.f*back; bodyRotation[0] -= 28.f*hit;
            rightFootSwing += 30.f*hit; leftFootSwing += 30.f*hit; break;
        case HornHook: case TuskHeave:
            headOffset[2] -= 3.f*back - 4.f*hit;
            headRotation[0] += -16.f*back + 32.f*hit; break;
        case TalonRake:
            rightFootLift += 5.f*back; leftFootLift += 3.f*back;
            rightFootSwing += 46.f*hit; leftFootSwing += 24.f*hit; break;
        case ForepawRake: case FossilRake: case Hamstring:
            rightHandOffset[2] += 6.f*back - 3.f*hit;
            bodyRotation[1] += 19.f*back - 27.f*hit; break;
        case PincerSnap:
            if(crab_strike::large(denActor)) {
                clawAim=true;
                // The authored lunge connects 110 ms after release.
                const float drive=strike*std::clamp((lead+400.f-age)/245.f,0.f,1.f);
                const float z=crab_strike::snapHeight(height)*11.2f/denActor.appearance.size[0];
                leftHandOffset+=(plasma::Vector<3,float>(-2.f,9.f,z)-leftHandPosition)*drive;
                rightHandOffset+=(plasma::Vector<3,float>(2.f,9.f,z)-rightHandPosition)*drive;
                leftHandOffset[0]-=3.f*back;
                rightHandOffset[0]+=3.f*back;
                break;
            }
            leftHandOffset[0] -= 6.f*back - 4.f*hit;
            rightHandOffset[0] += 6.f*back - 4.f*hit; break;
        case StingerBurst: case StingerThrust:
            tailRotation[0] += -65.f*back + 77.f*hit;
            bodyRotation[0] += -18.f*hit; break;
        case ClubSweep:
            rightHandOffset[2] += 8.f*back - 3.f*hit;
            leftHandOffset[1] += 4.f*hit; break;
        case FungalCough: case PollenScatter:
            specialSquash += .21f*back - .14f*hit; headRotation[0] += 16.f*beat; break;
        case Undertow: case GravityDrag: case Whirlpool:
            leftHandOffset[0] -= 5.f*back - 5.f*hit; rightHandOffset[0] += 5.f*back - 5.f*hit;
            bodyRotation[0] -= 29.f*hit; break;
        case ChainHaul: case NetThrow:
            rightHandOffset[0] += 5.f*back - 6.f*hit;
            bodyRotation[2] += 27.f*back - 36.f*hit; break;
        case SporeVigil: case SporeMines:
            bodyRotation[0] -= 27.f*hit; leftHandOffset[2] -= 4.f*hit; break;
        case ArrowRain:
            headRotation[0] += 27.f*back; leftHandOffset[2] += 8.f*back; break;
        case BubbleBloom: case InkCloud:
            specialSquash += .16f*back - .12f*hit;
            leftHandOffset[0] -= 3.f*hit; rightHandOffset[0] += 3.f*hit; break;
        default: break;
        }
        blendRate = (std::max)(blendRate, .035f);
    }
}
