#pragma once
#include "cube/WollayScar.h"
#include "cube/Chunk.h"
#include "cube/WorldDimensions.h"
#include "cube/Creature.h"
#include "cube/GameController.h"
#include "cube/Clipboard.h"
#include "cube/widgets/StartMenuWidget.h"
#include "cube/widgets/ChatWidget.h"
#include "cube/TownDepths.h"
#include "cube/StreamPush.h"   // patch 766: "goto river" and the flow in "where"
#include "cube/PlaytestSlay.h"
#include "cube/WildPlaces.h"
#include "cube/WollayLandGeneration.h"
#include "cube/WollayWard.h"
#include <array>
#include <chrono>
#include "cube/FarmPlots.h"
#include "cube/Spawn.h"
#include "cube/TownGuild.h"
#include "cube/TravelWays.h"
#include "cube/QuestScenarios.h"
#include "cube/IdleWatch.h"
#include "cube/NovaSkin.h"
#include "cube/WollayControls.h"
#include "cube/ChoirBird.h"
#include "cube/WollayHeights.h"
#include "cube/SkillTreeWorld.h"   // patch 730: "cast" and "struck"
#include "plasma/TextDrawAudit.h"
#include "plasma/D3D9Engine.h"
#include "plasma/Node.h"
#include "plasma/Widget.h"
#include <d3d9.h>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string_view>
#include <string>
#include <vector>

namespace cube { class GameController; namespace guild_board { const char *playtestBoard(GameController &g,bool cardToo); } }
namespace cube { std::string travelPlaytestRide(GameController &g); } // GameController.cpp: the "ride" verb
namespace cube::playtest::ui {
namespace fs=std::filesystem;
struct Command {
    unsigned long long id=0;
    int stage=0, x=0, y=0, button=0, buttonKey=0, vk=0, row=-1, stable=0;
    unsigned long long deadline=0;
    std::string verb,argument,error;
};
// 2.2.15 (test harness only, NOVA_PLAYTEST_UI): "goto" and "foe" move the local player for a route
// test. Mode 0: an exact block position; 1: the column's top surface; 2: a tread of a town's tower
// stair (v along the stair, GrandStair.inl), resolved once the town's zone is here. "goto seat" and
// "goto work" stand before a capital's castle or one of a town's works; "works" lists them; "perch"
// holds the player in the air for a view from above.
struct Travel {
    int mode=-1, x=0, y=0, z=0, v=0;
    int under=0;   // mode 1: how many floors down from the column's top surface (under a roof, an upper floor)
    unsigned long long deadline=0;
};
struct State {
    fs::path file;
    Travel travel;
    // "perch": the player is held this high over where the command found them, for a view from above.
    bool perched=false;
    bool hale=false;   // "hale": the test traveler's health is held full, so a route test outlives a keeper
    int useFrames=0;   // "use": the interact input is held down for this many frames more
    std::string moves;int moveAbility=-1,moveSince=0; // "moves": the abilities the traveler began, in order
    bool wasRolling=false; // patch 729: "moves" marks a roll starting (_R<ability>@<its ms>)
    int poseAbility=0,poseMs=0; // "pose": the test traveler is held at this moment of this ability
    long long castFoe=0;float castFoeHp=0.f;int castNode=0; // patch 730: "cast" and "struck"
    int held[18]={};   // "hold": frames more that each controller input (Controller.h) is held down
    double perchX=0,perchY=0,perchZ=0;
    std::string token;
    unsigned long long last=0, checked=0, heartbeat=0;
    unsigned long long frame=0;
    Command pending;
    State() {
        auto *env=_wgetenv(L"NOVA_PLAYTEST_UI");
        if(env && *env) {
            file=env;
            token=std::to_string(GetCurrentProcessId())+"-"+std::to_string(GetTickCount64());
        }
    }
};
inline State &state() { static State value;return value; }
inline bool holdingPointer() {
    const auto &a=state().pending;
    return a.stage==5 || ((a.stage==1 || a.stage==2) && (a.verb=="click" || a.verb=="widget" || a.verb=="open-row"));
}
inline fs::path sidecar(const wchar_t *suffix) { return fs::path(state().file.wstring()+suffix); }
inline bool publish(const fs::path &file,const std::string &data) {
    auto tmp=fs::path(file.wstring()+L".pending");
    std::ofstream out(tmp,std::ios::binary|std::ios::trunc);
    if(!out || !out.write(data.data(),static_cast<std::streamsize>(data.size()))) return false;
    out.close();
    // Live heartbeats and input acknowledgements need atomic visibility. Forcing a
    // physical disk flush here stalls the render thread on shared or busy drives.
    return bool(out) && MoveFileExW(tmp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING);
}
inline std::string request(const fs::path &file) {
    HANDLE h=CreateFileW(file.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                         nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h==INVALID_HANDLE_VALUE)return {};
    char data[2049]; DWORD n=0;
    const bool ok=ReadFile(h,data,sizeof(data),&n,nullptr)!=0;
    CloseHandle(h);
    if(!ok || n==0 || n>=sizeof(data) || data[n-1]!='\n')return {};
    std::string line(data,n-1);
    if(!line.empty()&&line.back()=='\r')line.pop_back();
    return line.find_first_of("\r\n")==std::string::npos?line:std::string{};
}
inline const char *screen(GameController &g) {
    if(g.m_waitNode->isVisible())return "loading";
    if(g.m_connectScreen->isVisible())return "connect";
    if(g.m_worldCreationScreen->isVisible())return "create-world";
    if(g.m_characterCreationScreen->isVisible())return "create-character";
    if(g.m_worldListScreen->isVisible())return "worlds";
    if(g.m_characterListScreen->isVisible())return "characters";
    if(g.m_startScreen->isVisible())return "title";
    if(g.m_gameScreen->isVisible())return "game";
    return "transition";
}
inline void status(GameController &g) {
    auto &s=state();
    std::ostringstream text;
    int ready=-1,missingX=-1,missingY=-1;
    float nearest=1e20f;
    if(g.m_waitNode->isVisible() && g.m_chunks) {
        ready=0;
        for(int x=g.m_chunkOrigin[0];x<g.m_chunkOrigin[0]+g.m_viewDistance;++x) {
            for(int y=g.m_chunkOrigin[1];y<g.m_chunkOrigin[1]+g.m_viewDistance;++y) {
                if(x<0 || y<0 || x>=ChunksPerWorld || y>=ChunksPerWorld)continue;
                auto &chunk=g.m_chunks[(y%g.m_viewDistance)*g.m_viewDistance+x%g.m_viewDistance];
                const bool loaded=chunk.hasPublishedMesh(x,y);
                if(loaded){++ready;continue;}
                const float dx=float(Fixed(x*32+16)-g.m_cameraPosition[0]),dy=float(Fixed(y*32+16)-g.m_cameraPosition[1]);
                const float distance=dx*dx+dy*dy;
                if(distance<nearest){nearest=distance;missingX=x;missingY=y;}
            }
        }
    }
    text<<"token\ttick_ms\tframe\tscreen\twidth\theight\tcursor\tmap\tinventory\ttrade\tcharacter_index\tworld_index\tconnected\tworld\tseed\tplayer\tlast_id\tmesh_radius\tchange_pending\trequested_layout\tactual_layout\tcamera_x\tcamera_y\tcamera_z\tchunk_origin_x\tchunk_origin_y\tready_chunks\tnearest_unready_x\tnearest_unready_y\n"
        <<s.token<<'\t'<<GetTickCount64()<<'\t'<<s.frame<<'\t'<<screen(g)<<'\t'<<g.m_windowWidth<<'\t'<<g.m_windowHeight
        <<'\t'<<g.isCursorVisible()<<'\t'<<g.m_mapOpen<<'\t'<<g.m_inventoryNode->isVisible()<<'\t'<<g.m_tradePanel->isVisible()
        <<'\t'<<g.m_selectedCharacter<<'\t'<<g.m_selectedWorld<<'\t'<<g.m_connected<<'\t'<<g.m_world.getName()
        <<'\t'<<g.m_world.getSeed()<<'\t'<<(g.m_player?g.m_player->m_id:0)<<'\t'<<s.last
        <<'\t'<<g.m_loadedMeshRadius<<'\t'<<g.worldChangePending()<<'\t'<<int(g.m_requestedLayout)<<'\t'<<int(g.m_world.m_layoutSource)
        <<'\t'<<g.m_cameraBlock[0]<<'\t'<<g.m_cameraBlock[1]<<'\t'<<int(g.m_cameraPosition[2])
        <<'\t'<<g.m_chunkOrigin[0]<<'\t'<<g.m_chunkOrigin[1]<<'\t'<<ready<<'\t'<<missingX<<'\t'<<missingY<<'\n';
    publish(sidecar(L".status.tsv"),text.str());
}
inline std::string backbuffer(IDirect3DDevice9 *device,const fs::path &dest) {
    struct Surface { IDirect3DSurface9 *p=nullptr; ~Surface(){if(p)p->Release();} };
    Surface back,resolved,system;
    D3DSURFACE_DESC desc{};
    if(FAILED(device->GetBackBuffer(0,0,D3DBACKBUFFER_TYPE_MONO,&back.p)) || FAILED(back.p->GetDesc(&desc)))return "backbuffer-unavailable";
    if(desc.Format!=D3DFMT_X8R8G8B8 && desc.Format!=D3DFMT_A8R8G8B8)return "unsupported-backbuffer-format";
    IDirect3DSurface9 *source=back.p;
    if(desc.MultiSampleType!=D3DMULTISAMPLE_NONE) {
        if(FAILED(device->CreateRenderTarget(desc.Width,desc.Height,desc.Format,D3DMULTISAMPLE_NONE,0,FALSE,&resolved.p,nullptr)) ||
           FAILED(device->StretchRect(back.p,nullptr,resolved.p,nullptr,D3DTEXF_NONE)))return "multisample-resolve-failed";
        source=resolved.p;
    }
    if(!desc.Width || !desc.Height || desc.Width>16384 || desc.Height>16384 ||
       FAILED(device->CreateOffscreenPlainSurface(desc.Width,desc.Height,desc.Format,D3DPOOL_SYSTEMMEM,&system.p,nullptr)) ||
       FAILED(device->GetRenderTargetData(source,system.p)))return "backbuffer-read-failed";
    BITMAPFILEHEADER bmp{};
    BITMAPINFOHEADER info{};
    info.biSize=sizeof(info);info.biWidth=LONG(desc.Width);info.biHeight=-LONG(desc.Height);
    info.biPlanes=1;info.biBitCount=32;info.biCompression=BI_RGB;info.biSizeImage=desc.Width*desc.Height*4;
    bmp.bfType=0x4d42;bmp.bfOffBits=sizeof(bmp)+sizeof(info);bmp.bfSize=bmp.bfOffBits+info.biSizeImage;
    const auto tmp=fs::path(dest.wstring()+L".pending");
    std::ofstream output(tmp,std::ios::binary|std::ios::trunc);
    if(!output)return "capture-open-failed";
    D3DLOCKED_RECT lock{};
    if(FAILED(system.p->LockRect(&lock,nullptr,D3DLOCK_READONLY)))return "backbuffer-lock-failed";
    output.write(reinterpret_cast<const char*>(&bmp),sizeof(bmp));
    output.write(reinterpret_cast<const char*>(&info),sizeof(info));
    for(UINT y=0;y<desc.Height && output;++y)
        output.write(static_cast<const char*>(lock.pBits)+size_t(y)*lock.Pitch,desc.Width*4);
    system.p->UnlockRect();output.close();
    if(!output || !MoveFileExW(tmp.c_str(),dest.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return "capture-publish-failed";
    return {};
}
inline bool slug(const std::string &name) {
    if(name.empty() || name.size()>48)return false;
    for(char c:name)if(!(c>='a'&&c<='z') && !(c>='0'&&c<='9') && c!='-' && c!='_')return false;
    return true;
}
inline bool onscreen(GameController &g,int x,int y) {
    return x>=0 && y>=0 && x<g.m_windowWidth && y<g.m_windowHeight;
}
inline bool named(GameController &g,const std::string &target,int index,int &x,int &y) {
    plasma::Node *node=nullptr;
    std::string page=screen(g);
    if(page=="title" && target=="start")node=g.m_startMenuNode;
    else if(page=="characters") {
        if(target=="character-new")index=static_cast<int>(g.m_characters.size());
        if((target=="character-row" || target=="character-new") && index>=0 && index<int(g.m_characterRows.size()))node=g.m_characterRows[index];
        if(target=="character-select")node=g.m_selectCharacterButton;
    } else if(page=="worlds") {
        if(target=="world-new")index=static_cast<int>(g.m_worlds.size());
        if(target=="world-row" || target=="world-new") {
            auto found=g.m_worldRowsByIndex.find(index);
            if(found!=g.m_worldRowsByIndex.end())node=found->second;
        } else if(target=="world-select")node=g.m_selectWorldButton;
        else if(target=="server-menu")node=g.m_connectScreenButton;
        else if(target=="host")node=g.m_hostButton;
        else if(target=="world-list-toggle")node=g.m_worldListButton;
    } else if(page=="create-character") {
        if(target=="character-name")node=g.m_characterNameNode->findNode(L"edit");
        if(target=="character-create")node=skin::greyed(0)==g.m_createCharacterButton?nullptr:g.m_createCharacterButton; // greyed: not pressable
        if(target=="character-hardcore")node=g.m_mortalJourneyButton; // patch 715: the Hardcore toggle
    } else if(page=="create-world") {
        if(target=="world-name")node=g.m_worldNameNode->findNode(L"edit");
        if(target=="world-seed")node=g.m_worldSeedNode->findNode(L"edit");
        if(target=="world-create")node=skin::greyed(1)==g.m_createWorldButton?nullptr:g.m_createWorldButton;
    } else if(page=="connect") {
        if(target=="server-address")node=g.m_serverAddressNode->findNode(L"edit");
        if(target=="connect")node=g.m_connectButton;
    }
    if(target=="back")node=g.m_backButton;
    if(!node || !node->isVisible() || !node->getParent() || !node->widget())return false;
    auto *w=node->widget();
    x=int(w->viewX()+w->viewWidth()*.5f);
    y=int(w->viewY()+(target=="start"?25.f:w->getViewHeight()*.5f));
    // 2.2.15: a list row whose middle is below the window (the test Save's long character list puts
    // "New Character" at the bottom edge) is pressed in its visible top part.
    if(!onscreen(g,x,y) && (target=="character-row" || target=="character-new" || target=="world-row" || target=="world-new"))
        y=(std::min)(int(w->viewY())+14,g.m_windowHeight-4);
    return onscreen(g,x,y);
}
// GrandStair.inl's tread depth below the grade (Head -9, Tower 12, landToe 72), for the harness only.
inline int stairDepth(int v) {
    if(v<=-9)return 0;
    if(v<=12)return v+9;
    return (std::min)(72,21+(v-12)*4/5);
}
inline bool northernTown(int townY) { return (townY&2047)<224; }
// The nearest loaded town record with floors under it, or false. The caller holds the regions.
inline bool nearestTown(GameController &g,int &cx,int &cy) {
    if(!g.m_player)return false;
    const auto &p=g.m_player->m_entityData.position;
    const int px=int(p[0]),py=int(p[1]);
    long long best=-1;
    for(int dy=-10;dy<=10;++dy)for(int dx=-10;dx<=10;++dx) {
        auto *r=g.m_world.getRecord(px/2048+dx,py/2048+dy);
        if(!r || r->kind!=Region::Record::SceneryCity)continue;
        const int x=int(r->center[0]),y=int(r->center[1]);
        if(town_depths::floorCount(g.m_world,x,y)<=0)continue;
        const long long d=(long long)(x-px)*(x-px)+(long long)(y-py)*(y-py);
        if(best<0 || d<best){best=d;cx=x;cy=y;}
    }
    return best>=0;
}
// The nearest loaded town record of any size (seat: a capital), or false. The caller holds the regions.
inline bool nearestRecord(GameController &g,bool seat,Region::Record &out) {
    if(!g.m_player)return false;
    const auto &p=g.m_player->m_entityData.position;
    const int px=int(p[0]),py=int(p[1]);
    long long best=-1;
    for(int dy=-40;dy<=40;++dy)for(int dx=-40;dx<=40;++dx) {
        auto *r=g.m_world.getRecord(px/2048+dx,py/2048+dy);
        if(!r || r->kind!=Region::Record::SceneryCity || (seat && r->radius<700.f))continue;
        const int x=int(r->center[0]),y=int(r->center[1]);
        const long long d=(long long)(x-px)*(x-px)+(long long)(y-py)*(y-py);
        if(best<0 || d<best){best=d;out=*r;}
    }
    return best>=0;
}
inline void face(GameController &g,float yaw,float pitch) {
    g.m_cameraRotation=g.m_targetCameraRotation=plasma::Vector<3,float>(pitch,0.0f,yaw);
}
// Advances a pending goto; true once it has finished (a.error says how it failed).
inline bool travel(GameController &g,Command &a) {
    auto &t=state().travel;
    if(t.mode<0)return true;
    if(!g.m_player || GetTickCount64()>t.deadline){a.error="goto-timeout";t.mode=-1;return true;}
    auto &e=g.m_player->m_entityData;
    g.m_world.enterZones();
    Zone *zone=g.m_world.zone(t.x/256,t.y/256);
    Field *column=zone?g.m_world.getField(t.x,t.y,zone):nullptr;
    int z=t.z;
    bool ready=column && column->m_size>0;
    if(ready && t.mode==1) {
        z=column->m_baseZ+column->m_size;
        while(z>column->m_baseZ && !g.m_world.getBlock(t.x,t.y,z-1,zone).isSolid())--z;
        for(int n=0;n<t.under;++n) {
            while(z>column->m_baseZ && g.m_world.getBlock(t.x,t.y,z-1,zone).isSolid())--z;
            while(z>column->m_baseZ && !g.m_world.getBlock(t.x,t.y,z-1,zone).isSolid())--z;
        }
    } else if(ready && t.mode==2) {
        if(zone->m_depthTownX<0)ready=false;
        else z=zone->m_depthGrade-stairDepth(t.v)+1;
    }
    g.m_world.leaveZones();
    e.position=plasma::Vector<3,Fixed>(Fixed(t.x+0.5),Fixed(t.y+0.5),Fixed(float(ready?z:t.z)+0.1f+e.appearance.size[2]*0.5f));
    e.velocity={0.f,0.f,0.f};
    g.m_player->m_drawnPosition=e.position;
    g.m_player->m_fallStartHeight=float(e.position[2]);
    if(!ready)return false;
    a.argument="goto_"+std::to_string(t.x)+"_"+std::to_string(t.y)+"_"+std::to_string(z);
    t.mode=-1;
    return true;
}
inline int keycode(const std::string &key) {
    if(key.size()==1 && ((key[0]>='A' && key[0]<='Z') || (key[0]>='0' && key[0]<='9')))return key[0];
    if(key=="ESC")return VK_ESCAPE;
    if(key=="ENTER")return VK_RETURN;
    if(key=="TAB")return VK_TAB;
    if(key=="BACKSPACE")return VK_BACK;
    if(key=="SPACE")return VK_SPACE;
    if(key=="LEFT")return VK_LEFT;
    if(key=="RIGHT")return VK_RIGHT;
    if(key=="UP")return VK_UP;
    if(key=="DOWN")return VK_DOWN;
    if(key=="HOME")return VK_HOME;
    if(key=="END")return VK_END;
    if(key=="DELETE")return VK_DELETE;
    return 0;
}
inline void start(GameController &g,plasma::D3D9Engine &engine,Command &a,std::istringstream &line) {
    auto done=[&](const std::string &error={}) {a.error=error;a.stage=3;};
    auto end=[&] {std::string extra;return !(line>>extra);};
    if(a.verb=="hud-audit") {
        unsigned seconds=0;
        if(!(line>>seconds) || !end() || seconds<1 || seconds>305) return done("invalid-window");
        if(std::string_view(screen(g))!="game" || !g.m_player) return done("game-required");
        if(plasma::text_audit::current) return done("audit-already-open");
        auto file=sidecar((L".hud-"+std::to_wstring(a.id)+L".tsv").c_str());
        auto audit=std::make_unique<plasma::text_audit::Window>(file,seconds,GetTickCount64(),state().frame);
        if(!audit->opened()) return done("audit-open-failed");
        plasma::text_audit::current=std::move(audit);
        done();
    } else if(a.verb=="shot") {
        if(!(line>>a.argument) || !slug(a.argument) || !end())done("invalid-screenshot-slug");
        else a.stage=4;
    } else if(a.verb=="key") {
        if(!(line>>a.argument) || !(a.vk=keycode(a.argument)) || !end())return done("invalid-key");
        // Patch 727: the controls editor takes its keys before the game, as the window procedure gives them.
        if(controls::editing()){controls::keyDown(a.vk);return done();}
        engine.keyPressed(static_cast<unsigned short>(a.vk));g.handleKeyDown(static_cast<unsigned char>(a.vk));
        if(a.vk==VK_BACK || a.vk==VK_TAB || a.vk==VK_RETURN) {
            engine.characterEntered(a.vk);g.onKeyTyped(static_cast<char>(a.vk));
        }
        a.stage=2;
    } else if(a.verb=="text") {
        // The same WM_CHAR handlers that receive text at the native keyboard.
        if(line.peek()==' ')line.get();
        std::getline(line,a.argument);
        if(a.argument.empty() || a.argument.size()>96 || std::any_of(a.argument.begin(),a.argument.end(),[](unsigned char c){return c<32 || c>126;}))
            return done("invalid-text");
        if(!g.isCursorVisible() && !(g.m_chatWidget && g.m_chatWidget->m_typeboxActive))
            return done("text-entry-inactive");
        for(unsigned char c:a.argument){engine.characterEntered(c);g.onKeyTyped(char(c));}
        done();
    } else if(a.verb=="paste") {
        // What Ctrl+V does at the keyboard (Clipboard.h; NOVA_CLIPBOARD_FILE stands in for the clipboard).
        if(!end())return done("invalid-paste");
        if(!g.isCursorVisible() && !(g.m_chatWidget && g.m_chatWidget->m_typeboxActive))
            return done("text-entry-inactive");
        clipboard::paste(engine,g);
        done();
    } else if(a.verb=="erase") {
        int amount=0;
        if(!(line>>amount) || amount<=0 || amount>96 || !end())return done("invalid-erase-count");
        if(!g.isCursorVisible())return done("cursor-hidden");
        engine.keyPressed(VK_END);g.handleKeyDown(VK_END);engine.keyReleased(VK_END);g.handleKeyUp(VK_END);
        for(int i=0;i<amount;++i) {
            engine.keyPressed(VK_BACK);g.handleKeyDown(VK_BACK);engine.characterEntered(VK_BACK);g.onKeyTyped(char(VK_BACK));
            engine.keyReleased(VK_BACK);g.handleKeyUp(VK_BACK);
        }
        done();
    } else if(a.verb=="wheel") {
        int delta=0;
        if(!(line>>delta) || delta==0 || delta < -12 || delta>12 || !end())return done("invalid-wheel");
        for(int i=0;i<std::abs(delta);++i)g.handleMouseWheel(delta>0?1:-1);
        done();
    } else if(a.verb=="open-row") {
        std::string which;
        if(!(line>>a.argument>>which) || !end() || (a.argument!="character" && a.argument!="world"))return done("invalid-row");
        if(which=="new")a.row=int(a.argument=="character"?g.m_characters.size():g.m_worlds.size());
        else {
            std::istringstream value(which);
            char extra;
            if(!(value>>a.row) || a.row<0 || value>>extra)return done("invalid-row-index");
        }
        if(!g.isCursorVisible() || !named(g,a.argument+"-row",a.row,a.x,a.y))return done("row-unavailable");
        g.handleMouseMove(float(a.x),float(a.y));
        a.deadline=GetTickCount64()+8000;
        a.button=plasma::MOUSE_BUTTON_LEFT;a.buttonKey=VK_LBUTTON;a.stage=5;
    } else if(a.verb=="move" || a.verb=="click" || a.verb=="widget") {
        if(!g.isCursorVisible())return done("cursor-hidden");
        std::string button="left";
        if(a.verb=="widget") {
            int index=-1;
            if(!(line>>a.argument))return done("missing-widget");
            if(a.argument=="world-row" || a.argument=="character-row") {
                if(!(line>>index))return done("missing-row");
            }
            if(!end())return done("widget-unavailable");
            if(!named(g,a.argument,index,a.x,a.y)) {
                // The create button hides itself while the typed name is a saved character's or not
                // 2 to 15 characters long; say which, so a driver can pick another name.
                if(a.argument=="character-create" && std::string_view(screen(g))=="create-character")
                    return done(g.m_nameError->isVisible()?"character-name-taken":"character-name-invalid");
                if(a.argument=="world-create" && std::string_view(screen(g))=="create-world")
                    return done(g.m_nameError->isVisible()?"world-name-taken":"world-entry-invalid");
                return done("widget-unavailable");
            }
        } else {
            if(a.verb=="click" && !(line>>button))return done("missing-button");
            if(!(line>>a.x>>a.y) || !end() || !onscreen(g,a.x,a.y))return done("invalid-client-coordinate");
        }
        if(button=="left"){a.button=plasma::MOUSE_BUTTON_LEFT;a.buttonKey=VK_LBUTTON;}
        else if(button=="right"){a.button=plasma::MOUSE_BUTTON_RIGHT;a.buttonKey=VK_RBUTTON;}
        else if(button=="middle"){a.button=plasma::MOUSE_BUTTON_MIDDLE;a.buttonKey=VK_MBUTTON;}
        else return done("invalid-button");
        g.handleMouseMove(float(a.x),float(a.y));
        if(a.verb=="move")done();
        else a.stage=1; // Hover must draw one full frame before the normal press.
    } else if(a.verb=="goto") {
        // goto town [offset] | stair [v] | x y [z]   (test harness only; local games, and from patch 740 a hosted
        // one when NOVA_PLAYTEST_ONLINE_GOTO is set, so two test travelers can meet on a colosseum's sand)
        if(std::string_view(screen(g))!="game" || !g.m_player || (g.m_connected && !std::getenv("NOVA_PLAYTEST_ONLINE_GOTO")))return done("game-required");
        std::string what;
        if(!(line>>what))return done("missing-place");
        if(what=="kind") {
            // goto kind <k>: every zone generated from now on holds overworld place kind k (-1: as in play).
            int k=-1;line>>k;line.clear();
            wildplaces::harnessKind=k;
            return done();
        }
        auto &t=state().travel;
        t=Travel{};
        if(what=="seat" || what=="work") {
            // goto seat [a b [floors]]: the nearest capital's castle, a across and b blocks out from its
            // lot's middle (default: before its stair), facing it. goto work <kind|n> [back [floors]]: a
            // work of the nearest town (SettlementWorks.h), from `back` blocks before its front. `floors`
            // stands that many floors under the column's top (inside, under a roof).
            Region::Record r;
            std::string why="no-town-loaded";
            g.m_world.enterRegions();
            bool found=nearestRecord(g,what=="seat",r);
            if(!found && what=="seat") {
                // No seat among the loaded regions: the two rings of regions round the player are made.
                const auto &p=g.m_player->m_entityData.position;
                const int rx=int(p[0])/BlocksPerRegion,ry=int(p[1])/BlocksPerRegion;
                for(int dy=-2;dy<=2;++dy)for(int dx=-2;dx<=2;++dx)g.m_world.generateRegion(rx+dx,ry+dy);
                found=nearestRecord(g,true,r);
                // Patch 731: a grand capital is the one seat of a realm of nine regions (GrandSeats.h), far
                // from the first town: the world names the nearest and its own regions are made.
                int cx=0,cy=0;
                if(!found && !g.m_world.grandSeatNear(int(p[0]),int(p[1]),cx,cy)) why="no-seat-named";
                else if(!found) {
                    const int sx=cx/BlocksPerRegion,sy=cy/BlocksPerRegion;
                    for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx)g.m_world.generateRegion(sx+dx,sy+dy);
                    const auto *seat=g.m_world.getRecord(cx/2048,cy/2048);
                    if(seat && seat->kind==Region::Record::SceneryCity && seat->radius>=700.f){r=*seat;found=true;}
                    else why="seat-at"+std::to_string(cx)+"_"+std::to_string(cy)+(seat?"-kind"+std::to_string(int(seat->kind))+"-radius"+std::to_string(int(seat->radius)):std::string("-no-record"))+"-"+g.m_world.grandSeatWhy(cx,cy);
                }
            }
            g.m_world.leaveRegions();
            if(!found)return done(why);
            const auto plan=wollay::townPlan(r.seed,int(r.center[0]),int(r.center[1]),r.radius,g.m_world.m_livingGeography);
            if(!wollay::organic::active(plan))return done("not-an-organic-town");
            int u=0,v=0,tu=0,tv=0;
            if(what=="seat") {
                // goto seat [across out floors [precinct]]: before a capital's citadel (precinct 0), or its
                // cathedral, arena or college (1..3); out is measured from the precinct's middle.
                int across=0,out=10000,which=0;line>>across>>out>>t.under>>which;
                const auto q=wollay::grandPrecinct(std::clamp(which,0,int(wollay::PrecinctCount)-1));
                if(out==10000)out=(q.v1-q.v0)/2+6;   // a negative out stands on the far (+v) side
                tu=(q.u0+q.u1)/2;tv=(q.v0+q.v1)/2;
                u=tu-across;v=tv-out;
            } else {
                std::string which;int back=12;
                if(!(line>>which))return done("missing-work");
                line>>back>>t.under;
                const auto &sites=wollay::works::plan(plan).sites;
                const wollay::works::Site *site=nullptr;
                if(!which.empty() && which[0]>='0' && which[0]<='9') {
                    const size_t n=size_t(std::atoi(which.c_str()));
                    if(n<sites.size())site=&sites[n];
                } else for(const auto &k:sites) if(which==wollay::works::kindName(k.kind)){site=&k;break;}
                if(!site)return done("no-such-work");
                tu=site->u;tv=site->v;
                u=site->pu(0,site->deep+back);v=site->pv(0,site->deep+back);
            }
            t.mode=1;t.x=plan.cx+(plan.turn?v:u);t.y=plan.cy+(plan.turn?u:v);t.z=200;
            // Camera yaw 0 looks -Y (and 90 looks +X): turn from the stand toward the work.
            const float dx=float(t.x-(plan.cx+(plan.turn?tv:tu))),dy=float(t.y-(plan.cy+(plan.turn?tu:tv)));
            face(g,std::fmod(std::atan2(-dx,dy)*57.2958f+720.f,360.f),g.m_cameraRotation[0]);
        } else if(what=="board") {
            // goto board: before the nearest guild notice paper of the zones about the player.
            const auto &p=g.m_player->m_entityData.position;
            const int zx0=int(p[0])/256,zy0=int(p[1])/256;
            const Zone::Object *best=nullptr;double bestD=1e18;
            for(int zx=zx0-2;zx<=zx0+2;++zx)for(int zy=zy0-2;zy<=zy0+2;++zy) {
                Zone *zone=g.m_world.zone(zx,zy);
                if(!zone)continue;
                for(const auto &o:zone->m_objects) {
                    if(!guild::notice(o.unused38))continue;
                    const double dx=double(o.position[0])-double(p[0]),dy=double(o.position[1])-double(p[1]),d=dx*dx+dy*dy;
                    if(d<bestD){bestD=d;best=&o;}
                }
            }
            if(!best)return done("no-board-loaded");
            // Furniture fronts -y at rotation 0, +x 1, +y 2, -x 3. The stand: three blocks out from the paper
            // on the side with open air at its height and ground under it (its face first).
            const int r=best->rotation&3,ox=int(best->position[0]),oy=int(best->position[1]),oz=int(best->position[2]);
            int fx=0,fy=0,feet=oz;bool stand=false;
            for(int turn=0;turn<4 && !stand;++turn) {
                const int q=(r+turn)&3;
                fx=q==1?1:q==3?-1:0;fy=q==0?-1:q==2?1:0;
                const int x=ox+fx*3,y=oy+fy*3;
                bool open=true;
                for(int k=1;k<=3 && open;++k)for(int z=oz-1;z<=oz+2;++z)
                    if(g.m_world.getBlock(ox+fx*k,oy+fy*k,z,nullptr).isSolid()){open=false;break;}
                if(!open)continue;
                for(int z=oz;z>=oz-6;--z)if(g.m_world.getBlock(x,y,z,nullptr).isSolid()){feet=z+1;stand=true;break;}
            }
            if(!stand)return done("no-room-before-the-board");
            t.mode=0;t.x=ox+fx*3;t.y=oy+fy*3;t.z=feet;
            face(g,std::fmod(std::atan2(float(-fx),float(fy))*57.2958f+720.f,360.f),g.m_cameraRotation[0]);
        } else if(what=="wagon") {
            // goto wagon: nine blocks out past the town's wagon office's parked wagon, looking back at its door.
            travelways::Yard yard;
            const auto &p=g.m_player->m_entityData.position;
            g.m_world.enterRegions();
            const bool found=travelways::wagonYard(g.m_world,int(p[0]),int(p[1]),yard,true);
            g.m_world.leaveRegions();
            if(!found)return done("no-wagon-office");
            double ox=yard.x-yard.doorX,oy=yard.y-yard.doorY;
            const double ol=(std::max)(1.,std::sqrt(ox*ox+oy*oy));
            ox/=ol;oy/=ol;
            t.mode=1;t.x=int(std::floor(yard.x+ox*9.));t.y=int(std::floor(yard.y+oy*9.));t.z=200;
            face(g,std::fmod(std::atan2(float(-ox),float(oy))*57.2958f+720.f,360.f),g.m_cameraRotation[0]);
        } else if(what=="bench") {
            // goto bench: three blocks before the nearest guild hall customization bench (the loft's), facing it.
            const auto &p=g.m_player->m_entityData.position;
            const int zx0=int(p[0])/256,zy0=int(p[1])/256;
            const Zone::Object *best=nullptr;double bestD=1e18;
            for(int zx=zx0-1;zx<=zx0+1;++zx)for(int zy=zy0-1;zy<=zy0+1;++zy) {
                Zone *zone=g.m_world.zone(zx,zy);
                if(!zone)continue;
                for(const auto &o:zone->m_objects) {
                    if(o.type!=StaticObjectCustomizationBench || !(o.unused38&2))continue;
                    const double dx=double(o.position[0])-double(p[0]),dy=double(o.position[1])-double(p[1]),d=dx*dx+dy*dy;
                    if(d<bestD){bestD=d;best=&o;}
                }
            }
            if(!best)return done("no-hall-bench-loaded");
            const int r=best->rotation&3,fx=r==1?1:r==3?-1:0,fy=r==0?-1:r==2?1:0;
            t.mode=0;t.x=int(best->position[0])+fx*3;t.y=int(best->position[1])+fy*3;t.z=int(best->position[2]);
            face(g,std::fmod(std::atan2(float(-fx),float(fy))*57.2958f+720.f,360.f),g.m_cameraRotation[0]);
        } else if(what=="herb") {
            // goto herb <kind>: the middle of the nearest patch of that supply-order herb (0..5) round the nearest town.
            // goto herb <kind> plant: four blocks south of the nearest sprig of it lying in the zones about the player.
            int kind=0,cx=0,cy=0,x=0,y=0;std::string plant;line>>kind>>plant;line.clear();
            if(!plant.empty()) {
                const auto &p=g.m_player->m_entityData.position;
                const int zx0=int(p[0])/256,zy0=int(p[1])/256;
                double bestD=1e18;
                for(int zx=zx0-1;zx<=zx0+1;++zx)for(int zy=zy0-1;zy<=zy0+1;++zy) {
                    Zone *zone=g.m_world.zone(zx,zy);
                    if(!zone)continue;
                    for(const auto &d:zone->m_items) {
                        if(d.item.category!=ItemCategoryMaterial || int(d.item.id)!=150+kind)continue;
                        const double dx=double(d.position[0])-double(p[0]),dy=double(d.position[1])-double(p[1]),dd=dx*dx+dy*dy;
                        if(dd<bestD){bestD=dd;x=int(d.position[0]);y=int(d.position[1]);}
                    }
                }
                if(bestD>1e17)return done("no-sprig-loaded");
                t.mode=1;t.x=x;t.y=y-4;t.z=200;
                face(g,180.f,g.m_cameraRotation[0]);
            } else {
                g.m_world.enterRegions();
                const bool found=nearestTown(g,cx,cy) && guild::herbSpot(g.m_world,cx,cy,kind,x,y);
                g.m_world.leaveRegions();
                if(!found)return done("no-herb-patch");
                t.mode=1;t.x=x;t.y=y;t.z=200;
            }
        } else if(what=="hire") {
            // goto hire [role]: two blocks before the nearest guild guard or scout for hire (or the hall's person of
            // that role: 12 the clerk), facing them.
            int role=0;line>>role;
            const auto &p=g.m_player->m_entityData.position;
            const Creature *best=nullptr;double bestD=1e18;
            for(const auto &entry:g.m_world.m_creatures) {
                const Creature *c=entry.second;
                if(!c || c->m_entityData.hp<=0 || c->m_entityData.hostilityType!=HostilityFriendlyNpc)continue;
                const int tag=c->m_entityData.questZone[2];
                if(!guild::actor(tag) || guild::dispatchRaven(tag) || (role?(tag&255)!=role:((tag&255)!=5 && (tag&255)!=6)))continue;
                const double dx=double(c->m_entityData.position[0])-double(p[0]),dy=double(c->m_entityData.position[1])-double(p[1]),d=dx*dx+dy*dy;
                if(d<bestD){bestD=d;best=c;}
            }
            if(!best)return done("no-one-for-hire-loaded");
            const int ox=int(best->m_entityData.position[0]),oy=int(best->m_entityData.position[1]),oz=int(best->m_entityData.position[2]);
            int fx=0,fy=0,feet=oz;bool stand=false;
            for(int turn=0;turn<4 && !stand;++turn) {
                fx=turn==1?1:turn==3?-1:0;fy=turn==0?-1:turn==2?1:0;
                bool open=true;
                for(int k=1;k<=2 && open;++k)for(int z=oz;z<=oz+2;++z)
                    if(g.m_world.getBlock(ox+fx*k,oy+fy*k,z,nullptr).isSolid()){open=false;break;}
                if(!open)continue;
                for(int z=oz;z>=oz-3;--z)if(g.m_world.getBlock(ox+fx*2,oy+fy*2,z,nullptr).isSolid()){feet=z+1;stand=true;break;}
            }
            if(!stand)return done("no-room-before-them");
            t.mode=0;t.x=ox+fx*2;t.y=oy+fy*2;t.z=feet;
            face(g,std::fmod(std::atan2(float(-fx),float(fy))*57.2958f+720.f,360.f),g.m_cameraRotation[0]);
        } else if(what=="ward") {
            // goto ward <u> <v> [floors]: the ward point (u, v) of the nearest town as it is built (WollayWard.h
            // wardX/wardY), on top of whatever stands there or that many floors under it.
            int u=0,v=0;
            if(!(line>>u>>v))return done("missing-ward-point");
            line>>t.under;
            Region::Record r;
            g.m_world.enterRegions();
            const bool found=nearestRecord(g,false,r);
            g.m_world.leaveRegions();
            if(!found)return done("no-town-loaded");
            const auto plan=wollay::townPlan(r.seed,int(r.center[0]),int(r.center[1]),r.radius,g.m_world.m_livingGeography);
            t.mode=1;t.x=wollay::wardX(plan,{u,v});t.y=wollay::wardY(plan,{u,v});t.z=200;
        } else if(what=="keeper") {
            // goto keeper <trade>: three blocks before the nearest household keeper of that trade (settlement::Shop,
            // or 40 bakery, 41 stable as HouseholdOrders.h tags them), on the side with room, facing them.
            int trade=-1;line>>trade;
            const auto &p=g.m_player->m_entityData.position;
            const Creature *best=nullptr;double bestD=1e18;
            for(const auto &entry:g.m_world.m_creatures) {
                const Creature *c=entry.second;
                if(!c || c->m_entityData.hp<=0 || c->m_entityData.hostilityType!=HostilityFriendlyNpc)continue;
                const int tag=c->m_entityData.questZone[2];
                if((tag&0xffff0000)!=wollay::orders::FamilyTag || (tag&255)!=trade)continue;
                const double dx=double(c->m_entityData.position[0])-double(p[0]),dy=double(c->m_entityData.position[1])-double(p[1]),d=dx*dx+dy*dy;
                if(d<bestD){bestD=d;best=c;}
            }
            if(!best)return done("no-such-keeper-loaded");
            const int ox=int(best->m_entityData.position[0]),oy=int(best->m_entityData.position[1]),oz=int(best->m_entityData.position[2]);
            int fx=0,fy=0;bool stand=false;
            for(int turn=0;turn<4 && !stand;++turn) {
                fx=turn==1?1:turn==3?-1:0;fy=turn==0?-1:turn==2?1:0;
                bool open=true;
                for(int k=2;k<=3 && open;++k)for(int z=oz;z<=oz+2;++z)
                    if(g.m_world.getBlock(ox+fx*k,oy+fy*k,z,nullptr).isSolid()){open=false;break;}
                stand=open;
            }
            if(!stand)return done("no-room-before-them");
            t.mode=0;t.x=ox+fx*3;t.y=oy+fy*3;t.z=oz;
            face(g,std::fmod(std::atan2(float(-fx),float(fy))*57.2958f+720.f,360.f),g.m_cameraRotation[0]);
        } else if(what=="choir") {
            // goto choir <0..3>: patch 726, in the sky cluster over or under the traveler: beside the Cloud Parrot's
            // garden roost (0), or a step from the stone where its verse 1, 2 or 3 is sung.
            int site=0;line>>site;line.clear();
            const auto &p=g.m_player->m_entityData.position;
            const int zx=int(p[0])/256,zy=int(p[1])/256;
            Zone *z=g.m_world.zone(zx,zy);
            if(!z || !z->m_skyFloor)return done("no-sky-cluster");
            int u=0,v=0,h=0;
            if(site<=0){const auto &s=heights::islands[2];u=s.u-1;v=s.v+3;h=s.h;}
            else if(site==1){const auto &s=heights::reaches[heights::ChoirCourt];u=s.u-2;v=s.v;h=s.h;}
            else if(site==2){const auto &s=heights::reaches[heights::HaloCrown];u=s.u-3;v=s.v-3;h=s.h;}
            else {const auto &s=heights::reaches[heights::WhaleRest];u=s.u+10;v=s.v-9;h=s.h;}
            t.mode=0;t.x=zx*256+u;t.y=zy*256+v;t.z=z->m_skyFloor+h+2;
        } else if(what=="place") {

            // goto place [n [across out]]: the n-th nearest zone the overworld places' hash picks (WildPlaces.h), at its
            // site's middle or that far from it. The land may have refused the site: "where" names a place that stands.
            int n=0,across=0,out=0;line>>n>>across>>out;
            // (Counted from where the first of these calls stood, so a script's numbers keep their places.)
            static int zx=-1,zy=-1;
            if(zx<0){const auto &p=g.m_player->m_entityData.position;zx=int(p[0])/BlocksPerZone;zy=int(p[1])/BlocksPerZone;}
            std::vector<std::array<int,3>> sites;
            for(int dy=-48;dy<=48;++dy)for(int dx=-48;dx<=48;++dx) {
                int x=0,y=0;
                if(wildplaces::candidate(g.m_world,zx+dx,zy+dy,x,y))sites.push_back({dx*dx+dy*dy,x,y});
            }
            std::sort(sites.begin(),sites.end());
            if(n<0 || n>=int(sites.size()))return done("no-such-place");
            t.mode=1;t.x=sites[size_t(n)][1]+across;t.y=sites[size_t(n)][2]+out;t.z=200;
            g.m_player->m_entityData.hp=g.m_player->maxHP(); // a long tour's falls are not what is being looked at
        } else if(what=="built") {
            // goto built [n]: over the middle of the n-th nearest overworld place that stands in a loaded zone.
            int n=0;line>>n;line.clear();
            const auto &p=g.m_player->m_entityData.position;
            const int zx=int(p[0])/BlocksPerZone,zy=int(p[1])/BlocksPerZone;
            std::vector<std::array<int,3>> sites;
            g.m_world.enterRegionsAndZones();
            for(int dy=-9;dy<=9;++dy)for(int dx=-9;dx<=9;++dx) {
                Zone *zone=g.m_world.zone(zx+dx,zy+dy);
                if(zone && zone->m_wildPlace>=0)sites.push_back({dx*dx+dy*dy,zone->m_wildPlaceX,zone->m_wildPlaceY});
            }
            g.m_world.leaveZones();g.m_world.leaveRegions();
            std::sort(sites.begin(),sites.end());
            if(n<0 || n>=int(sites.size()))return done("no-place-stands-near");
            t.mode=1;t.x=sites[size_t(n)][1];t.y=sites[size_t(n)][2];t.z=200;
            g.m_player->m_entityData.hp=g.m_player->maxHP();
        } else if(what=="inside") {
            // goto inside u v [h]: a spot in the overworld place of the player's own zone, in the place's own frame
            // (u across, v out, h above its base, or on top of whatever stands there), so a script can stand in
            // its halls whichever way it was turned.
            int u=0,v=0,h=0;line>>u>>v;const bool exact=bool(line>>h);line.clear();
            const auto &p=g.m_player->m_entityData.position;
            g.m_world.enterRegionsAndZones();
            Zone *zone=g.m_world.zone(int(p[0])/BlocksPerZone,int(p[1])/BlocksPerZone);
            const bool stands=zone && zone->m_wildPlace>=0;
            int cx=0,cy=0,turn=0,base=0;
            if(stands){cx=zone->m_wildPlaceX;cy=zone->m_wildPlaceY;turn=zone->m_wildPlaceTurn&3;base=zone->m_wildPlaceBase;}
            g.m_world.leaveZones();g.m_world.leaveRegions();
            if(!stands)return done("no-place-here");
            g.m_player->m_entityData.hp=g.m_player->maxHP();
            t.mode=exact?0:1;t.z=exact?base+h:200;
            t.x=cx+(turn==0?u:turn==1?v:turn==2?-u:-v);
            t.y=cy+(turn==0?v:turn==1?-u:turn==2?-v:u);
            // (Off its middle, the traveller is turned to face it.)
            if(u || v)face(g,std::fmod(std::atan2(float(cx-t.x),float(t.y-cy))*57.2958f+720.f,360.f),g.m_cameraRotation[0]);
        } else if(what=="fountain") {
            // goto fountain [off]: off blocks west of the nearest town's fountain (WollayEcology's own place for it).
            Region::Record r;
            g.m_world.enterRegions();
            const bool found=nearestRecord(g,false,r);
            g.m_world.leaveRegions();
            if(!found)return done("no-town-loaded");
            const auto plan=wollay::townPlan(r.seed,int(r.center[0]),int(r.center[1]),r.radius,g.m_world.m_livingGeography);
            if(wollay::organicFountainSpout(plan)<=0)return done("no-fountain");
            int off=10;line>>off;
            t.mode=1;t.x=wollay::wardX(plan,{20,-18})-off;t.y=wollay::wardY(plan,{20,-18});t.z=200;
        } else if(what=="river") {
            // goto river [skip [reach]]: the bed of the nearest generated river water (Zone::riverWater) at
            // least skip blocks from the player with river water two blocks all round it, searched out to reach
            // (patch 766, the river's push).
            int skip=0,reach=320;line>>skip;line>>reach;line.clear();
            reach=std::clamp(reach,8,600);
            const int px=int(g.m_player->m_entityData.position[0]),py=int(g.m_player->m_entityData.position[1]);
            bool found=false;
            g.m_world.enterZones();
            for(int r=(std::max)(0,skip);r<=reach && !found;++r)
                for(int i=-r;i<=r && !found;++i)for(int side=0;side<4 && !found;++side) {
                    const int x=px+(side==0?i:side==1?i:side==2?-r:r),y=py+(side==0?-r:side==1?r:i);
                    if(x<0 || y<0)continue;
                    const Zone *zone=g.m_world.zone(x/256,y/256);
                    if(!zone || !zone->riverWater(x,y))continue;
                    bool middle=true;
                    for(int b=-2;b<=2 && middle;++b)for(int c=-2;c<=2;++c)
                        if(!cube::stream_push::river(g.m_world,x+c,y+b)){middle=false;break;}
                    if(middle){t.x=x;t.y=y;found=true;}
                }
            g.m_world.leaveZones();
            if(!found)return done("no-river-loaded");
            t.mode=1;t.z=200;
        } else if(what=="town" || what=="stair") {
            int cx=0,cy=0;
            g.m_world.enterRegions();
            const bool found=nearestTown(g,cx,cy);
            g.m_world.leaveRegions();
            if(!found)return done("no-town-loaded");
            if(what=="town") {
                // goto town [off | dx dy]: the nearest town's middle, off blocks east and south of it, or dx and dy.
                int off=40,dy=0;line>>off;const bool two=bool(line>>dy);line.clear();
                t.mode=1;t.x=cx+off;t.y=cy+(two?dy:off);t.z=200;
            } else {
                int v=-9;line>>v;
                const bool north=northernTown(cy);
                t.mode=2;t.v=v;t.x=cx;t.y=cy+(north?v:-v);t.z=200;
                face(g,north?180.f:0.f,g.m_cameraRotation[0]);
            }
        } else {
            std::istringstream first(what);
            if(!(first>>t.x) || !(line>>t.y))return done("invalid-place");
            int z=0;
            if(line>>z){t.mode=0;t.z=z;}else{t.mode=1;t.z=200;}
        }
        if(!end()){t=Travel{};return done("invalid-place");}
        t.deadline=GetTickCount64()+90000;
        a.stage=6;
    } else if(a.verb=="works") {
        // works: the nearest town's settlement works (SettlementWorks.h), as kind@u,v ... (test harness only)
        if(std::string_view(screen(g))!="game" || !g.m_player || !end())return done("game-required");
        Region::Record r;
        g.m_world.enterRegions();
        const bool found=nearestRecord(g,false,r);
        g.m_world.leaveRegions();
        if(!found)return done("no-town-loaded");
        const auto plan=wollay::townPlan(r.seed,int(r.center[0]),int(r.center[1]),r.radius,g.m_world.m_livingGeography);
        std::ostringstream w;
        w<<"works_tier"<<wollay::organic::tierIndex(plan)<<"_at"<<plan.cx<<'_'<<plan.cy<<(plan.turn?"_turned":"");
        if(wollay::organic::active(plan)) for(const auto &site:wollay::works::plan(plan).sites)
            w<<'_'<<wollay::works::kindName(site.kind)<<(site.kind==wollay::works::Farm?std::to_string(site.stock):std::string())
             <<(site.outside?"-out":"")<<'@'<<site.u<<','<<site.v<<'s'<<site.across<<'x'<<site.deep;
        a.argument=w.str();done();
    } else if(a.verb=="townmap") {
        // townmap: the nearest seat's whole plan as a picture beside the script (<script>.townmap.bmp), two
        // blocks to the pixel, +u to the right and +v up: wall, towers, streets, lanes, alleys, houses, squares,
        // civic lots and water; and what the town holds, counted (test harness only).
        if(std::string_view(screen(g))!="game" || !g.m_player)return done("game-required");
        Region::Record r;
        g.m_world.enterRegions();
        const bool found=nearestRecord(g,true,r);
        g.m_world.leaveRegions();
        if(!found)return done("no-town-loaded");
        const auto plan=wollay::townPlan(r.seed,int(r.center[0]),int(r.center[1]),r.radius,g.m_world.m_livingGeography);
        if(!wollay::organic::active(plan))return done("not-an-organic-town");
        namespace og=wollay::organic;
        const auto &n=og::net(plan);const auto &L=og::lots(plan);const auto &o=og::outline(plan);const auto water=og::links(plan);
        const int R=plan.extent+44,N=R+1;
        std::vector<unsigned char> px(size_t(N)*size_t(N)*3,0);
        auto put=[&](int u,int v,int red,int green,int blue) {
            const int i=(u+R)/2,j=(v+R)/2;
            if(u<-R || v<-R || i>=N || j>=N)return;
            unsigned char *q=&px[(size_t(j)*size_t(N)+size_t(i))*3];
            q[0]=static_cast<unsigned char>(blue);q[1]=static_cast<unsigned char>(green);q[2]=static_cast<unsigned char>(red);
        };
        const bool river=wollay::townriver::flows(plan);
        for(int j=0;j<N;++j)for(int i=0;i<N;++i) {
            const int u=-R+2*i,v=-R+2*j;
            const float out=og::outside(plan,u,v);
            int c[3]={96,150,84};
            if(out<=0.f) {
                // (Patch 711: a wide capital's ground is tinted by ward: Crown gold, High ivory, Spire blue,
                // Coin orange, Forge brown, Commons green, Warrens grey.)
                static const int tint[8][3]={{186,204,150},{232,214,150},{238,234,216},{190,198,238},{238,204,146},{204,172,146},{186,204,150},{150,142,134}};
                const int ward=std::clamp(og::wardAt(plan,n,u,v),0,7);
                const bool wide=plan.size==wollay::Capital && plan.extent>=wollay::GrandExtent;
                for(int k=0;k<3;++k)c[k]=tint[wide?ward:0][k];
            }
            if(og::civicLot(plan,u,v,0)){c[0]=206;c[1]=192;c[2]=216;}
            int way=-1;
            if(n.nearest(u,v,&way)<=0.f && way>=0) {
                const int k=n.ways[size_t(way)].kind;
                c[0]=k==0?240:k==1?226:206;c[1]=k==0?226:k==1?208:192;c[2]=k==0?150:k==1?150:150;
            }
            if(og::alleyIndexAt(L,u,v)>=0){c[0]=220;c[1]=150;c[2]=90;}
            if(water && water->wet(u,v)){c[0]=110;c[1]=160;c[2]=230;}
            if(river && wollay::magnitude(u)<=wollay::townriver::reach(plan)) {
                const auto sec=wollay::townriver::section(plan,u);
                if(std::fabs(float(v)-sec.centre)<=sec.core){c[0]=60;c[1]=110;c[2]=220;}
            }
            if(std::fabs(out)<=2.5f){c[0]=40;c[1]=40;c[2]=48;}
            if(og::oldWallGap(plan,u,v)<=2.f){c[0]=120;c[1]=40;c[2]=40;}
            put(u,v,c[0],c[1],c[2]);
        }
        int streetLots=0,fillLots=0;
        for(const auto &l:L.lots) {
            (l.fill?fillLots:streetLots)++;
            for(int u=l.lo[0]+1;u<=l.hi[0]-1;++u)for(int v=l.lo[1]+1;v<=l.hi[1]-1;++v)
                put(u,v,l.fill?126:158,l.fill?72:64,l.fill?116:52);
        }
        int wonderCount=0;
        std::ostringstream wonderList;
        for(const auto &q:L.pieces) {
            if(q.kind==og::PieceWonder) {
                // (Patch 731: a wonder over its own footprint, white.)
                const auto &sp=wollay::grandworks::spec(q.work);
                const int hu=q.dirU?sp.deep:sp.across,hv=q.dirU?sp.across:sp.deep;
                for(int du=-hu;du<=hu;++du)for(int dv=-hv;dv<=hv;++dv)put(q.u+du,q.v+dv,250,250,250);
                ++wonderCount;wonderList<<'_'<<q.work<<'@'<<q.u<<','<<q.v;
                continue;
            }
            for(int du=-q.r;du<=q.r;++du)for(int dv=-q.r;dv<=q.r;++dv)
                if(du*du+dv*dv<=q.r*q.r)put(q.u+du,q.v+dv,244,214,70);
        }
        // (Patch 711: the works, each over its own footprint: the new landmarks magenta, the rest teal.)
        for(const auto &site:wollay::works::plan(plan).sites) {
            const bool rare=site.kind>=wollay::works::MageSpire;
            for(int du=-site.halfU();du<=site.halfU();++du)for(int dv=-site.halfV();dv<=site.halfV();++dv)
                put(site.u+du,site.v+dv,rare?230:20,rare?40:170,rare?220:170);
        }
        for(const auto &t:o.towers)
            for(int du=-5;du<=5;++du)for(int dv=-5;dv<=5;++dv)put(int(t.first)+du,int(t.second)+dv,0,0,0);
        for(const auto &gate:o.gates) if(gate.valid)
            for(int du=-6;du<=6;++du)for(int dv=-6;dv<=6;++dv)put(int(gate.u)+du,int(gate.v)+dv,230,30,30);
        {
            const int hu=47,hv=-wollay::innerExtent(plan)+62;
            for(int du=-8;du<=8;++du)for(int dv=-8;dv<=8;++dv)put(hu+du,hv+dv,30,200,230);
        }
        const int row=(3*N+3)&~3,bytes=54+row*N;
        std::string bmp(size_t(bytes),'\0');
        auto word=[&](int at,int value){for(int k=0;k<4;++k)bmp[size_t(at+k)]=char((value>>(8*k))&255);};
        bmp[0]='B';bmp[1]='M';word(2,bytes);word(10,54);word(14,40);word(18,N);word(22,N);bmp[26]=1;bmp[28]=24;word(34,row*N);
        for(int j=0;j<N;++j)std::memcpy(&bmp[size_t(54+j*row)],&px[size_t(j)*size_t(N)*3],size_t(N)*3);
        publish(sidecar(L".townmap.bmp"),bmp);
        int kinds[3]={0,0,0};double length=0;
        for(const auto &w:n.ways) {
            ++kinds[std::clamp(w.kind,0,2)];
            for(size_t i=1;i<w.pts.size();++i)length+=std::hypot(double(w.pts[i].u-w.pts[i-1].u),double(w.pts[i].v-w.pts[i-1].v));
        }
        // What the layout costs to lay out afresh (it is cached in play): the network, then the lots.
        const auto t0=std::chrono::steady_clock::now();
        const auto freshNet=og::buildNet(plan,*og::links(plan));
        const auto t1=std::chrono::steady_clock::now();
        const auto freshLots=og::buildLots(plan,freshNet);
        const auto t2=std::chrono::steady_clock::now();
        const auto ms=[](auto d){return int(std::chrono::duration_cast<std::chrono::milliseconds>(d).count());};
        std::ostringstream w;
        w<<"townmap_extent"<<plan.extent<<"_inner"<<wollay::innerExtent(plan)<<(plan.turn?"_turned":"")<<"_mains"<<kinds[0]<<"_lanes"<<kinds[1]
         <<"_sidelanes"<<kinds[2]<<"_streetblocks"<<int(length)<<"_lots"<<streetLots<<"_alleylots"<<fillLots<<"_alleys"<<L.alleys.size()
         <<"_squares"<<L.pieces.size()<<"_wonders"<<wonderCount<<wonderList.str()<<"_towers"<<o.towers.size()<<"_gates"<<o.gates.size()<<"_netms"<<ms(t1-t0)<<"_lotsms"<<ms(t2-t1)<<"_freshlots"<<freshLots.lots.size()<<(n.known?"":"_linksunknown");
        {
            // Patch 711: the river's verdict and what it was read from, the reach of the city and its wards by sector.
            const auto lie=wollay::townriver::lie(plan);
            float lo=1e9f,hi=0.f;
            for(float reach:n.reach){lo=(std::min)(lo,reach);hi=(std::max)(hi,reach);}
            w<<"_river"<<(river?1:0)<<"_valley"<<int(std::lround(lie.valley*10.f))<<"_climb"<<int(std::lround(lie.climb*10.f))
             <<"_reach"<<int(lo)<<'-'<<int(hi)<<"_wards";
            for(unsigned char ward:n.ward)w<<int(ward);
            w<<"_pockets"<<L.pockets[0]<<'-'<<L.pockets[1]<<'-'<<L.pockets[2]<<'-'<<L.pockets[3];
        }
        a.argument=w.str();done();
    } else if(a.verb=="ride") {
        // ride: the nearest carter books their nearest road and the traveler stands beside the waiting wagon (test harness only).
        if(!end() || std::string_view(screen(g))!="game" || !g.m_player || g.m_connected)return done("game-required");
        a.argument=travelPlaytestRide(g);done();
    } else if(a.verb=="board") {
        // board [card]: the nearest notice paper is read as a use of it would (GuildBoardView.inl; test harness only)
        std::string what;line>>what;
        if(std::string_view(screen(g))!="game" || !g.m_player)return done("game-required");
        a.argument=std::string("board_")+guild_board::playtestBoard(g,what=="card");done();
    } else if(a.verb=="objects") {
        // objects [radius]: the placed objects within radius blocks of the player, nearest first, as
        // type:mark(hex)@dx,dy,dz (test harness only).
        float radius=24;
        line>>radius;
        if(std::string_view(screen(g))!="game" || !g.m_player)return done("game-required");
        const auto &p=g.m_player->m_entityData.position;
        std::vector<std::pair<float,std::string>> found;
        g.m_world.enterRegionsAndZones();
        const int zx0=int(p[0])/256,zy0=int(p[1])/256;
        for(int zx=zx0-1;zx<=zx0+1;++zx)for(int zy=zy0-1;zy<=zy0+1;++zy)if(Zone *z=g.m_world.zone(zx,zy)) {
            auto list=[&](const auto &objects,const char *kind) {
                for(const auto &o:objects) {
                    const auto d=plasma::Vector<3,float>(o.position-p);
                    if(d.squaredLength()>radius*radius)continue;
                    std::ostringstream one;
                    one<<kind<<int(o.type)<<':'<<std::hex<<unsigned(o.unused38)<<std::dec<<'@'<<int(std::lround(d[0]))<<','<<int(std::lround(d[1]))<<','<<int(std::lround(d[2]));
                    found.push_back({d.squaredLength(),one.str()});
                }
            };
            list(z->m_objects,"");
            list(z->m_guildDisplays,"g"); // the town's drawn fixtures (ward furnishings, displays)
        }
        g.m_world.leaveZones();g.m_world.leaveRegions();
        std::sort(found.begin(),found.end());
        std::ostringstream w;w<<"objects"<<found.size();
        for(size_t i=0;i<found.size() && i<30;++i)w<<'_'<<found[i].second;
        a.argument=w.str();done();
    } else if(a.verb=="folk") {
        // folk [radius]: the zone's spawn count, and the named creatures within radius blocks (test harness only)
        float radius=40;
        line>>radius;
        if(std::string_view(screen(g))!="game" || !g.m_player)return done("game-required");
        const auto &p=g.m_player->m_entityData.position;
        std::ostringstream w;
        g.m_world.enterRegionsAndZones();
        if(Zone *z=g.m_world.zone(int(p[0])/256,int(p[1])/256)) {
            int court=0;
            for(const Spawn *sp:z->m_spawns)if((sp->questZone[2]&~255)==0x43510000 && (sp->questZone[2]&255)>=18)++court;
            w<<"folk_spawns"<<z->m_spawns.size()<<"_works"<<court;
            // Which generators fill the zone: the spawns by tag family, in order of first appearance.
            std::vector<std::pair<int,int>> families;std::vector<int> firsts;
            for(size_t i=0;i<z->m_spawns.size();++i) {
                const int family=int(unsigned(z->m_spawns[i]->questZone[2])>>16);
                auto it=std::find_if(families.begin(),families.end(),[&](const auto &f){return f.first==family;});
                if(it==families.end()){families.push_back({family,1});firsts.push_back(int(i));}else ++it->second;
            }
            for(size_t i=0;i<families.size();++i)w<<"_f"<<std::hex<<families[i].first<<std::dec<<'x'<<families[i].second<<"at"<<firsts[i];
        } else w<<"folk_nozone";
        g.m_world.leaveZones();g.m_world.leaveRegions();
        int shown=0;
        for(const auto &entry:g.m_world.m_creatures) {
            const Creature *c=entry.second;
            if(!c || c==g.m_player)continue;
            const auto d=plasma::Vector<3,float>(c->m_entityData.position-p);
            if(d.squaredLength()>radius*radius)continue;
            if(++shown>24)continue;
            std::string name(c->m_entityData.name,strnlen(c->m_entityData.name,16));
            for(char &ch:name)if(ch==' ')ch='-';
            w<<'_'<<(name.empty()?"race"+std::to_string(c->m_entityData.race):name)<<'@'<<int(d[0])<<','<<int(d[1])<<','<<int(d[2]);
            // What holds or moves a townsperson: steps off their spawn point, street duty and alarm, path
            // length, ability, opponent, talk hold, and the idle stroll's phase.
            if(c->m_entityData.hostilityType==HostilityFriendlyNpc) {
                const auto o=plasma::Vector<3,float>(c->m_entityData.position-c->m_entityData.origin);
                const auto &book=idle_watch::book();const auto it=book.find(c->m_id);
                w<<"["<<int(std::lround(o[0]))<<','<<int(std::lround(o[1]))<<" d"<<c->m_streetDuty<<(c->m_streetActive?"A":"")
                 <<" p"<<c->m_path.size()<<" a"<<int(c->m_entityData.currentAbility)<<(c->m_opponentId?" opp":"")
                 <<(c->m_talkHoldMs?" talk":"")<<" i"<<(it==book.end()?-1:it->second.phase)<<(it!=book.end() && it->second.townsfolk?"t":"")<<"]";
            }
            // Patch 727: a pet or hired hand of the player's, and the foe it has engaged (the id's low digits).
            if(c->m_entityData.hostilityType==HostilityPet)
                w<<"[pet#"<<(c->m_id&0xffff)<<(c->m_entityData.ownerId==g.m_player->m_id?"-mine":"")<<(g.m_player->m_paidGuildCompanion==c->m_id?"-hired":"")
                 <<" opp"<<(c->m_opponentId&0xffff)<<" hp"<<int(c->m_entityData.hp)<<"]";
            if(c->m_entityData.hostilityType==HostilityEnemy && c->m_opponentId)
                w<<"[#"<<(c->m_id&0xffff)<<" vs"<<(c->m_opponentId==g.m_player->m_id?std::string("me"):std::to_string(c->m_opponentId&0xffff))<<"]";
        }
        w<<"_near"<<shown;
        a.argument=w.str();done();
    } else if(a.verb=="perch") {
        // perch <height>: hold the player that high over where they stand; perch 0 lets go.
        float height=0;
        if(!(line>>height) || !end() || !g.m_player || g.m_connected)return done("invalid-perch");
        auto &s=state();
        const auto &p=g.m_player->m_entityData.position;
        if(height<=0)s.perched=false;
        else {
            s.perchX=double(p[0]);s.perchY=double(p[1]);s.perchZ=double(p[2])+double(height);
            s.perched=true;
        }
        g.m_player->m_entityData.hp=g.m_player->maxHP(); // the drop from a perch is not what is being looked at
        done();
    } else if(a.verb=="tilt" || a.verb=="turn") {
        // tilt <pitch>: the camera's pitch alone; turn <degrees>: its yaw, from where it looks now.
        float value=0;
        if(!(line>>value) || !end())return done("invalid-look");
        if(a.verb=="tilt")face(g,g.m_cameraRotation[2],value);
        else face(g,std::fmod(g.m_cameraRotation[2]+value+720.f,360.f),g.m_cameraRotation[0]);
        done();
    } else if(a.verb=="look") {
        float yaw=0,pitch=0;
        if(!(line>>yaw>>pitch) || !end())return done("invalid-look");
        face(g,yaw,pitch);
        done();
    } else if(a.verb=="clock") {
        float hour=0;
        if(!(line>>hour) || !end() || hour<0 || hour>=24 || g.m_connected)return done("invalid-clock");
        g.m_world.m_time=int(hour*3600000.f);
        done();
    } else if(a.verb=="where") {
        if(!g.m_player || !end())return done("game-required");
        const auto &p=g.m_player->m_entityData.position;
        std::ostringstream w;
        w<<"where_"<<int(p[0])<<'_'<<int(p[1])<<'_'<<int(p[2])<<"_yaw"<<int(g.m_cameraRotation[2])<<"_pitch"
         <<int(g.m_cameraRotation[0])<<"_hour"<<g.m_world.m_time/3600000<<"_hp"<<int(g.m_player->m_entityData.hp);
        // Patch 766: the exact place in tenths and whether the traveler is in water, to time a river's push.
        w<<"_at"<<int(float(p[0])*10.f)<<'_'<<int(float(p[1])*10.f)
         <<((g.m_player->m_entityData.flags&(1<<CreatureFlagInWater))?"_wet":"_dry");
        {
            g.m_world.enterZones();
            const auto flow=cube::stream_push::flowAt(g.m_world,p);
            const auto pull=cube::stream_push::carry(g.m_world,*g.m_player);
            g.m_world.leaveZones();
            w<<"_flow"<<int(std::lround(flow[0]*10.f))<<'_'<<int(std::lround(flow[1]*10.f))
             <<"_pull"<<int(std::lround(pull[0]*10.f))<<'_'<<int(std::lround(pull[1]*10.f));
            // The feet in hundredths and the block types at the feet's block, the one over it and the one under.
            const auto &me=g.m_player->m_entityData;
            const float feet=float(p[2])-me.appearance.size[2]*.5f;
            const int fz=int(std::floor(feet)),bx=int(p[0]),by=int(p[1]);
            w<<"_feet"<<int(std::lround(feet*100.f))<<"_b"<<int(g.m_world.getBlock(bx,by,fz-1,nullptr).blockType())
             <<'.'<<int(g.m_world.getBlock(bx,by,fz,nullptr).blockType())<<'.'<<int(g.m_world.getBlock(bx,by,fz+1,nullptr).blockType())
             <<"_ab"<<int(me.currentAbility)<<(me.binaryToggles.climbing?"_climb":"")
             <<"_share"<<int(std::lround(cube::stream_push::wetShare(g.m_world,*g.m_player)*100.f))
             <<"_size"<<int(std::lround(me.appearance.size[0]*100.f))<<'x'<<int(std::lround(me.appearance.size[2]*100.f))
             <<"_hostile"<<int(me.hostilityType)<<(g.m_world.m_localPlayer==g.m_player?"_local":"_notlocal");
        }
        int cx=0,cy=0;
        g.m_world.enterRegions();
        if(nearestTown(g,cx,cy))w<<"_town"<<cx<<'_'<<cy<<(northernTown(cy)?"_north":"_south");
        g.m_world.leaveRegions();
        {
            std::wstring title,detail;
            g.m_world.enterRegionsAndZones();
            const bool stands=wildplaces::place(g.m_world,p,title,detail);
            Zone *zone=g.m_world.zone(int(p[0])/BlocksPerZone,int(p[1])/BlocksPerZone);
            const int base=zone?zone->m_wildPlaceBase:0,kind=zone?zone->m_wildPlace:-1;
            const int px=zone?zone->m_wildPlaceX:0,py=zone?zone->m_wildPlaceY:0;
            g.m_world.leaveZones();g.m_world.leaveRegions();
            if(stands){w<<"_place-";for(wchar_t c:title)w<<(c==L' '?'-':char(c));}
            if(kind>=0)w<<"_kind"<<kind<<"_base"<<base<<"_at"<<px<<"_"<<py;
            else if(kind<-1)w<<"_noplace"<<(-2-kind);
        }
        a.argument=w.str();done();
    } else if(a.verb=="column" || a.verb=="sink") {
        // column [dx dy]: the block column under the player (or beside them): its base, size and runs of solid,
        // air and water from the top down, with the Undercity builder's counts. sink <n>: the player is set n
        // blocks lower (into a hall under the ground). Test harness only.
        if(!g.m_player)return done("game-required");
        auto &e=g.m_player->m_entityData;
        if(a.verb=="sink") {
            int n=0;line>>n;
            e.position[2]-=Fixed(n);e.velocity={0.f,0.f,0.f};
            g.m_player->m_drawnPosition=e.position;g.m_player->m_fallStartHeight=float(e.position[2]);
            return done();
        }
        int dx=0,dy=0;line>>dx>>dy;
        const int x=int(e.position[0])+dx,y=int(e.position[1])+dy;
        std::ostringstream w;
        g.m_world.enterZones();
        Zone *zone=g.m_world.zone(x/256,y/256);
        Field *f=zone?g.m_world.getField(x,y,zone):nullptr;
        if(!f)w<<"column_none";
        else {
            w<<"column_"<<x<<'_'<<y<<"_feet"<<int(e.position[2])<<"_base"<<f->m_baseZ<<"_size"<<f->m_size<<"_ground"<<f->m_groundZ<<'_';
            int run=0;char kind=0;
            for(int i=f->m_size-1;i>=0;--i) {
                const int t=f->m_blocks[i].blockType();
                const char c=t==BlockAir?'a':t==BlockWater?'w':'s';
                if(c!=kind){if(run)w<<kind<<run;kind=c;run=0;}
                ++run;
            }
            if(run)w<<kind<<run;
            if(zone->m_scarBasin)
                w<<"_basin"<<zone->m_scarBasin<<"_gate"<<zone->m_scarGate<<"_rise"<<zone->m_scarLiftFrame;
        }
        g.m_world.leaveZones();
        const auto &u=wollay::works::underStat();
        w<<"_under-calls"<<u.calls.load()<<"-g"<<u.g.load()<<"-top"<<u.top.load()<<"-carved"<<u.carved.load()<<"-skipped"<<u.skipped.load();
        a.argument=w.str();done();
    } else if(a.verb=="foe") {
        // foe [range [race [back]]]: stand five blocks (or back) from the nearest living enemy (of that race) and
        // face it (test harness only).
        if(std::string_view(screen(g))!="game" || !g.m_player || g.m_connected)return done("game-required");
        int range=400,ofRace=-1;float back=5.f;line>>range;
        if(line>>ofRace)line>>back;
        line.clear();
        if(!end())return done("invalid-range");
        const auto me=g.m_player->m_entityData.position;
        Creature *best=nullptr;float bestD=float(range)*float(range);
        g.m_world.enterRegions();
        for(auto &entry:g.m_world.m_creatures) {
            Creature *c=entry.second;
            if(!c || c==g.m_player || c->m_entityData.hostilityType!=HostilityEnemy || c->m_entityData.hp<=0)continue;
            if(ofRace>=0 && int(c->m_entityData.race)!=ofRace)continue;
            const float dx=float(c->m_entityData.position[0]-me[0]),dy=float(c->m_entityData.position[1]-me[1]);
            const float d=dx*dx+dy*dy;
            if(d<bestD){bestD=d;best=c;}
        }
        if(!best){g.m_world.leaveRegions();return done("no-foe");}
        const auto fp=best->m_entityData.position;
        float dx=float(me[0]-fp[0]),dy=float(me[1]-fp[1]);
        const float len=std::sqrt(dx*dx+dy*dy);
        if(len>0.5f){dx/=len;dy/=len;}else{dx=0;dy=1;}
        auto &t=state().travel;t=Travel{};
        t.mode=1;t.x=int(float(fp[0])+dx*back);t.y=int(float(fp[1])+dy*back);t.z=int(fp[2])+30;
        // Camera yaw 0 looks -Y (and 90 looks +X); turn from the stand toward the foe.
        const float yaw=std::atan2(-dx,dy)*57.2958f;
        face(g,std::fmod(yaw+720.f,360.f),g.m_cameraRotation[0]);
        a.argument="foe_"+std::to_string(best->m_id)+"_lvl"+std::to_string(best->m_entityData.level)+"_"+
                   std::string(best->m_entityData.name,strnlen(best->m_entityData.name,16));
        for(auto &ch:a.argument)if(ch==' '||ch=='\t')ch='-';
        g.m_world.leaveRegions();
        t.deadline=GetTickCount64()+60000;
        a.stage=6;
    } else if(a.verb=="slay") {
        // slay [range]: the local host fells every living enemy within range of the player, each with one blow of
        // the player's (test harness only; PlaytestSlay.h), so a route test can watch what a keeper's fall sets going.
        if(std::string_view(screen(g))!="game" || !g.m_player || g.m_connected)return done("game-required");
        int range=60;line>>range;
        if(!end())return done("invalid-range");
        const auto me=g.m_player->m_entityData.position;
        int felled=0;
        a.argument="slay";
        g.m_world.enterRegions();
        for(auto &entry:g.m_world.m_creatures) {
            Creature *c=entry.second;
            if(!c || c==g.m_player || c->m_entityData.hostilityType!=HostilityEnemy || c->m_entityData.hp<=0)continue;
            const float dx=float(c->m_entityData.position[0]-me[0]),dy=float(c->m_entityData.position[1]-me[1]);
            const float dz=float(c->m_entityData.position[2]-me[2]);
            if(dx*dx+dy*dy>float(range)*float(range) || std::abs(dz)>40.f)continue;
            HitPacket hit;
            hit.attackerId=g.m_player->m_id;hit.targetId=c->m_id;
            hit.damage=c->maxHP()*40.f+1000.f;
            hit.position=c->m_entityData.position;
            playtest_slay::ask(hit);
            if(++felled<=6)a.argument+="_lvl"+std::to_string(c->m_entityData.level)+"-"+
                                       std::string(c->m_entityData.name,strnlen(c->m_entityData.name,16));
        }
        a.argument+="_felled"+std::to_string(felled);
        for(auto &ch:a.argument)if(ch==' '||ch=='	')ch='-';
        g.m_world.leaveRegions();
        done();
    } else if(a.verb=="aim") {
        // aim: the camera turns toward the nearest friendly townsperson within eight blocks, and says who they are,
        // which way they face and what they are doing (test harness only).
        if(std::string_view(screen(g))!="game" || !g.m_player || !end())return done("game-required");
        const auto &p=g.m_player->m_entityData.position;
        const Creature *best=nullptr;double bestD=64.;
        for(const auto &entry:g.m_world.m_creatures) {
            const Creature *c=entry.second;
            if(!c || c->m_entityData.hp<=0 || c->m_entityData.hostilityType!=HostilityFriendlyNpc)continue;
            const double dx=double(c->m_entityData.position[0])-double(p[0]),dy=double(c->m_entityData.position[1])-double(p[1]),d=dx*dx+dy*dy;
            if(std::abs(float(c->m_entityData.position[2]-p[2]))<3.f && d<bestD){bestD=d;best=c;}
        }
        if(!best)return done("no-one-near");
        const float dx=float(p[0]-best->m_entityData.position[0]),dy=float(p[1]-best->m_entityData.position[1]);
        face(g,std::fmod(std::atan2(-dx,dy)*57.2958f+720.f,360.f),g.m_cameraRotation[0]);
        std::ostringstream w;
        w<<"aim_"<<int(std::lround(std::sqrt(bestD)*10.))<<"_yaw"<<int(std::lround(best->m_entityData.rotation[2]))
         <<"_drawn"<<int(std::lround(best->m_drawnRotation[2]))<<"_a"<<int(best->m_entityData.currentAbility)
         <<"_tag"<<std::hex<<best->m_entityData.questZone[2];
        a.argument=w.str();done();
    } else if(a.verb=="choir") {
        // choir ask | state: patch 726. ask talks to the nearest Cloud Parrot within 30 blocks as the talk key does
        // (its answer opens the strip; key ENTER takes the first choice); state says what this screen knows.
        std::string what;line>>what;
        if(std::string_view(screen(g))!="game" || !g.m_player)return done("game-required");
        std::ostringstream w;
        if(what=="ask") {
            const auto &p=g.m_player->m_entityData.position;
            Creature *best=nullptr;double bestD=30.*30.;
            for(const auto &entry:g.m_world.m_creatures) {
                Creature *c=entry.second;
                if(!c || c->m_entityData.hp<=0)continue;
                const auto &e=c->m_entityData;
                if(!choir::bird(e.race,e.questZone[2],e.hostilityType,e.name))continue;
                const double dx=double(e.position[0])-double(p[0]),dy=double(e.position[1])-double(p[1]),dz=double(e.position[2])-double(p[2]),d=dx*dx+dy*dy+dz*dz;
                if(d<bestD){bestD=d;best=c;}
            }
            if(!best)return done("no-bird-near");
            w<<"choir_ask_bird"<<best->m_id<<"_gap"<<int(std::sqrt(bestD))<<"_callable"<<choir::callable(*best)<<"_open"<<choir::isOpen();
            choir::ask(g,*best);
        } else {
            w<<"choir_open"<<choir::isOpen();
            for(const auto &entry:g.m_world.m_creatures) {
                const Creature *c=entry.second;
                if(!c)continue;
                const auto &e=c->m_entityData;
                if(!choir::bird(e.race,e.questZone[2],e.hostilityType,e.name))continue;
                const auto &p=g.m_player->m_entityData.position;
                w<<"_bird"<<c->m_id<<"_callable"<<choir::callable(*c)<<"_at"<<int(e.position[0]-p[0])<<","<<int(e.position[1]-p[1])<<","<<int(e.position[2]-p[2]);
            }
        }
        a.argument=w.str();done();
    } else if(a.verb=="use") {
        // use: the interact input is held for three frames, as a tap of the key is (test harness only).
        if(!end())return done("invalid-range");
        state().useFrames=3;
        done();
    } else if(a.verb=="pose") {
        // pose <ability> <ms>: the test traveler is held at that moment of that ability; pose 0 0 lets go (test harness only, local games).
        int id=0,ms=0;
        if(!(line>>id>>ms) || !end() || id<0 || id>255 || ms<0 || !g.m_player || g.m_connected)return done("invalid-pose");
        if(!id && state().poseAbility){g.m_player->m_entityData.currentAbility=0;g.m_player->m_entityData.timeSinceAbility=0;}
        state().poseAbility=id;state().poseMs=ms;done();
    } else if(a.verb=="moves") {
        // moves: the abilities the traveler began since the last call, in order (test harness only).
        if(!end())return done("invalid-range");
        a.argument="moves"+state().moves;state().moves.clear();done();
    } else if(a.verb=="hold") {
        // hold <input> <frames>: a controller input (Controller.h: 0 the left mouse button, 1 the right, 14
        // space) is held down for that many frames (test harness only, local games).
        int input=-1,frames=0;
        if(!(line>>input>>frames) || !end() || input<0 || input>17 || frames<1 || frames>20000 || (g.m_connected && g.hostCode().empty()))return done("invalid-hold");
        state().held[input]=frames;
        done();
    } else if(a.verb=="wield") {
        // wield <weapon id> | glider: the test traveler holds that weapon (ItemIds.h; 15 the greatsword), or
        // carries a hang glider and opens it (test harness only, local games).
        std::string what;
        if(!(line>>what) || !end() || std::string_view(screen(g))!="game" || !g.m_player || (g.m_connected && g.hostCode().empty()))return done("game-required");
        auto &e=g.m_player->m_entityData;
        if(what=="glider") {
            Item glider;glider.category=ItemCategorySpecial;glider.id=SpecialItemHangGlider;
            e.equipment.special=glider;
            if(e.skillLevels[SkillHangGliding]<5)e.skillLevels[SkillHangGliding]=5; // an unlearned glider folds at once
            e.setToggles((1<<CreatureToggleGliding),true);
        } else {
            Item blade;blade.category=ItemCategoryWeapon;blade.id=std::atoi(what.c_str());blade.material=ItemMaterialIron;blade.level=e.level;
            e.equipment.weaponRight=blade;e.equipment.weaponLeft=Item();
        }
        done();
    } else if(a.verb=="cast" || a.verb=="struck") {
        // Patch 730 (test harness only, local games). cast <node>: the test traveler takes that skill tree
        // node's class and school, knows it alone, has it on ability key 1 (hold 2 n presses it), full mana and
        // no recovery, and the nearest living enemy within 30 blocks is noted with its health. struck: that
        // enemy's health then and now and its slow, and whether the traveler's drawn pose is a number.
        if(std::string_view(screen(g))!="game" || !g.m_player || g.m_connected)return done("game-required");
        auto &me=*g.m_player;auto &e=me.m_entityData;
        auto &st=state();
        if(a.verb=="cast") {
            int id=0;
            if(!(line>>id) || !end())return done("invalid-node");
            const skill_tree::Node *n=skill_tree::node(id);
            skill_tree::Book *b=skill_tree::bookOf(me);
            if(!n || !b || n->kind!=skill_tree::KindActive)return done("not-active");
            if(n->cls!=ClassNone)e.classType=n->cls;
            const int spec=skill_tree::specOfTree(n->tree);
            if(spec>=0)e.specialization=(unsigned char)spec;
            skill_tree::Ranks r{};r[id]=1;
            b->slots.fill(0);b->slots[0]=(unsigned short)id;
            skill_tree::learn(me,r);
            const int ability=skill_tree::activeAbility(*n);
            me.m_skillCooldowns[ability]=0;e.mp=1.f;e.stunTime=0;
            st.castFoe=0;st.castFoeHp=0.f;st.castNode=id;
            float best=30.f*30.f;
            g.m_world.enterRegions();
            for(auto &entry:g.m_world.m_creatures) {
                Creature *c=entry.second;
                if(!c || c==&me || c->m_entityData.hostilityType!=HostilityEnemy || c->m_entityData.hp<=0)continue;
                if(id==784 && (c->isBoss() || c->m_foe.markedBoss))continue;
                const float dx=float(c->m_entityData.position[0]-e.position[0]),dy=float(c->m_entityData.position[1]-e.position[1]);
                if(dx*dx+dy*dy<best){best=dx*dx+dy*dy;st.castFoe=c->m_id;st.castFoeHp=c->m_entityData.hp;}
            }
            // The enemy is set 2.5 blocks ahead along the traveler's aim on the traveler's own footing, still and
            // at full health, so each cast meets it alike.
            if(Creature *foe=st.castFoe?g.m_world.creatureByID(st.castFoe):nullptr) {
                const auto aim=skill_tree::groundAim(me);
                auto &f=foe->m_entityData;
                f.position=e.position;f.position[0]+=Fixed(aim[0]*2.5f);f.position[1]+=Fixed(aim[1]*2.5f);
                f.velocity={0.f,0.f,0.f};f.hp=foe->maxHP();foe->m_drawnPosition=f.position;
                f.slowedTime=0;f.stunTime=0;
                st.castFoeHp=f.hp;best=6.25f;
            }
            g.m_world.leaveRegions();
            a.argument="cast_"+std::to_string(id)+"_ability"+std::to_string(ability)+"_foe"+std::to_string(st.castFoe&0xffff)+
                       "_hp"+std::to_string(int(st.castFoeHp))+"_at"+std::to_string(int(std::sqrt(best)));
            return done();
        }
        if(!end())return done("invalid-range");
        const auto &an=me.m_animationState;
        auto fin=[](const plasma::Vector<3,float> &v){return std::isfinite(v[0])&&std::isfinite(v[1])&&std::isfinite(v[2]);};
        const bool drawn=fin(an.m_creatureRotation)&&fin(an.m_bodyRotation)&&fin(an.m_rightHandOffset)&&fin(an.m_rightHandRotation)&&
                         fin(an.m_creatureOffset)&&fin(an.m_bodyOffset);
        Creature *foe=st.castFoe?g.m_world.creatureByID(st.castFoe):nullptr;
        std::ostringstream w;
        w<<"struck_"<<st.castNode<<"_hp"<<int(st.castFoeHp)<<"to"<<(foe?int(foe->m_entityData.hp):-1)
         <<"_slow"<<(foe?int(foe->m_entityData.slowedTime):-1)<<"_stun"<<(foe?int(foe->m_entityData.stunTime):-1)
         <<(drawn?"_drawn":"_NOT-DRAWN")<<"_mp"<<int(e.mp*100.f);
        if(st.castNode==784 && foe)
            w<<"_stone"<<petrify::remaining(*foe)<<"_xy"<<foe->m_entityData.position[0].raw<<","<<foe->m_entityData.position[1].raw;
        a.argument=w.str();
        return done();
    } else if(a.verb=="coins") {
        // coins <copper>: the test traveler's purse (test harness only; patch 739, it was "marks")
        // Patch 740: with no number it reports the purse (coins_<copper>), so a stake's way can be followed.
        int n=0;
        if(std::string_view(screen(g))!="game" || !g.m_player)return done("game-required");
        if(!(line>>n)){a.argument="coins_"+std::to_string(g.m_player->m_inventory.m_copperBalance);return done();}
        if(!end() || n<0)return done("game-required");
        g.m_player->m_inventory.m_copperBalance=n;done();
    } else if(a.verb=="wear") {
        // wear <charm> | amulet: the test traveler puts on the first guild keepsake of that charm
        // (QuestScenarios.h Charm; 5 the feather), or one of Alpha's own silver amulets (test harness only).
        std::string what;
        if(!(line>>what) || std::string_view(screen(g))!="game" || !g.m_player || (g.m_connected && g.hostCode().empty()))return done("game-required");
        if(what!="pet" && !end())return done("game-required");
        Item worn;
        // Patch 727: wear pet <race>: a level-one pet of that race in the pet slot (its companion follows).
        if(what=="pet") {
            int race=-1;
            if(!(line>>race) || race<0 || !end())return done("invalid-pet");
            Item pet;pet.category=ItemCategoryPet;pet.id=race;pet.level=1;
            g.m_player->m_entityData.equipment.pet=pet;
            return done();
        }
        if(what=="amulet"){worn.category=ItemCategoryNeck;worn.material=ItemMaterialSilver;worn.rarity=2;worn.level=1;}
        else {
            const int charm=std::atoi(what.c_str());
            for(int i=0;i<quests::scenarioCount() && !worn.category;++i)
                if(const auto *s=quests::scenario(i);s && int(s->charm)==charm && !quests::ringCharm(s->charm))worn=quests::keepsake(i,1);
            if(!worn.category)return done("invalid-charm");
        }
        g.m_player->m_entityData.equipment.neck=worn;
        done();
    } else if(a.verb=="hale") {
        // hale: the test traveler's health is held full from here on (test harness only).
        if(!end())return done("invalid-range");
        state().hale=true;
        if(g.m_player && g.m_player->m_entityData.hp<=0.f)g.m_player->m_entityData.hp=g.m_player->maxHP();
        done();
    } else if(a.verb=="provoke" || a.verb=="foes" || a.verb=="die") {
        // Patch 715 (test harness only, local games). provoke [range]: every living enemy within range takes the
        // player for its foe. foes [range]: how many are within range, and the nearest six with where they stand
        // and whether they still hold the player as a foe. die: the player's health drops to nothing, so a script
        // can watch a fall and what follows it.
        if(std::string_view(screen(g))!="game" || !g.m_player || g.m_connected)return done("game-required");
        if(a.verb=="die") {
            if(!end())return done("invalid-range");
            state().hale=false;g.m_player->m_entityData.hp=0.f;
            return done();
        }
        int range=40;line>>range;
        if(!end())return done("invalid-range");
        const auto me=g.m_player->m_entityData.position;
        std::vector<std::pair<float,Creature*>> close;
        g.m_world.enterRegions();
        for(auto &entry:g.m_world.m_creatures) {
            Creature *c=entry.second;
            if(!c || c==g.m_player || c->m_entityData.hostilityType!=HostilityEnemy || c->m_entityData.hp<=0)continue;
            const float dx=float(c->m_entityData.position[0]-me[0]),dy=float(c->m_entityData.position[1]-me[1]);
            if(dx*dx+dy*dy>float(range)*float(range))continue;
            if(a.verb=="provoke")c->m_aggro[g.m_player->m_id]=6.f;
            close.push_back({dx*dx+dy*dy,c});
        }
        std::sort(close.begin(),close.end());
        std::ostringstream w;
        w<<a.verb<<'_'<<close.size();
        for(size_t n=0;n<close.size() && n<6;++n) {
            const Creature &c=*close[n].second;
            w<<"_"<<(c.m_id&0xffff)<<"@"<<int(c.m_entityData.position[0])-int(me[0])<<","<<int(c.m_entityData.position[1])-int(me[1])
             <<(c.m_aggro.count(g.m_player->m_id)?"!":"")<<(c.m_opponentId==g.m_player->m_id?"*":"");
            if(c.m_entityData.questZone[2]==wollay::ScarGuardian)
                w<<"[keeper"<<c.m_entityData.questZone[0]<<" dz"<<float(c.m_entityData.position[2]-me[2])
                 <<" hp"<<c.m_entityData.hp<<" home"<<c.m_entityData.spawnSlot[0]<<","<<c.m_entityData.spawnSlot[1]<<"]";
        }
        g.m_world.leaveRegions();
        a.argument=w.str();done();
    } else if(a.verb=="status" && end())done();
    else done("unknown-command");
}
inline void poll(GameController &g,plasma::D3D9Engine &engine) {
    auto &s=state();if(s.file.empty())return;
    auto &a=s.pending;
    if(s.hale && g.m_player && g.m_player->m_entityData.hp>0.f)g.m_player->m_entityData.hp=g.m_player->maxHP();
    // (The game reads held inputs from the keyboard device, which a script cannot press: "use" holds interact here,
    // after the device was sampled and before the frame's update.)
    if(s.useFrames>0){g.m_inputs[InputKeyR]=true;--s.useFrames;}
    if(s.poseAbility && g.m_player){g.m_player->m_entityData.currentAbility=(unsigned char)s.poseAbility;g.m_player->m_entityData.timeSinceAbility=s.poseMs;}
    if(g.m_player){const bool rolling=g.m_player->m_entityData.rollTime>0;if(rolling && !s.wasRolling && s.moves.size()<600)s.moves+="_R"+std::to_string(s.moveAbility)+"@"+std::to_string(s.moveSince);s.wasRolling=rolling;}
    if(g.m_player){const auto &e=g.m_player->m_entityData;const int id=int(e.currentAbility),since=int(e.timeSinceAbility);if(id!=s.moveAbility || since<s.moveSince){if(id && s.moves.size()<600)s.moves+="_"+std::to_string(id);}s.moveAbility=id;s.moveSince=since;}
    for(int i=0;i<18;++i)if(s.held[i]>0){g.m_inputs[i]=true;--s.held[i];}
    if(a.stage==5) {
        int rowX=0,rowY=0,buttonX=0,buttonY=0;
        if(GetTickCount64()>=a.deadline || !named(g,a.argument+"-row",a.row,rowX,rowY)) {
            a.error="row-did-not-settle";a.stage=3;return;
        }
        g.handleMouseMove(float(rowX),float(rowY));
        const int selected=a.argument=="character"?g.m_selectedCharacter:g.m_selectedWorld;
        if(selected!=a.row || !named(g,a.argument+"-select",-1,buttonX,buttonY)) {a.stable=0;return;}
        if(buttonX==a.x && buttonY==a.y)++a.stable;
        else {a.stable=0;a.x=buttonX;a.y=buttonY;}
        if(a.stable>=3) {
            g.handleMouseMove(float(a.x),float(a.y));
            a.stage=1;
        }
        return;
    }
    if(s.perched && g.m_player && a.stage!=6) {
        auto &e=g.m_player->m_entityData;
        e.position=plasma::Vector<3,Fixed>(Fixed(s.perchX),Fixed(s.perchY),Fixed(s.perchZ));
        e.velocity={0.f,0.f,0.f};
        g.m_player->m_fallStartHeight=float(e.position[2]);
    }
    if(a.stage==6) {
        s.perched=false;
        const std::string keep=a.argument;
        if(travel(g,a)) {
            if(keep.rfind("foe_",0)==0)a.argument=keep+"_"+a.argument;
            a.stage=3;
        }
        return;
    }
    if(a.stage==1) {
        if(!g.isCursorVisible()){a.error="cursor-hidden";a.stage=3;return;}
        if(controls::editing()){g.handleMouseMove(float(a.x),float(a.y));controls::click(a.buttonKey,a.x,a.y);a.stage=3;return;}
        g.handleMouseMove(float(a.x),float(a.y));g.handleButtonDown(a.button);a.stage=2;return;
    }
    if(a.stage==2) {
        if(a.verb=="key"){engine.keyReleased(static_cast<unsigned short>(a.vk));g.handleKeyUp(static_cast<unsigned char>(a.vk));}
        else g.handleButtonUp(a.button);
        a.stage=3;return;
    }
    const auto now=GetTickCount64();
    if(a.stage!=0 || now-s.checked<65)return;
    s.checked=now;
    std::istringstream line(request(s.file));
    std::string token;Command next;
    if(!(line>>token>>next.id>>next.verb) || token!=s.token || next.id<=s.last)return;
    a=std::move(next);
    start(g,engine,a,line);
}
inline void rendered(GameController &g,IDirect3DDevice9 *device) {
    auto &s=state();if(s.file.empty())return;
    auto &a=s.pending;++s.frame;const auto now=GetTickCount64();
    if(plasma::text_audit::current && !plasma::text_audit::current->frame(s.frame,now,std::string_view(screen(g))=="game"))
        plasma::text_audit::current.reset();
    if(a.stage==4) {
        a.error=backbuffer(device,s.file.parent_path()/("capture-"+a.argument+".bmp"));a.stage=3;
    }
    if(a.stage==3) {
        std::ostringstream reply;
        reply<<"token\tid\tresult\tdetail\ttick_ms\tframe\tscreen\tx\ty\n"<<s.token<<'\t'<<a.id<<'\t'
             <<(a.error.empty()?"ok":"error")<<'\t'<<(a.error.empty()?
                 ((a.verb=="goto"||a.verb=="where"||a.verb=="foe"||a.verb=="slay"||a.verb=="works"||a.verb=="folk"||a.verb=="moves"||a.verb=="board"||a.verb=="townmap"||a.verb=="column"||a.verb=="provoke"||a.verb=="foes"||a.verb=="objects"||a.verb=="aim"||a.verb=="ride"||a.verb=="cast"||a.verb=="struck"||a.verb=="coins") && !a.argument.empty()?a.argument:a.verb):a.error)<<'\t'<<now<<'\t'<<s.frame
             <<'\t'<<screen(g)<<'\t'<<a.x<<'\t'<<a.y<<'\n';
        // A temporarily open acknowledgement is retried without replaying the action.
        if(publish(sidecar(L".ack.tsv"),reply.str())){s.last=a.id;a=Command{};s.heartbeat=0;}
    }
    if(now-s.heartbeat>=300){status(g);s.heartbeat=now;}
}
}
