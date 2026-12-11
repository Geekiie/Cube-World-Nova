local leaf=require("journal_leaf")
local F=require("ui_frame")
local M={}
local themes={"Prism Quarry","Brass Works","Stillwater Reach","Root Commons","Cinder Exchange","Midnight Vault"}
local actions={
    "kept the hunting road clear",
    "brought supplies to the guild counter",
    "returned with materials from the galleries",
    "brought back a survey of the workings",
    "brought the missing expedition home",
    "delivered medicine to a sick household",
}
local function readable(s)
    if type(s)~="string" then return "" end
    s=s:gsub("[%c|]"," ")
    if utf8.len(s) then return s end
    return (s:gsub(".",function(c) return utf8.char(c:byte()) end))
end
local routes={
    [1]={"Deepway entrance","Take the stairs inside the town tower. The expedition camp is at the foot."},
    [2]={"Mountain hold","Look for the entrance in the mountainside."},
    [3]={"Forest temple","Follow the pin into the forest and look for the temple."},
    [4]={"Lake grotto","Search the marked lake for the grotto."},
    [5]={"Ruined stair","The old stone ruins have a way underground."},
    [6]={"Canyon tomb","Descend into the marked canyon to find the tomb."},
    [7]={"Valley barrow","The barrow lies on the valley floor."},
    [8]={"Crater vault","Follow the crater down to the vault."},
    [9]={"Cave entrance","Look for a way underground at the marked cave."},
    [11]={"Rock hold","The entrance is cut into a large rock."},
    [12]={"Hollow tree","Search beneath the roots of the marked tree."},
    [13]={"Mountain peak","The hold stands on the high ground."},
    [14]={"Castle","Look for the entrance in the outer wall."},
    [15]={"Island keep","Reach the marked island and look for its keep."},
}
local castles={"Castle","Ruins","Catacombs","Palace","Temple","Pyramid"}
local directions={"east","southeast","south","southwest","west","northwest","north","northeast"}
function M.open(e)
    if e.record=="survey-route" then
        local site=routes[math.tointeger(e.marks)]
        if not site or not e.route_x or not e.route_y or not e.px or not e.py then return end
        local dx,dy=e.route_x-e.px,e.route_y-e.py
        local dist=math.sqrt(dx*dx+dy*dy)
        local bearing=directions[math.floor(math.atan(dy,dx)/(math.pi/4)+.5)%8+1]
        local name=site[1]
        if e.marks==14 then name=castles[(e.layer or 0)+1] or name end
        return {atlas=true,title=name,description=e.marks==14 and "Follow the survey pin to the entrance." or site[2],
                distance=math.floor(dist+.5),bearing=bearing,dx=dx,dy=dy,total=e.total or 0,x=e.px,y=e.py,z=e.pz}
    end
    local number,total,marks=math.tointeger(e.layer),math.tointeger(e.total),math.tointeger(e.marks)
    local day=math.tointeger(e.day)
    local district=math.tointeger(e.district)
    if not district or district<0 then return end
    if not number or not total or number<0 or number>total or not marks or marks<0 or not day or day<0 then return end
    local kind=marks&7
    if number>0 and not actions[kind] then return end
    local signer=readable(e.words)
    if signer=="" then signer="An unsigned hand" end
    return {number=number,total=total,district=district,kind=kind,theme=(marks>>3)&7,floor=(marks>>6)&15,
            dispatch=e.record=="guild-raven-fold",services=(marks>>10)&63,day=day,signer=signer,town=readable(e.town),x=e.px,y=e.py,z=e.pz}
end
function M.entry(r)
    if r.number==0 then return end
    local words=r.signer.." "..actions[r.kind]
    if r.town~="" then words=words.." for the hall at "..r.town end
    words=words.."."
    if r.floor>0 then
        words=words.." The route is marked "..(themes[r.theme] or "the lower passages")..", floor "..r.floor.."."
    end
    return words
end
-- A single field sheet sizes to the actual lines of ink. The small bearing diagram
-- points from the lectern towards the pin with north at the top, like the world map.
local function bearingDiagram(n,g,x,y,dx,dy)
    local function dot(a,b,size,ink) F.quad(n,g,a,b,size,size,ink) end
    local pen,mark=F.ink.faded,F.ink.rubric
    F.quad(n,g,x,y-19,1,38,pen,.34)
    F.quad(n,g,x-19,y,38,1,pen,.34)
    F.centered(n,g,x,y-22,"N",9,pen,false)
    local length=math.sqrt(dx*dx+dy*dy)
    if length>0 then
        local ux,uy=dx/length,dy/length
        for t=4,17,3 do dot(x+math.floor(ux*t),y+math.floor(uy*t),2,mark) end
        dot(x+math.floor(ux*19)-2,y+math.floor(uy*19)-2,5,mark)
    end
    dot(x-2,y-2,5,pen)
end
local function rows(n,g,text,size,width)
    local out,line={},""
    for word in text:gmatch("%S+") do
        local nextLine=line=="" and word or line.." "..word
        if line~="" and F.measure(n,g,nextLine,size)>width then
            out[#out+1]=line
            line=word
        else line=nextLine end
        if F.measure(n,g,line,size)>width then
            local run=""
            for _,cp in utf8.codes(line) do
                local chr=utf8.char(cp)
                if run~="" and F.measure(n,g,run..chr,size)>width then out[#out+1]=run;run="" end
                run=run..chr
            end
            line=run
        end
    end
    if line~="" then out[#out+1]=line end
    return out
end
function M.draw(n,e,r)
    local w=math.min(464,e.width-20)
    if w<165 or e.height<114 then return end
    local size=w>=370 and 12 or 10
    local pad=w>=370 and 18 or 12
    local col=w-2*pad
    local _,binding=nova.binding("interact")
    local key=binding or "Interact"
    local atlas=r.atlas
    local signed=not atlas and r.number>0
    local heading=atlas and "Guild trail atlas" or (r.dispatch and "Raven dispatch" or "Expedition returns")
    local title=atlas and r.title or (signed and "Return from "..(r.town~="" and r.town or "the expedition") or "No returns recorded")
    local detail=atlas and (r.distance.." blocks "..r.bearing.." of this hall") or (signed and ("Day "..(r.day+1)) or "")
    local body=atlas and r.description or (signed and M.entry(r) or "Use the guild trail atlas to copy a local route.")
    local hints=atlas and (r.total>0 and "Shift+"..key.."  Signed returns     Esc  Close" or "Esc  Close")
        or (not r.dispatch and r.total>1 and "Shift+"..key.."  Previous return     Esc  Close" or "Esc  Close")
    local showRose=atlas and col>=260
    local bodyRows=rows(n,e.game,body,size,col)
    local titleRows=rows(n,e.game,title,size+2,col-(showRose and 64 or 0))
    local detailRows=rows(n,e.game,detail,size,col-(showRose and 64 or 0))
    local hintRows=rows(n,e.game,hints,size-1,col)
    local leadHeight=math.max(showRose and 56 or 0,#titleRows*(size+5)+#detailRows*(size+3))
    local step=size+4
    local fixed=pad*2+21+leadHeight+14+#hintRows*(size+3)+(atlas and 19 or 0)
    local h=math.min(e.height-14,fixed+#bodyRows*step)
    local x,y=math.floor((e.width-w)/2),math.floor((e.height-h)/2)
    leaf.open(n,e.game,x,y,w,h,"sheet")
    local left=x+pad
    local top=y+pad+7
    F.rubric(n,e.game,left,top,heading,size,col)
    local at=top+23
    for _,line in ipairs(titleRows) do F.text(n,e.game,left,at,line,size+2,F.ink.pen,false);at=at+size+5 end
    for _,line in ipairs(detailRows) do F.text(n,e.game,left,at,line,size,F.ink.faded,false);at=at+size+3 end
    if showRose then bearingDiagram(n,e.game,x+w-pad-25,top+46,r.dx,r.dy) end
    at=top+23+leadHeight+3
    local foot=y+h-pad-(#hintRows-1)*(size+3)
    local status=foot-(atlas and 19 or 0)
    local room=math.max(0,math.min(#bodyRows,1+math.floor((status-16-at)/step)))
    r.maxScroll=math.max(0,#bodyRows-room)
    r.scroll=math.min(r.scroll or 0,r.maxScroll)
    for i=1,room do F.text(n,e.game,left,at,bodyRows[r.scroll+i],size,F.ink.pen,false);at=at+step end
    if atlas then F.text(n,e.game,left,status,"Marked on your map",size,F.ink.rubric,false) end
    for i,line in ipairs(hintRows) do F.text(n,e.game,left,foot+(i-1)*(size+3),line,size-1,F.ink.faded,false) end
end
return M
