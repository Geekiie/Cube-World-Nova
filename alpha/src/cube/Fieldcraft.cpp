#include "cube/Fieldcraft.h"
#include "cube/ClassKin.h"
#include "cube/MineCounter.h"
#include "cube/CavernHitLight.h"
#include "cube/FieldHabitats.h"
#include "cube/FieldMaterialSound.h"
#include "cube/ScarWorks.h"
#include "cube/ScarAtlas.h"
#include "cube/CavernRelief.h"
#include "cube/CavernGuard.h"
#include "cube/FoeTelegraph.h" // 2.2.18: the keeper strokes' ground marks
#include "cube/Venom.h"        // patch 748: the spore clouds' poison (Mycology.inl)
#include "cube/FoeCries.h"     // 2.2.19: keepers and field species call in their own voice
#include "cube/DeepTownWorks.h"
#include "cube/TownDepths.h"
#include "cube/WollayScar.h"
#include "cube/Abyss.h" // 2.2.39 the Abyss
#include "cube/EndlessTower.h" // 2.2.40: the Endless Tower in the townsfolk's talk
#include "cube/WollayLands.h"
#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include "cube/Formula.h"
#include "cube/Spawn.h"
#include "cube/ServerUpdates.h"
#include "cube/CreatureIds.h"
#include "cube/SoundIds.h"
#include "cube/SpriteIds.h"
#include "Nova.h"
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdio>
namespace cube { namespace fieldcraft {
namespace {
using Point=plasma::Vector<3,Fixed>;
struct Product { int category,id,material; Workstation bench; };
constexpr Product patterns[]={
    {ItemCategoryWeapon,WeaponDagger,ItemMaterialIron,WorkstationAnvil},
    {ItemCategoryWeapon,WeaponShield,ItemMaterialWood,WorkstationWorkbench},
    {ItemCategoryFeet,0,ItemMaterialCotton,WorkstationLoom},
    {ItemCategoryNeck,0,ItemMaterialSilver,WorkstationWorkbench},
    {ItemCategoryWeapon,WeaponMace,ItemMaterialIron,WorkstationAnvil},
    {ItemCategoryConsumable,ConsumablePumpkinMuffin,0,WorkstationCampfire},
    {ItemCategoryWeapon,WeaponBoomerang,ItemMaterialWood,WorkstationWorkbench},
    {ItemCategoryConsumable,ConsumableFocusDraught,0,WorkstationWater},
    {ItemCategoryHands,0,ItemMaterialLinen,WorkstationLoom},
    {ItemCategoryRing,0,ItemMaterialGold,WorkstationWorkbench},
    {ItemCategoryChest,0,ItemMaterialIron,WorkstationAnvil},
    {ItemCategoryRing,0,ItemMaterialSilver,WorkstationWorkbench},
    {ItemCategoryShoulder,0,ItemMaterialLinen,WorkstationLoom},
    {ItemCategoryConsumable,ConsumableGinsengSoup,0,WorkstationCampfire},
    {ItemCategoryConsumable,ConsumableVigorTonic,0,WorkstationWater}
};
int shape(int n) { return n<Pairs?(n-FirstPattern)%10:10+(n-Pairs)%5; }
int biomeOfItem(int n) {
    if(n<100) return n/10;
    if(n<FirstPattern) return n-Herb;
    return n<Pairs?(n-FirstPattern)/10:(n-Pairs)/5;
}
Item goods(int n) {
    Item i;
    i.modifier=Mark+n;
    if(n<FirstPattern) { i.category=ItemCategoryMaterial; i.id=194; return i; }
    const auto &kind=patterns[shape(n)];
    i.category=static_cast<unsigned char>(kind.category); i.id=static_cast<unsigned char>(kind.id);
    i.material=static_cast<unsigned char>(kind.material);
    // A shore meal and a suit forged from a matched pair have different costs
    // and equip levels even when a novice finds both ingredients early.
    int biome=biomeOfItem(n);
    constexpr int required[]={4,9,5,3,13,16,4,11,9,2};
    i.level=static_cast<short>(required[biome]+(n<Pairs ? shape(n)/3 : shape(n)-5));
    i.rarity=static_cast<unsigned char>(n>=Pairs?2:1);
    return i;
}
int visibleFloor(World &w,Zone &z,int x,int y) {
    Field *field=w.getField(x,y,&z);
    if(!field) return -1;
    const int floor=field->m_baseZ+field->m_size-1;
    if(floor<1) return -1;
    auto type=w.getBlock(x,y,floor,&z).blockType();
    if(type!=BlockGrass && type!=BlockGround && type!=BlockRock && type!=BlockSand && type!=BlockSnow) return -1;
    if(w.getBlock(x,y,floor+1,&z).blockType()!=BlockAir) return -1;
    return floor;
}
bool clearPlot(World &w,Zone &zone,int x,int y,int floor) {
    for(int h=1;h<=3;++h)
        if(w.getBlock(x,y,floor+h,&zone).blockType()!=BlockAir)return false;
    constexpr int directions[][2]={{1,0},{0,1},{-1,0},{0,-1}};
    for(const auto &d:directions) {
        int last=floor;
        bool open=true;
        for(int step=1;step<=3 && open;++step) {
            const int px=x+step*d[0],py=y+step*d[1];
            const int next=visibleFloor(w,zone,px,py);
            open=next>=1 && std::abs(next-last)<=1 && w.getBlock(px,py,next+2,&zone).blockType()==BlockAir;
            last=next;
        }
        if(open)return true;
    }
    return false;
}
SurfaceHabitat plotHabitat(World &w,Zone &z,int x,int y,int ground) {
    const auto land=wollay::landAt(w.m_generationSeed,x,y,w.m_compactSettlements,w.m_livingGeography);
    const Field &field=*w.getField(x,y,&z);
    const int type=w.getBlock(x,y,ground,&z).blockType();
    // Each plot is at least 24 blocks inside its zone. Sample the actual river
    // surface and surrounding ridge without loading neighboring chunks.
    constexpr int bearings[][2]={{1,0},{0,1},{-1,0},{0,-1}};
    int slopes=0;
    bool bank=false;
    for(const auto &bearing:bearings) {
        int dx=bearing[0],dy=bearing[1];
        if(field.temperature<.42f && field.temperature>=.27f) {
            const int neighbor=visibleFloor(w,z,x+dx*18,y+dy*18);
            if(neighbor>=0 && ground-neighbor>=9)++slopes;
        }
        if(bank || land.biome==wollay::Swamp || land.biome==wollay::Savanna || land.biome==wollay::DeadLands)continue;
        for(int distance=2;distance<=12 && !bank;distance+=2) {
            for(int height=ground-4;height<=ground+1 && !bank;++height) {
                const int px=x+dx*distance,py=y+dy*distance;
                if(w.getBlock(px,py,height,&z).blockType()==BlockWater &&
                   w.getBlock(px+dx,py+dy,height,&z).blockType()==BlockWater &&
                   w.getBlock(px,py,height+1,&z).blockType()==BlockAir)bank=true;
            }
        }
    }
    return surfaceHabitat(land.biome,type,field.temperature,field.humidity,bank,slopes);
}

}
// 2.2.15: a pattern made in another calling's gear (ClassKin.h) keeps the pattern's index.
int kinCalling(const Item &i) {
    if(i.modifier<Mark || i.modifier>=Mark+ItemCount) return -1;
    const int n=i.modifier-Mark;
    if(n<FirstPattern) {
        const Item pattern=goods(n);
        return i.category==pattern.category && i.id==pattern.id && i.material==pattern.material?0:-1;
    }
    return kin::calling(i,goods(n));
}
int itemIndex(const Item &i) {
    return kinCalling(i)>=0?int(i.modifier-Mark):-1;
}
Item lesson(int recipe,int classType) { return kin::of(catalogItem(recipe),classType); }
namespace {
// The kin's name: the pattern's stem and the word for the kin's kind (Alder Shield, Alder Bow).
const wchar_t *kinName(int n,const Item &i) {
    static const auto table=[] {
        std::array<std::wstring,(ItemCount-FirstPattern)*kin::CallingCount> t;
        for(int recipe=FirstPattern;recipe<ItemCount;++recipe) {
            const wchar_t *stem=recipe<Pairs?patternStems[recipe-FirstPattern]:pairStems[recipe-Pairs];
            if(!stem) continue;
            for(int c=0;c<kin::CallingCount;++c)
                t[(recipe-FirstPattern)*kin::CallingCount+c]=kin::name(stem,kin::of(goods(recipe),kin::callings[c]));
        }
        return t;
    }();
    const int slot=kin::callingSlot(kinCalling(i));
    if(n<FirstPattern || slot<0) return nullptr;
    const auto &label=table[(n-FirstPattern)*kin::CallingCount+slot];
    return label.empty()?nullptr:label.c_str();
}
}
const wchar_t *name(const Item &i) {
    const int work=scarworks::mantle(i);if(work>=0)return scarworks::mantleNames[work];
    if(i.category==ItemCategoryLamp && i.modifier==ash::Lamp) return L"Lantern of the Last Name";
    int n=itemIndex(i);
    if(n<0) return nullptr;
    if(kinCalling(i)>0) return kinName(n,i);
    if(n<Count) return species[n].part;
    if(n<FirstPattern) return herbs[n-Herb];
    if(n<Pairs) return species[n-FirstPattern].pattern;
    return pairGoods[n-Pairs];
}
int model(const Item &i) {
    const int work=scarworks::mantle(i);if(work>=0)return nova::modelSlot("zz-nova-fieldcraft",scarworks::modelFile(work),SpriteIronShoulder1);
    if(i.category==ItemCategoryLamp && i.modifier==ash::Lamp)
        return nova::modelSlot("zz-nova-fieldcraft","zzzzzz-ash-lantern.cub",SpriteLantern02);
    int n=itemIndex(i);
    if(n<0 || kinCalling(i)>0) return -1; // a kin is drawn with Alpha's own model of its kind
    char file[32]; std::snprintf(file,sizeof file,"nf-item-%03d.cub",n);
    return nova::modelSlot("zz-nova-fieldcraft",file,SpriteIronNugget);
}
bool formula(const Item &i,Formula &f) {
    int n=itemIndex(i);
    if(n<FirstPattern) return false;
    int biome=biomeOfItem(n);
    if(n<Pairs) f.ingredients.push_back({goods(n-FirstPattern),1});
    else {
        int base=2*(n-Pairs);
        f.ingredients.push_back({goods(base),1}); f.ingredients.push_back({goods(base+1),1});
    }
    f.ingredients.push_back({goods(Herb+biome),1+(n>=Pairs)});
    f.workstationRequired=kinCalling(i)>0?kin::bench(i):patterns[shape(n)].bench;
    return true;
}
void learn(Creature &c) {
    if(!c.m_playerData) return;
    // Examination of a specimen teaches its cut and the paired pattern. Once
    // learnt, both entries survive selling the material and changing regions.
    // 2.2.15: gear another calling wears is taught as this calling's kin of it.
    for(const auto &tab:c.m_inventory.m_inventoryTabs) for(const auto &stack:tab) {
        int n=itemIndex(stack.item);
        if(stack.quantity<=0 || n<0 || n>=Count) continue;
        for(int recipe:{FirstPattern+n,Pairs+n/2}) {
            Item result=lesson(recipe,c.m_entityData.classType);
            if(!c.knowsFormula(result)) c.m_playerData->knownFormulas.push_back(result);
        }
    }
}
int kind(const plasma::Vector<3,int> &tag) {
    if((tag[2]&0xffff0000)==Wild) { int n=tag[2]&255; return n<Count?n:-1; }
    if(town_depths::marked(tag[2])) { int n=(tag[2]&255)-32; return n>=0 && n<60?n:-1; }
    if(tag[2]==wollay::ScarDenizen) {
        int n=(tag[1]>>8)-1;
        if(n>=0 && n<60) return n;
    }
    return -1;
}
void identify(Spawn &s,int n) {
    if(n<0 || n>=Count) return;
    s.race=species[n].rig; s.setName(species[n].name);
    if(town_depths::marked(s.questZone[2])) s.questZone[2]=(s.questZone[2]&~255)|(32+n);
    else if(s.questZone[2]==wollay::ScarDenizen) s.questZone[1]=(s.questZone[1]&255)|((n+1)<<8);
    else s.questZone[2]=Wild|n;
}
void dress(Spawn &s) {
    int n=kind(s.questZone); if(n<0) return;
    constexpr int arts[]={AbilityMonsterCharge,AbilityShellBlock,AbilityAmbush,AbilityRetreat,AbilityStomp,
                          AbilityForwardRoll,AbilityDashLeft,AbilityWaterSplash,AbilityDashRight,AbilityQuake};
    s.specialSkills.push_back(arts[n%10]);
    // Preserve the original skeleton, face and joint pivots. The outer keratin,
    // fungus or metal silhouette follows the same animated socket on both peers.
    if(n%10==0 || n%10==4) s.appearance.headScale*=1.12f;
    if(n%10==1 || n%10==9) s.appearance.chestScale*=1.12f;
    if(n%10==3 || n%10==6) s.appearance.wingScale*=1.16f;
}
Item catalogItem(int index) { return index>=0 && index<ItemCount?goods(index):Item(); }
void stockMineCounter(Inventory &inventory,int theme) {
    if(theme<0 || theme>=town_depths::ThemeCount)return;
    if(inventory.m_inventoryTabs.empty())inventory.m_inventoryTabs.resize(1);
    auto &old=inventory.m_inventoryTabs.front();
    std::vector<ItemStack> shelf;
    shelf.reserve(old.size()+mine_counter::Samples);
    for(int sample=mine_counter::Meal;sample<mine_counter::Samples;++sample) {
        ItemStack display;
        display.item=goods(mine_counter::item(theme,sample));
        display.quantity=1;
        shelf.push_back(display);
    }
    for(const auto &stack:old) {
        const int candidate=itemIndex(stack.item);
        bool regional=false;
        for(int sample=0;sample<mine_counter::Samples;++sample)
            if(candidate==mine_counter::item(theme,sample)){regional=true;break;}
        if(!regional)shelf.push_back(stack);
    }
    old.swap(shelf);
}
void provisions(Spawn &s,int biome) {
    if(biome>=0 && biome<town_depths::ThemeCount){stockMineCounter(s.inventory,biome);return;}
    if(biome<0 || biome>=10) return;
    // The outpost buys specimens at the ordinary trade window and cooks with
    // the same herbs the miners can gather from these slopes.
    s.inventory.add(catalogItem(FirstPattern+biome*10+5),0);
    s.inventory.add(catalogItem(FirstPattern+biome*10+7),0);
}
Item expeditionPrize(int biome,int townSeed,int level) {
    int pattern=Pairs+biome*5+int(caverns::hash(unsigned(townSeed),level,17)%5);
    Item item=goods(pattern);
    item.level=static_cast<short>(std::clamp(level,1,32000)); item.rarity=ItemRarityPurple;
    return item;
}
void harvest(Zone &z,int x,int y,int h,int biome) {
    if(x/256!=z.m_position[0] || y/256!=z.m_position[1]) return;
    Zone::ZoneItem item;
    item.item=goods(Herb+biome); item.position={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(h)+.25f};
    item.flags=1<<ZoneItemFlagGeneratedMaterial;
    item.rotation=float(caverns::hash(biome,x,y)%360); z.m_items.push_back(item);
}
void plots(World &w,Zone &z,const Region::Record &r) {
    if(!w.m_livingGeography || z.cell.kind!=Region::Cell::StructureNone || r.kind==Region::Record::SceneryCity) return;
    int zx=z.m_position[0],zy=z.m_position[1];
    auto key=caverns::hash(w.m_generationSeed,zx,zy);
    if(key%4) return;
    int bx=zx*256,by=zy*256;
    for(int probe=0;probe<14;++probe) {
        unsigned h=caverns::hash(key,probe,37);
        int x=bx+24+int(h%207),y=by+24+int((h>>11)%207);
        int ground=visibleFloor(w,z,x,y); if(ground<1) continue;
        const int biome=plotHabitat(w,z,x,y,ground);
        constexpr int candidates[][2]={{0,0},{2,0},{0,-2},{-2,0},{0,2},{3,2},{-3,-2}};
        int herbX=x,herbY=y,herbFloor=ground;
        for(const auto &offset:candidates) {
            const int xx=x+offset[0],yy=y+offset[1],zz=visibleFloor(w,z,xx,yy);
            if(zz>=1 && std::abs(zz-ground)<=2 && clearPlot(w,z,xx,yy,zz)) {
                herbX=xx;herbY=yy;herbFloor=zz;break;
            }
        }
        harvest(z,herbX,herbY,herbFloor+1,biome);
        for(int member=0;member<2;++member) {
            int px=x+4+member*5,py=y+2-member*5;
            int floor=visibleFloor(w,z,px,py); if(floor<1 || std::abs(floor-ground)>4) continue;
            bool supported=false;
            for(const auto &offset:candidates) {
                const int xx=px+offset[0],yy=py+offset[1],zz=visibleFloor(w,z,xx,yy);
                if(zz>=1 && std::abs(zz-ground)<=4 && clearPlot(w,z,xx,yy,zz)) {
                    px=xx;py=yy;floor=zz;supported=true;break;
                }
            }
            auto *s=new Spawn;
            // Zone saves address generated actors by ordinal.
            if(!supported){s->activeFrom=2;s->activeUntil=1;}
            s->hostilityType=HostilityEnemy; s->position={Fixed(px)+.5f,Fixed(py)+.5f,Fixed(floor+1)};
            s->spawnRadius=54.f; s->level=std::max(1,r.level)+member;
            identify(*s,rarity::pickSpecies(biome,caverns::hash(h,member,biome)));
            z.m_spawns.push_back(s);
        }
        break;
    }
}
void drop(World &w,Creature &victim,Creature *owner,std::set<Zone*> *changed) {
    int n=kind(victim.m_entityData.questZone);
    if(n>=0 && !w.m_client && victim.m_entityData.hostilityType==HostilityEnemy)
        w.dropReservedItem(goods(n),victim.m_entityData.position,0.f,1.f,changed,owner);
}
namespace {
float square(float x){return x*x;}
bool danger(int pattern,float along,float cross,float reach) {
    const float r=along*along+cross*cross;
    switch(pattern) {
    case 0:return along>0 && along<12 && std::abs(cross)<1.6f;
    case 1:return r>16 && r<70;
    case 2:return square(along-reach)+cross*cross<11;
    case 3:return along>0 && along<10 && std::abs(cross)<.6f+.54f*along;
    case 4:return r<110 && (std::abs(along)<1.3f || std::abs(cross)<1.3f);
    case 5:return along>0 && along<10 && std::abs(cross-2.8f*std::sin(along*.48f))<1.8f;
    case 6:return along>0 && along<12 && std::abs(std::abs(cross)-.48f*along)<1.3f;
    case 7:return square(along-reach)+cross*cross<23 && square(along-reach)+cross*cross>3;
    case 8:return r<115 && std::abs(std::abs(cross)-3)<1.4f;
    default:return r<7 || (r>40 && r<80);
    }
}
bool clearRay(World &w,const Point &from,const Point &to) {
    // Alpha's block-face traversal covers all three axes, including a shot
    // straight through a ceiling. Callers supply real endpoints in open air.
    return w.inRange(from,to,false,26.f);
}
void dust(ServerUpdates &out,const Point &p,int biome,int count) {
    ServerUpdates::ParticlePacket mark;
    mark.position=p; mark.acceleration={0,0,.8f};
    mark.color={colors[biome][0]/255.f,colors[biome][1]/255.f,colors[biome][2]/255.f,.78f};
    mark.count=count; mark.size=.23f; mark.type=ParticleGlow; mark.spread=.28f;
    out.particles.push_back(mark);
}
}
#include "CavernGuard.inl"
namespace {
void fieldPose(Creature &animal,int duration,ServerUpdates &out) {
    BuffPacket cue{};
    cue.sourceId=cue.targetId=cue.buff.sourceId=animal.m_id;
    cue.buff.type=PoseSignal;
    cue.buff.timeRemaining=duration;
    animal.setBuff(cue.buff);
    out.buffs.push_back(cue);
}

// Grounded fragments inherit their colour from the surface they actually strike.
void contactMaterial(World &world,const Point &spot,int biome,int pattern,float forward,float side,
                     ServerUpdates::ParticlePacket &p) {
    const auto foot=toBlock(spot);
    const Block &block=world.getBlock(foot[0],foot[1],foot[2]-1,nullptr);
    const int type=block.blockType();
    if(type==BlockWater) {
        p.type=ParticleFishingRipple;
        p.size=(pattern==2 || pattern==9)?.72f:.43f;
        p.acceleration={0,0,0};p.spread=0;p.count=1;p.color={.57f,.77f,.78f,.74f};
        return;
    }
    const float r=block.color[0]/255.f,g=block.color[1]/255.f,b=block.color[2]/255.f;
    const bool soft=type==BlockSnow || type==BlockSand || biome==5 || biome==6 || biome==9;
    const bool chaff=type!=BlockSnow && type!=BlockSand && (biome==5 || biome==6 || biome==9);
    p.type=chaff?ParticleLeaf:ParticleLitCube;
    p.color={.68f*r+.32f*colors[biome][0]/255.f,.68f*g+.32f*colors[biome][1]/255.f,
             .68f*b+.32f*colors[biome][2]/255.f,soft?.78f:1.f};
    p.size=type==BlockSand?.085f:type==BlockSnow?.13f:biome==1?.10f:.16f;
    const float lift=type==BlockSand?.45f:type==BlockSnow?.78f:biome==4?1.8f:1.35f;
    const float scatter=pattern==0 || pattern==6?.56f:pattern==3 || pattern==8?.36f:.23f;
    p.acceleration={forward*scatter,side*scatter,lift};
    p.count=soft?3:2;p.spread=soft?.29f:.43f;
}

void fieldMarks(World &w,const Point &origin,float dx,float dy,float reach,int speciesIndex,bool land,
                ServerUpdates &out) {
    const int pattern=speciesIndex%10,biome=speciesIndex/10;
    // Trace the actual centerline or perimeter of each shape. Narrow wakes,
    // split forks and the hollow middle of the well survive any heading.
    auto mark=[&](float along,float across) {
        if(!danger(pattern,along,across,reach))return;
        Point spot;
        if(!plottedFloor(w,origin,along*dx-across*dy,along*dy+across*dx,spot))return;
        dust(out,spot,biome,land?2:1);
        auto &dust=out.particles.back();
        dust.size=land?.28f:.19f;
        dust.acceleration={land?.42f*(along*dx-across*dy):0.f,
                           land?.42f*(along*dy+across*dx):0.f,land?2.5f:.7f};
        if(land)contactMaterial(w,spot,biome,pattern,along*dx-across*dy,along*dy+across*dx,dust);
    };
    if(pattern==1 || pattern==2 || pattern==7 || pattern==9) {
        const float center=pattern==2 || pattern==7?reach:0.f;
        const float radius=pattern==1?6.1f:pattern==2?2.7f:pattern==7?3.2f:7.5f;
        for(int i=0;i<16;++i) {
            const float t=i*.39269908f;
            mark(center+radius*std::cos(t),radius*std::sin(t));
        }
        if(pattern==2 || pattern==9)mark(center,0);
        return;
    }
    for(int step=1;step<=11;step+=2) {
        const float a=float(step);
        switch(pattern) {
        case 0:mark(a,0);break;
        case 3:mark(a,-.46f*a);mark(a,0);mark(a,.46f*a);break;
        case 4:mark(a,0);mark(-a,0);mark(0,a);mark(0,-a);break;
        case 5:mark(a,2.8f*std::sin(a*.48f));break;
        case 6:mark(a,-.48f*a);mark(a,.48f*a);break;
        case 8:mark(a,-3);mark(a,3);mark(-a,-3);mark(-a,3);break;
        }
    }
}
}

void encounter(World &w,Creature &c,int elapsed,ServerUpdates &out,std::set<Zone*> &changed) {
    const auto &q=c.m_entityData.questZone;
    if(w.m_livingGeography && town_depths::marked(q[2]) && town_depths::roleOf(q[2])==town_depths::Sentinel) {
        int d=town_depths::floorOf(q[2])+1,biome=town_depths::themeOf(q[2]);
        if(town_depths::townSentinel(q[2]))town_depths::keeperAnswer(w,c,elapsed,out);
        if(biome<6)guardTurn(w,c,d,biome,false,elapsed,out,changed);
        return;
    }
    if(w.m_livingGeography && q[2]==wollay::ScarGuardian && q[1]>=0 && (q[1]&255)<6) {
        guardTurn(w,c,std::abs(q[0]),q[1]&255,q[0]>0,elapsed,out,changed);return;
    }
    int n=kind(c.m_entityData.questZone);
    if(n<0 || w.m_client || c.m_entityData.hp<=0) return;
    int pattern=n%10,biome=n/10;
    if(c.m_entityData.stunTime>0) {
        if(c.m_fieldcraftTime>0)fieldPose(c,0,out);
        c.m_fieldcraftTime=-650;
        return;
    }
    if(c.m_fieldcraftTime<0) { c.m_fieldcraftTime=std::min(0,c.m_fieldcraftTime+elapsed); return; }
    if(!c.m_fieldcraftTime) {
        if(c.m_aggro.empty()) return;
        Creature *target=nullptr; float best=-1.f;
        for(const auto &enemy:c.m_aggro) {
            auto *p=w.creatureByID(enemy.first);
            if(!p || p->m_entityData.hostilityType!=HostilityPlayer || p->m_entityData.hp<=0) continue;
            auto off=plasma::Vector<3,float>(footPosition(*p)-footPosition(c));
            if(off.squaredLength()>156 || std::abs(off[2])>5 || !clearRay(w,c.m_entityData.position,p->m_entityData.position)) continue;
            if(enemy.second>best) { best=enemy.second; target=p; }
        }
        if(!target) { c.m_fieldcraftTime=-420; return; }
        c.m_fieldcraftOrigin=footPosition(c); c.m_fieldcraftAim=footPosition(*target);
    }
    auto delta=plasma::Vector<3,float>(c.m_fieldcraftAim-c.m_fieldcraftOrigin);
    float len=std::sqrt(square(delta[0])+square(delta[1]));
    float dx=len>.1f?delta[0]/len:1.f,dy=len>.1f?delta[1]/len:0.f;
    if(!c.m_fieldcraftTime) {
        static constexpr tell::Gesture gestures[] = {tell::Stamp,tell::Rend,tell::Scoop,tell::Beat,tell::Breathe,
            tell::SweepBody,tell::Stab,tell::CastDown,tell::Bristle,tell::Discharge};
        tell::bodyMotion(&out,c,gestures[pattern],fieldWindup(pattern));

        fieldPose(c,fieldWindup(pattern)+FieldRecovery,out);
        constexpr int sounds[]={SoundMagic02,SoundSpikeTrap,SoundWatersplash,SoundChannelHit,SoundFireHit,
                                SoundLichScream,SoundWatersplash,SoundMagic02,SoundSpikeTrap,SoundChannelHit};
        ServerUpdates::SoundPacket cue;
        cue.position=plasma::Vector<3,float>(c.m_fieldcraftOrigin); cue.sound=sounds[biome];
        cue.volume=.42f; cue.pitch=.74f+pattern*.034f; cries::voiceCue(c,cue.sound,cue.pitch); out.sounds.push_back(cue);
    }
    // 2.2.18 (the player: "the ground circle aoe attacks ... no indicator that it's happening or when it causes damage"):
    // the struck ground as a decal that fills over the wind-up and flashes as it lands (FoeTelegraph.h Stroke;
    // the client rebuilds danger() cell by cell, FoeTelegraphFx.h fieldDanger).
    const float fieldHeading=std::atan2(dy,dx),fieldPack=float((pattern&15)|(1<<23));
    // 2.2.20: the mark shows for the last tell::markWindow of the wind-up (short at high level and difficulty).
    const int fieldWindow=tell::markWindow(c,fieldWindup(pattern)),fieldLeft=fieldWindup(pattern)-c.m_fieldcraftTime;
    const bool remoteGround = pattern==1 || pattern==2 || pattern==4 || pattern==7 || pattern==8 || pattern==9;
    // 2.2.222 (the player: ground marks only for big specials): an ordinary field species' stroke winds up with its
    // gesture and the outline flash; only a boss-like or heavy body lays its decal on the ground.
    const bool groundShown = remoteGround && (tell::bossLike(c) || tell::heavyBody(c));
    // Patch 701: what the stroke is made of, by the species' ground (FieldMaterialSound.h voices).
    static constexpr int fieldStuffs[10]={tell::Stone,tell::Spark,tell::Water,tell::Thorn,tell::Fire,tell::Dust,
                                          tell::Wind,tell::Frost,tell::Dust,tell::Thorn};
    const int fieldStuff=fieldStuffs[(biome%10+10)%10];
    if (groundShown && fieldLeft<=fieldWindow && (c.m_fieldcraftTime==0 || fieldLeft+std::max(elapsed,1)>fieldWindow ||
                                  c.m_fieldcraftTime/100!=(c.m_fieldcraftTime+std::max(elapsed,1))/100))
        tell::mark(&out,tell::Stroke,c.m_fieldcraftOrigin,std::max(len,.1f),
            std::clamp(1.f-float(fieldLeft)/float(std::max(1,fieldWindow)),0.f,1.f),fieldHeading,fieldPack,
            colors[biome][0]/255.f,colors[biome][1]/255.f,colors[biome][2]/255.f,tell::clarity(c),fieldStuff);
    if(fieldLeft>tell::FlashLeadMs && fieldLeft-std::max(elapsed,1)<=tell::FlashLeadMs)
        tell::flashBody(&out,c,w.getClock()); // 2.2.20: its outline flashes as it lets go
    // Patch 701 (the player: thrown attacks were choppy): what it sends down its lane leaves once, as one flight that
    // every client draws each frame, where a prop used to be re-sent every 65 ms.
    if (!remoteGround && fieldLeft > 0 &&
        ((fieldLeft > 230 && fieldLeft-std::max(elapsed,1) <= 230) || (c.m_fieldcraftTime == 0 && fieldLeft <= 230))) {
        const int rays = pattern == 3 || pattern == 6 ? 2 : 1;
        for (int j=0; j<rays; ++j) {
            const float reach = 11.f, side = rays==2 ? reach*.48f*(j ? -1.f : 1.f) : 0.f;
            Point from=c.m_fieldcraftOrigin, to=c.m_fieldcraftOrigin;
            from[0]+=Fixed(dx*c.m_entityData.appearance.size[0]*.35f); from[1]+=Fixed(dy*c.m_entityData.appearance.size[0]*.35f);
            from[2]+=Fixed(.35f+c.m_entityData.appearance.size[2]*.6f);
            to[0]+=Fixed(dx*reach-dy*side); to[1]+=Fixed(dy*reach+dx*side); to[2]+=Fixed(.35f);
            tell::hurl(&out,pattern==6?tell::BodyStinger:tell::BodyGlob,pattern==6?int(tell::Sting):fieldStuff,from,to,
                       std::min(fieldLeft,230),pattern==6?.34f:.3f,0.f,
                       colors[biome][0]/255.f,colors[biome][1]/255.f,colors[biome][2]/255.f);
        }
    }
    c.m_fieldcraftTime+=std::max(elapsed,1);
    if(c.m_fieldcraftTime<fieldWindup(pattern)) return;
    // Patch 701: every stroke that reaches the ground throws it up where it lands; only the big bodies raise it
    // in standing columns.
    if (remoteGround) tell::flash(&out,tell::Stroke,c.m_fieldcraftOrigin,std::max(len,.1f),fieldHeading,fieldPack,
        colors[biome][0]/255.f,colors[biome][1]/255.f,colors[biome][2]/255.f,tell::clarity(c),fieldStuff,0,
        groundShown?0:int(tell::SurfaceOnly));
    if (remoteGround) fieldMarks(w,c.m_fieldcraftOrigin,dx,dy,len,n,true,out);
    ServerUpdates::SoundPacket release{};
    release.position=plasma::Vector<3,float>(pattern==2 || pattern==7?c.m_fieldcraftAim:c.m_fieldcraftOrigin);
    release.sound=field_sound::Stone+biome;
    release.volume=.41f;release.pitch=.86f+.032f*pattern;
    out.sounds.push_back(release);
    for(const auto &entry:c.m_aggro) {
        auto *p=w.creatureByID(entry.first);
        if(!p || p->m_entityData.hostilityType!=HostilityPlayer || p->m_entityData.hp<=0 ||
           p->m_entityData.rollTime>0 || p->m_entityData.binaryToggles.dodge) continue;
        auto off=plasma::Vector<3,float>(footPosition(*p)-c.m_fieldcraftOrigin);
        if(std::abs(off[2])>4 || !danger(pattern,off[0]*dx+off[1]*dy,-off[0]*dy+off[1]*dx,len) ||
           !clearRay(w,aboveFeet(c.m_fieldcraftOrigin,breathHeight(c)),aboveFeet(footPosition(*p),breathHeight(*p)))) continue;
        const float strength=std::max(1.f,c.attackPower()*(.9f+.08f*(pattern%4)));
        dust(out,p->m_entityData.position,biome,5);
        w.attackCreature(p,&c,strength,false,biome==2 || biome==8,0.f,p->m_entityData.position,
                         {dx,dy,biome==2?.42f:.07f},&out,&changed,elementalPulse(n),
                         guard::GroundPulse,nullptr,true);
    }
    // 2.2.222: rarer (was 5.4-8.6 s; the player: enemies used their area attacks "way too often").
    c.m_fieldcraftTime=-7600-int(caverns::hash(unsigned(c.m_id),pattern,biome)%4000);
}
}} // namespace cube::fieldcraft
#include "Mycology.inl"
// Hostile settlements in the wild (WildCamps.h), after the Mushroom Woods' own.
#include "WildCamps.inl"
// 2.2.15: townspeople who know of real places out in the country (TownRumors.h), host side.
#include "TownRumors.inl"
