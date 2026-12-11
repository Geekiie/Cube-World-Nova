local mod=assert(arg[1]).."/wollay-quests"
package.path=mod.."/?.lua;"..package.path
local hall=require("hall_notes")
local memory={}
local function db(k,v) if v~=nil then memory[k]=v end return memory[k] end
local function record(k,x,y,day,state)
 return hall.remember(db,db,{record="hall-"..state,layer=k,px=x,py=y,day=day,marks=3,town="Westwood",words="Off the west road."})
end
local one=record(2,-300,45,8,"signed")
assert(#one==1 and hall.read(db)[1].x==-300)
local two=record(1,100,-18,10,"signed")
local page,same=hall.pageAfter(one,two,1,true)
assert(same and two[page].k==2 and two[page].x==-300)
assert(hall.pageAfter(one,two,3,true)==4)
local returned=record(2,-300,45,11,"returned")
page,same=hall.pageAfter(two,returned,page,true)
assert(same and returned[page].state=="R" and #hall.read(db)==2)
local fewer=record(1,100,-18,12,"vacant")
page,same=hall.pageAfter(two,fewer,1,true)
assert(not same and page==1)
assert(hall.pageAfter({},two,1,false)==1)
print("PASS signed coordinates, archive offsets, returns, rearranged contracts, vanished contracts and first posting")
