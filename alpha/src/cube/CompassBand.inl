// Included after the guild journal in GameControllerRender.cpp.
#include "cube/VigilCombatPlan.h"
namespace cube::compass {
namespace {
using skin::Color;
using skin::rgba;
const Color black = rgba(.018f,.024f,.043f,.97f);
const Color bone = rgba(1.f,.969f,.84f);
const Color brass = rgba(.82f,.55f,.22f);
const Color amber = rgba(1.f,.81f,.26f);
const Color steel = rgba(.34f,.43f,.55f);
const Color glint = rgba(.78f,.86f,.96f);
Color tint(Kind kind) {
    switch(kind) {
        case Kind::Player:return rgba(.19f,.86f,1.f);
        case Kind::Ally:return rgba(.74f,.61f,1.f);
        case Kind::Down:return rgba(1.f,.31f,.26f);
        case Kind::Ready:return rgba(.43f,1.f,.55f);
        default:return amber;
    }
}

struct Strip {
    float cx,top,k,reach;
    void block(float x,float y,float w,float h,Color ink) const {
        skin::fill(cx+x*k,top+y*k,w*k,h*k,ink);
    }
    void caption(const std::wstring &s,float x,float baseline,float size,Color ink) const {
        skin::text(s,cx+x*k,top+baseline*k,size,ink,1,true,1.7f);
    }
    void rim(float x,float y,Color ink) const {
        block(x-3,y-7,6,14,ink);
        block(x-5,y-5,10,10,ink);
        block(x-7,y-3,14,6,ink);
    }
    void gem(float x,float y,Color ink) const {
        rim(x,y,black);
        block(x-2,y-5,4,10,ink);
        block(x-4,y-3,8,6,ink);
        block(x-5,y-2,10,4,ink);
        block(x-2,y-4,3,2,bone);
        block(x-4,y-2,2,3,bone);
        block(x+1,y+1,3,2,skin::mix(black,ink,.55f));
    }
    void frame(float facing) const {
        // Chiseled ends, two stepped highlights and a dark inset face.
        block(-reach+4,3,2*reach-8,26,black);
        block(-reach,7,reach*2,18,black);
        skin::quad(cx-(reach-4)*k,top+5*k,(2*reach-8)*k,22*k,
                   rgba(.16f,.21f,.29f),rgba(.055f,.077f,.115f));
        block(-reach+5,5,2*reach-10,1,steel);
        block(-reach+7,26,2*reach-14,1,glint);
        for(int side:{-1,1}) {
            const float end=side*(reach-3);
            block(end-2,6,4,20,brass);
            block(end-1,7,2,16,amber);
            gem(end,16,amber);
        }
        // 48 equally spaced marks around the horizon, six per wind.
        for(int i=0;i<48;++i) {
            const float a=wrap(i*7.5f-facing);
            if(std::abs(a)>half)continue;
            const float x=a/half*(reach-17);
            const float h=i%6==0?6.f:i%3==0?4.f:2.f;
            const float w=i%6==0?2.f:1.f;
            block(x-w*.5f,26-h,w,h,i==0?amber:i%3?steel:glint);
        }
        // Fixed sight. The notch, heading and pins share one center.
        for(int i=0;i<4;++i)block(-7+2*i,2*i,14-4*i,2,black);
        for(int i=0;i<3;++i)block(-5+2*i,1+2*i,10-4*i,2,bone);
        block(-1,21,2,8,bone);
        static const wchar_t *const winds[]={L"N",L"NE",L"E",L"SE",L"S",L"SW",L"W",L"NW"};
        for(int i=0;i<8;++i) {
            const float a=wrap(i*45.f-facing);
            if(std::abs(a)>half)continue;
            const float x=a/half*(reach-17);
            const float fade=std::clamp((half-std::abs(a))/7.f,0.f,1.f);
            caption(winds[i],x,18,i%2?8.f:11.f,skin::alpha(!i?amber:i%2?glint:bone,fade));
        }
    }
    void mark(const Pin &pin) const {
        const float x=pin.offset(reach), y=pin.party()?47.f:31.f;
        const Color ink=tint(pin.kind);
        if(const int edge=pin.edge()) {
            // Rear hemisphere stays at the edge until the player turns.
            for(int i=0;i<3;++i) {
                const float u=x+edge*(3.f-3.f*i);
                block(u-3,y-3-i*2,6,6,black);block(u-3,y-3+i*2,6,6,black);
            }
            for(int i=0;i<3;++i) {
                const float u=x+edge*(3.f-3.f*i);
                block(u-2,y-1-i*2,4,2,ink);block(u-2,y-1+i*2,4,2,ink);
            }
        } else if(pin.kind==Kind::Down) {
            block(x-4,y-8,8,16,black);block(x-8,y-4,16,8,black);
            block(x-2,y-6,4,12,ink);block(x-6,y-2,12,4,ink);
        } else if(pin.party()) {
            // A detached square head and shoulder line in party colors.
            block(x-5,y-8,10,11,black);block(x-8,y+1,16,6,black);
            block(x-3,y-6,6,6,ink);block(x-3,y-6,6,1,bone);
            block(x-6,y+3,12,2,ink);block(x-4,y+2,8,2,ink);
        } else {
            gem(x,y,ink);
            block(x-1,y-3,2,4,black);
            block(x-1,y+2,2,1,black);
        }
        if(pin.group>1) {
            block(x+4,y-9,7,7,black);
            block(x+5,y-6,5,1,bone);block(x+7,y-8,1,5,bone);
        }
    }
};

// Draw a portion of the existing health pool. The revealed edge below the
// active color previews the next layer. The last (red) layer has no reserve.
void gauge(GameController &g,Creature &boss,float top,float scale) {
    const float maximum=boss.maxHP();
    auto hp=layers(boss.m_entityData.hp,maximum);
    const int key=boss.m_entityData.questZone[2];
    if(vigil::active(g.m_world) && vigil::marked(key) && vigil::slot(key)==vigil::Boss) {
        const auto stage=vigil::fight::health(vigil::area(key),boss.m_entityData.hp,maximum);
        hp={stage.total,stage.left,stage.fill};
    }
    if(hp.left==0)return;
    static const Color palette[]={
        rgba(1.f,.145f,.17f),rgba(1.f,.575f,.095f),rgba(.055f,.83f,.72f),
        rgba(.49f,.34f,1.f),rgba(.94f,.17f,.66f)
    };
    static_assert(std::size(palette)==std::size(barThresholds)+1);
    const int index=hp.left-1;
    const auto ink=palette[index];
    const float cx=skin::snap(g.m_windowWidth*.5f);
    const float length=skin::snap(width(g.m_windowWidth)*.91f);
    const float x=skin::snap(cx-length*.5f),y=top+scale*20;
    const float amount=(std::max)(1.f,skin::snap(length*hp.fill));
    auto title=boss_hud::name(g.m_world,boss,true);
    if(vigil::active(g.m_world) && vigil::principal(key)) {
        const int stage=boss.m_entityData.speechExpression;
        switch(vigil::area(key)) {
        case 15:if(stage==2)title=L"Tovin and Pell";break;
        case 19:if(stage==1)title=L"Rainwing";break;
        case 22:
            if(stage==2) {
                title=L"Icebound Trapper and Snowfang";
                if(skin::textWidth(title,9.f)>length)title=L"Trapper and Snowfang";
                if(skin::textWidth(title,9.f)>length)title=L"Trapper & Wolf";
            }
            break;
        case 23:
            if(stage==2)title=L"Olav and Sella";
            if(stage==3)title=L"Sella Unmasked";
            break;
        case 25:title=stage==1?L"Pitch Larva and Clay Larva":L"Magma Moth";break;
        default:break;
        }
    }
    if(title.empty())title=g.m_world.speciesName(boss.m_entityData.race);
    float size=13.f;
    while(size>9 && skin::textWidth(title,size)>length)size-=1.f;
    if(skin::textWidth(title,size)>length) {
        while(title.size()>1 && skin::textWidth(title+L"...",size)>length)title.pop_back();
        title+=L"...";
    }
    skin::text(title,cx,y-4*scale,size,bone,1,true,2.f);
    const float k=scale;
    skin::fill(x-2*k,y-2*k,length+4*k,16*k,black);
    skin::fill(x-4*k,y,length+8*k,12*k,black);
    skin::fill(x-k,y-k,length+2*k,12*k,steel);
    skin::quad(x,y,length,10*k,rgba(.18f,.21f,.26f),rgba(.085f,.11f,.15f));
    skin::quad(x,y,amount,9*k,ink,skin::mix(ink,black,.26f));
    skin::fill(x,y,amount,2*k,skin::mix(ink,bone,.38f));
    skin::fill(x,y+9*k,amount,k,skin::mix(ink,black,.54f));
    if(index)skin::fill(x,y+11*k,length,2*k,palette[index-1]);
    for(int i=0;i<hp.total;++i) {
        const float px=x+(4+i*13)*k,py=y+21*k;
        const auto pip=i<=index?ink:steel;
        skin::fill(px-5*k,py-3*k,10*k,6*k,black);
        skin::fill(px-3*k,py-5*k,6*k,10*k,black);
        skin::fill(px-3*k,py-2*k,6*k,4*k,pip);
        skin::fill(px-2*k,py-3*k,4*k,6*k,pip);
        if(i<=index)skin::fill(px-2*k,py-2*k,2*k,2*k,bone);
    }
}

void paint(GameController &g,const Strip &bar,bool focus) {
    const auto &here=g.m_player->m_entityData.position;
    const float facing=heading(g.m_cameraRotation[2]);
    const auto members=party_roster::members(g.m_world,g.m_player);
    const auto &jobs=guild_board::destinations;
    std::vector<Pin> pins;
    pins.reserve(members.size()+jobs.size());
    auto add=[&](Kind kind,float x,float y,int index,float height=0.f) {
        const float distance=std::hypot(std::hypot(x,y),height);
        if(distance<.5f || !std::isfinite(distance))return;
        pins.push_back({kind,wrap(bearing(x,y)-facing),distance,index});
    };
    for(size_t i=0;i<members.size();++i) {
        const Creature &c=*members[i];
        const auto &e=c.m_entityData;
        const auto delta=e.position-here;
        const Kind kind=e.hostilityType!=HostilityPlayer?Kind::Ally:c.m_downState?Kind::Down:Kind::Player;
        add(kind,float(delta[0]),float(delta[1]),int(i));
    }
    for(size_t i=0;i<jobs.size();++i) {
        const auto &d=jobs[i];
        const float height=d.z < -30000?0.f:float(Fixed(d.z)-here[2]);
        add(d.ready?Kind::Ready:Kind::Quest,float(Fixed(d.x)-here[0]),float(Fixed(d.y)-here[1]),int(i),height);
    }
    arrange(pins,bar.reach,21.f);
    bar.frame(facing);
    for(const auto &p:pins)bar.mark(p);
    if(!focus)return;
    int line=0;
    if(guild_board::searching) {
        const auto now=GetTickCount64();
        if(now<guild_board::searchUntil) {
            const float fade=(std::min)(1.f,float(guild_board::searchUntil-now)/700.f);
            bar.caption(L"Search this floor for the scouts",0,68.f+15*line++,10,skin::alpha(amber,fade));
        }
    }
    for(const auto &p:pins) {
        if(std::abs(p.angle)>5.f)continue;
        std::wstring title;
        if(p.party()) {
            const auto &name=members[p.source]->m_entityData.name;
            title=widenString(std::string(name,std::find(name,name+sizeof(name),'\0')));
            if(title.empty())title=L"Companion";
        } else {
            title=jobs[p.source].title;
            if(title.empty())title=L"Quest";
            if(p.kind==Kind::Ready)title=L"Return - "+title;
        }
        const auto suffix=L"   "+std::to_wstring(int(p.distance+.5f))+L" steps"+
            (p.group>1?L"   +"+std::to_wstring(p.group-1):std::wstring());
        const float limit=(bar.reach*2-12)*bar.k;
        if(skin::textWidth(title+suffix,10)>limit) {
            while(title.size()>1 && skin::textWidth(title+L"..."+suffix,10)>limit)title.pop_back();
            title+=L"...";
        }
        bar.caption(title+suffix,0,68.f+15*line++,10,tint(p.kind));
        if(line>=2)break;
    }
}
} // namespace

void draw(GameController &g) {
    if(!g.m_player || g.m_windowWidth<400 || !std::isfinite(g.m_cameraRotation[2]))return;
    auto *boss=g.m_mapOpen?nullptr:boss_hud::opponent(g);
    const bool vanilla=ui_style::vanilla();
    if(vanilla && !boss)return;
    auto &st=skin::state();
    const float keepAlpha=st.alpha,keepK=st.k;
    g.m_engine->beginWindowDrawing();
    skin::useEngine(g.m_engine);
    const float k=std::clamp((std::min)(g.m_windowWidth/1720.f,g.m_windowHeight/960.f),1.f,1.65f);
    st.k=k;
    const float top=g.m_mapOpen?40.f*(std::max)(1.f,st.scale):g.m_windowWidth<684?102.f:8.f*k;
    if(!vanilla)paint(g,{float(g.m_windowWidth/2),top,k,width(g.m_windowWidth)*.5f/k},!boss);
    if(boss)gauge(g,*boss,vanilla?(std::max)(top,91.f):top+56*k,k);
    skin::flush(true);
    st.alpha=keepAlpha;st.k=keepK;
    g.m_engine->endWindowDrawing();
}
} // namespace cube::compass
