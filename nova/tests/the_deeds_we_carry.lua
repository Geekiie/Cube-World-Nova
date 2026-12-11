-- Walk every authored site through the actual satchel and saved journal format.
package.path=assert(arg[1]).."/wollay-quests/?.lua;"..package.path
local journal,stories=require("journal"),require("stories")
local book=journal.empty()
local saved
local function store(text) saved=text;return true end
local stages,renown,grand=0,0,0
for k,story in ipairs(stories) do
    local x,y=k*51,k*23
    local key=journal.key(k,x,y)
    assert(journal.discover(book,k,x,y,nil,nil,nil,store))
    local old=book.records[key]
    assert(not journal.discover(book,k,x,y,x+1,y+2,19,function() return false end))
    assert(book.records[key]==old and not old.ax)
    assert(journal.discover(book,k,x,y,x+1,y+2,19,store))
    for stage,step in ipairs(story.steps) do
        local entry=book.records[key]
        assert(story.nodes[step.node] and (not step.to or story.nodes[step.to]))
        assert(not step.take or journal.satchel(entry,story)[step.take])
        assert(journal.advance(entry,stage,8,story))
        assert(not journal.advance(entry,stage,8,story))
        book=journal.restore(journal.encode(book),stories)
        assert(book.records[key].stage==stage+1 and book.records[key].ax==x+1)
        stages=stages+1
    end
    local leader=book.records[key]
    renown=renown+leader.reward
    grand=grand+(story.rarity and 1 or 0)
    assert(not journal.witness(book,key,story,store))
    local guest=journal.empty()
    assert(journal.discover(guest,k,x,y,x+1,y+2,19,store))
    assert(not journal.witness(guest,key,story,function() return false end))
    assert(guest.records[key].stage==1)
    assert(journal.witness(guest,key,story,store))
    guest=journal.restore(saved,stories)
    assert(guest.records[key].stage==#story.steps+1 and guest.records[key].reward==0)
    assert(guest.records[key].ax==x+1 and leader.reward>0)
end
local credited,rare,completed=journal.totals(book,stories)
assert(credited==renown and rare==grand and completed==#stories)
print("PASS "..#stories.." authored stories, "..stages.." journal stages, carried quest items, anchored legacy entries, failed visits, shared witnesses and individual renown")
