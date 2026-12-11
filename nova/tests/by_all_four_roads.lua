package.path=arg[1].."/wollay-quests/?.lua;"..package.path
local journal=require("chronicle")
local data={}
local function store(k,v) if v~=nil then data[k]=v;return true end return data[k] end
local function enter(face,day,x)
    local b=journal.open(store,x,20)
    journal.record(b,{record=face==4 and "crown-road-book" or "crown-road",layer=face,day=day,px=x,py=20,pz=30},store,store)
    return journal.open(store,x,20)
end
assert(enter(2,8,50).crownRoads==4);assert(enter(1,3,2050).crownRoads==6)
assert(enter(3,19,4050).crownRoads==14);assert(enter(0,18,6050).crownRoads==15)
local b=enter(4,19,8050);assert(b.lookup["title-four-roads"].first==19)
b=enter(4,19,8050);assert(b.crownRoads==15 and b.lookup["title-four-roads"].first==19)
b=journal.open(store,50,20);assert(not b.lookup["title-four-roads"] and b.lookup["crown-road-2"])
print("PASS: road mask, distinct regional pages, city closing page and duplicate delivery.")
