// Patch 712 (the player, 2026-12-07: "Make a special menu for those teleport stones to teleport between the floors,
// switching between the floor maps as you select different stones to teleport to. When you teleport, make a cool
// effect around and on your character before teleporting. Like cool animations, sounds and shit.")
//
// The waystone menu and the teleport (WaystoneMenu.h), client side. Included at the end of
// GameControllerRender.cpp after CookGiveView.inl, at file scope. The card is the menus' own NovaSkin card: on
// the left the town above and the floors whose stones are awake; on the right the chart of the floor selected,
// drawn from the floor's own land on a worker thread (town_depths::waystoneChartJob), with its waystone marked.
//
// Patch 713 (the player, 2026-12-08: "the waystone showed the entire map layout and how many floors are in this city
// dungeon. It's not supposed to do that"): the list holds only the floors whose stones are awake (no row for a
// floor not reached, no count of stones), and the chart shows only what this traveler has charted on foot (the
// character's own atlas, WollayAtlas.h: the same record the map draws from); the rest of the floor stays dark,
// and the keeper's arena is marked only once it has been seen. Teleport closes the card
// and channels for a moment: three strands of light wind up round the traveler, a ring turns on the ground,
// specks rise off the body, the light swells and the sound climbs; then the choice goes to the host
// (InteractionUseObject on the stone, homeRevision WaystoneTravel), the screen whites out, and the arrival
// sets the traveler down by the other stone in a burst once that land is loaded. Walking off breaks the channel.
//
// Patch 759 (the player, 2026-12-12: "Waystone text for the town above shoots outside the box bounds", "Hitting r
// while in the waystone menu teleports you when it shouldn't", "If you move when you hit teleport, it cancels the
// teleportation"): every text on the card is cut to its box by the font's own measure; only Enter (A, or a click
// on Teleport) teleports, not the interact key; and the channel holds the traveler where they stand (the walking
// keys do nothing while it runs, WaystoneMenu.h channelling) instead of breaking when they move.
#include "cube/WaystoneMenu.h"
#include "cube/CavernWorksites.h"
#include "cube/NovaSkin.h"
#include "cube/NovaFxIds.h"
#include "cube/WollayControls.h"
#include "cube/WollayHome.h"
#include "cube/Interaction.h"
#include "cube/GameController.h"
#include "cube/Gamepad.h"
#include <climits>
#include <future>
#include <memory>

namespace cube {
namespace waystones {
namespace {
constexpr int Side=96,Floors=16;
constexpr unsigned long long ChannelMs=1750;
using V3=plasma::Vector<3,float>;
using Spot=plasma::Vector<3,Fixed>;
struct Chart {
    int state=0; // 0 not asked, 1 being drawn, 2 ready, 3 none
    std::shared_ptr<town_depths::WaystoneChart> data;
    std::future<bool> job;
    // Patch 713: the cells this traveler has charted (1), and when that was last worked out.
    std::vector<unsigned char> seen;
    unsigned seenRevision=0;unsigned long long seenAt=0;bool seenKnown=false;
};
struct Row {float x=0,y=0,w=0,h=0;};
struct Panel {
    bool open=false;unsigned long long openedAt=0;
    int zoneX=0,zoneY=0,index=-1,here=0,floors=0,clear=0;unsigned woken=1;
    Spot stone;
    int selected=1; // 0 the town above, f+1 floor f
    std::wstring names[Floors];
    Row rows[Floors+1];
    int listed[Floors+1]{},count=0;   // patch 713: the destinations shown, in order (the town, then the woken floors)
    float gx=0,gy=0,gw=0,gh=0,cx=0,cy=0,cw=0,ch=0;
    float pointerX=0,pointerY=0;bool pointerKnown=false;
};
struct Travel {
    int stage=0; // 0 none, 1 channelling, 2 sent, 3 arrived and waiting for the land, 4 settling
    unsigned long long began=0,stageAt=0,lastEmit=0,lastLight=0;
    int destination=0,zoneX=0,zoneY=0,index=-1,cues=0;
    bool arrived=false;
    Spot from,to;
    V3 tone{.49f,.89f,1.f};
};
Panel panel;
Travel travel;
Chart charts[Floors];
long long chartTown=-1;int chartSeed=0;
std::vector<std::future<bool>> parked; // charts of a town left behind, still being drawn

bool inside(GameController &g,float x,float y,float w,float h) {
    const auto p=g.m_engine->getPointer();
    return p[0]>=x && p[0]<x+w && p[1]>=y && p[1]<y+h;
}
bool woken(int floor) {return floor>=0 && floor<panel.floors && (panel.woken&(1u<<floor))!=0;}
bool allowed(int destination) {
    if(destination==0)return true;
    return destination-1!=panel.here && woken(destination-1);
}
V3 toneOf(int rgb) {return V3(float((rgb>>16)&255)/255.f,float((rgb>>8)&255)/255.f,float(rgb&255)/255.f);}
unsigned roll() {static unsigned s=0x9e3779b9u;s^=s<<13;s^=s>>17;s^=s<<5;return s;}
float unit() {return float(roll()&0xffff)/65535.f;}
float range(float a,float b) {return a+(b-a)*unit();}
void speck(GameController &g,int type,const V3 &at,const V3 &velocity,const V3 &tone,float size,int lifetime,float lit=3.f) {
    if(g.m_particles.size()>=4700)return;
    Particle p;p.type=type;p.age=0;
    p.position=Spot(Fixed(at[0]),Fixed(at[1]),Fixed(at[2]));p.startPosition=p.position;
    p.velocity=velocity;p.color=plasma::Vector<4,float>(tone[0],tone[1],tone[2],lit);p.size=size;p.lifetime=lifetime;
    p.rotation=V3(0.f,0.f,range(0.f,360.f));p.spin=V3(0.f,0.f,range(-90.f,90.f));
    g.m_particles.push_back(p);
}
void glow(GameController &g,const Spot &at,const V3 &colour,float radius,int duration) {
    Light light;light.position=at;light.color=colour;light.radius=radius;light.age=0;light.duration=duration;
    g.m_lights.push_back(light);
}
// Patch 759: text measured by the font itself (with its dark stroke), in the player's language.
float measured(const std::wstring &row,float size) {return skin::textWidth(row,size)+4.f*skin::K();}
std::vector<std::wstring> cut(const std::wstring &text,float size,float width,std::size_t most=0) {
    if(text.empty())return {};
    return plasma::lang::wrap(plasma::lang::plain(text),width,[size](const std::wstring &row){return measured(row,size);},most);
}
// One line kept inside width: a size smaller when it would run over (not below 7), else cut with "...".
void fitText(const std::wstring &text,float x,float y,float size,const skin::Color &ink,int align,float width) {
    if(text.empty() || width<=0.f)return;
    float shown=size;
    while(shown>7.f && measured(text,shown)>width)shown-=.5f;
    const auto rows=cut(text,shown,width,1);
    if(!rows.empty())skin::text(rows.front(),x,y,shown,ink,align,true,2.f);
}
V3 pale(const V3 &tone,float t) {return V3(tone[0]+(1.f-tone[0])*t,tone[1]+(1.f-tone[1])*t,tone[2]+(1.f-tone[2])*t);}
V3 feetOf(GameController &g) {
    const auto &p=g.m_player->m_entityData.position;
    return V3(float(p[0]),float(p[1]),float(p[2]));
}
// Patch 713: which of a chart's cells this traveler has charted. A cell is known when the character's atlas holds
// a tile of the floor's ground in it or beside it (the atlas keeps what was seen within 32 blocks of the way
// walked). Worked out again when the atlas has grown, at most twice a second.
void reveal(GameController &g,Chart &c) {
    if(c.state!=2 || !c.data || !g.m_player || !g.m_player->m_playerData)return;
    const auto now=GetTickCount64();
    std::string name=g.m_world.getName();
    if(g.m_connected)name="remote/"+g.m_serverAddress+"/"+name;
    const auto &maps=g.m_player->m_playerData->atlas;
    const auto found=maps.find({g.m_world.getSeed(),name});
    const unsigned revision=found==maps.end()?0u:found->second.revision+unsigned(found->second.tiles.size());
    if(c.seenKnown && (revision==c.seenRevision || now-c.seenAt<500))return;
    const auto &d=*c.data;
    c.seenKnown=true;c.seenRevision=revision;c.seenAt=now;
    c.seen.assign(std::size_t(d.side*d.side),0);
    if(found==maps.end() || d.step<=0.f)return;
    const auto &tiles=found->second.tiles;
    const int x0=int(std::floor(d.worldX0))-1,x1=int(std::ceil(d.worldX0+float(d.side)*d.step))+1;
    for(auto t=tiles.lower_bound({x0,INT_MIN,INT_MIN});t!=tiles.end();++t) {
        const int x=std::get<0>(t->first),y=std::get<1>(t->first),z=std::get<2>(t->first);
        if(x>x1)break;
        if(z<d.zLow || z>d.zHigh)continue;
        const int cx=int(std::floor((float(x)+.5f-d.worldX0)/d.step)),cy=int(std::floor((float(y)+.5f-d.worldY0)/d.step));
        if(cx<0 || cy<0 || cx>=d.side || cy>=d.side)continue;
        for(int j=std::max(0,cy-1);j<=std::min(d.side-1,cy+1);++j)for(int i=std::max(0,cx-1);i<=std::min(d.side-1,cx+1);++i)
            c.seen[std::size_t(j*d.side+i)]=1;
    }
}
bool seenAt(const Chart &c,int cx,int cy) {
    if(!c.data || cx<0 || cy<0 || cx>=c.data->side || cy>=c.data->side || c.seen.size()!=std::size_t(c.data->side*c.data->side))return false;
    return c.seen[std::size_t(cy*c.data->side+cx)]!=0;
}
// The charts: one drawn at a time, the floor selected first.
void pump(GameController &g) {
    for(auto it=parked.begin();it!=parked.end();)
        if(it->wait_for(std::chrono::seconds(0))==std::future_status::ready)it=parked.erase(it);else ++it;
    bool running=false;
    for(int f=0;f<Floors;++f)if(charts[f].state==1) {
        if(charts[f].job.wait_for(std::chrono::seconds(0))==std::future_status::ready)charts[f].state=charts[f].job.get()?2:3;
        else running=true;
    }
    if(running || !parked.empty())return;
    int want=-1;
    const int chosen=panel.selected-1;
    if(woken(chosen) && charts[chosen].state==0)want=chosen;
    else for(int f=0;f<panel.floors && f<Floors;++f)if(woken(f) && charts[f].state==0){want=f;break;}
    if(want<0)return;
    auto job=town_depths::waystoneChartJob(g.m_world,int(panel.stone[0]),int(panel.stone[1]),want,Side);
    if(!job){charts[want].state=3;return;}
    auto data=std::make_shared<town_depths::WaystoneChart>();
    charts[want].data=data;charts[want].state=1;
    charts[want].job=std::async(std::launch::async,[job,data]{return job(*data);});
}
void begin(GameController &g) {
    if(!g.m_player || !allowed(panel.selected) || travel.stage)return;
    const auto now=GetTickCount64();
    if(now-panel.openedAt<250)return;
    travel=Travel{};
    travel.stage=1;travel.began=travel.stageAt=now;
    travel.destination=panel.selected;travel.zoneX=panel.zoneX;travel.zoneY=panel.zoneY;travel.index=panel.index;
    travel.from=g.m_player->m_entityData.position;
    // Patch 759: the traveler stops where they stand for the channel.
    auto &body=g.m_player->m_entityData;
    body.velocity[0]=body.velocity[1]=0.f;body.acceleration[0]=body.acceleration[1]=0.f;
    const Chart &here=charts[std::clamp(panel.here,0,Floors-1)];
    if(here.state==2 && here.data)travel.tone=pale(toneOf(here.data->glow),.15f);
    panel.open=false;
}
void send(GameController &g) {
    Interaction a;a.type=InteractionUseObject;
    a.position=plasma::Vector<3,int>(travel.zoneX,travel.zoneY,travel.index);
    a.homeRevision=town_depths::WaystoneTravel;a.pickupKey=unsigned(travel.destination);
    if(wollay::signHomeAction(g,a))g.m_player->m_interactions.push_back(a);
}
// The channel: what is thrown off this frame, by how far along it is (0..1).
void channel(GameController &g,unsigned long long now) {
    const float p=std::clamp(float(now-travel.began)/float(ChannelMs),0.f,1.f);
    const V3 feet=feetOf(g);
    const V3 &tone=travel.tone;
    const Spot heart=g.m_player->m_entityData.position+Spot(Fixed(0),Fixed(0),Fixed(1));
    if(travel.cues==0) {
        travel.cues=1;
        g.playSound(SoundChannel2,heart,.85f,1.f);
        speck(g,fx::Shock,feet+V3(0.f,0.f,.06f),V3(0.f,0.f,0.f),tone,2.4f,460);
    }
    if(travel.cues==1 && p>=.34f) {
        travel.cues=2;
        g.playSound(SoundSwirl,heart,.7f,1.f);
        speck(g,fx::Shock,feet+V3(0.f,0.f,.06f),V3(0.f,0.f,0.f),tone,1.9f,380);
    }
    if(travel.cues==2 && p>=.67f) {
        travel.cues=3;
        g.playSound(SoundSwirl,heart,.8f,1.35f);
        g.playSound(SoundMagic02,heart,.55f,1.5f);
        speck(g,fx::Shock,feet+V3(0.f,0.f,.06f),V3(0.f,0.f,0.f),pale(tone,.4f),1.5f,320);
    }
    int steps=int((now-travel.lastEmit)/16);
    if(steps<=0)return;
    travel.lastEmit=now;
    steps=(std::min)(steps,4);
    const float clock=float(now-travel.began)*.001f;
    for(int n=0;n<steps;++n) {
        const float t=clock-float(n)*.016f;
        // Three strands winding up round the body, drawing in and quickening.
        for(int s=0;s<3;++s) {
            const float turn=t*(5.f+8.f*p)+float(s)*2.0944f;
            const float radius=1.3f-.6f*p;
            const float height=std::fmod(t*1.9f+float(s)*.87f,2.7f);
            speck(g,fx::Ember,feet+V3(std::cos(turn)*radius,std::sin(turn)*radius,height),V3(0.f,0.f,.9f),
                  s==0?pale(tone,.55f):tone,.085f+.05f*p,360);
        }
        // The ring turning on the ground.
        for(int k=0;k<3;++k) {
            const float a=range(0.f,6.2832f),radius=1.75f-.35f*p;
            speck(g,fx::Ember,feet+V3(std::cos(a)*radius,std::sin(a)*radius,.08f),V3(0.f,0.f,.25f+1.4f*p),tone,.07f,300+int(300.f*p));
        }
        // Specks rising off the traveler.
        for(int k=0;k<1+int(p*2.5f);++k)
            speck(g,fx::Ember,feet+V3(range(-.38f,.38f),range(-.38f,.38f),range(.15f,1.9f)),V3(0.f,0.f,1.7f+1.5f*p),pale(tone,.7f),.06f,240);
    }
    if(now-travel.lastLight>=90) {
        travel.lastLight=now;
        glow(g,heart,tone*(.45f+1.3f*p),5.f+6.f*p,210);
    }
}
void depart(GameController &g) {
    const V3 feet=feetOf(g);
    const V3 &tone=travel.tone;
    const Spot heart=g.m_player->m_entityData.position+Spot(Fixed(0),Fixed(0),Fixed(1));
    g.playSound(SoundCharge2,heart,.8f,1.25f);
    speck(g,fx::Flash,feet+V3(0.f,0.f,1.f),V3(0.f,0.f,0.f),pale(tone,.6f),1.3f,240,2.f);
    speck(g,fx::Shock,feet+V3(0.f,0.f,.06f),V3(0.f,0.f,0.f),pale(tone,.3f),4.2f,520);
    for(int k=0;k<46;++k) {
        const float a=range(0.f,6.2832f),radius=range(.1f,.7f);
        speck(g,fx::Ember,feet+V3(std::cos(a)*radius,std::sin(a)*radius,range(.1f,2.f)),V3(0.f,0.f,range(6.f,12.f)),
              k%3?tone:pale(tone,.7f),range(.07f,.13f),int(range(380.f,760.f)));
    }
    glow(g,heart,pale(tone,.3f)*2.f,13.f,520);
}
void land(GameController &g) {
    const V3 feet=feetOf(g);
    const V3 &tone=travel.tone;
    const Spot heart=g.m_player->m_entityData.position+Spot(Fixed(0),Fixed(0),Fixed(1));
    g.playSound(SoundMagic02,heart,.8f,1.2f);
    g.playSound(SoundUpgrade2,heart,.6f,1.1f);
    speck(g,fx::Flash,feet+V3(0.f,0.f,1.f),V3(0.f,0.f,0.f),pale(tone,.6f),1.2f,260,2.f);
    speck(g,fx::Shock,feet+V3(0.f,0.f,.06f),V3(0.f,0.f,0.f),tone,3.8f,560);
    speck(g,fx::Shock,feet+V3(0.f,0.f,.06f),V3(0.f,0.f,0.f),pale(tone,.5f),2.f,380);
    for(int k=0;k<40;++k) {
        const float a=range(0.f,6.2832f),speed=range(1.5f,4.5f);
        speck(g,fx::Ember,feet+V3(std::cos(a)*.3f,std::sin(a)*.3f,range(.2f,1.8f)),V3(std::cos(a)*speed,std::sin(a)*speed,range(.2f,1.6f)),
              k%3?tone:pale(tone,.7f),range(.07f,.12f),int(range(420.f,820.f)));
    }
    for(int k=0;k<18;++k)
        speck(g,fx::Ember,feet+V3(range(-.5f,.5f),range(-.5f,.5f),range(2.2f,5.f)),V3(0.f,0.f,-range(2.f,4.f)),pale(tone,.5f),.06f,int(range(500.f,900.f)));
    glow(g,heart,pale(tone,.2f)*1.8f,12.f,700);
}
// The teleport's own clock, every frame: returns the white-out's strength.
float tick(GameController &g) {
    if(!travel.stage)return 0.f;
    const auto now=GetTickCount64();
    if(!g.m_player || g.m_player->m_entityData.hp<=0.f){travel.stage=0;return 0.f;}
    auto &body=g.m_player->m_entityData;
    if(travel.stage==1) {
        // Patch 759: held in the ring (the walking keys are idle while it runs); moving no longer breaks it.
        body.velocity[0]=body.velocity[1]=0.f;body.acceleration[0]=body.acceleration[1]=0.f;
        const float p=float(now-travel.began)/float(ChannelMs);
        channel(g,now);
        if(p>=1.f){depart(g);send(g);travel.stage=2;travel.stageAt=now;return .92f;}
        return p>.82f?(p-.82f)/.18f*.92f:0.f;
    }
    if(travel.stage==2) {
        if(now-travel.stageAt>4000){travel.stage=4;travel.stageAt=now;travel.arrived=false;} // the host said no
        return (std::min)(1.f,.92f+float(now-travel.stageAt)*.0008f);
    }
    if(travel.stage==3) {
        // Held where the stone set them down until that land is there to stand on.
        body.position=travel.to;body.velocity={0.f,0.f,0.f};body.acceleration={0.f,0.f,0.f};
        g.m_player->m_fallStartHeight=float(travel.to[2]);
        const bool there=g.m_world.zone(int(travel.to[0])/BlocksPerZone,int(travel.to[1])/BlocksPerZone)!=nullptr;
        if((there && now-travel.stageAt>=450) || now-travel.stageAt>15000) {
            travel.stage=4;travel.stageAt=now;
            land(g);
        }
        return 1.f;
    }
    const float t=float(now-travel.stageAt)/700.f;
    if(t>=1.f){travel.stage=0;return 0.f;}
    return (1.f-t)*(1.f-t);
}
skin::Color cellColour(int kind,const V3 &tone) {
    switch(kind) {
    case 2: return skin::rgba(.20f,.42f,.72f,1.f);
    case 3: return skin::rgba(.90f,.76f,.40f,1.f);
    case 4: return skin::rgba(.80f,.27f,.24f,1.f);
    case 5: return skin::rgba(.58f,.50f,.78f,1.f);
    default: return skin::rgba(.34f+.16f*tone[0],.36f+.16f*tone[1],.42f+.16f*tone[2],1.f);
    }
}
}

void open(GameController &g,const ServerUpdates::ScarPassage &e) {
    if(!g.m_player || travel.stage)return;
    Zone *zone=g.m_world.zone(int(e.position[0])/BlocksPerZone,int(e.position[1])/BlocksPerZone);
    const long long town=zone?(static_cast<long long>(zone->m_depthTownX)<<32)|unsigned(zone->m_depthTownY):-1;
    if(town!=chartTown || e.worldSeed!=chartSeed) {
        // Another town (or world): its charts are drawn afresh; one still being drawn finishes on its own.
        for(auto &c:charts) {
            if(c.state==1)parked.push_back(std::move(c.job));
            c=Chart{};
        }
        chartTown=town;chartSeed=e.worldSeed;
    }
    panel=Panel{};
    panel.open=true;panel.openedAt=GetTickCount64();
    panel.zoneX=int(e.anchor>>32);panel.zoneY=int(e.anchor&0xffffffffll);panel.index=e.move;
    panel.here=std::clamp(e.layer,0,Floors-1);panel.floors=std::clamp(int(e.depth),1,Floors);
    panel.woken=e.discoveries|1u;panel.clear=e.archiveDone;panel.stone=e.position;
    panel.listed[panel.count++]=0;
    for(int f=0;f<panel.floors;++f) {
        if(!woken(f))continue;   // patch 713: a floor not reached is not listed (nor counted)
        panel.names[f]=town_depths::waystoneFloorName(g.m_world,int(e.position[0]),int(e.position[1]),f);
        panel.listed[panel.count++]=f+1;
    }
    // The nearest floor one can go to: the next one down if it is woken, else the one above, else the town.
    panel.selected=allowed(panel.here+2)?panel.here+2:panel.here>0?panel.here:0;
    if(!allowed(panel.selected))panel.selected=0;
}
void arrive(GameController &g,const ServerUpdates::ScarPassage &e) {
    if(!g.m_player)return;
    auto &body=g.m_player->m_entityData;
    body.position=e.position;body.velocity={0.f,0.f,0.f};body.acceleration={0.f,0.f,0.f};
    g.m_player->m_fallStartHeight=float(e.position[2]);
    panel.open=false;
    if(!travel.stage)travel=Travel{};
    travel.to=e.position;travel.stage=3;travel.stageAt=GetTickCount64();travel.arrived=true;
}
void close() {panel.open=false;}
bool channelling() {return travel.stage==1;}
bool isOpen() {return panel.open || travel.stage==2 || travel.stage==3;}
bool key(GameController &g,unsigned char k) {
    if(!panel.open)return travel.stage==2 || travel.stage==3;
    if(k==VK_ESCAPE){panel.open=false;return true;}
    const int n=std::max(1,panel.count);
    int at=0;
    for(int i=0;i<panel.count;++i)if(panel.listed[i]==panel.selected)at=i;
    if(k==VK_DOWN || k==VK_TAB)panel.selected=panel.listed[(at+1)%n];
    else if(k==VK_UP)panel.selected=panel.listed[(at+n-1)%n];
    else if(k==VK_RETURN)begin(g); // patch 759: not the interact key (R), which only opens the menu
    return true;
}
bool click(GameController &g) {
    if(!panel.open)return travel.stage==2 || travel.stage==3;
    for(int i=0;i<panel.count;++i) {
        const Row &r=panel.rows[i];
        if(inside(g,r.x,r.y,r.w,r.h)){panel.selected=panel.listed[i];return true;}
    }
    if(inside(g,panel.gx,panel.gy,panel.gw,panel.gh)){begin(g);return true;}
    if(inside(g,panel.cx,panel.cy,panel.cw,panel.ch)){panel.open=false;return true;}
    return true; // modal while open
}
void idle(GameController &g,const Spot &stone) {
    // About three motes a second from a lit stone's shard, whatever the frame rate.
    static unsigned long long last=0;
    const auto now=GetTickCount64();
    if(now-last<330)return;
    last=now;
    const V3 top(float(stone[0]),float(stone[1]),float(stone[2])+4.9f);
    speck(g,fx::Ember,top+V3(range(-.25f,.25f),range(-.25f,.25f),0.f),V3(range(-.1f,.1f),range(-.1f,.1f),range(.4f,.8f)),
          V3(.55f,.93f,1.f),.06f,int(range(900.f,1500.f)));
}

void draw(GameController &g) {
    const float veil=tick(g);
    auto &st=skin::state();
    const float keepAlpha=st.alpha,keepK=st.k;
    if(veil>0.f) {
        skin::useEngine(g.m_engine);
        const V3 w=pale(travel.tone,.72f);
        skin::fill(0.f,0.f,float(g.m_windowWidth),float(g.m_windowHeight),skin::rgba(w[0],w[1],w[2],(std::min)(1.f,veil)));
        skin::flush(true,true);
        st.alpha=keepAlpha;st.k=keepK;
    }
    if(!panel.open)return;
    if(!g.m_player || g.m_player->m_entityData.hp<=0.f){panel.open=false;return;}
    {
        // Walking away from the stone closes its menu.
        const auto &at=g.m_player->m_entityData.position;
        const float dx=float(at[0]-panel.stone[0]),dy=float(at[1]-panel.stone[1]);
        if(dx*dx+dy*dy>49.f){panel.open=false;return;}
    }
    pump(g);
    skin::useEngine(g.m_engine);
    const float k=st.k;
    const float W=(std::min)(790.f*k,float(g.m_windowWidth)-24.f),H=(std::min)(486.f*k,float(g.m_windowHeight)-24.f);
    const float pad=14.f*k,headerH=float(skin::HeaderHeight)*k,top=headerH+12.f*k;
    const float x=std::floor((float(g.m_windowWidth)-W)*.5f),y=std::floor((std::max)(8.f,(float(g.m_windowHeight)-H)*.5f));
    skin::card(skin::Rect{x,y,W,H},skin::HeaderHeight,0);
    const auto pointer=g.m_engine->getPointer();
    const bool moved=panel.pointerKnown && (pointer[0]!=panel.pointerX || pointer[1]!=panel.pointerY);
    panel.pointerKnown=true;panel.pointerX=pointer[0];panel.pointerY=pointer[1];
    // The list.
    const int n=panel.count;
    const float listW=(std::min)(262.f*k,W*.36f);
    const float rowH=(std::min)(30.f*k,(H-top-pad-20.f*k)/float(std::max(1,n)));
    int hot=-1;
    for(int i=0;i<n;++i) {
        Row &r=panel.rows[i];
        r.x=x+pad;r.y=y+top+rowH*float(i);r.w=listW;r.h=rowH-3.f*k;
        if(inside(g,r.x,r.y,r.w,r.h))hot=i;
        skin::button(skin::Rect{r.x,r.y,r.w,r.h},panel.selected==panel.listed[i] || hot==i,false,panel.selected==panel.listed[i]);
    }
    (void)moved;
    // The chart's pane.
    const float rx=x+pad+listW+pad,rw=x+W-pad-rx;
    const float chartTop=y+top+26.f*k;
    const float side=std::floor((std::min)(rw,y+H-pad-30.f*k-26.f*k-chartTop));
    const float sx=std::floor(rx+(rw-side)*.5f);
    skin::fill(sx-2.f,chartTop-2.f,side+4.f,side+4.f,skin::pal::edge);
    skin::quad(sx,chartTop,side,side,skin::pal::wellTop,skin::pal::wellLow);
    const int chosen=panel.selected-1;
    const Chart *chart=chosen>=0 && chosen<Floors && woken(chosen) && charts[chosen].state==2 && charts[chosen].data?&charts[chosen]:nullptr;
    bool keeperSeen=false;
    if(chart) {
        reveal(g,charts[chosen]);
        const auto &d=*chart->data;
        const bool masked=chart->seen.size()==std::size_t(d.side*d.side);
        const V3 tone=toneOf(d.glow);
        const float cell=side/float(d.side);
        for(int j=0;j<d.side;++j) {
            const float y0=std::floor(chartTop+float(d.side-1-j)*cell),y1=std::floor(chartTop+float(d.side-j)*cell);
            for(int i=0;i<d.side;) {
                // Patch 713: an uncharted cell is drawn as rock (nothing).
                auto shown=[&](int col){return masked && chart->seen[std::size_t(j*d.side+col)]?int(d.cells[std::size_t(j*d.side+col)]):0;};
                const int kind=shown(i);
                int e=i+1;
                while(e<d.side && shown(e)==kind)++e;
                if(kind) {
                    const float x0=std::floor(sx+float(i)*cell),x1=std::floor(sx+float(e)*cell);
                    skin::fill(x0,y0,x1-x0,y1-y0,cellColour(kind,tone));
                }
                i=e;
            }
        }
        auto mark=[&](int cx2,int cy2,const skin::Color &c,float size,bool beat) {
            if(cx2<0 || cy2<0)return;
            const float mx=sx+(float(cx2)+.5f)*cell,my=chartTop+(float(d.side-1-cy2)+.5f)*cell;
            const float pulse=beat?1.f+.25f*std::sin(float(GetTickCount64()%1200)*.005236f):1.f;
            const float s=size*k*pulse;
            skin::fill(mx-s-2.f,my-s-2.f,2.f*s+4.f,2.f*s+4.f,skin::pal::edge);
            skin::fill(mx-s,my-s,2.f*s,2.f*s,c);
            skin::fill(mx-s*.4f,my-s*.4f,s*.8f,s*.8f,skin::rgba(1.f,1.f,1.f,.9f));
        };
        keeperSeen=seenAt(*chart,d.kx,d.ky);
        if(keeperSeen)mark(d.kx,d.ky,skin::rgba(.92f,.22f,.20f,1.f),4.f,false);
        mark(d.px,d.py,skin::pal::accent,4.5f,true);
    }
    // Teleport and Close.
    panel.cw=92.f*k;panel.ch=26.f*k;panel.cx=x+W-pad-panel.cw;panel.cy=y+H-pad-panel.ch;
    panel.gw=150.f*k;panel.gh=26.f*k;panel.gx=panel.cx-10.f*k-panel.gw;panel.gy=panel.cy;
    const bool can=allowed(panel.selected);
    skin::button(skin::Rect{panel.gx,panel.gy,panel.gw,panel.gh},can && inside(g,panel.gx,panel.gy,panel.gw,panel.gh),false,can);
    skin::button(skin::Rect{panel.cx,panel.cy,panel.cw,panel.ch},inside(g,panel.cx,panel.cy,panel.cw,panel.ch),false,false);
    // The legend's swatches.
    const float legendY=chartTop+side+9.f*k;
    static const wchar_t *const legend[]={L"Landing",L"Keeper",L"Water",L"Charted"};
    static constexpr int legendKind[]={3,4,2,1};
    const float legendStep=side/4.f;
    if(chart)for(int i=0;i<4;++i)skin::fill(sx+legendStep*float(i),legendY,9.f*k,9.f*k,cellColour(legendKind[i],V3(.5f,.9f,1.f)));
    skin::flush(true,true);

    const skin::Color white=skin::pal::ink,muted=skin::pal::muted,gold=skin::pal::gold;
    skin::text(L"Waystone",x+pad,y+20.f*k,12.f,white,0,true,2.f);
    for(int i=0;i<n;++i) {
        const Row &r=panel.rows[i];
        const float base=r.y+r.h*.5f+4.f*k;
        if(panel.listed[i]==0) {
            fitText(L"The town above",r.x+10.f*k,base,10.f,white,0,r.w-20.f*k);
            continue;
        }
        const int f=panel.listed[i]-1;
        const std::wstring name=!panel.names[f].empty()?panel.names[f]:std::wstring(L"Floor ")+std::to_wstring(f+1);
        skin::text(std::to_wstring(f+1),r.x+10.f*k,base,10.f,gold,0,true,2.f);
        const float hereW=f==panel.here?measured(L"here",9.f)+12.f*k:0.f;
        fitText(name,r.x+30.f*k,base,10.f,white,0,r.w-38.f*k-hereW);
        if(f==panel.here)skin::text(L"here",r.x+r.w-8.f*k,base,9.f,gold,2,true,2.f);
    }
    // The pane's title and what it says of the floor.
    std::wstring title,line;
    if(panel.selected==0){title=L"The town above";line=L"The stone sets you down at the head of the town's stair, under the open sky.";}
    else if(!woken(chosen)){title=L"Floor "+std::to_wstring(chosen+1);line=L"That floor's waystone still sleeps. Touch it at the foot of the stair down to wake it.";}
    else {
        title=L"Floor "+std::to_wstring(chosen+1)+(panel.names[chosen].empty()?std::wstring():L"  "+panel.names[chosen]);
        if(!chart)line=charts[chosen].state==3?L"The stone holds no picture of this floor.":L"The stone is recalling this floor...";
    }
    const bool slain=panel.selected>0 && woken(chosen) && (panel.clear&(1<<chosen))!=0;
    fitText(title,rx,y+top+14.f*k,12.f,white,0,rw-(slain?measured(L"Keeper slain",9.f)+12.f*k:0.f));
    if(slain)skin::text(L"Keeper slain",rx+rw,y+top+14.f*k,9.f,muted,2,true,2.f);
    if(!line.empty()) {
        // Wrapped by words into the well, in the player's language (plasma/Language.h): translated whole, then
        // cut. Patch 759: each line measured by the font itself (the old reckoning of 6.2 a letter was far
        // short of this font's capitals, and the town's line ran out over the well's sides).
        const std::vector<std::wstring> rowsOf=cut(line,10.f,side-32.f*k);
        float ly=chartTop+side*.5f-float(rowsOf.size())*8.f*k+8.f*k;
        for(const auto &row:rowsOf){skin::text(row,sx+side*.5f,ly,10.f,muted,1,true,2.f);ly+=16.f*k;}
    }
    if(chart)for(int i=0;i<4;++i)fitText(legend[i],sx+legendStep*float(i)+13.f*k,legendY+8.f*k,9.f,muted,0,legendStep-16.f*k);
    const std::wstring go=panel.selected>0 && chosen==panel.here?std::wstring(L"You are here"):
                          !can?std::wstring(L"Asleep"):gamepad::hint(std::wstring(L"Teleport  Enter"),std::wstring(L"Teleport  A"));
    fitText(go,panel.gx+panel.gw*.5f,panel.gy+panel.gh*.5f+4.f*k,10.f,can?white:muted,1,panel.gw-8.f*k);
    fitText(gamepad::hint(std::wstring(L"Close  Esc"),std::wstring(L"Close  B")),panel.cx+panel.cw*.5f,panel.cy+panel.ch*.5f+4.f*k,10.f,white,1,panel.cw-8.f*k);
    st.alpha=keepAlpha;st.k=keepK;
}
}
}
