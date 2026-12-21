// Included by GameController.cpp inside namespace cube, ahead of GameController::update.
//
// One key uses whatever sits in the special-item slot. Alpha already used G for that slot
// (hang glider, boat); Nova's rod, glider net, boat handline, reed pipe, camp roll, cliff hook,
// votive wing and oath token answer the same rebindable "tool" action instead of F9, R and
// Shift+\ as they did in 2.2.2.
//
//   Rod            press to cast or strike, hold to reel, Shift to pay out, Ctrl to cut.
//   Hang glider    press to open; in flight a tap closes it and a hold spreads the net
//                  (over a sky shoal). While the net is out the key draws it in.
//   Boat           press in water to board; afloat a tap leaves, a hold casts the handline,
//                  Shift+press lowers or raises the anchor. With a line out the key reels.
//   Reed pipe      press to play, or toward a keeper or another traveler to learn their tune.
//   Camp roll      press on open ground to pitch camp.
//   Cliff hook,
//   votive wing    press and release in the air for the grapple or wing surge.
//   Oath token     press toward a keeper or sponsor (see legacy::controls).
namespace gear {
constexpr int TravelHoldMs=260;  // a longer hold on the boat or glider fishes instead of leaving.
constexpr int LineRepeatMs=205;  // the line command repeats this often while the key is held.
struct UseFrame {
    bool tap=false;        // pipe, camp roll and oath token: the key went down this frame.
    bool art=false;        // cliff hook or votive wing: the aerial art is held.
    bool artLanded=false;  // that art was let go after landing; it is cancelled.
};
struct UseState {
    bool waitRelease=false,wasHeld=false, resolved=false, fishing=false, art=false; int heldMs=0;
    bool castable=false; int castCheckMs=0;  // the rod's aim meets water in reach (fishingPrompt)
    int windRepeatMs=0;
    bool castIce=false;                      // ... and the nearest water lies under fishing ice
    bool shoal=false; int shoalCheckMs=0;    // gliding: a sky shoal swims within net reach
};
inline UseState &useState() { static UseState state; return state; }

// Alpha's G behaviour for the glider and the boat.
inline void toggleTravelGear(GameController &g) {
    auto &e=g.m_player->m_entityData;
    if (!e.equipment.special.category) {
        e.binaryToggles.gliding=0;
        if (e.currentAbility==AbilitySailBoat) e.currentAbility=AbilityNone;
        return;
    }
    if (e.equipment.special.id==SpecialItemHangGlider) {
        // The glider opens less than two blocks below m_fallStartHeight.
        e.setToggles((1<<CreatureToggleGliding),
                     Fixed(g.m_player->m_fallStartHeight)-e.position[2]<2 && !e.binaryToggles.gliding);
        e.currentAbility=AbilityNone;
    }
    if (e.equipment.special.id==SpecialItemBoat) {
        e.setToggles(1<<CreatureToggleMoored,false);
        if (e.currentAbility==AbilitySailBoat) {
            e.currentAbility=AbilityNone;
        } else if (e.flags&(1<<CreatureFlagInWater)) {
            e.currentAbility=AbilitySailBoat;
            e.timeSinceAbility=0;
        }
    }
}

inline UseFrame specialItemUse(GameController &g,int ms,bool cursorShown,const plasma::Vector<3,float> &cursorRay) {
    UseFrame frame;
    auto &st=useState();
    auto &e=g.m_player->m_entityData;
    if (cursorShown || g.m_startScreen->isVisible()) {
        // A menu opened mid-press: forget the press rather than read it as a tap.
        st.waitRelease=controls::toolHeld();st.wasHeld=st.art=false;
        g.m_fishingRepeat=0;
        return frame;
    }
    const bool held=controls::toolHeld();
    if(st.waitRelease){if(held)return frame;st.waitRelease=false;}
    const bool press=held && !st.wasHeld, release=!held && st.wasHeld;
    st.wasHeld=held;
    if (press) { st.heldMs=0; st.resolved=false; st.fishing=false; }
    else if (held) st.heldMs+=ms;

    const Item &special=e.equipment.special;
    const bool slot=special.category==ItemCategorySpecial;
    const bool ward=g.m_world.m_hasMarketWard;
    const bool airborne=!(e.flags&(1<<CreatureFlagOnGround));
    const bool tackle=ward && angling::showingTackle(*g.m_player);
    bool line=false;

    // Opening a glider or boarding changes the branch on the very next frame.
    // Resolve that press now so only a fresh press can fish or leave.
    if (!special.category) {
        if (press) toggleTravelGear(g);
    } else if (slot && special.id==angling::ReedRod) {
        line=held && ward;
        // Four times a second: would the cast the server makes land on open water?
        // The same ray march as angling::input, at most 160 block reads. Sea ice (the
        // floe palette of FishingIce.h, never ordinary snow) within 8 blocks with water
        // under it is cut open by the cast, exactly as the server does.
        st.castCheckMs-=ms;
        if (ward && st.castCheckMs<=0 && !angling::showingTackle(*g.m_player)) {
            st.castCheckMs=250;
            st.castable=st.castIce=false;
            const auto aim=angling::castAim(g.m_world,*g.m_player,g.m_cameraPosition,cursorRay);
            const auto hand=e.position+plasma::Vector<3,Fixed>(angling::castingGrip(aim,e.appearance.size[2]));
            for (float range=.5f; range<=40.f; range+=.25f) {
                const auto spot=hand+plasma::Vector<3,Fixed>(aim*range);
                const auto &cell=g.m_world.getBlock(spot[0],spot[1],spot[2],nullptr);
                if (cell.blockType()==BlockWater) { st.castable=true; break; }
                if (angling::fishingIce(cell)) {
                    st.castable=st.castIce=range<=8.f &&
                        g.m_world.getBlock(spot[0],spot[1],spot[2]-Fixed(1),nullptr).blockType()==BlockWater;
                    break;
                }
                if (cell.isSolid()) break;
            }
        }
    } else if (slot && special.id==SpecialItemHangGlider) {
        const bool netting=ward && e.binaryToggles.gliding && airborne && e.hp>0 &&
                           !(e.flags&(1<<CreatureFlagInWater));
        // Three times a second while gliding: is a sky shoal within net reach? (fishingPrompt)
        st.shoalCheckMs-=ms;
        if (!netting) st.shoal=false;
        else if (st.shoalCheckMs<=0) {
            st.shoalCheckMs=330;st.shoal=tackle_menu::skyTarget(g.m_world,*g.m_player)!=0;
        }
        if (!netting) {
            if (press) { st.resolved=true; toggleTravelGear(g); }
        } else if (tackle) {
            if (press) st.resolved=true;
            line=held;
        } else {
            if (held && !st.resolved && st.heldMs>=TravelHoldMs) st.resolved=st.fishing=true;
            if (release && !st.resolved) toggleTravelGear(g);
            line=held && st.fishing;
        }
    } else if (slot && special.id==SpecialItemBoat) {
        if (!ward || e.currentAbility!=AbilitySailBoat) {
            if (press) { st.resolved=true; toggleTravelGear(g); }
        } else if (tackle) {
            if (press) st.resolved=true;
            line=held;
        } else if (press && g.m_inputs[InputKeyShift]) {
            st.resolved=true;
            const bool lower=!e.binaryToggles.moored;
            if (tackle_menu::anchor(g.m_world,*g.m_player,lower)) {
                g.playSound(lower?SoundWaterSplash01:SoundCraft,e.position,.55f,lower?.8f:1.05f);
            }
        } else {
            if (held && !st.resolved && st.heldMs>=TravelHoldMs) st.resolved=st.fishing=true;
            if (release && !st.resolved) toggleTravelGear(g);
            line=held && st.fishing;
        }
    } else if (slot && (special.id==journey::Hook || special.id==journey::Wing)) {
        if (press && ward && (special.id==journey::Hook || airborne)) st.art=true;
        if (!held && st.art) { st.art=false; frame.artLanded=special.id==journey::Wing && !airborne; }
        frame.art=held && st.art;
    } else if (press) {
        frame.tap=true;
    }

    if (line) {
        g.m_fishingRepeat-=ms;
        if (g.m_fishingRepeat<=0) {
            g.m_fishingRepeat=(g.m_player->m_rodCue.flags&angling::HasFish)?65:LineRepeatMs;
            Interaction action;
            action.type=InteractionFish;
            action.pickupKey=g.m_inputs[InputKeyControl]?angling::Cut:g.m_inputs[InputKeyShift]?angling::Feed:angling::Pull;
            const auto aim=angling::castAim(g.m_world,*g.m_player,g.m_cameraPosition,cursorRay);
            action.position=plasma::Vector<3,int>(aim*1000.f);
            g.m_player->m_interactions.push_back(action);
        }
    } else g.m_fishingRepeat=0;
    return frame;
}

// The short line under the crosshair while the rod (or the boat's handline) is in use, read
// from the server's own rod cue for the local angler. Empty when nothing is being fished, so
// ordinary travel shows no fishing text. idleReticle: nothing else is named under the crosshair.
inline std::wstring fishingPrompt(GameController &g,bool idleReticle) {
    const Creature &p=*g.m_player;
    if (!g.m_world.m_hasMarketWard) return L"";
    if(!idleReticle)return {};
    if (!angling::showingTackle(p)) {
        const Item &special=p.m_entityData.equipment.special;
        const auto &st=useState();
        const auto &e=p.m_entityData;
        if (!idleReticle || special.category!=ItemCategorySpecial) return L"";
        if (special.id==angling::ReedRod && st.castable)
            return controls::interactionPrompt("tool",L"Cast");
        // The glider's net: only with a sky shoal in reach, never during ordinary flight.
        if (special.id==SpecialItemHangGlider && st.shoal && e.binaryToggles.gliding &&
            !(e.flags&(1<<CreatureFlagOnGround)))
            return controls::interactionPrompt("interact",L"Net");
        return L"";
    }
    return {};
}
}

namespace tackle_menu {
// 2.2.223 (the player: no option card on things that don't need one): R by the water, on the boat, on a
// line or under a sky shoal does the one obvious thing at once. By the water or afloat it casts,
// with luminous bait and a fiber braid when they lie at hand; with a line out it winds (Shift+R
// with a fish on chooses measure-and-release or keep); a trailing net is drawn in; beside a
// cloudfin it trails the net. Slack, cut, the anchor and stepping out stay on the tool key.
std::wstring verb(GameController &g) {
    auto &p=*g.m_player;
    switch(place(g.m_world,p,true,true)) {
    case Boat: case Shore: return L"Cast";
    case Wing: return L"Net";
    case Net: return L"Draw in";
    case Line: {
        const auto &cue=p.m_rodCue;
        const bool bite=(cue.flags&(angling::Biting|angling::DippedCork))!=0 && !(cue.flags&angling::HasFish);
        std::wstring line=controls::interactionPrompt("interact",bite?L"Strike":(cue.flags&angling::HasFish)?L"Lift":L"Wind");
        if(angling::cueFish(cue.flags))
            line+=L"   "+controls::interactionPrompt("interact",(cue.flags&angling::Measuring)?L"Keep":L"Release",false,true);
        return line;
    }
    default: return {};
    }
}
bool act(GameController &g,const plasma::Vector<3,float> &ray,bool shift,bool relax) {
    if(!g.m_player)return false;
    auto &p=*g.m_player;const Place at=place(g.m_world,p,true,true);
    if(at==Away)return false;
    Interaction action;action.type=InteractionFish;action.pickupKey=angling::Pull;
    action.homeRevision=at==Wing?OnWing:at==Boat?OnWater:at==Shore?OnShore:at==Line?OnLine:InNet;
    action.unused12a=1;
    if(at==Boat || at==Shore)action.unused12a=short(1+stock(g.m_world,p));
    if(at==Wing) {
        const auto id=static_cast<unsigned long long>(skyTarget(g.m_world,p));
        if(!id)return false;
        action.item.modifier=unsigned(id);action.item.formulaCategory=int(id>>32);
    }
    if(relax) {
        if(at!=Line || !(p.m_rodCue.flags&angling::HasFish))return false;
        action.pickupKey=angling::Feed;
    } else if(at==Line && shift) {
        const unsigned fish=angling::cueFish(p.m_rodCue.flags);
        if(!fish)return true;
        action.pickupKey=(p.m_rodCue.flags&angling::Measuring)?angling::KeepLanding:angling::MeasureRelease;
        action.item.modifier=fish;
    }
    action.position=plasma::Vector<3,int>(angling::castAim(g.m_world,p,g.m_cameraPosition,ray)*1000.f);
    p.m_interactions.push_back(action);
    return true;
}
}
