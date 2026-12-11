#pragma once
// The adaptive soundtrack's game-side logic (2.2.12, the player: "an adventure track per region/biome; when
// combat starts the SAME track continues but shifts into a more intense version ... an even more
// intense version for boss fights", "different songs for every biome, for towns in different biomes
// and for dungeon biomes").
//
// Header-only and free of audio code, so the context rules, the fallback chains, the manifest reader
// and the combat-intensity timer can be checked on their own. AdaptiveMusic (the XAudio2 stem mixer)
// plays what this decides; GameController::updateScore (WollayCampMusic.cpp) samples the world.
//
// A track is a folder of three stems of identical length and tempo, explore / combat / boss, which
// stream in lockstep; only their volumes move. See C:\nova-wave\notes2212\music-engine.md for the
// delivery format.
//
// Context keys are '/'-separated and fall back from the most specific to the most general:
//   overworld/<biome>[/night]             biome: meadow desert jungle cold savanna deadlands swamp
//   overworld[/night]                            mushroom ocean
//   town/<biome>/<tier>[/night] -> town/<biome>[/night] -> town/<tier>[/night] -> town[/night]
//                                       -> the overworld chain of the town's biome
//                                          tier: hamlet village town city seat
//   (in a guild hall) guild/<biome> -> guild -> the town chain above   (2.2.226: the hall's own arrangement
//                                          of its town's tune, src/tracks_guild.py)
//   (in a grand capital) capital[/night] -> the town chain above; on its castle grounds
//                                          capital/castle[/night] first   (patch 739, src/tracks_capital.py)
//   deep/theme/<slug> -> deep/tier<0-3> -> deep         slug: the DeepFloors.h theme name, e.g.
//   deep/scar -> deep/tier3 -> deep                            "glowcap-grotto", "dead-kings-necropolis"
//   menu -> overworld/meadow -> overworld   (2.2.14: the title, character and world creation screens)
// A key resolves through music/manifest.json ("contexts"), or, when the manifest does not name it,
// through a folder of the same name (music/<key>/explore.ogg). Underground chains stop at "deep":
// a surface theme never plays below.
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

namespace cube { namespace soundtrack {

enum Intensity { Explore = 0, Combat = 1, Boss = 2 };
// Menu (2.2.14): the title, character and world screens: "menu" -> "overworld/meadow" -> "overworld".
// Camp (2.2.39): seated by a campfire, out of the fight: "camp/<biome>[/night]" -> "camp[/night]", then
// the land's overworld chain (a soft fireside arrangement where the manifest has one; the land's own
// track, quieter, where it has not).
enum Kind { Silent = 0, Overworld, Town, Deep, Menu, Camp };

struct Context {
    Kind kind = Silent;
    std::string biome;     // overworld and town: the biome word above
    std::string tier;      // town: hamlet .. seat
    std::string theme;     // deep: the floor theme's slug, empty when the floor has none
    int deepTier = 0;      // deep: 0..3
    bool scar = false;     // deep: the World's Scar or the Ash Archive
    bool night = false;    // 20:00-5:00 on the surface
    bool interior = false; // under a roof: the same track, quieter
    bool guild = false;    // town: inside the Adventurers' Guild hall (2.2.226)
    bool capital = false;  // town: a grand capital (patch 739)
    bool castle = false;   // town: on the grand capital's castle grounds, the citadel's precinct (patch 739)
    bool operator==(const Context &o) const {
        return kind == o.kind && biome == o.biome && tier == o.tier && theme == o.theme && deepTier == o.deepTier &&
               scar == o.scar && night == o.night && interior == o.interior && guild == o.guild &&
               capital == o.capital && castle == o.castle;
    }
};

// A theme name as a context word: lower case, apostrophes dropped, every other run of
// non-alphanumerics one '-'. "Dead King's Necropolis" -> "dead-kings-necropolis".
inline std::string slug(const char *name) {
    std::string out;
    for (const char *c = name; c && *c; ++c) {
        const unsigned char u = (unsigned char)*c;
        if (std::isalnum(u)) out += char(std::tolower(u));
        else if (u == '\'') continue;
        else if (!out.empty() && out.back() != '-') out += '-';
    }
    while (!out.empty() && out.back() == '-') out.pop_back();
    return out;
}

// The keys to try, most specific first.
inline std::vector<std::string> candidates(const Context &c) {
    std::vector<std::string> keys;
    auto add = [&](const std::string &key, bool nightVariant) {
        if (nightVariant && c.night) keys.push_back(key + "/night");
        keys.push_back(key);
    };
    switch (c.kind) {
    case Menu:
        keys.push_back("menu");
        keys.push_back("overworld/meadow");
        keys.push_back("overworld");
        break;
    case Deep:
        if (c.scar) keys.push_back("deep/scar");
        else if (!c.theme.empty()) keys.push_back("deep/theme/" + c.theme);
        keys.push_back("deep/tier" + std::to_string(c.scar ? 3 : (std::max)(0, (std::min)(3, c.deepTier))));
        keys.push_back("deep");
        break;
    case Camp:
        if (!c.biome.empty()) add("camp/" + c.biome, true);
        add("camp", true);
        if (!c.biome.empty()) add("overworld/" + c.biome, true);
        add("overworld", true);
        break;
    case Town:
        // 2.2.226 (the player: guild music per biome, "near the biome's town music", guild/tavern orchestral): under
        // the guild hall's roof, the hall's arrangement of the town's tune; no night variant (indoors).
        if (c.guild) {
            if (!c.biome.empty()) keys.push_back("guild/" + c.biome);
            keys.push_back("guild");
        }
        // Patch 739 (the player: "Capital banners sounds the best I think. Also, could you make a ball-room type
        // version that plays when you enter the castle grounds"): a grand capital has its own music, the same
        // in every land, and on the castle's grounds the palace's dance band plays the same waltz.
        if (c.capital) {
            if (c.castle) add("capital/castle", true);
            add("capital", true);
        }
        if (!c.biome.empty() && !c.tier.empty()) add("town/" + c.biome + "/" + c.tier, true);
        if (!c.biome.empty()) add("town/" + c.biome, true);
        if (!c.tier.empty()) add("town/" + c.tier, true);
        add("town", true);
        // A town without town music keeps its land's adventure track.
        [[fallthrough]];
    case Overworld:
        if (!c.biome.empty()) add("overworld/" + c.biome, true);
        add("overworld", true);
        break;
    default:
        break;
    }
    return keys;
}

// ---------------------------------------------------------------- manifest

// One stem group's clock (see the manifest notes): tempo grid and loop in sample frames.
struct Clock {
    float bpm = 0.f;              // 0: no beat grid (changes use the plain crossfade / start at once)
    float beatsPerBar = 4.f;
    float firstBeat = 0.f;        // seconds to the first downbeat
    long long loopStart = 0;      // sample frames at the stems' own rate
    long long loopEnd = 0;        // 0: the end of the group's first stem
};
struct TrackInfo {
    std::string folder;           // under music/: music/<folder>/explore.ogg, combat.ogg, boss.ogg
    int lockstep = -1;            // 1 one clock for all stems; 0 explore alone + combat/boss pair; -1 by length
    Clock explore;                // lockstep: every stem's clock; independent: explore's
    Clock battle;                 // independent: the combat/boss pair's clock
    float gain = 1.f;             // linear trim for the whole track
    std::string sync;             // patch 739: arrangements of one piece share this word and cross in step
};

struct Manifest {
    std::map<std::string, TrackInfo> tracks;                 // by name
    std::map<std::string, std::vector<std::string>> contexts; // key -> track names (rotated per visit)
    // 2.2.15 (the player: the music is "still slow to transition back after a fight is finished"; see
    // notes2215/verified-fixes.md for the in-game measurement): linger 1 s (was 3) and the pair -> explore crossfade
    // 2.5 s (was 4), so explore is fully back about 3.7 s after the last kill.
    float fadeUp = 2.5f, fadeDown = 6.f, linger = 1.f, crossfade = 4.f, interiorGain = .6f, menuGain = .45f;
    float battleReturn = 2.5f;    // independent tracks: the pair -> explore crossfade
    bool loaded = false;

    // A track name the manifest does not define is a folder of that name with default timing.
    TrackInfo track(const std::string &name) const {
        auto it = tracks.find(name);
        if (it != tracks.end()) return it->second;
        TrackInfo info;
        info.folder = name;
        return info;
    }
    bool parse(const std::string &text, std::string &error);
};

namespace json {
// The small JSON subset the manifest needs: objects, arrays, strings, numbers, true/false/null.
struct Value {
    enum Type { Null, Bool, Number, String, Array, Object } type = Null;
    double number = 0;
    bool boolean = false;
    std::string string;
    std::vector<Value> items;
    std::vector<std::pair<std::string, Value>> members;
    const Value *get(const char *key) const {
        for (const auto &m : members) if (m.first == key) return &m.second;
        return nullptr;
    }
};
struct Reader {
    const std::string &s;
    size_t i = 0;
    std::string error;
    explicit Reader(const std::string &text) : s(text) {}
    void space() {
        for (;;) {
            while (i < s.size() && std::isspace((unsigned char)s[i])) ++i;
            // Composers may leave // comments in the file.
            if (i + 1 < s.size() && s[i] == '/' && s[i + 1] == '/') { while (i < s.size() && s[i] != '\n') ++i; continue; }
            break;
        }
    }
    bool fail(const char *what) {
        if (error.empty()) error = std::string(what) + " at byte " + std::to_string(i);
        return false;
    }
    bool literal(const char *word) {
        const size_t n = std::char_traits<char>::length(word);
        if (s.compare(i, n, word) != 0) return false;
        i += n;
        return true;
    }
    bool text(std::string &out) {
        if (i >= s.size() || s[i] != '"') return fail("expected a string");
        ++i;
        while (i < s.size() && s[i] != '"') {
            char c = s[i++];
            if (c == '\\' && i < s.size()) {
                const char e = s[i++];
                c = e == 'n' ? '\n' : e == 't' ? '\t' : e == 'u' ? '?' : e;
                if (e == 'u') i = (std::min)(s.size(), i + 4);
            }
            out += c;
        }
        if (i >= s.size()) return fail("unterminated string");
        ++i;
        return true;
    }
    bool value(Value &v, int depth = 0) {
        if (depth > 32) return fail("nesting too deep");
        space();
        if (i >= s.size()) return fail("unexpected end");
        const char c = s[i];
        if (c == '{') {
            v.type = Value::Object; ++i; space();
            if (i < s.size() && s[i] == '}') { ++i; return true; }
            for (;;) {
                space();
                std::string key;
                if (!text(key)) return false;
                space();
                if (i >= s.size() || s[i] != ':') return fail("expected ':'");
                ++i;
                Value member;
                if (!value(member, depth + 1)) return false;
                v.members.emplace_back(std::move(key), std::move(member));
                space();
                if (i < s.size() && s[i] == ',') { ++i; space(); if (i < s.size() && s[i] == '}') { ++i; return true; } continue; }
                if (i < s.size() && s[i] == '}') { ++i; return true; }
                return fail("expected ',' or '}'");
            }
        }
        if (c == '[') {
            v.type = Value::Array; ++i; space();
            if (i < s.size() && s[i] == ']') { ++i; return true; }
            for (;;) {
                Value item;
                if (!value(item, depth + 1)) return false;
                v.items.push_back(std::move(item));
                space();
                if (i < s.size() && s[i] == ',') { ++i; space(); if (i < s.size() && s[i] == ']') { ++i; return true; } continue; }
                if (i < s.size() && s[i] == ']') { ++i; return true; }
                return fail("expected ',' or ']'");
            }
        }
        if (c == '"') { v.type = Value::String; return text(v.string); }
        if (literal("true")) { v.type = Value::Bool; v.boolean = true; return true; }
        if (literal("false")) { v.type = Value::Bool; return true; }
        if (literal("null")) { v.type = Value::Null; return true; }
        char *end = nullptr;
        const double n = std::strtod(s.c_str() + i, &end);
        if (end == s.c_str() + i) return fail("unexpected character");
        i = size_t(end - s.c_str());
        v.type = Value::Number; v.number = n;
        return true;
    }
};
inline double number(const Value *v, double fallback) { return v && v->type == Value::Number ? v->number : fallback; }
} // namespace json

inline bool Manifest::parse(const std::string &text, std::string &error) {
    json::Reader reader(text);
    json::Value root;
    // A UTF-8 byte order mark is allowed.
    if (text.size() >= 3 && (unsigned char)text[0] == 0xef && (unsigned char)text[1] == 0xbb && (unsigned char)text[2] == 0xbf)
        reader.i = 3;
    if (!reader.value(root) || root.type != json::Value::Object) {
        error = reader.error.empty() ? "the manifest is not a JSON object" : reader.error;
        return false;
    }
    *this = Manifest();
    if (const auto *d = root.get("defaults")) {
        fadeUp = float((std::max)(.1, json::number(d->get("fade_up"), fadeUp)));
        fadeDown = float((std::max)(.1, json::number(d->get("fade_down"), fadeDown)));
        // 2.2.14: at most 4 s (the player wanted the fight music gone soon after the last kill).
        linger = float((std::max)(0., (std::min)(4., json::number(d->get("linger"), linger))));
        crossfade = float((std::max)(.25, json::number(d->get("track_crossfade"), crossfade)));
        battleReturn = float((std::max)(.1, json::number(d->get("battle_return"), battleReturn)));
        interiorGain = float((std::max)(0., (std::min)(1., json::number(d->get("interior_gain"), interiorGain))));
        menuGain = float((std::max)(0., (std::min)(1., json::number(d->get("menu_gain"), menuGain))));
    }
    if (const auto *t = root.get("tracks"); t && t->type == json::Value::Object) {
        for (const auto &m : t->members) {
            if (m.second.type != json::Value::Object) continue;
            const auto &o = m.second;
            TrackInfo info;
            const auto *folder = o.get("folder");
            info.folder = folder && folder->type == json::Value::String ? folder->string : m.first;
            // Top-level timing is every stem's clock (lockstep) and the default for both groups;
            // "explore" and "battle" objects override it for an independent track.
            auto clock = [](const json::Value *v, Clock c) {
                if (!v || v->type != json::Value::Object) return c;
                c.bpm = float((std::max)(0., json::number(v->get("bpm"), c.bpm)));
                c.beatsPerBar = float((std::max)(1., json::number(v->get("beats_per_bar"), c.beatsPerBar)));
                c.firstBeat = float((std::max)(0., json::number(v->get("first_beat"), c.firstBeat)));
                c.loopStart = (long long)(std::max)(0., json::number(v->get("loop_start"), double(c.loopStart)));
                c.loopEnd = (long long)(std::max)(0., json::number(v->get("loop_end"), double(c.loopEnd)));
                return c;
            };
            const Clock base = clock(&o, Clock());
            Clock battleBase = base;
            battleBase.loopStart = battleBase.loopEnd = 0; // loop points belong to one file set
            info.explore = clock(o.get("explore"), base);
            info.battle = clock(o.get("battle"), battleBase);
            if (const auto *l = o.get("lockstep"); l && l->type == json::Value::Bool) info.lockstep = l->boolean ? 1 : 0;
            info.gain = float((std::max)(0., (std::min)(4., json::number(o.get("gain"), 1))));
            if (const auto *y = o.get("sync"); y && y->type == json::Value::String) info.sync = y->string;
            tracks[m.first] = info;
        }
    }
    if (const auto *c = root.get("contexts"); c && c->type == json::Value::Object) {
        for (const auto &m : c->members) {
            std::vector<std::string> names;
            if (m.second.type == json::Value::String && !m.second.string.empty()) names.push_back(m.second.string);
            else if (m.second.type == json::Value::Array)
                for (const auto &item : m.second.items)
                    if (item.type == json::Value::String && !item.string.empty()) names.push_back(item.string);
            // An empty list ([] or "") is an explicit silence for that key: it still resolves, so the
            // fallback chain stops there.
            contexts[m.first] = names;
        }
    }
    loaded = true;
    return true;
}

// ---------------------------------------------------------------- combat intensity

// The intensity the music follows. A threat must hold OnsetMs before the music rises (a single
// stray aggro packet does not swell the score); a rise from a fight already under way (a boss
// joining) is immediate. After the threat drops, the level lingers before it steps down, and the
// mixer then fades down slowly, so a pause between two packs keeps the fight's music. 2.2.14 (the player: after
// the kills "it took a while for the music to return to normal"): the linger default is 3 s (was 7), and
// the game side counts a foe only while it is engaged (updateScore), so the last kill starts it at once.
struct Heat {
    int level = Explore;
    int linger = 0, onset = 0;
    static constexpr int OnsetMs = 350;
    int update(int ms, int threat, int lingerMs) {
        threat = (std::max)(int(Explore), (std::min)(int(Boss), threat));
        if (threat > level) {
            onset += ms;
            if (onset >= OnsetMs || level > Explore) { level = threat; linger = lingerMs; onset = 0; }
        } else {
            onset = 0;
            if (threat == level) linger = lingerMs;
            else if ((linger -= ms) <= 0) { level = threat; linger = lingerMs; }
        }
        return level;
    }
    void reset() { level = Explore; linger = onset = 0; }
};

// ---------------------------------------------------------------- context debounce

// Holds a newly sampled context until it has been stable for a while, so walking along a biome border
// or a town's edge does not flip the score. Leaving or entering the underground is quick; a town
// door is a little slower; a biome or day/night change waits longest. While a fight is scored, only
// a change of kind (surface / below) may move the music. The roof is not part of the selection (it
// only lowers the volume), so the caller passes contexts with interior cleared.
struct Selector {
    Context current, pending;
    bool started = false;
    int held = 0;
    bool update(int ms, const Context &sampled, bool fighting) {
        if (!started) { started = true; current = pending = sampled; held = 0; return true; }
        if (sampled == current) { pending = current; held = 0; return false; }
        if (!(sampled == pending)) { pending = sampled; held = 0; }
        held += ms;
        const bool kindChange = sampled.kind != current.kind && (sampled.kind == Deep || current.kind == Deep || sampled.kind == Silent);
        const bool townChange = sampled.kind != current.kind || sampled.tier != current.tier || sampled.guild != current.guild ||
                                sampled.capital != current.capital || sampled.castle != current.castle;
        if (fighting && !kindChange) return false;
        const int need = current.kind==Deep && sampled.kind==Town ? 0 : kindChange ? 1500 : townChange ? 2500 : 6000;
        if (held < need) return false;
        current = pending;
        held = 0;
        return true;
    }
    void reset() { started = false; held = 0; current = pending = Context(); }
};

}} // namespace cube::soundtrack
