// An isolated returning character exercises every provision. No production
// world or character is edited, and no UI handler substitutes for the host.
{
    const auto fire=campPad(0);
    auto *owned=sector(w,0,fire.x+4,fire.y);
    log.check(owned&&owned==w.zone(int(camp(0)[0])/256,int(camp(0)[1])/256),
              0,"survey camp in loaded sector");
    auto *probe=player(153,56);
    auto &e=probe->m_entityData;
    Passport issued;
    issued.ashen=1;issued.bag.allotted=1;issued.refill();
    // One complete page of usable stacks will be exhausted by the signed
    // transactions below. Leave all reinforcement and infusion stock intact.
    constexpr int soulFirst=goods::Soul14,soulLast=goods::Soul29;
    constexpr int soulPage=soulFirst*2;
    static_assert(soulPage%32==0 && soulLast==soulFirst+15);
    for(int n=goods::Small;n<goods::Total;++n)
        issued.bag.quantity[n]=(n>=soulFirst&&n<=soulLast)?1:80;
    auto key=traveler::key("nova/ash/2/visitors/",probe->m_legacySeal.data());
    log.check(w.m_database.write(key,reinterpret_cast<const char *>(&issued),sizeof(issued)),1,"restore inventory fixture");
    // Mirror addressed packets only, in send order. Do not consult the host's
    // dirty bits to reconstruct the receiver or acknowledge a missing page.
    std::array<char,sizeof(Supplies)> mirror{};
    auto cursor=out.scarPassages.size();
    struct Pages {
        int sync=0,pack=0,stores=0,missing=0;
        bool valid=true,stone=false,clear=false;
    };
    auto readPages=[&](int ms,bool dropClear=false) {
        step(ms);
        Pages seen;
        auto next=out.scarPassages.end();
        while(cursor<out.scarPassages.size()){--next;++cursor;}
        for(;next!=out.scarPassages.end();++next) {
            if(next->player!=probe->m_id)continue;
            if(next->reply==Receipt+Sync)++seen.sync;
            if(next->reply==Receipt+Pack)++seen.pack;
            if(next->reply!=Receipt+Stores)continue;
            ++seen.stores;
            const int offset=next->layer;
            if(next->worldSeed!=w.getSeed()||offset<0||offset%32||offset>=int(mirror.size())) {
                seen.valid=false;continue;
            }
            char bytes[32];
            std::memcpy(bytes,&next->depth,8);std::memcpy(bytes+8,&next->deepest,8);
            std::memcpy(bytes+16,&next->anchor,8);std::memcpy(bytes+24,&next->discoveries,4);
            std::memcpy(bytes+28,&next->archiveDone,4);
            if(offset==soulPage&&std::all_of(bytes,bytes+32,[](char c){return !c;})) {
                if(dropClear){++seen.missing;continue;}
                seen.clear=true;
            }
            if(offset==(goods::Small*2/32)*32)seen.stone=true;
            std::memcpy(mirror.data()+offset,bytes,(std::min)(32,int(mirror.size())-offset));
        }
        return seen;
    };
    probe->m_awaitingField=true;
    party.push_back(probe);
    const auto hidden=readPages(4500);
    log.check(probe!=w.m_localPlayer&&hidden.sync>0&&!hidden.pack&&!hidden.stores&&
              !v.party.count(probe->m_id),1,"private supplies withheld before field readiness");
    probe->m_awaitingField=false;
    const auto ready=readPages(1000);
    auto &visitor=v.party.at(probe->m_id);
    auto &book=visitor.book;
    auto sameBag=[&]{return !std::memcmp(mirror.data(),&book.bag,mirror.size());};
    log.check(visitor.loaded&&visitor.seal==probe->m_legacySeal&&ready.valid&&ready.pack>0&&
              ready.stone&&sameBag()&&book.bag.quantity[goods::Small]==80&&book.bag.blue==1,
              1,"ready guest receives complete supplies");
    mirror.fill(0);
    const auto repaired=readPages(4500);
    log.check(repaired.valid&&repaired.pack>0&&repaired.stone&&sameBag()&&
              book.bag.action==issued.bag.action,1,"missed supply snapshot restored without interaction");
    for(int n=0;n<goods::Total;++n) {
        auto item=goods::stack(n);
        log.check(goods::identify(item)==n && w.createItemName(item)==goods::book[n].name &&
            item.price()==goods::book[n].price && !ticket(item).valid(),1,"native item identity",n);
    }
    for(int n=0;n<goods::Total;++n)if(goods::usable(n)) {
        e.currentAbility=AbilityNone;e.hp=1;e.mp=n==goods::Ashen||n==goods::Hidden?.05f:1.f;
        e.stunTime=0;e.position=camp(0);
        if(goods::projectile(n))b->m_entityData.position=e.position;
        step(1300);
        const auto action=book.bag.action;
        Interaction q;q.type=InteractionUseObject;q.homeRevision=Spend+n;q.pickupKey=action;
        q.position={int(e.position[0])/256,int(e.position[1])/256,0};
        q.item.spirits[0].position={0,-100,0};
        const int before=book.bag.quantity[n];
        const auto copper=book.bag.net;
        const auto sent=out.scarPassages.size();
        if(n==soulLast)readPages(0);
        const int keep=n==goods::Shiv||n==goods::DivineSpear||n==goods::RitualSpear||n==goods::Fragment;
        interact(w,*probe,q,out,changed);interact(w,*probe,q,out,changed);
        log.check(book.bag.action==action+1&&(n<=goods::Ashen?book.left(n==goods::Ashen)==(n==0?2u:0u):
            book.bag.quantity[n]==before-1+keep),0,"signed use and replay",n);
        const int response=n<=goods::Ashen?Drank:n==goods::Bone||n==goods::Fragment?Travelled:Used;
        int replies=0;
        auto it=out.scarPassages.rbegin();
        for(auto j=sent;j<out.scarPassages.size();++j,++it)
            if(it->player==probe->m_id&&it->reply==Receipt+response&&
               (response==Travelled||it->anchor==n))++replies;
        log.check(replies==1,0,"single supply response",n);
        if(n==soulLast) {
            // Drop only the last debit to this page. The guest still sees the
            // last soul, but the next passive refresh must advertise zero.
            const auto dropped=readPages(0,true);
            const bool stale=before==1&&!book.bag.quantity[n]&&mirror[2*n]==1;
            const auto actionAfterDebit=book.bag.action;
            const auto replayed=readPages(4500);
            log.check(dropped.valid&&dropped.missing==1&&stale&&replayed.valid&&replayed.clear&&
                      book.bag.action==actionAfterDebit&&sameBag(),1,"zeroed supply page clears stale guest copy");
        }
        if(n>=goods::Soul0)log.check(goods::book[n].copper>0&&
            book.bag.net==copper+goods::book[n].copper,0,"single soul credit",n);
        if(n>=goods::Rouge&&n<=goods::PineRot) {
            const auto effect=affinity::attuned(w,*probe,e.equipment.weaponRight);
            using T=affinity::Type;
            const auto type=n==goods::Rouge?T::Bleed:n==goods::PineRot?T::Poison:
                n==goods::PineHuman?T::Dark:n==goods::PinePale?T::Magic:
                n==goods::GoldBundle||n==goods::PineGold?T::Lightning:T::Fire;
            const bool status=type==T::Bleed||type==T::Poison;
            log.check(visitor.coating==n&&visitor.boost[n]>0&&
                (status?(effect.status==type&&effect.buildup>0):
                        (effect.element==type&&effect.scale>1&&effect.share>0)),0,"active coating",n);
        }
        if(n==goods::BlackPellet||n==goods::BluePellet||n==goods::YellowPellet||n==goods::RedPellet) {
            using T=affinity::Type;
            const auto kind=n==goods::BlackPellet?T::Dark:n==goods::BluePellet?T::Magic:
                            n==goods::YellowPellet?T::Lightning:T::Fire;
            for(const auto t:{T::Dark,T::Magic,T::Lightning,T::Fire})
                log.check((affinity::received(w,*probe,t)<1.f)==(t==kind),0,"single elemental ward",n);
        }
        if(n==goods::Ember)log.check(affinity::received(w,*probe,affinity::Type::Standard)<1.f,
                                     0,"ember protection");
        if(goods::projectile(n)) {
            auto flight=[&]{
                return std::count_if(v.shots.begin(),v.shots.end(),[&](const Flight &f){
                    return f.owner==probe->m_id&&f.kind==n;
                });
            };
            const bool fired=flight()==1;
            log.check(fired,0,"projectile launched",n);
            const auto particles=out.particles.size();
            const auto announced=out.scarPassages.size();
            const auto serial=v.nextShot;
            const auto sounds=out.sounds.size();
            step(2100);
            log.check(fired&&flight()==0&&out.particles.size()>particles,0,"projectile resolved",n);
            // The host sends a single sound for each end of the flight,
            // independent of witnesses, hit count and spear pulses.
            bool audible=out.sounds.size()==sounds+2;
            if(audible) {
                const auto &impact=out.sounds.back(),&release=*std::next(out.sounds.rbegin());
                audible=release.volume>0 && release.pitch>0 && impact.volume>0 && impact.pitch>0;
                if(n==goods::Bomb)audible&=release.sound==SoundFireball && impact.sound==SoundFireHit;
            }
            log.check(audible,0,"one release and one impact sound",n);
            auto signalled=[&](long long who) {
                int count=0,stop=0;bool ordered=true;
                auto msg=out.scarPassages.rbegin();
                for(auto k=announced;k<out.scarPassages.size();++k,++msg) {
                    if(msg->reply!=Receipt+Changed||msg->player!=who||msg->anchor!=probe->m_id||
                       msg->layer!=-n||msg->discoveries!=serial)continue;
                    if(msg->depth>0)++count;
                    else {++stop;if(count)ordered=false;}
                }
                return ordered&&count>0&&stop==1;
            };
            log.check(signalled(probe->m_id)&&signalled(b->m_id),0,"owner and witness flight",n);
        }
        if(n==goods::DivineSpear)step(20500);
        if(n==goods::Skull)log.check(v.lures.count(probe->m_id)==1,0,"skull creates finite lure");
        if(n==goods::Coin||n==goods::GoldCoin)log.check(discovery(w,probe)>0,0,"discovery boost",n);
    }
    act(probe,1,Andre,0,Smith);
    auto make=[&](Item &item,int recipe) {
        const auto q=smith::plan(book,r,item,recipe);
        const int cost=goods::identify(q.cost);
        if(!q.allowed||cost==goods::None){log.check(false,1,"unavailable forge operation",recipe);return;}
        Interaction order;
        order.type=InteractionUseObject;order.position={int(e.position[0])/256,int(e.position[1])/256,0};
        order.homeRevision=Forge+recipe;order.item=q.base;
        int idx=smith::find(book.bag,smith::identity(item));
        order.pickupKey=idx<0?0:book.bag.work[idx].order;
        for(int j=0;j<q.cubes;++j) {
            auto &p=order.item.spirits[order.item.spiritCount++];
            p.position[0]=static_cast<signed char>(order.item.spiritCount);
            p.material=ItemMaterialIron;p.level=q.paint[j];
        }
        int before=book.bag.quantity[cost];
        interact(w,*probe,order,out,changed);interact(w,*probe,order,out,changed);
        idx=smith::find(book.bag,smith::identity(item));
        log.check(idx>=0&&book.bag.quantity[cost]==before-q.price,1,"host charges material once",recipe);
        if(idx<0)return;
        const auto &work=book.bag.work[idx];
        const auto original=item;
        smith::apply(item,work);
        auto stripped=item;goods::unwork(stripped);
        auto base=original;goods::unwork(base);
        log.check(stripped==base&&item.spiritCount==work.rank*2+int(bool(work.gem))*2,1,"ordinary weapon restored",recipe);
        if(recipe)log.check(work.gem==(recipe==16?0:cost),1,"single gem replacement",recipe);
        const auto finish=goods::finish(item);
        const auto label=w.createItemName(item);
        log.check(finish.rank==work.rank&&finish.gem==work.gem&&
                  label.find(L" +"+std::to_wstring(work.rank))!=std::wstring::npos&&
                  w.createItemName(stripped)==w.createItemName(base),1,"weapon name and finish",recipe);
        const auto ch=affinity::attuned(w,*probe,item);
        log.check(ch.scale>0.f&&ch.share>=0.f&&ch.share<=1.f,1,"applied weapon channel",recipe);
        if(!work.gem)log.check(std::abs(ch.scale-(1.f+work.rank*(work.tier?.1f:.05f)))<.0001f,
                               1,"rank attack multiplier",work.rank);
    };
    for(int tier=0;tier<3;++tier) {
        auto &item=e.equipment.weaponRight;
        item=Item{};item.category=ItemCategoryWeapon;item.id=WeaponSword;
        item.modifier=532+tier;item.rarity=static_cast<unsigned char>(2+tier);
        for(int rank=0;rank<(tier?5:10);++rank)make(item,0);
        log.check(!smith::plan(book,r,item,0).allowed,1,"enforced reinforcement cap",tier);
        if(!tier)for(int recipe=1;recipe<Recipes;++recipe) {
            if(recipe>=4&&recipe<=15)log.check(!smith::plan(book,Record{},item,recipe).allowed,1,"missing coal refused",recipe);
            make(item,recipe);
        }
    }
    const auto held=book;
    v.party.erase(probe->m_id);step(500);
    const auto &back=v.party.at(probe->m_id).book;
    log.check(!std::memcmp(&held.bag,&back.bag,sizeof(Supplies)),1,"supplies and ranks survive rejoin");
}
