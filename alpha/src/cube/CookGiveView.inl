// 2.2.11 the give slot of a village cook's conversation (CookGive.h), client side. Included at the
// end of GameControllerRender.cpp after GuildBoardView.inl, at file scope. Drawn like the guild's
// notice card: the menus' own NovaSkin card, wells, buttons and outlined text at the menus' scale.
// Patch 733: one row for each house special the cook sells: the dish in its well, its name, what it is
// and what it does, and a button with its price. Choosing it pays from the purse and leaves a signed
// order (InteractionGiveItem); the cook walks to the fire, cooks, and brings the dish over held out.
#include "cube/CookGive.h"
#include "KitchenCounterView.inl"
#include "cube/CookOrders.h"
#include "cube/NovaSkin.h"
#include "cube/WollayControls.h"
#include "cube/Interaction.h"
#include "cube/GameController.h"
#include "cube/WollayResidents.h"
#include "cube/widgets/InventoryWidget.h"
#include "cube/NovaDialogMenu.h"
#include "SupplyRunView.inl" // patch 733: the cook's rare supply run

namespace cube {
namespace cook_give {
namespace {
struct Row { float gx=0,gy=0,gw=0,gh=0; };
struct Panel {
    bool open=false;
    long long cook=0;
    unsigned long long openedAt=0,givenAt=0;
    bool given=false;long long givenTo=0;
    Row rows[4];int count=0,selected=0;
    float pointerX=0,pointerY=0;bool pointerKnown=false;
    float cx=0,cy=0,cw=0,ch=0;
    // Patch 733: 0 the bill of fare, 1 the cook is thinking (the host's answer is on its way), 2 the cook's
    // plea (a supply run is offered), 3 how the run she is waiting on stands.
    int mode=0;bool resolved=false;
    float ax=0,ay=0,aw=0,ah=0;
};
Panel panel;
bool inside(GameController &g,float x,float y,float w,float h) {
    const auto p=g.m_engine->getPointer();
    return p[0]>=x && p[0]<x+w && p[1]>=y && p[1]<y+h;
}
Creature *cookOf(GameController &g) {
    Creature *c=g.m_world.creatureByID(panel.cook);
    if(!c || !g.m_player || c->m_entityData.hp<=0 || g.m_player->m_entityData.hp<=0 ||
       !g.m_world.interactionLine(g.m_player->sightPosition(),c->sightPosition(),8.f)) return nullptr;
    return c;
}
std::wstring nameOf(const Creature &c) {
    const auto &n=c.m_entityData.name;
    std::wstring name;
    for(size_t i=0;i<sizeof(n) && n[i];++i) name+=wchar_t((unsigned char)n[i]);
    return name;
}
// Patch 733: the card is the cook's bill of fare. Each row is a house special with its price; Order pays
// for it from the purse and the cook goes to the fire (KitchenCounterView.inl placeOrder).
int purse(GameController &g) { return g.m_player?g.m_player->m_inventory.m_copperBalance:0; }
void give(GameController &g,int row) {
    Creature *c=cookOf(g);
    if(!c){panel.open=false;return;}
    const auto now=GetTickCount64();
    if(now-panel.openedAt<250 || now-panel.givenAt<800) return;
    const int *list=nullptr;
    const int n=wollay::cookorders::specials(wollay::wardRole(*c),list);
    if(row<0 || row>=n) return;
    panel.givenAt=now;
    if(!wollay::cookorders::placeOrder(g,*c,list[row]))return;
    g.m_inventoryWidget->updateRows();g.m_inventoryWidget->updateScrollButton();
    panel.given=true;panel.givenTo=c->m_id;panel.open=false;
}
// Patch 733: what the host answered when the cook was asked for the menu.
void resolve() {
    if(panel.resolved) return;
    const auto &a=supply_view::answer();
    const auto now=GetTickCount64();
    if(!a.given) {
        if(panel.mode==1 && now-panel.openedAt>700)panel.mode=0; // no word yet: the menu; a late plea still shows
        return;
    }
    panel.resolved=true;
    using namespace ambush::supply;
    const bool running=a.stage==Fetch || a.stage==Carried || a.stage==Dropped || a.stage==Taken;
    if(a.stage==Offered)panel.mode=2;
    else if(running && (a.flags&ThisCook))panel.mode=3;
    else panel.mode=0;
    panel.selected=0;panel.givenAt=0;
}
// The first button of the plea ("I'll do it") and of the status card ("Still looking"), then the second.
void answerCard(GameController &g,int button) {
    const auto now=GetTickCount64();
    if(now-panel.openedAt<350) return;
    Creature *c=cookOf(g);
    if(c && panel.mode==2 && button==0)supply_view::accept(g,*c);
    else if(panel.mode==3 && button==1)supply_view::abandon(g);
    panel.open=false;
}
void drawCard(GameController &g,Creature &c) {
    auto &st=skin::state();
    const float keepAlpha=st.alpha,keepK=st.k;
    skin::useEngine(g.m_engine);
    const float k=st.k;
    float W=460.f*k;
    if(W>float(g.m_windowWidth)-24.f) W=float(g.m_windowWidth)-24.f;
    const float pad=16.f*k,headerH=float(skin::HeaderHeight)*k,lineH=15.f*k;
    const std::wstring words=panel.mode==2?supply_view::plea(g,c,supply_view::answer()):supply_view::status(g);
    const auto lines=dialog_menu::wrapText(words,10.f,W-2*pad,9);
    const float H=headerH+18.f*k+lineH*float(lines.size())+58.f*k;
    const float x=std::floor((float(g.m_windowWidth)-W)*.5f),y=std::floor((std::max)(8.f,(float(g.m_windowHeight)-H)*.5f));
    skin::card(skin::Rect{x,y,W,H},skin::HeaderHeight,0);
    const auto pointer=g.m_engine->getPointer();
    const bool moved=panel.pointerKnown && (pointer[0]!=panel.pointerX || pointer[1]!=panel.pointerY);
    panel.pointerKnown=true;panel.pointerX=pointer[0];panel.pointerY=pointer[1];
    panel.aw=128.f*k;panel.ah=26.f*k;panel.cw=112.f*k;panel.ch=26.f*k;
    panel.cx=x+W-pad-panel.cw;panel.cy=y+H-pad-panel.ch;
    panel.ax=panel.cx-10.f*k-panel.aw;panel.ay=panel.cy;
    if(moved && inside(g,panel.ax,panel.ay,panel.aw,panel.ah))panel.selected=0;
    if(moved && inside(g,panel.cx,panel.cy,panel.cw,panel.ch))panel.selected=1;
    skin::button(skin::Rect{panel.ax,panel.ay,panel.aw,panel.ah},panel.selected==0,false,true);
    skin::button(skin::Rect{panel.cx,panel.cy,panel.cw,panel.ch},panel.selected==1,false,false);
    skin::flush(true,true);
    const skin::Color white=skin::pal::ink;
    skin::text(nameOf(c),x+pad,y+20.f*k,12.f,white,0,true,2.f);
    for(size_t i=0;i<lines.size();++i)
        skin::text(lines[i],x+pad,y+headerH+24.f*k+lineH*float(i),10.f,white,0,true,2.f);
    skin::text(panel.mode==2?L"I'll do it":L"Still looking",panel.ax+panel.aw*.5f,panel.ay+panel.ah*.5f+4.f*k,10.f,white,1,true,2.f);
    skin::text(panel.mode==2?L"Not now":L"Give up",panel.cx+panel.cw*.5f,panel.cy+panel.ch*.5f+4.f*k,10.f,white,1,true,2.f);
    st.alpha=keepAlpha;st.k=keepK;
}
}

bool canOffer(GameController &g,const Creature &cook) {
    if(!wollay::cookorders::dropsRetired(g.m_world.m_livingGeography,g.m_world.m_marketTerritories)) return false;
    const int role=wollay::wardRole(cook);
    const int *d=nullptr;
    return wollay::cookorders::specials(role,d)>0 &&
        wollay::cookorders::cooking(role,wollay::wardActions(cook),g.m_world.m_time/3600000);
}
void open(GameController &g,const Creature &cook) {
    panel=Panel{};
    panel.open=true;panel.cook=cook.m_id;panel.openedAt=GetTickCount64();
    panel.selected=0;
    panel.mode=1;
    supply_view::ask(g,cook);
}
void close() {panel.open=false;}
bool isOpen() {return panel.open;}
bool consumeGiven(long long &cook) {
    if(!panel.given) return false;
    panel.given=false;cook=panel.givenTo;
    return true;
}
bool key(GameController &g,unsigned char k) {
    if(!panel.open) return false;
    if(k==VK_ESCAPE){panel.open=false;return true;}
    Creature *c=cookOf(g);if(!c){panel.open=false;return true;}
    resolve();
    if(panel.mode==1) return true;
    if(panel.mode>=2) {
        if(k==VK_DOWN || k==VK_UP || k==VK_TAB || k==VK_LEFT || k==VK_RIGHT)panel.selected^=1;
        else if(k=='1' || k=='2')answerCard(g,k-'1');
        else if(k==VK_RETURN || k==controls::binding("interact"))answerCard(g,panel.selected);
        return true;
    }
    const int *list=nullptr;
    const int n=wollay::cookorders::specials(wollay::wardRole(*c),list);
    if(k==VK_DOWN || k==VK_TAB)panel.selected=(panel.selected+1)%(n+1);
    else if(k==VK_UP)panel.selected=(panel.selected+n)%(n+1);
    else if(k>='1' && k<='4' && k-'1'<n){panel.selected=k-'1';give(g,panel.selected);}
    else if(k==VK_RETURN || k==controls::binding("interact")) {
        if(panel.selected==n)panel.open=false;
        else give(g,panel.selected);
    }
    return true;
}
bool click(GameController &g) {
    if(!panel.open) return false;
    resolve();
    if(panel.mode==1) return true;
    if(panel.mode>=2) {
        if(inside(g,panel.ax,panel.ay,panel.aw,panel.ah))answerCard(g,0);
        else if(inside(g,panel.cx,panel.cy,panel.cw,panel.ch))answerCard(g,1);
        return true;
    }
    for(int i=0;i<panel.count;++i) {
        const Row &r=panel.rows[i];
        if(inside(g,r.gx,r.gy,r.gw,r.gh)){give(g,i);return true;}
    }
    if(inside(g,panel.cx,panel.cy,panel.cw,panel.ch)){panel.open=false;return true;}
    return true; // modal while open
}

void draw(GameController &g) {
    if(!panel.open) return;
    Creature *c=cookOf(g);
    if(!c){panel.open=false;return;}
    resolve();
    if(panel.mode==1) return; // a breath while the cook answers
    if(panel.mode>=2){drawCard(g,*c);return;}
    const int *list=nullptr;
    const int role=wollay::wardRole(*c);
    const int n=(std::min)(4,wollay::cookorders::specials(role,list));
    if(n<=0){panel.open=false;return;}
    auto &st=skin::state();
    const float keepAlpha=st.alpha,keepK=st.k;
    skin::useEngine(g.m_engine);
    const float k=st.k;
    float W=500.f*k;
    if(W>float(g.m_windowWidth)-24.f) W=float(g.m_windowWidth)-24.f;
    const float pad=14.f*k,well=52.f*k,headerH=float(skin::HeaderHeight)*k,rowH=well+14.f*k;
    const float top=headerH+12.f*k;
    const float H=top+rowH*float(n)+50.f*k;
    const float x=std::floor((float(g.m_windowWidth)-W)*.5f),y=std::floor((std::max)(8.f,(float(g.m_windowHeight)-H)*.5f));
    skin::card(skin::Rect{x,y,W,H},skin::HeaderHeight,0);
    panel.count=n;
    const auto pointer=g.m_engine->getPointer();
    const bool moved=panel.pointerKnown && (pointer[0]!=panel.pointerX || pointer[1]!=panel.pointerY);
    panel.pointerKnown=true;panel.pointerX=pointer[0];panel.pointerY=pointer[1];
    const int coins=purse(g);
    int price[4]={0,0,0,0};
    for(int i=0;i<n;++i) {
        price[i]=wollay::cookorders::priceOf(g,list[i]);
        const float ry=y+top+rowH*float(i);
        skin::well(skin::Rect{x+pad,ry,well,well},false,0,false);
        Row &r=panel.rows[i];
        r.gw=104.f*k;r.gh=26.f*k;r.gx=x+W-pad-r.gw;r.gy=ry+(well-r.gh)*.5f;
        if(moved && inside(g,x+pad,ry,W-2*pad,well))panel.selected=i;
        skin::button(skin::Rect{r.gx,r.gy,r.gw,r.gh},panel.selected==i,false,coins>=price[i]);
        if(i+1<n) skin::divider(x+pad,ry+rowH-7.f*k,W-2*pad);
    }
    panel.cw=92.f*k;panel.ch=26.f*k;panel.cx=x+W-pad-panel.cw;panel.cy=y+H-pad-panel.ch;
    if(moved && inside(g,panel.cx,panel.cy,panel.cw,panel.ch))panel.selected=n;
    skin::button(skin::Rect{panel.cx,panel.cy,panel.cw,panel.ch},panel.selected==n,false,false);
    skin::flush(true,true);
    const skin::Color white=skin::pal::ink,muted=skin::pal::muted,gold=skin::pal::gold;
    const wchar_t *board=role==wollay::Baker?L"'s oven":role==wollay::Keeper?L"'s kitchen":L"'s grill";
    skin::text(nameOf(*c)+board,x+pad,y+20.f*k,12.f,white,0,true,2.f);
    skin::text(L"Your purse: "+death_toll::coinText(coins),x+pad,panel.cy+panel.ch*.5f+4.f*k,9.f,muted,0,true,2.f);
    const float tx=x+pad+well+12.f*k,textW=W-2*pad-well-12.f*k-116.f*k;
    for(int i=0;i<n;++i) {
        const float ry=y+top+rowH*float(i);
        const auto &dish=cooking::special(list[i]);
        const cooking::Dish made=cooking::specialDish(list[i]);
        const bool can=coins>=price[i];
        skin::text(dish.name,tx,ry+13.f*k,10.f,can?white:muted,0,true,2.f);
        // What it does, on one line that is cut to the room it has: "Hearty II, Tough II, 8 min".
        std::wstring does;
        for(int e=0;e<2;++e)if(made.effect[e]){if(!does.empty())does+=L", ";does+=cooking::effectAdjective(made.effect[e]);}
        does+=L" for "+cooking::durationText(made.duration);
        std::wstring note=dish.note;
        while(note.size()>8 && skin::textWidth(note,8.f)>textW)note=note.substr(0,note.size()-4)+L"...";
        skin::text(note,tx,ry+28.f*k,8.f,muted,0,true,2.f);
        skin::text(does,tx,ry+42.f*k,8.f,can?gold:muted,0,true,2.f);
        const Row &r=panel.rows[i];
        skin::text(death_toll::coinText(price[i]),r.gx+r.gw*.5f,r.gy+r.gh*.5f+4.f*k,10.f,can?white:muted,1,true,2.f);
    }
    skin::text(gamepad::hint(L"Close  Esc",L"Close  B"),panel.cx+panel.cw*.5f,panel.cy+panel.ch*.5f+4.f*k,10.f,white,1,true,2.f);
    st.alpha=keepAlpha;st.k=keepK;
    // Each dish as its own model in its well, turning slowly.
    g.m_device->Clear(0,0,D3DCLEAR_ZBUFFER,0xffffffff,1.0f,0);
    g.m_shader->apply();
    g.m_shader->setLight(plasma::Vector<4,float>(1,1,1,1),plasma::Vector<4,float>(.2f,.3f,.4f,1),
                         plasma::Vector<3,float>(.5f,.4f,-.6f).normalized(),plasma::Vector<4,float>(.4f,.4f,.4f,1));
    plasma::Vector<4,float> lights[16];plasma::Vector<3,float> colours[16];
    for(int i=0;i<16;++i){lights[i]={0,0,0,0};colours[i]={0,0,0};}
    g.m_shader->setPointLights(lights,colours);
    const float spin=float(GetTickCount64()%12000)*.03f;
    for(int i=0;i<n;++i) {
        const float ry=y+top+rowH*float(i);
        Item to=cooking::pack(cooking::specialDish(list[i]),1);
        g.m_shader->setMaterialColor(coins>=price[i]?plasma::Vector<4,float>(1,1,1,1):plasma::Vector<4,float>(.55f,.55f,.55f,1));
        g.drawItem(x+pad+well*.5f,ry+well*.5f,plasma::Vector<3,float>(-110.f,0.f,spin),.03f*k,&to,0.f);
    }
    g.m_shader->setMaterialColor({1,1,1,1});
}
}
}
