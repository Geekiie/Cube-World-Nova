// Within namespace cube, next to the native cube editor.
#include "BenchTemper.inl"
namespace {
// Sample actual painted voxels. Quantize only for ranking common colors. Alternate
// the dominant color and a lighter facet, with the finish breaking ties.
int pigmentOf(GameController &g,const forge_review::Quote &order,int index) {
    Item part=order.materials[index%order.materials.size()].item;
    Sprite *model=g.m_world.m_spriteManager.itemSprite(&part);
    struct Bin {int n=0,r=0,g=0,b=0;};
    Bin bins[512]={};
    if(model)for(int z=0;z<model->sizeZ();++z)for(int y=0;y<model->sizeY();++y)for(int x=0;x<model->sizeX();++x){
        const auto &c=model->voxel(x,y,z);
        if(model->isEmpty(&c,false))continue;
        auto &bin=bins[((c[0]>>5)<<6)|((c[1]>>5)<<3)|(c[2]>>5)];
        ++bin.n;bin.r=c[0];bin.g=c[1];bin.b=c[2];
    }
    const bool light=index>=int(order.materials.size());
    int rgb[3]={176,176,176};
    float best=-1.f;
    for(auto &v:bins)if(v.n){
        const int high=std::max({v.r,v.g,v.b}),chroma=high-std::min({v.r,v.g,v.b});
        float score=std::sqrt(float(v.n))*(30+chroma+(light?high:high/5));
        if(light)score*=float(high+10)/255.f;
        // Favor a vivid facet on one branch, the brighter face on the other.
        // Both select unmodified RGB from the actual ingredient sprite.
        if(order.variant==1)score*=1.f+chroma/280.f;
        if(order.variant==2)score*=1.f+high/320.f;
        if(score>best){best=score;rgb[0]=v.r;rgb[1]=v.g;rgb[2]=v.b;}
    }
    if(part.category==ItemCategoryMaterial && (part.id==MaterialItemNugget || part.id==MaterialItemCube)
       && part.material && !part.modifier){
        const auto base=materialColor(part.material,plasma::Vector<4,float>(1.f,1.f,1.f,1.f),0.f);
        for(int j=0;j<3;++j)rgb[j]=std::clamp(int(base[j]*(light?255:218)),0,255);
    }
    return inlay::shade(order.kind,rgb[0],rgb[1],rgb[2],index);
}
}

void VoxelWidget::resetInlay() {
    m_laying=m_paidUp=false;
    m_budget=m_recipe=0;
    m_order={};m_draft=Item();
    m_pointerOnVoxel=false;
}

bool VoxelWidget::pressInfuse(const plasma::Vector<2,float> &p) {
    auto &player=*m_game->m_player;
    if(!m_item)return true;
    if(m_abort.in(p)) {resetInlay();return true;}
    if(!m_laying && (m_back.in(p)||m_forward.in(p))) {
        m_recipe+=m_back.in(p)?-1:1;
        m_paidUp=false;
        return true;
    }
    if(m_rewind.in(p) && m_laying) {
        if(m_draft.spiritCount>m_order.original.spiritCount)--m_draft.spiritCount;
        return true;
    }
    if(m_laying){
        const int used=m_draft.spiritCount-m_order.original.spiritCount;
        for(int n=used;n<m_budget;++n)if(m_swatch[n].in(p)){
            std::swap(m_paint[n],m_paint[used]);return true;
        }
    }
    if(m_view.in(p)) {
        if(!m_laying || !m_pointerOnVoxel) {m_turning=true;return true;}
        const auto at=m_voxelPlacementPosition;
        const int used=m_draft.spiritCount-m_order.original.spiritCount;
        if(used<0 || used>=m_budget || spiritAt(at) || solidAt(m_game->m_world.m_spriteManager.itemSprite(m_item),at))return true;
        for(int c=0;c<3;++c)if(at[c]<-120 || at[c]>120)return true;
        m_draft.addSpirit(at[0],at[1],at[2],ItemMaterialIron,m_paint[used]);
        m_pointerOnVoxel=false;
        m_game->playSound(SoundBlock,player.m_entityData.position,.45f,1.4f);
        return true;
    }
    if(!m_apply.in(p) || !m_paidUp || !forge_review::identical(*m_item,m_order.original))return true;
    if(!m_laying && m_item->category==ItemCategoryWeapon) {
        cancelUpgrade();m_draft=m_order.preview;
        if(m_budget<1 || m_order.materials.empty())return true;
        for(int i=0;i<m_budget;++i)m_paint[i]=pigmentOf(*m_game,m_order,i);
        m_laying=true;m_pointerOnVoxel=false;
        return true;
    }
    if(m_laying && m_order.original.spiritCount>=m_draft.spiritCount)return true;
    const Item result=m_laying?m_draft:m_order.preview;
    const bool ok=smithy::applyPlan(*m_game,*m_item,m_order,result);
    if(ok){m_piece.expected=result;m_steps.clear();cancelUpgrade();}
    resetInlay();
    resolve();
    notice(ok?L"Upgrade complete.":L"Could not save that upgrade. Nothing spent.",!ok);
    return true;
}

void VoxelWidget::drawCubes(float k,const plasma::Vector<2,float> &origin,const plasma::Vector<2,float> &mouse) {
    auto &g=*m_game;
    auto &player=*g.m_player;
    const float W=viewWidth(),H=getViewHeight();
    m_back=m_forward=m_apply=m_rewind=m_abort={};
    m_view={11*k,60*k,208*k,208*k};
    auto area=[](Rect r){return skin::Rect{r.x,r.y,r.w,r.h};};
    auto button=[&](Rect r,const std::wstring &name,bool live=true) {
        skin::button(area(r),live && r.in(mouse),false,live);
        fitted(name,r.x+.5f*r.w,r.y+.5f*r.h+4*k,9,live?skin::pal::ink:skin::pal::muted,r.w-6*k,1);
    };
    auto ink=skin::pal::ink,muted=skin::pal::muted,accent=skin::pal::accent;
    skin::rounded({4*k,30*k,W-8*k,H-34*k},skin::kr(4),skin::rgba(.082f,.099f,.145f,1.f),skin::rgba(.046f,.055f,.080f,1.f));
    struct Icon {Rect rect;Item item;bool dim;};
    std::vector<Icon> icons;
    std::wstring hint;
    const bool weapon=m_item && m_item->category==ItemCategoryWeapon;
    const float X=229*k,width=W-X-12*k;
    skin::rounded(area(m_view),skin::kr(4),skin::rgba(.027f,.035f,.065f,1.f),skin::rgba(.05f,.065f,.09f,1.f));
    skin::outline(area(m_view),skin::kr(4),muted);
    m_paidUp=false;
    auto recipes=m_item?smithy::plans(g,*m_item):std::vector<smithy::Plan>{};
    const int count=int(recipes.size());
    if(m_laying && (m_recipe<0 || m_recipe>=count || !recipes[m_recipe].ready ||
       !forge_review::matches(m_order,recipes[m_recipe].order))){
        resetInlay();notice(L"Materials changed. Review the new cost.",true);
    }
    int placed=m_laying?m_draft.spiritCount-m_item->spiritCount:0;
    fitted(m_item?g.m_world.createItemName(*m_item):L"Select gear on the left",11*k,49*k,10,ink,weapon?W-130*k:W-23*k);
    if(weapon)fitted(std::to_wstring(m_item->spiritCount+placed)+L" / "+std::to_wstring(m_item->maxSpiritCount())+L" cubes",
                     W-11*k,49*k,9,accent,112*k,2);
    if(!count){
        wrapped(m_item?L"No further upgrades for this piece.":L"Pick a piece from Equipped or In Bag to see the upgrades it can take.",X,89*k,10,muted,width,6);
        if(!m_item)fitted(L"Weapon preview",115*k,164*k,10,muted,182*k,1);
    } else {
        m_recipe=(m_recipe%count+count)%count;
        const auto &recipe=recipes[m_recipe];
        m_order=recipe.order;
        m_budget=weapon?std::max(0,std::min(6,int(m_item->maxSpiritCount()-m_item->spiritCount))):0;
        const bool affordable=player.m_inventory.m_copperBalance>=m_order.fee;
        const bool space=!weapon || m_budget>0;
        m_paidUp=recipe.ready && affordable && space;
        if(!m_laying){
            m_back={X,60*k,46*k,22*k};m_forward={X+width-46*k,60*k,46*k,22*k};
            button(m_back,L"Prev",count>1);button(m_forward,L"Next",count>1);
            fitted(std::to_wstring(m_recipe+1)+L" / "+std::to_wstring(count),X+width*.5f,75*k,9,accent,width-94*k,1);
        }else{
            m_rewind={X,60*k,78*k,22*k};m_abort={X+width-78*k,60*k,78*k,22*k};
            button(m_rewind,L"Undo",placed>0);button(m_abort,L"Cancel");
        }
        wrapped(m_order.terms,X,100*k,9,ink,width,6);
        fitted(L"Cost "+std::to_wstring(m_order.fee)+L" copper",X,191*k,10,affordable?skin::pal::good:skin::pal::bad,width);
        fitted(L"Purse "+std::to_wstring(player.m_inventory.m_copperBalance)+L" copper",X,207*k,9,muted,width);
        if(weapon && space && !m_order.materials.empty()) {
            for(int i=0;i<m_budget;++i){
                const int v=m_laying?m_paint[i]:pigmentOf(g,m_order,i);
                m_swatch[i]={X+i*24*k,215*k,19*k,16*k};
                const auto cell=area(m_swatch[i]);
                auto dye=skin::rgba(((v>>16)&255)/255.f,((v>>8)&255)/255.f,(v&255)/255.f,1.f);
                skin::rounded(cell,skin::kr(2),dye,dye);
                if(i<placed)skin::fill(cell.x,cell.y,cell.w,cell.h,skin::rgba(0.f,0.f,0.f,.65f));
                else if(m_laying && (i==placed || m_swatch[i].in(mouse)))skin::outline(skin::grow(cell,k),skin::kr(3),ink);
            }
        }
        if(!space)hint=L"Remove a plain cube to make room.";
        else if(!recipe.ready)hint=L"Missing materials. Point at an ingredient to see its name.";
        else if(!affordable)hint=L"Not enough copper.";
        else if(m_laying)hint=L"Pick a color and place cubes on the model. Apply to pay.";
        else if(weapon)hint=L"Infuse to place new colors or use cubes from your bag.";
        m_apply={X,240*k,width,27*k};
        button(m_apply,m_laying?L"Apply upgrade":weapon?L"Infuse":L"Upgrade",m_paidUp && (!m_laying || placed>0));
        std::vector<forge_review::Ingredient> required;
        int have=0;
        for(auto &a:m_order.materials){
            auto it=std::find_if(required.begin(),required.end(),[&](auto &b){return a.item==b.item;});
            if(it!=required.end())it->quantity+=a.quantity;else required.push_back(a);
            have+=a.quantity;
        }
        if(!recipe.ready)required.push_back({recipe.example,0});
        skin::section(L"MATERIALS",11*k,284*k,W-22*k,false);
        const float pitch=std::min(55*k,(W-20*k)/std::max(1,int(required.size())));
        const float side=std::min(39*k,pitch-3*k);
        for(int i=0;i<int(required.size());++i){
            auto &a=required[i];int own=0;
            for(auto &tab:player.m_inventory.m_inventoryTabs)for(auto &stack:tab)
                if(stack.quantity>0 && stack.item==a.item)own+=stack.quantity;
            Rect r{11*k+i*pitch,291*k,side,side};
            skin::well(area(r),r.in(mouse),a.item.rarity,false);
            icons.push_back({r,a.item,false});
            if(r.in(mouse))hint=(a.quantity?L"":L"Example ")+g.m_world.createItemName(a.item);
            const int need=a.quantity?a.quantity:std::max(1,recipe.needed-have);
            fitted(std::to_wstring(a.quantity?own:0)+L"/"+std::to_wstring(need),r.x+r.w*.5f,342*k,9,
                   a.quantity?skin::pal::good:skin::pal::bad,pitch-2*k,1);
        }
    }
    // The ordinary cube tray and the infusion controls share this viewport and camera.
    Item selected;
    if(m_selectedUpgradeIndex>=0 && m_selectedUpgradeIndex<int(m_availableCustomizations.size()))
        selected=m_availableCustomizations[m_selectedUpgradeIndex].item;
    m_availableCustomizations=weapon?bench::tray(player.m_inventory,m_item):std::vector<ItemStack>{};
    m_fits.clear();
    for(auto &s:m_availableCustomizations)m_fits.push_back(bench::cube(s.item) || bench::spiritFits(*m_item,s.item));
    m_selectedUpgradeIndex=selected.category?bench::chosenCell(m_availableCustomizations,selected):-1;
    if(m_selectedUpgradeIndex>=0 && !m_fits[m_selectedUpgradeIndex])m_selectedUpgradeIndex=-1;
    m_selectedUpgradeItem=m_selectedUpgradeIndex>=0?m_availableCustomizations[m_selectedUpgradeIndex].item:Item();
    m_hoveredUpgradeIndex=-1;
    const int pages=bench::lastPage(int(m_availableCustomizations.size()))+1;
    m_trayPage=std::clamp(m_trayPage,0,pages-1);
    const int first=m_trayPage*bench::TrayPage;
    m_tray={10*k,348*k,W-20*k,78*k};
    m_pageTurn[0]=m_pageTurn[1]={};
    m_cells.clear();
    skin::section(L"BAG CUBES",11*k,357*k,W-124*k,false);
    if(pages>1){
        m_pageTurn[0]={W-102*k,343*k,23*k,18*k};m_pageTurn[1]={W-34*k,343*k,23*k,18*k};
        button(m_pageTurn[0],L"<");button(m_pageTurn[1],L">");
        fitted(std::to_wstring(m_trayPage+1)+L"/"+std::to_wstring(pages),W-56*k,355*k,8,ink,40*k,1);
    }
    for(int i=first;i<int(m_availableCustomizations.size()) && i<first+bench::TrayPage;++i){
        Rect cell{(11+41*(i%10))*k,(363+32*((i-first)/10))*k,30*k,30*k};
        if(cell.in(mouse) && !m_laying){
            m_hoveredUpgradeIndex=i;
            m_previewUpgradeItem=m_availableCustomizations[i].item;
            hint=g.m_world.createItemName(m_previewUpgradeItem);
        }
        m_cells.push_back(cell);
        skin::well(area(cell),i==m_hoveredUpgradeIndex,-1,false);
        if(i==m_selectedUpgradeIndex)skin::outline(area(cell),skin::kr(4),accent);
        icons.push_back({cell,m_availableCustomizations[i].item,m_laying || !m_fits[i]});
    }
    if(m_cells.empty())fitted(weapon?L"No loose cubes in your bag.":L"Select a weapon to place cubes.",11*k,384*k,9,muted,W-22*k);
    const wchar_t *labels[]={L"Undo",L"Take off",m_grid?L"Grid on":L"Grid off",L"Reset view"};
    for(int i=0;i<4;++i){
        m_buttons[i]={(11+103*i)*k,H-34*k,98*k,24*k};
        button(m_buttons[i],labels[i],!m_laying && (weapon || i>=2));
    }
    if(GetTickCount64()<m_noticeUntil)fitted(m_notice,11*k,439*k,9,m_noticeWarn?skin::pal::bad:skin::pal::good,W-22*k);
    else fitted(hint,11*k,439*k,9,muted,W-22*k);
    skin::flush(false);
    drawModel(m_item?g.m_world.m_spriteManager.itemSprite(m_item):nullptr,m_view,origin);
    g.m_device->SetRenderState(D3DRS_ZENABLE,TRUE);
    g.m_shader->apply();
    for(auto &icon:icons){
        const auto &r=icon.rect;
        float t=icon.dim?.44f:1.f;
        g.m_shader->setMaterialColor({t,t,t,1.f});
        g.drawItem(origin[0]+r.x+.5f*r.w,origin[1]+r.y+.5f*r.h,g.m_previewRotation,.00056f*r.w,&icon.item,0.f);
    }
    g.m_shader->setMaterialColor({1.f,1.f,1.f,1.f});
    g.m_device->SetRenderState(D3DRS_ZENABLE,FALSE);
    for(int j=0;j<int(m_cells.size());++j){
        const auto &r=m_cells[j];
        fitted(std::to_wstring(m_availableCustomizations[first+j].quantity),r.x+r.w-2*k,r.y+r.h-2*k,8,ink,r.w,2);
        if(!m_fits[first+j])fitted(L"x",r.x+2*k,r.y+10*k,8,skin::pal::bad,r.w);
    }
}
