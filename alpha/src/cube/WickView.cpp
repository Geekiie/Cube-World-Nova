#include "cube/GameController.h"
#include "cube/WickMail.h"
#include "cube/TravelerIdentity.h"
#include "cube/NovaUiFeel.h"
#include "cube/ParticleIds.h"
#include "cube/WickRoster.h"
#include "cube/WollayControls.h"
#include "cube/WollayHome.h"
#include "cube/CreatureIds.h"
#include "plasma/Node.h"
#include <algorithm>
#include <cmath>
namespace cube::wick {
// Returning true announces a newly saved award. On retransmission send the
// receipt again, but never credit or display the same item twice.
bool deliver(GameController &g,Item &item) {
    if(!g.m_player||!active(g.m_world))return false;
    auto &p=*g.m_player;
    const auto id=ticket(item);if(!id.valid())return false;
    auto ack=confirm(id);
    if(!wollay::signHomeAction(g,ack))return false;
    const std::string key=traveler::key(id.legacy()?"nova/vigil/earned/":
        standalone()?"nova/wick/campaign/1/earned/":"nova/wick/1/earned/",ack.homeOwner)+"/"+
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
    if(!active(w))return nullptr;
    const auto &v=*w.m_wick;
    const int i=where(p.m_entityData.position);
    if(!valid(i)||p.m_entityData.hp<=0)return nullptr;
    if(i==v.localSite && v.age>0) {
        if(v.localScene==5)return "dawn";
        if(v.localScene==1||v.localScene==4)return "reel";
        if(v.localScene==2||v.localScene==3)return "storm";
    }
    const int stage=phase(w.m_client?v.viewPhases:v.phases,i);
    if(stage) {
        static constexpr const char *themes[Count]={
            "bronze",nullptr,"coin","flight","loom","pollen","undertow",
            "rime","lock","strike","font","wings","witness",nullptr};
        return stage==3?"storm":themes[i];
    }
    return i==1?"hearth":nullptr;
}
const wchar_t *verb(int t) {
    switch(slot(t)) {
    case Flame:return L"Rest";
    case Coffer:return L"Open";
    case Wheel:return L"Turn";
    default:return slot(t)>=Lift?L"Ride":L"Unlock";
    }
}


namespace {
std::wstring title(int i) {
    if(!valid(i))return {};
    const std::string a=sites[i].name;
    return {a.begin(),a.end()};
}
constexpr const wchar_t *voices[Count]={
    L"Vale tends the dead beyond these trees. Mind the pause when the blade is high. Then take the gate behind Vale.",
    L"Iron beyond the Mint, rain past Tiltmarket. Take one stretch of each road. Come back by the flames before the climb gets steep.",
    L"I copied the names before the Regent could scrape them off. Take this leaf to Jory in the gaol.",
    L"I used to fly a kite from here. Beyond Osprey there's a hoist down to the gaol. The stairs are sound, too.",
    L"The tailor tied a thread to every door she closed. Step across the threads before she draws them tight.",
    L"My boat carried a bell. Find Io where they buried the oars. Tell her whether the drowned should hear it again.",
    L"I kept the ferrier's bell. A little river still runs inside it.",
    L"Hold both tallies against the frost. See the child on the far shore? She has been waiting for a witness.",
    L"That hand in the ledger is mine. The guards made me write the names. My own was last.",
    L"Anvil turned a day's work into a lifetime's debt. Break his hammer. Then let me see what Jory chose.",
    L"Mother keeps each drop behind a different pane. When the glass breaks, bring word of the bell.",
    L"We moult once in a century. The feather you carry will outlast the towers. The wheel here winds a second road to the city.",
    L"I drew a door for the Witness. Please help me open it.",
    L"Two channels, one dry basin. Bring iron and rain to the ice grille. The wheel behind me opens the way home."
};
const wchar_t *response(int i,const Record &r) {
    const unsigned s=r.story;
    switch(i) {
    case 0:
        if(r.bosses&bit(0))return L"Vale is at rest. The old iron gate beyond the graves opens to the House of Wicks.";
        break;
    case 3:
        if(r.bosses&bit(3))return L"There went the last kite. The hoist beside Osprey's gate will take you down to the cells.";
        break;
    case 4:
        if(r.bosses&bit(4))return L"We can open the shutters again. Follow the yellow leaves to the mire. Linn may need a hand.";
        break;
    case 7:
        if(r.bosses&bit(7))return L"The ice is singing. The far door leads to the Unlit Sea. Speak to the child by the lamp.";
        break;
    case 13:
        if(has(r.bosses,Both))return s&Return?L"Two tallies, two roads. Cross the basin to the ice or follow the spillway back to the house.":L"Iron and rain. The frost will yield to you now. Behind those ribs is a wheel that opens the way home.";
        break;
    case 1:
        if(s&Release)return L"The sun came up without a wick. I think I shall plant the garden again.";
        if(s&Inherit)return L"The lamps are full, and there is a new name over the door. Yours.";
        if((r.bosses&bit(2))&&!(r.bosses&bit(4)))return L"The Mint has fallen. Head east through Tiltmarket before taking on the Hold.";
        if((r.bosses&bit(4))&&!(r.bosses&bit(2)))return L"Try the Mint to the west. Carry its names to the prisoners before you climb higher.";
        if((r.bosses&bit(3))&&!(r.bosses&bit(5)))return L"Try the mire before you go through the prison. The yellow banks are safest at the edges.";
        if((r.bosses&bit(5))&&!(r.bosses&bit(3)))return L"The banner over the western keep is still flying. Pull it down before you face the crypts.";
        if(has(r.bosses,Both))return L"Cross the cistern to the ice grille. Take both tallies into the frost and look for a way through to the sea.";
        break;
    case 2:
        if(s&Iron)return s&Publish?L"They read the names from every roof this morning. Even the king's.":L"The ink is gone. I can use the paper for letters now.";
        break;
    case 5:
        if(s&Rain)return s&Ring?L"They came to the water when the bell rang. I had to make five trips.":L"For the first time, the water was still enough to see the stars.";
        break;
    case 6:
        if(s&Ring)return L"Then I shall ring it. Take this clapper to Vesper in the basilica when Mother falls.";
        if(s&Bury)return L"I'll bury it in the ballast. Take the quiet reed to Vesper when Mother falls.";
        if(!(s&Ferry))return L"I kept the ferrier's bell. Find Linn by the mire fire. Ask what became of the boat.";
        break;
    case 8:
        if(s&Publish)return L"Take the names to Vey at the foundry. Have him stamp them on every coin.";
        if(s&Forgive)return L"Take this blank leaf to Vey at the foundry. Ask him to melt the dies.";
        if(!(s&Copy))return L"Bess kept a second ledger at the Mint. Bring me a leaf. I can read her hand.";
        break;
    case 9:
        if(s&Iron)return s&Publish?L"I've struck the first coin. Here. Let every hand that spends it bear witness.":L"I poured the dies into the river. I saved a little silver for you.";
        break;
    case 10:
        if(s&Rain)return s&Ring?L"Listen. A thousand oars coming home. Take this for the crossing.":L"The last boat slipped away in silence. Take this for the crossing.";
        break;
    case 11:
        if(!(r.bosses&bit(i)))return L"The oldest of us has slept through three kingdoms. Tread lightly around the nests.";
        break;
    case 12:
        if(s&Release)return L"The door is open. Is it morning already?";
        if(s&Inherit)return L"Your shadow holds the door now. The city will have another winter.";
        break;
    }
    return voices[i];
}
// The old valley's local histories survive in the voices of the people
// who lived through them. Only repeat conversations can tell a memory.
// A change of quest, guardian or speaker always gets the scripted line.
const wchar_t *conversation(State &v,int i) {
    static constexpr const wchar_t *memories[Count]={
    L"One small jar of oil for every name. When a jar runs dry, plant an apple tree.",
    nullptr,
    L"Pay the king in daylight. Pay the mint in years. Under the last line someone has written the same name eighty times.",
    L"The kestrels came home without their messages. A narrow brass tube still hangs from each claw.",
    L"We stitched the roofs together to keep the street from parting. In the end the street held. The stitches took the houses.",
    nullptr,
    L"Oars in pairs, names in threes. The last seat in every boat was for a jar of oil.",
    L"The tax froze halfway down the aqueduct. In the ice you can see the shape of every hand that poured it.",
    L"They fitted pipes to the cells to hear us whisper. I used mine to teach the child next door to sing.",
    nullptr,
    L"All the rain in this basin fell on the same afternoon. Tip the bowl and the afternoon begins again.",
    nullptr,
    L"On the last page, in the margin, a small unsteady hand has drawn an open door.",
    nullptr,
    };
    const auto &r=v.record;
    if(v.lastSpeaker==i && v.lastStory==r.story && v.lastBosses==r.bosses && memories[i]) {
        v.lastSpeaker=-1;
        return memories[i];
    }
    v.lastSpeaker=i;v.lastStory=r.story;v.lastBosses=r.bosses;
    return response(i,r);
}
bool question(int i,const Record &r) {
    const unsigned s=r.story;
    return (i==8&&(s&Copy)&&!(s&(Publish|Forgive)))||
           (i==6&&(s&Ferry)&&!(s&(Ring|Bury)))||
           (i==12&&(r.bosses&bit(12))&&!(s&End));
}
const wchar_t *answer(int i,bool second) {
    if(i==8)return second?L"Forgive the debts":L"Print the names";
    if(i==6)return second?L"Bury the bell":L"Ring the bell";
    return second?L"Let the oil run out":L"Keep the lamps";
}
void offer(GameController &g,State &v,long long who) {
    std::wstring text=v.offer==Flame?L"Travel to "+title(v.choice):std::wstring(answer(v.offeredAt,v.choice!=0));
    text+=L"?  "+controls::interactionPrompt("interact",L"Next")+L"  "+controls::interactionPrompt("interact",L"Choose",true);
    g.speakNearby(who,text,true);
}
void selectNext(State &v) {
    if(v.offer!=Flame){v.choice=1-v.choice;return;}
    for(int j=1;j<=Count;++j) {
        int n=(v.choice+j)%Count;
        if(travel(v.record,v.offeredAt,n)){v.choice=n;return;}
    }
}
}

bool input(GameController &g,Creature *npc,Zone::Object *o,bool down,bool was,int ms) {
    if(!g.m_player||!active(g.m_world))return false;
    auto &v=*g.m_world.m_wick;
    auto &p=*g.m_player;
    const int districtId=where(p.m_entityData.position);
    if(!valid(districtId)){
        v.offer=-1;v.pressing=false;return false;
    }
    if(v.localSite==districtId&&v.localScene==5&&v.age>0&&p.m_entityData.hp>0) {
        v.offer=-1;v.pressing=false;g.m_crosshair->setText(L"");return true;
    }
    const bool person=npc&&speaker(npc->m_entityData.questZone[2]);
    if(p.m_entityData.hp<=0 || (!person&&(!o||!fixture(o->unused38)))) {
        v.offer=-1;v.pressing=false;return false;
    }
    const int t=person?npc->m_entityData.questZone[2]:o->unused38;
    const int i=area(t),k=slot(t);
    if(i!=districtId){v.offer=-1;v.pressing=false;return false;}
    const long long who=person?npc->m_id:p.m_id;
    const auto id=person?npc->m_entityData.spawnSlot:g.m_hoveredObject;
    if(i!=v.offeredAt||v.offer!=k){v.offer=-1;v.pressing=false;}
    if(person&&v.offer>=0&&!question(i,v.record))v.offer=-1;
    if(v.offer<0)g.m_crosshair->setText(controls::interactionPrompt("interact",person?L"Talk":verb(t)));
    else {
        const auto text=v.offer==Flame?title(v.choice):std::wstring(answer(i,v.choice!=0));
        g.m_crosshair->setText(text+L"   "+controls::interactionPrompt("interact",L"Next")+L"   "+
                               controls::interactionPrompt("interact",L"Choose",true));
    }
    auto send=[&](int arg){
        Interaction use;
        use.type=person?InteractionTalk:InteractionUseObject;
        use.position=id;use.homeRevision=Request+arg;
        if(wollay::signHomeAction(g,use))p.m_interactions.push_back(use);
    };
    if(v.offer>=0) {
        if(down&&!was){v.pressing=true;v.holding=0;}
        if(down&&v.pressing&&(v.holding+=ms)>=560) {
            send(v.offer==Flame?v.choice+1:v.choice);
            v.pressing=false;v.offer=-1;
        }
        if(!down&&was&&v.pressing){v.pressing=false;selectNext(v);offer(g,v,who);}
    } else if(down&&!was) {
        if(person&&question(i,v.record)) {
            v.offer=k;v.offeredAt=i;v.choice=0;
            g.speakNearby(who,i==12?L"Keep the lamps and take the Witness's place? Or shall we let the last jar run dry?":
                i==6?L"Ring the bell to call them home, or bury it to give them peace?":
                     L"Shall we print every name or let every debt go?",true);
        } else send(0);
    }
    return true;
}

void receive(GameController &g,const ServerUpdates::ScarPassage &e) {
    if(!g.m_player||!active(g.m_world)||e.player!=g.m_player->m_id||
       e.worldSeed!=g.m_world.getSeed()||(e.reply&0xffff0000)!=Receipt)return;
    auto &v=*g.m_world.m_wick;
    auto &p=*g.m_player;
    auto &b=p.m_entityData;
    const int i=e.layer;
    if(g.m_world.m_client) {
        v.record.fires=e.discoveries;v.record.bosses=unsigned(e.deepest);
        v.record.gates=unsigned(e.deepest>>32);v.record.story=unsigned(e.archiveDone);
    }
    v.viewPhases=unsigned(e.move);
    if(valid(int(e.depth&255)))v.checkpoint=int(e.depth&255);
    if(e.reply==Receipt+Carriage) {
        if(i==6 || i==7)v.riders[e.anchor]={480,i};
        else v.riders.erase(e.anchor);
        return;
    }
    if(!valid(i))return;
    const int current=where(b.position);
    const int notice=e.reply-Receipt;
    if(!valid(current)&&notice!=Travelled&&notice!=Dismount&&notice!=Sealed)return;
    if(notice==Sync&&i!=current)return;
    const int scene=int((e.depth>>8)&255);
    const int age=int(e.depth>>16);
    auto say=[&](const std::wstring &line){g.speakNearby(p.m_id,line,true);};
    if(scene && i==v.localSite && scene==v.localScene && v.age>age+240)v.age=age;
    if(scene && age>0 && (i!=v.localSite||scene!=v.localScene)) {
        v.localScene=scene;v.localSite=i;v.age=age;
        // The native boss band already carries the guardian's name.
        if(scene==1 || scene==5)g.clearNearbySpeech();
        if(scene==4 && (i==9||i==10))ui_feel::runes(i==9?L"Iron Tally":L"Rain Tally");
    }
    switch(e.reply-Receipt) {
    case Rested:
        p.stopActions();b.currentAbility=AbilitySit;b.timeSinceAbility=0;b.hp=p.maxHP();
        v.offer=Flame;v.offeredAt=i;v.choice=i;selectNext(v);
        if(v.choice==i){v.offer=-1;say(title(i)+L". The flame remembers me.");}
        else offer(g,v,p.m_id);
        break;
    case Ascend:case Dismount:case Travelled:case Sealed:
        v.offer=-1;
        if(e.reply!=Receipt+Ascend)p.stopActions();
        b.position=e.position;b.velocity=b.acceleration=b.retreat={0,0,0};
        p.m_fallStartHeight=float(e.position[2]);p.m_drawnPosition=e.position;
        if(e.reply!=Receipt+Ascend)g.m_cameraFocus=e.position;
        if(e.reply==Receipt+Sealed)say(L"The road is sealed. The chain still holds.");
        if(e.reply==Receipt+Travelled){b.hp=p.maxHP();say(title(i));}
        break;
    case Spoken:g.speakNearby(e.anchor,conversation(v,i),true);break;
    case Busy:say(L"Someone is still fighting. The flame will wait.");break;
    case Empty:say(L"Only the lining remains.");break;
    case Granted:case Remember:say(i==6?L"Scratched inside the lid, a wheel behind the ribs of the dry cistern.":
        e.reply==Receipt+Remember?L"A keepsake, still warm.":L"Someone left this for the road.");break;
    case Failed:say(L"The record could not be saved. Nothing was spent.");break;
    case Locked:say(e.anchor==-1?L"The chain is fast on the far side.":
        e.anchor==14||e.anchor==10?L"Both tallies are needed. Iron from the foundry, rain from the basilica.":
        e.anchor==9?L"A chain runs from the lock to the east side of the foundry.":
        e.anchor==shortcut?L"The wheel is on the cistern side.":L"The guardian still holds this road.");break;
    case Opened:ui_feel::runes(L"The chain falls free.");break;
    }
}


// The host gives the time left in each shot. All tracks use the ordinary collision
// boom, and return control before a windup can land. Never take the view on a revive.
void view(GameController &g,int ms) {
    if(!g.m_player||!active(g.m_world))return;
    auto &v=*g.m_world.m_wick;
    auto &p=*g.m_player;
    const int i=where(p.m_entityData.position);
    for(auto it=v.riders.begin();it!=v.riders.end();) {
        if((it->second.first-=ms)<=0)it=v.riders.erase(it);
        else ++it;
    }
    if(!valid(i)) {
        v.offer=-1;v.pressing=false;v.localScene=0;v.localSite=-1;v.age=0;
        v.giant=-1;v.zoomOffset=0;v.lastSpeaker=-1;
        if(v.camera) {
            g.m_targetCameraRotation[0]=v.oldPitch;g.m_targetCameraRotation[2]=v.oldYaw;
            g.m_cameraDistance=v.oldDistance;v.camera=false;
        }
        return;
    }
    int before=v.age;
    v.age=(std::max)(0,v.age-ms);
    const bool ending=v.localScene==5;
    const bool reveal=v.localScene==1,fall=v.localScene==4;
    if(ending && v.localSite==i) {
        const bool left=(v.record.story&Release)!=0;
        // The rows of votives light in waves across the sea. Derive every
        // position from the host's remaining time so a late guest sees the
        // same procession without streaming individual decorative particles.
        if(v.age>0 && before/120!=v.age/120 && g.m_particles.size()<1800) {
            const int beat=(37600-v.age)/120;
            const float time=beat*.12f;
            const auto &site=sites[12];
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
        caption(36500,left?L"The child lifted the stopper. The last drop fell upward.":L"The child brought a match. We gave the house our shadows.");
        caption(30500,(v.record.story&Iron)?((v.record.story&Publish)?L"A hundred names glittered under the water.":L"One white leaf floated out of the Mint."):L"Somewhere far below, a coin stopped spinning.");
        caption(24100,(v.record.story&Rain)?((v.record.story&Ring)?L"All the bells rang once. A boat came in.":L"The oars came home without a sound."):L"The river found its bed again.");
        caption(17800,(v.record.bosses&bit(11))?L"A single feather crossed the black water.":L"On the highest crag, something opened its eyes.");
        caption(11100,left?L"For a moment every house was dark. Then the eastern windows filled with gold.":L"The lamps burned for another year. Only the keeper had no shadow.");
        caption(4800,left?L"The Unlit Sea   /   First morning":L"The Unlit Sea   /   A year borrowed");
    }
    // Back off smoothly for exceptionally tall bodies with the ordinary
    // collision boom. A deliberate scroll always overrides automatic framing.
    const bool giant=(i==5 || i==8 || i==11) && phase(v.viewPhases,i) && p.m_entityData.hp>0;
    if(!giant || g.m_mapOpen)v.giant=-1;
    else if(v.giant<0) {v.giant=i;v.zoomAnchor=g.m_cameraDistance;}
    else if(!v.camera && std::abs(g.m_cameraDistance-v.zoomAnchor)>.05f)v.giant=Count;
    float extra=0;
    if(giant && v.giant==i) {
        const auto *enemy=g.m_world.creatureByID(0x574b000000000000LL|tag(i,Boss));
        if(enemy) {
            const float gap=plasma::Vector<3,float>(enemy->m_entityData.position-p.m_entityData.position).length();
            const float target=i==11?22.f:i==5?19.f:16.f;
            extra=std::clamp(target-v.zoomAnchor,0.f,12.f)*std::clamp((42.f-gap)/16.f,0.f,1.f);
        }
    }
    v.zoomOffset+=(extra-v.zoomOffset)*(1.f-std::exp(-float(ms)/200.f));
    bool watch=v.localSite==i&&valid(i)&&v.age>0&&p.m_entityData.hp>0&&!g.m_mapOpen&&g.m_gameScreen->isVisible();
    if(watch&&!ending) {
        const auto &s=sites[i];
        const float x=float(p.m_entityData.position[0]-Fixed(s.x())),y=float(p.m_entityData.position[1]-Fixed(s.y()-48));
        watch=x*x+y*y<38*38 && (reveal||fall);
    }
    if(watch) {
        if(!v.camera) {
            v.oldPitch=g.m_targetCameraRotation[0];v.oldYaw=g.m_targetCameraRotation[2];
            v.oldDistance=g.m_cameraDistance;v.camera=true;
        }
        const float length=ending?37600.f:reveal?2300.f:i==12?8200.f:3600.f;
        const float t=std::clamp(1.f-v.age/length,0.f,1.f);
        const float ease=.5f-.5f*std::cos(t*3.14159265f);
        const float arc=std::sin(t*3.14159265f);
        const float side=i%2?1.f:-1.f;
        if(ending) {
            // The dark disc is over the far arena. Follow the falling light
            // down to the two travelers, then hold the new sky in the frame.
            const float bearing=std::atan2(float(Fixed(sites[i].x())-p.m_entityData.position[0]),
                float(p.m_entityData.position[1]-Fixed(sites[i].y()-48)))*57.2957795f;
            const float swing=(v.record.story&Release?1.f:-1.f)*24.f*std::sin(6.2831853f*t);
            g.m_targetCameraRotation[2]=v.oldYaw+std::remainder(bearing-v.oldYaw,360.f)*std::clamp(5.f*t,0.f,1.f)+swing;
            g.m_targetCameraRotation[0]=103.f-12.f*arc-8.f*ease;
            g.m_cameraDistance=v.oldDistance+8.f*arc;
        } else {
            g.m_targetCameraRotation[2]=v.oldYaw+side*(reveal?7.f:18.f)*arc;
            g.m_targetCameraRotation[0]=v.oldPitch+(reveal?(giant?-13.f:-7.f):10.f)*arc;
            g.m_cameraDistance=v.oldDistance+(fall?4.f:giant?0.f:1.f)*arc;
        }
        g.m_cameraDistance=std::clamp(g.m_cameraDistance,4.f,22.f);
    } else if(v.camera) {
        g.m_targetCameraRotation[0]=v.oldPitch;g.m_targetCameraRotation[2]=v.oldYaw;
        g.m_cameraDistance=v.oldDistance;v.camera=false;
    }
    if(!v.age||i!=v.localSite)v.localScene=0;
}
}
