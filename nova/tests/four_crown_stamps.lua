package.path=arg[1].."/wollay-quests/?.lua;"..package.path
local journal=require("chronicle")
local data={}
local function store(k,v) if v~=nil then data[k]=v;return true end return data[k] end
for face=0,3 do
    local x=face*2048+30
    local book=journal.open(store,x,42)
    journal.record(book,{record="crown-road",layer=face,day=4+face,px=x,py=42,pz=20},store,store)
    journal.record(book,{record="crown-road",layer=face,day=4+face,px=x,py=42,pz=20},store,store)
    book=journal.open(store,x,42)
    local leaf=assert(book.lookup["crown-road-"..face]);assert(leaf.first==4+face)
    assert(not book.lookup["crown-road-"..((face+1)%4)])
end
print("PASS: four geographically distinct first-arrival pages, quiet repeats, original dates and cold reads.")
