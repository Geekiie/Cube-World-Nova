// Original replies for the two optional topics each speaker carries.
// Live host replies about choices and rewards remain in VigilDialogue.
struct Voice {
    const wchar_t *greeting,*subject,*reply,*follow,*answer,*parting;
};
Voice voice(int i,int k,const Record &r) {
    const unsigned s=r.story,q=r.quests;
    switch(i) {
    case 1:
        if(k==Borin)return {
            L"Ah, let me hear how that blade rings.",
            L"Ask about reinforcement",L"Bring me some sunsteel. Try the fit before I set the last rivet.",
            L"Ask about coals",L"A coal remembers the heat of its old forge. Find me one and I'll see what it can do with your gems.",
            L"Keep the edge dry. Come back in one piece."};
        if(k==FirstNPC+4)return {
            L"Sit by the fire if you like. I've a few things left to sell.",
            L"Ask about trade dust",L"Each caravan mixes its own trade dust. Bring a pinch and I can match it to a crate.",
            L"Ask about Hearthstead",L"After the glassworks shut down, we turned the sorting house into a market.",
            L"Keep a few coins for your next visit."};
        if(k==FirstNPC+5)return {
            L"I built this seat myself. One day I will get round to shortening the legs.",
            L"Ask about the seals",L"The keepers took their seals with them. Warm the wax a little if one refuses to fit.",
            L"Ask about the Sunforge",L"The first day I worked there, I scorched both cuffs. Good thing my sister was a tailor.",
            L"Go gently down those steps."};
        if(k==FirstNPC+6)return {
            L"Look who made it back! See what I found on my way home.",
            L"Ask about Shivergate",!(q&(Armour|Buckle))?
                L"There wasn't a watchman left on the roofs. Brought back more than I could carry.":
                L"The ice on those tiles slips under your fingers. A man in a round suit of iron came along just in time.",
            L"Ask about Merrin",L"She'd have scolded me for those roofs. I wish she could.",
            L"An honest day's trade. Imagine that."};
        if(k==Secondary)return {
            q&Stay?L"I've mended a spot by the fire. Sit a while.":q&Grief?L"What do you say? Shall I take my chances outside?":L"Have you been down to the settlement?",
            L"Ask about Merrin",L"She lived close by the great tree. She kept a light in the window whenever I was late.",
            L"Ask about the rooftops",L"Count the chimney pots. The watchmen count doors, and that gives a thief the better map.",
            L"Mind your pockets on the road."};
        return {
            (s&Kindled)?L"Listen. Even the little bells ring again.":
                (s&Sword)?L"That little rattle... Is that my orchard bell?":L"Nia, town lamplighter. Come warm your hands.",
            L"Ask about the lamps",L"Some travellers leave a wick burning out in the hills. Sit by one and fill your flask.",
            L"Ask about the guilds",L"Reedwatch, Starwell, Copperdeep and the Cloud Library each sent a bell and a seal. We still keep their seats.",
            L"Take a spare wick. The roads get dark."};
    case 2:return {
        q&Cell?L"That rattle! Have you found the gaoler's key?":L"There's someone out there? A word through the bars, friend.",
        L"Ask his name",L"Pip. I took a thing or two that belonged to a man with a very long memory.",
        L"Ask about the way down",L"Follow the clatter of the chains beneath the tower. The gaoler used to do his rounds down there.",
        L"Leave me a little daylight, will you?"};
    case 3:return {
        L"Up, down, up again. A rather stubborn contraption.",
        L"Ask about the tower",L"The boars have learned to shake the trees. An apple knocked my visor shut.",
        L"Ask about the smoke",L"There's a ledge halfway up. I saw a calf with coals on its back. The shutters caught fire when it brushed past.",
        L"Think I'll give it another go."};
    case 4:
        if(k==Secondary)return {
            (q&Tell)?L"Skye told me what happened by the lake.":L"Wynn. I mind the packs while Skye follows the tracks.",
            L"Ask about his stag",L"Short a tine on the left. I wrapped it in red thread the day we found him.",
            L"Ask about the trail",(q&Tell)?L"It all ends at Copperlake.":L"Skye knows the Chalk Warrens. She'll find his tracks there.",
            L"Safe footing."};
        return {
            (q&Tell)?L"We used to walk for miles in the sound of that harness.":L"I'm Skye. This is Wynn. Our pack stag bolted on the road.",
            L"Ask about the stag",L"Redthread carried our packs for nine winters. One breath of that lake mist and he turned his antlers on us.",
            L"Ask about the Abbey",(r.bosses&bit(10))?
                L"The bell ringer at Saltglass Abbey sent word. Orra's cloud has lifted at last.":
                L"We're following the trail of Orra. The dead still walk up that hill to his church.",
            L"Perhaps we'll share another fire."};
    case 5:
        if(k==Secondary)return {
            q&Armour?L"Ah! The sun on my visor at last.":L"Hello up there! Could you spare a moment for a knight in a well?",
            L"Ask what happened",L"I took off my armour for a good wash. I heard a chuckle behind me, and then a splash.",
            L"Ask about the thief",L"There's a man who knows these galleries very well. If you hear that laugh, hold on to your purse.",
            L"Thank you for stopping. The echoes make poor company."};
        if(k==Tertiary)return {
            L"Just the sort of discerning customer I was hoping to see.",
            L"Ask about the gallery",L"Mind the floor. Some of these passages have a way of dropping out from under you.",
            L"Ask about the well",L"A voice from a well? Must have been a very deep conversation.",
            L"No grudges between friends."};
        return {
            L"Hold out your hand. Can you feel the cold coming off this scrap?",
            L"Ask about the cloth",
                L"See those white stitches? Each one marks a winter my niece spent drawing maps at the mill.",
            L"Ask about the painter",L"I promised her blue ink. Dialback rolled right through my flowers in Sundial Court. Look for the gold rings on his scales.",
            L"Mind the stitches."};
    case 7:return {
        (q&(Quiet|Tell))?L"Thank you for staying a moment.":L"Have you seen our stag? Red thread on the left antler. He used to come when I whistled.",
        L"Ask where they parted",L"His hooves slipped on those stairs. I heard him scramble to his feet, then nothing.",
        L"Ask about the bridge",
            L"I found a twist of red wool caught on the last post. One of Wynn's knots, still tight.",
        L"Listen for the rattle on the stairs."};
    case 9:
        if(k==Secondary)return {
            L"The pot's still hot. Sit near the bricks and dry your boots.",
            L"Ask about the soup",L"The trick is to leave it simmering while you nap. A short nap, mind you.",
            L"Ask about Copperdeep",L"Brann hauled ore to the foundry. Those hot plates on his back have burned right through his harness.",
            L"To friends and warm kitchens!"};
        if(k==Tertiary)return {
            L"Softly. I have a charge to watch over in this church.",
            L"Ask about the veil",L"A pilgrim goes where the order sends him. An old face beneath a veil goes farther.",
            L"Ask about Skye",L"My masters have chosen a fate for Skye. Would you interfere?",
            L"You have sharp eyes."};
        return {
            (q&Safe)?L"You've made this church a little safer.":L"Did that figure move while I was looking away?",
            L"Ask about Orra",(r.bosses&bit(10)?
                L"Pilgrims have started taking flowers back to Starwell. It's been years since they could.":
                L"I've seen the letters they send from Starwell. The ink runs right off the paper when Orra draws near."),
            L"Ask about the road",L"I keep hearing hooves on the flagstones. Just the echo of my boots, I suppose.",
            L"With luck we'll meet again on the steps."};
    case 11:return {
        L"A familiar voice, thank goodness! I seem to have landed in a cell.",
        L"Ask about the lock",L"The old key has a long tooth. I heard a splash as they carried it past the drain.",
        L"Ask about his sword",L"I have kept it dry under my cloak. It was made for one battle only.",
        L"I shall watch for your lantern."};
    case 12:return {
        (r.bosses&bit(12))?L"There's enough left for a last toast.":L"I promised Brann I would come back.",
        L"Ask about Brann",L"He could lift a whole ore cart with his tusks. At lunchtime he'd take one apple from my palm.",
        L"Ask about the promise",L"I swore to my old crew that I'd stop him if the heat ever drove him mad.",
        L"To the good days, old friend."};
    case 13:
        return {
            (r.bosses&bit(13))?L"Can you hear our choir practising again?":
                (s&Basin)?L"Careful. A thread of red silk caught on the door this morning.":
                L"I am Elsa, keeper of this chapel. Mind the little ribbons on the floor.",
            L"Ask about the basin",L"When we set the bowl by the statue, the water would tremble a moment before every bell.",
            L"Ask about the ribbons",L"We tied them to the bells on feast days. One spring a mantis spun a nest among them.",
            L"Watch your step on those tiles."};
    case 20:return {
        L"The smoke's clearing. I can see all the way down to the river.",
        L"Ask what she sees",L"Far away in the dark, I see a light so small that I could cover it with my hand.",
        L"Ask about the silence",L"The bells have stopped. Now I can hear the river again.",
        L"I am here."};
    case 21:case 23:
        if(k!=Secondary)return {
            (s&Pigment)?L"The first brushful has dried. See how deep the colour is?":L"I have linen and brushes. One colour is still missing.",
            L"Ask about the map",L"The mill fits along the river here. I still need to draw a wheel and a little footbridge.",
            L"Ask about her uncle",L"Uncle Fenric presses midnight flowers for ink. His last letter had a blue paw print on it.",
            L"Please come and see it when it's dry."};
        return {
            (s&Stairs)?L"Listen to those feet on the stairs!":
                (s&Contraption)?L"That silver key! You found it!":L"A Slate Prowler ran off with the key to our library stairs.",
            L"Ask about the lock",(s&Stairs)?L"The steps used to stick. A little oil did the trick.":
                L"Fit the key into the crank here in Frostleaf Vale. Turn the wheel and the steps will come down.",
            L"Ask about the village",L"The jackdaws collect anything shiny. Each spring we find a few more spoons in the rafters.",
            L"Go carefully in the snow."};
    case 22:return {
        L"Walk slowly. There are graves under the ice.",
        L"Ask about the grave",L"A wolf still knows the way here, even when the snow buries every marker.",
        L"Ask about the flowers",L"Under the frost they keep their colour. I saw a blue one yesterday.",
        L"Watch for cracks."};
    case 24:
        if(k==FirstNPC+4)return {
            L"Looking for something that survived the fall? Come see.",
            L"Ask about the ruins",L"One street fell across another. My front step was the top of someone's chimney.",
            L"Ask about the light",L"If it has wings and shines like the sun, get under a roof.",
            L"Don't go stepping off the edge for a bargain."};
        [[fallthrough]];
    case 26:return {
        (q&Delivered)?L"A curious thing, remembering your own laugh.":L"Reeve, I think. That's what people call me.",
        L"Ask about the monument",
            L"There is a list of names cut into the stone at Cairn Rise. I'd like to trace mine with a finger.",
        L"Ask about the journey",L"I tied a knot in my cloak for every road I took. I keep finding knots I can't account for.",
        L"Tell me if you find it."};
    case 27:
        if(k==Secondary)return {
            (q&Delivered)?L"You know who I am now. Still willing to walk with me?":L"Haven't we met before?",
            L"Ask about the drop",L"There's a ledge down there. You've my word on it, for what that's worth.",
            L"Ask about his name",L"A name's a fine thing until somebody remembers what you did with it.",
            L"Mind that first step."};
        return {
            (r.bosses&bit(28))?L"I no longer hear his wings.":
                (s&Bridge)?L"The chains have fallen quiet. I can hear Nightfin down in the rift.":
                L"Nightfin used to roost on my roof. Now one of his brood is tangled in the bridge chains.",
            L"Ask about Nightfin",L"He ate something strange at the bottom of the rift. Now he chases anything that moves.",
            L"Ask about the chasm",L"Beyond the bridge is a shaft into the mountain. His wings once shook the very walls.",
            L"Be careful on those steps."};
    default:return {L"...",L"Wait",L"...",L"Listen",L"...",L"..."};
    }
}
