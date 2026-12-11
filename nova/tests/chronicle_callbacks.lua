-- Exercise the mod's actual registered controls and network handlers in a stock Lua process.
local mod=assert(arg[1]).."/wollay-quests"
package.path=mod.."/?.lua;"..package.path
local realm,otherRealm=string.rep("b",32),string.rep("c",32)
local token=string.rep("a",32)
local callbacks,sent,pages,words={},{},{},{}
local notebook,requests,draws=nil,0,0
local carried={}
local packStowed=0
local native={
    paper_begin=function() end,paper_end=function() end,
    identity=function() return "Wayfarer fixture" end, field_realm=function() return realm end,
    adopt_quest=function() return true end, character_epoch=function() return 1 end,
    credential=function() return token end, position=function() return 110,53,24 end,
    profile=function() return "Kora",6 end, players=function() return {7} end,
    vicinity=function() return {} end, read_waypost=function() end, checkpoint=function() end,
    note_character=function(key)
        local keys={[74]="j",[69]="é",[65]="a"}
        return keys[key]
    end,
    map_open=function() return false end,
    field_species_name=function(_,race) if race==27 then return "Scottish terrier" end end,
    stow_for_reading=function() packStowed=packStowed+1 end,
    pack_notebook=function() requests=requests+1 end,
    field_store=function(_,server,character,key,value)
        assert(character==token and (server==realm or server==otherRealm))
        local address=server.."/"..character.."/"..key
        if value then pages[address]=value;return true end
        return pages[address]
    end,
    bond_origins=function(_,server,character) return character==token and (carried[server] or {}) or {} end,
    field_survey=function() return {x=110,y=53,z=24,day=1,scope=0,facts={{"catch-83","Lantern Koi",3,24}}} end,
    panel=function() draws=draws+1 end,caption=function(_,_,_,s) words[#words+1]=s;return #s*6 end,
}
local function install(side)
    callbacks,sent={},{}
    package.loaded["quest_"..side]=native
    nova={side=side,ids={HostilityPlayer=0},binding=function(k) if k=="journal" then return 74,"J" elseif k=="quests" then return 75,"K" end;return 82,"R" end,
        heard_rumors=function() return {} end,interaction_focus=function() end,model=function() return 1 end,
        on=function(name,fn) callbacks[name]=fn end,
        define_item=function(key) notebook="wollay-quests:"..key;return notebook end,
        send=function(payload,peer) sent[#sent+1]={payload,peer} end}
    assert(loadfile(mod.."/main.lua"))()
end
local e={remote=0,world=1,game=2,id=7,name="Kora",local_player=1,hostility=0,seed=2015,value=250,width=960,height=580}
local function run(which) return assert(callbacks[which])(e) end
local function press(key) e.key=key;assert(run("input.key")==1) end
local function guide(action)
    local saved=e.record
    e.record="field-guide-"..(action or "open")
    local result=run("journal.record");e.record=saved
    return result
end
install("client")
run("world.tick");run("ui.draw");run("world.tick")
assert(requests==0 and draws==0)
e.key=74;assert(run("input.key")~=1)
e.item=notebook;run("item.use");assert(packStowed==0 and guide("available")==1)
assert(guide()==1);press(13);run("ui.draw")
assert(requests==0 and packStowed==1 and table.concat(words," "):find("Lantern Koi",1,true))

press(27);assert(guide()==1);words={};run("ui.draw")
assert(requests==0 and packStowed==2 and table.concat(words," "):find("24 cm",1,true))
press(78);press(74);press(69);press(8);press(65);press(13)
words={};run("ui.draw")
assert(table.concat(words," "):find("Personal note",1,true) and table.concat(words," "):find("ja",1,true))
press(78);press(69);press(27)
assert(requests==0)

-- A second sketch can start on a rumor page. Neither Enter nor Escape leaks into chat.
press(27)
nova.heard_rumors=function() return {"A light on the bank"} end
assert(guide()==1);press(9);press(13);words={};run("ui.draw")
assert(table.concat(words," "):find("Lantern Koi",1,true))
nova.heard_rumors=function() return {} end


install("server")
run("world.tick")
e.payload="H|"..token;e.peer=7;run("net.message")
assert(sent[#sent][1]=="B|"..token.."|"..realm and sent[#sent][2]==7)
install("client")
e.remote=1;e.world=3;run("world.tick");run("ui.draw")
e.value=1000;run("world.tick")
assert(sent[#sent][1]=="H|"..token)
e.peer=1;e.payload="B|"..token.."|"..realm;run("net.message")
e.item=notebook;assert(guide()~=1);words={};run("ui.draw")
assert(not table.concat(words," "):find("Lantern Koi",1,true))
e.peer=0;e.payload="B|"..token.."|"..otherRealm;run("net.message");words={};run("ui.draw")
assert(not table.concat(words," "):find("Lantern Koi",1,true))
e.world=4;run("world.tick");run("ui.draw")
e.peer=0;e.payload="B|"..token.."|"..realm;run("net.message")
assert(guide()==1);words={};run("ui.draw")
assert(table.concat(words," "):find("ja",1,true))
assert(guide("previous")==1);words={};run("ui.draw")
assert(table.concat(words," "):find("24 cm",1,true))
-- An authoritative record updates the book silently even while closed.
press(27);words={};run("ui.draw")
local quiet=#words
e.record,e.layer,e.marks,e.deepest,e.day,e.px,e.py,e.pz="inscription",2,4,0,11,143,53,24
run("journal.record");run("ui.draw");assert(#words==quiet)
assert(guide()==1);words={};run("ui.draw");assert(table.concat(words," "):find("RAD means root",1,true))
e.record,e.deepest="depth",100;run("journal.record")
e.deepest=10;run("journal.record");words={};run("ui.draw")
assert(table.concat(words," "):find("RAD means root",1,true),"an incoming depth record moved the open page")
local foundDepth=false
for _=1,12 do
    press(39);words={};run("ui.draw")
    if table.concat(words," "):find("100",1,true) then foundDepth=true;break end
end
assert(foundDepth,"deepest descent can still be read")
local function catchFor(id,x)
    e.id,e.record,e.species,e.length,e.px=id,"catch",83,29,x
    run("journal.record")
end
catchFor(8,9330)
local prefix=realm.."/"..token.."/"
assert(not pages[prefix.."r4_0"])
catchFor(7,4120)
assert(pages[prefix.."r2_0"]:find("landed-83|4120|",1,true))
-- Queue a receipt until the reconnecting owner has the authenticated world identity.
e.world=5;run("world.tick");run("ui.draw")
catchFor(7,9330)
assert(not pages[prefix.."r4_0"])
e.peer=0;e.payload="B|"..token.."|"..realm;run("net.message")
run("ui.draw")
assert(pages[prefix.."r4_0"]:find("|29|Lantern Koi",1,true))
-- An unnamed companion uses the local species caption, even when the name on
-- the incoming journal belongs to its writer.
e.record,e.species,e.words,e.layer,e.rx,e.ry,e.marks="shared-unnamed",27,"The author",18,3,0,8
run("journal.record")
assert(pages[prefix.."r4_0"]:find("Scottish terrier kept watch",1,true))
-- An owner's persisted pet can return in a pack in another region. Only the
-- originating realm gets its memory, after the original character reconnects.
e.record="bond-origin";e.layer=0
assert(run("journal.record")==tonumber(realm:sub(1,8),16)+1)
e.layer=7
assert(run("journal.record")==tonumber(token:sub(25),16)+1)
e.world=6;run("world.tick");run("ui.draw")
assert(run("journal.record")==0)
carried[realm]={{record="bond",layer=4,px=12419,py=4100,pz=-8,day=21}}
local key="r6_2"
e.payload="B|"..token.."|"..otherRealm;run("net.message");run("ui.draw")
assert(not pages[otherRealm.."/"..token.."/"..key])
e.world=7;run("world.tick");run("ui.draw")
e.payload="B|"..token.."|"..realm;run("net.message");run("ui.draw")
local words=assert(pages[prefix..key])
assert(words:find("memory-bond-4-12419-4100--8-21|12419|4100|-8|21",1,true))
print("PASS actual Chronicle callbacks: quiet travel, native Journal entry, retired item and standalone shortcut, hall tab, sketch, authenticated host acknowledgment, isolated realms, reconnect.")

-- Two receipts arrive while a reader holds the character file. The first
-- write fails without exposing a half-updated folio. Both are retried in order.
local writePage=native.field_store
local locked=true
native.field_store=function(game,server,char,key,value)
    if locked and key=="r8_0" and value then error("Could not save Chronicle page") end
    return writePage(game,server,char,key,value)
end
catchFor(7,17701)
catchFor(7,19700)
assert(not pages[prefix.."r8_0"] and not pages[prefix.."r9_0"])
local function fieldReceipt(values)
    local copy={}
    for k,v in pairs(e) do copy[k]=v end
    for k,v in pairs(values) do copy[k]=v end
    callbacks["journal.record"](copy)
end
fieldReceipt{record="tower-carving",px=17701,py=100,pz=20,day=7,floor=19,layer=1,marks=1,words="The winding gear"}
fieldReceipt{record="depth",px=17701,py=100,pz=20,day=7,deepest=60,landing=60,abyss=1,reached=1}
fieldReceipt{record="played-set",px=17701,py=100,pz=20,day=7,layer=1,marks=3,listeners=2}
fieldReceipt{record="heard-set",px=17701,py=100,pz=20,day=7,layer=1,marks=2,listeners=1}
fieldReceipt{record="abyss-cache",px=17701,py=100,pz=20,day=7,landing=133119}
locked=false
e.value=1600;run("world.tick");run("ui.draw")
assert(pages[prefix.."r8_0"]:find("landed-83|17701|",1,true))
assert(pages[prefix.."r9_0"]:find("landed-83|19700|",1,true))
local leaf=assert(pages[prefix.."r8_0"])
for _,key in ipairs({"ascent-carving-1-1","descent-abyss-3","song-played-1-3","song-heard-1-2","descent-cache-133119"}) do
    assert(leaf:find(key.."|",1,true),key)
end
local atlas=pages[prefix.."atlas"]
run("ui.draw")
assert(pages[prefix.."atlas"]==atlas)
print("PASS the two pending receipts survive a rejected personal write, preserve ordering and save once.")


-- Publish a first page in new country while its atlas is locked. The author's
-- hand moves on before the write succeeds. Keep one note and its first position.
native.field_survey=function() return {x=22462,y=53,z=24,day=19,facts={}} end
local holdAtlas=true
native.field_store=function(game,server,char,key,value)
    if holdAtlas and key=="atlas" and value then error("Could not save Chronicle page") end
    return writePage(game,server,char,key,value)
end
assert(guide()==1);press(78);press(69);press(65);press(13)
assert(pages[prefix.."r10_0"]:find("|22462|53|24|19|1|0|éa",1,true))
assert(not pages[prefix.."atlas"]:find("r10_0",1,true))
native.field_survey=function() return {x=23009,y=53,z=29,day=20,facts={}} end
holdAtlas=false;e.value=1200;run("world.tick");run("ui.draw")
local _,count=pages[prefix.."r10_0"]:gsub("note%-","")
assert(count==1 and pages[prefix.."atlas"]:find("r10_0",1,true))
assert(not pages[prefix.."r11_0"])

-- A public page can be copied only while reading that desk. Both controls
-- for leaving the desk release it. Ordinary travel remains free of register ink.
e.px,e.py,e.pz,e.day,e.layer,e.total,e.district,e.marks=110,53,24,6,1,1,73463,5|(2<<3)|(3<<6)
e.record,e.words,e.town="regional-register","Sella","Alder"
run("journal.record");press(13)
assert(pages[prefix.."r0_0"]:find("archive-return-73463-1",1,true))
assert(pages[prefix.."r0_0"]:find("Sella brought the missing expedition home",1,true))
press(27)

-- The pack opens into the reader's hands before the spread appears. One
-- actual page change makes one rustle; an idle open book stays quiet.
local poses={}
native.book_pose=function(_,held,turning) poses[#poses+1]={held,turning} end
install("client")
e.remote,e.world,e.value=0,8,1000
run("world.tick");run("ui.draw");run("world.tick")
e.item=notebook
assert(guide()==1);run("ui.draw")
assert(poses[#poses][1] and not poses[#poses][2])
local opening=#poses
e.value=420;run("world.tick");run("ui.draw")
assert(#poses==opening)
press(33);run("ui.draw")
assert(#poses==opening+1 and poses[#poses][2])
press(27);run("ui.draw")
assert(not poses[#poses][1] and not poses[#poses][2])

-- The child page owns the native Journal binding except while typing into a note.
assert(guide("visible")==0 and guide("next")==0)
assert(guide()==1 and guide("visible")==1)
press(9);assert(guide("previous")==1 and guide("next")==1)
press(9);press(78);press(75);assert(guide("visible")==1)
press(27);assert(guide("visible")==1)
press(75);assert(guide("visible")==0)
assert(guide()==1);native.character_epoch=function() return 2 end
run("ui.draw");assert(guide("visible")==0)
print("PASS native Journal child controls: page wheel, hall wheel, draft priority, rebound leave key, character switch.")
