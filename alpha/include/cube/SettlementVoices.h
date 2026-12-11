// What the court of a capital's castle and the keepers of a settlement's works say when spoken to
// (CapitalCastle.inl, SettlementWorks.inl). Without this they fell through to Alpha's stock villager
// dialog, and a King gave directions like any passer-by. Each has three lines of their own, taken in
// turn; nothing here is drawn from rand() or saved.
#pragma once

#include <cstring>

namespace cube::settlement_voices {
constexpr int Tag = 0x43510000;                                   // CityQuarters.inl Tag
constexpr int Keeper = 18, Monarch = 20, Courtier = 21, RoyalGuard = 22, Posted = 23; // CityQuarters.inl Kind
// Patch 742 (the player, 2026-12-10: "There shouldn't literally be a bidder or an auctioneer npc ... They should just be
// regular npc's that can go in and out of the auction house and bid whenever"): the one who calls the exchange's
// sale and the city's people who come to it carry names of their own (the census's: "Mina Sedge"), so they are
// known by kind, not by a name.
constexpr int Caller = 25, Patron = 26;

inline bool speaker(int tag) {
    const int kind = tag & 255;
    return (tag & ~255) == Tag && (kind == Keeper || kind == Monarch || kind == Courtier || kind == RoyalGuard || kind == Posted ||
                                   kind == Caller || kind == Patron);
}

// Patch 731 (the player, 2026-12-10: the king and queen read "Lvl 1 Human"): everyone the quarters, the works and the
// castle name (CityQuarters.inl kinds from the watch on, bar the livestock) shows that name over their head.
inline bool titled(int tag) {
    const int kind = tag & 255;
    return (tag & ~255) == Tag && kind >= 8 && kind != 19;
}
inline bool monarch(int tag) { return (tag & ~255) == Tag && (tag & 255) == Monarch; }

// The speaker's next line, or null where the tag is not one of theirs.
inline const wchar_t *line(int tag, const char *name, long long id) {
    if (!speaker(tag)) return nullptr;
    struct Voice { const char *name; const wchar_t *lines[3]; };
    static const Voice voices[] = {
        {"The King", {L"Welcome to my hall, traveler. The roads beyond these walls are yours to wander.",
                      L"A realm is only as strong as those who walk its roads. Walk them well.",
                      L"My guards speak of monsters in the wilds. Thin their numbers and this city will remember you."}},
        {"The Queen", {L"Welcome to my hall, traveler. The roads beyond these walls are yours to wander.",
                       L"A realm is only as strong as those who walk its roads. Walk them well.",
                       L"My guards speak of monsters in the wilds. Thin their numbers and this city will remember you."}},
        {"Royal Guard", {L"The court is open to travelers. Mind your manners before the throne.",
                         L"Nothing gets past this post while I stand here.",
                         L"Keep your blade sheathed inside the walls."}},
        {"Lord Steward", {L"The granaries are counted and the walls are mended, and still there is more to do.",
                          L"If you seek work, the guild hall's wall holds more notices than I can read.",
                          L"The throne hears every traveler. Speak plainly."}},
        {"Court Wizard", {L"The stars over this keep are older than its stones. I am still reading them.",
                          L"A power crystal hums before a storm. Listen for it out in the wilds.",
                          L"I felt you coming up the stair. Spirits cling to travelers."}},
        {"Lady-in-Waiting", {L"The gardens under the wall are loveliest at dusk.",
                             L"The court has been quiet of late. We could use a tale or two from the road.",
                             L"Have you been up on the wall walk? You can see the whole city from there."}},
        {"Courtier", {L"They say the castle rock was here before the city had a name.",
                      L"Everyone who matters passes through this courtyard sooner or later.",
                      L"I have waited three days for an audience. Perhaps today."}},
        {"Court Jester", {L"Why did the slime cross the road? It was stuck to an adventurer's boot!",
                          L"I juggle for the crown. You juggle monsters. We are not so different.",
                          L"A fool in a castle is better fed than a hero in a ditch."}},
        {"Stable Master", {L"These two are the finest horses in the realm. Don't tell them, they already know.",
                           L"A good mount wants oats, water and a kind word, in that order.",
                           L"The stable is swept twice a day. The court insists."}},
        {"Herdsman", {L"The herd grazes till dusk, then it's back to the barn with them.",
                      L"Good grass this year. You can taste it in the milk.",
                      L"Mind the gate behind you, traveler."}},
        {"Shepherd", {L"Count them for me, would you? I always fall asleep halfway.",
                      L"Shearing comes in spring. Until then they're just very round.",
                      L"A wolf came sniffing last week. The fence held."}},
        {"Swineherd", {L"They're happiest in the mud. Can't say I blame them.",
                       L"Don't mind the smell. You stop noticing after a year or two.",
                       L"Scraps from the inn keep this lot fat."}},
        {"Farmhand", {L"Hens, sheep, a cow or two. A bit of everything keeps a farm going.",
                      L"Fresh eggs every morning, if the hens are in the mood.",
                      L"There's always a fence to mend around here."}},
        {"Stablehand", {L"Easy now, they spook at strangers.",
                        L"I brush them down every evening. They've come to expect it.",
                        L"They know the road to market better than I do."}},
        {"Miller", {L"When the wind's up the stones never stop turning.",
                    L"Flour for every oven in town comes through this mill.",
                    L"Stand clear of the sails, traveler."}},
        {"Schoolmistress", {L"Letters in the morning, sums after noon. Mischief all day long.",
                            L"Half of them would rather be fishing. So would I, some days.",
                            L"Tell them a story of the road, traveler. They'll sit still for that."}},
        {"Beekeeper", {L"Walk slowly and they won't mind you.",
                       L"The flowers by the wall make the sweetest honey.",
                       L"I've been stung more times than I can count. You get used to it."}},
        {"Sawyer", {L"Every beam in this town started as a log in my yard.",
                    L"Mind the saw. It doesn't care whose fingers they are.",
                    L"Good straight timber is harder to find every year."}},
        {"Bath Keeper", {L"The water's warm and the benches are free. Leave the road at the door.",
                         L"Nothing mends a traveler like a long soak.",
                         L"The spring under this house has never run cold."}},
        {"Gardener", {L"Everything in here thinks it's still summer.",
                      L"Mind the seedlings by the door, they've only just come up.",
                      L"Glass keeps the frost out and the warmth in."}},
        {"Stargazer", {L"Come back after dark. The sky has a great deal to say.",
                       L"I have charted every star but one. It keeps moving.",
                       L"On a clear night you can see past the edge of the map."}},
        {"Lookout", {L"Clear to the hills today. I'd see trouble coming a long way off.",
                     L"Mind the ladder on your way down.",
                     L"Quiet watch so far. That's the best kind."}},
        {"Gravedigger", {L"Quiet neighbours, these. I've no complaints.",
                         L"I keep the stones clean and the flowers fresh. They'd do the same for me.",
                         L"Tread softly here, traveler."}},
        // The grand capital: the citadel's household and garrison.
        {"Gate Guard", {L"The King's Stair is open to travelers. Keep to the carpet in the hall.",
                        L"Seventeen towers on this wall and I have stood a watch in every one.",
                        L"The upper ward is through the second gate. The keep stands behind it."}},
        {"Sentry", {L"You can see every roof in the city from up here.",
                    L"The wind on the wall walk never stops. You get used to it.",
                    L"All quiet on the wall. I mean to keep it so."}},
        {"Knight Captain", {L"The garrison drills at dawn. You're welcome to watch, not to laugh.",
                            L"A wall is only stone. It's the people on it that hold a city.",
                            L"If you want a fight, the arena across the river will give you one."}},
        {"Man-at-Arms", {L"Shield up, feet apart. The captain says it a hundred times a day.",
                         L"I've worn a hole in that training post.",
                         L"Barracks are along the west wall. The stew is better than it smells."}},
        {"Squire", {L"I polish the armour, feed the horses and carry the lances. One day I'll carry my own.",
                    L"The captain says I hold a sword like a ladle.",
                    L"Have you really been out past the walls? What's it like?"}},
        {"Royal Archer", {L"From the gate towers I can put an arrow in the square's well.",
                          L"String dry, eyes open. That's the whole of archery.",
                          L"The butts are in the lower ward if you fancy a wager."}},
        {"Royal Armourer", {L"Every blade on this wall passed over my anvil first.",
                            L"Good steel rings. Bad steel thuds. Listen before you buy.",
                            L"The furnace hasn't gone cold since the old king's day."}},
        {"Quartermaster", {L"Grain for a year, arrows for two. That is what a siege costs.",
                           L"Everything in the storehouse is counted. Twice.",
                           L"If it's missing, I already know about it."}},
        {"Royal Gardener", {L"The orchard under the east wall fruits early. The stone holds the warmth.",
                            L"I clip the court's hedges by hand. Shears are for the lazy.",
                            L"Mind the beds, traveler. The Queen walks here in the evening."}},
        {"Lord Chancellor", {L"The council sits above the great hall. The realm's troubles climb those stairs daily.",
                             L"Taxes, tolls and treaties. Someone has to read them.",
                             L"The crown hears petitions in the hall below. Be brief."}},
        {"Royal Archivist", {L"Every deed and charter of the realm is on these shelves. Somewhere.",
                             L"The oldest map here shows no city at all. Only the rock.",
                             L"Please don't touch the scrolls. Read with your eyes."}},
        {"Cartographer", {L"Every road, river and ruin of the realm is on that wall. The blank parts are your job.",
                          L"The globe took nine years to paint. The far side is mostly guesswork.",
                          L"Bring me word of a place I have not drawn and I will name it after you."}},
        {"Royal Cook", {L"A feast for sixty tonight and the bread is not yet risen.",
                        L"The secret is butter. The other secret is more butter.",
                        L"Out of my kitchen unless you're carrying something."}},
        {"Cellarer", {L"Forty casks below and I know each by its voice.",
                      L"The banquet hall drinks faster than the vineyards grow.",
                      L"The good vintage is behind the bad one. Tell no one."}},
        {"Tide Envoy", {L"I speak for the deep cities here. Your king listens better than most.",
                        L"Stone halls are dry and loud. I miss the sound of water.",
                        L"The tides bring news before the roads do."}},
        // The Grand Exchange and its bell tower.
        {"Auctioneer", {L"Going once, going twice! Do I hear a better price from the back?",
                        L"Silk from the coast, iron from the hills, and a parrot nobody ordered.",
                        L"The bidding opens when the tower strikes. Find a bench."}},
        {"Guildmaster", {L"Every trade in the city keeps its book in this house. I keep the peace between them.",
                         L"The Exchange was built on wool. The tower was built on what the wool earned.",
                         L"If you carry goods worth selling, the court below is the place."}},
        {"Banker", {L"Coin is only a promise. We keep the promises here.",
                    L"The strongboxes are bolted to the floor. People do ask.",
                    L"Interest never sleeps, traveler. Neither do I."}},
        {"Moneychanger", {L"Coast silver, hill copper, desert glass. I will weigh all of it.",
                          L"A clipped coin weighs light. My scales have never been fooled.",
                          L"The rate changes when the tower strikes. Be quick."}},
        {"Bellringer", {L"Four bells, one for each wind. I ring the hours by the sun and the stars.",
                        L"From up here you can see every ward of the city, and the wall round all of it.",
                        L"The whole city sets its day by these bells. No pressure."}},
        // Patch 711: the keepers of a wide capital's landmarks.
        {"Spire Mage", {L"The crystal over the spire is older than the city. We only built the tower under it.",
                        L"Mind the lesser stones. They drift when the weather turns.",
                        L"Every ward has its gossip. Ours glows."}},
        {"Flamekeeper", {L"This fire was lit the day the first wall was finished. It has not gone out since.",
                         L"Warm your hands, traveler. That is what it is for.",
                         L"I feed it oak in winter and applewood in spring."}},
        {"Wellwarden", {L"The spring rose here before there was a city to drink it.",
                        L"The stone over the water turns a little every day. Nobody turns it.",
                        L"Drink if you like. It tastes of nothing at all, and people walk a week for it."}},
        {"Gate Warden", {L"That stair goes down thirty blocks into the old city. What lives there does not pay taxes.",
                         L"The Warrens are bad enough by daylight. Below them is worse.",
                         L"If you go down, go armed, and tell me your name first so I can write it in the book."}},
        {"Merchant Prince", {L"I own nine ships and I get seasick on all of them.",
                             L"Buy what the city wants tomorrow. Selling it is the easy part.",
                             L"The fountain was my gift. The plaque is larger than I asked for. Slightly."}},
        {"Bidder", {L"I only came for a barrel of nails and now I own a goat.",
                    L"Keep your hands down unless you mean it.",
                    L"The good lots go early. The strange ones go late."}},
        {"Bidder 2", {L"I come by most weeks. Some days I bid, some days I only watch.",
                      L"Sit on a bench if you want to be asked. Nobody is asked standing.",
                      L"I can't stay long today. One more lot and I'm away home."}},
        {"Bidder 3", {L"My neighbour bought a shield here last month. Paid twice what it was worth, and loves it.",
                      L"I set myself a price before I sit down. I have never once kept to it.",
                      L"Half the city wanders through here in a day. You see everyone at the sale sooner or later."}},
        {"Porter", {L"Mind your toes. These crates have none.",
                    L"Everything in the city passes through this arcade on somebody's back. Mostly mine.",
                    L"In by the west arch, out by the east. Keeps us from colliding."}},
        {"Trader", {L"Fresh in this morning. Have a look, looking is free.",
                    L"Best price on the forecourt. Ask anyone but my neighbours.",
                    L"The striped awnings mean guild stalls. You can trust the scales."}},
        {"Exchange Guard", {L"The Exchange is open to all. Purses stay in pockets, hands stay out of them.",
                            L"You can climb the bell tower if your legs are up to it.",
                            L"Market days fill the forecourt. Today you can still see the tiles."}},
        // The arena.
        {"Arena Master", {L"Welcome to the grandest arena in the realm. Seats are free, glory is not.",
                          L"The champion has not lost in two years. The crowd is getting restless.",
                          L"The royal box is across the sand. The King comes for the finals."}},
        {"Bookmaker", {L"Three to one on the champion. Five to one on anyone else staying upright.",
                       L"I never bet myself. I only hold the coin.",
                       L"You look like you can fight. I could make us both rich."}},
        {"Arena Guard", {L"Fighters through the gate, watchers up the steps.",
                         L"No blades in the stands. The sand is for that.",
                         L"It gets loud on fight days. Today they're only training."}},
        {"Spectator", {L"I never miss a bout. Best seats are halfway up.",
                       L"My coin's on the big orc. It always is.",
                       L"Even the training is worth watching."}},
        // The mages' college.
        {"Archmage", {L"You climbed the whole tower? Then you have earned one question.",
                      L"The crystal above us drinks starlight. It has done so since before the college stood.",
                      L"Magic is patience with consequences. Remember that out there."}},
        {"Wizard", {L"I am in the middle of a working. Touch nothing.",
                    L"The tower hums when the crystal turns. You stop hearing it after a year.",
                    L"A spell is only a very precise wish."}},
        {"Librarian", {L"Quietly, please. The books are listening.",
                       L"Return what you borrow. The shelves remember.",
                       L"The oldest spellbooks are kept in the tower, well away from students."}},
        {"Scholar", {L"I have an examination tomorrow and have read none of it.",
                     L"They say the Archmage has not come down the stairs in ten years.",
                     L"The lawn is the only place to think. The halls are full of lecturing."}},
        {"Lecturer", {L"Today: why fire spreads and frost holds. Sit anywhere.",
                      L"Half of magic is theory. The other half is ducking.",
                      L"Questions at the end, please."}},
        // The royal gardens and the tourney field.
        {"Duchess", {L"The roses are a week early this year. The gardener takes all the credit.",
                     L"One comes to the rotunda to be seen, dear. The flowers are an excuse.",
                     L"Do try the maze. My husband has been in it since noon."}},
        {"Court Poet", {L"O bronze king beneath your dome... no. No, that's dreadful.",
                        L"I need a rhyme for 'citadel'. I have needed it for a month.",
                        L"Adventurers make the best verses. You keep doing things."}},
        {"Baroness", {L"The pool reflects the bell tower at sunset. Stand just here.",
                      L"The court walks here every evening. It is the only place without stairs.",
                      L"Those statues are the old kings. The third one was my great-uncle."}},
        {"Baron", {L"I have lands to the east. Mostly goats. Fine goats.",
                   L"The tourney is the only reason I come to the capital.",
                   L"A wager on the red knight? No? Wise."}},
        {"Maze Keeper", {L"Left, left, right, then follow the sundial's shadow. Or was it right first?",
                         L"I clip the maze every morning. Twice I have clipped myself in.",
                         L"The heart of the maze is closer than it looks."}},
        {"Garden Guard", {L"The gardens are open to all. Keep off the beds.",
                          L"Quietest post in the city. I am not complaining.",
                          L"The arena is south of here, if you want noise."}},
        {"Herald", {L"Hear ye! The lists are open and the knights are armed!",
                    L"Next to ride: the Knight of the Red Pavilion against all comers!",
                    L"A place in the stands is free. A place in the lists must be earned."}},
        {"Tourney Marshal", {L"Lances are blunted, tempers are not. I keep both in order.",
                             L"Three broken lances wins the pass. Unhorsing wins the day.",
                             L"The butts are at the east end if you shoot."}},
        {"Tourney Knight", {L"My lance arm is sore and the day is young.",
                            L"I ride for the blue pavilion. Remember the colours.",
                            L"A knight is only as good as the horse under him."}},
        {"Fletcher", {L"Goose feather, ash shaft. I make forty a day when the tourney is on.",
                      L"Aim a hand above the gold. The wind off the river pulls them down.",
                      L"The archers break more arrows than they loose."}},
        {"College Porter", {L"The college is open to visitors as far as the lawn. The tower is at your own risk.",
                            L"I've kept this gate forty years. Seen stranger than you come through it.",
                            L"Mind the students. They practise on anything that moves."}},
    };
    static long long lastId = 0;
    static unsigned turn = 0;
    turn = id == lastId ? turn + 1 : 0;
    lastId = id;
    // The two on the thrones carry their own names (RoyalNames.h): "King ..." and "Queen ...".
    if ((tag & 255) == Monarch) return voices[name && name[0] == 'Q' ? 1 : 0].lines[turn % 3u];
    // Patch 742: the sale's caller and the people at it are known by kind; each of the people keeps one of three voices.
    static const char *const patrons[] = {"Bidder", "Bidder 2", "Bidder 3"};
    if ((tag & 255) == Caller) name = "Auctioneer";
    else if ((tag & 255) == Patron) name = patrons[static_cast<unsigned long long>(id ^ (id >> 9)) % 3u];
    if (name) for (const Voice &v : voices) if (!std::strncmp(name, v.name, 15)) return v.lines[turn % 3u];
    return (tag & 255) == Keeper || (tag & 255) == Posted ? L"There's always work to be done around here." : L"Welcome to the castle, traveler.";
}
} // namespace cube::settlement_voices
