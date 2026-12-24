// Included inside cube with the ordinary bench. No live Item or bag stack
// is edited here. The host receives a signed recipe and the two new faces.
void VoxelWidget::chooseTemper(int choice) {
    resetInlay();
    m_recipe=(choice%vigil::Recipes+vigil::Recipes)%vigil::Recipes;
    m_turning=false;m_noticeUntil=0;
}
void VoxelWidget::undoTemper() {
    if(!m_laying || !m_item || m_draft.spiritCount<=m_order.original.spiritCount)return;
    m_draft.spirits[--m_draft.spiritCount]={};
    m_pointerOnVoxel=false;m_noticeUntil=0;
}
void VoxelWidget::applyTemper() {
    if(m_benchTag!=bench::Tag || !m_laying || !m_game->m_player ||
       m_game->m_player->m_inventory.m_cursor.item.category || !resolve())return;
    auto &g=*m_game;
    const auto q=vigil::quote(g,*m_item,m_recipe);
    const int used=m_draft.spiritCount-q.base.spiritCount;
    if(!q.allowed || !m_paidUp || !forge_review::identical(*m_item,m_order.preview) ||
       !forge_review::identical(m_order.original,q.base) || m_budget!=q.cubes ||
       m_order.slot!=m_recipe || m_order.fee!=q.price) {
        chooseTemper(m_recipe);
        notice(q.reason.empty()?L"Review the new cost.":q.reason,true);
        return;
    }
    if(used!=q.cubes) {notice(L"Place both cubes on the weapon.",false);return;}
    for(int i=0;i<used;++i) {
        const auto &cube=m_draft.spirits[q.base.spiritCount+i];
        if(cube.material!=ItemMaterialIron || cube.level!=q.paint[i])return;
    }
    if(!vigil::temper(g,*m_item,m_draft,m_recipe)) {
        notice(L"Could not send the order. Nothing spent.",true);
        return;
    }
    // Only a returned order can project the new work. Drop the old slot
    // reference so a double click cannot charge the next rank as well.
    clearPiece();
    notice(L"Order sent to Andre.",false);
}
void VoxelWidget::pressTemper(const plasma::Vector<2,float> &p) {
    m_turning=false;
    for(int i=0;i<4;++i)if(m_buttons[i].in(p)) {
        if(!i)undoTemper();
        if(i==1)chooseTemper(m_recipe);
        if(i==2)m_grid=!m_grid;
        if(i==3){m_rotation={-90.f,0.f,90.f};m_zoom=1.f;}
        return;
    }
    if(!m_item)return;
    for(int i=0;i<int(m_cells.size());++i)if(m_cells[i].in(p)) {
        if(m_recipe!=i)chooseTemper(i);
        return;
    }
    if(m_apply.in(p)){applyTemper();return;}
    if(!m_view.in(p))return;
    const int used=m_draft.spiritCount-m_order.original.spiritCount;
    if(!m_laying || !m_paidUp || !m_pointerOnVoxel || used>=m_budget) {
        m_turning=true;
        return;
    }
    if(used<0 || used>=2 || m_draft.spiritCount>=Item::SpiritCapacity)return;
    const auto at=m_voxelPlacementPosition;
    for(int i=0;i<3;++i)if(at[i]<-120 || at[i]>120)return;
    auto *model=m_game->m_world.m_spriteManager.itemSprite(m_item);
    const auto anchor=at-m_face;
    if(!model || spiritAt(at) || solidAt(model,at) ||
       (!solidAt(model,anchor) && !spiritAt(anchor)))return;
    // addSpirit enforces the loose-cube limit of 16 for one-handed
    // weapons. A ledger inlay can use the full 32-entry packet instead.
    auto &spirit=m_draft.spirits[m_draft.spiritCount++];
    spirit.material=ItemMaterialIron;spirit.level=m_paint[used];
    for(int i=0;i<3;++i)spirit.position[i]=static_cast<signed char>(at[i]);
    m_pointerOnVoxel=false;m_noticeUntil=0;
    m_game->playSound(SoundBlock,m_game->m_player->m_entityData.position,.45f,1.4f);
}
void VoxelWidget::drawTemper(float k,const plasma::Vector<2,float> &origin,const plasma::Vector<2,float> &mouse) {
    auto &g=*m_game;
    const float W=viewWidth(),H=getViewHeight();
    const auto ink=skin::pal::ink,muted=skin::pal::muted,accent=skin::pal::accent;
    const auto bad=skin::pal::bad,good=skin::pal::good;
    auto area=[](Rect r){return skin::Rect{r.x,r.y,r.w,r.h};};
    auto button=[&](Rect r,const std::wstring &name,bool live,bool primary=false) {
        skin::button(area(r),live && r.in(mouse),false,live && primary);
        fitted(name,r.x+.5f*r.w,r.y+.5f*r.h+4*k,10,live?ink:muted,r.w-6*k,1);
    };
    m_cells.clear();m_hoveredUpgradeIndex=-1;m_pointerOnVoxel=false;
    m_selectedUpgradeItem=Item{};m_apply=m_tray=m_view={};
    skin::rounded({4*k,30*k,W-8*k,H-34*k},skin::kr(4),skin::rgba(.082f,.099f,.145f,1.f),
                  skin::rgba(.046f,.055f,.080f,1.f));
    if(m_benchTag!=bench::Tag) {
        fitted(L"Speak with Andre to work on a weapon.",11*k,58*k,10,muted,W-22*k);
        return;
    }
    if(!m_item) {
        skin::section(L"WEAPON",11*k,56*k,W-22*k,false);
        wrapped(L"Choose a weapon from Equipped or In Bag.",11*k,88*k,11,ink,W-22*k);
        wrapped(L"Use titanite to reinforce it, a gem to change its infusion or a Shriving Stone to remove it.",
                11*k,126*k,10,muted,W-22*k);
        if(GetTickCount64()<m_noticeUntil)
            fitted(m_notice,11*k,202*k,10,m_noticeWarn?bad:good,W-22*k);
        return;
    }

    // m_order.original is the stripped base of this draft. Keep it
    // distinct from m_order.preview, the live piece before any work.
    auto q=vigil::quote(g,*m_item,m_recipe);
    if(q.base.category!=ItemCategoryWeapon || q.base.spiritCount<0 ||
       q.base.spiritCount>Item::SpiritCapacity || (q.cubes!=0 && q.cubes!=2)) {
        m_laying=m_paidUp=false;
        fitted(q.reason.empty()?L"Choose another weapon.":q.reason,11*k,62*k,10,bad,W-22*k);
        return;
    }
    if(!m_laying || m_order.slot!=m_recipe || m_paidUp!=q.allowed ||
       !forge_review::identical(m_order.preview,*m_item) || !forge_review::identical(m_order.original,q.base) ||
       m_paint[0]!=q.paint[0] || m_paint[1]!=q.paint[1] || m_order.fee!=q.price) {
        if(m_laying)notice(L"The order changed. Review the new cost.",true);
        m_laying=true;m_paidUp=q.allowed;
        m_order.slot=m_recipe;m_order.fee=q.price;
        m_order.preview=*m_item;m_order.original=q.base;m_draft=q.base;
        m_budget=q.allowed?q.cubes:0;m_paint[0]=q.paint[0];m_paint[1]=q.paint[1];
    }
    const int used=m_draft.spiritCount-q.base.spiritCount;
    const bool ready=q.allowed && used==q.cubes;
    const bool replace=q.base.spiritCount<m_item->spiritCount;
    const bool remove=m_recipe==vigil::Recipes-1;
    const float X=229*k,width=W-X-12*k;
    m_view={11*k,60*k,208*k,208*k};
    fitted(g.m_world.createItemName(*m_item),11*k,49*k,11,ink,W-130*k);
    fitted(std::to_wstring(m_draft.spiritCount)+L" / "+std::to_wstring(Item::SpiritCapacity)+L" cubes",
           W-11*k,49*k,9,muted,108*k,2);
    skin::rounded(area(m_view),skin::kr(4),skin::rgba(.027f,.035f,.065f,1.f),skin::rgba(.05f,.065f,.09f,1.f));
    skin::outline(area(m_view),skin::kr(4),muted);
    fitted(q.title,X,74*k,12,accent,width);
    wrapped(q.effect,X,96*k,10,ink,width,3);
    const auto material=vigil::goods::identify(q.cost);
    if(material!=vigil::goods::None)
        fitted(std::to_wstring(q.price)+L" x "+vigil::goods::book[material].name,X,148*k,10,ink,width);
    fitted(L"Owned  "+std::to_wstring(q.owned),X,166*k,9,q.owned>=q.price?good:bad,width);
    for(int i=0;i<q.cubes;++i) {
        const int tint=q.paint[i];
        skin::Rect chip{X+24*k*i,179*k,17*k,17*k};
        auto dye=skin::rgba(((tint>>16)&255)/255.f,((tint>>8)&255)/255.f,(tint&255)/255.f,1.f);
        skin::rounded(chip,skin::kr(2),dye);
        if(i==used && q.allowed)skin::outline(skin::grow(chip,k),skin::kr(3),ink);
        if(i<used)skin::fill(chip.x,chip.y,chip.w,chip.h,skin::rgba(0.f,0.f,0.f,.56f));
    }
    if(q.cubes)fitted(std::to_wstring(used)+L" / 2 placed",X+49*k,192*k,10,ready?good:muted,width-49*k);
    else fitted(L"Remove the gem cubes",X,192*k,9,muted,width);
    if(!q.allowed)wrapped(q.reason,X,214*k,9,bad,width,2);
    else if(replace)wrapped(remove?L"Keeps reinforcement.":L"Replaces the current gem.",X,214*k,9,muted,width,2);
    m_apply={X,240*k,width,27*k};
    button(m_apply,remove?L"Remove infusion":m_recipe?L"Apply infusion":L"Reinforce",ready,true);

    // Seventeen recipes in two rows. The final stone occupies a double
    // cell, separate from the fifteen replacement gems and the next ore.
    skin::section(L"TITANITE AND INFUSIONS",11*k,286*k,W-22*k,false);
    m_tray={10*k,294*k,W-20*k,110*k};
    const float pitch=m_tray.w/9.f,side=(std::min)(39*k,pitch-4*k);
    struct Icon {Item cost;int owned,need;bool live;};
    std::array<Icon,vigil::Recipes> icons;
    std::wstring hover;
    for(int i=0;i<vigil::Recipes;++i) {
        const auto offer=vigil::quote(g,*m_item,i);
        const int widthCells=i==vigil::Recipes-1?2:1;
        const Rect r{m_tray.x+pitch*(i%9)+(pitch-side)*.5f,m_tray.y+(i/9)*55*k,
                     side+pitch*(widthCells-1),side};
        m_cells.push_back(r);
        const bool hot=r.in(mouse);
        icons[i]={offer.cost,offer.owned,offer.price,offer.allowed};
        skin::well(area(r),hot,offer.allowed?int(offer.cost.rarity):-1,false);
        if(i==m_recipe)skin::outline(skin::grow(area(r),k),skin::kr(4),accent);
        if(hot) {
            hover=offer.title;
            if(!offer.reason.empty())hover+=L"   "+offer.reason;
        }
        fitted(std::to_wstring(offer.owned)+L"/"+std::to_wstring(offer.price),
               r.x+r.w*.5f,r.y+r.h+11*k,8,offer.allowed?good:muted,r.w,1);
    }
    if(GetTickCount64()<m_noticeUntil)hover=m_notice;
    if(hover.empty())hover=q.allowed && !ready?
        gamepad::hint(L"Click an exposed face to place each cube.",L"Point at a face and press A to place each cube."):
        ready?L"Apply to spend the material.":L"Select a stone or gem to see its cost.";
    fitted(hover,11*k,419*k,10,GetTickCount64()<m_noticeUntil && m_noticeWarn?bad:ink,W-22*k);
    fitted(L"Drag to turn   /   Scroll to zoom   /   Page Up and Page Down to select",
           11*k,436*k,9,muted,W-22*k);
    const wchar_t *labels[]={L"Undo",L"Clear draft",m_grid?L"Grid on":L"Grid off",L"Reset view"};
    for(int i=0;i<4;++i) {
        m_buttons[i]={(11+103*i)*k,H-34*k,98*k,24*k};
        button(m_buttons[i],labels[i],i>=2 || used>0);
    }
    skin::flush(false);

    // A zoomed greatsword should not cover the controls or material tray.
    auto *device=g.m_device;
    DWORD clipped=FALSE;RECT old{},crop{};
    device->GetRenderState(D3DRS_SCISSORTESTENABLE,&clipped);
    device->GetScissorRect(&old);
    crop.left=LONG(origin[0]+m_view.x);crop.top=LONG(origin[1]+m_view.y);
    crop.right=crop.left+LONG(m_view.w);crop.bottom=crop.top+LONG(m_view.h);
    device->SetScissorRect(&crop);
    device->SetRenderState(D3DRS_SCISSORTESTENABLE,TRUE);
    drawModel(g.m_world.m_spriteManager.itemSprite(m_item),m_view,origin);
    device->SetScissorRect(&old);
    device->SetRenderState(D3DRS_SCISSORTESTENABLE,clipped);
    device->SetRenderState(D3DRS_ZENABLE,TRUE);
    g.m_shader->apply();
    for(int i=0;i<vigil::Recipes;++i) {
        const auto &r=m_cells[i];
        const float t=icons[i].live || r.in(mouse) || i==m_recipe?1.f:.61f;
        g.m_shader->setMaterialColor({t,t,t,1.f});
        g.drawItem(origin[0]+r.x+.5f*r.w,origin[1]+r.y+.5f*r.h,g.m_previewRotation,
                   .00056f*r.h,&icons[i].cost,0.f);
    }
    g.m_shader->setMaterialColor({1.f,1.f,1.f,1.f});
    device->SetRenderState(D3DRS_ZENABLE,FALSE);
}
