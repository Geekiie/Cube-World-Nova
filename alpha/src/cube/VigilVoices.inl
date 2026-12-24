// Original replies for the two optional topics each speaker carries.
// Live host replies about choices and rewards remain in VigilDialogue.
struct Voice {
    const wchar_t *greeting,*subject,*reply,*follow,*answer,*parting;
};
Voice voice(int i,int k,const Record &r) {
    const unsigned s=r.story,q=r.quests;
    switch(i) {
    case 1:
        if(k==Andre)return {
            L"Ah, let me hear how that blade rings.",
            L"Ask about reinforcement",L"I can work a little more steel into it each time. Bring titanite, and try the fit before we finish.",
            L"Ask about coals",L"A coal remembers the heat of its old forge. Find me one and I'll see what it can do with your gems.",
            L"Keep the edge dry. Come back in one piece."};
        if(k==FirstNPC+4)return {
            L"Sit by the fire if you like. I've a few things left to sell.",
            L"Ask about umbral ash",L"Even a handful tells me what its owner kept. Bring the ashes here and I'll lay out new wares.",
            L"Ask about the shrine",L"They all come here in the end, dear. One day a knight, the next a little dust in an apron.",
            L"Keep a few coins for your next visit."};
        if(k==FirstNPC+5)return {
            L"Come closer. This little throne is mine, for all its height.",
            L"Ask about the thrones",L"I sat here of my own will. My fellows have other ideas about giving themselves to fire.",
            L"Ask about the first flame",L"I remember the smell of my cuffs catching. Memory is a stubborn thing in a heap of cinders.",
            L"Go gently down those steps."};
        if(k==FirstNPC+6)return {
            L"Look who made it back! See what I found on my way home.",
            L"Ask about Irithyll",L"The ice on those tiles slips under your fingers. A man in a round suit of iron came along just in time.",
            L"Ask about Loretta",L"She'd have scolded me for those roofs. I wish she could.",
            L"An honest day's trade. Imagine that."};
        if(k==Secondary)return {
            q&Stay?L"I've mended a spot by the fire. Sit a while.":q&Grief?L"What do you say? Shall I take my chances outside?":L"Have you been down to the settlement?",
            L"Ask about Loretta",L"She lived close by the great tree. She kept a light in the window whenever I was late.",
            L"Ask about the rooftops",L"Count the chimney pots. The watchmen count doors, and that gives a thief the better map.",
            L"Mind your pockets on the road."};
        return {
            (s&Kindled)?L"The ash stirs beneath thy feet. What dost thou seek?":L"I tend the fire here. I have waited long for a footfall.",
            L"Ask about the bonfire",L"The sword bends about an empty heart. Set it in the ashes and the roads will kindle again.",
            L"Ask about the thrones",L"Even empty, each seat knows the weight of its lord. I hear the stone settle when one comes home.",
            L"May the little flame keep thee warm."};
    case 2:return {
        q&Cell?L"That rattle! Have you found the gaoler's key?":L"There's someone out there? A word through the bars, friend.",
        L"Ask his name",L"Greirat. I took a thing or two that belonged to a man with a very long memory.",
        L"Ask about the way down",L"Follow the clatter of the chains beneath the tower. The gaoler used to do his rounds down there.",
        L"Leave me a little daylight, will you?"};
    case 3:return {
        L"Up, down, up again. A rather stubborn contraption.",
        L"Ask about the tower",L"Something large is loosing arrows from above. I'd like a friendly word with him.",
        L"Ask about the smoke",L"There's a ledge halfway up. I heard a great roar from over there, then the shutters caught fire.",
        L"Think I'll give it another go."};
    case 4:
        if(k==Secondary)return {
            L"...",L"Offer a greeting",L"Mm.",L"Point to the road",L"... Mm.",L"..."};
        return {
            L"I'm Anri. My companion and I have followed the old road a long way.",
            L"Ask about Horace",L"He saves his breath for the climb. When my nerve fails I listen for his footsteps.",
            L"Ask about the Cathedral",L"We're following the trail of Aldrich. The dead still walk up that hill to his church.",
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
            L"Ask about the cloth",L"It's the corner of a painting. See those three white strokes? That snow still falls.",
            L"Ask about the painter",L"She's waiting for a colour I promised to find her. She has a steady hand, even in that cold.",
            L"I'll keep the scrap safe."};
    case 7:return {
        (q&(Quiet|Tell))?L"Thank you for staying a moment.":L"Have you seen a silent knight down here?",
        L"Ask where they parted",L"Something came rolling down the stair. When I reached the bottom his footsteps were gone.",
        L"Ask about the bridge",L"Look down through the planks. I can see embers moving far beneath us.",
        L"Listen for the rattle on the stairs."};
    case 9:
        if(k==Secondary)return {
            L"The pot's still hot. Sit near the bricks and dry your boots.",
            L"Ask about the soup",L"The trick is to leave it simmering while you nap. A short nap, mind you.",
            L"Ask about the capital",L"An old friend sits there alone. Long ago I gave him my word that I'd come.",
            L"To friends and warm kitchens!"};
        if(k==Tertiary)return {
            L"Softly. I have a charge to watch over in this church.",
            L"Ask about the veil",L"A pilgrim goes where she is sent. An old face beneath a veil goes farther.",
            L"Ask about Anri",L"My masters have chosen a fate for that knight. Would you interfere?",
            L"You have sharp eyes."};
        return {
            (q&Safe)?L"You've made this church a little safer.":L"Did that figure move while I was looking away?",
            L"Ask about Aldrich",L"The trail turns uphill. Something has fouled the white steps beyond the Pontiff.",
            L"Ask about the road",L"Two sets of prints once ran all the way from the fortress. Now I keep turning to look behind me.",
            L"With luck we'll meet again on the steps."};
    case 11:return {
        L"A familiar voice, thank goodness! I seem to have landed in a cell.",
        L"Ask about the lock",L"The old key has a long tooth. I heard a splash as they carried it past the drain.",
        L"Ask about his sword",L"I have kept it dry under my cloak. It was made for one battle only.",
        L"I shall watch for your lantern."};
    case 12:return {
        (r.bosses&bit(12))?L"There's enough left for a last toast.":L"I have come to keep my word.",
        L"Ask about Yhorm",L"He was big enough to carry a kingdom on his back. He tried, too.",
        L"Ask about the promise",L"He gave me a blade and asked that I should stand against him if the day came.",
        L"To the good days, old friend."};
    case 13:return {
        (s&Banner)?L"Have the pilgrims answered the call?":L"Come in out of the wind. I am Emma, and I keep this chapel.",
        L"Ask about the cliff",L"A road once ran beyond the great doors. The bearers still watch the edge for our colours.",
        L"Ask about the prince",L"He used to sit very still in this chapel. Now he keeps to the high rooms with his brother.",
        L"I shall keep watch a little longer."};
    case 20:return {
        (s&End)?L"There is a little warmth left in the air.":L"I can feel the first flame. Wouldst thou have me take it?",
        L"Ask what she sees",L"Far away in the dark, I see a light so small that I could cover it with my hand.",
        L"Ask about the silence",L"The bells have stopped. Now I can hear thy breathing.",
        L"I am here."};
    case 21:case 23:
        if(k!=Secondary)return {
            (s&Pigment)?L"The first brushful has dried. See how deep the colour is?":L"I have linen and brushes. One colour is still missing.",
            L"Ask about the canvas",L"I shall paint a place that's cold and very quiet. Leave space at the edge for a door.",
            L"Ask about her uncle",L"He went looking for the dark pigment. He said I'd know it when I saw it.",
            L"Please come and see it when it's dry."};
        return {
            L"The painter is above us. The knight took away the stairs.",
            L"Ask about the lock",L"He keeps the key close. There's a wheel that will lower the steps when it's turned.",
            L"Ask about the village",L"Men with wings have forgotten how to fly. They scratch at old pictures instead.",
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
        (q&Delivered)?L"A curious thing, remembering your own laugh.":L"Lapp, I think. That's what people call me.",
        L"Ask about the monument",L"They say the names wash clean there. I'd settle for finding mine again.",
        L"Ask about the journey",L"I tied a knot in my cloak for every road I took. I keep finding knots I can't account for.",
        L"Tell me if you find it."};
    case 27:
        if(k==Secondary)return {
            (q&Delivered)?L"You know who I am now. Still willing to walk with me?":L"Haven't we met before?",
            L"Ask about the drop",L"There's a ledge down there. You've my word on it, for what that's worth.",
            L"Ask about his name",L"A name's a fine thing until somebody remembers what you did with it.",
            L"Mind that first step."};
        return {
            (r.bosses&bit(28))?L"I no longer hear his wings.":L"A moment, stranger. There is a great dragon here whom I love dearly.",
            L"Ask about Midir",L"Long ago he swore to keep the dark at bay. It has been eating away at him ever since.",
            L"Ask about the chasm",L"Beyond the bridge is a shaft into the mountain. His wings once shook the very walls.",
            L"Let him remember the light."};
    default:return {L"...",L"Wait",L"...",L"Listen",L"...",L"..."};
    }
}
