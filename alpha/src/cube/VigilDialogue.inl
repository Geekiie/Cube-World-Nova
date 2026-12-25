// Text is projected from the host's ledger, never a second local quest state.
namespace {
std::wstring title(int fire) {
    if(!validFire(fire))return {};
    static constexpr const char *arena[]={
        "Saffron Maw",
        "none",
        "Tundra Maw",
        "Orchard Blight",
        "Mirrorweaver",
        "Drowned Choir",
        "Lantern Hunters",
        "Marrowbinder",
        "Furnace Toad",
        "Vey",
        "Orra",
        "none",
        "Brann",
        "Ribbonblade",
        "Stormplate",
        "Tovin and Pell",
        "Briarback",
        "Chimehorn",
        "Cragwing",
        "Elder Plume",
        "Coalheart",
        "none",
        "Trapper and Snowfang",
        "Sella",
        "none",
        "Magma Moth",
        "none",
        "Sunlance",
        "Nightfin",
        "Dialback"};
    static constexpr const char *trail[Count][2]={
        {},
        {},
        {"Rook Tower"},
        {"Cliff Orchard","Broken Span"},
        {"Fen Fort","Stiltwood"},
        {"Salt Chapel","Pearl Chamber"},
        {"Reedwatch Ruins","Outer Palisade"},
        {"Chalk Bridge"},
        {"Kiln Ruins","Breaker Hall"},
        {"Glass Market","Frost Church"},
        {},
        {"Icebound Manor"},
        {},
        {},
        {"Kite Barracks"},
        {"Library Roof"},
        {},
        {"Gloam Shrine"},
        {"Kite Mausoleum"},
        {},
        {},
        {"Ropewalk","Jackdaw Camp"},
        {},
        {"Mill Pass"},
        {},
        {"Clay Tunnels"},
        {"Arcade Steps"},
        {"Twin Tomb"},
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
        if(k==Secondary&&(q&Saved))return L"I can take the big cart for once! Look for me by the stalls.";
        if(k==Secondary)return q&Stay?L"Very well. I'll stay by the fire.":q&Sent?L"I'll slip past their watch at dusk.":
            q&Grief?L"So this is all that remains of Merrin. Leave me a moment.":L"Did you find Merrin in the settlement?";
        if(s&Crown)return L"Can you hear the fourth note? That bell was silent for a hundred winters.";
        if(s&Sight)return L"These lenses cut right through smoke. If the Sunforge falls quiet, I'll meet you there.";
        if(has(r.bosses,Thrones))return L"All four guilds sent their seals! The seats by the fire each have a matching mark.";
        if(s&Kindled)return L"I used to ring the orchard bell to call the pickers home. How did that toad swallow it whole?";
        if(r.bosses&Thrones)return L"Keeper wax melts too quickly in the sun. Try it in a matching seat here by the hearth.";
        return L"The lamp over the smithy stays lit all night. Borin likes to hammer when the rest of us are asleep.";
    case 2:
        if(!(q&Freed))return L"The gaoler went below the tower, keys and all. A poor time to lose a friend.";
        if(q&Merrin)return L"My lucky day! Come to Hearthstead and tell me what happened to Merrin.";
        return L"Free at last! I'll wait at Hearthstead. Look for Merrin in Ciderfall.";
    case 3:
        if(q&Armour)return L"Ah, my old armour. Quite a journey for a suit of iron!";
        return L"The lift has two platforms. I thought I was going up. Hm. Perhaps I should try the other one.";
    case 4:
        if(k==Secondary)return q&Tell?L"Nine winters he carried our packs. I'll carry his harness home.":L"I tied the red wool round our stag's broken antler myself.";
        if(q&Tell)return L"Wynn and I are taking Redthread's harness home.";
        if(q&Quiet)return L"Wynn will watch the packs. I'll keep searching.";
        return L"Wynn will mind the packs here. I'll look for Redthread in the Chalk Warrens.";
    case 5:
        if(k==Tertiary)return q&Armour?L"He's got his iron back. No hard feelings, eh?":L"Fine, take the armour. Tell Otto I kept the dents exactly where he left them.";
        if(k==Secondary) {
            if(q&Soup)return L"A toast to the good soul who fished me out!";
            if(q&Armour)return L"My armour! Next time we meet, we'll share a drink.";
            if(q&Buckle)return L"Is that my armour? Have we met by the lift, friend?";
            return L"Someone's walked off with my armour. Find Buckle, would you?";
        }
        return s&Pigment?L"The blue on the map is dry now. The river almost looks wet.":
            L"Keep the cloth. The painter gave me that corner of her map so I could always find Winter Mill.";
    case 7:
        return q&Tell?L"Copperlake, then. I'll take the broken antler home.":
            q&Quiet?L"I'll try whistling for him again at Shivergate.":
            L"The hoofprints lead to Copperlake. I keep whistling for him.";
    case 9:
        if(k==Secondary)return r.bosses&bit(12)?L"I still tuck an apple in my pocket for Brann. Force of habit.":
            L"Save a little for the warders at Sluice Prison. They might let me through to Copperdeep.";
        if(k==Tertiary)return L"You saw through the disguise. I shall trouble Skye no more.";
        if(q&Vengeance)return L"Orra is gone. Perhaps the lake mist will spare the other stags now.";
        if(r.bosses&bit(10))return L"Orra is dead. How quiet the church has grown.";
        if(q&Safe)return L"The pilgrim has left. I can go on to Starwell.";
        if(q&Pilgrim)return L"The statues are still again. But I keep hearing Redthread's hooves.";
        return L"One of these statues moves when I turn away.";
    case 11:
        if(!(q&PromiseKept))return L"The old keys? I heard them fall somewhere in the tunnel below.";
        if(r.bosses&bit(12))return L"To Brann, my old friend. I'll drink to him outside these bars.";
        return L"The old key still fits. Meet me by the foundry doors.";
    case 12:return r.bosses&bit(12)?L"The promise is kept. One last toast, my friend.":L"Brann. We meet again.";
    case 13:
        if(s&Banner)return L"Keep our pennant. You earned it the day you brought the choir back to Rook Chapel.";
        if(s&Vows)return L"I can hear the ribbons scraping over the tiles. Mind those hooked forelegs.";
        return L"Take the basin to the statue here in the chapel. Listen for a click after the last bell.";
    case 20:
        return L"Look down at the river! I can count the fish through these lenses.";
    case 21:case 23:
        if(k==Secondary) {
            if(s&Stairs)return L"The stairs are down. I hear the soft tread of the painter above.";
            if(s&Contraption)return L"That key fits the crank. Lower the stairs, please.";
            return L"A Slate Prowler took the stair key. Look for its tracks here in Frostleaf Vale.";
        }
        if(!(s&Pigment))return L"Dialback rolls in the midnight flowers at Sundial Court. There must be a whole pot of ink on his scales.";
        return q&Name?L"I put your name on the map. See the little house by the mill? That one is yours.":
            L"I'll leave the valley unmarked. Just a curl of blue for the stream.";
    case 22:return L"There used to be flowers under this ice. Look at the snow around the grave.";
    case 24:
        if(q&Delivered)return L"That monument stirred an old memory. Even my laugh sounds familiar.";
        return L"Reeve, they call me. Will you help me find the monument? I'm losing the rest of my name.";
    case 26:
        return q&Delivered?L"Buckle! It's carved here in my own hand. If we meet in the Gilded Arcade, call me that.":
            L"Reeve is the name they gave me. My own should be on the monument here at Cairn Rise.";
    case 27:
        if(k==Secondary) {
            if(q&Refuse)return L"Keep your distance, then.";
            if(q&Pardon)return L"Still friends, eh? Never doubted you for a moment.";
            return L"That name of mine... Buckle. Trust me on this last descent.";
        }
        if(r.bosses&bit(28))return L"Nightfin used to fish by the spillway. I'll miss those early mornings. Thank you.";
        if(s&Bridge)return L"The bridge is clear. Listen for Nightfin's wings down in Inkstone Rift.";
        return L"Nightfin's whelp is tangled in the bridge chains. Get clear of those wings!";
    }
    return L"...";
}
const wchar_t *locked(long long road) {
    switch(road) {
    case 14:return L"The Cloud Library is locked.";
    case 17:return L"A silent figure sits in meditation.";
    case 22:return L"The crank is locked.";
    case 27:return L"The bridge shudders beneath a great weight.";
    default:return L"The way is sealed.";
    }
}
}
