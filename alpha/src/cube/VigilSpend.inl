// This branch runs only on the host after verifying the player, signed
// visitor record, current district and life state. There is no ally target.
if(q.homeRevision==Drink||(q.homeRevision>=Spend&&q.homeRevision<Spend+goods::Total)) {
    auto &body=p.m_entityData;
    const int n=q.homeRevision==Drink?int(goods::Cordial):q.homeRevision-Spend;
    if(q.type!=InteractionUseObject||s->drinking>0||body.stunTime>0||
       body.currentAbility==AbilityEat||body.currentAbility==AbilityDrink||
       !goods::usable(n)||(q.homeRevision!=Drink&&q.pickupKey!=b.bag.action))return;
    const bool blue=n==goods::Azure;
    const bool flask=blue||n==goods::Cordial;
    const bool spear=n==goods::DivineSpear||n==goods::RitualSpear;
    const bool bone=n==goods::Bone||n==goods::Fragment;
    if(!flask&&!b.bag.quantity[n])return;
    if(flask) {
        if(!(b.finds&bit(31)))return;
        if(!b.left(blue)){tell(Dry);return;}
        if(blue?body.mp>=.999f:body.hp>=p.maxHP()){tell(Sated,n);return;}
        if(blue)--b.bag.blue;else --b.charges;
    } else {
        if(bone&&!lit(r,b.checkpoint)){tell(Rejected);return;}
        if((bone&&fighting(w,i,b.checkpoint%Count))||(spear&&s->boost[goods::DivineSpear])||
            (n==goods::Shiv&&body.mp<.09f)||(n==goods::Ember&&s->ember)||
            (n==goods::Hidden&&body.mp>=.999f)){tell(Rejected);return;}
        if(n>=goods::Rouge&&n<=goods::PineRot) {
            const int index=smith::find(b.bag,smith::identity(body.equipment.weaponRight));
            const int gem=index<0?0:b.bag.work[index].gem;
            if((gem>goods::Sharp&&gem!=goods::HollowGem)||gem==goods::Fire){tell(Rejected);return;}
        }
        if(!spear&&n!=goods::Shiv&&n!=goods::Fragment)--b.bag.quantity[n];
        if(n>=goods::Soul0) {
            if(!b.bag.account)b.bag.account=std::random_device{}()|1u;
            ++b.bag.revision;b.bag.net+=goods::book[n].copper;
        }
    }
    ++b.bag.action;
    if(!commit(w,r,s,&b)){tell(Failed);return;}
    s->drinking=flask?1250:n==goods::Knife||n==goods::Shiv||n==goods::ToxicKnife?380:775;
    if(bone) {
        const int home=int(b.checkpoint);
        move(w,p,out,arrival(home),home%Count,Travelled);return;
    }
    if(flask) {
        shine(out,body.position,blue?0x55cfff:0xffac32,.13f,12,1.4f);
        tell(Drank,n);return;
    }
    // Only committed uses reach here. Native drinking, travel and projectile
    // release have their own clocks. Put the remaining cues in the same host
    // update as the effect, so nearby players hear it once even on a bag resync.
    if(!goods::projectile(n)) {
        auto cue=[&](SoundId sound,float pitch=1.f){playAt(out,body.position,sound,pitch);};
        switch(n) {
        case goods::Ember:cue(SoundFireHit,.85f);break;
        case goods::Branch:cue(SoundSwirl,1.18f);break;
        case goods::Prism:cue(SoundMagic02,1.4f);break;
        case goods::Purge:cue(SoundDisenchant2);break;
        case goods::Repair:cue(SoundCraftProc);break;
        case goods::CoalBundle:case goods::PineFire:cue(SoundFireTrap,1.18f);break;
        case goods::GoldBundle:case goods::PineGold:cue(SoundCharge2,1.2f);break;
        case goods::Rouge:case goods::PineRot:cue(SoundBlade1,.8f);break;
        case goods::PineHuman:case goods::PinePale:cue(SoundChannel2);break;
        case goods::Coin:case goods::GoldCoin:cue(SoundDropCoin,n==goods::Coin?.92f:1.1f);break;
        case goods::Brew:case goods::Divine:case goods::Hidden:cue(SoundDrink2);break;
        default:
            // Nova shares the consumption sound across food and potions.
            // Pitch it down for the remaining provisions (moss, pellets, fruit).
            if(n>=goods::Soul0)cue(SoundAbsorb);
            else cue(SoundDrink2,.86f);
            break;
        }
    }
    using T=affinity::Type;
    switch(n) {
    case goods::Divine:affinity::cleanse(w,p,T::Count);break;
    case goods::Purge:affinity::cleanse(w,p,T::Curse);break;
    case goods::BloodMoss:affinity::cleanse(w,p,T::Bleed);break;
    case goods::Bloom:affinity::cleanse(w,p,T::Toxic);[[fallthrough]];
    case goods::Purple:affinity::cleanse(w,p,T::Poison);break;
    case goods::Rime:affinity::cleanse(w,p,T::Frost);break;
    case goods::Ember:s->ember=1;break;
    case goods::Dung:case goods::Stalk:affinity::afflicted(w,p,T::Toxic,35.f);break;
    case goods::DivineSpear:case goods::RitualSpear:s->boost[goods::DivineSpear]=20000;break;
    case goods::Coin:case goods::GoldCoin:
        s->boost[goods::Coin]=s->boost[goods::GoldCoin]=0;
        s->boost[n]=60000;break;
    case goods::BlackPellet:case goods::BluePellet:case goods::YellowPellet:case goods::RedPellet:
        for(int j:{goods::BlackPellet,goods::BluePellet,goods::YellowPellet,goods::RedPellet})s->boost[j]=0;
        s->boost[n]=120000;break;
    case goods::Fruit:s->boost[n]=120000;break;
    case goods::Brew:s->boost[n]=60000;break;
    }
    if(n>=goods::Rouge&&n<=goods::PineRot) {
        s->coating=n;s->boost[n]=(n==goods::GoldBundle||n==goods::CoalBundle)?10000:60000;
    }
    if(goods::projectile(n)||n==goods::Prism)launch(w,p,q,n);
    else shine(out,body.position,goods::book[n].color,.12f,10,1.f);
    if(goods::projectile(n))for(const auto &other:v.party) {
        if(other.first==p.m_id)continue;
        auto *witness=w.creatureByID(other.first);
        if(!witness||distance2(body.position,witness->m_entityData.position)>80*80)continue;
        ServerUpdates::ScarPassage toss{};
        toss.player=other.first;toss.worldSeed=w.getSeed();toss.reply=Receipt+Changed;
        toss.layer=n;toss.anchor=p.m_id;out.scarPassages.push_back(toss);
    }
    tell(Used,n);return;
}
