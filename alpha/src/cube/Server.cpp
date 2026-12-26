#include "cube/SessionClock.h"
#include "cube/Frontier.h"
#include "cube/WollayScar.h"
#include "cube/WorldDifficulty.h"
#include "cube/WollayCaves.h"
#include "cube/ZoneSurvey.h"
#include "cube/AirshipSnapshot.h"
#include "cube/WollayLegends.h" // 2.2.40: landmarks stream farther (landmark below)
#include "cube/WonderNights.h"
#include "cube/RoadStories.h"
#include "Nova.h"
// The client uses Server for local update queues. The dedicated server also manages sockets, connection threads and player sessions.
#include "cube/Server.h"
#include "cube/BoomerangFlight.h"
#include "cube/HitPacket.h"
#include "cube/Fieldcraft.h"
#include "cube/TravelRemedies.h"
#include "cube/Elixirs.h" // patch 748: a potion's buff is the host's to give
#include "cube/PartyDowned.h"
#include "cube/SmokeCover.h"
#include "cube/Petrify.h"
#include "cube/VigilCombat.h"
#include "cube/VigilDelivery.h"
#include "cube/BuffPacket.h"
#include "cube/BulletPacket.h"
#include "cube/DefaultBlocks.h"
#include "cube/World.h"
#include "cube/Creature.h"
#include "PartyThreat.h"
#include "cube/CreatureIds.h"
#include "cube/RaceIds.h"
#include "cube/BytesIO.h"
#include "cube/Network.h"
#include "Thread.h"
#include <cstdlib>
#include <algorithm>
#include <cstring>
#include "cube/CookingPot.h" // 2.2.223: clients may not send the host's meal buff
#include <iostream>
#include <map>
#include <mmsystem.h>

namespace cube {
// The listen backlog (anonymous: this file's own). The accept and send threads' values stay
// literals: a lambda's closure name follows its body.
namespace {
enum {
    ListenBacklog = 10
};
#ifdef CUBE_SERVER
// 2.2.40: a few creatures are landmarks a traveler sees from afar: a legend crossing the country (the
// whale, the walking keep, the fox, the wyrm), a wonder's heart (a storm's Thunderhead on its summit, the
// Lamplighter at the fog's edge), a charged storm's elementals on the hilltops and a rival company at its
// fight. Everything else reaches a guest within 200 blocks as before; these stream out to LandmarkReach, so
// every traveler in the world sees the same giants at the distance the host's own country would show them.
constexpr float LandmarkReach = 420.f;
// 2.2.222: the host now makes the open country's creatures out past the default view's creature range
// (~288 blocks, FoeSpawns.h), so a guest receives enemies and wild creatures to this reach as well; at 200
// they came into being in front of a guest even though they had stood there all along.
constexpr float FoeReach = 330.f;
bool landmark(const Creature &c)
{
    if (c.m_entityData.hp <= 0.f)
        return false;
    const int tag = c.m_entityData.questZone[2];
    if (wonders::actor(tag))
        return wonders::roleOf(tag) == wonders::Heart || wonders::kindOf(tag) == wonders::Storm;
    if (roadstory::actor(tag))
        return roadstory::kindOf(tag) == roadstory::Rival;
    return legends::kind(c) >= 0;
}
#endif
}

#ifdef CUBE_SERVER
// Writes a list's size and its elements' bytes.
template<class T> void writeList(BytesIO &data, const std::list<T> &list)
{
    int count = list.size();
    data.write(&count, sizeof(count));
    for (typename std::list<T>::const_iterator it = list.begin(); it != list.end(); ++it)
        data.write(&*it, sizeof(T));
}

Connection::Connection()
{
    InitializeCriticalSectionAndSpinCount(&lock, 0x80000400);
}

Connection::~Connection()
{
    DeleteCriticalSection(&lock);
}

Server::Server(World *world)
    : m_world(world),
      m_running(false)
{
    m_seed = world->m_seed;
    m_name = world->m_name;
}

Server::~Server()
{
    std::cout << "Stopping server..." << std::endl;
    m_running = false;
    closesocket(m_socket);
    JoinThread(m_acceptThread);
}

#endif

// Appends a tick's world events to what each player still has to receive (particles and sounds
// only within 200 blocks of the player's creature), then the contents of the zones the player
// asked for and the mission state of the zones the player dropped. A player without a creature is
// a null read in the code.
void Server::addServerUpdates(const ServerUpdates &updates)
{
    m_world->enterRegions();
    for (int i = 0; i < (int)m_connections.size(); i++) {
        if (!m_connections[i])
            continue;
        for (const auto &passage:updates.scarPassages)
            if (passage.player==m_connections[i]->creatureId) m_connections[i]->updates.scarPassages.push_back(passage);
        m_connections[i]->updates.blocks.insert(m_connections[i]->updates.blocks.end(), updates.blocks.begin(),
                                                updates.blocks.end());
        m_connections[i]->updates.hits.insert(m_connections[i]->updates.hits.end(), updates.hits.begin(),
                                              updates.hits.end());
        Creature *creature = m_world->creatureByID(m_connections[i]->creatureId);
        for(const auto &cue:updates.rods) {
            auto *angler=m_world->creatureByID(cue.actor);
            if(angler && creature && (angler==creature || plasma::Vector<3,float>(angler->sightPosition()-creature->sightPosition()).squaredLength()<90*90))
                m_connections[i]->updates.rods.push_back(cue);
        }
        for(const auto &cue:updates.journeyCues) {
            Creature *actor=m_world->creatureByID(cue.actor);
            if(actor && creature && (actor==creature || plasma::Vector<3,float>(actor->sightPosition()-creature->sightPosition()).squaredLength()<80*80))
                m_connections[i]->updates.journeyCues.push_back(cue);
        }
        for (std::list<ServerUpdates::ParticlePacket>::const_iterator particle = updates.particles.begin();
             particle != updates.particles.end(); ++particle) {
            plasma::Vector<3, float> offset(particle->position - creature->m_entityData.position);
            if (offset.squaredLength() < 40000.0f)
                m_connections[i]->updates.particles.push_back(*particle);
        }
        for (std::list<ServerUpdates::SoundPacket>::const_iterator sound = updates.sounds.begin();
             sound != updates.sounds.end(); ++sound) {
            plasma::Vector<3, float> offset =
                sound->position - plasma::Vector<3, float>(creature->m_entityData.position);
            if (offset.squaredLength() < 40000.0f)
                m_connections[i]->updates.sounds.push_back(*sound);
        }
        m_connections[i]->updates.projectiles.insert(m_connections[i]->updates.projectiles.end(),
                                                     updates.projectiles.begin(), updates.projectiles.end());
        m_connections[i]->updates.items.insert(m_connections[i]->updates.items.end(), updates.items.begin(),
                                               updates.items.end());
        m_connections[i]->updates.objects.insert(m_connections[i]->updates.objects.end(), updates.objects.begin(),
                                                 updates.objects.end());
        m_connections[i]->updates.buildings.insert(m_connections[i]->updates.buildings.end(), updates.buildings.begin(),
                                                   updates.buildings.end());
        m_connections[i]->updates.pickedUpItems.insert(m_connections[i]->updates.pickedUpItems.end(),
                                                       updates.pickedUpItems.begin(), updates.pickedUpItems.end());
        m_connections[i]->updates.kills.insert(m_connections[i]->updates.kills.end(), updates.kills.begin(),
                                               updates.kills.end());
        m_connections[i]->updates.aggro.insert(m_connections[i]->updates.aggro.end(), updates.aggro.begin(),
                                               updates.aggro.end());
        m_connections[i]->updates.buffs.insert(m_connections[i]->updates.buffs.end(), updates.buffs.begin(),
                                               updates.buffs.end());
        m_connections[i]->updates.missions.insert(m_connections[i]->updates.missions.end(), updates.missions.begin(),
                                                  updates.missions.end());

        EnterCriticalSection(&m_connections[i]->lock);
        std::list<plasma::Vector<2, int>> zones(m_connections[i]->zones);
        std::list<plasma::Vector<2, int>> regionRequests(m_connections[i]->regionRequests);
        m_connections[i]->zones.clear();
        m_connections[i]->regionRequests.clear();
        LeaveCriticalSection(&m_connections[i]->lock);

        // A requested zone: its block changes, items and objects.
        for (std::list<plasma::Vector<2, int>>::iterator it = zones.begin(); it != zones.end(); ++it) {
            m_world->enterRegions();
            Zone *zone = m_world->zone((*it)[0], (*it)[1]);
            playtest::zoneStream(zone?"host-generated":"host-pending",(*it)[0],(*it)[1],i,
                                zone?zone->m_travelCampBase:-1,zone?int(zone->m_objects.size()):-1);
            const auto &ready=m_connections[i]->updates.zonesReady;
            const bool alreadyQueued=std::any_of(ready.begin(),ready.end(),[&](const auto &receipt){
                return receipt.x==(*it)[0] && receipt.y==(*it)[1];
            });
            if (zone && zone->m_travelCampBase>=0 && !alreadyQueued) {
                m_connections[i]->updates.blocks.insert(m_connections[i]->updates.blocks.end(),
                                                        zone->m_blockChanges.begin(), zone->m_blockChanges.end());
                if(zone->m_scarInstance) {
                    ServerUpdates::ScarPassage sheet{};sheet.player=m_connections[i]->creatureId;
                    sheet.reply=wollay::ScarAtlasSheet;sheet.depth=zone->m_scarInstance;
                    sheet.worldSeed=m_world->getSeed();sheet.position={Fixed((*it)[0]*256+128),Fixed((*it)[1]*256+128),Fixed(0)};
                    m_connections[i]->updates.scarPassages.push_back(sheet);
                }
                wollay::snapshotCrownGates(*m_world,*zone,m_connections[i]->updates);
                sky::snapshotSkyGate(*m_world,*zone,m_connections[i]->updates);
                wollay::snapshotFoundryPump(*m_world,*zone,m_connections[i]->updates);
                omen::snapshot(*m_world,*zone,m_connections[i]->updates);
                m_connections[i]->updates.items.push_back(ServerUpdates::ItemListPacket(*zone));
                for (int index = 0; index < (int)zone->m_objects.size(); index++) {
                    ServerUpdates::ZoneObjectPacket object(plasma::Vector<3, int>((*it)[0], (*it)[1], index),
                                                           zone->m_objects[index]);
                    m_connections[i]->updates.objects.push_back(object);
                }
                m_connections[i]->updates.buildings.emplace_back(*zone);
                m_connections[i]->updates.zonesReady.push_back({(*it)[0],(*it)[1],int(zone->m_objects.size())});
            }
            m_world->leaveRegions();
        }
        // A requested region: the mission state of its 8 x 8 records.
        for (std::list<plasma::Vector<2, int>>::iterator it = regionRequests.begin(); it != regionRequests.end();
             ++it) {
            m_world->enterRegions();
            for (int x = 0; x < 8; x++) {
                for (int y = 0; y < 8; y++) {
                    plasma::Vector<2, int> position((*it)[0] * 64 / 8 + x, (*it)[1] * 64 / 8 + y);
                    Region::Record *record = m_world->getRecord(position[0], position[1]);
                    if (record) {
                        ServerUpdates::MissionPacket mission;
                        mission.position = position;
                        mission.mission = record->mission;
                        m_connections[i]->updates.missions.push_back(mission);
                    }
                }
            }
            m_world->leaveRegions();
        }
    }
    m_world->leaveRegions();
}

// The main loop takes the packets the receiving threads queued: hits and buffs for the world's
// update, projectiles for the next broadcast.
void Server::takeBuffs(std::list<BuffPacket> &buffs)
{
    m_world->enterRegions();
    buffs.insert(buffs.end(), m_buffs.cbegin(), m_buffs.cend());
    m_buffs.clear();
    m_world->leaveRegions();
}

void Server::takeBullets(std::list<BulletPacket> &bullets)
{
    m_world->enterRegions();
    bullets.insert(bullets.end(), m_projectiles.cbegin(), m_projectiles.cend());
    m_projectiles.clear();
    m_world->leaveRegions();
}

void Server::takeHits(std::list<HitPacket> &hits)
{
    m_world->enterRegions();
    // A dead or streamed-out foe can leave the local-host request path
    // between receipt and the next simulation step.
    if(m_world->m_vigil)for(auto &h:m_hits)
        if(h.supportRayLight>=128 && !vigil::contact(*m_world,h))vigil::affinity::takeHand(h);
    hits.insert(hits.end(), m_hits.cbegin(), m_hits.cend());
    m_hits.clear();
    m_world->leaveRegions();
}

#ifdef CUBE_SERVER

int receiveAll(SOCKET socket, char *buffer, int length, int flags)
{
    int originalLength = length;
    while (length > 0) {
        int received = recv(socket, buffer, length, flags);
        if (received <= 0)
            return SOCKET_ERROR;
        length -= received;
        buffer += received;
    }
    return originalLength;
}

// Opens the listening socket on port 12345 and starts the thread that accepts the players. Each
// player gets a creature, a connection slot and two threads: one receives the player's packets,
// the other sends the world to the player.
void Server::start()
{
    playtest::zoneStream("host-started");
    std::cout << "Starting server..." << std::endl;
    m_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (m_socket == INVALID_SOCKET)
        std::cout << "Could not create server socket.";
    sockaddr_in address;
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_port = htons(ServerPort);
    const char *loopback = std::getenv("NOVA_LOOPBACK_ONLY");
    address.sin_addr.s_addr = htonl(loopback && std::strcmp(loopback, "1") == 0 ? INADDR_LOOPBACK : INADDR_ANY);
    if (bind(m_socket, (sockaddr *)&address, sizeof(address)) == SOCKET_ERROR)
        { std::cerr << "Nova server could not bind TCP 12345." << std::endl; ExitProcess(4); }
    if (listen(m_socket, ListenBacklog) == SOCKET_ERROR)
        { std::cerr << "Nova server could not listen on TCP 12345." << std::endl; ExitProcess(4); }
    // Each worker owns its slot until its receiver has joined. Allocation of a
    // later slot must never move the container during an existing peer's read.
    m_connections.resize(MaxPlayers, nullptr);
    m_running = true;
    std::cout << "Server started. Enter Q to quit." << std::endl;

    // The accept thread waits 200 ms before each accept, refuses a fifth player, and closes a refused
    // client after 500 ms.
    m_acceptThread = StartThread([this]() {
        std::vector<HANDLE> senders;
        HANDLE receiveThread = 0;
        HANDLE sendThread = 0;
        while (m_running) {
            Sleep(200);
            std::cout << "Waiting for connection." << std::endl;
            SOCKET client = accept(m_socket, 0, 0);
            if (client == INVALID_SOCKET) {
                std::cout << "Connection failed." << std::endl;
                continue;
            }

            // Stops at the first player found, so the count is at most one and the server never reports itself
            // full.
            m_world->enterRegions();
            int players = 0;
            World *world = m_world;
            for (int id = 1; id <= MaxPlayers; id++) {
                if (world->creatureByID(id) && world->creatureByID(id)->m_entityData.hostilityType == HostilityPlayer) {
                    players++;
                }
            }
            world->leaveRegions();

            DWORD helloTimeout=5000;
            setsockopt(client,SOL_SOCKET,SO_RCVTIMEO,(char*)&helloTimeout,sizeof(helloTimeout));
            int packetId = 0;
            if (receiveAll(client, (char *)&packetId, sizeof(packetId), 0) == SOCKET_ERROR) {
                closesocket(client);
                continue;
            }
            if (packetId != PacketHello) {
                closesocket(client);
                continue;
            }
            int version = 0;
            if (receiveAll(client, (char *)&version, sizeof(version), 0) == SOCKET_ERROR) {
                closesocket(client);
                continue;
            }
            std::cout << "Client version: " << version << std::endl;
            if (players >= 4) {
                int reply = PacketServerFull;
                send(client, (char *)&reply, sizeof(reply), 0);
                Sleep(500);
                closesocket(client);
                std::cout << "Server is full. Closing client connection." << std::endl;
                continue;
            }
            if (version != ProtocolVersion) {
                int serverVersion = ProtocolVersion;
                send(client, (char *)&serverVersion, sizeof(serverVersion), 0);
                Sleep(500);
                closesocket(client);
                std::cout << "Wrong client version. Closing client connection." << std::endl;
                continue;
            }
            if (!nova::matchesFingerprint(client)) {
                int reply=nova::Mismatch;
                if(send(client,(char*)&reply,sizeof(reply),0)==sizeof(reply))nova::sendPackHint(client);
                closesocket(client); continue;
            }
            // The five-second limit bounds the greeting only. A connected
            // traveler can legitimately wait much longer behind terrain generation.
            DWORD inPlayTimeout=0;
            if(setsockopt(client,SOL_SOCKET,SO_RCVTIMEO,reinterpret_cast<const char*>(&inPlayTimeout),sizeof(inPlayTimeout))==SOCKET_ERROR) {
                closesocket(client);
                continue;
            }
            packetId = PacketWelcome;
            send(client, (char *)&packetId, sizeof(packetId), 0);
            std::cout << "New connection." << std::endl;

            // The first free creature id from 1 to 10 becomes the player's.
            world = m_world;
            long long creatureId = 0;
            world->enterRegions();
            for (int id = 1; id <= MaxPlayers; id++) {
                if (!world->creatureByID(id)) {
                    creatureId = id;
                    break;
                }
            }
            if (creatureId == 0) {
                world->leaveRegions();
                closesocket(client);
                continue;
            }

            Creature *creature = new Creature(creatureId);
            m_world->m_creatures[creatureId] = creature;
            creature->reset();
            creature->m_awaitingField=true;
            creature->m_entityData.position = m_world->m_arrivalPosition;
            // A new player's box: 0.8 x 0.8 x 1.8 blocks, one and a half times over.
            creature->m_entityData.appearance.size = plasma::Vector<3, float>(0.8f, 0.8f, 1.8f) * 1.5f;
            creature->m_entityData.rotation = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
            creature->m_entityData.velocity = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
            creature->m_entityData.flags = 0;
            creature->m_entityData.level = 1;
            creature->m_entityData.hp = creature->maxHP();
            creature->m_entityData.hostilityType = HostilityPlayer;
            creature->m_entityData.race = RaceBandit;
            creature->m_entityData.origin = creature->m_entityData.position;
            creature->m_entityData.equipment.weaponRight.material = ItemMaterialIron;
            creature->m_entityData.equipment.weaponRight.category = ItemCategoryWeapon;
            creature->m_entityData.equipment.weaponRight.id = WeaponMace;
            creature->m_entityData.equipment.weaponLeft.material = ItemMaterialIron;
            creature->m_entityData.equipment.weaponLeft.category = ItemCategoryWeapon;
            creature->m_entityData.equipment.weaponLeft.id = WeaponMace;
            creature->m_entityData.classType = ClassWarrior;
            fillAppearance(creature->m_entityData.race, creature->m_entityData.appearance, 0);
            creature->m_entityData.position[2] += Fixed(creature->m_entityData.appearance.size[2]*.5f+.05f);
            creature->m_entityData.origin = creature->m_entityData.position;
            world->leaveRegions();

            // Fifty cookies and a wooden bow.
            Item item;
            item.category = ItemCategoryConsumable;
            item.id = ConsumableCookie;
            item.material = 0;
            item.level = 1;
            int cookies = 50;
            while (cookies--)
                creature->m_inventory.add(item);
            item.category = ItemCategoryWeapon;
            item.id = WeaponBow;
            item.material = ItemMaterialWood;
            item.level = 1;
            creature->m_inventory.add(item);

            // The first free connection slot is the player's number.
            m_world->enterRegions();
            int slot = 0;
            while (slot < (int)m_connections.size()) {
                if (!m_connections[slot]) {
                    m_connections[slot] = new Connection();
                    break;
                }
                slot++;
            }
            if (slot == (int)m_connections.size())
                m_connections.push_back(new Connection());
            m_connections[slot]->socket = client;
            m_connections[slot]->creatureId = creatureId;
            nova::attach(client,creatureId);
            m_world->leaveRegions();
            std::cout << "Player " << slot << " joined." << std::endl;

            packetId = PacketEntityData;
            send(m_connections[slot]->socket, (char *)&packetId, sizeof(packetId), 0);
            send(m_connections[slot]->socket, (char *)&creatureId, sizeof(creatureId), 0);
            send(m_connections[slot]->socket, (char *)&creature->m_entityData, sizeof(Creature::EntityData), 0);
            world->enterRegions();
            packetId = world->m_marketTerritories>=7 ? PacketPolishSeed : world->m_marketTerritories==6 ? PacketReliefSeed : world->m_marketTerritories==5 ? PacketConfluenceSeed : world->m_marketTerritories==4 ? PacketFoldedSeed : world->m_marketTerritories==3 ? PacketTradingSeed : world->m_marketTerritories==2 ? PacketHinterlandSeed : world->m_marketTerritories==1 ? PacketRegionalSeed : world->m_livingGeography ? PacketLivingSeed :
                       world->m_compactSettlements ? PacketCompactSeed : world->m_hasMarketWard ? PacketMarketSeed : PacketSeed;
            int seed = world->getSeed();
            const auto &depths = world->m_legacyTownDepthRecords;
            const int count = (!depths.empty() && depths.front() < 0) ? -1 : int(depths.size());
            BytesIO layout;
            layout.write(&packetId, sizeof(packetId));
            layout.write(&seed, sizeof(seed));
            layout.write(&count, sizeof(count));
            if (count > 0) layout.write(depths.data(), count * sizeof(int));
            if (packetId==PacketPolishSeed || packetId==PacketReliefSeed || packetId==PacketConfluenceSeed || packetId==PacketFoldedSeed || packetId==PacketTradingSeed || packetId==PacketHinterlandSeed || packetId==PacketRegionalSeed || packetId==PacketLivingSeed || packetId==PacketCompactSeed)
                for (int k=0;k<3;++k) layout.write(&world->m_arrivalPosition[k].raw,sizeof(long long));
            if (packetId==PacketCompactSeed) layout.write(&world->m_obstructedLegacyRoad,sizeof(int));
            // Revision 7 (new in this protocol version) also carries the world's archival-story choice.
            const int archivalStories=world->m_archivalStories?1:0;
            if (packetId==PacketPolishSeed) layout.write(&archivalStories,sizeof(int));
            // 2.2.20 (protocol 0x4e56000d): and the world's difficulty (WorldDifficulty.h), the host's.
            const int worldDifficulty=difficulty::level();
            if (packetId==PacketPolishSeed) {
                layout.write(&worldDifficulty,sizeof(int));
                frontier::writeRegions(layout,world->m_legacyFrontierRegions);
            }
            world->leaveRegions();
            for (int sent = 0; sent < layout.size();) {
                int n = send(client, layout.data() + sent, layout.size() - sent, 0);
                if (n <= 0) { shutdown(client, SD_BOTH); break; }
                sent += n;
            }

            std::vector<Connection *> &connections = m_connections;
            std::list<HitPacket> &hits = m_hits;
            std::list<BuffPacket> &buffs = m_buffs;
            std::list<BulletPacket> &projectiles = m_projectiles;
            auto &running = m_running;
            // The receiving thread queues the player's packets; it captures `this` without using it.
            receiveThread = StartThread([world, &connections, slot, creatureId, &hits, &buffs, &projectiles, &running,
                                         this]() {
                bool disconnected = false;
                vigil::affinity::CastTrace casts;
                while (running && connections[slot] && !disconnected) {
                    int packetId = 0;
                    if (receiveAll(connections[slot]->socket, (char *)&packetId, sizeof(packetId), 0) == SOCKET_ERROR)
                        break;
                    switch (packetId) {
                    case PacketEntityData: {
                        // The player's entity data, compressed.
                        BytesIO data;
                        int size = 0;
                        if (receiveAll(connections[slot]->socket, (char *)&size, sizeof(size), 0) == SOCKET_ERROR) {
                            disconnected = true;
                            continue;
                        }
                        if (size <= 0) {
                            disconnected = true;
                            continue;
                        }
                        data.m_data.resize(size);
                        if (receiveAll(connections[slot]->socket, data.data(), size, 0) == SOCKET_ERROR) {
                            disconnected = true;
                            continue;
                        }
                        if(!data.tryDecompress() || data.size()<int(sizeof(long long))) {disconnected=true;continue;}
                        // The packet's creature id is read and ignored: the data always goes to the connection's own
                        // Creature.
                        long long id = 0;
                        data.read(&id, sizeof(id));
                        world->enterRegions();
                        Creature::EntityData entityData(world->creatureByID(creatureId)->m_entityData);
                        world->leaveRegions();
                        readEntityData(data, entityData);
                        world->enterRegions();
                        if(world->m_vigil) {
                            entityData.hostilityType=HostilityPlayer;
                            if(vigil::marked(entityData.questZone[2]))entityData.questZone={0,0,0};
                        }
                        world->creatureByID(creatureId)->m_entityData = entityData;
                        legacy::lockPosition(*world,*world->creatureByID(creatureId));
                        downed::lockPosition(*world,*world->creatureByID(creatureId));
                        world->leaveRegions();
                        break;
                    }
                    case PacketTravelerReady: {
                        world->enterRegions();
                        if(auto *guest=world->creatureByID(creatureId);guest && guest->m_awaitingField) {
                            guest->m_awaitingField=false;
                            const auto &p=guest->m_entityData.position;
                            playtest::zoneStream("host-traveler-ready",int(p[0])/BlocksPerZone,int(p[1])/BlocksPerZone,slot);
                        }
                        world->leaveRegions();
                        break;
                    }
                    case PacketInteraction: {
                        Interaction interaction;
                        if (receiveAll(connections[slot]->socket, (char *)&interaction, sizeof(interaction), 0) ==
                            SOCKET_ERROR) {
                            disconnected = true;
                            continue;
                        }
                        world->enterRegions();
                        world->creatureByID(creatureId)->m_interactions.push_back(interaction);
                        world->leaveRegions();
                        break;
                    }
                    case nova::MessagePacket:
                        disconnected=!nova::receiveMessage(connections[slot]->socket); break;
                    case PacketChat: {
                        int length;
                        if (receiveAll(connections[slot]->socket, (char *)&length, sizeof(length), 0) == SOCKET_ERROR) {
                            disconnected = true;
                            continue;
                        }
                        if (length <= 0)
                            break;
                        std::wstring text(length, 0);
                        if (receiveAll(connections[slot]->socket, (char *)&text[0], length * 2, 0) == SOCKET_ERROR) {
                            disconnected = true;
                            continue;
                        }
                        // To every connection; an empty slot is not checked.
                        world->enterRegions();
                        for (int i = 0; i < (int)connections.size(); i++) {
                            Connection::ChatLine line;
                            line.text = text;
                            line.creatureId = creatureId;
                            if(connections[i]) connections[i]->chat.push_back(line);
                        }
                        world->leaveRegions();
                        break;
                    }
                    case PacketHit: {
                        HitPacket hit;
                        if (receiveAll(connections[slot]->socket, (char *)&hit, sizeof(hit), 0) == SOCKET_ERROR) {
                            disconnected = true;
                            continue;
                        }
                        world->enterRegions();
                        Creature *from=world->creatureByID(hit.attackerId);
                        Creature *to=world->creatureByID(hit.targetId);
                        auto *owner=world->creatureByID(creatureId);
                        const bool known=hit.hitType==HitTypeDamage || hit.hitType==HitTypeBlock ||
                            hit.hitType==HitTypeDodge || hit.hitType==HitTypeMiss ||
                            hit.hitType==HitTypeMana || hit.hitType==HitTypeTameness;
                        const bool authorized=!world->m_vigil || (from && to && owner && known &&
                            ((!vigil::marked(to->m_entityData.questZone[2])) ||
                             (hit.damage>=0.f && (hit.damage==0.f || hit.hitType!=HitTypeTameness))) &&
                            !(to!=owner && to->m_entityData.hostilityType==HostilityPlayer && hit.hitType==HitTypeDamage && hit.damage>0.f) &&
                            (hit.attackerId==creatureId || hit.attackerId==owner->m_petId ||
                             hit.attackerId==owner->m_companionId) && std::isfinite(hit.damage));
                        if (authorized && !(from && to && from->m_entityData.hostilityType==HostilityPlayer &&
                              to->m_entityData.hostilityType==HostilityPlayer && hit.attackerId!=creatureId)) {
                            if(world->m_vigil) {
                                if(from==owner && vigil::contact(*world,hit))
                                    casts.receive(hit,*owner,session_clock::milliseconds());
                                else vigil::affinity::takeHand(hit);
                            }
                            hits.push_back(hit);
                        }
                        world->leaveRegions();
                        break;
                    }
                    case PacketBuff: {
                        BuffPacket buff;
                        if (receiveAll(connections[slot]->socket, (char *)&buff, sizeof(buff), 0) == SOCKET_ERROR) {
                            disconnected = true;
                            continue;
                        }
                        world->enterRegions();
                        if(world->m_vigil) {
                            auto *owner=world->creatureByID(creatureId);
                            if(!owner || (buff.sourceId!=creatureId && buff.sourceId!=owner->m_petId &&
                                buff.sourceId!=owner->m_companionId)) { world->leaveRegions();break; }
                        }
                        if(buff.buff.type==petrify::Cast || buff.buff.type==petrify::Stone) {
                            // Only the owning mage can request a cast. The server
                            // alone may supply a stone hold or its duration.
                            if(buff.buff.type==petrify::Cast && buff.sourceId==creatureId &&
                               buff.buff.sourceId==creatureId)buffs.push_back(buff);
                        } else if (buff.buff.type == smoke_cover::Cast) {
                        if (buff.sourceId == creatureId && buff.targetId == creatureId && buff.buff.sourceId == creatureId)
                            buffs.push_back(buff);
                    } else if (buff.buff.type != smoke_cover::Veil && buff.buff.type!=legacy::Signal && buff.buff.type!=fieldcraft::PoseSignal && buff.buff.type!=remedies::Status && buff.buff.type!=cooking::MealBuff && elixir::buffKind(buff.buff.type)<0 &&
                            buff.buff.type!=downed::Signal) buffs.push_back(buff);
                        world->leaveRegions();
                        break;
                    }
                    case PacketProjectile: {
                        BulletPacket projectile;
                        if (receiveAll(connections[slot]->socket, (char *)&projectile, sizeof(projectile), 0) ==
                            SOCKET_ERROR) {
                            disconnected = true;
                            continue;
                        }
                        world->enterRegions();
                        if(world->m_vigil && projectile.ownerId!=creatureId) {
                            world->leaveRegions();break;
                        }
                        if(world->m_vigil && projectile.projectileType==ProjectileMagic)
                            if(auto *p=world->creatureByID(creatureId))casts.launch(*p,session_clock::milliseconds());
                        if(projectile.projectileType==ProjectileBoomerang) {
                            auto *owner=world->creatureByID(creatureId);
                            const bool legacy=projectile.unused30==0;
                            if(owner && projectile.ownerId==creatureId && (legacy ||
                               (projectile.unused30==boomerang::Requested && projectile.unused34>0))) {
                                if(legacy)projectile.unused34=boomerang::nextFlight(owner->m_boomerangSequence);
                                if(!owner->m_boomerangFlight && owner->m_entityData.hp>0.f && boomerang::equipped(*owner) &&
                                   projectile.unused34!=owner->m_boomerangSequence && std::isfinite(projectile.velocity.squaredLength()) &&
                                   projectile.velocity.squaredLength()>.001f && std::isfinite(projectile.damage)) {
                                    owner->m_boomerangSequence=projectile.unused34;
                                    boomerang::launch(projectile,*owner,projectile.unused34);
                                    if(legacy)projectile.unused30=boomerang::Legacy;
                                    projectile.home=owner->m_entityData.spawnSlot;
                                    projectile.velocity=projectile.velocity.normalized()*100.f;
                                    projectile.knockback=std::clamp(projectile.knockback,0.f,.2f);
                                    if(!std::isfinite(projectile.knockback))projectile.knockback=0.f;
                                    projectile.strength=projectile.knockback;
                                    projectile.sizeInBlocks=2.f+10.f*projectile.knockback;
                                    projectile.visualSize=owner->m_entityData.appearance.weaponScale;
                                    projectile.damage=std::clamp(projectile.damage,0.f,owner->attackPower()*4.f);
                                    projectile.slowedTime=0;projectile.element=0;
                                    world->m_projectiles.push_back(projectile);
                                    projectiles.push_back(projectile);
                                } else if(!legacy && owner->m_boomerangFlight!=projectile.unused34) {
                                    connections[slot]->updates.journeyCues.push_back(boomerang::receipt(creatureId,projectile.unused34,world->getSeed()));
                                }
                            }
                        } else if (!journey::thrownSpear(projectile)) projectiles.push_back(projectile);
                        world->leaveRegions();
                        break;
                    }
                    case PacketZoneRequest: {
                        plasma::Vector<2, int> zone;
                        if (receiveAll(connections[slot]->socket, (char *)&zone, sizeof(zone), 0) == SOCKET_ERROR) {
                            disconnected = true;
                            continue;
                        }
                        EnterCriticalSection(&connections[slot]->lock);
                        auto &requests=connections[slot]->zones;
                        if(std::find(requests.begin(),requests.end(),zone)==requests.end())requests.push_back(zone);
                        playtest::zoneStream("host-request",zone[0],zone[1],slot);
                        LeaveCriticalSection(&connections[slot]->lock);
                        break;
                    }
                    case PacketRegionRequest: {
                        plasma::Vector<2, int> region;
                        if (receiveAll(connections[slot]->socket, (char *)&region, sizeof(region), 0) == SOCKET_ERROR) {
                            disconnected = true;
                            continue;
                        }
                        EnterCriticalSection(&connections[slot]->lock);
                        auto &requests=connections[slot]->regionRequests;
                        if(std::find(requests.begin(),requests.end(),region)==requests.end())requests.push_back(region);
                        LeaveCriticalSection(&connections[slot]->lock);
                        break;
                    }
                    }
                }
                playtest::zoneStream("host-receive-ended",-1,-1,slot,WSAGetLastError());
                shutdown(connections[slot]->socket,SD_BOTH);
            });
            // Readiness, active controls and world receipts must keep pace with the
            // simulation even when the host process runs below normal.
            SetThreadPriority(receiveThread, THREAD_PRIORITY_NORMAL);
            // The sending thread also removes the player when the connection ends.
            sendThread = StartThread([world, &connections, slot, creatureId, &running, this, receiveThread]() {
                // The entity data last sent to the player, and this tick's.
                std::map<long long, Creature::EntityData> sent;
                std::map<long long, Creature::EntityData> visible;
                bool disconnected = false;
                timeBeginPeriod(1);
                const auto startTime = session_clock::milliseconds();
                DWORD lastHullFrame=0;
                int lastHullCount=-1;
                while (running && connections[slot]) {
                    if (!nova::sendMessages(connections[slot]->socket)) break;
                    visible.clear();
                    // Nearby physical hulls share the peer frame with player and object updates.
                    std::vector<Zone::AirshipState> objects;
                    world->enterRegions();

                    // Send known actors immediately. For a new arrival the party
                    // comes first, then the closest people and threats. A distant
                    // cellar must not hold up a guard standing at the same gate.
                    const Creature *observer=world->creatureByID(creatureId);
                    std::vector<std::pair<float,Creature *>> newcomers;
                    for(const auto &entry:world->m_creatures) {
                        Creature *actor=entry.second;
                        if(!actor || entry.first==creatureId || !observer)continue;
                        const bool party=actor->m_entityData.hostilityType==HostilityPlayer;
                        const float distance=plasma::Vector<3,float>(actor->m_entityData.position-
                            observer->m_entityData.position).squaredLength();
                        if(!party && distance>40000.f &&
                           (distance>LandmarkReach*LandmarkReach || !landmark(*actor)) &&
                           (distance>FoeReach*FoeReach || actor->m_entityData.hostilityType!=HostilityEnemy))continue; // 2.2.40, 2.2.222
                        if(party || sent.count(entry.first))boss_hud::snapshot(*world,*actor,visible[entry.first]);
                        else newcomers.emplace_back(distance,actor);
                    }
                    if(session_clock::milliseconds()-startTime>500 && !newcomers.empty()) {
                        const size_t batch=(std::min)(size_t(6),newcomers.size());
                        std::partial_sort(newcomers.begin(),newcomers.begin()+batch,newcomers.end(),
                            [](const auto &a,const auto &b) {
                                return a.first!=b.first?a.first<b.first:a.second->m_id<b.second->m_id;
                            });
                        for(size_t i=0;i<batch;++i) {
                            auto *actor=newcomers[i].second;
                            boss_hud::snapshot(*world,*actor,visible[actor->m_id]);
                        }
                    }
                    const Creature *ferryObserver=world->creatureByID(creatureId);
                    if(ferryObserver)for (std::map<long long, Zone::Airship *>::iterator it = world->m_airships.begin();
                         it != world->m_airships.end(); ++it) {
                        Zone::Airship *object = it->second;
                        if (!object)
                            continue;
                        plasma::Vector<3, float> offset(object->position - ferryObserver->m_entityData.position);
                        // Airships within 512 blocks (squared).
                        if (offset.squaredLength() > 262144.0f)
                            continue;
                        objects.push_back(*object);
                        if(objects.size()==hull_snapshot::limit)break;
                    }
                    // Forget the creatures that left the world.
                    std::map<long long, Creature::EntityData> remaining;
                    for (std::map<long long, Creature::EntityData>::iterator it = sent.begin(); it != sent.end();
                         ++it) {
                        if (world->m_creatures.find(it->first) != world->m_creatures.end())
                            remaining[it->first] = it->second;
                    }
                    world->leaveRegions();
                    sent = remaining;

                    const auto tickBegan=session_clock::milliseconds();
                    BytesIO frame;
                    // Each visible creature's entity data, compressed: all of it the first time, then what changed.
                    for (std::map<long long, Creature::EntityData>::iterator it = visible.begin(); it != visible.end();
                         ++it) {
                        int packetId = PacketEntityData;
                        frame.write(&packetId,sizeof(packetId));
                        BytesIO data;
                        data.write(&it->first, sizeof(it->first));
                        if (sent.find(it->first) == sent.end())
                            writeEntityData(data, it->second, it->second, true);
                        else
                            writeEntityData(data, sent[it->first], it->second, false);
                        data.compress();
                        int size = data.size();
                        frame.write(&size,sizeof(size));
                        frame.write(data.data(),size);
                    }
                    int packetId = PacketEntitiesEnd;
                    frame.write(&packetId,sizeof(packetId));
                    sent = visible;
                    const int hullCount=int(objects.size());
                    if(hull_snapshot::due(tickBegan,lastHullFrame,hullCount,lastHullCount)) {
                        packetId=PacketObjects;
                        frame.write(&packetId,sizeof(packetId));
                        frame.write(&hullCount,sizeof(hullCount));
                        for(const auto &hull:objects) {
                            const auto record=hull_snapshot::encode(hull);
                            frame.write(record.data(),int(record.size()));
                        }
                        lastHullCount=hullCount;
                        lastHullFrame=tickBegan;
                    }

                    // Take the connection's queued events.
                    world->enterRegions();
                    int time = world->m_time;
                    int day = world->m_day;
                    ServerUpdates updates(connections[slot]->updates);
                    // Queued updates are protected by the world region lock.
                    connections[slot]->updates.blocks.clear();
                    connections[slot]->updates.hits.clear();
                    connections[slot]->updates.particles.clear();
                    connections[slot]->updates.sounds.clear();
                    connections[slot]->updates.projectiles.clear();
                    connections[slot]->updates.items.clear();
                    connections[slot]->updates.objects.clear();
                    connections[slot]->updates.buildings.clear();
                    connections[slot]->updates.pickedUpItems.clear();
                    connections[slot]->updates.kills.clear();
                    connections[slot]->updates.aggro.clear();
                    connections[slot]->updates.buffs.clear();
                    connections[slot]->updates.missions.clear();
                    connections[slot]->updates.scarPassages.clear();
                    connections[slot]->updates.journeyCues.clear();
                    connections[slot]->updates.rods.clear();
                    connections[slot]->updates.zonesReady.clear();
                    // One chat line per tick.
                    Connection::ChatLine chat;
                    if (connections[slot]->chat.size() != 0) {
                        chat = connections[slot]->chat.front();
                        connections[slot]->chat.pop_front();
                    }
                    world->leaveRegions();

                    packetId = PacketTime;
                    frame.write(&packetId,sizeof(packetId));
                    frame.write(&day,sizeof(day));
                    frame.write(&time,sizeof(time));
                    packetId = PacketWorldUpdate;
                    frame.write(&packetId,sizeof(packetId));

                    // The events, compressed.
                    BytesIO data;
                    writeList(data, updates.blocks);
                    writeList(data, updates.hits);
                    writeList(data, updates.particles);
                    writeList(data, updates.sounds);
                    writeList(data, updates.projectiles);
                    writeList(data, updates.objects);
                    int count = updates.items.size();
                    data.write(&count, sizeof(count));
                    for (std::list<ServerUpdates::ItemListPacket>::iterator it = updates.items.begin();
                         it != updates.items.end(); ++it) {
                        data.write(&it->zone, sizeof(it->zone));
                        writeList(data, it->items);
                    }
                    count = updates.buildings.size();
                    data.write(&count, sizeof(count));
                    for (std::list<ServerUpdates::BuildingListPacket>::iterator it = updates.buildings.begin();
                         it != updates.buildings.end(); it++) {
                        ServerUpdates::BuildingListPacket &record = *it;
                        data.write(&record.zone, sizeof(record.zone));
                        writeList(data, record.buildings);
                    }
                    writeList(data, updates.pickedUpItems);
                    writeList(data, updates.kills);
                    writeList(data, updates.aggro);
                    writeList(data, updates.buffs);
                    writeList(data, updates.missions);
                    const bool sendReceipts=!connections[slot]->sentZoneReceiptSupport || !updates.zonesReady.empty();
                    if (!updates.scarPassages.empty() || !updates.journeyCues.empty() || !updates.rods.empty() || sendReceipts) {
                        data.write(&ServerUpdates::ScarPassageTag,sizeof(int));
                        writeList(data,updates.scarPassages);
                    }
                    if (!updates.journeyCues.empty() || !updates.rods.empty() || sendReceipts) {
                        data.write(&ServerUpdates::JourneyTag,sizeof(int));
                        writeList(data,updates.journeyCues);
                    }
                    if(!updates.rods.empty() || sendReceipts) {
                        data.write(&ServerUpdates::RodTag,sizeof(int));
                        writeList(data,updates.rods);
                    }
                    if(sendReceipts) {
                        connections[slot]->sentZoneReceiptSupport=true;
                        data.write(&ServerUpdates::ZoneReceiptTag,sizeof(int));
                        writeList(data,updates.zonesReady);
                        if(playtest::tracingZoneStream())for(const auto &receipt:updates.zonesReady)
                            playtest::zoneStream("host-sent",receipt.x,receipt.y,slot,-1,receipt.objects);
                    }
                    data.compress();
                    int size = data.size();
                    frame.write(&size,sizeof(size));
                    frame.write(data.data(),size);
                    if (!chat.text.empty()) {
                        packetId = PacketChat;
                        frame.write(&packetId,sizeof(packetId));
                        frame.write(&chat.creatureId,sizeof(chat.creatureId));
                        int length = chat.text.size();
                        frame.write(&length,sizeof(length));
                        frame.write(chat.text.data(),length*2);
                    }

                    // Complete this peer's ordered frame even if TCP accepts only
                    // part of a write. The next packet header must follow its data.
                    for(int offset=0;offset<frame.size();) {
                        int written=send(connections[slot]->socket,frame.data()+offset,frame.size()-offset,0);
                        if(written<=0) { disconnected=true; break; }
                        offset+=written;
                    }
                    if(disconnected)break;
                    const auto elapsed=session_clock::milliseconds()-tickBegan;
                    if(elapsed<20)Sleep(DWORD(20-elapsed));
                }
                timeEndPeriod(1);

                // The player has left: remove the creature and the connection.
                shutdown(connections[slot]->socket,SD_BOTH);
                JoinThread(receiveThread);
                world->enterRegions();
                if (connections[slot]) {
                    nova::detach(connections[slot]->socket);
                    closesocket(connections[slot]->socket);
                    if(world->m_vigil) {
                        const auto *p=world->creatureByID(creatureId);
                        const auto owned=[&](long long id) {
                            return id && (id==creatureId || (p && (id==p->m_companionId || id==p->m_petId)));
                        };
                        m_hits.remove_if([&](const auto &h){return owned(h.attackerId);});
                        m_buffs.remove_if([&](const auto &b){return owned(b.sourceId);});
                        m_projectiles.remove_if([&](const auto &b){return owned(b.ownerId);});
                        if(world->m_vigil)vigil::departed(*world,creatureId);
                    }
                    delete world->m_creatures[creatureId];
                    world->m_creatures.erase(creatureId);
                    for (const auto &entry : world->m_creatures) {
                        if (entry.second)
                            entry.second->m_fightingPlayers.erase(creatureId);
                    }
                    delete connections[slot];
                    connections[slot] = 0;
                }
                world->leaveRegions();
            });
            SetThreadPriority(sendThread, THREAD_PRIORITY_NORMAL);
            for(auto it=senders.begin(); it!=senders.end();) {
                if(WaitForSingleObject(*it,0)==WAIT_OBJECT_0) {CloseHandle(*it); it=senders.erase(it);}
                else ++it;
            }
            senders.push_back(sendThread);
        }
        m_world->enterRegions();
        for(auto* connection:m_connections) if(connection) shutdown(connection->socket,SD_BOTH);
        m_world->leaveRegions();
        for(auto sender:senders) JoinThread(sender);
    });
}

#endif
}
