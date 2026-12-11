#pragma once
#include <winsock2.h>
#include <initializer_list>
#include <filesystem>
#include <string>
#include <variant>
#include <vector>

namespace cube {
class Creature;
class World;
class GameController;
class Zone;
struct Item;
struct ItemStack;
struct HitPacket;
struct ServerUpdates;
}
namespace nova {
#define NOVA_EVENTS(X) NOVA_BASE_EVENTS(X) X(TeamRelation, "combat.team_relation") X(Pose, "animation.pose") X(FrameComplete, "render.frame_complete") X(FieldRecord, "journal.record")
#define NOVA_BASE_EVENTS(X)                                                                                                 \
    X(Ready, "ready")                                                                                                  \
    X(Tick, "world.tick") X(Terrain, "terrain.height") X(Zone, "zone.generate") X(Spawn, "creature.spawn")             \
        X(Step, "creature.tick") X(HP, "stat.max_hp") X(Attack, "stat.attack") X(Hit, "combat.damage")                 \
            X(Buff, "effect.duration") X(Cooldown, "ability.cooldown") X(Animation, "animation.time")                  \
                X(Key, "input.key") X(Hud, "ui.draw") X(Sound, "sound.volume") X(Message, "net.message")               \
                    X(Use, "item.use") X(DamageApplied, "combat.damage_applied")
#define NOVA_ENUM(key, name) key,
enum Event {
    NOVA_EVENTS(NOVA_ENUM) Count
};
#undef NOVA_ENUM
struct Field {
    const char *key;
    std::variant<long long, double, const char *, void *> value;
    Field(const char *k, int v)
        : key(k),
          value(static_cast<long long>(v))
    {}
    Field(const char *k, long long v)
        : key(k),
          value(v)
    {}
    Field(const char *k, double v)
        : key(k),
          value(v)
    {}
    Field(const char *k, const char *v)
        : key(k),
          value(v)
    {}
    Field(const char *k, void *v)
        : key(k),
          value(v)
    {}
};
struct Context {
    cube::World *world = nullptr;
    cube::Creature *creature = nullptr;
    cube::Zone *zone = nullptr;
    cube::GameController *game = nullptr;
};
bool start();
bool checking();
bool active(Event event);
// 2.2.12: whether the launcher plan started this mod's scripts (mods/<id>/main.lua).
bool loaded(const std::string &id);
double fire(Event event, double value, Context context, std::initializer_list<Field> fields = {},
            const std::string *recipient = nullptr, const std::string *payload = nullptr);
int teamRelation(cube::World &world, cube::Creature *a, cube::Creature *b);
void damageApplied(cube::World &world, cube::Creature &target, const cube::HitPacket &hit, float hpBefore);
void tick(cube::World *world, int ms, cube::ServerUpdates *outgoing);
void hud(cube::GameController *game);
const std::vector<std::string> &modelFiles();
int modelSlot(const std::string &mod, const std::string &file, int fallback);
bool makeDefinedItem(const std::string &key, cube::Item &item);
int itemModel(const cube::Item &item);
const std::wstring *itemName(const cube::Item &item);
bool useItem(cube::GameController *game, cube::ItemStack *stack);
std::filesystem::path asset(const std::filesystem::path &name);
bool databaseAsset(const char *db, const std::string &key, unsigned char *&data, int &size);

constexpr int Mismatch = 0x4e560002;
constexpr int MessagePacket = 0x4e560003;
const std::string &packFingerprint();
void sendPackHint(SOCKET socket);
std::string receivePackHint(SOCKET socket);
bool sendFingerprint(SOCKET socket);
bool matchesFingerprint(SOCKET socket);
void attach(SOCKET socket, long long peer);
void detach(SOCKET socket);
bool receiveMessage(SOCKET socket);
bool sendMessages(SOCKET socket);
}
