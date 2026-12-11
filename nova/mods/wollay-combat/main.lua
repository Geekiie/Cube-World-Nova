-- An ordinary traveler can compare a recent fight by opening Skills. Developer
-- mode additionally keeps the historical live comparison on the field.
local alwaysVisible = os.getenv("NOVA_DEVELOPER_HUD") == "1"
local fightBreak, reviewTime = 8000, 60000

-- The authority measures actual HP removed by each player. Peers receive the same
-- periodic scoreboard, including observers who arrive in the middle of a fight.
local players, totals, display = {}, {}, {}
local time, started, lastHit, lastBroadcast = 0, nil, 0, 0
local world, seed, remote
local classes = { "Warrior", "Ranger", "Mage", "Rogue", "Runekeeper" }

nova.on("creature.tick", function(e)
    if e.remote == 0 and e.hostility == nova.ids.HostilityPlayer then
        local role=classes[e.class] or "Adventurer"
        local previous=players[e.id]
        if previous and (previous.name~=e.name or previous.class~=role) then totals[e.id]=nil end
        players[e.id] = { name = e.name, class = role }
    end
end)

nova.on("combat.damage_applied", function(e)
    if e.remote ~= 0 or e.hostility ~= nova.ids.HostilityEnemy or not players[e.attacker] then return end
    if not started or time - lastHit >= fightBreak then
        totals, started = {}, time
    end
    totals[e.attacker] = (totals[e.attacker] or 0) + e.value
    lastHit = time
end)

local function scoreboard()
    local rows = {}
    if started and time - lastHit < reviewTime then
        local seconds = math.max(1, (lastHit - started) / 1000)
        for id, damage in pairs(totals) do
            local player = players[id]
            if player then
                rows[#rows + 1] = { id = id, damage = damage, dps = damage / seconds, player = player }
            end
        end
    end
    table.sort(rows, function(a, b)
        if a.damage == b.damage then return a.id < b.id end
        return a.damage > b.damage
    end)
    local lines = {}
    for _, row in ipairs(rows) do
        local name = row.player.name:gsub("%c", "")
        if #name == 0 then name = "Player " .. row.id end
        lines[#lines + 1] = string.format("%s  %s   %.1f DPS", name, row.player.class, row.dps)
    end
    return lines
end

nova.on("world.tick", function(e)
    if e.world ~= world or e.seed ~= seed or e.remote ~= remote then
        players, totals, display = {}, {}, {}
        time, started, lastHit, lastBroadcast = 0, nil, 0, 0
        world, seed, remote = e.world, e.seed, e.remote
    end
    time = time + e.value
    -- A quiet host only refreshes a recent record occasionally for late arrivals.
    local cadence = time-lastHit<fightBreak and 500 or 2500
    if e.remote == 1 or time - lastBroadcast < cadence then return end
    lastBroadcast = time
    local hadRows = #display > 0
    display = scoreboard()
    if nova.side == "server" and (#display > 0 or hadRows) then
        nova.send(table.concat(display, "\n"), -1)
    end
end)

if nova.side == "client" then
    nova.on("net.message", function(e)
        if e.peer ~= 0 then return end
        local lines = {}
        for line in e.payload:gmatch("[^\n]+") do lines[#lines + 1] = line end
        display = lines
    end)
    nova.on("ui.draw", function(e)
        if not e.id or #display == 0 or (not alwaysVisible and e.skills_open~=1) then return end
        local y=e.height*.66
        local rows=math.min(#display,4)
        nova.text(12,y,alwaysVisible and "DPS  (CURRENT FIGHT)" or "Recent fight",13)
        for i=1,rows do nova.text(12,y+16*i,display[i],12) end
    end)
end
