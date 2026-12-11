namespace remedies {
// This optional host record cannot grant a fresh duration by crossing a menu or rejoining.
struct SavedDose { long long expires=0; int kind=-1,signature=0x314d4452; };
static long long actualTime() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
}
static void publish(Creature &who,int k,int left,ServerUpdates &out,bool uncork) {
    Creature::Buff status{};
    status.type=Status;status.strength=float(k);status.sourceId=who.m_id;status.timeRemaining=left;
    who.setBuff(status);
    BuffPacket packet{};packet.targetId=packet.sourceId=who.m_id;packet.buff=status;out.buffs.push_back(packet);
    if(!uncork)return;
    ServerUpdates::SoundPacket cue{};cue.position=who.sightPosition();cue.sound=sound(k);cue.pitch=.94f+.035f*(k%5);
    out.sounds.push_back(cue);
}
static void remember(World &world,Creature &who) {
    SavedDose saved;
    saved.kind=who.m_doseIndex;
    saved.expires=who.m_pendingDoseExpiry;
    const auto key=traveler::key("nova/remedies/v1/",who.m_legacySeal.data());
    if(world.m_database.write(key,reinterpret_cast<const char *>(&saved),sizeof(saved)))
        who.m_pendingDoseExpiry=0;
}
void advance(World &world,Creature &who,int elapsed,ServerUpdates &out) {
    auto &e=who.m_entityData;
    if(e.hostilityType!=HostilityPlayer)return;
    if(who.m_doseMs>0) {
        const auto realLeft=(std::max)(0LL,who.m_doseDeadline-steadyMilliseconds());
        who.m_doseMs=static_cast<int>((std::min)(realLeft,static_cast<long long>((std::max)(0,who.m_doseMs-elapsed))));
    }
    if(e.hp<=0) {who.m_sippingDose=-1;who.m_sippingMs=0;return;}
    {
        // A town smith's temper on worn gear works beside any remedy, on every peer
        // that simulates this traveler, from the same replicated equipment.
        const float rime=smithy::rime(e.equipment),fen=smithy::antidote(e.equipment),hush=smithy::hush(e.equipment);
        if(rime>0 && e.slowedTime>0)e.slowedTime=(std::max)(0,e.slowedTime-int(elapsed*rime+.5f));
        if(fen>0)for(auto &b:who.m_buffs)
            if(b.type==BuffPoisoned && b.timeRemaining>0)b.timeRemaining=(std::max)(0,b.timeRemaining-int(elapsed*fen+.5f));
        if(hush>0 && (e.binaryToggles.sneaking || e.currentAbility==AbilitySneak))
            who.m_stealth=(std::min)(1.f,who.m_stealth+hush*elapsed*.001f);
    }
    // 2.2.223: a cooking pot's meal brings its own share of these effects (CookingMeal.h).
    const unsigned mealFx=cooking::mealRemedy(who);
    if((who.m_doseMs>0 && valid(who.m_doseIndex)) || mealFx) {
        const unsigned fx=(who.m_doseMs>0 && valid(who.m_doseIndex)?doses[who.m_doseIndex].effects:0u)|mealFx;
        const float t=elapsed*.001f;
        const bool moving=e.acceleration.squaredLength()>.01f;
        if(fx&Thaw)e.slowedTime=(std::max)(0,e.slowedTime-elapsed);
        if(fx&Poison)for(auto &b:who.m_buffs)
            if(b.type==BuffPoisoned && b.timeRemaining>0)b.timeRemaining=(std::max)(0,b.timeRemaining-elapsed);
        // Every peer computes concealment from the sneaking toggles, and the host's
        // copy is the one its creatures test, so the brew adds to it everywhere.
        if((fx&Quiet) && (e.binaryToggles.sneaking || e.currentAbility==AbilitySneak))
            who.m_stealth=(std::min)(1.f,who.m_stealth+.05f*t);
        // Guard is applied where block power drains (WorldUpdate).
        if(&who==world.m_localPlayer) {
            if((fx&Rest) && !moving && (e.currentAbility==AbilityNone || e.currentAbility==AbilitySit || e.currentAbility==AbilitySleep))
                e.hp=(std::min)(who.maxHP(),e.hp+who.maxHP()*.01f*t);
            if((fx&Mana) && e.mp<.9f)e.mp=(std::min)(.9f,e.mp+.015f*t);
            if((fx&Breath) && moving)who.m_stamina=(std::min)(1.f,who.m_stamina+.05f*t);
            if((fx&Recovery) && e.revivalPenalty<0)e.revivalPenalty=(std::min)(0.f,e.revivalPenalty+t/60.f);
        }
    }
    if(world.m_client)return;
    const bool canSave=who.m_legacySeal!=traveler::Seal{} && world.m_database.isOpen();
    const int clock=world.getClock();
    // Supply a late observer with the actual remaining interval and no new cork.
    if(who.m_doseMs>0 && valid(who.m_doseIndex) && clock/4000!=(clock-elapsed)/4000)
        publish(who,who.m_doseIndex,who.m_doseMs,out,false);
    const bool checkSave=canSave && clock/600!=(clock-elapsed)/600;
    if(checkSave && who.m_pendingDoseExpiry)remember(world,who);
    if(checkSave && !who.m_doseRestored) {
        const auto key=traveler::key("nova/remedies/v1/",who.m_legacySeal.data());
        BytesIO bytes;bool found=false;
        if(world.m_database.readOptional(key,bytes,found)) {
            who.m_doseRestored=true;
            if(found && bytes.size()==sizeof(SavedDose)) {
                SavedDose saved;bytes.read(&saved,sizeof(saved));
                if(saved.signature==0x314d4452 && valid(saved.kind)) {
                    const long long left=saved.expires-actualTime(),limit=doses[saved.kind].seconds*1000;
                    if(left>0 && left<=limit)publish(who,saved.kind,int(left),out,false);
                }
            }
        }
    }
    const int k=e.currentAbility==AbilityDrink?index(e.actionItem):-1;
    // A brewed potion (patch 748, rows from FirstElixir) leaves no remedy, yet its drink is watched the same way.
    if(k<0 || (doses[k].seconds==0 && k<FirstElixir)){who.m_sippingDose=-1;who.m_sippingMs=0;return;}
    if(who.m_sippingDose!=k || e.timeSinceAbility+150<who.m_lastSipTime) {
        who.m_sippingDose=k;who.m_sippingMs=0;who.m_doseFinished=false;
    }
    who.m_lastSipTime=e.timeSinceAbility;
    who.m_sippingMs=(std::min)(10000,who.m_sippingMs+elapsed);
    const Dose &d=doses[k];
    if(who.m_doseFinished || who.m_sippingMs<d.drinkMs-200 || e.timeSinceAbility<d.drinkMs)return;
    who.m_doseFinished=true;
    if(k>=FirstElixir){elixir::grant(world,who,k-FirstElixir,out);return;} // patch 748 (Elixirs.inl)
    who.m_doseRestored=true;
    who.m_pendingDoseExpiry=actualTime()+d.seconds*1000;
    publish(who,k,d.seconds*1000,out,true);
    // Patch 748: the Mushroom Woods' antidote is an antidote in full: no poison takes hold for three minutes.
    if(k==SporeAntidote)elixir::grant(world,who,elixir::Antidote,out,false);
    if(canSave)remember(world,who);
}
inline bool active(const Creature &who,unsigned effect) {
    if(cooking::mealRemedy(who)&effect)return true; // 2.2.223: or a cooking pot's meal
    return who.m_doseMs>0 && valid(who.m_doseIndex) && (doses[who.m_doseIndex].effects&effect);
}
}
