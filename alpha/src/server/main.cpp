#include "Nova.h"
#include "cube/SessionClock.h"
#include "cube/WorldDimensions.h"
#include "cube/SimulationTime.h"
// The dedicated server initializes Winsock, the world and the socket server, then runs fixed-paced updates until q is entered. A worker generates nearby zones and unloads unused ones.
#include "cube/Server.h"
#include "cube/DefaultBlocks.h"
#include "cube/World.h"
#include "cube/Creature.h"
#include "cube/TownDepths.h"
#include "cube/TownRumors.h"
#include "cube/CreatureIds.h"
#include "ExpeditionSurvey.h"
#include "VigilSurvey.h"
#include "Thread.h"
#include "cube/ZoneSurvey.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <mmsystem.h>
#include "cube/CrashGuard.h"
#include "cube/Hosting.h"
#include "cube/WorldDifficulty.h"
#include "ServerConsole.h"

using namespace cube;
// A new seed is below SeedRange; the world steps every UpdateDelay milliseconds.
namespace {
enum {
    SeedRange = 1000000
};
enum {
    UpdateDelay = 20
};
// Patch 743: the console window's close button, Ctrl+C, a log-off or a shutdown stop the server as q does.
// Windows ends the program a few seconds after a close whatever it is doing, so the handler holds the
// close back until the world is saved (or that time is up).
std::atomic<bool> serverRunning{true};
HANDLE worldSaved = nullptr;
BOOL WINAPI consoleEnding(DWORD)
{
    serverRunning = false;
    if (worldSaved)
        WaitForSingleObject(worldSaved, 30000);
    return TRUE;
}
}

int main()
{
    if (GetEnvironmentVariableW(L"NOVA_VIGIL_QA",nullptr,0)>0)
        SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX|SEM_NOOPENFILEERRORBOX);
    cube::crash_guard::install(L"server"); // 2.2.15: a crash leaves nova\logs\crash.log and a minidump
    // Patch 743: a server started on its own asks which world to open (ServerConsole.h).
    const bool asking = server_console::asks(std::getenv("NOVA_HOST_MANAGED") != nullptr,
                                             std::getenv("NOVA_HOST_SEED") && std::getenv("NOVA_HOST_WORLD_HEX"),
                                             _wgetenv(L"NOVA_EXPEDITION_SURVEY") != nullptr) &&
                        !nova::checking();
    if (asking)
        std::cout << "Cube World Nova server is getting ready..." << std::endl;
    if (!nova::start()) return 2;
    if (nova::checking()) return 0;
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);

    server_console::Choice chosen;
    HANDLE heldPage = nullptr;
    if (asking) {
        if (!server_console::portFree(ServerPort)) {
            std::cout << std::endl
                      << "Another Nova server is already running on this PC (a game hosting a world counts)." << std::endl
                      << "Close it first, then start this one again." << std::endl;
            server_console::holdOpen();
            WSACleanup();
            return 4;
        }
        if (!server_console::choose(chosen)) {
            WSACleanup();
            return 0;
        }
        // From here a game on this PC joins this server instead of opening the same save (DedicatedWorld.h).
        // The earlier server world is not in the game's list: its guests know it as before.
        if (chosen.listed)
            heldPage = dedicated::publish(chosen.seed, chosen.name);
        worldSaved = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        SetConsoleCtrlHandler(consoleEnding, TRUE);
        SetConsoleTitleA(("Nova server: " + chosen.name).c_str());
        std::cout << std::endl << "Opening " << chosen.name << " (seed " << chosen.seed << "). This can take a minute..." << std::endl;
    }

    World *world = new World(0, 0);

    // The seed is kept in server.cfg; the first start draws one and writes it.
    int seed = rand() % SeedRange;
    std::stringstream name;
    // Patch 724: a server the game's Host toggle started opens the world the host picked from their
    // own list (Hosting.h), the very save they play alone, and leaves server.cfg alone.
    const char *hostSeed = std::getenv("NOVA_HOST_SEED"), *hostWorld = std::getenv("NOVA_HOST_WORLD_HEX");
    std::string hostName;
    if (hostSeed && hostWorld) {
        auto nibble = [](char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; };
        for (const char *at = hostWorld; at[0] && at[1]; at += 2) {
            const int high = nibble(at[0]), low = nibble(at[1]);
            if (high < 0 || low < 0) { hostName.clear(); break; }
            hostName.push_back(char(high * 16 + low));
        }
    }
    if (asking) {
        seed = chosen.seed;
        name << chosen.name;
        if (chosen.difficulty >= 0) difficulty::creating().store(difficulty::clampLevel(chosen.difficulty));
    } else if (!hostName.empty()) {
        seed = std::atoi(hostSeed);
        name << hostName;
        if (const char *level = std::getenv("NOVA_HOST_DIFFICULTY"))
            if (std::atoi(level) >= 0) difficulty::creating().store(difficulty::clampLevel(std::atoi(level)));
    } else {
        std::ifstream configIn("server.cfg");
        if (configIn.good()) {
            std::string raw;
            std::getline(configIn,raw);
            if (vigil::chosen(raw) && configIn.peek()==std::char_traits<char>::eof()) {
                seed=vigil::CatalogSeed;
                // Longer than the maximum catalog name, so a hand-named
                // ordinary world cannot collide with this standalone save.
                name<<"server_"<<seed<<"_dedicated_config";
            } else {
                vigil::numericConfiguration=true;
                configIn.clear(); configIn.seekg(0); configIn >> seed;
            }
        } else {
            std::ofstream configOut("server.cfg");
            configOut << seed;
        }
        if (name.str().empty()) name << "server_" << seed;
    }
    world->setup(seed, name.str());
    vigil::numericConfiguration=false;
    world->m_spriteManager.loadSprites("");
    if (const wchar_t *request=_wgetenv(L"NOVA_EXPEDITION_SURVEY")) {
        if (const char *mode=std::getenv("NOVA_VIGIL_SURVEY")) {
            // The dedicated offline probe runs in a new, disposable installation.
            // Never open a listener or accept a live world's name for this path.
            int result=5;
            if (hostName.empty() && std::ifstream(".vigil-qa").good()) {
                std::ofstream results("vigil-results.txt");
                if(results) result=vigil::survey(*world,mode,results);
            }
            delete world;
            WSACleanup();
            return result;
        }
        const int result=expedition_survey::run(*world,request);
        delete world;
        WSACleanup();
        return result;
    }
    world->prepareArrival();

    Server *server = new Server(world);

    // The zones the players are in, collected by the update loop for the generation thread.
    CRITICAL_SECTION playerZonesLock;
    InitializeCriticalSectionAndSpinCount(&playerZonesLock,
                                          0x80000400); // 1024 spins; the high bit preallocates the event
    std::list<plasma::Vector<2, int>> playerZones;
    std::atomic<bool> generating{true};
    HANDLE generationThread = StartThread([world, server, &generating, &playerZonesLock, &playerZones]() {
        std::uint64_t lastCleanup = session_clock::milliseconds();
        while (generating) {
            EnterCriticalSection(&playerZonesLock);
            std::list<plasma::Vector<2, int>> zones(playerZones);
            LeaveCriticalSection(&playerZonesLock);
            world->wantedZones(zones); // 2.2.17: a Scar passage's destination stays loaded while wanted
            if (server->getSeed() != world->getSeed() || server->getName() != world->getName()) {
                // The seed or the name changed: unload everything and set the world up again.
                world->enterRegions();
                for (int x = 0; x < 0x400; x++) {
                    for (int y = 0; y < 0x400; y++) {
                        Region *region = world->getRegion(x, y);
                        if (!region)
                            continue;
                        for (int i = 0; i < 64; i++) {
                            for (int j = 0; j < 64; j++) {
                                Zone *zone = region->m_zones[i][j];
                                if (zone)
                                    world->removeZone(zone->m_position[0], zone->m_position[1]);
                            }
                        }
                        world->removeRegion(x, y);
                        world->removeRecord(x, y);
                    }
                }
                world->setup(server->getSeed(), server->getName());
                world->prepareArrival();
                world->leaveRegions();
                continue;
            }

            // Generate the missing zone nearest to a player (squared distance below 9 zones).
            bool found = false;
            int bestDistance = 9;
            plasma::Vector<2, int> best;
            // 2.2.17: a zone the update is waiting for (a Scar lift's destination) first.
            const bool wanted = world->takeWantedZone(best);
            if (wanted) found = true;
            for (std::list<plasma::Vector<2, int>>::iterator it = zones.begin(); !wanted && it != zones.end(); ++it) {
                plasma::Vector<2, int> center = *it;
                int minX = center[0] - bestDistance;
                int maxX = center[0] + bestDistance;
                int minY = center[1] - bestDistance;
                int maxY = center[1] + bestDistance;
                if (minX < 0)
                    minX = 0;
                if (maxX >= 0x10000)
                    maxX = 0xffff;
                if (minY < 0)
                    minY = 0;
                if (maxY >= 0x10000)
                    maxY = 0xffff;
                for (int x = minX; x <= maxX; x++) {
                    for (int y = minY; y <= maxY; y++) {
                        int distance = (center - plasma::Vector<2, int>(x, y)).squaredLength();
                        if (distance < bestDistance && !world->zone(x, y)) {
                            best = plasma::Vector<2, int>(x, y);
                            bestDistance = distance;
                            found = true;
                        }
                    }
                }
            }
            const bool deepened=!wanted && (!found || bestDistance>0) && town_depths::serviceNearbyDepths(*world);
            if (found && !deepened) {
                playtest::zoneStream("host-generating",best[0],best[1]);
                world->generateZone(best[0], best[1]);
                playtest::zoneStream("host-land-ready",best[0],best[1]);
            } else if (!deepened && !town_depths::serviceDepths(*world)) {
                // Nothing to generate: trim or carve one town zone's floors, else rest.
                Sleep(12);
            }
            // 2.2.17: the surveys the host's update asked for (town rumour places, great falls sites).
            cube::rumors::service(*world);

            // Once a second, unload the zones, regions and records that no player is near.
            std::uint64_t now = session_clock::milliseconds();
            if (now - lastCleanup > 1000) {
                lastCleanup = now;
                for (int x = 0; x < 0x400; x++) {
                    for (int y = 0; y < 0x400; y++) {
                        Region *region = world->getRegion(x, y);
                        if (!region)
                            continue;
                        for (int i = 0; i < 64; i++) {
                            for (int j = 0; j < 64; j++) {
                                Zone *zone = region->m_zones[i][j];
                                if (!zone)
                                    continue;
                                bool used = false;
                                for (std::list<plasma::Vector<2, int>>::iterator it = zones.begin(); it != zones.end();
                                     ++it) {
                                    plasma::Vector<2, int> offset = zone->m_position - *it;
                                    if (offset.squaredLength() < 9) {
                                        used = true;
                                        break;
                                    }
                                }
                                if (!used)
                                    world->removeZone(zone->m_position[0], zone->m_position[1]);
                            }
                        }
                        // The regions within 2 regions of a player's zone stay, and the records within 4.
                        bool regionUsed = false;
                        for (std::list<plasma::Vector<2, int>>::iterator it = zones.begin(); it != zones.end(); ++it) {
                            if (abs(x - (*it)[0] / ZonesPerRegion) <= 2 && abs(y - (*it)[1] / ZonesPerRegion) <= 2) {
                                regionUsed = true;
                                break;
                            }
                        }
                        if (!regionUsed)
                            world->removeRegion(x, y);
                        bool recordUsed = false;
                        for (std::list<plasma::Vector<2, int>>::iterator it = zones.begin(); it != zones.end(); ++it) {
                            if (abs(x - (*it)[0] / ZonesPerRegion) <= 4 && abs(y - (*it)[1] / ZonesPerRegion) <= 4) {
                                recordUsed = true;
                                break;
                            }
                        }
                        if (!recordUsed)
                            world->removeRecord(x, y);
                    }
                }
            }
        }
    });
    // The joining traveler cannot leave the loading screen before this worker
    // publishes the generated home zone. Share the process priority with its
    // waiting network threads even when the dedicated host runs below normal.
    SetThreadPriority(generationThread, THREAD_PRIORITY_NORMAL);
    server->start();

    // Hosting by code (Hosting.h). A server started on its own asks the home router for the port
    // itself and prints the code to pass on; one started by the game's Host button leaves the
    // router to the game and only tells it that the world is loaded and listening.
    const bool managed = std::getenv("NOVA_HOST_MANAGED") != nullptr;
    port_mapping::Keeper router;
    server_console::Notice notice;
    if (asking) {
        // Patch 743: the code and the plain addresses, so a friend can use either.
        notice = server_console::notice(name.str(), chosen.listed, router.start(ServerPort), ServerPort);
        SetConsoleTitleA(("Nova server: " + notice.world + "  |  join code " + notice.code).c_str());
        server_console::show(notice, ServerPort);
    } else if (!managed) {
        const auto invite = hosting::invitation(router.start(ServerPort), ServerPort);
        std::cout << "Join code: " << invite.code << std::endl;
        std::cout << (invite.internet ? "Friends paste it under Connect to server."
                                      : "The router did not open a port: the code works on this network only.")
                  << std::endl;
    }
    if (const char *readyName = std::getenv("NOVA_HOST_READY_EVENT")) {
        if (HANDLE ready = OpenEventA(EVENT_MODIFY_STATE, FALSE, readyName)) {
            SetEvent(ready);
            CloseHandle(ready);
        }
    }

    timeBeginPeriod(1);
    auto lastTime = session_clock::milliseconds();
    HANDLE consoleThread = StartThread([managed, asking, &notice]() {
        if (asking) {
            // Patch 743: whole lines. q stops the server; Enter alone shows the code and addresses again.
            std::string typed;
            while (serverRunning && server_console::answer(typed)) {
                const std::string word = server_console::lower(typed);
                if (word == "q" || word == "quit" || word == "stop" || word == "exit")
                    break;
                if (word.empty() || word == "code" || word == "info")
                    server_console::show(notice, ServerPort);
                else
                    std::cout << "To stop the server, type q and press Enter. Press Enter alone to see the join code again." << std::endl;
            }
            serverRunning = false;
            return;
        }
        char key=0;
        // The console is read once a second. The game that started this server holds the other
        // end of its input: when that closes, the game is gone and the server stops as well.
        do {
            Sleep(managed ? 200 : 1000);
            if (!(std::cin >> key)) {
                if (managed) serverRunning = false;
                return;
            }
        } while (key != 'q' && key != 'Q');
        serverRunning = false;
    });

    // 2.2.17: a world update stuck for 15 s leaves a "hang" entry with every thread's stack in crash.log.
    cube::crash_guard::watch(15000);
    while (serverRunning) {
        cube::crash_guard::beat();
        const auto now = session_clock::milliseconds();
        ServerUpdates incoming;
        server->takeHits(incoming.hits);
        server->takeBuffs(incoming.buffs);
        world->enterRegions();
        ServerUpdates outgoing;
        world->update(int(simulationInterval(now - lastTime)), &outgoing, &incoming);
        lastTime = now;
        server->takeBullets(outgoing.projectiles);
        server->addServerUpdates(outgoing);

        EnterCriticalSection(&playerZonesLock);
        playerZones.clear();
        for (std::map<long long, Creature *>::iterator it = world->m_creatures.begin(); it != world->m_creatures.end();
             ++it) {
            Creature *creature = it->second;
            if (creature && creature->m_entityData.hostilityType == HostilityPlayer) {
                const plasma::Vector<3, Fixed> &position = creature->m_entityData.position;
                playerZones.push_back(plasma::Vector<2, int>(position[0], position[1]) / BlocksPerZone);
            }
        }
        LeaveCriticalSection(&playerZonesLock);
        world->leaveRegions();
        Sleep(UpdateDelay);
    }
    timeEndPeriod(1);

    if (asking)
        std::cout << "Stopping: saving " << name.str() << "..." << std::endl;
    std::cout << "stopping generation thread..." << std::endl;
    generating = false;
    JoinThread(generationThread);
    if (asking) {
        // Patch 743: a stop that did not come from the keyboard (the window's close button, Ctrl+C) finds
        // the console thread still waiting for a line: its read is called off, and it is not waited for.
        // The world is saved before the router is spoken to, while a closing window still gives time.
        CancelSynchronousIo(consoleThread);
        const bool consoleEnded = WaitForSingleObject(consoleThread, 300) == WAIT_OBJECT_0;
        delete server;
        delete world;
        std::cout << "Saved." << std::endl;
        router.stop();
        if (heldPage)
            CloseHandle(heldPage);
        std::cout << "The server has stopped." << std::endl;
        if (worldSaved)
            SetEvent(worldSaved);
        // A console thread still inside its read holds the input stream, which an ordinary exit waits for.
        if (!consoleEnded)
            TerminateProcess(GetCurrentProcess(), 0);
        CloseHandle(consoleThread);
    } else {
        JoinThread(consoleThread);
        router.stop();
        delete server;
        delete world;
    }
    DeleteCriticalSection(&playerZonesLock);
    WSACleanup();
    return 0;
}
