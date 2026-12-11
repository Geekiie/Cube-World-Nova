local lanternModel = nova.model("lantern.cub")
local lantern = nova.define_item("lantern", "Vale Lantern", lanternModel)
local hud = false
local developerHud = os.getenv("NOVA_DEVELOPER_HUD") == "1"
local grantRequested = false
local message = "L: request a Vale Lantern"
local pending = false

local native = require(nova.side == "server" and "vale_server" or "vale_client")
local encounter = require("encounter").install(native)
if nova.side == "client" then require("vale_visual").install(encounter) end

-- Patch 712 (the player, 2026-12-07: "Idk what this is supposed to be. He was on a tower on the road towards town. He
-- has a lantern head, but he's called a goblin. He's a red health bar, but doesn't attack me. He does this weird
-- aoe move ... He's stuck in place and doesn't do anything. I got a lantern from him that was a consumable. I ate
-- it, and it didn't do anything."): this example encounter (a brass-edged dais beside the survey road and its
-- Lantern Warden) is no longer placed in any world. The mod itself stays loaded, so the model and item numbers
-- every later mod was given are unchanged and a Vale Lantern already in a bag is still the same item; with no
-- warden in the world the encounter script idles and nothing drops a lantern.

nova.on("creature.spawn", function(e)
    if e.name == "Lantern Warden" then
        nova.set("head_model", lanternModel)
        nova.set("head_scale", 1.4)
    end
end)

-- Alpha owns player inventories on the client. The server approves a grant,
-- then the owning client inserts the item on its next simulation tick.
nova.on("net.message", function(e)
    if nova.side == "server" then
        if developerHud and e.payload == "request" then nova.send("grant", e.peer) end
    elseif pending and e.payload == "grant" and e.peer == 0 then
        pending = false
        grantRequested = true
    end
end)

if nova.side == "client" then
    nova.on("input.key", function(e)
        if developerHud and e.key == 0x48 then -- H
            hud = not hud
            return 1
        elseif developerHud and e.key == 0x4C then -- L
            if e.remote == 1 then
                pending = nova.send("request") == 1
            else
                grantRequested = true
            end
            return 1
        end
    end)
    nova.on("creature.tick", function(e)
        if grantRequested and e.local_player == 1 then
            grantRequested = false
            nova.give(lantern, 1)
            message = "Vale Lantern received. Use it from your inventory."
        end
    end)
    nova.on("item.use", function(e)
        if e.item == lantern then
            nova.set("sprint_ms", 5000)
            nova.sound("vale-chime.wav", 0.6)
            message = "The lantern grants five seconds of sprint."
            return 1
        end
    end)
    nova.on("ui.draw", function(e)
        if hud then nova.text(28, e.height - 78, message, 16) end
    end)
end
