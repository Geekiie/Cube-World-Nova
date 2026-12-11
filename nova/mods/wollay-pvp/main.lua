local Match=require("match")
local authority,server,worldKey
local panel,localId,notice,noticeUntil=false,nil,"",0
local clock,poll,broadcast=0,0,0
local peers,opponents,standings,status={},{},{},nil
local function actor(id,search)
    local name,hp,x,y,z,kind,cx,cy,floor,hx,hy,chartX,chartY=nova.arena_actor(id,search)
    if not name then return end
    return {name=name,hp=hp,x=x,y=y,z=z,kind=kind,cx=cx,cy=cy,floor=floor,hx=hx,hy=hy,chartX=chartX,chartY=chartY}
end
local function message(text) notice,noticeUntil=text,clock+5000 end
local function tell(id,body)
    if nova.side=="server" then nova.send(body,id)
    elseif body:sub(1,2)=="N|" then message(body:sub(3)) end
end
local function profile(e)
    local key=("%s-%d-%d"):format((e.name or ""):gsub(".",function(c) return ("%02x"):format(c:byte()) end),e.class,e.race)
    local path=nova.storage.."/entrant-"..key..".profile"
    local input=io.open(path,"rb")
    if input then
        local token=input:read("*a"); input:close()
        if #token==32 and token:match("^%x+$") then return token end
    end
    local hex={}
    for i=1,32 do hex[i]=("%x"):format(math.random(0,15)) end
    local token=table.concat(hex)
    local out=io.open(path,"wb")
    if not out then return end
    local ok=out:write(token);local closed=out:close()
    if ok and closed then return token end
end
local function fetchRanks()
    local rows={}
    for i,r in ipairs(server:standings()) do
        if i>8 then break end
        rows[#rows+1]=("%s\t%d\t%d\t%d\t%d"):format(r.name,r.w,r.l,r.d,r.t)
    end
    return rows
end
local function accept(id,body)
    if not server then return end
    if body=="L" then server:leave(id);tell(id,"N|Left the match.")
    elseif body=="B" then tell(id,"B|"..table.concat(fetchRanks(),"\n"))
    else
        local token=body:match("^J|(%x+)$")
        if token then tell(id,"N|"..server:join(id,token)) end
    end
end
local function stateFor(m)
    if not m then return "" end
    local r=m.room
    return ("%s  %s  |  Red %ds  Blue %ds%s"):format(m.team==1 and "Red" or "Blue",
        r.phase,math.floor(r.score[1]/1000),math.floor(r.score[2]/1000),
        r.winner==0 and "  Draw" or (r.winner and (r.winner==1 and "  Red wins" or "  Blue wins") or ""))
end
nova.on("combat.team_relation",function(e)
    if authority and server then return server:relation(e.first,e.second) end
    local a,b=opponents[e.first],opponents[e.second]
    if not a and not b then return -1 end
    if not a or not b or a.room~=b.room then return 2 end
    if not a.active or not b.active then return 2 end
    return a.side~=b.side and 1 or 0
end)
nova.on("net.message",function(e)
    if nova.side=="server" then
        if e.peer>0 then accept(e.peer,e.payload) end
    elseif e.peer==0 then
        local tag,body=e.payload:match("^(%u)|(.*)$")
        if tag=="N" then message(body)
        elseif tag=="B" then
            standings={}
            for line in body:gmatch("[^\n]+") do standings[#standings+1]=line end
        elseif tag=="S" then status=body~="" and body or nil
        elseif tag=="T" then
            local nextRoster={}
            for id,cx,cy,side,active in body:gmatch("(%d+):(%d+):(%d+):([12]):([01]);") do
                nextRoster[tonumber(id)]={room=cx..","..cy,side=tonumber(side),active=active=="1"}
            end
            opponents=nextRoster
        end
    end
end)
nova.on("creature.tick",function(e)
    if e.hostility~=nova.ids.HostilityPlayer then return end
    if e.local_player==1 then localId=e.id end
    if nova.side=="server" then peers[e.id]=true end
end)
nova.on("world.tick",function(e)
    local newKey=e.seed.."/"..tostring(e.world).."/"..(e.world_name or "").."/"..e.remote
    if newKey~=worldKey then
        worldKey=newKey; authority=e.remote==0
        panel,localId,status,noticeUntil=false,nil,nil,0
        peers,opponents,standings={},{},{}
        server=authority and Match.new(actor,nova.arena_standings,nova.arena_standings()) or nil
        clock,poll,broadcast=0,0,0
    end
    clock=clock+e.value; poll=poll+e.value; broadcast=broadcast+e.value
    if server and poll>=200 then
        server:tick(poll);poll=0
    end
    if server and broadcast>=500 then
        broadcast=0
        if nova.side=="server" then
            local parts={}
            for id,m in pairs(server.members) do
                parts[#parts+1]=("%d:%d:%d:%d:%d;"):format(id,m.room.cx,m.room.cy,m.team,(m.room.phase=="playing" and m.inside) and 1 or 0)
            end
            table.sort(parts)
            local roster="T|"..table.concat(parts)
            for id in pairs(peers) do
                if actor(id) then nova.send(roster,id);nova.send("S|"..stateFor(server.members[id]),id)
                else peers[id]=nil end
            end
        else
            status=localId and stateFor(server.members[localId]) or nil
            if status=="" then status=nil end
            if panel then standings=fetchRanks() end
        end
    end
end)
if nova.side=="client" then
    nova.on("input.key",function(e)
        if not e.id then return end
        if e.key==0x76 then
            panel=not panel
            if panel then
                if authority and server then standings=fetchRanks() else nova.send("B",0) end
            end
            return 1
        elseif e.key==0x77 and (panel or status) then
            local body
            if status then body="L"
            else
                local token=profile(e)
                if not token then message("Could not save your character's match profile."); return 1 end
                body="J|"..token
            end
            if authority then accept(e.id,body) else nova.send(body,0) end
            return 1
        end
    end)
    nova.on("ui.draw",function(e)
        if not e.id or not (panel or status) then return end
        local a=actor(e.id,panel)
        if not a then return end
        local y=math.max(90,math.floor(e.height*0.32))
        local x=24
        local function line(s,size) nova.text(x,y,s,size or 11);y=y+18 end
        if status then line("Beacon Control    "..status) end
        if panel then
            line("Beacon Control    F7 close",15)
            if a.kind then
                local field=a.kind==1 and "Arena" or "Battleground"
                if a.chartX and a.chartY then
                    field=("%s    X %d / Y %d"):format(field,a.chartX,a.chartY)
                end
                line(("%s    offset %+d / %+d blocks"):format(field,a.cx-a.x,a.cy-a.y))
                line("F8 on a colored pad joins its team. F8 during a match leaves.")
                line("Hold the gold square alone for your team. First to 30 seconds wins.")
            else line("Explore open country to discover an arena or battleground.") end
            line("Server standings    wins / losses / draws / beacon seconds")
            for i,row in ipairs(standings) do line(i..".  "..row:gsub("\t","    ")) end
            if #standings==0 then line("No completed rounds yet.") end
        end
        if clock<noticeUntil then line(notice) end
    end)
end
