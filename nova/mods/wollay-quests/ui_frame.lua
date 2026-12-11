-- Shared framing for Nova's own screens. Everything is drawn from flat and
-- blended quads on the pixel grid so it matches Alpha's chamfered panels:
-- carved wood with a brass bevel, crimson title ribbons, ink rules, recessed
-- slots with rarity rims, key plates and soft drop shadows.
-- Text positions are baselines (the Alpha face is capitals only), so a
-- capital fills about 0.8 of the point size above the baseline.
local M={}

M.ink={
    cream={1,.93,.74}, gold={1,.80,.37}, white={.94,.94,.88}, pale={.74,.72,.64},
    cyan={.36,.90,1}, green={.61,.93,.59}, violet={.82,.57,1}, red={1,.45,.36},
    -- Pen colours for paper: never outlined.
    pen={.20,.16,.11}, rubric={.52,.17,.10}, faded={.42,.34,.24},
}
-- Alpha's item rarity hues, softened so a rim reads as metal rather than paint.
M.rarity={
    white={.86,.86,.80}, green={.35,.86,.32}, blue={.42,.52,1},
    violet={.70,.38,1}, purple={.70,.38,1}, gold={1,.82,.28}, quest={.62,.60,.56},
}

local function quad(n,g,x,y,w,h,c,a)
    if w>0 and h>0 then n.panel(g,x,y,w,h,c[1],c[2],c[3],a or c[4] or 1) end
end
local function blend(n,g,x,y,w,h,top,low)
    if w<=0 or h<=0 then return end
    if n.gradient then
        n.gradient(g,x,y,w,h,top[1],top[2],top[3],top[4] or 1,low[1],low[2],low[3],low[4] or 1)
    else
        n.panel(g,x,y,w,h,(top[1]+low[1])/2,(top[2]+low[2])/2,(top[3]+low[3])/2,((top[4] or 1)+(low[4] or 1))/2)
    end
end
M.quad,M.blend=quad,blend

function M.capital(size) return math.floor(size*.8+.5) end
-- The baseline that centres a line of capitals in a band.
function M.baseline(top,height,size) return math.floor(top+(height+size*.8)/2+.5) end
function M.measure(n,g,line,size)
    if n.ink_width then return n.ink_width(g,line,size) end
    return (utf8.len(line) or #line)*size*.76
end
function M.fit(n,g,line,size,space)
    if M.measure(n,g,line,size)<=space then return line end
    local result=""
    for _,cp in utf8.codes(line) do
        local nextText=result..utf8.char(cp)
        if M.measure(n,g,nextText.."...",size)>space then break end
        result=nextText
    end
    return result.."..."
end
function M.text(n,g,x,y,line,size,ink,outline)
    n.caption(g,x,y,line,size,ink[1],ink[2],ink[3],false,outline)
end
function M.centered(n,g,cx,y,line,size,ink,outline)
    M.text(n,g,math.floor(cx-M.measure(n,g,line,size)/2+.5),y,line,size,ink,outline)
end

-- A soft shadow falling down and to the right of a panel.
function M.shadow(n,g,x,y,w,h,depth)
    depth=depth or 1
    for i,a in ipairs({.20,.12,.07}) do
        local o=i*2*depth
        quad(n,g,x+o,y+h,w-2,o,{0,0,0},a)
        quad(n,g,x+w,y+o,o,h-o,{0,0,0},a)
    end
end

-- A rectangle with Alpha's 2-pixel chamfered corners.
local function chamfer(n,g,x,y,w,h,c,a)
    quad(n,g,x+2,y,w-4,1,c,a);quad(n,g,x+1,y+1,w-2,1,c,a)
    quad(n,g,x,y+2,w,h-4,c,a)
    quad(n,g,x+1,y+h-2,w-2,1,c,a);quad(n,g,x+2,y+h-1,w-4,1,c,a)
end
M.chamfer=chamfer

local styles={
    wood={rim={.05,.035,.025,.96},light={.94,.76,.43},dark={.45,.28,.13},line={.10,.06,.04},
          top={.25,.17,.11,.95},low={.13,.085,.06,.95},grain={1,.86,.62},stud={1,.92,.66}},
    slate={rim={.02,.04,.05,.94},light={.86,.94,.93},dark={.33,.46,.49},line={.04,.08,.10},
           top={.12,.24,.28,.92},low={.06,.13,.16,.92},grain={.7,.95,1},stud={.95,1,1}},
    leather={rim={.06,.03,.02,.96},light={.83,.60,.33},dark={.36,.18,.09},line={.12,.05,.03},
             top={.40,.20,.12,.96},low={.24,.11,.07,.96},grain={1,.78,.55},stud={1,.88,.60}},
}
M.styles=styles

-- A framed window: shadow, chamfered rim, bevelled brass edge, lacquered fill,
-- a faint grain and brass corner brackets. Returns the inner content box.
function M.window(n,g,x,y,w,h,style)
    local s=styles[style or "wood"] or styles.wood
    if w<16 or h<16 then quad(n,g,x,y,w,h,s.low);return x,y,w,h end
    M.shadow(n,g,x,y,w,h)
    chamfer(n,g,x,y,w,h,s.rim)
    -- Bevel: lit along the top and left, in shade along the bottom and right.
    quad(n,g,x+3,y+1,w-6,2,s.light);quad(n,g,x+1,y+3,2,h-6,s.light)
    quad(n,g,x+3,y+h-3,w-6,2,s.dark);quad(n,g,x+w-3,y+3,2,h-6,s.dark)
    quad(n,g,x+2,y+2,1,1,s.light);quad(n,g,x+w-3,y+h-3,1,1,s.dark)
    quad(n,g,x+3,y+3,w-6,h-6,s.line)
    blend(n,g,x+4,y+4,w-8,h-8,s.top,s.low)
    quad(n,g,x+4,y+4,w-8,1,s.grain,.10)
    -- Grain: long faint streaks that never line up into a ruled chart.
    for i=1,math.floor((h-12)/7) do
        local yy=y+5+i*7+(i*5)%3
        local start=x+6+(i*37)%math.max(1,math.floor(w/3))
        local length=math.max(0,math.min(x+w-6-start,math.floor(w*.45)+(i*53)%math.max(1,math.floor(w/3))))
        quad(n,g,start,yy,length,1,s.grain,.035)
    end
    if w>=40 and h>=40 then
        for _,c in ipairs({{x+4,y+4,1,1},{x+w-12,y+4,-1,1},{x+4,y+h-12,1,-1},{x+w-12,y+h-12,-1,-1}}) do
            local cx,cy=c[1],c[2]
            local hx=c[3]>0 and cx or cx+1
            local vy=c[4]>0 and cy or cy+1
            quad(n,g,hx,c[4]>0 and cy or cy+6,8,2,s.dark)
            quad(n,g,c[3]>0 and cx or cx+6,vy,2,8,s.dark)
            quad(n,g,hx,c[4]>0 and cy or cy+6,7,1,s.light)
            quad(n,g,c[3]>0 and cx or cx+6,vy,1,7,s.light)
            local sx,sy=c[3]>0 and cx+2 or cx+4,c[4]>0 and cy+2 or cy+4
            quad(n,g,sx,sy,3,3,s.line);quad(n,g,sx,sy,2,2,s.stud)
        end
    end
    return x+8,y+8,w-16,h-16
end

-- An ornamental rule: a line fading toward both ends with a small diamond.
function M.rule(n,g,x,y,w,ink,shade)
    ink=ink or M.ink.gold
    if w<6 then return end
    local cx=math.floor(x+w/2)
    local steps={.18,.40,.70}
    local edge=math.max(1,math.floor(w/10))
    for i,a in ipairs(steps) do
        quad(n,g,x+(i-1)*edge,y,edge,1,ink,a)
        quad(n,g,x+w-i*edge,y,edge,1,ink,a)
    end
    quad(n,g,x+3*edge,y,w-6*edge,1,ink,.85)
    if shade~=false then quad(n,g,x+edge,y+1,w-2*edge,1,{0,0,0},.30) end
    if w>=24 then
        for r,half in ipairs({0,1,2,1,0}) do quad(n,g,cx-half,y-3+r,half*2+1,1,ink,1) end
    end
end

-- A swallow-tailed ribbon centred on cx with the title set into it.
-- Returns the ribbon's bottom edge.
function M.banner(n,g,cx,top,title,size,maxWidth,ink)
    size=size or 14
    local h=size+11
    local room=(maxWidth or 9999)-44
    while size>9 and M.measure(n,g,title,size)>room do size=size-1 end
    title=M.fit(n,g,title,size,room)
    local tw=M.measure(n,g,title,size)
    local bw=math.floor(tw+26)
    local x=math.floor(cx-bw/2)
    local crimsonTop,crimsonLow={.62,.16,.12,1},{.38,.08,.07,1}
    local back={.27,.05,.05}
    local edge={.96,.77,.40}
    -- Tails sit lower and behind, with a notch cut into their outer ends.
    local th,tw2=h-4,11
    for r=0,th-1 do
        local cut=math.floor((th/2-math.abs(r-(th-1)/2))*.75)
        quad(n,g,x-tw2+cut,top+5+r,tw2-cut+3,1,back)
        quad(n,g,x+bw-3,top+5+r,tw2-cut+3,1,back)
    end
    quad(n,g,x-tw2,top+5,tw2+3,1,edge,.55);quad(n,g,x+bw-3,top+5,tw2+3,1,edge,.55)
    quad(n,g,x,top+h-1,3,4,{.12,.02,.02});quad(n,g,x+bw-3,top+h-1,3,4,{.12,.02,.02})
    M.shadow(n,g,x,top,bw,h,.5)
    quad(n,g,x-1,top,bw+2,h,{.10,.02,.02})
    blend(n,g,x,top+1,bw,h-2,crimsonTop,crimsonLow)
    quad(n,g,x+1,top+2,bw-2,1,edge,.95);quad(n,g,x+1,top+h-3,bw-2,1,edge,.80)
    quad(n,g,x+1,top+3,bw-2,1,{1,1,1},.10)
    M.text(n,g,math.floor(cx-tw/2+.5),M.baseline(top+1,h-1,size),title,size,ink or M.ink.cream,true)
    return top+h
end

-- A heading for paper pages: rubric ink above an ink rule.
function M.rubric(n,g,x,y,line,size,space,ink)
    line=M.fit(n,g,line,size,space)
    M.text(n,g,x,y,line,size,ink or M.ink.rubric,false)
    local w=math.min(space,math.floor(M.measure(n,g,line,size))+18)
    M.rule(n,g,x-2,y+5,w,M.ink.faded,false)
end

-- A list row. state: "selected", "hover" or nil.
function M.row(n,g,x,y,w,h,state)
    if state=="selected" then
        blend(n,g,x,y,w,h,{.62,.45,.19,.62},{.36,.24,.10,.62})
        quad(n,g,x,y,w,1,{1,.86,.52},.45)
        quad(n,g,x,y+h-1,w,1,{0,0,0},.35)
        quad(n,g,x,y,3,h,{1,.82,.40})
    elseif state=="hover" then
        quad(n,g,x,y,w,h,{1,.95,.80},.08)
        quad(n,g,x,y,2,h,{1,.82,.40},.5)
    else
        quad(n,g,x+4,y+h-1,w-8,1,{1,.88,.66},.07)
    end
end

-- A recessed icon slot with a rarity rim. Returns the inner box.
function M.slot(n,g,x,y,s,rim)
    rim=type(rim)=="string" and (M.rarity[rim] or M.rarity.white) or rim or M.rarity.white
    chamfer(n,g,x,y,s,s,{.03,.02,.015,.95})
    chamfer(n,g,x+1,y+1,s-2,s-2,rim)
    blend(n,g,x+2,y+2,s-4,s-4,{.17,.13,.10,1},{.07,.05,.04,1})
    quad(n,g,x+2,y+2,s-4,1,{0,0,0},.55);quad(n,g,x+2,y+3,1,s-5,{0,0,0},.45)
    quad(n,g,x+3,y+s-3,s-5,1,{1,1,1},.07)
    quad(n,g,x+2,y+1,3,1,{1,1,1},.45)
    return x+3,y+3,s-6,s-6
end

-- Small pixel emblems for list rows (drawn inside a slot's inner box).
function M.emblem(n,g,x,y,s,kind,ink)
    ink=ink or M.ink.gold
    local u=math.max(1,math.floor(s/8))
    local ox,oy=x+math.floor((s-8*u)/2),y+math.floor((s-8*u)/2)
    local shapes={
        seal={"  ####  "," ###### ","##.##.##","########","########","##.##.##"," ###### ","  ####  "},
        scroll={" ###### ","#......#"," #....# "," #....# "," #....# "," #....# ","#......#"," ###### "},
        mark={"   ##   ","   ##   ","   ##   ","   ##   ","   ##   ","        ","   ##   ","   ##   "},
        check={"        ","      ##","     ## ","#   ##  ","## ##   "," ###    ","  #     ","        "},
        leaf={"     ###","   #####","  ######"," ###### "," #####  ","####    ","##      ","#       "},
    }
    local shape=shapes[kind] or shapes.seal
    for j,line in ipairs(shape) do
        for i=1,8 do
            local c=line:sub(i,i)
            if c=="#" then quad(n,g,ox+(i-1)*u,oy+(j-1)*u,u,u,ink)
            elseif c=="." then quad(n,g,ox+(i-1)*u,oy+(j-1)*u,u,u,{0,0,0},.45) end
        end
    end
end

-- A key plate in the lettering of Alpha's own [R]-style prompts.
-- style "stone" for dark panels, "leather" for paper. Returns its width.
function M.keycap(n,g,x,y,label,size,style)
    local w=math.floor(M.measure(n,g,label,size)+9)
    local cap=M.capital(size)
    local top,h=y-cap-4,cap+8
    local face=style=="leather" and {{.50,.32,.19,1},{.34,.20,.11,1}} or {{.40,.36,.30,1},{.21,.19,.16,1}}
    chamfer(n,g,x,top,w,h,{.04,.03,.02,.95})
    blend(n,g,x+1,top+1,w-2,h-2,face[1],face[2])
    quad(n,g,x+2,top+1,w-4,1,{1,1,1},.22)
    quad(n,g,x+2,top+h-2,w-4,1,{0,0,0},.40)
    M.text(n,g,x+5,y,label,size,M.ink.cream,true)
    return w
end

-- A strip of key prompts: {{"Enter","sketch"},{"N","note"}}. Shrinks the type
-- and then drops trailing hints until it fits. Returns the width used.
function M.hints(n,g,x,y,list,size,space,ink,style)
    ink=ink or M.ink.white
    local function width(items,pt)
        local total=0
        for i,item in ipairs(items) do
            total=total+M.measure(n,g,item[1],pt)+9+5+(item[2]~="" and M.measure(n,g,item[2],pt) or 0)
            if i<#items then total=total+math.floor(pt*1.1) end
        end
        return total
    end
    local items={}
    for i,item in ipairs(list) do items[i]=item end
    while size>8 and width(items,size)>space do size=size-1 end
    while #items>1 and width(items,size)>space do items[#items]=nil end
    local at=x
    for i,item in ipairs(items) do
        at=at+M.keycap(n,g,at,y,item[1],size,style)+5
        if item[2]~="" then
            M.text(n,g,at,y,item[2],size,ink)
            at=at+M.measure(n,g,item[2],size)
        end
        if i<#items then at=at+math.floor(size*1.1) end
    end
    return at-x
end

-- A small plaque for read-outs on the map.
function M.plaque(n,g,x,y,w,h)
    M.shadow(n,g,x,y,w,h,.5)
    chamfer(n,g,x,y,w,h,{.04,.03,.02,.92})
    quad(n,g,x+2,y+1,w-4,1,{.94,.76,.43},.9)
    quad(n,g,x+2,y+h-2,w-4,1,{.45,.28,.13},.9)
    blend(n,g,x+1,y+2,w-2,h-4,{.24,.16,.10,.92},{.12,.08,.06,.92})
end

-- A weathered wooden signboard with two nails, for inscriptions in the world.
function M.signboard(n,g,x,y,w,h)
    M.shadow(n,g,x,y,w,h,.6)
    chamfer(n,g,x,y,w,h,{.10,.06,.03,.95})
    blend(n,g,x+1,y+1,w-2,h-2,{.55,.37,.20,.97},{.38,.24,.12,.97})
    for yy=y+math.floor(h/3),y+h-4,math.max(6,math.floor(h/3)) do
        quad(n,g,x+2,yy,w-4,1,{.20,.11,.05},.55)
        quad(n,g,x+2,yy+1,w-4,1,{1,.85,.6},.10)
    end
    quad(n,g,x+2,y+1,w-4,1,{1,.88,.62},.35)
    for _,nx in ipairs({x+5,x+w-8}) do
        quad(n,g,nx,y+4,3,3,{.12,.10,.09});quad(n,g,nx,y+4,1,1,{.85,.85,.80})
    end
end
return M
