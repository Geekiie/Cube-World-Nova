local S={}
local yards=require("archival_yards")
local id=nova.ids
local stone={62,74,82}
local pale={192,181,148}
local iron={42,46,52}
local function block(x,y,z,c,t)
    if x>=0 and y>=0 and x<=255 and y<=255 then nova.block(x,y,z,t or id.BlockBuilding,c[1],c[2],c[3]) end
end
local function box(x,y,z,w,h,d,c,t)
    for i=x,x+w-1 do for j=y,y+h-1 do for k=z,z+d-1 do block(i,j,k,c,t) end end end
end
local function pad(p,r,material,surface)
    local x,y,z=p[1],p[2],p[3]
    for i=x-r,x+r do for j=y-r,y+r do
        local deck=surface(i,j)
        if deck>=z-4 and deck<=z+4 then
            if deck<=z then box(i,j,deck-1,1,1,z-deck+1,material)
            else box(i,j,z,1,1,deck-z,{0,0,0},0); block(i,j,z-1,material) end
        end
    end end
end
local function groveThreshold(p,stoneRune,surface)
    local x,y,z=table.unpack(p)
    local rock={99,108,103}
    local moss={103,122,87}
    local ledge={124,128,116}
    local function flagstone(xx,yy,height,edge)
        if xx<0 or xx>255 or yy<0 or yy>255 then return end
        local ground=surface(xx,yy)
        local grain=(xx*5+yy*11)%9
        local color=edge and grain<5 and moss or grain<3 and ledge or rock
        if ground<height then
            -- Footholds on a wet bank have broad bases, with free water on either side.
            box(xx,yy,ground-1,1,1,height-ground+1,rock)
        end
        -- The local site placer has already selected clear ground. Take a
        -- shallow cut through grass or rock without cropping a neighboring tree.
        if ground<=height+4 then
            for h=height,ground-1 do block(xx,yy,h,{0,0,0},0) end
            block(xx,yy,height-1,color)
        end
    end
    for dx=-6,6 do for dy=-6,6 do
        local edge=math.abs(dx)*math.abs(dx)+math.abs(dy+1)*math.abs(dy+1)
        if edge<=38 then flagstone(x+dx,y+dy,z,edge>=23) end
    end end
    -- The natural path arrives on the druids' side of the gate.
    local firstX,firstY,firstZ=table.unpack(stoneRune)
    local endX,endY=x,y-4
    local steps=math.max(1,math.abs(endX-firstX),math.abs(endY-firstY))
    for i=0,steps do
        local t=i/steps
        local xx=math.floor(firstX+(endX-firstX)*t+.5)
        local yy=math.floor(firstY+(endY-firstY)*t+.5)
        local height=math.floor(firstZ+(z-firstZ)*t+.5)
        flagstone(xx,yy,height,false)
        if math.abs(endX-firstX)>=math.abs(endY-firstY) then
            flagstone(xx,yy-1,height,true); flagstone(xx,yy+1,height,true)
        else
            flagstone(xx-1,yy,height,true); flagstone(xx+1,yy,height,true)
        end
    end
    -- The carved model owns the entire arch, including the lintel and piers.
    -- Its collision follows the ritual state. No second masonry shell here.
end

-- The second circle floats above open country. Keep both ends in one
-- generated zone so the original journal key and return rune survive reloads.
local function highGrove(n,zone,nodes,surface)
    local ax,ay,az=table.unpack(nodes[4])
    local x=ax+(ax<128 and 78 or -78)
    local y=ay+(ay<128 and 46 or -46)
    local z=az+74
    for u=-19,19 do for v=-19,19 do
        z=math.max(z,surface(x+u,y+v)+26)
    end end
    local slate={65,78,91}
    local face={93,111,119}
    local chalk={164,184,173}
    local turf={68,140,100}
    local gold={238,190,96}
    local rune={68,215,215}
    local function put(u,v,h,c,t) block(x+u,y+v,z+h,c,t) end
    -- A sloping underside with pointed roots and a level inner ring.
    for u=-18,18 do for v=-18,18 do
        local r=math.sqrt(u*u+v*v)
        local grain=(u*19+v*23+u*v*3)%13
        local edge=16.8+math.sin(u*.46)+math.cos(v*.7)
        if r<=edge then
            local depth=2+math.floor((1-r/edge)*10)+grain%3
            for h=-depth,-2 do put(u,v,h,h<-5 and slate or face) end
            local avenue=(math.abs(u)<=2 and v<=5) or (math.abs(v)<=1 and math.abs(u)<=10)
            local ring=r>=9 and r<10.6
            local path=avenue or ring or r<3.3
            put(u,v,-1,path and (grain<4 and face or chalk) or turf,path and id.BlockBuilding or id.BlockGrass)
            if r>=edge-1.5 then
                put(u,v,0,grain<5 and face or slate)
                if grain<4 then put(u,v,1,face) end
            end
        end
    end end
    -- Two split-crown trees framing the approach. Their roots are well
    -- outside the arrival pads, walking circuit and the rider patrols.
    local bark={85,58,62}
    for _,side in ipairs({-1,1}) do
        local u,v=side*11,-6
        for h=0,10 do
            put(u,v,h,bark,id.BlockTree)
            put(u+side,v,h,bark,id.BlockTree)
            if h<5 then put(u,v-1,h,bark,id.BlockTree) end
        end
        for i=1,4 do
            put(u+side*i,v,0,bark,id.BlockTree)
            put(u-side*i,v,7+i//2,bark,id.BlockTree)
            put(u,v+i,6+i//2,bark,id.BlockTree)
        end
        for _,b in ipairs({{0,0,11,5},{-side*4,0,10,4},{0,4,9,3}}) do
            local radius=b[4]
            for a=-radius,radius do for c=-radius,radius do for h=-2,2 do
                if a*a+c*c+3*h*h<=radius*radius then
                    local shade=(a*5+c*3+side*7)%10
                    put(u+b[1]+a,v+b[2]+c,b[3]+h,
                        h>0 and {103+shade,192,146} or {44,125+shade,116},id.BlockLeaves)
                end
            end end end
        end
        -- The return stone sits between two amber-tipped markers.
        for h=0,3 do put(side*3,1,h,h==3 and gold or slate) end
        n.light(zone,x+side*3,y+1,z+3,"votive")
        for i=0,2 do put(side*2,-3-i,-1,rune) end
        for h=0,5 do put(side*8,10,h,h==4 and rune or face) end
        put(side*8,10,6,chalk)
    end
    put(0,0,-1,rune)
    n.light(zone,x,y,z+2,"cyan")
    nodes[7]={x,y,z}
    nodes[8]={x-7,y,z}
    nodes[9]={x-5,y+7,z}
    nodes[10]={x+5,y+7,z}
end

local function berth(cx,cy,length,width,boats,surface)
    local best,distance=nil,math.huge
    for y=math.max(12,cy-55),math.min(243,cy+55),3 do
        for x=math.max(18,cx-55),math.min(237,cx+55),3 do
            local d=(x-cx)^2+(y-cy)^2
            local clear=true
            for _,b in ipairs(boats) do
                if math.abs(x-b[1])<=length+b[3]+3 and math.abs(y-b[2])<=width+b[4]+3 then clear=false;break end
            end
            if d<distance and clear then
                local wet=true
                for _,dy in ipairs({-width,0,width}) do
                    for _,dx in ipairs({-length,0,length}) do
                        if surface(x+dx,y+dy)>-1 then wet=false;break end
                    end
                    if not wet then break end
                end
                if wet then best,distance={x,y,0},d end
            end
        end
    end
    return best
end
local function airship(n,zone,nodes,surface)
    local p=nodes[3]
    local x,y,z=table.unpack(p)
    -- Board from a real bank and keep a two-block-wide clear approach on all
    -- steps. This still works if terrain at the mast differs from terrain below.
    local foot=surface(x-24,y)
    if math.abs(foot-z)>5 then return false end
    local floor=foot+13
    yards.airframe(block,n,zone,x,y,floor)
    -- Continuous boarding stairs meet the hillside and the real collision deck.
    for i=0,12 do
        for sy=-1,1 do
            local xx,yy=x-24+i,y+sy
            local ground=surface(xx,yy)
            local top=foot+i-1
            box(xx,yy,math.min(ground-1,top),1,1,top-math.min(ground-1,top)+1,stone)
            for zz=top+1,top+4 do block(xx,yy,zz,{0,0,0},0) end
        end
    end
    box(x-11,y-1,floor-1,2,3,1,stone)
    for i=3,6 do nodes[i]={x+(i-3)*2,y+(i%2)*2,floor} end
    -- The empress receives travelers in a roofed lookout facing the airship.
    local throne=nodes[1]
    local tx,ty,tz=table.unpack(throne)
    pad(throne,5,stone,surface)
    box(tx-5,ty-5,tz-1,11,11,3,stone)
    for _,sx in ipairs({-4,4}) do for _,sy in ipairs({-4,4}) do
        box(tx+sx-1,ty+sy-1,tz+2,2,2,7,stone)
    end end
    box(tx-5,ty-5,tz+9,11,11,1,iron)
    for i=-4,4,2 do
        block(tx+i,ty-5,tz+10,iron);block(tx+i,ty+5,tz+10,iron)
        block(tx-5,ty+i,tz+10,iron);block(tx+5,ty+i,tz+10,iron)
    end
    for steps=0,2 do box(tx-1,ty-8+steps,tz-1,3,1,1+steps,stone) end
    yards.lookout(block,n,zone,throne)
    throne[3]=tz+2
    return true
end
-- A votive court with two low lamp niches, a broken bench and weathered paving.
-- Leave the preachers' circle and the eastward walk to the eye open.
local function lanrisCourt(n,zone,p,surface)
    local x,y,z=table.unpack(p)
    local lichen={98,112,90}
    local lip={118,128,109}
    local basalt={73,82,80}
    local lamp={101,168,131}
    pad(p,5,basalt,surface)
    for u=-4,4 do for v=-4,4 do
        if (u*u+v*v<23) and ((u+2*v)%5==1 or (3*u-v)%9==0) then
            block(x+u,y+v,z-1,((u-v)%3==0) and lichen or {89,99,91})
        end
    end end
    for _,a in ipairs({{-4,-4,2},{4,4,1}}) do
        local bx,by,h=x+a[1],y+a[2],a[3]
        box(bx-1,by,z-1,3,1,2,basalt)
        box(bx,by-1,z,1,3,1,basalt)
        box(bx,by,z+1,1,1,h,lip)
        block(bx,by,z+h+1,lamp)
        n.light(zone,bx,by,z+h+2,"green")
    end
    box(x-4,y+2,z,1,2,1,basalt)
    box(x-2,y+3,z,1,1,1,basalt)
    box(x-4,y+3,z+1,3,1,1,lichen)
    block(x+2,y-4,z,lip)
    block(x+3,y-4,z,lichen)
end

local function cave(n,zone,nodes)
    local p=nodes[5]
    local x,y,z=table.unpack(p)
    local air={0,0,0}
    -- Preserve the original gate and the eight treads down to the vault.
    for i=0,9 do
        local floor=z-1-math.min(i,8)
        box(x+i,y-2,floor,1,5,1,stone)
        box(x+i,y-2,floor+1,1,5,4,air,64)
        if i>=2 then
            box(x+i,y-3,floor+5,1,7,1,stone)
            box(x+i,y-3,floor+1,1,1,4,stone)
            box(x+i,y+3,floor+1,1,1,4,stone)
        end
    end
    box(x+2,y-2,z-2,1,5,4,{43,87,77})
    local copper={134,103,70}
    local verdigris={110,147,119}
    local sill={99,105,94}
    local floor=z-9
    local rear=math.min(19,255-x)
    local function bracket(u,side,span,height)
        block(x+u,y+span*side,height-1,copper)
        block(x+u,y+span*side,height,verdigris)
        n.light(zone,x+u,y+(span-1)*side,height,"votive")
    end
    bracket(5,-1,3,z-3)
    -- The stair opens into a separate burial chamber. Its center is tall
    -- enough for the follow camera. Rib ends and burial shelves flank the nave.
    for u=10,rear do
        local span=math.min(6,3+u-10,3+rear-u)
        for v=-span,span do
            local edge=math.abs(v)
            local roof=floor+8-math.max(0,edge-2)
            local wall=edge==span or u==rear
            block(x+u,y+v,floor,(u+2*v)%6==0 and sill or stone)
            if wall then
                box(x+u,y+v,floor+1,1,1,roof-floor,stone)
                if (u+v)%4==0 then block(x+u,y+v,floor+2,sill) end
            else
                box(x+u,y+v,floor+1,1,1,roof-floor-1,air,64)
                block(x+u,y+v,roof,(u==12 or u==16) and sill or stone)
                if edge==span-1 and (u==12 or u==16) then
                    block(x+u,y+v,roof-1,sill)
                    block(x+u,y+v,floor+1,sill)
                end
            end
        end
        if u==11 then bracket(u,1,span,floor+3)
        elseif u==15 then bracket(u,-1,span,floor+3) end
    end
    -- A worn stone fan behind the effigy echoes the shrine above. The low
    -- base and the two surviving copper ribs leave a clear way around it.
    for v=-2,2 do
        block(x+rear-1,y+v,floor+1,sill)
        block(x+rear,y+v,floor+5-math.abs(v),verdigris)
    end
    block(x+rear,y,floor+3,copper)
    nodes[6]={x+15,y,z-8}
end
local function splintCamp(n,zone,healer,surface)
    -- A small bedroll and dry splint rack back onto a low slate of hot coals.
    -- They have their own ground, beside the patient and the approach to Marda.
    local mx,my,mz=table.unpack(healer)
    local x,y,z=n.floor_at(zone,mx-5,my-4,0,3)
    if not x or math.abs(z-mz)>3 or (x-mx)^2+(y-my)^2<16 then return end
    local ash={91,79,70}
    local coal={95,46,33}
    local willow={129,93,61}
    local cloth={148,163,137}
    for dx=-1,1 do for dy=-1,1 do
        local ground=surface(x+dx,y+dy)
        if math.abs(ground-z)<=2 then
            local edge=math.abs(dx)+math.abs(dy)
            block(x+dx,y+dy,ground-1,edge==2 and ash or edge==1 and coal or {204,111,55})
        end
    end end
    n.light(zone,x,y,z,"ember")
    for dy=1,4 do
        for dx=-2,-1 do
            local top=surface(x+dx,y+dy)
            if math.abs(top-z)<=2 then
                block(x+dx,y+dy,top-1,dy==4 and pale or dy%3==0 and {104,132,122} or cloth)
            end
        end
    end
    for _,dx in ipairs({-2,2}) do
        local base=surface(x+dx,y-2)
        if math.abs(base-z)<=2 then
            for h=base,z+2 do block(x+dx,y-2,h,willow) end
            block(x+dx,y-2,z+2,pale)
        end
    end
    for dx=-2,2 do block(x+dx,y-2,z+2,willow) end
    block(x-1,y-2,z+1,pale);block(x,y-2,z+1,cloth)
end
local function choose(n,e)
    local kind,style,level,innx,inny,innz=n.land_info(e.zone)
    local h=((e.seed~(e.x*73856093)~(e.y*19349663))*1103515245)&0x7fffffff
    local x,y=56+h%85,65+(h//89)%91
    if innx and inny and innx>=12 and inny>=12 and innx<244 and inny<244 then return 3,innx,inny,innz,h,level end
    if kind~=0 then return end
    if h%3~=0 then return end
    local shoreX,shoreY=n.floor_at(e.zone,x,y,1,42)
    if shoreX and n.floor_at(e.zone,shoreX,shoreY,2,60) then return 4,shoreX,shoreY,nil,h,level end
    if n.dead_land(e.world,e.x*256+x,e.y*256+y) then return 7,x,y,nil,h,level end
    local kinds={1,2,5,6}
    return kinds[(h//3)%#kinds+1],x,y,nil,h,level
end
function S.generate(n,e,stories)
    -- A world created to play Nova alone (options.cfg "archivalStories 0") keeps no archival encounter.
    if n.archival and not n.archival(e.world) then return end
    if n.living_layout(e.world) then
        -- One eligible zone in each 6 by 6 survey area. Mix both coordinates
        -- before choosing X/Y so neighboring areas do not repeat a lattice.
        local gx,gy=e.x//6,e.y//6
        local h=(e.seed~(gx*0x6d2b79f5)~(gy*0x1b873593))&0xffffffff
        h=((h~(h>>16))*0x45d9f3b)&0xffffffff
        h=h~(h>>16)
        if e.x%6~=h%6 or e.y%6~=(h//6)%6 then return end
    end
    local tx,ty,tz,bx,by,bz,roomX,roomY,floor=n.cave_site(e.world,e.zone)
    local kind,cx,cy,innz,hash,level
    if tx then kind,cx,cy,hash,level=8,tx,ty,0,1
    else kind,cx,cy,innz,hash,level=choose(n,e) end
    if not kind then return end
    local function surface(x,y) return n.surface(e.zone,x,y) end
    local story=stories[kind]
    local nodes={}
    local sign=hash%2==0 and 1 or -1
    for i,node in ipairs(story.nodes) do
        if kind==8 then
            if i==1 then
                local x,y,z=n.floor_at(e.zone,tx+8,ty+6,0,12)
                if not x then return end
                nodes[i]={x,y,z}
            else nodes[i]={roomX,roomY,floor+1} end
        elseif node.indoor then
            if i==2 then nodes[i]={cx,cy,innz}
            else
                local x,y,z=n.inn_seat(e.zone,cx,cy,math.floor(innz))
                if not x then return end
                nodes[i]={x,y,z}
            end
        else
            local x,y,z=n.floor_at(e.zone,cx+sign*node.x,cy+node.y,node.floor or 0,
                node.floor and 55 or kind==3 and 38 or 12)
            if not x then return end
            nodes[i]={x,y,z}
        end
    end
    if kind==1 then yards.solarWatch(block,n,e.zone,nodes[3],surface); yards.keep(block,n,e.zone,nodes[6],nodes[5],surface)
    elseif kind==2 then
        groveThreshold(nodes[4],nodes[3],surface)
        highGrove(n,e.zone,nodes,surface)
        local rune=nodes[3]
        n.light(e.zone,rune[1],rune[2],rune[3]+2,"cyan")
    elseif kind==4 then
        local captain=berth(nodes[3][1],nodes[3][2],6,2,{},surface)
        if not captain then return end
        local boats={{captain[1],captain[2],6,2}}
        local cargo=berth(nodes[4][1],nodes[4][2],12,4,boats,surface)
        if not cargo then return end
        boats[2]={cargo[1],cargo[2],12,4}
        local escort=berth(captain[1]-sign*18,captain[2]+9,6,2,boats,surface)
        if not escort then return end
        nodes[3],nodes[4]=captain,cargo
        yards.cutter(block,n,e.zone,nodes[3],false)
        -- Place the deckhand and cargo on a separate ship beside the skiff.
        yards.cutter(block,n,e.zone,nodes[4],true)
        nodes[6]=escort;yards.cutter(block,n,e.zone,nodes[6],false)
        nodes[5]={nodes[4][1]+3,nodes[4][2],1}
        yards.harbor(block,n,e.zone,nodes[2],surface)
    elseif kind==5 then
        local knot=nodes[1]
        -- Ask the actual terrain for a separate, reachable place on the same bank.
        -- Both legacy spawn indices retain their names and functions.
        for _,offset in ipairs({{3,0},{-3,0},{0,3},{0,-3},{3,2},{-3,-2}}) do
            local x,y,z=n.floor_at(e.zone,knot[1]+offset[1],knot[2]+offset[2],0,1)
            if x and math.abs(z-knot[3])<=2 and (x-knot[1])^2+(y-knot[2])^2>=4 then
                nodes[2]={x,y,z};break
            end
        end
        splintCamp(n,e.zone,nodes[3],surface)
    elseif kind==6 then
        if nodes[3][1]<26 or nodes[3][1]>231 then return end
        if not airship(n,e.zone,nodes,surface) then return end
    elseif kind==7 then
        if nodes[5][1]>237 then return end
        lanrisCourt(n,e.zone,nodes[1],surface)
        cave(n,e.zone,nodes)
    end
    for i,node in ipairs(story.nodes) do
        local p=nodes[i]
        local hostility=node.enemy and id.HostilityEnemy or id.HostilityFriendlyNpc
        if node.breakable then hostility=id.HostilityAttackableObject end
        if kind==3 and i==2 then n.mark_inn(e.zone)
        else
            nova.spawn(p[1],p[2],p[3],assert(id[node.race]),math.max(1,level or 1),node.name)
            n.mark(e.zone,kind,i,hostility,kind==2 and (i==4 or i==7) and 340 or 96,id[node.class or "ClassWarrior"],not node.enemy or node.still,node.unlock~=nil)
            if kind==2 and (i==9 or i==10) then
                n.patrol(e.zone,p[1],p[2]-6,p[3])
            elseif node.patrol then
                for _,offset in ipairs({{sign*8,-3},{-sign*9,2},{0,-10},{0,10},{sign*14,-8},{-sign*14,8}}) do
                    local x,y,z=n.floor_at(e.zone,p[1]+offset[1],p[2]+offset[2],0,9)
                    if x and (x-p[1])^2+(y-p[2])^2>=16 then n.patrol(e.zone,x,y,z);break end
                end
            end
        end
    end
    local anchor=nodes[1]
    return kind,e.x*256+anchor[1],e.y*256+anchor[2],anchor[3]
end
return S
