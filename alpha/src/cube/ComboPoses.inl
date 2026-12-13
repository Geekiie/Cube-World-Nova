// The body of Animation.cpp's `case AnimationNovaCombo:` (Creature::AnimationState::addSprites): the
// strikes of CombatCombos.h's transition strings, its air strings and landing.
//
// 2.2.18 (the player: "holding the direction just feels like I'm swinging that way over and over, it doesn't
// feel fluid. Each attack is supposed to flow into the next one regardless of where I am in the string";
// "The great sword attacks are way too fast"). 2.2.17 drew each move from a fixed rest, so every swing
// began from the same place whatever came before, and a two-hander moved like a sword. Now:
// - Each ground strike is a path of the striking hand between two guards (CombatCombos.h Guard): its
//   direction from the shoulder (azimuth: 0 ahead, positive to the left; elevation: 0 level, 90 straight
//   up, above 90 behind the head) and its reach. The strike runs from its start guard (drawn back past
//   it by the weapon's cock) to its end guard, and the follow-through carries past the end and settles
//   back on it: the end guard is where the next strike starts.
// - The windup starts where the last strike actually left the hand (m_novaSwing: written every frame of
//   a strike, so a strike cut short by the next one hands over its real pose), and travels the natural
//   way to the new strike's start: over the head, down a side or straight back, whichever is shorter
//   without passing behind the back. A left sweep left the blade out at the left: a back attack drops
//   it to the left low guard and rises across; a wheel to the left carries it on over the head.
// - The blade trails the hand while it is cocked and whips past it at the end of the strike, its edge
//   leading along the swing (Alpha's own swings lead with the weapon's +y). The hand rotation is
//   computed from the blade and its edge and kept continuous from frame to frame (the engine blends the
//   angles linearly), so nothing spins or snaps.
// - Weight (CombatCombos.h Heft): a light weapon snaps (fast early, settling), a heavy one starts slowly,
//   accelerates through, cocks much further back, carries far past the end and drags the body round
//   after it (turn, lean, step); its windup, strike and follow-through are its own, longer clocks.
// - The body follows the hand: the torso coils toward the cocked side and unwinds, the figure leans
//   back with the weapon high behind and folds over it low in front, crouches for a low strike, steps
//   the way the strike travels.
// - The air strings and the landing keep 2.2.17's motions (below the strikes).
//
// Frames. The hands' frame: +x the creature's right, +y ahead, +z up, model units (11.2 to the
// creature's width; a hand rests about 6 out, 2 ahead, 3 below the middle). A hand's rotation (x, y, z)
// turns its weapon, whose blade runs along +z, by Rz(z) Ry(y) Rx(x). creatureRotation turns the whole
// figure (z: positive turns it to its left; y: positive leans it to its right; x: positive tips it
// back), bodyRotation the torso and the hands; creatureOffset moves it in blocks (x right, y ahead, z
// up), bodyOffset the torso in model units. A strike travelling right is the mirror of one travelling
// left; a fighter with a weapon or a fist in each hand makes it with the left hand.
{
    typedef plasma::Vector<3, float> NovaV3;
    const Creature::EntityData &nd = m_creature->m_entityData;
    const int nMove = nd.currentAbility;
    const float nA = (float)m_creature->anticipationTime();
    const float nS = (float)(std::max)(1, m_creature->strikeTime());
    const float nD = (float)(std::max)(1, m_creature->attackDuration());
    const float nT = (float)m_animationTime;
    if (!combo::isMove(nMove) || nT >= nD) {
        m_animation = AnimationNone;
        break;
    }
    if(combo::pairedDaggers(nd) && (nMove==combo::AirSlash || nMove==combo::AerialStrike || nMove==combo::AirLunge)) {
        // A compact right cut, left return and paired thrust. Keep the feet tucked.
        const bool left=nMove==combo::AerialStrike, pair=nMove==combo::AirLunge;
        const float side=left?-1.f:1.f;
        auto ramp=[](float x){x=std::clamp(x,0.f,1.f);return x*x*(3.f-2.f*x);};
        const float hit=ramp((nT-nA*.72f)/(nS*.75f));
        const float w=ramp(nT/(nA+1.f))*(1.f-ramp((nT-nA-nS)/(std::max)(1.f,nD-nA-nS)));
        const float arc=std::sin(hit*3.141593f);
        for(int hand:{-1,1}) {
            const bool active=pair || (left==(hand<0));
            const NovaV3 to=pair?NovaV3(hand*(5.f-2.5f*hit),-1.f+12.f*hit,2.f):
                active?NovaV3(hand*(7.f-11.f*hit),2.f+6.f*arc,5.f-6.f*hit):NovaV3(hand*6.f,1.f,2.f);
            auto &offset=hand>0?rightHandOffset:leftHandOffset;
            offset=(to-(hand>0?rightHandPosition:leftHandPosition))*w;
            (hand>0?rightHandRotation:leftHandRotation)=NovaV3(active?-76.f:-24.f,0.f,
                pair?hand*9.f:active?hand*(-57.f+123.f*hit):hand*21.f)*w;
        }
        bodyRotation[2]+=pair?0.f:side*(50.f*hit-24.f)*w;
        bodyRotation[0]-=(pair?20.f:9.f)*w;
        rightFootLift+=(left?2.f:4.f)*w;leftFootLift+=(left?4.f:2.f)*w;
        pairedStrike=true;blendRate=.10f;
        break;
    }
    if (combo::greatCut(nMove)) {
        // A knot stores the grip, the cutting plane, the hips and the planted
        // foot. Each outgoing tangent is reused by every legal next cut.
        struct Key { float x,y,z,rx,ry,rz,hip,lean,sink,step,advance; };
        struct Join { Key pose, velocity; }; // deltas per 100 base milliseconds
        const Join ready{{3,5,1,-24,10,10,-6,0,0,.15f,0},{}};
        const Join leftLow{{-5,4,.6f,-144,85,-6,35,-3,-1.5f,1,.19f},
                           {-1.7f,-2,-.4f,-23,3,-2,13,1,-.6f,.1f,-.07f}};
        const Join crown{{2,4,7,-12,22,3,-16,5,-.3f,-.87f,.13f},
                         {-.5f,-2,2,41,-14,-2,-2,6,.2f,-.15f,-.09f}};
        const Join rightLow{{4,7,.2f,-89,-35,-17,-12,-6,-2.3f,1.12f,.31f},
                            {3,-2,-.2f,-1,37,-28,-15,2,-.4f,-.2f,-.06f}};
        const Join outside{{-6,4,2,-147,93,3,37,0,-1,-.8f,.17f},
                           {-1.4f,-3,1,-21,5,4,18,3,.55f,-.32f,-.07f}};
        const Join rightHigh{{6,4,4,-31,67,0,-30,2,-.6f,.75f,.14f},
                             {1,-2,2,17,-14,-3,-13,3,.25f,.2f,-.08f}};
        Join start=ready, finish=leftLow;
        Key load{5,1,6,-4,47,5,-41,7,-1.25f,-.88f,-.13f};
        Key hit{0,9,1.8f,-90,61,-9,5,-4,-1.2f,.86f,.23f};
        switch(nMove) {
        case combo::GreatReturn:
            start=leftLow; finish=crown;
            load={-6,2,.7f,-155,88,0,43,-1,-2.1f,.90f,.06f};
            hit={0,9,1.8f,-90,50,9,-5,-2,-1.3f,-.62f,.26f};
            break;
        case combo::GreatBreaker:
            start=crown; finish=rightLow;
            load={0,1,10,38,-4,0,-9,13,.1f,-1,-.09f};
            hit={0,10,2,-84,-5,0,2,-8,-1.6f,.80f,.36f};
            break;
        case combo::GreatReap:
            start=rightLow; finish=outside;
            load={6,3,-.1f,-77,42,-44,-35,-3,-2.5f,1,.12f};
            hit={0,10,.2f,-90,92,-10,4,-3,-2.3f,-.5f,.26f};
            break;
        case combo::GreatWheel:
            start=outside; finish=outside;
            // The trailing blade stays out while the hips step round it.
            load={5,5,3,-31,94,9,-31,-2,-1.4f,.97f,.02f};
            hit={0,11,3,-90,83,-6,4,-2,-1,-.42f,.23f};
            break;
        case combo::GreatBackhand:
            start=outside; finish=rightHigh;
            load={-6,2,3,-160,95,6,46,3,-.8f,-1,.04f};
            hit={0,9,3,-90,81,11,-6,-3,-1.1f,.47f,.22f};
            break;
        case combo::GreatCascade:
            start=rightHigh;
            load={5,1,7,-5,33,-3,-46,6,-.85f,.94f,-.06f};
            hit={0,10,2,-90,52,-10,4,-4,-1.1f,1.12f,.26f};
            break;
        }
        const auto &move=*combo::find(nMove);
        const float wind=(float)move.a, half=.5f*move.s;
        const float t=nT<nA ? wind*nT/(std::max)(1.f,nA) :
            nT<=nA+nS ? wind+move.s*(nT-nA)/nS :
            wind+move.s+move.h*(nT-nA-nS)/(std::max)(1.f,nD-nA-nS);
        const float past=t-wind-move.s;
        auto smooth=[](float x){x=std::clamp(x,0.f,1.f);return x*x*(3-2*x);};
        auto tangent=[](float x,float y){return x*y>0 ? 2*x*y/(x+y) : 0.f;};
        auto curve=[](float a,float b,float da,float db,float span,float x) {
            const float u=x/span;
            return a+(b-a)*u*u*(3-2*u)+u*(1-u)*span*((1-u)*da-u*db);
        };
        auto channel=[&](float Key::*k,float lead) {
            const float a=start.pose.*k, b=load.*k, c=hit.*k, d=finish.pose.*k;
            const float entry=start.velocity.*k*.01f, exit=finish.velocity.*k*.01f;
            if (past>0) {
                // Coast briefly on release. Only a stopped chain settles to rest.
                const float coast=(float)combo::GreatCoastMs;
                const float x=(std::min)(past,coast);
                const float stopped=d+exit*x*(1.f-.5f*x/coast);
                return stopped+(ready.pose.*k-stopped)*smooth((past-coast)/(move.h-coast));
            }
            // Let hips and hands start the arc. The offset and its derivative
            // vanish at the joins so the pace of both neighbours agrees.
            const float pulse=sinf(3.14159265f*t/(wind+move.s));
            const float at=t+lead*pulse*pulse;
            const float v0=(b-a)/wind,v1=(c-b)/half,v2=(d-c)/half;
            const float coil=tangent(v0,v1),through=tangent(v1,v2);
            if(at<wind)return curve(a,b,entry,coil,wind,at);
            if(at<wind+half)return curve(b,c,coil,through,half,at-wind);
            return curve(c,d,through,exit,half,at-wind-half);
        };
        const NovaV3 hand(channel(&Key::x,10),channel(&Key::y,10),channel(&Key::z,10));
        const NovaV3 wrist(channel(&Key::rx,0),channel(&Key::ry,0),channel(&Key::rz,0));
        const float a=wrist[0]*.017453293f,b=wrist[1]*.017453293f,c=wrist[2]*.017453293f;
        const NovaV3 blade(cosf(a)*sinf(b)*cosf(c)+sinf(a)*sinf(c),
            cosf(a)*sinf(b)*sinf(c)-sinf(a)*cosf(c),cosf(a)*cosf(b));
        rightHandOffset=hand-rightHandPosition;
        leftHandOffset=hand-blade*2.15f-leftHandPosition;
        rightHandRotation=leftHandRotation=wrist;
        leftShoulderPosition[1]+=10.f;leftShoulderPosition[2]-=4.f;
        const float hip=channel(&Key::hip,29),step=channel(&Key::step,24);
        // Keep the full rotation on the visual root. Combat aim stays steerable.
        if(nMove==combo::GreatWheel) {
            const float u=std::clamp(t/(wind+half),0.f,1.f);
            creatureRotation[2]+=360*(smooth(u)+2.8f*u*u*(1-u)*(1-u)*(1-u));
        }
        creatureRotation[2]+=.3f*hip;bodyRotation[2]+=.7f*hip;
        headRotation[2]-=.74f*hip;bodyRotation[0]+=channel(&Key::lean,22);
        bodyOffset[2]+=channel(&Key::sink,23);
        creatureOffset[1]+=channel(&Key::advance,20);
        rightFootPosition[1]+=step*2.6f;leftFootPosition[1]-=step*2.6f;
        const float plant=2.5f*smooth(t/(wind*.78f))*(1-smooth((t-wind*.78f)/half));
        if(nMove==combo::GreatReturn || nMove==combo::GreatReap || nMove==combo::GreatWheel)
            leftFootLift+=plant;
        else rightFootLift+=plant;
        if(nMove==combo::GreatWheel)
            rightFootLift+=2.2f*smooth(t/92.f)*(1-smooth((t-92.f)/129.f));
        pairedStrike=true;blendRate=.105f;
        break;
    }
    if(combo::pairedWeapons(nd)) {
        dual_blades::Cut cut=dual_blades::Across;bool left=false,paired=true;
        const bool inAir=nMove==combo::AirSlash || nMove==combo::AerialStrike || nMove==combo::AirLunge;
        switch(nMove) {
        case combo::ArcRight: case combo::SweepRight:left=true;break;
        case combo::ArcLeft: case combo::SweepLeft: case combo::AirSlash:break;
        case combo::AerialStrike:cut=dual_blades::Wheel;left=true;break;
        case combo::AirLunge:cut=dual_blades::Diagonal;break;
        case combo::FallDiagRight:left=true;[[fallthrough]];
        case combo::FallDiagLeft:cut=dual_blades::Diagonal;break;
        case combo::FwdThrust: case combo::DashLunge:cut=dual_blades::Thrust;break;
        case combo::Eviscerate:cut=dual_blades::Thrust;left=true;break;
        case combo::HeavyChop: case combo::FwdChop:cut=dual_blades::Finish;left=true;break;
        case combo::SpinRight:left=true;[[fallthrough]];
        case combo::SpinLeft:cut=dual_blades::Wheel;break;
        case combo::DaggerFlurry: case combo::BladeFlurry:cut=dual_blades::Flurry;break;
        default:paired=false;break;
        }
        if(paired) {
            pairedStrike=true;
            const auto pose=dual_blades::sample(cut,left,nT,nA,nS,nD);
            leftHandOffset=pose.left.position-leftHandPosition;
            rightHandOffset=pose.right.position-rightHandPosition;
            leftHandRotation=pose.left.rotation;rightHandRotation=pose.right.rotation;
            bodyRotation[2]+=pose.torso;creatureRotation[2]+=pose.turn;
            if(inAir) {
                leftFootSwing=32.f;rightFootSwing=23.f;
                leftFootLift+=2.7f;rightFootLift+=2.1f;
            } else {
                (left?leftFootPosition:rightFootPosition)[1]+=2.f*pose.step;
                creatureOffset[1]+=.16f*pose.step;
            }
            blendRate=nT<nA?.065f:.14f;
            break;
        }
    }
    // The grip, by the weapons in hand.
    const int nKind = combo::familyOf(nd, nd.classType == ClassMage);
    const Item &nOff = nd.equipment.weaponLeft;
    const bool nOffWeapon = nOff.category == ItemCategoryWeapon;
    const bool nShield = nOffWeapon && nOff.id == WeaponShield;
    const bool nFists = nKind == combo::Unarmed;
    const bool nTwoHand = nKind == combo::TwoHand || nKind == combo::Longsword;
    // 2.2.222: the longsword is a katana: both hands on its hilt as in Alpha's own longsword sweeps, but
    // swung wide and snapped through by the wrists, not hauled round like a great weapon.
    const bool nKatana = nKind == combo::Longsword;
    const bool nTwin = nFists || (nOffWeapon && !nShield && !nTwoHand && nOff.id != WeaponTorch &&
                                  nOff.id != WeaponArrows && nOff.id != WeaponBow && nOff.id != WeaponCrossbow);
    const float nArm = nFists ? 0.8f : nTwoHand ? 0.88f : 1.f;    // the hands' reach (a long blade is held in)
    const float nWeight = nKind == combo::TwoHand ? 1.2f : (nFists || nKind == combo::Dagger) ? 0.85f : 1.f;
    const bool nAloft = !(nd.flags & ((1 << CreatureFlagOnGround) | (1 << CreatureFlagInWater)));
    const float nHeavy = combo::heftOf(combo::styleOf(nd)).heavy; // 0 light .. 1 heaviest
    const bool nLive = milliseconds > 0; // not an after-image

    auto unit = [](float v) { return v < 0.f ? 0.f : v > 1.f ? 1.f : v; };
    auto smooth = [&](float v) {
        v = unit(v);
        return v * v * (3.f - 2.f * v);
    };
    auto mixf = [](float a, float b, float k) { return a + (b - a) * k; };
    const bool windup = nT < nA, striking = !windup && nT < nA + nS;

    NovaV3 hitAt(5.f, 3.f, -2.f), hitTurn(0.f, 0.f, 0.f); // the striking hand's target
    int offMode = 0; // the other hand: 0 guard (or shield), 1 on the grip, 2 mirroring the strike
    float twist = 0.f, turn = 0.f, roll = 0.f, pitch = 0.f, bodyPitch = 0.f, crouch = 0.f;
    float shiftX = 0.f, shiftY = 0.f, rise = 0.f, headPitch = 0.f, headYaw = 0.f;
    float stance = 0.f, wide = 0.f, tuck = 0.f, trail = 0.f;
    float stride = 0.f; // patch 723: the stride, signed (+ the left foot ahead), carried from strike to strike
    float side = 1.f;
    bool leftLeads = true; // the stride's leading foot

    // 2.2.20: hand rotations blended as rotations (the ground strikes; see their hand rotation below).
    // novaAxesOf: the blade (+z) and edge (+y) of an Rz Ry Rx hand rotation; novaEulerNear: the Euler
    // angles of a blade and edge, the representation nearest a current rotation.
    bool novaDirect = false;
    float novaTurnShare = 0.f;
    NovaV3 novaCurZ, novaCurY, novaTargetZ, novaTargetY;
    auto novaAxesOf = [](const NovaV3 &r, NovaV3 &Z, NovaV3 &Y) {
        const float a = r[0] * 0.017453292f, b = r[1] * 0.017453292f, c = r[2] * 0.017453292f;
        const float ca = cosf(a), sa = sinf(a), cb = cosf(b), sb = sinf(b), cc = cosf(c), sc = sinf(c);
        Z = NovaV3(ca * sb * cc + sa * sc, ca * sb * sc - sa * cc, ca * cb);
        Y = NovaV3(sa * sb * cc - ca * sc, sa * sb * sc + ca * cc, sa * cb);
    };
    auto novaEulerNear = [](const NovaV3 &blade, const NovaV3 &edge, const NovaV3 &cur) {
        auto dot3 = [](const NovaV3 &u, const NovaV3 &v) { return u[0] * v[0] + u[1] * v[1] + u[2] * v[2]; };
        auto cross3 = [](const NovaV3 &u, const NovaV3 &v) {
            return NovaV3(u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]);
        };
        auto unit3 = [&](NovaV3 v, const NovaV3 &fallback) {
            const float l = sqrtf(dot3(v, v));
            return l > 1e-4f ? v * (1.f / l) : fallback;
        };
        const NovaV3 Z = unit3(blade, NovaV3(0.f, 0.f, 1.f));
        const NovaV3 Y = unit3(edge - Z * dot3(edge, Z), unit3(cross3(NovaV3(0.f, 0.f, 1.f), Z), NovaV3(1.f, 0.f, 0.f)));
        const NovaV3 X = cross3(Y, Z);
        const float sb = (std::max)(-1.f, (std::min)(1.f, -X[2]));
        float a, b = asinf(sb), c;
        if (fabsf(sb) > 0.9995f) {
            a = 0.f;
            c = atan2f(-Y[0], Y[1]);
        } else {
            a = atan2f(Y[2], Z[2]);
            c = atan2f(X[1], X[0]);
        }
        a /= 0.017453292f, b /= 0.017453292f, c /= 0.017453292f;
        auto wrapNear = [](float v, float to) {
            while (v - to > 180.f)
                v -= 360.f;
            while (v - to < -180.f)
                v += 360.f;
            return v;
        };
        const NovaV3 one(wrapNear(a, cur[0]), wrapNear(b, cur[1]), wrapNear(c, cur[2]));
        const NovaV3 two(wrapNear(a + 180.f, cur[0]), wrapNear(180.f - b, cur[1]), wrapNear(c + 180.f, cur[2]));
        const float d1 = fabsf(one[0] - cur[0]) + fabsf(one[1] - cur[1]) + fabsf(one[2] - cur[2]);
        const float d2 = fabsf(two[0] - cur[0]) + fabsf(two[1] - cur[1]) + fabsf(two[2] - cur[2]);
        return d1 <= d2 ? one : two;
    };

    // The strikes of the strings (and the dash attacks): their paths between the guards.
    enum NovaPath { PathNone, PathArc, PathThrust, PathSpin, PathSlam, PathLaunch };
    struct NovaSpec {
        int path;
        float az0, el0, r0, az1, el1, r1; // start and end guard: azimuth, elevation (degrees), reach
        float crouch, turn;               // an extra crouch at the strike, an extra turn of the figure
    };
    NovaSpec spec = {PathNone, 0, 0, 0, 0, 0, 0, 0, 0};
    switch (nMove) {
    case combo::ArcLeft: case combo::SweepLeft: spec = {PathArc, -110, 8, 7.4f, 100, 4, 7.4f, 0, 0}; break;
    case combo::ArcRight: case combo::SweepRight: spec = {PathArc, -110, 8, 7.4f, 100, 4, 7.4f, 0, 0}; side = -1.f; break;
    case combo::ArcLeftLow: spec = {PathArc, -105, -42, 7.2f, 100, -46, 7.2f, -0.9f, 0}; break;
    case combo::ArcRightLow: spec = {PathArc, -105, -42, 7.2f, 100, -46, 7.2f, -0.9f, 0}; side = -1.f; break;
    case combo::FallDiagLeft: spec = {PathArc, -72, 62, 7.2f, 88, -42, 7.2f, -0.3f, 0}; break;
    case combo::FallDiagRight: spec = {PathArc, -72, 62, 7.2f, 88, -42, 7.2f, -0.3f, 0}; side = -1.f; break;
    case combo::RiseDiagLeft: spec = {PathArc, -88, -48, 7.f, 72, 68, 7.f, 0, 0}; break;
    case combo::RiseDiagRight: spec = {PathArc, -88, -48, 7.f, 72, 68, 7.f, 0, 0}; side = -1.f; break;
    case combo::CrescentLeft: spec = {PathArc, -115, -55, 7.4f, 95, 85, 7.4f, 0, 55}; break;
    case combo::CrescentRight: spec = {PathArc, -115, -55, 7.4f, 95, 85, 7.4f, 0, 55}; side = -1.f; break;
    case combo::RiseCut: spec = {PathArc, -4, -62, 7.f, 0, 112, 7.f, 0, 0}; break;
    case combo::FwdChop: spec = {PathArc, 0, 128, 7.f, 0, -48, 7.2f, -0.5f, 0}; break;
    case combo::HeavyChop: spec = {PathArc, 0, 145, 7.4f, 0, -60, 7.6f, -1.2f, 0}; break;
    case combo::FwdSlam: spec = {PathSlam, 0, 145, 7.4f, 0, -62, 7.6f, -1.6f, 0}; break;
    case combo::Launcher: spec = {PathLaunch, -6, -74, 7.2f, 0, 100, 7.4f, 0, 0}; break;
    case combo::FwdThrust: case combo::DashLunge: spec = {PathThrust, -24, -6, 3.2f, -4, 6, 10.4f, 0, 0}; break;
    case combo::SpinLeft: spec = {PathSpin, -95, 4, 7.8f, -95, 4, 7.8f, -0.6f, 0}; break;
    case combo::SpinRight: spec = {PathSpin, -95, 4, 7.8f, -95, 4, 7.8f, -0.6f, 0}; side = -1.f; break;
    default: break;
    }

    if (spec.path != PathNone) {
        // --- A ground strike -------------------------------------------------------------------------
        const float nPi = 3.14159265f, nRad = 0.017453292f;
        auto dirOf = [&](float az, float el) {
            const float a = az * nRad, e = el * nRad;
            return NovaV3(-sinf(a) * cosf(e), cosf(a) * cosf(e), sinf(e));
        };
        auto dotv = [](const NovaV3 &a, const NovaV3 &b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; };
        auto crossv = [](const NovaV3 &a, const NovaV3 &b) {
            return NovaV3(a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]);
        };
        auto normal = [&](NovaV3 v, const NovaV3 &fallback) {
            const float l = sqrtf(dotv(v, v));
            return l > 1e-4f ? v * (1.f / l) : fallback;
        };
        // A blend of two directions that never passes through nothing (opposite ones swing over the top).
        auto turnTo = [&](const NovaV3 &a, const NovaV3 &b, float k) {
            NovaV3 v = a * (1.f - k) + b * k;
            if (dotv(v, v) < 0.04f)
                v = v + NovaV3(0.f, 0.f, 0.6f * sinf(nPi * k));
            return normal(v, b);
        };
        const float s = side; // the mirror: azimuths negated
        const bool leftHand = s < 0.f && nTwin;
        const float px = (nKatana ? 1.4f : nTwoHand ? 0.9f : 2.2f) * (leftHand ? -1.f : 1.f), py = 0.5f, pz = 3.f;
        const float reachScale = (nFists ? 0.82f : nKind == combo::Dagger ? 0.9f : nKatana ? 0.98f : nTwoHand ? 0.92f : 1.f);
        const float az0 = spec.az0 * s, az1 = spec.az1 * s;
        const float el0 = spec.el0, el1 = spec.el1;
        const float r0 = spec.r0 * reachScale, r1 = spec.r1 * reachScale;
        // The strike's direction in (azimuth, elevation): which way it travels.
        float dAz = az1 - az0, dEl = el1 - el0;
        if (spec.path == PathSpin)
            dAz = 100.f * s, dEl = 0.f; // the hand rides out at the side while the figure turns
        const float dLen = sqrtf(dAz * dAz + dEl * dEl);
        const bool radial = spec.path == PathThrust || dLen < 1.f;
        const float ux = radial ? 0.f : dAz / dLen, uy = radial ? 0.f : dEl / dLen;
        const float travel = dAz > 20.f ? 1.f : dAz < -20.f ? -1.f : 0.f; // + travels to the left
        // Weight: how far it cocks past the start, carries past the end, trails and whips the blade.
        // 2.2.20 (the player: "The 2 handed sword swings look a bit wonky"): a weapon held in both hands (the
        // great weapons and the longsword) is not flicked by the wrists. 2.2.18 cocked a greatsword 40
        // degrees past its start and trailed the blade 48 degrees behind the hands, so at the cock of a
        // sweep the blade pointed straight back across the spine and the hands sat behind the hip; it now
        // cocks 28, carries 26, trails 17 and barely whips: the weight shows in the hang of the windup,
        // the slow start of the strike and the body dragged round after it (unchanged).
        // 2.2.222: a katana cocks short, trails its blade behind the hands and whips it through (a draw cut).
        const float cock = nKatana ? 18.f : nTwoHand ? 16.f + 14.f * nHeavy : 14.f + 30.f * nHeavy;
        const float carry = nKatana ? 18.f : nTwoHand ? 12.f + 16.f * nHeavy : 10.f + 30.f * nHeavy;
        const float lag = nKatana ? 26.f : nTwoHand ? 12.f + 6.f * nHeavy : 30.f + 22.f * nHeavy;
        const float whip = nKatana ? 14.f : nTwoHand ? 6.f : 16.f - 6.f * nHeavy;
        const float cAz = az0 - ux * cock;
        // A two-handed overhead cock stops with the blade over the shoulders, not hanging down the back.
        const float cEl = nTwoHand ? (std::min)(158.f, el0 - uy * cock) : el0 - uy * cock;
        const float cR = radial ? r0 - 0.5f * (1.f + nHeavy) : r0;

        // The blade's direction and its edge (leading along the swing) at a hand point of the strike.
        auto bladeAt = [&](float az, float el, float lead) {
            if (radial)
                return dirOf(az * 0.35f, el * 0.5f + 2.f);
            return dirOf(az + ux * lead, el + uy * lead);
        };
        auto edgeAt = [&](float az, float el, float lead, const NovaV3 &blade) {
            NovaV3 t;
            if (radial)
                t = crossv(NovaV3(0.f, 0.f, 1.f), blade); // a thrust: the flat level, the edges to the sides
            else
                t = dirOf(az + ux * (lead + 4.f), el + uy * (lead + 4.f)) - dirOf(az + ux * (lead - 4.f), el + uy * (lead - 4.f));
            t = t - blade * dotv(t, blade);
            return normal(t, normal(crossv(NovaV3(0.f, 0.f, 1.f), blade), NovaV3(1.f, 0.f, 0.f)));
        };

        // Where the windup begins: where the last strike left the hand, if that was a moment ago (it eases
        // toward the ready guard the longer the hand has rested).
        Creature::AnimationState::NovaSwing &mem = m_novaSwing;
        const float restAz = -30.f, restEl = -25.f, restR = 6.f;
        const NovaV3 restBlade = dirOf(-10.f, 20.f), restEdge(0.f, 0.f, 1.f);
        if (nLive && (nMove != mem.move || nT + 1.f < (float)mem.time)) {
            const float k = expf(-(float)mem.sinceMs / 140.f);
            mem.fromAz = mixf(restAz, mem.az, k);
            mem.fromEl = mixf(restEl, mem.el, k);
            mem.fromReach = mixf(restR, mem.reach, k);
            mem.fromBlade = turnTo(restBlade, mem.blade, k);
            mem.fromEdge = turnTo(restEdge, mem.edge, k);
            // Patch 723: and the step the last strike left the figure in (eased out over this windup below).
            mem.fromShiftX = mem.shiftX * k;
            mem.fromShiftY = mem.shiftY * k;
            mem.fromStride = mem.stride * k;
            mem.fromWide = mem.wide * k;
            for (int i = 0; i < 9; ++i)
                mem.fromBody[i] = mem.body[i] * k; // patch 729
            mem.move = nMove;
        }
        // The windup's route to the cocked start: the representation of that direction (straight, or
        // over the top: azimuth + 180 and elevation 180 - e) nearest the hand, never behind the back.
        float wAz = cAz, wEl = cEl;
        {
            float best = 1e9f;
            for (int flip = 0; flip < 3; ++flip) {
                const float baseAz = flip == 0 ? cAz : flip == 1 ? cAz + 180.f : cAz - 180.f;
                const float baseEl = flip == 0 ? cEl : 180.f - cEl;
                for (int wrap = -1; wrap <= 1; ++wrap) {
                    const float caz = baseAz + 360.f * (float)wrap, cel = baseEl;
                    const float midAz = 0.5f * (mem.fromAz + caz), midEl = 0.5f * (mem.fromEl + cel);
                    const NovaV3 mid = dirOf(midAz, midEl);
                    float cost = fabsf(cel - mem.fromEl) +
                                 fabsf(caz - mem.fromAz) * (std::max)(0.3f, fabsf(cosf(midEl * nRad)));
                    if (mid[1] < -0.25f && mid[2] < 0.55f)
                        cost += 120.f; // the hand would pass behind the back
                    if (cost < best) {
                        best = cost;
                        wAz = caz;
                        wEl = cel;
                    }
                }
            }
        }

        // The clocks: q over the windup (a heavy weapon reaches its cock early and hangs there a moment),
        // p over the strike (light: fast early; heavy: slow start, accelerating through), f over the
        // follow-through (carry past the end, then back onto the end guard).
        const float q = nA > 0.f ? smooth(nT / (nA * (1.f - 0.18f * nHeavy))) : 1.f;
        const float t = unit((nT - nA) / (nS * 0.9f));
        const float p = mixf(1.f - (1.f - t) * (1.f - t), powf(t, 1.8f), nHeavy);
        const float f = unit((nT - nA - nS) / (std::max)(1.f, nD - nA - nS));
        const float carryK = f < 0.3f ? smooth(f / 0.3f) : 1.f - smooth((f - 0.3f) / 0.7f);
        float az, el, r;
        NovaV3 blade, edge;
        if (windup) {
            az = mixf(mem.fromAz, wAz, q);
            el = mixf(mem.fromEl, wEl, q);
            r = mixf(mem.fromReach, cR, q);
            const NovaV3 cockBlade = bladeAt(cAz, cEl, -lag);
            blade = turnTo(mem.fromBlade, cockBlade, smooth(q * 1.15f));
            edge = turnTo(mem.fromEdge, edgeAt(cAz, cEl, -lag, cockBlade), smooth(q * 1.15f));
        } else {
            float lead;
            if (striking) {
                az = mixf(cAz, az1, p);
                el = mixf(cEl, el1, p);
                r = mixf(cR, r1, radial ? smooth(t * 1.2f) : p);
                lead = mixf(-lag, whip, powf(smooth(t), 1.f + nHeavy));
            } else {
                az = az1 + ux * carry * carryK;
                el = el1 + uy * carry * carryK;
                r = r1 + (radial ? 0.5f * carryK : 0.f) - (radial ? 0.6f * f : 0.f);
                lead = whip * (1.f - 0.6f * f);
            }
            blade = bladeAt(az, el, lead);
            edge = edgeAt(az, el, lead, blade);
        }
        // Patch 723: a turning sweep's hand is no longer set back on its side guard at the first frame of
        // the strike (it sat a whole cock behind it at the end of the windup, and jumped): it comes
        // forward from the cock to the guard as the figure turns, like any strike.
        const NovaV3 hand = dirOf(az, el);
        if (nTwoHand) {
            // 2.2.20: both hands on one hilt stay before the body. The blade follows the whole path (its
            // direction above), but the hands ride a smaller circle nearer the chest and do not swing round
            // behind the hips or the head: the part of the path behind the shoulders is squashed toward the
            // front (continuously, so the hands never jump) and the grip sits 0.8 as far out. The body's
            // coil below still follows the whole path.
            NovaV3 grip = hand;
            if (grip[1] < 0.25f)
                grip[1] = 0.25f + (grip[1] - 0.25f) * 0.35f;
            if (grip[2] > 0.8f)
                grip[2] = 0.8f + (grip[2] - 0.8f) * 0.5f;
            grip = normal(grip, hand);
            hitAt = NovaV3(px, py, pz) + grip * (r * (nKatana ? 0.9f : 0.8f));
        } else {
            hitAt = NovaV3(px, py, pz) + hand * r;
        }
        if (nLive) {
            mem.az = az;
            mem.el = el;
            mem.reach = r;
            mem.blade = blade;
            mem.edge = edge;
            mem.time = (int)nT;
            mem.sinceMs = 0;
        }

        // The hand's rotation from the blade (+z) and its edge (+y), as Rz Ry Rx, the representation
        // nearest the hand's rotation now (both Euler branches, each angle by whole turns).
        // 2.2.20: blended as a rotation, not as three angles. The engine eases the hand's Euler angles
        // linearly toward the target, and a level sweep (blade and edge both level) sits exactly on the
        // Euler lock, where the decomposition's angles leap while the rotation hardly moves; the linear
        // blend then swept the wrist through unrelated rotations (the odd wrist turns of the greatsword's
        // sweeps). Now this frame's rotation is the hand's current one turned toward the target by the
        // frame's blend share (blade and edge), decomposed, and written to the hand directly (bottom of
        // this file), so the engine's own blend has nothing left to do and only real rotations are drawn.
        novaDirect = true;
        {
            const NovaV3 &cur = leftHand ? m_leftHandRotation : m_rightHandRotation;
            NovaV3 Z = blade, Y = edge;
            novaAxesOf(cur, novaCurZ, novaCurY);
            novaTurnShare = 0.f;
            blend(novaTurnShare, 1.f, milliseconds, windup ? 0.06f : striking ? 0.16f : 0.05f);
            novaTargetZ = Z;
            novaTargetY = normal(Y - Z * dotv(Y, Z), normal(crossv(NovaV3(0.f, 0.f, 1.f), Z), NovaV3(1.f, 0.f, 0.f)));
            Z = turnTo(novaCurZ, novaTargetZ, novaTurnShare);
            Y = turnTo(novaCurY, novaTargetY, novaTurnShare);
            hitTurn = novaEulerNear(Z, Y, cur);
        }

        // The body follows the hand: coil and unwind, lean back under a high weapon and fold over a low
        // one, crouch for a low strike, look along it.
        const float horiz = sqrtf(hand[0] * hand[0] + hand[1] * hand[1]);
        const float effAz = horiz > 0.05f ? atan2f(-hand[0], hand[1]) / nRad : 0.f;
        const float e = asinf((std::max)(-1.f, (std::min)(1.f, hand[2]))) / nRad;
        const float heavyBody = 1.f + 0.25f * nHeavy;
        twist = (std::max)(-46.f, (std::min)(46.f, 0.36f * effAz)) * (std::min)(1.f, horiz * 1.4f) * heavyBody * nWeight;
        turn = 0.10f * effAz * horiz;
        roll = -0.05f * effAz * horiz;
        pitch = (std::max)(-13.f, (std::min)(12.f, 0.10f * (e - 10.f) + (hand[1] < 0.f ? 5.f * hand[2] : 0.f))) * heavyBody;
        bodyPitch = (std::max)(-9.f, (std::min)(9.f, 0.06f * (e - 10.f)));
        crouch = e < -15.f ? (e + 15.f) * 0.03f * heavyBody : 0.f;
        headYaw = 0.2f * effAz * horiz;
        headPitch = -0.06f * e;
        // The strike's own progress (0 in the windup, 1 once struck).
        const float prog = windup ? 0.f : striking ? p : 1.f;
        if (travel != 0.f) {
            shiftX = -0.3f * travel * prog * (1.f + 0.5f * nHeavy);
            leftLeads = travel > 0.f;
        } else if (dEl < -40.f || radial) {
            shiftY = 0.32f * prog * (1.f + 0.4f * nHeavy); // a chop or a thrust steps in
            leftLeads = radial ? s < 0.f : s > 0.f;
        } else if (dEl > 40.f) {
            shiftY = -0.1f * prog; // a rising strike draws back a little
        }
        stance = prog;
        crouch += spec.crouch * (windup ? 0.6f * q : striking ? 0.6f + 0.4f * p : 1.f - 0.5f * f);
        // A heavy weapon carries the body on after it: more turn and lean, held through the follow-through.
        turn += travel * nHeavy * 14.f * carryK;
        roll -= travel * nHeavy * 5.f * carryK;
        if (dEl < -40.f && !radial)
            pitch -= nHeavy * 6.f * carryK; // a heavy chop drags the figure over it
        turn += spec.turn * travel * (windup ? -0.3f * q : striking ? mixf(-0.3f, 1.f, p) : 1.f - f);

        switch (spec.path) {
        case PathSpin: {
            // The turning sweep: the whole figure turns once round the way it travels (380 degrees), the
            // blade out at the side.
            const float spin = windup ? -20.f * q : striking ? mixf(-20.f, 380.f, smooth(t)) : 360.f;
            turn = spin * s + (windup ? 0.f : travel * nHeavy * 10.f * carryK);
            twist = (windup ? -30.f * q : 15.f) * s * nWeight;
            crouch = -0.6f - 0.4f * prog;
            stance = prog;
            break;
        }
        case PathSlam: {
            // The forward finisher: a hop with the weapon raised high behind the head, then down with the
            // whole body into the ground in front, landing deep and wide.
            const float hop = unit(nT / (nA + 0.35f * nS));
            const float arc = sinf(nPi * hop);
            rise = (0.6f - 0.2f * nHeavy) * arc;
            tuck = 0.7f * arc;
            wide = windup ? 0.f : 1.f - 0.5f * f;
            break;
        }
        case PathLaunch: {
            // The back finisher of a back-held string: a deep crouch, then the full upward swing as the
            // body springs off the ground.
            const float spring = windup ? 0.f : sinf(nPi * unit((nT - nA) / (nS * 1.4f)));
            rise = 0.5f * spring;
            tuck = 0.5f * spring;
            crouch += windup ? -0.8f * q : 0.f;
            break;
        }
        default:
            if (spec.crouch < -0.8f)
                wide = windup ? 0.5f * q : 1.f - 0.5f * f; // the low sweep and the heavy chop: a wide stance
            break;
        }

        // Patch 729: a great weapon's body carries over from the strike before. Each strike's turn, lean,
        // crouch and coil were its own from the windup's first frame, so the figure snapped from the last
        // strike's follow-through (turned and dragged after the blade) to the new windup's stance in a
        // frame or two: the hitch between swings. Over the windup the body now eases from where the last
        // strike left it into this strike's own pose (the turn the shorter way round).
        if (nKind == combo::TwoHand) {
            float *own[9] = {&twist, &turn, &roll, &pitch, &bodyPitch, &crouch, &rise, &headYaw, &headPitch};
            if (windup) {
                const float keep = 1.f - q;
                for (int i = 0; i < 9; ++i) {
                    float from = mem.fromBody[i];
                    if (i == 1 || i == 7) {
                        while (from - *own[i] > 180.f) from -= 360.f;
                        while (from - *own[i] < -180.f) from += 360.f;
                    }
                    *own[i] = mixf(*own[i], from, keep);
                }
            }
            if (nLive)
                for (int i = 0; i < 9; ++i)
                    mem.body[i] = *own[i];
        } else if (nLive) {
            for (int i = 0; i < 9; ++i)
                mem.body[i] = 0.f;
        }

        // The other hand: both on the hilt of a two-hander; a twin weapon or fist mirrors the heavy blows
        // (the chops, slam and launcher); a shield stays up; a free hand keeps a guard.
        const bool heavyBlow = spec.path == PathSlam || spec.path == PathLaunch || nMove == combo::FwdChop ||
                               nMove == combo::HeavyChop;
        offMode = nTwoHand || (!nShield && !nTwin && (spec.path == PathSlam || spec.path == PathLaunch)) ? 1
                : nTwin && heavyBlow ? 2 : 0;
        // Patch 723 (the player: "the current one's animations jitter around between attacks because they don't
        // link right"): every strike began its windup with the figure back on its mark and its feet
        // together, so the step, the lean to a side and the stride of the strike before snapped away in a
        // frame or two and the figure hopped between blows. The step the last strike left it in (written
        // below every frame, like the hand point) now eases out over this windup while the weapon is drawn
        // back, and the new strike's own step grows from there.
        {
            const float ease = windup ? 1.f - q : 0.f;
            // The feet (which the engine does not blend) come together again over the end of a
            // follow-through that nothing cuts, not in the frame the move ends.
            const float settle = windup || striking ? 1.f : 1.f - smooth((f - 0.55f) / 0.45f);
            stride = (leftLeads ? 1.f : -1.f) * stance * settle + mem.fromStride * ease;
            stride = (std::max)(-1.f, (std::min)(1.f, stride));
            shiftX += mem.fromShiftX * ease;
            shiftY += mem.fromShiftY * ease;
            wide = (std::min)(1.f, wide * settle + mem.fromWide * ease);
            if (nLive) {
                mem.shiftX = shiftX;
                mem.shiftY = shiftY;
                mem.stride = stride;
                mem.wide = wide;
            }
        }
        blendRate = windup ? 0.06f : striking ? 0.16f : 0.05f;
    } else {
        // --- The air strings and the landing (2.2.17's motions) --------------------------------------
        enum NovaMotion { MoAirCut, MoSpin, MoDive, MoFlip, MoLand };
        NovaMotion nMotion = MoLand;
        bool nAir = false;
        switch (nMove) {
        case combo::AirSlash: nMotion = MoAirCut; break;
        case combo::AirDive: nMotion = MoDive; break;
        case combo::AirLunge: nMotion = MoDive; break; // 2.2.20: the dive's motion, cut in the air
        case combo::AirRise: nMotion = MoFlip; break;
        case combo::AirSpinLeft: nMotion = MoSpin; nAir = true; break;
        case combo::AirSpinRight: nMotion = MoSpin; nAir = true; side = -1.f; break;
        default: nMotion = MoLand; break;
        }
        if (nLive) {
            m_novaSwing.move = nMove; // the hand point goes stale: the next strike starts from the guard
            m_novaSwing.shiftX = m_novaSwing.shiftY = m_novaSwing.stride = m_novaSwing.wide = 0.f;
            for (float &v : m_novaSwing.body)
                v = 0.f; // patch 729
        }
        // The clocks: coil 0..1 over the windup, hit 0..1 over most of the strike, settle 0..1 over the
        // follow-through; u runs from 0 (rest) to -1 (coiled), through the strike to +1 (struck), and eases
        // back a little as the follow-through settles. by(coiled, struck) gives a body value along u.
        float coil = nA > 0.f ? smooth(nT / nA) : 1.f;
        const bool nPlunge = nMove == combo::AirDive; // 2.2.20: the forward air cut (AirLunge) does not plunge
        if (nMotion == MoDive && nPlunge && windup && nAloft)
            coil = 1.f; // the dive holds its windup while it falls (CombatCombos.h drive)
        const float hit = smooth((nT - nA) / (nS * 0.85f));
        const float settle = smooth((nT - nA - nS) / (std::max)(1.f, nD - nA - nS));
        const float u = windup ? -coil : striking ? -1.f + 2.f * hit : 1.f - 0.35f * settle;
        auto by = [&](float coiled, float struck) { return u < 0.f ? -u * coiled : u * struck; };
        // A flat (horizontal) hand on its arc, and an upright one on its arm's circle about the shoulder.
        auto flat = [&](float yaw, float z, float radius, float blade, float tilt) {
            const float r = yaw * 0.017453292f;
            hitAt = NovaV3(-radius * sinf(r), radius * cosf(r), z);
            hitTurn = NovaV3(tilt - 90.f, 0.f, blade);
        };
        auto upright = [&](float arm, float blade, float heading, float px, float pz, float length) {
            const float a = arm * 0.017453292f, h = heading * 0.017453292f;
            hitAt = NovaV3(px - length * sinf(a) * sinf(h), length * sinf(a) * cosf(h), pz + length * cosf(a));
            hitTurn = NovaV3(0.f, blade, 90.f + heading);
        };
        switch (nMotion) {
        case MoSpin: {
            // The aerial spin: the blade held far out on the right while the whole figure turns once round
            // to the left, tucked. Mirrored: once round right.
            float yaw, height;
            if (windup) {
                yaw = mixf(-35.f, -95.f, coil);
                height = mixf(-1.f, 0.5f, coil);
                turn = -20.f * coil;
            } else if (striking) {
                yaw = -95.f + 50.f * hit;
                height = 0.5f;
                turn = -20.f + 380.f * hit;
            } else {
                yaw = -45.f + 10.f * settle;
                height = mixf(0.5f, -1.f, 0.5f * settle);
                turn = 360.f;
            }
            flat(yaw, height, 7.8f * nArm, yaw - (windup ? 20.f * coil : 10.f), nAir ? -6.f : 0.f);
            twist = by(-30.f, 15.f) * nWeight;
            roll = by(3.f, -6.f);
            pitch = by(-5.f, -10.f);
            tuck = 1.f;
            offMode = nTwoHand ? 1 : 0;
            break;
        }
        case MoAirCut: {
            // The neutral air slash: a falling diagonal from high on the right to low on the left, the legs
            // drawn up.
            float yaw, z, tilt, blade;
            if (windup) {
                yaw = mixf(-35.f, -105.f, coil);
                z = mixf(1.f, 7.f, coil);
                tilt = 30.f * coil;
                blade = yaw - 30.f * coil;
            } else if (striking) {
                yaw = mixf(-105.f, 75.f, hit);
                z = mixf(7.f, -3.f, hit);
                tilt = mixf(30.f, -35.f, hit);
                blade = yaw - 25.f * (1.f - hit) + 10.f * hit;
            } else {
                yaw = 75.f - 15.f * settle;
                z = -3.f + 2.f * settle;
                tilt = -35.f + 15.f * settle;
                blade = yaw + 10.f;
            }
            flat(yaw, z, 7.5f * nArm, blade, tilt);
            twist = by(-35.f, 35.f) * nWeight;
            turn = by(-10.f, 18.f);
            roll = by(4.f, -8.f);
            pitch = by(-6.f, -14.f);
            tuck = 1.f;
            offMode = nTwoHand ? 1 : 0;
            break;
        }
        case MoDive: {
            // The forward air plunge: pitched head-first with the blade pointing down ahead in both hands
            // and the legs trailing while it falls; driven into the ground on landing, deep and wide.
            float arm, blade;
            if (!nPlunge) {
                // 2.2.20: the forward air cut (AirLunge): the weapon raised high in front, then cut down
                // ahead through the foe, edge first, the body pitched a little over it; no landing crouch.
                if (windup) {
                    arm = mixf(90.f, 35.f, coil);
                    blade = mixf(80.f, 20.f, coil);
                    pitch = -8.f * coil;
                } else if (striking) {
                    arm = mixf(35.f, 125.f, hit);
                    blade = mixf(20.f, 150.f, hit);
                    pitch = mixf(-8.f, -24.f, hit);
                } else {
                    arm = 125.f - 15.f * settle;
                    blade = 150.f - 20.f * settle;
                    pitch = -24.f + 12.f * settle;
                }
                upright(arm, blade, 0.f, nTwin && !nTwoHand ? 2.f : 1.f, 2.5f, 7.f * nArm);
                hitTurn = NovaV3(-blade, 0.f, 0.f); // Rx: the blade in the plane of the cut, its edge leading
                twist = by(-12.f, 10.f) * nWeight;
                tuck = 0.6f;
                offMode = nShield ? 0 : nTwoHand ? 1 : nTwin ? 2 : 0;
                break;
            }
            if (windup) {
                arm = mixf(130.f, 148.f, coil);
                blade = mixf(140.f, 168.f, coil);
                pitch = -40.f * coil;
                trail = coil;
            } else if (striking) {
                arm = 155.f;
                blade = 178.f;
                pitch = mixf(-40.f, -12.f, hit);
                crouch = -2.2f * hit;
                wide = hit;
                trail = 1.f - hit;
            } else {
                arm = 150.f;
                blade = 170.f;
                pitch = -12.f + 8.f * settle;
                crouch = -2.2f + 1.2f * settle;
                wide = 1.f;
            }
            upright(arm, blade, 0.f, nTwin && !nTwoHand ? 2.f : 1.f, 2.5f, 7.f * nArm);
            headPitch = 15.f * (windup ? coil : 1.f - hit);
            offMode = nShield ? 0 : nTwin ? 2 : 1;
            break;
        }
        case MoFlip: {
            // The back air move: a backflip (the whole figure tips back once round) with the blade held out
            // ahead, so it cuts a rising circle up through the foe in front; tucked.
            const float flip = windup ? 0.f : striking ? smooth((nT - nA) / nS) : 1.f;
            const float arm = windup ? 150.f : mixf(150.f, 25.f, flip) + (striking ? 0.f : 20.f * settle);
            const float blade = windup ? 160.f : mixf(160.f, 5.f, flip) + (striking ? 0.f : 20.f * settle);
            upright(arm, blade, 0.f, nTwin && !nTwoHand ? 2.f : 1.5f, 3.f, 7.f * nArm);
            pitch = 360.f * flip;
            tuck = windup ? coil : striking ? 1.f : 1.f - settle;
            offMode = nTwoHand ? 1 : nTwin ? 2 : 0;
            break;
        }
        case MoLand:
        default: {
            // The landing of an air string: down into a crouch, weapon low ahead, and up again.
            const float k = 1.f - smooth(nT / nD);
            upright(140.f, 155.f, 0.f, nTwoHand ? 1.2f : 2.5f, 2.5f, 6.5f * nArm);
            crouch = -2.f * k;
            pitch = -8.f * k;
            bodyPitch = -6.f * k;
            wide = k;
            offMode = nTwoHand ? 1 : 0;
            break;
        }
        }
        // The mirror (travelling right).
        if (side < 0.f) {
            hitAt[0] = -hitAt[0];
            hitTurn[1] = -hitTurn[1];
            hitTurn[2] = -hitTurn[2];
            twist = -twist;
            turn = -turn;
            roll = -roll;
            headYaw = -headYaw;
        }
        // Patch 723: an air cut began from one fixed pose whatever came before it, so the hands leapt
        // across the body between the cuts of an air string. Its windup now starts from where the last
        // air cut (a moment ago) left the hands and eases onto its own path.
        {
            Creature::AnimationState::NovaSwing &air = m_novaSwing;
            if (nLive && (nMove != air.airMove || nT + 1.f < (float)air.airTime)) {
                air.airShare = expf(-(float)air.airSinceMs / 140.f);
                air.airFromAt = air.airAt;
                air.airFromTurn = air.airTurn;
                air.airMove = nMove;
            }
            const float carried = air.airShare * (1.f - smooth(nT / (std::max)(1.f, nA * 0.85f)));
            if (carried > 0.001f) {
                hitAt = hitAt + (air.airFromAt - hitAt) * carried;
                for (int i = 0; i < 3; ++i) {
                    float from = air.airFromTurn[i];
                    while (from - hitTurn[i] > 180.f)
                        from -= 360.f;
                    while (from - hitTurn[i] < -180.f)
                        from += 360.f;
                    hitTurn[i] += (from - hitTurn[i]) * carried;
                }
            }
            if (nLive) {
                air.airAt = hitAt;
                air.airTurn = hitTurn;
                air.airTime = (int)nT;
                air.airSinceMs = 0;
            }
        }
        stance = 0.f;
        blendRate = windup ? 0.05f : striking ? 0.12f : 0.035f;
    }

    const bool leftStrikes = side < 0.f && nTwin; // a weapon or fist in each hand: the left one leads
    NovaV3 offAt, offTurn;
    if (offMode == 1) {
        // On the grip, a little toward the pommel along the blade.
        const float a = hitTurn[0] * 0.017453292f, b = hitTurn[1] * 0.017453292f, g = hitTurn[2] * 0.017453292f;
        const float x = cosf(a) * sinf(b), y = -sinf(a), z = cosf(a) * cosf(b);
        const NovaV3 along(x * cosf(g) - y * sinf(g), x * sinf(g) + y * cosf(g), z);
        offAt = hitAt - 1.8f * along;
        offTurn = hitTurn;
    } else if (offMode == 2) {
        offAt = NovaV3(-hitAt[0], hitAt[1], hitAt[2]);
        offTurn = NovaV3(hitTurn[0], -hitTurn[1], -hitTurn[2]);
        if (novaDirect) {
            // 2.2.20: the mirroring hand turns as a rotation too, from its own rotation now toward the
            // mirror of the strike's target (x reflected).
            const NovaV3 &curOff = leftStrikes ? m_rightHandRotation : m_leftHandRotation;
            NovaV3 oz, oy;
            novaAxesOf(curOff, oz, oy);
            const NovaV3 tz(-novaTargetZ[0], novaTargetZ[1], novaTargetZ[2]);
            const NovaV3 ty(-novaTargetY[0], novaTargetY[1], novaTargetY[2]);
            auto towards = [&](const NovaV3 &from, const NovaV3 &to) {
                NovaV3 v = from * (1.f - novaTurnShare) + to * novaTurnShare;
                const float l2 = v[0] * v[0] + v[1] * v[1] + v[2] * v[2];
                if (l2 < 0.04f)
                    v = v + NovaV3(0.f, 0.f, 0.6f * sinf(3.14159265f * novaTurnShare));
                const float l = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
                return l > 1e-4f ? v * (1.f / l) : to;
            };
            offTurn = novaEulerNear(towards(oz, tz), towards(oy, ty), curOff);
        }
    } else if (nShield) {
        // The shield held up before the left of the body (Alpha's upright shield).
        offAt = NovaV3(-4.f, 5.5f, 1.5f);
        offTurn = NovaV3(0.f, 0.f, 90.f);
    } else {
        const float g = leftStrikes ? -1.f : 1.f; // the guard hand's own side
        offAt = NovaV3(-3.2f * g, 2.5f, 3.5f);
        offTurn = NovaV3(-70.f, 0.f, 25.f * g);
    }
    if (leftStrikes) {
        leftHandOffset = hitAt - leftHandPosition;
        leftHandRotation = hitTurn;
        rightHandOffset = offAt - rightHandPosition;
        rightHandRotation = offTurn;
    } else {
        rightHandOffset = hitAt - rightHandPosition;
        rightHandRotation = hitTurn;
        leftHandOffset = offAt - leftHandPosition;
        leftHandRotation = offTurn;
        if (offMode == 1) {
            // 2.2.20: both hands on one hilt: the left shoulder comes forward and down to reach the grip,
            // as in every one of Alpha's two-handed poses (its two-handed sweep, swing and rest).
            leftShoulderPosition[1] += 10.0f;
            leftShoulderPosition[2] -= 4.0f;
        }
    }
    // 2.2.20: the ground strikes' hand rotations were blended as rotations above: the hands take them now,
    // and the engine's linear blend of the angles (Animation.cpp, after this case) finds nothing to do.
    if (novaDirect && nLive) {
        (leftStrikes ? m_leftHandRotation : m_rightHandRotation) = hitTurn;
        if (offMode == 1 || offMode == 2)
            (leftStrikes ? m_rightHandRotation : m_leftHandRotation) = offTurn;
    }
    bodyRotation[2] += twist;
    bodyRotation[0] += bodyPitch;
    creatureRotation[2] += turn;
    creatureRotation[1] += roll;
    creatureRotation[0] += pitch;
    bodyOffset[2] += crouch;
    creatureOffset[0] += shiftX;
    creatureOffset[1] += shiftY;
    creatureOffset[2] += rise;
    headRotation[0] += headPitch;
    headRotation[2] += headYaw;
    // The feet: a stride with the leading foot ahead (the side the strike travels; a thrust leads with
    // the weapon's side), a wide landing, the legs tucked in the air or trailing in a dive.
    if (stride != 0.f) {
        const float lead = fabsf(stride);
        (stride > 0.f ? leftFootPosition : rightFootPosition)[1] += 3.f * lead;
        (stride > 0.f ? rightFootPosition : leftFootPosition)[1] -= 2.5f * lead;
    }
    if (wide > 0.f) {
        leftFootPosition[0] -= 1.5f * wide;
        rightFootPosition[0] += 1.5f * wide;
    }
    if (tuck > 0.f) {
        leftFootSwing = mixf(leftFootSwing, 35.f, tuck);
        rightFootSwing = mixf(rightFootSwing, 28.f, tuck);
        leftFootLift += 3.f * tuck;
        rightFootLift += 3.f * tuck;
    }
    if (trail > 0.f) {
        leftFootSwing = mixf(leftFootSwing, -30.f, trail);
        rightFootSwing = mixf(rightFootSwing, -22.f, trail);
    }
}
