-- The vellum, ruled endpapers, sewn gatherings and brass corners are drawn
-- on the same pixel grid as the ink plates. Geometry scales with the book.
local M={}
function M.open(n,g,x,y,w,h,spread)
    local function tile(a,b,dx,dy,r,green,blue,alpha)
        if dx>0 and dy>0 then n.panel(g,x+a,y+b,dx,dy,r,green,blue,alpha or 1) end
    end
    tile(3,5,w,h,.055,.043,.041,.66)
    tile(0,2,w,h-4,.21,.13,.11)
    tile(2,0,w-4,h,.26,.16,.12)
    tile(3,3,w-6,h-6,.38,.24,.14)
    tile(5,4,w-10,h-9,.56,.45,.29)
    tile(6,5,w-12,h-12,.86,.77,.59)
    if spread=="sheet" then
        tile(7,6,w-14,h-15,.95,.88,.72)
        tile(9,7,2,h-17,.76,.63,.43)
        for i=1,26 do tile(12+(i*113)%(w-24),9+(i*83)%(h-20),1+i%3,1,.69,.58,.40,.16) end
        tile(w-32,h-10,6,8,.58,.22,.16)
    elseif spread then
        local fold=math.floor(w/2)
        tile(7,6,fold-7,h-15,.90,.83,.66)
        tile(fold,6,w-fold-7,h-15,.95,.88,.72)
        for i=0,5 do
            tile(fold-6+i,6,1,h-15,.84-i*.032,.76-i*.032,.58-i*.026)
            tile(fold+i,6,1,h-15,.65+i*.046,.56+i*.051,.40+i*.051)
        end
        for i=1,4 do
            local b=math.floor(i*(h-30)/5)+8
            tile(fold-3,b,3,1,.47,.37,.26);tile(fold,b-1,3,1,.72,.60,.41)
        end
        -- Small horizontal paper fibres embedded in the pulp.
        for i=1,47 do
            local a=10+(i*113)%(w-20)
            if math.abs(a-fold)>8 then tile(a,9+(i*83)%(h-20),1+i%3,1,.69,.58,.40,.16) end
        end
        tile(w-32,h-10,6,8,.58,.22,.16);tile(w-29,h-10,2,9,.70,.30,.20)
    else
        -- The quest ledger is written on dyed indigo leaves in pale chalk.
        if n.gradient and w>12 and h>13 then
            n.gradient(g,x+6,y+5,w-12,h-13,.14,.19,.215,1,.075,.105,.12,1)
        else tile(6,5,w-12,h-13,.115,.16,.18) end
        tile(7,6,2,h-15,.24,.30,.29)
        tile(9,6,1,h-15,.17,.22,.22)
        tile(10,6,w-20,1,1,1,1,.06)
        for a=15,w-16,8 do tile(a,h-6,4,1,.66,.52,.33) end
    end
    for _,at in ipairs({{3,3},{w-10,3},{3,h-8},{w-10,h-8}}) do
        tile(at[1],at[2],7,2,.69,.49,.26)
        tile(at[1]+(at[1]==3 and 0 or 5),at[2],2,5,.80,.62,.34)
    end
end
function M.turn(n,e,elapsed,direction)
    if elapsed<0 or elapsed>=195 then return end
    local w,h=math.min(820,e.width-20),math.min(414,e.height-22)
    if w<160 or h<112 then return end
    local x,y=math.floor((e.width-w)/2),math.floor((e.height-h)/2)
    local phase=elapsed/195
    local angle=phase*math.pi
    local fold=math.floor(x+w/2)
    local reach=math.floor(math.cos(angle)*(w/2-9))*direction
    local lifted=math.sin(angle)
    -- An edge curling around the stitched spine briefly covers the new ink.
    -- Only a strip at the turning edge catches the light.
    local width=math.max(1,math.abs(reach))
    local start=reach>0 and fold or fold-width
    local shade=.10*lifted
    n.panel(e.game,start,y+7,width,h-17,.92-shade,.85-shade,.69-shade,1)
    local edge=fold+reach
    n.panel(e.game,edge,y+8,1,h-19,.67,.55,.38,.8)
    local lip=math.floor(3*lifted)
    if lip>0 then n.panel(e.game,edge-(reach>0 and lip or 0),y+9,lip,h-21,.95,.89,.75,1) end
end
return M
