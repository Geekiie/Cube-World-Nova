#pragma once
// Patch 743 (the player: "When I open it, it should ask me which world I want to select, or to make a new world,
// if I make a new world, it should have me make a name, then have me make a seed, or I can just enter
// nothing and it'll make a random seed. After that, it should start and give me the connect code as well as
// the ip address to connect so I can use either."). The console of a NovaServer started on its own: the
// world list the game shows (WorldCatalog.h), a new world by name and seed, and, once the world is open,
// the join code beside the addresses a friend can type instead.
#include "cube/DedicatedWorld.h"
#include "cube/Hosting.h"
#include "cube/WorldCatalog.h"
#include "cube/WickSeed.h"
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace cube::server_console {
// A server the game's Host toggle started, or a survey run, never asks. Otherwise the console asks when a
// person is at it: its input is a real console. NOVA_SERVER_MENU=1 asks whatever the input is (a scripted
// check feeds the answers through a pipe) and NOVA_SERVER_MENU=0 never asks (the server.cfg world, as before).
inline bool asks(bool managed, bool hostWorld, bool survey)
{
    if (managed || hostWorld || survey)
        return false;
    if (const char *menu = std::getenv("NOVA_SERVER_MENU"))
        return std::strcmp(menu, "1") == 0;
    DWORD mode = 0;
    return GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), &mode) != 0;
}
inline bool answer(std::string &text)
{
    if (!std::getline(std::cin, text))
        return false;
    text = world_catalog::trimmed(text);
    return true;
}
// A window opened by a double click closes with the program: what went wrong stays up until Enter.
inline void holdOpen()
{
    std::cout << std::endl << "Press Enter to close this window." << std::endl;
    std::string unused;
    std::getline(std::cin, unused);
}
inline bool portFree(std::uint16_t port)
{
    const SOCKET probe = socket(AF_INET, SOCK_STREAM, 0);
    if (probe == INVALID_SOCKET)
        return true; // the server's own start reports it
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    const char *loopback = std::getenv("NOVA_LOOPBACK_ONLY");
    address.sin_addr.s_addr = htonl(loopback && std::strcmp(loopback, "1") == 0 ? INADDR_LOOPBACK : INADDR_ANY);
    const bool free = bind(probe, reinterpret_cast<sockaddr *>(&address), sizeof(address)) != SOCKET_ERROR;
    closesocket(probe);
    return free;
}
inline std::string lower(std::string text)
{
    for (char &c : text)
        if (c >= 'A' && c <= 'Z')
            c = char(c - 'A' + 'a');
    return text;
}

struct Choice {
    int seed = 0;
    std::string name;
    int difficulty = -1; // a world with no save yet takes it (WorldDifficulty.h); -1: the save's own
    bool listed = true;  // in the game's own world list (not the earlier server world of server.cfg)
};

namespace detail {
struct Listed {
    world_catalog::Row row;
    const char *note = "";
    bool listed = true;
};
inline const char *difficultyName(int level)
{
    static const char *const names[difficulty::Count] = {"Story", "Normal", "Hard", "Brutal"};
    return names[difficulty::clampLevel(level)];
}
// The worlds a host can open, and every name the list already holds (lower case).
inline bool list(std::vector<Listed> &shown, std::vector<std::string> &taken)
{
    shown.clear();
    taken.clear();
    CreateDirectoryA("Save", nullptr);
    Database catalog;
    if (!catalog.open("Save/worlds.db", 3000))
        return false;
    for (const auto &row : world_catalog::read(catalog)) {
        taken.push_back(lower(row.name));
        // "online_<seed>" rows are the game's notes of servers this player joined as a guest: they have
        // no save of their own here, so there is nothing to host.
        if (row.name.empty() || (row.name.compare(0, 7, "online_") == 0 && !world_catalog::saved(row.name)))
            continue;
        shown.push_back({row, "", true});
    }
    catalog.close();
    // Dedicated worlds created directly from server.cfg have no catalog
    // row. Keep both generations of existing named saves selectable, even
    // after the configuration changes. Never create a file while listing.
    auto earlier=[&](int seed,const char *suffix) {
        const std::string name="server_"+std::to_string(seed)+suffix;
        if(std::find(taken.begin(),taken.end(),name)!=taken.end() || !world_catalog::saved(name))return;
        world_catalog::Row row;
        row.name=name;
        row.seed=seed;
        shown.push_back({row, "   (the earlier server world)", false});
        taken.push_back(name);
    };
    std::ifstream config("server.cfg");
    int seed = 0;
    if (config >> seed)earlier(seed,"");
    earlier(-1454382919,"_dedicated_config");
    earlier(wick::CatalogSeed,"_dedicated_config");
    return true;
}
inline bool isNumber(const std::string &text)
{
    return !text.empty() && text.size() <= 6 && text.find_first_not_of("0123456789") == std::string::npos;
}
// Name, then seed; the new world joins the list. False when the input ended; `added` false when the list
// could not take the row (the caller shows the list again).
inline bool create(const std::vector<std::string> &taken, Choice &out, bool &added)
{
    added = false;
    std::string name;
    for (;;) {
        std::cout << "Name for the new world: " << std::flush;
        if (!answer(name))
            return false;
        if (const char *fault = world_catalog::nameFault(name)) {
            std::cout << fault << std::endl;
            continue;
        }
        if (lower(name).compare(0, 7, "online_") == 0) {
            std::cout << "Names that start with online_ are kept for servers you joined. Pick another name." << std::endl;
            continue;
        }
        if (lower(name)=="server_"+std::to_string(wick::CatalogSeed)) {
            std::cout << "That name is reserved for an earlier server world. Pick another name." << std::endl;
            continue;
        }
        bool used = world_catalog::saved(name);
        for (const auto &other : taken)
            used = used || other == lower(name);
        if (used) {
            std::cout << "You already have a world called " << name << ". Pick another name." << std::endl;
            continue;
        }
        break;
    }
    std::string typed;
    std::cout << "Seed (press Enter for a random one): " << std::flush;
    if (!std::getline(std::cin, typed)) return false;
    const bool valley=wick::chosen(typed);
    typed = world_catalog::trimmed(typed);
    int seed = 0;
    if (typed.empty()) {
        seed = world_catalog::randomSeed();
        std::cout << "Random seed: " << seed << std::endl;
    } else {
        seed = valley ? wick::CatalogSeed : world_catalog::seedOf(typed);
        const bool plain = typed.find_first_not_of("0123456789") == std::string::npos && typed.size() <= 10 &&
                           std::strtoll(typed.c_str(), nullptr, 10) <= 2147483647LL;
        if (!plain && !valley)
            std::cout << "That is not a whole number up to 2147483647, so it stands for seed " << seed << "." << std::endl;
    }
    world_catalog::Row row;
    row.name = name;
    row.seed = seed;
    row.difficulty = difficulty::Normal;
    Database catalog;
    if (!catalog.open("Save/worlds.db", 3000) || !world_catalog::append(catalog, row)) {
        std::cout << "The world list (Save/worlds.db) is busy, so the world was not made. Try again in a moment." << std::endl;
        return true;
    }
    catalog.close();
    out.seed = seed;
    out.name = name;
    out.difficulty = difficulty::Normal;
    added = true;
    return true;
}
}

// Asks which world to open. False when the player closed the input or typed q: there is nothing to start.
inline bool choose(Choice &out)
{
    using namespace detail;
    std::cout << std::endl << "Cube World Nova server" << std::endl;
    for (;;) {
        std::vector<Listed> shown;
        std::vector<std::string> taken;
        if (!list(shown, taken)) {
            std::cout << "The world list (Save/worlds.db) could not be opened." << std::endl;
            return false;
        }
        bool fresh = shown.empty();
        int picked = -1;
        if (fresh) {
            std::cout << std::endl << "You have no worlds yet, so the first one is made here." << std::endl;
        } else {
            size_t widest = 4;
            for (const auto &entry : shown)
                widest = (std::max)(widest, entry.row.name.size());
            std::cout << std::endl << "Your worlds:" << std::endl;
            for (size_t i = 0; i < shown.size(); ++i) {
                const auto &row = shown[i].row;
                const std::string seed = std::to_string(row.seed);
                std::cout << (i + 1 < 10 ? "   " : "  ") << i + 1 << ". " << row.name << std::string(widest - row.name.size() + 3, ' ')
                          << "seed " << seed << std::string(seed.size() < 11 ? 11 - seed.size() : 0, ' ') << "  "
                          << difficultyName(row.difficulty) << shown[i].note << std::endl;
            }
            const size_t last = shown.size() + 1;
            std::cout << (last < 10 ? "   " : "  ") << last << ". Make a new world" << std::endl;
            for (;;) {
                std::cout << std::endl << "Type a number and press Enter: " << std::flush;
                std::string typed;
                if (!answer(typed))
                    return false;
                const std::string word = lower(typed);
                if (word == "q" || word == "quit" || word == "exit")
                    return false;
                if (isNumber(typed)) {
                    const size_t number = size_t(std::atoi(typed.c_str()));
                    if (number >= 1 && number <= shown.size()) {
                        picked = int(number - 1);
                        break;
                    }
                    if (number == last) {
                        fresh = true;
                        break;
                    }
                } else if (word == "n" || word == "new") {
                    fresh = true;
                    break;
                } else {
                    for (size_t i = 0; i < shown.size() && picked < 0; ++i)
                        if (lower(shown[i].row.name) == word)
                            picked = int(i);
                    if (picked >= 0)
                        break;
                }
                std::cout << "Type a number from 1 to " << last << "." << std::endl;
            }
        }
        if (fresh) {
            bool added = false;
            if (!create(taken, out, added))
                return false;
            if (added)
                return true;
            continue;
        }
        const auto &row = shown[size_t(picked)].row;
        // The game, playing this save alone, would write it at the same time as the server.
        while (dedicated::playedAlone(row.name)) {
            std::cout << row.name << " is open in the game right now. Go back to the game's title screen, then press Enter here."
                      << std::endl;
            std::string unused;
            if (!answer(unused))
                return false;
        }
        out.seed = row.seed;
        out.name = row.name;
        out.difficulty = world_catalog::saved(row.name) ? -1 : row.difficulty;
        out.listed = shown[size_t(picked)].listed;
        return true;
    }
}

// What the host passes on, kept to be shown again.
struct Notice {
    std::string world, code, internet, lan, why;
    bool reachable = false, copied = false, listed = true;
};
inline Notice notice(const std::string &world, bool listed, const port_mapping::Mapping &m, std::uint16_t port)
{
    Notice out;
    out.world = world;
    out.listed = listed;
    const auto invite = hosting::invitation(m, port);
    out.code = invite.code;
    out.reachable = invite.internet;
    if (invite.internet)
        out.internet = port_mapping::dotted(m.externalIp) + ":" + std::to_string(m.externalPort);
    else if (m.open)
        out.why = "your router sits behind another router, so only your own network can join";
    else
        out.why = m.note.empty() ? "the router did not open the port" : m.note;
    const std::uint32_t lan = m.lanIp ? m.lanIp : hosting::localAddress();
    if (lan)
        out.lan = port_mapping::dotted(lan) + ":" + std::to_string(port);
    std::wstring wide(out.code.begin(), out.code.end());
    out.copied = clipboard::copy(wide);
    return out;
}
inline void show(const Notice &n, std::uint16_t port)
{
    const char *rule = "------------------------------------------------------------------------";
    std::cout << std::endl << rule << std::endl;
    std::cout << "  " << n.world << " is open for players." << std::endl << std::endl;
    std::cout << "  Join code          " << n.code
              << (!n.reachable ? "   (works on your own network only)" : n.copied ? "   (copied, ready to paste)" : "") << std::endl;
    std::cout << "  Internet address   " << (n.reachable ? n.internet : "none: " + n.why) << std::endl;
    if (!n.lan.empty())
        std::cout << "  LAN address        " << n.lan << std::endl;
    std::cout << "  On this PC         127.0.0.1:" << port;
    if (n.listed)
        std::cout << ", or pick " << n.world << " in the game's world list";
    std::cout << std::endl;
    std::cout << std::endl;
    std::cout << "  Friends choose Connect to server in the game and paste the code or an address." << std::endl;
    std::cout << "  To stop the server, type q and press Enter. Press Enter alone to see this again." << std::endl;
    std::cout << rule << std::endl << std::endl;
}
}
