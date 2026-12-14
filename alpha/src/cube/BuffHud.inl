// Render only active, server-confirmed effects. One tile per independent
// timer keeps a compound dish together and leaves room for stacked potions.
namespace buff_hud {
using skin::Color;
enum Source { Meal, Remedy, Elixir };
struct Tile {Source type; int index,ms; Color tint;};

static std::wstring doseName(int k) {
    static const wchar_t *basic[]={L"Life Potion",L"Cactus Potion",L"Mana Potion",L"Vigor Tonic",L"Focus Draught"};
    if(k<5)return basic[k];
    if(k<25) {
        auto item=fieldcraft::catalogItem(k<15?117+10*(k-5):214+5*(k-15));
        if(auto *title=fieldcraft::name(item))return title;
    } else if(k<29) {
        constexpr int marks[]={3,4,12,21};
        Item item;
        item.category=ItemCategoryConsumable;item.id=ConsumableLifePotion;
        item.modifier=0x17610000+marks[k-25];
        if(auto *title=guild::name(item))return title;
    } else if(k<34) {
        Item item;
        item.category=ItemCategoryConsumable;item.id=wollay::FirstTea+(k-29)%4;
        if(k==33)item.modifier=wollay::OrchardCupMark;
        if(auto *title=wollay::campGoods(item))return title;
    } else if(k==remedies::SporeAntidote)return L"Spore Antidote";
    return L"Travel remedy";
}
static Color hue(int rgb) {
    return {((rgb>>16)&255)/255.f,((rgb>>8)&255)/255.f,(rgb&255)/255.f,1.f};
}
static void picture(const Tile &tile,float x,float y,float u) {
    const Color snow=hue(0xf1fbff),glass=hue(0xa2cbe8),dark=skin::lift(tile.tint,.58f);
    auto block=[&](int dx,int dy,int w,int h,Color c) {
        skin::fill(x+dx*u,y+dy*u,w*u,h*u,c);
    };
    if(tile.type==Meal) {
        for(int i:{3,7}){block(i,1,1,2,glass);block(i+1,0,1,1,snow);}
        block(2,4,8,1,tile.tint);block(4,3,2,1,hue(0xffdb67));
        block(0,5,12,2,glass);block(0,5,11,1,snow);
        block(1,7,10,1,glass);block(2,8,8,2,dark);block(2,8,6,1,tile.tint);
        block(3,10,6,1,glass);block(4,11,4,1,snow);
    } else if(tile.type==Remedy && tile.index>=29 && tile.index<=33) {
        block(3,1,1,2,glass);block(6,0,1,3,snow);
        block(1,4,9,6,glass);block(9,5,3,3,glass);block(10,6,1,1,hue(0x141e30));
        block(1,4,8,1,snow);block(2,5,6,4,tile.tint);
        block(2,10,7,1,snow);block(4,6,1,2,snow);
    } else {
        const bool round=tile.type==Elixir;
        block(4,0,4,2,hue(0xc28b53));block(4,0,3,1,hue(0xffcd79));
        block(3,2,6,1,snow);block(4,3,4,2,glass);
        block(2,4,8,7,glass);block(3,11,6,1,glass);
        if(round)block(1,5,10,5,glass);
        block(3,5,6,6,dark);block(round?2:3,6,round?8:6,4,tile.tint);
        block(3,5,6,1,skin::mix(tile.tint,snow,.36f));
        block(3,6,1,2,snow);block(5,3,1,2,snow);
        if(!round){block(5,7,3,1,snow);block(6,6,1,3,snow);}
    }
}
static void details(GameController &g,const Tile &tile,const cooking::Dish &meal,const skin::Rect &cell) {
    std::wstring title;
    std::vector<std::wstring> lines;
    if(tile.type==Meal) {
        title=meal.effect[0]?std::wstring(cooking::effectAdjective(meal.effect[0]))+L" meal":L"Meal";
        for(int i=0;i<2;++i)if(meal.effect[i])lines.push_back(cooking::effectLine(meal.effect[i],meal.potency[i]));
        if(meal.downside)lines.push_back(cooking::downsideLine(meal.downside,meal.severity));
    } else if(tile.type==Elixir) {
        const auto &p=elixir::sorts[tile.index];
        title=p.name;lines.push_back(p.effect);
        if(p.second)lines.push_back(p.second);
    } else {
        title=doseName(tile.index);
        for(unsigned b=1;b<=remedies::Recovery;b<<=1)
            if(remedies::doses[tile.index].effects&b)lines.push_back(remedies::benefit(b));
    }
    const float k=skin::K(),pad=11*k;
    const float w=(std::min)(float(g.m_windowWidth)-16.f,350*k);
    std::vector<std::wstring> wrapped;
    int warning=-1;
    for(size_t i=0;i<lines.size();++i) {
        if(tile.type==Meal && meal.downside && i+1==lines.size())warning=int(wrapped.size());
        auto text=lines[i];
        while(skin::textWidth(text,10)>w-2*pad) {
            auto pos=text.rfind(L' ');
            while(pos!=std::wstring::npos && skin::textWidth(text.substr(0,pos),10)>w-2*pad)
                pos=pos?text.rfind(L' ',pos-1):std::wstring::npos;
            if(pos==std::wstring::npos)break;
            wrapped.push_back(text.substr(0,pos));text.erase(0,pos+1);
        }
        wrapped.push_back(text);
    }
    const float h=(40+17*int(wrapped.size()))*k;
    float x=cell.r()+7*k,y=cell.y;
    if(x+w>g.m_windowWidth-6) {
        x=(std::max)(6.f,cell.x-w-7*k);
        if(x+w>cell.x)y=cell.y>=h+10?cell.y-h-6:cell.b()+6;
    }
    y=std::clamp(y,6.f,(std::max)(6.f,g.m_windowHeight-h-6));
    skin::Rect box{x,y,w,h};
    skin::rounded(box,5,hue(0x060912));skin::rounded(skin::inset(box,2),4,hue(0x182134));
    skin::outline(skin::inset(box,3),3,skin::lift(tile.tint,.65f));
    float sz=11;
    while(sz>8 && skin::textWidth(title,sz)>w-2*pad)--sz;
    skin::text(title,x+pad,y+21*k,sz,skin::mix(tile.tint,hue(0xffffff),.35f));
    for(int i=0;i<int(wrapped.size());++i)
        skin::text(wrapped[i],x+pad,y+(39+17*i)*k,10,warning>=0 && i>=warning?hue(0xff8471):hue(0xf0f5ff));
}
void draw(GameController &g,int top) {
    if(!g.m_player || g.m_windowWidth<400 || g.m_windowHeight<300)return;
    const auto &p=*g.m_player;
    if(p.m_doseMs<=0 && p.m_mealMs<=0 && p.m_buffs.empty())return;
    Tile tiles[2+elixir::Count]{};
    const auto now=remedies::steadyMilliseconds();
    int n=0;
    cooking::Dish meal{};
    const int food=buff_tray::remaining(p.m_mealMs,p.m_mealDeadline,now);
    if(food && cooking::meal(p,meal)) {
        constexpr int colors[]={0xff9366,0xff6040,0x9ec9ef,0x79ee98,0xbeff69,0xff9443,0x6bd9fe,0xb18bda,
                                 0x8392fa,0xa9f6dd,0x58c9f5,0xd8a3fb,0xffda5d,0xfc7587,0x96f7a3,0x85e5d7,0xff677d};
        static_assert(sizeof(colors)/sizeof(*colors)==cooking::EffectCount);
        tiles[n++]={Meal,0,food,hue(colors[meal.effect[0]])};
    }
    const int sip=buff_tray::remaining(p.m_doseMs,p.m_doseDeadline,now);
    if(sip && remedies::valid(p.m_doseIndex) && remedies::doses[p.m_doseIndex].effects) {
        const auto fx=remedies::doses[p.m_doseIndex].effects;
        tiles[n++]={Remedy,p.m_doseIndex,sip,hue((fx&remedies::Mana)?0x548aff:(fx&remedies::Quiet)?0xae81ff:
                       (fx&remedies::Ember)?0xff8434:(fx&remedies::Thaw)?0x62d2f9:0x59dd9c)};
    }
    for(int i=0;i<elixir::Count;++i)if(int ms=elixir::left(p,i)) {
        const auto &potion=elixir::sorts[i];tiles[n++]={Elixir,i,ms,{potion.r,potion.g,potion.b,1.f}};
    }
    if(!n)return;
    auto &state=skin::state();
    const float savedAlpha=state.alpha,savedK=state.k;
    const auto mouse=g.m_engine->getPointer();
    const bool cursor=g.isCursorVisible();
    g.m_engine->beginWindowDrawing();skin::useEngine(g.m_engine);
    int hover=-1;skin::Rect target;
    for(int i=0;i<n;++i) {
        auto a=buff_tray::slot(top,g.m_windowWidth,g.m_windowHeight,n,i);
        const auto &t=tiles[i];
        skin::Rect cell{float(a.x),float(a.y),float(a.w),float(a.h)};
        const bool over=cursor && mouse[0]>=cell.x && mouse[0]<cell.r() && mouse[1]>=cell.y && mouse[1]<cell.b();
        if(over){hover=i;target=cell;}
        state.k=a.h>=40?1.25f:1.f;
        skin::rounded(cell,4,hue(0x070b12));
        skin::rounded(skin::inset(cell,2),3,over?hue(0x293951):hue(0x151d2b),hue(0x0b0f19));
        skin::outline(skin::inset(cell,1),3,over?hue(0xffffff):skin::lift(t.tint,.70f));
        const int step=(a.h-4)/12,margin=(a.h-step*12)/2;
        picture(t,cell.x+margin,cell.y+margin,float(step));
        skin::text(buff_tray::clockLabel(t.ms),cell.x+a.h+(a.w-a.h-3)*.5f,cell.cy()+5*state.k,
                   a.h<30?9.f:10.f,t.ms<=10000?hue(0xffbd58):hue(0xf1f6ff),1,true,1.5f);
    }
    if(hover>=0)details(g,tiles[hover],meal,target);
    skin::flush(true);
    state.k=savedK;state.alpha=savedAlpha;
    g.m_engine->endWindowDrawing();
}
}
