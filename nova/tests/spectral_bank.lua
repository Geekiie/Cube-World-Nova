package.path=arg[1].."/wollay-quests/?.lua;"..package.path
local guide=require("chronicle")
local data={}
local function store(k,v) if v~=nil then data[k]=v;return true end return data[k] end
local b=guide.open(store,20,40)
local e={record="catch",species=83,length=30,grade=0,day=3,px=20,py=40,pz=86}
guide.record(b,e,store,store)
assert(b.lookup["landed-83"] and not b.lookup["memory-spectral-koi"])
e.grade=4;e.day=7;e.length=31;guide.record(b,e,store,store)
e.day=10;e.length=33;guide.record(b,e,store,store)
b=guide.open(store,20,40);local memory=assert(b.lookup["memory-spectral-koi"])
assert(memory.first==7 and memory.best==33 and memory.z==86)
print("PASS: only the Veil-night koi inks the new memory, dated through reload with its longest measured length.")
