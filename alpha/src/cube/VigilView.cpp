#include "cube/GameController.h"
#include "cube/CustomizationBench.h"
#include "cube/ItemIds.h"
#include "cube/widgets/VoxelWidget.h"
#include "cube/widgets/InventoryWidget.h"
#include "cube/VigilMail.h"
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
    if(i==v.localSite) {
        if(v.localScene==5)return "dawn";
        if(v.localScene==1||v.localScene==4||v.localScene>=6)return "reel";
        if(v.localScene==2||v.localScene==3)return "storm";
    }
    const int stage=phase(v.viewPhases,i);
    if(stage) {
        static constexpr const char *themes[Count]={
            "bronze",nullptr,"rime","loom","coin","font","strike","undertow",
            "lock","flight","font",nullptr,"bronze","rime","strike","witness",
            "pollen","bronze","wings","flight","witness",nullptr,"wings","rime",
            nullptr,"lock",nullptr,"font","wings","strike"};
        static constexpr const char *climax[Count]={
            "undertow",nullptr,"strike","lock","pollen","undertow","bronze","lock",
            "strike","rime","pollen",nullptr,"witness","flight","wings","font",
            "undertow","strike","wings","bronze","hearth",nullptr,"flight","witness",
            nullptr,"wings",nullptr,"coin","witness","bronze"};
        return stage==3?"storm":stage==2?climax[i]:themes[i];
    }
    return i==1?"hearth":nullptr;
}
const wchar_t *verb(int t) {
    const int k=slot(t),i=area(t);
    if(hearth(k))return L"Rest";
    if(k==Shard||k==Find)return L"Pick up";
    if(k==Stone)return L"Read";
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

namespace {
std::wstring reading(const State &v,int page) {
    const auto &r=v.record;
    if(page==0)return stones[v.offeredAt];
    std::wstring text;
    auto item=[&](bool enabled,const wchar_t *name){if(enabled){if(!text.empty())text+=L" / ";text+=name;}};
    if(page==1)return L"Estus Flask   "+std::to_wstring(v.carried.charges)+L"/"+
        std::to_wstring(v.carried.capacity())+L"    Shards   "+std::to_wstring(v.carried.loose());
    if(page==2) {
        item(r.story&Sword,L"Coiled Sword");item(r.story&Banner,L"Small Lothric Banner");
        item(r.story&Doll,L"Small Doll");item(r.story&Basin,L"Basin of Vows");
        item(r.story&ArchiveKey,L"Grand Archives Key");
    } else if(page==3) {
        item(r.bosses&bit(6),L"Watchers");item(r.bosses&bit(10),L"Aldrich");
        item(r.bosses&bit(12),L"Yhorm");item(r.bosses&bit(15),L"Lothric");
        if(!text.empty())text=L"Cinders   "+text;
    } else if(page==4) {
        item(r.quests&Cell,L"Cell Key");item(r.quests&Loretta,L"Loretta's Bone");
        item(r.quests&Armour,L"Catarina Armour");item(r.quests&OldCell,L"Old Cell Key");
        item(r.story&Eyes,L"Eyes of a Fire Keeper");item(r.story&Path,L"Path of the Dragon");
    } else {
        item(r.story&Scrap,L"Painting Scrap");item(r.story&Contraption,L"Contraption Key");
        item(r.story&Envoy,L"Small Envoy Banner");item(r.story&Blood,L"Blood of the Dark Soul");
    }
    return text;
}
void selectNext(State &v,bool reverse=false) {
    if(v.offer==Stone) {
        do {v.choice=(v.choice+(reverse?5:1))%6;}while(reading(v,v.choice).empty());
        return;
    }
    if(!hearth(v.offer)){if(v.offeredAt!=20)v.choice=1-v.choice;return;}
    // Move between districts, showing each one's known fires together.
    int n=(v.choice%Count)*4+v.choice/Count;
    for(int j=1;j<=Fires;++j) {
        int page=(n+(reverse?-j:j)+Fires)%Fires;
        int fire=page/4+Count*(page%4);
        if(travel(v.record,v.offeredFire,fire)){v.choice=fire;return;}
    }
}
std::wstring option(State &v) {
    if(v.offer==Stone)return controls::interactionPrompt("interact",L"Read next")+L"   "+
        controls::interactionPrompt("interact",L"Close",true);
    std::wstring text=hearth(v.offer)?title(v.choice):answer(v.offeredAt,v.offer,v.choice!=0);
    if(v.offer==Andre&&v.choice)text+=L" ("+std::to_wstring(v.carried.loose())+L")";
    if(v.offeredAt!=20||hearth(v.offer))text+=L"   "+controls::interactionPrompt("interact",L"Next");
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
    use.position={sites[i].x()/256,sites[i].y()/256,0};
    if(!wollay::signHomeAction(g,use))return false;
    p.m_interactions.push_back(use);return true;
}
bool input(GameController &g,Creature *npc,Zone::Object *o,bool down,bool was,int ms) {
    auto &v=*g.m_world.m_vigil;auto &p=*g.m_player;
    if(v.localScene==5&&p.m_entityData.hp>0) {
        v.offer=-1;v.pressing=false;g.m_crosshair->setText(L"");return true;
    }
    // Interaction consumes the preceding frame's hover. A director receipt
    // and a bonfire reply can arrive together, before the first pinned hit.
    // Reacquire the same reachable fire across that one-frame boundary.
    auto subject=g.m_hoveredObject;
    if(hearth(v.offer) && valid(v.offeredAt) && p.m_entityData.hp>0 &&
       (p.m_entityData.currentAbility==AbilitySit || v.localScene==6) &&
       (!o || o->unused38!=tag(v.offeredAt,v.offer))) {
        const auto &s=sites[v.offeredAt];
        if(auto *zone=g.m_world.zone(s.x()/256,s.y()/256)) {
            int index=-1;
            for(auto &fire:zone->m_objects) {
                ++index;
                if(fire.unused38!=tag(v.offeredAt,v.offer) ||
                   !g.m_world.canTouch(p.sightPosition(),fire,4.5f))continue;
                o=&fire;npc=nullptr;subject={s.x()/256,s.y()/256,index};break;
            }
        }
    }
    const bool person=npc&&speaker(npc->m_entityData.questZone[2]);
    if(p.m_entityData.hp<=0||(!person&&(!o||!fixture(o->unused38)))) {
        v.offer=-1;v.pressing=false;return false;
    }
    const int t=person?npc->m_entityData.questZone[2]:o->unused38;
    const int i=area(t),k=slot(t);
    const long long who=person?npc->m_id:p.m_id;
    const auto id=person?npc->m_entityData.spawnSlot:subject;
    if(i!=v.offeredAt||v.offer!=k){v.offer=-1;v.pressing=false;}
    if(k==Trophy&&!(v.record.bosses&bit(i))){g.m_crosshair->setText(L"");return true;}
    if(k!=Stone&&!hearth(k)&&v.offer>=0&&!question(i,k,v.record))v.offer=-1;
    const wchar_t *action=person?L"Talk":i==1&&k==Flame&&!(v.record.story&Kindled)?L"Embed sword":verb(t);
    g.m_crosshair->setText(v.offer>=0?option(v):controls::interactionPrompt("interact",action));
    auto send=[&](int arg) {
        Interaction use;
        use.type=person?InteractionTalk:InteractionUseObject;
        use.position=id;use.homeRevision=Request+arg;
        if(wollay::signHomeAction(g,use))p.m_interactions.push_back(use);
    };
    if(v.offer>=0) {
        if(down&&!was){v.pressing=true;v.holding=0;}
        if(down&&v.pressing&&(v.holding+=ms)>=560) {
            if(k!=Stone)send(hearth(k)?v.choice+1:v.choice);
            v.pressing=false;v.offer=-1;
        }
        if(!down&&was&&v.pressing) {
            v.pressing=false;selectNext(v,g.m_inputs[InputKeyShift]!=0);
            g.speakNearby(who,k==Stone?reading(v,v.choice):option(v),true);
        }
    } else if(down&&!was) {
        if((person||k==Ritual)&&question(i,k,v.record)) {
            v.offer=k;v.offeredAt=i;v.choice=0;g.speakNearby(who,k==Stone?reading(v,v.choice):option(v),true);
        } else send(0);
    }
    return true;
}

void receive(GameController &g,const ServerUpdates::ScarPassage &e) {
    auto &v=*g.m_world.m_vigil;
    auto &r=v.record;
    auto &p=*g.m_player;auto &b=p.m_entityData;
    if(e.reply==Receipt+Pack) {
        if(g.m_world.m_client) {
            r.quests=unsigned(std::uint64_t(e.depth)>>32);r.embers=unsigned(e.depth);
            r.paths[1]=unsigned(std::uint64_t(e.deepest)>>32);r.paths[0]=unsigned(e.deepest);
        }
        auto &book=v.carried;
        book.shards=e.discoveries;book.chests=unsigned(e.move);book.honors=unsigned(e.layer);
        book.charges=e.archiveDone&255;book.upgrades=(e.archiveDone>>8)&255;
        book.ashen=(e.archiveDone>>16)&1;book.finds=unsigned(e.anchor);
        return;
    }
    const int i=e.layer;
    if(g.m_world.m_client) {
        r.fires=e.discoveries;r.bosses=unsigned(e.deepest);
        r.gates=unsigned(std::uint64_t(e.deepest)>>32);r.story=unsigned(e.archiveDone);
    }
    v.viewPhases=unsigned(e.move)|(std::uint64_t(e.depth)&0x0fffffff00000000ULL);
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
            (Thrones&bit(i))?L"Cinders of a Lord":i==20?L"Approach the First Flame.":L"A bonfire can now be lit.");
    }
    switch(e.reply-Receipt) {
    case Rested:
        p.stopActions();b.currentAbility=AbilitySit;b.timeSinceAbility=0;b.hp=p.maxHP();
        v.offeredFire=v.choice=v.checkpoint;v.offeredAt=i;
        v.offer=v.choice<Count?Flame:v.choice<2*Count?Trophy:v.choice<3*Count?Trail:Trail2;
        selectNext(v);
        if(v.choice==v.checkpoint){v.offer=-1;say(title(v.checkpoint)+L" · Estus replenished");}
        else say(option(v));
        break;
    case Ascend:case Dismount:case Travelled:case Sealed:case Arrival:
        v.offer=-1;
        if(e.reply!=Receipt+Ascend)p.stopActions();
        b.position=e.position;b.velocity=b.acceleration=b.retreat={0,0,0};
        p.m_fallStartHeight=float(e.position[2]);p.m_drawnPosition=e.position;
        if(downed::isDowned(p))p.m_downAnchor=e.position;
        if(e.reply!=Receipt+Ascend)g.m_cameraFocus=e.position;
        if(e.reply==Receipt+Sealed)say(L"The road is sealed.");
        if(e.reply==Receipt+Travelled)say(title(i));
        break;
    case Drank:
        if(b.hp<=0)return;
        p.stopActions();
        b.actionItem=Item{};b.actionItem.category=ItemCategoryConsumable;
        b.actionItem.id=ConsumableLifePotion;b.actionItem.level=short(b.level);
        b.currentAbility=AbilityDrink;b.timeSinceAbility=0;b.rollTime=0;
        break;
    case Dry:say(L"Estus empty. Rest at a bonfire.");break;
    case Sated:say(L"Already at full health.");break;
    case Smith:
        g.m_voxelWidget->open(bench::Tag);
        g.m_inventoryWidget->setTabIndex(InventoryTabEquipment);
        g.m_voxelWidget->cancelUpgrade();
        g.m_voxelPanel->setVisible(true);g.m_inventoryNode->setVisible(true);
        break;
    case Reinforced:g.speakNearby(e.anchor,L"Take good care of it. Estus now holds "+std::to_wstring(v.carried.capacity())+L" charges.",true);break;
    case Spoken:g.speakNearby(e.anchor,response(i,slot(int(e.anchor)),r),true);break;
    case Read:v.choice=0;v.offer=Stone;v.offeredAt=i;say(stones[i]);break;
    case Busy:say(L"Someone is still fighting or in transit.");break;
    case Empty:say(L"Already taken.");break;
    case Granted:case Remember:say(e.reply==Receipt+Remember?L"Treasure of the fallen":L"Supplies recovered");break;
    case Found:ui_feel::runes(e.anchor==Shard?L"Estus Shard":pickup(i),e.anchor==Shard?L"Take it to Andre at Firelink.":L"");break;
    case Failed:say(L"Could not save. Nothing was spent.");break;
    case Locked:say(locked(e.anchor));break;
    case Missing:
        if(e.anchor==Shard)say(i==11?L"The Mimic still lives.":L"Bring Andre an Estus Shard.");
        else if(e.anchor==Flame)say(L"The shrine needs the Coiled Sword.");
        else if(e.anchor==Find)say(i==14?locked(14):i==16||i==17||i==25?L"Check again after the battle.":L"Already taken.");
        else if(e.anchor==Wheel)say(i==11?locked(17):i==21?locked(22):L"The mechanism is already set.");
        else if(e.anchor==Ritual)say(i==13?L"Emma holds the basin. Return after three lords fall.":L"The altar is still.");
        else say(L"Bring this lord's cinders to the throne.");
        break;
    case Invoked:
        if(e.anchor>=Beacon&&e.anchor<=Beacon3)say(has(r.story,Flames)?L"The way to the Watchers lies open.":L"One tower goes dark.");
        else if(e.anchor==Wheel)say(i==11?L"The mountain draws closer.":i==21?L"The library stairs descend.":i==23?L"The chapel floor shifts.":L"The lift descends to the chapel.");
        else if(e.anchor!=Ritual)say(has(r.quests,0xf0000000u)?L"The thrones are filled. Speak to the Fire Keeper.":L"A lord returns to the throne.");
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
    const bool reveal=v.localScene==1,fall=v.localScene==4;
    if(ending && v.localSite==i) {
        const bool left=(v.record.story&Release)!=0;
        // The last embers scatter across the Kiln. Derive every
        // position from the host's remaining time so a late guest sees the
        // same procession without streaming individual decorative particles.
        if(v.age>0 && before/120!=v.age/120 && g.m_particles.size()<1800) {
            const int beat=(37600-v.age)/120;
            const float time=beat*.12f;
            const auto &site=sites[20];
            for(int j=0;j<4;++j) {
                const int n=beat*4+j;
                const float angle=n*2.399963f;
                const float reach=5.f+float((n*19)%91);
                const float x=(j&1?-1.f:1.f)*(5.f+std::sin(angle)*3.f+reach*.08f);
                const float plume=.55f+float((n*37)%27)*.13f;
                Particle ember;
                ember.type=ParticleGlow;ember.size=.095f+.025f*(n%4);
                ember.lifetime=2100+70*(n%12);
                ember.position={Fixed(site.x()+12)+Fixed(x-11.f*reach/96.f),
                    Fixed(site.y()+56)-Fixed(reach),Fixed(site.z)+Fixed(left?.45f:plume+2.f)};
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
                glint.position={Fixed(site.x()+12)+Fixed(3.f*std::sin(time)),
                                Fixed(site.y()+55)+Fixed(2.f*std::cos(time)),Fixed(site.z+3)};
                g.m_lights.push_back(glint);
            }
        }
        auto caption=[&](int remaining,const wchar_t *line) {
            if(before>=remaining&&v.age<remaining)g.speakNearby(p.m_id,line,true);
        };
        caption(36500,left?L"The Fire Keeper kneels at the edge of the ashes.":L"The last cinder stirs beneath a gauntlet.");
        caption(30500,left?L"She lifts the flame in both hands.":L"A thin thread of flame curls around your wrist.");
        caption(24100,left?L"Above the Kiln the circle of the sun grows dim.":L"The flame spreads across the armour.");
        caption(17800,left?L"The wind carries away the last red sparks.":L"The sun hangs motionless above the thrones.");
        caption(11100,left?L"Far away, in the dark, a new fire may yet awaken.":L"The world has been given a little more time.");
        caption(4800,left?L"The End of Fire":L"To Link the First Flame");
    }
    // Back off smoothly for exceptionally tall bodies with the ordinary
    // collision boom. A deliberate scroll always overrides automatic framing.
    const bool giant=(i==3||i==7||i==8||i==12||i==18||i==19||i==25||i==28) && phase(v.viewPhases,i) && p.m_entityData.hp>0;
    if(!giant || g.m_mapOpen)v.giant=-1;
    else if(v.giant<0) {v.giant=i;v.zoomAnchor=g.m_cameraDistance;}
    else if(!v.camera && std::abs(g.m_cameraDistance-v.zoomAnchor)>.05f)v.giant=Count;
    float extra=0;
    if(giant && v.giant==i) {
        const auto *enemy=g.m_world.creatureByID(0x5647000000000000LL|tag(i,Boss));
        if(enemy) {
            const float gap=plasma::Vector<3,float>(enemy->m_entityData.position-p.m_entityData.position).length();
            const float target=i==28||i==18||(i==19&&phase(v.viewPhases,19)==1)?22.f:i==7||i==12?19.f:16.f;
            extra=std::clamp(target-v.zoomAnchor,0.f,12.f)*std::clamp((42.f-gap)/16.f,0.f,1.f);
        }
    }
    v.zoomOffset+=(extra-v.zoomOffset)*(1.f-std::exp(-float(ms)/200.f));
    bool watch=v.localSite==i&&valid(i)&&v.age>0&&p.m_entityData.hp>0&&!g.m_mapOpen&&g.m_gameScreen->isVisible();
    const bool passage=v.localScene>=6&&v.localScene<=12;
    const bool descent=watch && i==3 && v.localScene==2;
    if(watch&&!ending&&!passage) {
        const auto &s=sites[i];
        const float x=float(p.m_entityData.position[0]-Fixed(s.x())),y=float(p.m_entityData.position[1]-Fixed(s.y()-48));
        watch=x*x+y*y<38*38 && (reveal||fall||descent);
    }
    if(watch) {
        if(!v.camera) {
            v.oldPitch=g.m_targetCameraRotation[0];v.oldYaw=g.m_targetCameraRotation[2];
            v.oldDistance=g.m_cameraDistance;v.camera=true;
        }
        const float length=passage?(v.localScene==8?5600.f:3200.f):ending?37600.f:(reveal||descent)?2300.f:(i==20||i==29)?8200.f:3600.f;
        const float t=std::clamp(1.f-v.age/length,0.f,1.f);
        const float ease=.5f-.5f*std::cos(t*3.14159265f);
        const float arc=std::sin(t*3.14159265f);
        const auto &shot=framing[i];
        if(passage) {
            struct Sweep {float angle,rise,boom;};
            static constexpr Sweep arrival[]={
                {-22,12,-2},{28,24,9},{-12,-19,7},{36,-17,5},{-33,8,4},{26,-16,8},{-28,18,5}};
            const auto track=arrival[v.localScene-6];
            const float north=std::remainder(-v.oldYaw,360.f);
            g.m_targetCameraRotation[2]=v.oldYaw+(.5f*north+track.angle*(1.f-2.f*ease))*arc;
            g.m_targetCameraRotation[0]=v.oldPitch+track.rise*arc;
            g.m_cameraDistance=v.oldDistance+track.boom*arc;
            if(v.localScene==8&&v.age<500&&p.m_entityData.currentAbility==AbilitySit)p.stopActions();
        } else if(descent) {
            // Tip into the shaft as the plate lets go. The two short jolts
            // use the impact and landing times of the host's fall.
            const float strike=std::exp(-std::abs(v.age-1300.f)/85.f);
            const float land=std::exp(-std::abs(v.age-300.f)/75.f);
            g.m_targetCameraRotation[0]=v.oldPitch+arc*(6.f+16.f*ease)
                +(strike+land)*std::sin(v.age*.068f)*3.f;
            g.m_targetCameraRotation[2]=v.oldYaw+arc*(8.f-16.f*ease);
            g.m_cameraDistance=v.oldDistance-arc*2.5f;
        } else if(ending) {
            // The dark disc is over the far arena. Follow the falling light
            // down to the two travelers, then hold the new sky in the frame.
            const float bearing=std::atan2(float(Fixed(sites[i].x())-p.m_entityData.position[0]),
                float(p.m_entityData.position[1]-Fixed(sites[i].y()-48)))*57.2957795f;
            const float swing=(v.record.story&Release?1.f:-1.f)*4.5f*std::sin(6.2831853f*t);
            g.m_targetCameraRotation[2]=v.oldYaw+std::remainder(bearing-v.oldYaw,360.f)*std::clamp(5.f*t,0.f,1.f)+swing;
            g.m_targetCameraRotation[0]=93.f-5.f*arc-2.f*ease;
            g.m_cameraDistance=v.oldDistance+4.f*arc;
        } else {
            const auto *actor=g.m_world.creatureByID(0x5647000000000000LL|tag(i,Boss));
            const auto &site=sites[i];
            const Point focus=actor?actor->m_entityData.position:Point(Fixed(site.x()),Fixed(site.y()-48),Fixed(site.z));
            const auto gap=focus-p.m_entityData.position;
            const float bearing=std::atan2(float(gap[0]),-float(gap[1]))*57.2957795f;
            const float aim=std::clamp(std::remainder(bearing-v.oldYaw,360.f),-44.f,44.f);
            const bool mounted=i==19&&reveal;
            const float sweep=mounted?(24.f-14.f*ease)*arc:
                shot.pan*(fall?-.8f:1.f)*std::sin(t*6.2831853f)*arc;
            g.m_targetCameraRotation[2]=v.oldYaw+aim*arc+sweep;
            g.m_targetCameraRotation[0]=v.oldPitch+(mounted?6.f:reveal?shot.tilt:9.f-shot.tilt*.25f)*arc;
            g.m_cameraDistance=v.oldDistance+(fall?5.f:shot.pull)*arc;
        }
        g.m_cameraDistance=std::clamp(g.m_cameraDistance,4.f,22.f);
    } else if(v.camera) {
        g.m_targetCameraRotation[0]=v.oldPitch;g.m_targetCameraRotation[2]=v.oldYaw;
        g.m_cameraDistance=v.oldDistance;v.camera=false;
    }
    if(!v.age||i!=v.localSite)v.localScene=0;
}
}
