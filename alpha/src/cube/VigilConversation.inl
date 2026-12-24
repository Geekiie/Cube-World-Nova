// Included inside the same private scope as the normal topics. The strip,
// overhead words, keyboard, pointer and close rules are Nova's own. Local
// questions never advance a quest. Only a selected, signed answer can.
namespace ash_talk {
using namespace vigil;
#include "VigilVoices.inl"
enum Topic {
    Main=600,Subject,Follow,Trade,Leave,Branch,Flasks,Split,Bluer,Warmer,
    Gifts,MoreGifts,ExplainShard,ExplainSplit,GiftPreview=800,Submit=1200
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
    return slotId==(item<goods::Captain?Andre:FirstNPC+4);
}
std::vector<int> offerings(const State &v,int roleId) {
    std::vector<int> list;
    for(int j=goods::Farron;j<=goods::Yuria;++j)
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
            if((q&Loretta)&&!(q&Grief))row(Submit,L"Give Loretta's bone");
            else if((q&Grief)&&!(q&(Sent|Stay)))row(Branch,L"Discuss a scouting trip");
            else row(Submit,q&Stay?L"Ask how he fares":L"Ask about the settlement");
            break;
        }
        row(Submit,has(q,0xf0000000u)&&!(s&Crown)?L"Kneel before the fire":L"Ask for guidance");
        if((s&Eyes)&&!(s&Sight))row(Branch,L"Show the eyes");
        break;
    case 2:row(Submit,q&Cell?L"Unlock the cell":L"Ask how to help");break;
    case 3:row(Submit,L"Examine the lift together");break;
    case 4:row(Submit,k==Secondary?L"Introduce yourself":L"Ask where they travel");break;
    case 5:
        if(k==FirstNPC)row(Submit,s&Scrap?L"Ask about the snow":L"Examine the scrap");
        else if(k==Secondary)row(Submit,has(q,Tower|Patches)&&!(q&Armour)?L"Return the armour":L"Call into the well");
        else row(Submit,q&Patches?L"Ask about the knight":L"Question him about the armour");
        break;
    case 7:
        if(has(q,Meeting|Horace)&&!(q&(Tell|Quiet)))row(Branch,L"Answer Anri");
        else row(Submit,L"Ask about the search");
        break;
    case 9:
        if(k==Secondary)row(Submit,q&Soup?L"Share a toast":L"Share the soup");
        else if(k==Tertiary)row(Submit,L"Confront the hidden pilgrim");
        else row(Submit,q&Vengeance?L"Remember Horace":q&Pilgrim?L"Tell Anri about the pilgrim":L"Listen to Anri");
        break;
    case 11:row(Submit,q&OldCell?L"Use the old cell key":L"Ask about his escape");break;
    case 12:row(Submit,(r.bosses&bit(12))?L"Share a last toast":L"Stand with Siegward");break;
    case 13:row(Submit,!(s&Banner)?L"Receive the banner":has(r.bosses,Lords)&&!(s&Basin)?
        L"Receive the Basin of Vows":L"Ask what comes next");break;
    case 20:if(!(s&End))row(Branch,L"Discuss the fate of the flame");break;
    case 21:case 23:
        if(k==FirstNPC&&(s&Blood)&&!(s&Pigment))row(Branch,L"Offer the pigment");
        else row(Submit,k==Secondary?L"Ask about the stairs":(s&Pigment)?L"See the new painting":L"Ask about the colour");
        break;
    case 22:row(Submit,L"Listen to the Corvian");break;
    case 24:row(Submit,q&Trust?L"Speak with Lapp":L"Offer to help Lapp");break;
    case 26:row(Submit,(q&Trust)&&!(q&Delivered)?L"Tell him where it stands":L"Ask if he remembers");break;
    case 27:
        if(k==Secondary&&(q&Delivered)&&!(q&(Pardon|Refuse)))row(Branch,L"Answer the knight");
        else if(k==Secondary)row(Submit,L"Speak with the knight");
        else row(Submit,(r.bosses&bit(28))?L"Tell Shira of Midir's fate":L"Hear Shira's request");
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
    const bool smith=i==1&&k==Andre;
    const bool shop=(i==1&&k>=FirstNPC+4)||(i==24&&k==FirstNPC+4);
    if(smith) {
        row(Submit,L"Reinforce or infuse a weapon");
        row(Flasks,L"Work on Estus flasks");
    } else if(shop)row(Trade,L"Buy or sell");
    else action(v.record,i,k);
    if(i==1&&(smith||k==FirstNPC+4)&&!offerings(v,k).empty())
        row(Gifts,smith?L"Give a coal":L"Give umbral ash");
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
        line=L"One more trip. I might find something you could use. Or perhaps I should stay here?";
        row(Submit,L"Send him scouting");row(Submit+1,L"Ask him to stay");
    } else if(i==1) {
        line=L"If I take those eyes, I may see an age beyond the fire. Is that thy wish?";
        row(Submit+1,L"Give the eyes");
    } else if(i==7) {
        line=L"Please, tell me. Where did you find Horace?";
        row(Submit,L"Keep silent");row(Submit+1,L"Tell Anri about the lake");
    } else if(i==20) {
        line=L"The fire will fade in my hands. Shall I let it go?";
        row(Submit,L"Let the flame fade");
    } else if(i==21||i==23) {
        line=L"At last, the colour I was waiting for. What shall I call this world?";
        row(Submit,L"Give your name");row(Submit+1,L"Leave it nameless");
    } else if(i==27) {
        line=L"So you know my old name. Tell me, can you forgive an old trickster?";
        row(Submit,L"Forgive him");row(Submit+1,L"Refuse");
    }
    row(Main,L"Not yet");show(g,person,line);
}
std::wstring mix(int gold,int blue) {
    return L"Estus "+std::to_wstring(gold)+L"   Ashen "+std::to_wstring(blue);
}
void flaskPage(GameController &g,Creature &person) {
    const auto &b=g.m_world.m_vigil->carried;
    beginPage();
    const unsigned shards=b.loose();
    row(shards&&b.upgrades<11?Submit+1:ExplainShard,L"Reinforce Estus",
        std::to_wstring(shards)+(shards==1?L" shard":L" shards"));
    // The native strip allows a note only 45% of the row. Refer to
    // the health and mana bar colours here, then name both flasks in full.
    row(b.ashen?Split:ExplainSplit,L"Allot Estus flasks",
        std::to_wstring(b.maximum())+L" red "+std::to_wstring(b.maximum(true))+L" blue");
    row(Main,L"Back");
    show(g,person,L"Bring a shard to make room for another draught. How shall we divide them?");
}
void splitPage(GameController &g,Creature &person,int change) {
    auto &m=chatMenu();const auto &b=g.m_world.m_vigil->carried;
    if(!b.ashen){flaskPage(g,person);return;}
    const int count=int(b.capacity());
    m.split=std::clamp(change?m.split+change:int(b.bag.allotted),0,count);
    beginPage();
    if(m.split<count)row(Bluer,L"Move one to Ashen Estus");
    if(m.split>0)row(Warmer,L"Move one to Estus");
    row(Submit+100+m.split,L"Confirm allotment",mix(count-m.split,m.split));
    row(Flasks,L"Back");
    for(int n=0;n<int(m.choices.size());++n)
        if((change>0&&m.choices[n].ask==Bluer)||(change<0&&m.choices[n].ask==Warmer))
            m.ui.hovered=n;
    show(g,person,L"Estus fills the red bar. Ashen fills the blue. Rest at a fire to refill both flasks.");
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
    show(g,person,k==Andre?L"Let's see what sort of coal you've found.":L"Whose ashes have you brought me?");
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
    if(id==Flasks){flaskPage(g,person);return;}
    if(id==Split||id==Bluer||id==Warmer) {
        splitPage(g,person,id==Split?0:id==Bluer?1:-1);return;
    }
    if(id==Gifts||id==MoreGifts){giftPage(g,person,k,id==MoreGifts);return;}
    if(id>=GiftPreview&&id<GiftPreview+goods::Total) {
        const int item=id-GiftPreview;
        if(!available(v,k,item)){mainPage(g,person);return;}
        beginPage();
        row(Submit+200+item,std::wstring(L"Give ")+goods::book[item].name);row(Gifts,L"Back");
        show(g,person,k==Andre?goods::book[item].tip:L"Leave them with me and I'll find room for the old owner's stock.");
        return;
    }
    if(id==ExplainShard||id==ExplainSplit) {
        beginPage();row(Flasks,L"Back");row(Leave,L"Leave");
        show(g,person,id==ExplainSplit?L"I'll need the ashen flask first. Look by the old sword in the cemetery.":
            v.carried.upgrades>=11?L"That's the last shard she'll take.":L"Bring an Estus Shard when you find one.");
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
    if(arg>=100&&arg<200&&(!v.carried.ashen||arg-100>int(v.carried.capacity()))) {
        flaskPage(g,person);return;
    }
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
