// Included inside cube::legacy on the client. Choices are re-derived against the same
// actor and recipient when a row is chosen. Nothing is sent when the card opens.
Options choices(World &w,Creature &c,Creature &target,bool token) {
    Options result;
    if(immobilized(c) || (c.m_entityData.hp<=0 && phase(c)==Vowed)) {
        if(!token && phase(c)==Wounded && petSignature(c.m_entityData.equipment.pet) &&
           c.m_companionId==target.m_id && target.m_entityData.ownerId==c.m_id &&
           target.m_entityData.hp>0 && withinReach(c,target,12.f)) {
            result.title=L"Your companion";result.add(Farewell,Mentor,L"Accept the final light");
        }
        // Patch 715: the wounded traveler can end the wait themself (the card asks once more before it does).
        if(!token && phase(c)==Wounded) {
            if(!result.count)result.title=L"Wounded";
            result.add(Yield,Mentor,L"Give in");
        }
        return result;
    }
    if(c.m_entityData.hp<=0 || !withinReach(c,target))return result;
    if(token && (!wollay::campTool(c.m_entityData.equipment.special,OathItem) ||
                 (phase(c)!=Regular && phase(c)!=Vowed)))return result;
    if(!token && memorial(target)==Regular && phase(target)!=Wounded)return result;
    if(!w.inRange(c.sightPosition(),target.sightPosition(),false,6.f))return result;
    if(token) {
        result.title=L"The oath token";
        if(phase(c)==Regular && wollay::wardRole(target)==wollay::Keeper && sponsorFor(target,Mentor))
            result.add(Oath,Mentor,L"Go Hardcore");
        if(sponsorFor(target,Mentor))result.add(Retire,Mentor,L"Retire as a mentor");
        if(sponsorFor(target,Innkeeper))result.add(Retire,Innkeeper,L"Retire and keep the inn");
        if(sponsorFor(target,Trader))result.add(Retire,Trader,L"Retire and keep a shop");
    } else if(memorial(target)!=Regular) {
        const bool retired=memorial(target)==Retired;
        const auto work=livelihood(target);
        result.title=retired?L"An old traveler":L"Traveler's journal";
        if(retired && work==Trader)result.add(Shop,work,L"Trade provisions");
        if(retired && work==Innkeeper) {
            result.add(Shop,work,L"Order supper");result.add(Bunk,work,L"Ask for a bunk");
        }
        result.add(Visit,Mentor,retired?L"Ask about the old journey":L"Read the journal");
    } else if(phase(target)==Wounded && &target!=&c && target.m_entityData.hostilityType==HostilityPlayer) {
        result.title=L"Wounded traveler";
        if(target.m_legacyCarrier==c.m_id)result.add(Carry,Mentor,L"Lay the traveler down");
        else if(!target.m_legacyCarrier && !c.m_legacyPassenger)result.add(Carry,Mentor,L"Carry the traveler");
        if(bedsidePotion(w,target,c).zone)result.add(Treat,Mentor,L"Use a nearby life potion");
        if(phase(c)==Vowed)result.add(Stand,Mentor,L"Make a last stand");
    }
    return result;
}
namespace {
struct DecisionCard {
    bool open=false,token=false,measured=false;
    long long player=0,target=0;
    unsigned pet=0;
    Options offered;Selection selection;Option pending;
    std::array<skin::Rect,6> buttons{};
    std::wstring subject;
    unsigned long long openedAt=0;
};
DecisionCard card;
// Patch 715 (the player: "there's no press r thing to go back to the main menu after I died. I have to press escape
// open options and do it myself"): a traveler whose journey has ended (fallen or settled) is offered the way
// out on the interact key. journeyOver: this client's own traveler, in a world, at its end.
bool journeyOver(GameController &g) {
    return g.m_player && g.m_player->m_legacyKnown && terminal(phase(*g.m_player)) && g.m_gameScreen->isVisible() &&
           !g.m_startScreen->isVisible() && (!g.m_world.getName().empty() || g.m_connected);
}
// What the system menu's Start Menu button does (GameController::handleMouseDown), from the same kind of
// place: a key's own event, outside the frame's update.
void leaveForMenu(GameController &g) {
    g.saveCharacter(g.m_selectedCharacter,g.m_player);
    if(g.m_selectedWorld>=0 && g.m_selectedWorld<int(g.m_worlds.size()))
        g.saveWorldInfo(g.m_selectedWorld,g.m_worlds[g.m_selectedWorld],true);
    g.disconnect();
    for(int i=0;i<int(g.m_characters.size());++i)g.loadCharacter(i,g.m_characters[i]);
    g.m_systemPanel->setVisible(false);g.m_gameMenuOpen=false;
    g.m_startScreen->setVisible(true);
    g.changeWorld(int(GetTickCount()),"");
    g.m_targetCameraDistance=0;g.m_cameraDistance=0;
    g.m_targetCameraRotation[0]=120.f;g.m_targetCameraRotation[2]=0;   // GameController.cpp's TitleCameraPitch
}
std::wstring displayName(const Creature &c) {
    std::wstring name;for(unsigned char ch:c.m_entityData.name){if(!ch)break;name+=wchar_t(ch);}
    return name;
}
void enactChoice(GameController &g,Creature &c,Creature *target,const Option &option) {
    const int cmd=option.command;
    if(cmd==Shop){g.m_interactionCreatureId=target->m_id;g.openInteraction();return;}
    if(cmd==Bunk) {
        const auto bed=closestFurniture(g.m_world,target->m_entityData.position,StaticObjectBed,StaticObjectSleepingMat,true,18.f);
        if(!bed.object)g.speakNearby(target->m_id,L"Every nearby bed is spoken for. Stay by the fire for now.",true);
        else {
            auto offset=plasma::Vector<3,float>(bed.object->position-c.m_entityData.position);
            if(offset.squaredLength()<=25.f && g.m_world.inRange(c.m_entityData.position+Pos(0,0,1),
               bed.object->position+Pos(0,0,1),false,5.f)) {
                Interaction a;a.type=static_cast<InteractionType>(Visit);
                const auto id=static_cast<unsigned long long>(target->m_id);a.position={int(id),int(id>>32),1};
                if(wollay::signHomeAction(g,a))c.m_interactions.push_back(a);
                g.speakNearby(target->m_id,L"Those blankets are fresh. Rest your feet awhile.",true);
            } else {
                const wchar_t *direction=std::abs(offset[0])>std::abs(offset[1])?
                    (offset[0]>0?L"east":L"west"):(offset[1]>0?L"north":L"south");
                g.speakNearby(target->m_id,std::wstring(L"There's a free bunk ")+direction+L" of you. Lay your pack beside it.",true);
            }
        }
        return;
    }
    Interaction a;a.type=static_cast<InteractionType>(cmd);
    const auto id=static_cast<unsigned long long>(target->m_id);
    a.position={int(id),int(id>>32),cmd==Retire?int(option.job):0};
    if(permanent(cmd)) {
        a.homeRevision=ExplicitDecision;
        if(cmd==Farewell)a.item=c.m_entityData.equipment.pet;
        else if(c.m_playerData)a.pickupKey=notebookReport(c.m_playerData->knownFormulas.size());
    }
    if(!wollay::signHomeAction(g,a))return;
    c.m_interactions.push_back(a);
    if(cmd==Visit) {
        static long long lastReader=0,lastMemorial=0;
        static int page=0;
        if(lastReader!=c.m_id || lastMemorial!=target->m_id){page=0;lastReader=c.m_id;lastMemorial=target->m_id;}
        const auto &e=target->m_entityData;
        const int m=e.questZone[1], pet=((m>>5)&255)-1, day=((m>>13)&65535)-1;
        bool mentor=memorial(*target)==Retired;
        std::wstring name;
        for(unsigned char ch:e.name){if(!ch) break;name+=wchar_t(ch);}
        std::wstring line;
        switch(page++%5) {
        case 0: line=mentor?L"You can call me "+name+(livelihood(*target)==Innkeeper?
            L". I used to sleep under a cart. Now I keep a clean bunk for whoever comes over the ridge.":
            livelihood(*target)==Trader?L". I used to haul this pack over the pass. The counter's mine now, and the ribbon can travel with you.":
            L". I gave up the road here. My trail ribbon will go farther with you."):
            L"The cover carries "+name+L"'s name. A faded trail ribbon marks the last page.";
            if(!mentor) {
                const auto carved=lifeway::epitaph(*target); // 2.2.39 (Lifeways.h)
                if(!carved.empty())line=carved+L" The journal beneath carries the same name.";
            }
            break;
        case 1: line=day<0?L"The date has washed away, but the route back is still legible.":
            std::wstring(mentor?L"I put my pack down on day ":L"The last entry is dated day ")+std::to_wstring(day)+L". A small map is sewn into the binding.";break;
        case 2:
            if(pet>=0) line=L"A drawing beside the campfire is labeled "+g.m_world.speciesName(pet)+L".";
            else if(mentor) line=((e.questZone[0]>>28)&7)==ClassRanger?L"Stand downwind of your quarry. If the birds rise, somebody else is coming.":
                ((e.questZone[0]>>28)&7)==ClassMage?L"Listen to the stones before you light your staff. A second echo often belongs to a chamber.":
                L"Look for a second way out before you draw your weapon. That habit brought me home.";
            else line=L"The pages are creased where the writer folded them under a traveling cloak.";break;
        case 3: {
            // The sewn-in map: the route this traveler meant to walk next.
            const int life=e.questZone[0]&4095;
            UnfinishedRoute route;
            const Item &held=c.m_entityData.equipment.special;
            if(wollay::campTool(held,Ribbon) && held.modifier==unsigned(life+1) && held.spirits[RouteX].level>0)
                route={held.spirits[RouteX].level,held.spirits[RouteY].level,held.spirits[RouteKind].level-1};
            else route=unfinishedRoute(g.m_world,life,int(e.origin[0]),int(e.origin[1]));
            static const wchar_t *places[]={L"the next ridge",L"a town",L"a high mountain",L"the deep woods",L"a lake",
                L"old ruins",L"a canyon",L"a valley",L"a crater",L"a cave mouth",L"a standing gate",L"a great rock",
                L"a lone great tree",L"a high peak",L"an old keep",L"an island"};
            const auto &me=c.m_entityData.position;
            const int east=route.x-int(me[0]),south=route.y-int(me[1]);
            const wchar_t *bearings[]={L"south",L"southeast",L"east",L"northeast",L"north",L"northwest",L"west",L"southwest"};
            const int sector=(int(std::lround(std::atan2(double(east),double(-south))*4./3.141592653589793))+8)%8;
            const int reach=int(std::hypot(double(east),double(south)));
            line=reach<56?std::wstring(L"The map's last line ends right about here."):
                std::wstring(L"The map's last line runs ")+bearings[sector]+L" to "+
                places[route.kind>=0 && route.kind<16?route.kind:0]+L", about "+std::to_wstring(reach/100*100+100)+
                L" blocks on. It was never walked.";
            break;
        }
        default: line=m&LastStand?L"At the bottom is a different hand: This traveler gave their life for mine.":
            m&Rescued?L"I was brought back from the edge. I have left a length of clean cloth for whoever comes next.":
            m&Inherited?L"An older ribbon is stitched inside. This was already someone's second journey.":
            ((e.questZone[0]>>12)&65535)>0?L"The index lists "+std::to_wstring((e.questZone[0]>>12)&65535)+L" patterns learned on the road. The last leaf was left blank.":
            L"The sketch ends at the edge of the next ridge. Beyond it, the page is blank.";break;
        }
        g.speakNearby(mentor?target->m_id:c.m_id,line,true);
    }
}
Creature *recipient(GameController &g) {
    if(!g.m_player || g.m_player->m_id!=card.player || g.m_mapOpen)return nullptr;
    auto *target=g.m_world.creatureByID(card.target);
    if(!target || (card.pet && petSignature(g.m_player->m_entityData.equipment.pet)!=card.pet))return nullptr;
    const auto live=choices(g.m_world,*g.m_player,*target,card.token);
    if(live.count!=card.offered.count)return nullptr;
    for(int i=0;i<live.count;++i)
        if(!live.has(card.offered.rows[i]) || std::wcscmp(live.rows[i].label,card.offered.rows[i].label)!=0)return nullptr;
    return target;
}
void openDecision(Creature &actor,Creature &target,bool token,const Options &offers) {
    card=DecisionCard{};card.open=true;card.player=actor.m_id;card.target=target.m_id;card.token=token;card.openedAt=GetTickCount64();
    card.offered=offers;card.subject=displayName(target);
    if(offers.count==1 && permanent(offers.rows[0].command)) {
        card.pending=offers.rows[0];card.selection.confirm();
        if(card.pending.command==Farewell)card.pet=petSignature(actor.m_entityData.equipment.pet);
    }
}
void pickDecision(GameController &g,int row) {
    auto *target=recipient(g);
    if(!target){closeDecision();return;}
    Option chosen;
    if(card.selection.review) {
        if(row!=1){closeDecision();return;}
        chosen=card.pending;
    } else {
        if(row<0 || row>=card.offered.count){closeDecision();return;}
        chosen=card.offered.rows[row];
        if(permanent(chosen.command)) {
            card.pending=chosen;card.selection.confirm();card.measured=false;return;
        }
    }
    closeDecision();enactChoice(g,*g.m_player,target,chosen);
}
}
bool showToken(GameController &g,Creature &speaker) {
    if(!g.m_player)return false;
    const auto available=choices(g.m_world,*g.m_player,speaker,true);
    if(!available.count)return false;
    openDecision(*g.m_player,speaker,true,available);
    return true;
}
void closeDecision(){card=DecisionCard{};}
bool decisionOpen(){return card.open;}
bool decisionKey(GameController &g,unsigned char key) {
    // Patch 715: "Return to menu (R)" (controls below shows it) is answered here, on the key's own event.
    if(!card.open && int(key)==controls::binding("interact") && journeyOver(g) && !g.isCursorVisible() &&
       !g.m_mapOpen && !g.m_chatWidget->m_typeboxActive) {
        leaveForMenu(g);return true;
    }
    if(!card.open)return false;
    if(key==VK_ESCAPE){closeDecision();return true;}
    const int count=card.selection.review?2:card.offered.count+1;
    if(key==VK_UP || key==VK_LEFT)card.selection.move(-1,count);
    else if(key==VK_TAB || key==VK_DOWN || key==VK_RIGHT)card.selection.move(1,count);
    // 2.2.222: the interact key chooses too, as on every other card (not the press that opened it).
    else if(key==VK_RETURN || (int(key)==controls::binding("interact") && GetTickCount64()-card.openedAt>=250))
        pickDecision(g,card.selection.row);
    return true;
}
static bool pointsAt(const skin::Rect &r,const plasma::Vector<2,float> &p) {
    return p[0]>=r.x && p[0]<r.x+r.w && p[1]>=r.y && p[1]<r.y+r.h;
}
void decisionClick(GameController &g) {
    if(!card.open || !card.measured)return;
    const auto pointer=g.m_engine->getPointer();
    const int count=card.selection.review?2:card.offered.count+1;
    for(int i=0;i<count;++i)if(pointsAt(card.buttons[i],{float(pointer[0]),float(pointer[1])})){pickDecision(g,i);return;}
}
void drawDecision(GameController &g) {
    if(!card.open)return;
    if(!recipient(g)){closeDecision();return;}
    auto &skinState=skin::state();const float old=skinState.k,alpha=skinState.alpha;
    skin::useEngine(g.m_engine);const float k=skinState.k;
    const bool review=card.selection.review;
    const int count=review?2:card.offered.count+1;
    const float width=(std::min)(390.f*k,float(g.m_windowWidth)-16.f);
    const float height=(review?106.f:46.f)*k+count*28.f*k;
    const float x=(g.m_windowWidth-width)*.5f,y=(g.m_windowHeight-height)*.5f;
    skin::card({x,y,width,height},skin::HeaderHeight,0);
    const auto mouse=g.m_engine->getPointer();
    for(int i=0;i<count;++i) {
        auto &r=card.buttons[i];r={x+12*k,y+height-(count-i)*28*k-8*k,width-24*k,24*k};
        skin::button(r,i==card.selection.row || pointsAt(r,{float(mouse[0]),float(mouse[1])}),false,true);
    }
    skin::flush(true,true);
    auto line=[&](const std::wstring &s,float tx,float ty,float font,bool center=false){
        skin::text(s,tx,ty,font,skin::pal::ink,center?1:0,center,2.f);
    };
    line(review?card.pending.label:card.offered.title,x+14*k,y+20*k,12.f);
    if(review) {
        std::wstring first,second;
        switch(card.pending.command) {
        case Oath:first=L"This oath follows you from world to world.";second=L"If you die, this journey ends.";break;
        case Retire:first=L"This character will settle here for good.";second=L"Other travelers can visit them.";break;
        case Stand:first=L"You give your life to save this traveler.";second=L"Your own journey ends here.";break;
        case Yield:first=L"Help can still reach you where you lie.";second=L"If you give in, this journey ends here.";break;
        case Farewell:first=card.subject.empty()?L"Your companion can bring you back.":card.subject+L" can bring you back.";
            second=L"You will part with this companion forever.";break;
        }
        line(first,x+14*k,y+48*k,9.f);line(second,x+14*k,y+66*k,9.f);
    }
    for(int i=0;i<count;++i) {
        const wchar_t *label=review?(i?card.pending.label:L"Leave it be"):
            (i==card.offered.count?L"Close":card.offered.rows[i].label);
        line(label,card.buttons[i].cx(),card.buttons[i].y+17*k,10.f,true);
    }
    card.measured=true;skinState.k=old;skinState.alpha=alpha;
}
bool controls(GameController &g,Creature *target,bool pressed,bool usePressed,std::wstring *toolOffer) {
    auto &c=*g.m_player;
    if(immobilized(c) || (c.m_entityData.hp<=0 && phase(c)==Vowed)) {
        g.m_livingInteractionHint.clear();
        // Patch 715: at the journey's end the reticle offers the way out (decisionKey answers the key); a
        // wounded traveler can give in, or take the companion's final light where there is one.
        if(terminal(phase(c))) {
            if(journeyOver(g))g.m_livingInteractionHint=L"Return to menu";
            return true;
        }
        auto *pet=g.m_world.creatureByID(c.m_companionId);
        Creature &about=pet?*pet:c;
        const auto options=choices(g.m_world,c,about,false);
        if(options.count) {
            g.m_livingInteractionHint=options.rows[0].command==Farewell?L"Farewell":L"Give in";
            if(pressed)openDecision(c,about,false,options);
        }
        return true;
    }
    if(!target || c.m_entityData.hp<=0)return false;
    const auto token=choices(g.m_world,c,*target,true);
    if(token.count){
        if(toolOffer)*toolOffer=controls::interactionPrompt("tool",L"Show token");
        if(usePressed){openDecision(c,*target,true,token);return true;}
    }
    const auto options=choices(g.m_world,c,*target,false);
    if(!options.count)return false;
    // 2.2.222: the reticle's verb (GameController shows it with the interact key); the card names the rest.
    g.m_livingInteractionHint=!std::wcscmp(options.title,L"Traveler's journal")?L"Read":!std::wcscmp(options.title,L"Wounded traveler")?L"Help":L"Talk";
    if(pressed){
        if(options.count==1 && options.rows[0].command==Visit)enactChoice(g,c,target,options.rows[0]);
        else openDecision(c,*target,false,options);
    }
    return true;
}
