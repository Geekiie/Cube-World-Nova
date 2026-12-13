#pragma once
// 2.2.9 guild scenarios (notes229/quest-scenarios.md). The player: "make quests more interesting ... unique
// scenarios that spawn in when the job appears on the quest board".
//
// A scenario is a guild notice whose work exists in the world while it is posted: a barrow mound that
// was not there before with a named thing inside, a swarm on the downs, a villager in a cage at a
// raiders' camp, a stranded cart, a corrupted shrine, a challenger waiting at the stones. The site is
// built from blocks (only into air, so taking it down restores the land exactly), its people and
// creatures are host-side runtime actors (no saved spawns, no ordinals), and its state lives under its
// own database keys. The v1 guild Book is untouched.
//
// Header-only data and identity (client and host): the table, the actor tag, the boss tint, the
// keepsake items (names, lore, models). The host logic is src/cube/QuestScenarios.inl (TownGuild.cpp).
#include "cube/Item.h"
#include "cube/CreatureIds.h"
#include "cube/ItemIds.h"
#include "cube/RaceIds.h"
#include <string>

namespace cube { namespace quests {
enum Goal : unsigned char { Slay, Clear, Captive, Escort, Lost, Recover, Cleanse, Calm, Defend, Duel, Salvage, Delve };
enum SiteKind : unsigned char { Barrow, Ruin, Grove, Camp, Nest, Shrine, Well, Wreck, Ring, Adit, IceDen, SandPit, Bog,
                                SporeRing, Pasture, Wagon, Tower, Crypt,
                                // 2.2.17: inside a grand walled city (CityQuarters): its sewer cisterns and back alleys.
                                Sewer, Alley, Moor, SiteCount };
enum When : unsigned char { Anytime, Night, Dusk };
enum Tier : unsigned char { Common, Uncommon, Rare, Legend };
// Town settings. The low five bits are biome countries (any of; 0 = any); the high three are required.
enum : unsigned short { Green=1, Grass=2, Dead=4, Fen=8, Myco=16, Cold=32, Hot=64, Coast=128, Biomes=31,
                        City=256 /* 2.2.17: grand walled cities only (City, Capital) */,
                        Seat=512 /* patch 731: a grand capital's own work; its board deals from nothing else */,
                        Royal=1024 /* patch 731: a charge only the king or queen gives, never pinned to a board */ };
// Keepsake models (tools: notes229/quest_models.py, model-slots.tsv rows "quest-charm-*.cub").
enum Charm : unsigned char { Fang, BoneCharm, Locket, Token, IronRing, Feather, Shell, Crystal, Rune, SporeCharm,
    Icicle, SandGlass, BogAmber, Ember, Star, SkullCharm, Horn, ScaleCharm, KeyCharm, Moon, Leaf, Medal, Gear,
    CrownRing, Eye, Claw, Chart, CharmCount };
struct Foe { short race; const char *name; unsigned char count; signed char level; unsigned char scale10; unsigned char r,g,b; };
inline bool usesWeapons(int race)
{
    switch (race) {
    case RaceGoblinMale: case RaceGoblinFemale: case RaceOrcMale: case RaceOrcFemale: case RaceDwarfMale: case RaceDwarfFemale:
    case RaceLizardmanMale: case RaceLizardmanFemale: case RaceElfMale: case RaceElfFemale: case RaceHumanMale:
    case RaceHumanFemale: case RaceUndeadMale: case RaceUndeadFemale: case RaceNomadMale: case RaceNomadFemale:
    case RaceGnoll: case RacePolarGnoll: case RaceGnobold: case RaceFrogmanMale: case RaceFrogmanFemale:
    case RaceBandit: case RaceSkeleton: case RaceWizard: case RaceWitch: case RaceLich: case RaceJester:
    case RaceVampire: case RaceAnubis: return true;
    default: return false;
    }
}
struct Scenario {
    const wchar_t *title, *notice, *place, *done;
    Goal goal; SiteKind site; When when; Tier tier; unsigned short lands; unsigned char bandLo, bandHi;
    Foe boss, crew, extra; // extra: the captive, merchant, lost one, spirit or the things to break
    unsigned char skill;   // a special skill for the boss (Alpha ability id), 0 for none
    Charm charm; const wchar_t *gift;
};
#define QF(race,name,count,lvl,scale,r,g,b) {short(race),name,count,lvl,scale,r,g,b}
#define QNONE {0,nullptr,0,0,10,255,255,255}
// Alpha ability ids used as boss skills (CreatureIds.h): Smash 54, ShellBlock 71, Explosion 87, Lava 89, Quake 91, Shuriken 96, Bulwark 101.
inline const Scenario *table(int &count) {
    static const Scenario all[] = {
    // ---------------- unique bosses in lairs that were not there before
    {L"The Barrow of Old Ketch",L"A grassy mound rose overnight on the hill where I graze my sheep, and folk say it's old Ketch the miser, buried with all his money. Now it hums whenever the wind turns, and my flock won't go anywhere near it. Would you lay old Ketch to rest so we can have our hill back?",
     L"A new barrow mound",L"Old Ketch lies quiet again and the mound has settled. The shepherds can graze the hill.",
     Slay,Barrow,Anytime,Common,Green|Grass,0,2,QF(RaceUndeadMale,"Old Ketch",1,2,13,170,190,150),QF(RaceSkeleton,"Barrow Servant",3,0,10,220,220,200),QNONE,54,IronRing,L"Ketch's Grave Ring"},
    {L"Mother of the Hollow Hill",L"Every night when I go out to draw water for the town, I hear a droning from the hill outside the walls, and I've seen paper wax lining a hollow in its side. Before those drones find our wells, could you go in and kill the Hollow Mother at its heart?",
     L"A hollow hill",L"The hill has gone quiet. The beekeepers want the wax, and they can have it.",
     Slay,Barrow,Anytime,Uncommon,Green|Myco,0,3,QF(RaceInsectoid,"Hollow Mother",1,3,15,230,190,80),QF(RaceHornet,"Hill Drone",4,0,10,255,255,255),QNONE,71,Feather,L"Hollow Mother's Wing"},
    {L"The Grey Widow's Den",L"A grey she-wolf as tall as a pony has dug her den under the old oaks, and every dusk she leads her pack down to my fences. I've lost four calves to her already and I can't afford a fifth. Please, kill the Grey Widow before she takes the rest of my herd.",
     L"A wolf den",L"The Grey Widow is dead and her pack has scattered.",
     Slay,Barrow,Anytime,Common,Green|Cold,0,3,QF(RaceWolf,"Grey Widow",1,3,16,180,180,190),QF(RaceWolf,"Widow's Pack",3,0,10,255,255,255),QNONE,0,Fang,L"Grey Widow's Fang"},
    {L"The Rogue Golem of Tallow Ridge",L"Some old foundry's stone worker has been stomping about Tallow Ridge with its arms still turning, and it's already flattened two of my walls and my barn. If it keeps coming downhill it'll reach the houses next. Could you stop the Tallow Golem before it does?",
     L"An old foundry ruin",L"The golem has stopped turning. The masons have asked for its stones.",
     Slay,Ruin,Anytime,Rare,Green|Grass|Dead,1,4,QF(RaceGolem,"Tallow Golem",1,3,12,200,170,130),QNONE,QNONE,91,Gear,L"Tallow Golem's Cog"},
    {L"The Thornback Bull",L"Every other night a wild bull gores one of my cows and drags her off into the hedges, and its hoofprints are as big as dinner plates. We call it Thornback, and I don't have a single cow left to spare. Will you hunt it down and kill it for me?",
     L"Trampled pastures",L"The thornback bull will take no more cattle. The herders are mending the hedge.",
     Slay,Pasture,Anytime,Common,Green|Grass,0,2,QF(RaceSkullBull,"Thornback",1,2,14,150,110,90),QNONE,QNONE,0,Horn,L"Thornback Horn"},
    {L"The Sand Wyrm Rises",L"Last week the dunes on the south road started moving against the wind, and then a mouth opened in the sand and swallowed three of my camels whole. My caravans can't travel that road until it's gone. Please, kill the Sand Wyrm and give us the south road back.",
     L"A sinking pit in the sand",L"The wyrm's pit has stilled. The caravans can take the south road again.",
     Slay,SandPit,Anytime,Rare,0,1,4,QF(RaceSandHorror,"Sand Wyrm",1,3,18,220,180,110),QF(RaceFireBeetle,"Dune Beetle",3,0,10,255,255,255),QNONE,91,SandGlass,L"Sand Wyrm's Glass"},
    {L"Whiteknuckle of the High Drift",L"Since autumn a den of packed ice has stood up on the snow line where I set my traps, with bones stacked outside it in tidy rows. The yeti in there, Whiteknuckle we call it, has me too scared to check a single trap. Could you climb up and kill it?",
     L"An ice den in the drifts",L"Whiteknuckle is dead and the bones are buried.",
     Slay,IceDen,Anytime,Uncommon,Cold,0,4,QF(RaceYeti,"Whiteknuckle",1,3,13,230,240,255),QF(RaceWolf,"Drift Wolf",2,0,10,230,235,245),QNONE,54,Icicle,L"Whiteknuckle's Claw"},
    {L"The Mire Lump",L"The bog by the willows bubbles and swells like rising dough, and my eel traps keep vanishing into it, and so did my poor dog. It's a slime the size of a hay cart. Please kill the Mire Lump before it swallows anything else of mine.",
     L"A bubbling bog",L"The bog has gone flat and smells only of bog.",
     Slay,Bog,Anytime,Uncommon,Fen,0,3,QF(RaceGreenSlime,"Mire Lump",1,3,26,110,130,70),QF(RaceGreenSlime,"Bog Spawn",3,0,10,120,140,80),QNONE,0,BogAmber,L"Mire Amber"},
    {L"The Spore Mother",L"A ring of giant caps sprang up overnight in the pasture past the fields, and something at its heart breathes out a yellow mist that my cows won't go near. If that mist drifts onto the fields we'll lose the harvest too. Could you go in and kill the Spore Mother?",
     L"A ring of giant caps",L"The spore mother has burst and the ring is drying out.",
     Slay,SporeRing,Anytime,Rare,Myco,1,4,QF(RaceGolem,"Spore Mother",1,3,13,210,80,60),QF(RacePlantCreature,"Spore Child",3,0,10,230,200,150),QNONE,91,SporeCharm,L"Spore Mother's Heart"},
    {L"The Pale Lord of the Crypt",L"We were digging a new grave when we broke into an old crypt under the hill, and we ran, leaving our lamps behind. They're still burning down there, blue now, because a lich called Morrow the Pale has woken. Please go down into that crypt and destroy him.",
     L"An opened crypt",L"The pale lord is ash and the crypt is sealed with fresh mortar.",
     Slay,Crypt,Night,Rare,Dead|Green,1,4,QF(RaceLich,"Morrow the Pale",1,3,11,180,200,255),QF(RaceSkeleton,"Crypt Guard",3,1,10,200,210,230),QNONE,87,SkullCharm,L"Morrow's Phylactery"},
    {L"The Cinderwight",L"At night a thing made of glowing coals walks among the old kiln ruins near where I fire my bricks, and the grass turns black wherever it stands. I'm terrified it'll wander over to my kiln next. Would you put the Cinderwight out for good?",
     L"Burnt kiln ruins",L"The cinderwight has guttered out. The kiln stones are cold.",
     Slay,Ruin,Anytime,Rare,Grass|Dead,1,4,QF(RaceEmberGolem,"Cinderwight",1,3,11,255,150,90),QF(RaceFireBeetle,"Coal Beetle",3,0,10,255,255,255),QNONE,89,Ember,L"Cinderwight's Coal"},
    {L"Hob Gristle's Hollow",L"A troll has dug himself a hollow by the stream and now charges me a toll in sheep every time I cross, and I've no sheep left to give him. I'm afraid I'm what he'll take next. Please kill Hob Gristle before he comes for me.",
     L"A troll's hollow",L"Hob Gristle's toll is paid in full.",
     Slay,Barrow,Anytime,Uncommon,Green|Fen,0,3,QF(RaceTroll,"Hob Gristle",1,2,12,150,170,120),QNONE,QNONE,54,Claw,L"Gristle's Toll-Tooth"},
    {L"Grumm's Larder",L"A cyclops has walled himself into the old watch ruin on the road with a great cookpot, and the smoke coming off it smells of mutton and worse. Two of my neighbours' flocks have gone already. Could you kill One-Eye Grumm before he fills that pot again?",
     L"A walled ruin",L"Grumm is dead and the larder has been emptied out.",
     Slay,Ruin,Anytime,Rare,Green|Grass,2,4,QF(RaceCyclops,"One-Eye Grumm",1,3,11,255,255,255),QF(RaceGoblinMale,"Grumm's Cook",2,0,10,255,255,255),QNONE,54,Eye,L"Grumm's Glass Eye"},
    {L"The Horned Warden",L"Overnight, stone walls rose up on the heath where I cut my peat, laid out like a maze, and a minotaur paces about in the middle of it. We call it the Horned Warden, and I can't earn a penny while it's there. Would you kill it for me?",
     L"A heath maze",L"The horned warden has fallen at the heart of its maze.",
     Slay,Ruin,Anytime,Uncommon,Grass|Green,1,4,QF(RaceMinotaur,"Horned Warden",1,2,12,170,120,90),QNONE,QNONE,54,Horn,L"Warden's Horn"},
    {L"The Turnip Ogre",L"An ogre has sat himself down in the middle of my turnip field and is eating his way through the whole crop, leaves and all. I'd dearly like my turnips back, or whatever he leaves of them. Please, kill the Turnip Ogre!",
     L"A ruined turnip field",L"The ogre is dead and the turnips are mostly gone.",
     Slay,Pasture,Anytime,Common,Green|Grass,0,1,QF(RaceOgre,"Turnip Ogre",1,1,11,190,170,120),QNONE,QNONE,0,Token,L"Turnip Token"},
    {L"Old Snapjaw",L"A crocodile longer than my punt has claimed the reed beds at the crossing, and now nobody dares ride my ferry, so I've no work at all. Could you kill Old Snapjaw so I can take folk across the river again?",
     L"The reed beds",L"Old Snapjaw is dead. The ferrymen are back at their poles.",
     Slay,Bog,Anytime,Uncommon,Fen|Grass,0,4,QF(RaceCrocodile,"Old Snapjaw",1,2,18,110,130,90),QF(RaceCrocodile,"Reed Croc",2,0,10,255,255,255),QNONE,0,ScaleCharm,L"Snapjaw's Scale"},
    {L"Stonewake",L"The old standing stones on the hill have all turned round to face the town, and when I keep watch at night I can hear one of them breathing. It's a stone giant, and we call it Stonewake. Please break it before it walks down to us.",
     L"A ring of standing stones",L"Stonewake is broken. The stones face the hills again.",
     Slay,Ring,Night,Legend,0,2,4,QF(RaceRuneGiant,"Stonewake",1,4,12,170,190,220),QF(RaceRockling,"Ring Pebble",3,0,10,255,255,255),QNONE,91,Rune,L"Stonewake Rune"},
    {L"Ashwing",L"At noon a great shadow slid over my flock on the downs, and that night every hay rick burned. We found charred scales in a scorched ring the next morning. It's a dragon, Ashwing we call it, and I beg you to kill it before it comes back.",
     L"A scorched ring on the downs",L"Ashwing is dead. Every tavern from here to the coast will tell it wrong.",
     Slay,Ring,Anytime,Legend,Green|Grass|Dead,2,4,QF(RaceDragon,"Ashwing",1,5,10,120,110,110),QNONE,QNONE,89,ScaleCharm,L"Ashwing's Scale"},
    {L"The Ruin of Vharg",L"A gate of black stone has opened in the dead fields where the old temple fell, and the demon Vharg has stepped through it with heat rolling off him in waves. I've tended that ground all my life, and I fear more will follow him. Please kill Vharg and stop them.",
     L"A black gate ruin",L"Vharg has gone back to wherever it came from, and the gate is rubble.",
     Slay,Ruin,Night,Legend,Dead,2,4,QF(RaceHellDemon,"Vharg",1,5,11,255,120,90),QF(RaceImp,"Gate Imp",3,1,10,255,255,255),QNONE,89,Ember,L"Vharg's Brand"},
    {L"Lord Ivel of the Lantern Crypt",L"Two guests at my inn slept near the old crypt and woke up pale, with no memory of the night. Its door opens by itself now, and a vampire called Lord Ivel sleeps inside. Could you destroy him before any more of my guests become his supper?",
     L"An open crypt",L"Lord Ivel has had his last supper. The door is chained.",
     Slay,Crypt,Night,Rare,Dead|Green|Fen,1,4,QF(RaceVampire,"Lord Ivel",1,3,10,220,170,190),QF(RaceBat,"Ivel's Bat",4,0,10,255,255,255),QNONE,0,Locket,L"Ivel's Locket"},
    {L"Mangeback",L"Every full night the dogs on my farm howl at the grove past the fields, and something howls back. The tracks out there start as boots and end as paws. It's a werewolf, and we call it Mangeback. Please hunt it down and kill it.",
     L"A moonlit grove",L"Mangeback is dead. The dogs sleep again.",
     Slay,Grove,Night,Uncommon,Green|Dead,1,4,QF(RaceWerewolf,"Mangeback",1,2,12,150,140,130),QF(RaceWolf,"Moon Wolf",2,0,10,255,255,255),QNONE,0,Moon,L"Mangeback's Moonstone"},
    {L"Mother Nettle",L"A ring of thorn hedge grew round a clearing in a single week, and inside it a witch called Mother Nettle sits singing to the toads. The village children have started wandering that way, and I'm frightened mine will follow. Please kill her before they do.",
     L"A thorn-ringed grove",L"Mother Nettle's song is over and the hedge is wilting.",
     Slay,Grove,Anytime,Uncommon,Green|Fen|Myco,1,4,QF(RaceWitch,"Mother Nettle",1,2,10,190,220,170),QF(RaceImp,"Nettle Imp",3,0,10,170,230,150),QNONE,87,Leaf,L"Nettle Charm"},
    {L"Pell's Tower",L"I used to keep the travellers' cairn on the moor, but now a crooked tower stands in its place, the cairn stones are gone and lights move about in its top window. A wizard called Pell the Mad lives there. Would you kill him before he takes more than stones?",
     L"A crooked tower",L"Pell the Mad is dead. His tower is just a tower now.",
     Slay,Tower,Anytime,Rare,0,1,4,QF(RaceWizard,"Pell the Mad",1,3,10,200,180,255),QF(RaceImp,"Pell's Familiar",3,0,10,255,255,255),QNONE,87,Star,L"Pell's Star Pin"},
    {L"The Smokebound",L"The dry well behind the old caravan stop where I water the camels breathes smoke at sunset, and a voice inside it offers wishes. My cousin made one and never came home. Please destroy the Smokebound before anyone else is tempted.",
     L"A smoking dry well",L"The smokebound has been unbound, roughly.",
     Slay,Well,Anytime,Rare,0,1,4,QF(RaceDjinn,"Smokebound",1,3,11,170,190,255),QNONE,QNONE,87,Eye,L"Djinn's Bottle-Stopper"},
    {L"The Dune Sentinel",L"The wind has uncovered a sunken court beside the desert road, and a jackal-headed figure at its gate strikes down anyone who passes. I can't carry my goods along that road any more. Could you destroy the Dune Sentinel and open it again?",
     L"A sunken court",L"The sentinel has fallen and the sand is covering the court again.",
     Slay,SandPit,Anytime,Rare,0,2,4,QF(RaceAnubis,"Dune Sentinel",1,3,11,240,220,160),QF(RaceSkeleton,"Court Guard",2,0,10,240,220,170),QNONE,96,SandGlass,L"Sentinel's Ankh"},
    {L"Tusker",L"An old bull mammoth has gone mad in the cold, smashed our hunting lodge to pieces and now just stands in the wreckage, waiting. If it comes down to the houses, nothing will stop it. Please kill Tusker before it does.",
     L"A trampled snowfield",L"Tusker has fallen. The hunters are sharing the meat.",
     Slay,IceDen,Anytime,Uncommon,Cold,1,4,QF(RaceMammoth,"Tusker",1,2,12,200,190,180),QNONE,QNONE,0,Horn,L"Tusker's Ivory"},
    {L"The Frostwarden",L"Ice walls grew across the pass in a single night, and a thing of packed snow walks back and forth along them. I bring the town's supplies over that pass, and nothing can get through now. Would you destroy the Frostwarden and open the way again?",
     L"Ice walls in the drifts",L"The frostwarden has melted to slush.",
     Slay,IceDen,Anytime,Uncommon,Cold,0,4,QF(RaceSnowGolem,"Frostwarden",1,2,12,220,235,255),QNONE,QNONE,91,Icicle,L"Frostwarden's Core"},
    {L"The Fen Tyrant",L"Something with a lizard's head and the weight of a horse has been taking the geese from my fen farm, and its trail is as wide as a cart. A few more nights and I'll have no geese at all. Please kill the Fen Tyrant before then.",
     L"A trampled fen",L"The fen tyrant is dead. The geese are back.",
     Slay,Bog,Anytime,Rare,Fen,1,4,QF(RaceSaurian,"Fen Tyrant",1,3,12,120,150,100),QF(RaceSpitter,"Fen Spitter",2,0,10,255,255,255),QNONE,54,Claw,L"Tyrant's Claw"},
    {L"Old Pincer",L"A crab as big as a rowboat sits on the tide rocks cutting through our nets, and even the gulls won't land near it. None of the boats can fish while it's there. Could you kill Old Pincer so we can put out to sea again?",
     L"The tide rocks",L"Old Pincer is in the pot.",
     Slay,Wreck,Anytime,Common,Coast,0,3,QF(RaceSeaCrab,"Old Pincer",1,2,20,220,120,90),QF(RaceCrab,"Rock Crab",3,0,10,255,255,255),QNONE,71,Shell,L"Old Pincer's Shell"},
    {L"The Well Lurker",L"The well at my old farmstead has started gurgling at night, and yesterday my bucket came up bitten clean in half. I need that water to live on. Please kill the Well Lurker, whatever it turns out to be.",
     L"An abandoned well",L"The lurker will not come up again. The farmers are capping the well anyway.",
     Slay,Well,Night,Common,Green|Grass|Fen,0,2,QF(RaceBiter,"Well Lurker",1,2,15,120,140,150),QNONE,QNONE,0,Fang,L"Lurker's Tooth"},
    {L"Warlord Rask",L"Out past the hills I patrol, gnolls have raised a war camp under a standard of bones, and their warlord wears a string of stolen bells round his neck. If that camp marches, it marches on us. Please kill Warlord Rask before it does.",
     L"A gnoll war camp",L"Rask is dead and his bells are back at the chapel.",
     Slay,Camp,Anytime,Uncommon,0,0,4,QF(RaceGnoll,"Warlord Rask",1,2,12,200,160,120),QF(RaceGnoll,"Rask's Gnoll",4,0,10,255,255,255),QNONE,54,Fang,L"Rask's Bell"},
    {L"Queen Mab of Crowsfoot",L"Bandits have built a stockade at Crowsfoot Copse, and every week their queen sends a letter to my shop on the square demanding her toll. None of us on the square can pay any more. Would you put an end to Queen Mab?",
     L"A bandit stockade",L"Queen Mab has sent her last letter.",
     Slay,Camp,Anytime,Uncommon,0,0,4,QF(RaceBandit,"Queen Mab",1,2,11,255,255,255),QF(RaceBandit,"Crowsfoot Thug",4,0,10,255,255,255),QNONE,96,CrownRing,L"Mab's Signet"},
    {L"Sir Hollowmane",L"Each night a knight in rusted plate rides through the graveyard I tend, on a horse that isn't there, and I can't bring mourners in while he's about. Please lay Sir Hollowmane to rest so the dead can have their visitors back.",
     L"An old graveyard crypt",L"Sir Hollowmane has finished his last round.",
     Slay,Crypt,Night,Rare,Dead|Green,1,4,QF(RaceSkeleton,"Sir Hollowmane",1,3,13,220,200,160),QF(RaceSkeleton,"Squire Bones",2,0,10,255,255,255),QNONE,101,Medal,L"Hollowmane's Spur"},
    {L"The Hornet Queen",L"A hornet nest the size of a cart hangs from the old tree in the orchard where I grow the town's fruit, and nobody's dared go in for a week. The fruit is rotting on the branch. Could you kill the Hornet Queen so we can pick it?",
     L"A giant nest",L"The queen is dead and the nest is coming down.",
     Slay,Nest,Anytime,Uncommon,Green|Myco|Grass,0,3,QF(RaceHornet,"Hornet Queen",1,2,20,255,210,90),QF(RaceHornet,"Nest Hornet",5,0,10,255,255,255),QNONE,0,Feather,L"Queen's Stinger"},
    {L"The Ember Matron",L"Out in the scrub where I gather firewood, glowing beetles crawl out of a cracked mound, each one bigger than the last, and the brush keeps catching fire. Please find the Ember Matron that's laying them and kill her.",
     L"A cracked mound",L"The ember matron is cold.",
     Slay,Nest,Anytime,Uncommon,0,0,4,QF(RaceFireBeetle,"Ember Matron",1,2,20,255,160,90),QF(RaceFireBeetle,"Matron's Brood",4,0,10,255,255,255),QNONE,71,Ember,L"Matron's Shell"},
    {L"Rimehide",L"An ogre with frost in his beard has dug in beside the frozen tarn and throws ice at anyone who comes to fish through it. My family lives on what I catch there. Please kill Rimehide so I can feed them.",
     L"An ice den by the tarn",L"Rimehide is dead and the tarn is open for fishing.",
     Slay,IceDen,Anytime,Common,Cold,0,3,QF(RaceOgre,"Rimehide",1,2,12,180,210,255),QNONE,QNONE,54,Icicle,L"Rimehide's Icicle"},
    {L"The Dune Colossus",L"A statue half buried in the ruin by the sand road stood up and walked twenty paces, and it only stops when someone's watching it. Another few nights and it'll be on the road itself. Could you destroy the Dune Colossus before then?",
     L"A sand-filled ruin",L"The colossus has fallen for good.",
     Slay,Ruin,Anytime,Rare,0,2,4,QF(RaceGolem,"Dune Colossus",1,3,13,230,200,140),QNONE,QNONE,91,Gear,L"Colossus Keystone"},
    {L"Grinning Tam",L"A jester has built a stage of stones in the meadow by my house. At night I hear laughing, and by morning someone's shoes are up on the roof, and last week it was my neighbour's child. Please put an end to Grinning Tam.",
     L"A stone stage",L"Grinning Tam has stopped grinning.",
     Slay,Ring,Night,Rare,0,1,4,QF(RaceJester,"Grinning Tam",1,3,10,255,200,230),QF(RaceImp,"Tam's Imp",3,0,10,255,255,255),QNONE,49,Star,L"Tam's Bell"},
    {L"The Moor Lady",L"After dark a woman in grey crosses the moor where I guide travellers, calling out a name nobody knows, and anyone who answers her loses the path. I've lost two travellers this month. Would you lay the Moor Lady to rest?",
     L"A clearing on the moor",L"The Moor Lady has stopped calling.",
     Slay,Moor,Night,Uncommon,0,0,4,QF(RaceSpectrino,"The Moor Lady",1,2,11,200,220,255),QNONE,QNONE,0,Moon,L"Moor Lady's Comb"},
    {L"The Chitin King",L"While I build the town's walls, insect warriors are building one of their own, walling up a mound with spit and stone, and their king has a shell like a polished shield. Please kill the Chitin King before that mound is finished.",
     L"A walled insect mound",L"The chitin king is dead and the mound is crumbling.",
     Slay,Nest,Anytime,Rare,Fen|Myco|Grass,1,4,QF(RaceInsectGuard,"Chitin King",1,3,13,150,200,120),QF(RaceInsectoid,"King's Guard",3,0,10,255,255,255),QNONE,71,ScaleCharm,L"Chitin Crown"},
    {L"The Sun-Eyed Warden",L"A hawk-headed figure guards the broken shrine in the dunes where I go to pray, and at noon its eyes blaze too bright to look at. It kills anyone who comes near. Could you destroy the Sun-Eyed Warden so we pilgrims can pray in peace?",
     L"A sun-shrine ruin",L"The warden's eyes are dark.",
     Slay,Ruin,Anytime,Legend,0,2,4,QF(RaceHorus,"Sun-Eyed Warden",1,4,11,255,230,150),QF(RaceSkeleton,"Shrine Bones",2,0,10,240,220,170),QNONE,87,Eye,L"Sun-Eye Gem"},
    {L"The Sandmaw",L"There's a ring of bones and a hollow in the sand where the old camel track runs, and the sand shifts whenever anything walks near it. I've already lost a camel there. Please kill the Sandmaw that lives underneath.",
     L"A bone-ringed hollow",L"The sandmaw has been dug out and left for the vultures.",
     Slay,SandPit,Anytime,Uncommon,0,0,4,QF(RaceSandHorror,"The Sandmaw",1,2,13,230,200,140),QNONE,QNONE,0,BoneCharm,L"Sandmaw Bone"},
    {L"Hollow Face",L"My little girl tied a ribbon in the grove, and now ribbons hang from every branch, and at night a face looks out from between them. She hasn't slept in days. Please kill the thing we call Hollow Face.",
     L"A ribboned grove",L"Hollow Face is gone. The ribbons are coming down.",
     Slay,Grove,Night,Common,Green|Dead|Fen,0,3,QF(RaceFrightener,"Hollow Face",1,2,13,200,200,220),QNONE,QNONE,0,SkullCharm,L"Hollow Face's Mask"},
    {L"Chief Hoarfang",L"White gnolls have pitched a camp of hides out on the snowfield where I hunt and painted the rocks round it red. Without their chief the rest would pack up and leave. Could you kill Hoarfang for us?",
     L"A camp in the snow",L"Chief Hoarfang is dead. The red paint will wash off by spring.",
     Slay,Camp,Anytime,Uncommon,Cold,0,4,QF(RacePolarGnoll,"Chief Hoarfang",1,2,12,230,240,255),QF(RacePolarGnoll,"Hoarfang Gnoll",3,0,10,255,255,255),QNONE,54,Fang,L"Hoarfang's Tooth"},
    {L"Silkpaw",L"A black panther hunts the long grass at the edge of my goat pasture, always just at the corner of your eye. Two goats are gone, and so is a hunter's bow. Please track down Silkpaw and kill it.",
     L"The long grass",L"Silkpaw is dead. Its coat has gone to the tanner.",
     Slay,Pasture,Anytime,Common,Grass|Green,0,3,QF(RacePanther,"Silkpaw",1,2,14,90,90,110),QNONE,QNONE,0,Claw,L"Silkpaw's Claw"},
    {L"Black Ormund",L"A black bull with a skull for a face walks my meadows at dusk. Fences break wherever it passes, and the milk sours in the pail. Would you kill Black Ormund so my dairy can recover?",
     L"Broken meadows",L"Black Ormund is dead. The milk is sweet again.",
     Slay,Pasture,Dusk,Uncommon,Green|Dead,0,3,QF(RaceSkullBull,"Black Ormund",1,2,15,70,60,60),QNONE,QNONE,54,Horn,L"Ormund's Horn"},
    // ---------------- swarms and infestations
    {L"Slimes in the Cellar Field",L"Green slimes have come up through the soft ground of my cellar field, more of them every morning, and I can't plant a thing. Could you kill every slime in the field so I can sow again?",
     L"The cellar field",L"The field is clear and the cellars are dry.",
     Clear,Pasture,Anytime,Common,Green|Fen,0,1,QNONE,QF(RaceGreenSlime,"Cellar Slime",9,0,10,255,255,255),QNONE,0,Token,L"Cellar Key Token"},
    {L"The Bat Cloud",L"Every dusk, just as I light the town's lamps, the bats pour out of a mound outside town in a black ribbon and snuff out my flames. Please clear out the bats in that mound so the streets can stay lit.",
     L"A bat-hollowed mound",L"The mound is empty and the evenings are quiet.",
     Clear,Barrow,Night,Common,0,0,2,QNONE,QF(RaceBat,"Mound Bat",9,0,10,255,255,255),QNONE,0,Feather,L"Bat-Wing Charm"},
    {L"Grain Thieves",L"Raccoons found my granary and brought every cousin they have, and this morning I found one asleep in my hat. At this rate there'll be no flour left. Could you chase off every last one of them?",
     L"The granary fields",L"The raccoons have moved on, the ones that could.",
     Clear,Pasture,Anytime,Common,Green|Grass,0,1,QNONE,QF(RaceRaccoon,"Grain Thief",8,0,10,255,255,255),QNONE,0,Token,L"Miller's Token"},
    {L"Hornets on the Hill Road",L"A hornet nest has split open over the hill road, and the hornets sting my mules until they bolt and spill their loads. Please kill the hornets so I can drive the road again.",
     L"A broken nest",L"The hill road is safe for mules.",
     Clear,Nest,Anytime,Common,Green|Myco|Grass,0,2,QNONE,QF(RaceHornet,"Hill Hornet",8,0,10,255,255,255),QNONE,0,Feather,L"Hornet Charm"},
    {L"The Mosquito Bloom",L"The fen where I fish at night has bred a cloud of biters so thick it dims my lantern. I can't work through it. Would you kill the swarm for me?",
     L"A steaming bog",L"The cloud has thinned. Somebody burnt a great deal of tansy.",
     Clear,Bog,Anytime,Common,Fen,0,2,QNONE,QF(RaceMosquito,"Fen Biter",10,0,10,255,255,255),QNONE,0,BogAmber,L"Fen Amber"},
    {L"Goblin Warband",L"When I gather wood near the goblins' camp of stolen tents, I can hear them arguing about whose turn it is to raid us. Please break up that warband before they agree on it.",
     L"A goblin camp",L"The warband has broken. Their tents are going back to their owners.",
     Clear,Camp,Anytime,Common,0,0,3,QF(RaceGoblinMale,"Warband Boss",1,1,11,255,255,255),QF(RaceGoblinMale,"Goblin Raider",5,0,10,255,255,255),QNONE,0,Token,L"Goblin Tally-Stick"},
    {L"The Skeleton Rising",L"The door of the old crypt I tend has been pushed open from the inside, and fleshless footprints lead out into the wheat. Could you put the dead back down where they belong?",
     L"An opened crypt",L"The dead are back where they belong.",
     Clear,Crypt,Night,Common,Dead|Green,0,3,QNONE,QF(RaceSkeleton,"Risen Bones",7,0,10,255,255,255),QNONE,0,BoneCharm,L"Grave-Bell Charm"},
    {L"The Walking Field",L"I hired those farmhands once, and now, in the dead field past the hedges, they stand up at night and hoe at nothing. Please lay every one of them to rest.",
     L"A dead field",L"The field is still. The priest has said the words.",
     Clear,Pasture,Night,Common,Dead,0,3,QNONE,QF(RaceZombie,"Field Walker",7,0,10,255,255,255),QNONE,0,SkullCharm,L"Field Hand's Charm"},
    {L"Spitter Brood",L"Spitters have bred in the warm bog behind my washing lines, and the town's sheets are coming back to me full of holes. Please kill the brood before I lose my customers.",
     L"A warm bog",L"The brood is gone. The washing is whole.",
     Clear,Bog,Anytime,Common,Fen|Grass,0,3,QNONE,QF(RaceSpitter,"Bog Spitter",6,0,10,255,255,255),QNONE,0,BogAmber,L"Spitter Gland Charm"},
    {L"Beetle Plague",L"Bark beetles have stripped the birches on the slope white, and none of us woodcutters will go near them now. Could you kill the beetles so we can get back to work?",
     L"A stripped wood",L"The beetles are dead and the woodcutters are back.",
     Clear,Grove,Anytime,Common,Green|Myco,0,2,QNONE,QF(RaceBarkBeetle,"Bark Beetle",8,0,10,255,255,255),QNONE,0,Leaf,L"Birch Leaf Brooch"},
    {L"Fire Beetle Swarm",L"A pit has opened in the sand of the scrub where I graze my goats, and fire beetles crawl out of it, scorching everything. Please kill the swarm before the fire spreads to town.",
     L"A scorched pit",L"The swarm is spent and the pit is smoking only a little.",
     Clear,SandPit,Anytime,Common,0,0,3,QNONE,QF(RaceFireBeetle,"Pit Beetle",8,0,10,255,255,255),QNONE,0,Ember,L"Beetle-Coal Charm"},
    {L"Imp Infestation",L"Imps have moved into the old ruin by the cart road and pelt us with its stones as we drive past, and one cracked my wheel. Would you drive the imps out?",
     L"An imp-haunted ruin",L"The imps have been thrown out, the long way.",
     Clear,Ruin,Night,Uncommon,0,1,4,QNONE,QF(RaceImp,"Ruin Imp",7,0,10,255,255,255),QNONE,0,Ember,L"Imp-Horn Charm"},
    {L"The Gnobold Diggers",L"My turnips keep going missing, and I've seen gnobolds coming out of a timber-framed hole in the hillside with full sacks. Please drive those gnobolds out.",
     L"A new mine adit",L"The gnobolds have been driven off and the adit is boarded up.",
     Clear,Adit,Anytime,Common,0,0,3,QNONE,QF(RaceGnobold,"Gnobold Digger",7,0,10,255,255,255),QNONE,0,KeyCharm,L"Gnobold Lamp-Key"},
    {L"The Rockslide",L"Rocklings have rolled down from the scree and settled among the ruins where I keep my sheep, like a grey herd of their own, and they bite. Could you drive them back up the scree?",
     L"A scree ruin",L"The rocklings are scattered back up the scree.",
     Clear,Ruin,Anytime,Common,0,0,3,QNONE,QF(RaceRockling,"Scree Rockling",7,0,10,255,255,255),QNONE,0,Rune,L"Scree Pebble Charm"},
    {L"Midge Clouds on the Mere",L"Glowing midges hang over the mere in clouds so thick we fishers paddle home blind. Please kill the midges so we can see the shore again.",
     L"A glowing bog",L"The clouds have thinned and the mere is dark at night again.",
     Clear,Bog,Night,Common,Fen|Myco,0,3,QNONE,QF(RaceMidge,"Mere Midge",10,0,10,255,255,255),QNONE,0,Star,L"Midge-Light Charm"},
    {L"The Crab Rush",L"Crabs have come up the beach in a red tide and won't go back down, and I can't reach the boats I'm meant to be mending. Could you clear the crabs off the beach?",
     L"A crab-covered beach",L"The beach is clear.",
     Clear,Wreck,Anytime,Common,Coast,0,2,QNONE,QF(RaceCrab,"Beach Crab",9,0,10,255,255,255),QNONE,0,Shell,L"Red Shell Charm"},
    {L"The Onion Riot",L"The onions in my far patch have stood up and marched out into the lane, and they are not happy about it. Please pull every last one of them.",
     L"The onion patch",L"The onions have been pulled.",
     Clear,Pasture,Anytime,Common,Green|Grass,0,1,QNONE,QF(RaceOnionling,"Angry Onion",9,0,10,255,255,255),QNONE,0,Leaf,L"Onion Skin Charm"},
    {L"The Radish Revolt",L"My radish rows have pulled themselves out of the ground and are chasing my scarecrow round the field. Please put the radishes down before they come for me!",
     L"The radish rows",L"The revolt has been put down and pickled.",
     Clear,Pasture,Anytime,Common,Green,0,1,QNONE,QF(RaceRadishCreature,"Rebel Radish",9,0,10,255,255,255),QNONE,0,Leaf,L"Radish Leaf Charm"},
    {L"Wolves in the Fold",L"A wolf pack has learned the way into my sheepfold and comes back for more every night. Would you kill the pack before my whole flock is gone?",
     L"The sheep fold",L"The pack will not come back. The shepherd is mending the gate.",
     Clear,Pasture,Night,Common,Green|Cold|Grass,0,3,QNONE,QF(RaceWolf,"Fold Wolf",6,0,10,255,255,255),QNONE,0,Fang,L"Shepherd's Wolf-Tooth"},
    {L"The Insectoid Hive",L"A hive of spit mortar has grown out of the reed bank, and its walkers keep carrying off my fence posts to build it bigger. Could you kill the hive's walkers so my fences stay up?",
     L"A reed-bank hive",L"The hive is empty.",
     Clear,Nest,Anytime,Uncommon,Fen|Myco,1,4,QNONE,QF(RaceInsectoid,"Hive Walker",7,0,10,255,255,255),QNONE,0,ScaleCharm,L"Hive Shell Charm"},
    {L"Frogmen at the Ford",L"Frogmen have taken over the ford where I drive my carts across and want a toll in fish, and they've speared two carts already. Please drive them off the ford.",
     L"The ford bog",L"The ford is free.",
     Clear,Bog,Anytime,Common,Fen,0,3,QNONE,QF(RaceFrogmanMale,"Ford Frogman",6,0,10,255,255,255),QNONE,0,BogAmber,L"Ford Toll Token"},
    {L"Lizardman Raiders",L"Lizardmen have made a camp of reed shelters past the reeds and keep raiding my farm for salt. Would you drive the raiders out of their camp?",
     L"A reed camp",L"The raiders are gone. The salt is back in the barrels.",
     Clear,Camp,Anytime,Common,Fen|Hot|Grass,0,4,QF(RaceLizardmanMale,"Raid Leader",1,1,11,255,255,255),QF(RaceLizardmanMale,"Lizard Raider",5,0,10,255,255,255),QNONE,0,ScaleCharm,L"Salt-Raider's Scale"},
    {L"Orc Hunting Party",L"Orcs have pitched camp in the hills and hunt anything that moves, and yesterday, while I carried the post, that was me. Please drive the orcs out of the hills.",
     L"An orc camp",L"The hunting party has been hunted.",
     Clear,Camp,Anytime,Uncommon,0,1,4,QF(RaceOrcMale,"Hunt Leader",1,1,11,255,255,255),QF(RaceOrcMale,"Orc Hunter",5,0,10,255,255,255),QNONE,54,Fang,L"Orc Hunter's Tusk"},
    {L"The Undead Patrol",L"Every night a column of the dead marches round the old ruin next to my house as if it were still a fort, and I can hear their feet through my walls. Could you put the patrol to rest?",
     L"A fort ruin",L"The patrol has been relieved of duty.",
     Clear,Ruin,Night,Uncommon,Dead,0,4,QNONE,QF(RaceUndeadMale,"Dead Sentry",6,0,10,255,255,255),QNONE,0,Medal,L"Old Fort Medal"},
    {L"Snowbound Gnolls",L"A gnoll band snowed in on the trapping grounds is eating its way through our food caches. If they empty them, we go hungry all winter. Please drive the gnolls off before then.",
     L"A snowbound camp",L"The caches are safe again.",
     Clear,Camp,Anytime,Common,Cold,0,4,QNONE,QF(RacePolarGnoll,"Snow Gnoll",6,0,10,255,255,255),QNONE,0,Fang,L"Trapper's Token"},
    {L"The Runner Stampede",L"My flock of desert runners has gone wild and charges anything on two legs. Please bring them down before someone gets badly hurt.",
     L"Trampled scrub",L"The stampede has been broken up.",
     Clear,Pasture,Anytime,Common,Hot,0,3,QNONE,QF(RaceDesertRunner,"Wild Runner",9,0,10,255,255,255),QNONE,0,Feather,L"Runner Plume"},
    {L"The Plains Stampede",L"A storm spooked the plains runners, and now they're tearing through my fields in one great herd. Could you break up the herd before my crop is flattened?",
     L"Torn fields",L"The herd has scattered and the fields can be resown.",
     Clear,Pasture,Anytime,Common,Green|Grass,0,2,QNONE,QF(RacePlainRunner,"Spooked Runner",9,0,10,255,255,255),QNONE,0,Feather,L"Plains Plume"},
    {L"The Spore Swarm",L"Walking caps have come out of the giant ring beside my barley and are stamping the whole crop flat. Please kill the walking caps before there's nothing left.",
     L"A ring of giant caps",L"The caps are trampled and the barley stands again.",
     Clear,SporeRing,Anytime,Common,Myco,0,3,QNONE,QF(RacePlantCreature,"Walking Cap",8,0,10,230,190,150),QNONE,0,SporeCharm,L"Cap-Spore Charm"},
    {L"The Biter Burrows",L"Biters have dug burrows all through the common where I keep my ponies, and my best one broke a leg in a hole. Would you kill the biters before I lose another?",
     L"A burrowed common",L"The burrows are empty and being filled in.",
     Clear,Pasture,Anytime,Common,0,0,3,QNONE,QF(RaceBiter,"Burrow Biter",7,0,10,255,255,255),QNONE,0,Fang,L"Biter Tooth Charm"},
    {L"The Mole Upheaval",L"Moles have turned the town green I look after into a field of hills, and they're getting bolder by the day. Please drive the moles off.",
     L"An upturned green",L"The moles have gone deeper.",
     Clear,Pasture,Anytime,Common,Green,0,1,QNONE,QF(RaceMole,"Bold Mole",8,0,10,255,255,255),QNONE,0,Claw,L"Mole Claw Charm"},
    {L"Monkey Mischief",L"Monkeys have moved into the grove beside my house and steal hats, pans and once my baby, who was returned. Could you chase them out of the grove?",
     L"A monkey grove",L"The monkeys have left. The hats are still missing.",
     Clear,Grove,Anytime,Common,Grass|Hot,0,3,QNONE,QF(RaceMonkey,"Thief Monkey",8,0,10,255,255,255),QNONE,0,Token,L"Monkey's Prize Button"},
    {L"The Devourer Bloom",L"Fleshy flowers have opened along the edge of the bog where I keep my ducks, and they snap shut on them. Please cut the devourers down.",
     L"A blooming bog",L"The bloom is cut down and burnt.",
     Clear,Bog,Anytime,Uncommon,Fen|Myco,1,4,QNONE,QF(RaceDevourer,"Bog Devourer",5,0,10,255,255,255),QNONE,0,Leaf,L"Devourer Petal"},
    {L"The Spike Thicket",L"A thicket of spiked creatures has rolled into the grove I walk through to market, and it won't let anyone pass. Would you clear the thicket for me?",
     L"A spiked grove",L"The thicket is cleared.",
     Clear,Grove,Anytime,Uncommon,0,1,4,QNONE,QF(RaceSpikeCreature,"Spike Roller",6,0,10,255,255,255),QNONE,0,Claw,L"Thicket Spine"},
    // ---------------- captives
    {L"Taken from the Mill",L"Bandits came to my mill in the night and took my son, Tobin, for a ransom I can never pay, and they pinned the note to my wheel. Please go to their camp and bring Tobin home to me.",
     L"A bandit camp",L"The miller's son is home and has eaten three dinners.",
     Captive,Camp,Anytime,Common,0,0,3,QF(RaceBandit,"Gutter Jack",1,1,11,255,255,255),QF(RaceBandit,"Jack's Bandit",3,0,10,255,255,255),QF(RaceHumanMale,"Tobin",1,0,9,255,255,255),0,Token,L"Mill-Wheel Token"},
    {L"The Shepherd's Girl",L"Gnolls drove half my sheep off to their camp, and my daughter Ewa went after them on her own, and now they've caught her too. Please go to the camp and bring Ewa home.",
     L"A gnoll camp",L"The shepherd's girl is home, with four sheep she would not leave behind.",
     Captive,Camp,Anytime,Common,0,0,3,QF(RaceGnoll,"Flock-Taker",1,1,11,255,255,255),QF(RaceGnoll,"Camp Gnoll",3,0,10,255,255,255),QF(RaceHumanFemale,"Ewa",1,0,8,255,255,255),0,Feather,L"Shepherd's Crook Pin"},
    {L"The Blacksmith's Apprentice",L"My apprentice Brin went to sell nails in the next village and never got there, and now a goblin's been seen wearing his apron. The goblins have him. Could you find Brin and bring him back to the forge?",
     L"A goblin ruin",L"The apprentice is back at the bellows and will not stop talking about it.",
     Captive,Ruin,Anytime,Common,0,0,3,QF(RaceGoblinMale,"Apron Thief",1,1,11,255,255,255),QF(RaceGoblinMale,"Ruin Goblin",3,0,10,255,255,255),QF(RaceDwarfMale,"Brin",1,0,10,255,255,255),0,IronRing,L"Apprentice's Nail Ring"},
    {L"Carried Off by a Troll",L"A troll carried my husband, Ned the cooper, off over its shoulder like a barrel, and he was still shouting directions at it when they went out of sight. Please go to the troll's mound and bring Cooper Ned home.",
     L"A troll's mound",L"The cooper is home. He says the troll was bad company.",
     Captive,Barrow,Anytime,Uncommon,Green|Fen|Cold,1,4,QF(RaceTroll,"Barrel-Back",1,2,12,150,170,120),QNONE,QF(RaceHumanMale,"Cooper Ned",1,0,10,255,255,255),54,Token,L"Cooper's Hoop"},
    {L"The Missing Herbalist",L"Our herbalist Ivy went out for bog myrtle, and lizardmen marched her off to their camp in the reeds. Without her I can't treat anyone in the sick room. Please bring Ivy home.",
     L"A reed camp",L"The herbalist is home, with a basket of myrtle she collected on the way.",
     Captive,Bog,Anytime,Common,Fen,0,3,QF(RaceLizardmanMale,"Reed Captain",1,1,11,255,255,255),QF(RaceLizardmanMale,"Reed Guard",3,0,10,255,255,255),QF(RaceElfFemale,"Ivy",1,0,10,255,255,255),0,Leaf,L"Herbalist's Sprig"},
    {L"Prisoner of the Orcs",L"Orcs ambushed our post rider on the road and are holding him at their camp until he tells them where the post goes. Would you bring the Post Rider home before he does?",
     L"An orc camp",L"The post rider is home. The post will be late.",
     Captive,Camp,Anytime,Uncommon,0,1,4,QF(RaceOrcMale,"Orc Gaoler",1,2,11,255,255,255),QF(RaceOrcMale,"Orc Guard",3,0,10,255,255,255),QF(RaceHumanMale,"Post Rider",1,0,10,255,255,255),0,Medal,L"Post Rider's Badge"},
    {L"The Cage in the Frost",L"My partner, a dwarf prospector, was caught by white gnolls, and they've locked him in a cage of ice until he gives up his maps. He won't last long in that cold. Please free the Prospector and bring him home.",
     L"A snowbound camp",L"The prospector is home and has already sold the maps.",
     Captive,IceDen,Anytime,Uncommon,Cold,0,4,QF(RacePolarGnoll,"Ice Warden",1,1,11,255,255,255),QF(RacePolarGnoll,"Frost Guard",3,0,10,255,255,255),QF(RaceDwarfMale,"Prospector",1,0,10,255,255,255),0,Icicle,L"Prospector's Ice Pick"},
    {L"Sold to the Sand Raiders",L"Raiders in the dunes are holding Hela, our caravan's cook, and asking for her weight in salt, and nobody here has that much. Could you go to their pit and bring Cook Hela home?",
     L"A raiders' pit",L"The cook is home. Supper was early.",
     Captive,SandPit,Anytime,Uncommon,0,0,4,QF(RaceBandit,"Dune Raider",1,1,11,240,220,170),QF(RaceNomadMale,"Sand Raider",3,0,10,255,255,255),QF(RaceNomadFemale,"Cook Hela",1,0,10,255,255,255),0,SandGlass,L"Caravan Spoon"},
    {L"The Witch's Guest",L"My tavern's minstrel, an elf named Lio, went to play at the thorn grove, and the witch who lives there has decided to keep him. Please go to the grove and bring Minstrel Lio home.",
     L"A thorn grove",L"The minstrel is home and writing a song about it.",
     Captive,Grove,Anytime,Rare,Green|Fen|Myco,1,4,QF(RaceWitch,"Mother Bramble",1,2,10,190,220,170),QF(RaceImp,"Bramble Imp",2,0,10,170,230,150),QF(RaceElfMale,"Minstrel Lio",1,0,10,255,255,255),87,Leaf,L"Minstrel's Thorn"},
    {L"Tangled in the Ring",L"My sister Pim forages for the town, and she wandered into the new ring of giant caps and hasn't come out. I can hear her calling, but the caps close on anyone who goes in after her. Please bring Forager Pim home.",
     L"A ring of giant caps",L"The forager is home. She has a cough and a basket of caps.",
     Captive,SporeRing,Anytime,Common,Myco,0,3,QNONE,QF(RacePlantCreature,"Ring Cap",4,0,10,230,190,150),QF(RaceGoblinFemale,"Forager Pim",1,0,10,255,255,255),0,SporeCharm,L"Forager's Cap Pin"},
    {L"The Captured Guard",L"One of my guardsmen, Hollis, chased a bandit into the copse and never came back, and now they've stuck his helmet on a pole to show they have him. Would you go to their stockade and bring Guard Hollis home?",
     L"A bandit stockade",L"The guard is back on duty, without the helmet.",
     Captive,Camp,Night,Common,0,0,4,QF(RaceBandit,"Stockade Boss",1,1,11,255,255,255),QF(RaceBandit,"Night Bandit",3,0,10,255,255,255),QF(RaceHumanMale,"Guard Hollis",1,0,10,255,255,255),0,Medal,L"Guard's Buckle"},
    {L"The Dug-In Ogre's Hostage",L"An ogre dug in under an old mound and dragged my wife Marta down with it, and I can hear her down there telling it what to do. Please go to the mound and bring Marta home before she runs out of patience.",
     L"An ogre's mound",L"The baker's wife is home and the ogre would have wanted it that way.",
     Captive,Barrow,Anytime,Uncommon,Green|Grass,0,3,QF(RaceOgre,"Mound Ogre",1,2,11,190,170,120),QNONE,QF(RaceHumanFemale,"Marta",1,0,10,255,255,255),54,Token,L"Baker's Ladle"},
    // ---------------- escorts
    {L"Broken Axle on the Downs",L"My master, a spice merchant, broke an axle out on the downs, and gnolls have been circling his wagon since noon while I ran here for help. Please see Merchant Sorel safely to town.",
     L"A broken-down wagon",L"The spice merchant is safe in town, and the gnolls missed their supper.",
     Escort,Wagon,Anytime,Common,0,0,4,QNONE,QF(RaceGnoll,"Wagon Gnoll",4,0,10,255,255,255),QF(RaceHumanMale,"Merchant Sorel",1,0,10,255,255,255),0,Medal,L"Spice Merchant's Seal"},
    {L"The Salt Cart",L"My carter lost his ox in the scrub with a whole load of my salt, and lizardmen are closing in. He's sitting on the salt and won't budge. Could you see Carter Bey and his salt safely to town?",
     L"A stranded salt cart",L"The salt is in town and the carter is looking for a new ox.",
     Escort,Wagon,Anytime,Common,Hot|Grass,0,4,QNONE,QF(RaceLizardmanMale,"Salt Robber",4,0,10,255,255,255),QF(RaceNomadMale,"Carter Bey",1,0,10,255,255,255),0,SandGlass,L"Salt-Carter's Cup"},
    {L"The Bride's Dowry",L"I'm getting married! My bride's family is waiting by their cart with her dowry chest, and they've spotted bandits on the ridge. Please see Bride Anwen and the chest safely to town.",
     L"A waiting cart",L"The dowry arrived and so did the bride.",
     Escort,Wagon,Anytime,Uncommon,Green|Grass,0,4,QNONE,QF(RaceBandit,"Ridge Bandit",4,1,10,255,255,255),QF(RaceHumanFemale,"Bride Anwen",1,0,10,255,255,255),0,Locket,L"Dowry Locket"},
    {L"The Lantern-Maker's Load",L"My lantern maker's cart is stuck at the crossing as night falls, and the bats there go for anything that glows. Would you see Lampwright Tik and his lanterns safely to town?",
     L"A stuck cart",L"The lanterns are hung in the square. Nobody broke one.",
     Escort,Wagon,Night,Common,0,0,4,QNONE,QF(RaceBat,"Lantern Bat",5,0,10,255,255,255),QF(RaceGoblinMale,"Lampwright Tik",1,0,10,255,255,255),0,Star,L"Lantern-Maker's Glass"},
    {L"Pilgrim at the Old Stones",L"A pilgrim staying at my inn went to pray at the old stones, and after what she saw out there she won't walk back alone. Please walk Pilgrim Ada back to town.",
     L"A ring of standing stones",L"The pilgrim is resting at the inn.",
     Escort,Ring,Anytime,Uncommon,Dead|Green,0,4,QNONE,QF(RaceUndeadMale,"Stone Walker",4,0,10,255,255,255),QF(RaceHumanFemale,"Pilgrim Ada",1,0,10,255,255,255),0,Rune,L"Pilgrim's Stone"},
    {L"The Fishwife's Barrow",L"My mother Bet sells fish, and her barrow has lost a wheel on the shore path while the crabs come up for her catch. Could you see Fishwife Bet and her catch safely to town?",
     L"An upturned barrow",L"The fish reached the market, most of them.",
     Escort,Wagon,Anytime,Common,Coast,0,3,QNONE,QF(RaceCrab,"Shore Crab",4,0,10,255,255,255),QF(RaceHumanFemale,"Fishwife Bet",1,0,10,255,255,255),0,Shell,L"Fishwife's Shell"},
    // ---------------- lost
    {L"Lost in the Bluebells",L"My little boy Pim chased a butterfly into the grove at noon and hasn't come out, and I've heard wolves in there. Please find Little Pim and bring him home to me.",
     L"A grove in bloom",L"The boy is home and in a great deal of trouble.",
     Lost,Grove,Anytime,Common,Green,0,2,QNONE,QF(RaceWolf,"Grove Wolf",3,0,10,255,255,255),QF(RaceHumanMale,"Little Pim",1,-9,7,255,255,255),0,Leaf,L"Bluebell Brooch"},
    {L"The Hound Who Didn't Come Home",L"My old dog Patch chased a biter out onto the common and never came back for his supper, and the common is riddled with biter burrows. Would you find Patch and bring him home?",
     L"A burrowed common",L"Patch is home, muddy and very pleased with himself.",
     Lost,Pasture,Anytime,Common,Green|Grass,0,2,QNONE,QF(RaceBiter,"Burrow Biter",3,0,10,255,255,255),QF(RaceCollie,"Patch",1,-9,10,255,255,255),0,Token,L"Patch's Collar Tag"},
    {L"Lost in the Spore Woods",L"My daughter Wren went to pick caps and the spore mist rolled in behind her. They found her basket at the edge of the ring, and nobody has seen her since. Please find Wren and bring her home.",
     L"A ring of giant caps",L"The girl is home and coughing, and her mother is crying.",
     Lost,SporeRing,Anytime,Common,Myco,0,3,QNONE,QF(RacePlantCreature,"Mist Cap",3,0,10,230,190,150),QF(RaceHumanFemale,"Wren",1,-9,7,255,255,255),0,SporeCharm,L"Wren's Basket Charm"},
    {L"Snowblind",L"My husband Holt went out to his traps before the storm and never came back, and his snowshoes were found by the drifts where the wolves hunt. Please find Trapper Holt and bring him home.",
     L"Deep drifts",L"The trapper is home with frostbitten ears and a story.",
     Lost,IceDen,Anytime,Uncommon,Cold,0,4,QNONE,QF(RaceWolf,"Snow Wolf",3,0,10,235,240,250),QF(RaceDwarfMale,"Trapper Holt",1,0,10,255,255,255),0,Icicle,L"Trapper's Snow-Charm"},
    {L"Lost in the Dunes",L"One of the boys in my caravan fell behind in a sandstorm. We heard him calling for an hour and never found him, and something hunts in those dunes. Could you find the Caravan Boy and bring him home?",
     L"The open dunes",L"The boy is home, sunburnt and very thirsty.",
     Lost,SandPit,Anytime,Uncommon,Hot,0,4,QNONE,QF(RaceSandHorror,"Dune Lurker",2,0,10,255,255,255),QF(RaceNomadMale,"Caravan Boy",1,-9,7,255,255,255),0,SandGlass,L"Caravan Boy's Bead"},
    {L"The Goat Who Climbed Too Far",L"My prize goat has climbed into the ruins up on the crag and won't come down, and the imps up there won't let me fetch it. The fair is next week! Please find the Prize Goat and bring it home.",
     L"A crag ruin",L"The goat is home. The imps have learned about goats.",
     Lost,Ruin,Anytime,Common,0,0,3,QNONE,QF(RaceImp,"Crag Imp",3,0,10,255,255,255),QF(RaceAlpaca,"Prize Goat",1,-9,9,255,255,255),0,Horn,L"Prize Ribbon"},
    {L"The Lost Lamplighter",L"My father, the old lamplighter, walked out to light the road lamps and wandered off the road in the dark. He still isn't back, and the bats are out. Would you find the Lamplighter and bring him home?",
     L"A dark meadow",L"The lamplighter is home. The lamps are lit.",
     Lost,Pasture,Night,Common,0,0,3,QNONE,QF(RaceBat,"Dusk Bat",3,0,10,255,255,255),QF(RaceOldMan,"Lamplighter",1,-9,10,255,255,255),0,Star,L"Lamplighter's Wick"},
    // ---------------- stolen things
    {L"The Stolen Music Box",L"A thief took my music box, the one that plays my wedding song, and now I can hear it playing in the thieves' camp. Please take my box back from Lightfinger Ned.",
     L"A thief's camp",L"The widow has her music box back.",
     Recover,Camp,Anytime,Common,0,0,3,QF(RaceBandit,"Lightfinger Ned",1,1,11,255,255,255),QF(RaceBandit,"Ned's Lookout",2,0,10,255,255,255),QNONE,0,Locket,L"Widow's Locket"},
    {L"The Chapel Bell",L"Goblins stole our chapel bell and are using it as a cooking pot in the ruins, so I've nothing to ring of a morning. Could you take the bell back from the Bell Thief?",
     L"A goblin ruin",L"The bell is back in the chapel and only smells a little of soup.",
     Recover,Ruin,Anytime,Common,0,0,3,QF(RaceGoblinMale,"Bell Thief",1,1,11,255,255,255),QF(RaceGoblinMale,"Pot Goblin",3,0,10,255,255,255),QNONE,0,Medal,L"Chapel Bell Medal"},
    {L"The Magpie King",L"A crow as big as a goose snatched my wedding ring off the windowsill, and half the street's rings with it, and its nest glitters from the next field. Please get the rings back from the Magpie King.",
     L"A glittering nest",L"The rings are back on their windowsills.",
     Recover,Nest,Anytime,Common,0,0,3,QF(RaceCrow,"Magpie King",1,1,18,60,60,80),QF(RaceCrow,"Thief Crow",3,0,10,255,255,255),QNONE,0,Feather,L"Magpie King's Feather"},
    {L"The Smugglers' Hole",L"Smugglers have dug a store into the sea bank and sealed it with a door, and the town's stolen cargo is inside. My excise men get turned away at knifepoint. Would you take the cargo back from the Smuggler Chief?",
     L"A smugglers' hole",L"The smugglers are gone. The excise men are very pleased with themselves.",
     Recover,Barrow,Night,Uncommon,Coast,0,4,QF(RaceBandit,"Smuggler Chief",1,2,11,255,255,255),QF(RaceBandit,"Smuggler",3,0,10,255,255,255),QNONE,96,KeyCharm,L"Smuggler's Key"},
    {L"The Mayor's Seal",L"Imps broke into the town hall and flew off with my mayor's seal, and now forged notices are turning up on every door. Please get the seal back from the Seal Imp before the whole town is ordered about by imps.",
     L"An imp ruin",L"The seal is back. The forged notices were very funny.",
     Recover,Ruin,Night,Uncommon,0,0,4,QF(RaceImp,"Seal Imp",1,1,13,255,170,170),QF(RaceImp,"Forger Imp",3,0,10,255,255,255),QNONE,0,Medal,L"Mayor's Medal"},
    {L"The Rustlers",L"Rustlers drove my best herd into a stockade in the hills and are burning new brands over mine. Could you take my cattle back from the Rustler Boss?",
     L"A rustlers' stockade",L"The cattle are home with their old brands.",
     Recover,Camp,Anytime,Common,Green|Grass,0,4,QF(RaceBandit,"Rustler Boss",1,1,11,255,255,255),QF(RaceBandit,"Rustler",3,0,10,255,255,255),QNONE,0,Horn,L"Branding-Iron Charm"},
    {L"The Gnobold Hoard",L"Gnobolds dug into the old mine and came out with the town's poor box, which I'm meant to keep safe. They're very proud of it, and the poor are not. Please take the poor box back from the Hoard Keeper.",
     L"A mine adit",L"The poor box is back, a little lighter.",
     Recover,Adit,Anytime,Common,0,0,3,QF(RaceGnobold,"Hoard Keeper",1,1,12,255,220,140),QF(RaceGnobold,"Hoard Digger",3,0,10,255,255,255),QNONE,0,KeyCharm,L"Poor-Box Key"},
    // ---------------- things to break
    {L"The Sunk Barge",L"My grain barge sank in the shallows, and now its crates are washing up and the crabs are getting to them first. Please break the crates open and save what grain you can.",
     L"A wrecked barge",L"The crates have been broken open and the grain saved.",
     Salvage,Wreck,Anytime,Common,Coast,0,3,QNONE,QF(RaceCrab,"Wreck Crab",3,0,10,255,255,255),QF(RaceVase,"Sodden Crate",4,0,12,150,110,70),0,Shell,L"Barge-Captain's Shell"},
    {L"The Cockatrice Clutch",L"A giant runner has laid a clutch of eggs in a nest of thorns, and in all my long years I've seen what hatches from eggs like those. It won't be a bird. Would you break every egg before they hatch?",
     L"A nest of thorns",L"The clutch is broken. Nobody will say what was inside.",
     Salvage,Nest,Anytime,Uncommon,Grass|Hot|Green,0,4,QF(RaceDesertRunner,"Thorn Hen",1,2,16,170,120,100),QNONE,QF(RaceEgg,"Thorn Egg",4,0,13,200,190,160),0,Feather,L"Thorn Hen's Plume"},
    {L"Spore Pods Under the Mill",L"Spore pods are swelling in the cap ring by my mill race, and when they burst my flour turns grey. Please burst every pod before they ripen.",
     L"A ring of giant caps",L"The pods are burst and burnt.",
     Salvage,SporeRing,Anytime,Common,Myco,0,3,QNONE,QF(RacePlantCreature,"Pod Keeper",3,0,10,230,190,150),QF(RaceVase,"Spore Pod",5,0,12,190,200,120),0,SporeCharm,L"Burst Pod Charm"},
    {L"Nests on the Orchard",L"Hornets have hung their nests all through the old orchard I keep, and the apples are rotting on the branch. Could you knock every nest down so I can bring the harvest in?",
     L"A nested orchard",L"The nests are down and the apples are being picked.",
     Salvage,Grove,Anytime,Common,Green|Myco,0,2,QNONE,QF(RaceHornet,"Orchard Hornet",3,0,10,255,255,255),QF(RaceVase,"Hornet Nest",4,0,13,220,190,110),0,Leaf,L"Apple-Blossom Brooch"},
    {L"The Cursed Idols",L"Someone has set little stone idols round the old ruin by my pasture, all facing town, and the milk sours all the way to the square. Please smash every idol.",
     L"A ruin of idols",L"The idols are broken. The milk is fresh.",
     Salvage,Ruin,Night,Uncommon,0,0,4,QNONE,QF(RaceImp,"Idol Keeper",3,0,10,255,255,255),QF(RaceVase,"Cursed Idol",4,0,12,120,110,130),0,SkullCharm,L"Idol-Shard Charm"},
    {L"The Rotten Eggs",L"A crocodile has laid her clutch on the ford bank by my ferry, and once those hatch nobody will ever cross again. Would you break every egg in the clutch?",
     L"The ford bank",L"The clutch is gone. The ferrymen are not sorry.",
     Salvage,Bog,Anytime,Common,Fen,0,3,QF(RaceCrocodile,"Clutch Mother",1,1,14,110,130,90),QNONE,QF(RaceEgg,"Croc Egg",4,0,11,210,210,180),0,ScaleCharm,L"Ferryman's Scale"},
    // ---------------- cleansings
    {L"The Weeping Shrine",L"The wayside shrine I tend has started weeping a purple water that kills the grass, and pale shapes kneel round it at night. Please drive the shades away from it.",
     L"A corrupted shrine",L"The shrine is dry. Someone has left flowers.",
     Cleanse,Shrine,Night,Common,0,0,3,QNONE,QF(RaceFrightener,"Kneeling Shade",4,0,10,200,180,230),QNONE,0,Moon,L"Shrine Bead"},
    {L"The Blight Stone",L"A black stone has been raised out in the dead fields beside my farm, and the dead walk in circles round it. Could you put down the dead that circle it?",
     L"A blighted shrine",L"The blight stone has gone grey and quiet.",
     Cleanse,Shrine,Anytime,Common,Dead,0,4,QNONE,QF(RaceZombie,"Blight Walker",5,0,10,180,200,150),QNONE,0,Rune,L"Blight-Stone Chip"},
    {L"The Ember Altar",L"The old altar I tend caught fire on its own and won't go out, and fire beetles crowd round it like it's their hearth. Please kill the beetles so the altar can cool.",
     L"A burning altar",L"The altar is cold again.",
     Cleanse,Shrine,Anytime,Uncommon,Hot|Grass|Dead,0,4,QNONE,QF(RaceFireBeetle,"Altar Beetle",5,0,10,255,255,255),QNONE,0,Ember,L"Altar Coal"},
    {L"The Fairy Ring",L"A ring of caps has sprung up round the old shrine stone I look after, and its glow has turned a sickly wrong colour. Would you kill the sour caps round the stone?",
     L"A sour cap ring",L"The ring glows its own colour again.",
     Cleanse,SporeRing,Night,Common,Myco,0,3,QNONE,QF(RacePlantCreature,"Sour Cap",5,0,10,200,150,200),QNONE,0,SporeCharm,L"Ring-Glow Charm"},
    {L"The Frost Shrine",L"The frost shrine I guide pilgrims to has frozen solid, and its keepers of packed snow have turned on us. Please break the keepers so the pilgrims can come back.",
     L"A frozen shrine",L"The frost shrine is clear and the pilgrims are back.",
     Cleanse,Shrine,Anytime,Uncommon,Cold,1,4,QNONE,QF(RaceSnowGolem,"Shrine Keeper",2,0,10,255,255,255),QNONE,0,Icicle,L"Frost-Shrine Drop"},
    {L"The Fouled Spring",L"The spring under the old stones where I draw our water has gone foul, and slimes are breeding in it. Could you kill the slimes so the spring runs clear again?",
     L"A fouled spring shrine",L"The spring runs clear.",
     Cleanse,Shrine,Anytime,Common,Green|Fen,0,2,QNONE,QF(RaceBlueSlime,"Spring Slime",5,0,10,255,255,255),QNONE,0,Shell,L"Spring-Water Charm"},
    {L"The Dark Well",L"Imps have been crawling out of the old well on the green every night and cackling down our chimneys, and I can't sweep a single chimney with them about. Could you get rid of them so the well can finally be cleaned?",
     L"A blackened well",L"The well is clean and the chimneys are quiet.",
     Cleanse,Well,Night,Uncommon,0,0,4,QNONE,QF(RaceImp,"Well Imp",5,0,10,255,255,255),QNONE,0,KeyCharm,L"Well-Bucket Charm"},
    // ---------------- spirits
    {L"The Crying Stones",L"Every night a woman weeps at the standing stones near my house, and the shades round her won't let her rest. Please drive the shades off and give her some peace.",
     L"A ring of standing stones",L"The weeping has stopped. The shepherds say the stones are warm in the morning.",
     Calm,Ring,Night,Uncommon,0,0,4,QNONE,QF(RaceFrightener,"Stone Shade",3,0,10,200,200,220),QF(RaceUndeadFemale,"The Weeper",1,0,10,170,210,255),0,Moon,L"Weeper's Tear"},
    {L"The Drowned Fiddler",L"My grandfather drowned on the wreck in the shallows, and at night his fiddle still plays there, and the crabs swarm whenever the tune stops. Please drive the crabs off so he can finish his tune and rest.",
     L"A wreck in the shallows",L"The fiddler has finished his tune.",
     Calm,Wreck,Night,Uncommon,Coast,0,4,QNONE,QF(RaceSeaCrab,"Wreck Crab",3,0,10,255,255,255),QF(RaceUndeadMale,"Drowned Fiddler",1,0,10,150,210,230),0,Shell,L"Fiddler's Peg"},
    {L"The Lantern Ghost",L"A ghost walks the old ruin with a lantern, looking for something, and I think she was my great-aunt. Imps follow her about and blow the lantern out. Would you drive the imps off so she can find it and rest?",
     L"A lantern-lit ruin",L"The lantern ghost found what she was looking for.",
     Calm,Ruin,Night,Common,0,0,3,QNONE,QF(RaceImp,"Lantern Imp",3,0,10,255,255,255),QF(RaceUndeadFemale,"Lantern Ghost",1,0,10,255,230,170),0,Star,L"Ghost-Lantern Glass"},
    {L"The Old Oak's Spirit",L"I'd never cut the great oak, but its spirit has stepped out of the tree and beetles are eating it from the roots up, and it cries like splitting timber. Please kill the beetles and save the old oak.",
     L"A sacred grove",L"The old oak is quiet and green.",
     Calm,Grove,Anytime,Uncommon,Green|Myco,0,4,QNONE,QF(RaceBarkBeetle,"Root Beetle",4,0,10,255,255,255),QF(RacePlantCreature,"Oak Spirit",1,0,14,160,230,160),0,Leaf,L"Oak Spirit's Acorn"},
    {L"The Miner's Ghost",L"Lamps show at night in the old adit where I used to work, and nobody works there now. Gnobolds have moved in, and my old foreman's ghost wants them gone. Please drive the gnobolds out so he can rest.",
     L"An old mine adit",L"The miner has gone to his rest.",
     Calm,Adit,Night,Uncommon,0,0,4,QNONE,QF(RaceGnobold,"Adit Squatter",4,0,10,255,255,255),QF(RaceUndeadMale,"Old Miner",1,0,10,200,200,170),0,KeyCharm,L"Miner's Lamp-Key"},
    {L"The Snow Maiden",L"A girl made of snow stands beside the frozen tarn where I fish, and the wolves won't leave her be. Could you drive the wolves away from her?",
     L"A frozen tarn",L"The snow maiden has gone back into the snow.",
     Calm,IceDen,Anytime,Rare,Cold,1,4,QNONE,QF(RaceWolf,"Tarn Wolf",4,0,10,230,235,250),QF(RaceElfFemale,"Snow Maiden",1,0,10,220,240,255),0,Icicle,L"Snow Maiden's Flake"},
    // ---------------- raids at dusk
    {L"Gnolls at Dusk",L"I've been scouting the fields, and a gnoll band is gathering at their far edge, meaning to come in at dusk. Please meet them out there and drive them off before they reach the town.",
     L"The edge of the fields",L"The gnolls broke at the hedge.",
     Defend,Camp,Dusk,Common,0,0,4,QF(RaceGnoll,"Gnoll Warchief",1,1,11,255,255,255),QF(RaceGnoll,"Dusk Raider",5,0,10,255,255,255),QNONE,0,Medal,L"Hedge-Defender's Medal"},
    {L"The Dead March In",L"The dead are walking in from the grey fields in a long line, and after dark they'll reach the gardens I keep. Could you stop them at the field edge?",
     L"The grey field edge",L"The line of the dead has broken.",
     Defend,Pasture,Night,Uncommon,Dead,0,4,QNONE,QF(RaceUndeadMale,"Marching Dead",6,0,10,255,255,255),QNONE,0,SkullCharm,L"Night-Watch Charm"},
    {L"The Goblin Raid",L"Goblins have been whittling ladders in the copse I keep watch over, and they always come at dusk. Please be at the copse when the sun goes down and drive them off.",
     L"The copse by the fields",L"The goblins dropped their ladders and ran.",
     Defend,Camp,Dusk,Common,0,0,3,QF(RaceGoblinMale,"Ladder Boss",1,1,11,255,255,255),QF(RaceGoblinMale,"Ladder Goblin",5,0,10,255,255,255),QNONE,0,Token,L"Ladder Rung Token"},
    {L"Lizards in the Reeds",L"Lizardmen are massing in the reeds for a dusk raid on the sheds where I smoke my eels. Would you drive them off before they get there?",
     L"The reed edge",L"The eel-sheds are safe.",
     Defend,Bog,Dusk,Common,Fen,0,4,QNONE,QF(RaceLizardmanMale,"Reed Raider",6,0,10,255,255,255),QNONE,0,ScaleCharm,L"Eel-Shed Token"},
    {L"The Orc Torch-Line",L"I'm on the wall tonight, and orcs are lighting torches along the ridge. When that line moves, it'll move toward town. Please break the line before it does.",
     L"The ridge camp",L"The torch-line is out.",
     Defend,Camp,Dusk,Uncommon,0,1,4,QF(RaceOrcMale,"Torch Chief",1,2,11,255,255,255),QF(RaceOrcMale,"Torch Orc",5,0,10,255,255,255),QNONE,54,Ember,L"Torch-Line Brand"},
    {L"Bandits at the Gate",L"A bandit crew was counting the guards on my gate at dusk, and they're camped close by. Could you drive them off before they try the gate?",
     L"A camp near the gate",L"The bandits will not count our guard again.",
     Defend,Camp,Dusk,Common,0,0,4,QF(RaceBandit,"Gate Boss",1,1,11,255,255,255),QF(RaceBandit,"Gate Bandit",4,0,10,255,255,255),QNONE,0,KeyCharm,L"Gate Key Charm"},
    // ---------------- challengers
    {L"A Challenge at the Stones",L"A warrior called Brannoc beat me at the standing stones, me, the town's own champion, and now he says nobody here can beat him. Please go out there and prove him wrong.",
     L"A ring of standing stones",L"Brannoc has gone home to think about it.",
     Duel,Ring,Anytime,Common,0,0,4,QF(RaceHumanMale,"Brannoc",1,2,10,255,255,255),QNONE,QNONE,54,Medal,L"Brannoc's Medal"},
    {L"The Masked Duelist",L"A masked elf duels anyone who passes the stones on the night road I travel, and nobody has ever seen the face behind the mask. Would you beat the Masked One so the road is safe at night?",
     L"A moonlit ring of stones",L"The masked duelist left the mask behind.",
     Duel,Ring,Night,Uncommon,0,0,4,QF(RaceElfMale,"The Masked One",1,2,10,255,255,255),QNONE,QNONE,96,Moon,L"Duelist's Mask Pin"},
    {L"Old Hammerhand",L"Old Hammerhand drinks in my tavern, a dwarf who hasn't lost a fight in forty years, and he says he came to town to finally lose one. Please give him the fight he's after, and win it.",
     L"A fighting ring",L"Old Hammerhand finally lost. He has bought everyone a drink.",
     Duel,Ring,Anytime,Uncommon,0,1,4,QF(RaceDwarfMale,"Hammerhand",1,3,10,255,255,255),QNONE,QNONE,54,IronRing,L"Hammerhand's Ring"},
    {L"The Frog Champion",L"I was the town's best wrestler until a frogman calling himself Croakus beat me, and now he's waiting in the reeds for someone better. Please go and show him what this town can do.",
     L"The reed ring",L"Croakus has gone back to the bog, croaking.",
     Duel,Bog,Anytime,Common,Fen,0,4,QF(RaceFrogmanMale,"Croakus",1,2,11,255,255,255),QNONE,QNONE,0,BogAmber,L"Croakus's Belt Stone"},
    {L"Gorruk Wants a Fight",L"An orc named Gorruk has camped outside town, and he isn't raiding, he just wants a fight, and he shouts for one under my window every single night. Could you give him one, and win?",
     L"Gorruk's camp",L"Gorruk got his fight.",
     Duel,Camp,Anytime,Common,0,1,4,QF(RaceOrcMale,"Gorruk",1,3,11,255,255,255),QNONE,QNONE,54,Fang,L"Gorruk's Tusk"},
    {L"The Lady of the Lists",L"A knight in silver waits at a ring of stones for this town's champion. She has a list of towns, and ours is on it. As mayor, I'm asking you to beat Dame Seraphine for us.",
     L"A ring of standing stones",L"The lady crossed this town off her list.",
     Duel,Ring,Anytime,Rare,0,2,4,QF(RaceHumanFemale,"Dame Seraphine",1,3,10,255,255,255),QNONE,QNONE,101,CrownRing,L"Seraphine's Ring"},
    // ---------------- 2.2.17: work inside a grand walled city (City or Capital only): its sewers and back lanes
    {L"Something Below Tanner's Row",L"The drains under our tanners' row have started squeaking back at us, and we found a grate bent outward, from below. Please go down and kill the rats before they come up.",
     L"A sewer cistern",L"The squeaking under Tanner's Row has stopped. The tanners have bought the ratcatcher's round.",
     Clear,Sewer,Anytime,Common,City,0,4,QNONE,QF(RaceMole,"Sewer Rat",6,0,10,255,255,255),QNONE,0,Token,L"Ratcatcher's Token"},
    {L"The Thing in the Cistern",L"Two of my drain men went down to clear a blockage, and only one came back up, white as chalk, and he won't say what moved in the water. Would you go down and kill whatever it is?",
     L"The old cistern",L"The cistern runs clear again. Whatever lived in it has been scraped off the walls.",
     Slay,Sewer,Anytime,Uncommon,City,1,4,QF(RaceGreenSlime,"The Pale Ooze",1,3,22,200,214,190),QF(RaceBlueSlime,"Ooze Spawn",3,0,10,255,255,255),QNONE,0,Crystal,L"Ooze-Glass Bead"},
    {L"Lanterns Under the Quay",L"On night watch we've seen lantern light under the street grates after midnight, always heading for the canal, because smugglers are using the sewers. Please take their ledgers from their chief, Mother Grell.",
     L"A smugglers' den below the streets",L"Mother Grell's den is empty and the watch has her ledgers. The canal tolls are up this week.",
     Recover,Sewer,Night,Uncommon,City,1,4,QF(RaceBandit,"Mother Grell",1,2,11,255,255,255),QF(RaceBandit,"Smuggler",3,0,10,255,255,255),QNONE,0,KeyCharm,L"Grell's Cellar Key"},
    {L"Strongboxes in the Drains",L"The flood washed the strongboxes from my lending house into the drains. Could you find them and break them open? You'll have a fair share of what's inside.",
     L"The flooded drains",L"The last strongbox has been broken open and its coin returned. The moneylender counted it twice.",
     Salvage,Sewer,Anytime,Common,City,0,4,QNONE,QF(RaceMole,"Sewer Rat",3,0,10,255,255,255),QF(RaceVase,"Sunk Strongbox",4,0,12,110,90,60),0,Gear,L"Strongbox Hasp"},
    {L"The Cutpurse of the Lanes",L"Purses vanish in the back lanes I watch after dark, and all my men ever see is a short figure who outruns every one of them. They call him Quick Tam. Please catch him and take the purses back.",
     L"A dark back lane",L"Quick Tam will cut no more purses. The watch found a sack of them in his hole.",
     Recover,Alley,Night,Common,City,0,4,QF(RaceBandit,"Quick Tam",1,1,9,255,255,255),QNONE,QNONE,0,Locket,L"Returned Locket"},
    {L"Knuckles on Lantern Lane",L"A gang stands about in Lantern Lane after the lamps go out, and I won't go down it to light them any more. Would you break up Brass Daw's gang?",
     L"Lantern Lane",L"Brass Daw's gang has been broken up and the lamplighter is back on his round.",
     Clear,Alley,Night,Common,City,0,4,QF(RaceHumanMale,"Brass Daw",1,2,12,255,255,255),QF(RaceHumanMale,"Alley Thug",3,0,10,255,255,255),QNONE,54,Medal,L"Brass Daw's Knuckle"},
    {L"The Baker's Lost Cat",L"My cat Biscuit hasn't come home to the bakery in three nights. I keep a saucer out, but the rats in the lanes have grown bold. Please find Biscuit and bring her home.",
     L"The lanes behind the bakery",L"Biscuit is home, fatter than when she left. The baker has given her a ribbon.",
     Lost,Alley,Anytime,Common,City,0,4,QNONE,QF(RaceMole,"Alley Rat",2,0,10,255,255,255),QF(RaceCat,"Biscuit",1,-9,10,255,255,255),0,Token,L"Biscuit's Bell"},
    {L"The House on Widow's Court",L"Nobody has lived in the narrow house across from mine at the end of Widow's Court for years, but lately its shutters bang on still nights and someone weeps inside. Please drive off the shades that hold Widow Marrow there and let her rest.",
     L"An empty house in a back court",L"The widow's house is quiet. The neighbours say the shutters stay closed now, even in a wind.",
     Calm,Alley,Night,Uncommon,City,0,4,QNONE,QF(RaceUndeadFemale,"Grasping Shade",3,0,10,170,190,230),QF(RaceUndeadFemale,"Widow Marrow",1,0,10,200,220,255),0,Moon,L"Widow's Moonstone"},
    // ---------------- patch 731: the work of a grand capital (Seat). The player, 2026-12-09: "a city this big needs to have A LOT to
    // do ... The quests need to mostly be around or inside the city. And ones that happen outside the city should be less
    // common but a lot more serious than just collecting a couple flowers. ... BIG city means BIG things." A capital's board
    // deals only from these rows: the common ones are under and inside the city, the rare ones are threats to the realm.
    {L"The Rat King's Court",L"As Master of Drains for this city I've lost the lower cisterns to the rats. They have a king now, as big as a mastiff, and they bring him food in rows like courtiers, and if he breeds the granaries are next. Please go down and kill the Rat King and his court.",
     L"The lower cisterns",L"The Rat King is dead and his court has scattered. The Master of Drains has the lower cisterns back.",
     Slay,Sewer,Anytime,Common,City|Seat,0,4,QF(RaceMole,"The Rat King",1,3,24,150,120,110),QF(RaceMole,"Rat Courtier",6,0,11,255,255,255),QNONE,54,CrownRing,L"Rat King's Ring"},
    {L"The Velvet Hand",L"Half the men of my night watch are paid by someone else, a syndicate called the Velvet Hand that meets under the streets and decides who in this city gets robbed. If I sent the watch, they'd be warned, but nobody will warn them about a stranger like you. Please break the Velvet Hand for me.",
     L"A meeting hall in the sewers",L"The Velvet Hand is broken. The captain of the night watch has started dismissing men.",
     Clear,Sewer,Night,Uncommon,City|Seat,0,4,QF(RaceBandit,"The Velvet Hand",1,3,11,190,120,200),QF(RaceBandit,"Syndicate Blade",5,1,10,255,255,255),QNONE,96,Medal,L"Velvet Hand Signet"},
    {L"What Took the Lamplighters",L"Three of our lamplighters have gone down a street grate after dropped tools this month, and not one of them came back up. The whole guild has pooled its wages to ask you this: please find whatever took them down there, and kill it.",
     L"A cistern under the lamp streets",L"The thing under the lamp streets is dead. The Lamplighters' Guild has hung three lamps in memory.",
     Slay,Sewer,Anytime,Uncommon,City|Seat,0,4,QF(RaceDevourer,"The Gullet",1,3,16,170,200,150),QF(RaceSpitter,"Gullet Spawn",4,0,10,255,255,255),QNONE,0,Fang,L"Lamplighter's Fang"},
    {L"Bloodsport in the Warrens",L"My boy fights in a pit in the Warrens for a brute called Meat Hook, and he comes home with fewer teeth every week, but he can't leave because he owes them. I take in washing, so this is all I have to offer. Please shut that pit down and deal with Meat Hook, so my son can come home.",
     L"A fighting pit in a back court",L"The pit in the Warrens is closed. The washerwoman's son has come home.",
     Clear,Alley,Night,Common,City|Seat,0,4,QF(RaceOgre,"Meat Hook",1,2,12,200,160,140),QF(RaceHumanMale,"Pit Bruiser",4,0,10,255,255,255),QNONE,54,Medal,L"Pit Champion's Buckle"},
    {L"The Countess of Gilt Street",L"Six of my patients on Gilt Street have the same two marks on the throat, and all six tell me they dined with Countess Orlane, who hasn't been seen in daylight for forty years. The court won't hear a word against her. Could you call on the Countess after dark and put an end to her?",
     L"A shuttered court off Gilt Street",L"Countess Orlane is dust. The physician's patients on Gilt Street are sleeping through the night.",
     Slay,Alley,Night,Uncommon,City|Seat,0,4,QF(RaceVampire,"Countess Orlane",1,3,10,230,180,200),QF(RaceBat,"Orlane's Bat",4,0,10,255,255,255),QNONE,0,Locket,L"Orlane's Mirror Locket"},
    {L"The Doctor Below",L"My burial vaults are emptying from below, because a man calling himself Doctor Vane has tunnelled in from the sewers and is taking the dead away to walk for him. These were people's mothers and fathers. Please go down, kill Doctor Vane and lay his servants to rest.",
     L"A workroom under the vaults",L"Doctor Vane is dead and the vaults are whole again. The keeper has counted every shelf.",
     Slay,Sewer,Night,Rare,City|Seat,0,4,QF(RaceWizard,"Doctor Vane",1,3,10,170,220,180),QF(RaceZombie,"Vane's Servant",5,0,10,200,220,190),QNONE,87,SkullCharm,L"Vane's Bone Scalpel"},
    {L"The Foundry Warden Walks",L"We cast a guardian of bronze and stone to watch the Bell Foundry's yard at night, and last night it stopped knowing us. It's put two of my apprentices in the infirmary and it's walking toward the houses. I made it, and I can't bear to break it myself. Please stop the Foundry Warden.",
     L"The lanes behind the foundry",L"The Foundry Warden stands still. The founders will melt it down and cast a bell.",
     Slay,Alley,Anytime,Uncommon,City|Seat,0,4,QF(RaceGolem,"Foundry Warden",1,3,13,210,170,110),QNONE,QNONE,91,Gear,L"Foundry Warden's Cog"},
    {L"The Crown Jeweller's Loss",L"A thief named Silk Marrin took the diadem I was setting for the coronation feast straight off my bench, and if the court learns of it I'm finished as Crown Jeweller, so I can't go to the watch. Please find her in the back lanes after dark and bring the diadem back to me.",
     L"A thieves' lane",L"The diadem is back on the jeweller's bench. Nobody at court will ever know it was gone.",
     Recover,Alley,Night,Uncommon,City|Seat,0,4,QF(RaceElfFemale,"Silk Marrin",1,3,10,255,255,255),QF(RaceBandit,"Marrin's Cutthroat",2,0,10,255,255,255),QNONE,96,CrownRing,L"Jeweller's Proof Ring"},
    {L"The Chancellor's Seal",L"I've done something very stupid. I carried the royal seal home from the Chancery in my satchel, and a fence called Odo Half-Ear had it off me before I reached my door. With it he can sign anything in the monarch's name. Please get it back from his den in the sewers before anyone notices.",
     L"A fence's den below the streets",L"The royal seal is back in the Chancery. The clerk now locks it away twice.",
     Recover,Sewer,Anytime,Common,City|Seat,0,4,QF(RaceBandit,"Odo Half-Ear",1,2,11,255,255,255),QF(RaceBandit,"Odo's Lookout",3,0,10,255,255,255),QNONE,0,KeyCharm,L"Chancery Key"},
    {L"The Treasury's Sunk Coffers",L"A barge of tax coffers went down in the great drain when its floor gave way, and the crocodiles there have made the wreck their bed. I count coin for the Royal Treasury, and I answer for every piece on that barge. Could you go down, break the coffers open and bring up what's inside?",
     L"The great drain",L"The last coffer is open and the tax coin is counted. The Treasury clerk can sleep again.",
     Salvage,Sewer,Anytime,Common,City|Seat,0,4,QNONE,QF(RaceCrocodile,"Drain Crocodile",3,0,11,150,170,130),QF(RaceVase,"Treasury Coffer",5,0,12,140,110,60),0,Gear,L"Treasury Coffer Lock"},
    {L"Poison in the Cellars",L"Somebody has dosed a whole shipment of my wine, and the casks sit in a back court under the poisoner's guard, waiting to go out to forty taverns with my mark on them. If one tavern pours it, I hang. Please smash every one of those casks.",
     L"A cask yard in a back court",L"The poisoned casks are staved in and the wine has gone down the gutter. The vintner's name is safe.",
     Salvage,Alley,Night,Uncommon,City|Seat,0,4,QNONE,QF(RaceBandit,"Poisoner's Hand",4,0,10,170,210,150),QF(RaceVase,"Poisoned Cask",5,0,13,120,80,70),0,Token,L"Vintner's Tasting Cup"},
    {L"The Great Spill",L"I poured a failed batch down the drain, which I know I shouldn't have, and it didn't stay failed. It has grown, and it has had children, and the college will take my licence if it comes up through a grate. Please go down and destroy all of it.",
     L"A cistern under the Arcane Ward",L"The spill has been burnt off the cistern walls. The alchemist has promised to use the waste barrels.",
     Clear,Sewer,Anytime,Common,City|Seat,0,4,QF(RaceYellowSlime,"The Great Spill",1,3,26,240,220,120),QF(RacePinkSlime,"Quicksilver Ooze",5,0,10,255,255,255),QNONE,0,Crystal,L"Spill-Glass Vial"},
    {L"The Ambassador's Daughter",L"My daughter Isaure slipped her escort to see the lower city, and this morning a note came with a price on it. If I pay, they'll take her again next year, and if I tell the court there may be a war. Please find her in the Warrens tonight and bring her back to me.",
     L"A locked court in the Warrens",L"Lady Isaure is back at the embassy. The ambassador has doubled her escort.",
     Lost,Alley,Night,Uncommon,City|Seat,0,4,QNONE,QF(RaceBandit,"Warrens Cutthroat",4,0,10,255,255,255),QF(RaceHumanFemale,"Lady Isaure",1,0,10,255,255,255),0,Locket,L"Isaure's Embassy Locket"},
    {L"The Apprentice and the Familiar",L"My youngest apprentice, Pip, chased an escaped familiar into the back lanes two days ago, and the familiar came home on its own but Pip didn't. He can barely light a candle, and the things that hunt those lanes after dark have teeth. Could you find Pip and walk him home?",
     L"The lanes behind the college",L"Pip is back at the college, and he has been set to writing lines.",
     Lost,Alley,Anytime,Common,City|Seat,0,4,QNONE,QF(RaceBiter,"Lane Biter",3,0,10,255,255,255),QF(RaceHumanMale,"Pip",1,0,8,255,255,255),0,Star,L"Apprentice's Star"},
    {L"The Bellman of Drowned Lane",L"My husband rang the flood bell on Drowned Lane until the water took him thirty years ago, and he still rings it every night. Now the shades of the drowned crowd round him and won't let him stop. I'm old, and I'd like to hear silence before I go. Please drive the shades away so he can rest.",
     L"The flood bell on Drowned Lane",L"The flood bell is silent. The bellman's widow sat by her window all night and heard nothing.",
     Calm,Alley,Night,Uncommon,City|Seat,0,4,QNONE,QF(RaceFrightener,"Drowned Shade",4,0,10,150,190,220),QF(RaceUndeadMale,"The Bellman",1,0,10,190,220,255),0,Moon,L"Bellman's Clapper"},
    {L"Ser Callow's Last Duel",L"I taught Ser Callow the sword and stood as his second the night he was killed in a back court. He's come back to finish that duel, and the dead seconds won't let it end, and I'm too old to lift a blade for him now. Would you clear them away, so my pupil can lay down his sword?",
     L"A duelling court",L"Ser Callow has laid down his sword. His old master left a foil on the stones.",
     Calm,Alley,Night,Common,City|Seat,0,4,QNONE,QF(RaceSkeleton,"Restless Second",3,0,10,220,225,235),QF(RaceUndeadMale,"Ser Callow",1,0,10,200,215,255),0,Medal,L"Ser Callow's Favour"},
    // ---- beyond the walls: rarer, and a matter for the realm
    {L"The Dragon on the King's Road",L"A red dragon called Skarnvald has taken the standing stones above the King's Road and burnt three caravans and a company of my knights, and the roads into the capital are closing. As Marshal of the Realm I have no more knights to send, so I ask you in the Crown's name: please kill Skarnvald.",
     L"The standing stones above the King's Road",L"Skarnvald the Red is dead. The King's Road is open, and the Marshal has had the bells rung.",
     Slay,Ring,Anytime,Legend,Seat,0,4,QF(RaceDragon,"Skarnvald the Red",1,6,12,220,80,60),QNONE,QNONE,89,ScaleCharm,L"Skarnvald's Scale"},
    {L"Thunderfoot at the Gates",L"A rune giant has woken in the old quarry ruin within sight of my towers, and every night it walks a little closer to the wall and tests the stone with its fist. My engines only anger it. Please go out and break Old Thunderfoot before it reaches the gate.",
     L"The old quarry ruin",L"Old Thunderfoot lies in pieces. The masons have asked the Warden for the stone.",
     Slay,Ruin,Anytime,Rare,Seat,0,4,QF(RaceRuneGiant,"Old Thunderfoot",1,5,13,160,190,230),QF(RaceRockling,"Quarry Rockling",4,0,10,255,255,255),QNONE,91,Rune,L"Thunderfoot's Rune"},
    {L"The Gate That Should Not Open",L"Someone has opened a gate in the ruins outside the city, and a demon named Azgarath holds it open from the far side while more of his kind come through every night. The college's mages can close it, but only once he's dead. Please kill Azgarath before the realm has an army of them at its walls.",
     L"A burning ruin",L"Azgarath is dead and the college has sealed the gate. The Archmage has posted a watch on the ruin.",
     Slay,Ruin,Night,Legend,Seat,0,4,QF(RaceHellDemon,"Azgarath",1,6,12,255,110,80),QF(RaceImp,"Gate Imp",4,1,10,255,255,255),QNONE,89,Ember,L"Azgarath's Brand"},
    {L"The Warlord's Host",L"An orc warlord named Grukk Ironjaw has pitched his war camp within a morning's march of the capital, and more banners join him every day. If I march the garrison out I leave the walls empty, but a few good blades could do what my army can't. Please break his camp and kill Grukk before he's ready to move.",
     L"A war camp",L"Grukk Ironjaw is dead and his host has broken up. The garrison never had to leave the walls.",
     Clear,Camp,Anytime,Rare,Seat,0,4,QF(RaceOrcMale,"Grukk Ironjaw",1,4,12,255,255,255),QF(RaceOrcMale,"Host Reaver",6,1,10,255,255,255),QNONE,101,Medal,L"Ironjaw's War Banner Pin"},
    {L"The Regalia of the First Queen",L"The crown of the First Queen was taken from her hands in the royal tombs I keep, and I know who took it: Maressa the Undying, the lich who was her sister and never forgave her. She waits in a ruin beyond the walls and wears it at night, and without that crown no heir can be crowned. Please take it back from her.",
     L"A ruined hall beyond the walls",L"The First Queen's crown is back in her hands. Maressa the Undying is ash.",
     Recover,Ruin,Night,Rare,Seat,0,4,QF(RaceLich,"Maressa the Undying",1,5,11,170,200,255),QF(RaceSkeleton,"Tomb Knight",4,1,10,200,210,230),QNONE,87,CrownRing,L"First Queen's Signet"},
    {L"The Stolen Heir",L"Prince Aldric was taken on the hunt by a mercenary company under Red Hakon, who mean to sell him to our enemies. An army would only get him killed, so the court has told no one, and I'm telling you. Please go to their camp, deal with Red Hakon and set the prince free.",
     L"A mercenary camp",L"Prince Aldric is home. The court will say he was never gone, and the Chamberlain knows better.",
     Captive,Camp,Anytime,Rare,Seat,0,4,QF(RaceBandit,"Red Hakon",1,4,12,230,110,100),QF(RaceBandit,"Hakon's Mercenary",5,1,10,255,255,255),QF(RaceHumanMale,"Prince Aldric",1,0,9,255,255,255),101,CrownRing,L"Prince Aldric's Ring"},
    {L"The Blighted Wellspring",L"The spring that feeds every fountain and well in the capital rises at an old shrine outside the walls, and the dead have gathered there and fouled it. The first sick reached the infirmaries this morning. Please cleanse that shrine of every one of them before the whole city drinks.",
     L"The wellspring shrine",L"The wellspring runs clean. The Water Warden has drunk the first cup in front of the crowd.",
     Cleanse,Shrine,Anytime,Rare,Seat,0,4,QNONE,QF(RaceZombie,"Blight Drinker",7,1,10,170,200,140),QNONE,0,BogAmber,L"Wellspring Amber"},
    {L"The Royal Envoy's Road",L"I carry the Crown's word to the border lords, and lizardmen who know exactly what I carry have stopped my wagon on the road and killed my guards. If the treaty in my case doesn't come home, the realm will be at war by spring. Please fight your way to my wagon and see me back to the gates.",
     L"A stopped wagon on the road",L"The envoy and the treaty are inside the walls. The border will stay quiet this year.",
     Escort,Wagon,Anytime,Rare,Seat,0,4,QNONE,QF(RaceLizardmanMale,"Border Raider",6,1,10,255,255,255),QF(RaceHumanFemale,"Envoy Halcyon",1,0,10,255,255,255),0,Chart,L"Envoy's Treaty Seal"},
    // ---------------- patch 731: the crown's own charges (the player, 2026-12-10: "a rare messenger saying the king and
    // queen request your presence, leading to epic quests, many kinds varying by region"). Royal rows are never
    // pinned to a board: the king or queen of a grand capital gives one, face to face, to a member of Silver rank
    // or better (QuestScenarios.inl RoyalSlot). Six fit any capital; the rest belong to its country and climate.
    {L"The Magister's Tower",L"Corvane was my own court magister until I caught him raising my dead rangers in the cellars. He fled, and now a tower no mason of mine built stands beyond the walls, and every night more graves lie open. I ask you as I'd ask a friend: please climb that tower and end him.",
     L"A tower that was not there last month",L"Corvane is dead and his tower stands empty. My rangers can lie in their graves again.",
     Slay,Tower,Anytime,Legend,Seat|Royal,0,4,QF(RaceWizard,"Magister Corvane",1,6,11,190,150,240),QF(RaceSkeleton,"Raised Ranger",4,2,10,210,220,235),QNONE,87,Rune,L"Corvane's Court Seal"},
    {L"The Lady Ysolde",L"My sister Ysolde rode out to bless the harvest and never came back. An orc warlord sent me her glove and a price I will not pay, because it's the east gate, and she's alive in his camp. Please bring my sister home to me.",
     L"A warlord's camp",L"Ysolde is home and the warlord's camp is ash. I owe you more than coin.",
     Captive,Camp,Anytime,Legend,Seat|Royal,0,4,QF(RaceOrcMale,"Warlord Drogath",1,6,13,230,120,100),QF(RaceOrcMale,"Drogath's Reaver",6,2,10,255,255,255),QF(RaceHumanFemale,"Lady Ysolde",1,0,10,255,255,255),101,Locket,L"Lady Ysolde's Glove Clasp"},
    {L"The Sleeping Kings",L"Every ruler of this city lies in the old royal crypt beyond the walls, and one day I will too, but last week its seals broke from the inside. The steward who buried my grandfather walks there now with the tomb guard behind him. Please put my family back to rest.",
     L"The old royal crypt",L"The crypt is sealed again and the tomb guard lie still. My family thanks you, the living and the dead.",
     Clear,Crypt,Night,Legend,Seat|Royal,0,4,QF(RaceLich,"The First Steward",1,6,11,170,200,255),QF(RaceSkeleton,"Tomb Guard",5,2,10,205,215,235),QNONE,87,CrownRing,L"Steward's Burial Ring"},
    {L"The Rival Crown's Champion",L"The king across the water has sent his champion to stand at the old stones and call my knights cowards. Three of them answered and all three were carried home, and I can't spare a fourth. You owe that man nothing, so please go and beat him fairly for us.",
     L"A champion waiting at the standing stones",L"Ser Varric has gone home on a cart with his shield across his knees. Nobody calls my knights cowards today.",
     Duel,Ring,Anytime,Legend,Seat|Royal,0,4,QF(RaceHumanMale,"Ser Varric",1,7,12,255,255,255),QNONE,QNONE,101,Medal,L"Ser Varric's Broken Crest"},
    {L"The Princess Elowen's Road",L"My daughter Elowen was coming home from the border when her wagon lost a wheel and her guard were cut down around it, and now she's sixteen and sitting out there alone on a broken cart. I can't ride out myself without emptying the walls. Please walk my daughter home.",
     L"A royal wagon broken on the road",L"Elowen is inside the walls, scolding her father for worrying. Thank you for my daughter.",
     Escort,Wagon,Anytime,Legend,Seat|Royal,0,4,QNONE,QF(RaceBandit,"Hired Blade",7,2,10,255,255,255),QF(RaceHumanFemale,"Princess Elowen",1,0,9,255,255,255),0,CrownRing,L"Princess Elowen's Ring"},
    {L"The Siege Vanguard",L"A host is coming for this city, and its vanguard has already camped within sight of my walls to count our gates. If those scouts ride back with what they've seen, the rest will follow by spring. My captains say wait, but I'm asking you to break that camp so that nobody rides back.",
     L"A war camp in sight of the walls",L"The vanguard is broken and no rider got away. Whoever sent them is still guessing at our gates.",
     Clear,Camp,Anytime,Legend,Seat|Royal,0,4,QF(RaceOgre,"Siegebreaker Mog",1,6,14,210,170,150),QF(RaceOrcMale,"Vanguard Scout",7,2,10,255,255,255),QNONE,54,Medal,L"Vanguard's War Horn Pin"},
    {L"The Beast of the King's Wood",L"The wood beyond the walls has been my family's hunting ground for ten reigns, and this autumn my foresters started coming back in pieces. Whatever kills them walks upright, takes a man in one bite and only comes at night. Please hunt it down before I've no foresters left.",
     L"A den in the King's Wood",L"The beast is dead, and it was a man once. My foresters are back among the trees.",
     Slay,Grove,Night,Legend,Seat|Royal|Green,0,4,QF(RaceWerewolf,"The King's Wood Beast",1,6,15,170,160,180),QF(RaceWolf,"Blood Wolf",4,2,11,200,170,170),QNONE,54,Fang,L"King's Wood Fang"},
    {L"One-Eye of the Long Grass",L"A cyclops has come down onto the plain, made its bed in an old ruin and eats a herd a week. The drovers who feed this city have stopped bringing cattle to my gates, and there are two hundred thousand mouths behind them. Please kill One-Eye so the herds can move again.",
     L"A ruin out in the long grass",L"One-Eye is dead and the drovers are on the road again. The city will eat this winter.",
     Slay,Ruin,Anytime,Legend,Seat|Royal|Grass,0,4,QF(RaceCyclops,"One-Eye",1,6,13,220,190,150),QF(RaceSkullBull,"Maddened Bull",3,2,11,170,130,110),QNONE,91,Eye,L"One-Eye's Lens"},
    {L"The Gnoll Khan's Moot",L"Every gnoll pack on the plain has gathered at one fire under a khan who has promised them my city. Apart they steal goats, but together they could take a gate, and I've watched that fire grow for nine nights. Please scatter the moot and kill the khan who called it.",
     L"A great camp of the gnoll packs",L"The khan is dead and the packs have gone back to quarrelling. The plain is only dangerous again, and I can live with that.",
     Clear,Camp,Dusk,Legend,Seat|Royal|Grass,0,4,QF(RaceGnoll,"Khan Yrrik",1,6,13,240,200,140),QF(RaceGnoll,"Moot Warrior",7,2,10,255,255,255),QNONE,101,Claw,L"Khan Yrrik's Claw Torc"},
    {L"The Bone Regent",L"When my line was young a regent ruled here in a child's name and wouldn't give up the throne, so they walled him into his own tomb. He's had three hundred years to think about it, and now he's come out and signs his letters to me as king. Please end the regent's claim for good.",
     L"A broken tomb in the dead country",L"The regent is dust and his claim with him. There is one crown in this city again.",
     Slay,Crypt,Night,Legend,Seat|Royal|Dead,0,4,QF(RaceLich,"The Bone Regent",1,6,12,200,170,255),QF(RaceSkeleton,"Regent's Knight",5,2,10,215,205,235),QNONE,87,SkullCharm,L"Bone Regent's Signet"},
    {L"The Ashen Choir",L"For as long as this city has stood it has prayed for rain at a shrine outside my walls, but the dead have filled it now and sing there, and my priests say the land will stay ash for as long as they do. I can't send soldiers to fight a hymn. Please silence that choir.",
     L"A shrine full of the singing dead",L"The shrine is quiet. It rained on the ash this morning, the first time in my reign.",
     Cleanse,Shrine,Anytime,Legend,Seat|Royal|Dead,0,4,QNONE,QF(RaceZombie,"Ashen Chorister",8,2,10,190,190,170),QNONE,0,Moon,L"Ashen Choir Bell"},
    {L"Old Mother Mire",L"The crocodile they call Old Mother Mire was already old when my grandmother was crowned, and this year she's started taking the grain barges, crew and all, and the bargemen won't pole another yard. Please kill her, or my city starves beside its own river.",
     L"A drowned hollow in the marsh",L"Old Mother Mire is dead and the grain barges are moving. They say she was forty feet long. I believe it.",
     Slay,Bog,Anytime,Legend,Seat|Royal|Fen,0,4,QF(RaceCrocodile,"Old Mother Mire",1,6,26,120,150,100),QF(RaceCrocodile,"Mire Daughter",4,2,12,140,160,120),QNONE,54,ScaleCharm,L"Mother Mire's Scale"},
    {L"The Drowned Embassy",L"I sent Ambassador Teel into the marsh to make peace with the reed tribes, and their war chief kept him. If Teel dies out there my council will have its war by morning, and I'll bury a thousand sons for it. Please get my ambassador out alive.",
     L"A reed fort in the marsh",L"Teel is home, thinner and angrier. There will be no war this year because of you.",
     Captive,Bog,Anytime,Legend,Seat|Royal|Fen,0,4,QF(RaceLizardmanMale,"War Chief Sska",1,6,12,150,210,160),QF(RaceLizardmanMale,"Reed Spear",6,2,10,255,255,255),QF(RaceElfMale,"Ambassador Teel",1,0,10,255,255,255),96,Chart,L"Ambassador's Reed Seal"},
    {L"The Spore Queen",L"Something has crowned itself out in the mushroom woods. My physicians bring me foresters who walk and breathe but no longer know their own names, and every one of them hums the same note. Whatever sings it is calling them, so please find that queen and kill her before the city starts to hum.",
     L"A ring of giant caps",L"The humming has stopped. My physicians say the foresters are waking up one by one.",
     Slay,SporeRing,Anytime,Legend,Seat|Royal|Myco,0,4,QF(RaceInsectoid,"The Spore Queen",1,6,17,200,150,230),QF(RaceInsectGuard,"Spore Thrall",5,2,10,210,180,230),QNONE,71,SporeCharm,L"Spore Queen's Crown Cap"},
    {L"The Bloom That Walks",L"A blight has taken root beyond my walls, its pods creeping a little closer every night, and where they burst nothing grows but more of them. My gardeners burned one and lost the gardener. Please break every pod before the next rain carries them over the wall.",
     L"A creeping bed of blight pods",L"The pods are broken and the ground is only ground. I've had the place salted to be sure.",
     Salvage,SporeRing,Anytime,Rare,Seat|Royal|Myco,0,4,QF(RacePlantCreature,"The Bloom",1,6,18,220,130,200),QF(RacePlantCreature,"Pod Tender",3,2,10,230,170,210),QF(RaceVase,"Blight Pod",6,0,14,190,120,200),0,Leaf,L"Bloom's Last Seed"},
    {L"The White Tyrant",L"A yeti as big as a gatehouse has taken the pass that brings this city its firewood, and two caravans have gone up and none has come down. My people are burning their furniture, and winter isn't half over. Please kill the White Tyrant and open the pass.",
     L"An ice den at the head of the pass",L"The White Tyrant is dead and the wood carts are coming down the pass. The city will be warm tonight.",
     Slay,IceDen,Anytime,Legend,Seat|Royal|Cold,0,4,QF(RaceYeti,"The White Tyrant",1,6,17,235,240,255),QF(RaceSnowGolem,"Rime Guard",3,2,11,220,235,250),QNONE,91,Icicle,L"White Tyrant's Tusk"},
    {L"The Winter Standard",L"My house has carried the same white standard since the first siege, and my soldiers won't march without it. A dark troll walked into the armoury, took it off the wall and walked straight out through the wall, and now it sits on it like a rug. Please bring my standard back.",
     L"A troll's ruin in the snow",L"The Winter Standard hangs in the armoury again, with a troll-sized hole beside it. I'm leaving the hole.",
     Recover,Ruin,Anytime,Rare,Seat|Royal|Cold,0,4,QF(RaceDarkTroll,"Hoarfrost",1,6,13,170,190,230),QF(RacePolarGnoll,"Hoarfrost's Scavenger",4,2,10,255,255,255),QNONE,54,Star,L"Winter Standard Finial"},
    {L"The Devouring Dune",L"A dune on the salt road moves against the wind, and it has already eaten three wells and a caravan of forty camels. This city drinks from the wells it hasn't reached yet, and my engineers ran. Please kill whatever lives under that sand.",
     L"A pit in the moving dune",L"The dune has stopped moving and the wells are filling. The camel drivers have named a road after you.",
     Slay,SandPit,Anytime,Legend,Seat|Royal|Hot,0,4,QF(RaceSandHorror,"The Devouring Dune",1,6,24,240,210,150),QF(RaceSandHorror,"Dune Spawn",4,2,11,255,255,255),QNONE,91,SandGlass,L"Dune-Heart Glass"},
    {L"The Sun Regalia",L"The first rulers of this city wore a sun of beaten gold, buried with the last of them, and now a jackal-headed keeper has woken in that tomb and says the city has no ruler until someone takes the sun from him. Half my court believes him. Please bring me the Sun Regalia.",
     L"A sun-tomb in the sand",L"The Sun Regalia is in my treasury and my court has stopped whispering. I won't wear it. It's too heavy.",
     Recover,Ruin,Anytime,Legend,Seat|Royal|Hot,0,4,QF(RaceAnubis,"Keeper Anhur",1,6,12,255,215,130),QF(RaceSkeleton,"Sun Guard",4,2,10,240,220,170),QNONE,89,Star,L"Sun Regalia Ray"},
    {L"The Tide Baron",L"A crab as broad as a fishing boat has climbed onto the wreck in my harbour mouth, and no ship has got past it in a month. This city lives on its harbour. My admiral wants a bigger ship, but I'd rather ask you: please kill the Tide Baron.",
     L"A wreck in the harbour mouth",L"The Tide Baron is dead and the harbour is open. My admiral still wants the bigger ship.",
     Slay,Wreck,Anytime,Legend,Seat|Royal|Coast,0,4,QF(RaceSeaCrab,"The Tide Baron",1,6,30,220,120,110),QF(RaceCrab,"Baron's Shellguard",5,2,12,255,255,255),QNONE,71,Shell,L"Tide Baron's Pincer Tip"},
    };
    count=int(sizeof(all)/sizeof(*all));
    return all;
}
#undef QF
#undef QNONE
inline int scenarioCount(){int n;table(n);return n;}
inline const Scenario *scenario(int i){int n;const auto *t=table(n);return i>=0 && i<n?t+i:nullptr;}

// ---- The dungeon expeditions (FEEDBACK #44): guild notices on the real Alpha sites near a town. ----
// They share the scenario ledger. Their ids follow the scenarios (FirstExpedition + variant); the site is
// the Region record of the dungeon (its square), carried in the passage. Accepting one reveals the site's
// marker on the traveler's map (WorldMap::revealSite).
constexpr int FirstExpedition=200, ExpeditionKinds=4; // survey, clear, slay the keeper, bring back from the depths
inline const wchar_t *siteNoun(int kind) {
    static const wchar_t *const nouns[]={L"site",L"town",L"mountain hold",L"forest temple",L"lake grotto",L"old ruins",
        L"canyon tomb",L"valley barrow",L"crater vault",L"cave",L"portal",L"rock dungeon",L"great tree",L"peak hold",
        L"castle",L"island keep"};
    return kind>=0 && kind<16?nouns[kind]:L"dungeon";
}

// ---- Actor identity (host and client) ----
// questZone = {town x, town y, Tag | scenario<<12 | role<<8 | index}. No other tag uses 0x71xxxxxx.
constexpr int Tag=0x71000000;
enum Role { Boss=0, Crew=1, Extra=2, Herald=3 /* patch 731: the royal messenger */ };
inline bool actor(int tag){return (tag&0xff000000)==Tag;}
inline int scenarioOf(int tag){return actor(tag)?(tag>>12)&0xff:-1;}
inline int roleOf(int tag){return (tag>>8)&15;}
inline int indexOf(int tag){return tag&255;}
inline int tagFor(int scenarioIndex,int role,int index){return Tag|((scenarioIndex&0xff)<<12)|((role&15)<<8)|(index&255);}
// The colour a boss or a scenario creature is drawn in (white for none).
inline bool tint(int tag,float &r,float &g,float &b) {
    const auto *s=scenario(scenarioOf(tag));
    if(!s)return false;
    const int role=roleOf(tag);
    if(role>Extra)return false;
    const Foe &f=role==Boss?s->boss:role==Crew?s->crew:s->extra;
    if(f.r==255 && f.g==255 && f.b==255)return false;
    r=f.r/255.f;g=f.g/255.f;b=f.b/255.f;
    return true;
}

// The interact prompt for a friendly scenario actor (nullptr: the ordinary "Talk").
inline const wchar_t *prompt(int tag) {
    const auto *s=scenario(scenarioOf(tag));
    if(!s)return nullptr;
    const int role=roleOf(tag);
    if(role==Boss)return s->goal==Duel?L"Accept the challenge":nullptr;
    if(role!=Extra)return nullptr;
    switch(s->goal) {
    case Captive: return L"Free";
    case Calm: return L"Calm";
    case Escort: return L"Offer an escort";
    case Lost: return L"Lead home";
    default: return nullptr;
    }
}

// ---- Keepsakes: the gift each scenario gives the first time a traveler sees it through ----
constexpr int KeepsakeMark=0x51530000; // modifier = KeepsakeMark + scenario
inline int keepsakeScenario(const Item &item) {
    if(item.category!=ItemCategoryNeck && item.category!=ItemCategoryRing)return -1;
    const int i=item.modifier-KeepsakeMark;
    return i>=0 && i<scenarioCount()?i:-1;
}
inline bool ringCharm(Charm c){return c==IronRing || c==CrownRing;}
inline Item keepsake(int scenarioIndex,int level) {
    Item item;
    const auto *s=scenario(scenarioIndex);
    if(!s)return item;
    item.category=ringCharm(s->charm)?ItemCategoryRing:ItemCategoryNeck;
    item.id=0;
    item.material=s->tier>=Rare?ItemMaterialGold:ItemMaterialSilver;
    item.modifier=KeepsakeMark+scenarioIndex;
    item.rarity=static_cast<unsigned char>(s->tier==Common?2:s->tier==Uncommon?3:4);
    item.level=short(level<1?1:level);
    return item;
}
// Keep old named trinkets readable. New contracts alternate supplies and wearable gear.
inline Item award(int id,int level,int profession) {
    const auto *s=scenario(id);
    if(!s)return Item();
    const unsigned roll=(unsigned(id)*2654435761u)>>24;
    if(s->tier>=Rare && roll%4==0)return keepsake(id,level);
    Item item;
    item.level=short(level<1?1:level);
    if(s->tier==Common && roll%3==0) {
        item.category=ItemCategoryConsumable;item.id=ConsumableLifePotion;
        return item;
    }
    const int gear[]={ItemCategoryHands,ItemCategoryFeet,ItemCategoryShoulder,ItemCategoryChest,ItemCategoryRing};
    item.category=gear[roll%(s->tier==Common?4:5)];item.id=0;
    item.material=item.category==ItemCategoryRing?ItemMaterialSilver:
        profession==ClassWarrior?ItemMaterialIron:profession==ClassRogue?ItemMaterialCotton:
        profession==ClassRanger || profession==ClassRunekeeper?ItemMaterialLinen:ItemMaterialSilk;
    item.rarity=static_cast<unsigned char>(s->tier);
    return item;
}
inline const wchar_t *keepsakeName(const Item &item) {
    const auto *s=scenario(keepsakeScenario(item));
    return s?s->gift:nullptr;
}
inline const char *charmFile(int charm) {
    static const char *const files[CharmCount]={"quest-charm-fang.cub","quest-charm-bone.cub","quest-charm-locket.cub",
        "quest-charm-token.cub","quest-charm-iron-ring.cub","quest-charm-feather.cub","quest-charm-shell.cub",
        "quest-charm-crystal.cub","quest-charm-rune.cub","quest-charm-spore.cub","quest-charm-icicle.cub",
        "quest-charm-sandglass.cub","quest-charm-bog-amber.cub","quest-charm-ember.cub","quest-charm-star.cub",
        "quest-charm-skull.cub","quest-charm-horn.cub","quest-charm-scale.cub","quest-charm-key.cub",
        "quest-charm-moon.cub","quest-charm-leaf.cub","quest-charm-medal.cub","quest-charm-gear.cub",
        "quest-charm-crown-ring.cub","quest-charm-eye.cub","quest-charm-claw.cub","quest-charm-chart.cub"};
    return charm>=0 && charm<CharmCount?files[charm]:nullptr;
}
inline const char *keepsakeFile(const Item &item) {
    const auto *s=scenario(keepsakeScenario(item));
    return s?charmFile(s->charm):nullptr;
}
// The tooltip line: where it came from, in the scenario's own words.
inline std::wstring keepsakeLore(const Item &item) {
    const auto *s=scenario(keepsakeScenario(item));
    if(!s)return std::wstring();
    return std::wstring(L"A guild keepsake from ")+s->title+L".";
}
// The board picture for a posting: the scenario's keepsake, or a rolled chart for an expedition.
inline Item picture(int id,int level) {
    if(id>=FirstExpedition && id<FirstExpedition+ExpeditionKinds) {
        Item chart;chart.category=ItemCategoryNeck;chart.modifier=KeepsakeMark+0xff00;chart.rarity=2;chart.level=short(level<1?1:level);
        return chart;
    }
    return award(id,level,ClassWarrior);
}
inline bool chartPicture(const Item &item){return item.category==ItemCategoryNeck && item.modifier==KeepsakeMark+0xff00;}
} }
