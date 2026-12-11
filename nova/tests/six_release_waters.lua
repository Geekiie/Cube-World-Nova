package.path=arg[1].."/wollay-quests/?.lua;"..package.path
local guide=require("chronicle")
local data={}
local function store(k,v) if v~=nil then data[k]=v;return true end return data[k] end
local entries={{82,34},{83,29},{84,105},{86,670},{94,24},{95,59}}
local b=guide.open(store,20,50)
for i,fish in ipairs(entries) do
    local e={record="released-fish",species=fish[1],length=fish[2],marks=1<<(i-1),day=i,px=i*2048+20,py=50,pz=26}
    guide.record(b,e,store,store)
    b=guide.open(store,e.px,50)
    assert(b.releaseMask==(1<<i)-1 and b.lookup["released-"..fish[1]] and (not not b.lookup["title-six-waters"])==(i==6))
end
guide.record(b,{record="released-fish",species=83,length=30,marks=1,day=9,px=2078,py=50,pz=20},store,store)
b=guide.open(store,2078,50);assert(not b.lookup["title-six-waters"])
b=guide.open(store,6*2048+20,50);assert(b.lookup["title-six-waters"].first==6 and b.releaseMask==63)
print("PASS: six separate waters, reload between each release, one final dated page, mismatched stamps rejected.")
