-- Run with x86 Lua 5.4 linked to nova-lua.dll.
-- lua vale_pose.lua <built mods/lantern-vale directory>
local mod = assert(arg[1], "supply the built Lantern Vale folder")
package.path = mod .. "/?.lua"
package.cpath = mod .. "/?.dll"
local native = require("vale_draw")
assert(type(native.apply) == "function" and type(native.finish_frame) == "function")

local sample, rendered
package.loaded.vale_draw = {apply = function(...) rendered = {...} end}
nova = {side = "client", on = function(event, callback)
    if event == "animation.pose" then sample = callback end
end}
local state = {id = 7, seq = 12, x = 1000020, y = -1000000, z = 27, radius = 8, elapsed = 0, duration = 1000}
require("vale_visual").install(function() return state end)
for _, key in ipairs({
    {"windup", 0, 0}, {"windup", 200, 6}, {"windup", 660, 18}, {"windup", 1000, 18},
    {"impact", 0, 18}, {"impact", 500, -4}, {"impact", 1000, -1},
    {"cooldown", 0, -1}, {"cooldown", 500, 0}
}) do
    state.phase, state.elapsed = key[1], key[2]
    rendered = nil
    sample({id = 6, frame = "wrong"})
    assert(not rendered, "attack pose affected a different creature")
    sample({id = 7, frame = "target"})
    assert(rendered[1] == "target" and #rendered[2] == 8 and rendered[2][7] == key[3], key[1])
    assert(rendered[3] == state.x and rendered[4] == state.y and rendered[5] == 27 and rendered[6] == 8)
    assert(rendered[9] == 7 and rendered[10] == 12)
    assert((rendered[11] == 0) == (key[1] == "cooldown"))
end
print("Passed native module loading, 9 pose samples, target identity, and telegraph material selection.")
