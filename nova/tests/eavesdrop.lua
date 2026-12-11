-- Drive the production mod's client, offline authority and dedicated authority
-- callbacks in stock Lua. A fixture controls the bubble's native read receipt.
local mod=assert(arg[1]).."/wollay-quests/"
local token,realm=string.rep("a",32),string.rep("c",32)
local function runtime(side,remote,kind)
    local state={sent={},saved={},callbacks={},calls={},wall=false,second=true,read=false}
    local event={game=1,world=2,id=7,name="Wanderer",seed=61,local_player=1,hostility=0,remote=remote,width=960,height=720}
    local function vicinity()
        local a={0,0,kind,1,3,1,2,3,101,true,0,0,0,1,2}
        local b={0,0,kind,2,4,2,2,3,102,true,0,0,0,2,2}
        return state.second and {a,b} or {a}
    end
    local n={
        paper_begin=function() end,paper_end=function() end,
        identity=function() return "Adventure" end,field_realm=function() return realm end,
        credential=function() return token end,character_epoch=function() return 1 end,
        profile=function() return "Wanderer",4 end,adopt_quest=function() return true end,
        checkpoint=function(_,k,v) if v then state.saved[k]=v end;return state.saved[k] end,
        quest_commit=function(_,profile,journal,site,previous,updated)
            if state.blocked then return false end
            if site then
                local at="site/"..site
                local flags=state.saved[at] and tonumber(state.saved[at]:match("^1:(%d+)$")) or 0
                if flags~=previous then return false end
                if flags~=updated then state.saved[at]="1:"..updated end
            end
            state.saved["traveler/"..profile]=journal
            return true
        end,
        vicinity=vicinity,players=function() return {7} end,read_waypost=function() end,
        toggle=function() end,position=function() return 1,2,3 end,bond_origins=function() return {} end,
        field_store=function() end, map_open=function() return false end,pack_notebook=function() end,
        stow_for_reading=function(game) assert(game==event.game) end,
        project=function() end,caption=function() return 1 end,panel=function() end,portrait=function() end,
        listen_pair=function(_,id,a,b) return id==7 and a==101 and b==102 and state.second and not state.wall end,
        listen_line=function(_,a,b,turn,line,cancel)
            state.calls[#state.calls+1]={turn==1 and a or b,line,cancel}
            if not cancel and state.second and not state.wall and state.read then return 2 end
        end
    }
    local env=setmetatable({},{__index=_G})
    env.nova={side=side,ids={HostilityPlayer=0},model=function() return 1 end,
        define_item=function() return "journal" end,heard_rumors=function() return {} end,speak=function() end,
        binding=function(which) return which=="journal" and 74 or 82,which=="journal" and "J" or "R" end,
        interaction_hint=function() end,interaction_focus=function() end,
        on=function(name,fn) state.callbacks[name]=fn end,
        send=function(payload,peer) state.sent[#state.sent+1]={payload,peer} end}
    local loaded={quest_client=n,quest_server=n}
    env.require=function(name)
        if not loaded[name] then loaded[name]=assert(loadfile(mod..name..".lua","t",env))() end
        return loaded[name]
    end
    assert(loadfile(mod.."main.lua","t",env))()
    function state.tick(ms) event.value=ms;state.callbacks["world.tick"](event) end
    function state.draw() state.callbacks["ui.draw"](event) end
    function state.key(k) event.key=k;state.callbacks["input.key"](event) end
    function state.guide(action) event.record="field-guide-"..action;return state.callbacks["journal.record"](event) end
    function state.net(message,peer)
        event.peer,event.payload=peer,message;state.callbacks["net.message"](event)
    end
    function state.stage()
        local data=state.saved["traveler/by-seal/"..token] or ""
        return tonumber(data:match("\n%d+:0:0:(%d+):"))
    end
    return state
end

local late=runtime("client",0,3)
late.blocked=true
late.tick(250);late.draw();late.tick(250)
assert(not late.stage(), "a failed first discovery cannot leak into the live journal")
late.blocked=false;late.tick(500);late.draw()
assert(late.stage()==1, "the same site is discovered after storage returns")

for _,kind in ipairs({3,7}) do
    local solo=runtime("client",0,kind)
    solo.tick(250);solo.draw();solo.tick(250)
    solo.second=false;solo.tick(6000);solo.draw()
    assert(solo.stage()==1 and #solo.calls==0)
    solo.second=true;solo.wall=true;solo.tick(6000);solo.draw()
    assert(solo.stage()==1 and #solo.calls==0)
    solo.wall=false;solo.tick(250);assert(solo.guide("open")==1);solo.tick(6000);solo.draw()
    assert(solo.stage()==1 and #solo.calls==0)
    solo.key(27);solo.draw()
    assert(solo.calls[#solo.calls][1]==101)
    solo.tick(6000);solo.draw()
    assert(solo.stage()==1 and solo.calls[#solo.calls][1]==101)
    solo.read=true;solo.draw();solo.read=false;solo.draw()
    assert(solo.stage()==1 and solo.calls[#solo.calls][1]==102)
    if kind==3 then
        solo.blocked=true;solo.tick(5000);solo.read=true;solo.draw()
        assert(solo.stage()==1, "the last spoken line cannot advance an unsaved story")
        solo.blocked=false;solo.read=false;solo.tick(250);solo.draw()
        solo.tick(6000);solo.read=true;solo.draw();solo.read=false;solo.draw()
    end
    solo.tick(5000);solo.read=true;solo.draw()
    assert(solo.stage()==2)
end

local server=runtime("server",0,3)
local client=runtime("client",1,3)
server.tick(250);client.tick(250);client.draw()
server.net("H|"..token,7);server.tick(250)
local sent=0
local function receive()
    while sent<#server.sent do
        sent=sent+1
        local m=server.sent[sent]
        assert(m[2]==7)
        client.net(m[1],0)
    end
end
receive();client.draw()
assert(client.calls[#client.calls][1]==101)
server.tick(5000);client.tick(5000);client.read=true;client.draw()
local first=client.sent[#client.sent][1]
assert(first:match("^Y|"))
local before=#server.sent
server.net(first,8);server.net(first:gsub(token,string.rep("d",32)),7)
server.net(first:gsub("|1$","|2"),7)
assert(server.stage()==1 and #server.sent==before)
server.net(first,7);receive()
client.read=false;client.draw();assert(client.calls[#client.calls][1]==102)
server.net(first,7);server.tick(5000);client.tick(5000);client.read=true;client.draw()
local second=client.sent[#client.sent][1]
assert(second~=first and second:match("|2$"))
server.wall=true;server.net(second,7);assert(server.stage()==1)
server.wall=false;server.tick(250);receive();client.read=false;client.draw()
assert(client.calls[#client.calls][1]==101)
server.net(second,7);assert(server.stage()==1)
server.tick(6000);client.tick(6000);client.read=true;client.draw()
server.net(client.sent[#client.sent][1],7);receive()
client.draw();server.tick(6000);client.tick(6000);client.draw()
server.net(client.sent[#client.sent][1],7);assert(server.stage()==2)
server.net(client.sent[#client.sent][1],7);assert(server.stage()==2)
print("Two offline exchanges and private dedicated turn receipts passed, including interrupted and stale conversations.")
