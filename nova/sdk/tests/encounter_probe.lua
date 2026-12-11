-- Installed only in disposable test games. Allow both observers to survive
-- repeated attacks while the late client's terrain streams from the server.
nova.on("stat.max_hp", function(e)
    if e.hostility == nova.ids.HostilityPlayer then return 1200 end
end)
if nova.side ~= "client" then return end
local driver = require("encounter_probe")
local controls = assert(os.getenv("NOVA_QA_CONTROLS"))
local role = assert(os.getenv("NOVA_QA_ROLE"))
local function requested(action)
    local f = io.open(controls .. "/" .. role .. "-" .. action, "rb")
    if f then f:close(); return true end
    return false
end

local tried, accepted, ready, hit, captured = false, false, false, false, false
local lastStatus, lastHP, capturedAfter = 0, nil, 0

nova.on("creature.tick", function(e)
    if accepted and e.remote == 1 and e.local_player == 1 and e.hp ~= lastHP then
        nova.log(("PROBE HEALTH peer=%d hp=%.4f"):format(e.id, e.hp))
        lastHP = e.hp
    end
end)

nova.on("ui.draw", function(e)
    if requested("stop") then driver.quit(e.game); return end
    if not tried then
        tried = true
        local errorMessage, screen
        accepted, errorMessage, screen = driver.join(e.game)
        nova.log(("PROBE CONNECT accepted=%s error_screen=%s message=%s"):format(
            tostring(accepted), tostring(screen), errorMessage))
        if role == "mismatch" then
            assert(not accepted and screen and errorMessage:find("mismatch", 1, true), errorMessage)
            driver.quit(e.game)
        else
            assert(accepted, errorMessage)
        end
        return
    end
    if not accepted then return end
    local peer, warden, scene, hp = driver.observe(e.game)
    if peer and warden ~= 0 and scene and not ready then
        ready = true
        nova.log(("PROBE IN WORLD peer=%d warden=%d hp=%.4f"):format(peer, warden, hp))
    end
    if os.time() - lastStatus >= 8 then
        nova.log(("PROBE VIEW world=%s mesh=%.1f creatures=%d player=%d,%d,%d"):format(driver.status(e.game)))
        lastStatus = os.time()
    end
    if ready and requested("hit") and not hit then
        hit = true
        local before, after = driver.damage(e.game, 50, 7)
        assert(before == 7 and after == 0, "unexpected engine HP delta")
        nova.log(("PROBE DAMAGE requested=50 before=%.1f after=%.1f lost=%.1f"):format(before, after, before - after))
    end
end)

-- Record the public event independently of the displayed amount the author mod draws.
nova.on("combat.damage_applied", function(e)
    if e.local_player == 1 then
        nova.log(("PROBE POST peer=%d before=%.4f after=%.4f lost=%.4f attacker=%d"):format(
            e.id, e.hp_before, e.hp_after, e.value, e.attacker))
    end
end)
nova.on("render.frame_complete", function(e)
    if hit and not captured then
        capturedAfter = capturedAfter + 1
        if capturedAfter == 2 then
            local ok, err = driver.capture(e.game, controls .. "/" .. role .. "-damage.ppm")
            assert(ok, tostring(err))
            captured = true
            nova.log("PROBE DAMAGE FRAME SAVED")
        end
    end
end)
