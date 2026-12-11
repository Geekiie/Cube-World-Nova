#pragma once
#include "cube/GameController.h"
#include "plasma/Node.h"
#include "cube/WollayControls.h"
#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace cube::playtest {
// Local, opt-in player input playback for the release acceptance route.
// It exercises the normal movement, interaction, combat and angling controls.
inline void sample(GameController &game)
{
    static const wchar_t *path=_wgetenv(L"NOVA_PLAYTEST_INPUT");
    if (!path || !*path) return;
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
                int vk=action=="shift" ? VK_LSHIFT : controls::binding(action.c_str());
                if (vk<=0 || vk>255) {valid=false;break;}
                next.push_back(vk);
            }
            if (valid) {
                release();applied=id;held=std::move(next);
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
            unsigned scan=MapVirtualKeyW(unsigned(vk==VK_CONTROL ? VK_LCONTROL : vk),MAPVK_VK_TO_VSC_EX);
            if (scan) keys[(scan&127u)|((scan&0xff00u)?128u:0u)]=128;
        }
    }
    controls::sample(game.m_inputs,keys.data(),buttons.data(),game.isCursorVisible());
    if (std::find(held.begin(),held.end(),VK_LSHIFT)!=held.end() && !controls::editing())
        game.m_inputs[InputKeyShift]=game.m_inputs[InputKeyShift2]=true;
}
}
