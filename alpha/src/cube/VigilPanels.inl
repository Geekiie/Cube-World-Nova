#include "cube/WollayHome.h"
#include "cube/Interaction.h"

namespace cube::vigil {
namespace {
struct Destinations {
    int list[Fires]{},count=0;
    // During a rest the dialogue choice stores the destination ID, even
    // on the Key Items page. Another player can change the sorted order.
    int selected(const State &s) const {
        for(int n=0;n<count;++n)if(list[n]==s.choice)return n;
        return 0;
    }
    explicit Destinations(const State &s) {
        for(int area=0;area<Count;++area)for(int depth:{0,2,3,1}) {
            int fire=area+depth*Count;
            if(travel(s.record,s.offeredFire,fire))list[count++]=fire;
        }
    }
};
constexpr int VisibleRows=9;
constexpr int Confirm=-1,Leave=-2,Objects=-3,Up=-4,Down=-5;
void leavePanel(GameController &g) {
    auto &s=*g.m_world.m_vigil;
    if(s.fromFire&&g.m_player&&g.m_player->m_entityData.currentAbility==AbilitySit)g.m_player->stopActions();
    s.panel=State::Closed;s.buttons.clear();s.fromFire=false;
}
bool bagVisible(GameController &g) {
    return g.m_player&&g.m_inventoryNode&&g.m_inventoryNode->isVisible()&&!g.m_tradePanel->isVisible()&&
        !g.m_voxelPanel->isVisible()&&!g.m_mapOpen&&!g.m_gameMenuOpen&&!g.m_engine->getPointerNode()&&
        !g.m_chatWidget->m_typeboxActive;
}
void chooseRow(State &s,int row,int total) {
    s.row=std::clamp(row,0,(std::max)(0,total-1));
    s.top=std::clamp(s.top,(std::max)(0,s.row-VisibleRows+1),s.row);
    s.top=(std::min)(s.top,(std::max)(0,total-VisibleRows));
}
void switchPage(State &s) {
    const bool back=s.panel==State::KeyItems&&s.fromFire;
    s.panel=back?State::TravelList:State::KeyItems;
    s.row=back?Destinations(s).selected(s):0;s.top=0;s.buttons.clear();
}
bool arriving(const State &s) {
    return s.fromFire&&(s.seated<365||(s.localScene==6&&s.age>0&&s.localSite==1));
}
void depart(GameController &g) {
    auto &s=*g.m_world.m_vigil;
    if(!g.m_player||s.panel!=State::TravelList||!s.fromFire||arriving(s))return;
    if(!travel(s.record,s.offeredFire,s.choice))return;
    auto &p=*g.m_player;
    if(p.m_entityData.hp<=0)return;
    Interaction order;
    order.type=InteractionUseObject;order.position=s.fireAddress;
    order.homeRevision=Request+s.choice+1;
    if(wollay::signHomeAction(g,order)) {
        p.m_interactions.push_back(order);
        leavePanel(g);
    }
}
}
void panelOpen(GameController &g) {
    if(!g.m_player)return;
    auto &s=*g.m_world.m_vigil;
    s.seatedAt=g.m_player->m_entityData.position;
    s.panel=State::TravelList;s.row=s.top=0;s.buttons.clear();s.fromFire=true;s.seated=0;
    Destinations places(s);
    // The first journey out of Firelink and the last one both start here.
    if(s.offeredFire==1)for(int n=0;n<places.count;++n)
        if(places.list[n]==(s.record.story&Crown?20:2))chooseRow(s,n,places.count);
    s.choice=places.count?places.list[s.row]:-1;
}
bool panelKey(GameController &g,unsigned char key) {
    auto &s=*g.m_world.m_vigil;
    if(s.panel==State::Closed) {
        if(key=='V'&&bagVisible(g)){s.fromFire=false;switchPage(s);return true;}
        return false;
    }
    if(arriving(s)&&key!=VK_ESCAPE&&key!=VK_BACK)return true;
    if(key==VK_ESCAPE||key==VK_BACK||key=='V') {
        if(s.fromFire&&s.panel==State::KeyItems)switchPage(s);
        else if(key=='V'&&s.fromFire)switchPage(s);
        else leavePanel(g);
        return true;
    }
    if(key==VK_RETURN){depart(g);return true;}
    const Destinations d(s);
    int total=s.panel==State::KeyItems?KeyRing(s).size:d.count;
    if(!total)return true;
    if(s.panel==State::TravelList)s.row=d.selected(s);
    int n=s.row;
    if(key==VK_UP)--n;
    if(key==VK_DOWN||key==VK_TAB)++n;
    if(key==VK_HOME)n=0;
    if(key==VK_END)n=total-1;
    if(key==VK_PRIOR)n=(std::max)(0,n-VisibleRows);
    if(key==VK_NEXT)n=(std::min)(total-1,n+VisibleRows);
    if(key==VK_RIGHT||key==VK_LEFT) {
        const int step=key==VK_LEFT?-1:1;
        if(s.panel==State::TravelList) {
            for(int j=1;j<=total;++j) {
                int pos=(s.row+total+j*step)%total;
                if(d.list[pos]%Count!=d.list[s.row]%Count){n=pos;break;}
            }
        } else n+=step;
    }
    chooseRow(s,(n+total)%total,total);
    if(s.panel==State::TravelList)s.choice=d.list[s.row];
    return true;
}
bool panelClick(GameController &g,bool left) {
    auto &s=*g.m_world.m_vigil;
    if(s.panel==State::Closed&&!bagVisible(g))return false;
    if(!left)return s.panel!=State::Closed;
    const auto pt=g.m_engine->getPointer();
    for(auto hit:s.buttons) {
        if(pt[0]<hit.x||pt[0]>=hit.x+hit.w||pt[1]<hit.y||pt[1]>=hit.y+hit.h)continue;
        if(hit.action==Objects) {switchPage(s);return true;}
        if(s.panel==State::Closed)return false;
        if(hit.action==Leave)return panelKey(g,VK_ESCAPE);
        if(hit.action==Up||hit.action==Down)return panelKey(g,hit.action==Up?VK_PRIOR:VK_NEXT);
        if(hit.action==Confirm)depart(g);
        if(hit.action>=0) {
            if(s.panel==State::TravelList) {
                s.choice=hit.action;s.row=Destinations(s).selected(s);
            } else s.row=hit.action;
        }
        return true;
    }
    return s.panel!=State::Closed;
}
void panelDraw(GameController &g) {
    auto &s=*g.m_world.m_vigil;
    s.buttons.clear();
    if(!g.m_player||g.m_player->m_entityData.hp<=0||g.m_mapOpen||g.m_gameMenuOpen) {
        if(s.panel!=State::Closed)leavePanel(g);
        return;
    }
    const auto ms=(std::max)(0,int(g.m_frameMilliseconds));
    s.flash=(std::max)(0,s.flash-ms);
    if(s.fromFire) {
        s.seated+=ms;
        const plasma::Vector<3,float> diff(g.m_player->m_entityData.position-s.seatedAt);
        if(diff.squaredLength()>9.f||s.localScene==5){leavePanel(g);return;}
        if(arriving(s))return;
    } else if(!bagVisible(g)&&s.panel==State::KeyItems)leavePanel(g);
    if(s.panel==State::Closed&&!bagVisible(g)&&!s.flash)return;
    auto &st=skin::state();const float oldAlpha=st.alpha,oldK=st.k;
    skin::useEngine(g.m_engine);
    const float sw=float(g.m_windowWidth),sh=float(g.m_windowHeight);
    const float k=st.k=(std::min)({st.k,(sw-16.f)/614.f,(sh-16.f)/416.f});
    const auto ink=skin::pal::ink,gold=skin::pal::gold,muted=skin::pal::muted;
    auto text=[&](std::wstring str,float x,float y,float limit,float size,skin::Color c,int align=0) {
        while(size>8.f&&skin::textWidth(str,size)>limit*k)size-=.5f;
        if(skin::textWidth(str,size)>limit*k) {
            while(!str.empty()&&skin::textWidth(str+L"...",size)>limit*k)str.pop_back();
            str+=L"...";
        }
        skin::text(str,x,y,size,c,align,true,2.f);
    };
    auto btn=[&](float x,float y,float w,float h,int id,bool selected=false) {
        w*=k;h*=k;
        const auto pt=g.m_engine->getPointer();
        const bool hot=pt[0]>=x&&pt[0]<x+w&&pt[1]>=y&&pt[1]<y+h;
        skin::button(skin::Rect{x,y,w,h},hot||selected,false,selected);
        s.buttons.push_back({x,y,w,h,id});
    };
    auto preview=[&](Relic id,float x,float y,float px) {
        auto *piece=model(g,id);if(!piece)return;
        plasma::Vector<3,float> angle{-110.f,0.f,158.f+28.f*std::sin(float(g.m_world.getClock()%60000)*.0017f)};
        g.m_shader->setMaterialColor({1,1,1,1});
        g.drawSpriteModel(x,y,angle,px*k*.78f/(25.f*sh),piece,0.f);
        g.m_device->SetRenderState(D3DRS_ZENABLE,FALSE);
    };
    if(s.panel==State::Closed) {
        if(bagVisible(g)) {
            btn(sw*.5f-84*k,sh-48*k,168,32,Objects);skin::flush(true,true);
            text(L"Key items   [V]",sw*.5f,sh-28*k,156,11,gold,1);
        } else if(s.flash>0&&!s.localScene&&!s.showingReply) {
            // Keep the pickup and its name together, clear of the reticle.
            // Use the very same host-confirmed item and count as the bag.
            const auto ring=KeyRing(s);
            for(int n=0;n<ring.size;++n) {
                const auto &held=ring.items[n];
                if(held.model!=Relic(s.details))continue;
                const float x=sw-286.f*k;
                const float y=sh-154.f*k+14.f*k*(std::max)(0.f,1.f-s.flash/270.f);
                skin::quad(x,y,270.f*k,62.f*k,skin::pal::wellTop,skin::pal::wellLow);
                skin::fill(x,y,3.f*k,62.f*k,gold);
                skin::flush(true,true);
                std::wstring name=held.name;
                if(held.count>1)name+=L"  x"+std::to_wstring(held.count);
                text(name,x+65.f*k,y+36.f*k,194.f,12,gold);
                preview(held.model,x+33.f*k,y+31.f*k,52.f);
                break;
            }
        }
        st.alpha=oldAlpha;st.k=oldK;return;
    }
    const bool items=s.panel==State::KeyItems;
    const auto ring=KeyRing(s);const auto places=Destinations(s);
    const int total=items?ring.size:places.count;
    chooseRow(s,items?s.row:places.selected(s),total);
    if(!items&&total)s.choice=places.list[s.row];
    float x=std::floor((sw-614*k)*.5f),y=std::floor((sh-416*k)*.5f);
    auto X=[&](float u){return x+k*u;};auto Y=[&](float u){return y+k*u;};
    skin::fill(0.f,0.f,sw,sh,skin::rgba(.016f,.012f,.019f,items?.56f:.28f));
    skin::card(skin::Rect{x,y,614*k,416*k},skin::HeaderHeight,0);
    int rows=(std::min)(VisibleRows,total-s.top);
    for(int n=0;n<rows;++n)btn(X(14),Y(46+34*n),302,31,items?s.top+n:places.list[s.top+n],s.row==s.top+n);
    if(s.top>0)btn(X(15),Y(363),47,31,Up);
    if(s.top+rows<total)btn(X(67),Y(363),47,31,Down);
    skin::quad(X(330),Y(46),268*k,303*k,skin::pal::wellTop,skin::pal::wellLow);
    if(!items) {
        btn(X(132),Y(363),148,31,Objects);
        if(total>0)btn(X(292),Y(363),164,31,Confirm,true);
    }
    btn(X(468),Y(363),130,31,Leave);
    skin::flush(true,true);
    text(items?L"Key items":L"Travel",X(17),Y(21),200,13,ink);
    if(s.fromFire)text(fireName(s.offeredFire),X(593),Y(21),360,11,gold,2);
    if(s.top>0)text(L"Up",X(38),Y(383),38,10,ink,1);
    if(s.top+rows<total)text(L"More",X(90),Y(383),46,9,ink,1);
    for(int j=0;j<rows;++j) {
        const int n=j+s.top;
        std::wstring label=items?ring.items[n].name:fireName(places.list[n]);
        if(items&&ring.items[n].count>1)label+=L"  x"+std::to_wstring(ring.items[n].count);
        text(label,X(26),Y(66+34*j),278,11,n==s.row?gold:ink);
    }
    if(!total)text(L"No other bonfires lit",X(165),Y(100),272,11,muted,1);
    text(items&&s.fromFire?L"Back   Esc":s.fromFire?L"Leave   Esc":L"Close   Esc",X(533),Y(383),116,10,ink,1);
    const auto &book=s.carried;
    const auto flask=std::to_wstring(book.charges)+L" / "+std::to_wstring(book.capacity());
    if(items) {
        const auto &item=ring.items[s.row];
        text(item.name,X(464),Y(78),246,12,gold,1);
        std::wstring words=item.lore;
        float base=246.f;
        while(!words.empty()&&base<307.f) {
            auto n=words.size();
            while(n>1&&skin::textWidth(words.substr(0,n),10.f)>238.f*k)--n;
            if(n<words.size()) {
                const auto end=words.rfind(L' ',n);
                if(end!=std::wstring::npos&&end>0)n=end;
            }
            text(words.substr(0,n),X(464),Y(base),242,10,ink,1);
            words.erase(0,n);if(!words.empty()&&words[0]==L' ')words.erase(0,1);
            base+=18.f;
        }
        text(item.model==Relic::Estus?L"Charges  "+flask:L"Held  "+std::to_wstring(item.count),X(464),Y(327),242,11,gold,1);
        preview(item.model,X(464),Y(157),125);
    } else {
        text(L"Key items   V",X(206),Y(383),136,10,ink,1);
        if(total>0)text(L"Travel   Enter",X(374),Y(383),152,11,ink,1);
        const int to=total?places.list[s.row]:s.offeredFire;
        text(fireName(to%Count),X(464),Y(79),246,12,gold,1);
        if(to>=Count)text(fireName(to),X(464),Y(105),242,10,muted,1);
        text(L"Estus Flask   "+flask,X(464),Y(293),246,11,ink,1);
        text(L"Estus Shards   "+std::to_wstring(book.loose()),X(464),Y(322),246,10,gold,1);
        preview(Relic::Estus,X(464),Y(195),116);
    }
    st.alpha=oldAlpha;st.k=oldK;
}
}
