#pragma once
#include "cube/SeaCountry.h"
#include "cube/World.h"
#include "cube/Spawn.h"
#include "cube/ReefFauna.h"
#include "cube/Tidewatch.h"
#include "cube/CreatureIds.h"
#include <algorithm>
#include "Nova.h"

namespace cube::reef {
inline void dress(Creature::EntityData &d) {
    const int k=kind(d.questZone[2]);if(k<0)return;
    const auto &a=animals[k];auto &body=d.appearance;
    static constexpr const char *models[]={
        "reef-ribbon-sawfin.cub","reef-urchin-puffer.cub","reef-glass-needle.cub","reef-amber-drake.cub",
        "reef-reef-scuttler.cub","reef-lantern-gulper.cub","reef-tide-snapper.cub","reef-copper-razorfish.cub",
        "reef-trenchjaw.cub","reef-sandbar-stalker.cub","reef-nerath.cub"};
    short &model=k==5?body.headModel:body.chestModel;
    model=short(nova::modelSlot("zz-nova-fieldcraft",models[k],model));
    body.size*=a.body;body.headScale*=a.body*a.head;body.chestScale*=a.body;
    body.tailScale*=a.body*a.tail;body.feetScale*=a.body;body.handsScale*=a.body;
    body.headPosition*=a.body;body.tailPosition*=a.body;
}
// Use the playable water. Sea columns often store only their rock and sand;
// World::getBlock supplies the water above the last stored voxel up to sea level.
template<class Read> inline int waterDepth(Read read, int base) {
    if (base > -1 || read(1).isSolid()) return 0;
    for (int z = 0; z >= (std::max)(base - 1, -384); --z) {
        const auto &block = read(z);
        if (block.isInterior()) return 0;
        if (block.blockType() != BlockWater) return block.isSolid() ? -z : 0;
    }
    return 0;
}
inline int waterDepth(World &world, Zone &zone, int x, int y) {
    const Field *field = world.getField(x,y,&zone);
    if (!field || !field->m_size) return 0;
    return waterDepth([&](int z) -> const Block & { return world.getBlock(x,y,z,&zone); }, field->m_baseZ);
}
inline int residentAt(int depth,unsigned colony) {
    constexpr int shallows[]={1,4,6,9};
    constexpr int shelves[]={0,2,3,4,7};
    constexpr int trenches[]={0,5,7,8};
    if (depth<=13) return shallows[colony%4];
    if (depth<=27) return shelves[colony%5];
    return trenches[colony%4];
}
inline int swimLevel(int kind,int depth,unsigned seed) {
    const int bed=1-depth;
    if(kind==4 || kind==9 || kind==1) return bed+1+int(seed%2);
    if(kind==8 || kind==5) return bed+2+int(seed%unsigned((std::max)(1,depth/3)));
    if(kind==Sovereign) return -depth/2;
    return -2-int(seed%unsigned((std::max)(1,(depth-4)*2/3)));
}
// Each column grows up from the local bed. Empty columns in a fan or a tube
// remain swimmable, and already solid terrain or a structure is never replaced.
inline void reefGarden(World &w, Zone &zone, int x,int y,int depth,unsigned seed) {
    const int form=int((seed>>13)%3), turn=int((seed>>17)%4);
    using RGB=plasma::Vector<3,unsigned char>;
    static const RGB stalks[]={{145,76,82},{129,94,56},{45,123,119}};
    static const RGB tips[]={{218,139,112},{211,164,78},{103,197,168}};
    auto grow=[&](int u,int v,int height) {
        const int xx=x+(turn==0?u:turn==1?-v:turn==2?-u:v);
        const int yy=y+(turn==0?v:turn==1?u:turn==2?-v:-u);
        const int local=waterDepth(w,zone,xx,yy);
        if(local<7 || std::abs(local-depth)>4) return;
        const int bed=1-local;
        for(int step=0;step<height && bed+step<-3;++step) {
            if(w.getBlock(xx,yy,bed+step,&zone).blockType()!=BlockWater) break;
            w.setBlock(xx,yy,bed+step,Block(step+1==height?tips[form]:stalks[form],BlockRock|(1<<BlockFlagUnderwater)),&zone);
        }
    };
    if(form==0) {
        for(int u=-5;u<=5;++u) grow(u,6+std::abs(u)/3,2+(5-std::abs(u))/2+(std::abs(u)%2)*2);
    } else if(form==1) {
        for(int tube=0;tube<3;++tube) {
            const int height=3+int((seed>>(tube*3))%4);
            const int u=tube*4-4,v=6+(tube%2)*3;
            for(int side:{-1,1}) { grow(u+side,v,height);grow(u,v+side,height-1); }
        }
    } else {
        for(int limb=-1;limb<=1;++limb)
            for(int i=0;i<5;++i) grow(limb*(2+i),5+i,2+(i%2)*2+int((seed>>(i+3))&1));
    }
}
inline void populate(World &w,Zone &z) {
    const int zx=z.m_position[0]*256,zy=z.m_position[1]*256;
    float cx,cy;sea::homeBay(w.m_generationSeed,zx,zy,&cx,&cy);
    auto seat=[&](int x,int y,int choice,unsigned h) {
        if(x<zx || x>=zx+256 || y<zy || y>=zy+256)return false;
        const int depth=waterDepth(w,z,x,y);
        if(depth<(choice==Sovereign?12:7)) return false;
        if(choice<0) {
            const auto colony=sea::hash(unsigned(w.m_generationSeed)^0x72656566u,x/128,y/128);
            choice=residentAt(depth,colony);
            reefGarden(w,z,x,y,depth,h);
        }
        const auto &a=animals[choice];auto *s=new Spawn;
        s->race=a.race;s->setName(a.name);s->questZone={z.m_position[0],z.m_position[1],Tag+choice};
        s->hostilityType=HostilityEnemy;s->level=choice==Sovereign?12:2+int(h%5u);
        s->position={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(swimLevel(choice,depth,h))};
        s->spawnRadius=choice==Sovereign?170.f:88.f;s->multipliers.attackSpeed=a.speed;
        s->multipliers.damage=a.damage;if(choice==Sovereign)s->multipliers.hp*=7.f;
        z.m_spawns.push_back(s);return true;
    };
    const bool central=int(cx)/256==z.m_position[0] && int(cy)/256==z.m_position[1];
    if(central) {
        // Stay in this sector; decoration order never depends on a neighbor loading.
        const int middleX=std::clamp(int(cx)-zx,12,243),middleY=std::clamp(int(cy)-zy,12,243);
        auto depthAt=[&](int px,int py){return waterDepth(w,z,px,py);};
        bool built=false;
        for(int ring=0;ring<=8 && !built;++ring)
            for(int du=-ring;du<=ring && !built;++du) for(int dv=-ring;dv<=ring && !built;++dv) {
                if(std::max(std::abs(du),std::abs(dv))!=ring)continue;
                const int px=middleX+du*24,py=middleY+dv*24;
                if(px>=10 && px<=245 && py>=9 && py<=246) built=tidewatch::build(w,z,zx+px,zy+py,depthAt);
            }
    }
    for(int j=0;j<4;++j)for(int i=0;i<4;++i) {
        const unsigned h=sea::hash(unsigned(w.m_generationSeed),zx/64+i,zy/64+j);
        if((h>>22)%5u>=3u)continue;
        seat(zx+i*64+8+int(h%48u),zy+j*64+8+int((h>>10)%48u),-1,h);
    }
    if(central) {
        // Search the entire central sector if an islet covers the exact centre.
        for(int r=0;r<=256;r+=8)for(int d=-r;d<=r;d+=8) {
            if(seat(int(cx)+d,int(cy)-r,Sovereign,13u) || seat(int(cx)+d,int(cy)+r,Sovereign,13u) ||
               seat(int(cx)-r,int(cy)+d,Sovereign,13u) || seat(int(cx)+r,int(cy)+d,Sovereign,13u))return;
        }
    }
}
}
