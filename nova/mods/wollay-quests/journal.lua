local M={}
function M.key(k,x,y) return ("%d:%d:%d"):format(k,x,y) end
function M.empty() return {records={}} end
function M.encode(b)
    local lines={"WQ1"}
    local keys={}
    for key in pairs(b.records) do keys[#keys+1]=key end
    table.sort(keys)
    for _,key in ipairs(keys) do
        local r=b.records[key]
        local line=("%d:%d:%d:%d:%d"):format(r.k,r.x,r.y,r.stage,r.reward)
        if r.ax then line=line..(":%d:%d:%d"):format(r.ax,r.ay,r.az) end
        lines[#lines+1]=line
    end
    return table.concat(lines,"\n")
end
function M.restore(str,stories)
    local b=M.empty()
    if not str then return b end
    assert(str=="WQ1" or str:sub(1,4)=="WQ1\n","Unknown quest journal version")
    for line in str:sub(5):gmatch("[^\n]+") do
        local fields,ax,ay,az=line:match("^(%d+:[%-]?%d+:[%-]?%d+:%d+:%d+):([%-]?%d+):([%-]?%d+):([%-]?%d+)$")
        local k,x,y,stage,reward=(fields or line):match("^(%d+):([%-]?%d+):([%-]?%d+):(%d+):(%d+)$")
        k,x,y,stage,reward=tonumber(k),tonumber(x),tonumber(y),tonumber(stage),tonumber(reward)
        assert(k and stories[k] and x<65536 and y<65536 and stage>=1 and stage<=#stories[k].steps+1 and
            reward<=1000000,"Invalid quest checkpoint")
        local key=M.key(k,x,y)
        assert(not b.records[key],"Duplicate quest checkpoint")
        b.records[key]={k=k,x=x,y=y,stage=stage,reward=reward,ax=tonumber(ax),ay=tonumber(ay),az=tonumber(az)}
    end
    return b
end
function M.totals(book,stories)
    local renown,grand,count=0,0,0
    for _,r in pairs(book.records) do
        if r.stage>#stories[r.k].steps and r.reward>0 then
            renown=renown+r.reward
            grand=grand+(stories[r.k].rarity and 1 or 0)
            count=count+1
        end
    end
    return renown,grand,count
end
-- Serialize the proposed entry without changing the traveler's current book.
local function keep(book,key,entry,save)
    if save then
        local records={}
        for k,v in pairs(book.records) do records[k]=v end
        records[key]=entry
        if not save(M.encode({records=records})) then return false end
    end
    book.records[key]=entry
    return true
end
function M.discover(book,k,x,y,ax,ay,az,save)
    local key=M.key(k,x,y)
    local old=book.records[key]
    if old and (old.ax or not ax) then return false end
    local entry={k=k,x=x,y=y,stage=old and old.stage or 1,reward=old and old.reward or 0}
    if ax then entry.ax,entry.ay,entry.az=math.floor(ax),math.floor(ay),math.floor(az) end
    return keep(book,key,entry,save)
end
function M.witness(book,key,story,save)
    local old=book.records[key]
    if not old or old.stage>#story.steps then return false end
    local entry={}
    for k,v in pairs(old) do entry[k]=v end
    entry.stage,entry.reward=#story.steps+1,0
    return keep(book,key,entry,save)
end
-- These quest items are personal and can only be collected, crafted and
-- handed in at their specified stage. Replay the journal to restore the satchel.
function M.satchel(r,story)
    local items={}
    for i=1,r.stage-1 do
        local step=story.steps[i]
        if step.take then items[step.take]=nil end
        if step.give then items[step.give]=1 end
    end
    return items
end
function M.advance(r,expected,level,story)
    if r.stage~=expected or not story.steps[expected] then return false end
    local take=story.steps[expected].take
    if take and not M.satchel(r,story)[take] then return false end
    r.stage=r.stage+1
    if r.stage==#story.steps+1 then r.reward=math.min(1000000,10+math.max(1,math.floor(level))*(story.rarity and 4 or 2)) end
    return true
end
return M
