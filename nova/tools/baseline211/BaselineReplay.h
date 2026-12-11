#pragma once
#include "cube/GameController.h"
#include "cube/CottageStudy.h"
#include "plasma/Node.h"
#include "plasma/Widget.h"
#include "cube/WollayControls.h"
#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace cube::playtest {
// Select the copied traveler's existing row through the original title menus.
// It stops permanently when the world opens, including on a later death.
inline void resumeComparison(GameController &game)
{
    static const bool enabled=_wgetenv(L"NOVA_BASELINE_RESUME")!=nullptr;
    static bool entered=false, down=false;
    static unsigned long long settled=0, nextClick=0;
    static plasma::Node *last=nullptr;
    static int lastX=-1,lastY=-1;
    if (!enabled || entered) return;
    const auto now=GetTickCount64();
    if (down) {game.handleButtonUp(plasma::MOUSE_BUTTON_LEFT);down=false;}
    if (game.m_gameScreen->isVisible() && !game.m_world.getName().empty()) {entered=true;return;}
    if (game.m_waitNode->isVisible() || !game.isCursorVisible()) return;
    plasma::Node *node=nullptr;
    bool click=false, title=false;
    if (game.m_characterListScreen->isVisible() && !game.m_characters.empty() && !game.m_characterRows.empty()) {
        click=game.m_selectedCharacter==0 && game.m_selectCharacterButton->isVisible();
        node=click?game.m_selectCharacterButton:game.m_characterRows[0];
    } else if (game.m_worldListScreen->isVisible() && !game.m_worlds.empty()) {
        auto row=game.m_worldRowsByIndex.find(0);
        if (row==game.m_worldRowsByIndex.end()) return;
        click=game.m_selectedWorld==0 && game.m_selectWorldButton->isVisible();
        node=click?game.m_selectWorldButton:row->second;
    } else if (game.m_startScreen->isVisible()) {
        title=click=true;node=game.m_startMenuNode;
    }
    if (!node || !node->isVisible() || !node->getParent() || !node->widget()) return;
    auto *widget=node->widget();
    const int x=int(widget->viewX()+widget->viewWidth()*.5f);
    const int y=int(widget->viewY()+(title?25.f:widget->getViewHeight()*.5f));
    if (x<0 || y<0 || x>=game.m_windowWidth || y>=game.m_windowHeight) return;
    game.handleMouseMove(float(x),float(y));
    if (node!=last || x!=lastX || y!=lastY) {
        last=node;lastX=x;lastY=y;settled=now;return;
    }
    if (click && now-settled>=120 && now>=nextClick) {
        game.handleButtonDown(plasma::MOUSE_BUTTON_LEFT);down=true;nextClick=now+650;
    }
}
// Local, opt-in player input playback for the release acceptance route.
// It exercises the normal movement, interaction, combat and angling controls.
inline void sample(GameController &game)
{
    static const wchar_t *path=_wgetenv(L"NOVA_PLAYTEST_INPUT");
    if (!path || !*path) return;
    resumeComparison(game);
    cottage211::pointer(game);
    static unsigned long long lastCheck=0, until=0, applied=0;
    static std::vector<int> held;
    const auto now=GetTickCount64();
    auto release=[&] {
        for (int vk:held) if (vk>VK_MBUTTON) game.handleKeyUp(static_cast<unsigned char>(vk));
        held.clear(); until=0;
    };
    if (until && now>=until) release();
    if (now-lastCheck>=75 && game.m_gameScreen->isVisible() && !game.m_world.getName().empty()) {
        lastCheck=now;
        unsigned long long id=0;
        int duration=0,mouseX=0,mouseY=0;
        std::ifstream input{std::filesystem::path(path)};
        if ((input>>id>>duration>>mouseX>>mouseY) && id>applied && duration>=0 && duration<=60000) {
            std::vector<int> next;
            std::string action;
            bool valid=true;
            while (input>>action) {
                int vk=controls::binding(action.c_str());
                if (vk<=0 || vk>255) {valid=false;break;}
                next.push_back(vk);
            }
            if (valid) {
                release();applied=id;held=std::move(next);
                static std::ofstream accepted(std::filesystem::path(path).parent_path()/L"accepted-input.tsv",std::ios::app);
                if(accepted.tellp()==0) accepted<<"tick_ms\tid\tduration_ms\tmouse_x\tmouse_y\tvirtual_keys\n";
                accepted<<now<<'\t'<<id<<'\t'<<duration<<'\t'<<mouseX<<'\t'<<mouseY<<'\t';
                for (int vk:held) accepted<<vk<<' ';
                accepted<<'\n';accepted.flush();
                if (mouseX || mouseY) game.handleMouseMove(float(std::clamp(mouseX,-3600,3600)),float(std::clamp(mouseY,-3600,3600)));
                for (int vk:held) if (vk>VK_MBUTTON) game.handleKeyDown(static_cast<unsigned char>(vk));
                until=now+(std::max)(1,duration);
            }
        }
    }
    if (!until) return;
    std::array<unsigned char,256> keys{};
    std::array<unsigned char,8> buttons{};
    for (int vk:held) {
        if (vk==VK_LBUTTON) buttons[0]=128;
        else if (vk==VK_RBUTTON) buttons[1]=128;
        else if (vk==VK_MBUTTON) buttons[2]=128;
        else {
            unsigned scan=MapVirtualKeyW(unsigned(vk),MAPVK_VK_TO_VSC_EX);
            if (scan) keys[(scan&127u)|((scan&0xff00u)?128u:0u)]=128;
        }
    }
    controls::sample(game.m_inputs,keys.data(),buttons.data(),game.isCursorVisible());
}
}
