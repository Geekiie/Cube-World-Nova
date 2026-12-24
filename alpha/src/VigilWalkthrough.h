#pragma once
#include "cube/WollayAtlas.h"
#include "cube/widgets/PreviewWidget.h"
#include "cube/widgets/InventoryWidget.h"
#include "cube/widgets/SpriteWidget.h"
#include "cube/NovaSkin.h"

namespace cube::wollay {
void chartObservation(int &kind,size_t &known,size_t &painted);
}

namespace cube::vigil::survey_frame {
// These fields are appended to the isolated renderer's TSV so existing readers
// can use the same names. Slots are native inventory indices after sorting.
// The pointer retained by a preview can become stale during a collection:
// compare it against owned live objects before following it.
inline void trailColumns(std::ostringstream &out,GameController &g,const State *v,bool zones) {
    int mode=0,roof=-1;
    size_t seen=0,painted=0;
    wollay::chartObservation(mode,seen,painted);
    auto *p=g.m_player && g.m_gameScreen->isVisible()?g.m_player:nullptr;
    if(zones&&p) {
        const auto &at=p->m_entityData.position;
        roof=wollay::underRoof(g.m_world,int(at[0]),int(at[1]),int(at[2]));
    }
    const bool open=p&&g.m_inventoryNode&&g.m_inventoryNode->isVisible();
    auto *w=open?g.m_inventoryWidget:nullptr;
    const auto *shown=p&&g.m_previewNode&&g.m_previewNode->isVisible()&&g.m_previewWidget?
        g.m_previewWidget->m_item:nullptr;
    int id=goods::None,ordinary=-1,tab=-1,slot=-1;
    bool worked=false,right=false,left=false;
    auto observe=[&](const Item &x) {
        if(shown==&x) {
            id=goods::identify(x);worked=goods::worked(x);
            if(id==goods::None&&x.category==ItemCategoryConsumable)ordinary=int(x.id);
        }
    };
    std::ostringstream stacks,ledger,cells,tabs,drinks;
    if(v) {
        observe(v->preview);
        for(int n=0;n<goods::Total;++n)if(v->carried.bag.quantity[n])
            ledger<<n<<','<<v->carried.bag.quantity[n]<<';';
    }
    if(p) {
        const auto &eq=p->m_entityData.equipment;
        right=goods::worked(eq.weaponRight);left=goods::worked(eq.weaponLeft);
        observe(eq.weaponRight);observe(eq.weaponLeft);
        int columns=1,first=0,end=0;
        float x=0,y=0,dx=0,dy=0;
        if(w) {
            auto a=w->getContentPosition();
            float scale=skin::state().scale;
            x=a[0]+10.f*scale+.5f*w->m_cellWidth;
            y=a[1]+40.f*scale+.5f*w->m_cellHeight;
            dx=w->m_cellWidth+5.f*scale;dy=w->m_cellHeight+5.f*scale;
            columns=w->gridColumns();
            if(unsigned(w->m_tabIndex)<w->m_scrollRows.size()) {
                first=w->m_scrollRows[w->m_tabIndex]*columns;
                end=first+w->gridRows()*columns;
            }
            int n=0;
            for(auto *node:w->m_tabNodes) {
                if(node&&node->widget()) {
                    auto *t=node->widget();
                    const auto o=t->getContentPosition();
                    tabs<<n<<','<<int(o[0]+t->viewWidth()*.5f)<<','<<int(o[1]+t->getViewHeight()*.5f)<<';';
                }
                ++n;
            }
        }
        const auto &bag=p->m_inventory.m_inventoryTabs;
        for(int i=0;i<int(bag.size());++i)for(int j=0;j<int(bag[i].size());++j) {
            const auto &st=bag[i][j];
            if(st.quantity<=0)continue;
            observe(st.item);
            if(shown==&st.item){tab=i;slot=j;}
            auto n=goods::identify(st.item);
            if(n!=goods::None)stacks<<int(n)<<','<<st.quantity<<','<<i<<','<<j<<';';
            else if(st.item.category==ItemCategoryConsumable)
                drinks<<int(st.item.id)<<','<<st.quantity<<','<<i<<','<<j<<';';
            if(w&&i==w->m_tabIndex&&j>=first&&j<end)
                cells<<j<<','<<int(x+dx*((j-first)%columns))<<','<<int(y+dy*((j-first)/columns))<<';';
        }
    }
    const auto *quick=p&&g.m_quickItemWidget&&g.m_quickItemWidget->m_item==&g.m_quickDisplay?&g.m_quickDisplay:nullptr;
    const bool trade=p&&g.m_tradePanel&&g.m_tradePanel->isVisible();
    std::ostringstream vendor,wares;
    if(trade&&g.m_tradeWidget&&g.m_tradeInventory.m_inventoryTabs.size()>VendorTabStock) {
        auto *shop=g.m_tradeWidget;
        const auto &stock=g.m_tradeInventory.m_inventoryTabs[VendorTabStock];
        const auto origin=shop->getContentPosition();
        const int count=shop->gridColumns();
        const float scale=skin::state().scale;
        int start=!shop->m_scrollRows.empty()?shop->m_scrollRows[0]*count:0;
        for(int j=0;j<int(stock.size());++j) {
            auto n=goods::identify(stock[j].item);
            if(n==goods::None)continue;
            observe(stock[j].item);
            vendor<<int(n)<<','<<stock[j].quantity<<','<<j<<';';
        }
        if(shop->m_tabIndex==VendorTabStock)
            for(int k=0;k<shop->gridRows()*count&&start+k<shop->shownCount();++k) {
                const int j=shop->shownIndex(start+k);
                if(unsigned(j)>=stock.size())continue;
                auto n=goods::identify(stock[j].item);
                if(n==goods::None)continue;
                wares<<int(n)<<','<<int(origin[0]+10.f*scale+shop->m_cellWidth*.5f+
                    (shop->m_cellWidth+5.f*scale)*(k%count))<<','<<int(origin[1]+40.f*scale+
                    shop->m_cellHeight*.5f+(shop->m_cellHeight+5.f*scale)*(k/count))<<';';
            }
    }
    out<<'\t'<<mode<<'\t'<<seen<<'\t'<<painted<<'\t'<<roof<<'\t'<<g.m_mapZoom<<'\t'<<g.m_mapOpen
       <<'\t'<<stacks.str()<<'\t'<<ledger.str()<<'\t'<<(v?int(goods::identify(v->beltChoice)):int(goods::None))
       <<'\t'<<(v?v->carried.left():0)<<'\t'<<(v?v->carried.maximum():0)
       <<'\t'<<(v?v->carried.left(true):0)<<'\t'<<(v?v->carried.maximum(true):0)
       <<'\t'<<right<<'\t'<<left<<'\t'<<id<<'\t'<<worked<<'\t'<<open
       <<'\t'<<(w?w->m_tabIndex:-1)<<'\t'<<tabs.str()<<'\t'<<cells.str()<<'\t'<<drinks.str()
       <<'\t'<<ordinary<<'\t'<<tab<<'\t'<<slot<<'\t'<<(p?p->m_entityData.mp:0.f)
       <<'\t'<<(quick?int(goods::identify(*quick)):int(goods::None))
       <<'\t'<<(quick&&quick->category==ItemCategoryConsumable&&!goods::personal(*quick)?int(quick->id):-1)
       <<'\t'<<g.m_ringMenuOpen<<'\t'<<g.m_ringMenuSelection
       <<'\t'<<(p?p->m_inventory.m_copperBalance:0)<<'\t'<<(v?v->record.gifts:0)
       <<'\t'<<(v?v->offer:-1)<<'\t'<<(v?v->cooldown:0)<<'\t'<<trade<<'\t'<<vendor.str()<<'\t'<<wares.str();
}
}
