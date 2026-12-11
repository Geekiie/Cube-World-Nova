-- A regional leaf contains only the places the owner marked in that region.
local M={}
local inks={
    [0]={.32,.41,.25}, -- trail
    [1]={.43,.29,.17}, -- road
    [2]={.17,.39,.50}, -- water
    [3]={.34,.30,.40}, -- underground
    [4]={.55,.38,.14}, -- safe crossing (ford or bridge)
}
local umber={.44,.34,.23}
local faded={.65,.56,.40}
local surfaceInk={r={.71,.60,.42},b={.69,.60,.49},w={.68,.75,.71}}

function M.survey(entries)
    local survey={routes={},places={},grounds={}}
    for _,mark in ipairs(entries) do
        local kind=tonumber(mark.key:match("^path%-(%d+)%-"))
        local points
        if inks[kind] then points=survey.routes
        elseif mark.key:match("^place%-") or mark.key:match("^landmark%-") then points=survey.places end
        if points then
            points[#points+1]={x=mark.x,y=mark.y,z=mark.z,kind=kind}
            survey.west=math.min(survey.west or mark.x,mark.x)
            survey.east=math.max(survey.east or mark.x,mark.x)
            survey.north=math.min(survey.north or mark.y,mark.y)
            survey.south=math.max(survey.south or mark.y,mark.y)
        end
        for _,g in ipairs(mark.grounds or {}) do
            local ground={x=g.x,y=g.y,z=g.z,name=g.name,strokes={}}
            survey.grounds[#survey.grounds+1]=ground
            for row=0,16 do
                local col=0
                while col<=16 do
                    local material=g.grid:sub(row*17+col+1,row*17+col+1)
                    local last=col
                    while last<16 and g.grid:sub(row*17+last+2,row*17+last+2)==material do last=last+1 end
                    if surfaceInk[material] then
                        ground.strokes[#ground.strokes+1]={
                            x0=g.x+(col-8)*3-1.5,x1=g.x+(last-8)*3+1.5,
                            y=g.y+(8-row)*3,ink=surfaceInk[material]}
                    end
                    col=last+1
                end
            end
        end
    end
    return survey
end

-- Use a familiar scale, and fit the pen marks before choosing the origin.
function M.window(survey,entry,rx,ry)
    local x0,x1,y0,y1=entry.x,entry.x,entry.y,entry.y
    local study=entry.stages
    if not study then
        for _,g in ipairs(survey.grounds) do
            if math.abs(g.x-entry.x)<=32 and math.abs(g.y-entry.y)<=32 and math.abs(g.z-entry.z)<=14 then study=true;break end
        end
    end
    if not study then
        for _,marks in ipairs({survey.routes,survey.places}) do
            for _,mark in ipairs(marks) do
                if math.abs(mark.z-entry.z)<=20 then
                    x0,x1=math.min(x0,mark.x),math.max(x1,mark.x)
                    y0,y1=math.min(y0,mark.y),math.max(y1,mark.y)
                end
            end
        end
    end
    for _,mark in ipairs(entry.stages or {}) do
        x0,x1=math.min(x0,mark.x),math.max(x1,mark.x)
        y0,y1=math.min(y0,mark.y),math.max(y1,mark.y)
    end
    for _,g in ipairs(survey.grounds) do
        -- Keep this a chart of the selected subject. Ground drawn further
        -- down the road cannot pull the reader out to a regional scale.
        if math.abs(g.z-entry.z)<=14 and (not study or (math.abs(g.x-entry.x)<=48 and math.abs(g.y-entry.y)<=48)) then
            x0,x1=math.min(x0,g.x-24),math.max(x1,g.x+24)
            y0,y1=math.min(y0,g.y-24),math.max(y1,g.y+24)
        end
    end
    local span=32
    local extent=math.max(x1-x0,y1-y0)*1.28
    while span<2048 and span<extent do span=span*2 end
    local function edge(start,a,b)
        return math.max(start,math.min(start+2048-span,(a+b-span)*.5))
    end
    return edge(rx*2048,x0,x1),edge(ry*2048,y0,y1),span
end

function M.draw(rect,text,survey,entry,rx,ry,x,y,width,height)
    local left,top,span=M.window(survey,entry,rx,ry)
    local side=math.max(8,math.min(width-18,height-18))
    local mx,my=x+(width-side)*.5,y+(height-side)*.5
    local function project(p)
        return math.floor(mx+(p.x-left)*side/span+.5),math.floor(my+(p.y-top)*side/span+.5)
    end
    local function stroke(px,py,w,h,ink)
        rect(px,py,w,h,ink[1],ink[2],ink[3])
    end
    local function onPage(p)
        return p.x>=left and p.x<=left+span and p.y>=top and p.y<=top+span
    end
    local label,nearest
    for _,g in ipairs(survey.grounds) do
        if math.abs(g.z-entry.z)<=14 and g.x+24>=left and g.x-24<=left+span and g.y+24>=top and g.y-24<=top+span then
            local distance=(g.x-entry.x)^2+(g.y-entry.y)^2
            if distance<=24^2 and g.name~="" and (not nearest or distance<nearest) then label,nearest=g.name,distance end
            if side/span>=.45 then
                -- Draw only sighted water, masonry and road. Paper between the
                -- surveyed patches stays empty, even for two nearby trail stops.
                for _,run in ipairs(g.strokes) do
                    local a,b=project({x=run.x0,y=run.y-1.5})
                    local c,d=project({x=run.x1,y=run.y+1.5})
                    a,b=math.max(a,math.ceil(mx)),math.max(b,math.ceil(my))
                    c,d=math.min(c,math.floor(mx+side)),math.min(d,math.floor(my+side))
                    if c>a and d>b then stroke(a,b,c-a,d-b,run.ink) end
                end
            end
        end
    end
    if side>102 then
        -- The needle points north even when the traveler was looking away.
        stroke(x+8,y+8,1,14,umber)
        stroke(x+7,y+9,3,2,umber)
        stroke(x+6,y+11,5,1,umber)
        text(x+1,y+23,"N",10)
        if label then text(x+23,y+2,label,11) end
        local unit=span//4
        local scale=math.floor(side*unit/span)
        local base=y+height-7
        stroke(x+6,base,scale,1,faded)
        stroke(x+6,base-3,1,4,umber)
        stroke(x+6+scale//2,base-2,1,3,faded)
        stroke(x+6+scale,base-3,1,4,umber)
        text(x+6+scale+5,base-7,unit.." blocks",10)
    end
    for _,mark in ipairs(survey.routes) do
        if onPage(mark) and math.abs(mark.z-entry.z)<=20 then
            local px,py=project(mark)
            local ink=inks[mark.kind]
            if mark.kind==2 then
                stroke(px-3,py,3,1,ink);stroke(px,py-1,3,1,ink)
                stroke(px-1,py+2,3,1,ink)
            elseif mark.kind==4 then
                -- Stepping stones between two banks.
                stroke(px-3,py-2,1,5,ink);stroke(px+3,py-2,1,5,ink)
                stroke(px-1,py-1,1,1,ink);stroke(px+1,py+1,1,1,ink)
            elseif mark.kind==3 then
                stroke(px-2,py,1,3,ink);stroke(px-1,py-1,3,1,ink);stroke(px+2,py,1,3,ink)
            elseif mark.kind==1 then
                stroke(px-2,py-1,4,1,ink);stroke(px-2,py+1,4,1,ink)
            else stroke(px-1,py-1,2,3,ink);stroke(px+1,py-3,2,2,ink) end
        end
    end
    for _,place in ipairs(survey.places) do
        if onPage(place) and math.abs(place.z-entry.z)<=20 then
            local px,py=project(place)
            stroke(px,py-3,1,1,umber);stroke(px-1,py-2,3,1,umber)
            stroke(px-2,py-1,5,1,umber);stroke(px-2,py,1,3,umber);stroke(px+2,py,1,3,umber)
        end
    end
    local px,py=project(entry)
    local rust={.56,.25,.14}
    stroke(px-3,py-1,2,1,rust);stroke(px+2,py-1,2,1,rust)
    stroke(px,py-3,1,2,rust);stroke(px,py+1,1,2,rust)
    for _,mark in ipairs(entry.stages or {}) do
        local sx,sy=project(mark)
        if onPage(mark) and math.abs(sx-px)+math.abs(sy-py)>4 then
            local ink=mark.kind=="i" and umber or faded
            stroke(sx-2,sy,5,1,ink);stroke(sx-1,sy-1,3,3,ink);stroke(sx,sy-2,1,5,ink)
        end
    end
end

local shoreInk={w={.49,.62,.64},g={.82,.77,.59},r={.66,.55,.39},b={.56,.43,.30}}
function M.bank(rect,text,saved,x,y,width,height)
    local name,grid=saved:match("^([^\n]*)\n([.wgrb]+)$")
    if not grid or #grid~=289 or height<72 then return false end
    local cell=math.floor(math.min(width-25,height-46)/17)
    if cell<2 then return false end
    local size=cell*17
    local ox,oy=math.floor(x+(width-size)/2),math.floor(y+20+(height-size-43)/2)
    local function patch(a,b,w,h,ink) rect(a,b,w,h,ink[1],ink[2],ink[3]) end
    for row=0,16 do
        local col=0
        while col<=16 do
            local i=row*17+col+1
            local mark=grid:sub(i,i)
            local last=col
            while last<16 and grid:sub(row*17+last+2,row*17+last+2)==mark do last=last+1 end
            if shoreInk[mark] then patch(ox+cell*col,oy+cell*(16-row),cell*(last-col+1),cell,shoreInk[mark]) end
            col=last+1
        end
    end
    local waterEdge={.36,.47,.47}
    for row=0,16 do for col=0,16 do
        local i=row*17+col+1
        if grid:sub(i,i)=="w" then
            local function bankEdge(j) return grid:sub(j,j):match("[grb]") end
            local cx,cy=ox+cell*col,oy+cell*(16-row)
            if row>0 and bankEdge(i-17) then patch(cx,cy+cell-1,cell,1,waterEdge) end
            if row<16 and bankEdge(i+17) then patch(cx,cy,cell,1,waterEdge) end
            if col>0 and bankEdge(i-1) then patch(cx,cy,1,cell,waterEdge) end
            if col<16 and bankEdge(i+1) then patch(cx+cell-1,cy,1,cell,waterEdge) end
        end
    end end
    local px,py=math.floor(ox+8.5*cell),math.floor(oy+8.5*cell)
    patch(px-3,py-3,7,7,{.88,.79,.60})
    patch(px-2,py-1,5,3,{.52,.24,.16})
    patch(px-1,py-2,3,5,{.52,.24,.16})
    text(x+2,y,"N",10)
    if name~="" then text(x+24,y,name,12) end
    local base=oy+size+5
    patch(ox,base,cell*4,1,umber)
    patch(ox,base-2,1,4,umber)
    patch(ox+cell*4,base-2,1,4,umber)
    text(ox+cell*4+4,base-5,"12 blocks",10)
    return true
end

return M
