#include "cube/VigilSip.h"
#include "cube/GameController.h"
#include "cube/CustomizationBench.h"
#include "cube/ItemIds.h"
#include "cube/widgets/VoxelWidget.h"
#include "cube/widgets/InventoryWidget.h"
#include "cube/VigilMail.h"
#include "cube/VigilInventory.h"
#include "cube/VigilLand.h"
#include "cube/PartyDowned.h"
#include "cube/TravelerIdentity.h"
#include "cube/NovaUiFeel.h"
#include "cube/ParticleIds.h"
#include "cube/VigilRoster.h"
#include "cube/WollayControls.h"
#include "cube/WollayHome.h"
#include "cube/CreatureIds.h"
#include "plasma/Node.h"
#include <algorithm>
#include <cmath>
#include "cube/VigilForge.h"
#include "VigilBag.inl"
namespace cube::vigil {
// Returning true announces a newly saved award. On retransmission send the
// receipt again, but never credit or display the same item twice.
bool deliver(GameController &g,Item &item) {
    auto &p=*g.m_player;
    const auto id=ticket(item);if(!id.valid())return false;
    auto ack=confirm(id);
    if(!wollay::signHomeAction(g,ack))return false;
    const std::string key=traveler::key("nova/ash/2/earned/",ack.homeOwner)+"/"+
        std::to_string(id.hi)+"/"+std::to_string(id.lo);
    bool found=false;BytesIO received;
    if(!g.m_charactersDatabase.readOptional(key,received,found))return false;
    if(!found) {
        std::memset(item.spirits+Item::SpiritCapacity-2,0,sizeof(id));
        auto prior=p.m_inventory;
        p.m_inventory.add(item);
        received.write(&id,sizeof(id));
        if(!g.persistCharacter(g.m_selectedCharacter,&p,false,key,&received)) {
            p.m_inventory=std::move(prior);return false;
        }
    }
    p.m_interactions.push_back(ack);
    return !found;
}
const char *music(const World &w,const Creature &p) {
    const auto &v=*w.m_vigil;
    const int i=where(p.m_entityData.position);
    if(!valid(i)||p.m_entityData.hp<=0)return nullptr;
    const auto phases=w.m_client?v.viewPhases:v.phases;
    // The entrance is part of the fight. Keep its theme running through
    // transformations, even when several phase messages arrive together.
    if(i==v.localSite && v.age>0 && v.localScene==5)return "dawn";
    if(phase(phases,i) || (i==v.localSite && v.age>0 && v.localScene==1)) {
        static constexpr const char *themes[Count]={
            "oath",nullptr,"tusk","husk","prism","vesper",
            "vow","cairn","kiln","mitre","tide",nullptr,
            "throne","silk","iron","kin","cradle","gauntlet",
            "spire","thunder","crown",nullptr,"pack","veil",
            nullptr,"ember",nullptr,"lance","eclipse","waste"};
        if(themes[i])return themes[i];
    }
    if(i==v.localSite && v.age>0 && (v.localScene==4 || v.localScene>=6))return "reel";
    return i==1?"hearth":nullptr;
}
const wchar_t *verb(int t) {
    const int k=slot(t),i=area(t);
    if(hearth(k))return L"Rest";
    if(k==Shard||k==Find)return L"Pick up";
    if(k==Wheel)return i==11?L"Meditate":L"Turn";
    if(k==Coffer)return L"Open";
    if(k==Ritual)return i==0?L"Draw sword":i==7?L"Touch goblet":i==13?L"Place basin":
        i==19?L"Ring bell":i==20?L"Link fire":L"Touch egg";
    if(k>=Beacon&&k<=Beacon3)return L"Extinguish";
    if(k==Throne4||(k>=Throne&&k<=Throne3))return L"Place cinders";
    if(k>=Passage)return i==2||i==25?L"Raise banner":i==5?L"Touch painting":L"Travel";
    return k>=Lift?L"Ride":L"Unlock";
}

#include "VigilDialogue.inl"

std::wstring fireName(int fire){return title(fire);}
namespace {
std::wstring option(State &v) {
    std::wstring text=answer(v.offeredAt,v.offer,v.choice!=0);
    if(v.offer==Andre&&v.choice)text+=L" ("+std::to_wstring(v.carried.loose())+L")";
    if(v.offeredAt!=20)text+=L"   "+controls::interactionPrompt("interact",L"Next");
    return text+L"   "+controls::interactionPrompt("interact",L"Choose",true);
}
}
bool drink(GameController &g) {
    auto &p=*g.m_player;auto &e=p.m_entityData;
    const int i=where(e.position);
    if(!valid(i)||e.hp<=0||e.stunTime>0||e.currentAbility==AbilityDrink||
       e.currentAbility==AbilityEat||g.m_world.m_vigil->localScene==5)return false;
    Interaction use;
    use.type=InteractionUseObject;use.homeRevision=Drink;
    use.position={int(e.position[0])/256,int(e.position[1])/256,0};
    if(!wollay::signHomeAction(g,use))return false;
    p.m_interactions.push_back(use);return true;
}
bool input(GameController &g,Creature *npc,Zone::Object *o,bool down,bool was,bool pick,int ms) {
    auto &v=*g.m_world.m_vigil;auto &p=*g.m_player;
    if(!v.personalReady || (v.localScene==5&&p.m_entityData.hp>0)) {
        v.offer=-1;v.pressing=false;g.m_crosshair->setText(L"");return true;
    }
    const auto subject=g.m_hoveredObject;
    const bool person=npc&&speaker(npc->m_entityData.questZone[2]);
    if(p.m_entityData.hp<=0||(!person&&(!o||!fixture(o->unused38)))) {
        v.offer=-1;v.pressing=false;return false;
    }
    if(person) {
        v.offer=-1;v.pressing=false;
        g.m_crosshair->setText(controls::interactionPrompt("interact",L"Talk"));
        if(down&&!was)openTalk(g,*npc);
        return true;
    }
    const int t=o->unused38;
    const int i=area(t),k=slot(t);
    const long long who=person?npc->m_id:p.m_id;
    const auto id=person?npc->m_entityData.spawnSlot:subject;
    if(i!=v.offeredAt||v.offer!=k){v.offer=-1;v.pressing=false;}
    if(k==BasinDoor || (k==Trophy&&!(v.record.bosses&bit(i)))){g.m_crosshair->setText(L"");return true;}
    if(v.offer>=0&&!question(i,k,v.record))v.offer=-1;
    const wchar_t *action=person?L"Talk":i==1&&k==Flame&&!(v.record.story&Kindled)?L"Embed sword":
        hearth(k)&&!lit(v.record,fireId(i,k))?L"Light":verb(t);
    g.m_crosshair->setText(v.offer>=0?option(v):controls::interactionPrompt("interact",action));
    auto send=[&](int arg) {
        Interaction use;
        use.type=person?InteractionTalk:InteractionUseObject;
        use.position=id;use.homeRevision=Request+arg;
        if(wollay::signHomeAction(g,use))p.m_interactions.push_back(use);
    };
    if(!person&&pickup(k)) {
        g.m_crosshair->setText(controls::interactionPrompt("pickup",L"Pick up"));
        if(pick)send(0);
        return true;
    }
    if(v.offer>=0) {
        if(down&&!was){v.pressing=true;v.holding=0;}
        if(down&&v.pressing&&(v.holding+=ms)>=560) {
            send(v.choice);
            v.pressing=false;v.offer=-1;
        }
        if(!down&&was&&v.pressing) {
            v.pressing=false;if(v.offeredAt!=20)v.choice=1-v.choice;
            g.speakNearby(who,option(v),true);
        }
    } else if(down&&!was) {
        if((person||k==Ritual)&&question(i,k,v.record)) {
            v.offer=k;v.offeredAt=i;v.choice=0;g.speakNearby(who,option(v),true);
        } else {
            if(hearth(k))v.fireAddress=subject;
            send(0);
        }
    }
    return true;
}

static void stopWatching(State &v) {
    v.watchingSite=-1;v.watching=0;v.watchStep=0;
}
Creature *watchTarget(GameController &g,int step,int *count) {
    if(count)*count=0;
    if(!g.m_world.m_vigil||!g.m_player)return nullptr;
    auto &v=*g.m_world.m_vigil;
    // A boss phase on its own says nothing about surviving teammates.
    // Only an addressed Observer receipt opens this view.
    if(!valid(v.watchingSite))return nullptr;
    if(g.m_player->m_entityData.hp>0||downed::holds(*g.m_player)||!phase(v.viewPhases,v.watchingSite)) {
        stopWatching(v);return nullptr;
    }
    auto eligible=[&](const Creature *p) {
        return p&&p!=g.m_player&&p->m_id&&p->m_id!=g.m_player->m_id&&
               spectatorCandidate(v,*p,v.watchingSite);
    };
    // Keep the selected player across host refreshes and new arrivals.
    // Never retain a creature pointer beyond the world's read lock.
    if(!step&&!count&&v.watching)
        if(auto *p=g.m_world.creatureByID(v.watching);eligible(p))return p;
    Creature *first=nullptr,*last=nullptr,*current=nullptr,*previous=nullptr,*next=nullptr;
    for(const auto &entry:g.m_world.m_creatures) {
        auto *p=entry.second;
        if(!eligible(p))continue;
        if(count)++*count;
        if(!first)first=p;
        last=p;
        if(entry.first==v.watching)current=p;
        else if(entry.first<v.watching)previous=p;
        else if(!next)next=p;
    }
    // The map is ordered by network id. Wrap and advance on a disconnect
    // or death, including the case where the last survivor just disappeared.
    auto *selected=step<0?(previous?previous:last):
                   step==0&&current?current:(next?next:first);
    v.watching=selected?selected->m_id:0;
    return selected;
}
bool observing(GameController &g) {return watchTarget(g)!=nullptr;}
void receive(GameController &g,const ServerUpdates::ScarPassage &e) {
    auto &v=*g.m_world.m_vigil;
    auto &r=v.record;
    auto &p=*g.m_player;auto &b=p.m_entityData;
    if(e.reply==Receipt+Changed) {
        if(goods::projectile(e.layer))throwing[e.anchor]={e.layer,500};
        else if(e.layer<=-int(goods::Skull)&&e.layer>=-int(goods::Hunter)&&e.discoveries) {
            if(e.depth<=0) {
                v.airborne.erase(e.discoveries);
            } else if(e.depth<=2000) {
                auto &cast=v.airborne[e.discoveries];
                cast.kind=-e.layer;cast.at=e.position;cast.age=0;cast.life=int(e.depth);
                cast.velocity={float(e.move)/1024.f,float(e.archiveDone)/1024.f,float(e.deepest)/1024.f};
            }
        }
        return;
    }
    if(e.reply==Receipt+Stores) {
        if(e.layer<0||e.layer>=int(sizeof(Supplies))||e.layer%32)return;
        char bytes[32];
        std::memcpy(bytes,&e.depth,8);std::memcpy(bytes+8,&e.deepest,8);
        std::memcpy(bytes+16,&e.anchor,8);std::memcpy(bytes+24,&e.discoveries,4);
        std::memcpy(bytes+28,&e.archiveDone,4);
        char *at=reinterpret_cast<char *>(&v.carried.bag)+e.layer;
        const int size=(std::min)(32,int(sizeof(Supplies))-e.layer);
        // An identical repair page must not disturb the cursor or rebuild
        // the inventory in the middle of trading, sorting or using the belt.
        if(g.m_world.m_client && r.gifts==unsigned(e.move) && !std::memcmp(at,bytes,size))return;
        std::memcpy(at,bytes,size);
        if(g.m_world.m_client)r.gifts=unsigned(e.move);
        v.inventoryDirty=true;return;
    }
    if(e.reply==Receipt+Pack) {
        if(g.m_world.m_client) {
            r.quests=unsigned(std::uint64_t(e.depth)>>32);r.embers=unsigned(e.depth);
            r.paths[1]=unsigned(std::uint64_t(e.deepest)>>32);r.paths[0]=unsigned(e.deepest);
        }
        auto &book=v.carried;
        book.shards=e.discoveries;book.chests=unsigned(e.move);book.honors=unsigned(e.layer);
        book.charges=e.archiveDone&255;book.upgrades=(e.archiveDone>>8)&255;
        book.ashen=(e.archiveDone>>16)&1;book.finds=unsigned(e.anchor);
        // Pack follows the addressed supply pages on the same ordered
        // connection. The ownership bits can now decide which prompts exist.
        v.personalReady=true;
        return;
    }
    const int i=e.layer;
    if(g.m_world.m_client) {
        r.fires=e.discoveries;r.bosses=unsigned(e.deepest);
        r.gates=unsigned(std::uint64_t(e.deepest)>>32);r.story=unsigned(e.archiveDone);
    }
    const unsigned stamp=r.story^(r.quests*37u)^(r.bosses*137u)^(v.carried.shards*463u)^
        (v.carried.upgrades<<21)^(v.carried.ashen<<14);
    if(v.inventoryDirty||v.inventoryStamp!=stamp) {
        v.inventoryStamp=stamp;
        syncBag(g);
    }
    v.viewPhases=unsigned(e.move)|(std::uint64_t(e.depth)&0x0fffffff00000000ULL);
    if(e.reply==Receipt+Observer) {
        if(!e.anchor||e.anchor==p.m_id||!phase(v.viewPhases,i))stopWatching(v);
        else {
            if(v.watchingSite!=i)stopWatching(v);
            v.watchingSite=i;
            if(!v.watching)v.watching=e.anchor;
            b.hp=0;p.m_downState=downed::Out;
            v.offer=-1;v.panel=State::Closed;v.fromFire=false;
            watchTarget(g);
        }
    } else if(valid(v.watchingSite)&&!phase(v.viewPhases,v.watchingSite)) {
        stopWatching(v);
    }
    if(g.m_world.m_client) {
        v.lowerCourt=(std::uint64_t(e.depth)&LowerCourtFlag)!=0;
        if(v.courtApplied!=brokenCourt(v))v.courtPoll=0;
    }
    if(validFire(int(e.depth&255)))v.carried.checkpoint=v.checkpoint=int(e.depth&255);
    if(e.reply==Receipt+Carriage) {
        if(elevator(i))v.riders[e.anchor]={480,i};
        else v.riders.erase(e.anchor);
        return;
    }
    if(!valid(i))return;
    const int scene=int((e.depth>>8)&255),age=int((e.depth>>16)&65535);
    auto say=[&](const std::wstring &line){g.speakNearby(p.m_id,line,true);};
    if(scene&&i==v.localSite&&scene==v.localScene&&v.age>age+240)v.age=age;
    if(scene&&age>0&&(i!=v.localSite||scene!=v.localScene)) {
        v.localScene=scene;v.localSite=i;v.age=age;
        if(scene==1||scene==5)g.clearNearbySpeech();
        if(scene==8)p.m_entityData.currentAbility=AbilitySit;
        if(scene==4)ui_feel::runes((Thrones&bit(i))?L"Lord of Cinder fallen":L"Victory",
            i==0?L"Coiled Sword":i==5?L"Small Doll":i==29?L"Blood of the Dark Soul":
            (Thrones&bit(i))?L"Cinders of a Lord":L"");
    }
    if(v.panel==State::Allotment&&v.allotPendingMs>0&&
       (e.reply==Receipt+Failed||e.reply==Receipt+Rejected||e.reply==Receipt+Busy)) {
        v.allotPendingMs=0;v.allotFailed=true;
        return;
    }
    switch(e.reply-Receipt) {
    case Rested:
        p.stopActions();b.currentAbility=AbilitySit;b.timeSinceAbility=0;b.hp=p.maxHP();b.mp=1.f;
        v.offeredFire=v.checkpoint;v.offer=-1;
        panelOpen(g);
        break;
    case Ascend:case Dismount:case Travelled:case Sealed:case Arrival:
        v.offer=-1;v.panel=State::Closed;v.fromFire=false;
        if(e.reply!=Receipt+Ascend)p.stopActions();
        b.position=e.position;b.velocity=b.acceleration=b.retreat={0,0,0};
        p.m_fallStartHeight=float(e.position[2]);p.m_drawnPosition=e.position;
        if(downed::isDowned(p))p.m_downAnchor=e.position;
        if(e.reply!=Receipt+Ascend)g.m_cameraFocus=e.position;
        if(e.reply==Receipt+Sealed)say(L"The road is sealed.");
        if(e.reply==Receipt+Travelled) {
            if(e.anchor==1){b.hp=p.maxHP();b.mp=1.f;}
            g.clearNearbySpeech();
        }
        break;
    case Drank:
        if(b.hp<=0 || (e.anchor!=goods::Estus && e.anchor!=goods::Ashen))return;
        b.actionItem=Item{};b.actionItem.category=ItemCategoryConsumable;
        b.actionItem.id=e.anchor==goods::Ashen?ConsumableManaPotion:ConsumableLifePotion;
        b.actionItem.level=short(b.level);
        b.actionItem.modifier=e.anchor==goods::Ashen?0x56474632u:0x56474631u;
        v.sip=b.actionItem.cooldown();v.sipId=int(e.anchor);
        b.currentAbility=AbilityDrink;b.timeSinceAbility=0;b.rollTime=0;
        break;
    case Dry:say(L"The flask is empty.");break;
    case Sated:say(e.anchor==goods::Ashen?L"Already at full mana.":L"Already at full health.");break;
    case Used:{
        const int n=int(e.anchor);if(unsigned(n)>=goods::Total||b.hp<=0)break;
        switch(n) {
        case goods::Ember:case goods::Divine:b.hp=p.maxHP();break;
        case goods::Hidden:b.mp=1.f;break;
        case goods::Repair:b.blockPower=1.f;p.m_stamina=1.f;break;
        case goods::Brew:b.hp=(std::min)(p.maxHP(),b.hp+p.maxHP()*.35f);break;
        case goods::Shiv:b.mp=(std::max)(0.f,b.mp-.09f);break;
        case goods::Branch:v.effects[n]=120000;break;
        case goods::Bud:case goods::Blossom:
            v.effects[goods::Bud]=v.effects[goods::Blossom]=0;v.effects[n]=60000;break;
        }
        if(goods::projectile(n)) {
            throwing[p.m_id]={n,500};
        }
        if(n>=goods::Soul0)ui_feel::runes(L"+"+std::to_wstring(goods::book[n].copper)+L" copper");
        break;
    }
    case Tempered:ui_feel::runes(L"Weapon tempered");break;
    case Purchased:ui_feel::runes(goods::book[std::clamp(int(e.anchor),0,int(goods::Total)-1)].name);break;
    case Rejected:say(L"Cannot use that now.");break;
    case Smith:
        g.clearNearbySpeech();
        g.m_voxelWidget->open(bench::Tag);
        g.m_inventoryWidget->setTabIndex(InventoryTabEquipment);
        g.m_voxelWidget->cancelUpgrade();
        g.m_voxelPanel->setVisible(true);g.m_inventoryNode->setVisible(true);
        break;
    case Handed:g.speakNearby(e.anchor,L"Leave it with me. You can see what it unlocks now.",true);break;
    case Prepared:
        if(v.panel==State::Allotment&&v.allotSmith==e.anchor) {
            v.panel=State::Closed;v.buttons.clear();v.allotPendingMs=0;
        }
        break;
    case Reinforced:g.speakNearby(e.anchor,L"Take good care of it. Estus now holds "+std::to_wstring(v.carried.capacity())+L" charges.",true);break;
    case Spoken:
        g.speakNearby(e.anchor,response(i,slot(int(e.anchor)),r),true);
        break;
    case Busy:say(L"Someone is still fighting or in transit.");break;
    case Empty:say(L"Already taken.");break;
    case Granted:case Remember:
        // The native pickup stream already names and shows each award.
        break;
    case Found:
        v.details=pickId(v,i,int(e.anchor));
        if(v.details<int(Relic::Total))v.flash=2600;
        else if(v.details<goods::Total)ui_feel::runes(goods::book[v.details].name);
        break;
    case Failed:say(L"Could not save. Nothing was spent.");break;
    case Locked:say(locked(e.anchor));break;
    case Missing:
        if(e.anchor==Shard)say(i==11?L"The chest stirs.":L"No Estus Shard.");
        else if(e.anchor==Flame)say(L"A hollow in the ashes.");
        else if(e.anchor==Find)say(i==14?locked(14):i==16||i==17||i==25?L"Something stirs nearby.":L"Already taken.");
        else if(e.anchor==Wheel)say(i==11?locked(17):i==21?locked(22):L"The mechanism is already set.");
        else if(e.anchor==Ritual)say(i==13?L"The basin is missing.":L"The altar is still.");
        else say(L"This throne stands empty.");
        break;
    case Invoked:
        if(e.anchor>=Beacon&&e.anchor<=Beacon3)say(has(r.story,Flames)?L"The last flame dies out.":L"One tower goes dark.");
        else if(e.anchor==Wheel)say(i==11?L"The mountain draws closer.":i==21?L"The library stairs descend.":i==23?L"The chapel floor shifts.":L"The lift descends to the chapel.");
        else if(e.anchor!=Ritual)say(has(r.quests,0xf0000000u)?L"The thrones are filled.":L"A lord returns to the throne.");
        break;
    case Opened:ui_feel::runes(L"Passage opened");break;
    }
}

#include "VigilReel.inl"

// The host gives the time left in each shot. All tracks use the ordinary collision
// boom, and return control before a windup can land. Never take the view on a revive.
void view(GameController &g,int ms) {
    auto &v=*g.m_world.m_vigil;
    if(!g.m_player)return;
    auto &p=*g.m_player;
    auto &action=p.m_entityData;
    const bool drinking=action.currentAbility==AbilityDrink&&
       (flask(action.actionItem,false)||flask(action.actionItem,true));
    for(auto it=throwing.begin();it!=throwing.end();) {
        if((it->second.remaining-=ms)<=0)it=throwing.erase(it);else ++it;
    }
    for(auto it=v.airborne.begin();it!=v.airborne.end();) {
        auto &cast=it->second;
        cast.age+=ms;
        if(cast.age>=cast.life||cast.age>230)it=v.airborne.erase(it);
        else ++it;
    }
    if(!drinking)v.sip=0;
    if(action.hp>0) {
        for(auto &d:v.effects)d=(std::max)(0,d-ms);
        if(v.effects[goods::Bud]||v.effects[goods::Blossom])
            p.m_stamina=(std::min)(1.f,p.m_stamina+ms*(v.effects[goods::Bud]?.00017f:.00011f));
        if(action.currentAbility||action.stunTime>0)v.effects[goods::Branch]=0;
        if(v.effects[goods::Branch])p.m_stealth=1.f;
        int n=smith::find(v.carried.bag,smith::identity(action.equipment.weaponRight));
        if(n>=0) {
            int gem=v.carried.bag.work[n].gem;
            if(gem==goods::Simple)action.mp=(std::min)(1.f,action.mp+ms*.000013f);
            if(gem==goods::Blessed)action.hp=(std::min)(p.maxHP(),action.hp+ms*p.maxHP()*.000003f);
        }
    } else {v.sip=0;for(auto &d:v.effects)d=0;}
    if(drinking&&
       action.timeSinceAbility>=action.actionItem.cooldown()) {
        action.currentAbility=AbilityNone;
        action.actionItem=Item{};
    }
    const int i=where(p.m_entityData.position);
    if(g.m_world.m_client && (brokenCourt(v)||v.courtApplied) && (v.courtPoll-=ms)<=0) {
        setGreatwoodCourt(g.m_world,brokenCourt(v));
        v.courtApplied=brokenCourt(v);v.courtPoll=320;
    }
    for(auto it=v.riders.begin();it!=v.riders.end();) {
        if((it->second.first-=ms)<=0)it=v.riders.erase(it);
        else ++it;
    }
    motes(g,v,i,ms);
    int before=v.age;
    v.age=(std::max)(0,v.age-ms);
    const bool ending=v.localScene==5;
    if(ending && v.localSite==i) {
        const bool left=(v.record.story&Release)!=0;
        // The last embers scatter across the Kiln. Derive every
        // position from the host's remaining time so a late guest sees the
        // same procession without streaming individual decorative particles.
        if(v.age>0 && before/120!=v.age/120 && g.m_particles.size()<1800) {
            const int beat=(37600-v.age)/120;
            const float time=beat*.12f;
            const auto &site=sites[20];
            const auto keeper=npc(20,0);
            const Pad flame{0,-18};
            // Coals at the handoff continue to burn after the interactable
            // sword disappears. The Keeper's coals dwindle as the light goes.
            const Pad source=left?keeper:flame;
            const float power=left?std::clamp((v.age-10100.f)/15400.f,0.f,1.f):
                .6f+.4f*std::sin((std::min)(time,29.f)*.108f);
            for(int n=0;n<7&&power>.01f;++n) {
                float a=time*3.f+n*2.4f;
                const float radius=.11f+.09f*(n%4);
                Particle spark{};
                spark.type=ParticleGlow;spark.lifetime=540+110*(n%4);
                spark.size=(.09f+.045f*(n%3))*power;
                spark.position={Fixed(site.x()+source.x)+Fixed(.5f+radius*std::cos(a)),
                    Fixed(site.y()+source.y)+Fixed(.5f+radius*std::sin(a)),
                    Fixed(site.z)+Fixed(left?1.55f:.25f)};
                spark.startPosition=spark.position;
                spark.color={1.f,n%2?.75f:.32f,.09f,.94f};
                spark.velocity={.11f*std::sin(a),-.16f,power*(1.23f+.62f*(n%4))};
                spark.spin={.23f,.33f,a};
                g.m_particles.push_back(spark);
            }
            for(int j=0;j<4;++j) {
                const int n=beat*4+j;
                const float angle=n*2.399963f;
                const float reach=float((n*19)%97)/96.f;
                const float x=(j&1?-1.f:1.f)*(2.5f+std::sin(angle)*1.5f+reach*4.f);
                const float plume=.55f+float((n*37)%27)*.13f;
                Particle ember;
                ember.type=ParticleGlow;ember.size=.095f+.025f*(n%4);
                ember.lifetime=2100+70*(n%12);
                ember.position={Fixed(site.x()+keeper.x)+Fixed(x+(flame.x-keeper.x)*reach),
                    Fixed(site.y()+keeper.y)+Fixed((flame.y-keeper.y)*reach),Fixed(site.z)+Fixed(left?.45f:plume+2.f)};
                ember.startPosition=ember.position;
                ember.color=left?plasma::Vector<4,float>(1.f,.80f,.42f,.92f):
                    plasma::Vector<4,float>(1.f,.39f,.13f,.88f);
                ember.velocity={.42f*std::cos(angle),-.62f,left?plume:-.72f};
                ember.spin={.3f,1.4f,.7f};
                g.m_particles.push_back(ember);
            }
            if(beat%4==0) {
                Light glint{};glint.radius=8.f;glint.duration=1170;
                glint.color=left?plasma::Vector<3,float>(.66f,.54f,.32f):plasma::Vector<3,float>(.54f,.24f,.08f);
                glint.color*=power;
                glint.position={Fixed(site.x()+source.x)+Fixed(1.3f*std::sin(time)),
                                Fixed(site.y()+source.y)+Fixed(1.2f*std::cos(time)),Fixed(site.z+2)};
                g.m_lights.push_back(glint);
            }
        }
        if(before>=4800&&v.age<4800)ui_feel::runes(left?L"The End of Fire":L"To Link the First Flame");
    }
    // In-world reveals, footsteps, falls, dialogue and victories leave
    // the player's orbit, tilt and zoom untouched. Only the explicitly
    // chosen final rite has a camera track.
    if(v.localScene==8&&v.age<500&&action.currentAbility==AbilitySit)p.stopActions();
    if(ending && v.localSite==i && v.age>0 && action.hp>0 && !g.m_mapOpen && g.m_gameScreen->isVisible()) {
        if(!v.camera) {
            v.oldPitch=g.m_targetCameraRotation[0];v.oldYaw=g.m_targetCameraRotation[2];
            v.oldDistance=g.m_cameraDistance;v.camera=true;
        }
        const float t=std::clamp(1.f-v.age/37600.f,0.f,1.f);
        {
            // The last gesture plays just above the knees. Sweep around
            // the actual offering instead of pointing at the distant throne.
            const bool keeper=(v.record.story&Release)!=0;
            const auto altar=keeper?npc(20,0):Pad{0,-18};
            const auto &site=sites[20];
            const auto &body=p.m_entityData;
            const float dx=float(Fixed(site.x()+altar.x)-body.position[0])+.5f;
            const float dy=float(Fixed(site.y()+altar.y)-body.position[1])+.5f;
            const float distance=std::hypot(dx,dy);
            const float nearAngle=distance>.05f?std::atan2(dx,-dy)*57.2957795f:v.oldYaw;
            const float bearing=std::atan2(float(Fixed(site.x())-body.position[0]),
                float(body.position[1]-Fixed(site.y()-48)))*57.2957795f;
            auto sweep=[&](float from,float to) {
                const float u=std::clamp((t-from)/(to-from),0.f,1.f);
                return u*u*(3.f-2.f*u);
            };
            const float enter=sweep(0.f,.14f),depart=sweep(.53f,.78f);
            const float close=enter-depart;
            const float offset=(std::min)(keeper?.46f:.29f,2.3f/(std::max)(.01f,distance));
            v.ceremonyX=close*dx*offset;
            v.ceremonyY=close*dy*offset;
            v.ceremonyZ=-close*(.5f*body.appearance.size[2]+.32f);
            const float side=nearAngle-(keeper?72.f:89.f);
            const float turn=v.oldYaw+std::remainder(side-v.oldYaw,360.f)*enter-
                (keeper?30.f:47.f)*sweep(.075f,.52f);
            const float orbit=turn+std::remainder(bearing-turn,360.f)*depart;
            const float restore=sweep(.935f,1.f);
            g.m_targetCameraRotation[2]=orbit+std::remainder(v.oldYaw-orbit,360.f)*restore;
            const float pitch=v.oldPitch+(105.f-v.oldPitch)*enter-7.f*sweep(.09f,.47f)-11.f*depart;
            g.m_targetCameraRotation[0]=pitch+(v.oldPitch-pitch)*restore;
            const float distanceShot=keeper?10.3f:8.8f;
            const float boom=v.oldDistance+(distanceShot-v.oldDistance)*enter+
                            (14.f-distanceShot)*depart;
            g.m_cameraDistance=boom+(v.oldDistance-boom)*restore;
        }
        g.m_cameraDistance=std::clamp(g.m_cameraDistance,4.f,22.f);
    } else if(v.camera) {
        g.m_targetCameraRotation[0]=v.oldPitch;g.m_targetCameraRotation[2]=v.oldYaw;
        g.m_cameraDistance=v.oldDistance;v.camera=false;
    }
    if(!v.age||i!=v.localSite)v.localScene=0;
}
}
