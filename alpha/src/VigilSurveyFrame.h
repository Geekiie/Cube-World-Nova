#pragma once
#include "cube/VigilRuntime.h"
#include "cube/VigilInventory.h"
#include "cube/VigilRoster.h"
#include "cube/TownRumors.h"
#include "cube/widgets/VoxelWidget.h"
#include "cube/widgets/SpeechWidget.h"
#include "VigilWalkthrough.h"
#include <fstream>

// Extra observability solely for a disposable, noninteractive D: renderer.
// Merely setting the flag must never launch it on a real desktop.
namespace cube::vigil::survey_frame {
inline bool isolated() {
    wchar_t name[128]{},cwd[MAX_PATH]{};
    DWORD bytes=0;
    auto *d=GetThreadDesktop(GetCurrentThreadId());
    const auto n=GetCurrentDirectoryW(MAX_PATH,cwd);
    if(!n || n>=MAX_PATH || (cwd[0]!=L'D' && cwd[0]!=L'd') || cwd[1]!=L':')return false;
    if(!GetUserObjectInformationW(d,UOI_NAME,name,sizeof(name),&bytes) ||
       std::wstring_view(name).find(L"NovaIsolated")!=0)return false;
    return GetFileAttributesW(L".vigil-qa")!=INVALID_FILE_ATTRIBUTES &&
           GetEnvironmentVariableW(L"NOVA_CLIPBOARD_FILE",nullptr,0)>0;
}

inline std::string flat(std::wstring s) {
    std::string out;
    for(auto c:s)out.push_back(c<32 || c>126?'?':char(c));
    return out;
}
// This camera route is distinct from the actual host progression survey.
// Permit only a fixed set of setup steps in a marked, standalone QA world.
// Never invoke this on a connected player, or in the ordinary desktop.
inline int assist(GameController &g) {
    static int last=-1;
    static const bool camera=GetEnvironmentVariableW(L"NOVA_VIGIL_CAMERA_ROUTE",nullptr,0)>0 && isolated();
    auto &w=g.m_world;
    if(!camera || g.m_connected || w.m_client || !g.m_player || !g.m_gameScreen->isVisible() ||
       !w.m_vigil || !w.m_vigil->writable || w.getSeed()!=CatalogSeed)return -1;
    int step=-1;
    std::ifstream in("qa-camera-step.txt");
    if(!(in>>step) || step==last || !isolated())return last;
    auto &r=w.m_vigil->record;
    switch(step) {
    case 1:
        if(g.m_player->m_entityData.hp<=0)return last;
        g.m_player->m_entityData.hp=g.m_player->maxHP()*.52f;
        break;
    case 2:
        r.gates=(bit(Roads)-1);
        r.quests|=Meeting|Tower|Armour|Soup|OldCell|PromiseKept|Trust|Delivered;
        r.story|=Sword;
        break;
    case 3:r.story|=Flames;break;
    case 4:r.story|=Chalice;break;
    case 5:r.story|=Basin|Vows;break;
    case 6:r.story|=Bell;break;
    case 7:r.story|=Winch;break;
    case 8:r.story|=Bridge;break;
    case 9:r.story|=Crown|Sight;break;
    case 10:r.story|=Drawn;break;
    // Arm single first-crossing shots in the camera world. Only the
    // ordinary interaction and host receipt can start the actual reel.
    case 11:r.gates&=~bit(2);break;
    case 12:r.gates&=~bit(17);r.story|=Meditation;break;
    case 13:r.gates&=~bit(20);break;
    case 14:r.gates&=~bit(29);break;
    case 15:r.gates|=bit(19);r.story|=Crown;light(r,20);break;
    case 16:
        // Leave the actual inventory and flask charges entirely to live input.
        if(g.m_player->m_entityData.hp<=0)return last;
        g.m_player->m_entityData.mp=.05f;
        break;
    default:return last;
    }
    return last=step;
}
inline void sample(GameController &g) {
    static unsigned long long last=0;
    const auto now=GetTickCount64();
    static unsigned loadingOffers=0;
    if(g.worldChangePending() || g.m_waitNode->isVisible())return;
    if(!TryEnterCriticalSection(&g.m_world.m_regionLock))return;
    struct Unlock { World &w; ~Unlock(){w.leaveRegions();} };
    std::string record;
    {
    Unlock lock{g.m_world};
    if(g.worldChangePending())return;
    // Observe loading offers before the telemetry write throttle. This
    // includes guest frames between the first presentation and the first poll.
    if(const auto *pending=g.m_world.m_vigil.get();pending && !pending->personalReady &&
       g.m_player && g.m_gameScreen->isVisible()) {
        const bool preview=g.m_previewNode && g.m_previewNode->isVisible() &&
            g.m_previewWidget && g.m_previewWidget->m_item==&pending->preview;
        if(preview || (g.m_crosshair && flat(g.m_crosshair->getText()).find("Pick up")==0))
            ++loadingOffers;
    }
    if(now-last<95)return;
    last=now;
    const bool form=g.m_worldCreationScreen && g.m_worldCreationScreen->isVisible();
    const int setup=assist(g);
    const auto *v=g.m_world.m_vigil.get();
    std::ostringstream text;
    text<<"tick\tactive\tentry\tenabled\tprompt\tnpc\tobject\tx\ty\tz\tsize\tyaw\tpitch\tzoom\tclass\tlevel\tright\tleft\titems\tability\tcheckpoint\tscene\tphases\tboom\tspeaker\tline\tfoes\thp\tboss_hp\tassist\tcharges\tcapacity\tmax_hp\tstory\tbosses\tgates\tquests\tfires\trests\tage\tlower\tposts\tmesh\tcamera\tinside\tavatar\tvisible\tpanel\trow\tseated\theld\tbench\tloose\tchartMode\tchartSeen\tchartPainted\troof\tchartZoom\tmapOpen\tgoods\tbag\tbelt\tredLeft\tredMax\tblueLeft\tblueMax\tworkR\tworkL\tpreview\tpreviewWork\tbagOpen\ttab\ttabs\tcells\tdrinks\tpreviewOrd\tpreviewTab\tpreviewSlot\tmp\tquick\tordinary\tring\tringIndex\tcopper\tgifts\toffer\tcooldown\ttrade\tvendor\twares\ttalk\ttalkId\tkit\tmodel\tvoxel\tforgeOpen\tspeechDone\tairborne\tworldPlates\tworldText\tpersonalReady\tloadingOffers\n";
    text<<now<<'\t'<<bool(v)<<'\t'<<(form?flat(g.m_worldSeedNode->getText(L"edit",true)):"")
        <<'\t'<<(form && skin::greyed(1)!=g.m_createWorldButton)<<'\t'
        <<(g.m_crosshair?flat(g.m_crosshair->getText()):"")<<'\t'
        <<g.m_interactionCreatureId<<'\t'<<(g.m_hoveredObject[0]<0?-1:g.m_hoveredObject[2]);
    if(auto *p=g.m_player; p && g.m_gameScreen->isVisible()) {
        const auto &e=p->m_entityData;
        int items=0;
        for(const auto &tab:p->m_inventory.m_inventoryTabs)
            for(const auto &stack:tab)if(stack.quantity>0)items+=stack.quantity;
        text<<'\t'<<int(e.position[0])<<'\t'<<int(e.position[1])<<'\t'<<int(e.position[2])
            <<'\t'<<e.appearance.size[2]<<'\t'<<g.m_cameraRotation[2]<<'\t'<<g.m_cameraRotation[0]
            <<'\t'<<g.m_cameraDistance<<'\t'<<int(e.classType)<<'\t'<<e.level<<'\t'
            <<int(e.equipment.weaponRight.category)<<'\t'<<int(e.equipment.weaponLeft.category)
            <<'\t'<<items<<'\t'<<int(e.currentAbility);
    } else text<<"\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0";
    text<<'\t'<<(v?v->checkpoint:-1)<<'\t'<<(v?v->localScene:0)<<'\t'<<(v?v->viewPhases:0)
        <<'\t'<<g.m_actualCameraDistance<<'\t'<<g.m_livingSpeaker<<'\t'<<flat(g.m_livingLastLine)<<'\t';
    bool first=true;
    std::ostringstream posts,visible,eye;
    // No blocking zone acquisition while the region lock is held. A
    // skipped frame is unknown and retried, never called unobstructed.
    struct CameraRead {
        World &w;
        bool locked;
        ~CameraRead() { if(locked)w.leaveZones(); }
    } read{g.m_world,setup>=1 && g.m_player && g.m_gameScreen->isVisible() &&
            TryEnterCriticalSection(&g.m_world.m_zoneLock)!=0};
    auto clearTo=[&](const plasma::Vector<3,Fixed> &point,float radius) {
        if(!read.locked || !g.isSphereVisible(point,radius,70.f))return false;
        plasma::Vector<3,float> dir(point-g.m_cameraPosition);
        const float span=dir.length();
        if(span<.15f)return false;
        return g.m_world.cameraTerrainRay(g.m_cameraPosition,dir/span,span)>=span-.1f;
    };
    int inside=-1,avatar=-1;
    if(read.locked) {
        const auto &camera=g.m_cameraPosition;
        const auto &body=g.m_player->m_entityData.position;
        for(int j=0;j<3;++j)eye<<float(camera[j]-body[j])<<',';
        for(int j=0;j<3;++j)eye<<float(g.m_cameraFocus[j]-body[j])<<(j==2?"":",");
        inside=g.m_world.getBlock(camera[0],camera[1],camera[2],0).isSolid();
        avatar=int(clearTo(body,.25f))+int(clearTo(g.m_player->sightPosition(),.2f));
    }
    float bossHP=-1.f;
    if(v && g.m_player && g.m_gameScreen->isVisible())for(const auto &pair:g.m_world.m_creatures) {
        if(!pair.second)continue;
        const auto &e=pair.second->m_entityData;
        if(e.hp<=0 || !foe(e.questZone[2]))continue;
        // Record actual live patrols for the private camera rather than
        // assuming that the allocator used the first planned spawn.
        if(setup>=2) {
            int k=kind(e.questZone[2]);
            if(k==36||k==60||k==70||k==87||k==180||k==181||k==184||k==185||k==189)
                posts<<area(e.questZone[2])<<','<<k<<','<<int(e.position[0])<<','
                     <<int(e.position[1])<<','<<int(e.position[2]-Fixed(.5f*e.appearance.size[2]))<<';';
        }
        const auto d=plasma::Vector<3,float>(e.position-g.m_player->m_entityData.position);
        if(d.squaredLength()>=45.f*45.f)continue;
        if(read.locked && e.buildingModel!=16) {
            auto head=e.position;
            head[2]+=Fixed(e.appearance.size[2]*.29f);
            if(clearTo(e.position,.28f)||clearTo(head,.22f))visible<<kind(e.questZone[2])<<';';
        }
        if(slot(e.questZone[2])==Boss)bossHP=e.hp;
        if(!first)text<<';';
        first=false;
        text<<kind(e.questZone[2])<<','<<int(e.speechExpression)<<','<<int(e.buildingModel)<<','
            <<int(e.interactionState)<<','<<e.appearance.size[2]<<','<<d.length()<<','<<int(e.xp);
    }
    text<<'\t'<<(g.m_player?g.m_player->m_entityData.hp:0.f)<<'\t'<<bossHP
        <<'\t'<<setup<<'\t'<<(v?v->carried.charges:0)<<'\t'<<(v?v->carried.capacity():0)
        <<'\t'<<(v&&g.m_player?g.m_player->maxHP():0)
        <<'\t'<<(v?v->record.story:0)<<'\t'<<(v?v->record.bosses:0)
        <<'\t'<<(v?v->record.gates:0)<<'\t'<<(v?v->record.quests:0)
        <<'\t'<<(v?v->record.fires:0)<<'\t'<<(v?v->record.rests:0)
        <<'\t'<<(v?v->age:0)<<'\t'<<(v&&brokenCourt(*v))<<'\t'<<posts.str()
        <<'\t'<<g.m_loadedMeshRadius<<'\t'<<eye.str()<<'\t'<<inside<<'\t'<<avatar
        <<'\t'<<visible.str()<<'\t'<<(v?int(v->panel):0)<<'\t'<<(v?v->row:0)<<'\t'<<(v?v->seated:0)
        <<'\t'<<(v?KeyRing(*v).size:0)<<'\t'<<(g.m_voxelPanel&&g.m_voxelPanel->isVisible()?1:0)
        <<'\t'<<(v?v->carried.loose():0);
    trailColumns(text,g,v,read.locked);
    text<<'\t'<<rumors::talkOpen()<<'\t'<<rumors::talkSpeaker()<<'\t';
    // Observe the native Equipped hit cells and model ray. No item editor,
    // price bypass or direct modification of the bench draft is exposed.
    auto *bench=g.m_voxelPanel&&g.m_voxelPanel->isVisible()?g.m_voxelWidget:nullptr;
    const float scale=skin::state().scale;
    if(bench&&g.m_inventoryWidget&&g.m_inventoryWidget->m_tabIndex==InventoryTabEquipment) {
        const auto pos=g.m_inventoryWidget->getContentPosition();
        text<<int(pos[0]+27*scale)<<','<<int(pos[0]+64*scale)<<','<<int(pos[1]+71*scale);
    }
    text<<'\t';
    if(bench&&bench->m_item) {
        const auto pos=bench->getContentPosition();
        text<<int(pos[0]+115*scale)<<','<<int(pos[1]+164*scale)<<','<<scale;
    }
    text<<'\t';
    if(bench&&bench->m_item&&bench->m_pointerOnVoxel) {
        const auto &p=bench->m_voxelPlacementPosition;
        text<<p[0]<<','<<p[1]<<','<<p[2];
    }
    text<<'\t'<<bool(bench);
    // A response in the ledger can precede the corresponding on-screen
    // bubble by multiple frames. Observe the last native page's reveal.
    auto *utterance=g.m_speechWidgets.empty()?nullptr:g.m_speechWidgets.back();
    text<<'\t'<<bool(g.m_livingSpeaker&&utterance&&utterance->m_creature&&
        utterance->m_dialogIndex>=0&&utterance->m_dialogIndex+1==int(utterance->m_dialogs.size())&&
        utterance->isDialogFinished()&&
        utterance->m_textUncovered*utterance->m_characterTime>=utterance->getDialogDuration());
    text<<'\t';
    if(v)for(const auto &entry:v->airborne)
        if(entry.second.drawn)text<<entry.second.kind<<',';
    text<<'\t'<<(g.m_lifeBars?g.m_lifeBars->m_children.size():0)
        <<'\t'<<(g.m_textFxNode?g.m_textFxNode->m_children.size():0);
    text<<'\t'<<bool(v && v->personalReady)<<'\t'<<loadingOffers;
    text<<'\n';
    record=text.str();
    }
    playtest::ui::publish("qa-state.tsv",record);
}
}
