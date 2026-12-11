package.path=arg[1].."/wollay-quests/?.lua;"..package.path
local ui=require("quest_ui")
local q={key="5:3:5",stage=4,id=89}
local p={book={records={[q.key]={k=5,stage=4}}},hold=q.key,nodes={{3,5,5,2,1,0,0,0,89,true}}}
assert(ui.stillCarrying(p,q));p.nodes[1][9]=88;assert(not ui.stillCarrying(p,q));p.nodes[1][9]=89
p.nodes[1][5]=8;assert(not ui.stillCarrying(p,q));p.nodes[1][5]=1;p.book.records[q.key].stage=5;assert(not ui.stillCarrying(p,q))
p.book.records[q.key].stage=4;p.hold=nil;assert(not ui.stillCarrying(p,q))
print("PASS: current passenger, nearby ranger, current chapter and held escort.")
