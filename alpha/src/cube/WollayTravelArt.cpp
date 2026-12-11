#include "cube/Fieldcraft.h"
#include "cube/FieldAnatomy.h"
#include "cube/FieldBodies.h"
#include "cube/LowerCourtTools.h"
#include "cube/DeepTownWorks.h"
#include "cube/TownDepths.h"
#include <cmath>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <map>
#include "cube/WollayScar.h"
#include "cube/ScarWorks.h"
#include "cube/WollayTravelArt.h"
#include "cube/LivingCompanions.h" // 2.2.39: a settled trail pet's crest
#include "cube/GameController.h"
#include "cube/QuickBelt.h"
#include "cube/CubeShader.h"
#include "cube/SpriteIds.h"
#include "cube/Sprite.h"
#include "Nova.h"

namespace cube { namespace travel {
namespace {
using Matrix=plasma::Matrix<float>;
bool attach(GameController &g,const Matrix &anchor,const Matrix &view,int id,float x,float y,float z,
            float width,float depth,float height,float pitch=0,float heading=0) {
    auto *s=g.m_world.m_spriteManager.sprite(id);
    if(!s || !s->sizeX() || !s->sizeY() || !s->sizeZ()) return false;
    Matrix m=anchor; m.translate(x,y,z); m.rotateX(pitch); m.rotateZ(heading);
    m.scale(width/s->sizeX(),depth/s->sizeY(),height/s->sizeZ());
    m.translate(-s->sizeX()*.5f,-s->sizeY()*.5f,-s->sizeZ()*.5f);
    g.m_shader->setMatrices(m,view,g.m_projectionMatrix); s->draw();
    return true;
}
// 2.2.17 (the player: "the potions on the hips of my character are half glitched into my body at all
// times"): the hip loops sat at a fixed 4.85 / 4.8 units from the chest's centre, inside a body ten
// units wide (Alpha's bodies are 10 to 16 wide, more in armour). The torso is measured instead: the
// half width and half depth its voxels reach around the belt's height, per chest model (race, gender
// and the armour worn), cached by sprite.
struct Girth { float halfX=5.f,halfY=4.f; };
Girth girth(Sprite *chest,float lift) {
    static std::map<std::pair<const Sprite *,int>,Girth> cache;
    Girth out;
    if(!chest || chest->sizeX()<=0 || chest->sizeY()<=0 || chest->sizeZ()<=0) return out;
    const int band=int(std::floor(lift*4.f));
    const auto key=std::make_pair(static_cast<const Sprite *>(chest),band);
    auto found=cache.find(key);
    if(found!=cache.end()) return found->second;
    const float cx=chest->sizeX()*.5f,cy=chest->sizeY()*.5f,cz=chest->sizeZ()*.5f;
    const int z0=(std::max)(0,int(std::floor(cz+lift-1.5f))),z1=(std::min)(chest->sizeZ()-1,int(std::ceil(cz+lift+1.5f)));
    const plasma::Vector<3,unsigned char> empty(0,0,0);
    float hx=0.f,hy=0.f;
    for(int z=z0;z<=z1;++z) for(int y=0;y<chest->sizeY();++y) for(int x=0;x<chest->sizeX();++x)
        if(chest->voxel(x,y,z)!=empty) {
            hx=(std::max)(hx,(std::max)(cx-float(x),float(x+1)-cx));
            hy=(std::max)(hy,(std::max)(cy-float(y),float(y+1)-cy));
        }
    if(hx>0.f) { out.halfX=hx; out.halfY=hy; }
    if(cache.size()>256) cache.clear();
    cache[key]=out;
    return out;
}
// 2.2.18 (the player: "now the potion on my belt is sticking a little bit too far out"): the 2.2.17 hip item
// put the edge of its model's box a quarter unit off the measured hip, but an item model's box has
// empty margins (a potion's glass fills the middle of it), so the visible item floated a unit or more
// off the belt. The voxels it really fills are measured once per model, and that solid's inner face
// is laid on the belt's outer surface.
struct Solid { float x0=0,x1=0,y0=0,y1=0,z0=0,z1=0; bool any=false; };
Solid solid(Sprite *s) {
    static std::map<const Sprite *,std::pair<plasma::Vector<3,int>,Solid>> cache;
    Solid out;
    if(!s || s->sizeX()<=0 || s->sizeY()<=0 || s->sizeZ()<=0 || !s->m_voxels) return out;
    const plasma::Vector<3,int> size(s->sizeX(),s->sizeY(),s->sizeZ());
    auto found=cache.find(s);
    if(found!=cache.end() && found->second.first==size) return found->second.second;
    int lo[3]={size[0],size[1],size[2]},hi[3]={-1,-1,-1};
    for(int z=0;z<size[2];++z) for(int y=0;y<size[1];++y) for(int x=0;x<size[0];++x)
        if(!s->isEmpty(&s->voxel(x,y,z),s->m_showMarkers)) {
            lo[0]=(std::min)(lo[0],x); hi[0]=(std::max)(hi[0],x);
            lo[1]=(std::min)(lo[1],y); hi[1]=(std::max)(hi[1],y);
            lo[2]=(std::min)(lo[2],z); hi[2]=(std::max)(hi[2],z);
        }
    if(hi[0]>=0) {
        out.any=true;
        out.x0=float(lo[0]); out.x1=float(hi[0]+1);
        out.y0=float(lo[1]); out.y1=float(hi[1]+1);
        out.z0=float(lo[2]); out.z1=float(hi[2]+1);
    }
    // A model still loading reads empty: measured again next time rather than remembered as empty.
    if(!out.any) return out;
    if(cache.size()>256) cache.clear();
    cache[s]=std::make_pair(size,out);
    return out;
}
// An item hung on the belt's right side: its longest side size units (as 2.2.17), its filled voxels'
// inner face on the belt's surface (surface units from the chest's centre), centred fore-aft on y and
// vertically on z.
bool hangOnBelt(GameController &g,const Matrix &anchor,const Matrix &view,Sprite *s,float surface,float y,float z,float size) {
    if(!s || !s->sizeX() || !s->sizeY() || !s->sizeZ()) return false;
    const Solid fill=solid(s);
    if(!fill.any) return false;
    const float longest=float((std::max)(s->sizeX(),(std::max)(s->sizeY(),s->sizeZ())));
    const float k=size/longest;
    Matrix m=anchor; m.translate(surface,y,z);
    m.scale(k,k,k);
    // Model units: the filled box's inner (-x) face at the origin, its y and z middle on the anchor.
    m.translate(-fill.x0,-(fill.y0+fill.y1)*.5f,-(fill.z0+fill.z1)*.5f);
    g.m_shader->setMatrices(m,view,g.m_projectionMatrix); s->draw();
    return true;
}
void recordFieldPart(GameController &g,Creature &c,int index,const char *group,
                     const char *bone,int channel,int slot,const Matrix &joint) {
    static const char *path=std::getenv("NOVA_QA_FIELD_ANATOMY");
    if(!path || !*path)return;
    static std::map<std::pair<long long,int>,int> last;
    const int now=g.m_world.m_clock;
    if(last.size()>512)last.clear();
    const auto key=std::make_pair(static_cast<long long>(c.m_id),channel);
    auto found=last.find(key);
    if(found!=last.end() && now>=found->second && now-found->second<1100)return;
    last[key]=now;
    static std::FILE *log=[&]() {
        auto *file=std::fopen(path,"a+");
        if(!file)return file;
        std::fseek(file,0,SEEK_END);
        if(std::ftell(file)==0)std::fputs("clock_ms\tid\tgroup\tindex\trace\thead\tchest\tjoint\tslot\tability\tbasis_xx\tbasis_xy\tbasis_xz\theading_deg\tview_dx\tview_dy\tview_dz\n",file);
        return file;
    }();
    if(!log)return;
    const auto &e=c.m_entityData;
    const auto viewOffset=g.m_cameraPosition-e.position;
    std::fprintf(log,"%d\t%lld\t%s\t%d\t%d\t%d\t%d\t%s\t%d\t%d\t%.7f\t%.7f\t%.7f\t%.4f\t%.4f\t%.4f\t%.4f\n",
        now,static_cast<long long>(c.m_id),group,index,e.race,e.appearance.headModel,
        e.appearance.chestModel,bone,slot,
        int(e.currentAbility),joint(0,0),joint(1,0),joint(2,0),e.rotation[2],
        float(viewOffset[0]),float(viewOffset[1]),float(viewOffset[2]));
    std::fflush(log);
}
}
void wear(GameController &g,Creature &c,Creature::AnimationState &pose,const Matrix &view,bool cameraInside) {
    const auto &q=c.m_entityData.questZone;
    if(g.m_world.m_livingGeography && town_depths::townSentinel(q[2])) {
        const int court=deep_work::born(town_depths::floorOf(q[2]),town_depths::themeOf(q[2]),c.m_entityData.race);
        if(court<0 || cameraInside)return;
        const auto &tool=keeper_tools::tools[court];
        const int slot=nova::modelSlot("zz-nova-fieldcraft",tool.filename,-1);
        if(slot<0)return;
        auto wearTool=[&](Sprite *bone,const Matrix &joint,const char *name,int channel) {
            if(!bone)return;
            const float x=float(bone->sizeX()),y=float(bone->sizeY()),z=float(bone->sizeZ());
            if(x<=0 || y<=0 || z<=0)return;
            Matrix pivot=joint;
            pivot.translate(x*.5f,y*.5f,z*.5f);
            if(attach(g,pivot,view,slot,x*tool.side,y*tool.fore,z*tool.lift,
                      x*tool.width,y*tool.depth,z*tool.height))
                recordFieldPart(g,c,court,"mine-tool",name,channel,slot,joint);
        };
        using keeper_tools::Mount;
        switch(tool.mount) {
        case Mount::Head:wearTool(pose.m_headSprite,pose.m_headMatrix,"head",0);break;
        case Mount::Chest:wearTool(pose.m_chestSprite,pose.m_chestMatrix,"chest",0);break;
        case Mount::Hands:
            wearTool(pose.m_handsSprite,pose.m_leftHandMatrix,"left-hand",1);
            wearTool(pose.m_handsSprite,pose.m_rightHandMatrix,"right-hand",2);
            break;
        case Mount::LeftHand:wearTool(pose.m_handsSprite,pose.m_leftHandMatrix,"left-hand",1);break;
        case Mount::RightHand:wearTool(pose.m_handsSprite,pose.m_rightHandMatrix,"right-hand",2);break;
        }
        return;
    }
    const int work=q[2]==wollay::ScarGuardian && q[0]>0?scarworks::read(q[1]):-1;
    const int wild=fieldcraft::kind(q);
    // A species with a body of its own (FieldBodies.h) no longer wears the stand-in crest.
    if(work<0 && field_bodies::has(wild))return;
    if(work>=0 || wild>=0) {
        if(cameraInside)return;
        const bool court=work>=0;
        const bool head=court?field_anatomy::headKeepsake(work):field_anatomy::headStudy(wild);
        const auto &body=c.m_entityData.appearance;
        const auto fit=field_anatomy::native(head,body.headModel,body.chestModel,court,wild);
        if(fit.joint==field_anatomy::Joint::None)return;
        const bool onHead=fit.joint==field_anatomy::Joint::Head;
        auto *bone=onHead?pose.m_headSprite:pose.m_chestSprite;
        // A temporarily hidden joint stays hidden with its attached shell.
        if(!bone)return;
        const float x=float(bone->sizeX()),y=float(bone->sizeY()),z=float(bone->sizeZ());
        if(x<=0 || y<=0 || z<=0)return;
        const int slot=court?nova::modelSlot("zz-nova-fieldcraft",scarworks::modelFile(work),-1):
            nova::modelSlot("zz-nova-fieldcraft",fieldcraft::species[wild].model,-1);
        if(slot<0)return;
        const Matrix &joint=onHead?pose.m_headMatrix:pose.m_chestMatrix;
        Matrix pivot=joint;
        pivot.translate(x*.5f,y*.5f,z*.5f);
        if(attach(g,pivot,view,slot,0,y*fit.fore,z*fit.lift,x*fit.breadth,y*fit.length,z*fit.height))
            recordFieldPart(g,c,court?work:wild,court?"court":"wild",onHead?"head":"chest",0,slot,joint);
        return;
    }
    // 2.2.39 (companion bonds): a trail pet settled into its variant carries a small crest along its back,
    // the same four voxel crests a bonded slime wears (geode facets, cinders, a storm tuft, a star), sized to
    // the pet's own torso so a bunny's is small and a wolf's reads from a distance.
    if(c.m_entityData.hostilityType==HostilityPet && !wollay::slimeRace(c.m_entityData.race)) {
        if(cameraInside || !pose.m_chestSprite ||
           plasma::Vector<3,float>(g.m_cameraPosition-c.sightPosition()).squaredLength()>48.f*48.f) return;
        const auto form=wollay::companionForm(g.m_world,c);
        if(form==wollay::SlimeForm::Young) return;
        static const int crests[5]={-1,
            nova::modelSlot("wollay-quests","zz-travel-facet.cub",SpriteIceCrystal),
            nova::modelSlot("wollay-quests","zz-travel-coal.cub",SpriteGolemEmberHand),
            nova::modelSlot("wollay-quests","zz-travel-storm.cub",SpriteCloud02),
            nova::modelSlot("wollay-quests","zz-travel-star.cub",SpriteStars)};
        Sprite *body=pose.m_chestSprite;
        auto *crest=g.m_world.m_spriteManager.sprite(crests[int(form)]);
        const float x=float(body->sizeX()),y=float(body->sizeY()),z=float(body->sizeZ());
        if(!crest || !crest->sizeX() || !crest->sizeY() || !crest->sizeZ() || x<=0 || y<=0 || z<=0) return;
        Matrix anchor=pose.m_chestMatrix;
        anchor.translate(x*.5f,y*.5f,z*.5f);
        const float span=x*.46f,k=span/float(crest->sizeX());
        const float depth=float(crest->sizeY())*k,height=float(crest->sizeZ())*k;
        // Rooted a third of its height into the top of the back, a little behind the shoulders.
        attach(g,anchor,view,crests[int(form)],0,-y*.08f,z*.5f+height*.2f,span,depth,height);
        return;
    }
    if(!g.m_world.m_hasMarketWard || c.m_entityData.hostilityType!=HostilityPlayer || cameraInside ||
       !pose.m_chestSprite || plasma::Vector<3,float>(g.m_cameraPosition-c.sightPosition()).squaredLength()>42*42) return;
    Matrix anchor=pose.m_chestMatrix;
    anchor.translate(pose.m_chestSprite->sizeX()*.5f,pose.m_chestSprite->sizeY()*.5f,pose.m_chestSprite->sizeZ()*.5f);
    // A real pack at the back of the native torso follows crouching and walking.
    attach(g,anchor,view,SpriteBackpack,0,-4.6f,1.0f,7.8f,3.8f,7.f);
    static const int dial=nova::modelSlot("wollay-quests","zz-travel-dial.cub",SpriteCompass2);
    static const int needle=nova::modelSlot("wollay-quests","zz-travel-needle.cub",SpriteCompass2);
    static const int belt=nova::modelSlot("wollay-quests","zz-travel-belt.cub",SpriteBackpack);
    attach(g,anchor,view,dial,1.4f,-6.6f,2.5f,3.5f,3.5f,.7f,90.f);
    attach(g,anchor,view,needle,1.4f,-7.02f,2.5f,2.25f,2.25f,.2f,90.f,-c.m_entityData.rotation[2]);
    // The belt hugs the measured waist; the hip item hangs just outside it.
    const Girth waist=girth(pose.m_chestSprite,-2.5f);
    const float beltWidth=(std::max)(10.2f,2.f*waist.halfX+.4f);
    attach(g,anchor,view,belt,0,0,-2.5f,beltWidth,(std::max)(8.2f,2.f*waist.halfY+.4f),1.3f);
    // 2.2.18: the hip item rests on the belt's outer face (the belt model's rim is its outermost voxel
    // column), tucked a tenth of a unit into it so it reads as hung from the belt, never floating.
    const float beltSurface=beltWidth*.5f-.1f;
    const Girth hips=girth(pose.m_chestSprite,-2.8f);
    // 2.2.17 (the player: "I also would like if you changed that potion to whatever item I have in my quick
    // slot"): the right hip carries the quick slot's item (the ring menu's choice, as the hotbar shows
    // it), its own model at hip size, and nothing when the slot is empty. A peer's quick slot is not
    // sent in full, so another player shows the selected bottle family from the belt bits, or
    // nothing. The second, fixed bottle on the left hip is gone.
    const float side=hips.halfX+1.15f;
    if(&c==g.m_player) {
        if(!c.m_playerData)return;
        const auto slot=belt::find(c.m_inventory,c.m_entityData.level,c.m_playerData->quickChoice);
        if(slot[0]>=0) {
            const auto &stack=c.m_inventory.m_inventoryTabs[slot[0]][slot[1]];
            Sprite *item=g.m_world.m_spriteManager.itemSprite(&stack.item);
            if(item && item->sizeX()>0 && item->sizeY()>0 && item->sizeZ()>0)
                hangOnBelt(g,anchor,view,item,(std::max)(beltSurface,hips.halfX),.6f,-2.8f,3.2f);
        }
    } else {
        const int bottles[]={-1,SpriteLifePotion,SpriteCactusPotion,SpriteManaPotion};
        const unsigned worn=c.m_entityData.binaryToggles.beltGlass;
        if(bottles[worn&3]>=0) {
            // 2.2.18: hung on the belt like the traveler's own item (same snug face), when the bottle
            // model's voxels can be read; the stretched box of 2.2.17 otherwise.
            if(!hangOnBelt(g,anchor,view,g.m_world.m_spriteManager.sprite(bottles[worn&3]),
                           (std::max)(beltSurface,hips.halfX),.6f,-2.8f,3.2f))
                attach(g,anchor,view,bottles[worn&3],side,.6f,-2.8f,1.9f,1.9f,3.2f);
        }
    }
}
} }

