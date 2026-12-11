local M={}

local lines={
    ["Thesen"]="I can still feel the sun seal on my palms. We turned it toward the north hall when we barred the door.",
    ["Lord Aurus"]="We left a seal in the fortress courtyard. Sunlight held in that stone outlasts the day.",
    ["Light Warden"]="The last watchman through the hall had frost on his back. His shield had no marks at all.",
    ["Damarin"]="The far rune has a fork like a branch of my old tree. Kendu carved both from the same fallen bough.",
    ["Grove Rider"]="We lead the younger trees round the clearing. Leave room for the roots when they turn.",
    ["Canopy Rider"]="Close your eyes a moment. You can hear the staves on the other side of the crossing.",
    ["Empire Scout"]="My orders were to deliver a dispatch. I never made it past Ral's kitchen.",
    ["Innkeeper Ral"]="Merin drank from the little spring on the trail. The apothecary knows what grows on its bank.",
    ["Courier Merin"]="The cold comes back every time I try to stand. Ral saved me a place beside his fire.",
    ["Apothecary"]="Look for feverleaf where the stems fork. Bring the whole sprig so I can see the veins.",
    ["Wolfrek"]="I lashed every parcel twice. Whoever cut that cargo loose knew which cord to pull.",
    ["Drizic"]="Marda camps beyond the bend. She taught me to splint a leg, though I never practiced on my own.",
    ["Healer Marda"]="Set the injured down by my fire. I have two straight branches left for a splint.",
    ["Empress Cyphera"]="Our signal lamps are visible above the canopy. My crews answer to the deck lieutenant.",
    ["Deck Lieutenant"]="When the relay catches the light, count the chutes. The last trooper carries the landing orders.",
    ["Drop Trooper"]="I stitched that canopy twice. The north side of the clearing has branches like hooks.",
    ["Paratrooper"]="You can hear the rigging tighten just before the chute fills. That's when I look for open ground.",
    ["Garrison Chief"]="My guards watch the ground beneath the airship. I want every trooper accounted for.",
    ["Gaar"]="Lay a hand on that stone after sunset. Even then the carving is warm.",
    ["Zul"]="Moko heard something stir behind the eye. He hasn't turned his back on it since.",
    ["Moko"]="Count the roots on the gate. One ends in a carved lid.",
    ["Surveyor Kel"]="The old gallery turns under the oak. On my map the miners scratched a flame into the last chamber."
}
local grove={
    ["Archdruid Kendu"]="Start at the twisted thorn tree beside me. Trace the bend in its bark and come back.",
    ["Tembur"]="Kendu watches the thorn tree. Until he reads that spiral, the stone and the gate stay dark.",
    ["Arakkor"]="The cut in the bark repeats on the rune stone. Kendu can show you how to read it."
}
-- The grove's carved props keep their own inscriptions. A traveler can return
-- to them outside the step that first asks for a reading.
local groveCarvings={
    ["Thorn Tree"]={1,"The bark winds inward in one tight spiral. A turquoise sign sits where it closes."},
    ["Rune Stone"]={3,"Two staves cross above a ring of seven marks. The same sign is cut beneath them."},
    ["Far Rune"]={0,"A forked mark, worn smooth at the tips. Its twin stands across the crossing."}
}
local afterLanris={
    ["Gaar"]="Our night watch ends by that little green light now. I can see it from the roots.",
    ["Zul"]="Moko took a taper down the stairs. The bronze stand was empty, just as the carving promised.",
    ["Moko"]="I used to count roots to find my way back. Now I follow the light in the eye.",
    ["Lanris Shrine"]="The spindle sits snug in the stone. Its green light reaches the worn copper lip.",
    ["Buried Effigy"]="Two bronze fingers curve around a clean patch. The carving they held has gone upstairs."
}
function M.line(story,stage,node,days)
    local person=story.nodes[node]
    if not person then return end
    if stage>#story.steps and afterLanris[person.name] then return afterLanris[person.name] end
    local carving=story.title=="The circle at the thorn tree" and groveCarvings[person.name]
    if carving and stage~=carving[1] then return carving[2] end
    if person.prop or person.enemy then return end
    if stage>#story.steps and person.name=="Drizic" then
        if days==nil then return "Marda kept the fire going for me. I remember that walk on your shoulders." end
        if days==0 then return "I can feel my toes again. I'll sit here a while and let the willow take my weight." end
        if days<3 then return "Two turns round the fire this morning. Marda counted both." end
        if days<7 then return "I made it to the bend and back. Marda says the bow can wait another day." end
        return "The splint came off. I kept one strip of willow to mend my bow case."
    end
    if stage>#story.steps and person.name=="Healer Marda" then
        if days==nil then return "The willow held the way it should. He was lucky somebody found him." end
        if days==0 then return "The bindings are fresh. Sit with him a moment while I put the kettle on." end
        if days<3 then return "Two turns round the fire after breakfast. He keeps asking for a third." end
        if days<7 then return "He can walk to the bend now. I check the bindings when he gets back." end
        return "I took the willow off. He wanted a piece for his bow case, so I let him choose."
    end
    if grove[person.name] then
        if stage<=2 then return grove[person.name] end
        if stage==3 then return "Walk back from the frame to the carved stone. Trace its sign before you touch the gate." end
        if stage==4 then return "Put your hand to the dark arch. Arakkor and Tembur will hold the crossing for you." end
        if stage==5 then return "Hold here a moment. The second stave still has to find the first beam." end
        return "The crossing is open. Step up to the blue face and travel through."
    end
    return lines[person.name]
end
return M
