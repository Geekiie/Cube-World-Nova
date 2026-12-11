local draw = require("vale_draw")
local assets = require("visuals.warden")
local M = {}

local function sample(keys, t)
    for i = 2, #keys do
        local a, b = keys[i - 1], keys[i]
        if t <= b[1] then
            local u = (t - a[1]) / (b[1] - a[1])
            u = u * u * (3 - 2 * u)
            local pose = {}
            for j = 1, #a[2] do
                pose[j] = a[2][j] + u * (b[2][j] - a[2][j])
            end
            return pose
        end
    end
    return keys[#keys][2]
end

function M.install(getState)
    if nova.side ~= "client" then return end
    local capture = os.getenv("NOVA_VALE_CAPTURE_DIR")
    if capture and capture ~= "" then
        draw.capture_to(capture)
        nova.on("render.frame_complete", function(e) draw.finish_frame(e.device) end)
    end
    nova.on("animation.pose", function(e)
        local state = getState()
        if not state or e.id ~= state.id then return end
        local keys = assets.poses[state.phase]
        if not keys then return end
        local fraction = math.max(0, math.min(1, state.elapsed / math.max(1, state.duration)))
        local material = assets.material[state.phase]
        draw.apply(e.frame, sample(keys, fraction), state.x, state.y, state.z, state.radius,
                   state.phase, fraction, state.id, state.seq,
                   material and material.color or 0, material and material.width or 0,
                   material and material.glow or 0)
    end)
end

return M
