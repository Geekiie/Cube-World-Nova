namespace forge_review {
namespace {
struct Card {
    dialog_menu::Menu menu;Quote quote;std::vector<Quote> options;
    std::string character;long long player=0;
};
Card &card(){static Card c;return c;}
bool present(GameController &g,const Card &c) {
    if(!g.m_player || g.m_player->m_id!=c.player || g.m_cameraBookmarkKey!=c.character || !g.m_tradePanel ||
       !g.m_tradePanel->isVisible())return false;
    auto *maker=g.activeMerchant();return maker && maker->m_id==c.quote.seller && shopping::canServe(*g.m_player,*maker);
}
void show(GameController &,int);
void choose(GameController &g,int id) {
    if(id==-1)return;
    auto &c=card();
    if(!present(g,c)){close();return;}
    if(id==3){show(g,-1);return;}
    if(id>=100 && id-100<int(c.options.size())){show(g,id-100);return;}
    const bool accept=id==1;
    const Quote q=c.quote;close();
    if(accept && !smithy::settleQuote(g,q) && g.m_player)g.speakNearby(g.m_player->m_id,L"That work order has changed.",true);
}
}
bool isOpen(){return card().menu.open;}
void close(){card()=Card{};}
namespace {
void show(GameController &g,int index) {
    auto &c=card();auto &m=c.menu;m={};m.open=true;m.banner=true;m.style=4;m.picture=pixel_art::Gear;m.openedAt=GetTickCount64();
    auto row=[&](int id,const std::wstring &text,bool enabled=true){dialog_menu::Choice r;r.id=id;r.label=text;r.enabled=enabled;m.choices.push_back(r);};
    if(index<0) {
        m.title=c.quote.kind==2?L"Choose the commission":L"Choose the temper";
        m.subtitle=g.m_world.createItemName(c.quote.kind==2?c.options.front().preview:c.quote.original);
        for(size_t i=0;i<c.options.size();++i) {
            const auto &o=c.options[i];const auto t=smithy::temper(o.preview);
            row(100+int(i),smithy::effect(t,smithy::grade(o.preview))+L"   "+death_toll::coinText(o.fee));
        }
        row(2,L"Back to the forge");return;
    }
    c.quote=c.options[index];
    m.title=L"The smith's work order";m.subtitle=g.m_world.createItemName(c.quote.preview);m.body=c.quote.terms;
    m.slot=true;m.slotItem=c.quote.preview;
    if(c.quote.fee)m.slotLabel=death_toll::coinText(c.quote.fee);
    if(c.quote.kind!=1) {
        const bool enough=g.m_player->m_inventory.m_copperBalance>=c.quote.fee;
        const bool space=c.quote.kind!=0 || g.m_player->canTakeItem(c.quote.preview);
        if(!enough)m.body+=L" You need more coin.";else if(!space)m.body+=L" Your pack is full.";
        row(1,c.quote.verb,enough && space);
    }
    if(c.options.size()>1)row(3,L"See other work");
    row(2,L"Back to the forge");if(!m.choices[0].enabled)m.hovered=1;
}
}
bool open(GameController &g,const Item *item) {
    if(!g.m_player)return false;
    auto list=smithy::alternatives(g,item);if(list.empty())return false;
    auto &c=card();c=Card{};c.options=std::move(list);c.quote=c.options.front();c.character=g.m_cameraBookmarkKey;c.player=g.m_player->m_id;
    show(g,c.options.size()>1?-1:0);return true;
}
bool key(GameController &g,unsigned char k){if(!isOpen())return false;choose(g,dialog_menu::key(card().menu,k,controls::binding("interact")));return true;}
void click(GameController &g){if(isOpen() && !card().menu.rows.empty())choose(g,dialog_menu::click(g,card().menu));}
void draw(GameController &g){if(isOpen()){if(!present(g,card()))close();else dialog_menu::draw(g,card().menu);}}
}
