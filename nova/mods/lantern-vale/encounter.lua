-- Only the authority advances phases, tests range, resolves damage and checkpoints.
-- A remote client interpolates elapsed time for drawing and consumes server outcomes.
local M = {}
local duration = {idle = 0, windup = 2400, impact = 500, cooldown = 3500}
local radius, damage = 8, 12

local function fields(record)
    local values = {}
    for word in record:gmatch("[^|]+") do values[#values + 1] = word end
    return values
end

local function integer(s)
    local n = math.tointeger(tonumber(s))
    assert(n and n >= 0, "invalid Lantern Vale checkpoint integer")
    return n
end

local function blank()
    return {phase="idle", seq=0, elapsed=0, hits=0, radius=radius, duration=0, id=0, x=0, y=0, z=0}
end

local function checkpoint(s)
    return table.concat({2, s.phase, s.seq, s.elapsed, s.hits}, "|")
end

local function restore(record)
    local s = blank()
    if not record then return s end
    local a = fields(record)
    -- v1 stored progress as milliseconds remaining and had no hit counter.
    assert((a[1] == "1" and #a == 4) or (a[1] == "2" and #a == 5),
        "unsupported or invalid Lantern Vale checkpoint; preserve the original world save")
    s.phase = a[2]
    s.duration = assert(duration[s.phase], "invalid Lantern Vale saved phase")
    s.seq = integer(a[3])
    local time = integer(a[4])
    assert(time <= s.duration, "invalid Lantern Vale phase time")
    s.elapsed = a[1] == "1" and s.duration - time or time
    s.hits = a[1] == "1" and 0 or integer(a[5])
    return s
end

local function logState(s)
    nova.log(("VALE STATE phase=%s seq=%d elapsed=%d id=%d x=%.3f y=%.3f z=%.3f hits=%d")
        :format(s.phase, s.seq, s.elapsed, s.id, s.x, s.y, s.z, s.hits))
end

function M.install(native)
    local s, worldKey, previousMode, lastRequest, sinceSave, sinceSend
    local pending = {}

    local function sendState(peer)
        if not s or s.id == 0 then return end
        nova.send(table.concat({"S", s.phase, s.seq, s.elapsed, s.hits, s.id, s.x, s.y, s.z}, "|"), peer)
    end

    local function outcome(seq, id, hp)
        nova.log(("VALE OUTCOME seq=%d peer=%d hp=%.4f"):format(seq, id, hp))
    end

    nova.on("net.message", function(e)
        if nova.side == "server" then
            if e.payload == "sync" then sendState(e.peer) end
            local ack = tonumber(e.payload:match("^A|(%d+)$"))
            if pending[e.peer] and pending[e.peer].seq == ack then pending[e.peer] = nil end
            return
        end
        if e.peer ~= 0 or e.remote ~= 1 then return end
        if previousMode ~= "remote" then s, previousMode, lastRequest = nil, "remote", 0 end
        local a = fields(e.payload)
        if a[1] == "S" and #a == 9 and duration[a[2]] then
            local nextState = {phase=a[2], seq=integer(a[3]), elapsed=integer(a[4]),
                hits=integer(a[5]), id=assert(math.tointeger(tonumber(a[6]))),
                x=assert(tonumber(a[7])), y=assert(tonumber(a[8])), z=assert(tonumber(a[9])),
                duration=duration[a[2]], radius=radius}
            if not s or s.seq ~= nextState.seq or s.phase ~= nextState.phase then logState(nextState) end
            s = nextState
        elseif a[1] == "H" and #a == 5 then
            local seq, id, hp = integer(a[2]), integer(a[3]), assert(tonumber(a[4]))
            local attacker = assert(math.tointeger(tonumber(a[5])))
            if native.receive_health(e.world, id, hp, attacker) then nova.send("A|" .. seq) end
            outcome(seq, id, hp)
        elseif a[1] == "clear" then
            s = nil
        end
    end)

    nova.on("world.tick", function(e)
        local dt = math.max(0, math.tointeger(e.value) or 0)
        if e.remote == 1 then
            if previousMode ~= "remote" then s, previousMode, lastRequest = nil, "remote", 1000 end
            lastRequest = lastRequest + dt
            if not s and lastRequest >= 500 then nova.send("sync"); lastRequest = 0 end
            if s then s.elapsed = math.min(s.duration, s.elapsed + dt) end
            return
        end
        local key = native.identity(e.world)
        if not key then s, previousMode, worldKey = nil, nil, nil; return end
        if previousMode ~= "authority" or worldKey ~= key then
            local record = native.load(e.world)
            s = restore(record)
            worldKey, previousMode, sinceSave, sinceSend, pending = key, "authority", 0, 0, {}
            if record and record:sub(1,2) == "1|" then nova.log("VALE MIGRATION schema=1->2") end
            native.save(e.world, checkpoint(s))
            nova.log("VALE RESTORE world=" .. key .. " record=" .. checkpoint(s))
        end
        -- Correct stale Alpha entity packets until the victim applies this sequence.
        for id, hit in pairs(pending) do
            hit.age = hit.age + dt
            if hit.age >= 2000 then pending[id] = nil
            else native.cap_health(e.world, id, hit.hp) end
        end
        local id, x, y, z = native.warden(e.world, s.id)
        if not id then
            if s.id ~= 0 then nova.send("clear", -1); s.id = 0 end
            return
        end
        local discovered = s.id ~= id
        s.id, s.x, s.y, s.z = id, x, y, z
        if discovered then logState(s); sendState(-1) end
        local oldPhase = s.phase
        if s.phase == "idle" then
            if #native.targets(e.world, x, y, z, radius + 4) > 0 then
                s.phase, s.seq, s.elapsed = "windup", s.seq + 1, 0
            end
        else
            s.elapsed = math.min(duration[s.phase], s.elapsed + dt)
            if s.elapsed >= duration[s.phase] then
                if s.phase == "windup" then
                    s.phase = "impact"
                    for _, victim in ipairs(native.targets(e.world, x, y, z, radius)) do
                        local hp = native.strike(e.world, victim, damage, s.id)
                        if hp then
                            s.hits = s.hits + 1
                            if nova.side == "server" then
                                pending[victim] = {seq=s.seq, hp=hp, age=0}
                                nova.send(table.concat({"H", s.seq, victim, hp, s.id}, "|"), -1)
                            end
                            outcome(s.seq, victim, hp)
                        end
                    end
                elseif s.phase == "impact" then s.phase = "cooldown"
                else s.phase = "idle" end
                s.elapsed = 0
            end
        end
        s.duration = duration[s.phase]
        sinceSave, sinceSend = sinceSave + dt, sinceSend + dt
        if s.phase ~= oldPhase or (s.phase ~= "idle" and sinceSave >= 250) then
            native.save(e.world, checkpoint(s))
            sinceSave = 0
        end
        if s.phase ~= oldPhase then logState(s) end
        if s.phase ~= oldPhase or sinceSend >= 500 then sendState(-1); sinceSend = 0 end
    end)
    return function() return s and s.id ~= 0 and s or nil end
end
return M
