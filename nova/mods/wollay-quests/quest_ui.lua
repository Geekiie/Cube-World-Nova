local M={}
local dialogue=require("site_dialogue")
local hall=require("hall_notes")
local F=require("ui_frame")
local cyan={0.36,0.90,1}
local gold={1,0.80,0.37}
local white={0.94,0.94,0.88}
local green={0.61,0.93,0.59}
local violet={0.82,0.57,1}
local keyword={}
for _,w in ipairs({"thesen","aurus","kendu","marda","wolfrek","drizic","merin","kel","gaar","zul","cyphera","damarin","moko"}) do keyword[w]=cyan end
for _,w in ipairs({"portal","rune","tombstone","seal","effigy","feverleaf","antidote","lamp","key","relay","wraith","barrel","shrine","thorn","cargo","goods"}) do keyword[w]=violet end
local function markedLine(n,e,x,y,line,size,col)
    local spans={}
    for w in line:gmatch("%S+") do
        local tint=keyword[w:lower():gsub("[^%a]","")] or col
        local prev=spans[#spans]
        if prev and prev[1]==tint then prev[2]=prev[2].." "..w
        else spans[#spans+1]={tint,w} end
    end
    for _,span in ipairs(spans) do
        local color=span[1]
        local width=n.caption(e.game,x,y,span[2],size,color[1],color[2],color[3],true)
        x=x+(width or #span[2]*size*0.6)+size*0.35
    end
end
local function words(n,e,x,y,text,size,col,max)
    local line=""
    for word in text:gmatch("%S+") do
        if #line+#word+1>max and line~="" then
            markedLine(n,e,x,y,line,size,col)
            y=y+size+4;line=""
        end
        line=line=="" and word or line.." "..word
    end
    if line~="" then markedLine(n,e,x,y,line,size,col); y=y+size+4 end
    return y
end
-- The journal's footer: key plates over a faint rule, set on the page's last line.
local function footer(n,e,x,y,w,list)
    F.rule(n,e.game,x,y-16,w,{.66,.52,.33})
    F.hints(n,e.game,x,y,list,11,w,white)
end
local function rumorPages(n,game,reports,lineWidth,rows)
    local pages={{}}
    local function room()
        if #pages[#pages]>=rows then pages[#pages+1]={} end
        return pages[#pages]
    end
    local function write(line)
        local page=room()
        page[#page+1]=line
    end
    for _,report in ipairs(reports) do
        local page=room()
        if #page>0 then
            if #page+1>=rows then pages[#pages+1]={}
            else page[#page+1]="" end
        end
        local line=""
        for word in report:gmatch("%S+") do
            local nextLine=line=="" and word or line.." "..word
            local width=n.ink_width and n.ink_width(game,nextLine,12) or #nextLine*7
            if line~="" and width>lineWidth then write(line);line=word else line=nextLine end
        end
        if line~="" then write(line) end
    end
    return pages
end
function M.promptFocused(n,e,s,q)
    local subject=nova.interaction_focus()
    if subject==q.id then return true end
    return q.verb=="escort" and q.passenger and q.passenger==subject and s.hold==q.key and
        n.ranger_caregiver_target(e.game,q.passenger,q.id)
end

function M.stillCarrying(s,q)
    local record=s.book.records[q.key]
    if s.open or s.hold~=q.key or not record or record.k~=5 or record.stage~=q.stage then return false end
    for _,a in ipairs(s.nodes) do
        if a[3]==5 and a[4]==2 and a[9]==q.id and a[10] and a[5]<=6 and
           ("%d:%d:%d"):format(a[3],a[1],a[2])==q.key then return true end
    end
    return false
end
function M.draw(n,e,stories,s,journal)
    s.prompt,s.signFocused=nil,false
    local _,keyJournal=nova.binding("journal")
    local closest
    local target=nova.interaction_focus()
    local bySite={}
    if n.map_open(e.game) then
        if not s.annotationAt or s.clock-s.annotationAt>=250 then
            s.annotations=n.annotations(e.game);s.annotationAt=s.clock
        end
        for _,pin in ipairs(s.annotations) do
            local x,y=n.project(e.game,pin[1],pin[2],pin[3],true)
            if x and pin[4]~="unknown" then
                if pin[4]=="border" then
                    n.panel(e.game,x-1,y-1,4,4,0,0,0,0.45)
                    n.panel(e.game,x,y,2,2,0.13,0.17,0.18,0.9)
                else
                    -- Street and hall names read over any ground: a dark rim on
                    -- every letter, centred above a small diamond marking the spot.
                    local col=pin[4]=="river" and cyan or pin[4]=="garden" and green or gold
                    for r,half in ipairs({0,1,2,1,0}) do
                        n.panel(e.game,x-half-1,y-3+r,half*2+3,1,0,0,0,0.7)
                    end
                    for r,half in ipairs({0,1,0}) do n.panel(e.game,x-half,y-2+r,half*2+1,1,col[1],col[2],col[3],1) end
                    F.centered(n,e.game,x,y-6,pin[5],11,col,true)
                end
            end
        end
        local east,north=n.map_reference(e.game)
        if east and not s.open then
            local location=("E %d   N %d"):format(east,north)
            local plate=18+math.floor(F.measure(n,e.game,location,12))
            F.plaque(n,e.game,17,e.height-46,plate,24)
            F.text(n,e.game,26,F.baseline(e.height-46,24,12),location,12,white,true)
        end
    end
    for _,a in ipairs(s.nodes) do
        local k=journal.key(a[3],a[1],a[2])
        bySite[k]=bySite[k] or {};bySite[k][a[4]]=a
        local r=s.book.records[k]
        local story=stories[a[3]]
        local current=r and story.steps[r.stage]
        local flag=s.flags[k] or 0
        local witnessed=r and (r.k==5 or r.k==7) and flag&2~=0
        if witnessed then current=nil end
        local visible=not story.nodes[a[4]].unlock or (flag&story.nodes[a[4]].unlock)~=0
        if r and a[5]<=6 and a[10] and a[16] and target==a[9] then
            local usable=current and current.node==a[4] and current.verb~="listen" and current.verb~="channel" and current.verb~="defeat" and current.verb~="lure"
            local alternate=r.k==2 and (a[4]==4 or a[4]==7) and (flag&2)~=0
            local advice=r.k==2 and a[4]==4 and r.stage<4
            local greeting=(not current or current.node~=a[4]) and dialogue.line(story,witnessed and #story.steps+1 or r.stage,a[4])
            local carrying=s.hold==k and a[4]==2
            local pickup=r.k==5 and current and current.verb=="escort" and a[4]==2
            if (usable or alternate or carrying or pickup or greeting or advice) and visible then
                local prop=story.nodes[a[4]].prop
                local verb=usable and current.verb or carrying and "lower" or pickup and "carry" or alternate and "travel" or (advice or prop) and "examine" or "talk"
                local name=witnessed and r.k==7 and a[4]==6 and "empty cradle" or story.nodes[a[4]].name
                closest={key=k,stage=r.stage,node=a[4],id=a[9],verb=verb,name=name}
            end
        end
    end
    -- Give the healer priority over the carried actor directly above the player.
    if s.hold then
        local healer=bySite[s.hold] and bySite[s.hold][3]
        local r=s.book.records[s.hold]
        local patient=bySite[s.hold] and bySite[s.hold][2]
        local atCaregiver=healer and r and healer[10] and healer[16] and healer[5]<=6
        if atCaregiver and (target==healer[9] or (patient and patient[9]==target and
            n.ranger_caregiver_target(e.game,patient[9],healer[9]))) then
            closest={key=s.hold,stage=r.stage,node=3,id=healer[9],passenger=patient and patient[9],
                verb="escort",name="Healer Marda"}
        elseif r and (not target or (closest and closest.verb=="lower")) then
            if patient and patient[10] and patient[5]<=6 then
                closest={key=s.hold,stage=r.stage,node=2,id=patient[9],focus=target,verb="lower",name="Drizic"}
            end
        end
    end
    if not s.open and not n.map_open(e.game) then
        s.prompt=closest
        if closest then
            nova.interaction_hint("Interact")
        elseif s.waypost and s.signPoint and target==nil then
            local point=s.signPoint
            local px,py=n.project(e.game,point[1],point[2],point[3]+1,false)
            if px and math.abs(px-e.width/2)<e.width*.085 and math.abs(py-e.height/2)<e.height*.18 then
                nova.interaction_hint("Interact")
                s.signFocused=true
            end
        end
    end
    if s.spoken then
        if not s.open and s.clock<=s.spoken.expires then nova.speak(s.spoken.id,s.spoken.text,true) end
        s.spoken=nil
    end
    -- A player explicitly reading a post sees the inscription at the timber itself.
    if s.sign and s.clock<s.sign.expires and s.waypost==s.sign.text and s.signPoint and not s.open then
        local x,y=n.project(e.game,s.signPoint[1],s.signPoint[2],s.signPoint[3]+1,false)
        if x then
            F.signboard(n,e.game,x-110,y-50,220,46)
            words(n,e,x-100,y-32,s.sign.text,11,white,29)
        end
    end
    if not s.open then return end
    if s.showRumors and s.rumors and #s.rumors>0 then
        local x,y=15,math.max(15,math.floor(e.height*.16))
        local w,h=math.min(385,e.width-24),math.min(300,e.height-y-14)
        require("journal_leaf").open(n,e.game,x,y,w,h,false)
        F.banner(n,e.game,x+w/2,y-7,"Traveler's notes",14,w-8)
        F.centered(n,e.game,x+w/2,y+36,"Reports and directions",11,cyan)
        F.rule(n,e.game,x+11,y+45,w-22)
        local rows=math.max(1,math.floor((h-93)/16))
        local layout=s.rumorLayout
        if not layout or layout.width~=w or layout.rows~=rows or layout.source~=s.rumors then
            layout={width=w,rows=rows,source=s.rumors,pages=rumorPages(n,e.game,s.rumors,w-26,rows)}
            s.rumorLayout=layout
        end
        local pages=layout.pages
        s.rumorPageCount=#pages
        s.rumorPage=math.min(#pages,math.max(1,s.rumorPage or 1))
        for row,line in ipairs(pages[s.rumorPage]) do
            if line~="" then n.caption(e.game,x+11,y+64+(row-1)*16,line,12,table.unpack(white)) end
        end
        local hints={{"Tab","quests"},{keyJournal,"close"}}
        if #pages>1 then table.insert(hints,1,{"Left/Right",s.rumorPage.."/"..#pages}) end
        footer(n,e,x+11,y+h-14,w-22,hints)
        return
    end
    local records={}
    if not s.guideSession then
        for k,r in pairs(s.book.records) do records[#records+1]={k,r} end
    end
    table.sort(records,function(a,b)
        local da=(bySite[a[1]] and bySite[a[1]][1] or {})[5] or 1e9
        local db=(bySite[b[1]] and bySite[b[1]][1] or {})[5] or 1e9
        if da~=db then return da<db end
        return a[1]<b[1]
    end)
    local archiveCount=#records
    local signed,heard,returned=0,0,0
    for _,note in ipairs(s.hallNotes or {}) do
        if note.state=="S" then signed=signed+1 elseif note.state=="H" then heard=heard+1 else returned=returned+1 end
    end
    local hallCount=signed+heard+returned
    local total=archiveCount+hallCount
    s.page=math.max(1,math.min(s.page or 1,total))
    local x,y=15,math.max(15,math.floor(e.height*.16))
    local w=math.min(330,e.width-24)
    local textWidth=math.max(18,math.floor((w-22)/7.1))
    local h=math.min(415,e.height-y-24)
    require("journal_leaf").open(n,e.game,x,y,w,h,false)
    local renown,hero=journal.totals(s.book,stories)
    F.banner(n,e.game,x+w/2,y-7,s.guideSession and "Hall orders" or "Quest ledger",14,w-8)
    local count=s.page.." / "..math.max(total,1)
    local countWidth=math.floor(F.measure(n,e.game,count,11))
    local standing="Hero level "..(1+hero).."   "..renown.." renown"
    -- 2.2.222 (writing pass): the retired ledger's renown tally stays off the hall orders page.
    if not s.guideSession then F.text(n,e.game,x+9,y+35,F.fit(n,e.game,standing,11,w-30-countWidth),11,white) end
    F.text(n,e.game,x+w-9-countWidth,y+35,count,11,gold)
    F.rule(n,e.game,x+9,y+43,w-18)
    local note=s.hallNotes and s.hallNotes[s.page]
    if note or total==0 then
        local yy=y+59
        local function title(line,ink)
            n.caption(e.game,x+9,yy,line,12,table.unpack(ink))
            yy=yy+20
        end
        if not note or note.state=="H" then
            title("Signed jobs",white)
            title(signed==0 and "None yet" or tostring(signed).." on the guild roll",gold)
            yy=yy+9
            title("Heard in town",white)
        elseif note.state=="R" then title("Returned to the guild",white)
        else title("Signed jobs",white) end
        if note then
            title(hall.title(note),note.state=="R" and green or cyan)
            local source=note.state=="R" and (note.place~="" and note.place or "The guild hall") or hall.destination(note)
            yy=words(n,e,x+9,yy,source,12,white,textWidth)+8
            if yy<y+h-98 and n.position and e.world and e.id then
                local px,py=n.position(e.world,e.id)
                if px and py then
                    local bearing=require("chronicle").returnBearing(px,py,note.x,note.y)
                    local near=(px-note.x)^2+(py-note.y)^2<=70^2
                    local line=near and "Near the town center" or "Town lies "..bearing
                    F.text(n,e.game,x+9,yy,F.fit(n,e.game,line,11,w-18),11,gold)
                    yy=yy+18
                end
            end
            if note.state=="R" then
                words(n,e,x+9,yy,("Entered in the guild roll for %d marks."):format(note.marks),12,green,textWidth)
            elseif yy<y+h-80 then
                local rows=math.max(1,math.floor((y+h-40-yy)/16))
                local cached=s.offerLayout
                if not cached or cached.text~=note.words or cached.width~=w or cached.rows~=rows then
                    cached={text=note.words,width=w,rows=rows,pages=rumorPages(n,e.game,{note.words},w-22,rows)}
                    s.offerLayout=cached
                end
                local layout=cached.pages
                local index=math.max(1,math.min((s.historyOffset or 0)+1,#layout))
                s.historyOffset=index-1
                for j,line in ipairs(layout[index]) do n.caption(e.game,x+9,yy+(j-1)*16,line,12,table.unpack(white)) end
            end
        else title(s.guideSession and "No hall orders yet" or "No leads recorded",gold) end
        footer(n,e,x+9,y+h-14,w-18,total>1 and {{"Arrows","entries"},{"Tab","field guide"},{keyJournal,"close"}} or {{"Tab","field guide"},{keyJournal,"close"}})
        return
    end
    local archivePage=s.page-hallCount
    if #records>1 and e.width>=640 then
        local sideX=x+w+4
        local listW=math.min(225,e.width-sideX-10)
        local first=math.max(1,math.min(archivePage-2,#records-5))
        local last=math.min(#records,first+5)
        -- Entries as a carved list: a sealed slot, the title and a short line
        -- naming who set the work, with the open entry lit in brass.
        local rowH=32
        local cx,cy,cw=F.window(n,e.game,sideX,y,listW,18+(last-first+1)*rowH)
        for i=first,last do
            local entry=records[i][2]
            local label=stories[entry.k]
            local yy=cy+1+(i-first)*rowH
            local done=entry.reward>0
            local rim=done and "green" or label.rarity=="violet" and "violet" or label.rarity=="blue" and "blue" or "white"
            F.row(n,e.game,cx,yy,cw,rowH-2,i==archivePage and "selected" or nil)
            local ix,iy,is=F.slot(n,e.game,cx+4,yy+3,24,rim)
            F.emblem(n,e.game,ix,iy,is,done and "check" or "mark",done and green or label.rarity=="violet" and violet or gold)
            local tx=cx+33
            F.text(n,e.game,tx,yy+13,F.fit(n,e.game,label.title,11,cw-38),11,done and green or white)
            F.text(n,e.game,tx,yy+25,F.fit(n,e.game,done and (label.benefit or label.faction) or label.faction,9,cw-38),9,{.80,.74,.60})
        end
    end
    local selected=records[archivePage]
    if not selected then footer(n,e,x+9,y+h-14,w-18,{{"Tab","field guide"},{keyJournal,"close"}});return end
    local r=selected[2];local story=stories[r.k]
    local col=story.rarity=="violet" and violet or cyan
    F.text(n,e.game,x+9,y+63,F.fit(n,e.game,story.title,15,w-18),15,col)
    F.text(n,e.game,x+9,y+81,F.fit(n,e.game,story.faction,11,w-18),11,gold)
    n.portrait(e.game,s.models[story.art],x+w/2,y+123,0.0045,(s.clock/50)%360)
    local textY=words(n,e,x+9,y+170,story.summary,12,white,textWidth)
    local step=story.steps[r.stage]
    local siteFlags=s.flags[selected[1]] or 0
    if r.reward==0 and (r.k==3 and siteFlags&1~=0 and (not step or step.verb~="deliver")
        or (r.k==5 or r.k==7) and siteFlags&2~=0) then
        local note
        if r.k==3 then
            note=step and "Word from the spring says Merin is walking. Ask the courier how the fever ended." or
                "Merin can walk the spring road again. Another traveler brought the feverleaf from the apothecary."
        elseif r.k==7 then
            note=step and "There is a green light on the shrine. Ask the preachers what changed." or
                "The eye of Lanris burns again. Below the roots an empty bronze stand marks where the effigy rested."
        else
            note=step and "Marda is tending the ranger. Ask them how he fares." or
                "Another party brought Drizic to the splint fire. He is walking the trail again."
        end
        words(n,e,x+9,textY+8,note,13,green,textWidth)
        footer(n,e,x+9,y+h-14,w-18,{{"Arrows","quests"},{"Tab","field guide"},{keyJournal,"close"}})
        return
    end
    if step then textY=words(n,e,x+9,textY+8,step.goal,13,gold,textWidth)
    else textY=words(n,e,x+9,textY+8,story.benefit.." earned. +"..r.reward.." renown.",13,green,textWidth) end
    -- The latest completed stage appears above older history when space is tight.
    local items={}
    for item in pairs(journal.satchel(r,story)) do items[#items+1]=item end
    if #items>0 then
        table.sort(items)
        textY=words(n,e,x+9,textY+5,"Quest satchel: "..table.concat(items,", "),12,green,textWidth)
    end
    s.historyOffset=math.min(s.historyOffset or 0,math.max(0,r.stage-2))
    for i=r.stage-1-s.historyOffset,1,-1 do
        if textY+45>y+h-22 then break end
        textY=words(n,e,x+9,textY+5,story.steps[i].words,11,white,textWidth)
    end
    footer(n,e,x+9,y+h-14,w-18,{{"Arrows","quests"},{"Tab","field guide"},{keyJournal,"close"}})
end
return M
