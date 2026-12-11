package.path=arg[1].."/wollay-quests/?.lua;"..package.path
local guide=require("chronicle")
local db={}
local function access(key,value)
    if value~=nil then db[key]=value;return true end
    return db[key]
end
local book=guide.open(access,72,128)
for kind=0,4 do
    guide.record(book,{record="followed-story",layer=kind,words="Merrit",px=72+kind,py=128,pz=60,day=5},access,access)
    guide.record(book,{record="followed-story",layer=kind,words="Merrit",px=72+kind,py=128,pz=60,day=8},access,access)
end
book=guide.open(access,72,128)
local names={"old dungeon","camp","falls","harbor","sky islands"}
for kind=0,4 do
    local r=assert(book.lookup["story-road-"..kind.."-"..(72+kind).."-128"])
    assert(r.first==5 and r.x==72+kind and r.y==128 and r.name:find("Merrit",1,true) and r.name:find(names[kind+1],1,true))
end
local before=db.atlas
guide.record(book,{record="followed-story",layer=7,words="",px=72,py=128,pz=60,day=5},access,access)
assert(before==db.atlas)
print("PASS five town stories, original teller, location, first day and cold return.")
