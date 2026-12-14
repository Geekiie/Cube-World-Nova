// Town smith services: commissions from special materials, and upgrades of worn gear.
// The work is offered in the first rows of a weapon or armour vendor's ordinary stock, priced
// in the native coin column and bought with the native click. The smith answers in one short
// spoken line. A commission is kept in the client's character database beside the character
// save, the same way a crown-shop receipt is, so a dedicated server needs nothing new: the
// inventory, the coin and the finished piece all stay with the traveler.
#ifndef CUBE_SERVER
#include "cube/SmithTempers.h"
#include "cube/ForgeTicket.h"
#include "cube/ForgeReview.h"
#include "BenchWork.h"
#include "ForgeArts.h"
#include "Inlay.h"
#include "cube/SkillTreeFx.h" // 2.2.18
#include "cube/GameController.h"
#include "cube/MerchantBrowse.h"
#include "cube/CrownShop.h"
#include "cube/Database.h"
#include "cube/BytesIO.h"
#include "cube/Field.h"
#include "cube/WollayLands.h"
#include "cube/WorkshopSounds.h"
#include "cube/SoundIds.h"
#include "cube/widgets/InventoryWidget.h"
#include <cmath>
#include <map>
#include <set>
#include <vector>
#include <windows.h>

namespace cube { namespace smithy {
namespace {
enum Kind { KindCollect, KindWaiting, KindCommission, KindTemper, KindReforge, KindRaise };
using Take=forge_review::Ingredient;
struct Offer {
    Kind kind=KindCommission;
    Item preview;
    int fee=0;
    Item original;
    Item *worn=nullptr; // the equipped piece an upgrade changes
    std::vector<Take> takes;
    std::wstring terms;
};
// A commission waiting at a smith. Plain data, written whole beside the character save.
using orders::Slip;
using orders::belongs;
std::vector<Offer> offers;
std::vector<std::vector<Offer>> variants;
long long offerSeller=0;
const ItemStack *offerShelf=nullptr;
size_t offerFirst=0;
Slip slip;
std::string slipKey;
bool slipLoaded=false;
std::set<long long> introduced;
std::map<std::pair<int,long long>,int> specialties;
unsigned long long nextRing=0;

unsigned fnv(const void *data,size_t size,unsigned h=2166136261u) {
    const auto *p=static_cast<const unsigned char *>(data);
    for(size_t i=0;i<size;++i)h=(h^p[i])*16777619u;
    return h;
}
unsigned owner(const GameController &g) {
    const auto &e=g.m_player->m_entityData;
    unsigned h=fnv(e.name,sizeof(e.name));
    const int cls=e.classType,race=e.race;
    h=fnv(&cls,sizeof(cls),h);return fnv(&race,sizeof(race),h);
}
// The world by its name, with the seed checked beside it: the same for a local save and a server.
unsigned realmOf(GameController &g) { const auto name=g.m_world.getName(); return fnv(name.data(),name.size()); }
// One waiting commission per character and world, so work left in one world is never lost to another.
std::string legacyKey(GameController &g) {
    return "nova/smith/v1/order/"+std::to_string(g.m_selectedCharacter)+"/"+std::to_string(g.m_world.getSeed())+"/"+
           g.m_world.getName();
}

bool servesForge(const Creature &c) {
    return (c.m_entityData.classType==ClassWeaponVendor || c.m_entityData.classType==ClassArmorVendor) &&
           c.m_entityData.hostilityType==HostilityFriendlyNpc;
}

Slip &current(GameController &g) {
    const auto k=g.m_cameraBookmarkKey.empty()?std::string():g.m_cameraBookmarkKey+"/smith-order/v2";
    if(k!=slipKey) {
        slip=Slip{};slipLoaded=false;slipKey=k;
        introduced.clear();specialties.clear();nextRing=0;
    }
    if(slipLoaded || k.empty() || g.m_selectedCharacter<0)return slip;
    BytesIO bytes;bool found=false;
    if(!g.m_charactersDatabase.readOptional(k,bytes,found))return slip;
    bool legacy=!found;
    if(legacy && !g.m_charactersDatabase.readOptional(legacyKey(g),bytes,found))return slip;
    Slip saved;
    if(found) {
        if(!orders::read(bytes,saved))return slip;
        if(legacy && saved.seller && saved.owner==owner(g) && saved.seed==g.m_world.getSeed() && saved.realm==realmOf(g)) {
            BytesIO migrated,old;Slip cleared;
            migrated.write(&saved,sizeof(saved));old.write(&cleared,sizeof(cleared));
            if(!g.m_charactersDatabase.writePair(k,migrated,legacyKey(g),old))return slip;
        } else if(legacy)saved=Slip{};
    }
    slip=saved;slipLoaded=true;
    return slip;
}
bool mine(GameController &g,const Slip &s) {
    return s.seller && s.owner==owner(g) && s.seed==g.m_world.getSeed() && s.realm==realmOf(g);
}
bool ready(const GameController &g,const Slip &s) {
    const int hour=g.m_world.m_time/World::MillisecondsPerHour;
    const auto nights=static_cast<long long>(g.m_world.m_day)-s.day;
    return nights>=2 || (nights==1 && hour>=6);
}
// The old receipt stores the zone of the counter. Give a bearing to that district.
std::wstring directions(GameController &g,const Slip &s) {
    const auto &from=g.m_player->m_entityData.position;
    const float dx=float(s.maker.role?s.maker.x:s.zoneX*256+128)-float(from[0]);
    const float dy=float(s.maker.role?s.maker.y:s.zoneY*256+128)-float(from[1]);
    const int distance=int(std::hypot(dx,dy));
    const wchar_t *points[]={L"east",L"northeast",L"north",L"northwest",L"west",L"southwest",L"south",L"southeast"};
    const int side=(int(std::floor(std::atan2(dy,dx)/.7853981634f+.5f))+8)%8;
    const int blocks=distance<100?((distance+2)/5)*5:((distance+50)/100)*100;
    std::wstring forge=L"The forge";
    if(s.maker.role && s.maker.name[0]) {
        const std::string name(s.maker.name);
        forge=std::wstring(name.begin(),name.end())+L"'s forge";
    }
    const auto place=blocks<5?std::wstring(L" is close by"):L" is about "+std::to_wstring(blocks)+L" blocks "+points[side];
    return forge+place+(ready(g,s)?L". Your piece should be on the rack.":L". It will be ready after dawn.");
}
bool commit(GameController &g,const Slip &s) {
    BytesIO bytes;bytes.write(&s,sizeof(s));
    if(!g.persistCharacter(g.m_selectedCharacter,g.m_player,false,slipKey,&bytes))return false;
    slip=s;slipLoaded=true;
    return true;
}

// The trade a smith's forge is known for, from the country the town stands in.
int specialtyAt(GameController &g,const Creature &smith) {
    const int x=int(smith.m_entityData.position[0]),y=int(smith.m_entityData.position[1]);
    const auto land=wollay::landAt(g.m_world.m_generationSeed,x,y,g.m_world.m_compactSettlements,g.m_world.m_livingGeography);
    switch(land.biome) {
    case wollay::Swamp:return Antidote;
    case wollay::Savanna:case wollay::DeadLands:return Updraft;
    case wollay::Mushroom:return Ember;
    default:break;
    }
    if(Zone *z=g.m_world.zone(x/256,y/256))
        if(Field *f=g.m_world.getField(x,y,z))
            if(f->m_size && f->temperature<.30f)return Rime;
    constexpr int trades[]={Grip,Stride,Bulwark,Tide,Lamplight,Hush};
    return trades[wollay::landHash(unsigned(g.m_world.m_generationSeed)^0x534du,x/2048,y/2048)%6];
}
// Read where the smith first serves, so a walk across the yard never changes the trade.
int specialty(GameController &g,const Creature &smith) {
    const auto id=std::make_pair(g.m_world.getSeed(),smith.m_id);
    auto found=specialties.find(id);
    if(found!=specialties.end())return found->second;
    if(specialties.size()>512)specialties.clear();
    return specialties[id]=specialtyAt(g,smith);
}
const wchar_t *known(int t) {
    constexpr const wchar_t *words[]={L"lamp-glass",L"shield-banding",L"tide-proofed",L"grip-wrapped",L"ember-proof",
        L"quiet-soled",L"fen-proofed",L"frost-hardened",L"wind-light",L"road-shod",L"ore-biting"};
    return t>=0 && t<TemperCount?words[t]:L"";
}

// The bag, counted once per offer list.
struct Stock {
    std::vector<ItemStack> parts[TemperCount], hearts[TemperCount];
    std::vector<ItemStack> gems, iron, silver, gold;
    int count(const std::vector<ItemStack> &v) const {int n=0;for(auto &s:v)n+=s.quantity;return n;}
};
bool nugget(const Item &i,int material) {
    return i.category==ItemCategoryMaterial && i.id==MaterialItemNugget && i.material==material && plain(i);
}
Stock survey(const Inventory &bag) {
    Stock s;
    for(const auto &tab:bag.m_inventoryTabs)for(const auto &stack:tab) {
        if(stack.quantity<=0)continue;
        const auto p=part(stack.item);
        if(p.temper>=0)(p.heart?s.hearts:s.parts)[p.temper].push_back(stack);
        else if(gem(stack.item))s.gems.push_back(stack);
        else if(ironCube(stack.item))s.iron.push_back(stack);
        else if(nugget(stack.item,ItemMaterialSilver))s.silver.push_back(stack);
        else if(nugget(stack.item,ItemMaterialGold))s.gold.push_back(stack);
    }
    return s;
}
// Takes n from the listed stacks in order; false when there are fewer.
bool pick(const std::vector<ItemStack> &from,int n,std::vector<Take> &out) {
    for(const auto &s:from) {
        if(n<=0)break;
        const int used=(std::min)(n,s.quantity);
        out.push_back({s.item,used});n-=used;
    }
    return n<=0;
}
// Ordinary parts first; a heart only goes in where the grade asks for one or the rest run short.
bool pickParts(const Stock &s,int t,int n,bool heart,std::vector<Take> &out) {
    if(heart && !pick(s.hearts[t],1,out))return false;
    const int need=n-(heart?1:0);
    const int ordinary=(std::min)(need,s.count(s.parts[t]));
    if(ordinary>0)pick(s.parts[t],ordinary,out);
    if(need>ordinary) {
        std::vector<ItemStack> spare=s.hearts[t];
        if(heart && !spare.empty()){if(--spare.front().quantity<=0)spare.erase(spare.begin());}
        if(!pick(spare,need-ordinary,out))return false;
    }
    return true;
}
std::wstring describe(GameController &g,const std::vector<Take> &takes) {
    std::wstring s;
    for(const auto &t:takes) {
        if(!s.empty())s+=L", ";
        s+=std::to_wstring(t.quantity)+L" "+g.m_world.createItemName(t.item);
    }
    return s;
}
bool has(const Inventory &bag,const std::vector<Take> &takes) {
    auto copy=bag.m_inventoryTabs;
    for(const auto &t:takes) {
        int need=t.quantity;
        for(auto &tab:copy)for(auto &stack:tab) {
            if(!need || stack.quantity<=0 || stack.item!=t.item)continue;
            const int used=(std::min)(need,stack.quantity);stack.quantity-=used;need-=used;
        }
        if(need)return false;
    }
    return true;
}
void consume(Inventory &bag,const std::vector<Take> &takes) {
    for(const auto &t:takes) {
        int need=t.quantity;
        for(auto &tab:bag.m_inventoryTabs)for(auto &stack:tab) {
            if(!need || stack.quantity<=0 || stack.item!=t.item)continue;
            const int used=(std::min)(need,stack.quantity);stack.quantity-=used;need-=used;
            if(!stack.quantity)stack.item=Item();
        }
    }
}

int reference(int level,int rarity) {
    Item chest;chest.category=ItemCategoryChest;chest.material=ItemMaterialIron;
    chest.level=short((std::max)(1,level));chest.rarity=static_cast<unsigned char>(rarity);
    return chest.price();
}
int armourMaterial(int cls) {
    switch(cls) {
    case ClassWarrior:return ItemMaterialIron;
    case ClassMage:return ItemMaterialSilk;
    case ClassRogue:return ItemMaterialCotton;
    default:return ItemMaterialLinen;
    }
}
// A class weapon in the shape of the one in hand, or the class's plainest.
Item classWeapon(GameController &g,int t) {
    Item w;w.category=ItemCategoryWeapon;
    const int cls=g.m_player->m_entityData.classType;
    const Item &held=g.m_player->m_entityData.equipment.weaponRight;
    if(t==Bulwark && cls==ClassWarrior){w.id=WeaponShield;w.material=ItemMaterialWood;return w;}
    if(held.category==ItemCategoryWeapon && held.fitsClass(cls) && held.id!=WeaponShield && held.id!=WeaponArrows &&
       held.id!=WeaponIronPickaxe) {
        w.id=held.id;w.material=held.material;return w;
    }
    switch(cls) {
    case ClassWarrior:w.id=WeaponSword;w.material=ItemMaterialIron;break;
    case ClassRanger:w.id=WeaponBow;w.material=ItemMaterialWood;break;
    case ClassMage:w.id=WeaponStaff;w.material=ItemMaterialWood;break;
    case ClassRogue:w.id=WeaponDagger;w.material=ItemMaterialIron;break;
    default:w.id=WeaponMace;w.material=ItemMaterialIron;break;
    }
    return w;
}
// Natural places for each temper. A commission offers the first two; a worn piece in any of
// them can take the temper.
constexpr int SlotLamp=-2,SlotWeapon=-1;
constexpr int slots[TemperCount][3]={
    {SlotLamp,ItemCategoryNeck,ItemCategoryRing},
    {SlotWeapon,ItemCategoryChest,ItemCategoryShoulder},
    {ItemCategoryFeet,ItemCategoryChest,ItemCategoryHands},
    {ItemCategoryHands,ItemCategoryFeet,ItemCategoryRing},
    {ItemCategoryChest,ItemCategoryFeet,ItemCategoryShoulder},
    {ItemCategoryFeet,ItemCategoryShoulder,ItemCategoryHands},
    {ItemCategoryNeck,ItemCategoryChest,ItemCategoryRing},
    {ItemCategoryShoulder,ItemCategoryChest,ItemCategoryNeck},
    {ItemCategoryShoulder,ItemCategoryNeck,ItemCategoryChest},
    {ItemCategoryFeet,SlotWeapon,ItemCategoryRing},
    // Prospect: the weapon that strikes the ore, the gloves that hold it, a ring.
    {SlotWeapon,ItemCategoryHands,ItemCategoryRing}};
bool suits(int t,const Item &i) {
    for(int s:slots[t]) {
        if(s==SlotLamp && i.category==ItemCategoryLamp)return true;
        if(s==SlotWeapon && i.category==ItemCategoryWeapon && i.id!=WeaponArrows)return true;
        if(s==i.category)return true;
    }
    return false;
}
bool jewel(int slot) { return slot==ItemCategoryNeck || slot==ItemCategoryRing; }
Item commissionPiece(GameController &g,int t,int slot,int g3,unsigned seed,int metal) {
    const auto &e=g.m_player->m_entityData;
    Item i;
    if(slot==SlotLamp){i.category=ItemCategoryLamp;i.id=LampLamp;i.material=ItemMaterialIron;}
    else if(slot==SlotWeapon)i=classWeapon(g,t);
    else {
        i.category=static_cast<unsigned char>(slot);
        i.material=static_cast<unsigned char>(jewel(slot)?metal:armourMaterial(e.classType));
    }
    i.level=short(i.category==ItemCategoryLamp?1:(std::max)(1,int(e.level)));
    i.rarity=static_cast<unsigned char>(g3>=2?ItemRarityPurple:ItemRarityBlue);
    i.modifier=1+seed%99;
    stamp(i,t,g3,false,0);
    return i;
}

void groupVariants() {
    // One shelf row per worn slot or commission pattern; each concrete recipe is on its card.
    auto all=std::move(offers);offers.clear();variants.clear();
    for(auto &o:all) {
        size_t row=0;
        for(;row<offers.size();++row) {
            const auto &first=offers[row];
            if(first.kind!=o.kind)continue;
            if(o.kind==KindTemper && first.worn==o.worn)break;
            if(o.kind==KindCommission && first.preview.category==o.preview.category && first.preview.id==o.preview.id &&
               temper(first.preview)==temper(o.preview))break;
        }
        if(row==offers.size()){offers.push_back(o);variants.emplace_back();}
        variants[row].push_back(std::move(o));
    }
}

void build(GameController &g,Creature &smith) {
    offers.clear();
    auto &player=*g.m_player;
    const int level=(std::max)(1,int(player.m_entityData.level));
    const int home=specialty(g,smith);
    const auto stock=survey(player.m_inventory);
    Slip &s=current(g);
    const bool pending=mine(g,s);
    if(pending) {
        const bool local=belongs(s,smith);
        Offer o;o.kind=local && ready(g,s)?KindCollect:KindWaiting;o.preview=s.item;o.fee=0;
        o.terms=!local?directions(g,s):o.kind==KindCollect?L"Your commission is finished. Take it from the rack.":
                                L"Your commission is still on the anvil. Ready after dawn.";
        offers.push_back(o);
    }
    // Upgrades of what the traveler is wearing.
    // Gear work is quoted at customization tables. Commission slips stay here.
    auto &eq=player.m_entityData.equipment;
    if(slipLoaded && !pending) {
        for(int rank=0;rank<TemperCount;++rank) {
            const int t=(home+rank)%TemperCount;
            const int parts=stock.count(stock.parts[t])+stock.count(stock.hearts[t]);
            if(parts<3)continue;
            const int highest=parts<6?1:(t==home && !stock.hearts[t].empty() && !stock.gems.empty()?3:2);
            for(int choice=0;choice<2;++choice)for(int grade3=1;grade3<=highest;++grade3) {
                Offer o;o.kind=KindCommission;
                const unsigned seed=wollay::landHash(owner(g)^unsigned(smith.m_id),g.m_world.m_day,t*4+choice);
                // Armour, weapons and lanterns are worked from iron cubes; a pendant or ring from
                // silver or gold nuggets, gold first for the finer grades.
                const int slot=slots[t][choice];
                const int metalNeed=jewel(slot)?grade3+1:grade3==1?4:grade3==2?6:8;
                const bool goldFirst=grade3>=2;
                const auto &first=goldFirst?stock.gold:stock.silver,&second=goldFirst?stock.silver:stock.gold;
                const auto &metal=!jewel(slot)?stock.iron:stock.count(first)>=metalNeed?first:second;
                const int worked=&metal==&stock.gold?ItemMaterialGold:ItemMaterialSilver;
                o.preview=commissionPiece(g,t,slot,grade3,seed,worked);
                if(!pickParts(stock,t,grade3==1?3:6,grade3==3,o.takes) || !pick(metal,metalNeed,o.takes) ||
                   (grade3==3 && !pick(stock.gems,1,o.takes)))continue;
                const float spec=t==home?.8f:1.f;
                o.fee=(std::max)(1,int((std::max)(float(o.preview.price()),reference(level,o.preview.rarity)*.6f)*spec));
                o.terms=L"Commission ("+std::wstring(effect(t,grade3))+L"). Ready after the next dawn.";
                offers.push_back(o);
            }
        }
    }
    for(auto &o:offers)if(o.worn)o.original=*o.worn;
    // 2.2.18: Forge Regular and Smith's Friend (the skill book) take a share off every fee.
    {
        const float less=std::clamp(skill_tree::fx(player,skill_tree::FxSmithDiscount),0.f,.4f);
        if(less>0.f)
            for(auto &o:offers)if(o.kind!=KindCollect && o.kind!=KindWaiting && o.fee>0)
                o.fee=(std::max)(1,int(float(o.fee)*(1.f-less)+.5f));
    }
    for(auto &o:offers)if(o.kind!=KindCollect && o.kind!=KindWaiting) {
        o.terms+=L" Takes "+describe(g,o.takes)+L".";
        if(o.worn==&eq.weaponLeft || o.worn==&eq.weaponRight)
            o.terms+=o.worn==&eq.weaponLeft?L" Left hand.":L" Right hand.";
    }
    groupVariants();
}
Offer *offerFor(GameController &g,const Item *item) {
    auto *seller=g.activeMerchant();
    if(!item || !seller || seller->m_id!=offerSeller || g.m_tradeInventory.m_inventoryTabs.empty())return nullptr;
    const auto &shown=g.m_tradeInventory.m_inventoryTabs[0];
    if(shown.empty() || shown.data()!=offerShelf)return nullptr;
    for(size_t i=0;i<offers.size() && offerFirst+i<shown.size();++i)
        if(&shown[offerFirst+i].item==item)return &offers[i];
    return nullptr;
}
// Crown-shop shelves address their own rows from the top of the list; the forge rows follow them.
size_t crownRows(const GameController &g,const Creature &seller) {
    if(crownshop::jobOf(seller)<0 || g.m_crownShelfSeller!=seller.m_id || g.m_crownShelfDay<0)return 0;
    const crownshop::Stock stock{g.m_crownShelfDay,g.m_crownShelfCounts};
    size_t n=0;
    for(int slot=0;slot<crownshop::Slots;++slot)n+=crownshop::count(stock,slot)?1:0;
    return n;
}
void refresh(GameController &g) {
    g.updateVendor();
    g.m_inventoryWidget->updateRows();g.m_inventoryWidget->updateScrollButton();
}
void ring(GameController &g,const Creature &smith,float volume) {
    g.playSound(workshop::Iron,smith.m_entityData.position+plasma::Vector<3,Fixed>(plasma::Vector<3,float>(0,0,1.f)),volume,1.f);
}
}

std::vector<Plan> plans(GameController &g,const Item &item) {
    std::vector<Plan> list;
    if(!g.m_player || !workable(item) || item.spiritCount<0 || item.spiritCount>Item::SpiritCapacity)return list;
    auto &player=*g.m_player;
    const Stock stock=survey(player.m_inventory);
    const int level=(std::max)(1,int(player.m_entityData.level));
    const int ref=item.scalesWithLevel()?item.level:level;
    const int value=reference(ref,item.rarity);
    const float discount=1.f-std::clamp(skill_tree::fx(player,skill_tree::FxSmithDiscount),0.f,.4f);
    auto plan=[&](int type,Item next,int count,int fee,std::wstring effect,Item example)->Plan& {
        list.emplace_back();
        Plan &p=list.back();
        p.needed=count;p.example=example;
        auto &o=p.order;
        o.original=item;o.preview=next;o.kind=type;o.terms=effect;
        o.fee=(std::max)(1,int(fee*discount+.5f));
        return p;
    };
    const int current=temper(item), rank=grade(item)+1;
    const int active=forge_art::read(item);
    if(item.category==ItemCategoryWeapon && item.id!=WeaponArrows && rank<=MaxGrade) {
        for(int t=0;t<TemperCount;++t)for(int path=0;path<2;++path) {
            const int id=t+TemperCount*path;
            if((current>=0 && current!=t) || (active>=0 && id!=active))continue;
            Item next=item;
            setTemper(next,t,rank);forge_art::write(next,id);
            const bool rare=rank==MaxGrade;
            const bool lacksHeart=rare && stock.hearts[t].empty();
            Item sample=t==Prospect?guild::goods(guild::FirstTrophy+16):fieldcraft::catalogItem(10*t+(lacksHeart?9:0));
            auto &p=plan(t,next,3*rank,int(value*.30f*rank),forge_art::describe(id,rank),sample);
            p.order.variant=path+1;
            p.ready=pickParts(stock,t,p.needed,rare && !lacksHeart,p.order.materials) && !lacksHeart;
            if(lacksHeart)p.order.terms+=L" Needs a heart.";
        }
    }
    if(active<0 && rank<=MaxGrade)for(int t=0;t<TemperCount;++t) {
        if(current>=0?current!=t:!suits(t,item))continue;
        Item next=item;
        setTemper(next,t,rank);
        const bool rare=rank==MaxGrade;
        const bool lacksHeart=rare && stock.hearts[t].empty();
        Item sample=t==Prospect?guild::goods(guild::FirstTrophy+16):fieldcraft::catalogItem(10*t+(lacksHeart?9:0));
        auto &p=plan(t,next,3*rank,int(value*.25f*rank),effect(t,rank),sample);
        p.ready=pickParts(stock,t,p.needed,rare && !lacksHeart,p.order.materials) && !lacksHeart;
        if(lacksHeart)p.order.terms+=L" (heart required)";
    }
    if(item.scalesWithLevel() && item.level<level && reforges(item)<MaxReforges) {
        Item next=item;
        next.level=short((std::min)(level,int(item.level)+(std::max)(2,int(item.level)/4)));
        stamp(next,current,grade(item),rarityRaised(item),reforges(item)+1);forge_art::write(next,active);
        Item iron;iron.category=ItemCategoryMaterial;iron.id=MaterialItemCube;iron.material=ItemMaterialIron;
        auto &p=plan(TemperCount,next,3+2*reforges(item),int((next.price()-item.price())*1.25f+value*.1f),
                     L"Reforge to level "+std::to_wstring(next.level),iron);
        p.ready=pick(stock.iron,p.needed,p.order.materials);
    }
    if(item.rarity<RarityCap && !rarityRaised(item)) {
        Item next=item;
        ++next.rarity;
        stamp(next,current,grade(item),true,reforges(item));forge_art::write(next,active);
        Item stone;stone.category=ItemCategoryMaterial;stone.id=MaterialItemNugget;stone.material=ItemMaterialRuby;
        auto &p=plan(TemperCount+1,next,next.rarity,int((std::max)(0,next.price()-item.price())+reference(ref,next.rarity)*.15f),
                     L"Raise rarity one tier with gemstones",stone);
        p.ready=pick(stock.gems,p.needed,p.order.materials);
    }
    std::stable_partition(list.begin(),list.end(),[](const Plan &p){return p.ready;});
    return list;
}

bool applyPlan(GameController &g,Item &piece,const forge_review::Quote &order,const Item &draft) {
    if(!g.m_player || !forge_review::identical(piece,order.original))return false;
    // Requote just before payment. The gear may be worn or in a bag, and
    // inventory order, discounts and ingredient availability may have changed.
    bool valid=false;
    for(const Plan &p:plans(g,piece))if(p.ready && forge_review::matches(p.order,order))valid=true;
    if(!valid)return false;
    Item expected=order.preview;
    const int added=draft.spiritCount-piece.spiritCount;
    if(added<0 || added>6 || (piece.category==ItemCategoryWeapon ? added==0 : added!=0))return false;
    for(int i=piece.spiritCount;i<draft.spiritCount && i<Item::SpiritCapacity;++i) {
        const Spirit &s=draft.spirits[i];
        if(!inlay::set(s.material,s.level))return false;
        expected.addSpirit(s.position[0],s.position[1],s.position[2],s.material,s.level);
    }
    if(!forge_review::identical(expected,draft))return false;
    auto &player=*g.m_player;
    auto &bag=player.m_inventory;
    if(bag.m_copperBalance<order.fee || !has(bag,order.materials))return false;
    auto &eq=player.m_entityData.equipment;
    Item *mirror=&piece==&eq.weaponRight && eq.weaponLeft.category && !separateLeft(eq)?&eq.weaponLeft:nullptr;
    const Item oldMirror=mirror?*mirror:Item();
    const Inventory before=bag;
    consume(bag,order.materials);
    bag.m_copperBalance-=order.fee;
    piece=expected;
    if(mirror)*mirror=expected;
    if(!g.persistCharacter(g.m_selectedCharacter,g.m_player,false)) {
        piece=order.original;
        if(mirror)*mirror=oldMirror;
        bag=before;
        return false;
    }
    g.m_inventoryWidget->updateRows();
    g.m_inventoryWidget->updateScrollButton();
    ring(g,player,.75f);
    return true;
}

void display(GameController &g,Creature &seller) {
    offers.clear();offerSeller=0;offerShelf=nullptr;
    if(!g.m_player || !g.m_player->m_playerData || !servesForge(seller) || g.m_selectedCharacter<0)return;
    build(g,seller);
    if(offers.empty())return;
    auto &tabs=g.m_tradeInventory.m_inventoryTabs;
    if(tabs.empty())tabs.resize(InventoryTabCount);
    auto &shown=tabs[0];
    offerFirst=(std::min)(crownRows(g,seller),shown.size());
    std::vector<ItemStack> rows;rows.reserve(offers.size()+shown.size());
    rows.insert(rows.end(),shown.begin(),shown.begin()+offerFirst);
    for(const auto &o:offers){ItemStack s;s.item=o.preview;s.quantity=1;rows.push_back(s);}
    rows.insert(rows.end(),shown.begin()+offerFirst,shown.end());
    shown.swap(rows);
    offerSeller=seller.m_id;offerShelf=shown.data();
}
// The forge rows of the shown stock, for the trade screen's forge section (NovaSkin.h): the
// first row, the count, and each row's kind (0 collect, 1 waiting, 2 commission, 3 upgrade).
bool forgeRows(GameController &g,size_t &first,size_t &count) {
    first=count=0;
    auto *seller=g.activeMerchant();
    if(!seller || seller->m_id!=offerSeller || offers.empty() || g.m_tradeInventory.m_inventoryTabs.empty())return false;
    const auto &shown=g.m_tradeInventory.m_inventoryTabs[0];
    if(shown.empty() || shown.data()!=offerShelf)return false;
    first=offerFirst;
    count=(std::min)(offers.size(),shown.size()>offerFirst?shown.size()-offerFirst:size_t(0));
    return count>0;
}
int forgeKind(size_t row) {
    if(row>=offers.size())return -1;
    switch(offers[row].kind) {
    case KindCollect: return 0;
    case KindWaiting: return 1;
    case KindCommission: return 2;
    default: return 3;
    }
}
int quote(GameController &g,const Item *item) {
    const Offer *o=offerFor(g,item);
    return o?o->fee:-1;
}
bool inspect(GameController &g,const Item *item,forge_review::Quote &q,int variant) {
    const auto *first=offerFor(g,item);if(!first)return false;
    const size_t slot=size_t(first-offers.data());
    if(slot>=variants.size() || variant<0 || size_t(variant)>=variants[slot].size())return false;
    const auto *o=&variants[slot][variant];
    q={};q.kind=o->kind;q.fee=o->fee;q.seller=offerSeller;q.slot=int(slot);q.variant=variant;
    q.preview=o->preview;q.original=o->original;q.materials=o->takes;q.terms=o->terms;
    static const wchar_t *verbs[]={L"Collect the piece",L"Close",L"Place the commission",L"Temper the piece",L"Reforge the piece",L"Set the stones"};
    q.verb=verbs[o->kind];return true;
}
std::vector<forge_review::Quote> alternatives(GameController &g,const Item *item) {
    std::vector<forge_review::Quote> list;forge_review::Quote q;
    for(int i=0;inspect(g,item,q,i);++i)list.push_back(q);
    return list;
}
static bool workOrder(GameController &,const Offer &);
bool settleQuote(GameController &g,const forge_review::Quote &q) {
    if(!g.m_player || q.slot<0 || size_t(q.slot)>=offers.size() || g.m_tradeInventory.m_inventoryTabs.empty())return false;
    auto *seller=g.activeMerchant();if(!seller || seller->m_id!=q.seller || !shopping::canServe(*g.m_player,*seller) ||
        !g.m_world.interactionLine(g.m_player->sightPosition(),seller->sightPosition(),6.f))return false;
    const auto &shelf=g.m_tradeInventory.m_inventoryTabs[0];
    const size_t at=offerFirst+size_t(q.slot);if(at>=shelf.size())return false;
    const Item *item=&shelf[at].item;forge_review::Quote live;
    return inspect(g,item,live,q.variant) && forge_review::matches(q,live) && workOrder(g,variants[q.slot][q.variant]);
}
bool order(GameController &g,const Item *item) {
    Offer *found=offerFor(g,item);
    if(!found)return false;
    return workOrder(g,*found);
}
static bool workOrder(GameController &g,const Offer &chosen) {
    const Offer o=chosen;
    auto *seller=g.activeMerchant();
    auto &player=*g.m_player;
    auto &bag=player.m_inventory;
    auto say=[&](const std::wstring &line){g.speakNearby(seller->m_id,line,true);};
    if(o.kind==KindWaiting) {
        const auto &s=current(g);
        if(mine(g,s))say(belongs(s,*seller)?L"Still on the anvil. Come back after dawn.":directions(g,s));
        refresh(g);return true;
    }
    if(o.kind==KindCollect) {
        Slip s=current(g);
        if(!mine(g,s) || !belongs(s,*seller) || !ready(g,s)){refresh(g);return true;}
        if(!player.canTakeItem(s.item)){say(L"Make room in your pack first.");return true;}
        const Inventory before=bag;
        bag.add(s.item);
        Slip cleared;
        if(!commit(g,cleared)){bag=before;return true;}
        g.playSound(SoundDrop,player.m_entityData.position,1.f,1.f);
        say(L"There it is. Wear it well.");
        refresh(g);return true;
    }
    if(bag.m_copperBalance<o.fee){say(L"That's more coin than you're carrying.");return true;}
    if(!has(bag,o.takes)){refresh(g);return true;}
    if(o.kind==KindCommission) {
        Slip s;s.owner=owner(g);s.seed=g.m_world.getSeed();s.day=g.m_world.m_day;s.seller=seller->m_id;
        s.zoneX=int(seller->m_entityData.position[0])/256;s.zoneY=int(seller->m_entityData.position[1])/256;
        s.realm=realmOf(g);s.item=o.preview;s.maker=orders::identify(*seller);
        if(mine(g,current(g)) || !slipLoaded){refresh(g);return true;}
        const Inventory before=bag;
        consume(bag,o.takes);bag.m_copperBalance-=o.fee;
        if(!commit(g,s)){bag=before;say(L"Not today. Come back in a moment.");return true;}
        ring(g,*seller,.7f);
        g.playSound(SoundDropCoin,player.m_entityData.position,.75f,1.f);
        say(L"Leave it with me. Come back after dawn.");
        nextRing=GetTickCount64()+4000;
        refresh(g);return true;
    }
    // Upgrades change the worn piece at the counter.
    return false;
}
void greet(GameController &g,Creature &seller) {
    if(!g.m_player || !servesForge(seller) || g.m_selectedCharacter<0)return;
    const Slip &s=current(g);
    if(mine(g,s) && belongs(s,seller)) {
        g.speakNearby(seller.m_id,ready(g,s)?L"Your piece is finished. It's on the rack.":
                                             L"Still working yours. Come back after dawn.",true);
        return;
    }
    if(introduced.count(seller.m_id))return;
    const int home=specialty(g,seller);
    const auto stock=survey(g.m_player->m_inventory);
    if(stock.count(stock.parts[home])+stock.count(stock.hearts[home])<3)return;
    introduced.insert(seller.m_id);
    g.speakNearby(seller.m_id,std::wstring(L"Bring me those. This forge is known for ")+known(home)+L" work.",true);
}
void tick(GameController &g) {
    if(!g.m_player || g.m_selectedCharacter<0)return;
    const auto now=GetTickCount64();
    if(now<nextRing)return;
    nextRing=now+5200+now%2300;
    const Slip &s=current(g);
    if(!mine(g,s) || ready(g,s))return;
    const int hour=g.m_world.m_time/World::MillisecondsPerHour;
    if(hour<7 || hour>=20)return;
    const auto ear=g.m_player->m_entityData.position;
    Creature *smith=g.m_world.creatureByID(s.seller);
    if(!smith || !belongs(s,*smith)) {
        smith=nullptr;
        for(auto &entry:g.m_world.m_creatures) {
            Creature *c=entry.second;
            if(c && c->m_entityData.hostilityType==HostilityFriendlyNpc && belongs(s,*c)){smith=c;break;}
        }
    }
    if(!smith || smith->m_opponentId || shopping::takingCover(*smith))return;
    if(plasma::Vector<3,float>(smith->m_entityData.position-ear).squaredLength()>44.f*44.f)return;
    ring(g,*smith,.55f);
}
std::vector<std::wstring> lines(GameController &g,const Item &item) {
    std::vector<std::wstring> out;
    if(const Offer *o=offerFor(g,&item)) {
        out.push_back(o->terms);
        if(o->kind==KindCommission || o->kind==KindTemper) return out;
    }
    const int t=temper(item);
    const int id=forge_art::read(item);
    if(id>=0)out.push_back(forge_art::describe(id,grade(item)));
    if(t>=0)out.push_back(effect(t,grade(item)));
    if(marked(item) && (reforges(item) || rarityRaised(item))) {
        std::wstring worked=L"Smith's work:";
        if(reforges(item))worked+=L" reforged "+std::to_wstring(reforges(item))+L"/"+std::to_wstring(MaxReforges);
        if(rarityRaised(item))worked+=L" stones set";
        out.push_back(worked);
    }
    return out;
}
} }
#endif
