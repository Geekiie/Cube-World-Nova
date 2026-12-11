// 2.2.15 town rumours, client side (TownRumors.h has the design). Included in GameController.cpp
// inside namespace cube, after the talk code. Keeps what the host sent about the bearers near this
// traveler, offers "Heard of anything out there?", writes the told place on the map, and builds the
// voxel signs GameControllerRender draws over their heads.
// 2.2.16: the words entice rather than announce, three ways of telling (plain, a story, a whisper), the
// leads to look into (the offer card, the journal, the marker, the place shown on arrival) and the talk
// card itself (drawTalk), whose lines LocalConversation.inl speaks above the speaker's head. 2.2.223: the card
// is now the choice strip (NovaDialogMenu.h drawStrip); a lead's offer is its two answers under a caption.
namespace rumors {
namespace {
struct Heard {
    ULONGLONG at = 0, checked = 0;
    bool today = false;
    int carried = 0, state = 0;
    std::vector<Lead> leads;
};
std::map<long long, Heard> &heard() { static std::map<long long, Heard> h; return h; }
// Places told this session (the map's saved list catches up as the passage is handled).
std::set<long long> &toldHere() { static std::set<long long> t; return t; }
long long placeOf(int x, int y) { return (static_cast<long long>(x) << 32) | unsigned(y); }

// ---- 2.2.16 the leads being looked into (kept per character and world) ----
std::vector<Investigation> &looking() { static std::vector<Investigation> all; return all; }
std::string &lookingKey() { static std::string key; return key; }
struct PendingStory { Investigation lead; long long teller; ULONGLONG requested; unsigned retries=0; bool confirmed=false; };
std::map<std::pair<int,int>,PendingStory> pendingStories;
unsigned visitEpoch=0;
bool readableFolio=false;
ULONGLONG nextRead=0;
bool lookingInto(int x, int y)
{
    for (const auto &i : looking()) if (std::abs(i.x - x) <= 32 && std::abs(i.y - y) <= 32) return true;
    return false;
}

// Already on the traveler's chart: told, revealed by the guild, or the ground itself walked.
bool known(GameController &g, const Lead &l)
{
    if (toldHere().count(placeOf(l.x, l.y)) || lookingInto(l.x, l.y)) return true;
    WorldMap &map = g.m_worldMap;
    const int zx = l.x / BlocksPerZone, zy = l.y / BlocksPerZone;
    if (l.kind == Dungeon) return map.siteRevealed(l.x, l.y) || (map.wasVisited(zx, zy) && map.seenOnChart(l.x, l.y));
    if (l.kind == Port) {
        const Region::Record *r = g.m_world.getRecord(l.x / BlocksPerSceneryRecord, l.y / BlocksPerSceneryRecord);
        if (r && r->kind == Region::Record::SceneryCity && map.settlementKnown(*r)) return true;
    }
    return map.rumorKnown(l.x, l.y);
}
Heard *current(long long id)
{
    auto &all = heard();
    auto it = all.find(id);
    if (it == all.end()) return nullptr;
    if (GetTickCount64() - it->second.at > 45000) { all.erase(it); return nullptr; }
    return &it->second;
}
const Lead *firstNew(GameController &g, Heard &h)
{
    for (const auto &l : h.leads) if (!known(g, l)) return &l;
    return nullptr;
}

// ---- the words ----
std::wstring steps(float blocks)
{
    const int round = blocks < 1000.f ? 50 : 100;
    int n = (std::max)(round, int((blocks + round * .5f) / round) * round);
    std::wstring s = std::to_wstring(n);
    if (n >= 1000) s.insert(s.size() - 3, L",");
    return s;
}
// 2.2.222 (writing pass): how far, the way folk say it. Townsfolk don't count steps; the offer card
// and the journal keep the measured distance.
const wchar_t *spokenFar(float blocks)
{
    return blocks < 700.f ? L"not far" : blocks < 1600.f ? L"a fair walk" : blocks < 3000.f ? L"a long walk" : L"a long way";
}
const wchar_t *bearing(float dx, float dy)
{
    // Patch 725 (the player: "It said enemies were northwest of me, so I looked at the compass and headed northwest, but it was the opposite direction"): Alpha's compass on the screen reads north at +y and east at +x (measured: looking along +y it shows N, along +x it shows E), so these words had north and south the wrong way round. The words follow the compass now; the sector index is unchanged.
    static const wchar_t *const names[] = {L"east", L"southeast", L"south", L"southwest", L"west", L"northwest", L"north", L"northeast"};
    const float a = std::atan2(-dy, dx);
    int sector = int(std::floor(a / 0.7853982f + .5f));
    sector = ((sector % 8) + 8) % 8;
    return names[sector];
}
// What the place is, named plainly (the "plain" telling, and what the traveler sees on arriving).
const wchar_t *dungeonNoun(int kind, int style)
{
    switch (kind) {
    case Region::Record::SceneryMountain: return L"an old hold dug deep into a mountain";
    case Region::Record::SceneryForest: return L"an old temple in the forest";
    case Region::Record::SceneryLake: return L"a grotto under a lake";
    case Region::Record::SceneryRuins: return L"old ruins with a way down";
    case Region::Record::SceneryCanyon: return L"a tomb down in a canyon";
    case Region::Record::SceneryValley: return L"a barrow in a quiet valley";
    case Region::Record::SceneryCrater: return L"a vault at the bottom of a crater";
    case Region::Record::SceneryCave: return L"a cave that runs a long way down";
    case Region::Record::SceneryRock: return L"a dungeon cut into a great rock";
    case Region::Record::SceneryTree: return L"a great tree, hollow at the roots";
    case Region::Record::SceneryPeak: return L"a hold up on a mountain peak";
    case Region::Record::SceneryIsland: return L"a keep out on an island";
    case Region::Record::SceneryCastle:
        switch (style) {
        case Region::Record::DungeonRuins: return L"a ruined castle";
        case Region::Record::DungeonCatacombs: return L"old catacombs";
        case Region::Record::DungeonPalace: return L"an empty palace";
        case Region::Record::DungeonTemple: return L"a temple nobody tends";
        case Region::Record::DungeonPyramid: return L"a pyramid half in the sand";
        default: return L"a castle";
        }
    default: return L"an old dungeon";
    }
}
// What folk who have only heard of it say it looks like (the "story" telling), and the journal's title.
const wchar_t *dungeonHint(int kind, int style, bool title)
{
    switch (kind) {
    case Region::Record::SceneryMountain: return title ? L"The door in the mountain" : L"a door somebody cut into a mountainside";
    case Region::Record::SceneryForest: return title ? L"The carved stones" : L"old stones under the trees, carved with faces";
    case Region::Record::SceneryLake: return title ? L"The steps into the lake" : L"stone steps that go down into a lake";
    case Region::Record::SceneryRuins: return title ? L"The stair under the walls" : L"old walls with a stair going down under them";
    case Region::Record::SceneryCanyon: return title ? L"The carving in the canyon" : L"something carved deep into a canyon wall";
    case Region::Record::SceneryValley: return title ? L"The bare mound" : L"a mound in a valley where the grass won't grow";
    case Region::Record::SceneryCrater: return title ? L"The crater" : L"a crater with something built at the bottom of it";
    case Region::Record::SceneryCave: return title ? L"The cold cave" : L"a cave mouth that breathes cold air";
    case Region::Record::SceneryRock: return title ? L"The door in the rock" : L"a great rock with a door in it";
    case Region::Record::SceneryTree: return title ? L"The old tree" : L"a tree so old its roots have rooms";
    case Region::Record::SceneryPeak: return title ? L"The walls on the peak" : L"walls up on a peak where nobody lives";
    case Region::Record::SceneryIsland: return title ? L"The island towers" : L"towers out on an island";
    case Region::Record::SceneryCastle:
        switch (style) {
        case Region::Record::DungeonRuins: return title ? L"The broken castle" : L"a castle with half its walls fallen";
        case Region::Record::DungeonCatacombs: return title ? L"The stair under the graves" : L"a stair going down under an old graveyard";
        case Region::Record::DungeonPalace: return title ? L"The dark palace" : L"a palace with no lights in its windows";
        case Region::Record::DungeonTemple: return title ? L"The open temple" : L"a temple with its doors standing open";
        case Region::Record::DungeonPyramid: return title ? L"The buried pyramid" : L"a pyramid the sand keeps trying to bury";
        default: return title ? L"The silent castle" : L"a castle where no flag flies";
        }
    default: return title ? L"The way down" : L"a way down that nobody uses";
    }
}
std::wstring plainNoun(const Lead &l)
{
    switch (l.kind) {
    case Dungeon: return dungeonNoun(l.detail & 255, (l.detail >> 8) & 255);
    case Camp: { const wchar_t *place = wildcamps::placeName(l.detail); return place ? place : L"a camp of raiders"; }
    case Falls: return L"a great waterfall, a whole cliff of white water";
    case Port: {
        static const wchar_t *const ports[] = {L"a fishing village with a pier", L"a trading village with a harbour",
                                               L"a harbour town", L"a great port city"};
        return ports[(l.detail >= 0 && l.detail < 4) ? l.detail : 0];
    }
    case Sky: return L"islands floating in the air over a meadow";
    default: return L"something";
    }
}
std::wstring hintNoun(const Lead &l, bool title)
{
    switch (l.kind) {
    case Dungeon: return dungeonHint(l.detail & 255, (l.detail >> 8) & 255, title);
    case Camp: return title ? L"The fires nobody lit" : L"fires out there that nobody from here lit";
    case Falls: return title ? L"The roaring water" : L"a roar you can hear for miles on a still day";
    case Sky: return title ? L"The hanging stones" : L"stones hanging in the air over a meadow";
    default: return title ? L"Something out there" : plainNoun(l);
    }
}
// The mystery that ends a story or a whisper, by the kind of place.
const wchar_t *mystery(const Lead &l, unsigned h)
{
    static const wchar_t *const deep[] = {
        L"The ones who went in never came back.",
        L"A scout went to look last spring. We're still waiting on her.",
        L"Strange lights move about it after dark.",
        L"Two brothers went for what's inside. Only one came home, and he won't speak of it.",
        L"Something down there calls out at night. It knows a few names.",
        L"The last party took rope and torches for a week. That was a month ago."};
    static const wchar_t *const camp[] = {
        L"Three hunters went to see who it was. Their dogs came back alone.",
        L"The fires burn every night, and whoever sits at them trades with nobody.",
        L"Drums carry from there on a still night, and then they stop all at once.",
        L"Goats go missing that way. So did the boy sent after them."};
    static const wchar_t *const falls[] = {
        L"Some say there's a way in behind the water. Nobody who looked has come out to say.",
        L"The fishermen won't cast below it. They say the pool has no bottom."};
    static const wchar_t *const sky[] = {
        L"Shepherds swear the stones move when the wind's up.",
        L"A girl climbed after a lost kite once. She came down with a pocketful of strange stones and won't say where.",
        // 2.2.40: the upper reaches (WollayHeights.h).
        L"Higher than the stair goes there's white stone, a glider-man told me, and the bones of something that swam in the air."};
    switch (l.kind) {
    case Camp: return camp[h % 4u];
    case Falls: return falls[h % 2u];
    case Sky: return sky[h % 3u];
    default: return deep[h % 6u];
    }
}
// How this teller tells this lead: 2 plainly (it goes on the map at once), 1 as a story, 0 as a whisper
// (both of those are offered as a lead to look into). Fixed per teller and place; scouts and wayfarers have
// seen more with their own eyes. A port is a town: always told plainly.
int tierOf(GameController &g, const Creature &speaker, const Lead &l)
{
    if (l.kind == Port) return 2;
    const unsigned h = mix(personKey(g.m_world, speaker.m_id) ^ 0x7469u ^ unsigned(l.x) * 0x2545f491u ^ unsigned(l.y) * 0x9e3779b9u);
    const int role = wollay::wardRole(speaker);
    const bool eyes = role == wollay::Scout || role == wollay::Wayfarer;
    const unsigned r = h % 100u;
    if (eyes) return r < 40u ? 2 : r < 85u ? 1 : 0;
    return r < 25u ? 2 : r < 65u ? 1 : 0;
}
std::wstring describe(GameController &g, const Creature &speaker, const Lead &l, int tier)
{
    const unsigned h = mix(personKey(g.m_world, speaker.m_id) ^ unsigned(l.x) * 0x9e3779b9u ^ unsigned(l.y));
    const auto &at = speaker.m_entityData.position;
    const float dx = float(l.x) - float(at[0]), dy = float(l.y) - float(at[1]);
    const std::wstring way = bearing(dx, dy), howFar = spokenFar(std::sqrt(dx * dx + dy * dy));
    const int role = wollay::wardRole(speaker);
    if (tier >= 2) {
        static const wchar_t *const openers[] = {L"There's talk of", L"A trader passing through spoke of", L"I know of",
                                                 L"Travelers mention", L"They say there's"};
        std::wstring after;
        switch (l.kind) {
        case Dungeon: {
            static const wchar_t *const tails[] = {L"The ones who went in never came back.",
                L"Folk say there's treasure in it still, and worse things keeping it.", L"Nobody I know has seen the bottom of it."};
            after = tails[(h >> 8) % 3u];
            break;
        }
        case Camp: {
            static const wchar_t *const tails[] = {L"Their fires show on the long nights.", L"Drums carry from there on a still night.",
                L"You can hear them laughing out there after dark.", L"Strange songs come over the water from there.",
                L"Nobody goes near it after dark.", L"The farmers lost three goats that way.",
                L"The hunters gave it a wide berth all winter.", L"The caravans go the long way round it.",
                L"The buzzing carries a long way."};
            after = tails[(l.detail >= 0 && l.detail < 9) ? l.detail : 0];
            break;
        }
        case Falls: after = l.detail ? L"Some say there's a cave behind the falling water." : L"You hear it long before you see it."; break;
        case Port: after = L"Ships put in there from over the sea."; break;
        case Sky: after = L"A great vent in the ground blows a glider up to the lowest, or so I'm told."; break;
        default: return L"";
        }
        const wchar_t *opener = role == wollay::Scout || role == wollay::Wayfarer ? (h & 1u ? L"I've walked out to" : L"I've seen")
                                                                                 : openers[h % 5u];
        return std::wstring(opener) + L" " + plainNoun(l) + L", " + howFar + L" to the " + way + L". " + after;
    }
    if (tier == 1) {
        static const wchar_t *const heard[] = {L"My cousin swears she saw", L"A hunter came back talking about", L"The last caravan through spoke of",
                                               L"Folk whisper about", L"I keep hearing about"};
        const wchar_t *opener = heard[(h >> 4) % 5u];
        if (role == wollay::Guard) opener = L"Our patrol turned back short of";
        else if (role == wollay::Keeper) opener = L"A guest who'd had a few too many told me of";
        else if (role == wollay::Merchant) opener = L"A trader who buys from me spoke of";
        else if (role == wollay::Scout || role == wollay::Wayfarer) opener = L"I've seen it from a ridge:";
        return std::wstring(opener) + L" " + hintNoun(l, false) + L", " + howFar + L" to the " + way + L". " + mystery(l, h >> 9);
    }
    static const wchar_t *const whispers[] = {L"Nobody walks %s of here any more. Not far, they say; just far enough.",
                                              L"There's something out to the %s. A long walk, but you can feel it from here on a quiet night.",
                                              L"Ask anyone who went %s of here what they found. Well, you can't.",
                                              L"Out %s, past where the road gives up, there's a place folk don't name."};
    std::wstring line = whispers[(h >> 6) % 4u];
    line.replace(line.find(L"%s"), 2, way);
    return line + L" " + mystery(l, h >> 11);
}

// ---- 2.2.16 the leads looked into: saved, shown on arrival ----
std::string oldLeadsKey(GameController &g)
{
    if (!g.m_player || !g.m_player->m_entityData.name[0] || !g.m_charactersDatabase.isOpen()) return {};
    const auto &name = g.m_player->m_entityData.name;
    return "nova/leads/v1/" + std::string(name, strnlen(name, sizeof(name))) + "/" + std::to_string(g.m_world.getSeed()) +
           (g.m_connected ? "/server/" + g.m_serverAddress : "/local/" + g.m_worldName);
}
std::string leadsKey(GameController &g) {
    if(!g.m_player || !g.m_charactersDatabase.isOpen())return {};
    const std::string owner=traveler::key("nova/leads/v2/",g.m_player->m_legacySeal.data());
    if(owner.empty())return {};
    return owner+"/"+std::to_string(g.m_world.getSeed())+
        (g.m_connected?"/server/"+g.m_serverAddress:"/local/"+g.m_worldName);
}
bool replaceLooking(GameController &g,std::vector<Investigation> next)
{
    const auto key=leadsKey(g);
    if(!readableFolio || key.empty() || key!=lookingKey())return false;
    auto bytes=folio::active(next);
    if(!g.m_charactersDatabase.write(key,bytes))return false;
    looking()=std::move(next);return true;
}
bool loadLooking(GameController &g, const std::string &key)
{
    BytesIO bytes;bool found=false;
    if(!g.m_charactersDatabase.readOptional(key,bytes,found))return false;
    if(!found) {
        const auto old=oldLeadsKey(g);
        if(old.empty() || !g.m_charactersDatabase.readOptional(old,bytes,found))return false;
        if(!found)return true;
        // Adopt a named folio once. Another character with the same name starts a separate folio.
        if(!g.m_charactersDatabase.rename(old,key))return false;
    }
    int count=0;
    if(!bytes.take(count) || count<0 || count>32 || bytes.size()!=int(sizeof(count)+size_t(count)*sizeof(folio::Saved)))return false;
    std::vector<Investigation> loaded;
    for(int n=0;n<count;++n) {
        folio::Saved s{};Investigation i;
        if(!bytes.take(s) || !folio::unpack(s,i))return false;
        loaded.push_back(std::move(i));
    }
    looking()=std::move(loaded);
    return true;
}
void enterVillage(GameController &g) {
    const auto key=leadsKey(g);
    const unsigned epoch=g.m_travelerEpoch.load();
    if(key!=lookingKey() || epoch!=visitEpoch) {
        lookingKey()=key;visitEpoch=epoch;
        heard().clear();toldHere().clear();looking().clear();pendingStories.clear();
        readableFolio=false;nextRead=0;
        guild_board::refreshMarkers(g);
    }
    const auto now=GetTickCount64();
    if(!readableFolio && !key.empty() && now>=nextRead) {
        nextRead=now+2000;
        readableFolio=loadLooking(g,key);
        if(readableFolio)guild_board::refreshMarkers(g);
    }
}
void showPlace(GameController &g, const Investigation &i,const sight::Point &at)
{
    toldHere().insert(placeOf(i.x, i.y));
    if (i.kind == Dungeon) g.m_worldMap.revealSite(i.x, i.y);
    else g.m_worldMap.revealRumor(int(at[0]),int(at[1]),int(at[2]),i.kind);
}
float findRadius(int kind)
{
    switch (kind) {
    case Dungeon: return 64.f;
    case Camp: return 44.f;
    case Falls: return 56.f;
    case Port: return 90.f;
    case Sky: return 72.f;
    default: return 48.f;
    }
}
}

bool receive(GameController &g, int r, long long npc, const plasma::Vector<3, Fixed> &at, int move, int layer,
             long long depth, unsigned discoveries)
{
    if (!reply(r)) return false;
    enterVillage(g);
    auto &all = heard();
    if (all.size() > 256) all.clear();
    const Lead lead{int(at[0]), int(at[1]), int(at[2]), layer, int(discoveries)};
    if (r == RumorMark) {
        Heard &h = all[npc];
        h.at = GetTickCount64(); h.checked = 0;
        h.today = (move & 1) != 0;
        h.carried = layer;
        h.leads.clear();
        (void)depth;
        return true;
    }
    if (lead.kind < 0 || lead.kind >= LeadKinds || lead.x < 0 || lead.y < 0 || lead.x >= BlocksPerWorld || lead.y >= BlocksPerWorld)
        return true;
    if (r == RumorLead) {
        Heard &h = all[npc];
        if (h.leads.size() < 8) h.leads.push_back(lead);
        h.checked = 0;
        return true;
    }
    // RumorTold: the host recorded it; the place goes on this traveler's map, unless it is a lead being
    // looked into (2.2.16): that is shown only when the traveler gets there.
    if (Heard *h = current(npc)) { h->today = true; h->checked = 0; }
    lifeway::heardPage(g,r,lead.x,lead.y);
    auto draft=pendingStories.find({lead.x,lead.y});
    if(draft!=pendingStories.end() && draft->second.teller==npc && readableFolio) {
        draft->second.confirmed=true;
        if(!lookingInto(lead.x,lead.y)) {
            auto next=looking();next.push_back(draft->second.lead);
            if(!replaceLooking(g,std::move(next)))return true;
            guild_board::refreshMarkers(g);
        }
        pendingStories.erase(draft);
        ui_feel::wisp(lead.x,lead.y);
        return true;
    }
    if (lookingInto(lead.x, lead.y) || toldHere().count(placeOf(lead.x,lead.y))) return true;
    toldHere().insert(placeOf(lead.x, lead.y));
    if (lead.kind == Dungeon) g.m_worldMap.revealSite(lead.x, lead.y);
    else g.m_worldMap.revealRumor(lead.x, lead.y, lead.z, lead.kind);
    if (g.m_audio) {
        const int paper = g.m_audio->soundId("guild-folio.wav");
        if (paper) g.m_audio->play(paper, .2f * g.m_options.soundVolume * .01f, 0, 1.04f, false);
    }
    ui_feel::wisp(lead.x, lead.y); // 2.2.39: a wisp drifts off the way the place lies, then is gone
    return true;
}

int marker(GameController &g, const Creature &c)
{
    Heard *h = current(c.m_id);
    if (!h) return 0;
    const ULONGLONG now = GetTickCount64();
    if (!h->checked || now - h->checked > 1000) {
        h->checked = now;
        h->state = firstNew(g, *h) ? (h->today ? 2 : 1) : 0;
    }
    return h->state;
}

std::wstring overheardPlace(const Lead &lead) { return plainNoun(lead); }

bool topic(GameController &g, const Creature &c, std::wstring &answer, int &x, int &y)
{
    x = y = -1;
    Heard *h = current(c.m_id);
    if (!h) return false;
    const Lead *lead = firstNew(g, *h);
    if (!lead) return false;
    if (h->today) {
        static const wchar_t *const lines[] = {L"That's all I've heard lately. News comes through with the travelers.",
            L"Nothing more just now. The roads bring word now and then.", L"That's the last I heard. Folk talk; I listen."};
        answer = lines[personKey(g.m_world, c.m_id) % 3u];
        return true;
    }
    answer = describe(g, c, *lead, tierOf(g, c, *lead));
    x = lead->x; y = lead->y;
    return !answer.empty();
}

bool asked(GameController &g, const Creature &c, int x, int y)
{
    if (x < 0 || !g.m_player) return false;
    Interaction a;
    a.type = InteractionRumor;
    a.position = c.m_entityData.spawnSlot;
    a.homeRevision = x;
    a.pickupKey = unsigned(y);
    if (!wollay::signHomeAction(g,a))return false;
    g.m_player->m_interactions.push_back(a);
    return true;
}

// 2.2.16: the lead at x, y as this teller tells it. offer is true for a story or a whisper (a lead to look
// into); title and where fill the offer card.
bool offerOf(GameController &g, const Creature &c, int x, int y, std::wstring &title, std::wstring &where)
{
    Heard *h = current(c.m_id);
    if (!h || x < 0) return false;
    for (const auto &l : h->leads) {
        if (l.x != x || l.y != y) continue;
        const int tier = tierOf(g, c, l);
        if (tier >= 2) return false;
        const auto &at = c.m_entityData.position;
        const float dx = float(l.x) - float(at[0]), dy = float(l.y) - float(at[1]);
        title = tier == 0 ? L"Something to the " + std::wstring(bearing(dx, dy)) : hintNoun(l, true);
        where = tier == 0 ? L"Somewhere " + std::wstring(bearing(dx, dy)) + L" of here, a long walk"
                          : L"About " + steps(std::sqrt(dx * dx + dy * dy)) + L" steps " + bearing(dx, dy) + L" of here";
        return true;
    }
    return false;
}
// 2.2.16: the traveler took the lead: it goes in the journal (and its marker on the map), the host records
// it as told, and it is shown for what it is only on arrival.
const wchar_t *lookInto(GameController &g, const Creature &c, int x, int y, const std::wstring &told)
{
    Heard *h = current(c.m_id);
    if(!h || x<0 || !readableFolio)return L"Ask me again in a moment.";
    if(lookingInto(x,y) || pendingStories.count({x,y}))return L"I've told you all I know about it.";
    if(looking().size()+pendingStories.size()>=12)return L"You've more leads than you can follow already. Look into a few first.";
    for (const auto &l : h->leads) {
        if (l.x != x || l.y != y) continue;
        std::wstring title, where;
        offerOf(g, c, x, y, title, where);
        Investigation i;
        i.x = l.x; i.y = l.y; i.z = l.z; i.kind = l.kind; i.detail = l.detail; i.day = g.m_world.m_day;
        i.title = title.empty() ? L"Something out there" : title;
        i.told = told;
        i.from = widenString(std::string(c.m_entityData.name, strnlen(c.m_entityData.name, sizeof(c.m_entityData.name))));
        if (i.from.empty()) i.from = L"a townsperson";
        if(!asked(g,c,x,y))return L"Ask me again in a moment.";
        pendingStories[{x,y}]={std::move(i),c.m_id,GetTickCount64()};
        return nullptr;
    }
    return L"Ask me again in a moment.";
}

// ---- the hooks (TownRumors.h) ----
const std::vector<Investigation> &investigations() { return looking(); }
std::vector<plasma::Vector<4, int>> leadMarkers()
{
    std::vector<plasma::Vector<4, int>> out;
    for (const auto &i : looking()) out.push_back({i.x, i.y, i.z > 0 ? i.z : -100000, 0});
    return out;
}
bool followedCount(GameController &g,int &n) {
    const auto key=leadsKey(g);return readableFolio && key==lookingKey() && folio::count(g.m_charactersDatabase,key,n);
}
bool followedAt(GameController &g,int index,Followed &page) {
    const auto key=leadsKey(g);return readableFolio && key==lookingKey() && folio::read(g.m_charactersDatabase,key,index,page);
}
void forget(GameController &g, int index)
{
    auto &all = looking();
    if (index < 0 || index >= int(all.size())) return;
    auto next=all;next.erase(next.begin()+index);
    if(!replaceLooking(g,std::move(next)))return;
    guild_board::refreshMarkers(g);
}
void watch(GameController &g)
{
    enterVillage(g);
    if(!g.m_player || !g.m_world.m_livingGeography || !readableFolio)return;
    static ULONGLONG last = 0;
    const ULONGLONG now = GetTickCount64();
    if (now - last < 500 || g.m_player->m_entityData.hp <= 0) return;
    last = now;
    for(auto it=pendingStories.begin();it!=pendingStories.end();) {
        auto &draft=it->second;
        if(draft.confirmed) {
            if(!lookingInto(draft.lead.x,draft.lead.y)) {
                auto next=looking();next.push_back(draft.lead);
                if(!replaceLooking(g,std::move(next))){++it;continue;}
                guild_board::refreshMarkers(g);
            }
            it=pendingStories.erase(it);continue;
        }
        const auto age=now-draft.requested;
        if(age>30000) { it=pendingStories.erase(it);continue; }
        if(draft.retries<2 && age>=6000ull*(draft.retries+1)) {
            ++draft.retries;
            Creature *teller=g.m_world.creatureByID(draft.teller);
            if(teller && g.m_world.interactionLine(g.m_player->sightPosition(),teller->sightPosition(),8.f))
                asked(g,*teller,draft.lead.x,draft.lead.y);
        }
        ++it;
    }
    auto &all = looking();
    const auto &p = g.m_player->m_entityData.position;
    for (size_t n = 0; n < all.size(); ++n) {
        const Investigation i = all[n];
        const float dx = float(Fixed(i.x) - p[0]), dy = float(Fixed(i.y) - p[1]), reach = findRadius(i.kind);
        sight::Point observed{i.x,i.y,i.z};
        if(i.kind==Camp || i.kind==Sky || i.kind==Port || i.kind==Falls) {
            const Lead clue{i.x,i.y,i.z,i.kind,i.detail};
            if(!sight::find(g.m_world,*g.m_player,clue,observed))continue;
        } else if(dx*dx+dy*dy>reach*reach)continue;
        // Arrived: now it is known for what it is.
        const Followed page{i,{int(observed[0]),int(observed[1]),int(observed[2])},g.m_world.m_day};
        auto next=all;next.erase(next.begin()+std::ptrdiff_t(n));
        const auto key=leadsKey(g);bool first=false;
        if(key.empty() || key!=lookingKey() || !folio::finish(g.m_charactersDatabase,key,page,next,first))break;
        all=std::move(next);
        showPlace(g, i,observed);
        if(!first){guild_board::refreshMarkers(g);break;}
        const std::string teller=narrowString(i.from);
        nova::fire(nova::FieldRecord,0,{&g.m_world,g.m_player,nullptr,&g},{{"record","followed-story"},
            {"layer",i.kind},{"words",teller.c_str()},{"day",g.m_world.m_day},{"px",int(observed[0])},{"py",int(observed[1])},{"pz",int(observed[2])},
            {"lead_x",i.x},{"lead_y",i.y}});
        guild_board::refreshMarkers(g);
        const Lead l{i.x, i.y, i.z, i.kind, i.detail};
        std::wstring noun = plainNoun(l);
        if (!noun.empty()) noun[0] = wchar_t(std::towupper(noun[0]));
        static const wchar_t *const found[] = {L"So this is what they meant. ", L"This must be it. ", L"There it is. "};
        g.speakNearby(g.m_player->m_id, std::wstring(found[unsigned(i.x ^ i.y) % 3u]) + noun + L".", true);
        // 2.2.39: the lead's title written in runes; who told of it under it.
        ui_feel::runes(i.title.empty() ? noun : i.title, L"Told of by " + (i.from.empty() ? std::wstring(L"a townsperson") : i.from),
                       ui_feel::ToneDiscovery);
        if (g.m_audio) {
            const int chime = g.m_audio->soundId("guild-folio.wav");
            if (chime) g.m_audio->play(chime, .26f * g.m_options.soundVolume * .01f, 0, .9f, false);
        }
        break;
    }
}
bool talkOpen() { return chatMenu().open; }
long long talkSpeaker() { return chatMenu().open ? chatMenu().speaker : 0; }
void drawTalk(GameController &g)
{
    auto &menu = chatMenu();
    if (!menu.open || !menu.ui.open || !g.m_player) return;
    dialog_menu::draw(g, menu.ui);
}
bool talkKey(GameController &g, unsigned char k)
{
    auto &menu = chatMenu();
    if (!menu.open || !g.m_player) return false;
    if (g.m_chatWidget && g.m_chatWidget->m_typeboxActive) return false;
    if (k == VK_ESCAPE) { menu.pendingPick = -2; return true; }
    // 2.2.223: the strip has no numbers and no pages (three or four choices); the digit keys stay the hotbar's.
    if (k == VK_UP || k == VK_DOWN || k == VK_LEFT || k == VK_RIGHT) {
        const int n = int(menu.ui.choices.size());
        if (n) menu.ui.hovered = (menu.ui.hovered + (k == VK_UP || k == VK_LEFT ? n - 1 : 1)) % n;
        return true;
    }
    if (k == VK_RETURN) { menu.pendingPick = menu.ui.hovered; return true; }
    // 2.2.224: a trade's own screen (the inn, the wagons, a stall) is numbered like the other menus.
    if (!menu.ui.strip && k >= '1' && k <= '9') { const int i = dialog_menu::numbered(menu.ui, k - '0'); if (i >= 0) menu.pendingPick = i; return true; }
    return false;
}

Sprite *glyph(GameController &g, int state)
{
    static Sprite *made[3] = {nullptr, nullptr, nullptr};
    static IDirect3DDevice9 *device = nullptr;
    if (state < 1 || state > 2 || !g.m_device) return nullptr;
    if (device != g.m_device) { made[1] = made[2] = nullptr; device = g.m_device; }
    if (made[state]) return made[state];
    // 5 wide, 2 deep, 7 tall, rows from the top. The face toward the camera is the y=0 layer; seen
    // from there +x lies on the viewer's left, so the columns are laid right to left.
    static const char *const bang[7] = {".###.", ".###.", ".###.", "..#..", "..#..", ".....", ".###."};
    static const char *const query[7] = {".###.", "#...#", "....#", "..##.", "..#..", ".....", "..#.."};
    const char *const *rows = state == 1 ? bang : query;
    const plasma::Vector<3, unsigned char> face = state == 1 ? plasma::Vector<3, unsigned char>(255, 204, 51)
                                                             : plasma::Vector<3, unsigned char>(196, 198, 206);
    const plasma::Vector<3, unsigned char> back = state == 1 ? plasma::Vector<3, unsigned char>(198, 134, 22)
                                                             : plasma::Vector<3, unsigned char>(128, 130, 142);
    Sprite *s = new Sprite(g.m_device, false);
    s->resize(5, 2, 7);
    for (int r = 0; r < 7; ++r)
        for (int col = 0; col < 5; ++col) {
            const bool on = rows[r][col] == '#';
            const int x = 4 - col, z = 6 - r;
            s->voxel(x, 0, z) = on ? face : plasma::Vector<3, unsigned char>(0, 0, 0);
            s->voxel(x, 1, z) = on ? back : plasma::Vector<3, unsigned char>(0, 0, 0);
        }
    s->updateMesh();
    made[state] = s;
    return s;
}
}
