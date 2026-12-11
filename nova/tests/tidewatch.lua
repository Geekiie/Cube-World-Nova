package.path=arg[1].."/wollay-quests/?.lua;"..package.path
local field=require("chronicle")
local storage={}
local function access(k,v) if v then storage[k]=v;return true end return storage[k] end
local b=field.open(access,5010,3090)
field.sketch(b,{x=5010,y=3090,z=-28,day=7,scope=0,
    facts={{"landmark-tidewatch","Tidewatch diving station",3,28}}},{},access,access)
b=field.open(access,5010,3090)
local labels={}
field.draw({panel=function()end,caption=function(_,_,_,line)labels[#labels+1]=line end},
    {game=1,width=1024,height=580},b)
local words=table.concat(labels," ")
assert(words:find("Tidewatch diving station",1,true) and words:find("28 blocks below sea level",1,true))
assert(b.entries[b.entry].first==7 and b.entries[b.entry].x==5010)
print("PASS chart desk study, sounding, coordinates and first day after reopening")
