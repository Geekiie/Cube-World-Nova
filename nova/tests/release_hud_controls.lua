-- Exercise the packaged entry points without loading a graphics device or starting a game.
local root = assert(arg[1], "pass the materialized mods directory")

local function module(name, developer, side)
    local hooks, drawn, sends, given, logs = {}, {}, {}, {}, {}
    local env, loaded = {}, {}
    local function emit(event, value)
        local consumed = false
        for _, fn in ipairs(hooks[event] or {}) do
            if fn(value) == 1 then consumed = true end
        end
        return consumed
    end
    local nova = {
        side=side or "client", ids={HostilityPlayer=1,HostilityEnemy=2},
        on=function(event,fn)
            hooks[event]=hooks[event] or {}
            table.insert(hooks[event],fn)
        end,
        model=function() return 9 end,
        define_item=function() return 10 end,
        text=function(_,_,words) table.insert(drawn,words) end,
        give=function(id,count) table.insert(given,{id,count}) end,
        log=function(words) table.insert(logs,words) end,
        send=function(words,to) table.insert(sends,{words,to});return 1 end,
        arena_actor=function()
            return "Jun",100,120,145,70,1,126,148,70,1,2,-34,27
        end
    }
    setmetatable(env,{__index=_G})
    env.nova=nova
    env.os={getenv=function(key) if key=="NOVA_DEVELOPER_HUD" then return developer end end}
    env.require=function(dep)
        if not loaded[dep] then
            if dep=="vale_client" or dep=="vale_server" or dep=="vale_draw" then
                loaded[dep]={}
            else
                local path=root.."/"..name.."/"..dep:gsub("%.","/")..".lua"
                loaded[dep]=assert(loadfile(path,"t",env))()
            end
        end
        return loaded[dep]
    end
    assert(loadfile(root.."/"..name.."/main.lua","t",env))()
    return emit,drawn,sends,given,hooks,logs
end

local frame={id=18,width=1024,height=720}
local function release(setting)
    for _,name in ipairs({"damage-display","wollay-combat","combat-events","wollay-fauna","wollay-items","zz-nova-fieldcraft"}) do
        local emit,drawn,_,_,hooks=module(name,setting)
        if name=="wollay-combat" and hooks["ui.draw"] then
            emit("net.message",{peer=5,payload="outsider"})
            emit("ui.draw",{id=18,width=1024,height=720,skills_open=1})
            assert(#drawn==0,"unauthorized fight totals")
            emit("net.message",{peer=0,payload="Jun  Warrior   12.0 DPS"})
            emit("ui.draw",frame)
            assert(#drawn==0,"a recent fight must remain silent in the ordinary field")
            emit("ui.draw",{id=18,width=1024,height=720,skills_open=1})
            assert(#drawn==2 and drawn[1]=="Recent fight" and drawn[2]:find("12.0 DPS",1,true))
            drawn[1]=nil;drawn[2]=nil
        else
            assert(not next(hooks),name.." unexpectedly installed release handlers")
        end
        emit("ui.draw",frame)
        assert(#drawn==0)
    end
    local emit,drawn,sends,given=module("lantern-vale",setting)
    emit("ui.draw",frame)
    assert(not emit("input.key",{key=0x48,remote=0}))
    assert(not emit("input.key",{key=0x4C,remote=1}))
    emit("creature.tick",{local_player=1})
    emit("ui.draw",frame)
    assert(#drawn==0 and #sends==0 and #given==0)
    local server,_,acks=module("lantern-vale",setting,"server")
    server("net.message",{peer=4,payload="request"})
    assert(#acks==0,"a release host honored the author item request")
end

release(nil)
release("0")
release("true")

local emit,drawn,_,given=module("lantern-vale","1")
emit("ui.draw",frame);assert(#drawn==0)
assert(emit("input.key",{key=0x48,remote=0}))
emit("ui.draw",frame);assert(drawn[1]:find("request a Vale Lantern",1,true))
assert(emit("input.key",{key=0x4C,remote=0}))
emit("creature.tick",{local_player=1})
emit("ui.draw",frame)
assert(#given==1 and given[1][1]==10 and drawn[2]:find("Vale Lantern received",1,true))
local server,_,acks=module("lantern-vale","1","server")
server("net.message",{peer=4,payload="request"})
assert(#acks==1 and acks[1][1]=="grant" and acks[1][2]==4)

local damage,amounts=module("damage-display","1")
damage("combat.damage_applied",{local_player=1,value=12})
damage("ui.draw",frame)
assert(#amounts==1 and amounts[1]=="Damage taken 12 HP")
damage("world.tick",{value=2401});damage("ui.draw",frame)
assert(#amounts==1)
local dps,score=module("wollay-combat","1")
dps("net.message",{peer=0,payload="Jun  Warrior   12.0 DPS"})
dps("ui.draw",frame)
assert(score[1]:find("CURRENT FIGHT",1,true) and score[2]:find("Warrior",1,true))

local pvp,panel,requests=module("wollay-pvp",nil)
pvp("ui.draw",frame)
assert(#panel==0 and not pvp("input.key",{id=18,key=0x77}))
assert(#requests==0)
assert(pvp("input.key",{id=18,key=0x76}))
pvp("ui.draw",frame)
assert(#panel>0 and panel[1]:find("F7 close",1,true))
assert(#requests==1 and requests[1][1]=="B")
local shown=#panel
assert(pvp("input.key",{id=18,key=0x76}))
pvp("ui.draw",frame)
assert(#panel==shown)
print("Release HUD controls: idle and explicit author toggles, item grants, fight telemetry, and requested beacon scoreboard.")
