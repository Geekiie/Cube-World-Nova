package.path=arg[1].."/wollay-quests/?.lua;"..package.path
local guide=require("chronicle")
local data={}
local function store(key,value) if value~=nil then data[key]=value;return true end return data[key] end
local b=guide.open(store,10,12)
local function note(k,mask,day,last)
    guide.record(b,{record="worked-vein",layer=k,marks=mask,day=day,px=10+k*2048,py=12,pz=60+k,reached=last and 1 or 0},store,store)
end
for k=0,9 do note(k,(1<<(k+1))-1,3+k,k==9) end
for k=0,9 do
    b=guide.open(store,10+k*2048,12)
    local entry=assert(b.lookup["mineral-worked-"..k])
    assert(entry.first==3+k and entry.z==60+k and b.mineralMask==1023)
    assert((b.lookup["title-ten-stones"]~=nil)==(k==9))
end
note(9,1023,90,true)
b=guide.open(store,10+9*2048,12)
assert(b.lookup["mineral-worked-9"].first==12)
local old=data.atlas
note(10,1023,2,true);note(1,1,2,false)
assert(data.atlas==old)
print("PASS: ten actual mineral types, cross-region totals, unique completion entry, first site and day, cold reopen.")
