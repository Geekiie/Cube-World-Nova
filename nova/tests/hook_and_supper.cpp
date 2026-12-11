// Exercise the ordinary pickup placement, old cave item lists and a paid-in-full
// kettle serving to two travelers. A third traveler waits beyond the camp.
#include "cube/Field.h"
#include "cube/LivingCompanions.h"
#include "cube/ServerUpdates.h"
#include "cube/TravelCamp.h"
#include "cube/WollayCaves.h"
#include "cube/WollayJourney.h"
#if __has_include("cube/CampToolPause.h")
#include "cube/CampToolPause.h"
#endif
#include "cube/WorldBlocks.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <memory>
using namespace cube;
using namespace cube::wollay;
using Point=plasma::Vector<3,Fixed>;
int main() {
    std::filesystem::create_directories("Save");
    const auto name="picnic_"+std::to_string(GetCurrentProcessId());
    auto world=std::make_unique<World>(nullptr,false);auto &w=*world;
    w.m_spriteManager.loadSprites("");w.setup(2015,name,LayoutSource::LocalSave);
    constexpr int zx=32582,zy=32770;
    w.generateZone(zx,zy);auto *z=w.zone(zx,zy);assert(z && w.m_database.isOpen());
    const auto cave=caveSite(w,*z);assert(cave.valid);
    auto hook=[](const Zone::ZoneItem &drop){return drop.item.category==ItemCategorySpecial && drop.item.id==journey::Hook;};
    auto match=std::find_if(z->m_items.begin(),z->m_items.end(),hook);assert(match!=z->m_items.end());
    const auto sample=*match;const auto shelf=match->position;
    assert(int(shelf[0])==cave.treeX+1 && int(shelf[1])==cave.treeY+4 && int(shelf[2])==cave.treeZ+1);
    assert(w.getBlock(int(shelf[0]),int(shelf[1]),int(shelf[2])-1,z).blockType()==BlockBuilding);
    for(int h=0;h<3;++h)assert(w.getBlock(int(shelf[0]),int(shelf[1]),int(shelf[2])+h,z).blockType()==BlockAir);
    bool lantern=false;
    for(const auto &lamp:z->m_plants)if(lamp.type==PlantLantern02 && (lamp.flags & (1<<PlantFlagEmissive)) &&
        int(lamp.position[0])==cave.treeX+2 && int(lamp.position[1])==cave.treeY+5 && int(lamp.position[2])==cave.treeZ+5) {
        lantern=w.getBlock(cave.treeX+2,cave.treeY+5,cave.treeZ+4,z).blockType()==BlockTree;
    }
    assert(lantern);
    const Point old(Fixed(cave.treeX+2)+.5f,Fixed(cave.treeY)+.5f,Fixed(cave.floorZ+1)+.3f);
    match->position=old;auto own=*match;own.flags=0;own.dropDay=1;z->m_items.push_back(own);
    assert(journey::restoreHollowHook(w,*z) && !journey::restoreHollowHook(w,*z));
    assert(std::count_if(z->m_items.begin(),z->m_items.end(),[&](const auto &d){return hook(d)&&d.position==shelf;})==1);
    z->m_items.erase(std::find_if(z->m_items.begin(),z->m_items.end(),[&](const auto &d){return hook(d)&&d.position==shelf;}));
    assert(!journey::restoreHollowHook(w,*z) && z->m_items.back().position==old);
    std::puts("Hollow entrance, supported navigation lamp, migrated original hook, carried/dropped ownership passed.");

    const int x=zx*256+200,y=zy*256+188,h=280;
    const Block lawn({122,157,68},BlockGrass);
    for(int u=-22;u<=22;++u)for(int v=-22;v<=22;++v)w.setBlock(x+u,y+v,h,lawn,z);
    auto make=[&](int id,bool traveler) -> Creature& {
        auto *c=new Creature(id);w.m_creatures[id]=c;
        auto &e=c->m_entityData;e.level=1;e.race=traveler?RaceHumanMale:RaceGreenSlime;
        e.hostilityType=traveler?HostilityPlayer:HostilityPet;fillAppearance(e.race,e.appearance,nullptr);
        if(traveler)c->m_playerData=new Creature::PlayerData;
        e.hp=c->maxHP();e.position={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(h+1)+1.08f};return *c;
    };
    auto &host=make(1,true);w.m_localPlayer=&host;
#if __has_include("cube/CampToolPause.h")
    const auto overhead=host.m_entityData.position+Point(0,0,5);
    const plasma::Vector<3,float> downward(0,0,-1), horizontal(1,0,0);
    assert(campGroundAtAim(w,host,overhead,downward));
    assert(!campGroundAtAim(w,host,overhead,horizontal));
    assert(!campGroundAtAim(w,host,overhead+Point(10,0,0),downward));
    w.setBlock(x,y,h+1,Block({51,100,141},BlockWater),z);
    assert(!campGroundAtAim(w,host,overhead,downward));
    w.setBlock(x,y,h+1,Block({0,0,0},BlockAir),z);
    wollay::CampToolPause pause;
    int probes=0;
    auto ground=[&] { ++probes; return campGroundAtAim(w,host,overhead,downward); };
    assert(!pause.visible(-1,1000,ground) && !pause.visible(17,1100,ground));
    assert(!pause.visible(17,1749,ground) && probes==0);
    assert(pause.visible(17,1750,ground) && pause.visible(17,2000,ground) && probes==1);
    assert(!pause.visible(17,4350,ground) && !pause.visible(17,12000,ground) && probes==1);
    assert(!pause.visible(-1,12010,ground) && !pause.visible(0,12100,ground));
    assert(pause.visible(0,12750,ground) && probes==2);
#endif
    host.m_entityData.equipment.special.category=ItemCategorySpecial;host.m_entityData.equipment.special.id=CampKit;
#ifdef NOVA_CAMP_JOURNEY_FURNISHINGS
    const Block snow({211,221,225},BlockSnow);
    for(int u=-22;u<=22;++u) for(int v=-22;v<=22;++v)w.setBlock(x+u,y+v,h,snow,z);
    auto &guide=make(17,false);
    guide.m_entityData.ownerId=host.m_id;guide.m_entityData.position[0]+=Fixed(17);
    host.m_paidGuildCompanion=guide.m_id;
#endif
    Interaction action;action.type=static_cast<InteractionType>(CampPitch);action.homeOwner[0]=1;
    ServerUpdates out;std::set<Zone*> changed;operateCamp(w,host,action,out,changed);
    const int first=z->m_travelCampBase;assert(first>=0 && int(z->m_objects.size())>=first+CampRoles);
#if __has_include("cube/CampToolPause.h")
    assert(!campGroundAtAim(w,host,overhead,downward));
    std::puts("A stationary ground-directed roll offers one brief hint on the real pitchable clearing. Water, the horizon, distant ground and the now-occupied camp remain quiet.");
#endif
    const auto kettle=z->m_objects[first+Kettle];assert(isTravelCamp(kettle));
    auto &guest=make(2,true),&distant=make(3,true);
    for (auto *c:{&host,&guest,&distant}) {
        auto &pet=make(int(c->m_id)+10,false);pet.m_entityData.ownerId=c->m_id;c->m_companionId=pet.m_id;
        auto &gear=c->m_entityData.equipment.pet;gear.category=ItemCategoryPet;gear.id=pet.m_entityData.race;
        c->m_entityData.position=pet.m_entityData.position=kettle.position+Point(.5f,1,1);
    }
    w.creatureByID(distant.m_companionId)->m_entityData.position[0]+=Fixed(8);
    Zone::ZoneItem dish;dish.item.category=ItemCategoryConsumable;dish.item.id=ConsumableSnowBerryMash;
    dish.dropDay=w.m_day;dish.position=kettle.position+Point(.5f,.5f,.5f);z->m_items.push_back(dish);
    action.type=InteractionUseObject;action.position={zx,zy,first+Kettle};action.homeRevision=campRevision(kettle);
    out.scarPassages.clear();const auto before=z->m_items.size();operateCamp(w,host,action,out,changed);
    assert(z->m_items.size()+1==before && out.scarPassages.size()==2);
    for(const auto &receipt:out.scarPassages) {
        assert(receipt.reply==CampSupper && receipt.worldSeed==w.getSeed() && receipt.anchor==w.m_day);
        auto *c=w.creatureByID(receipt.player);assert(c==&host || c==&guest);
        assert(receipt.depth==c->m_companionId && receipt.layer==dish.item.id);
        w.m_localPlayer=c;auto &gear=c->m_entityData.equipment.pet;
        assert(recordCompanionMeal(w,*c,receipt.depth+1,int(receipt.deepest),receipt.layer,receipt.position,int(receipt.anchor)) && !gear.formulaCategory);
        assert(recordCompanionMeal(w,*c,receipt.depth,int(receipt.deepest),receipt.layer,receipt.position,int(receipt.anchor)));
        int written=gear.formulaCategory;assert(written&memoryBit(SlimeForm::Crystal,SlimeMemory::Meal));
        assert(recordCompanionMeal(w,*c,receipt.depth,int(receipt.deepest),receipt.layer,receipt.position,int(receipt.anchor)) && gear.formulaCategory==written);
    }
    assert(!distant.m_entityData.equipment.pet.formulaCategory);
#ifdef NOVA_CAMP_JOURNEY_FURNISHINGS
    assert(z->m_objects[first+Tent].occupantId==(Snowshoes|GuidePennant));
#endif
    out.scarPassages.clear();operateCamp(w,host,action,out,changed);assert(out.scarPassages.empty());
#ifdef NOVA_CAMP_JOURNEY_FURNISHINGS
    const auto mat=z->m_objects[first+PetMat];
    auto *dog=w.creatureByID(host.m_companionId);
    dog->m_entityData.hp=dog->maxHP()*.50f;
    host.m_entityData.position=dog->m_entityData.position=mat.position+Point(.5f,1,1);
    Zone::ZoneItem food;food.item.category=ItemCategoryPetFood;food.item.id=dog->m_entityData.race;
    food.dropDay=w.m_day;food.position=mat.position+Point(.5f,.5f,.5f);z->m_items.push_back(food);
    action.position={zx,zy,first+PetMat};action.homeRevision=campRevision(mat);
    operateCamp(w,host,action,out,changed);
    const auto packed=z->m_objects[first+Tent];
    assert(packed.occupantId==(Snowshoes|GuidePennant|SpareLead) && dog->m_entityData.hp>dog->maxHP()*.50f);
    // Ash could aim at this face from the shore while the ground anchor was 5.11 blocks away.
    host.m_entityData.position=packed.position+Point(-.184f,-4.991f,1.09f);
    action.position={zx,zy,first+Tent};action.homeRevision=campRevision(packed);
    const plasma::Vector<3,float> anchorOffset(host.m_entityData.position-packed.position);
    assert(anchorOffset.squaredLength()>25.f);
    assert(w.canTouch(host.sightPosition(),z->m_objects[first+Tent],4.f));
    const int tx=int(packed.position[0]),ty=int(packed.position[1])-3,tz=int(packed.position[2]);
    std::vector<Block> previousWall;
    for(int dx=-4;dx<=4;++dx)for(int dz=0;dz<7;++dz) {
        previousWall.push_back(w.getBlock(tx+dx,ty,tz+dz,z));
        w.setBlock(tx+dx,ty,tz+dz,Block({83,70,61},BlockBuilding),z);
    }
    operateCamp(w,host,action,out,changed);
    assert(z->m_objects[first+Tent].position==packed.position);
    int wi=0;
    for(int dx=-4;dx<=4;++dx)for(int dz=0;dz<7;++dz)
        w.setBlock(tx+dx,ty,tz+dz,previousWall[wi++],z);
    operateCamp(w,host,action,out,changed);
    assert(z->m_objects[first+Tent].position[2]<Fixed(0));
    for(auto *c:{&guest,&distant,&guide,dog,w.creatureByID(guest.m_companionId),w.creatureByID(distant.m_companionId)})
        c->m_entityData.position[0]+=Fixed(35);
    for(int u=-22;u<=22;++u) for(int v=-22;v<=22;++v)w.setBlock(x+u,y+v,h,lawn,z);
    host.m_entityData.position={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(h+1)+1.08f};
    action.type=static_cast<InteractionType>(CampPitch);operateCamp(w,host,action,out,changed);
    assert(z->m_objects[first+Tent].position[2]>Fixed(0) && z->m_objects[first+Tent].occupantId==packed.occupantId);
#endif
    std::puts("One committed kettle serving fed both present owned companions at full health. An absent animal, a replaced animal and replay received no extra memory.");
}
