-- Server-owned beacon control. Time is simulation time in milliseconds.
local Match = {}
Match.__index = Match

local function safeName(value)
    return (value or ""):gsub("[^%w _%-]", ""):sub(1,15)
end
function Match.new(lookup, write, data)
    local self = setmetatable({lookup=lookup, write=write, members={}, rooms={}, ranks={}, dirty=false}, Match)
    for token,name,w,l,d,t in (data or ""):gmatch("(%x+)\t([^\t\n]*)\t(%d+)\t(%d+)\t(%d+)\t(%d+)\n") do
        if #token==32 then self.ranks[token]={name=name,w=tonumber(w),l=tonumber(l),d=tonumber(d),t=tonumber(t)} end
    end
    return self
end
function Match:save()
    if not self.dirty then return end
    local rows={}
    for token,r in pairs(self.ranks) do
        rows[#rows+1]=("%s\t%s\t%d\t%d\t%d\t%d\n"):format(token,r.name,r.w,r.l,r.d,r.t)
    end
    table.sort(rows)
    if self.write(table.concat(rows)) then self.dirty=false end
end
function Match:standings()
    local rows={}
    for _,r in pairs(self.ranks) do rows[#rows+1]=r end
    table.sort(rows,function(a,b)
        if a.w~=b.w then return a.w>b.w end
        if a.l~=b.l then return a.l<b.l end
        if a.t~=b.t then return a.t>b.t end
        return a.name<b.name
    end)
    return rows
end
function Match:join(id,token)
    if self.members[id] then return "Already enlisted." end
    if type(token)~="string" or #token~=32 or not token:match("^%x+$") then return "Invalid character profile." end
    local a=self.lookup(id)
    if not a or not a.kind or a.hp<=0 or math.abs(a.z-a.floor)>3 or math.abs(a.y-a.cy)>3 or
        math.abs(math.abs(a.x-a.cx)-(a.hx-4))>2 then return "Stand on a red or blue entry pad to enlist." end
    local team=a.x<a.cx and 1 or 2
    local key=("%d,%d"):format(a.cx,a.cy)
    local room=self.rooms[key]
    if not room then
        room={key=key,kind=a.kind,cx=a.cx,cy=a.cy,phase="waiting",score={0,0},elapsed=0,absent=0,entries={}}
        self.rooms[key]=room
    end
    local count={0,0}
    for _,m in pairs(self.members) do
        if m.token==token then return "That character is already enlisted." end
        if m.room==room then count[m.team]=count[m.team]+1 end
    end
    if count[1]+count[2]>=8 then return "The venue is full." end
    local previous=room.entries[token]
    if room.phase=="complete" then return "The next round starts shortly." end
    if previous then team=previous.team
    elseif count[team]>count[3-team] then return "Use the other colored pad to balance the teams." end
    local entry=previous or {token=token,name=safeName(a.name),team=team,active=0,control=0}
    room.entries[token]=entry
    self.members[id]={token=token,team=team,room=room,entry=entry,outside=0,inside=true}
    return team==1 and "Joined Red." or "Joined Blue."
end
function Match:leave(id) self.members[id]=nil end
function Match:relation(a,b)
    local p,q=self.members[a],self.members[b]
    if not p and not q then return -1 end
    if not p or not q or p.room~=q.room or not p.inside or not q.inside then return 2 end
    if p.room.phase~="playing" then return 2 end
    return p.team~=q.team and 1 or 0
end
function Match:finish(room,winner)
    if room.phase~="playing" then return end
    room.phase,room.winner,room.elapsed="complete",winner,0
    for token,e in pairs(room.entries) do
        if e.active>=5000 then
            local r=self.ranks[token] or {w=0,l=0,d=0,t=0}
            r.name=e.name
            local stat=winner==0 and "d" or (winner==e.team and "w" or "l")
            r[stat]=r[stat]+1
            r.t=r.t+math.floor(e.control/1000)
            self.ranks[token]=r
        end
    end
    self.dirty=true
    self:save()
end
function Match:tick(ms)
    local occupied={}
    for id,m in pairs(self.members) do
        local a=self.lookup(id)
        if not a then self:leave(id)
        else
            local room=m.room
            local field=occupied[room] or {count={0,0},circle={0,0},holding={}}
            occupied[room]=field
            local inside=a.kind==room.kind and a.cx==room.cx and a.cy==room.cy and
                math.abs(a.x-a.cx)<=a.hx+4 and math.abs(a.y-a.cy)<=a.hy+4 and math.abs(a.z-a.floor)<14
            m.inside=inside
            m.outside=inside and 0 or m.outside+ms
            if m.outside>15000 then self:leave(id)
            elseif inside and a.hp>0 then
                field.count[m.team]=field.count[m.team]+1
                if room.phase=="playing" then m.entry.active=m.entry.active+ms end
                if math.abs(a.x-a.cx)<=3 and math.abs(a.y-a.cy)<=3 and math.abs(a.z-a.floor)<=3 then
                    field.circle[m.team]=field.circle[m.team]+1
                    field.holding[#field.holding+1]=m
                end
            end
        end
    end
    for key,room in pairs(self.rooms) do
        local field=occupied[room]
        if not field then self.rooms[key]=nil
        elseif room.phase=="complete" then
            room.elapsed=room.elapsed+ms
            if room.elapsed>=7500 then
                for id,m in pairs(self.members) do if m.room==room then self:leave(id) end end
                self.rooms[key]=nil
            end
        elseif field.count[1]>0 and field.count[2]>0 then
            room.phase,room.absent="playing",0
            room.elapsed=room.elapsed+ms
            local side=field.circle[1]>0 and field.circle[2]==0 and 1 or
                (field.circle[2]>0 and field.circle[1]==0 and 2 or 0)
            if side~=0 then
                room.score[side]=room.score[side]+ms
                for _,m in ipairs(field.holding) do m.entry.control=m.entry.control+ms end
            end
            local r,b=room.score[1],room.score[2]
            if math.max(r,b)>=30000 or room.elapsed>=180000 then
                self:finish(room,r==b and 0 or (r>b and 1 or 2))
            end
        elseif room.phase=="playing" then
            room.absent=room.absent+ms
            if room.absent>=15000 then
                for id,m in pairs(self.members) do if m.room==room then self:leave(id) end end
                self.rooms[key]=nil
            end
        end
    end
    self:save()
end
return Match
