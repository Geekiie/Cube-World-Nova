-- The saved quest node identifies the actor even when several groves are streamed.
local grove = {}
local function sprite(name)
    return nova.model("zz-grove-" .. name .. ".cub")
end
local crown, trunk = sprite("crown"), sprite("trunk")
local limb, fist, root = sprite("bough"), sprite("knot"), sprite("root")
local hood, robe = sprite("cap"), sprite("robe")
local sealed, awake = sprite("sealed"), sprite("awake")

function grove.apply(native, creature, story, node, flags)
    if story ~= 2 then return false end
    if node == 2 or node == 5 or node == 6 then
        native.grove_look(creature, hood, robe)
    elseif node == 4 then
        native.grove_look(creature, sealed, awake, (flags & 2) ~= 0)
    elseif node >= 8 and node <= 10 then
        native.grove_look(creature, crown, trunk, limb, fist, root)
    else
        return false
    end
    return true
end
return grove
