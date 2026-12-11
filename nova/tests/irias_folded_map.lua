package.path=arg[1].."/wollay-quests/?.lua;"..package.path
local journal=require("chronicle");local pages={}
local function store(k,v) if v~=nil then pages[k]=v;return true end return pages[k] end
local b=journal.open(store,10,20)
journal.record(b,{record="crown-road-book",layer=4,day=20,px=10,py=20,pz=30},store,store)
journal.record(b,{record="iria-homecoming",day=28,px=4100,py=20,pz=27},store,store)
b=journal.open(store,4100,20);assert(b.lookup["memory-irias-map"].first==28 and not b.lookup["title-four-roads"])
b=journal.open(store,10,20);assert(b.lookup["title-four-roads"].first==20 and not b.lookup["memory-irias-map"])
print("PASS: the return to Iria has its own remembered place and day.")
