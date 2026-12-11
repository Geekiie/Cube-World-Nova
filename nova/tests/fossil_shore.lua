package.path=arg[1].."/wollay-quests/?.lua;"..package.path
local book=require("chronicle")
local store={}
local function access(k,v) if v~=nil then store[k]=v;return true end return store[k] end
local b=book.open(access,5000,3000)
local trails={{"broad-stride","Broad three-toed prints","Three deep toe marks"},{"little-stride","The smaller trackway","Little three-toed tracks"},
    {"ripple-bed","Ripples in the siltstone","Low ridges run"}}
local function sketch(key,name,day)
    book.sketch(b,{x=5000+day,y=3000,z=8,day=day,facts={{"fossil-"..key,name,3,0}}},{},access,access)
end
local function read()
    local labels,points={},{}
    book.draw({panel=function(_,x,y,w,h,r,g,blue,a) if a==.92 then points[#points+1]=("%s,%s"):format(x,y) end end,
        caption=function(_,x,y,text) labels[#labels+1]=text end},{game=1,width=1024,height=580},b)
    return table.concat(labels," "),table.concat(points," ")
end
local drawings={}
for i,trace in ipairs(trails) do
    sketch(trace[1],trace[2],i)
    local words,ink=read()
    assert(words:find(trace[3],1,true) and not words:find("Gallery rubbings",1,true))
    assert(#ink>45 and not drawings[ink]);drawings[ink]=true
end
sketch("shell","Chambered shell",4)
-- 2.2.222: the cave page no longer carries a running tally of rubbings.
local words=read();assert(not words:find("Gallery rubbings",1,true))
book.record(b,{record="wonder",layer=4,px=5005,py=3000,pz=8,day=5},access,access)
b=book.open(access,5000,3000)
for i,trace in ipairs(trails) do
    local leaf=assert(b.lookup["fossil-"..trace[1]])
    assert(leaf.first==i and leaf.x==5000+i)
end
assert(b.lookup["landmark-wonder-4"] and b.lookup["fossil-shell"])
print("PASS three distinct shore drawings, observations and first dates alongside the original landmark page and the cave rubbing.")
