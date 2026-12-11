-- Runs against the packaged Chronicle implementation with disposable storage.
package.path=assert(arg[1]).."/wollay-quests/?.lua;"..package.path
local field=assert(loadfile(assert(arg[1]).."/wollay-quests/chronicle.lua"))()
local storage,writes={},0
local function access(key,bytes)
    if bytes then writes=writes+1;storage[key]=bytes;return true end
    return storage[key]
end
local function sample(x,day,facts) return {x=x,y=31,z=18,day=day,facts=facts} end
local function draw(b)
    local words={}
    field.draw({panel=function() end,caption=function(_,_,_,s) words[#words+1]=s end},
        {game=1,width=960,height=580},b)
    return table.concat(words," ")
end
-- Saved observations from two real travelers. The host supplies a floating
-- record for ordinary sights and the legacy C1 writer used its decimal form.
do
    local leaves={atlas="C1\nr4074_4095",
        r4074_4095="C1\nomen-6|8344398|8388523|64|28|1|0.0|The World Tree in bloom"}
    local function saved(key,value) if value~=nil then leaves[key]=value end return leaves[key] end
    local tree=field.open(saved,8344398,8388523)
    assert(tree.lookup["omen-6"].best==0 and tree.lookup["omen-6"].first==28)
    field.sketch(tree,{x=8344398,y=8388523,z=64,day=29,
        facts={{"omen-6","The World Tree in bloom",3,0.0},{"tea-4","Orchard tea",1,0.0}}},{},saved,saved)
    assert(not leaves.r4074_4095:find("|0.0|",1,true))
    local reopened=field.open(saved,8344398,8388523)
    assert(reopened.lookup["omen-6"].mask==3 and reopened.lookup["tea-4"].first==29)
end
local b=field.open(access,11,31)
-- Jun's actual R50 pond page. Only the precise native race/name pair migrates.
do
    local original="traveler-146-53696c766572205065726368|8340641|8389726|128|1|3|0|Silver Perch"
    local leaves={atlas="C1\nr4072_4096",r4072_4096="C1\n"..original}
    local function book(k,v) if v~=nil then leaves[k]=v end return leaves[k] end
    local seen=field.open(book,8340641,8389726)
    local perch=assert(seen.lookup["shoal-94"])
    assert(#seen.entries==1 and perch.x==8340641 and perch.y==8389726 and perch.z==128 and perch.first==1)
    assert(perch.mask==3 and perch.best==0 and not seen.lookup["catch-94"] and not seen.lookup["landed-94"])
    assert(draw(seen):find("Waters",1,true) and draw(seen):find("Silver Perch",1,true) and not draw(seen):find(" cm",1,true))
    field.sketch(seen,{x=8340641,y=8389726,z=128,day=4,facts={{"shoal-94","Silver Perch",3,0}}},{},book,book)
    assert(not leaves.r4072_4096:find("traveler-",1,true) and leaves.r4072_4096:find("shoal-94",1,true))
    local kinds={{145,82,"Storm Fish"},{152,83,"Lantern Koi"},{153,84,"Abyss Fish"},{146,85,"Sky Fish"},
                 {150,86,"Tide Leviathan"},{146,94,"Silver Perch"},{153,95,"Deepwater Char"}}
    for _,s in ipairs(kinds) do
        local encoded=s[3]:gsub(".",function(c) return ("%02x"):format(c:byte()) end)
        local old="traveler-"..s[1].."-"..encoded
        local key="shoal-"..s[2]
        leaves.r4072_4096="C1\n"..old.."|8340641|8389726|128|1|1|0|"..s[3]
        seen=field.open(book,8340641,8389726)
        assert(draw(seen):find("Distant silhouette",1,true) and draw(seen):find("Waters",1,true))
        -- After the real close look the fish has moved; its first sighting stays on the old bank.
        field.sketch(seen,{x=8340644,y=8389727,z=129,day=4,facts={{key,s[3],35,0}}},{},book,book)
        seen=field.open(book,8340641,8389726)
        assert(#seen.entries==1 and seen.lookup[key].mask==35 and seen.lookup[key].best==0 and seen.lookup[key].first==1)
        assert(draw(seen):find(s[3],1,true) and draw(seen):find("on the move",1,true))
        leaves.r4072_4096=leaves.r4072_4096.."\n"..old.."|8340610|8389700|125|0|16|12|"..s[3].."\n"..
            "traveler-0-"..encoded.."|8340641|8389726|128|1|3|0|"..s[3]
        seen=field.open(book,8340641,8389726)
        assert(#seen.entries==2 and seen.lookup[key].mask==51 and seen.lookup[key].first==0 and seen.lookup[key].x==8340610)
        assert(seen.lookup[key].best==0 and seen.lookup["traveler-0-"..encoded] and not seen.lookup["landed-"..s[2]])
    end
end
assert(#b.regions==0 and not draw(b):find("Wolf",1,true))
local path={"path-1-0-0","Road",1,0}
local wolf=sample(11,2,{path,{"creature-28","Wolf",1,0}})
field.sketch(b,wolf,{},access,access)
assert(#b.entries==2 and draw(b):find("Distant silhouette",1,true))
local old=writes
field.sketch(b,wolf,{},access,access)
assert(writes==old)
field.sketch(b,sample(14,3,{{"creature-28","Wolf",11,0}}),{},access,access)
assert(draw(b):find("sleeping",1,true) and b.entries[2].first==2)
local bell=sample(2130,6,{{"place-bell","Bell between uneven piers",1,0}})
field.sketch(b,bell,{},access,access)
assert(#b.regions==2 and b.entries[1].mask==1)
field.sketch(b,bell,{"The bell stands beyond the outer gate."},access,access)
assert(draw(b):find("inn story",1,true))
-- A finished note belongs to the town that spoke it. The final line mentions the bronze,
-- an ordinary old save can retain it before towns were recorded, and an unrelated bell is no clue.
local waybell=io.open(arg[1].."/zz-nova-fieldcraft/models/"..string.rep("z",30).."-waybell.cub","rb")
if waybell then
    waybell:close()
    local notes={}
    local function leaf(k,v) if v~=nil then notes[k]=v;return true end return notes[k] end
    local bronze="The taller pier is on the left. You can still see the bronze against the sky."
    local ward=field.open(leaf,200,100)
    local home=sample(150,4,{{"place-bell","Bell between uneven piers",1,0,"ward-bell-128-128/starter"}})
    field.sketch(ward,home,{"An iron bell in the deep mine."},leaf,leaf)
    assert(ward.lookup["place-bell"].mask==1)
    field.sketch(ward,home,{bronze},leaf,leaf)
    assert(ward.lookup["place-bell"].mask==65)
    local road=sample(2200,4,{{"place-bell","Bell between uneven piers",1,0,"ward-bell-2176-128"}})
    field.record(ward,{record="ward-bell-direction",rx=128,ry=128,words=bronze},leaf,leaf)
    field.sketch(ward,road,{bronze},leaf,leaf)
    assert(ward.lookup["place-bell"].mask==1)
    field.record(ward,{record="ward-bell-direction",rx=2176,ry=128,words=bronze},leaf,leaf)
    field.sketch(ward,road,{},leaf,leaf)
    local cold=field.open(leaf,2200,31)
    assert(cold.lookup["place-bell"].mask==65)
end
field.sketch(b,sample(2132,6,{{"catch-83","Lantern Koi",3,21}}),{},access,access)
field.sketch(b,sample(2132,6,{{"catch-83","Lantern Koi",3,18}}),{},access,access)
assert(b.entries[b.entry].best==21)
local restored=field.open(access,2111,31)
assert(draw(restored):find("21 cm",1,true))
field.turn(restored,-1,true,access)
assert(#restored.entries==2 and restored.lookup["creature-28"].mask==11)
local function rejected() error("forced disk error") end
local before=restored.lookup["creature-28"].mask
assert(not pcall(field.sketch,restored,sample(12,7,{{"creature-28","Wolf",32,0}}),{},access,rejected))
assert(restored.lookup["creature-28"].mask==before)
local newPlace=sample(12380,8,{{"catch-95","Deepwater Char",3,37}})
local oldAtlas,oldRegion=storage.atlas,restored.region
assert(not pcall(field.sketch,restored,newPlace,{},access,rejected))
assert(storage.atlas==oldAtlas and restored.region==oldRegion and not storage.r6_0)
local function interrupted(key,body)
    if key=="atlas" then rejected() end
    return access(key,body)
end
assert(not pcall(field.sketch,restored,newPlace,{},access,interrupted))
assert(storage.atlas==oldAtlas and restored.region==oldRegion and storage.r6_0)
field.sketch(restored,newPlace,{},access,access)
assert(field.open(access,12380,31).lookup["catch-95"].best==37)
assert(not pcall(field.open,function() return "unknown format" end,11,31))
assert(#field.open(function() end,11,31).entries==0)
local visit=sample(15,12,{path,{"season-1","Summer",1,0},{"sky-1","Thunderstorm",1,0}})
visit.scope=1
field.sketch(restored,visit,{},access,access)
local done,total=field.progress(restored)
assert(done==4 and total==26)
restored=field.open(access,15,31)
restored.summary=true
assert(draw(restored):find("15%% documented"))
visit.scope=0
field.sketch(restored,visit,{},access,access)
done,total=field.progress(restored)
assert(done==4 and total==26)
visit.scope=512
field.sketch(restored,visit,{},access,access)
field.sketch(restored,sample(15,12,{{"place-hot-spring","Alder mineral spring",3,0}}),{},access,access)
done,total=field.progress(restored)
assert(done==4 and total==26)
visit.scope=512 | (1<<10) | (1<<14)
field.sketch(restored,visit,{},access,access)
done,total=field.progress(restored)
assert(done==4 and total==26)
field.sketch(restored,sample(15,12,{{"architecture-0","Relay gantries",1,0}}),{},access,access)
done,total=field.progress(restored)
assert(done==5 and total==26)
-- Layer zero has no guild hearsay entry. Use a reportable legend.
local report={record="report",layer=1,rx=18,ry=27,px=2132,py=31,pz=18,day=12,words="A pilot spoke of a sky whale to the north of this inn."}
field.record(restored,report,access,access)
assert(storage["saw-1-18-27"]=="heard")
field.sketch(restored,sample(5132,13,{{"legend-1","Road legend",3,0,"saw-1-19-26"}}),{},access,access)
assert(restored.lookup["legend-1"].mask==3)
field.sketch(restored,sample(5132,13,{{"legend-1","Road legend",3,0,"saw-1-18-27"}}),{},access,access)
assert(restored.lookup["legend-1"].mask==67)
local catch={record="catch",species=86,length=511,px=6220,py=31,pz=3,day=18}
field.record(restored,catch,access,access)
assert(restored.lookup["landed-86"].best==511 and restored.lookup["memory-leviathan"].x==6220)
local count=writes
field.record(restored,catch,access,access)
assert(writes==count)
catch.length=900
field.record(restored,catch,access,access)
assert(writes==count)
catch.px,catch.length=1901,610
field.record(restored,catch,access,access)
assert(restored.lookup["landed-86"].x==1901 and restored.lookup["landed-86"].best==610)
local carried=sample(9911,19,{{"catch-86","Tide Leviathan",3,610}})
field.sketch(restored,carried,{},access,access)
assert(not restored.lookup["landed-86"] and not restored.lookup["memory-leviathan"])
local flurry=sample(8300,20,{{"weather-flurry","Morning snowfall",1,0}})
field.sketch(restored,flurry,{},access,access)
assert(restored.lookup["memory-first-flurry"].x==8300)
flurry.x=15000
field.sketch(restored,flurry,{},access,access)
assert(not restored.lookup["memory-first-flurry"])
local stories=assert(loadfile(arg[1].."/wollay-quests/stories.lua"))()
local known={}
for i,story in ipairs(stories) do
    for j,person in ipairs(story.nodes) do
        local survey=sample(120,19,{})
        survey.seenStory,survey.seenNode=i,j
        field.identify(survey,stories)
        for _,fact in ipairs(survey.facts) do known[fact[1]]=true end
        if person.name=="Courier Merin" then assert(#survey.facts==0) end
    end
end
assert(known["faction-mana"] and known["faction-steel"] and known["faction-pact"] and known["faction-light"])
assert(known["spirit-thesen"] and known["spirit-wraith"] and known["shrine-lanris"] and known["plant-feverleaf"])
assert(known["faction-raiders"])
for _,style in ipairs({"pilgrim","warden","diadem","watch","preacher","captain","raider","burial"}) do
    assert(known["attire-"..style],style)
end
-- Historic food leaves gain their actual serving and retain their first location.
do
    local carried={atlas="C1\nr1_0",r1_0="C1\ndish-fish-5|2132|31|18|6|3|0|Perch on a reed"}
    local oldMeal=field.open(function(key)return carried[key]end,2132,31)
    local words=draw(oldMeal)
    assert(words:find("one whole perch",1,true) and not words:find("Alder spring",1,true))
    assert(oldMeal.lookup["dish-fish-5"].first==6 and oldMeal.lookup["dish-fish-5"].x==2132)
    local details=require("traveler_studies")
    for i=0,6 do
        local dish=assert(details["dish-fish-"..i]);assert(#dish.ink>=4 and #dish.note>20)
    end
end
do
    local page={atlas="C1\nr4096_4096",r4096_4096="C1\n!s|0\nnote-1|8388608|8388608|17|4|1|0|At the meridian"}
    local book=field.open(function(key)return page[key]end,8388608,8388608)
    local words,calls={},0
    local native={panel=function()end,caption=function(_,_,_,s) words[#words+1]=s end,
                  field_coordinates=function(_,x,y)
                      calls=calls+1
                      assert(x==8388608 and y==8388608)
                      return x-8388608,y-8388608
                  end}
    local view={game=1,width=960,height=580}
    field.draw(native,view,book);assert(calls==0)
    book.summary=true;field.draw(native,view,book)
    assert(calls==1 and table.concat(words," "):find("X 0   Y 0",1,true))
end
-- Two independent readers can carry the same public account. Returning for
-- another page or bringing a ribbon from elsewhere cannot amend that account.
do
    local receipt={record="shared-journey",words="ash",layer=1,rx=3,ry=0,marks=8,day=4,px=1400,py=1320,pz=18}
    local previous
    for reader=1,2 do
        local pages,count={},0
        local function shelf(key,bytes)
            if bytes then pages[key]=bytes;count=count+1 end
            return pages[key]
        end
        local b=field.open(shelf,1400,1320)
        for _,leaf in ipairs({{"shared-journey","ash"},{"shared-companion","Clover"},{"shared-parting","Aster"}}) do
            receipt.record,receipt.words=table.unpack(leaf)
            field.record(b,receipt,shelf,shelf)
        end
        assert(b.lookup["memory-journal-1"].name=="Ash's trail journal")
        assert(b.lookup["memory-company-1"].name=="Clover kept watch")
        assert(b.lookup["memory-parting-1"].name=="Aster's farewell")
        local before=count
        field.record(b,receipt,shelf,shelf);assert(count==before)
        if previous then assert(previous==pages.r0_0) end
        previous=pages.r0_0
        receipt.marks=0;receipt.layer=2
        field.record(b,receipt,shelf,shelf);assert(count==before and not b.lookup["memory-parting-2"])
        receipt.record="shared-journey";receipt.words="Linden";receipt.rx=4;receipt.ry=1
        field.record(b,receipt,shelf,shelf);assert(draw(b):find("room key",1,true))
        receipt.marks,receipt.layer,receipt.rx,receipt.ry=8,1,3,0
    end
end
do
    local pages={}
    local function store(key,value) if value then pages[key]=value end return pages[key] end
    local b=field.open(store,500,700)
    local e={record="shared-unnamed",words="Scottish terrier",species=27,layer=18,rx=3,ry=0,marks=8,day=2,px=500,py=700,pz=30}
    field.record(b,e,store,store)
    assert(b.lookup["memory-company-18"].name=="Scottish terrier kept watch")
    assert(draw(b):find("claws",1,true))
    e.layer,e.species,e.words=19,25,"Turtle"
    field.record(b,e,store,store);assert(draw(b):find("Short toe marks",1,true))
    e.layer,e.species,e.words=20,300,"Unknown"
    field.record(b,e,store,store);assert(not b.lookup["memory-company-20"])
end
-- A companion beside a memorial and a mourner's lamp used to share a key.
-- The old animal index was zero-based. Keep the place first seen and allow an
-- identifiable new drawing to supply the animal's real name and species.
do
    local pages={atlas="C1\nr0_0",r0_0="C1\nmemory-vigil-0|500|700|30|2|3|0|The companion who kept watch"}
    local function store(key,value) if value then pages[key]=value end return pages[key] end
    local b=field.open(store,500,700)
    assert(b.lookup["memory-animalwatch-1"] and not b.lookup["memory-vigil-0"])
    field.record(b,{record="wayfarer-vigil",layer=1,words="Ash",px=570,py=740,pz=38,day=6},store,store)
    assert(b.lookup["memory-vigil-1"].name=="A lamp for Ash")
    field.sketch(b,{x=502,y=699,z=30,day=8,facts={{"memory-animalwatch-1","Turtle at the memorial",35,26}}},nil,store,store)
    local animal=b.lookup["memory-animalwatch-1"]
    assert(animal.name=="Turtle at the memorial" and animal.x==500 and animal.first==2 and animal.best==26)
    assert(draw(b):find("Short toe marks",1,true))
    local cold=field.open(store,500,700)
    assert(cold.lookup["memory-vigil-1"].x==570 and cold.lookup["memory-animalwatch-1"].y==700)
end
-- A distant sketch and a face seen up close share a first-sighting date.
-- Returning to the animal from a different region cannot move its portrait.
do
    local pages={}
    local function store(key,value) if value then pages[key]=value end return pages[key] end
    local b=field.open(store,500,700)
    local key="traveler-5-506970"
    local function sight(x,day,flags,picture)
        field.sketch(b,{x=x,y=700,z=30,day=day,facts={{key,"Pip",flags,0,nil,picture}}},nil,store,store)
    end
    sight(500,1,1," ##/####/ ##")
    assert(b.portraits[key].level==1 and b.portraits[key].rows[1]==" ##")
    sight(505,3,3,"  ##/ #33#/##55##/#3##3#/ ####")
    local full=pages["ink-r0_0"]
    sight(507,4,1," ##/####/ ##")
    assert(full==pages["ink-r0_0"] and b.lookup[key].first==1 and b.lookup[key].x==500)
    sight(2500,5,1," ###/#####/ ###")
    field.turn(b,-1,true,store)
    assert(b.portraits[key].rows[3]=="##55##" and b.lookup[key].x==500)
    assert(field.open(store,500,700).portraits[key].level==2)
    local cold=field.open(store,500,700)
    local history=cold.lookup[key].stages
    assert(#history==1 and history[1].kind=="i" and history[1].day==3 and history[1].x==505)
    field.sketch(cold,{x=510,y=714,z=31,day=6,
        facts={{key,"Pip",35,0,nil," ###/ #3#/##55##",true}}},nil,store,store)
    cold=field.open(store,500,700)
    history=cold.lookup[key].stages
    assert(cold.lookup[key].x==500 and #history==2 and history[2].kind=="m" and history[2].day==6 and history[2].y==714)
    assert(cold.portraits[key].level==4 and cold.portraits[key].rows[2]==" #3#")
    local original=pages.r0_0
    field.sketch(cold,{x=514,y=716,z=31,day=7,facts={{key,"Pip",35,0}}},nil,store,store)
    assert(pages.r0_0==original)
    -- Earlier editions kept an owner's first mark but no date for recognition.
    pages.r0_0="C1\n"..key.."|500|700|30|1|3|0|Pip"
    cold=field.open(store,500,700)
    assert(not cold.lookup[key].stages)
    sight(512,11,11," #####/ #####/###7##")
    history=field.open(store,500,700).lookup[key].stages
    assert(#history==1 and history[1].kind=="s" and history[1].day==11)
end
local bondReceipt={record="bond",layer=2,px=8225,py=6150,pz=-12,day=48}
do
    local leaves={}
    local function store(key,value) if value then leaves[key]=value end return leaves[key] end
    local b=field.open(store,110,120)
    local function descent(kind,landing,deepest,reached,day,x,clue)
        field.record(b,{record=kind,landing=landing,deepest=deepest,reached=reached,
            px=x,py=120,pz=-18,layer=0,day=day,words=clue},store,store)
    end
    descent("depth",0,12,0,1,110)
    assert(not b.lookup["descent-deepest"].stages)
    descent("depth",12,12,1,4,208)
    assert(b.lookup["descent-deepest"].stages[1].x==208)
    descent("depth",0,16,0,5,110)
    assert(not b.lookup["descent-deepest"].stages)
    descent("secret",-3,16,0,7,278,"The ink ran clear.")
    descent("secret",12,16,0,8,203,"The back bears the crew's mark.")
    local cold=field.open(store,110,120)
    assert(cold.lookup["descent-secret-archive-3"].name=="The ink ran clear.")
    assert(cold.lookup["descent-secret-case-12"].first==8)
end
local bondBook=field.open(access,2,5)
field.record(bondBook,bondReceipt,access,access)
local bondKey="memory-bond-2-8225-6150--12-48"
local remembered=assert(field.open(access,8225,6150).lookup[bondKey])
assert(remembered.name=="Where my Volcanic Slime evolved" and remembered.x==8225 and
       remembered.y==6150 and remembered.z==-12 and remembered.first==48)
local beforeReplay=writes
field.record(field.open(access,1,2),bondReceipt,access,access)
assert(writes==beforeReplay)
bondReceipt.layer=5
field.record(bondBook,bondReceipt,access,access)
assert(writes==beforeReplay)
local one=field.open(access,6220,31)
local before=one.entries[one.entry].key
field.turnTopic(one,1);assert(one.entries[one.entry].key~=before)
field.turnTopic(one,-1);assert(one.entries[one.entry].key==before)
local craft=field.open(access,24000,40)
field.sketch(craft,sample(24000,30,{{"species-0","Flintjaw Borer",1,0}}),{},access,access)
assert(draw(craft):find("Distant silhouette",1,true))
field.sketch(craft,sample(24000,30,{{"species-0","Flintjaw Borer",131,0}}),{},access,access)
assert(draw(craft):find("driving lance",1,true))
field.sketch(craft,sample(24000,30,{{"pattern-110","Chiselknife",3,0}}),{},access,access)
assert(draw(craft):find("Anvil",1,true))
local reading={record="survey-reading",layer=1,px=24001,py=30,pz=-9,day=2,
               words="Graft round: one limb survived the lean winter"}
field.record(craft,reading,access,access)
local savedReading=field.open(access,24001,30)
local found=false
for _,entry in ipairs(savedReading.entries) do
    if entry.key=="descent-rubbing-24001-30--9" and entry.name==reading.words then found=true end
end
assert(found)
local previousWrites=writes
field.record(craft,reading,access,access)
assert(writes==previousWrites)
local plates=require("field_plates")
for i=0,99 do assert(plates.species[i].ink[1] and plates.species[i].move) end
for i=0,259 do assert(plates.goods[i].ink[1] and plates.goods[i].use) end
for i,name in ipairs({"Emberglass Cinder","Vesper Glass","Meridian Crescent","Meridian Pendulum"}) do
    field.sketch(craft,sample(24000,30,{{"starfall-"..(i-1),name,3,0}}),{},access,access)
    assert(draw(craft):find(name,1,true))
end
assert(draw(craft):find("sealed star barrow",1,true))
local coastal=require("phenomena_plates")
local impressions={}
for key,study in pairs(coastal) do
    local stamp=table.concat(study.ink,"/")
    assert(study.note and #study.ink>=8 and not impressions[stamp])
    impressions[stamp]=true
end
for _,entry in ipairs({{"omen-3","A pale ship","beyond the jetty","stood on her deck"},
                      {"omen-5","The Hollow Moon tide","dark arch","lowest steps were dry"}}) do
    local sheet=field.open(access,46200,31)
    field.sketch(sheet,sample(46200,32,{{entry[1],entry[2],1,0}}),{},access,access)
    assert(draw(sheet):find(entry[3],1,true) and not draw(sheet):find(entry[4],1,true))
    field.sketch(sheet,sample(46201,32,{{entry[1],entry[2],3,0}}),{},access,access)
    local reopened=field.open(access,46200,31)
    reopened.entry=reopened.lookup[entry[1]] and #reopened.entries
    assert(draw(reopened):find(entry[4],1,true))
end
-- Composite the actual Lua artwork under every UI string. The page must cover
-- its text with opaque paper and keep dark ink legible over both noon and night.
local function luminance(rgb)
    local function linear(x) return x<=.04045 and x/12.92 or ((x+.055)/1.055)^2.4 end
    return .2126*linear(rgb[1])+.7152*linear(rgb[2])+.0722*linear(rgb[3])
end
for _,size in ipairs({{1920,1032},{960,580},{450,400},{320,240}}) do
    local quads={}
    local function paper(_,x,y,w,h,r,g,b,a)
        quads[#quads+1]={x,y,x+w,y+h,{r,g,b},a}
    end
    local function caption(_,x,y,label,sz,r,g,b)
        local width=math.min(820,size[1]-20)
        local left=math.floor((size[1]-width)/2)
        local margin=math.min(16,math.floor(width/25))
        local gutter=left+width/2
        local rightEdge=x<gutter and gutter-margin or left+width-margin
        assert(x>=left+margin and x+(utf8.len(label) or #label)*sz*.77<=rightEdge+.01,
               label.." crosses the spine or outer margin")
        for _,background in ipairs({{0,0,0},{1,1,1}}) do
            local rgb={table.unpack(background)}
            local covered=false
            for _,q in ipairs(quads) do
                if x>=q[1] and x<q[3] and y>=q[2] and y<q[4] then
                    for j=1,3 do rgb[j]=rgb[j]*(1-q[6])+q[5][j]*q[6] end
                    if q[6]==1 then covered=true end
                end
            end
            assert(covered,label.." floats over the scene")
            local paperL,inkL=luminance(rgb),luminance({r,g,b})
            assert((math.max(paperL,inkL)+.05)/(math.min(paperL,inkL)+.05)>4.5,label.." has weak ink contrast")
        end
    end
    field.draw({panel=paper,caption=caption,ink_width=function(_,label,sz) return (utf8.len(label) or #label)*sz*.77 end},{game=1,width=size[1],height=size[2]},craft)
end
for _,work in ipairs({1,1,2,3}) do
    field.record(craft,{record="guild",layer=work,marks=7,px=24000,py=40,pz=5,day=30},access,access)
    if work<3 then assert(not craft.lookup["title-guildhand"]) end
end
assert(field.open(access,24000,40).lookup["title-guildhand"])
-- The two public originals become personal field copies only after a deliberate reading.
-- Earlier compiled packs carry no court receipt, and retain their previous fixture.
local source=assert(io.open(arg[1].."/wollay-quests/chronicle.lua","rb"))
local hasRoadAccord=source:read("*a"):find('"road-charter"',1,true)
source:close()
if hasRoadAccord then
    local function traveler()
        local pages={}
        return function(k,v) if v~=nil then pages[k]=v;return true end return pages[k] end
    end
    local courier,visitor=traveler(),traveler()
    local book=field.open(courier,1600,40)
    local function original(site)
        field.record(book,{record="road-charter",layer=site,px=1600,py=40,pz=44,day=4},courier,courier)
    end
    original(-1);original(2);assert(#book.entries==0)
    original(0);original(1);original(0)
    local held=field.open(courier,1600,40)
    assert(#held.entries==2 and held.lookup["road-accord-0"].mask==3 and held.lookup["road-accord-1"].first==4)
    assert(#field.open(visitor,1600,40).entries==0)
end
-- The bedside drawing changes only after a real visitor hears the patient speak.
local leaves=assert(io.open(arg[1].."/wollay-quests/chronicle.lua","rb"))
local hasBedside=leaves:read("*a"):find('"guild-family"',1,true)
leaves:close()
if hasBedside then
    local store={}
    local function pages(k,v) if v~=nil then store[k]=v;return true end return store[k] end
    local book=field.open(pages,8340568,8387687)
    local function bedside(x,stage,name,day)
        field.record(book,{record="guild-family",rx=x,ry=8387712,layer=stage,words=name,
            px=8340568,py=8387687,pz=163,day=day},pages,pages)
    end
    bedside(-1,1,"Maren Grey",10);bedside(8340608,4,"Maren Grey",10)
    assert(#book.entries==0)
    bedside(8340608,1,"Maren Grey",11)
    local entry=book.lookup["family-8340608-8387712"]
    assert(entry.mask==1 and draw(book):find("cot at the guild",1,true))
    bedside(8340608,2,"Maren Grey",12);bedside(8340608,1,"Maren Grey",13)
    bedside(8336512,1,"Alma Moss",16)
    local cold=field.open(pages,8340568,8387687)
    assert(#cold.entries==2 and cold.lookup["family-8336512-8387712"].mask==1)
    for i,leaf in ipairs(cold.entries) do if leaf==cold.lookup["family-8340608-8387712"] then cold.entry=i end end
    assert(cold.entries[cold.entry].first==11 and draw(cold):find("fever broke",1,true))
end
local pages=assert(io.open(arg[1].."/wollay-quests/chronicle.lua","rb"))
local hasLastLight=pages:read("*a"):find('"last-light"',1,true)
pages:close()
if hasLastLight then
    local leaves,writes={},0
    local function owner(k,v) if v~=nil then leaves[k]=v;writes=writes+1;return true end return leaves[k] end
    local book=field.open(owner,1700,1800)
    local function part(name)
        field.record(book,{record="last-light",words=name,px=1700,py=1800,pz=132,day=9},owner,owner)
    end
    part("");part("longer than a pet name");assert(#book.entries==0)
    part("Aster");local once=writes
    part("Aster");assert(writes==once)
    local cold=field.open(owner,1700,1800)
    local page=cold.lookup["memory-last-light"]
    assert(#cold.entries==1 and page.name=="Aster's last light" and page.first==9 and page.z==132)
    assert(draw(cold):find("I took the road alone",1,true))
end
local source=assert(io.open(arg[1].."/wollay-quests/chronicle.lua","rb"))
local hasVigil=source:read("*a"):find('"wayfarer-vigil"',1,true)
source:close()
if hasVigil then
    local data,writes={},0
    local function leaf(k,v) if v~=nil then data[k]=v;writes=writes+1;return true end return data[k] end
    local book=field.open(leaf,1700,1800)
    local function listen(name,who)
        field.record(book,{record="wayfarer-vigil",words=name,layer=who,px=1700,py=1800,pz=130,day=4},leaf,leaf)
    end
    listen("jun",0);listen("",1);listen("ro",5000);assert(#book.entries==0)
    listen("jun",1);local once=writes;listen("jun",1);assert(writes==once)
    local cold=field.open(leaf,1700,1800)
    assert(cold.lookup["memory-vigil-1"].name=="A lamp for Jun")
    assert(draw(cold):find("wayfarer carried a lamp",1,true))
end
do
    local pages={}
    local function readwrite(k,v) if v~=nil then pages[k]=v return true end return pages[k] end
    local book=field.open(readwrite,12,31)
    field.sketch(book,sample(12,7,{{"spirit-lantern-hart","The Lantern Hart",3,0}}),{},readwrite,readwrite)
    assert(draw(book):find("lights belonged to its antlers",1,true))
    field.sketch(book,sample(12,7,{{"spirit-briar-moth","The Briar Moth",3,0}}),{},readwrite,readwrite)
    assert(draw(book):find("brass eyes",1,true))
    local later=field.open(readwrite,12,31)
    assert(later.lookup["spirit-lantern-hart"] and later.lookup["spirit-briar-moth"])
end
-- A returned traveler may already have drawn both People and spirit entries for the same animal.
do
    local leaves={atlas="C1\nr0_0",r0_0=table.concat({
        "C1","traveler-59-4272696172204d6f7468|12|31|18|2|1|0|Briar Moth",
        "spirit-briar-moth|14|31|18|3|3|0|The Briar Moth",
        "traveler-55-4c697374656e696e6720526f6f6b|12|31|18|2|1|0|Listening Rook",
        "note-4|14|31|18|3|1|0|my own old note"},"\n")}
    local function save(key,data) if data then leaves[key]=data end;return leaves[key] end
    local book=field.open(save,12,31)
    assert(#book.entries==3 and book.lookup["spirit-briar-moth"].first==2 and book.lookup["spirit-briar-moth"].mask==3)
    assert(book.lookup["spirit-briar-moth"].x==12 and book.lookup["wildlife-rook"])
    book.draft="my own new note";field.edit(book,13,nil,sample(12,4,{}),save,save)
    local later=field.open(save,12,31)
    assert(#later.entries==4 and later.lookup["note-4"].name=="my own old note" and later.lookup["note-5"].name=="my own new note")
    assert(not leaves.r0_0:find("traveler-59-",1,true))
end
local chartFile=io.open(arg[1].."/wollay-quests/traveler_chart.lua","rb")
if chartFile then
    chartFile:close()
    local chart=require("traveler_chart")
    local stops={
        {key="path-0-130325-131102",x=8340846,y=8390537,z=149},
        {key="path-0-130325-131101",x=8340849,y=8390524,z=145},
        {key="note-29",x=8340857,y=8390527,z=141}}
    local map=chart.survey(stops)
    local rx,ry=stops[1].x//2048,stops[1].y//2048
    local left,top,span=chart.window(map,stops[3],rx,ry)
    assert(#map.routes==2 and #map.places==0 and span==32)
    for _,mark in ipairs(stops) do
        assert(mark.x>=left and mark.x<=left+span and mark.y>=top and mark.y<=top+span)
    end
    local known={
        {key="path-1-0-0",x=1,y=10,z=10},{key="path-2-2-1",x=150,y=105,z=2},
        {key="path-3-31-31",x=2047,y=2047,z=-183},{key="place-inn",x=54,y=44,z=12},
        {key="report-distant-ruin",x=900,y=1500,z=138}}
    map=chart.survey(known)
    assert(#map.routes==3 and #map.places==1 and map.places[1].x==54)
    left,top,span=chart.window(map,known[1],0,0)
    assert(left==0 and top==0 and span==256)
    local drawn={}
    chart.draw(function(x,y,w,h) assert(x>=0 and y>=0 and x+w<=350 and y+h<=280) end,
        function(x,y,label) drawn[label]=true end,map,known[1],0,0,0,0,350,280)
    assert(drawn["N"] and drawn["64 blocks"])
    local stored={}
    local function access(key,value) if value then stored[key]=value end return stored[key] end
    local b=field.open(access,120,90)
    local road=string.rep(".",144).."rrwww"..string.rep(".",140)
    field.sketch(b,{x=120,y=90,z=10,day=1,ground=road,place="Thekor",facts={{"path-1-1-1","Road",1,0}}},nil,access,access)
    field.sketch(b,{x=88,y=92,z=10,day=2,ground=road,place="Thekor",facts={{"path-1-1-1","Road",1,0}}},nil,access,access)
    local cold=field.open(access,120,90)
    assert(#cold.entries[1].grounds==2 and cold.entries[1].grounds[2].x==88)
    map=chart.survey(cold.entries)
    assert(#map.grounds==2 and #map.grounds[1].strokes==2)
    local guide={}
    chart.draw(function()end,function(_,_,s) guide[s]=true end,map,cold.entries[1],0,0,0,0,350,280)
    assert(guide.Thekor)
    field.sketch(b,{x=120,y=90,z=-30,day=3,ground=road,place="Lower bank",
        facts={{"path-3-1-1--2","Underground passage",1,0}}},nil,access,access)
    assert(field.open(access,120,90).lookup["path-3-1-1--2"].grounds[1].z==-30)
end
print("PASS Chronicle: field sketches, 360 specimen plates, regional guild work, behavior, verified rumor, chart navigation, catch records, reopen and failed writes.")

local foundWayside,wayside=pcall(require,"wayside_studies")
if foundWayside then
    local drawn={}
    for _,key in ipairs({"path-0-130322-131090","path-1-130322-131090","path-2-130322-131089",
        "sky-1","sky-2","sky-3","sky-4","sky-5","collection-23-28-2","collection-11-198-0",
        "road-accord-0","road-accord-1","traveler-4-506970"}) do
        local study=assert(wayside.find(key),key)
        local ink=table.concat(study.ink,"\n")
        assert(#study.ink>=8 and not drawn[ink],key)
        drawn[ink]=true
    end
    assert(not wayside.find("path-1") and not wayside.find("traveler-146-53696c766572205065726368"))
end


-- A sight line intersects the authored Feverleaf actor. Its Alpha race is a
-- posing rig. The sketch belongs to the plant in both the new and older books.
do
    local stories=require("stories")
    local sample={seenStory=3,seenNode=4,storySubject="traveler-2-46657665726c656166",
        facts={{"traveler-2-46657665726c656166","Feverleaf",3,0,nil,"##/#1"}}}
    field.identify(sample,stories)
    assert(#sample.facts==1 and sample.facts[1][1]=="plant-feverleaf" and sample.facts[1][6]=="##/#1")
    local leaves={atlas="C1\nr0_0",r0_0="C1\ntraveler-2-46657665726c656166|31|15|9|1|1|0|Feverleaf\nplant-feverleaf|32|15|9|3|3|0|Feverleaf"}
    local function saved(key,value) if value~=nil then leaves[key]=value end return leaves[key] end
    local book=field.open(saved,31,15)
    assert(#book.entries==1 and book.lookup["plant-feverleaf"].x==31 and book.lookup["plant-feverleaf"].mask==3)
end

-- The object in the empty vault has the old spawn ID. Its displayed mesh
-- distinguishes a second traveler's observation from finding the effigy.
do
    local stories=require("stories")
    local pages={}
    local function page(key,value)
        if value then pages[key]=value end
        return pages[key]
    end
    local function observation(slot,node,model,changed,day,ink)
        local key="traveler-2-site"
        local note={seenStory=7,seenNode=node,seenHeadModel=model,storySubject=key,
            x=32,y=47,z=12,day=day,facts={{key,stories[7].nodes[node].name,3,0,nil,ink}}}
        field.sketch(slot,field.identify(note,stories,changed),{},page,page)
    end
    local book=field.open(page,32,47)
    observation(book,4,17,18,3,"##/1#")
    observation(book,6,20,21,3,"#2/##")
    observation(book,4,18,18,9,"#7/##")
    observation(book,6,21,21,9,"##/#4")
    book=field.open(page,32,47)
    assert(book.lookup["shrine-lanris"].first==3 and book.lookup["shrine-lanris"].mask&128~=0)
    assert(book.portraits["shrine-lanris"].ink=="#7/##" and book.portraits["shrine-lanris"].level==3)
    assert(book.lookup["landmark-buried-effigy"].first==3 and book.lookup["landmark-lanris-cradle"].first==9)

    local journal=require("journal")
    local personal={records={recipient={k=7,stage=#stories[7].steps+1,reward=410},
        visitor={k=7,stage=#stories[7].steps+1,reward=0}}}
    local renown,rare,count=journal.totals(personal,stories)
    assert(renown==410 and rare==1 and count==1)
end

-- Each sleeper's signed receipt names their partner; a public camp with fox
-- carvings cannot give a third visitor either traveler's private experience.
do
    local function personalShelf()
        local pages={}
        return function(key,value) if value~=nil then pages[key]=value end return pages[key] end
    end
    local jun,mira,visitor=personalShelf(),personalShelf(),personalShelf()
    local function remember(store,partner,index)
        local b=field.open(store,25,6)
        field.record(b,{record="two-reed-dream",words=partner,layer=index,px=25,py=6,pz=91,day=4},store,store)
        return field.open(store,25,6)
    end
    assert(remember(jun,"Mira",1).lookup["memory-dream-1"].name=="Two foxes at the fire with Mira")
    assert(remember(mira,"Jun",1).lookup["memory-dream-1"].name=="Two foxes at the fire with Jun")
    local count=#field.open(jun,25,6).entries
    assert(#remember(jun,"Mira",1).entries==count)
    local later=remember(jun,"Mira",2)
    assert(later.lookup["memory-dream-1"] and later.lookup["memory-dream-2"])
    assert(not remember(visitor,"",1).lookup["memory-dream-1"])
    assert(not remember(visitor,"Mira",0).lookup["memory-dream-0"])
end
