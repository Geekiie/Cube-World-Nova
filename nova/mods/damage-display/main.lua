-- The author HUD is available only in an explicitly configured development process.
if os.getenv("NOVA_DEVELOPER_HUD") ~= "1" then return end

-- Local player damage is applied on the owning client. An NPC hit in a
-- multiplayer world is applied by the host and reported to its attacker.
local lines = {}

local function record(label, amount)
    if #lines == 4 then table.remove(lines, 1) end
    lines[#lines + 1] = {
        text = string.format("%s %.4g HP", label, amount),
        remaining = 2400,
    }
end

nova.on("combat.damage_applied", function(e)
    if nova.side == "client" and e.local_player == 1 then
        record("Damage taken", e.value)
    elseif nova.side == "client" and e.local_attacker == 1 then
        record("Damage dealt", e.value)
    elseif e.remote == 0 and e.attacker > 0 then
        nova.send(string.pack("<d", e.value), e.attacker)
    end
end)

if nova.side == "client" then
    nova.on("net.message", function(e)
        if e.peer ~= 0 or #e.payload ~= 8 then return end
        local amount = string.unpack("<d", e.payload)
        if amount > 0 and amount < math.huge then record("Damage dealt", amount) end
    end)

    nova.on("world.tick", function(e)
        for i = #lines, 1, -1 do
            local line = lines[i]
            line.remaining = line.remaining - e.value
            if line.remaining <= 0 then table.remove(lines, i) end
        end
    end)

    nova.on("ui.draw", function(e)
        if e.id == nil then return end
        for i, line in ipairs(lines) do
            nova.text(28, e.height * 0.55 + (i - 1) * 20, line.text, 16)
        end
    end)
end
