local n=require(nova.side=="server" and "quest_server" or "quest_client")
local stories=require("stories")
local dialogue=require("site_dialogue")
local journal=require("journal")
local sites=require("sites")
local archive=require("archival_signals")
local reliefHelmet=nova.model("zz-travel-helm.cub")
local groveArt=require("grove_art")
local travelArt=require("travel_art")
local exchange=require("quest_exchange")
local client=nova.side=="client"
local fieldBook=client and require("chronicle")
local bookroom=client and require("regional_register")
local notebook=nova.define_item("wayfarers-chronicle","Adventurer's Chronicle",nova.model("zz-wayfarers-chronicle.cub"))
-- 2.2.17 (the player: "the quest ledger looks sloppy, as well as the chronicle. I dont even think theyre
-- needed since quests are shown in the journal"): the ledger (the journal key) and the Chronicle
-- (its field book, and the notebook item) no longer open. Quest prompts, wayposts, the regional
-- register's reading and every saved page stay as they are; the guild journal (K) carries the work.
local ledgerRetired=true
local models={}
for _,m in ipairs({"tombstone","ghost-gnoll","wraith","runestone","portal-dormant","portal-active","barrel",
    "thorn","chains","lockbox","herbs","sunseal","sword-blue","sword-violet","mech","treant","paladin",
    "angel","preacher","soldier","empress","archdruid","pirate","parachute","angel-wing","buried-lamp"}) do models[m]=nova.model(m..".cub") end

local scene,books,active,cachedFlags={},{},{},{}
local waitingRangers={}
local rendered={book=journal.empty(),flags={},nodes={},models=models,clock=0}
local mode,worldKey,credential,owner,clock,sincePoll,helloAge=nil,nil,nil,nil,0,0,0
local function reset()
    if rendered.escort then nova.escort_choice("close");rendered.escort=nil end
    scene,books,active,cachedFlags={},{},{},{}
    waitingRangers={}
    rendered.book,rendered.flags,rendered.nodes=journal.empty(),{},{}
    rendered.open,rendered.selected,rendered.id,rendered.hold=false,nil,nil,nil
    rendered.spoken,rendered.profile,rendered.waypost=nil,nil,nil
    rendered.sign,rendered.exchange,rendered.readingLine,rendered.lastExchange=nil,nil,nil,nil
    rendered.hallNotes,rendered.retryHallAt=nil,nil
    rendered.annotationAt,rendered.annotations=nil,nil
    rendered.chronicle,rendered.readingField,rendered.realm,rendered.register=nil,false,nil,nil
    rendered.pendingRecords,rendered.retryRecordsAt,rendered.openPageAt=nil,nil,nil
    rendered.guideSession=false
    rendered.earlyHall=nil
    rendered.bookHeld,rendered.unfoldedAt=nil,nil
    rendered.bonds,rendered.bondAt=nil,nil
    credential,owner=nil,nil
    clock,sincePoll,helloAge=0,1000,1000
end
local function key(row) return journal.key(row[3],row[1],row[2]) end
local function bits(w,k)
    if cachedFlags[k]==nil then
        local s=n.checkpoint(w,"site/"..k)
        cachedFlags[k]=s and assert(tonumber(s:match("^1:(%d+)$")),"Invalid saved quest site") or 0
    end
    return cachedFlags[k]
end
-- Dialogue carries the authoritative creature ID. Stage narration lives in the journal.
local function speak(peer, actor, text)
    if client then
        rendered.spoken = {id=actor, text=text, expires=clock+2500}
    else
        nova.send(("V|%d|%s"):format(actor,text),peer)
    end
end
local function sendRecord(p,r)
    if client then rendered.book=p.book;return end
    local msg=("R|%d|%d|%d|%d|%d"):format(r.k,r.x,r.y,r.stage,r.reward)
    if r.ax then msg=msg..("|%d|%d|%d"):format(r.ax,r.ay,r.az) end
    nova.send(msg,p.id)
end
local function flags(w,k,value,saved)
    if bits(w,k)==value then return end
    if not saved then n.checkpoint(w,"site/"..k,"1:"..value) end
    cachedFlags[k]=value
    if client then rendered.flags[k]=value else
        for id,p in pairs(books) do if p.book.records[k] then nova.send("F|"..k.."|"..value,id) end end
    end
end
local function publishFlags(p,k,value)
    if p.sent[k]==value then return end
    p.sent[k]=value
    if client then rendered.flags[k]=value else nova.send("F|"..k.."|"..value,p.id) end
end
local function writer(w,p)
    return function(text) return n.quest_commit(w,p.profile,text) end
end
local function bind(w,id,token)
    if #token~=32 or not token:match("^%x+$") then return end
    local name,level=n.profile(w,id)
    if not name then return end
    token=token:lower()
    local profile="by-seal/"..token
    local old=books[id]
    if old then
        if old.profile==profile then old.level=level end
        return old.profile==profile and old or nil
    end
    -- A resumed session keeps its checkpoints; one live character occupies one profile.
    for other,p in pairs(books) do if p.profile==profile and other~=id then return end end
    if not n.adopt_quest(w,token) then return end
    local book=journal.restore(n.checkpoint(w,"traveler/"..profile),stories)
    local p={book=book,id=id,profile=profile,level=level,timers={},sent={},near={},received=0}
    books[id]=p
    if client then rendered.book=book else nova.send("B|"..token.."|"..rendered.realm,id) end
    return p
end
local function move(w,p,x,y,z)
    n.motion(w,p.id,x,y,z)
    if not client then nova.send(("M|%.4f|%.4f|%.4f"):format(x,y,z),p.id) end
end
local function find(rows,k,node)
    for _,row in ipairs(rows) do if row[4]==node and key(row)==k then return row end end
end
local function complete(w,p,r,step,expect)
    local story=stories[r.k]
    local oldStage,oldReward=r.stage,r.reward
    local k=journal.key(r.k,r.x,r.y)
    local previous=bits(w,k)
    if not journal.advance(r,expect,p.level,story) then return end
    local delivered=(r.k==5 and step.verb=="escort") or (r.k==7 and step.verb=="deliver")
    local bandaged=r.k==5 and step.verb=="escort"
    local archiveEvent=archive.event(r.k,step.node,step.verb,previous)
    local updated=previous|(step.flag or 0)|(archiveEvent==3 and 4 or 0)
    local saved
    if bandaged then saved=n.ranger_bandage(w,k,p.profile,updated,journal.encode(p.book))
    else saved=n.quest_commit(w,p.profile,journal.encode(p.book),k,previous,updated) end
    if not saved then
        r.stage,r.reward=oldStage,oldReward
        cachedFlags[k]=nil
        speak(p.id,p.id,bandaged and "Marda still has the splint ready. Bring him back to the fire." or
            "The journal entry could not be saved. Try again.")
        return false
    end
    if archiveEvent then
        local site=scene[k] or {};scene[k]=site
        site.archivalSounds=site.archivalSounds or {}
        table.insert(site.archivalSounds,{step.node,archiveEvent})
    end
    local firstRestoration=r.k==7 and delivered and previous&2==0
    p.timers[k]=nil
    if updated~=previous then flags(w,k,updated,true) end
    if firstRestoration then
        local rite=scene[k] or {}; scene[k]=rite
        rite.returnedEye=true
    end
    sendRecord(p,r)
    if step.verb=="talk" then
        local speaker=find(n.vicinity(w,p.id,8),k,step.node)
        if speaker and speaker[10] then
            local words=step.words
            if r.k==5 and bits(w,k)&1~=0 then words="The knot's cut. Lend me a shoulder. Marda keeps her fire beyond the bend." end
            speak(p.id,speaker[9],words)
        end
    elseif step.verb=="examine" then
        -- A deliberate reading belongs to the examining traveler, never to the stone.
        speak(p.id,p.id,step.words)
    end
    return true
end
local function sendExchange(p,q,cancel)
    if client then
        if rendered.id~=p.id then return end
        exchange.receive(rendered,{key=q.key,stage=q.stage,serial=q.serial,turn=q.turn,first=q.first,second=q.second},cancel)
    else
        local token=p.profile:sub(9)
        nova.send(("E|%s|%s|%d|%d|%d|%d|%d"):format(token,q.key,q.stage,q.serial,cancel and 0 or q.turn,q.first,q.second),p.id)
    end
end
local function heardLine(w,p,k,stage,ticket,turn)
    exchange.receipt(p,k,stage,ticket,turn,clock,function(q)
        local r=p.book.records[k]
        local step=stories[r.k].steps[r.stage]
        local nearby=n.vicinity(w,p.id,12)
        local a,b=find(nearby,k,step.node),find(nearby,k,step.second)
        return a and b and a[9]==q.first and b[9]==q.second and a[10] and b[10] and
            n.listen_pair(w,p.id,q.first,q.second)
    end,function(q,cancel) sendExchange(p,q,cancel) end,function(r)
        complete(w,p,r,stories[r.k].steps[r.stage],r.stage)
    end)
end
local function putDown(w,p,throw,healer,ending,separated)
    local held=p.held
    if not held then return false end
    local placed=not separated and n.ranger_release(w,p.id,held.id,throw,healer)
    if not placed and ending and not n.ranger_recover(w,held.id) then waitingRangers[held.id]=held.key end
    if not placed and not ending then
        speak(p.id,held.id,"I need some clear ground. A step to one side should do.")
        return false
    end
    active[held.id]=nil
    p.held=nil
    if client then rendered.hold=nil else nova.send("C|0",p.id) end
    return true
end
local function releaseHeld(w,p,key,stage,throw,patient)
    local held=p.held
    local chapter=p.book.records[key]
    if not held or held.key~=key or (patient and patient~=held.id) or not chapter or chapter.k~=5 or chapter.stage~=stage or
       active[held.id]~=p.id or (bits(w,key)&3)~=1 then return end
    local step=stories[5].steps[stage]
    if not step or step.verb~="escort" then return end
    putDown(w,p,throw)
end
local function lift(w,p,row,k)
    if active[row[9]] and active[row[9]]~=p.id then return false end
    if not row[10] then return false end
    if not n.ranger_carry(w,p.id,row[9]) then
        speak(p.id,row[9],"Give me room to get onto your shoulder.");return false
    end
    waitingRangers[row[9]]=nil
    p.held={id=row[9],key=k}; active[row[9]]=p.id
    if client then rendered.hold=k else nova.send("C|"..k,p.id) end
    return true
end
local function act(w,p,k,expected,node)
    local r=p.book.records[k]
    if not r or r.stage~=expected then return end
    local story=stories[r.k]
    local step=story.steps[r.stage]
    local rows=n.vicinity(w,p.id,r.k==2 and 340 or 150)
    local at=find(rows,k,node)
    if not at or at[5]>6 or not at[10] or not at[16] then return end
    local definition=story.nodes[node]
    if not definition or (definition.unlock and bits(w,k)&definition.unlock==0) then return end
    if p.held and (p.held.key~=k or not step or node~=step.node or step.verb~="escort") then
        if node==2 and p.held.key==k then releaseHeld(w,p,k,expected,false) end
        return
    end
    if r.k==3 and node==3 and bits(w,k)&1~=0 and (not step or step.verb~="deliver") then
        if step then
            if not journal.witness(p.book,k,story,writer(w,p)) then return end
            sendRecord(p,p.book.records[k])
        end
        speak(p.id,at[9],"I've walked to the spring and back. Tell Ral the shaking has stopped.")
        return
    end
    if (r.k==5 or r.k==7) and bits(w,k)&2~=0 and step then
        local age=r.k==5 and n.ranger_bandage(w,k) or nil
        local words=dialogue.line(story,#story.steps+1,node,age)
        if (r.k==5 and node~=2 and node~=3) or not words then return end
        -- A traveler can record a shared deed by speaking with its witnesses
        -- or reading the restored shrine. Only the party that did it earns renown.
        if not journal.witness(p.book,k,story,writer(w,p)) then return end
        sendRecord(p,p.book.records[k])
        speak(p.id,definition.prop and p.id or at[9],words)
        return
    end
    if not step or step.node~=node then
        if step and step.verb=="escort" and node==2 and not p.held then lift(w,p,at,k);return end
        if r.k==2 and (node==4 or node==7) and (bits(w,k)&2)~=0 then
            local dest=find(rows,k,node==4 and 7 or 4)
            if dest then
                local x,y,z=n.grove_landing(w,dest[9])
                if x then move(w,p,x,y,z) end
            end
        elseif r.k==2 and node==4 and r.stage<4 then
            local druid=find(rows,k,6)
            if not druid or not druid[10] or druid[5]>12 then druid=find(rows,k,5) end
            if druid and druid[10] and druid[5]<=12 then speak(p.id,druid[9],dialogue.line(story,r.stage,druid[4])) end
        else
            local age=r.k==5 and not step and n.ranger_bandage(w,k) or nil
            local words=dialogue.line(story,r.stage,node,age)
            if words then speak(p.id,definition.prop and p.id or at[9],words) end
        end
        return
    end
    if step.verb=="defeat" or step.verb=="lure" or step.verb=="listen" or step.verb=="channel" then return end
    if not at[10] then return end
    if step.requires and bits(w,k)&step.requires==0 then
        return
    end
    if r.k==4 and step.verb=="recover" then
        local guard=find(rows,k,5)
        if guard and guard[10] and (guard[6]-at[6])^2+(guard[7]-at[7])^2+(guard[8]-at[8])^2<64 then
            if archive.warn(p,k,clock) then speak(p.id,guard[9],"Hands off the lashings! Those bales stay aboard.") end
            return
        end
    end
    if step.verb=="craft" then
        if not journal.satchel(r,story)[step.take] then return end
        if not p.timers[k] then
            p.timers[k]=0
        end
        return
    end
    local rescued,landing
    if step.verb=="carry" and not lift(w,p,at,k) then return end
    if step.verb=="escort" then
        if not p.held or p.held.key~=k then return end
        rescued=p.held.id
        if not putDown(w,p,false,at[9]) then return end
    elseif step.verb=="travel" then
        local dest=find(rows,k,step.to)
        if not dest then return end
        if r.k==2 then
            local x,y,z=n.grove_landing(w,dest[9])
            if not x then return end
            landing={x,y,z}
        end
        -- In the vault the opened gate and stairs are traversed on foot.
    end
    local spare=r.k==3 and step.verb=="deliver" and bits(w,k)&1~=0
    if not complete(w,p,r,step,expected) then
        if step.verb=="carry" then putDown(w,p,false,nil,true) end
        return
    end
    if landing then move(w,p,table.unpack(landing)) end
    if rescued and r.k==5 then n.ranger_condition(w,rescued,4,0,true) end
    if r.k==3 and step.verb=="deliver" then
        speak(p.id,at[9],spare and "A spare bottle for the next courier. Ral keeps them by the door." or
              "I can feel my fingers again. Let me take the empty bottle back to Ral.")
    elseif r.k==5 and step.verb=="escort" then
        speak(p.id,at[9],"That ankle will take his weight now. Give him room to try.")
    end
end
local function crossedGrove(p,k,gate,x,y,z,clock)
    local dy=y-(gate[14]+1)
    local previous=p.groveApproach
    if math.abs(dy)>9 or math.abs(x-gate[13])>9 then
        p.groveApproach=nil
        return false
    end
    p.groveApproach={key=k,x=x,dy=dy,z=z,time=clock}
    if not previous or previous.key~=k or clock-previous.time>1100 or previous.dy*dy>0 or
       math.abs(dy-previous.dy)<.01 then return false end
    local t=previous.dy/(previous.dy-dy)
    local crossingX=previous.x+(x-previous.x)*t
    local crossingZ=previous.z+(z-previous.z)*t-gate[15]
    return n.grove_step(crossingX-gate[13],crossingZ)
end

local function refresh(w,p,rows,outgoing,dt)
    p.near=rows
    local _,level=n.profile(w,p.id); if level then p.level=level end
    local sections={}
    local conversation
    for _,row in ipairs(rows) do
        local k=key(row);sections[k]=sections[k] or {};sections[k][row[4]]=row
    end
    for k,parts in pairs(sections) do
        local first=parts[1]
        local shared=bits(w,k)
        local far=parts[7]
        local discovered=first and (first[5]<=58 or first[3]==2 and shared&2~=0 and
            ((far and far[5]<=12) or (parts[4] and parts[4][5]<=16)))
        if discovered and journal.discover(p.book,first[3],first[1],first[2],first[13],first[14],first[15],writer(w,p)) then
            sendRecord(p,p.book.records[k])
        end
        local anchor=first or select(2,next(parts))
        if anchor[3]==2 or anchor[3]==6 then
            local site=scene[k] or {};scene[k]=site
            site.strides=site.strides or {}
            local low=anchor[3]==6 and 2 or 9
            local high=anchor[3]==6 and 2 or 10
            for node=low,high do
                local rider=parts[node]
                if rider and rider[10] and rider[5]<=33 then
                    local foot=site.strides[node]
                    local x,y=rider[6],rider[7]
                    if not foot or foot.id~=rider[9] or clock-foot.seen>1100 then
                        site.strides[node]={x=x,y=y,id=rider[9],side=-1,seen=clock}
                    else
                        foot.seen=clock
                        local travel=(x-foot.x)^2+(y-foot.y)^2
                        if travel>=3.6 then
                            if travel<=25 then n.archival_foot(w,outgoing,rider[9],foot.side) end
                            foot.x,foot.y,foot.side=x,y,-foot.side
                        end
                    end
                end
            end
        end
        if anchor[3]==4 and shared&4==0 then
            local record=p.book.records[k]
            if record and record.stage>=5 then shared=shared|4;flags(w,k,shared) end
        end
        publishFlags(p,k,shared)
        local events=scene[k] and scene[k].archivalSounds
        if events then
            for i=#events,1,-1 do
                local event=events[i];local actor=parts[event[1]]
                if actor and actor[10] then
                    n.archival_cue(w,outgoing,actor[9],event[2]);table.remove(events,i)
                end
            end
            if #events==0 then scene[k].archivalSounds=nil end
        end
        -- Both staves channel the same physical aperture. Each loaded site
        -- advances once per authority tick however many travelers watch it.
        if anchor[3]==2 and shared&3==1 then
            local gate,a,b=parts[4],parts[5],parts[6]
            if gate and gate[5]<=22 and gate[10] and a and a[10] and b and b[10] then
                local ritual=scene[k] or {}; scene[k]=ritual
                if ritual.tick~=clock then
                    ritual.tick=clock
                    local before=ritual.channel or 0
                    ritual.channel=math.min(5200,before+dt)
                    local bell=before==0 and 1 or before<2600 and ritual.channel>=2600 and 2 or ritual.channel==5200 and 3 or 0
                    n.grove_pulse(w,outgoing,gate[9],a[9],b[9],ritual.channel/5200,bell)
                    if ritual.channel==5200 then shared=shared|2; flags(w,k,shared) end
                end
            end
        end
        -- Once awakened, the wraith's touch endangers every nearby traveler.
        -- Movement is simulated once per tick even if several heroes lead it.
        local ghost=anchor[3]==1 and parts[6]
        if ghost and ghost[10] and shared&2~=0 and shared&4==0 and parts[5] and parts[5][10] then
            local site=scene[k] or {};scene[k]=site
            if site.moved~=clock then
                site.moved=clock
                if n.advance_wraith(w,ghost[9],parts[5][9],dt) then
                    shared=shared|4;flags(w,k,shared)
                    n.archival_cue(w,outgoing,parts[5][9],2)
                end
            end
            if shared&4==0 and ghost[5]<=6 and n.touch(w,p.id,ghost[9],outgoing) and not client then
                nova.send("D",p.id)
            end
        end
        for i,node in ipairs(stories[anchor[3]].nodes) do
            if node.unlock then
                local visible=(shared&node.unlock)~=0
                if anchor[3]==1 and i==6 and (shared&4)~=0 then visible=false end
                n.toggle(w,anchor[1],anchor[2],anchor[3],i,visible)
            end
        end
        if anchor[3]==7 and (shared&1)~=0 then
            n.open_gate(w,outgoing,anchor[1],anchor[2])
            -- Older completed pilgrimages predate the second, persistent ward state.
            local record=p.book.records[k]
            if shared&2==0 and record and record.reward>0 and record.stage>#stories[7].steps then
                shared=shared|2; flags(w,k,shared)
            end
            local rite=scene[k]
            if rite and rite.returnedEye and parts[4] and parts[4][10] then
                n.lanris_return(w,outgoing,parts[4][9])
                rite.returnedEye=nil
            end
        end
        if anchor[3]==6 and (shared&1)~=0 and parts[7] then
            local state=scene[k] or {};scene[k]=state
            if state.dropTick~=clock then
                state.dropTick=clock
                state.dropTime=(shared&2)~=0 and 6800 or math.min(6800,(state.dropTime or 0)+dt)
                for _,i in ipairs({5,6}) do
                    local soldier=parts[i]
                    if soldier and soldier[10] then
                        local t=math.max(0,math.min(1,(state.dropTime-(i-5)*850)/5900))
                        local landing=parts[7]
                        -- Run to the side of the gondola before descending.
                        local edge=math.min(1,t*4)
                        local glide=math.max(0,(t-0.25)/0.75)
                        local side=landing[14]>=soldier[14] and 1 or -1
                        local lipY=soldier[14]+side*9
                        local x=soldier[13]*(1-glide)+(landing[13]+(i-5)*3)*glide
                        local y=(soldier[14]+(lipY-soldier[14])*edge)*(1-glide)+(landing[14]-3)*glide
                        local z=soldier[15]*(1-glide)+landing[15]*glide+math.sin(glide*math.pi)*3
                        n.motion(w,soldier[9],x,y,z+0.6)
                        n.drop_pose(w,soldier[9],glide>0 and glide<1 and models.parachute or -1,reliefHelmet)
                    end
                end
                if state.dropTime>=6800 and shared&2==0 then flags(w,k,shared|2) end
            end
        end
        local r=p.book.records[k]
        if anchor[3]==5 then
            local patient,healer=parts[2],parts[3]
            local restoring=false
            if r and r.reward>0 and r.stage>#stories[5].steps and shared&2==0 then
                -- Earlier saves already paid this delivery, but only retained the cut-rope bit.
                shared=shared|3;flags(w,k,shared);restoring=true
            end
            if shared&1~=0 then n.toggle(w,anchor[1],anchor[2],5,1,false) end
            if patient and patient[10] then
                local id=patient[9]
                if waitingRangers[id]==k and not active[id] and (shared&2~=0 or n.ranger_recover(w,id)) then
                    waitingRangers[id]=nil
                end
                local condition=shared&2~=0 and 4 or active[patient[9]] and 3 or shared&1~=0 and 2 or 1
                local reference=condition==4 and healer or condition==1 and first
                n.ranger_condition(w,patient[9],condition,reference and reference[9] or 0,restoring)
            end
        end
        local step=r and stories[r.k].steps[r.stage]
        if r and (r.k==5 or r.k==7) and shared&2~=0 then step=nil end
        local gate=anchor[3]==2 and parts[4]
        if gate and gate[10] and gate[5]<=16 and shared&2~=0 then
            -- New arrivals may stream a previously opened site. Apply the shared
            -- threshold to this generation before considering a physical crossing.
            n.open_grove_threshold(w,outgoing,gate[9])
            local x,y,z=n.position(w,p.id)
            if x and crossedGrove(p,k,gate,x,y,z,clock) then
                far=far or find(n.vicinity(w,p.id,340),k,7)
                if far then
                    local tx,ty,tz=n.grove_landing(w,far[9])
                    if tx then
                        local progress=step and step.verb=="travel" and step.node==4
                        if not progress or complete(w,p,r,step,r.stage) then
                            move(w,p,tx,ty,tz)
                            p.groveApproach=nil
                            if progress then step=nil end
                        end
                    end
                end
            end
        end
        if step then
            local dest=parts[step.node]
            if step.verb=="channel" and shared&step.flag~=0 and dest and dest[5]<=14 then
                complete(w,p,r,step,r.stage)
            elseif step.verb=="listen" then
                local partner=parts[step.second]
                if dest and partner and dest[10] and partner[10] and dest[5]<=12 and partner[5]<=12 and
                   n.listen_pair(w,p.id,dest[9],partner[9]) then
                    local range=math.max(dest[5],partner[5])
                    if not conversation or range<conversation.range or (range==conversation.range and k<conversation.key) then
                        conversation={key=k,stage=r.stage,first=dest[9],second=partner[9],lines=step.lines,range=range}
                    end
                end
            elseif (step.verb=="channel" and r.k~=2) or (step.verb=="craft" and p.timers[k]) then
                if dest and dest[10] and dest[5]<=14 then
                    p.timers[k]=(p.timers[k] or 0)+dt
                    if p.timers[k]>=step.ms then complete(w,p,r,step,r.stage) end
                else p.timers[k]=nil end
            elseif step.verb=="defeat" and (shared&(step.flag or 0))~=0 and
                ((dest and dest[5]<12) or (r.k==5 and step.node==1 and parts[2] and parts[2][5]<12)) then
                complete(w,p,r,step,r.stage)
            elseif step.verb=="lure" and shared&4~=0 and dest and dest[5]<10 then
                complete(w,p,r,step,r.stage)
            end
        end
    end
    exchange.offer(p,conversation,clock,function(q,cancel) sendExchange(p,q,cancel) end)
end
nova.on("zone.generate",function(e)
    sites.generate(n,e,stories)
end)
local function applyAppearance(e)
    local kind,i,x,y=n.actor(e.creature)
    if not kind then return end
    local node=stories[kind].nodes[i]
    local k=journal.key(kind,x,y)
    local f=cachedFlags[k] or rendered.flags[k] or 0
    if archive.draw(n,e.creature,kind,i,f,node,reliefHelmet) then return end
    if groveArt.apply(n,e.creature,kind,i,f) then return end
    if travelArt(n,e.creature,node) then return end
    local model=node.model or node.attire
    if kind==2 and i==4 and (f&2)~=0 then model="portal-active" end
    if kind==7 and i>=4 and i<=6 then
        local votive=i==4 and ((f&2)~=0 and "restored" or "socket") or
            i==5 and ((f&1)~=0 and "open" or "bound") or ((f&2)~=0 and "cradle" or "effigy")
        local name=string.rep("z",102).."-lanris-"..votive..".cub"
        if models[name]==nil then models[name]=nova.model(name,"zz-nova-fieldcraft") or false end
        if models[name] then model=name
        elseif i==5 and (f&1)~=0 then model="portal-active" end
    end
    if model then n.appearance(e.creature,models[model],node.scale or 1,node.prop,node.attire,models["angel-wing"]) end
end
nova.on("creature.spawn",applyAppearance)
local dynamic={["Sun Seal"]=true,["Locked Cargo"]=true,["Signal Relay"]=true,["Rune Portal"]=true,["Sealed Gate"]=true,["Lanris Shrine"]=true,["Buried Effigy"]=true}
nova.on("creature.tick",function(e) if dynamic[e.name] then applyAppearance(e) end end)
nova.on("combat.damage",function(e)
    if e.name=="Fortress Wraith" then
        local kind,i=n.actor(e.creature);if kind==1 and i==6 and e.value>0 then return 0 end
    end
    if e.value>0 then
        local factor=n.quest_hit(e.world,e.attacker,e.creature)
        if factor then return e.value*factor end
    end
end)
nova.on("combat.damage_applied",function(e)
    if e.remote==1 or e.hp>0 or not worldKey then return end
    if e.name~="Rope Trap" and e.name~="Skiff Captain" then return end
    local kind,i,x,y=n.actor(e.creature)
    if not kind then return end
    local k=journal.key(kind,x,y)
    local p=books[e.attacker]
    if not p then
        if kind==5 and i==1 then flags(e.world,k,bits(e.world,k)|1) end
        return
    end
    local r=p.book.records[k]
    local step=r and stories[kind].steps[r.stage]
    if step and step.node==i and step.verb=="defeat" then
        complete(e.world,p,r,step,r.stage)
    else
        -- Players can attack a real guard or restraint before hearing its story.
        -- Save what happened to the site so returning travelers can finish it.
        for _,s in ipairs(stories[kind].steps) do
            if s.node==i and s.verb=="defeat" and s.flag then flags(e.world,k,bits(e.world,k)|s.flag) end
        end
    end
end)
nova.on("net.message",function(e)
    if not client then
        if mode~="authority" or not worldKey or not rendered.realm then return end
        local token=e.payload:match("^H|(%x+)$")
        if token then
            local p=bind(e.world,e.peer,token)
            if p and clock>=p.received then
                p.received=clock+1000
                nova.send("B|"..token.."|"..rendered.realm,e.peer)
                -- Subsequent frames stream the complete journal across a bounded packet queue.
                p.replay={}
                for _,r in pairs(p.book.records) do p.replay[#p.replay+1]=r end
                p.sent={}
            end
            return
        end
        local k,s,a=e.payload:match("^A|(%d+:[%-]?%d+:[%-]?%d+)|(%d+)|(%d+)$")
        local p=books[e.peer]
        if p and k then act(e.world,p,k,tonumber(s),tonumber(a));return end
        local carried,step,toss,patient=e.payload:match("^D|(%d+:[%-]?%d+:[%-]?%d+)|(%d+)|([01])|(%d+)$")
        if p and carried then releaseHeld(e.world,p,carried,tonumber(step),toss=="1",tonumber(patient));return end
        local dropped,stage,thrown=e.payload:match("^D|(%d+:[%-]?%d+:[%-]?%d+)|(%d+)|([01])$")
        if p and dropped then releaseHeld(e.world,p,dropped,tonumber(stage),thrown=="1");return end
        local seal,site,stage,ticket,turn=e.payload:match("^Y|(%x+)|(%d+:[%-]?%d+:[%-]?%d+)|(%d+)|(%d+)|([12])$")
        if p and seal and p.profile=="by-seal/"..seal then
            heardLine(e.world,p,site,tonumber(stage),tonumber(ticket),tonumber(turn))
        end
        return
    end
    if e.remote~=1 or e.peer~=0 or mode~="remote" then return end
    local token,realm=e.payload:match("^B|(%x+)|(%x+)$")
    if token and token==credential and #realm==32 then rendered.bound=true;rendered.realm=realm;return end
    if not rendered.bound then return end
    local seal,site,step,ticket,turn,first,second=e.payload:match("^E|(%x+)|(%d+:[%-]?%d+:[%-]?%d+)|(%d+)|(%d+)|([012])|([%-]?%d+)|([%-]?%d+)$")
    if seal then
        if seal==credential then exchange.receive(rendered,{key=site,stage=tonumber(step),serial=tonumber(ticket),
            turn=tonumber(turn),first=tonumber(first),second=tonumber(second)},turn=="0") end
        return
    end
    local prefix,ax,ay,az=e.payload:match("^(R|%d+|[%-]?%d+|[%-]?%d+|%d+|%d+)|([%-]?%d+)|([%-]?%d+)|([%-]?%d+)$")
    local k,x,y,stage,reward=(prefix or e.payload):match("^R|(%d+)|([%-]?%d+)|([%-]?%d+)|(%d+)|(%d+)$")
    if k then
        k,x,y,stage,reward=tonumber(k),tonumber(x),tonumber(y),tonumber(stage),tonumber(reward)
        if stories[k] and stage>=1 and stage<=#stories[k].steps+1 then
            rendered.book.records[journal.key(k,x,y)]={k=k,x=x,y=y,stage=stage,reward=reward,ax=tonumber(ax),ay=tonumber(ay),az=tonumber(az)}
        end
        return
    end
    local ref,f=e.payload:match("^F|(%d+:[%-]?%d+:[%-]?%d+)|(%d+)$")
    if ref then rendered.flags[ref]=tonumber(f);return end
    local speaker,line=e.payload:match("^V|([%-]?%d+)|(.+)$")
    if speaker and #line<=512 then speak(0,tonumber(speaker),line);return end
    if e.payload:sub(1,2)=="C|" then rendered.hold=e.payload~="C|0" and e.payload:sub(3) or nil;return end
    if not rendered.id then return end
    if e.payload=="D" then n.touch(e.world,rendered.id);return end
    local a,b,c=e.payload:match("^M|([%d.%-]+)|([%d.%-]+)|([%d.%-]+)$")
    if a then n.motion(e.world,rendered.id,tonumber(a),tonumber(b),tonumber(c)) end
end)
nova.on("world.tick",function(e)
    local nextMode=e.remote==1 and "remote" or "authority"
    local name=nextMode=="authority" and n.identity(e.world) or nil
    local keyNow=(name or "").."/"..tostring(e.seed).."/"..tostring(e.world)
    if mode~=nextMode or worldKey~=keyNow then
        reset();mode,worldKey=nextMode,keyNow;rendered.bound=false
    end
    if mode=="authority" and not name then return end
    if mode=="authority" and not rendered.realm then rendered.realm=n.field_realm(e.world) end
    local dt=math.max(0,e.value);clock=clock+dt;sincePoll=sincePoll+dt
    rendered.clock=clock
    if mode=="authority" then
        for _,p in pairs(books) do
            if p.held then
                if not n.ranger_carry(e.world,p.id,p.held.id) then
                    putDown(e.world,p,false,nil,true,true)
                end
            end
            if p.replay then
                for i=1,4 do
                    local r=table.remove(p.replay)
                    if not r then p.replay=nil;break end
                    sendRecord(p,r)
                end
            end
        end
    end
    if sincePoll<220 then return end
    local elapsed=math.min(sincePoll,1000);sincePoll=0
    local live=n.players(e.world)
    if client and rendered.id then
        rendered.nodes=n.vicinity(e.world,rendered.id,240)
        if credential then
            if mode=="authority" then bind(e.world,rendered.id,credential)
            elseif not rendered.bound then
                helloAge=helloAge+elapsed
                if helloAge>=1000 then nova.send("H|"..credential);helloAge=0 end
            end
        end
    end
    if mode=="authority" then
        local present={}
        for _,id in ipairs(live) do
            present[id]=true
            local p=books[id]
            if p then refresh(e.world,p,n.vicinity(e.world,id,175),e.updates,elapsed) end
        end
        for id,p in pairs(books) do if not present[id] then
            if p.held then putDown(e.world,p,false,nil,true) end
            books[id]=nil
        end end
    end
end)
local function heroBonus(e)
    if e.hostility~=nova.ids.HostilityPlayer then return end
    local p=books[e.id]
    local b=p and p.book or (client and rendered.id==e.id and rendered.book)
    if not b then return end
    local points,grand=journal.totals(b,stories)
    -- A small permanent vitality benefit approaches 10% as earned renown increases.
    if points>0 then return e.value*(1+0.10*points/(100+points)) end
end
nova.on("stat.max_hp",heroBonus)
if client then
    local ui=require("quest_ui")
    local function pageAccess(e)
        return function(...) return n.field_store(e.game,rendered.realm,credential,...) end
    end
    local function pageIO(call,...)
        local ok,result=pcall(call,...)
        if ok then return true,result end
        if tostring(result):match("Could not read Chronicle page$") or
           tostring(result):match("Could not save Chronicle page$") then return false end
        error(result,0)
    end
    local function openField(e)
        if not rendered.chronicle and credential and rendered.realm and rendered.id==e.id then
            local x,y=n.position(e.world,e.id)
            if not x then return end
            rendered.chronicle=fieldBook.open(pageAccess(e),x,y)
        end
    end
    local function fieldPage(e)
        if rendered.chronicle then return true end
        if clock<(rendered.openPageAt or 0) then return false end
        if pageIO(openField,e) then return rendered.chronicle~=nil end
        rendered.openPageAt=clock+1000
        return false
    end
    local hallNotes=require("hall_notes")
    local function applyRecord(e,receipt)
        if receipt.record:match("^hall%-") then
            local access=pageAccess(e)
            local reading=rendered.open and not rendered.readingField
            local old=reading and (rendered.hallNotes or hallNotes.read(access))
            rendered.hallNotes=hallNotes.remember(access,access,receipt)
            if reading then
                local archive=not rendered.guideSession and rendered.book and next(rendered.book.records or {})~=nil
                local page,kept=hallNotes.pageAfter(old,rendered.hallNotes,rendered.page,archive)
                rendered.page=page
                if not kept then rendered.historyOffset=0 end
            end
            return true
        end
        openField(e)
        if not rendered.chronicle then return false end
        local access=pageAccess(e)
        fieldBook.record(rendered.chronicle,receipt,access,access,rendered.open and rendered.readingField)
        return true
    end
    local function tryRecord(e,receipt)
        local ok,result=pageIO(applyRecord,e,receipt)
        if not ok then rendered.retryRecordsAt=clock+1000 end
        return ok and result
    end
    nova.on("journal.record",function(e)
        if type(e.record)=="string" and e.record:sub(1,12)=="field-guide-" then
            if e.local_player~=1 or e.id~=rendered.id then return 0 end
            if e.record=="field-guide-close" then
                if rendered.guideSession then
                    rendered.open,rendered.guideSession=false,false
                end
                return 1
            end
            if not credential or not rendered.realm or (mode=="remote" and not rendered.bound) then return 0 end
            if e.record=="field-guide-available" then return 1 end
            if e.record=="field-guide-visible" then return rendered.guideSession and rendered.open and 1 or 0 end
            if e.record=="field-guide-previous" or e.record=="field-guide-next" then
                if not rendered.guideSession or not rendered.open then return 0 end
                local dir=e.record=="field-guide-previous" and -1 or 1
                local book=rendered.chronicle
                if rendered.readingField and book then
                    if book.draft~=nil then return 1 end
                    if book.summary then book.surveyPage=math.max(0,(book.surveyPage or 0)+dir)
                    else
                        local old=book.entry
                        pageIO(fieldBook.turn,book,dir,false,pageAccess(e))
                        if book.entry~=old then
                            book.turnedAt,book.turnDirection=clock,dir
                            if n.book_pose then n.book_pose(e.game,true,true) end
                        end
                    end
                else
                    rendered.historyOffset=math.max(0,(rendered.historyOffset or 0)+dir)
                end
                return 1
            end
            if e.record~="field-guide-open" then return 0 end
            if not fieldPage(e) then return 0 end
            n.stow_for_reading(e.game)
            rendered.register=nil
            rendered.open,rendered.guideSession,rendered.readingField,rendered.showRumors=true,true,true,false
            rendered.rumors=nova.heard_rumors()
            return 1
        end
        if e.record=="bond-origin" then
            if e.local_player~=1 or e.id~=rendered.id or not credential or not rendered.realm or
                (mode=="remote" and not rendered.bound) then return 0 end
            local part=math.tointeger(e.layer)
            if not part or part<0 or part>7 then return 0 end
            local token=part<4 and rendered.realm or credential
            local first=(part%4)*8+1
            if part==7 then rendered.bondAt=nil end
            return tonumber(token:sub(first,first+7),16)+1
        end
        if e.local_player~=1 then return end
        if e.record:match("^hall%-") and (e.id~=rendered.id or not credential or rendered.epoch~=n.character_epoch(e.game)) then
            local epoch=n.character_epoch(e.game)
            local early=rendered.earlyHall
            if not early or early.id~=e.id or early.epoch~=epoch then
                early={id=e.id,epoch=epoch}
                rendered.earlyHall=early
            end
            if #early<24 then
                early[#early+1]={record=e.record,layer=e.layer,day=e.day,px=e.px,py=e.py,marks=e.marks,town=e.town,words=e.words}
            end
            return
        end
        if e.id~=rendered.id then return end
        if e.record=="survey-route" or e.record=="regional-register" or e.record=="guild-raven-fold" then
            local page=bookroom.open(e)
            if page then
                if not rendered.register then n.stow_for_reading(e.game) end
                rendered.register,rendered.open,rendered.readingField=page,false,false
            end
            return
        end
        if not credential then return end
        if e.record=="released-fish" or e.record=="crown-road" or e.record=="crown-road-book" or e.record=="iria-homecoming" then
            if not rendered.realm or (mode=="remote" and not rendered.bound) then return 0 end
            return tryRecord(e,e) and 1 or 0
        end
        if e.record=="wonder" or e.record=="deep-place" then
            if not rendered.realm or rendered.epoch~=n.character_epoch(e.game) then return 0 end
            return tryRecord(e,e) and 1 or 0
        end
        if e.record=="catch" and n.shore_sketch then
            e.shore,e.waterName=n.shore_sketch(e.game,e.px,e.py,e.pz)
        end
        if e.record=="shared-unnamed" then
            e.words=n.field_species_name(e.world,e.species)
            if not e.words then return end
        end
        if rendered.realm and not rendered.pendingRecords and tryRecord(e,e) then return end
        local pending=rendered.pendingRecords or {}
        -- Before the handshake, accept only a bounded number of world-less receipts.
        -- Once identified, keep every observation, including a second leaf at the same site.
        if rendered.realm or #pending<24 then
            pending[#pending+1]={record=e.record,px=e.px,py=e.py,pz=e.pz,day=e.day,layer=e.layer,
                marks=e.marks,deepest=e.deepest,landing=e.landing,reached=e.reached,rx=e.rx,ry=e.ry,
                floor=e.floor,abyss=e.abyss,listeners=e.listeners,
                words=e.words,species=e.species,length=e.length,grade=e.grade,shore=e.shore,waterName=e.waterName,town=e.town}
        end
        rendered.pendingRecords=pending
    end)
    -- A page in the process of being saved belongs to its original traveler
    -- and world. This table survives leaving a world while another reader has
    -- the character file open. It contains plain paper facts only.
    local waitingInk={}
    local function inkOwner()
        if rendered.realm and credential then return rendered.realm.."/"..credential end
    end
    local function finishInk(e,work)
        if not fieldPage(e) then return false end
        local book=rendered.chronicle
        local access=pageAccess(e)
        if work.note then
            book.draft,book.draftNote=work.note,work.draftNote
            local ok=pageIO(fieldBook.edit,book,13,nil,work.sample,access,access)
            work.draftNote=book.draftNote
            return ok
        end
        return pageIO(fieldBook.sketch,book,work.sample,work.rumors,access,access)
    end
    local function writeInk(e,work)
        local owner=inkOwner()
        if not owner then return end
        if finishInk(e,work) then
            waitingInk[owner]=nil
            rendered.chronicle.waitingForInk=nil
            if work.register then work.register.copied=true end
        else
            work.retry=clock+1000
            waitingInk[owner]=work
            if rendered.chronicle then rendered.chronicle.waitingForInk=true end
        end
    end
    local function useBook(e)
        if ledgerRetired or e.id~=rendered.id then return end
        n.stow_for_reading(e.game)
        rendered.register=nil
        rendered.open,rendered.readingField,rendered.showRumors=true,true,false
        rendered.rumors=nova.heard_rumors()
        fieldPage(e)
    end
    nova.on("item.use",function(e) if e.item==notebook then useBook(e) end end)
    local posed={["Steel Walker"]=true,Damarin=true,["Grove Rider"]=true,["Canopy Rider"]=true,Drizic=true,["Courier Merin"]=true,["Drifting Barrel"]=true,Thesen=true,["Fortress Wraith"]=true,Tembur=true,Arakkor=true,["Archdruid Kendu"]=true}
    nova.on("animation.pose",function(e)
        if not posed[e.name] then return end
        local kind,i,x,y=n.actor(e.creature)
        if not kind then return end
        local k=journal.key(kind,x,y)
        local shared=cachedFlags[k] or rendered.flags[k] or 0
        if (kind==1 and (i==2 or i==6)) or (kind==2 and i==2) then n.spectral(e.creature) end
        if kind==5 and i==2 then
            local condition=shared&2~=0 and 4 or shared&1==0 and 1 or e.ability==83 and 3 or 2
            local last=scene["ranger/"..k]
            if not last or last.condition~=condition then
                last={condition=condition,salute=condition==4 and last and clock or nil}
                scene["ranger/"..k]=last
            end
            n.quest_pose(e.frame,4+condition,clock,last.salute and clock-last.salute or -1)
        elseif kind==3 and i==3 and shared&1==0 then n.quest_pose(e.frame,9,clock)
        elseif kind==4 and i==1 and shared&1==0 then n.quest_pose(e.frame,1,clock)
        elseif kind==1 and i==6 then
            local spirit=find(rendered.nodes,k,i)
            n.quest_pose(e.frame,4,clock,spirit and spirit[17] or 100)
        elseif kind==1 and i==2 then n.quest_pose(e.frame,2,clock)
        elseif kind==6 and i==2 then n.quest_pose(e.frame,10,clock,e.creature)
        elseif kind==2 and i>=8 and i<=10 then n.quest_pose(e.frame,11,clock,e.creature)
        elseif kind==2 and (i==5 or i==6) and shared&3==1 then n.quest_pose(e.frame,3,clock) end
    end)
    local function drawHud(e)
        if e.hostility~=nova.ids.HostilityPlayer or e.local_player~=1 then return end
        if mode=="authority" and not n.identity(e.world) then return end
        local epoch=n.character_epoch(e.game)
        if rendered.id~=e.id or rendered.epoch~=epoch or not credential then
            rendered.pendingRecords,rendered.retryRecordsAt=nil,nil
            rendered.exchange,rendered.lastExchange=nil,nil
            rendered.bonds,rendered.bondAt=nil,nil
            rendered.id,rendered.profile,rendered.epoch=e.id,e.name,epoch
            local prior=credential
            credential=n.credential(e.game)
            local early=rendered.earlyHall
            if early and credential then
                if early.id==e.id and early.epoch==epoch then rendered.pendingRecords=early end
                rendered.earlyHall=nil
            end
            if mode=="authority" and prior and prior~=credential and books[e.id] then
                if books[e.id].held then putDown(e.world,books[e.id],false,nil,true) end
                books[e.id]=nil
            end
            if rendered.escort then nova.escort_choice("close");rendered.escort=nil end
            rendered.bound=false
            rendered.open,rendered.guideSession=false,false
            rendered.hallNotes,rendered.retryHallAt=nil,nil
            rendered.chronicle,rendered.readingField,rendered.openPageAt,rendered.register=nil,false,nil,nil
            local waiting=waitingInk[inkOwner()]
            if waiting then waiting.retry=0 end
        end
        if credential and rendered.realm and (mode~="remote" or rendered.bound) and
            (not rendered.bondAt or clock>=rendered.bondAt) then
            rendered.bondAt=clock+3000
            rendered.bonds=rendered.bonds or {}
            local access=pageAccess(e)
            for _,receipt in ipairs(n.bond_origins(e.game,rendered.realm,credential) or {}) do
                local id=table.concat({receipt.layer,receipt.px,receipt.py,receipt.pz,receipt.day},"-")
                if not rendered.bonds[id] then
                    -- Recovery may concern another region. Preserve the page the player is reading.
                    local function recover()
                        local leaf=fieldBook.open(access,receipt.px,receipt.py)
                        fieldBook.record(leaf,receipt,access,access)
                        local book=rendered.chronicle
                        if book then
                            local same=not book.region or book.regions[book.region]==leaf.regions[leaf.region]
                            book.regions,book.byRegion=leaf.regions,leaf.byRegion
                            if same then
                                local selected=book.entries[book.entry]
                                book.region,book.entries,book.lookup,book.scope,book.portraits=leaf.region,leaf.entries,leaf.lookup,leaf.scope,leaf.portraits
                                if not selected then book.entry=leaf.entry end
                            end
                        end
                    end
                    if pageIO(recover) then rendered.bonds[id]=true end
                end
            end
        end
        if rendered.pendingRecords and credential and rendered.realm and (mode~="remote" or rendered.bound) and clock>=(rendered.retryRecordsAt or 0) then
            local pending=rendered.pendingRecords
            local applied=0
            for _,receipt in ipairs(pending) do
                if not tryRecord(e,receipt) then break end
                applied=applied+1
            end
            if applied==#pending then
                rendered.pendingRecords,rendered.retryRecordsAt=nil,nil
            elseif applied>0 then
                table.move(pending,applied+1,#pending,1)
                for i=#pending,#pending-applied+1,-1 do pending[i]=nil end
            end
        end
        local work=waitingInk[inkOwner()]
        if work and clock>=work.retry then writeInk(e,work) end
        local held=rendered.open and rendered.readingField and not rendered.register or false
        if held~=rendered.bookHeld then
            if n.book_pose then n.book_pose(e.game,held,false) end
            rendered.unfoldedAt=held and n.book_pose and clock or nil
            rendered.bookHeld=held
        end
        if rendered.register then
            local page=rendered.register
            local x,y,z,_,hp=n.position(e.world,e.id)
            if x and (not hp or hp>0) and (x-page.x)^2+(y-page.y)^2+(z-page.z)^2<=36 and
               not n.map_open(e.game) then
                bookroom.draw(n,e,page)
                return
            end
            rendered.register=nil
        end
        exchange.draw(n,e,rendered,stories,function(q)
            if mode=="remote" then
                nova.send(("Y|%s|%s|%d|%d|%d"):format(credential,q.key,q.stage,q.serial,q.turn))
            elseif books[e.id] then heardLine(e.world,books[e.id],q.key,q.stage,q.serial,q.turn) end
        end)
        if rendered.open and rendered.readingField then
            if rendered.unfoldedAt and clock-rendered.unfoldedAt<380 then return end
            fieldPage(e)
            if rendered.chronicle and clock>=(rendered.retryBankAt or 0) then
                if not pageIO(fieldBook.prepareBank,n,e,rendered.chronicle,pageAccess(e),clock) then
                    rendered.retryBankAt=clock+1500
                end
            end
            fieldBook.draw(n,e,rendered.chronicle)
            if rendered.chronicle and rendered.chronicle.turnedAt then
                require("journal_leaf").turn(n,e,clock-rendered.chronicle.turnedAt,rendered.chronicle.turnDirection)
            end
            return
        end
        if rendered.open and not rendered.hallNotes and credential and rendered.realm and clock>=(rendered.retryHallAt or 0) then
            local ok,notes=pageIO(hallNotes.read,pageAccess(e))
            if ok then rendered.hallNotes=notes else rendered.retryHallAt=clock+1500 end
        end
        ui.draw(n,e,stories,rendered,journal)
        local q=rendered.escort
        if q then
            if not ui.stillCarrying(rendered,q) then nova.escort_choice("close");rendered.escort=nil;return end
            local answer=nova.escort_choice("read",q.id)
            if answer>=0 then
                rendered.escort=nil
                if answer==1 or answer==2 then
                    if e.remote==1 then nova.send(("D|%s|%d|%d|%d"):format(q.key,q.stage,answer-1,q.id))
                    elseif books[e.id] then releaseHeld(e.world,books[e.id],q.key,q.stage,answer==2,q.id) end
                end
            end
        end
    end
    nova.on("ui.draw",function(e)
        n.paper_begin()
        drawHud(e)
        n.paper_end(e.game)
    end)
    nova.on("input.key",function(e)
        if not rendered.id or e.local_player~=1 or e.id~=rendered.id then return end
        local journalKey=nova.binding("journal")
        local interact=nova.binding("interact")
        local page=rendered.register
        if page then
            if e.key==38 or e.key==40 then
                page.scroll=math.max(0,math.min(page.maxScroll or 0,(page.scroll or 0)+(e.key==38 and -1 or 1)))
                return 1
            end
            if e.key==27 then rendered.register=nil;return 1 end
            if e.key==13 then
                if page.number>0 and not page.copied and inkOwner() and not waitingInk[inkOwner()] then
                    local visit=n.field_survey(e.game)
                    if visit then
                        local key=table.concat({"archive-return",page.district,page.number},"-")
                        local text="Day "..(page.day+1)..". "..bookroom.entry(page)
                        local sample={x=page.x,y=page.y,z=page.z,day=visit.day,facts={{key,text,3,page.kind}}}
                        writeInk(e,{sample=sample,register=page})
                    end
                end
                return 1
            end
            if e.key==journalKey then rendered.register=nil
            else return end
        end
        local book=rendered.open and rendered.readingField and rendered.chronicle
        if book and waitingInk[inkOwner()] then
            if e.key==journalKey or e.key==27 then rendered.open=false end
            return 1
        end
        if book and book.draft~=nil then
            if e.key==13 then
                writeInk(e,{note=book.draft,sample=n.field_survey(e.game)})
            else
                local access=pageAccess(e)
                fieldBook.edit(book,e.key,n.note_character(e.key),nil,access,access)
            end
            return 1
        end
        if rendered.guideSession and rendered.open and e.key==nova.binding("quests") then
            rendered.open,rendered.guideSession=false,false
            return 1
        end
        if e.key==journalKey and not ledgerRetired then
            rendered.open=not rendered.open
            rendered.historyOffset=0
            rendered.readingField=false
            rendered.rumorPage=1
            if rendered.open then
                n.stow_for_reading(e.game)
                n.pack_notebook(e.game)
                rendered.rumors=nova.heard_rumors()
                rendered.showRumors=false
                rendered.page=1
            end
            return 1
        end
        if rendered.open and e.key==0x1B then
            rendered.open,rendered.guideSession=false,false
            return 1
        end
        -- Enter belongs to the open book. A traveler can sketch directly
        -- from a rumor or a commission without sending the key to chat.
        if rendered.open and rendered.showRumors and
           (e.key==0x25 or e.key==0x27 or e.key==0x21 or e.key==0x22) then
            local step=(e.key==0x25 or e.key==0x21) and -1 or 1
            rendered.rumorPage=math.max(1,math.min(rendered.rumorPageCount or 1,(rendered.rumorPage or 1)+step))
            return 1
        end
        if rendered.open and e.key==0x0D and not rendered.readingField then
            rendered.readingField=true
            rendered.showRumors=false
        end
        if rendered.open and e.key==0x09 then
            if rendered.guideSession then
                rendered.readingField=not rendered.readingField
                rendered.showRumors=false
                rendered.page=rendered.page or 1
                rendered.historyOffset=0
                return 1
            end
            if rendered.showRumors then rendered.showRumors=false
            elseif rendered.readingField then
                rendered.readingField=false
                rendered.showRumors=#rendered.rumors>0
            else rendered.readingField=true;fieldPage(e) end
            return 1
        end
        if rendered.open and rendered.readingField then
            fieldPage(e)
            local b=rendered.chronicle
            -- 2.2.222 (writing pass): the regional survey's "N% documented" tally (P) read as a checklist and
            -- is retired; the pages themselves are the record. Saved pages are untouched.
            if b and e.key==0x4E then b.draft="";b.summary=false
            elseif b and e.key==0x0D then
                local sample=n.field_survey(e.game)
                if sample and n.shore_sketch then
                    sample.ground,sample.place=n.shore_sketch(e.game,sample.x,sample.y,sample.z)
                end
                local restored
                if sample and sample.seenStory==7 and (sample.seenNode==4 or sample.seenNode==6) then
                    local part=sample.seenNode==4 and "restored" or "cradle"
                    restored=nova.model(string.rep("z",102).."-lanris-"..part..".cub","zz-nova-fieldcraft")
                end
                sample=fieldBook.identify(sample,stories,restored)
                writeInk(e,{sample=sample,rumors=nova.heard_rumors()})
            elseif b and (e.key==0x26 or e.key==0x28) then
                local old=b.entry
                local direction=e.key==0x26 and -1 or 1
                fieldBook.turnTopic(b,direction)
                if b.entry~=old then
                    b.turnedAt,b.turnDirection=clock,direction
                    if n.book_pose then n.book_pose(e.game,true,true) end
                end
            elseif b and (e.key==0x25 or e.key==0x27 or e.key==0x21 or e.key==0x22) then
                local oldRegion,oldEntry=b.region,b.entry
                local direction=(e.key==0x25 or e.key==0x21) and -1 or 1
                pageIO(fieldBook.turn,b,direction,e.key==0x21 or e.key==0x22,pageAccess(e))
                if oldRegion~=b.region or oldEntry~=b.entry then
                    b.turnedAt,b.turnDirection=clock,direction
                    if n.book_pose then n.book_pose(e.game,true,true) end
                end
            end
            return 1
        end
        if rendered.open and (e.key==0x21 or e.key==0x22) then
            rendered.historyOffset=math.max(0,(rendered.historyOffset or 0)+(e.key==0x22 and 1 or -1))
            return 1
        end
        if rendered.open and (e.key==0x25 or e.key==0x26 or e.key==0x27 or e.key==0x28) then
            rendered.page=(rendered.page or 1)+(e.key<=0x26 and -1 or 1);rendered.historyOffset=0;return 1
        end
        if e.key==interact and rendered.prompt and not rendered.open and rendered.prompt.verb=="lower" and
           rendered.hold==rendered.prompt.key and nova.interaction_focus()==rendered.prompt.focus then
            local q=rendered.prompt
            if nova.escort_choice("open",q.id) then rendered.escort={key=q.key,stage=q.stage,id=q.id} end
            return 1
        end
        if e.key==interact and rendered.prompt and not rendered.open and ui.promptFocused(n,e,rendered,rendered.prompt) then
            local q=rendered.prompt
            rendered.emoteUntil,rendered.emoteNode,rendered.emoteVerb=clock+2200,q.id,q.verb
            if e.remote==1 then nova.send(("A|%s|%d|%d"):format(q.key,q.stage,q.node))
            elseif books[e.id] then act(e.world,books[e.id],q.key,q.stage,q.node) end
            return 1
        end
    end)
end
