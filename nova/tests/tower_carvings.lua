package.path=arg[1].."/wollay-quests/?.lua;"..package.path
local guide=require("chronicle")
local db={}
local function io(k,v) if v~=nil then db[k]=v;return true end return db[k] end
local book=guide.open(io,1200,3300)
for kind=0,5 do
    for line=0,2 do
        local e={record="tower-carving",floor=kind*10+line+1,layer=kind,marks=line,
                 words="A mark in the stone",px=1200,py=3300,pz=80,day=3}
        guide.record(book,e,io,io)
        e.floor=e.floor+50;e.day=9
        guide.record(book,e,io,io)
    end
end
local reopened=guide.open(io,1200,3300)
for kind=0,5 do for line=0,2 do
    local r=assert(reopened.lookup["ascent-carving-"..kind.."-"..line])
    assert(r.first==3 and r.best==kind*10+line+51 and r.x==1200)
end end
local before=db.atlas
guide.record(reopened,{record="tower-carving",floor=10,layer=80,marks=9,words="bad"},io,io)
assert(db.atlas==before)
print("PASS eighteen inscriptions, repeat readings, cold return, first dates and invalid records.")
