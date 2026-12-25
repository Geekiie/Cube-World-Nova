// Native items are normal stacks in the active character. Only the host can
// change the issued quantity, while the player owns their bag arrangement.
namespace cube::vigil {
namespace {
bool settle(GameController &g) {
    auto &v=*g.m_world.m_vigil;
    auto &account=v.carried.bag;
    if(!account.account||account.revision==v.settled)return true;
    auto &p=*g.m_player;
    Interaction signedIn;
    if(!wollay::signHomeAction(g,signedIn))return false;
    const std::string key=traveler::key("nova/ranges/1/counter/",signedIn.homeOwner)+"/"+
        std::to_string(account.account);
    BytesIO bytes;bool found=false;
    if(!g.m_charactersDatabase.readOptional(key,bytes,found))return false;
    long long previous=0;
    if(found&&!bytes.take(previous))return false;
    const auto balance=p.m_inventory.m_copperBalance;
    const auto adjusted=balance+account.net-previous;
    if(adjusted<0||adjusted>(std::numeric_limits<int>::max)())return false;
    if(previous!=account.net) {
        p.m_inventory.m_copperBalance=int(adjusted);
        BytesIO paid;paid.write(&account.net,sizeof(account.net));
        if(!g.persistCharacter(g.m_selectedCharacter,&p,false,key,&paid)) {
            p.m_inventory.m_copperBalance=balance;return false;
        }
    }
    v.settled=account.revision;return true;
}
}
void detach(Creature &p) {
    auto clean=[](ItemStack &slot) {
        if(goods::personal(slot.item))slot=ItemStack{};
        else goods::unwork(slot.item);
    };
    auto &inv=p.m_inventory;
    for(auto &tab:inv.m_inventoryTabs)for(auto &slot:tab)clean(slot);
    clean(inv.m_cursor);
    goods::unwork(p.m_entityData.equipment.weaponRight);
    goods::unwork(p.m_entityData.equipment.weaponLeft);
    if(flask(p.m_entityData.actionItem,false)||flask(p.m_entityData.actionItem,true)) {
        p.m_entityData.actionItem=Item{};
        if(p.m_entityData.currentAbility==AbilityDrink)p.m_entityData.currentAbility=AbilityNone;
    }
}
void syncBag(GameController &g) {
    auto &s=*g.m_world.m_vigil;
    auto &inv=g.m_player->m_inventory;
    if(!settle(g)){s.inventoryDirty=true;return;}
    if(inv.m_inventoryTabs.size()<InventoryTabCount)inv.m_inventoryTabs.resize(InventoryTabCount);
    int wanted[goods::Total]={};
    const KeyRing keys(s);
    if((s.carried.finds&bit(31)) || s.carried.shards || s.carried.chests || s.carried.azure || s.carried.finds)
    for(int i=0;i<keys.size;++i)wanted[int(keys.items[i].model)]=int(keys.items[i].count);
    for(int i=goods::Small;i<goods::Total;++i)
        if(!(s.record.gifts&goods::giftBit(i)))wanted[i]=s.carried.bag.quantity[i];
    auto apply=[&](Item &item) {
        if(item.category!=ItemCategoryWeapon)return;
        auto &bag=s.carried.bag;
        int at=smith::find(bag,smith::identity(item));
        if(at>=0)smith::apply(item,bag.work[at]);else goods::unwork(item);
    };
    auto keep=[&](ItemStack &stack) {
        apply(stack.item);
        int n=goods::identify(stack.item);
        if(n==goods::None)return;
        stack.quantity=(std::min)(wanted[n],stack.quantity);
        wanted[n]-=stack.quantity;
        if(!stack.quantity)stack=ItemStack{};
    };
    auto &equipment=g.m_player->m_entityData.equipment;
    apply(equipment.weaponRight);apply(equipment.weaponLeft);
    keep(inv.m_cursor);
    for(auto &tab:inv.m_inventoryTabs)for(auto &slot:tab)keep(slot);
    for(int n=0;n<goods::Total;++n)if(wanted[n]) {
        const auto copy=goods::stack(n);
        auto &tab=inv.m_inventoryTabs[inv.itemTab(copy)];
        auto at=std::find_if(tab.begin(),tab.end(),[&](const ItemStack &x){return x.quantity>0&&x.item==copy;});
        if(at==tab.end())at=std::find_if(tab.begin(),tab.end(),[](const ItemStack &x){return !x.quantity;});
        if(at==tab.end()){tab.emplace_back();at=tab.end()-1;}
        at->item=copy;at->quantity+=wanted[n];
    }
    s.inventoryDirty=false;
    if(g.m_inventoryWidget) {
        g.m_inventoryWidget->updateRows();
        g.m_inventoryWidget->updateScrollButton();
    }
}
bool useSupply(GameController &g,const Item &item) {
    int id=goods::identify(item);
    if(!goods::usable(id)||!g.m_world.m_vigil||!g.m_player)return false;
    auto &e=g.m_player->m_entityData;
    if(e.hp<=0||e.stunTime>0||e.currentAbility==AbilityDrink||e.currentAbility==AbilityEat)return false;
    Interaction use;
    use.type=InteractionUseObject;use.homeRevision=Spend+id;
    use.position={int(e.position[0])/256,int(e.position[1])/256,0};
    auto aim=g.m_cameraMatrix.transformDirection(plasma::Vector<3,float>(0,0,1));
    aim.normalize();
    for(int d=0;d<3;++d)use.item.spirits[0].position[d]=static_cast<signed char>(std::clamp(aim[d],-1.f,1.f)*120);
    use.pickupKey=g.m_world.m_vigil->carried.bag.action;
    if(!wollay::signHomeAction(g,use))return false;
    g.m_player->m_interactions.push_back(use);
    return true;
}
Quote quote(GameController &g,const Item &original,int recipe) {
    const auto &v=*g.m_world.m_vigil;
    return smith::plan(v.carried,v.record,original,recipe);
}
bool temper(GameController &g,const Item &original,const Item &draft,int recipe) {
    if(!g.m_world.m_vigil||!g.m_player)return false;
    auto q=quote(g,original,recipe);if(!q.allowed)return false;
    auto &v=*g.m_world.m_vigil;
    const auto &at=g.m_player->m_entityData.position;
    Interaction order;
    order.type=InteractionUseObject;order.homeRevision=Forge+recipe;
    order.position={int(at[0])/256,int(at[1])/256,0};order.item=draft;
    int index=smith::find(v.carried.bag,smith::identity(original));
    order.pickupKey=index<0?0:v.carried.bag.work[index].order;
    if(!wollay::signHomeAction(g,order))return false;
    g.m_player->m_interactions.push_back(order);return true;
}
bool purchase(GameController &g,Creature &vendor,const Item &item,int cost) {
    int id=goods::identify(item);
    if(!g.m_world.m_vigil||id==goods::None||cost<1||vendor.m_entityData.questZone[2]!=tag(1,FirstNPC+4))return false;
    if(g.m_player->m_inventory.m_copperBalance<cost)return false;
    Interaction order;
    order.type=InteractionUseObject;order.homeRevision=Order+id;
    order.position=vendor.m_entityData.spawnSlot;
    order.pickupKey=g.m_world.m_vigil->carried.bag.revision;
    order.item.modifier=unsigned(cost);
    if(!wollay::signHomeAction(g,order))return false;
    g.m_player->m_interactions.push_back(order);return true;
}
}
