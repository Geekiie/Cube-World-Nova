-- Node order is part of the saved world format. Each objective names one real
-- actor or object from its site. Coordinates are offsets from a suitable anchor.
local function prop(name, x, y, model, scale, extra)
    local n=extra or {}
    n.name,n.x,n.y,n.model,n.scale,n.prop=name,x,y,model,scale or 1.5,true
    n.race=model=="mech" and "RaceGolem" or model=="wraith" and "RaceLich" or "RaceHumanMale"
    return n
end
local function person(name,x,y,race,extra)
    local n=extra or {}
    n.name,n.x,n.y,n.race=name,x,y,race
    return n
end
local function step(node,verb,goal,words,extra)
    local s=extra or {}
    s.node,s.verb,s.goal,s.words=node,verb,goal,words
    return s
end
local function exchange(goal,first,line,second,reply)
    return step(1,"listen",goal,first..": "..line.."  "..second..": "..reply,
        {second=2,lines={line,reply}})
end

return {
    {
        title="The name under the moss", faction="Order of the Light", art="tombstone",
        summary="A weathered name rises from the moss under an old gnoll burial stone.",
        benefit="Thesen's vigil", rarity="blue",
        nodes={
            prop("Tombstone",0,0,"tombstone",1.8),
            person("Thesen",3,-1,"RaceGnoll",{model="ghost-gnoll",unlock=1}),
            person("Lord Aurus",16,8,"RaceHumanMale",{class="ClassWarrior",attire="paladin"}),
            person("Light Warden",18,9,"RaceElfFemale",{attire="angel"}),
            prop("Sun Seal",36,17,"sunseal",1.4),
            prop("Fortress Wraith",52,17,"wraith",2.7,{enemy=true,still=true,unlock=2}),
        },
        steps={
            step(1,"examine","Examine the mossy tombstone.","The last groove glows. A pale gnoll rises beside the stone.",{flag=1}),
            step(2,"talk","Speak to Thesen.","I barred the north hall. My shadow stayed behind. Find Aurus at the gold outpost."),
            step(3,"talk","Ask Lord Aurus about Thesen's shadow.","Steel passes through the wraith. Wake the sun seal and draw the shadow into its light. Give it room. Its touch kills."),
            step(5,"examine","Awaken the sun seal in the fortress courtyard.","The seal burns gold. Beyond the masonry, green eyes open.",{flag=2}),
            step(5,"lure","Draw the pursuing wraith across the golden seal.","The shadow tears into pale sparks. The name Thesen shines clearly on the grave.",{flag=4}),
            step(2,"talk","Return to Thesen.","I can hear the forest again. Take my vigil with you."),
        },
    },
    {
        title="The circle at the thorn tree",faction="Mana Druids",art="thorn",
        summary="A spiral of thornwood twists inwards around a dead rune.",
        benefit="Wayfarer's rune",rarity="violet",
        nodes={
            prop("Thorn Tree",0,0,"thorn",2.5),person("Archdruid Kendu",7,2,"RaceDwarfMale",{class="ClassMage",attire="archdruid"}),
            prop("Rune Stone",17,8,"runestone",1.9),prop("Rune Portal",31,10,"portal-dormant",3.5),
            person("Tembur",25,7,"RaceDwarfMale",{class="ClassMage"}),person("Arakkor",35,5,"RaceDwarfMale",{class="ClassMage"}),
            prop("Far Rune",63,29,"runestone",2.3),person("Damarin",55,29,"RaceGolem",{model="treant"}),
            person("Grove Rider",61,36,"RaceGolem",{model="treant",patrol=true}),
            person("Canopy Rider",53,37,"RaceGolem",{model="treant",patrol=true}),
        },
        steps={
            step(1,"examine","Examine the spiral thorn tree.","The thorns curl towards the archdruid. On the bark a turquoise sign repeats."),
            step(2,"talk","Speak to Kendu.","Find the same sign on the rune stone. Its echo can wake the crossing."),
            step(3,"examine","Read the glowing rune stone.","A second rune pulses on the dark portal."),
            step(4,"examine","Examine the dormant rune portal.","The two druids raise their staves. Wait for their beams to meet.",{flag=1}),
            step(4,"channel","Watch the druids activate the portal.","The runes ignite. A blue surface stretches across the circle.",{flag=2,ms=5200}),
            step(4,"travel","Step through the active rune portal.","High above the land, Damarin bows. Touch the Far Rune to return.",{to=7}),
            step(8,"talk","Meet Damarin in the sky grove.","The druids will keep this crossing open for travelers."),
        },
    },
    {
        title="An uneasy truce",faction="Steel Empire",art="herbs",
        summary="A Steel Empire soldier lingers in an inn long past the changing of the guard.",
        benefit="Chirurgeon's favor",
        nodes={
            person("Empire Scout",0,0,"RaceHumanFemale",{attire="soldier",indoor=true}),
            person("Innkeeper Ral",2,1,"RaceDwarfMale",{indoor=true}),
            person("Courier Merin",18,7,"RaceElfMale"),prop("Feverleaf",29,11,"herbs",1),
            person("Apothecary",9,18,"RaceGoblinFemale"),
        },
        steps={
            exchange("Stay within earshot of the soldier at the inn.","Scout","Our courier stumbled by the fountain.","Innkeeper","Her hands were green."),
            step(3,"talk","Find the poisoned courier.","A violet thorn scraped my wrist. The apothecary knows a remedy."),
            step(4,"gather","Gather feverleaf for the apothecary.","The silvery underside marks the right leaves. You wrap a fresh sprig in cloth.",{give="feverleaf"}),
            step(5,"craft","Bring the feverleaf to the apothecary.","She crushes your sprig and stirs a bottle of green antidote.",{take="feverleaf",give="antidote",ms=2400}),
            step(3,"deliver","Give the antidote to Merin.","Merin drinks. The tremor in her hands subsides.",{flag=1,take="antidote"}),
        },
    },
    {
        title="The empty hold",faction="Coast Raiders",art="barrel",
        summary="Something knocks three times from inside a washed-up barrel.",
        benefit="Harbor pilot's favor",
        nodes={
            prop("Drifting Barrel",0,0,"barrel",1.7,{floor=1}),person("Wolfrek",2,1,"RaceHumanMale",{unlock=1,floor=1}),
            person("Skiff Captain",27,5,"RaceBandit",{enemy=true,attire="pirate",floor=2}),
            prop("Locked Cargo",34,5,"lockbox",1.3,{floor=2}),person("Deckhand",39,6,"RaceBandit",{enemy=true,floor=2}),
            person("Sea Raider",20,13,"RaceBandit",{enemy=true,attire="pirate",floor=2}),
        },
        steps={
            step(1,"examine","Open the shaking barrel on the beach.","A shipwrecked merchant tumbles out and brushes the sand from his coat.",{flag=1}),
            step(2,"talk","Talk to Wolfrek.","Pirates took my cargo. Their captain still carries the hold key."),
            step(3,"defeat","Defeat the skiff captain for the hold key.","The copper hold key falls from the captain's belt.",{flag=2,give="hold key"}),
            step(4,"recover","Draw the deckhand away or defeat him, then unlock the cargo.","Wrapped bundles bear Wolfrek's seal. You gather the stolen goods.",{take="hold key",give="stolen goods"}),
            step(2,"deliver","Bring Wolfrek the goods.","Every bundle accounted for! The next tide will bring friends to this shore.",{take="stolen goods"}),
        },
    },
    {
        title="Drizic's broken trail",faction="Order of the Light",art="chains",
        summary="A ranger sits bound beside a willow frame. His healer tends a splint fire beyond the bend.",
        benefit="Trailwarden's favor",
        nodes={
            prop("Rope Trap",0,0,"chains",1.5,{enemy=true,still=true,breakable=true}),
            person("Drizic",0,0,"RaceElfMale"),person("Healer Marda",34,15,"RaceDwarfFemale"),
        },
        steps={
            step(2,"talk","Speak to the trapped ranger.","Cut the knot at the stake. I can stand on one leg, but I need a shoulder to reach Marda."),
            step(1,"defeat","Break the restraint with your weapon.","The knot falls away. Drizic gets to his feet and holds his weight on his good leg.",{flag=1}),
            step(2,"carry","Lift Drizic onto your shoulders.","Steady. Marda is by the splint fire. If you need to put me down, find a patch of clear ground."),
            step(3,"escort","Carry Drizic to Marda's camp.","Marda binds his ankle. Drizic salutes you from beside the fire.",{flag=3}),
        },
    },
    {
        title="Red sails above the canopy",faction="Steel Empire",art="sword-violet",
        summary="An imperial airship hovers over an outpost with its red signal lamps lit.",
        benefit="Imperial passage",rarity="violet",
        nodes={
            person("Empress Cyphera",0,0,"RaceHumanFemale",{attire="empress"}),
            prop("Steel Walker",7,-1,"mech",3.1,{patrol=true}),
            person("Deck Lieutenant",23,0,"RaceHumanMale",{attire="soldier",deck=true}),
            prop("Signal Relay",26,2,"runestone",1.1,{deck=true}),
            person("Drop Trooper",26,-2,"RaceHumanMale",{attire="soldier",deck=true}),
            person("Paratrooper",29,-3,"RaceHumanFemale",{attire="soldier",deck=true}),
            person("Garrison Chief",48,-11,"RaceOrcMale",{attire="soldier"}),
            person("Empire Vanguard",54,-21,"RaceHumanMale",{attire="soldier",enemy=true}),
            person("Empire Sentinel",57,-23,"RaceHumanFemale",{attire="soldier",enemy=true}),
        },
        steps={
            step(1,"talk","Speak to the empress at the outpost.","Our watch has gone silent. Board the airship and signal the relief troops."),
            step(3,"talk","Climb aboard and find the lieutenant.","The drop harnesses are rigged. Turn the signal relay when the valley is clear."),
            step(4,"examine","Activate the signal on the deck.","Black canopies unfold below the red hull.",{flag=1}),
            step(7,"talk","Meet the relief party on the ground after the soldiers land.","The relief troops have reached their post. Your passage is recorded.",{requires=2}),
        },
    },
    {
        title="Whispers below the roots",faction="The Unholy Pact",art="runestone",
        summary="Three hooded Spirit Preachers gather beside a shrine with an extinguished eye.",
        benefit="Lanris ward",rarity="blue",
        nodes={
            person("Gaar",0,0,"RaceUndeadMale",{attire="preacher"}),
            person("Zul",3,0,"RaceUndeadFemale",{attire="preacher"}),
            person("Moko",0,4,"RaceUndeadMale",{attire="preacher"}),
            prop("Lanris Shrine",10,4,"runestone",2.5),
            prop("Sealed Gate",24,4,"portal-dormant",2.1),
            prop("Buried Effigy",35,4,"sunseal",1.12,{below=true}),
        },
        steps={
            exchange("Overhear the Spirit Preachers at the shrine.","Gaar","Under the root lies the first ember.","Zul","The stone eye opens the vault."),
            step(4,"examine","Inspect the rune-eye on the shrine.","The ward falters. A path opens under the roots.",{flag=1}),
            step(5,"travel","Enter the unsealed vault.","Cold air rises from the stairway.",{to=6}),
            step(6,"examine","Recover the effigy in the hidden chamber.","A pale ember stirs inside the carving.",{give="ember effigy"}),
            step(4,"deliver","Return the effigy to Lanris's shrine.","Green light pours through the pillars. The vault is open.",{take="ember effigy",flag=2}),
        },
    },
    {
        title="The lamp beneath the oak",faction="Mana Druids",art="buried-lamp",
        summary="A surveyor has traced an old gallery under a stand of trees. The map ends at a missing light.",
        benefit="Surveyor's favor",
        nodes={
            person("Surveyor Kel",0,0,"RaceDwarfFemale"),
            prop("Buried Lamp",0,0,"buried-lamp",1.5),
        },
        steps={
            step(1,"talk","Ask the surveyor about the missing lamp.","A passage opens below the tree. Blasting the discolored soil reveals another way in. Look for the black lamp in the deep gallery."),
            step(2,"examine","Find the black lamp in the underground chamber.","A tiny blue flame floats out of the black lamp, cold against your palm.",{give="buried flame"}),
            step(1,"deliver","Take the buried flame to Surveyor Kel.","The flame shows the old gallery lines on Kel's parchment. Your route is recorded.",{take="buried flame"}),
        },
    },
}
