-- Build the field page from actual legacy ink, then observe it at close range.
package.path=assert(arg[1]).."/wollay-quests/?.lua;"..package.path
local field=require("chronicle")
local plates=require("reef_plates")
local shapes={}
local count=0
for key,plate in pairs(plates) do
    local oldName=plate.name:sub(1,15)
    local hex=oldName:gsub(".",function(c) return ("%02x"):format(c:byte()) end)
    local old=("traveler-%d-%s"):format(plate.race,hex)
    local leaves={atlas="C1\nr0_0",r0_0="C1\n"..old.."|8|10|-8|3|33|0|"..oldName..
        "\n!o|"..old.."|i|4|9|11|-8"}
    local function access(k,v) if v~=nil then leaves[k]=v;return true end return leaves[k] end
    local function draw(b)
        local words={}
        field.draw({panel=function() end,caption=function(_,_,_,s) words[#words+1]=s end},
            {width=1000,height=620,game=1},b)
        return table.concat(words," ")
    end
    local b=field.open(access,8,10)
    assert(#b.entries==1 and b.lookup[key].name==plate.name and b.lookup[key].stages[1].day==4)
    local far=draw(b)
    assert(far:find("Distant silhouette",1,true) and not far:find(plate.name,1,true))
    field.sketch(b,{x=20,y=15,z=-7,day=5,facts={{key,plate.name,3,0}}},{},access,access)
    b=field.open(access,20,15)
    local near=draw(b)
    assert(#b.entries==1 and b.lookup[key].x==8 and b.lookup[key].first==3 and b.lookup[key].mask==35)
    assert(near:find("Waters",1,true) and near:find(plate.name,1,true) and near:find(plate.note:sub(1,13),1,true))
    assert(not leaves.r0_0:find(old,1,true))
    local shape=table.concat(plate.ink,"/")
    assert(not shapes[shape] and #plate.ink<=23);shapes[shape]=true
    for _,row in ipairs(plate.ink) do
        assert(#row<=35)
        for c in row:gmatch("%S") do assert(plate.colors[c]) end
    end
    count=count+1
end
assert(count==11)
print("PASS eleven distinct reef plates, distant and close observations, waters index, legacy dates and no duplicate leaves")
