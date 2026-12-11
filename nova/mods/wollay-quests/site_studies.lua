-- The reconstruction uses animated Alpha actors for some pieces of scenery.
-- What the traveler draws belongs to the thing at the site.
local M={}
local subjects={
    ["Tombstone"]={"landmark-mossy-stone","A dark upright slab. The cuts in the face are deepest beneath the lip of moss."},
    ["Sun Seal"]={"landmark-sun-seal","The golden spokes lie level with the courtyard stones."},
    ["Fortress Wraith"]={"spirit-wraith","Two green eyes sat far back in a pale skull. I saw the courtyard through its trailing teeth as it came through the wall."},
    ["Thorn Tree"]={"plant-spiral-thorn","The deadwood twists around a hollow in the trunk. Its black thorns point inwards."},
    ["Rune Stone"]={"landmark-grove-rune","The upright stone carries the same curling sign as the thornwood."},
    ["Rune Portal"]={"landmark-grove-portal","The runes face each other across the opening. I marked the place where the druids keep watch."},
    ["Far Rune"]={"landmark-far-rune","A second rune stands in a clearing beyond the crossing."},
    ["Feverleaf"]={"plant-feverleaf","Pale leaves grow low to the ground. I drew their edges before leaving the patch."},
    ["Drifting Barrel"]={"landmark-drifting-barrel","The bound staves sit low against the water. I drew the curve of the exposed hoop."},
    ["Locked Cargo"]={"landmark-locked-cargo","An iron band folds over the lid. There is a socket for a key."},
    ["Rope Trap"]={"landmark-willow-snare","The cord doubles back around the willow stake. I marked where it runs to ground."},
    ["Steel Walker"]={"architecture-steel-walker","The crew cab sits above two armored treads. I marked the plates around their drive wheels."},
    ["Signal Relay"]={"landmark-deck-relay","The relay faces out over the deck. I marked the ridges around its signal face."},
    ["Lanris Shrine"]={"shrine-lanris","Roots grip the back of the stone. A bronze lip surrounds the eye cut into its face."},
    ["Sealed Gate"]={"landmark-lanris-gate","Roots hang from the lintel above a roofed stair. The copper brackets run down one side, then the other."},
    ["Buried Effigy"]={"landmark-buried-effigy","A pale spindle catches the light between green copper horns. The setting has the same shape as the eye outside."},
    ["Buried Lamp"]={"landmark-buried-lamp","Its small metal neck rises from the earth. I traced its outline on the page."},
}
local notes,old={},{}
for _,story in ipairs(require("stories")) do
    for _,actor in ipairs(story.nodes) do
        local study=actor.prop and subjects[actor.name]
        if study then
            notes[study[1]]=study[2]
            local race=({RaceHumanMale=2,RaceGolem=111,RaceLich=117})[actor.race]
            if race then
                local name=actor.name:sub(1,15)
                local hex=name:gsub(".",function(c) return ("%02x"):format(c:byte()) end)
                old["traveler-"..race.."-"..hex]={key=study[1],name=name,title=actor.name}
            end
        end
    end
end
function M.classify(actor) return actor.prop and subjects[actor.name] end
function M.earlier(key,name)
    local found=old[key]
    if found and found.name==name then return found.key,found.title end
end
function M.note(key) return notes[key] end
return M
