// Included inside cube::vigil, after the host's motion implementation.
namespace affinity {
namespace {
constexpr bool status(Type t){return t>=Type::Bleed && t<Type::Count;}
constexpr int slotOf(Type t){return int(t)-int(Type::Bleed);}

// A consumable is resolved directly by the host in the same call stack as
// its impact. Do not trust a client flag or expand the native hit packet.
struct Delivery {
    World &world;
    Creature &source,&victim;
    Channel channel;
};
thread_local const Delivery *delivery=nullptr;

const Item &weapon(const Creature &c,int ability) {
    const auto &e=c.m_entityData.equipment;
    // Match the striking end of the native swing, including alternating
    // backhands, the shield follow-up and the second bracelet cast.
    switch(ability) {
    case AbilityLeftSlash:case AbilityLeftStab:case AbilityLeftSweep:
    case AbilityLeftDaggerPierce:case Ability4:case AbilityShieldAttack:
    case AbilityBlockStrike:case AbilityFirebolt:case AbilityWaterDrop:
        if(e.weaponLeft.category==ItemCategoryWeapon)return e.weaponLeft;
        break;
    case AbilityShoot:
        if(e.weaponLeft.category==ItemCategoryWeapon &&
           (e.weaponLeft.id==WeaponBow || e.weaponLeft.id==WeaponCrossbow) &&
           e.weaponRight.id!=WeaponBow && e.weaponRight.id!=WeaponCrossbow)return e.weaponLeft;
        break;
    }
    return e.weaponRight.category==ItemCategoryWeapon?e.weaponRight:e.weaponLeft;
}
bool chilled(World &w,Creature &c) {
    const auto &map=w.m_vigil->ailments;
    const auto it=map.find(c.m_id);
    return it!=map.end() && it->second.effects[slotOf(Type::Frost)].active>0;
}
float defense(World &w,Creature &c,Type type) {
    const float f=received(w,c,type);
    return std::isfinite(f)?std::clamp(f,0.f,3.f):1.f;
}
int threshold(const Creature &target,Type type) {
    if(!status(type))return 0;
    const auto &e=target.m_entityData;
    if(e.hostilityType==HostilityPlayer || e.hostilityType==HostilityPet)return 100;
    if(!foe(e.questZone[2]))return 0;
    if(type==Type::Sleep && kind(e.questZone[2])==48)return 100;
    return profile(kind(e.questZone[2]),e.speechExpression).onset(type);
}
void dose(World &w,Creature &c,Type type,float amount,long long source) {
    if(!w.m_vigil || w.m_client || !(amount>0.f) || !std::isfinite(amount) ||
       c.m_entityData.hp<=0.f || !threshold(c,type))return;
    if((type==Type::Poison || type==Type::Toxic) && venom::immune(c))return;
    if(type==Type::Frost && elixir::active(c,elixir::Frostward))return;
    if(c.m_entityData.hostilityType==HostilityPlayer)amount*=defense(w,c,type);
    if(!(amount>0.f))return;
    auto &entry=w.m_vigil->ailments[c.m_id].effects[slotOf(type)];
    if(entry.active>0)return;
    entry.amount=(std::min)(entry.amount+amount,10000.f);
    entry.source=source;entry.hold=2900;
}
fight::Vec hue(Type type) {
    switch(type) {
    case Type::Bleed:return {.92f,.065f,.03f};
    case Type::Frost:return {.35f,.84f,1.f};
    case Type::Poison:return {.45f,.9f,.12f};
    case Type::Toxic:return {.78f,.24f,.91f};
    case Type::Curse:return {.23f,.11f,.37f};
    default:return {.64f,.65f,.92f};
    }
}
}

// A fully physical strike continues to use native item differentiation.
// Nova's staves and wands are foci even when they bear no infused blocks.
static Type impactType(const Creature &c,const Item &item) {
    if(item.category!=ItemCategoryWeapon)return Type::Standard;
    switch(item.id) {
    case WeaponMace:case WeaponGreatmace:case WeaponFist:case WeaponShield:return Type::Strike;
    case WeaponAxe:case WeaponGreataxe:case WeaponBoomerang:return Type::Slash;
    case WeaponDagger:case WeaponPitchfork:case WeaponIronPickaxe:case WeaponBow:
    case WeaponCrossbow:case WeaponArrow:return Type::Thrust;
    case WeaponTorch:return Type::Fire;
    case WeaponStaff:case WeaponWand:case WeaponBracelet:
        return c.m_entityData.classType==ClassMage && c.m_entityData.specialization==SpecializationFire?
               Type::Fire:Type::Magic;
    default:return Type::Standard;
    }
}
Type native(const Creature &c) {
    return impactType(c,weapon(c,c.m_entityData.currentAbility));
}
bool acceptsVenom(const Creature &victim,const Creature *source) {
    const auto &e=victim.m_entityData;
    const int t=e.questZone[2];
    if(!foe(t))return true;
    // Nova also uses the native poison tick for the mage's burning talent.
    if(source && source->m_entityData.classType==ClassMage && native(*source)==Type::Fire)
        return reduction(kind(t),e.speechExpression,Type::Fire)<100.f;
    return profile(kind(t),e.speechExpression).poison>0;
}
Channel outgoing(World &w,Creature &target,Creature *a,float &damage) {
    if(!a || !(damage>0.f))return {};
    const auto &e=target.m_entityData;
    const int k=kind(e.questZone[2]),stage=e.speechExpression;
    if(k<0)return {};
    const bool special=delivery && &delivery->world==&w && &delivery->source==a && &delivery->victim==&target;
    const bool traveler=a->m_entityData.hostilityType==HostilityPlayer;
    const auto *origin=Origin::get(*a,target);
    const auto &item=weapon(*a,origin && origin->ability>AbilityNone?
                            origin->ability:int(a->m_entityData.currentAbility));
    const auto input=special?delivery->channel:traveler?attuned(w,*a,item):Channel{};
    const Type base=special?Type::Standard:impactType(*a,item);
    float natural=multiplier(k,stage,base);
    // Native magic includes a physical focus impact. A pure flame bomb
    // receives none of this protection against a completely immune foe.
    if(base==Type::Magic || base==Type::Fire)natural=.30f+.70f*natural;
    const float share=std::clamp(input.share,0.f,1.f);
    const float element=multiplier(k,stage,input.element);
    if(chilled(w,target)) {
        if((base==Type::Fire && share<1.f) || (input.element==Type::Fire && share>0.f))
            cleanse(w,target,Type::Frost);
        else damage*=1.07f;
    }
    damage*=std::clamp(input.scale,0.f,8.f)*(natural+(element-natural)*share);
    if(!std::isfinite(damage))damage=0.f;
    return input;
}
void landed(World &w,Creature &target,Creature *a,Channel ch) {
    if(ch.status!=Type::Sleep && kind(target.m_entityData.questZone[2])==48)
        cleanse(w,target,Type::Sleep);
    if(!a || !status(ch.status) || !(ch.buildup>0.f))return;
    auto *owner=contributor(w,target,a);
    if(owner)dose(w,target,ch.status,ch.buildup,owner->m_id);
}
void incoming(World &w,Creature &victim,Creature &actor,float &damage) {
    using namespace fight;
    const auto &e=actor.m_entityData;
    const int k=kind(e.questZone[2]);
    if(k<0 || victim.m_entityData.hostilityType!=HostilityPlayer || damage<=0.f)return;
    const auto *origin=Origin::get(actor,victim);
    const int m=origin && origin->motion>=0?origin->motion:e.xp;
    Type type=Type::Standard;
    if(m==Lightning || m==Fork || (k==14 && (m==Rush || m==Crush)) ||
       ((k==19 && e.speechExpression>=2) || k==190))type=Type::Lightning;
    else if(m==fight::Flame || m==Cinders || m==Ashfall || (k==8 && m==Hammerfall) ||
            (k==25 && e.speechExpression>1) || k==105 || k==100)type=Type::Fire;
    else if(m==Eclipse || (k==28 && m==Lance) || (k==10 && m==Fog) ||
            k==88 || k==184 || k==49)type=Type::Dark;
    else if(m==Hex || m==Hail || m==Torrent || m==fight::Shards || m==Rime || m==Sigils ||
            m==Lance || m==Halo || m==Choir)type=Type::Magic;
    else if(m==Pierce || m==Arrow || m==Draw || m==Volley || m==Bite)type=Type::Thrust;
    else if(m==Slash || m==Backcut || m==Hook || m==Talons || m==Flail)type=Type::Slash;
    else if(m==Crush || m==Sunder || m==Hammerfall || m==Kick || m==Uppercut)type=Type::Strike;
    // A Duel Charm strips the attacker's weapon coating. A physical
    // swing keeps its native impact, while a spell keeps its element.
    const bool stripped=w.m_vigil->dispel.count(actor.m_id)!=0;
    if(stripped && !spell(Move(m))) {
        if(type>=Type::Magic)type=Type::Standard;
        if(e.speechExpression>1 || k>=FirstInvader)damage*=.85f;
    }
    if(chilled(w,victim)) {
        if(type==Type::Fire)cleanse(w,victim,Type::Frost);
        else damage*=1.07f;
    }
    damage*=defense(w,victim,type);
    if(!(damage>0.f) || stripped)return;
    if(k==2 || k==23 || k==60 || k==103 || k==104 || k==107 ||
       (k==16 && (m==Fog || m==Torrent)))afflicted(w,victim,Type::Frost,m==Torrent || m==Rime?55.f:24.f);
    if(k==63 || k==72 || k==73 || k==74 || k==77 || k==98 || k==158)
        afflicted(w,victim,Type::Poison,m==Fog?52.f:36.f);
    if(k==25 || k==175 || k==117)if(m==Fog || m==Siphon || m==Torrent)
        afflicted(w,victim,Type::Toxic,47.f);
    if(k==76 || (k==7 && m==Fog) || (k==5 && m==Eclipse) || (k==88 && m==Fog))
        afflicted(w,victim,Type::Curse,44.f);
    if(k==54 || k==79 || k==80 || k==81 || k==93 || k==94 || k==108 ||
       k==116 || k==144 || k==145 || k==147 || k==182 || (k==23 && m==Hook))
        afflicted(w,victim,Type::Bleed,36.f);
}
void afflicted(World &w,Creature &target,Type type,float amount) {
    dose(w,target,type,amount,0);
}
void cleanse(World &w,Creature &target,Type type) {
    if(!w.m_vigil || w.m_client)return;
    if(type==Type::Count || type==Type::Poison)venom::drop(target);
    auto &entries=w.m_vigil->ailments;
    if(type==Type::Count){entries.erase(target.m_id);return;}
    auto it=entries.find(target.m_id);
    if(it!=entries.end() && status(type))it->second.effects[slotOf(type)]={};
}
bool cast(World &w,Creature &source,Creature &target,Channel ch,float raw,ServerUpdates &out,
          std::set<Zone *> &zones) {
    if(!active(w) || w.m_client || !foe(target.m_entityData.questZone[2]) ||
       !std::isfinite(raw) || source.m_entityData.hp<=0.f || target.m_entityData.hp<=0.f ||
       !w.isHostile(&source,&target) || wound(w,target,&source,1.f)<=0.f ||
       (!w.inRange(source.m_entityData.position,target.m_entityData.position,true,68.f) &&
        !head::visible(w,target,source.sightPosition(),68.f)))return false;
    if(raw<=0.f) {
        if(!threshold(target,ch.status) || !(ch.buildup>0.f))return false;
        landed(w,target,&source,ch);
        return true;
    }
    const Delivery local{w,source,target,ch};
    struct Restore {const Delivery *p;~Restore(){delivery=p;}} restore{delivery};
    delivery=&local;
    const auto before=out.hits.size();
    HitPacket h;
    h.attackerId=source.m_id;h.targetId=target.m_id;
    h.position=target.m_entityData.position;h.damage=raw;
    if(target.isBlocking() && cube::foe::shieldCovers(target,source))
        h.hitType=HitTypeBlock;
    w.applyHit(h,&out,&zones);
    return out.hits.size()>before;
}
void update(World &w,int ms,ServerUpdates &out,std::set<Zone *> &zones) {
    if(!active(w) || w.m_client || ms<=0)return;
    auto &map=w.m_vigil->ailments;
    // applyHit can finish a fight and erase statuses. Collect damage
    // only after deciding each status, then deliver outside the iterator.
    std::vector<HitPacket> pulses;
    for(auto it=map.begin();it!=map.end();) {
        auto *c=w.creatureByID(it->first);
        if(!c || c->m_entityData.hp<=0.f || c->m_awaitingField || concealed(*c)) {
            it=map.erase(it);continue;
        }
        auto &e=c->m_entityData;
        bool live=false;
        for(int i=0;i<int(it->second.effects.size());++i) {
            auto &v=it->second.effects[i];
            if(!v.active && v.amount<=0.f)continue;
            const Type type=Type(i+int(Type::Bleed));
            const int limit=threshold(*c,type);
            auto *source=v.source?w.creatureByID(v.source):nullptr;
            if(!limit || (v.source && (!source || !contributor(w,*c,source))) ||
               ((type==Type::Poison || type==Type::Toxic) && venom::immune(*c)) ||
               (type==Type::Frost && elixir::active(*c,elixir::Frostward))) {
                v={};continue;
            }
            float share=0.f;
            if(!v.active && v.amount>=limit) {
                v.amount=0;v.hold=0;
                v.active=type==Type::Poison?18000:type==Type::Toxic?11000:type==Type::Frost?6400:
                         type==Type::Sleep?12000:950;
                v.next=0;
                const auto color=hue(type);
                fight::mote(out,e.position,color,.115f,12,.88f,2.1f);
                if(type==Type::Bleed)share=.092f;
                if(type==Type::Curse)share=.32f;
                if(type==Type::Frost) {
                    share=.058f;
                    if(e.hostilityType==HostilityPlayer)tell::afflict(w,*c,tell::StatusSlow,1200,&out);
                }
                if(type==Type::Sleep)tell::afflict(w,*c,tell::StatusBlind,940,&out);
            }
            if(v.active>0) {
                v.next-=ms;
                if((type==Type::Poison || type==Type::Toxic) && v.next<=0) {
                    share=type==Type::Poison?.006f:.015f;
                    v.next=1000;
                    fight::mote(out,e.position,hue(type),.075f,3,.43f,1.f);
                }
                v.active=(std::max)(0,v.active-ms);
                if(!v.active)v={};
            } else if(v.hold>0)v.hold-=ms;
            else v.amount=(std::max)(0.f,v.amount-ms*.004f);
            live|=v.active>0 || v.amount>0.f;
            if(share>0.f) {
                HitPacket pulse;
                pulse.targetId=c->m_id;pulse.attackerId=source?source->m_id:0;
                pulse.damage=c->maxHP()*share;pulse.position=e.position;
                pulse.actionLockTime=venom::TickMark;
                pulses.push_back(pulse);
            }
        }
        if(!live)it=map.erase(it);else ++it;
    }
    for(auto &h:pulses) {
        // An earlier pulse this frame may have killed or removed this
        // patient. applyHit publishes the local loss or routes the remote
        // request, never both. Drop the old dose before a same-id revival.
        auto *patient=w.creatureByID(h.targetId);
        if(patient && !patient->m_awaitingField && patient->m_entityData.hp>0.f) {
            w.applyHit(h,&out,&zones);
            patient=w.creatureByID(h.targetId);
        }
        if(!patient || patient->m_awaitingField || patient->m_entityData.hp<=0.f)
            map.erase(h.targetId);
    }
}
} // namespace affinity
