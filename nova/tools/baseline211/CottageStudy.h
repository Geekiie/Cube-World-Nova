#pragma once
#include "cube/GameController.h"
#include "cube/Creature.h"
#include "cube/WollayHome.h"
#include "cube/widgets/InventoryWidget.h"
#include "plasma/Engine.h"
#include "plasma/Node.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iterator>

namespace cube::cottage211 {
// The historic authority, save blob, item and interaction handlers are untouched.
// Requests use precisely the same mouse handlers as the original menu and bag.
inline std::filesystem::path folder() {
    static const wchar_t *capture=_wgetenv(L"NOVA_COTTAGE_STUDY");
    return capture && *capture ?std::filesystem::path(capture):std::filesystem::path();
}
inline int firstOccupied(const GameController &g,int tab) {
    const auto &bag=g.m_player->m_inventory.m_inventoryTabs;
    if(tab<0 || tab>=int(bag.size()))return -1;
    for(int i=0;i<int(bag[tab].size());++i)
        if(bag[tab][i].quantity>0 && bag[tab][i].item.category!=ItemCategoryNone)return i;
    return -1;
}
inline void frame(GameController &g) {
    static const auto root=folder();
    if(root.empty() || !g.m_player)return;
    static unsigned long long next=0;
    const auto time=GetTickCount64();
    if(time<next)return;
    next=time+220;
    static std::ofstream file(root/L"cottage.tsv",std::ios::app);
    if(file.tellp()==0)file<<"tick\trole\tx\ty\tz\tfocus\tbag\tcursor_quantity\ttab\tquantity\n";
    const auto &bag=g.m_player->m_inventory;
    const auto *view=g.m_inventoryWidget;
    const int tab=view?view->m_tabIndex:-1;
    const int slot=firstOccupied(g,tab);
    int count=slot<0?0:bag.m_inventoryTabs[tab][slot].quantity;
    int focus=0;
    const auto hover=g.m_hoveredObject;
    if(hover[0]>=0 && hover[1]>=0) {
        if(auto *z=g.m_world.zone(hover[0],hover[1]);z && hover[2]>=0 && hover[2]<int(z->m_objects.size())) {
            const auto &o=z->m_objects[hover[2]];
            if(wollay::isHome(o))focus=wollay::homeRole(o);
        }
    }
    auto row=[&](int role,double x,double y,double z){
        file<<time<<'\t'<<role<<'\t'<<std::fixed<<std::setprecision(4)<<x<<'\t'<<y<<'\t'<<z<<'\t'<<focus<<'\t'
            <<g.m_inventoryNode->isVisible()<<'\t'<<bag.m_cursor.quantity<<'\t'<<tab<<'\t'<<count<<'\n';};
    for(int center:{8397952,8397824}) {
        auto *r=g.m_world.getRecord(center/2048,center/2048);
        if(!r || r->kind!=Region::Record::SceneryCity)continue;
        auto t=wollay::townPlan(r->seed,int(r->center[0]),int(r->center[1]),r->radius);
        if(!wollay::startingCapital(t))continue;
        const int x=wollay::homeX(t),y=wollay::homeY(t);
        const auto z=(std::max)(10,int(r->height))+wollay::terrace(t,-t.extent+62);
        row(-1,x+.5,y-10+.5,z+1.);
        if(auto *zone=g.m_world.zone(x/256,y/256))for(const auto &o:zone->m_objects)
            if(wollay::isHome(o))row(wollay::homeRole(o),double(o.position[0]),double(o.position[1]),double(o.position[2]));
        break;
    }
    const auto p=g.m_player->m_entityData.position;
    row(0,double(p[0]),double(p[1]),double(p[2]));file.flush();
}
inline void pointer(GameController &g) {
    static const auto root=folder();
    if(root.empty() || !g.m_player)return;
    static unsigned long long last=0;
    std::ifstream input(root/L"pointer.txt");
    unsigned long long seq=0;std::string action;int which=0;
    if(!(input>>seq>>action) || seq<=last)return;
    last=seq;
    if(action=="bag") {g.handleKeyDown('B');g.handleKeyUp('B');return;}
    if(!g.isCursorVisible())return;
    auto *view=g.m_inventoryWidget;
    if(action=="stack" && g.m_inventoryNode->isVisible() && view) {
        int slot=firstOccupied(g,view->m_tabIndex);
        if(slot<0)slot=0;
        const int columns=(std::max)(1,int((view->viewWidth()-10)/(view->m_cellWidth+5)));
        g.handleMouseMove(view->viewX()+10.f+view->m_cellWidth*.5f+(slot%columns)*(view->m_cellWidth+5),
                          view->viewY()+40.f+view->m_cellHeight*.5f+(slot/columns)*(view->m_cellHeight+5));
    }
    else if(action=="tab" && input>>which && view && which>=0 && which<int(view->m_tabNodes.size())) {
        auto it=view->m_tabNodes.begin();std::advance(it,which);auto *node=*it;
        if(node && node->widget())g.handleMouseMove(node->widget()->viewX()+node->widget()->viewWidth()*.5f,
            node->widget()->viewY()+node->widget()->getViewHeight()*.5f);
    } else if(action=="outside") {
        for(int y=g.m_windowHeight/3;y<g.m_windowHeight-10;y+=27)
            for(int x=g.m_windowWidth/3;x<g.m_windowWidth-10;x+=29) {
                g.handleMouseMove(float(x),float(y));
                if(!g.m_engine->getPointerNode())return;
            }
    } else if(action=="press")g.handleButtonDown(plasma::MOUSE_BUTTON_LEFT);
    else if(action=="release")g.handleButtonUp(plasma::MOUSE_BUTTON_LEFT);
}
}
