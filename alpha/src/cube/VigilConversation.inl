// Included inside the same private scope as the normal topics. The strip,
// overhead words, keyboard, pointer and close rules are Nova's own. Local
// questions never advance a quest. Only a selected, signed answer can.
namespace ash_talk {
using namespace vigil;
#include "VigilVoices.inl"
enum Topic {
    Main=600,Subject,Follow,Trade,Leave,Branch,Split,
    Gifts,MoreGifts,ExplainShard,GiftPreview=800,Submit=1200
};
void row(int action,const std::wstring &label,const std::wstring &note={}) {
    chatMenu().choices.push_back({action,label,{},note});
}
void beginPage() {
    auto &menu=chatMenu();
    menu.choices.clear();menu.ui.rows.clear();menu.ui.hovered=0;
    menu.pendingPick=-1;
}
void show(GameController &g,Creature &person,const std::wstring &line) {
    showChatPage(g,person,line);
}
void leave(GameController &g,Creature &person) {
    auto last=chatMenu().parting;
    closeChatMenu(g);
    if(!last.empty())g.speakNearby(person.m_id,last,true);
}
bool available(const State &v,int slotId,int item) {
    if(!goods::gift(item)||!v.carried.bag.quantity[item]||
       (v.record.gifts&goods::giftBit(item)))return false;
    return slotId==(item<goods::Captain?Borin:FirstNPC+4);
}
std::vector<int> offerings(const State &v,int roleId) {
    std::vector<int> list;
    for(int j=goods::Reedwatch;j<=goods::Sable;++j)
        if(available(v,roleId,j))list.push_back(j);
    return list;
}
// The first row names what will actually happen. A branch which can
// close off a course of events opens a second page before committing.
void action(const Record &r,int i,int k) {
    const unsigned q=r.quests,s=r.story;
    switch(i) {
    case 1:
        if(k==Secondary) {
            if((q&Merrin)&&!(q&Grief))row(Submit,L"Give Merrin's keepsake");
            else if((q&Grief)&&!(q&(Sent|Stay)))row(Branch,L"Discuss a scouting trip");
            else row(Submit,q&Stay?L"Ask how he fares":L"Ask about Ciderfall");
            break;
        }
        if((s&Sword)&&!(s&Kindled))row(Submit,L"Return the Bellguard's Blade");
        else row(Submit,has(q,0xf0000000u)&&!(s&Crown)?L"Ring the guild bell":L"Ask about the town");
        if((s&Eyes)&&!(s&Sight))row(Branch,L"Show the lenses");
        break;
    case 2:row(Submit,q&Cell?L"Unlock the cell":L"Ask how to help");break;
    case 3:row(Submit,L"Examine the lift together");break;
    case 4:row(Submit,k==Secondary?L"Introduce yourself":L"Ask where they travel");break;
    case 5:
        if(k==FirstNPC)row(Submit,s&Scrap?L"Ask about the snow":L"Examine the scrap");
        else if(k==Secondary)row(Submit,(q&Buckle)&&!(q&Armour)?
            L"Return the armour":q&Armour?L"Ask about the journey":L"Call into the well");
        else row(Submit,q&Buckle?L"Ask about the knight":L"Question him about the armour");
        break;
    case 7:
        if(has(q,Meeting|Wynn)&&!(q&(Tell|Quiet)))row(Branch,L"Answer Skye");
        else row(Submit,L"Ask about the search");
        break;
    case 9:
        if(k==Secondary)row(Submit,q&Soup?L"Share a toast":L"Share the soup");
        else if(k==Tertiary)row(Submit,L"Confront the hidden pilgrim");
        else row(Submit,q&Vengeance?L"Remember Wynn":q&Pilgrim?L"Tell Skye about the pilgrim":L"Listen to Skye");
        break;
    case 11:row(Submit,q&OldCell?L"Use the old cell key":L"Ask about his escape");break;
    case 12:row(Submit,(r.bosses&bit(12))?L"Share a last toast":L"Stand with Otto");break;
    case 13:
        row(Submit,!(s&Basin)?L"Receive the Chapel Basin":
            (r.bosses&bit(13))&&!(s&Banner)?L"Accept the Rook Pennant":L"Ask about the chapel");
        break;
    case 20:row(Submit,L"Ask about the mill");break;
    case 21:case 23:
        if(k==FirstNPC&&(s&Blood)&&!(s&Pigment))row(Branch,L"Offer the pigment");
        else row(Submit,k==Secondary?L"Ask about the stairs":(s&Pigment)?L"See the new painting":L"Ask about the colour");
        break;
    case 22:row(Submit,L"Listen to the jackdaw");break;
    case 24:row(Submit,q&Trust?L"Speak with Reeve":L"Offer to help Reeve");break;
    case 26:
        row(Submit,!(q&Trust)?L"Offer to help Reeve":
            (q&Trust)&&!(q&Delivered)?L"Tell him where it stands":L"Ask if he remembers");
        break;
    case 27:
        if(k==Secondary&&(q&Delivered)&&!(q&(Pardon|Refuse)))row(Branch,L"Answer the knight");
        else if(k==Secondary)row(Submit,L"Speak with the knight");
        else row(Submit,(r.bosses&bit(28))?L"Tell Nella of Nightfin's fate":L"Hear Nella's request");
        break;
    }
}
void mainPage(GameController &g,Creature &person) {
    auto &menu=chatMenu();
    const auto &v=*g.m_world.m_vigil;
    const int i=area(menu.vigilTag),k=slot(menu.vigilTag);
    auto lines=voice(i,k,v.record);
    menu.vigilStory=v.record.story;menu.vigilQuests=v.record.quests;
    menu.vigilBosses=v.record.bosses;menu.parting=lines.parting;
    beginPage();
    const bool smith=i==1&&k==Borin;
    const bool shop=(i==1&&k>=FirstNPC+4)||(i==24&&k==FirstNPC+4);
    if(smith) {
        row(Submit,L"Reinforce or infuse a weapon");
        const unsigned shards=v.carried.loose();
        row(shards&&v.carried.upgrades<11?Submit+1:ExplainShard,L"Upgrade flask",
            std::to_wstring(shards)+(shards==1?L" shard":L" shards"));
        row(Split,L"Split charges");
    } else if(shop)row(Trade,L"Buy or sell");
    else action(v.record,i,k);
    if(i==1&&(smith||k==FirstNPC+4)&&!offerings(v,k).empty())
        row(Gifts,smith?L"Give a coal":L"Give trade dust");
    row(Subject,lines.subject);
    row(Leave,L"Leave");
    show(g,person,lines.greeting);
}
void open(GameController &g,Creature &person) {
    const int t=person.m_entityData.questZone[2];
    if(!g.m_player||!g.m_world.m_vigil||!vigil::speaker(t)||g.m_mapOpen||
       person.m_entityData.hp<=0||g.m_player->m_entityData.hp<=0)return;
    closeChatMenu(g);
    auto &menu=chatMenu();
    menu=ChatMenu{};
    menu.open=true;menu.speaker=person.m_id;menu.vigilTag=t;
    mainPage(g,person);
}
void branching(GameController &g,Creature &person,int i,int k) {
    beginPage();
    const wchar_t *line=L"";
    if(i==1&&k==Secondary) {
        line=(g.m_world.m_vigil->record.bosses&bit(9))?
            L"The way through Shivergate is clear. I could take the cart and fetch my stock, or stay here and tend the lamps.":
            L"I can slip up to Shivergate tonight. Or would you rather I stay and mind the fire?";
        row(Submit,(g.m_world.m_vigil->record.bosses&bit(9))?L"Send for supplies":L"Send him scouting");
        row(Submit+1,L"Ask him to stay");
    } else if(i==1) {
        line=L"With both lenses I could find a path through the smoke. May I have them?";
        row(Submit+1,L"Give the lenses");
    } else if(i==7) {
        line=L"Please, tell me. Where did you find Wynn?";
        row(Submit,L"Keep silent");row(Submit+1,L"Tell Skye about the lake");
    } else if(i==21||i==23) {
        line=L"That blue is perfect for the stream. What shall I call this valley?";
        row(Submit,L"Give your name");row(Submit+1,L"Leave it nameless");
    } else if(i==27) {
        line=L"So you know my old name. Tell me, can you forgive an old trickster?";
        row(Submit,L"Forgive him");row(Submit+1,L"Refuse");
    }
    row(Main,L"Not yet");show(g,person,line);
}
void beginAllotment(GameController &g,Creature &person) {
    auto &s=*g.m_world.m_vigil;
    closeChatMenu(g);
    g.clearNearbySpeech();
    s.panel=State::Allotment;s.buttons.clear();s.fromFire=false;
    s.offer=-1;s.pressing=false;s.flash=0;
    s.allotSmith=person.m_id;s.allotAddress=person.m_entityData.spawnSlot;
    s.allot=s.carried.bag.allotted;
    s.allotPendingMs=0;s.allotFailed=false;
}
void giftPage(GameController &g,Creature &person,int k,bool advance) {
    auto &menu=chatMenu();
    auto list=offerings(*g.m_world.m_vigil,k);
    if(list.empty()){mainPage(g,person);return;}
    beginPage();
    const int count=int(list.size());
    menu.giftPage=advance&&menu.giftPage+3<count?menu.giftPage+3:0;
    for(int j=menu.giftPage;j<count&&j<menu.giftPage+3;++j) {
        int item=list[j];row(GiftPreview+item,goods::book[item].name);
    }
    if(count>3)row(MoreGifts,menu.giftPage+3<count?L"More":L"First page");
    row(Main,L"Back");
    show(g,person,k==Borin?L"Let's see what sort of coal you've found.":L"Whose trade dust have you brought me?");
}
void choose(GameController &g,Creature &person,const ChatChoice &choice) {
    auto &menu=chatMenu();
    const auto &v=*g.m_world.m_vigil;
    const int i=area(menu.vigilTag),k=slot(menu.vigilTag),id=choice.ask;
    if(id==Leave){leave(g,person);return;}
    // A second player may already have answered this question while
    // the strip was visible. Never reinterpret an old row as a new quest.
    if(menu.vigilStory!=v.record.story||menu.vigilQuests!=v.record.quests||
       menu.vigilBosses!=v.record.bosses) {mainPage(g,person);return;}
    if(id==Main){mainPage(g,person);return;}
    if(id==Trade) {
        closeChatMenu(g);g.clearNearbySpeech();
        g.m_interactionCreatureId=person.m_id;
        g.openInteraction();return;
    }
    if(id==Branch){branching(g,person,i,k);return;}
    if(id==Split) {
        if(i==1&&k==Borin)beginAllotment(g,person);
        return;
    }
    if(id==Gifts||id==MoreGifts){giftPage(g,person,k,id==MoreGifts);return;}
    if(id>=GiftPreview&&id<GiftPreview+goods::Total) {
        const int item=id-GiftPreview;
        if(!available(v,k,item)){mainPage(g,person);return;}
        beginPage();
        row(Submit+200+item,std::wstring(L"Give ")+goods::book[item].name);row(Gifts,L"Back");
        show(g,person,k==Borin?goods::book[item].tip:L"There are trade marks in this dust. Let me check my stock.");
        return;
    }
    if(id==ExplainShard) {
        beginPage();row(Main,L"Back");row(Leave,L"Leave");
        show(g,person,v.carried.upgrades>=11?L"That's the last shard she'll take.":L"Bring an Amber Shard when you find one.");
        return;
    }
    if(id==Subject||id==Follow) {
        const auto lines=voice(i,k,v.record);
        beginPage();
        if(id==Subject)row(Follow,lines.follow);
        row(Main,L"Back");row(Leave,L"Leave");
        show(g,person,id==Subject?lines.reply:lines.answer);return;
    }
    if(id<Submit)return;
    const int arg=id-Submit;
    if(arg>=200&&!available(v,k,arg-200)){mainPage(g,person);return;}
    Interaction talk;
    talk.type=InteractionTalk;
    talk.position=person.m_entityData.spawnSlot;
    talk.homeRevision=Request+arg;
    if(!wollay::signHomeAction(g,talk)) {
        show(g,person,L"Just a moment. Could you say that again?");return;
    }
    g.m_player->m_interactions.push_back(talk);
    closeChatMenu(g);
}
}
