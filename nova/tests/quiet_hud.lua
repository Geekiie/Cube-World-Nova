-- Run with stock Lua 5.4 from LivingWorld. Draw events use the installed code paths.
local callbacks, drawn, said, hints = {}, {}, {}, {}
local focus, map = nil, false
nova = {
    side="client", ids={HostilityPlayer=1},
    on=function(event,fn) callbacks[event]=fn end,
    binding=function(action) return action=="interact" and 82 or 74, action=="interact" and "R" or "J" end,
    interaction_focus=function() return focus end,
    interaction_hint=function(line) hints[#hints+1]=line end,
    speak=function(id,line,direct) said[#said+1]={id,line,direct}; return true end,
}
local function read(file) return assert(loadfile(file))() end
local mods=arg[1] or "overrides"
package.path=mods.."/wollay-quests/?.lua;"..package.path
local function quest(file) return read(mods.."/wollay-quests/"..file) end
local ui=quest("quest_ui.lua")
local stories=quest("stories.lua")
local journal=arg[1] and quest("journal.lua") or read("../Expansion/mods/wollay-quests/journal.lua")
local e={width=1024,height=720,game=1}
local n={
    map_open=function() return map end,
    map_reference=function() return 184,-32 end,
    annotations=function() return {{0,0,1,"unknown","?"},{1,1,1,"river","Brook"}} end,
    project=function(_,x,y,z,onMap) if onMap==map then return 512,355 end end,
    caption=function(_,x,y,text) drawn[#drawn+1]=text; return #text*7 end,
    panel=function() end,portrait=function() end,
}
local s={clock=0,book=journal.empty(),flags={},nodes={},models={}}
local k=journal.key(3,0,0)
local function actor(node,id,range) return {0,0,3,node,range,1,1,1,id,true,[16]=true} end
s.book.records[k]={k=3,x=0,y=0,stage=1,reward=0}
s.nodes={actor(1,101,50),actor(2,107,52)}
s.lastText="Old notification"; s.messageUntil=9999999
for ms=0,300000,250 do
    s.clock=ms
    ui.draw(n,e,stories,s,journal)
end
assert(#drawn==0 and #said==0 and #hints==0,"ordinary road produced UI")
-- The opt-in combat review is covered by release_hud_controls.lua.
for _,mod in ipairs({"damage-display"}) do
    callbacks={}
    read(mods.."/"..mod.."/main.lua")
    assert(not next(callbacks),mod.." enabled developer telemetry")
end
s.nodes={actor(1,101,4),actor(2,107,5)}
-- An ordinary shopkeeper and a quest conversation occupy the same corner.
-- Only the visible actor under the reticle may consume a deliberate interaction.
focus=555
ui.draw(n,e,stories,s,journal)
assert(not s.prompt and #hints==0)
focus=107
s.nodes[2][16]=false
ui.draw(n,e,stories,s,journal)
assert(not s.prompt)
s.nodes[2][16]=true
s.book.records[k].stage=2
ui.draw(n,e,stories,s,journal)
assert(s.prompt and s.prompt.id==107 and #hints==1)
s.book.records[k].stage=1
focus=nil; hints={}
ui.draw(n,e,stories,s,journal)
ui.draw(n,e,stories,s,journal)
s.clock=s.clock+30000
ui.draw(n,e,stories,s,journal)
assert(#said==0,"a nearby quest actor spoke without a private conversation")
assert(#drawn==0,"a conversation leaked to a screen caption")
s.nodes={}
s.spoken={id=201,text="I held the gate.",expires=s.clock+500}
ui.draw(n,e,stories,s,journal)
assert(#said==1 and said[1][1]==201 and said[1][3])
s.spoken={id=202,text="Gone",expires=s.clock-1}
ui.draw(n,e,stories,s,journal)
assert(#said==1 and not s.prompt)
map=true; ui.draw(n,e,stories,s,journal)
assert(#drawn==2 and drawn[1]=="Brook" and drawn[2]=="E 184   N -32","map exposed a hidden mystery or lost its coordinates")
map=false
s.waypost="Old Mill, east"; s.signPoint={1,2,3}; focus=false
ui.draw(n,e,stories,s,journal); assert(not s.signFocused)
focus=nil;ui.draw(n,e,stories,s,journal); assert(s.signFocused and #hints==1)
s.sign={text=s.waypost,expires=s.clock+1000};ui.draw(n,e,stories,s,journal)
assert(#drawn>1)
drawn={};s.waypost=nil;ui.draw(n,e,stories,s,journal);assert(#drawn==0)
s.open=true;s.showRumors=true;s.rumors={"Follow the cart road to the bell."}
ui.draw(n,e,stories,s,journal);assert(table.concat(drawn," "):find("cart road",1,true))
print("Quiet HUD fixture passed. Road, nearby actors, requested dialogue, map, waypost and personal notes.")

-- Four independent voices can fill several pages at a compact drawable size.
if s.rumorPageCount then
    e.width,e.height=376,300
    s.open,s.showRumors,s.rumorPage=true,true,1
    s.rumors={}
    local names={"FirstWitness","SecondWitness","ThirdWitness","FourthWitness"}
    for i,name in ipairs(names) do s.rumors[i]=name.." "..string.rep("through the old culvert ",9).."End"..i end
    drawn={};ui.draw(n,e,stories,s,journal)
    assert(s.rumorPageCount>1)
    local ink={}
    for page=1,s.rumorPageCount do
        s.rumorPage=page;drawn={};ui.draw(n,e,stories,s,journal)
        for _,line in ipairs(drawn) do ink[#ink+1]=line end
    end
    local text=table.concat(ink," ")
    for i,name in ipairs(names) do assert(text:find(name,1,true) and text:find("End"..i,1,true)) end
end

-- The host admits players at the native site. The optional scoreboard gives
-- them the same signed chart coordinates as the field map.
local pvp=mods.."/wollay-pvp/main.lua"
local source=assert(io.open(pvp,"rb"))
local signed=source:read("*a"):find("chartX",1,true)
source:close()
if signed then
    callbacks,drawn={},{}
    package.path=mods.."/wollay-pvp/?.lua;"..package.path
    if not arg[1] then package.path="../Expansion/mods/wollay-pvp/?.lua;"..package.path end
    nova.text=function(_,_,text) drawn[#drawn+1]=text end
    nova.send=function() end
    nova.arena_actor=function()
        return "Jun",265,8340587,8387690,131,1,8340590,8387696,131,14,14,-48018,-912
    end
    read(pvp)
    callbacks["ui.draw"]({id=1,height=720})
    assert(#drawn==0)
    callbacks["input.key"]({key=0x76,id=1})
    callbacks["ui.draw"]({id=1,height=720})
    local text=table.concat(drawn," ")
    assert(text:find("X -48018 / Y -912",1,true) and text:find("offset +3 / +6",1,true))
    assert(not text:find("8340590",1,true))
end

-- The binding wording identifies the supported-release build. Older SDK snapshots
-- still exercise the pre-existing prompt checks above with their original hints.
if stories[5].steps[3].words:find("Hold Climb",1,true) then
    local oldBinding=nova.binding
    local oldCaregiver=n.ranger_caregiver_target
    local behind=nil
    n.ranger_caregiver_target=function(_,patient,healer)
        return patient==1201 and healer==1202 and behind==healer
    end
    nova.binding=function(action)
        if action=="climb" then return 69,"E" end
        if action=="interact" then return 84,"T" end
        return oldBinding(action)
    end
    local rescue=journal.key(5,8,11)
    local held={clock=0,book=journal.empty(),flags={[rescue]=1},nodes={},models={},hold=rescue}
    held.book.records[rescue]={k=5,x=8,y=11,stage=4,reward=0}
    local function rangerActor(node,id,distance)
        return {8,11,5,node,distance,1,1,1,id,true,[16]=true}
    end
    held.nodes={rangerActor(2,1201,2.25),rangerActor(3,1202,4.2)}
    map=false
    for _,choice in ipairs({{false,"lower"},{1201,"lower"},{1202,"escort"},{8888,false}}) do
        focus=choice[1] or nil; hints={}
        ui.draw(n,e,stories,held,journal)
        if choice[2] then
            assert(held.prompt and held.prompt.verb==choice[2])
            if choice[2]=="lower" then
                assert(held.prompt.focus==focus and #hints==1 and hints[1]:find("E+T",1,true))
            else assert(held.prompt.id==1202 and not hints[1]:find("throw",1,true)) end
        else assert(not held.prompt and #hints==0) end
    end
    if ui.promptFocused then
        focus=1201;behind=1202
        ui.draw(n,e,stories,held,journal)
        local rescuePrompt=held.prompt
        assert(rescuePrompt and rescuePrompt.verb=="escort" and ui.promptFocused(n,e,held,rescuePrompt))
        behind=8888;assert(not ui.promptFocused(n,e,held,rescuePrompt))
        ui.draw(n,e,stories,held,journal);assert(held.prompt.verb=="lower")
        behind=1202;held.nodes[2][16]=false
        ui.draw(n,e,stories,held,journal);assert(held.prompt.verb=="lower")
        held.nodes[2][16]=true;held.nodes[2][5]=6.1
        ui.draw(n,e,stories,held,journal);assert(held.prompt.verb=="lower")
        held.nodes[2][5]=4.2;held.hold=nil
        assert(not ui.promptFocused(n,e,held,rescuePrompt))
    end
    n.ranger_caregiver_target=oldCaregiver
    held.hold=nil;focus=1201;hints={}
    ui.draw(n,e,stories,held,journal)
    assert(held.prompt and held.prompt.verb=="carry")
    nova.binding=oldBinding;focus=nil
    print("Ranger lower and throw labels, occluded target, remapped controls and healer priority passed.")
end
