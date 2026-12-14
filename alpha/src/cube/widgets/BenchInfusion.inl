// Within namespace cube, next to the native cube editor.
namespace {
std::array<Item *,11> wornPieces(Equipment &eq) {
    return {&eq.weaponRight,smithy::separateLeft(eq)?&eq.weaponLeft:nullptr,&eq.head,&eq.chest,&eq.shoulder,
            &eq.hands,&eq.feet,&eq.neck,&eq.ringLeft,&eq.ringRight,&eq.lamp};
}

// Take the pigment from the ingredient the inventory actually supplied. Give
// saturated voxels more weight than the stone, glass or stem around them.
int pigmentOf(GameController &g,const forge_review::Quote &order,int index) {
    Item part=order.materials[index%order.materials.size()].item;
    Sprite *model=g.m_world.m_spriteManager.itemSprite(&part);
    double sum[3]{},weight=0;
    if(model)for(int z=0;z<model->sizeZ();++z)for(int y=0;y<model->sizeY();++y)for(int x=0;x<model->sizeX();++x) {
        auto &c=model->voxel(x,y,z);
        if(model->isEmpty(&c,false))continue;
        const double w=24+std::max({c[0],c[1],c[2]})-std::min({c[0],c[1],c[2]});
        for(int j=0;j<3;++j)sum[j]+=c[j]*w;
        weight+=w;
    }
    const auto base=materialColor(part.material,plasma::Vector<4,float>(1.f,1.f,1.f,1.f),0.f);
    int rgb[3];
    for(int j=0;j<3;++j) {
        double tone=weight>0?sum[j]/weight:176;
        if(part.id==MaterialItemNugget || part.id==MaterialItemCube)tone=base[j]*215.+tone*.15;
        rgb[j]=std::clamp(int(tone),0,255);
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
    auto worn=wornPieces(player.m_entityData.equipment);
    for(int i=0;i<11;++i)if(m_worn[i].in(p) && worn[i] && worn[i]->category) {
        offer(-1,-1,worn[i]);
        return true;
    }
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
        m_draft=m_order.preview;
        if(m_budget<1 || m_order.materials.empty())return true;
        for(int i=0;i<m_budget;++i)m_paint[i]=pigmentOf(*m_game,m_order,i);
        m_laying=true;m_pointerOnVoxel=false;
        return true;
    }
    if(m_laying && m_order.original.spiritCount>=m_draft.spiritCount)return true;
    const Item result=m_laying?m_draft:m_order.preview;
    const bool ok=smithy::applyPlan(*m_game,*m_item,m_order,result);
    if(ok)m_piece.expected=result;
    resetInlay();
    resolve();
    notice(ok?L"Upgrade complete.":L"Could not save that upgrade. Nothing spent.",!ok);
    return true;
}

void VoxelWidget::drawInfuse(float k,const plasma::Vector<2,float> &origin,const plasma::Vector<2,float> &mouse) {
    auto &g=*m_game;
    auto &player=*g.m_player;
    auto worn=wornPieces(player.m_entityData.equipment);
    const float W=viewWidth(),H=getViewHeight();
    m_hoveredUpgradeIndex=-1;m_selectedUpgradeItem=Item();
    m_back=m_forward=m_apply=m_rewind=m_abort={};
    m_view={11*k,118*k,187*k,187*k};
    auto area=[](Rect r){return skin::Rect{r.x,r.y,r.w,r.h};};
    auto button=[&](Rect r,const std::wstring &name,bool live=true) {
        skin::button(area(r),live && r.in(mouse),false,live);
        fitted(name,r.x+.5f*r.w,r.y+.5f*r.h+4*k,9,live?skin::pal::ink:skin::pal::muted,r.w-6*k,1);
    };
    auto ink=skin::pal::ink,muted=skin::pal::muted,accent=skin::pal::accent;
    skin::rounded({4*k,30*k,W-8*k,H-34*k},skin::kr(4),skin::rgba(.082f,.099f,.145f,1.f),skin::rgba(.046f,.055f,.080f,1.f));
    skin::section(L"EQUIPPED",12*k,46*k,W-24*k,false);
    struct Icon {Rect rect;Item item;};
    std::vector<Icon> icons;
    std::wstring hint;
    const float pitch=(W-20*k)/11.f;
    for(int i=0;i<11;++i) {
        Rect r{11*k+i*pitch,53*k,pitch-2*k,pitch-2*k};
        m_worn[i]=r;
        const bool filled=worn[i] && worn[i]->category;
        skin::well(area(r),r.in(mouse),filled?int(worn[i]->rarity):-1,!filled);
        if(!filled)continue;
        icons.push_back({r,*worn[i]});
        if(r.in(mouse))hint=g.m_world.createItemName(*worn[i]);
        if(worn[i]==m_item)skin::outline(area(r),skin::kr(4),accent);
    }
    fitted(m_item?g.m_world.createItemName(*m_item):L"Choose equipped gear or click an item in your bag",12*k,108*k,10,ink,W-24*k);
    auto recipes=m_item?smithy::plans(g,*m_item):std::vector<smithy::Plan>{};
    const int count=int(recipes.size());
    const float X=208*k,width=W-X-12*k;
    skin::rounded(area(m_view),skin::kr(4),skin::rgba(.027f,.035f,.065f,1.f),skin::rgba(.05f,.065f,.09f,1.f));
    skin::outline(area(m_view),skin::kr(4),muted);
    m_paidUp=false;
    if(m_laying && (m_recipe<0 || m_recipe>=count || !recipes[m_recipe].ready ||
       !forge_review::matches(m_order,recipes[m_recipe].order))) {
        resetInlay();notice(L"Materials changed. Review the new cost.",true);
    }
    if(!count) {
        wrapped(m_item?L"No further upgrades available for this piece.":L"Select a piece to see its upgrades, materials and price.",X,149*k,10,muted,width,6);
    } else {
        m_recipe=(m_recipe%count+count)%count;
        const auto &recipe=recipes[m_recipe];
        m_order=recipe.order;
        const bool weapon=m_item->category==ItemCategoryWeapon;
        m_budget=weapon?(std::min)(6,m_item->maxSpiritCount()-m_item->spiritCount):0;
        const int placed=m_laying?m_draft.spiritCount-m_item->spiritCount:0;
        const bool affordable=player.m_inventory.m_copperBalance>=m_order.fee;
        const bool space=!weapon || m_budget>0;
        m_paidUp=recipe.ready && affordable && space;
        if(!m_laying) {
            m_back={X,118*k,42*k,24*k};m_forward={X+width-42*k,118*k,42*k,24*k};
            button(m_back,L"Prev",count>1);button(m_forward,L"Next",count>1);
            fitted(std::to_wstring(m_recipe+1)+L" / "+std::to_wstring(count),X+width*.5f,134*k,9,accent,width-86*k,1);
        } else {
            m_rewind={X,118*k,72*k,24*k};m_abort={X+width-78*k,118*k,78*k,24*k};
            button(m_rewind,L"Undo",placed>0);button(m_abort,L"Cancel");
        }
        wrapped(m_order.terms,X,162*k,10,ink,width,4);
        fitted(L"Cost  "+std::to_wstring(m_order.fee)+L" copper",X,224*k,10,affordable?skin::pal::good:skin::pal::bad,width);
        fitted(L"Purse  "+std::to_wstring(player.m_inventory.m_copperBalance)+L" copper",X,241*k,9,muted,width);
        if(m_laying) {
            for(int i=0;i<m_budget;++i) {
                const int v=m_paint[i];
                skin::Rect r{X+i*23*k,256*k,18*k,18*k};
                auto dye=skin::rgba(((v>>16)&255)/255.f,((v>>8)&255)/255.f,(v&255)/255.f,1.f);
                skin::rounded(r,skin::kr(2),dye,dye);
                if(i==placed)skin::outline(skin::grow(r,2*k),skin::kr(3),ink);
            }
            fitted(std::to_wstring(placed)+L" / "+std::to_wstring(m_budget)+L" inlays placed",X,295*k,9,accent,width);
        } else if(!space)wrapped(L"Remove a regular cube first to make space.",X,268*k,9,skin::pal::bad,width,3);
        else if(weapon)wrapped(L"Place up to "+std::to_wstring(m_budget)+L" coloured cubes before you pay.",X,268*k,9,muted,width,3);
        std::vector<forge_review::Ingredient> required;
        int have=0;
        for(auto &a:m_order.materials) {
            auto it=std::find_if(required.begin(),required.end(),[&](auto &b){return a.item==b.item;});
            if(it!=required.end())it->quantity+=a.quantity;else required.push_back(a);
            have+=a.quantity;
        }
        if(!recipe.ready)required.push_back({recipe.example,0});
        skin::section(L"MATERIALS",12*k,324*k,W-24*k,false);
        const float cell=(std::min)(52*k,(W-20*k)/(std::max)(1,int(required.size())));
        for(int i=0;i<int(required.size());++i) {
            const auto &a=required[i];int own=0;
            for(const auto &tab:player.m_inventory.m_inventoryTabs)for(const auto &stack:tab)
                if(stack.quantity>0 && stack.item==a.item)own+=stack.quantity;
            Rect r{11*k+i*cell,331*k,cell-3*k,cell-3*k};
            skin::well(area(r),r.in(mouse),a.item.rarity,false);
            icons.push_back({r,a.item});
            if(r.in(mouse))hint=(a.quantity?L"":L"Example  ")+g.m_world.createItemName(a.item);
            const int need=a.quantity?a.quantity:(std::max)(1,recipe.needed-have);
            fitted(std::to_wstring(a.quantity?own:0)+L"/"+std::to_wstring(need),r.x+r.w*.5f,395*k,9,
                   a.quantity?skin::pal::good:skin::pal::bad,cell-2*k,1);
        }
        if(hint.empty())hint=!recipe.ready?L"Missing materials. Hover over a model to identify it.":!affordable?L"Not enough copper.":
                m_laying?L"Click a face to set a cube. Drag the background to turn.":L"Hover over a material for its name.";
        m_apply={W-144*k,H-42*k,132*k,28*k};
        button(m_apply,m_laying?L"Apply upgrade":weapon?L"Infuse":L"Upgrade",m_paidUp && (!m_laying || placed>0));
        fitted(m_laying?L"Place at least one cube to apply":weapon?L"Choose a finish with Prev or Next":L"Upgrade this piece",12*k,H-24*k,9,muted,W-164*k);
    }
    if(GetTickCount64()<m_noticeUntil)fitted(m_notice,12*k,418*k,9,m_noticeWarn?skin::pal::bad:skin::pal::good,W-24*k);
    else fitted(hint,12*k,418*k,9,muted,W-24*k);
    skin::flush(false);
    if(m_item)drawModel(g.m_world.m_spriteManager.itemSprite(m_item),m_view,origin);
    g.m_device->SetRenderState(D3DRS_ZENABLE,TRUE);
    g.m_shader->apply();
    g.m_shader->setMaterialColor({1.f,1.f,1.f,1.f});
    for(auto &icon:icons) {
        const auto &r=icon.rect;
        g.drawItem(origin[0]+r.x+.5f*r.w,origin[1]+r.y+.5f*r.h,g.m_previewRotation,.00056f*r.w,&icon.item,0.f);
    }
    g.m_device->SetRenderState(D3DRS_ZENABLE,FALSE);
}
