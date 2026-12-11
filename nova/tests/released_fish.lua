package.path=arg[1].."/wollay-quests/?.lua;"..package.path
local guide=require("chronicle")
local data={}
local function store(k,v) if v~=nil then data[k]=v;return true end return data[k] end
local b=guide.open(store,23,46)
local e={record="released-fish",species=86,length=611,grade=0,day=9,px=23,py=46,pz=19}
guide.record(b,e,store,store);e.day=11;e.length=625;guide.record(b,e,store,store)
b=guide.open(store,23,46);local r=assert(b.lookup["released-86"])
assert(r.first==9 and r.best==625 and r.z==19 and not b.lookup["landed-86"] and not b.lookup["tavern-leviathan-song"])
e.species=85;e.length=35;guide.record(b,e,store,store);assert(not b.lookup["released-85"])
print("PASS: a live released fish leaves its own regional measurement, first date and longest length.")
