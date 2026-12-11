// Patch 736: the card of a ware on display (WareCard.h), client side. Included by GameController.cpp
// after ForgeReviewView.inl, inside namespace cube. The glass card (NovaSkin style 4, Alpha's old
// see-through slate), the piece turning in a well, its lines, the price and the two buttons.
#include "cube/WareCard.h"
#include "cube/WollayEquipment.h"

namespace ware_card {
namespace {
struct Panel {
    bool open=false,ground=false,released=false;
    wollay::wares::Spot spot{};
    plasma::Vector<3,int> address{-1,-1,0};
    plasma::Vector<3,Fixed> place{};
    Item item;
    unsigned long long openedAt=0;
    int selected=0;
    float x=0,y=0,w=0,h=0;
    float bx=0,by=0,bw=0,bh=0,cx=0,cy=0,cw=0,ch=0;
    float pointerX=0,pointerY=0;bool pointerKnown=false;
};
Panel &panel(){static Panel p;return p;}
// When the card last closed. The key that answered it is still down in that frame, and must not
// open the next card by the same press.
unsigned long long &closedAt(){static unsigned long long at=0;return at;}
void shut(){panel().open=false;closedAt()=GetTickCount64();}
bool inside(GameController &g,float x,float y,float w,float h) {
    const auto p=g.m_engine->getPointer();
    return p[0]>=x && p[0]<x+w && p[1]>=y && p[1]<y+h;
}
// What the ware costs this traveler now; 0 once it is sold, taken, changed or out of reach.
int cost(GameController &g) {
    auto &p=panel();
    if(!g.m_player || g.m_player->m_entityData.hp<=0 || g.m_mapOpen) return 0;
    const float away=plasma::Vector<3,float>(p.place-g.m_player->m_entityData.position).squaredLength();
    if(p.ground) {
        const auto *drop=g.m_world.item(p.address);
        if(away>16.f || !drop || drop->item.category!=p.item.category || drop->item.id!=p.item.id ||
           !drop->availableTo(g.m_player->m_id,g.m_player->m_entityData.name)) return 0;
        const int base=g.m_world.m_livingGeography?wollay::farm::standPrice(*drop):0;
        return base>0?skill_tree::buyPrice(*g.m_player,base):0;
    }
    if(away>6.5f*6.5f || wollay::wares::sold(p.spot,g.m_world.m_day)) return 0;
    const int base=p.item.price();
    return base>0?skill_tree::buyPrice(*g.m_player,base):0;
}
void start(GameController &g) {
    auto &p=panel();
    p.open=true;p.openedAt=GetTickCount64();p.selected=0;p.released=false;p.pointerKnown=false;
    if(g.m_player)g.playSound(SoundDrop,g.m_player->m_entityData.position,.5f,1.3f);
}
// The pickup key on a shop's display ware (stand_purchase).
void open(GameController &g,const stand_purchase::Offer &offer) {
    auto &p=panel();p=Panel{};
    p.spot=offer.spot;p.place=offer.place;p.item=offer.item;
    start(g);
}
// The pickup key on a stand's priced produce.
void openGround(GameController &g,const plasma::Vector<3,int> &address,const Zone::ZoneItem &drop) {
    auto &p=panel();p=Panel{};
    p.ground=true;p.address=address;p.place=drop.position;p.item=drop.item;
    start(g);
}
// Something lying on the ground or a stand goes to the pack (the pickup the host answers).
void lift(GameController &g,const plasma::Vector<3,int> &address,Zone::ZoneItem &drop) {
    Interaction pickUp;
    pickUp.position = address;
    pickUp.item = drop.item;
    pickUp.pickupKey = drop.pickupKey();
    pickUp.unused12a = drop_selection::mark(drop);
    if(guild::renewable(drop) && !g.m_player->canTakeItem(drop.item,2))
        pickUp.unused12a=short(static_cast<unsigned short>(pickUp.unused12a)|0x8000u);
    pickUp.type = InteractionPickUp;
    if (voices::artifactName(drop.item))
        wollay::signHomeAction(g,pickUp);
    if (drop.flags & wollay::HomeDeliveryFlag)
        pickUp.homeRevision = int(drop.rotation);
    if (!(drop.flags & wollay::HomeDeliveryFlag) || wollay::signHomeAction(g,pickUp))
        g.m_player->m_interactions.push_back(pickUp);
}
// The Buy button: the coins, then the piece, as the key itself did before the card (patch 700).
void buy(GameController &g) {
    auto &p=panel();
    if(GetTickCount64()-p.openedAt<250) return;
    const int pay=cost(g);
    if(!pay){shut();return;}
    auto &me=*g.m_player;
    if(me.m_inventory.m_copperBalance<pay || !me.canTakeItem(p.item)) {
        g.playSound(SoundHumanVoice01,me.m_entityData.position,1.f,1.f);
        return;
    }
    if(p.ground) {
        Zone::ZoneItem *drop=g.m_world.item(p.address);
        if(!drop){shut();return;}
        skill_tree::noteBought(me,drop->item,pay);
        me.m_inventory.m_copperBalance-=pay;
        lift(g,p.address,*drop);
    } else {
        skill_tree::noteBought(me,p.item,pay);
        me.m_inventory.add(p.item);
        me.m_inventory.m_copperBalance-=pay;
        playtest::tradeEvent(g,"purchase",p.item);
        wollay::wares::sell(p.spot,g.m_world.m_day);
        g.m_inventoryWidget->updateRows();
        g.m_inventoryWidget->updateScrollButton();
    }
    g.playSound(SoundDrop,me.m_entityData.position,1.f,1.f);
    shut();
}
void choose(GameController &g,int button) { if(button==0)buy(g);else shut(); }

const wchar_t *kind(const Item &item) {
    switch(item.category) {
    case ItemCategoryWeapon: return item.isTwoHanded()?L"Two-handed weapon":L"Weapon";
    case ItemCategoryChest: return L"Chest armor";
    case ItemCategoryHands: return L"Gloves";
    case ItemCategoryFeet: return L"Boots";
    case ItemCategoryShoulder: return L"Shoulder armor";
    case ItemCategoryNeck: return L"Amulet";
    case ItemCategoryRing: return L"Ring";
    case ItemCategoryHeadgear: return L"Headgear";
    case ItemCategoryLamp: return L"Light";
    case ItemCategorySpecial: return L"Special item";
    case ItemCategoryPetFood: return L"Pet food";
    case ItemCategoryConsumable: return L"Consumable";
    case ItemCategoryFormula: return L"Recipe";
    case ItemCategoryMaterial: return L"Material";
    default: return L"Item";
    }
}
std::wstring tenths(int value,bool sign,bool percent) {
    std::wostringstream out;
    if(sign && value>0)out<<L"+";
    out<<std::fixed<<std::setprecision(1)<<value/10.0;
    if(percent)out<<L"%";
    return out.str();
}
struct Line { std::wstring words;float size=9.f;skin::Color ink=skin::pal::ink;float advance=14.f;std::wstring delta[2];bool gain[2]={false,false}; };
// A worn piece's lines: what it is, the level it asks, who can use it, then its statistics against what is
// worn in its place (green gains, red losses), the tooltip's own order and colours.
std::vector<Line> gearLines(GameController &g,const Item &item,int &columns) {
    std::vector<Line> lines;
    auto &me=*g.m_player;
    auto add=[&](const std::wstring &words,float size,const skin::Color &ink,float advance)->Line& {
        Line l;l.words=words;l.size=size;l.ink=ink;l.advance=advance;lines.push_back(l);return lines.back();
    };
    add(std::wstring(skin::rarityName(item.rarity))+L" "+kind(item),9.f,skin::pal::muted,15.f);
    if(item.scalesWithLevel()) {
        // Patch 752: the level the piece asks, in the level colours against the traveler's own.
        const auto tone=gear_level::tone(item,me);
        add(gear_level::line(item),10.f,skin::rgba(tone.r,tone.g,tone.b),15.f);
    }
    // 2.2.11: the runekeeper is no longer a class a traveler can choose; it is not named.
    const wchar_t *classes[]={L"Warrior",L"Ranger",L"Mage",L"Rogue"};
    const int types[]={ClassWarrior,ClassRanger,ClassMage,ClassRogue};
    std::wstring use;int fits=0;
    for(int n=0;n<4;++n)if(item.fitsClass(types[n])){if(fits++)use+=L", ";use+=classes[n];}
    const bool mine=item.fitsClass(me.m_entityData.classType);
    add(fits==4?std::wstring(L"Any class"):L"Class: "+use,9.f,mine?skin::pal::muted:skin::pal::bad,15.f);
    std::vector<const Item*> worn;
    const auto &e=me.m_entityData.equipment;
    const Item *slots[]={&e.head,&e.weaponRight,&e.weaponLeft,&e.shoulder,&e.chest,&e.hands,&e.feet,&e.neck,&e.ringRight,&e.ringLeft};
    for(const Item *slot:slots)if(slot->category==item.category && worn.size()<2)worn.push_back(slot);
    columns=int(worn.size());
    const wchar_t *names[]={L"Damage",L"Armor",L"Resistance",L"HP",L"Haste",L"Critical",L"Regen"};
    const auto main=wollay::mainGearStat(item);
    if(worn.size()==2){Line &h=add(L"",8.f,skin::pal::muted,12.f);h.delta[0]=L"vs. 1";h.delta[1]=L"vs. 2";}
    else if(worn.size()==1){Line &h=add(L"",8.f,skin::pal::muted,12.f);h.delta[0]=L"vs. worn";}
    for(int i=-1;i<wollay::GearStatCount;++i) {
        const auto stat=i==-1?main:static_cast<wollay::GearStat>(i);
        if(i>=0 && stat==main) continue;
        const int value=wollay::gearTenths(item,stat);
        bool visible=value!=0;
        for(const Item *other:worn)visible|=wollay::gearTenths(*other,stat)!=0;
        if(!visible) continue;
        const bool percent=stat==wollay::Haste || stat==wollay::Critical,lead=i==-1;
        Line &l=add(std::wstring(names[stat])+L" "+tenths(value,false,percent),lead?12.f:10.f,
                    lead?skin::rgba(.55f,1.f,1.f,1.f):skin::rgba(.88f,.76f,1.f,1.f),lead?19.f:14.f);
        for(size_t n=0;n<worn.size();++n) {
            const int delta=value-wollay::gearTenths(*worn[n],stat);
            if(delta){l.delta[n]=tenths(delta,true,percent);l.gain[n]=delta>0;}
        }
    }
    return lines;
}
}

bool isOpen(){return panel().open;}
bool busy(){return panel().open || GetTickCount64()-closedAt()<300;}
void close(){panel().open=false;}
bool key(GameController &g,unsigned char k) {
    auto &p=panel();
    if(!p.open) return false;
    if(k==VK_ESCAPE){shut();return true;}
    if(k==VK_LEFT || k==VK_RIGHT || k==VK_UP || k==VK_DOWN || k==VK_TAB)p.selected^=1;
    else if(k==VK_RETURN)choose(g,p.selected);
    // The key that opened the card answers it only once it has been let go (its own repeat is not a yes).
    else if(k==controls::binding("pickup") && p.released)choose(g,p.selected);
    return true;
}
bool click(GameController &g) {
    auto &p=panel();
    if(!p.open) return false;
    if(inside(g,p.bx,p.by,p.bw,p.bh))choose(g,0);
    else if(inside(g,p.cx,p.cy,p.cw,p.ch) || !inside(g,p.x,p.y,p.w,p.h))shut();
    return true; // modal while open
}

void draw(GameController &g) {
    auto &p=panel();
    if(!p.open) return;
    const int pay=cost(g);
    if(!pay){shut();return;}
    if(!g.m_inputs[InputKeyE])p.released=true;
    auto &me=*g.m_player;
    auto &st=skin::state();
    const float keepAlpha=st.alpha,keepK=st.k;
    skin::useEngine(g.m_engine);
    const float k=st.k;
    const bool gear=wollay::comparesEquipment(p.item);
    int columns=0;
    std::vector<Line> lines;
    if(gear)lines=gearLines(g,p.item,columns);
    else {
        Line l;l.words=(p.item.rarity>ItemRarityWhite?std::wstring(skin::rarityName(p.item.rarity))+L" ":std::wstring())+kind(p.item);
        l.size=9.f;l.ink=skin::pal::muted;l.advance=15.f;lines.push_back(l);
    }
    float textH=0;
    for(const Line &l:lines)textH+=l.advance;
    if(!gear)textH+=96.f;
    float W=(columns==2?470.f:440.f)*k;
    if(W>float(g.m_windowWidth)-24.f) W=float(g.m_windowWidth)-24.f;
    const float pad=16.f*k,well=132.f*k,headerH=float(skin::HeaderHeight)*k;
    const float bodyH=(std::max)(well,(textH+6.f)*k);
    const float top=headerH+14.f*k,foot=top+bodyH+12.f*k;
    const float H=foot+58.f*k;
    const float x=std::floor((float(g.m_windowWidth)-W)*.5f),y=std::floor((std::max)(8.f,(float(g.m_windowHeight)-H)*.5f));
    p.x=x;p.y=y;p.w=W;p.h=H;
    skin::card(skin::Rect{x,y,W,H},skin::HeaderHeight,4);
    skin::well(skin::Rect{x+pad,y+top,well,well},false,p.item.rarity,false);
    skin::divider(x+pad,y+foot,W-2*pad);
    const int coins=me.m_inventory.m_copperBalance;
    const bool enough=coins>=pay,room=me.canTakeItem(p.item);
    const auto pointer=g.m_engine->getPointer();
    const bool moved=p.pointerKnown && (pointer[0]!=p.pointerX || pointer[1]!=p.pointerY);
    p.pointerKnown=true;p.pointerX=pointer[0];p.pointerY=pointer[1];
    p.cw=120.f*k;p.ch=26.f*k;p.cx=x+W-pad-p.cw;p.cy=y+H-pad-p.ch;
    p.bw=112.f*k;p.bh=26.f*k;p.bx=p.cx-10.f*k-p.bw;p.by=p.cy;
    if(moved && inside(g,p.bx,p.by,p.bw,p.bh))p.selected=0;
    if(moved && inside(g,p.cx,p.cy,p.cw,p.ch))p.selected=1;
    skin::button(skin::Rect{p.bx,p.by,p.bw,p.bh},p.selected==0,false,enough && room);
    skin::button(skin::Rect{p.cx,p.cy,p.cw,p.ch},p.selected==1,false,false);
    skin::flush(true,true);
    const skin::Color white=skin::pal::ink,muted=skin::pal::muted;
    const auto tone=p.item.textColor();
    std::wstring title=g.m_world.createItemName(p.item);
    if(title.empty())title=kind(p.item);
    skin::text(title,x+pad,y+20.f*k,12.f,skin::rgba(tone[0],tone[1],tone[2],1.f),0,true,2.f);
    const float tx=x+pad+well+16.f*k;
    float ty=y+top+11.f*k;
    for(const Line &l:lines) {
        skin::text(l.words,tx,ty,l.size,l.ink,0,true,2.f);
        for(int n=0;n<2;++n)if(!l.delta[n].empty())
            skin::text(l.delta[n],tx+(150.f+64.f*float(n))*k,ty,l.words.empty()?8.f:9.f,
                       l.words.empty()?muted:l.gain[n]?skin::pal::good:skin::pal::bad,0,true,2.f);
        ty+=l.advance*k;
    }
    if(!gear) {
        // What a thing that is not worn does, in the tooltip's own words (its first line is written 30
        // pixels under the y it is given; any traveler can use these, so no class line). In window
        // pixels, as the card is.
        plasma::Matrix<float> previous,flat;
        g.m_engine->getModelViewMatrix(previous);
        flat.identity();
        g.m_engine->loadMatrix(flat);
        Item shown=p.item;
        g.writeItemInfo(&shown,int(tx),int(ty-32.f*k),k,int(W-(tx-x)-pad),false,false,false);
        g.m_engine->loadMatrix(previous);
    }
    skin::text(L"Price  "+death_toll::coinText(pay),x+pad,y+foot+22.f*k,11.f,enough?skin::pal::gold:skin::pal::bad,0,true,2.f);
    skin::text(!enough?std::wstring(L"You have only ")+death_toll::coinText(coins):
               !room?std::wstring(L"Your pack is full"):L"Your purse: "+death_toll::coinText(coins),
               x+pad,y+foot+40.f*k,9.f,enough && room?muted:skin::pal::bad,0,true,2.f);
    skin::text(L"Buy",p.bx+p.bw*.5f,p.by+p.bh*.5f+4.f*k,10.f,enough && room?white:muted,1,true,2.f);
    skin::text(gamepad::hint(L"Not now  Esc",L"Not now  B"),p.cx+p.cw*.5f,p.cy+p.ch*.5f+4.f*k,10.f,white,1,true,2.f);
    st.alpha=keepAlpha;st.k=keepK;
    // The piece itself in its well, turning slowly.
    g.m_device->Clear(0,0,D3DCLEAR_ZBUFFER,0xffffffff,1.0f,0);
    g.m_shader->apply();
    g.m_shader->setLight(plasma::Vector<4,float>(1,1,1,1),plasma::Vector<4,float>(.2f,.3f,.4f,1),
                         plasma::Vector<3,float>(.5f,.4f,-.6f).normalized(),plasma::Vector<4,float>(.4f,.4f,.4f,1));
    plasma::Vector<4,float> lights[16];plasma::Vector<3,float> colours[16];
    for(int i=0;i<16;++i){lights[i]={0,0,0,0};colours[i]={0,0,0};}
    g.m_shader->setPointLights(lights,colours);
    g.m_shader->setMaterialColor({1,1,1,1});
    const float spin=float((GetTickCount64()-p.openedAt)%9000)*.04f;
    g.drawItem(x+pad+well*.5f,y+top+well*.5f,plasma::Vector<3,float>(-100.f,0.f,spin),.072f*k,&p.item,0.f);
    g.m_device->SetRenderState(D3DRS_ZENABLE,FALSE);
}
}
