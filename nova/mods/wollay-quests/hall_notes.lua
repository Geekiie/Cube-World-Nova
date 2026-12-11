local M={}
local titles={"Road watch","Supplies for the hall","The herbalist's order","The survey annex","The missing crew","A household remedy"}
local speakers={"warden","factor","herbalist","mapmaker","messenger","messenger"}
local function slot(kind) return math.min(kind,5) end
local function clean(value)
    return (value or ""):gsub("[|%c]"," ")
end
function M.read(get)
    local out={}
    local raw=get("hall-notes")
    if not raw then return out end
    for line in raw:gmatch("[^\n]+") do
        local state,k,x,y,day,marks,place,words=line:match("^([HSR])|(%d+)|(%-?%d+)|(%-?%d+)|(%d+)|(%d+)|([^|]*)|([^|]*)$")
        k=tonumber(k)
        if state and titles[k] then
            out[#out+1]={state=state,k=k,x=tonumber(x),y=tonumber(y),day=tonumber(day),marks=tonumber(marks),place=place,words=words}
        end
    end
    return out
end
function M.remember(get,set,e)
    local rows=M.read(get)
    local kind=math.tointeger(e.layer)
    if not kind or kind<1 or kind>6 then return rows end
    local vacancy=e.record=="hall-vacant"
    local state=({["hall-heard"]="H",["hall-signed"]="S",["hall-returned"]="R"})[e.record]
    if not state and not vacancy then return rows end
    local progress={H=1,S=2,R=3}
    for _,r in ipairs(rows) do
        local sameSlot=slot(r.k)==(vacancy and kind or slot(kind))
        local sameHall=sameSlot and r.x==e.px and r.y==e.py
        if sameSlot and r.state=="S" and (vacancy or state=="S") and e.day and r.day>e.day then return rows end
        if sameHall and state and (r.day>e.day or r.day==e.day and progress[r.state]>progress[state]) then return rows end
        if sameHall and state=="H" and r.state=="S" then return rows end
    end
    local kept={}
    for _,r in ipairs(rows) do
        local sameSlot=slot(r.k)==(vacancy and kind or slot(kind))
        local sameHall=sameSlot and r.x==e.px and r.y==e.py
        -- A character holds at most one signed order from each kind of desk.
        -- A silent vacancy refresh only reconciles personally signed orders.
        if not (sameSlot and r.state=="S" and (vacancy or state=="S") or sameHall and not vacancy) then
            kept[#kept+1]=r
        end
    end
    if not vacancy then
        kept[#kept+1]={state=state,k=kind,x=e.px,y=e.py,day=e.day,marks=e.marks or 0,place=clean(e.town),words=clean(e.words)}
    end
    table.sort(kept,function(a,b)
        if a.state~=b.state then
            local priority={S=3,H=2,R=1}
            return priority[a.state]>priority[b.state]
        end
        if a.day~=b.day then return a.day>b.day end
        if a.x~=b.x then return a.x<b.x end
        if a.y~=b.y then return a.y<b.y end
        return a.k<b.k
    end)
    local lines={}
    for _,r in ipairs(kept) do
        lines[#lines+1]=table.concat({r.state,r.k,r.x,r.y,r.day,r.marks,r.place,r.words},"|")
    end
    local nextText=table.concat(lines,"\n")
    if nextText~=(get("hall-notes") or "") then set("hall-notes",nextText) end
    return kept
end
-- Hall leaves precede the story archive. Keep the physical page being read
-- when an arriving receipt inserts a newer leaf in front of it.
function M.pageAfter(before,after,page,hasArchive)
    page=math.max(1,page or 1)
    local old=before[page]
    if old then
        for i,r in ipairs(after) do
            if r.k==old.k and r.x==old.x and r.y==old.y then return i,true end
        end
        return math.max(1,math.min(page,#after)),false
    end
    if hasArchive then return #after+math.max(1,page-#before),true end
    return 1,false
end
function M.title(note) return titles[note.k] end
function M.destination(note)
    if note.place~="" then return "Speak with the "..speakers[note.k].." in "..note.place.."." end
    return "Return to the "..speakers[note.k].." at the hall where you found this work."
end
return M
