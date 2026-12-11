// Patch 728 (the player, 2026-12-09, of "The outfitter needs 3 more. The order names amber resin. Please bring them to
// the hall.": "It doesn't even say why it's needed or what for. It doesn't sound like a request from someone"):
// every guild notice is a person asking in their own words: who they are, what the work is for, and a plain
// "could you" or "please". Each entry is a whole notice, so the translation catalog holds it whole; {0}, {1}...
// are filled in when the notice is written.
namespace cube { namespace guild { namespace requests {
// A town's hunt for one kind of beast (TownGuildGoods.cpp creatures, in order).
constexpr const wchar_t *hunts[TrophyCount]={
    L"I keep sheep on the hill, and the wolves took two of my lambs this week. Could you hunt down {0} of them round town before they take the rest?",
    L"I light the lamps along the road, and the bats keep swooping at my flame until it goes out. Could you hunt down {0} of them round town so the road stays lit?",
    L"I keep bees, and the hornets are raiding my hives and killing my workers. Could you hunt down {0} of them round town before my honey is gone?",
    L"I tend the vegetable plots, and green slimes keep sliding over my rows and melting the lettuces. Could you clear out {0} of them round town?",
    L"I draw water for the town, and blue slimes keep slipping into the troughs and fouling them. Could you clear out {0} of them round town?",
    L"I dig the graves here, and skeletons keep climbing out of the ground faster than I can fill it in. Could you put {0} of them back down round town?",
    L"I build walls, and rocklings keep rolling off with my stones in the night. Could you smash {0} of them round town so my wall gets finished?",
    L"I mend nets on the shore, and the crabs keep snipping holes in them as fast as I sew. Could you hunt down {0} of them round town?",
    L"I walk the children home from lessons, and frighteners have started jumping out at them by the road. Could you hunt down {0} of them round town so the little ones are safe?",
    L"I drive the market cart, and gnolls keep ambushing it on the road. Could you hunt down {0} of them round town so our goods get through?",
    L"I farm the high fields, and ogres keep tramping through my crops and smashing my fences. Could you hunt down {0} of them round town?",
    L"I'm a woodcutter, and bark beetles are eating the good timber before I can cut it. Could you hunt down {0} of them round town and save the trees?",
    L"I keep the hay barns, and fire beetles keep crawling in and setting the straw smoking. Could you hunt down {0} of them round town before something burns?",
    L"I do the town's washing, and spitters keep spraying my clean sheets from the hedges. Could you hunt down {0} of them round town?",
    L"I run the ferry, and crocodiles keep circling my boat, waiting for someone to fall in. Could you hunt down {0} of them round town?",
    L"I keep the gate at night, and zombies keep shuffling up to it and moaning until dawn. Could you put {0} of them down round town so we can sleep?",
    L"I'm a mason, and the golems in the hills keep tearing down the bridge we're building. Could you break {0} of them round town?",
    L"I keep the shrine, and the liches round town are waking the dead in our graveyard. Could you destroy {0} of them before more of our dead rise?",
    L"I herd yaks, and the wild mammoths keep stampeding through my herd and scattering it. Could you hunt down {0} of them round town?",
    L"I burn charcoal, and ember golems keep wandering into the woods and setting the trees alight. Could you break {0} of them round town?",
    L"I take supplies over the pass, and snow golems keep blocking the road and burying my sledges. Could you break {0} of them round town?",
    L"I'm a fisherman, and the mire oracles keep luring folk into the bog with their muttering. Could you hunt down {0} of them round town before someone drowns?",
    L"I keep the meadows, and cinder harts keep leaving burnt trails through the grass. Could you hunt down {0} of them round town before the whole meadow goes up?",
    L"I'm on the night watch, and lumen moths keep dazzling us so we can't see the road. Could you hunt down {0} of them round town?"};
// The outfitter's orders for the six wild herbs (TownGuildGoods.cpp plants), two askers each.
// Patch 750 (the player, of a fever herb's notice naming its floor: "It's a collect quest, but it still tells you the
// steps to find the materials. I told you to make it so it doesn't do that if I'm supposed to find these things
// in the wild"): a notice for goods to be gathered or taken says who wants them, why, and where to bring them,
// and never where they grow or which floor holds them. Finding them is the work.
constexpr const wchar_t *herbs[SurfaceGatherCount][2]={
    {L"I've an order in for trailrunner boots, and roadside vervain steeped into the leather is what keeps feet from blistering on long roads. Could you pick {0} and bring them to the hall?",
     L"My dye vats need roadside vervain to set a fast blue, and the market's only three days off. Please gather {0} and bring them to the hall."},
    {L"I'm stitching waterproof cloaks for the coming rains and I've run out of amber resin to seal the seams. Could you gather {0} and bring them to the hall?",
     L"Amber resin sets the stones in my echo pendants, and my last jar has gone cloudy on me. Would you collect {0} and bring them to the hall?"},
    {L"I bake for the whole lane, and nobody buys my honeyed seedcakes without larkspur seed on top. Could you gather {0} seed heads and bring them to the hall?",
     L"My hives sicken in damp weather, and a little larkspur seed in the smoker settles the bees. Please gather {0} and bring them to the hall before the rains come."},
    {L"The last fever used up every nettle poultice in the sick room at the back of the hall. Could you cut {0} wind nettle and bring them to the hall? Do wear gloves.",
     L"Wind nettle spins into the strongest thread there is, and I've a sail to finish on my loom before the boats go out. Please gather {0} and bring them to the hall."},
    {L"The guards drink my clearwater tonic on night watch, and the road crew finished off the last batch. Could you cut {0} birch polypore and bring them to the hall?",
     L"Dried birch polypore holds an ember for a whole day, and the lamps I keep for the hall keep going out on the road. Please bring {0} to the hall."},
    {L"Marsh saffron makes the only gold ink that won't fade on the guild's charters, and my pot has run dry. Could you pick {0} and bring them to the hall?",
     L"There's a wedding feast in the hall this week and the rice needs marsh saffron. Please gather {0} and bring them to my kitchen at the hall, and I'll save you a plate."}};
// The outfitter's hard orders: a part of a beast for the pattern it makes (TownGuildGoods.cpp book, same order).
constexpr const wchar_t *trophies[TrophyCount]={
    L"A courier has ordered trailrunner boots from me, and only greywolf sinew stitches a sole that lasts the long roads. Could you take {0} from the wolves and bring it to the hall?",
    L"An echo pendant lets a lost child hear their mother's call, and I've a worried mother waiting on one at my bench. Could you take {0} echo membrane from the bats and bring it to the hall?",
    L"The harvest fair wants my honeyed seedcakes, and hornet honeycomb is the sweetest there is, if you can get it. Could you take {0} from the hornets and bring it to the hall?",
    L"We've had a fire on the lane, and meadow gel cools a nettle poultice enough to soothe the burns. Could you take {0} meadow gel from the green slimes and bring it to the sick room at the hall?",
    L"Springwater gel is what keeps the clearwater tonic I brew for the fever ward clear. Could you take {0} from the blue slimes and bring it to the hall?",
    L"The town needs a new scrivener's signet, and unless I carve it from scriven bone the seal won't hold. Could you take {0} from the skeletons and bring it to the hall?",
    L"The quarry crew want lodestone gauntlets from my forge to catch falling tools, and that takes real rockling lodestone. Could you take {0} from the rocklings and bring it to the hall?",
    L"The harbour pilot has ordered a tidebreak mantle from me before the storms, and it's sewn with tideplate shell. Could you take {0} from the crabs and bring it to the hall?",
    L"The town's scouts have asked me to weave them a veilweave coat that hides its wearer at dusk. Could you take {0} vesper veil from the frighteners and bring it to the hall?",
    L"The caravans leave next week and want wayfarer's wraps, and only gnoll braid makes a wrap that never frays. Could you take {0} from the gnolls and bring it to the hall?",
    L"The guard captain wants a knucklebone collar from me to turn a blade at the throat, and it's set with ogre knucklestone. Could you take {0} from the ogres and bring it to the hall?",
    L"Two guards are waiting on me for elmward cuirasses, light as wood and hard as iron. Could you take {0} elm carapace from the bark beetles and bring it to the hall?",
    L"My firekeeper's cordial keeps the night watch warm through winter, and coalheart wax is the heart of it. Could you take {0} from the fire beetles and bring it to the hall?",
    L"In a dry spell nothing lifts the farmhands I cook for like rainsong broth, and that needs rain bladder. Could you take {0} from the spitters and bring it to the hall?",
    L"The ferryman's boots keep splitting in the water, and only soles of river scute will last him. Could you take {0} from the crocodiles and bring it to my bench at the hall?",
    L"The gravewort broth I cook for the sick gets the weakest back on their feet, and its secret is grave mycelium. Could you take {0} from the zombies and bring it to the hall?",
    L"The gatewright's ring that opens the old town gates has worn out, and I can't make another without a rune bearing. Could you take {0} from the golems and bring it to the hall?",
    L"A last-light amulet keeps the dead from waking, and the graveyard by my shrine badly needs one. Could you take {0} phylactery shard from the liches and bring it to the hall?",
    L"The pass guides need frostpath cloaks from me before the snow, and nothing is warmer than winter fleece. Could you take {0} from the mammoths and bring it to the hall?",
    L"My furnaceworker's mitts have burned through at the forge, and only a crucible heart makes a pair that holds. Could you take {0} from the ember golems and bring it to the hall?",
    L"A snowblind signet keeps a traveller's eyes safe on glaring snow, and I cut them from a rime lens. Could you take {0} from the snow golems and bring it to the hall?",
    L"My oracle's tisane brings clear dreams to the troubled, and it's brewed from oracle reed. Could you take {0} from the mire oracles and bring it to the hall?",
    L"The fire watch has ordered a set of ember runner's mail from me, the kind a runner can pass through fire in. Could you take {0} cindered tine from the cinder harts and bring it to the hall?",
    L"The night nurse has asked me for a mothlight stole that glows softly in the dark. Could you take {0} lantern silk from the lumen moths and bring it to the hall?"};
// The herbalist's gathering below ground: the twelve mine materials (TownGuildGoods.cpp plants 6-17).
constexpr const wchar_t *delves[GatherCount-SurfaceGatherCount]={
    L"I blow the glass for the town's lanterns, and prism salt is what makes it clear. My last crate cracked in the cold. Could you chip out {0} and bring it to the hall?",
    L"Vein violet steadies shaking hands, and half the miners' families have come to me asking for it. Please pick {0} and bring them to the hall.",
    L"I weave the burial linen for the town, and only tomb flax lasts in the ground. Could you cut {0} and bring it to the hall?",
    L"Cipher amber has tiny letters caught inside it, and I think they finish a sentence of the old script I've chased for years. Please bring {0} pieces to the hall.",
    L"I keep the signal lamp on the tower, and its lens has lost a facet. Mirror pearl ground fine mends it like nothing else. Could you find {0} and bring them to the hall?",
    L"I make the night tea the watchmen drink to stay sharp, and moonwater cress is the only leaf that works. Please gather {0} and bring them to the hall.",
    L"A fever is going round the children I deliver, and feverfew of the deep brings it down in a night. Could you pick {0} and bring them to the hall quickly?",
    L"Merchants pay double for blind morel stew in the inn's kitchen, and I've promised one for the market dinner. Please find {0} and bring them to the hall.",
    L"A pinch of ember clove keeps my forge hot through the night, and my last jar is empty. Could you gather {0} and bring them to the hall?",
    L"Kiln mica makes my bowls shine like river stones, and I've a big order from the capital to fire. Please dig out {0} and bring it to the hall.",
    L"Night balm rubbed on the temples gives rest to the old folk I sit with when they can't sleep. Could you pick {0} and bring them to the hall?",
    L"I make compasses for the caravans, and a sliver of star quartz is what points them true. Please bring {0} pieces to the hall."};
// A family's plea for a fever herb: {0} the relative, {1} the herb, {3} how many.
constexpr const wchar_t *remedies[4]={
    L"My {0} has burned with fever for three nights, and the mender says only {1} will break it. Please bring me {3} measures, and quickly.",
    L"I've sat up every night with my {0}. Her fever won't break, and the herbalist's shelf is bare. Could you find {3} measures of {1} and bring them back to me?",
    L"Please, my {0} is getting worse. The mender says {1} is the only cure. Could you bring me {3} measures before it's too late?",
    L"My {0} gave all her herbs to the neighbours when the fever came round, and now she has it herself. Could you gather {3} measures of {1} and bring them to me?"};
// The guild bench's commissions below ground: {0} the piece, {1} the samples, {2} the animal.
constexpr const wchar_t *commissions[4]={
    L"I work the guild bench, and the {0} I'm making needs {1}. Could you hunt the {2} and bring the samples back to the hall?",
    L"I've promised a delver the {0} by the end of the week, but I still need {1}. Please hunt the {2} and bring the samples to the hall.",
    L"Nobody in town has {1}, and without it I can't finish the {0}. Could you track the {2} and bring the samples back to the hall?",
    L"The {0} on my bench at the guild is waiting on {1}, from the {2}. Will you hunt it and bring the samples back to the hall?"};
constexpr const wchar_t *suppers[2]={
    L"I run the road crew, and they're coming in tonight cold and starving. Could you bring {0} servings to my desk? Fish from the kettle, ginseng soup, berry mash, mushroom spit or a pumpkin muffin will do.",
    L"My pots burned through this morning and the road crew will be in tonight wanting supper. Please bring {0} cooked servings to my desk. Fish from the kettle, ginseng soup, berry mash, mushroom spit or a pumpkin muffin will all do."};
// The chart keeper's questions (GuildSurveyFinds.h, same order): {0} the floor.
constexpr const wchar_t *surveys[6]={
    L"The prism cutters left an assay fork in the annex, and before the guild cuts any deeper I need to know which tine still rings. Could you sound it on the stone desk in {0} and tell me?",
    L"The pumps stopped before the old shift came up, and I must know which tooth the cam lost before we flood the workings. Could you look on the stone desk in {0} and tell me what you find?",
    L"The crews can't agree on the old high-water mark, and somebody will drown if my charts are wrong. Could you read the brass gauge on the stone desk in {0} and tell me?",
    L"The root tender saved a round from the first orchard, and I'd like to know whether both grafts took before we plant again. Could you look on the stone desk in {0} and tell me?",
    L"The potters sealed witness cones down below, and I need to know which bank of the kiln ran hottest. Could you check them on the stone desk in {0} and tell me?",
    L"The night surveyors used a dial before the clock arrived, and I need the star that marks its zero to fix the guild's maps. Could you read it on the stone desk in {0} and tell me?"};
constexpr const wchar_t *survey=
    L"My charts of {0} are badly out of date. Could you walk into the survey annex there, check the cut stone and bring me back a fresh reading?";
// The provisioner's overdue crews: {0} the floor; outlying, {1} their pack and {2} the working.
constexpr const wchar_t *rescues[2]={
    L"Our last crew is pinned down across the cavern in {0}, and I heard fighting before their lamps went out. Please find them and bring them home.",
    L"The crew I sent supplies to in {0} has gone quiet, and I heard fighting before their lamps went dark. Please find them and bring them home."};
constexpr const wchar_t *outlying=
    L"I sent two scouts into {0}, and they're long overdue. Their {1} should be in the {2}. Please find them and bring them home.";
// {0}, {1}, ... in a notice become the given words.
inline std::wstring fill(const wchar_t *text,std::initializer_list<std::wstring> words) {
    std::wstring out=text;
    int n=0;
    for(const auto &w:words) {
        const std::wstring hole=L"{"+std::to_wstring(n++)+L"}";
        for(size_t at=out.find(hole);at!=std::wstring::npos;at=out.find(hole,at+w.size()))out.replace(at,hole.size(),w);
    }
    return out;
}
inline std::wstring lowered(const wchar_t *s) {
    std::wstring out=s?s:L"";
    if(!out.empty() && out[0]>=L'A' && out[0]<=L'Z')out[0]=wchar_t(out[0]-L'A'+L'a');
    return out;
}
} } }
