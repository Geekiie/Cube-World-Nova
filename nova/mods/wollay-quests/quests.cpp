// Nova passes pointers valid only for the current callback. All simulation writes go
// through the authoritative world, except applying its teleport to the owning client.
#include <winsock2.h>
#include "cube/World.h"
#include "cube/Spawn.h"
#include "cube/Behavior.h"
#include "cube/WalkPathBehavior.h"
#include "cube/CreatureIds.h"
#include "cube/ItemIds.h"
#include "cube/SpriteIds.h"
#include "cube/StatCurves.h"
#include "cube/ServerUpdates.h"
#include "cube/WorldBlocks.h"
#include "cube/WollayCaves.h"
#include "cube/WollayWard.h"
#include "cube/WollayMarket.h"
#include "cube/LivingCompanions.h"
#include "cube/TravelCamp.h"
#include "cube/WollayGoods.h"
#include "cube/WollayGrovePortal.h"
#include "cube/WollayImperialOutpost.h"
#include "cube/WollayFortressWraith.h"
#include "cube/WollayRanger.h"
#include "cube/RangerRecovery.h"
#include "cube/QuestCheckpoint.h"
#include "cube/SoundIds.h"
#include "cube/LanrisVotive.h"
#include "cube/WollayHeights.h"
#include "cube/WollayLegends.h"
#include "cube/WollayScar.h"
#include "cube/TravelerIdentity.h"
#include "cube/FieldSky.h"
#include "cube/WollayEcology.h"
#include "cube/Fieldcraft.h"
#if __has_include("cube/ReefFauna.h")
#include "cube/ReefFauna.h"
#if __has_include("cube/WorldLandmarks.h")
#include "cube/Zone.h"
#include "landmark_details.h"
#define NOVA_LANDMARK_DETAILS 1
#endif
#if __has_include("cube/GalleryFossils.h")
#include "cube/GalleryFossils.h"
#define NOVA_GALLERY_RUBBINGS 1
#endif
#define NOVA_REEF_STUDIES 1
#if __has_include("cube/Tidewatch.h")
#include "cube/Tidewatch.h"
#define NOVA_TIDEWATCH_DESK 1
#endif
#endif
#include "cube/GuildContracts.h"
#include "cube/WollayAngling.h"
#include "cube/WollaySwim.h"
#include "cube/WollayPilgrims.h"
#include "cube/LivingLegacy.h"
#include "lua.hpp"
#ifndef CUBE_SERVER
#include <d3d9.h>
#include "cube/Audio.h"
#include "cube/GameController.h"
#include "cube/Sprite.h"
#include "cube/widgets/SpeechWidget.h"
#include "cube/NovaPoseFrame.h"
#include "plasma/Engine.h"
#include "plasma/FontEngine.h"
#include "plasma/ScalableFont.h"
#include "plasma/Node.h"
#endif
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>
#include "cube/TravelerCredential.h"
#include <string>
#include <vector>

namespace {
constexpr int tag = 0x51540000;
cube::World *world(lua_State *L) { return static_cast<cube::World *>(lua_touserdata(L, 1)); }
cube::Zone *zone(lua_State *L) { return static_cast<cube::Zone *>(lua_touserdata(L, 1)); }
int arg(lua_State *L, int pos) { return int(luaL_checkinteger(L, pos)); }
bool tagged(int v) { return (v & 0xffff0000) == tag; }
double coord(cube::Fixed n) { return n.raw / 65536.0; }
using Point = plasma::Vector<3,cube::Fixed>;
int ceiling(cube::Field &field) {
    int i=field.m_size;
    while(i>0 && field.getBlock(i-1).blockType()==cube::BlockAir) --i;
    return field.m_baseZ+i;
}
int surface(lua_State *L) {
    int x=arg(L,2),y=arg(L,3);
    if(x<0||x>255||y<0||y>255) return luaL_error(L,"surface outside zone");
    lua_pushinteger(L,ceiling(zone(L)->m_fields[y*256+x]));return 1;
}
int light(lua_State *L) {
    auto *z=zone(L);
    const char *color=luaL_checkstring(L,5);
    const bool cyan=!strcmp(color,"cyan"),ember=!strcmp(color,"ember");
    const bool votive=!strcmp(color,"votive");
    cube::Zone::Plant lamp;
    lamp.type=cube::PlantTorchGreen;
    lamp.flags=1u<<cube::PlantFlagEmissive;
    lamp.position={cube::Fixed(z->m_position[0]*256+arg(L,2)+0.5),
        cube::Fixed(z->m_position[1]*256+arg(L,3)+0.5),cube::Fixed(arg(L,4))};
    lamp.rotation=0;lamp.daylight=255;
    // The stone/cap is the emitter's model. Alpha collects emissive plants
    // independently of their mesh scale for actual colored point lighting.
    lamp.scale=0.001f;
    lamp.color=!strcmp(color,"sun")?plasma::Vector<3,float>(1.f,.76f,.32f):
        !strcmp(color,"signal")?plasma::Vector<3,float>(.93f,.31f,.15f):
        votive?plasma::Vector<3,float>(.61f,.71f,.47f):
        ember?plasma::Vector<3,float>(.88f,.38f,.12f):
        cyan?plasma::Vector<3,float>(0.09f,0.79f,1.0f):plasma::Vector<3,float>(0.11f,0.88f,0.46f);
    z->m_plants.push_back(lamp);
    return 0;
}

#include "archival_sites.h"

class Stay final : public cube::Behavior {
public:
    bool Update(cube::Creature *c, cube::World *, int, cube::ServerUpdates *) override {
        c->m_entityData.acceleration = {0,0,0};
        c->m_entityData.velocity[0] = c->m_entityData.velocity[1] = 0;
        return true;
    }
    cube::Behavior *clone() override { return new Stay; }
};

int landInfo(lua_State *L) {
    auto *z = zone(L);
    lua_pushinteger(L,z->cell.kind);
    lua_pushinteger(L,z->cell.style);
    lua_pushinteger(L,z->cell.level);
    // Tie inn quests to an existing keeper and a walkable interior instead of the roof.
    for (auto *s : z->m_spawns) {
        if (s->classType != cube::ClassInnkeeper) continue;
        lua_pushinteger(L,int(s->position[0])-z->m_position[0]*256);
        lua_pushinteger(L,int(s->position[1])-z->m_position[1]*256);
        lua_pushnumber(L,coord(s->position[2]));
        return 6;
    }
    return 3;
}
int innSeat(lua_State *L) {
    auto *z=zone(L);
    const int kx=arg(L,2),ky=arg(L,3),level=arg(L,4);
    int best=9999,bx=0,by=0,bz=0;
    for (int y=ky-7;y<=ky+7;++y) for (int x=kx-7;x<=kx+7;++x) {
        if (x<0 || x>255 || y<0 || y>255) continue;
        int dist=(x-kx)*(x-kx)+(y-ky)*(y-ky);
        if (dist<4 || dist>49) continue;
        auto &f=z->m_fields[y*256+x];
        for (int h=level-1;h<=level+1;++h) {
            int i=h-f.m_baseZ;
            if (!f.getBlock(i-1).isSolid() || f.getBlock(i).isSolid() || f.getBlock(i+1).isSolid()) continue;
            // Stay under the inn roof and on the innkeeper's storey.
            bool roof=false;
            for (int offset=2;offset<=9;++offset) if (f.getBlock(i+offset).isSolid()) {roof=true;break;}
            int score=std::abs(dist-10)+std::abs(h-level)*36;
            if (roof && score<best) {best=score;bx=x;by=y;bz=h;}
        }
    }
    if (best==9999) return 0;
    lua_pushinteger(L,bx);lua_pushinteger(L,by);lua_pushinteger(L,bz);
    return 3;
}
int markInn(lua_State *L) {
    auto *z=zone(L);
    for (auto *s:z->m_spawns) if (s->classType==cube::ClassInnkeeper) {
        s->questZone[2]=tag|(3<<8)|2;
        if (!s->name[0]) strcpy(s->name,"Innkeeper Ral");
        break;
    }
    return 0;
}
int caveSite(lua_State *L) {
    auto *w=world(L);
    auto *z=static_cast<cube::Zone *>(lua_touserdata(L,2));
    auto site=cube::wollay::caveSite(*w,*z);
    if (!site.valid) return 0;
    const int ox=z->m_position[0]*256,oy=z->m_position[1]*256;
    const int coords[]={site.treeX-ox,site.treeY-oy,site.treeZ,site.blastX-ox,site.blastY-oy,
                       site.blastZ,site.chamberX-ox,site.chamberY-oy,site.floorZ};
    for (int v:coords) lua_pushinteger(L,v);
    return 9;
}
int livingLayout(lua_State *L) {
    auto *w=world(L);
    lua_pushboolean(L,w && w->m_livingGeography);
    return 1;
}
// False when this world was created to play Nova alone (World::m_archivalStories).
int archivalStories(lua_State *L) {
    auto *w=world(L);
    lua_pushboolean(L,!w || w->m_archivalStories);
    return 1;
}
int biomeAt(lua_State *L) {
    auto *w=world(L);
    auto land=cube::wollay::landAt(w->m_generationSeed,arg(L,2),arg(L,3),w->m_compactSettlements,w->m_livingGeography);
    lua_pushboolean(L,land.biome==cube::wollay::DeadLands);
    return 1;
}

// Pick a clear, gently sloping patch near the proposed coordinate. Inspect the
// solid support so a dry quest never lands on a tree crown, roof or underwater.
int floorAt(lua_State *L) {
    auto *z = zone(L);
    int cx = arg(L,2), cy = arg(L,3), mode = arg(L,4), radius = arg(L,5);
    int best = 0x7fffffff, bx = 0, by = 0, bz = 0;
    radius = std::clamp(radius,0,60);
    for (int y = std::max(12,cy-radius); y <= std::min(243,cy+radius); ++y) {
        for (int x = std::max(12,cx-radius); x <= std::min(243,cx+radius); ++x) {
            auto &f = z->m_fields[y*256+x];
            int h = ceiling(f);
            int type = f.getBlock(h-f.m_baseZ-1).blockType();
            bool water = h <= 1;
            if (mode == 2) { if (h > -1) continue; h=0; }
            else {
                if (water || type==cube::BlockTree || type==cube::BlockLeaves ||
                    type==cube::BlockAir || type==cube::BlockWater) continue;
                if (mode == 1 && type!=cube::BlockSand && h>8) continue;
                if (mode == 3 && type!=cube::BlockRoad) continue;
                if (mode != 3 && type==cube::BlockBuilding) continue;
                int relief = 0;
                for (int dy=-2;dy<=2;dy+=2) for (int dx=-2;dx<=2;dx+=2) {
                    auto &n = z->m_fields[(y+dy)*256+x+dx];
                    relief=std::max(relief,std::abs(ceiling(n)-h));
                }
                if (relief>3) continue;
            }
            int score=(x-cx)*(x-cx)+(y-cy)*(y-cy);
            if (score<best) { best=score; bx=x; by=y; bz=h; }
        }
    }
    if (best==0x7fffffff) return 0;
    lua_pushinteger(L,bx); lua_pushinteger(L,by); lua_pushinteger(L,bz);
    return 3;
}

int mark(lua_State *L) {
    auto *z=zone(L);
    auto *s=z->m_spawns.back();
    s->questZone[2]=tag|(arg(L,2)<<8)|arg(L,3);
    s->hostilityType=arg(L,4);
    s->spawnRadius=float(luaL_checknumber(L,5));
    s->classType=static_cast<unsigned char>(arg(L,6));
    s->position[0]+=cube::Fixed(0.5);
    s->position[1]+=cube::Fixed(0.5);
    if (lua_toboolean(L,7)) s->m_behavior=new Stay;
    if (lua_toboolean(L,8)) { s->activeFrom=2; s->activeUntil=1; }
    return 0;
}
int patrol(lua_State *L) {
    auto *z=zone(L);
    auto *s=z->m_spawns.back();
    auto *route=new cube::WalkPathBehavior(2.f);
    route->m_timer=0;
    route->m_path.push_back({cube::Fixed(z->m_position[0]*256+arg(L,2)+0.5),
        cube::Fixed(z->m_position[1]*256+arg(L,3)+0.5),cube::Fixed(arg(L,4))});
    route->m_path.push_back(s->position);
    // The caller just used mark(..., true) on this spawn.
    delete static_cast<Stay *>(s->m_behavior);
    s->m_behavior=route;
    return 0;
}
int actor(lua_State *L) {
    auto *c=static_cast<cube::Creature *>(lua_touserdata(L,1));
    if (!c || !tagged(c->m_entityData.questZone[2])) return 0;
    int v=c->m_entityData.questZone[2];
    lua_pushinteger(L,(v>>8)&255); lua_pushinteger(L,v&255);
    lua_pushinteger(L,c->m_entityData.spawnSlot[0]); lua_pushinteger(L,c->m_entityData.spawnSlot[1]);
    return 4;
}
int appearance(lua_State *L) {
    auto *c=static_cast<cube::Creature *>(lua_touserdata(L,1));
    if (!c || !tagged(c->m_entityData.questZone[2])) return 0;
    auto &e=c->m_entityData;
    auto &a=e.appearance;
    int model=arg(L,2); double size=luaL_checknumber(L,3);
    const bool object=lua_toboolean(L,4);
    if (model>=0) { a.headModel=short(model); a.hairModel=-1; }
    if (object) {
        a.chestModel=a.handsModel=a.feetModel=a.tailModel=a.wingsModel=a.shoulderModel=-1;
        a.headScale=float(size);
        a.headPosition={0,0,0};
        a.size={float(size*0.70),float(size*0.70),float(size*0.85)};
        const int kind=e.questZone[2];
        if(kind==cube::wollay::runePortalNode-3)a.size={3.1f,2.f,5.1f};
        if(kind==cube::wollay::runePortalNode-1)a.size={1.4f,.98f,2.1f};
        if(kind==cube::wollay::runePortalNode+3)a.size={1.65f,1.15f,2.47f};
        e.equipment=cube::Equipment();
    }
    const char *attire=luaL_optstring(L,5,"");
    if (!strcmp(attire,"paladin") || !strcmp(attire,"soldier") || !strcmp(attire,"empress")) {
        bool gold=!strcmp(attire,"paladin");
        e.equipment.chest=cube::Item();e.equipment.shoulder=cube::Item();
        a.chestModel=gold?cube::SpriteGoldChest:cube::SpriteIronChest1;
        a.shoulderModel=gold?cube::SpriteGoldShoulder:cube::SpriteIronShoulder1;
    }
    if (!strcmp(attire,"angel")) {
        a.wingsModel=short(luaL_checkinteger(L,6)); a.wingScale=1.35f; a.wingsPosition={0,3,0};
    }
    return 0;
}
#include "travel_look.h"
int groveLook(lua_State *L) {
    auto *c = static_cast<cube::Creature *>(lua_touserdata(L, 1));
    if (!c) return 0;
    auto &e = c->m_entityData;
    const int node = e.questZone[2] & 255;
    if ((e.questZone[2] & ~255) != (tag | (2 << 8))) return 0;
    auto &a = e.appearance;
    if (node >= 8 && node <= 10) {
        // Each slot goes through Alpha's native unarmored golem walk/strike poses.
        a.headModel = short(arg(L, 2));
        a.chestModel = short(arg(L, 3));
        a.shoulderModel = short(arg(L, 4));
        a.handsModel = short(arg(L, 5));
        a.feetModel = short(arg(L, 6));
        a.hairModel = a.tailModel = a.wingsModel = -1;
        a.appearanceFlags |= 1 << cube::AppearanceFlagUnarmored;
        a.headScale = 0.88f;
        a.chestScale = 1.0f;
        a.shoulderModelScale = 0.9f;
        a.handsScale = 1.03f;
        a.feetScale = 0.755f;
        a.headPosition = {0.f, cube::wollay::groveSaddleForward, cube::wollay::groveSaddleHeight};
        a.chestPosition = {0.f, 0.f, -3.8f};
        a.handsPosition = {10.25f, 2.f, -.5f};
        a.feetPosition = {3.8f, 1.f, -10.5f};
        const float scale = node == 8 ? 0.70f : (node == 9 ? 0.66f : 0.73f);
        a.size = {5.6f * scale, 5.6f * scale, 12.6f * scale};
        e.equipment = cube::Equipment();
    } else if (node == 2 || node == 5 || node == 6) {
        a.headModel = short(cube::SpriteDwarfHeadM01 + (node == 2 ? 0 : node - 3));
        a.handsModel = cube::SpriteHand2;
        a.feetModel = cube::SpriteFoot;
        if (node == 2) {
            // Dye affects the cap/beard socket only. The face keeps native shading.
            a.hairModel = short(arg(L, 2));
            a.hairColor = {255, 255, 255};
            a.chestModel = short(arg(L, 3));
            e.equipment.chest = e.equipment.shoulder = e.equipment.hands = cube::Item();
        }
        auto &staff = e.equipment.weaponRight;
        staff = cube::Item();
        staff.category = cube::ItemCategoryWeapon;
        staff.id = cube::WeaponStaff;
        staff.material = cube::ItemMaterialWood;
        staff.modifier = node;
        staff.level = short(e.level);
        e.equipment.weaponLeft = cube::Item();
    } else if (node == 4) {
        const short dormant = short(arg(L, 2));
        const short awake = short(arg(L, 3));
        // A late spectator may receive the awakened appearance before their journal flags.
        const bool open=lua_toboolean(L,4) || a.headModel==awake;
        a.headModel=open?awake:dormant;
        if (open) a.appearanceFlags|=cube::wollay::runePortalLit;
        else a.appearanceFlags&=~cube::wollay::runePortalLit;
        a.hairModel = a.chestModel = a.feetModel = a.handsModel = -1;
        a.shoulderModel = a.wingsModel = a.tailModel = -1;
        a.size = {1.f, 1.f, 2.f};
        e.equipment = cube::Equipment();
    }
    return 0;
}
cube::Creature *player(cube::World *w, long long id) {
    auto *c=w->creatureByID(id);
    return c && c->m_entityData.hostilityType==cube::HostilityPlayer ? c : nullptr;
}
int players(lua_State *L) {
    auto *w=world(L);
    lua_newtable(L); int index=0;
    for (auto &[id,c]:w->m_creatures) {
        if (!c || c->m_entityData.hostilityType!=cube::HostilityPlayer) continue;
        if (w->m_client && c!=w->m_localPlayer) continue;
        lua_pushinteger(L,id); lua_rawseti(L,-2,++index);
    }
    return 1;
}
int identity(lua_State *L) {
    auto *w=world(L);
    if (w->m_client || w->getName().empty() || !w->m_database.isOpen()) return 0;
    lua_pushlstring(L,w->getName().data(),w->getName().size());
    return 1;
}
int profile(lua_State *L) {
    auto *w=world(L);
    auto *c=player(w,luaL_checkinteger(L,2));
    if (!c || !c->m_entityData.name[0]) return 0;
    auto &e=c->m_entityData;
    // The name and race always come from the connection's actual creature.
    // Encode raw name bytes to keep database-key separators unambiguous.
    constexpr char hex[]="0123456789abcdef";
    std::string result=std::to_string(e.race)+"-";
    for (auto ch:e.name) {
        if (!ch) break;
        auto a=static_cast<unsigned char>(ch);
        result.push_back(hex[a>>4]); result.push_back(hex[a&15]);
    }
    lua_pushlstring(L,result.data(),result.size());
    lua_pushinteger(L,e.level);
    return 2;
}
int adoptQuest(lua_State *L) {
    auto *w=world(L);const std::string token=luaL_checkstring(L,2);
    if(!w || w->m_client || token.size()!=32 || token.find_first_not_of("0123456789abcdef")!=std::string::npos)return 0;
    const std::string base="nova/wollay-quests/traveler/";
    if(!w->m_database.adoptTraveler(base,"/"+token,base+"by-seal/"+token,cube::traveler::mergeQuest))
        return luaL_error(L,"Could not migrate the traveler's quest journal");
    lua_pushboolean(L,1);return 1;
}
int questCommit(lua_State *L) {
    auto *w=world(L);
    size_t size=0;const char *journal=luaL_checklstring(L,3,&size);
    const char *profile=luaL_checkstring(L,2);
    if (lua_gettop(L)==3) {
        lua_pushboolean(L,w && !w->m_client && !w->getName().empty() && size<=4194304 &&
            cube::quest_checkpoint::personal(w->m_database,profile,std::string(journal,size)));
        return 1;
    }
    const char *site=luaL_checkstring(L,4);
    const int expected=arg(L,5),next=arg(L,6);
    lua_pushboolean(L,w && !w->m_client && !w->getName().empty() && size<=4194304 &&
        cube::quest_checkpoint::record(w->m_database,profile,std::string(journal,size),site,expected,next));
    return 1;
}
int checkpoint(lua_State *L) {
    auto *w=world(L);
    if (!w || w->m_client || !w->m_database.isOpen() || w->getName().empty())
        return luaL_error(L,"Quest storage is unavailable");
    auto key=std::string("nova/wollay-quests/")+luaL_checkstring(L,2);
    if (lua_gettop(L)==2) {
        cube::BytesIO bytes;bool found=false;
        if (!w->m_database.readOptional(key,bytes,found)) return luaL_error(L,"Could not read the quest journal");
        if (!found) return 0;
        lua_pushlstring(L,bytes.size()?bytes.data():"",bytes.size());
        return 1;
    }
    size_t n=0; const char *s=luaL_checklstring(L,3,&n);
    if (n>4194304 || !w->m_database.write(key,s,int(n))) return luaL_error(L,"Quest checkpoint failed");
    return 0;
}
void append(lua_State *L,int i,double n) {lua_pushnumber(L,n); lua_rawseti(L,-2,i);}
int vicinity(lua_State *L) {
    auto *w=world(L);
    auto *c=player(w,luaL_checkinteger(L,2));
    const double limit=std::clamp(luaL_checknumber(L,3),0.,384.);
    lua_newtable(L);
    if (!c || c->m_entityData.hp<=0) return 1;
    auto p=c->m_entityData.position;
    const int cx=int(p[0]), cy=int(p[1]);
    int index=0;
    for(int zy=int(std::floor((cy-limit)/256));zy<=int(std::floor((cy+limit)/256));++zy)
        for(int zx=int(std::floor((cx-limit)/256));zx<=int(std::floor((cx+limit)/256));++zx) {
            auto *z=w->zone(zx,zy);
            if (!z) continue;
            for(auto *s:z->m_spawns) {
                if (!tagged(s->questZone[2])) continue;
                auto *npc=w->creatureByID(s->creatureId);
                const auto &pos=npc?npc->m_entityData.position:s->position;
                double dx=coord(pos[0]-p[0]),dy=coord(pos[1]-p[1]),dz=coord(pos[2]-p[2]);
                double distance=std::sqrt(dx*dx+dy*dy+dz*dz);
                auto touchPoint=pos;
                if (s->questZone[2]==cube::wollay::runePortalNode) {
                    const auto &base=s->position;
                    const float halfX=cube::wollay::portalWidth*.5f,halfY=cube::wollay::portalDepth*.5f;
                    const auto local=plasma::Vector<3,float>(p-base);
                    touchPoint=base+plasma::Vector<3,cube::Fixed>(
                        std::clamp(local[0],-halfX,halfX),std::clamp(local[1],1.f-halfY,1.f+halfY),
                        std::clamp(local[2],.05f,cube::wollay::portalHeight));
                    distance=std::sqrt(plasma::Vector<3,float>(touchPoint-p).squaredLength());
                }
                if (distance>limit) continue;
                lua_createtable(L,16,0);
                append(L,1,zx);append(L,2,zy);append(L,3,(s->questZone[2]>>8)&255);
                append(L,4,s->questZone[2]&255);append(L,5,distance);
                append(L,6,coord(pos[0]));append(L,7,coord(pos[1]));append(L,8,coord(pos[2]));
                lua_pushinteger(L,s->creatureId);lua_rawseti(L,-2,9);
                lua_pushboolean(L,npc && npc->m_entityData.hp>0);lua_rawseti(L,-2,10);
                append(L,11,dx);append(L,12,dy);
                append(L,13,coord(s->position[0]));append(L,14,coord(s->position[1]));
                append(L,15,coord(s->position[2]));
                if (npc && s->questZone[2]==cube::wollay::fortressWraith && npc->m_entityData.focusId) {
                    const auto *prey=w->creatureByID(npc->m_entityData.focusId);
                    if (prey && prey->m_entityData.hp>0)
                        append(L,17,std::sqrt(plasma::Vector<3,float>(prey->m_entityData.position-pos).squaredLength()));
                }
                if (npc && distance<=6.) {
                    auto origin=p;
                    origin[2]+=cube::Fixed(1);
                    auto offset=plasma::Vector<3,float>(touchPoint-origin);
                    float length=std::sqrt(offset.squaredLength());
                    lua_pushboolean(L,length<.05f || w->rayLength(origin,offset*(1.f/length),length,false,true)>=length-.08f);
                    lua_rawseti(L,-2,16);
                }
                lua_rawseti(L,-2,++index);
            }
        }
    return 1;
}
int motion(lua_State *L) {
    auto *w=world(L);
    auto *c=w->creatureByID(luaL_checkinteger(L,2));
    if (!c || (w->m_client && c!=w->m_localPlayer)) return 0;
    auto &e=c->m_entityData;
    if (!tagged(e.questZone[2]) && e.hostilityType!=cube::HostilityPlayer) return 0;
    auto x=luaL_checknumber(L,3),y=luaL_checknumber(L,4),z=luaL_checknumber(L,5);
    if (e.questZone[2]==cube::wollay::fortressWraith) {
        if (lua_gettop(L)==6) e.focusId=luaL_checkinteger(L,6);
        const double dx=x-coord(e.position[0]),dy=y-coord(e.position[1]);
        if (dx*dx+dy*dy>.0001) e.rotation[2]=float(std::atan2(-dx,dy)*57.2957795);
    }
    e.position={cube::Fixed(x),cube::Fixed(y),cube::Fixed(z)};
    e.velocity={0,0,0}; e.acceleration={0,0,0};
    if(e.hostilityType==cube::HostilityPlayer) {
        e.retreat={0,0,0};
        c->m_fallStartHeight=float(z);
        c->m_stepOffset=0;
    }
    if (lua_gettop(L)>=8) e.velocity={float(luaL_checknumber(L,6)),float(luaL_checknumber(L,7)),float(luaL_checknumber(L,8))};
    return 0;
}
// Place an already carried ranger on a supported nearby step. A failed voluntary
// placement keeps both the passenger and his signed escort active.
int rangerRelease(lua_State *L) {
    namespace trail=cube::wollay::ranger;
    auto *w=world(L);
    if(!w || w->m_client)return 0;
    auto *carrier=w->creatureByID(luaL_checkinteger(L,2));
    auto *ranger=w->creatureByID(luaL_checkinteger(L,3));
    if(!carrier || !ranger || carrier->m_entityData.hostilityType!=cube::HostilityPlayer ||
       ranger->m_entityData.questZone[2]!=(tag|(trail::Site<<8)|trail::Traveler))return 0;
    auto &body=ranger->m_entityData;
    const auto &owner=carrier->m_entityData;
    if(plasma::Vector<3,float>(body.position-owner.position).squaredLength()>64.f)return 0;
    auto *healer=w->creatureByID(luaL_optinteger(L,5,0));
    const bool thrown=lua_toboolean(L,4)!=0 && !healer;
    if(healer) {
        const auto &camp=healer->m_entityData;
        if(camp.questZone[2]!=(tag|(trail::Site<<8)|trail::Healer) ||
           camp.questZone[0]!=body.questZone[0] || camp.questZone[1]!=body.questZone[1] ||
           plasma::Vector<3,float>(camp.position-owner.position).squaredLength()>49.f)return 0;
    }
    const Point source=healer?healer->m_entityData.position:owner.position;
    Point spot;
    if(!trail::releasePlace(*w,*carrier,*ranger,source,thrown,spot))return 0;
    trail::settle(*w,*ranger,trail::Condition::Released,nullptr);
    body.position=spot;body.acceleration={0,0,0};body.velocity={0,0,0};
    if(thrown){const auto aim=trail::facing(*carrier);body.velocity={6.f*aim[0],6.f*aim[1],4.f};}
    lua_pushboolean(L,1);return 1;
}
int rangerBandage(lua_State *L) {
    auto *w=world(L);if(!w || w->m_client)return 0;
    const char *site=luaL_checkstring(L,2);
    if(lua_gettop(L)==2){
        int day=-1;
        if(!cube::wollay::ranger::bandageDay(w->m_database,site,day) || day<0)return 0;
        lua_pushinteger(L,(std::max)(0,w->m_day-day));return 1;
    }
    const char *owner=luaL_checkstring(L,3);const int flags=arg(L,4);
    size_t size=0;const char *journal=luaL_checklstring(L,5,&size);
    lua_pushboolean(L,cube::wollay::ranger::keepBandage(w->m_database,owner,site,std::string(journal,size),flags,w->m_day));
    return 1;
}
int rangerCarry(lua_State *L) {
    namespace trail=cube::wollay::ranger;
    auto *w=world(L);if(!w || w->m_client)return 0;
    auto *carrier=w->creatureByID(luaL_checkinteger(L,2)),*patient=w->creatureByID(luaL_checkinteger(L,3));
    if(!carrier || !patient || patient->m_entityData.questZone[2]!=(tag|(trail::Site<<8)|trail::Traveler))return 0;
    lua_pushboolean(L,trail::shoulder(*w,*carrier,*patient));return 1;
}
int rangerRecover(lua_State *L) {
    namespace trail=cube::wollay::ranger;
    auto *w=world(L);if(!w || w->m_client)return 0;
    auto *patient=w->creatureByID(luaL_checkinteger(L,2));
    if(!patient || patient->m_entityData.questZone[2]!=(tag|(trail::Site<<8)|trail::Traveler))return 0;
    lua_pushboolean(L,trail::recover(*w,*patient));return 1;
}
int rangerCondition(lua_State *L) {
    namespace trail=cube::wollay::ranger;
    auto *w=world(L);
    if(!w || w->m_client)return 0;
    auto *patient=w->creatureByID(luaL_checkinteger(L,2));
    const int state=arg(L,3);
    if(!patient || patient->m_entityData.questZone[2]!=(tag|(trail::Site<<8)|trail::Traveler) ||
       state<int(trail::Condition::Bound) || state>int(trail::Condition::Healed))return 0;
    const auto *anchor=w->creatureByID(luaL_optinteger(L,4,0));
    if(anchor){
        const auto &party=patient->m_entityData.questZone;
        const auto &site=anchor->m_entityData.questZone;
        const int expected=state==int(trail::Condition::Healed)?trail::Healer:trail::Restraint;
        if(site[0]!=party[0] || site[1]!=party[1] || site[2]!=(tag|(trail::Site<<8)|expected))anchor=nullptr;
    }
    trail::settle(*w,*patient,trail::Condition(state),anchor,lua_toboolean(L,5)!=0);
    return 0;
}
int position(lua_State *L) {
    auto *c=world(L)->creatureByID(luaL_checkinteger(L,2));
    if (!c) return 0;
    for(auto i=0;i<3;++i) lua_pushnumber(L,coord(c->m_entityData.position[i]));
    lua_pushnumber(L,c->m_entityData.rotation[2]);
    lua_pushnumber(L,c->m_entityData.hp);
    return 5;
}
int dropPose(lua_State *L) {
    auto *c=world(L)->creatureByID(luaL_checkinteger(L,2));
    if (!c || !cube::wollay::imperialReliefTrooper(c->m_entityData.questZone[2])) return 0;
    auto &a=c->m_entityData.appearance;
    a.hairModel=short(arg(L,4));
    a.wingsModel=short(arg(L,3));
    return 0;
}
int questHit(lua_State *L) {
    auto *w=world(L);
    auto *attacker=w->creatureByID(luaL_checkinteger(L,2));
    auto *target=static_cast<cube::Creature *>(lua_touserdata(L,3));
    if (!attacker || !target) return 0;
    auto &a=attacker->m_entityData;
    auto &b=target->m_entityData;
    const auto opponent=[](int id) {
        return id==(tag|(4<<8)|3) || id==(tag|(4<<8)|5) || id==(tag|(4<<8)|6) ||
               id==(tag|(6<<8)|8) || id==(tag|(6<<8)|9);
    };
    bool striking=opponent(b.questZone[2]) && a.hostilityType==cube::HostilityPlayer;
    bool receiving=opponent(a.questZone[2]) && b.hostilityType==cube::HostilityPlayer;
    if (!striking && !receiving) return 0;
    // Preserve weapon, crit and dodge differences. Normalize the level term for
    // this pair only. The shared enemy still has one health pool for the whole party.
    float numerator = cube::itemDamageScale(float(b.level),0);
    float denominator = cube::itemDamageScale(float(a.level),0);
    lua_pushnumber(L,std::clamp(numerator/std::max(0.01f,denominator),0.05f,20.f));
    return 1;
}
int toggle(lua_State *L) {
    auto *w=world(L);
    if (w->m_client) return 0;
    auto *z=w->zone(arg(L,2),arg(L,3)); if (!z) return 0;
    int want=tag|(arg(L,4)<<8)|arg(L,5); bool on=lua_toboolean(L,6);
    for (auto *s:z->m_spawns) if (s->questZone[2]==want) {
        const bool wasOn=s->activeFrom==s->activeUntil;
        s->activeFrom=on?0:2; s->activeUntil=on?0:1;
        if (wasOn!=on) {
            if (auto *c=w->creatureByID(s->creatureId)) {
                c->m_entityData.position=s->position;
                if (!on) c->m_entityData.position[2]-=cube::Fixed(60);
            }
        }
    }
    return 0;
}
int advanceWraith(lua_State *L) {
    auto *w=world(L);
    if(!w || w->m_client)return 0;
    auto *shade=w->creatureByID(luaL_checkinteger(L,2));
    auto *seal=w->creatureByID(luaL_checkinteger(L,3));
    if(!shade || !seal || shade->m_entityData.hp<=0)return 0;
    auto &s=shade->m_entityData;const auto &sun=seal->m_entityData;
    if(s.questZone[2]!=cube::wollay::fortressWraith || sun.questZone[2]!=(tag|0x105) ||
       s.questZone[0]!=sun.questZone[0] || s.questZone[1]!=sun.questZone[1])return 0;
    cube::Creature *prey=nullptr;float distance=72.f*72.f;
    using Vec=plasma::Vector<3,float>;
    for(const auto &entry:w->m_creatures) {
        auto *other=entry.second;
        if(!other || other->m_entityData.hostilityType!=cube::HostilityPlayer ||
           other->m_entityData.hp<=0 || other->m_awaitingField)continue;
        if(Vec(other->m_entityData.position-s.origin).squaredLength()>78.f*78.f)continue;
        const float next=Vec(other->m_entityData.position-s.position).squaredLength();
        if(next<distance){distance=next;prey=other;}
    }
    s.focusId=prey?prey->m_id:0;
    const auto destination=prey?prey->m_entityData.position:s.origin;
    const auto before=s.position;
    const auto offset=Vec(destination-before);const float len=std::sqrt(offset.squaredLength());
    if(len>.01f) {
        const float dt=float(std::clamp(arg(L,4),0,1000));
        s.position=before+Point(offset*(std::min)(1.f,.004f*dt/len));
        if(offset[0]*offset[0]+offset[1]*offset[1]>.001f)
            s.rotation[2]=std::atan2(-offset[0],offset[1])*57.29578f;
    }
    s.velocity={0,0,0};s.acceleration={0,0,0};
    const Vec a(before-sun.position),b(s.position-sun.position);
    lua_pushboolean(L,prey && cube::wollay::crossesSun(a[0],a[1],a[2],b[0],b[1],b[2]));
    return 1;
}
int touch(lua_State *L) {
    auto *w=world(L);
    auto *c=player(w,luaL_checkinteger(L,2));
    if (!c || c->m_entityData.hp<=0 || (w->m_client && c!=w->m_localPlayer)) return 0;
    if (lua_gettop(L)>=4) {
        auto *shade=w->creatureByID(luaL_checkinteger(L,3));
        auto *out=static_cast<cube::ServerUpdates *>(lua_touserdata(L,4));
        if (w->m_client || !out || !shade || shade->m_entityData.questZone[2]!=cube::wollay::fortressWraith) return 0;
        const auto delta=plasma::Vector<3,float>(shade->m_entityData.position-c->m_entityData.position);
        if (delta.squaredLength()>=1.8f*1.8f) return 0;
        shade->m_entityData.focusId=0;
        cube::ServerUpdates::SoundPacket toll;
        toll.position=plasma::Vector<3,float>(c->m_entityData.position);
        toll.sound=cube::SoundLichScream; toll.volume=.46f; toll.pitch=.79f;
        out->sounds.push_back(toll);
        cube::ServerUpdates::ParticlePacket chill;
        chill.position=c->m_entityData.position; chill.acceleration={0,0,.6f};
        chill.type=cube::ParticleGlow; chill.color={.46f,.80f,.63f,.78f};
        chill.size=.10f; chill.spread=.45f; chill.count=8;
        out->particles.push_back(chill);
    }
    c->m_entityData.hp=0;
    lua_pushboolean(L,1);
    return 1;
}
int openGate(lua_State *L) {
    auto *w=world(L);
    auto *updates=static_cast<cube::ServerUpdates *>(lua_touserdata(L,2));
    if (w->m_client || !updates) return 0;
    auto *z=w->zone(arg(L,3),arg(L,4));
    if (!z) return 0;
    for (auto *s:z->m_spawns) if (s->questZone[2]==(tag|(7<<8)|5)) {
        int x=int(s->position[0])+2, y=int(s->position[1]), ground=int(s->position[2])-2;
        for (int dy=-2;dy<=2;dy++) for (int dz=0;dz<4;dz++) {
            const auto &b=w->getBlock(x,y+dy,ground+dz,z);
            if (b.blockType()!=cube::BlockBuilding || b.color[0]!=43 || b.color[1]!=87 || b.color[2]!=77) continue;
            cube::ServerUpdates::BlockPacket change;
            change.position={x,y+dy,ground+dz};
            change.block=cube::Block({64,140,110},1<<cube::BlockFlagInterior);
            change.day=w->m_day;
            w->setBlock(x,y+dy,ground+dz,change.block,z);
            updates->blocks.push_back(change);
        }
    }
    return 0;
}
int groveStep(lua_State *L) {
    lua_pushboolean(L,cube::wollay::groveStep(luaL_checknumber(L,1),luaL_checknumber(L,2)));
    return 1;
}
int openGroveThreshold(lua_State *L) {
    auto *w=world(L);
    auto *updates=static_cast<cube::ServerUpdates *>(lua_touserdata(L,2));
    if (w->m_client || !updates) return 0;
    auto *gate=w->creatureByID(luaL_checkinteger(L,3));
    if (!gate || gate->m_entityData.questZone[2]!=cube::wollay::runePortalNode) return 0;
    const auto &at=gate->m_entityData.origin;
    auto *zone=w->zone(int(at[0])/256,int(at[1])/256);
    if (!zone) return 0;
    // The same predicate releases the full-width plug and older five-stone thresholds.
    for (int x=int(at[0])-3;x<=int(at[0])+3;++x) for (int z=int(at[2]);z<int(at[2])+7;++z) {
        const int y=int(at[1])+1;
        const auto &block=w->getBlock(x,y,z,zone);
        if (block.blockType()!=cube::BlockBuilding || block.color[0]!=43 || block.color[1]!=51 || block.color[2]!=62)
            continue;
        cube::ServerUpdates::BlockPacket freed;
        freed.position={x,y,z};
        freed.block=cube::Block({128,154,169},cube::BlockAir);
        freed.day=-1;
        w->setBlock(x,y,z,freed.block,zone);
        updates->blocks.push_back(freed);
    }
    lua_pushboolean(L,1);
    return 1;
}
int lanrisReturn(lua_State *L) {
    auto *w=world(L);
    auto *out=static_cast<cube::ServerUpdates *>(lua_touserdata(L,2));
    if (!out || w->m_client) return 0;
    auto *shrine=w->creatureByID(luaL_checkinteger(L,3));
    if (!shrine || shrine->m_entityData.questZone[2]!=(tag|0x704)) return 0;
    const auto eye=shrine->m_entityData.origin+Point(0,0,cube::Fixed(1.7f));
    cube::ServerUpdates::SoundPacket note{};
    note.sound=cube::wollay::LanrisEyeRing; note.position=plasma::Vector<3,float>(eye);
    note.volume=.56f; note.pitch=1.f; out->sounds.push_back(note);
    for (int side:{-1,1}) {
        cube::ServerUpdates::ParticlePacket spark{};
        spark.type=cube::ParticleGlow; spark.count=5;
        spark.position=eye+Point(cube::Fixed(side*.54f),0,cube::Fixed(-.22f));
        spark.acceleration={-.33f*side,0.f,.9f};spark.color={.42f,.78f,.53f,.76f};
        spark.size=.075f;spark.spread=.14f;out->particles.push_back(spark);
    }
    return 0;
}

int grovePulse(lua_State *L) {
    auto *w=world(L);
    auto *out=static_cast<cube::ServerUpdates *>(lua_touserdata(L,2));
    if (!out || w->m_client) return 0;
    auto *gate=w->creatureByID(luaL_checkinteger(L,3));
    auto *first=w->creatureByID(luaL_checkinteger(L,4));
    auto *second=w->creatureByID(luaL_checkinteger(L,5));
    if (!gate || !first || !second || gate->m_entityData.questZone[2]!=cube::wollay::runePortalNode ||
        first->m_entityData.questZone[2]!=(tag|0x205) || second->m_entityData.questZone[2]!=(tag|0x206)) return 0;
    const float progress=std::clamp(float(luaL_checknumber(L,6)),0.f,1.f);
    const int bell=arg(L,7);
    const auto &base=gate->m_entityData.origin;
    const auto centre=base+Point(0,1,cube::Fixed(4.6f));
    const int course=(std::min)(8,int(progress*9.f));
    for (auto *caster:{first,second}) {
        auto &actor=caster->m_entityData;
        const auto toward=plasma::Vector<3,float>(centre-actor.position);
        actor.rotation[2]=float(std::atan2(-toward[0],toward[1])*57.2957795);
        const auto &stone=caster==first?cube::wollay::westernGlyphs[course]:cube::wollay::easternGlyphs[course];
        const float face=actor.position[1].raw<base[1].raw+65536?.25f:1.75f;
        const auto glyph=base+Point(cube::Fixed((stone.x-28.f)*.2f),cube::Fixed(face),cube::Fixed((stone.z+.5f)*.2f));
        cube::ServerUpdates::ParticlePacket beam{};
        beam.type=cube::wollay::groveRayPacket;beam.count=caster==first?1:2;beam.position=actor.position;
        beam.acceleration=plasma::Vector<3,float>(glyph-actor.position);beam.size=(std::min)(1.f,.06f+progress*3.f);
        out->particles.push_back(beam);
        cube::ServerUpdates::ParticlePacket chip{};
        chip.type=cube::ParticleGlow;chip.count=2;chip.position=glyph;chip.acceleration={0,0,.56f};
        chip.size=.084f;chip.spread=.17f;chip.color={.31f,.85f,.83f,.89f};out->particles.push_back(chip);
    }
    cube::ServerUpdates::ParticlePacket motes;
    motes.type=cube::ParticleGlow; motes.position=centre; motes.acceleration={0,0,.65f};
    motes.count=bell==3?16:3; motes.size=.10f; motes.spread=.4f+progress;
    motes.color={.39f,.77f,1.f,.85f}; out->particles.push_back(motes);
    if (bell>0) {
        cube::ServerUpdates::SoundPacket note;
        note.position=plasma::Vector<3,float>(centre); note.sound=cube::SoundMagic02;
        note.pitch=bell==1?.74f:bell==2?.98f:1.26f; note.volume=bell==3?.45f:.24f;
        out->sounds.push_back(note);
    }
    return 0;
}
int groveLanding(lua_State *L) {
    auto *w=world(L);
    auto *dest=w->creatureByID(luaL_checkinteger(L,2));
    if (!dest || w->m_client) return 0;
    const auto &e=dest->m_entityData;
    if (e.questZone[2]!=cube::wollay::runePortalNode && e.questZone[2]!=(tag|0x207)) return 0;
    const int cx=int(e.origin[0]),cy=int(e.origin[1]),cz=int(e.origin[2]);
    // Prefer the familiar side of the gate. At the far stone the walkers
    // can meet the first pad mid-stride, including when a second guest arrives.
    for (const auto &pad:cube::wollay::groveArrivalPads) {
        const int x=cx+pad[0],y=cy+pad[1];
        if (!w->getField(x,y)) continue;
        for (int h=cz+4;h>=cz-5;--h) {
            if (!w->getBlock(x,y,h,nullptr).isSolid() || w->getBlock(x,y,h+1,nullptr).blockType()!=cube::BlockAir ||
                w->getBlock(x,y,h+2,nullptr).blockType()!=cube::BlockAir || w->getBlock(x,y,h+3,nullptr).blockType()!=cube::BlockAir) continue;
            const float feet=float(h+1);
            bool clear=true;
            for (const auto &[id,nearby]:w->m_creatures) {
                if (!nearby || nearby==dest) continue;
                const auto &actor=nearby->m_entityData;
                const bool rider=actor.questZone[2]>=cube::wollay::runePortalNode+4 &&
                                 actor.questZone[2]<=cube::wollay::runePortalNode+6;
                if ((!rider && actor.hostilityType!=cube::HostilityPlayer) || actor.hp<=0) continue;
                if (cube::wollay::groveLandingOccupied(float(x+.5-coord(actor.position[0])),float(y+.5-coord(actor.position[1])),
                    feet, float(coord(actor.position[2])),actor.appearance.size[0],actor.appearance.size[2],rider)) {clear=false;break;}
            }
            if (!clear) break;
            lua_pushnumber(L,x+.5); lua_pushnumber(L,y+.5); lua_pushnumber(L,h+2.1);
            return 3;
        }
    }
    return 0;
}
#ifndef CUBE_SERVER
int spectral(lua_State *L) {
    auto *c=static_cast<cube::Creature *>(lua_touserdata(L,1));
    if (c && tagged(c->m_entityData.questZone[2])) c->m_stealth=0.57f;
    return 0;
}
int carrierThrowHeld(lua_State *L) {
    auto *g=static_cast<cube::GameController *>(lua_touserdata(L,1));
    lua_pushboolean(L,g && g->m_inputs[cube::InputKeyControl]);return 1;
}
int questPose(lua_State *L) {
    auto *frame=static_cast<cube::NovaPoseFrame *>(lua_touserdata(L,1));
    const int mode=arg(L,2);
    double t=luaL_checknumber(L,3);
    if (!frame) return 0;
    if (mode==1) {
        // Three short knocks punctuate a longer pause inside the barrel.
        double beat=std::fmod(t,2650.);
        if (beat<720) {
            double shake=std::sin(beat*0.028)*std::sin(3.14159*beat/720.);
            frame->headRotation[1]+=float(shake*13.);
            frame->bodyOffset[2]+=float(std::abs(shake)*0.45);
        }
    } else if (mode==2) {
        frame->bodyOffset[2]+=float(0.55*std::sin(t*0.0028));
    } else if (mode==3) {
        frame->leftRotation[0]-=55.;frame->rightRotation[0]-=55.;
    } else if (mode==4) {
        const float reach=cube::wollay::wraithReach(float(luaL_checknumber(L,4)));
        const float drift=float(std::sin(t*.0026));
        frame->bodyOffset[2]+=.63f*drift;
        frame->headRotation[1]+=drift*(1.f-reach)*2.3f;
        // Its face leads. The separate mandible opens as the skull comes into contact.
        frame->bodyOffset[1]+=reach*.9f;
        frame->headRotation[0]-=reach*13.f;
        frame->bodyOffset[2]-=reach*.35f;
    } else if(mode==10 || mode==11) {
        const auto *rider=static_cast<cube::Creature *>(lua_touserdata(L,4));
        if(!rider)return 0;
        const float weight=std::clamp(rider->m_walkAmplitude,0.f,1.f);
        const float transfer=std::sin(rider->m_walkPhase)*weight;
        if(mode==10) {
            // The seated driver counterleans as the chassis changes feet.
            frame->headRotation[1]-=transfer*6.f;
            frame->headRotation[0]+=(1.f-std::abs(transfer))*weight*1.7f;
            frame->bodyRotation[1]+=transfer*2.f;
        } else {
            frame->headRotation[1]-=transfer*3.8f;
            frame->headRotation[0]+=.9f*std::sin(float(t)*.0014f);
            frame->leftOffset[1]+=transfer*.45f;frame->rightOffset[1]-=transfer*.45f;
        }
    } else if(mode==9) {
        // Merin cradles the thorn-struck wrist. A short shiver interrupts
        // slower breathing. Her ordinary movement returns with the saved cure.
        const double beat=std::fmod(t,3200.);
        const float shiver=beat<650?float(std::sin(beat*.034)*std::sin(beat*.00483)):0.f;
        frame->headRotation[0]+=12.f;
        frame->headRotation[1]+=1.8f*shiver;
        frame->bodyOffset[2]+=-.8f+.19f*std::sin(float(t)*.003f);
        frame->rightRotation[0]-=54.f;frame->leftRotation[0]-=26.f;
        frame->rightOffset[0]-=.85f;frame->leftOffset[0]+=.6f;
        frame->rightOffset[2]+=.35f*shiver;
    } else if(mode>=5 && mode<=8) {
        namespace trail=cube::wollay::ranger;
        trail::draw(*frame,trail::Condition(mode-4),t,luaL_optnumber(L,4,-1));
    }
    return 0;
}
int characterEpoch(lua_State *L) {
    auto *g=static_cast<cube::GameController *>(lua_touserdata(L,1));
    if(!g)return 0;lua_pushinteger(L,g->m_travelerEpoch);return 1;
}
int credential(lua_State *L) {
    auto *g=static_cast<cube::GameController *>(lua_touserdata(L,1));
    if (!g || !g->m_player || !g->m_player->m_entityData.name[0] || !g->m_charactersDatabase.isOpen()) return 0;
    if (g->m_selectedCharacter<0 || g->m_selectedCharacter>=int(g->m_characters.size())) return 0;
    EnterCriticalSection(&g->m_charactersLock);
    auto token=cube::traveler::credential(g->m_charactersDatabase,g->m_selectedCharacter);
    LeaveCriticalSection(&g->m_charactersLock);
    if (token.empty()) return luaL_error(L,"Could not load the character credential");
    lua_pushlstring(L,token.data(),token.size());
    return 1;
}
int rangerCaregiverTarget(lua_State *L) {
    auto *game=static_cast<cube::GameController *>(lua_touserdata(L,1));
    const auto passenger=luaL_checkinteger(L,2);
    const auto caregiver=luaL_checkinteger(L,3);
    bool reachable=false;
    if(game && game->m_player && game->m_player->m_entityData.hp>0 && passenger && caregiver &&
       game->m_interactionCreatureId==passenger && game->m_creatureBehindPassenger==caregiver) {
        auto *ranger=game->m_world.creatureByID(passenger);
        auto *healer=game->m_world.creatureByID(caregiver);
        if(ranger && healer) {
            const auto &patient=ranger->m_entityData;
            const auto &medicine=healer->m_entityData;
            namespace trail=cube::wollay::ranger;
            const auto shoulder=plasma::Vector<3,float>(patient.position-game->m_player->m_entityData.position);
            reachable=patient.hp>0 && medicine.hp>0 && patient.currentAbility==cube::AbilitySit &&
                shoulder.squaredLength()<=25.f &&
                patient.questZone[2]==(tag|(trail::Site<<8)|trail::Traveler) &&
                medicine.questZone[2]==(tag|(trail::Site<<8)|trail::Healer) &&
                patient.questZone[0]==medicine.questZone[0] && patient.questZone[1]==medicine.questZone[1];
        }
    }
    lua_pushboolean(L,reachable);
    return 1;
}

int project(lua_State *L) {
    auto *g=static_cast<cube::GameController *>(lua_touserdata(L,1));
    if (!g || !g->m_player) return 0;
    Point p={cube::Fixed(luaL_checknumber(L,2)),cube::Fixed(luaL_checknumber(L,3)),cube::Fixed(luaL_checknumber(L,4))};
    bool map=lua_toboolean(L,5);
    if (map!=g->m_mapOpen || (map && (!g->m_mapScreen || !g->m_mapScreen->isVisible()))) return 0;
    plasma::Vector<3,float> v;
    if (map) {
        auto relative=p-g->m_player->m_entityData.position;
        v=g->m_worldMap.m_view*(plasma::Vector<3,float>(relative)-g->getMapOffset());
    } else {
        p[0]+=g->m_drawOriginX; p[1]+=g->m_drawOriginY;
        v=g->m_viewMatrix*plasma::Vector<3,float>(p);
    }
    if (v[2]<=0) return 0;
    v=(map?g->m_worldMap.m_projection:g->m_projectionMatrix)*v;
    if (std::abs(v[0])>1 || std::abs(v[1])>1) return 0;
    lua_pushnumber(L,(1+v[0])*0.5*g->m_windowWidth);
    lua_pushnumber(L,(1-v[1])*0.5*g->m_windowHeight);
    return 2;
}
int mapReference(lua_State *L) {
    auto *g=static_cast<cube::GameController *>(lua_touserdata(L,1));
    if (!g || !g->m_mapOpen || !g->m_player || !g->m_world.m_livingGeography) return 0;
    const auto at=g->m_player->m_entityData.position+Point(g->getMapOffset());
    lua_pushinteger(L,int(at[0])-cube::wollay::WorldMidpoint);
    lua_pushinteger(L,int(at[1])-cube::wollay::WorldMidpoint);
    return 2;
}
int mapOpen(lua_State *L) {
    auto *g=static_cast<cube::GameController *>(lua_touserdata(L,1));
    lua_pushboolean(L,g && g->m_mapOpen && g->m_mapScreen && g->m_mapScreen->isVisible());
    return 1;
}
// UI callbacks run after the world, minimap and character preview. None of
// those pipelines accept the vertex declaration used by Plasma's fillRectangle.
struct PaperVertex { float x,y,z,rhw; D3DCOLOR color; };
std::vector<PaperVertex> paperVertices;
void flushPaper(cube::GameController *g) {
    if (paperVertices.empty()) return;
    auto *device=g->m_device;
    IDirect3DStateBlock9 *prior=nullptr;
    if (SUCCEEDED(device->CreateStateBlock(D3DSBT_ALL,&prior))) {
        device->SetVertexShader(nullptr);
        device->SetPixelShader(nullptr);
        device->SetFVF(D3DFVF_XYZRHW|D3DFVF_DIFFUSE);
        device->SetTexture(0,nullptr);
        device->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_SELECTARG1);
        device->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_DIFFUSE);
        device->SetTextureStageState(0,D3DTSS_ALPHAOP,D3DTOP_SELECTARG1);
        device->SetTextureStageState(0,D3DTSS_ALPHAARG1,D3DTA_DIFFUSE);
        device->SetTextureStageState(1,D3DTSS_COLOROP,D3DTOP_DISABLE);
        device->SetRenderState(D3DRS_ZENABLE,FALSE);
        device->SetRenderState(D3DRS_ZWRITEENABLE,FALSE);
        device->SetRenderState(D3DRS_STENCILENABLE,FALSE);
        device->SetRenderState(D3DRS_SCISSORTESTENABLE,FALSE);
        device->SetRenderState(D3DRS_FOGENABLE,FALSE);
        device->SetRenderState(D3DRS_LIGHTING,FALSE);
        device->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE);
        device->SetRenderState(D3DRS_ALPHATESTENABLE,FALSE);
        device->SetRenderState(D3DRS_ALPHABLENDENABLE,TRUE);
        device->SetRenderState(D3DRS_BLENDOP,D3DBLENDOP_ADD);
        device->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA);
        device->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_INVSRCALPHA);
        device->SetRenderState(D3DRS_COLORWRITEENABLE,15);
        device->DrawPrimitiveUP(D3DPT_TRIANGLELIST,UINT(paperVertices.size()/3),paperVertices.data(),sizeof(PaperVertex));
        prior->Apply();
        prior->Release();
    }
    paperVertices.clear();
}
int paperBegin(lua_State *) {paperVertices.clear();return 0;}
int paperEnd(lua_State *L) {flushPaper(static_cast<cube::GameController *>(lua_touserdata(L,1)));return 0;}
int panel(lua_State *L) {
    auto *g=static_cast<cube::GameController *>(lua_touserdata(L,1));
    auto f=[&](int n) {return float(luaL_checknumber(L,n));};
    const float x=f(2)-.5f,y=f(3)-.5f,right=x+f(4),bottom=y+f(5);
    const auto color=D3DCOLOR_COLORVALUE(f(6),f(7),f(8),f(9));
    if (right>x && bottom>y) {
        const PaperVertex a{x,y,0,1,color},b{right,y,0,1,color},c{right,bottom,0,1,color},d{x,bottom,0,1,color};
        paperVertices.insert(paperVertices.end(),{a,b,c,a,c,d});
        if (paperVertices.size()>=6000) flushPaper(g);
    }
    return 0;
}
// A vertical blend between two colours: lacquered wood, ribbons and soft shadows.
int gradient(lua_State *L) {
    auto *g=static_cast<cube::GameController *>(lua_touserdata(L,1));
    auto f=[&](int n) {return float(luaL_checknumber(L,n));};
    const float x=f(2)-.5f,y=f(3)-.5f,right=x+f(4),bottom=y+f(5);
    const auto top=D3DCOLOR_COLORVALUE(f(6),f(7),f(8),f(9));
    const auto low=D3DCOLOR_COLORVALUE(f(10),f(11),f(12),f(13));
    if (right>x && bottom>y) {
        const PaperVertex a{x,y,0,1,top},b{right,y,0,1,top},c{right,bottom,0,1,low},d{x,bottom,0,1,low};
        paperVertices.insert(paperVertices.end(),{a,b,c,a,c,d});
        if (paperVertices.size()>=6000) flushPaper(g);
    }
    return 0;
}
float inkWidth(cube::GameController *g,const std::wstring &t,float size) {
    auto *font=g->m_engine->getFontEngine()->getFont(L"resource1.dat");
    if(!font) return size*float(t.size());
    plasma::Matrix<float> matrix;matrix.identity();
    plasma::Vector<2,float> lo,hi;
    font->measure(t,matrix,size,0,0,2,0,lo,hi,0,true,-1,true);
    return hi[0]-lo[0];
}
std::wstring captionString(lua_State *L,int index) {
    const auto *s=luaL_checkstring(L,index);
    int count=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s,-1,nullptr,0);
    if (!count) return {};
    std::wstring value(count,0);
    MultiByteToWideChar(CP_UTF8,0,s,-1,value.data(),count);
    value.resize(count-1);
    return value;
}
int measureInk(lua_State *L) {
    auto *g=static_cast<cube::GameController *>(lua_touserdata(L,1));
    lua_pushnumber(L,inkWidth(g,captionString(L,2),float(luaL_checknumber(L,3))));
    return 1;
}
int caption(lua_State *L) {
    auto *g=static_cast<cube::GameController *>(lua_touserdata(L,1));
    flushPaper(g);
    g->m_device->SetRenderState(D3DRS_ZENABLE,FALSE);
    g->m_device->SetRenderState(D3DRS_STENCILENABLE,FALSE);
    float x=float(luaL_checknumber(L,2)),y=float(luaL_checknumber(L,3)),size=float(luaL_checknumber(L,5));
    const auto t=captionString(L,4);
    float color[4]={float(luaL_checknumber(L,6)),float(luaL_checknumber(L,7)),float(luaL_checknumber(L,8)),1};
    constexpr float shadow[4]={0,0,0,0.85f}, clear[4]={};
    // Light lettering over the world, wood or leather takes the Alpha black rim
    // (a stroke pass under the fill); dark ink on paper stays a plain pen line.
    // Argument 10 forces the rim on (true) or off (false).
    const float ink=0.30f*color[0]+0.59f*color[1]+0.11f*color[2];
    const bool rim=lua_type(L,10)==LUA_TBOOLEAN ? lua_toboolean(L,10)!=0 : ink>=0.42f;
    auto *fonts=g->m_engine->getFontEngine();
    if(rim) fonts->renderText(L"resource1.dat",t,0,2,x,y,size,size>=11.f?3.f:2.f,clear,shadow,clear,0,g->m_windowWidth,true);
    fonts->renderText(L"resource1.dat",t,0,2,x,y,size,0,color,clear,clear,0,g->m_windowWidth,true);
    if(lua_toboolean(L,9)) {
        lua_pushnumber(L,inkWidth(g,t,size));return 1;
    }
    return 0;
}
int portrait(lua_State *L) {
    auto *g=static_cast<cube::GameController *>(lua_touserdata(L,1));
    flushPaper(g);
    auto *sprite=g->m_world.m_spriteManager.sprite(arg(L,2));
    if (sprite) g->drawSpriteModel(float(luaL_checknumber(L,3)),float(luaL_checknumber(L,4)),
        {15,0,float(luaL_checknumber(L,6))},float(luaL_checknumber(L,5)),sprite,0.15f);
    return 0;
}
#endif
#include "cartography.h"
#ifndef CUBE_SERVER
#include "local_discoveries.h"
#endif
#include "field_notes.h"
#ifndef CUBE_SERVER
#include "shore_sketch.h"
#endif
#include "quest_hearing.h"
}
#ifdef CUBE_SERVER
extern "C" __declspec(dllexport) int luaopen_quest_server(lua_State *L) {
#else
extern "C" __declspec(dllexport) int luaopen_quest_client(lua_State *L) {
#endif
    const luaL_Reg api[]={{"land_info",landInfo},{"inn_seat",innSeat},{"mark_inn",markInn},{"cave_site",caveSite},{"living_layout",livingLayout},{"archival",archivalStories},{"dead_land",biomeAt},{"floor_at",floorAt},{"surface",surface},{"mark",mark},{"actor",actor},
        {"appearance",appearance},{"grove_look",groveLook},{"travel_look",travelLook},{"players",players},{"identity",identity},{"profile",profile},{"adopt_quest",adoptQuest},
        {"checkpoint",checkpoint},{"field_realm",fieldRealm},{"vicinity",vicinity},{"listen_pair",listenPair},{"motion",motion},{"position",position},
        {"quest_commit",questCommit},{"ranger_release",rangerRelease},{"ranger_recover",rangerRecover},{"ranger_carry",rangerCarry},{"ranger_bandage",rangerBandage},{"ranger_condition",rangerCondition},{"toggle",toggle},{"advance_wraith",advanceWraith},{"touch",touch},{"open_gate",openGate},{"lanris_return",lanrisReturn},{"grove_step",groveStep},{"open_grove_threshold",openGroveThreshold},{"grove_pulse",grovePulse},{"grove_landing",groveLanding},{"drop_pose",dropPose},{"quest_hit",questHit},
        {"wayposts",wayposts},{"read_waypost",readWaypost},{"light",light},{"airship_clear",airshipClear},{"archival_cue",archivalCue},{"archival_foot",archivalFoot},{"patrol",patrol},
#ifndef CUBE_SERVER
        {"shore_sketch",shoreSketch},
        {"caption",caption},{"ink_width",measureInk},{"panel",panel},{"gradient",gradient},{"paper_begin",paperBegin},{"paper_end",paperEnd},{"portrait",portrait},{"project",project},{"ranger_caregiver_target",rangerCaregiverTarget},{"map_open",mapOpen},{"map_reference",mapReference},{"listen_line",listenLine},{"annotations",mapAnnotations},{"credential",credential},{"character_epoch",characterEpoch},{"quest_pose",questPose},{"carrier_throw_held",carrierThrowHeld},{"spectral",spectral},
        {"bond_origins",bondOrigins},{"field_store",fieldStore},{"field_survey",fieldSurvey},{"field_coordinates",fieldCoordinates},{"field_species_name",fieldSpeciesName},{"pack_notebook",packNotebook},{"stow_for_reading",stowForReading},{"book_pose",bookPose},{"note_character",noteCharacter},
#endif
        {nullptr,nullptr}};
    luaL_newlib(L,api);
    return 1;
}
