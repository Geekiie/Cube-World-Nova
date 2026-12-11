package.path=arg[1].."/wollay-quests/?.lua;"..package.path
local guide=require("chronicle")
local data={}
local function store(k,v) if v~=nil then data[k]=v;return true end return data[k] end
local book=guide.open(store,2042,42)
local function observe(event) guide.record(book,event,store,store) end
observe{record="hill-heartbeat",px=2042,py=42,pz=44,day=12}
observe{record="hill-tide-shell",px=2060,py=41,pz=20,hx=2042,hy=42,day=17}
observe{record="hill-tide-shell",px=2230,py=39,pz=23,hx=2210,hy=41,day=18}
observe{record="moonwake-flight",px=6550,py=76,pz=170,layer=3,day=42}
observe{record="moonwake-rest",px=2415,py=111,pz=143,flightday=42,day=58}
book=guide.open(store,2060,41)
local joined=assert(book.lookup["hill-shell-2042-42"])
assert(joined.best==1 and joined.first==17 and joined.z==20)
assert(book.lookup["hill-shell-2210-41"].best==0)
local rest=assert(book.lookup["memory-moonwake-rest"]);assert(rest.first==58 and rest.best==43 and rest.x==2415)
book=guide.open(store,6550,76)
local flight=assert(book.lookup["memory-moonwake-flight"]);assert(flight.first==42 and flight.best==4 and flight.z==170)
print("PASS: a hillside and its gallery across a region edge, a different gallery, and both dates and places of a Moonwake journey.")
