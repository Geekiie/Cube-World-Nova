local M = {}
local fieldPlates = require("field_plates")
local travelerChart = require("traveler_chart")
local travelerStudies = require("traveler_studies")
local waysideStudies = require("wayside_studies")
local portraitPages = require("portrait_pages")
local siteStudies = require("site_studies")
local monumentStudies = require("monument_studies")
local campDream = require("camp_dream_leaf")
local fieldStudies = require("phenomena_plates")
local kindredVoices={"Dawncleft","Nightskein","Ossery","Hearthwick","Mirelune","Grisaille",
    "Sorrowmere","Thistlewren","Vesper","Ironroot","Cinderwake","Hollowmoon"}
local releaseWaters={
    {82,"Storm Fish","a high tarn in thunder"}, {83,"Lantern Koi","a lamp-lit fountain after dark"},
    {84,"Abyss Fish","a deep cave lake, with luminous bait"}, {86,"Tide Leviathan","deep water off a drifting boat"},
    {94,"Silver Perch","a ford or an opening in the ice"}, {95,"Deepwater Char","the deep channel of a river"}
}
local function voiceKey(choir) return "kindred-voices-"..choir end
local minerals={
    {"Iron","The brown grains leave a rust-colored stripe where the pick slides."},
    {"Silver","A clean gray face. The bright grains sit nearly white against it."},
    {"Gold","Warm yellow threads cross the ochre face where the rock broke."},
    {"Sandstone","Tan grains came apart along a pale band."},
    {"Emerald","Three greens in one fracture, darkest along the edge."},
    {"Sapphire","Midnight blue at the root of the seam, pale blue at the lip."},
    {"Ruby","The deep red went pink where a thin edge caught the light."},
    {"Diamond","Pale blue in the stone. The fresh edge flashed almost white."},
    {"Ice crystal","The crystal showed blue underneath a face as pale as frost."},
    {"Sun opal","A warm peach vein high in the islands. The grain was brightest at its center."},
}
local function rows(raw)
    if not raw then return {} end
    if raw:sub(1,3) ~= "C1\n" then error("Unknown Chronicle page version") end
    local list = {}
    for line in raw:sub(4):gmatch("[^\n]+") do list[#list+1] = line end
    return list
end
local function encode(lines) return "C1\n"..table.concat(lines,"\n") end
-- Early books wrote a second People entry for each of the named woodland animals.
-- Keep the oldest first sighting and every observation when reuniting those pages.
local woodlandNames={
    ["traveler-98-4c616e7465726e2048617274"]={"spirit-lantern-hart","The Lantern Hart"},
    ["traveler-59-4272696172204d6f7468"]={"spirit-briar-moth","The Briar Moth"},
    ["traveler-55-4c697374656e696e6720526f6f6b"]={"wildlife-rook","The Listening Rook"},
}
-- Earlier clients encoded a school as a named actor of its original Alpha race.
-- The combination distinguishes the perch from a sky fish and char from abyss fish.
local reefPlates=require("reef_plates")
local oldSchool={}
for key,plate in pairs(reefPlates) do
    local oldName=plate.name:sub(1,15)
    local hex=oldName:gsub(".",function(c) return ("%02x"):format(c:byte()) end)
    oldSchool["traveler-"..plate.race.."-"..hex]={key=key,name=oldName,fullName=plate.name}
end
for _,school in ipairs({
    {145,82,"Storm Fish"},{152,83,"Lantern Koi"},{153,84,"Abyss Fish"},{146,85,"Sky Fish"},
    {150,86,"Tide Leviathan"},{146,94,"Silver Perch"},{153,95,"Deepwater Char"}
}) do
    local name=school[3]
    local hex=name:gsub(".",function(c) return ("%02x"):format(c:byte()) end)
    oldSchool["traveler-"..school[1].."-"..hex]={key="shoal-"..school[2],name=name}
end
-- The observations belong to the owner of this leaf. Earlier ink records the
-- first sighting but cannot tell us when an already identified subject was met.
local datedMarks={
    {2,"i","Identified up close"}, {4,"e","Paused to eat"}, {8,"s","Found asleep"},
    {32,"m","On the move"}, {128,"a","Saw a fighting move"}, {64,"c","Confirmed the story"}
}
local markLabels={}
for _,mark in ipairs(datedMarks) do markLabels[mark[2]]=mark[3] end
markLabels.d="Reached deepest landing"
local function loadLeaf(raw)
    local entries, lookup, seen, aliases, scope, migrated = {}, {}, {}, {}, nil, false
    if raw and raw:sub(1,3)=="C2\n" then raw="C1\n"..raw:sub(4) end
    for _,line in ipairs(rows(raw)) do
        if line:sub(1,3)=="!s|" then
            scope=assert(tonumber(line:match("^!s|(%d+)$")),"Invalid Chronicle survey")
        elseif line:sub(1,3)=="!o|" then
            local key,kind,day,x,y,z=line:match("^!o|([%w-]+)|([a-z])|(-?%d+)|(%d+)|(%d+)|(-?%d+)$")
            local r=lookup[aliases[key] or key]
            assert(r and markLabels[kind] and tonumber(x)<16777216 and tonumber(y)<16777216,"Invalid dated study")
            r.stages=r.stages or {}
            r.stages[#r.stages+1]={kind=kind,day=tonumber(day),x=tonumber(x),y=tonumber(y),z=tonumber(z)}
        elseif line:sub(1,3)=="!g|" then
            local key,x,y,z,grid,name=line:match("^!g|(path%-[%d-]+)|(%d+)|(%d+)|(-?%d+)|([.wgrb]+)|([^|]*)$")
            local r=lookup[key]
            assert(r and #grid==289 and tonumber(x)<16777216 and tonumber(y)<16777216,"Invalid charted ground")
            r.grounds=r.grounds or {}
            r.grounds[#r.grounds+1]={x=tonumber(x),y=tonumber(y),z=tonumber(z),grid=grid,name=name}
        else
        local key,x,y,z,first,mask,best,name = line:match("^([%w-]+)|(%d+)|(%d+)|(-?%d+)|(-?%d+)|(%d+)|([^|]+)|(.+)$")
        -- Native field observations may arrive as Lua floats, even for zero.
        -- C1 pages written by earlier builds contain both 0 and 0.0.
        local amount=tonumber(best)
        if not key or seen[key] or not amount or amount<0 or amount==math.huge or amount~=amount then
            error("Invalid Chronicle entry")
        end
        seen[key]=true
        local original=key
        local legacy=woodlandNames[key]
        if legacy then key,name,migrated=legacy[1],legacy[2],true end
        local oldWatch=key:match("^memory%-vigil%-(%d+)$")
        if oldWatch and name=="The companion who kept watch" then
            key="memory-animalwatch-"..(tonumber(oldWatch)+1)
            amount,migrated=0,true
        end
        local corrected,title=siteStudies.earlier(key,name)
        if corrected then key,name,migrated=corrected,title,true end
        if key:match("^report%-0%-%d+%-%d+$") and name:find(" Look ",1,true) then
            name,migrated="A pilot once saw a pale shape pass behind a ridge.",true
        end
        local natural=tonumber(key:match("^creature%-(%d+)$"))
        if natural and natural>=120 and natural<=139 then
            key=(natural<=130 and "plant-" or "mineral-")..natural
            migrated=true
        end
        local school=oldSchool[key]
        if school and school.name==name then
            key,amount,migrated=school.key,0,true
            name=school.fullName or name
        end
        if original~=key then aliases[original]=key end
        local entry = {key=key,x=tonumber(x),y=tonumber(y),z=tonumber(z),first=tonumber(first),
                       mask=tonumber(mask),best=math.tointeger(amount) or amount,name=name}
        local prior=lookup[key]
        if prior then
            if entry.first<prior.first then
                prior.first,prior.x,prior.y,prior.z=entry.first,entry.x,entry.y,entry.z
            end
            if key:match("^memory%-animalwatch%-") and entry.best>prior.best then
                prior.name=entry.name
            end
            prior.mask=prior.mask|entry.mask
            prior.best=math.max(prior.best,entry.best)
        else
            entries[#entries+1]=entry
            lookup[key]=entry
        end
        end
    end
    return entries,lookup,scope,migrated
end
local function saveLeaf(entries,scope)
    local lines=scope and {"!s|"..scope} or {}
    local dated=false
    for _,r in ipairs(entries) do
        lines[#lines+1]=table.concat({r.key,r.x,r.y,r.z,r.first,r.mask,math.tointeger(r.best) or r.best,r.name},"|")
        for _,mark in ipairs(r.stages or {}) do
            dated=true
            lines[#lines+1]=table.concat({"!o",r.key,mark.kind,mark.day,mark.x,mark.y,mark.z},"|")
        end
        for _,g in ipairs(r.grounds or {}) do
            dated=true
            lines[#lines+1]=table.concat({"!g",r.key,g.x,g.y,g.z,g.grid,g.name},"|")
        end
    end
    return (dated and "C2\n" or "C1\n")..table.concat(lines,"\n")
end
local function markPage(b)
    local name=b.regions[b.region or 0]
    local page=b.entries and b.entries[b.entry]
    if name and page then b.bookmarks[name]=page.key end
end
local function selectLeaf(b,index,get)
    markPage(b)
    local region=index and b.regions[index]
    local entries,lookup,scope=loadLeaf(region and get(region) or nil)
    local portraits=portraitPages.read(get,region)
    b.region,b.entries,b.lookup,b.scope,b.portraits=index,entries,lookup,scope,portraits
    b.entry=#b.entries
    b.surveyPage=0
    for i,page in ipairs(entries) do if page.key==b.bookmarks[region] then b.entry=i;break end end
end
local crownRoads={"East Gate","West Gate","South Gate","North Gate"}
local function roadMargin(mask)
    local missing={}
    for i,road in ipairs(crownRoads) do if mask&(1<<(i-1))==0 then missing[#missing+1]=road end end
    if #missing==0 then return "All four gate stamps are in my book." end
    return ("I have %d of the four stamps. I still need %s."):format(4-#missing,table.concat(missing,", "))
end
function M.open(get,x,y)
    local b={regions=rows(get("atlas")),byRegion={},bookmarks={},mineralMask=(math.tointeger(tonumber(get("worked-minerals") or "0")) or 0)&1023}
    b.releaseMask=(math.tointeger(tonumber(get("six-release-waters") or "0")) or 0)&63
    b.crownRoads=(math.tointeger(tonumber(get("crown-road-stamps") or "0")) or 0)&15
    b.voices={}
    for choir=0,1 do b.voices[choir]=(math.tointeger(tonumber(get(voiceKey(choir)) or "0")) or 0)&4095 end
    for i,region in ipairs(b.regions) do
        if not region:match("^r%d+_%d+$") or b.byRegion[region] then error("Invalid Chronicle atlas") end
        b.byRegion[region]=i
    end
    local here="r"..math.floor(x/2048).."_"..math.floor(y/2048)
    selectLeaf(b,b.byRegion[here] or (#b.regions>0 and #b.regions or nil),get)
    return b
end
function M.turn(b,direction,region,get)
    if region then
        if #b.regions>0 then selectLeaf(b,((b.region or 1)-1+direction)%#b.regions+1,get) end
    elseif #b.entries>0 then b.entry=(b.entry-1+direction)%#b.entries+1 end
end
local topics={
    {"Routes","path","place","landmark","cavern","camp","tavern","biome","shrine","mineral","fossil"},
    {"Wildlife","wildlife","creature","species","habit","mimic","variant","plant","herb","legend","companion"},
    {"Waters","landed","catch","shoal","reef"},
    {"Sky and seasons","season","sky","stars","weather","omen","starfall"},
    {"People","faction","traveler","settlement","trade","meeting","family","festival","mentor","reputation","commission"},
    {"Old kingdoms","word","history","architecture","artifact","myth","gatehall","archive","spirit","discovery","descent","ascent"},
    {"Traditions","recipe","pattern","specimen","handwork","dish","cooked","tea","instrument","song","attire","souvenir","collection"},
    {"Memories","note","memory","report","grave","title","story"},
}
local topicFor={}
for i,topic in ipairs(topics) do
    for j=2,#topic do topicFor[topic[j]]=i end
end
local function travelingAnimal(key)
    local race=tonumber(key:match("^traveler%-(%d+)%-"))
    return race and (race==6 or (race>=19 and race<=40) or race==50 or race==53 or
        (race>=55 and race<=68) or (race>=73 and race<=75) or (race>=86 and race<=93) or
        (race>=98 and race<=107) or race==116 or (race>=145 and race<=147) or
        (race>=150 and race<=155) or (race>=180 and race<=182))
end
local function topicIndex(key)
    if key=="tavern-reed-song" or key:match("^tavern%-[%a]+%-song$") then return topicFor.song end
    if travelingAnimal(key) then return topicFor.wildlife end
    return topicFor[key:match("^[^-]+")] or #topics
end
function M.turnTopic(b,step)
    if not b.entries[b.entry] then return end
    local first={}
    for i,r in ipairs(b.entries) do
        local topic=topicIndex(r.key)
        if not first[topic] then first[topic]=i end
    end
    local current=topicIndex(b.entries[b.entry].key)
    for offset=1,#topics-1 do
        local target=(current-1+step*offset)%#topics+1
        if first[target] then b.entry=first[target];return end
    end
end
local affiliations={
    paladin={"light","Order of the Light"},angel={"light","Order of the Light"},
    empress={"steel","Steel Empire"},soldier={"steel","Steel Empire"},
    preacher={"pact","The Unholy Pact"},archdruid={"mana","Druids of Mana"},
    treant={"mana","Druids of Mana"},pirate={"raiders","Coast Raiders"},
}
local costumeByName={
    ["Lord Aurus"]="pilgrim",["Light Warden"]="warden",["Empress Cyphera"]="diadem",
    ["Skiff Captain"]="captain",["Sea Raider"]="raider",Thesen="burial",
}
function M.identify(sample,stories,changedModel)
    local story=sample and stories[sample.seenStory]
    local actor=story and story.nodes[sample.seenNode]
    if not actor then return sample end
    local study=siteStudies.classify(actor)
    local near=sample.storySubject==nil
    for _,fact in ipairs(sample.facts) do
        if fact[1]==sample.storySubject then
            near=fact[3]&2~=0
            if study then fact[1]=study[1] end
            fact[2]=actor.name
            if changedModel and sample.seenHeadModel==changedModel then
                if near and fact[1]=="shrine-lanris" then
                    fact[3]=fact[3]|128
                elseif fact[1]=="landmark-buried-effigy" then
                    fact[1],fact[2]="landmark-lanris-cradle","Empty bronze cradle"
                end
            end
            break
        end
    end
    if not near then return sample end
    local function add(key,name)
        for _,fact in ipairs(sample.facts) do if fact[1]==key then return end end
        table.insert(sample.facts,{key,name,3,0})
    end
    local membership=affiliations[actor.attire or actor.model]
    if actor.name=="Tembur" or actor.name=="Arakkor" then membership=affiliations.archdruid end
    if membership then add("faction-"..membership[1],membership[2]) end
    local costume=costumeByName[actor.name]
    if actor.attire=="soldier" then costume="watch"
    elseif actor.attire=="preacher" then costume="preacher" end
    if costume then
        local key="attire-"..costume
        add(key,travelerStudies[key].name)
    end
    if actor.model=="wraith" then add("spirit-wraith",actor.name)
    elseif actor.model=="ghost-gnoll" then add("spirit-thesen","Thesen by the mossy grave")
    elseif actor.name=="Lanris Shrine" then add("shrine-lanris",actor.name)
    elseif actor.name=="Feverleaf" then add("plant-feverleaf",actor.name) end
    return sample
end
local function cleanLine(value,limit)
    local chars={}
    value=value:gsub("[%c|]"," ")
    if not utf8.len(value) then
        -- Alpha names from older saves may contain single-byte western characters.
        local portable={}
        for i=1,#value do portable[i]=utf8.char(value:byte(i)) end
        value=table.concat(portable)
    end
    for _,code in utf8.codes(value) do
        if #chars==limit then break end
        chars[#chars+1]=utf8.char(code)
    end
    return table.concat(chars)
end
-- Returning travelers may have the actual directions from before notes carried a town identity.
local wardDirections={
    ["Take the main road out. The old bell hangs between two broken piers."]=true,
    ["Look for two broken piers on the road. The old bell hangs from the taller one."]=true,
    ["The taller pier is on the left. You can still see the bronze against the sky."]=true,
    ["Through the timber arch, take the wide stone road out of town. The old bell hangs between two broken piers."]=true,
    ["Beyond the wall. The old tower split, but its bronze bell is still hanging."]=true,
    ["Through the timber arch and out along the wide stone road, then?"]=true,
    ["That's the way. Look for the taller pier on the left."]=true,
    ["The bell stands beyond the outer gate."]=true,
    -- 2.2.2 shortened the spoken lines; keep both spellings so either counts as heard.
    ["Find two broken piers on the road. The bell hangs from the taller."]=true,
    ["Through the timber arch and down the stone road?"]=true,
}
local function heardBell(rumors,source,get)
    if source then
        local marker=source:match("^[^/]+")
        if get(marker)=="heard" then return true end
        if not source:match("/starter$") or get("ward-directions-scoped") then return false end
    end
    for _,line in ipairs(rumors or {}) do if wardDirections[line] then return true end end
    return false
end
function M.sketch(b,sample,rumors,get,set,keepPage)
    if not sample or not sample.facts or #sample.facts==0 then return end
    local region="r"..(sample.x//2048).."_"..(sample.y//2048)
    local index=b.byRegion[region] or #b.regions+1
    -- Work on the saved revision. A disk error must leave the previously opened leaf intact.
    local entries,lookup,scope,migrated=loadLeaf(get(region))
    local portraits=b.regions[b.region or 0]==region and b.portraits or portraitPages.read(get,region)
    -- The region's survey scope is fixed by the first sample, so the documented
    -- share has a finite denominator that never grows under the reader.
    local selected,priority,changed=nil,-1,migrated or (sample.scope~=nil and scope==nil)
    scope=scope or sample.scope
    local firstFlurry=get("first-flurry")
    for _,fact in ipairs(sample.facts) do
        local key,name,flags,record,sighting=table.unpack(fact,1,5)
        if fact[6] then
            local detail=key=="shrine-lanris" and flags&128~=0 and 3 or (flags&2~=0 and 2 or 1)
            if fact[7] and flags&2~=0 and (key:match("^traveler%-") or key:match("^creature%-")) then detail=4 end
            if not portraits[key] or portraits[key].level<detail then
                portraits=portraitPages.keep(get,set,region,key,detail,fact[6])
            end
        end
        if key=="weather-flurry" and not firstFlurry then
            firstFlurry=table.concat({sample.x,sample.y,sample.z,sample.day},"|")
            set("first-flurry",firstFlurry)
        end
        name=cleanLine(name,(key:match("^report%-") or key:match("^archive%-return%-") or key:match("^descent%-secret%-")) and 220 or 100)
        if sighting and flags&2~=0 and get(sighting)=="heard" then flags=flags|64 end
        if key=="place-bell" and heardBell(rumors,sighting,get) then flags=flags|64 end
        local r=lookup[key]
        local improved=not r or r.mask|flags~=r.mask or record>r.best
        if not r then
            r={key=key,name=name,first=sample.day,x=sample.x,y=sample.y,z=sample.z,mask=0,best=0}
            entries[#entries+1]=r
            lookup[key]=r
            changed=true
        end
        if key:match("^traveler%-") and flags&2~=0 and r.name~=name then
            r.name=name
            changed=true
        end
        if key:match("^path%-") and type(sample.ground)=="string" and
           #sample.ground==289 and not sample.ground:find("[^wgrb.]") then
            r.grounds=r.grounds or {}
            local known=false
            for _,g in ipairs(r.grounds) do
                if g.x//32==sample.x//32 and g.y//32==sample.y//32 and math.abs(g.z-sample.z)<=14 then known=true;break end
            end
            if not known then
                r.grounds[#r.grounds+1]={x=sample.x,y=sample.y,z=sample.z,grid=sample.ground,name=cleanLine(sample.place or "",80)}
                changed=true
            end
        end
        if key=="descent-deepest" and record>=r.best then
            if record>r.best then r.stages=nil end
            if sample.reached and not r.stages then
                r.stages={{kind="d",day=sample.day,x=sample.x,y=sample.y,z=sample.z}}
                changed=true
            end
        end
        if r.mask|flags~=r.mask or record>r.best then
            local family=key:match("^[^-]+")
            local living=family=="traveler" or family=="creature" or family=="species" or
                family=="legend" or family=="reef" or family=="shoal" or family=="wildlife"
            for _,mark in ipairs(datedMarks) do
                local bit,kind=mark[1],mark[2]
                local witnessed=living and (bit~=128 or family=="species") or (bit==64 and key=="place-bell")
                if witnessed and flags&bit~=0 and r.mask&bit==0 then
                    r.stages=r.stages or {}
                    r.stages[#r.stages+1]={kind=kind,day=sample.day,x=sample.x,y=sample.y,z=sample.z}
                end
            end
            if key:match("^memory%-animalwatch%-") and r.best==0 and record>0 then
                r.name=name
            end
            r.mask=r.mask|flags
            r.best=math.max(record,r.best)
            changed=true
        end
        local score=improved and 8 or 0
        if fieldStudies[key] then score=score+5
        elseif key:match("^attire%-") and travelerStudies[key] then score=score+3
        elseif key:match("^legend%-") or key=="place-bell" or key:match("^note%-") then score=score+4
        elseif key:match("^species%-") or key:match("^creature%-") or key:match("^traveler%-") or key:match("^companion%-") or key:match("^shoal%-") or key:match("^reef%-") then score=score+3
        elseif not key:match("^collection%-") and not key:match("^path%-") then score=score+1 end
        if score>=priority then priority,selected=score,r end
    end
    if firstFlurry and not lookup["memory-first-flurry"] then
        local x,y,z,day=firstFlurry:match("^(%d+)|(%d+)|(-?%d+)|(-?%d+)$")
        if x and tonumber(x)//2048==sample.x//2048 and tonumber(y)//2048==sample.y//2048 then
            local r={key="memory-first-flurry",name="My first snowfall",x=tonumber(x),y=tonumber(y),
                     z=tonumber(z),first=tonumber(day),mask=1,best=0}
            entries[#entries+1]=r
            lookup[r.key]=r
            changed=true
        end
    end
    if changed then set(region,saveLeaf(entries,scope)) end
    if not b.byRegion[region] then
        -- A retry can recover a saved leaf if publishing its atlas entry failed.
        local copy={}
        for i,v in ipairs(b.regions) do copy[i]=v end
        copy[index]=region
        set("atlas",encode(copy))
        b.regions,b.byRegion[region]=copy,index
    end
    local previous=b.entries and b.entries[b.entry]
    if keepPage and previous and index~=b.region then return end
    if index~=b.region then markPage(b) end
    if keepPage and previous then selected=lookup[previous.key] or selected end
    b.region,b.entries,b.lookup,b.scope,b.portraits=index,entries,lookup,scope,portraits
    for i,r in ipairs(entries) do if r==selected then b.entry=i end end
end
function M.edit(b,key,typed,sample,get,set)
    if key==27 then b.draft,b.draftNote=nil,nil
    elseif key==8 then
        local last=utf8.offset(b.draft,-1)
        if last then b.draft=b.draft:sub(1,last-1) end
    elseif key==13 then
        local line=b.draft:match("^%s*(.-)%s*$")
        if line~="" and not sample then return end
        if line~="" then
            if not b.draftNote then
                local region="r"..(sample.x//2048).."_"..(sample.y//2048)
                local entries,lookup=loadLeaf(get(region))
                local i=#entries+1
                while lookup["note-"..i] do i=i+1 end
                b.draftNote={x=sample.x,y=sample.y,z=sample.z,day=sample.day,
                             facts={{"note-"..i,line,1,0}}}
            end
            M.sketch(b,b.draftNote,nil,get,set)
        end
        b.draft,b.draftNote=nil,nil
    elseif typed then b.draft=cleanLine(b.draft..typed,100) end
end
function M.record(b,e,get,set,keepPage)
    if e.record=="ward-bell-direction" then
        local x,y=math.tointeger(e.rx),math.tointeger(e.ry)
        if x and y and x>=0 and y>=0 and x<16777216 and y<16777216 and wardDirections[e.words] then
            local marker="ward-bell-"..x.."-"..y
            if get(marker)~="heard" then set(marker,"heard") end
            if not get("ward-directions-scoped") then set("ward-directions-scoped","1") end
        end
        return
    end
    local facts={}
    local newRelease,newRoads
    if e.record=="bond" then
        local forms={"Crystal Slime","Volcanic Slime","Storm Slime","Celestial Slime"}
        local form=math.tointeger(e.layer)
        if not form or not forms[form] then return end
        local key=table.concat({"memory-bond",form,e.px,e.py,e.pz,e.day},"-")
        facts={{key,"Where my "..forms[form].." evolved",1,0}}
    elseif e.record=="catch" or e.record=="released-fish" then
        local catches={[82]={"Storm Fish",25},[83]={"Lantern Koi",17},[84]={"Abyss Fish",70},
            [85]={"Sky Fish",30},[86]={"Tide Leviathan",420},[94]={"Silver Perch",18},[95]={"Deepwater Char",48}}
        local fish=catches[e.species]
        local length=math.tointeger(e.length)
        if not fish or not length or length<fish[2] or length>=fish[2]*2 then return end
        if e.record=="released-fish" then
            if e.species==85 then return end
            facts={{"released-"..e.species,fish[1].." returned to the water",3,length}}
            for i,water in ipairs(releaseWaters) do
                if water[1]==e.species then
                    local bit=1<<(i-1)
                    if e.marks~=nil and e.marks~=bit then return end
                    newRelease=(b.releaseMask or 0)|bit
                    if newRelease==63 and b.releaseMask~=63 then
                        facts[#facts+1]={"title-six-waters","Friend of Six Waters",3,0}
                    end
                    break
                end
            end
        else
            facts={{"landed-"..e.species,fish[1],3,length}}
        end
        if e.record=="catch" and e.species==83 and e.grade==4 then
            facts[#facts+1]={"memory-spectral-koi","A koi under the Veil",3,length}
        end
        if e.record=="catch" and e.species==86 then
            facts[#facts+1]={"memory-leviathan","Where I landed a leviathan",1,0}
            -- Landing a tide leviathan is the kind of thing the harbor inns sing about.
            facts[#facts+1]={"tavern-leviathan-song","The Leviathan Reel",3,0}
        end
    elseif e.record=="shared-journey" or e.record=="shared-companion" or e.record=="shared-unnamed" or e.record=="shared-parting" then
        local life,phase,job,memories=math.tointeger(e.layer),math.tointeger(e.rx),math.tointeger(e.ry),math.tointeger(e.marks)
        local company=e.record=="shared-companion" or e.record=="shared-unnamed"
        local species=company and math.tointeger(e.species) or nil
        local nameLimit=e.record=="shared-unnamed" and 80 or 15
        if (e.record=="shared-unnamed" and not species) or (species and (species<0 or species>254)) then return end
        if not life or life<1 or life>4096 or (phase~=3 and phase~=4) or not job or job<0 or job>2 or
           (phase==3 and job~=0) or not memories or memories<0 or memories>31 or
           type(e.words)~="string" or #e.words>nameLimit then return end
        local name=cleanLine(e.words,nameLimit):gsub("^%l",string.upper)
        if name=="" then return end
        local key,title
        if e.record=="shared-journey" then
            key="memory-journal-"..life
            title=name.."'s trail journal"
        elseif company then
            key="memory-company-"..life
            title=name.." kept watch"
        else
            if memories&8==0 then return end
            key="memory-parting-"..life
            title=name.."'s farewell"
        end
        facts={{key,title,3,memories+32*job+(phase==4 and 128 or 0)+(species and (species+1)*256 or 0)}}
    elseif e.record=="wayfarer-vigil" then
        local life=math.tointeger(e.layer)
        if not life or life<1 or life>4096 or type(e.words)~="string" or #e.words>15 then return end
        local name=cleanLine(e.words,15):gsub("^%l",string.upper)
        if name=="" then return end
        facts={{"memory-vigil-"..life,"A lamp for "..name,3,0}}
    elseif e.record=="last-light" then
        if type(e.words)~="string" or #e.words==0 or #e.words>15 then return end
        local name=cleanLine(e.words,15)
        if name=="" then return end
        facts={{"memory-last-light",name.."'s last light",3,0}}
    elseif e.record=="guild-family" then
        local townX,townY=math.tointeger(e.rx),math.tointeger(e.ry)
        if not townX or not townY or townX<0 or townY<0 or townX>=16777216 or townY>=16777216 then return end
        if (e.layer~=1 and e.layer~=2) or type(e.words)~="string" or e.words=="" then return end
        facts={{"family-"..townX.."-"..townY,cleanLine(e.words,40),e.layer==2 and 3 or 1,0}}
    elseif e.record=="road-charter" then
        local court=math.tointeger(e.layer)
        if court~=0 and court~=1 then return end
        facts={{"road-accord-"..court,court==0 and "Alder Fold's signed accord" or "The Glass Reach accord",3,0}}
    elseif e.record=="two-reed-dream" then
        local index=math.tointeger(e.layer)
        if not index or index<1 or index>4096 or type(e.words)~="string" or #e.words>15 then return end
        local partner=cleanLine(e.words,15)
        if partner=="" then return end
        facts={{"memory-dream-"..index,"Two foxes at the fire with "..partner,3,0}}
    elseif e.record=="shared-weapon-art" then
        if type(e.words)~="string" then return end
        local partner=cleanLine(e.words,15)
        if partner=="" then return end
        local lines={
            [16]="The earth caught fire when "..partner.." and I struck together",
            [17]=partner.." and I caught the same foe in the air",
            [18]="I shared the last stroke with "..partner,
            -- 2.2.40 co-op concords (CoopConcord.h)
            [24]="A rune circle opened for "..partner.." and me",
            [25]=partner.." and I threw a foe skyward",
            [26]="My blade crossed "..partner.."'s on one foe",
            [27]=partner.." and I turned a foe's blows together"
        }
        local kind=math.tointeger(e.layer)
        if not kind or not lines[kind] then return end
        facts={{"company-stroke-"..kind,lines[kind],3,0}}
    elseif e.record=="road-rubbing" then
        local series={"Ferry rings and the worn line of the rope","The staple below the sled grooves","A collier's firing tally"}
        local kind=math.tointeger(e.layer)
        if not kind or not series[kind+1] then return end
        local place=table.concat({e.px,e.py,e.pz},"-")
        facts={{"waywork-"..place,series[kind+1],3,0}}
    elseif e.record=="survey-reading" then
        local floor=math.tointeger(e.layer)
        if not floor or floor<0 or floor>=14 or type(e.words)~="string" or #e.words==0 then return end
        local place=table.concat({e.px,e.py,e.pz},"-")
        facts={{"descent-rubbing-"..place,e.words,3,0}}
    elseif e.record=="guild" then
        local work={"A watch contract","A supply contract","A gallery delivery","A recorded survey","A rescue","A healer's commission"}
        local kind=math.tointeger(e.layer)
        if not kind or not work[kind] or not math.tointeger(e.marks) or e.marks<=0 then return end
        facts={{"commission-"..kind,work[kind],3,e.marks}}
        local region="r"..(e.px//2048).."_"..(e.py//2048)
        local _,previous=loadLeaf(get(region))
        local kinds=1
        for i=1,#work do if i~=kind and previous["commission-"..i] then kinds=kinds+1 end end
        if kinds>=3 then facts[#facts+1]={"title-guildhand","Hand of the Guild",3,0} end
        -- Five kinds of guild work in one land: the inn has started singing about it.
        if kinds>=5 then facts[#facts+1]={"tavern-deed-song","The Ballad of the Guild Roll",3,0} end
    elseif e.record=="kindred-voice" then
        local who,choir,mask=math.tointeger(e.layer),math.tointeger(e.species),math.tointeger(e.marks)
        local x,y,z,day=math.tointeger(e.px),math.tointeger(e.py),math.tointeger(e.pz),math.tointeger(e.day)
        if not who or not kindredVoices[who+1] or (choir~=0 and choir~=1) or not mask or mask<1 or mask>4095 or
           mask&(1<<who)==0 or not x or not y or not z or not day or day<0 or x<0 or y<0 or x>=16777216 or y>=16777216 then return end
        b.voices[choir]=b.voices[choir]|mask
        if tonumber(get(voiceKey(choir)) or "0")~=b.voices[choir] then set(voiceKey(choir),tostring(b.voices[choir])) end
        facts={{"spirit-voice-"..choir.."-"..who,kindredVoices[who+1]..(choir==1 and " in full voice" or " spoke here"),3,0}}
        if mask==4095 and e.reached==1 then
            facts[#facts+1]={"title-twelve-voices-"..choir,choir==1 and "Hearer of the Full Choir" or "Hearer of Twelve Voices",3,0}
        end
    elseif e.record=="worked-vein" then
        local kind,mask=math.tointeger(e.layer),math.tointeger(e.marks)
        local x,y,z,day=math.tointeger(e.px),math.tointeger(e.py),math.tointeger(e.pz),math.tointeger(e.day)
        if not kind or not minerals[kind+1] or not mask or mask<1 or mask>1023 or mask&(1<<kind)==0 or
           not x or not y or not z or not day or day<0 or x<0 or y<0 or x>=16777216 or y>=16777216 then return end
        b.mineralMask=(b.mineralMask or 0)|mask
        if tonumber(get("worked-minerals") or "0")~=b.mineralMask then set("worked-minerals",tostring(b.mineralMask)) end
        facts={{"mineral-worked-"..kind,minerals[kind+1][1].." seam",3,0}}
        if mask==1023 and e.reached==1 then facts[#facts+1]={"title-ten-stones","Keeper of Ten Stones",3,0} end
    elseif e.record=="hidden-way" then
        local paths={"The bridge at first light","The islet in the mist","The stones of the dry ford","The room behind the moon door"}
        local kind,x,y=math.tointeger(e.layer),math.tointeger(e.px),math.tointeger(e.py)
        if not kind or not paths[kind] or not x or not y or x<0 or y<0 or x>=16777216 or y>=16777216 then return end
        facts={{table.concat({"hidden-way",kind,x,y},"-"),paths[kind],2,0}}
    elseif e.record=="followed-story" then
        local kind=math.tointeger(e.layer)
        local places={"the old dungeon","the camp","the falls","the harbor","the sky islands"}
        local x,y=math.tointeger(e.px),math.tointeger(e.py)
        if not kind or not places[kind+1] or not x or not y or x<0 or y<0 or x>=16777216 or y>=16777216 then return end
        local who=cleanLine(e.words or "",32)
        if who=="" then who="A townsperson" end
        local key=table.concat({"story","road",kind,x,y},"-")
        facts={{key,who.." told me about "..places[kind+1]..".",3,0}}
    elseif e.record=="report" and e.layer>0 and e.layer<6 and e.rx>=0 and e.ry>=0 then
        local mark=e.layer.."-"..e.rx.."-"..e.ry
        facts={{"report-"..mark,e.words,1,0}}
        if get("saw-"..mark)~="heard" then set("saw-"..mark,"heard") end
    elseif e.record=="inscription" and e.layer>=0 and e.layer<=3 and e.marks&(1<<e.layer)~=0 then
        local people={"Relay builders","Stone bearers","Meridian astronomers","Dwarven sealwrights"}
        local words={"SHAD means shade","ASTRA means star","RAD means root","UNA means beneath"}
        facts={{"history-"..e.layer,people[e.layer+1],1,0},{"word-"..e.layer,words[e.layer+1],1,0}}
    elseif e.record=="crown-road" then
        local face=math.tointeger(e.layer)
        if not face or not crownRoads[face+1] or not math.tointeger(e.day) or e.day<0 then return end
        newRoads=(b.crownRoads or 0)|(1<<face)
        facts={{"crown-road-"..face,"The Crown, "..crownRoads[face+1],1,0}}
    elseif e.record=="moonwake-rest" and math.tointeger(e.day) and e.day>=0 and math.tointeger(e.flightday) and e.flightday>=0 then
        facts={{"memory-moonwake-rest","One rib for every age",3,e.flightday+1}}
    elseif e.record=="moonwake-flight" and math.tointeger(e.day) and e.day>=0 and math.tointeger(e.layer) and e.layer>=0 and e.layer<4 then
        facts={{"memory-moonwake-flight","Under Moonwake's tail",3,e.layer+1}}
    elseif e.record=="hill-tide-shell" and math.tointeger(e.hx) and math.tointeger(e.hy) and math.tointeger(e.day) and e.day>=0 then
        local _,surface=loadLeaf(get("r"..(e.hx//2048).."_"..(e.hy//2048)))
        local heard=surface["hill-heart-"..e.hx.."-"..e.hy]
        facts={{"hill-shell-"..e.hx.."-"..e.hy,"The sea under the hill",3,heard and 1 or 0}}
    elseif e.record=="hill-heartbeat" and math.tointeger(e.day) and e.day>=0 then
        facts={{"hill-heart-"..e.px.."-"..e.py,"Two beats beneath the grass",3,0}}
    elseif e.record=="iria-homecoming" and math.tointeger(e.day) and e.day>=0 then
        facts={{"memory-irias-map","Iria's folded map",3,0}}
    elseif e.record=="crown-road-book" and e.layer==4 and math.tointeger(e.day) and e.day>=0 then
        facts={{"title-four-roads","By All Four Roads",3,0}}
        newRoads=15
    elseif e.record=="depth" and e.deepest>0 then facts={{"descent-deepest","World's Scar",1,e.deepest}}
        if e.deepest>=25 then facts[#facts+1]={"title-scarwalker","Walker of the Scar",3,0} end
        if e.deepest>=50 then facts[#facts+1]={"tavern-scar-song","The Fifty Floors",3,0} end
        -- 2.2.39 the Abyss (Abyss.h): each layer reached below the Hush is a page of its own (new worlds).
        if e.abyss==1 then
            local layers={{25,"The Hush"},{40,"The Lampless Reach"},{60,"The Hollow Choir"},{90,"The Wrong Vaults"},
                {130,"The False Sky"},{200,"The Unmade"},{300,"The Quiet Below"},{500,"The Bottomless"}}
            for i,l in ipairs(layers) do
                if e.deepest>=l[1] then facts[#facts+1]={"descent-abyss-"..i,l[2],3,l[1]} end
            end
            if e.deepest>=60 then facts[#facts+1]={"title-abyssdiver","Abyss Diver",3,0} end
            if e.deepest>=200 then facts[#facts+1]={"tavern-abyss-song","The Lower Landings",3,0} end
        end
    elseif e.record=="played-set" or e.record=="heard-set" then
        local tune,venue,listeners=math.tointeger(e.layer),math.tointeger(e.marks),math.tointeger(e.listeners)
        local tunes={"Woodland air","Savanna air","Emberroot air","Marsh air","The plain call"}
        local venues={"in the square","by the fire","at the inn"}
        if not tune or not tunes[tune+1] or not venues[venue] or not listeners or listeners<1 then return end
        local role=e.record=="heard-set" and "heard" or "played"
        local key=table.concat({"song",role,tune,venue},"-")
        facts={{key,tunes[tune+1].." "..venues[venue],3,listeners}}
    elseif e.record=="abyss-cache" then
        local landing=math.tointeger(e.landing)
        if not landing or landing<=25 then return end
        facts={{"descent-cache-"..landing,"The lift crew's stores, landing "..landing,1,landing}}
    elseif e.record=="abyss-shrine" then
        local landing=math.tointeger(e.landing)
        if not landing or landing<25 then return end
        facts={{"descent-shrine-"..landing,"A sealed shrine, landing "..landing,1,landing}}
        local relics={"Hush-Stone Ring","Lampless Locket","Choir-Bone Ring","Wrong-Way Compass","False-Star Ring",
            "Unmade Heart","Ring of the Quiet","Bottom Stone"}
        local relic=math.tointeger(e.marks)
        if relic and relics[relic] then facts[#facts+1]={"descent-relic-"..relic,relics[relic],3,0} end
    elseif e.record=="tower" then
        -- 2.2.40 the Endless Tower (EndlessTower.h): the highest floor, each kind of hall, the titles of the climb.
        local floor=math.tointeger(e.floor)
        if not floor or floor<1 or floor>1000 then return end
        facts={{"ascent-highest","The Endless Tower",1,floor}}
        local kinds={"The Hanging Gardens","The Silent Stacks","The Clockwork Halls","The Wind Galleries","The Mirror Halls",
            "The Storm Floors","The Round Hall","The Open Top"}
        local kind=math.tointeger(e.layer)
        if kind and kinds[kind+1] then facts[#facts+1]={"ascent-kind-"..kind,kinds[kind+1],1,0} end
        if floor>=10 then facts[#facts+1]={"title-towerclimber","Climber of the Endless Tower",3,0} end
        if floor>=50 then facts[#facts+1]={"tavern-tower-song","The Stair Without a Top",3,0} end
        if floor>=100 then facts[#facts+1]={"title-skystair","Hundred-Floor Climber",3,0} end
    elseif e.record=="tower-carving" then
        local floor,kind,line=math.tointeger(e.floor),math.tointeger(e.layer),math.tointeger(e.marks)
        if not floor or floor<1 or floor>=1000 or floor%10==0 or not kind or kind<0 or kind>5 or
           not line or line<0 or line>2 or type(e.words)~="string" or #e.words>100 then return end
        local words=cleanLine(e.words,100)
        if words=="" then return end
        facts={{"ascent-carving-"..kind.."-"..line,words,1,floor}}
    elseif e.record=="tower-attune" or e.record=="tower-summit" then
        local floor=math.tointeger(e.floor)
        if not floor or floor<10 or floor>1000 or floor%10~=0 then return end
        if e.record=="tower-summit" then
            facts={{"ascent-summit","The top of the Endless Tower",3,1000},{"title-towertop","One Who Reached the Top",3,0}}
        else
            facts={{"ascent-crystal-"..floor,"An attunement crystal, floor "..floor,1,floor}}
        end
        local relics={"Windstep Ring","Stairwarden's Locket","Ring of Climbing Ivy","The Quiet Page","Clockheart Ring",
            "Gallery Wind Locket","Mirrorglass Ring","Stormcatch Locket","Cloudstep Ring","The Long Climb","Ring of Thin Air",
            "Skyhook Pendant","Ring of No Ground","Starward Locket","Ring of the Far Floor","Last Window Pendant",
            "Ring of the Count","The Topmost Stone"}
        local relic=math.tointeger(e.marks)
        if relic and relics[relic] then facts[#facts+1]={"ascent-relic-"..relic,relics[relic],3,0} end
    elseif e.record=="tower-guardian" then
        local floor=math.tointeger(e.floor)
        if not floor or floor<10 or floor>1000 or floor%10~=0 or type(e.words)~="string" or #e.words==0 then return end
        facts={{"ascent-guardian-"..floor,cleanLine(e.words,40)..", floor "..floor,1,floor}}
    elseif e.record=="archive" then facts={{"descent-archive","Recovered Ash Archive",1,0}}
    elseif e.record=="secret" then
        local landing=math.tointeger(e.landing)
        if landing and e.words and e.words~="" then
            local site=(landing<0 and "archive" or "case").."-"..math.abs(landing)
            facts={{"descent-secret-"..site,e.words,1,0}}
        else facts={{"descent-case","Surveyor's hidden case",1,0}} end
    elseif e.record=="fold" then facts={{"discovery-fold","Three arches below the grove",1,0}}
    elseif e.record=="crown" then facts={{"discovery-crown","The empty crown",1,0}}
    elseif e.record=="myth" then
        -- 2.2.39: a myth of the old peoples read at a ruin, gate or hidden hall (monument_studies.lua).
        local culture,index=math.tointeger(e.layer),math.tointeger(e.marks)
        local title=culture and index and culture>=0 and index>=0 and monumentStudies.mythTitle(culture,index)
        if not title then return end
        facts={{"myth-"..culture.."-"..index,title,3,0}}
    elseif e.record=="gatehall" then
        local culture=math.tointeger(e.layer)
        local title=culture and culture>=0 and monumentStudies.hallTitle(culture)
        if not title then return end
        facts={{"gatehall-"..culture,title,3,0}}
    elseif e.record=="cooked" then
        -- 2.2.223: a dish first cooked at a cooking pot (CookingPot.h); the page is the cookbook's.
        local sig=math.tointeger(e.marks)
        if not sig or sig<0 or type(e.words)~="string" or #e.words==0 then return end
        facts={{"cooked-"..sig,e.words,3,0}}
    elseif e.record=="wonder" then
        -- 2.2.40: a world-scale landmark reached (WorldLandmarks.h); a place page, so the chart marks it.
        local names={"The Elder Tree","The Stair to Nowhere","The Hanging Keep","The Long Span","The Bone Field"}
        local kind=math.tointeger(e.layer)
        if not kind or not names[kind+1] then return end
        facts={{"landmark-wonder-"..kind,names[kind+1],3,0}}
    elseif e.record=="deep-place" then
        -- 2.2.224: a dungeon point of interest reached (CavernPoi.inl): its Field guide line, a place page.
        local look,def=math.tointeger(e.layer),math.tointeger(e.marks)
        if not look or not def or look<0 or def<0 or type(e.words)~="string" or #e.words==0 then return end
        facts={{"deep-place-"..look.."-"..def,cleanLine(e.words,160),3,0}}
    end
    if #facts>0 then
        if e.record=="catch" then
            local region=("r%d_%d"):format(e.px//2048,e.py//2048)
            local _,prior=loadLeaf(get(region))
            local entry=prior["landed-"..e.species]
            local key=("best-%d-%s"):format(e.species,region)
            if not entry or e.length>entry.best or (e.length==entry.best and not get(key)) then
                local grid=e.shore or ""
                if #grid~=289 or grid:find("[^wgrb.]") then grid="" end
                set(key,("%d|%d|%d|%d|%d\n%s\n%s"):format(e.length,e.px,e.py,e.pz,e.day,cleanLine(e.waterName or "",80),grid))
                b.bankKey=nil
            end
        end
        M.sketch(b,{x=e.px,y=e.py,z=e.pz,day=e.day,facts=facts,reached=e.reached==1},nil,get,set,keepPage)
        if newRoads and b.crownRoads~=newRoads then
            set("crown-road-stamps",tostring(newRoads));b.crownRoads=newRoads
        end
        if newRelease and b.releaseMask~=newRelease then
            set("six-release-waters",tostring(newRelease))
            b.releaseMask=newRelease
        end
    end
end
local fossilBeds={
    ["fossil-broad-stride"]={shore=true,note="Three deep toe marks fan from a single heel. I could stand inside the widest print. The next one lies a long stride away.",
        colors={X={.42,.29,.18},o={.69,.55,.39}},ink={
        "   o     o  ","   X    X   "," o XX  XX   ","  X Xo X    ","   XXXXX    ","    XXX     ","     X      ","            ","         o X","        X XX","         XXX","          X "}},
    ["fossil-little-stride"]={shore=true,note="Little three-toed tracks run beside the broad ones. I counted two small strides to one long stride where both trails show.",
        colors={X={.43,.34,.26},o={.67,.56,.44}},ink={
        "      o o   ","       X    ","            ","   o o      ","    X       ","            ","     o o    ","      X     ","            ","  o o       ","   X        "}},
    ["fossil-ripple-bed"]={shore=true,note="Low ridges run across the old shore. The long gentle face of each ripple lies on the same side. This plain once held moving water.",
        colors={X={.50,.39,.27},o={.72,.62,.47}},ink={
        "       oXXXX","    oXXXo   "," oXXXo      ","XXo      oXX","      oXXXo ","   oXXXo    ","oXXXo      o","Xo      oXXX","     oXXXo  ","  oXXXo     "}},
    ["fossil-shell"]={note="Amber ribs spiral into the center of a chambered shell.",colors={X={0.51,0.31,0.12},o={0.66,0.49,0.28}},ink={
        "    oXXXXo   ",
        "  oXXooooXX  ",
        " XXo     ooX ",
        " Xo oXXXo  oX",
        "Xo XXoooXX  X",
        "X oXo   oXo X",
        "X Xo oXX Xo X",
        "X Xo XoX Xo X",
        "oX Xo XX X oX",
        " Xo XXooXX X ",
        "  XXoXXXXoX  ",
        "   oXXooXX   ",
        "     oXXo    ",
    }},
    ["fossil-trilobite"]={note="Paired segments run down either side of the blue-green central ridge.",colors={X={0.22,0.40,0.39},o={0.40,0.52,0.49}},ink={
        "      X      ",
        "    oXXXo    ",
        "   XooXooX   ",
        "  XooXXXooX  ",
        " oXXooXooXXo ",
        " XooXXXXXooX ",
        " oXXooXooXXo ",
        " XooXXXXXooX ",
        "  XXooXooXX  ",
        "  oXXXXXXXo  ",
        "   XXoXoXX   ",
        "    oXXXo    ",
        "      X      ",
    }},
    ["fossil-crinoid"]={note="A jointed stem opens into a crown of rust-colored branches.",colors={X={0.53,0.29,0.23},o={0.66,0.45,0.36}},ink={
        " X  X   X  X ",
        " oX oX Xo XX ",
        "  Xo X X oX  ",
        "X  XXoXoXX  X",
        "oXX oXXXo XXo",
        "  oXXXoXXXo  ",
        "     oXo     ",
        "      X      ",
        "     oXo     ",
        "      X      ",
        "     oXo     ",
        "    oXXXo    ",
        "   XXo oXX   ",
    }},
}
-- 2.2.40 the world-scale landmarks (WorldLandmarks.h): a note and an ink sketch for each.
local wonderInk={
    ["landmark-wonder-0"]={note="A tree older than any road. A plank stair winds up its trunk to a ring of nests, and on through the leaves to a lookout over the whole country.",
        colors={o={0.23,0.49,0.24},l={0.35,0.61,0.28},g={0.72,0.65,0.28},X={0.42,0.30,0.20},x={0.31,0.23,0.16},["="]={0.60,0.44,0.28}},ink={
        "   llloolll    ",
        " lloooooooooll ",
        "looolooogoooool",
        "oogoooooooolooo",
        " oooxoXXoxoooo ",
        "   xx XXX  xx  ",
        "      XXX      ",
        "   ===XXX===   ",
        "    x XXX x    ",
        "     =XXX      ",
        "      XXX=     ",
        "     =XXX      ",
        "     XXXXX     ",
        "   XXx X xXX   ",
    }},
    ["landmark-wonder-1"]={note="Stone steps climb into the sky on piers and arches and stop at a doorway that opens on nothing. Someone left a chest at the top.",
        colors={S={0.67,0.65,0.60},s={0.51,0.49,0.47}},ink={
        "            sss",
        "            s s",
        "          SSSss",
        "         SS  S ",
        "        SS   S ",
        "       SS    S ",
        "      SS S   S ",
        "     SS  S   S ",
        "    SS   S   S ",
        "   SS S  S   S ",
        "  SS  S  S   S ",
        " SS   S  S   S ",
        "SS    S  S   S ",
    }},
    ["landmark-wonder-2"]={note="A keep hangs over the valley on a keel of rock, its anchor chain snapped. I came in on the wind from the mooring on the ridge.",
        colors={S={0.67,0.65,0.60},s={0.51,0.49,0.47},g={0.38,0.56,0.27},r={0.46,0.43,0.39},k={0.35,0.34,0.32},i={0.37,0.35,0.36}},ink={
        "  s   sss   s  ",
        "  SS SSSSS SS  ",
        "  SSSSSsSSSSS  ",
        "  SSSSSSSSSSS  ",
        "ggggggggggggggg",
        " rrkrrrrrkrrrr ",
        "  rrrrkrrrrrr  ",
        "   rrrrrrkrr   ",
        "    krrrrrr    ",
        "      rrr      ",
        "       i       ",
        "      i i      ",
        "       i       ",
    }},
    ["landmark-wonder-3"]={note="An old bridge spans the whole valley on tall arches. Its middle fell long ago; someone strung a rope crossing over the gap.",
        colors={S={0.67,0.65,0.60},s={0.51,0.49,0.47},w={0.60,0.44,0.28}},ink={
        "s                       s",
        "SSSSSSSSSS     SSSSSSSSSS",
        "S  SS  SS wwwww SS  SS  S",
        "    SSSS         SSSS    ",
        "      S           S      ",
        "      S           S      ",
        "      S           S      ",
        "      S    sSs    S      ",
    }},
    ["landmark-wonder-4"]={note="Ribs as tall as watchtowers curl out of the grass beside a horned skull. Nobody in the nearest town could say what the beast was.",
        colors={b={0.90,0.86,0.75},d={0.78,0.72,0.60},h={0.49,0.43,0.36}},ink={
        "        bb   bb   b     ",
        "      bb   bb   bb  b   ",
        "     b    b    b    b   ",
        "    b    b    b    b    ",
        " h  b    b    b    b    ",
        "hhbbb    b    b    b    ",
        "bbbbbbbbbbbbbbbbbbbbbbbd",
    }},
}
local hoofInk={
    deer={"     .   .","    .#   #.","   .##   ##.","   ###   ###","   ###   ###","   .##   ##.","    ..   .."},
    horse={"     ....","   .######.","  .##    ##.","  ##      ##","  ##      ##","  ##      ##","   #      #"}
}
local roadSketches={
    {"      ...", "   ..####.."," .###    ##.","####  ..  ##","###  ####  #","###  ####  #","..          .."},
    {"       .", "      ##.", "     ## ##", "    ##   ##", "   ##     ##", "  ##   ##  ##", "..##..####..##.."},
    {"     .......","  ...###..  ..","..#    # |  |","       # |  |","       # |  |","       # |  |","   ..####. .##.."," ..  .   ...    .."},
    {"          |","    |     |", "    |#    |", "   ###    |","  ##### ...", " ..|...####..","  .########.","...   ..  ...."},
    {"    ..###..","  ..#######.", "    #####", "     ##","           ..##..","          .######.","            ###","             ."}
}
local drawings={
    tidewatch={
        "           ##777##",
        "       ##77733333777##",
        "   44##773333333333377##44",
        "   54###################54",
        "     #11     7   7   11#",
        "     #11     72227   11#",
        "     #        7 7      #",
        "     ###    ############",
        "      ## ~~ ~~      ##",
        "      ##   ~~       ##",
        "     ###            ###",
    },
    surveycase={
        "     .-------------.",
        "    #7777777777777##",
        "   #7777..'.'...7#6#",
        "  #7777..#.#.'77#66#",
        " .-------------.#66#",
        " #11#1111111#11#6#6#",
        " #77#7771177#77#66#",
        " #77#77#55#7#77#6#",
        " #77#777##77#77##",
        " '-------------'",
    },
    trailjournal={
        "               ...-------.",
        "         ..----'    ...--##",
        "    ..---'      .---'  # ##",
        " .--'    ..-----'      # ##",
        " ##.----'       .--    # ##",
        " ## #   ..---      .-  # ##",
        " ## #      .---        # ##",
        " ## #       .       ..-####",
        " ## #     .---. ..--' ##...",
        " ## #    #   .##   ..-'",
        " ## # ..-#   #..--'  .#",
        " ##.##...#   #      ##.",
        " '----'  # . #     ##",
        "         ## '#    .#",
        "         '     ...'",
    },
    lastlight={
        "           .                 ..",
        "          .#.              .####.",
        "           '              .###.##",
        "   .----.          .      ##.  ##",
        "  '------'       .#.       #.  .#",
        "     .            '        '###'",
        "   .###.      .            .##.",
        " .#######.   .#.     ..--.  ####.",
        ".#########.   '   .--'    .######",
        "### ##  ###       '-------### ###",
        "###.##..###                ##.###",
        "'#########'                .#####.",
        " '#######'                ##..####",
        "  ..---..                ##.'  '.##",
        "                       .###.    .##.",
    },
    vigillamp={
        "         .----.                .",
        "        ##    ##              .#.",
        "       .#      #.              '",
        "       ##      ##",
        "       '########'          .",
        "     .############.       .#.",
        "    '##############'       '",
        "      #.        .#",
        "      #   .      #       ....",
        "      #   #.     #   .#####'",
        "      #  .###    #.##'  .#",
        "      #  ####.   ##'  .##'",
        "      #   ##'    #.####'",
        "     .##--------##.     ..",
        "     '############' ...##'",
        "   ....----------....'",
    },
    bedside={"        .", "       #.     ..", "       .    .#.'", "    .---.  ##.'", "   .#####. #'   ", "   #######-..", "    '####'  '", "  ..-------.."},
    cups={"          ..", "  .----.  ##   .--.", "  ######--#    ####--.", "   '##'  '      ##'--'", "   ....      .------.", "  .----.     '######--.", "  ######--.   '####'--'", "   '##'--'    ......", "  -------------------"},
    starfall={"         .#","      .##'","     ##'","   .#' ."," .###.  "," :##:'  ","  ''    "},
    pendulum={"  #     #","   #   #","   | . |","   ##.##","    '#'","     #","     ."},
    whale={"    .######.     ##","  .##########.  ##"," <# .###########<","  '#######..'   ##","     \\###.      '","       \\#"},
    turtle={"     #   #   #","    ##___#___##","   .###########.    .#."," .###############..## #","  '#############'  '##","    ##       ##","   .##      .##"},
    fox={"        .#  #","  #.   #####","  ##.  #.###>","   '######","  .#####'##"," .##  ##  #","  .   .   ."},
    dragon={"        /#  /#","  /#   /#####"," /##. /## #.##>","/#######   '","   /######."," .#########\\","##'  ##   ##"},
    titan={"   /#\\ .#/\\","  /########\\","     ###","   ### ##.","  ##.### ##","  '# ###  #","    ## ##","  .##  ##."},
    serpent={"              .##","     .##.    ## #>"," .  ##  ##  ##"," ##.#    ####","  ##      ##"," .  .     .   ."},
    stone={"   .##.","  #####","  #.# #","  # ##|","  #.# |","  #####"," .#####."},
    descent={"    #######","    #","    ###","      #","      ###","        #","        ###"},
    cup={"     .  .","      ..","  #######..","  #     # #","  #     #.'","  .#####.","  '-----'"},
    song={"      #####","      #   #","      #   #","    .## .##","    '## '##"},
    bell={"  #       ##","  #======###","  #  /#\\  ##","  # /###\\ ##","  #  ..   ##"," ##       ##","###.    .###"},
    place={"     /#\\","   /####\\","  /######\\","   # . #","   # # #"," ..#####.."},
    fish={"      /#","  .#####.  /"," <#.#####><","  '#####'  \\","     \\#"},
    note={"                      .##","                    .###.","                  .##.##","                .###.##","              .###..##","             ###..###","            .##.###.","           .#..##.","          ##.#.","        .##.","       .#    .##...","     ..#     .   ..##","  .##.         .##.  .##."},
    tracks={" . ."," .#.    . .","        .#.","  . .","  .#.","       . .","       .#."},
    snow={"   . # .","    \\#/","  ---#---","    /#\\","   ' # '"},
    rain={"  ..###."," .######.","  ' ' ' '"," ' ' ' '","  .___."},
    grove={"  /#\\    ."," /###\\  /#\\","/#####\\/###\\","  |#|  |#|","..|#|..|#|."},
}
-- Field illustrations use the same square marks as the creature plates.
-- A season gets its own study even before the traveler has sketched fauna.
local seasonalArt={
    [0]={"                    ..","        .          .##.","       .##        .##'","        ##.    .###'","    .#   ##   .##'","   .###   ##.##'","    '#.  .####        .","       .####'       .###.","      .###'          '##","     .##'      .##     #","    .##       .###.   ##"," .##'         '##'   ##","####.........  ##..##.."},
    [1]={"    .###.            .","  .#######.    .#.  .#."," .##########.  ###   #","  ###'##'###   '#'   #","    .###.        #  .##"," .#########.   .## ##","  '#######'   ##  ##","      ##    .##. #","      ##    .###.#","   ...##.....#..##...."," ..'  .  '...  ..    .'"},
    [2]={"         .###.","     .  .#####..","   .###.#####.###."," .######.#########.","  #####'####'#####","    '###.##.###'    .","       .####'     .##","        .##         '","    .    ##    .","   .##.  ##  .##.  .","    '..  ##   .'  .##","   ....#####.....  .'"},
    [3]={"       .       .    .","  .        #       .","          .##. .      #","   .      .##.      .##.","         .####.     .##.","   #      ###      .####.","  .##.  .######.    ###"," .####.   ####    .######.","   ##   .######.    ####"," .####.   ####    .######.","   ##      ##        ##","...##......##........##...","   .  .  '     .  .   .."}
}
local widths, widthCount={},0
local function measured(n,g,line,size)
    if not n.ink_width then return (utf8.len(line) or #line)*size*.77 end
    local key=size.."/"..line
    local width=widths[key]
    if width then return width end
    width=n.ink_width(g,line,size)
    if widthCount>=768 then widths={};widthCount=0 end
    widths[key]=width;widthCount=widthCount+1
    return width
end
local function trimInk(n,g,line,size,space)
    if measured(n,g,line,size)<=space then return line end
    local tail="..."
    local result=""
    for _,cp in utf8.codes(line) do
        local nextText=result..utf8.char(cp)
        if measured(n,g,nextText..tail,size)>space then break end
        result=nextText
    end
    return result..tail
end
local function flow(n,g,value,size,space)
    local lines,line={},""
    for word in value:gmatch("%S+") do
        local nextLine=line=="" and word or line.." "..word
        if line~="" and measured(n,g,nextLine,size)>space then
            lines[#lines+1]=line;line=""
        end
        if line=="" and measured(n,g,word,size)>space then
            for _,cp in utf8.codes(word) do
                local nextWord=line..utf8.char(cp)
                if line~="" and measured(n,g,nextWord,size)>space then lines[#lines+1]=line;line="" end
                line=line..utf8.char(cp)
            end
        else line=line=="" and word or line.." "..word end
    end
    if line~="" then lines[#lines+1]=line end
    return lines
end
local pigments={
    ["1"]={.62,.46,.20}, ["2"]={.56,.29,.19}, ["3"]={.36,.43,.28},
    ["4"]={.32,.43,.44}, ["5"]={.73,.63,.45}, ["6"]={.47,.46,.40}, ["7"]={.46,.34,.24},
}
local fishPigments={a={.27,.25,.19},b={.52,.51,.43},c={.78,.73,.61},
    t={.52,.42,.27},d={.35,.36,.26},e={.86,.79,.61},k={.14,.12,.10}}
local function inkSketch(n,g,x,y,pattern,scale,inks)
    inks=inks or pigments
    for j,line in ipairs(pattern) do
        local i=1
        while i<=#line do
            local c=line:sub(i,i)
            local last=i
            while last<#line and line:sub(last+1,last+1)==c do last=last+1 end
            if c~=" " then
                local dark=c=="#" and .25 or .43
                local tint=inks[c]
                n.panel(g,x+(i-1)*scale,y+(j-1)*scale,(last-i+1)*scale,scale,
                    tint and tint[1] or dark,tint and tint[2] or dark*.85,tint and tint[3] or dark*.61,.92)
            end
            i=last+1
        end
    end
end
local fishSketch=require("catch_studies")
local F=require("ui_frame")
local fishMarks={
    [82]="Gold bars slant across its slate-blue sides.",
    [83]="Rust-red patches break up its cream sides. I could make out two short barbels.",
    [84]="A pale green bead hangs from a bent stalk over its brow.",
    [85]="Its long fins spread like wings, each with a gold tip.",
    [86]="Pale bands cross its broad blue back, above the swept fins.",
    [94]="Dark green bars cross its silvery flank. The fins are the color of rushes.",
    [95]="Its slate back gives way to a copper belly and a forked tail.",
}
local companyInk,companyNote={},{}
local function watchStudy(races,note,ink)
    for _,race in ipairs(races) do companyInk[race],companyNote[race]=ink,note end
end
watchStudy({19,20,26,27,28},
    "Four pads and the points of the claws. I copied a forepaw in the margin beside the watcher's name.",
    {"     .   .","    #   #       .", "   ##  ###     #", "   ##  ###    ##", " .  .   .    ##", "#             .", "##    .###.", " ##  #######", "     ##727###", "    ###222###", "     ##222##","      .'  '."})
watchStudy({29,30,31,32},
    "Four round toes around a deep pad. The trail doubled back to the same resting place.",
    {"    ..  ..", "   .## .##    ..", " .. ##  ##   ###", " ##  '   '   ###", " ##           '", "  '    .##.", "      #####", "    .##222##.", "    ###222###", "     '##.##'"})
watchStudy({22,23,99},
    "Two blunt toes share a broad pad. The soft rear edge shows where the animal put its weight.",
    {"   .##. .##.", "  .#77# #77#.", " #7722#.##27#", " #7222#.#227#", " #7222772227#", " .#72222227#.", "  .##7777##.", "    '####'"})
watchStudy({33,34,100},
    "The hoof divides at the tip. I traced the two halves where the animal turned beside the last page.",
    {"     .    .", "    .#    #.", "   .##   ###.", "  .###   ###7", "  ####   ###7", "  ###7   ###7", "  ##77   ##77", "   .7    .77", "    .     .", "         ..     ..", "        .#'    .#'"})
watchStudy({98},
    "A single curved hoof, broad at the toe and open at the heel. Its partner lay a pace farther on.",
    {"     .#####.", "   .##22222##.", "  ##2##...##2##", " ##2##     ##2##", " ##2#       #2##", " ##2#       #2##", "  ###   .   ###", "  .##  .#.  ##.", "   '#  '#'  #'", "       ..."})
watchStudy({35},
    "Two long hind feet lay ahead of the small forefeet. I drew the whole bound across the fold.",
    {"    ..         ..", "   ##.        .##", "  .##         ##.", "  ##'        .##", " .##         ##'", " .#.         #.", "         ..", "    ..  .##", "   .##   .", "    ."})
watchStudy({36},
    "The quills stand in short fans. I copied the bent one just above the shoulder.",
    {"  .   .   .   .", "  #.  #.  #.  ##", ". .#  ##. ##  #7", " #.#. .## ##. #7.", " .###. ##.##7 ##7", "  .###.##########.", "   ####7772772###", "    ##2277722777", "     '.22277...'"})
watchStudy({37,38,39,40},
    "There are no toes in this drawing. A soft round edge spreads out where the little body rests.",
    {"       .-----.", "     .#3333333#.", "   .#333..333333#.", "  #333.33.33333333#", " .#333###333###333#.", " #3333##5333##53333#", " #333333333333333##", "  '##3333333333###'", "   ...--------..."})
watchStudy({63,64,65,66,67},
    "Three long toes point out from the center. The deep middle mark shows which way the bird faced.",
    {"        #", "       .#", "  .    ##     .", "   #.  ##   .#", "    ## ##  ##", "     ####.##", "       ###", "       .#", "        #", "        .", "                .", "              .'#'"})
watchStudy({74},
    "A fan of webbing joins the little toes. I outlined the edge where it crossed the damp earth.",
    {"  .      .      .", "  #.    ##    .#", "  .##. .#7# .###", "   #2###72####2#", "   .#222772227#", "    .#2277227#", "      #77777#", "       '###'", "         '"})
watchStudy({25,75},
    "Short toe marks sit wide on either side of a low trail. At the bend I could see the whole animal.",
    {"  . . .        . . .", "  #.#.#        #.#.#", "   ###.        .###", "    ##.   ..   .##", "         .7.", "        .7.", " . . .  .7.    . . .", " #.#.#   .     #.#.#", "  ###         .###", "   .'          '."})
watchStudy({102,103,104,105},
    "Six pointed feet and a hard wing case. I marked the seam down its back.",
    {"      .   .", "       #.#", "     .#####.", " .   ##7#7##   .", "  ##.##2#2##.##", "     #22#22#", "  .###22#22###.", " #   ##2#2##   #", "    .##2#2##.", "  .#  '###'  #.", " .            ."})
watchStudy({151},
    "The wings are thinner than the paper. I left the warm bands showing between them.",
    {"    .----.   .----.", "   #5..55# .#5..55#", "   .#5555# #5555#.", "     '###.###'", "     .#1##11##.", "    ##11##111##", "    ###1##111##", "     '######.'", "      .#  #."})
watchStudy({180},
    "A small curved tusk meets the long wool at the cheek. I copied its pale tip against the darker fold.",
    {"    .######.", "  .#22277222#.", " .#2772227#72#", " #22277722#22#", " #722###2227#", "  #22##722###    .", "  ##27#227##   .5#", "   #22##22##..55#", "    #2###777555#", "    ###  '----'", "    .#"})
for race,wash in pairs({[38]="2",[39]="1",[40]="4"}) do
    local ink={}
    for i,line in ipairs(companyInk[race]) do ink[i]=line:gsub("3",wash) end
    companyInk[race]=ink
end
local function description(r,b)
    local part,voice=r.key:match("^spirit%-voice%-(%d+)%-(%d+)$")
    if part then
        local choir=tonumber(part)
        -- 2.2.222 (writing pass): no running tally of the twelve on the page; the title marks the last.
        return choir==1 and "I heard the unfolded weapon speak here, in a fuller voice than before." or
            "This is where the weapon first spoke to me. I wrote down its name for itself."
    end
    if r.key=="title-twelve-voices-0" then return "I have heard each of the twelve. This is where the last voice answered." end
    if r.key=="title-twelve-voices-1" then return "Each of the twelve has spoken to me in its full voice. I wrote the last place here." end
    local mineral=tonumber(r.key:match("^mineral%-worked%-(%d+)$"))
    if mineral and minerals[mineral+1] then
        return minerals[mineral+1][2]
    end
    if r.key=="title-ten-stones" then return "This was the last of the ten. I kept the place beside the first entry for each kind of stone." end
    if r.key=="title-six-waters" then return "Six different waters, and a fish still swimming in each. I marked the bank where I finished my page." end
    local fossil=fossilBeds[r.key]
    if fossil then
        return fossil.note
    end
    local family=r.key:match("^[^-]+")
    local index=tonumber(r.key:match("%-(%d+)$"))
    local study=fieldStudies[r.key]
    if study then return (r.mask&2~=0 and study.close) or study.note end
    local monument=monumentStudies.lookup(r.key)
    if monument then return monument.note end
    if r.key=="shrine-lanris" and r.mask&128~=0 then
        return "A pale spindle hangs in the copper socket. The carved eye catches the daylight from either side."
    end
    if r.key=="landmark-lanris-cradle" then
        return r.mask&2~=0 and "Two green clamps turn inward over a dark impression in the base. The bronze is polished where the carving stood." or
            "A low bronze mount stands against the wall. I drew its two upturned arms."
    end
    local site=siteStudies.note(r.key)
    if site then return r.mask&2~=0 and site or "I drew the outline from a distance. Its markings were hard to make out." end
    if travelerStudies[r.key] then return travelerStudies[r.key].note end
    local wayside=waysideStudies.find(r.key)
    if wayside and wayside.note then return wayside.note end
    local gate=tonumber(r.key:match("^crown%-road%-(%d)$"))
    if gate and gate<4 then
        local words={"I came in from the east. The light lay in stripes across the wicket.",
            "I came in by the west road. There was still dust from the pilgrim courts on my boots.",
            "At the south gate I could hear the chain well before I saw the grille move.",
            "I remember the north road by the sound of the second grille rising behind the first."}
        return words[gate+1].." "..roadMargin(b.crownRoads or 0)
    end
    if r.key=="memory-moonwake-rest" then
        return "On day "..(r.best-1).." I flew beside the living whale. At the cairn I could follow the same long curve in the ribs. The astronomers counted an age for every one."
    end
    if r.key=="memory-moonwake-flight" then
        local course=({"south","west","north","east"})[r.best] or "onward"
        return "Moonwake went "..course..". I banked after the tail and held my wings still. The ground fell away, and for a little while I could see over her back."
    end
    local gallery=r.key:match("^hill%-shell%-(.+)$")
    if gallery then
        local heart=b.lookup["hill-heart-"..gallery]
        if r.best==1 or heart then return "Above this gallery I once felt two beats through the grass. Down here I heard three. I put my ear against the little coil until the last one died away." end
        return "I brushed sand out of a stone shell. The outer chamber rang first, then the next, then a tiny note from deep inside the coil."
    end
    if r.key:match("^hill%-heart%-") then return "I listened with one hand on the stone. Two beats came up through the roots. I could feel the second one after the grass had stopped moving." end
    if r.key=="memory-irias-map" then return "I found Iria where she first showed me the road. She ran a finger over the four stamps, then folded the corners of my map the way she folded hers." end
    if r.key=="title-four-roads" then return "I reached the Crown from every side. All four gatekeepers have put their stamp in this book." end
    if r.key=="road-accord-0" then return "The red seal binds both courts to guard the wagon road, take the other's signed freight, and lend hands after a wreck." end
    if r.key=="road-accord-1" then return "Under the blue seal, quarry carts pass both gates toll-free. A driver stranded on the road has the right to shelter at either court." end
    if family=="starfall" then
        local notes={
            "The black crust cracked along a bright seam. A narrow pin at its tip fits the glass.",
            "The blue shard bends light toward one face. One end fits an iron pin and the other a silver socket.",
            "The bent silver has two settings. Cinder and glass would hang together in a workbench jig.",
            "The assembled pendulum sings after dusk. Follow its pale sparks to the threshold of a sealed star barrow."
        }
        return notes[1+(index or -1)] or "I kept a drawing of the cut edges."
    end
    if family=="species" and fieldPlates.species[index] then
        if r.mask&2==0 then return "I could make out its outline. The fine markings need a closer look." end
        if r.mask&128~=0 then return "I saw its attack up close: "..fieldPlates.species[index].move.."." end
        return "I drew the markings I recognized. "..(r.mask&8~=0 and "It was asleep." or r.mask&32~=0 and "I watched how it moved." or "It stood still long enough for a sketch.")
    end
    if (family=="pattern" or family=="handwork") and fieldPlates.goods[index] then
        return fieldPlates.goods[index].use
    end
    if family=="specimen" then return "I kept this piece for the workbench and drew the cut edges." end
    if family=="herb" and fieldPlates.goods[index] then return fieldPlates.goods[index].use end
    if r.key=="wildlife-hoof-deer" or r.key=="wildlife-hoof-horse" then
        local bearing=r.name:match(", (%a+)$")
        local sign=r.key=="wildlife-hoof-deer" and "Two narrow points in the soft ground." or "One broad rim, open at the heel."
        return sign..(bearing and (" The trail I sketched ran "..bearing..".") or "")
    end
    local road=tonumber(r.key:match("^story%-road%-(%d+)%-"))
    if road then
        local lines={"The entrance was right where they said.","I found the camp at the end of the trail.",
            "I heard them before I saw them.","The road brought me down to the water.",
            "I climbed high enough to stand among them."}
        return r.name.." "..(lines[road+1] or "")
    end
    if family=="report" or family=="note" then return r.name end
    if family=="family" then
        if r.mask&2~=0 then return "I stopped by after the fever broke. She had promised to sort the cups by the window." end
        return "I sat beside her cot at the guild. Her family was asking after the leaves that grow below town."
    end
    if family=="commission" then return "I saw this contract through. The best payment I recorded here was "..r.best.." guild marks." end
    if family=="reputation" then return "The work done here left its mark on the guild hall." end
    if r.key=="title-guildhand" then return "My name stands against three different kinds of work in the local guild's roll." end
    if r.key=="title-scarwalker" then return "Twenty-five floors down the World's Scar. The lift keepers know my face now." end
    if r.key=="tavern-deed-song" then return "They sing a verse at the inn about the traveler who took every kind of work on the guild roll. I pretended not to listen." end
    if r.key=="tavern-leviathan-song" then return "The harbor inn has a reel about a leviathan hauled in on one line. They get the length wrong every time, always longer." end
    if r.key=="tavern-scar-song" then return "Someone at the inn sings the fifty floors down the Scar, one landing to a verse. The lift keepers taught them the names." end
    if family=="word" then return "I copied the sign here after reading its inscription." end
    if r.key:match("^archive%-return%-") then return r.name end
    if family=="history" then return "I read the account carved at this site." end
    if family=="architecture" then return "I sketched the stonework where I found the inscription." end
    if family=="faction" then return "I met one of their people at the place marked here." end
    if family=="spirit" then return "I drew this spirit when I could make out its shape." end
    if family=="plant" then return "I marked where I found this plant growing." end
    if family=="shrine" then return "I copied this shrine into my map at the site." end
    if family=="variant" then return "I noted its coloring after a close look." end
    if family=="artifact" then return "I examined this relic while it was in my keeping." end
    if family=="landed" then return ("My largest catch in these waters measured %d cm."):format(r.best) end
    if r.key=="descent-deepest" then return "My deepest recorded landing is "..r.best.."." end
    -- 2.2.39 the Abyss.
    local abyssLayer=tonumber(r.key:match("^descent%-abyss%-(%d+)$") or "")
    if abyssLayer then
        local notes={
            "Below the last stamped landing the chain stops ringing. From here I counted the floors myself.",
            "The old crews hung no lamps past here. Mine lit less of the floor than it should have.",
            "Something hums under the stone, a little out of tune. The music in my head went thin.",
            "Towers hang from the roof with their doors facing the floor.",
            "Stars in the stone overhead. I looked for the ones over the Crown and could not find them.",
            "A head that rode above its shoulders. Hands that floated loose. I stopped drawing them.",
            "No tune left, only the count of landings. I kept counting out loud.",
            "The landings go on. Nobody else's count reaches this far."
        }
        return notes[abyssLayer] or "I recorded this after reaching the place myself."
    end
    if r.key=="title-abyssdiver" then return "Sixty floors down, into the Hollow Choir. At the Crown they have started calling me an Abyss diver." end
    if r.key=="tavern-abyss-song" then return "The inn at the Crown sings about the lower landings now. They stop before the last verse, the way the lift keepers do." end
    if r.key:match("^descent%-cache%-") then
        return "Three draughts and a pot of glowcap broth, tied up in a lift crew's sack. I used the stores on this landing."
    end
    if r.key:match("^song%-heard%-") then return "I sat by the fire until the last beat. This is where I heard the tune." end
    if r.key:match("^song%-played%-") then
        if r.best==1 then return "One listener stayed for the whole tune." end
        return ("The largest audience I played this tune for here was %d."):format(r.best)
    end
    if r.key:match("^descent%-shrine%-") then return "A ring of pale stone and four lit posts. The deep's colours never touched it. I rested here." end
    if r.key:match("^descent%-relic%-") then return "Left in a shrine's hollow below the Hush. Worn, it keeps some of the weight of the deep off." end
    if r.key:match("^descent%-secret%-") then return r.name end
    -- 2.2.40 the Endless Tower.
    if r.key=="ascent-highest" and r.best==1000 then return "I stood at the open top. The thousandth floor had no ceiling." end
    if r.key:match("^ascent%-carving%-") then return "I copied these words from the stone. My highest copy was on floor "..r.best.."." end
    if r.key=="ascent-highest" then return "My highest floor in the Endless Tower is "..r.best..". The stair went on above it." end
    if r.key:match("^ascent%-kind%-") then return "I climbed into a hall like this one myself. No two of them were the same." end
    if r.key:match("^ascent%-crystal%-") then return "I laid my hand on the crystal and it learned me. The one in the ground hall can bring me back here." end
    if r.key:match("^ascent%-guardian%-") then return "It stood in the middle of the round hall and let nobody past. Now it does." end
    if r.key:match("^ascent%-relic%-") then return "It came up out of a crystal's light, high in the Endless Tower." end
    if r.key=="ascent-summit" then return "There was no roof and no stair above. I stood there until the wind told me to go down." end
    if r.key=="title-towerclimber" then return "Ten floors up the Endless Tower. In the towns under it they have started asking me what is at the top." end
    if r.key=="title-skystair" then return "A hundred floors. The land under the windows was not the land I had walked in from." end
    if r.key=="title-towertop" then return "I reached the top of the Endless Tower. I am still not sure it was the top." end
    if r.key=="tavern-tower-song" then return "The inns within sight of the Tower sing about a stair without a top. Every verse is a floor longer than the last." end
    if family=="descent" or family=="discovery" then return "I recorded this after reaching the place myself." end
    if family=="settlement" or family=="trade" then return "I saw the state of this settlement at its council." end
    if family=="meeting" then return "This traveler remembered meeting me on the road." end
    if family=="grave" then return "I marked the place where this traveler rests." end
    if family=="mentor" then return "I saw a retired traveler here." end
    if r.key:match("^memory%-journal%-") then
        if r.best&128~=0 then
            local endings={
                "The last sketch shows a walking stick handed to a young traveler. There are still muddy boots at this door.",
                "There is a room key drawn beside the last entry. On the facing page, a list of beds and who slept in them.",
                "The route ends at a counter. The hand that drew the mountain passes went on to mark the price of salt."
            }
            return endings[1+((r.best//32)%4)]
        end
        if r.best&2~=0 then return "Two sets of tracks lead to this spot. Only one goes on. The last entry tells who stayed behind so the other could live." end
        if r.best&1~=0 then return "The writing falters, then starts again on another day. Someone helped this traveler back to their feet before the road ended here." end
        return "I copied the name from the cover. A strip of trail ribbon marked where the writing stopped. I drew its stitching in the margin."
    end
    if r.key:match("^memory%-dream%-") then return campDream.note end
    if r.key:match("^memory%-company%-") then
        return companyNote[r.best//256-1] or "I found the name beside a drawing in the binding. The same companion was keeping watch when I came to read."
    end
    if r.key:match("^memory%-parting%-") then
        return "One entry marks a place where a little light crossed from a companion to a fallen traveler. The next page has only one set of tracks."
    end
    if r.key:match("^memory%-animalwatch%-") then
        return companyNote[r.best-1] or "I saw a companion waiting by the memorial. I had not yet drawn its tracks."
    end
    if r.key:match("^memory%-vigil%-") then
        return "The wayfarer carried a lamp out from the inn and told me whose place was empty. I marked where we sat."
    end
    if r.key=="memory-last-light" then
        return "I remember the little lights between us. When I opened my eyes I could stand again. I took the road alone."
    end
    if r.key=="memory-spectral-koi" then return ("The light stayed in its scales when I lifted it out of the water. My longest measured %d cm."):format(r.best) end
    if family=="memory" then return "I kept this memory from our travels." end
    if family=="habit" then return "I watched this behavior before recording it." end
    if family=="festival" or family=="tavern" or family=="title" or family=="story" then return "I remember this from Reedwake and the Dipper." end
    if family=="recipe" or family=="dish" then return "From the hearth at Alder mineral spring." end
    if family=="cooked" then return "My own dish. I first cooked it here and wrote down what went in the pot." end
    if family=="attire" or family=="souvenir" then return "A keepsake from the people at the spring." end
    if r.key=="place-hot-spring" or r.key=="place-dipper" then return "I marked the way back to this place." end
    if family=="stars" then return "Five stars form a tilted bell. Its clapper points toward an old meridian." end
    if family=="path" then return "I marked this stretch on my route." end
    if family=="sky" then return "I watched this sky over the marked place." end
    if family=="season" then return "I visited this part of the world in "..r.name:lower().."." end
    if family=="legend" then return r.mask&64~=0 and "I followed the inn story and saw the creature in the same range." or r.mask&2~=0 and "I came close enough to recognize it. I marked where our paths crossed." or "I sketched a strange shape moving in the distance." end
    if family=="omen" then return "I marked where I witnessed the change." end
    if wonderInk[r.key] then
        local detail=tonumber(r.key:match("(%d+)$"))
        if r.best>=1 then
            local notes={
                "Up in the Nest Ring, the roof and the lining of the nest are woven from the same straw.",
                "I copied the lintel from the last steps. Its dark keystone is the only stone above the doorway.",
                "Inside the Hanging Keep, alternate planks still span the upper room. The floor ends in midair.",
                "At the broken arch the builders ran rope down both edges. It sags with the planks in the middle.",
                "Close up, I could trace the hollow skull around its eye socket. The exposed bone runs darker along its edge."
            }
            return notes[detail+1]
        end
        return wonderInk[r.key].note
    end
    if r.key=="landmark-tidewatch" then return ("The chart desk stood %d blocks below sea level. I came up through the pool under the copper roof."):format(r.best) end
    if family=="cavern" or family=="landmark" or family=="archive" then return "I marked this place while exploring it." end
    if family=="camp" then return "I found a hearth at this point on the journey." end
    if family=="tea" or family=="instrument" or family=="collection" then return "I sketched the specimen I was carrying." end
    if r.key=="place-bell" then return r.mask&64~=0 and "The bell from the inn story. The two stone piers really are different heights." or "A bronze bell hangs between piers of unequal height." end
    if r.key=="place-forge" then return "I marked the smith's workshop in the market quarter." end
    if r.key=="place-inn" then return "I set down the position of the inn on the market lane." end
    if family=="released" then return ("I let it go again. The longest I put back here was %d cm."):format(r.best) end
    if family=="catch" then return ("Longest specimen in my pack: %d cm."):format(r.best) end
    if family=="companion" then return "I saw this companion traveling in its awakened form." end
    if family=="traveler" and not travelingAnimal(r.key) then
        if r.mask&2==0 then return "Across the way I could just make out a figure. I left the face in pencil." end
        if r.mask&8~=0 then return "I found a quiet place to draw while they slept." end
        if r.mask&4~=0 then return "They stopped for a meal. I had time to finish the sketch." end
        if r.mask&32~=0 then return "I caught their likeness as they passed." end
        return "This time I was near enough to draw their face."
    end
    if family=="creature" or family=="traveler" or family=="shoal" or family=="reef" then
        local close=family=="shoal" and fishMarks[tonumber(r.key:match("%d+$"))] or (reefPlates[r.key] and reefPlates[r.key].note) or "I had a close look."
        local details={r.mask&2~=0 and close or "I saw its outline at a distance."}
        for _,detail in ipairs({{4,"I saw it eat."},{8,"I saw it sleeping."},{16,"I found it after dark."},{32,"I saw it on the move."}}) do
            if r.mask&detail[1]~=0 then details[#details+1]=detail[2] end
        end
        return table.concat(details," ")
    end
    if family=="biome" then return "I sketched the landscape while I was here." end
    if r.key=="weather-snow" then return "Snow lay underfoot on this journey." end
    if r.key=="weather-shower" then return "A shower moved through the market quarter." end
    return "I marked where I came across it."
end
function M.progress(b)
    if not b or b.scope==nil then return end
    local keys={}
    for i=0,3 do keys[#keys+1]="season-"..i end
    for i=1,5 do keys[#keys+1]="sky-"..i end
    if b.scope&1~=0 then
        for _,place in ipairs({"inn","forge","bell"}) do keys[#keys+1]="place-"..place end
    end
    local biome=(b.scope>>1)&255
    if biome~=0 then keys[#keys+1]="biome-"..biome end
    if b.scope&512~=0 then
        for _,key in ipairs({"place-hot-spring","place-dipper","festival-reedwake","recipe-alder","tavern-reed-song"}) do
            keys[#keys+1]=key
        end
    end
    for culture=0,3 do
        if b.scope&(1<<(10+culture))~=0 then
            keys[#keys+1]="architecture-"..culture
            keys[#keys+1]="word-"..culture
        end
    end
    if b.scope&(1<<14)~=0 then keys[#keys+1]="archive-mouth" end
    local groups={}
    for i,topic in ipairs(topics) do groups[i]={name=topic[1],done=0,total=0} end
    local function credit(group,done,total)
        local row=groups[group]
        row.done,row.total=row.done+done,row.total+total
    end
    local listed={}
    for _,key in ipairs(keys) do
        listed[key]=true
        credit(topicIndex(key),b.lookup[key] and 1 or 0,1)
    end
    local path=0
    local slots={[topicFor.wildlife]=4,[topicFor.landed]=2,[topicFor.faction]=2,[topicFor.recipe]=3,
                 [topicFor.word]=1,[topicFor.note]=1}
    local filled={}
    for _,r in ipairs(b.entries) do
        local t=topicIndex(r.key)
        if r.key:match("^path%-") then path=1
        elseif not listed[r.key] and slots[t] then filled[t]=math.min(slots[t],(filled[t] or 0)+1) end
    end
    credit(topicFor.path,path,1)
    for t,count in pairs(slots) do credit(t,filled[t] or 0,count) end
    local done,total=0,0
    for _,row in ipairs(groups) do done,total=done+row.done,total+row.total end
    return done,total,groups
end
function M.prepareBank(n,e,b,access,clock)
    local r=b and b.entries[b.entry]
    local species=r and r.key:match("^landed%-(%d+)$")
    if not species then if b then b.bank,b.bankKey=nil,nil end;return end
    local key="best-"..species.."-"..b.regions[b.region]
    if b.bankKey==key and (b.bank or clock<(b.bankAt or 0)) then return end
    if b.bankKey~=key then b.bank,b.bankKey,b.bankAt=nil,nil,nil end
    local x,y,z,day=r.x,r.y,r.z,r.first
    local saved=access(key)
    local ink
    if saved then
        local length,sx,sy,sz,date,name,grid=saved:match("^(%d+)|(%d+)|(%d+)|(-?%d+)|(-?%d+)\n([^\n]*)\n([.wgrb]*)$")
        if tonumber(length)==r.best then
            x,y,z,day=tonumber(sx),tonumber(sy),tonumber(sz),tonumber(date)
            if #grid==289 then ink=name.."\n"..grid end
        end
    end
    if not ink and n.shore_sketch then
        local grid,name=n.shore_sketch(e.game,x,y,z)
        if grid and #grid==289 then
            ink=cleanLine(name or "",80).."\n"..grid
            access(key,("%d|%d|%d|%d|%d\n%s"):format(r.best,x,y,z,day,ink))
        end
    end
    b.bank,b.bankKey,b.bankAt=ink,key,clock+3500
end

local compass={"east","southeast","south","southwest","west","northwest","north","northeast"}
function M.returnBearing(x,y,tx,ty)
    local dx,dy=tx-x,ty-y
    local steps=math.floor(math.sqrt(dx*dx+dy*dy)+.5)
    if steps<=3 then return "At the marked spot" end
    return ("%d blocks %s"):format(steps,compass[math.floor(math.atan(dy,dx)/(math.pi/4)+.5)%8+1])
end
function M.draw(n,e,b)
    local g=e.game
    local w,h=math.min(820,e.width-20),math.min(414,e.height-22)
    if w<160 or h<112 then return end
    local x,y=math.floor((e.width-w)/2),math.floor((e.height-h)/2)
    local function rect(a,d,width,height,r,green,blue) n.panel(g,a,d,width,height,r,green,blue,1) end
    require("journal_leaf").open(n,g,x,y,w,h,true)
    local size=w<450 and 10 or w>=730 and 14 or 12
    local margin=math.min(16,math.floor(w/25))
    local right=x+w/2+margin
    local space=w/2-2*margin
    local function text(a,d,line,points)
        n.caption(g,a,d,trimInk(n,g,line,points,space),points,.20,.16,.11,false)
    end
    local top=y+margin+math.floor(size*.6)
    local function heading(a,line) F.rubric(n,g,a,top,line,size+1,space) end
    local function keys(a,d,list,points) F.hints(n,g,a,d,list,points,space,F.ink.pen,"leather") end
    local function foot(a) F.rule(n,g,a,y+h-61,space,F.ink.faded,false) end
    heading(x+margin,"Field guide")
    if b and b.waitingForInk then
        text(right,top,"Saving this page...",size)
        return
    end
    local r=b and b.entries[b.entry]
    if b and b.draft~=nil then
        heading(right,"Personal note")
        for i,line in ipairs(flow(n,g,b.draft,size,space)) do
            local yy=top+28+(i-1)*(size+4)
            if yy>y+h-52 then break end
            text(right,yy,line,size)
        end
        keys(x+margin,y+h-24,{{"Enter","keep"},{"Esc","cancel"}},size-1)
        return
    end
    if b and b.summary then
        if b.surveyEntries~=b.entries or b.surveyScope~=b.scope then
            b.surveyDone,b.surveyTotal,b.surveyGroups=M.progress(b)
            b.surveyEntries,b.surveyScope=b.entries,b.scope
        end
        if r then
            if h>165 and n.field_coordinates then
                local east,north=n.field_coordinates(g,r.x,r.y)
                if east then text(x+margin,top+24,("X %d   Y %d"):format(east,north),size) end
            end
            if n.position and e.id and e.world then
                local px,py=n.position(e.world,e.id)
                if px and py and h>175 then text(x+margin,top+46,M.returnBearing(px,py,r.x,r.y),size-1) end
            end
            if r.stages and h>215 then
                local count=math.max(1,math.floor((y+h-60-(top+76))/(size+5)))
                local first=math.max(1,#r.stages-count+1)
                for i=first,#r.stages do
                    local mark=r.stages[i]
                    text(x+margin,top+76+(i-first)*(size+5),"Day "..(mark.day+1).."   "..markLabels[mark.kind],size-1)
                end
            end
        end
        heading(right,"Regional survey")
        if b.surveyDone then
            text(right,top+23,("%d%% documented   %d / %d"):format(math.floor(100*b.surveyDone/b.surveyTotal),b.surveyDone,b.surveyTotal),size)
            local step=size+5
            local count=math.max(1,math.floor((y+h-41-(top+46))/step)+1)
            local pages=math.ceil(#b.surveyGroups/count)
            local page=((b.surveyPage or 0)%pages)
            for i=1,count do
                local row=b.surveyGroups[page*count+i]
                if not row then break end
                text(right,top+46+(i-1)*step,("%s   %d / %d"):format(row.name,row.done,row.total),size-1)
            end
            if pages>1 then keys(right,y+h-24,{{"Up/Down",("subjects %d/%d"):format(page+1,pages)}},size-2) end
        else text(right,top+25,"Start with a field sketch.",size) end
        keys(x+margin,y+h-24,{{"P","close survey"}},size-1)
        return
    end
    if not r then
        heading(right,"Field notes")
        if h>160 then inkSketch(n,g,x+w*.17,y+h*.32,drawings.tracks,3) end
        keys(x+margin,y+h-24,{{"Enter","sketch"},{"N","note"}},size-1)
        return
    end
    local rx,ry=b.regions[b.region]:match("^r(%d+)_(%d+)$")
    local family=r.key:match("^[^-]+")
    local title=(family=="species" or family=="traveler" or family=="creature" or family=="legend" or family=="reef" or family=="shoal") and r.mask&2==0 and "Distant silhouette" or r.name
    if r.mask&2==0 and (siteStudies.note(r.key) or family=="plant" or family=="mineral") then title="Outline in the landscape" end
    local study=fieldStudies[r.key]
    if study and study.distant and r.mask&2==0 then title=study.distant end
    local secret,landing=r.key:match("^descent%-secret%-(%a+)%-(%d+)$")
    if secret then title=(secret=="archive" and "Archive leaf " or "Case at landing ")..landing end
    heading(right,r.key:match("^story%-road%-") and "Following a town story" or family=="note" and "Personal note" or family=="report" and "Heard at the inn" or r.key:match("^archive%-return%-") and "From the guild register" or cleanLine(title,math.max(12,math.floor(w/(size*1.16))-3)))
    text(right,top+20,topics[topicIndex(r.key)][1].."   Day "..(r.first+1),size)
    local d=description(r,b)
    local yy=top+45
    for _,line in ipairs(flow(n,g,d,size,space)) do
        if yy>=y+h-65 then break end
        text(right,yy,line,size)
        yy=yy+size+4
    end
    if b.chartEntries~=b.entries then
        b.chartEntries=b.entries
        b.chart=travelerChart.survey(b.entries)
    end
    if not (family=="landed" and b.bank and travelerChart.bank(rect,text,b.bank,x+margin,y+45,space,h-119)) then
        local chartY=y+45
        if r.stages and h>=266 then
            text(x+margin,chartY-4,"Day "..(r.first+1)..(family=="descent" and "   First record" or "   First sight"),size-1)
            chartY=chartY+size+3
            -- Keep the identification and the most recent field detail legible.
            local identified
            for _,mark in ipairs(r.stages) do if mark.kind=="i" then identified=mark end end
            local last=r.stages[#r.stages]
            local function date(mark)
                text(x+margin,chartY-4,"Day "..(mark.day+1).."   "..markLabels[mark.kind],size-1)
                chartY=chartY+size+3
            end
            if identified then date(identified) end
            if last and last~=identified then date(last) end
        end
        travelerChart.draw(rect,text,b.chart,r,tonumber(rx),tonumber(ry),
                           x+margin,chartY,space,math.max(15,y+h-74-chartY))
    end
    local wayside=waysideStudies.find(r.key)
    local monument=monumentStudies.lookup(r.key)
    local art=drawings[family] or drawings.tracks
    local plateId=tonumber(r.key:match("%-(%d+)$"))
    local reef=reefPlates[r.key]
    if reef then art=r.mask&2~=0 and reef.ink or portraitPages.outline(reef.ink)
    elseif fieldStudies[r.key] then
        local study=fieldStudies[r.key]
        art=(r.mask&2~=0 and study.detail) or study.ink
    elseif travelerStudies[r.key] then art=travelerStudies[r.key].ink
    elseif b.portraits and b.portraits[r.key] then art=b.portraits[r.key].rows
    elseif wayside then art=wayside.ink
    elseif monument and monument.ink then art=monument.ink
    elseif family=="season" then art=seasonalArt[plateId] or drawings.grove
    elseif family=="species" and fieldPlates.species[plateId] then
        local plate=fieldPlates.species[plateId].ink
        art=r.mask&2~=0 and plate or portraitPages.outline(plate)
    elseif (family=="specimen" or family=="herb" or family=="handwork" or family=="pattern") and fieldPlates.goods[plateId] then art=fieldPlates.goods[plateId].ink
    elseif family=="starfall" then art=plateId==3 and drawings.pendulum or drawings.starfall
    elseif fossilBeds[r.key] then art=fossilBeds[r.key].ink
    elseif wonderInk[r.key] then art=wonderInk[r.key].ink
    elseif r.key=="landmark-tidewatch" then art=drawings.tidewatch
    elseif r.key=="place-bell" then art=drawings.bell elseif family=="biome" then art=drawings.grove
    elseif family=="legend" then
        local kinds={"whale","turtle","fox","dragon","titan","serpent"}
        art=drawings[kinds[1+(tonumber(r.key:match("%d+$")) or -1)]] or drawings.tracks
    elseif family=="history" or family=="word" or family=="grave" then art=drawings.stone
    elseif family=="family" then art=r.mask&2~=0 and drawings.cups or drawings.bedside
    elseif family=="tea" or family=="dish" or family=="cooked" then art=drawings.cup
    elseif family=="instrument" then art=drawings.song
    elseif r.key:match("^memory%-journal%-") or r.key:match("^archive%-return%-") then art=drawings.trailjournal
    elseif r.key=="wildlife-hoof-deer" then art=hoofInk.deer
    elseif r.key=="wildlife-hoof-horse" then art=hoofInk.horse
    elseif r.key:match("^story%-road%-") then art=roadSketches[(tonumber(r.key:match("^story%-road%-(%d+)")) or -1)+1] or drawings.tracks
    elseif r.key:match("^memory%-dream%-") then art=campDream.ink
    elseif secret=="case" or r.key=="descent-case" then art=drawings.surveycase
    elseif secret=="archive" then art=drawings.trailjournal
    elseif r.key:match("^memory%-company%-") then art=companyInk[r.best//256-1] or drawings.tracks
    elseif r.key:match("^memory%-parting%-") then art=drawings.lastlight
    elseif r.key:match("^memory%-animalwatch%-") then art=companyInk[r.best-1] or drawings.tracks
    elseif r.key:match("^memory%-vigil%-") then art=drawings.vigillamp
    elseif r.key=="memory-last-light" then art=drawings.lastlight
    elseif r.key=="memory-moonwake-rest" then art=monumentStudies.lookup("myth-2-7").ink
    elseif r.key=="memory-moonwake-flight" then art=drawings.whale
    elseif r.key:match("^hill%-shell%-") then art=fossilBeds["fossil-shell"].ink
    elseif r.key:match("^hill%-heart%-") then art=drawings.titan
    elseif r.key=="title-six-waters" then art=fishSketch[94]
    elseif r.key=="memory-spectral-koi" then art=fishSketch[83]
    elseif r.key=="memory-leviathan" then art=fishSketch[86]
    elseif family=="shoal" and r.mask&2==0 then art=drawings.fish
    elseif family=="catch" or family=="released" or family=="landed" or family=="shoal" then art=fishSketch[tonumber(r.key:match("%d+$"))] or drawings.fish
    elseif family=="plant" then art=drawings.grove
    elseif family=="architecture" or family=="artifact" or family=="shrine" then art=drawings.stone
    elseif r.key=="memory-first-flurry" or r.key=="weather-flurry" then art=drawings.snow
    elseif family=="weather" then art=r.key=="weather-snow" and drawings.snow or drawings.rain end
    if h>=245 then
        local widest=0
        for _,row in ipairs(art) do widest=math.max(widest,#row) end
        local fishInk=(family=="landed" or family=="released" or family=="catch" or (family=="shoal" and r.mask&2~=0) or r.key=="memory-leviathan" or r.key=="memory-spectral-koi" or r.key=="title-six-waters")
        local portrait=b.portraits and b.portraits[r.key]
        local scale=math.min((fishInk or reef or (portrait and portrait.level==4)) and 8 or 5,
                             math.floor(space/widest),math.floor((y+h-82-yy)/#art))
        if scale>=1 then
            local ax=right+math.floor((space-widest*scale)/2)
            local ay=yy+math.floor((y+h-82-yy-#art*scale)/2)
            local colors=(r.key:match("^hill%-shell%-") and fossilBeds["fossil-shell"].colors) or (fossilBeds[r.key] and fossilBeds[r.key].colors) or (wonderInk[r.key] and wonderInk[r.key].colors) or (reef and r.mask&2~=0 and reef.colors) or art==campDream.ink and campDream.colors or (fishInk and fishPigments or nil)
            inkSketch(n,g,ax,ay,art,scale,colors)
        end
    end
    if h>190 then
        text(x+margin,y+h-65,"Region "..b.region.." / "..#b.regions,size)
        text(right,y+h-65,"Sketch "..b.entry.." / "..#b.entries,size)
    end
    if w>=475 then
        if h>190 then foot(x+margin);foot(right) end
        keys(x+margin,y+h-44,{{"PgUp/PgDn","regions"}},size-2)
        keys(x+margin,y+h-22,{{"Enter","sketch"},{"N","note"},{"Tab","orders"}},size-2)
        keys(right,y+h-44,{{"Wheel","pages"},{"Esc","journal"}},size-2)
        keys(right,y+h-22,{{"Up/Down","topics"}},size-2)
    else
        keys(x+margin,y+h-24,{{"Enter","sketch"}},size-1)
        keys(right,y+h-24,{{"Arrows","pages"}},size-1)
    end
end
return M
