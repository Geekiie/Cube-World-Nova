#pragma once
// The playable folk Nova adds to Alpha's races.
// 2.2.225 added five folk, each a head of its own on Alpha's human body. Patch 716 read them from the
// pack (wollay-combat/assets/folk/folk.tsv, written with the models by .nova-work/races/build_all.py);
// patch 718 (the player: "I really liked the base ... slightly changing some features and colors but keeping
// the overall same design"; "Remove the sylph race"; "Remove the feline race"; "Change the fish people
// race name to Tideborn") put 2.2.225's own heads back and keeps what the table adds within that design:
//   Vulpine   fox folk; the faces are fox colourings
//   Treant    tree folk; the faces are barks, the haircuts leaves
//   Tideborn  fish folk; the faces are fish colourings, the haircuts fins
//   Avian     bird folk; the faces are plumages, the haircuts crests and plumes
// The Feline (once Emberkin) and the Sylph are no longer offered at creation; a character made as one
// keeps its race and is still drawn from the table.
// The file's rows, tab separated:
//   kind <kind> <key> <title> <unused>  [eyeUp=<n>] [browUp=<n>]
//   look <kind> <m|f> <note> <shape>  head= body= hand= foot= tail= wing=  and the rig: size= headScale=
//        chestScale= handsScale= feetScale= tailScale= wingScale= weaponScale= chestPos=x,y,z headPos=
//        handsPos= feetPos= tailPos= wingsPos= tailRot= wingsRot=   (what a row leaves out is Alpha's human)
//   feat <kind> <shape> <m|f> <note> <file, or - for none>
// A look is a face of the creation panel, in the file's order for its gender; a feat is one of the
// haircuts the panel offers a face of that shape, in the chosen hair colour. The panel shows both as
// numbers, as for every race.
// The race ids and the style's numbers are as 2.2.225 saved them (RaceVulpinMale..RacePlumekinFemale,
// CharacterRaceChoiceVulpin..Plumekin), so a saved character keeps its race; the appearance is rebuilt
// from the style on load (fillAppearance) and travels to other players in the entity data.
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <vector>
#include "Nova.h"
#include "CreatureIds.h"
#include "RaceIds.h"
#include "SpriteIds.h"

namespace cube {
namespace folk {
enum { Kinds = 6, SylphKind = 5 };

inline int kindOf(int race)
{
    if (race == RaceSylphMale || race == RaceSylphFemale)
        return SylphKind;
    return race >= RaceVulpinMale && race <= RacePlumekinFemale ? (race - RaceVulpinMale) / 2 : -1;
}
inline bool isFolk(int race) { return kindOf(race) >= 0; }
inline bool isFemale(int race)
{
    return race == RaceSylphFemale ||
           (race >= RaceVulpinMale && race <= RacePlumekinFemale && (race - RaceVulpinMale) % 2 == 1);
}
inline bool isChoice(int choice)
{
    return choice >= CharacterRaceChoiceVulpin && choice <= CharacterRaceChoicePlumekin;
}
inline int raceOfChoice(int choice, int gender)
{
    return RaceVulpinMale + 2 * (choice - CharacterRaceChoiceVulpin) + gender % 2;
}
// The races the creation panel offers, and a choice's number among them.
inline bool offered(int choice)
{
    return choice != CharacterRaceChoiceSylph && choice != CharacterRaceChoiceEmberkin;
}
inline int choiceCount()
{
    int n = 0;
    for (int c = CharacterRaceChoiceHuman; c <= CharacterRaceChoiceLast; ++c)
        n += offered(c) ? 1 : 0;
    return n;
}
inline int choiceNumber(int choice)
{
    int n = 0;
    for (int c = CharacterRaceChoiceHuman; c <= choice && c <= CharacterRaceChoiceLast; ++c)
        n += offered(c) ? 1 : 0;
    return n;
}

struct Look {
    std::wstring label;
    std::string shape, head, body, hand, foot, tail, wing;
    float size = 1.0f, headScale = 1.01f, chestScale = 1.0f, handsScale = 1.0f, feetScale = 0.98f;
    float tailScale = 0.8f, wingScale = 1.0f, weaponScale = 0.95f, tailRot = 0.0f, wingsRot = 0.0f;
    float chestPos[3] = {0.0f, 0.0f, -5.0f}, headPos[3] = {0.0f, 0.5f, 5.0f}, handsPos[3] = {6.0f, 0.0f, 0.0f};
    float feetPos[3] = {3.0f, 1.0f, -10.5f}, tailPos[3] = {0.0f, -8.0f, 2.0f}, wingsPos[3] = {0.0f, 0.0f, 0.0f};
};
struct Feature {
    std::wstring label;
    std::string file; // empty: none
};
struct Kind {
    std::string key;
    std::wstring title, option;
    int eyeUp = -1, browUp = -1;
    std::vector<Look> looks[2];
    std::map<std::string, std::vector<Feature>> features[2];
};
struct Table {
    Kind kinds[Kinds];
    bool read = false;
};

inline std::wstring wide(const std::string &s) { return std::wstring(s.begin(), s.end()); }
inline void triple(const std::string &value, float out[3])
{
    const char *p = value.c_str();
    for (int i = 0; i < 3 && *p; ++i) {
        char *end = nullptr;
        out[i] = std::strtof(p, &end);
        if (end == p)
            break;
        p = *end == ',' ? end + 1 : end;
    }
}
inline void readTable(Table &t, std::istream &in)
{
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (line.empty() || line[0] == '#')
            continue;
        std::vector<std::string> f;
        std::size_t at = 0;
        for (;;) {
            const std::size_t tab = line.find('\t', at);
            f.push_back(line.substr(at, tab == std::string::npos ? std::string::npos : tab - at));
            if (tab == std::string::npos)
                break;
            at = tab + 1;
        }
        if (f.size() < 5)
            continue;
        const int k = std::atoi(f[1].c_str());
        if (k < 0 || k >= Kinds)
            continue;
        Kind &kind = t.kinds[k];
        auto pairs = [&](std::size_t from, auto &&take) {
            for (std::size_t i = from; i < f.size(); ++i) {
                const std::size_t eq = f[i].find('=');
                if (eq != std::string::npos)
                    take(f[i].substr(0, eq), f[i].substr(eq + 1));
            }
        };
        if (f[0] == "kind") {
            kind.key = f[2];
            kind.title = wide(f[3]);
            kind.option = wide(f[4]);
            pairs(5, [&](const std::string &key, const std::string &value) {
                if (key == "eyeUp") kind.eyeUp = std::atoi(value.c_str());
                else if (key == "browUp") kind.browUp = std::atoi(value.c_str());
            });
        } else if (f[0] == "look") {
            Look look;
            look.label = wide(f[3]);
            look.shape = f[4];
            pairs(5, [&](const std::string &key, const std::string &value) {
                const float number = std::strtof(value.c_str(), nullptr);
                if (key == "head") look.head = value;
                else if (key == "body") look.body = value;
                else if (key == "hand") look.hand = value;
                else if (key == "foot") look.foot = value;
                else if (key == "tail") look.tail = value;
                else if (key == "wing") look.wing = value;
                else if (key == "size") look.size = number;
                else if (key == "headScale") look.headScale = number;
                else if (key == "chestScale") look.chestScale = number;
                else if (key == "handsScale") look.handsScale = number;
                else if (key == "feetScale") look.feetScale = number;
                else if (key == "tailScale") look.tailScale = number;
                else if (key == "wingScale") look.wingScale = number;
                else if (key == "weaponScale") look.weaponScale = number;
                else if (key == "tailRot") look.tailRot = number;
                else if (key == "wingsRot") look.wingsRot = number;
                else if (key == "chestPos") triple(value, look.chestPos);
                else if (key == "headPos") triple(value, look.headPos);
                else if (key == "handsPos") triple(value, look.handsPos);
                else if (key == "feetPos") triple(value, look.feetPos);
                else if (key == "tailPos") triple(value, look.tailPos);
                else if (key == "wingsPos") triple(value, look.wingsPos);
            });
            kind.looks[f[2] == "f" ? 1 : 0].push_back(look);
        } else if (f[0] == "feat" && f.size() >= 6) {
            Feature feature;
            feature.label = wide(f[4]);
            if (f[5] != "-")
                feature.file = f[5];
            kind.features[f[3] == "f" ? 1 : 0][f[2]].push_back(feature);
        }
    }
}
// The table, read once the packs' assets are known (a call before that finds nothing and asks again).
inline const Table &table()
{
    static Table t;
    if (!t.read) {
        const std::filesystem::path name("folk/folk.tsv");
        const std::filesystem::path file = nova::asset(name);
        if (file != name) {
            t.read = true;
            std::ifstream in(file, std::ios::binary);
            if (in)
                readTable(t, in);
        }
    }
    return t;
}

inline const wchar_t *title(int kind)
{
    static const wchar_t *const titles[Kinds] = {L"Vulpine", L"Treant", L"Tideborn", L"Feline", L"Avian", L"Sylph"};
    if (kind < 0 || kind >= Kinds)
        return L"";
    const Kind &k = table().kinds[kind];
    return k.title.empty() ? titles[kind] : k.title.c_str();
}
inline int wrap(int value, int count) { return count > 0 ? ((value % count) + count) % count : 0; }
inline int faces(int race)
{
    const int k = kindOf(race);
    return k < 0 ? 0 : int(table().kinds[k].looks[isFemale(race) ? 1 : 0].size());
}
inline const Look *look(int race, int face)
{
    const int k = kindOf(race);
    if (k < 0)
        return nullptr;
    const std::vector<Look> &looks = table().kinds[k].looks[isFemale(race) ? 1 : 0];
    return looks.empty() ? nullptr : &looks[wrap(face, int(looks.size()))];
}
inline const std::vector<Feature> *featuresOf(int race, int face)
{
    const Look *l = look(race, face);
    if (!l)
        return nullptr;
    const auto &byShape = table().kinds[kindOf(race)].features[isFemale(race) ? 1 : 0];
    const auto it = byShape.find(l->shape);
    return it == byShape.end() || it->second.empty() ? nullptr : &it->second;
}
inline int features(int race, int face)
{
    const std::vector<Feature> *f = featuresOf(race, face);
    return f ? int(f->size()) : 0;
}
// The appearance of one of the folk: the face's own head, body, hands, feet, tail and wings on its own
// frame, and the chosen feature in the chosen hair colour.
template <class Appearance, class Style>
inline void fill(int race, Appearance &appearance, const Style &style)
{
    const bool female = isFemale(race);
    appearance.hairColor = style.hairColor;
    const Look *l = look(race, style.face);
    if (!l) { // the pack's table is missing: Alpha's human, so the character still stands
        appearance.headModel = female ? SpriteHumanHeadF01 : SpriteHumanHeadM01;
        appearance.hairModel = female ? SpriteHumanHairF01 : SpriteHumanHairM01;
        appearance.chestModel = female ? SpriteBody2Slot0 : SpriteBody4Slot1;
        appearance.feetModel = SpriteFoot;
        appearance.handsModel = SpriteHand2;
        return;
    }
    auto slot = [](const std::string &file, int fallback) {
        return file.empty() ? fallback : nova::modelSlot("wollay-combat", file, fallback);
    };
    appearance.headModel = slot(l->head, female ? SpriteHumanHeadF01 : SpriteHumanHeadM01);
    appearance.chestModel = slot(l->body, female ? SpriteBody2Slot0 : SpriteBody4Slot1);
    appearance.handsModel = slot(l->hand, SpriteHand2);
    appearance.feetModel = slot(l->foot, SpriteFoot);
    appearance.tailModel = slot(l->tail, -1);
    appearance.wingsModel = slot(l->wing, -1);
    appearance.hairModel = -1;
    if (const std::vector<Feature> *f = featuresOf(race, style.face))
        appearance.hairModel = slot((*f)[wrap(style.haircut, int(f->size()))].file, -1);
    appearance.size = appearance.size * l->size;
    appearance.headScale = l->headScale;
    appearance.chestScale = l->chestScale;
    appearance.handsScale = l->handsScale;
    appearance.feetScale = l->feetScale;
    appearance.tailScale = l->tailScale;
    appearance.wingScale = l->wingScale;
    appearance.weaponScale = l->weaponScale;
    appearance.tailRotation = l->tailRot;
    appearance.wingsRotation = l->wingsRot;
    appearance.chestPosition = plasma::Vector<3, float>(l->chestPos[0], l->chestPos[1], l->chestPos[2]);
    appearance.headPosition = plasma::Vector<3, float>(l->headPos[0], l->headPos[1], l->headPos[2]);
    appearance.handsPosition = plasma::Vector<3, float>(l->handsPos[0], l->handsPos[1], l->handsPos[2]);
    appearance.feetPosition = plasma::Vector<3, float>(l->feetPos[0], l->feetPos[1], l->feetPos[2]);
    appearance.tailPosition = plasma::Vector<3, float>(l->tailPos[0], l->tailPos[1], l->tailPos[2]);
    appearance.wingsPosition = plasma::Vector<3, float>(l->wingsPos[0], l->wingsPos[1], l->wingsPos[2]);
}

// For hats (HatFitting): the eye and brow layers of the folk's heads, counted up from the head's lowest
// voxel, or the caller's own estimate where the kind gives none (the Avian's many frames).
inline int hatEye(int race, int skullBottom, int estimate)
{
    const int k = kindOf(race);
    return k >= 0 && table().kinds[k].eyeUp >= 0 ? skullBottom + table().kinds[k].eyeUp : estimate;
}
inline int hatBrow(int race, int skullBottom, int estimate)
{
    const int k = kindOf(race);
    return k >= 0 && table().kinds[k].browUp >= 0 ? skullBottom + table().kinds[k].browUp : estimate;
}
}
}
