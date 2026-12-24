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
constexpr const wchar_t *stones[]={
    L"Take the flask from the dead knight. The sword in the judge's chest still burns.",
    L"The rafters hold a shard. Bring it to Andre by the forge.",
    L"A key lies among the barrels. Beyond the far gate, kneel before the priestess.",
    L"The giant's arrows fall beneath white trees. Follow the lift past the knight of Catarina.",
    L"At the ruined fortress, take the chapel road for the doll. The other road sinks into Farron.",
    L"High steel, low graves. Seek the old man on his knees beside the chapel.",
    L"Put out the flames beneath the three towers. Look for the darkened wicks above the gate.",
    L"The bridge can serve as a ladder. The cup in the dark will take you to the king.",
    L"In the ruins a corridor continues beyond a wall. Horace lies below the old rope bridge.",
    L"Carry the doll through the veil. Turn down by the water to reach the prison.",
    L"Between the silver knights and the cathedral, the spiral stair has no visible supports.",
    L"The dragon sits facing the mountains. Learn its posture beyond the consumed king.",
    L"The second storm ruler was left for a friend. A charged blow can stagger the giant.",
    L"Bring the lords' ashes to Emma. Set the basin at the feet of the knight.",
    L"At the archive doors, a courier has fallen with the key. The three lords must fall first.",
    L"A lift descends to the chapel. At the top, a prince keeps his brother from the flame.",
    L"Past the king, a headless figure still sits in meditation. Learn from it.",
    L"The keeper left her eyes beyond the wall of a shrine without a fire.",
    L"Climb above the wyvern. Let the last step carry the blade to its crown.",
    L"The storm will answer the great bell. There is still time to turn back.",
    L"At the end of the world even the sun is a ring of fire. A second fire leads to the ruins.",
    L"Find the key on Vilhelm. The library stairs can be lowered. Descend the ropes for the depths.",
    L"Below the bridge, the roots of old trees reach to the ice. The wolves hear every footstep.",
    L"Follow the flies beneath the chapel. A wheel turns in the blood.",
    L"Follow the pilgrim's trail into the dust. Falling ash hides the way down.",
    L"At the far end of the demon's chamber, search for a banner before approaching the cliff.",
    L"Take cover from the ranks of archers. The summoner watches from above.",
    L"Drive the dragon off the bridge. The lift hides a way down. Beyond the church, touch the shell.",
    L"The old dragon swallowed the dark it had been sworn to hold back.",
    L"The painter waits for a pigment that the knight carried to the end of the world."
};
static_assert(sizeof(stones)/sizeof(*stones)==Count);
const wchar_t *response(int i,int k,const Record &r) {
    const unsigned s=r.story,q=r.quests;
    switch(i) {
    case 1:
        if(k==Secondary)return q&Stay?L"Very well. I'll stay by the fire.":q&Sent?L"I'll slip past their watch at dusk.":
            q&Grief?L"So this is all that remains of Loretta. Leave me a moment.":L"Did you find Loretta in the settlement?";
        if(s&Release)return L"I can still hear thee in the dark.";
        if(s&Inherit)return L"Rest now, keeper of the flame.";
        if(s&Crown)return L"Kneel at the vessel. The way to the Kiln is open.";
        if((s&Sight)&&!has(r.bosses,Thrones))return L"I see it now. A world without a flame. Call me when the last soul falls.";
        if(!(s&Kindled))return L"Place the Coiled Sword in the ashes. Rest at the fire, then seek the High Wall.";
        if(has(r.bosses,Thrones))return L"Return each lord to a throne. Speak to me when all four have taken their places.";
        if(has(r.bosses,Lords))return L"Seek Emma at the High Wall. Beyond the dancer a prince waits for his brother.";
        if(!(s&Banner))return L"Find Emma across the High Wall. Take her banner to the cliff beyond Vordt.";
        if(!(s&Doll))return L"The Deep keeps a small doll. Carry it to the bridge into Irithyll.";
        return L"Farron, Anor Londo, the Profaned Capital. Their lords have left these thrones empty.";
    case 2:return q&Freed?L"The lock turns! I'll wait for you at the shrine. Find Loretta in the settlement.":L"Look for the Cell Key below the tower. Help me out of here, will you?";
    case 3:return L"The lift has two platforms. I thought I was going up. Hm. Perhaps I should try the other one.";
    case 4:return k==Secondary?L"...":L"Horace and I are bound for the Cathedral. If we lose each other, look near the catacombs.";
    case 5:
        if(k==Tertiary)return L"Here, have the armour. Tell that fellow in the well we're even.";
        if(k==Secondary)return q&Armour?L"My armour! Next time we meet, we'll share a drink.":L"Someone's walked off with my armour. Find Patches, would you?";
        return L"A scrap of painted cloth, cold to the touch. Come closer. See the snow beyond the chapel.";
    case 7:return q&Tell?L"Below the bridge? I'll go to him now.":q&Quiet?L"I'll leave a stone for him. I must go on alone.":L"Have you seen Horace? The ropes snapped, and the shouting stopped.";
    case 9:
        if(k==Secondary)return L"Hot soup for a cold night. I've a promise to keep in the capital.";
        if(k==Tertiary)return L"You saw through the disguise. I shall trouble the knight no more.";
        return q&Vengeance?L"Aldrich is gone. Horace, our long road ends here.":q&Safe?L"The pilgrim has left. I can go on to Anor Londo.":L"One of these statues moves when I turn away.";
    case 11:return q&PromiseKept?L"The old key still fits. I'll meet you before the giant.":L"My cell is barred. Search the lower tunnel for an old key.";
    case 12:return r.bosses&bit(12)?L"The promise is kept. One last toast, my friend.":L"Yhorm. We meet again.";
    case 13:return s&Basin?L"Take the Basin of Vows. Place it before the statue and climb to the prince.":L"Raise this Small Lothric Banner at the cliff beyond the valley knight.";
    case 20:return s&Release?L"The fading light is warm on my hands.":L"Shall I take the flame?";
    case 21:case 23:
        if(k==Secondary)return L"The knight guards the library mechanism. His key lowers the stairs.";
        return s&Pigment?(q&Name?L"I'll give the new world your name. A cold, quiet place for you to come home to.":L"I shall call it Ash. The first colour is already dry."):L"My uncle has gone to find the dark pigment. I must see the flame before I paint.";
    case 22:return L"There used to be flowers under this ice. Look at the snow around the grave.";
    case 24:return L"Lapp, they call me. Will you help me find the monument? I'm losing the rest of my name.";
    case 26:return q&Delivered?L"The monument stands beyond the flooded streets. I'll remember your kindness.":L"Have we met among the ruins?";
    case 27:return k==Secondary?(q&Refuse?L"Keep your distance, then.":L"That name of mine... Patches. Trust me on this last descent.") :
        r.bosses&bit(28)?L"He may rest at last. Take this for your kindness.":L"Knock Midir from the bridge and descend the hidden shaft. Spare him the dark.";
    }
    return stones[i];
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
    case 0:return L"Draw the sword and defeat the judge.";
    case 1:return L"Set the Coiled Sword in the shrine fire.";
    case 2:return L"Bring Emma's banner past Vordt.";
    case 6:return L"Extinguish three tower fires and defeat the Watchers.";
    case 8:return L"Wolnir bars the pass. The Deacons hold the Small Doll.";
    case 14:return L"Defeat the three lords and the Armour. Take the Archives Key by the gate.";
    case 17:return L"Learn the Path of the Dragon beyond Oceiros. Sit at the dragon statue.";
    case 19:return L"Return the four cinders to their thrones, then speak to the Fire Keeper.";
    case 20:return L"Take the painted scrap from Gael.";
    case 22:return L"Lower the library stairs with Vilhelm's key.";
    case 25:return L"Take the Small Envoy Banner beyond the demons.";
    case 27:return L"Drive Midir from the bridge before descending.";
    case 28:return L"Defeat the Spear of the Church and touch the egg.";
    case 30:return L"Release the lift from the Archives side.";
    default:return L"The way is still sealed.";
    }
}
const wchar_t *pickup(int i) {
    switch(i){
    case 0:return L"Ashen Estus Flask · One more charge allotted to Estus.";
    case 2:return L"Cell Key";case 3:return L"Loretta's Bone";case 8:return L"Horace's trail";
    case 11:return L"Old Cell Key";case 14:return L"Grand Archives Key";
    case 16:return L"Path of the Dragon";case 17:return L"Eyes of a Fire Keeper";
    case 25:return L"Small Envoy Banner";default:return L"Estus Shard";
    }
}
}
