package.path=arg[1].."/wollay-quests/?.lua;"..package.path
local f=require("chronicle")
local db={}
local function io(k,v) if v~=nil then db[k]=v;return true end return db[k] end
local names={"The Elder Tree","The Stair to Nowhere","The Hanging Keep","The Long Span","The Bone Field"}
local b=f.open(io,205,610)
for i,name in ipairs(names) do
    local k="landmark-wonder-"..(i-1)
    f.record(b,{record="wonder",layer=i-1,px=205,py=610,pz=50,day=2},io,io)
    assert(b.lookup[k].best==0)
    f.sketch(b,{x=213,y=607,z=82,day=7,facts={{k,name,3,1}}},{},io,io)
    f.record(b,{record="wonder",layer=i-1,px=207,py=608,pz=48,day=9},io,io)
end
b=f.open(io,205,610)
for i in ipairs(names) do
    local r=assert(b.lookup["landmark-wonder-"..(i-1)])
    assert(r.best==1 and r.first==2 and r.x==205)
end
print("PASS five existing pages upgraded and reopened without losing location, detail or first date.")
