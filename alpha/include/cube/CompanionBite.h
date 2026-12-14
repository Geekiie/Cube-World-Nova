#pragma once
#include "cube/WildCompanion.h"
#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include "cube/ServerUpdates.h"
#include "cube/TravelerIdentity.h"
#include "cube/Interaction.h"
#include <random>

namespace cube::companion_bite {
constexpr int Delivery=0x50425401, Received=0x50425402;

inline bool offering(const Creature &animal,const Creature &person) {
    const auto &a=animal.m_entityData;
    const auto &p=person.m_entityData;
    return a.hp>0 && !a.ownerId && a.hostilityType!=HostilityPlayer &&
           p.hostilityType==HostilityPlayer && p.hp>0 && p.currentAbility==AbilityOfferPetFood &&
           wollay::acceptsPetFood(a,p.equipment.pet);
}
inline bool inReach(World &w,Creature &animal,Creature &person) {
    if(!offering(animal,person))return false;
    const auto &a=animal.m_entityData;const auto &p=person.m_entityData;
    const float range=(std::clamp)(2.f*a.appearance.size[0]+p.appearance.size[0],1.f,7.f);
    return plasma::Vector<3,float>(a.position-p.position).squaredLength()<=range*range &&
           w.interactionLine(animal.sightPosition(),person.sightPosition(),range+1.f);
}
inline int nextBite(Creature &animal,const Creature &person) {
    const auto *b=animal.findBuff(BuffTameness);
    if(!b || b->sourceId!=person.m_id || b->timeRemaining<=0 || !(b->strength>0.f && b->strength<=1.f))return 1;
    return (std::clamp)(int(b->strength*5.f+.5f)+1,1,5);
}
inline bool registered(const World &w,const Creature &p) {
    return w.m_livingGeography && w.m_marketTerritories>=7 && p.m_legacySeal!=traveler::Seal{};
}
// Padding is absent from the signature. Each field that distinguishes an offered item participates.
inline unsigned foodKey(const Item &food) {
    if(food.category!=ItemCategoryPetFood || food.spiritCount<0 || food.spiritCount>Item::SpiritCapacity)return 0;
    unsigned h=2166136261u;
    const auto mix=[&](unsigned value){h=(h^value)*16777619u;};
    mix(food.id);mix(food.modifier);mix(food.flags);mix(food.formulaCategory);mix(food.rarity);
    mix(food.material);mix(food.level);mix(food.spiritCount);
    for(int i=0;i<food.spiritCount;++i) {
        const auto &s=food.spirits[i];mix(s.material);mix(s.level);
        for(int axis=0;axis<3;++axis)mix(s.position[axis]);
    }
    return h?h:1;
}
struct Gift {
    long long book=0,animal=0;
    unsigned number=0,food=0;
    int race=-1,level=0,xp=0,pending=0;
    bool valid() const {return book>0 && number && food && race>=0 && race<=255 &&
        level>0 && level<=32767 && xp>=0 && (pending==0 || pending==1);}
};
inline std::string ownerKey(const Creature &p) {return traveler::key("nova/companion/v1/",p.m_legacySeal.data());}
inline bool read(World &w,const Creature &p,Gift &entry,bool &found) {
    const auto path=ownerKey(p);BytesIO b;
    return !path.empty() && w.m_database.readOptional(path,b,found) &&
           (!found || (b.size()==sizeof(entry) && b.take(entry) && entry.valid()));
}
inline bool store(World &w,const Creature &p,const Gift &entry) {
    return w.m_database.write(ownerKey(p),reinterpret_cast<const char*>(&entry),sizeof(entry));
}
inline void send(World &w,const Creature &p,const Gift &entry,ServerUpdates &out) {
    ServerUpdates::ScarPassage e{};e.player=p.m_id;e.worldSeed=w.getSeed();e.reply=Delivery;e.anchor=entry.animal;
    e.deepest=entry.book;e.discoveries=entry.number;e.depth=entry.food;
    e.archiveDone=entry.race;e.layer=entry.level;e.move=entry.xp;out.scarPassages.push_back(e);
}
inline void remind(World &w,const Creature &p,ServerUpdates &out) {
    Gift entry;bool found=false;
    if(registered(w,p) && read(w,p,entry,found) && found && entry.pending)send(w,p,entry,out);
}
inline bool promise(World &w,const Creature &p,const Creature &animal,ServerUpdates &out) {
    Gift entry;bool found=false;
    if(!read(w,p,entry,found))return false;
    if(found && entry.pending){send(w,p,entry,out);return false;}
    if(!found) {
        try {std::random_device draw;entry.book=(static_cast<long long>(draw()&0x7fffffffu)<<32)|unsigned(draw());}
        catch(...){return false;}
    }
    if(entry.number==0xffffffffu)return false;
    ++entry.number;entry.pending=1;entry.animal=animal.m_id;entry.food=foodKey(p.m_entityData.equipment.pet);
    entry.race=animal.m_entityData.race;entry.level=(std::min)(animal.m_entityData.level,p.m_entityData.level);
    entry.xp=animal.m_entityData.xp;
    if(!entry.valid() || !store(w,p,entry))return false;
    send(w,p,entry,out);return true;
}
inline Interaction receipt(const Gift &g) {
    Interaction a;a.type=InteractionTalk;a.homeRevision=Received;a.pickupKey=g.number;
    a.item.modifier=unsigned(g.book);a.position[0]=int(g.book>>32);return a;
}
inline void acceptReceipt(World &w,const Creature &p,const Interaction &a) {
    if(!registered(w,p) || p.m_entityData.hostilityType!=HostilityPlayer ||
       std::memcmp(a.homeOwner,p.m_legacySeal.data(),16) || a.position[0]<0)return;
    Gift g;bool found=false;
    if(!read(w,p,g,found) || !found || !g.pending || g.number!=a.pickupKey ||
       g.book!=((static_cast<long long>(a.position[0])<<32)|a.item.modifier))return;
    g.pending=0;store(w,p,g);
}
inline Gift unpack(const ServerUpdates::ScarPassage &e) {
    if(e.reply!=Delivery || e.depth<=0 || e.depth>0xffffffffLL)return {};
    return {e.deepest,e.anchor,e.discoveries,unsigned(e.depth),e.archiveDone,e.layer,e.move,1};
}
// The exchange and its receipt share the character's save transaction. If the player put
// the food away during the crossing, its own pocket holds the pet. Other equipment stays put.
template<class Save>
bool receive(Database &db,Creature &p,const Gift &g,Save save,bool &equipped) {
    equipped=false;
    const auto owner=ownerKey(p);if(owner.empty() || !g.valid() || !g.pending)return false;
    const auto key=owner+"/received/"+std::to_string(g.book);
    BytesIO b;bool found=false;unsigned last=0;
    if(!db.readOptional(key,b,found) || (found && (b.size()!=sizeof(last) || !b.take(last))))return false;
    if(last>=g.number)return true;
    auto matches=[&](const Item &i){return i.id==g.race && foodKey(i)==g.food;};
    Item pet;pet.category=ItemCategoryPet;pet.id=static_cast<unsigned char>(g.race);
    pet.level=short(g.level);pet.modifier=unsigned(g.xp);
    BytesIO next;next.write(&g.number,sizeof(g.number));
    Item *slot=nullptr;
    if(matches(p.m_entityData.equipment.pet))slot=&p.m_entityData.equipment.pet;
    else for(auto &tab:p.m_inventory.m_inventoryTabs) {
        for(auto &stack:tab) {
            if(stack.quantity<=0 || !matches(stack.item))continue;
            glade::carryBond(pet,stack.item);
            if(stack.quantity==1){slot=&stack.item;break;}
            // Older saves can have several treats in one pocket. Add may resize this tab.
            auto original=p.m_inventory.m_inventoryTabs;
            --stack.quantity;p.m_inventory.add(pet);
            if(save(key,next))return true;
            p.m_inventory.m_inventoryTabs.swap(original);return false;
        }
        if(slot)break;
    }
    if(!slot)return false;
    const auto old=*slot;glade::carryBond(pet,old);*slot=pet;
    const auto ability=p.m_entityData.currentAbility;
    equipped=slot==&p.m_entityData.equipment.pet;
    if(equipped && ability==AbilityOfferPetFood)p.m_entityData.currentAbility=AbilityNone;
    if(save(key,next))return true;
    *slot=old;p.m_entityData.currentAbility=ability;equipped=false;return false;
}
}
