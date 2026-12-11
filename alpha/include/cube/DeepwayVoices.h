#pragma once
#include "cube/StreetExchanges.h"
#include "cube/RaceIds.h"
#include "cube/CreatureIds.h"
#include "cube/CampAid.h"

namespace cube { namespace deepway_voices {
// The index is the saved floor look, not its position in the current deck.
// Five independently spoken lines per entry: four alternating turns and a greeting.
struct Scene { int look; const wchar_t *say[4]; const wchar_t *greeting; };
inline constexpr Scene scenes[]={
    {0,{L"Hold my sleeve still. The thorn's gone clean through it.",L"That's my sleeve. You've sewn us together.",L"Oh. Well, don't go anywhere.",L"I'd love to see how."},L"Mind my needle a moment? I've still got half a hedge in this cuff."},
    {4,{L"I slept through the watch change.",L"How? That drip landed on my forehead all night.",L"I moved my bedroll six inches.",L"You might have moved mine too."},L"I've had one dry hour of sleep since we got here. Come sit. You can have the dry half."},
    {8,{L"I saw your light moving and followed it.",L"My lamp hasn't left my belt.",L"Then I spent half the evening politely keeping up with a beetle.",L"Was it good company?"},L"I keep thinking someone's brought another lantern. Then it flies off."},
    {9,{L"Does my pack smell like mushrooms?",L"Your pack? I can smell you from here.",L"I only packed three caps.",L"You packed them on top of my clean shirt."},L"If you find a clean pot, I'll trade you supper. Everything I've got tastes of caps already."},
    {10,{L"Is there still chalk in my hair?",L"Which bit was grey to start with?",L"Oh, very kind. Give me your comb.",L"Here. Yours snapped on the climb."},L"Can you shake this cloak out over there? Last time I did it here the tea turned white."},
    {11,{L"Keep the jar open, will you?",L"You aren't taking one home?",L"No. One crawled inside while I was drawing them.",L"There she goes. Put her in the picture twice."},L"I left my lamp packed for a bit. My eyes have finally found their way around."},
    {12,{L"Give me a hand with this boot.",L"Why are you holding the lace and standing barefoot?",L"The bank kept the rest of it.",L"Sit down. If we pull together we'll get it back."},L"Can I lean on your shoulder a moment? I'd rather get this boot on before I step in the mud again."},
    {13,{L"Could you turn this sleeve inside out for me?",L"It's stuck to your arm.",L"I leant on the amber thinking it was stone.",L"I'll warm the seam. Try not to lean on me."},L"I brought a brush for fossils. I should have brought another for my sticky fingers."},
    {17,{L"Has that knocking stopped?",L"No. I just put the pot down.",L"That was my spoon hitting the lid all this time?",L"Every step since the mill."},L"I used to fix clockwork. After a day in here I'd rather mend socks."},
    {18,{L"My float hasn't moved in an hour.",L"Did you put any bait on?",L"I was enjoying the quiet.",L"Slide over. I can fish like that."},L"You can sit on the dry end. I'm seeing how long I can go without making a ripple."},
    {24,{L"Who took the buckle off my pack?",L"Check the little boot prints by your pillow.",L"They left me a button.",L"You came out ahead. That's a fine button."},L"Would you mind standing on my pack strap? The buckle keeps going missing when I look away."},
    {25,{L"Can I take off my hat yet?",L"Only one left hanging on to it.",L"Don't laugh. I can feel its toes.",L"I'm not laughing. I'm trying not to wake it."},L"If you need me to look up, give me a second. There's a bat asleep on my brim."},
    {26,{L"My lamp keeps drawing beetles into the soup.",L"Move it over by my boots.",L"You'll be picking them out till morning.",L"Better the boots. They don't taste good either way."},L"I can hold your lamp while you eat. I've worked out how far away the beetles like it."},
    {27,{L"Did you salt these potatoes?",L"All I did was put them down.",L"Right. I'll peel the next lot in my lap.",L"Pass me one. Saves bringing the shaker."},L"I'm counting our water again. My mouth dries out every time I look at the ground."},
    {28,{L"Was that you calling from the bank?",L"I was tying the boat. What did I say?",L"Sounded like my name.",L"Next time I'll whistle. There's no mistaking my terrible whistle."},L"Wait until I've tied this knot. The last person who held the rope got dragged in up to the waist."},
    {33,{L"My cloak's caught again.",L"Stand still. Tugging tightens it.",L"I know. I was trying to reach you.",L"Well, now you've caught me as well."},L"I've folded my cloak into my pack. I'd rather be cold than untangle it again."},
    {34,{L"My little one asked me for a blue stone.",L"Is that why you've been turning each one over?",L"She drew the exact shade on the letter.",L"Give me half the pile. I remember that blue."},L"I keep wrapping this little geode up, then unwrapping it for another look."},
    {35,{L"I keep wanting to apologize for my boots.",L"Who to?",L"I don't know. Everyone buried here, I suppose.",L"Then walk with me. We'll make one racket between us."},L"Could you talk a little louder? I've been whispering so long I've started to scare myself."},
    {44,{L"Why is your kettle tied to that pole?",L"I burnt my fingers the last time.",L"Tea's ready then?",L"Tea's been ready. Getting it back is the clever bit."},L"Take the outside handle. The one facing the lava bit me straight through my glove."},
    {45,{L"Can you get this knot undone?",L"It's frozen. Breathe on it with me.",L"We must look ridiculous.",L"The knot doesn't seem impressed either."},L"Come warm your hands. Mine only started working again when I stopped pretending I was fine."},
    {47,{L"There are little fish in my satchel.",L"How many?",L"Three. I only fell in for a second.",L"Tip them back. Maybe the fourth one's waiting."},L"Would you hold this map while I wring it out? The squares used to line up."},
    {49,{L"Is that your purple scarf?",L"It was white when we came in.",L"I was going to ask who dyed it.",L"If the spores keep at it, I'll have a set."},L"Give your collar a shake before you sit down. You brought a cloud in with you."},
    {52,{L"There's the tapping again.",L"Want to go see?",L"Not particularly. I'd like you to hear it too.",L"All right. I'm listening."},L"I'm trying to tell the difference between old timber settling and someone working down here."},
    {53,{L"Don't wipe your lenses on your shirt.",L"Too late. What have I done?",L"Ground glass in the threads. Here, take my spare.",L"Keep a hand on my elbow till they're on."},L"Take my cloth if you've got grit in your eyes. I saved this corner for exactly that."},
    {64,{L"Does this coral cut look deep?",L"Hold still. Mostly you've torn your glove.",L"Just mended that.",L"Then you're already practiced."},L"I'm filing down a snag on my buckle. One more scrape and my good rope's finished."},
    {65,{L"Was it you holding the green light?",L"I've got the yellow one. Come sit by me.",L"Can we tie our packs together tomorrow?",L"I was just going to ask."},L"I've started calling out names before I follow a light. You can borrow my whistle."},
    {67,{L"Could you give me a hand with this stool?",L"That's a cup. Turn it over.",L"Well, it held me up.",L"Let's finish lunch before its owner wants a drink."},L"I thought I could lift that cup with one hand. My wrist disagreed."},
    {68,{L"I drew an arrow on this side, didn't I?",L"You drew a little cow.",L"It's a bull. The horns point the way we came.",L"Good. I was beginning to doubt either of us could draw an arrow."},L"I've got a map for the way out. I draw better when I stop walking."},
    {71,{L"Why'd you duck? I didn't see a thread.",L"My eyebrow did.",L"Still there?",L"The thread, yes. I'm less sure about the eyebrow."},L"I could use another set of eyes. I've got a thread across my face and I can't see the end."},
    {72,{L"You're pressing flowers again?",L"Just this one. It looked black till I held it against the page.",L"What is it now?",L"Give your eyes a moment. It's violet."},L"Leave your lamp low a moment. I want to see the colour of this leaf for myself."},
    {76,{L"Could you hum that note again?",L"I didn't hum. My mug touched the crystal.",L"May I try?",L"Gently. It's the last mug with a handle."},L"I can still feel that note in my fingertips. Here, steady my mug a second."},
    {77,{L"How long until the bread's done?",L"Lift it off. Now.",L"That was quick.",L"So was the last one. We ate around the coal."},L"Keep your water in the shade of the pack. I made tea by accident."},
    {78,{L"I'd like to leave something here.",L"A coin?",L"No. My father used to leave flowers.",L"There's a ribbon on my pack. He'd have liked that."},L"Would you sit a minute? I'd rather have company while the last candle burns."},
    {81,{L"I thought that was a fallen tree.",L"The tooth marks ought to have given it away.",L"I was standing inside one of them.",L"Stay there a second. I want to draw the scale properly."},L"Could you stand by the bone for my sketch? Nobody at home will believe how big it is."},
    {85,{L"Why did you pack garlic?",L"For the stew.",L"That's an awful lot for one pot.",L"I like a well-seasoned stew. Hand me another clove."},L"I said I'd take first watch. I'd quite like a little conversation to keep me awake."},
    {87,{L"Did you put that book back where you found it?",L"I marked the shelf with my finger.",L"You're using both hands to carry it.",L"Ah. Would you mind staying here till I've worked it out?"},L"I've been drying pages one at a time. Clean hands? Good. Hold these flat for me."},
    {95,{L"My pack's frozen to the floor.",L"Leave it a bit. Sit on mine.",L"Then we'll have two stuck packs.",L"At least we'll be sitting down."},L"If my teeth start chattering, keep talking. I'm listening."},
    {96,{L"The rope went tight while you were sleeping.",L"Did something pull?",L"I wrapped it round my foot in my sleep.",L"Then I'm glad I didn't haul you in."},L"Could you coil that end clear of our feet? I don't want anyone pulled into the deep."},
    {98,{L"Think this little piece fell all the way from the sky?",L"Why else would you be carrying it in your best sock?",L"I hadn't thought past picking it up.",L"Keep it. I've got a spare pair."},L"I came down for iron and now my best sock is full of little black stones."},
    {99,{L"Feel that through the root?",L"I thought it was your foot tapping.",L"I took my feet off.",L"Stay a little longer. I'd like to feel it again."},L"I sat here to rest and put my hand on the root. I haven't quite wanted to move it yet."},
    {6,{L"Stop patting the dust off your coat.",L"I'm not. It's the puffballs behind me.",L"Move your stool over here.",L"I'll bring the pot. Supper tastes dusty enough already."},L"Shake your blanket out away from the fire. I sneezed the lid clean off the kettle."},
    {22,{L"Where did you find a dry step?",L"Look at the old water mark. Two steps up from there.",L"Room for another pair of boots?",L"If you put your socks in the pot with mine."},L"Those pale lines are where the water used to stand. I keep my bedding above them."},
    {39,{L"I heard someone ask for a cup.",L"That was you asking me earlier.",L"Did I sound that thirsty?",L"Here. You still do."},L"If you hear us calling from further in, wait for the second voice. The first one's usually the wall."},
    {40,{L"Why walk all the way around?",L"I tried cutting down the shale. See the seat of my trousers?",L"The long way, then.",L"Pass me that needle first."},L"We followed one shelf round instead of scrambling up each little face. Still had breath to talk at the top."},
    {48,{L"You said it would tick six times.",L"It did. The seventh was my spoon.",L"What was the eighth?",L"Your teeth. Have some stew."},L"We count the ticks when we can't sleep down here. I have yet to agree with anyone on the number."},
    {55,{L"I put my bread by the forge to warm it.",L"I can smell it from here.",L"So can I. Lend me your tongs.",L"They're holding my bread."},L"Nobody here carries dry kindling. Bread's another matter. Keep an eye on it."},
    {57,{L"You could split that log for the fire.",L"You can hit it first.",L"Someone already broke an axe on it.",L"Mine. That's why I offered."},L"I carried a piece of that old forest for half a morning before I admitted it was a rock."},
    {60,{L"That's a fine lamp on the far bank.",L"Cover ours a moment.",L"Oh. Just the one lamp, then.",L"One's plenty. Come sit where the water's still."},L"I nearly waved at my own reflection across the water. The others would have waved back to be polite."},
    {75,{L"I can't see the far shore.",L"Try closing the lantern.",L"I can hear it now.",L"That's enough to tell which way we're facing."},L"Listen from here. The water comes back off the rock a little later on one side."},
    {83,{L"Did you hear the stone after you touched it?",L"I was watching the light.",L"Next time I'll watch. You listen.",L"Deal. I've only got the one pair of eyes."},L"Stand a little to one side of a woken stone. It's easier to see where the lights are going."},
    {89,{L"Has that star moved since supper?",L"You've been sitting on the other side of the fire.",L"Oh. I'll move back.",L"Take your bowl this time."},L"My sketch has two moons in it. I changed seats halfway through drawing it."},
    {93,{L"I wouldn't sit up there if I were you.",L"Do you think it's cursed?",L"I think that bit would go straight through your coat.",L"Room on the bench?"},L"I gave the high seat a miss. This bench is made of wood and all the nails are in straight."},
    {-1,{L"Who repacked the medical bag?",L"I did. The bandages kept getting wet underneath.",L"I spent an age looking for one.",L"Top pocket now. You can reach it without taking the pack off."},L"I've made room by the fire. Stay a minute if you've come off a long watch."},
    {-1,{L"I can take the next watch.",L"You took mine yesterday.",L"You couldn't stand on that foot yesterday.",L"I can sit on watch just fine. Go get some sleep."},L"I'm taking the next watch. Could you leave the lamp within reach?"},
    {-1,{L"Could you loosen that wrap a little?",L"Here or by your heel?",L"There. I can feel my toes again.",L"Good. We can wait till you're ready."},L"I'm waiting for the feeling to come back to my foot. The others have been good about it."},
    {-1,{L"Did you leave supper for the last pair?",L"There's a bowl under the lid.",L"Two spoons?",L"Two spoons. I remember what it was like coming back hungry."},L"I've put some supper aside. You've got time to catch your breath."}
};
constexpr int Count=int(sizeof(scenes)/sizeof(scenes[0])), Local=Count-4;
inline int scene(int look,unsigned key,bool wounded) {
    if(wounded && key%3!=0)return Local+1+int((key>>5)&1);
    if(key%4!=0)for(int i=0;i<Local;++i)if(scenes[i].look==look)return i;
    return Local+int((key>>4)%2)+(key%7==0?2:0);
}

// Patch 755 (the player: two adventurers at one fire "both also said the exact same text"): a person at a camp
// speaks for themselves. Each has their own words by their people and by their calling, beside the floor's own
// greeting above, and no two people within earshot of each other are given the same line at the same time.
inline constexpr const wchar_t *elf[]={
    L"I counted the rings on a root down here. It's older than my grandmother, and she still corrects my posture.",
    L"Would you look at my ear? Something bit the tip, and I can't see that far round.",
    L"I miss leaves. I've started saying good morning to the moss.",
    L"Everyone says elves see in the dark. I walked into the same rock twice before lunch.",
    L"I braided my hair to keep it out of the fire. Now there's a twig in the braid and I've grown fond of it.",
    L"I heard your boots a long way off. It's a comfort, honestly. Most things down here don't wear any."};
inline constexpr const wchar_t *human[]={
    L"I promised I'd write home every week. So far I've got 'Dear Mum, it's dark,' three times.",
    L"Is it morning up top? I've been guessing by how hungry I am.",
    L"I keep reaching for my hat when I stand up. There's no sun to keep off, but my hand doesn't know that.",
    L"My sister bet me a week's chores I'd be home in two days. I'm staying down here out of spite.",
    L"I've worn through one sock and I'm rationing the other.",
    L"Somebody told me to pack light. I'd give a good deal for the pillow I left behind."};
inline constexpr const wchar_t *goblin[]={
    L"Don't sit on that sack. It's all my best finds, and one of them is sharp.",
    L"I fixed the kettle with a spoon. Now we're a spoon short, but the kettle whistles two notes.",
    L"Tall folk always put the good shelves up high. Down here everything's low. I might stay.",
    L"I'll swap you a button for a look at your knife. No? Two buttons. They're nearly a pair.",
    L"I've been sharpening this since supper. It was a bigger sword when I started.",
    L"Somebody keeps moving my boots nearer the fire. I think they're being kind. I think they're also hinting."};
inline constexpr const wchar_t *lizard[]={
    L"Shift over a little? You're sitting on the warm stone, and I'm the one who needs it.",
    L"I shed a claw on the climb. If you find it, it isn't treasure. Well. Keep it if you like it.",
    L"Everyone else complains about the cold. I just go quiet and slow. Nudge me if I stop halfway through a sentence.",
    L"My tail knocked the pot over again. It's very sorry. I'm less sorry. It was only turnip.",
    L"I tasted this fire on the air from three bends away. That's how I found my way back. Twice.",
    L"Don't worry if I don't blink. I'm listening."};
inline constexpr const wchar_t *dwarf[]={
    L"Knock on that wall for me. No, lower. Hear it? Solid all the way through. Lovely.",
    L"I combed a pebble out of my beard this morning. I've no idea how long it had been lodging there.",
    L"They said I'd feel at home underground. I do. That's why I'm complaining about the roof.",
    L"I brought one barrel for the whole trip. It lasted as far as the first landing.",
    L"My mother dug further than this before breakfast. She'd want to know why I stopped.",
    L"Hold the lamp to this pick, would you? I want to see if that's a chip or a crumb."};
inline constexpr const wchar_t *orc[]={
    L"I asked for a second helping and they handed me the pot. I think they meant it kindly.",
    L"Careful where you sit. I cracked that log just leaning on it.",
    L"They gave me the heavy pack because I didn't ask what was in it. It's the kettle. And the other kettle.",
    L"I hum when I walk, and it comes back off the rock as a growl. I've been frightening myself all day.",
    L"I can carry you over the next stream if you like. I carried the last three and nobody's complained yet.",
    L"Small fire, this. Back home we'd call it a candle. It's a nice candle."};
inline constexpr const wchar_t *frog[]={
    L"Somewhere properly damp at last. The others keep drying my bedroll. I keep wetting it again.",
    L"I sit a little back from the fire. It's lovely to look at, but my skin has opinions.",
    L"I sang this evening and something sang back from the pool. Nice voice. I didn't ask whose.",
    L"Was that a fly? Sorry. I lose the thread of things when there's a fly.",
    L"I jumped the stream instead of taking the bridge. They've asked me to stop showing off.",
    L"Splash a little water on my back if you pass the bucket. No, really. It's the polite thing where I'm from."};
inline constexpr const wchar_t *warrior[]={
    L"If something follows you back to this fire, shout. I've been sitting long enough to want the exercise.",
    L"I'm knocking the dents out of this. Each one's a story, and most of the stories are me not ducking.",
    L"Stand behind me if it comes to it. That's what the shoulders are for.",
    L"I've oiled these straps twice tonight. It's that, or think about what's past the lamplight.",
    L"Trouble near this fire is my trouble too. Just don't lead it far. I'm not built for running."};
inline constexpr const wchar_t *ranger[]={
    L"I've an arrow in one hand and my supper in the other. Call out if you need the arrow.",
    L"I counted my arrows after the last scrap and came out one over. I'm trying not to think whose it is.",
    L"I can cover you from here to about that far rock. Past that you're on your own, and I'll feel bad about it.",
    L"Don't step on those. I'm fletching, and feathers travel.",
    L"I scratch the ways I've walked. A mark at shoulder height is me saying it was fine yesterday."};
inline constexpr const wchar_t *mage[]={
    L"I lit the fire with a word, and then spent an hour getting it small enough to cook on.",
    L"Fight close to the fire and I'll lend a hand. Fight far off and I'll lend my good wishes.",
    L"Mind the book. The damp's got into it, and two of the pages have started agreeing with each other.",
    L"I keep a little light in my sleeve for reading. It's sulking, so I'm reading by the fire like everyone else.",
    L"Don't stand in front of me if something comes. I point first and say sorry after."};
inline constexpr const wchar_t *rogue[]={
    L"I wasn't going through your pack. I was admiring the knots. Lovely knots.",
    L"If you get into a scrap near here, I'll come. You won't see me come, but I'll be there.",
    L"I've found three ways out of this cavern, and I'm sitting nearest the best one.",
    L"It's sharp enough. I only test it on my thumb when nobody's watching. You weren't watching.",
    L"I walk quiet out of habit. Cough or something when you come up behind me. I startle badly."};
inline constexpr const wchar_t *hurt[]={
    L"I'm taking the next watch. Could you leave the lamp within reach?",
    L"I'm waiting for the feeling to come back to my foot. The others have been good about it.",
    L"Don't look at the bandage. It's mostly my spare shirt, and it was a good shirt.",
    L"I can still keep watch sitting down. I've got very good at sitting down.",
    L"If you're going on past the lamps, go careful. I went quick, and look at me.",
    L"It only hurts when I laugh, so of course everyone's been funny all evening."};
// A speaker: its creature id, race (RaceIds.h), calling (ClassType) and whether it is of a party in trouble.
struct Voice { long long id; int race, calling; bool wounded; };
constexpr int MostLines=24, Earshot=12;
// Every line this speaker might say this minute, the likeliest first (at most MostLines).
inline int lines(const Voice &v,int look,unsigned round,const wchar_t **out) {
    int n=0;
    auto add=[&](const wchar_t *const *from,int count){for(int i=0;i<count && n<MostLines;++i)out[n++]=from[i];};
    if(v.wounded)add(hurt,int(sizeof(hurt)/sizeof(*hurt)));
    else {
        switch(v.race) {
        case RaceElfMale: case RaceElfFemale: add(elf,6); break;
        case RaceHumanMale: case RaceHumanFemale: add(human,6); break;
        case RaceGoblinMale: case RaceGoblinFemale: add(goblin,6); break;
        case RaceLizardmanMale: case RaceLizardmanFemale: add(lizard,6); break;
        case RaceDwarfMale: case RaceDwarfFemale: add(dwarf,6); break;
        case RaceOrcMale: case RaceOrcFemale: add(orc,6); break;
        case RaceFrogmanMale: case RaceFrogmanFemale: add(frog,6); break;
        default: break;
        }
        switch(v.calling) {
        case ClassWarrior: add(warrior,5); break;
        case ClassRanger: add(ranger,5); break;
        case ClassMage: add(mage,5); break;
        case ClassRogue: add(rogue,5); break;
        default: break;
        }
        // The floor's own greeting is one of theirs too.
        for(int i=0;i<Local && n<MostLines;++i)if(scenes[i].look==look){out[n++]=scenes[i].greeting;break;}
    }
    // Their own lines in an order of their own, new each minute.
    unsigned s=(unsigned(v.id)*2654435761u)^(unsigned(v.id>>32)*40503u)^(round*2246822519u);
    if(!s)s=1u;
    for(int i=n-1;i>0;--i) {
        s^=s<<13;s^=s>>17;s^=s<<5;
        const int j=int(s%unsigned(i+1));
        const wchar_t *t=out[i];out[i]=out[j];out[j]=t;
    }
    // Any camp's words come after them, for a crowd that has used the rest up.
    if(n<MostLines)out[n++]=scenes[Local].greeting;
    if(n<MostLines)out[n++]=scenes[Local+3].greeting;
    return n;
}
// What `self` says with these others in earshot (at most Earshot are counted). The speakers take their lines
// in the order of their ids, each the first of its own that nobody before it has taken, so the answer is the
// same whoever is asked first.
inline const wchar_t *greeting(const Voice &self,const Voice *others,int count,int look,unsigned round) {
    Voice camp[Earshot+1];
    int n=0;
    for(int i=0;i<count && n<Earshot;++i)if(others[i].id<self.id)camp[n++]=others[i];
    for(int i=1;i<n;++i)for(int j=i;j>0 && camp[j].id<camp[j-1].id;--j){const Voice t=camp[j];camp[j]=camp[j-1];camp[j-1]=t;}
    camp[n++]=self;
    const wchar_t *taken[Earshot+1];
    for(int k=0;k<n;++k) {
        const wchar_t *own[MostLines];
        const int total=lines(camp[k],look,round,own);
        const wchar_t *pick=total?own[0]:scenes[Local].greeting;
        for(int i=0;i<total;++i) {
            bool used=false;
            for(int t=0;t<k;++t)if(taken[t]==own[i]){used=true;break;}
            if(!used){pick=own[i];break;}
        }
        taken[k]=pick;
    }
    return taken[n-1];
}
// Patch 755: what a camp's adventurer calls out on reaching a traveler's fight, on going back to the fire
// when it is won, and on going back worn down (CampAid.h; `pick` is the host's draw).
inline const wchar_t *call(int cue,int calling,int pick) {
    static const wchar_t *const joined[4][2]={
        {L"Behind me if you need a breath. I've got the front.",L"Room for one more? Good. I was going stiff by that fire."},
        {L"Keep it busy. I'll put one where it isn't looking.",L"I heard that from the fire. Which one's bothering you?"},
        {L"Step left a little. I'd rather not singe a friend.",L"You've been making a racket. Let me help you finish it."},
        {L"Don't mind me. I'll be round the back of it.",L"Hold its eyes for me. I only need a second."}};
    static const wchar_t *const anyone[]={L"I heard you from the fire. Thought you'd want company.",L"Hold on, I'm with you!"};
    static const wchar_t *const done[]={
        L"That's the last of it. The kettle's still on if you want to sit.",
        L"Back to the fire for me. Shout if anything else follows you in.",
        L"Good work. I'll go and see what's left of my supper.",
        L"You'd have managed. Still, it was nice to stretch."};
    static const wchar_t *const spent[]={
        L"That's my limit. I'm going back to the fire while I can still walk.",
        L"I'm no use to you bleeding. Back to camp for me.",
        L"That one hits harder than I do. I'm going to sit down before I fall down.",
        L"I need a bowl of something hot. I'll come out again when my hands stop shaking."};
    const unsigned p=unsigned(pick);
    if(cue==camp_aid::Joined) {
        if(calling>=ClassWarrior && calling<=ClassRogue && p%5u!=4u)return joined[calling-ClassWarrior][(p>>3)&1u];
        return anyone[(p>>3)&1u];
    }
    return cue==camp_aid::Spent?spent[(p>>3)&3u]:done[(p>>3)&3u];
}
} }
