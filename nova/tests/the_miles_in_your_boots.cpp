#include "cube/BootWear.h"
#include "cube/BootToe.h"
#include "cube/SmithTempers.h"
#include "cube/SkillTree.h"
#include <cstdio>
#include <cstdlib>
#include <vector>
using namespace cube;
static void check(bool ok,const char *name){if(!ok){std::fprintf(stderr,"Failed: %s\n",name);std::exit(1);}}
int main(){
    Item boots;boots.category=ItemCategoryFeet;boots.material=ItemMaterialLinen;boots.modifier=177;
    Item prior;float miles=0.f;boot_wear::walk(boots,prior,miles,0);
    for(int i=0;i<19;++i)boot_wear::walk(boots,prior,miles,9);
    check(boot_wear::miles(boots)==19 && (boots.formulaCategory&3)==0,"no early scuff");
    boot_wear::walk(boots,prior,miles,9);check(boot_wear::miles(boots)==20 && (boots.formulaCategory&3)==1,"first 180 blocks");
    boot_wear::walk(boots,prior,miles,7);Item fresh;fresh.category=ItemCategoryFeet;fresh.modifier=192;
    boot_wear::walk(fresh,prior,miles,4);check(!miles && !fresh.formulaCategory,"swapping does not charge another pair");
    boot_wear::walk(fresh,prior,miles,62);check(!miles && !fresh.formulaCategory,"relocation ignored");
    for(int legacy=1;legacy<=3;++legacy){
        Item old=boots;old.formulaCategory=int(boot_wear::Plain)|legacy;check(boot_wear::miles(old)==20*legacy,"older boots");
    }
    for(int t=0;t<smithy::TemperCount;++t)for(int worn=0;worn<=60;++worn) {
        Item b=boots;b.formulaCategory=boot_wear::stamp(0,worn);smithy::stamp(b,t,3,true,2);
        check(smithy::grade(b)==3 && smithy::temper(b)==t && smithy::rarityRaised(b) &&
              smithy::reforges(b)==2 && boot_wear::miles(b)==worn,"tempered boots preserve fields");
        smithy::setTemper(b,smithy::Rime,2);check(boot_wear::miles(b)==worn && smithy::grade(b)==2,"second temper");
    }
    Item foreign=boots;foreign.formulaCategory=37221;check(boot_wear::stamp(37221,45)==37221 && boot_wear::identity(foreign)==37221,"other item metadata");
    Creature p(11);p.m_playerData=new Creature::PlayerData;
    Item newPair=boots;newPair.formulaCategory=0;
    p.m_playerData->skills.bought[0].hash=skill_tree::itemHash(newPair);p.m_playerData->skills.bought[0].paid=19;
    check(skill_tree::sellPrice(p,boots,75)==19,"discount receipt still applies after walking");
    p.m_playerData->skills.bought[0].hash=skill_tree::itemHashWithFormula(boots,int(boot_wear::Plain)|2);
    check(skill_tree::sellPrice(p,boots,75)==19,"old receipt for an already worn pair");
    Sprite model(nullptr,false);model.m_deferMesh=true;using V=plasma::Vector<3,unsigned char>;
    std::vector<V> voxels(64,V(0,0,0));voxels[(1*4+0)*4+1]={255,0,0};voxels[(1*4+1)*4+1]={99,85,63};
    model.setVoxels(4,4,4,voxels.data(),false);plasma::Vector<3,int> at;
    check(boot_wear::toe(model,at) && at==plasma::Vector<3,int>(1,1,1),"toe face under recessed upper and marker");
    std::puts("PASS: per-pair milestones, swaps, old scuffs, relocation, all smith tempers and saved wear levels, old and new sale receipts, and a real toe face.");
}
