package.path=arg[1].."/wollay-quests/?.lua;"..package.path
local field=require("chronicle")
local storage={}
local function access(k,v) if v~=nil then storage[k]=v;return true end return storage[k] end
local b=field.open(access,5010,3090)
local names={{"shell","Chambered shell"},{"trilobite","Trilobite shield"},{"crinoid","Crinoid crown"}}
for i,species in ipairs(names) do
    field.sketch(b,{x=5010+i,y=3090,z=-27,day=i,scope=0,
        facts={{"fossil-"..species[1],species[2],3,0}}},{},access,access)
    local labels,inks={},0
    field.draw({panel=function(_,x,y,w,h,r,g,blue,a) if a==.92 then inks=inks+1 end end,
        caption=function(_,x,y,label) labels[#labels+1]=label end},
        {game=1,width=1024,height=580},b)
    local line=table.concat(labels," ")
    -- 2.2.222: the page keeps the drawing and name, without a running "n / 3" tally.
    assert(line:find(species[2],1,true) and not line:find("Gallery rubbings",1,true) and inks>=12)
end
b=field.open(access,5010,3090)
for i,species in ipairs(names) do
    local row=b.lookup["fossil-"..species[1]]
    assert(row and row.first==i and row.x==5010+i)
end
print("PASS three engraved Chronicle plates, coordinates and first sketch dates")
