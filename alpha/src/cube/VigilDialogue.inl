// Text is projected from the host's ledger, never a second local quest state.
namespace {
std::wstring title(int fire) {
    if(!validFire(fire))return {};
    static constexpr const char *arena[]={
        "Iudex Gundyr",
        "none",
        "Vordt",
        "Greatwood",
        "Crystal Sage",
        "Deacons",
        "Abyss Watchers",
        "Wolnir",
        "Old Demon King",
        "Pontiff",
        "Aldrich",
        "none",
        "Yhorm",
        "Dancer",
        "Dragonslayer Armour",
        "Twin Princes",
        "Oceiros",
        "Champion Gundyr",
        "Ancient Wyvern",
        "Nameless King",
        "Soul of Cinder",
        "none",
        "Gravetender and Greatwolf",
        "Friede",
        "none",
        "Demon Prince",
        "none",
        "Halflight",
        "Midir",
        "Gael"};
    static constexpr const char *trail[Count][2]={
        {},
        {},
        {"Tower on the Wall"},
        {"Cliff Underside","Dilapidated Bridge"},
        {"Halfway Fortress","Crucifixion Woods"},
        {"Cleansing Chapel","Rosaria's Bed Chamber"},
        {"Keep Ruins","Farron Keep Perimeter"},
        {"Carthus Bridge"},
        {"Demon Ruins","Old King's Antechamber"},
        {"Central Irithyll","Church of Yorshka"},
        {},
        {"Distant Manor"},
        {},
        {},
        {"Dragon Barracks"},
        {"Archives Rooftop"},
        {},
        {"Dark Shrine"},
        {"Dragon-Kin Mausoleum"},
        {},
        {},
        {"Rope Bridge Cave","Corvian Settlement"},
        {},
        {"Snowy Mountain Pass"},
        {},
        {"Within Earthen Peak"},
        {"Ringed City Streets"},
        {"Shared Grave"},
        {},
        {}};
    const int i=fire%Count;
    const std::string a=fire<Count?sites[i].name:fire<2*Count?arena[i]:trail[i][fire/Count-2];
    return {a.begin(),a.end()};
}
const wchar_t *response(int i,int k,const Record &r) {
    const unsigned s=r.story,q=r.quests;
    switch(i) {
    case 1:
        if(k==Secondary)return q&Stay?L"Very well. I'll stay by the fire.":q&Sent?L"I'll slip past their watch at dusk.":
            q&Grief?L"So this is all that remains of Loretta. Leave me a moment.":L"Did you find Loretta in the settlement?";
        if(s&Release)return L"I can still hear thee in the dark.";
        if(s&Inherit)return L"Rest now, keeper of the flame.";
        if(r.bosses&bit(20))return L"The last soul is still. The flame awaits thy hand.";
        if(s&Crown)return L"I feel the heat of the Kiln in these ashes.";
        if((s&Sight)&&!has(r.bosses,Thrones))return L"I see it now. A world without a flame. Call me when the last soul falls.";
        if(!(s&Kindled))return L"The ashes here grow cold. Dost thou carry the sword of the judge?";
        if(has(r.bosses,Thrones))return L"How still the hall will be when all four lords sit here again.";
        if(r.bosses&bit(13))return L"The chapel lies still. Only the prince's throne awaits its lord.";
        if(s&Vows)return L"A dancer keeps watch beneath the prince's halls.";
        if(s&Basin)return L"The statue in Emma's chapel awaits its basin.";
        if(has(r.bosses,Lords))return L"Emma keeps vigil below the castle. Even now she believes the prince will come.";
        if(!(s&Banner))return L"A bell once called the pilgrims down from the High Wall. Now only Emma's banner calls them.";
        if(!(s&Doll))return L"They say a little doll from the Deep may cross the pale mist of Irithyll.";
        return L"Farron, Anor Londo, the Profaned Capital. Their lords have left these thrones empty.";
    case 2:
        if(!(q&Freed))return L"The gaoler went below the tower, keys and all. A poor time to lose a friend.";
        if(q&Loretta)return L"The lock turns! Come to the shrine. Tell me what became of Loretta.";
        return L"The lock turns! I'll wait at the shrine. Look for Loretta in the settlement.";
    case 3:
        if(q&Armour)return L"Ah, my old armour. Quite a journey for a suit of iron!";
        return L"The lift has two platforms. I thought I was going up. Hm. Perhaps I should try the other one.";
    case 4:
        if(k==Secondary)return L"...";
        if(q&Tell)return L"Horace was so close. If only I'd known.";
        if(q&Quiet)return L"I travel alone now. May the flames guide you.";
        return L"Horace and I are bound for the Cathedral. If we lose each other, look near the catacombs.";
    case 5:
        if(k==Tertiary)return q&Armour?L"He's got his iron back. No hard feelings, eh?":L"Here, have the armour. Tell that fellow in the well we're even.";
        if(k==Secondary) {
            if(q&Soup)return L"A toast to the good soul who fished me out!";
            if(q&Armour)return L"My armour! Next time we meet, we'll share a drink.";
            if(q&Patches)return L"Is that my armour? Have we met by the lift, friend?";
            return L"Someone's walked off with my armour. Find Patches, would you?";
        }
        if(r.bosses&bit(29))return L"Even a scrap of canvas may hold a whole world.";
        if(r.gates&bit(20))return L"Do you still feel the cold of the painting?";
        return L"A scrap of painted cloth, cold to the touch. Come closer. See the snow beyond the chapel.";
    case 7:return q&Tell?L"Below the bridge? I'll go to him now.":q&Quiet?L"I'll leave a stone for him. I must go on alone.":L"Have you seen Horace? The ropes snapped, and the shouting stopped.";
    case 9:
        if(k==Secondary)return r.bosses&bit(12)?L"Even a giant would have loved this soup.":L"Hot soup for a cold night. I've a promise to keep in the capital.";
        if(k==Tertiary)return L"You saw through the disguise. I shall trouble the knight no more.";
        if(q&Vengeance)return L"Aldrich is gone. Horace, our long road ends here.";
        if(r.bosses&bit(10))return L"Aldrich is dead. How quiet the church has grown.";
        if(q&Safe)return L"The pilgrim has left. I can go on to Anor Londo.";
        if(q&Pilgrim)return L"The statues are still again. Yet I cannot forget Horace.";
        return L"One of these statues moves when I turn away.";
    case 11:
        if(!(q&PromiseKept))return L"The old keys? I heard them fall somewhere in the tunnel below.";
        if(r.bosses&bit(12))return L"To Yhorm, my old friend. I'll drink to him outside these bars.";
        return L"The old key still fits. I'll meet you before the giant.";
    case 12:return r.bosses&bit(12)?L"The promise is kept. One last toast, my friend.":L"Yhorm. We meet again.";
    case 13:
        if(r.bosses&bit(15))return L"My poor prince. At last he may sleep.";
        if(r.bosses&bit(13))return L"The dancer is gone. My prince waits high in the castle.";
        if(s&Vows)return L"The basin rests in its place. Beware the dancer.";
        if(s&Basin)return L"Set the Basin of Vows before the statue. The prince is above us.";
        if(r.gates&bit(2))return L"The pilgrims answered my banner. May they bear you safely.";
        return L"Raise this Small Lothric Banner at the cliff beyond the valley knight.";
    case 20:
        if(s&Inherit)return L"Thou hast taken the flame into thy keeping.";
        return s&Release?L"The fading light is warm on my hands.":L"Shall I take the flame?";
    case 21:case 23:
        if(k==Secondary) {
            if(s&Stairs)return L"The stairs are down. I hear the soft tread of the painter above.";
            if(s&Contraption)return L"That key fits the crank. Lower the stairs, please.";
            return L"The knight keeps the stairs drawn up. He sleeps with the key in his glove.";
        }
        return s&Pigment?(q&Name?L"I'll give the new world your name. A cold, quiet place for you to come home to.":L"I shall call it Ash. The first colour is already dry."):L"My uncle has gone to find the dark pigment. I must see the flame before I paint.";
    case 22:return L"There used to be flowers under this ice. Look at the snow around the grave.";
    case 24:
        if(q&Delivered)return L"That monument stirred an old memory. Even my laugh sounds familiar.";
        return L"Lapp, they call me. Will you help me find the monument? I'm losing the rest of my name.";
    case 26:return q&Delivered?L"The monument stands beyond the flooded streets. I'll remember your kindness.":L"Have we met among the ruins?";
    case 27:
        if(k==Secondary) {
            if(q&Refuse)return L"Keep your distance, then.";
            if(q&Pardon)return L"Still friends, eh? Never doubted you for a moment.";
            return L"That name of mine... Patches. Trust me on this last descent.";
        }
        if(r.bosses&bit(28))return L"Midir, my old friend... Rest now. Thou hast my thanks, brave knight.";
        if(r.gates&bit(27))return L"I hear his wings in the chasm still. Pray, spare him the dark.";
        if(s&Bridge)return L"Midir has fallen. The hidden shaft leads down to his lair.";
        return L"Midir holds the bridge. Strike him down, ere the dark takes him.";
    }
    return L"...";
}
bool question(int i,int k,const Record &r) {
    auto q=r.quests;
    return (i==1&&(k==Andre||(k==Secondary&&(q&Grief)&&!(q&(Sent|Stay)))||
                          (k==FirstNPC&&(r.story&Eyes)&&!(r.story&(Sight|End)))))||
        (i==7&&has(q,Meeting|Horace)&&!(q&(Tell|Quiet)))||
        ((i==21||i==23)&&k==FirstNPC&&(r.story&Blood)&&!(r.story&Pigment))||
        (i==27&&k==Secondary&&(q&Delivered)&&!(q&(Pardon|Refuse)))||
        (i==20&&!(r.story&End));
}
const wchar_t *answer(int i,int k,bool second) {
    if(i==1&&k==Andre)return second?L"Reinforce Estus":L"Customize weapon";
    if(i==1&&k==Secondary)return second?L"Stay at the shrine":L"Send to Irithyll";
    if(i==1)return second?L"Give the eyes":L"Keep the eyes";
    if(i==7)return second?L"Reveal Horace's location":L"Keep silent";
    if(i==27)return second?L"Refuse":L"Forgive Patches";
    if(i==20)return k==Ritual?L"Link the First Flame":L"End the fire";
    return second?L"Remain nameless":L"Give your name";
}
const wchar_t *locked(long long road) {
    switch(road) {
    case 0:return L"The great doors will not budge.";
    case 1:return L"The ashes are cold.";
    case 2:return L"No answer from the wall below.";
    case 6:return L"An echo from the mausoleum.";
    case 8:return L"Only the bearer of a small doll may pass.";
    case 14:return L"The Archives are locked.";
    case 17:return L"A silent figure sits in meditation.";
    case 19:return L"The lords have yet to take their thrones.";
    case 20:return L"A patch of canvas is missing.";
    case 22:return L"The crank is locked.";
    case 25:return L"The wind is still.";
    case 27:return L"The bridge shudders beneath a great weight.";
    case 28:return L"The princess slumbers.";
    case 30:return L"It does not move from this side.";
    default:return L"The way is sealed.";
    }
}
}
