-- Exercise the packaged book using a disposable traveler's pages.
package.path=assert(arg[1]).."/wollay-quests/?.lua;"..package.path
local field=require("chronicle")
local leaves={}
local function access(k,v) if v~=nil then leaves[k]=v;return true end return leaves[k] end
local b=field.open(access,10,10)
local function sketch(x,day,key)
    field.sketch(b,{x=x,y=10,z=20,day=day,scope=1,
        facts={{key,key,3,0}}},{},access,access)
end
local function selected() return b.entries[b.entry].key end
sketch(10,1,"season-0")
sketch(14,2,"sky-1")
field.turn(b,-1,false,access)
local marked=selected()
local function catch(x,kind,size)
    field.record(b,{record="catch",species=kind,length=size,px=x,py=10,pz=20,day=4},access,access,true)
end
catch(15,94,25)
assert(selected()==marked and b.lookup["landed-94"].best==25)
catch(2480,95,62)
assert(selected()==marked and not b.lookup["landed-95"])
field.turn(b,1,true,access)
assert(b.lookup["landed-95"].best==62)
field.turn(b,-1,true,access)
assert(selected()==marked)
local done,total,groups=field.progress(b)
local earned,possible=0,0
for _,g in ipairs(groups) do
    assert(g.done>=0 and g.done<=g.total)
    earned,possible=earned+g.done,possible+g.total
end
assert(#groups==8 and earned==done and possible==total and done>0)
local dx={1,1,0,-1,-1,-1,0,1}
local dy={0,1,1,1,0,-1,-1,-1}
for i,word in ipairs({"east","southeast","south","southwest","west","northwest","north","northeast"}) do
    assert(field.returnBearing(500,500,500+dx[i]*10,500+dy[i]*10):match(" "..word.."$"))
end
assert(field.returnBearing(2,3,2,6)=="At the marked spot")
local function page(height)
    local words={}
    field.draw({panel=function() end,caption=function(_,_,_,s) words[#words+1]=s end,
        position=function() return 10,10 end,field_coordinates=function() return 8,12 end},
        {width=680,height=height,game=1,world=1,id=4},b)
    return table.concat(words," ")
end
b.summary=true
local large=page(500)
assert(large:find("documented",1,true) and large:find("Routes",1,true) and large:find("Memories",1,true))
assert(large:find("At the marked spot",1,true) or large:find("blocks west",1,true) or large:find("blocks east",1,true))
local small=page(185)
b.surveyPage=1
assert(small~=page(185))
sketch(2500,5,"place-inn")
assert(selected()=="place-inn")
print("PASS roadbook bookmarks, unseen-region catches, regional totals, eight bearings and compact spreads")
