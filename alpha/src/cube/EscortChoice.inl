namespace escort_choice {
namespace {
struct CarryChoice {
    dialog_menu::Menu menu;
    long long actor=0,patient=0;
    int world=0,answer=0;
};
CarryChoice card;
bool present(GameController &g,long long id) {
    Creature *p=g.m_player,*patient=g.m_world.creatureByID(id);
    return p && patient && patient!=p && p->m_entityData.hp>0 && patient->m_entityData.hp>0 &&
           !g.m_mapOpen && g.m_world.inRange(p->m_entityData.position,patient->m_entityData.position,false,6.f);
}
bool same(GameController &g,long long id) {
    return id==card.patient && present(g,id) && card.actor==g.m_player->m_id && card.world==g.m_world.getSeed();
}
void select(GameController &g,int id) {
    if(id==-1)return;
    card.answer=same(g,card.patient) && (id==1 || id==2)?id:0;
    card.menu.open=false;
}
}
void close(){card=CarryChoice{};}
bool isOpen(){return card.menu.open;}
bool open(GameController &g,long long id) {
    if(!present(g,id))return false;
    close();card.actor=g.m_player->m_id;card.patient=id;card.world=g.m_world.getSeed();
    card.menu=question();
    // 2.2.223: Drizic says it from where he is carried; the strip only answers him (NovaDialogMenu.h drawStrip).
    card.menu.strip=true;card.menu.speaker=id;card.menu.title.clear();
    g.speakNearby(id,card.menu.body,true);card.menu.body.clear();
    return true;
}
dialog_menu::Menu question() {
    dialog_menu::Menu m;m.open=true;m.openedAt=GetTickCount64();
    m.title=L"Drizic";m.body=L"Careful with the splint. Where are you putting me?";
    m.choices={{3,L"Keep carrying"},{1,L"Set him down"},{2,L"Toss him clear"}};
    return m;
}
int read(GameController &g,long long id) {
    if(!same(g,id)){close();return 0;}
    if(isOpen())return -1;
    const int answer=card.answer;close();return answer;
}
bool key(GameController &g,unsigned char input) {
    if(!isOpen())return false;
    select(g,dialog_menu::key(card.menu,input,controls::binding("interact")));return true;
}
void click(GameController &g){if(isOpen() && !card.menu.rows.empty())select(g,dialog_menu::click(g,card.menu));}
void draw(GameController &g){if(isOpen()){if(same(g,card.patient))dialog_menu::draw(g,card.menu);else close();}}
}
