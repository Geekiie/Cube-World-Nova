#pragma once
// 2.2.225 (the player: "simplify enemy names that don't make sense, so each name plainly says what the creature
// looks like", e.g. the "Dangler" that looks like a spider): the name shown over a foe. The creature keeps
// its old name inside the game (habitats, cries, gaits and arts are read from its words, and old saves
// and other players' games carry it), only its life bar reads the plain one.
#include <cstring>
#include <string>

namespace cube {
namespace plain_names {
inline std::wstring show(const std::wstring &name)
{
    struct Pair { const wchar_t *from, *to; };
    static const Pair table[] = {
        {L"Thread Dangler", L"Thread Spider"},
        {L"Ledge Lurker", L"Ledge Spider"},
        {L"Mausoleum Lurker", L"Crypt Spider"},
        {L"Stalactite Lurker", L"Stalactite Spider"},
        {L"Rib Stalker", L"Bone Spider"},
        {L"Nave Stalker", L"Chapel Spider"},
        {L"Geode Stalker", L"Geode Spider"},
        {L"Glass Stalker", L"Glass Spider"},
        {L"Silk Spitter", L"Silk Spider"},
        {L"Dripfang Matron", L"Cave Spider Queen"},
        {L"Resin Matriarch", L"Resin Spider Queen"},
        {L"Bog Lurker", L"Bog Panther"},
        {L"Deep Lurker", L"Deep Panther"},
        {L"Lake Lurker", L"Lake Panther"},
        {L"Gloam Prowler", L"Shadow Panther"},
        {L"Canal Lurker", L"Canal Crocodile"},
        {L"Anemone Lurker", L"Anemone Flytrap"},
        {L"Sporemaw Behemoth", L"Giant Spore Flytrap"},
        {L"Capling", L"Mushroom Sprout"},
        {L"Rootling", L"Root Sprout"},
        {L"Gillcap Hexer", L"Mushroom Hexer"},
        {L"Gill Choir Cap", L"Singing Mushroom"},
        {L"Stalkwalker", L"Walking Mushroom"},
        {L"Stalk Walker", L"Walking Mushroom"},
        {L"Stalk Deacon", L"Mushroom Troll"},
        {L"Shelfcap Guard", L"Mushroom Troll Guard"},
        {L"Mossback Rootmother", L"Moss Troll Mother"},
        {L"Merrow Brute", L"Sea Troll"},
        {L"Foreman's Lantern", L"Haunted Lantern"},
        {L"Mist Caller", L"Mist Ghost"},
        {L"Snapvine", L"Snapping Vine"},
        {L"Still Frogling", L"Pond Frog"},
        {L"Lava Lobber", L"Lava Blob"},
        {L"Meteor Lobber", L"Meteor Beetle"},
        {L"Shard Lobber", L"Shard Beetle"},
        {L"Salt Stinger", L"Pale Scorpion"},
        {L"Claim Jumper", L"Claim Bandit"},
        {L"Echoshriek Matriarch", L"Giant Shrieking Bat"},
        {L"Icewing Matriarch", L"Ice Wasp Queen"},
        {L"Pearlback Matriarch", L"Pearl Crab Queen"},
        {L"Rootgnaw Broodmother", L"Root Worm Mother"},
        {L"Root Shellback", L"Root Tortoise"},
    };
    for (const auto &p : table) {
        const size_t n = std::wcslen(p.from);
        // The whole name, or the name after a keeper's given name ("Ossa the Thread Dangler").
        if (name == p.from)
            return p.to;
        if (name.size() > n && name.compare(name.size() - n, n, p.from) == 0 && name[name.size() - n - 1] == L' ')
            return name.substr(0, name.size() - n) + p.to;
    }
    return name;
}
}
}
