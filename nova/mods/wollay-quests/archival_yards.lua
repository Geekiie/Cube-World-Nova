-- World blocks use the Alpha voxel palette. Site selection, feet and spawn order
-- belong to sites.lua. Rows across a vessel leave the centreline available to actors.
local Y={}
local slate={65,72,78}; local shadow={45,51,59}; local cut={114,118,111}
local moss={93,104,78}; local lime={153,153,132}; local brass={193,149,65}
local gun={48,54,63}; local rivet={91,99,103}; local steel={60,68,77}
local scarlet={171,43,48}; local redEdge={121,39,44}; local glass={243,123,68}
local oak={114,75,46}; local pitch={65,48,40}; local pine={152,111,69}
local cord={168,138,90}; local cloth={44,49,55}; local bone={221,214,184}
local air={0,0,0}
local function point(axis,side,d,l,x,y)
    return x+axis*d-side*l,y+side*d+axis*l
end
local function floorAt(b,surface,x,y,z,tone)
    if x<0 or y<0 or x>255 or y>255 then return end
    local g=surface(x,y)
    if g>z then for h=z,math.min(g-1,z+6) do b(x,y,h,air,0) end end
    for h=math.min(g-1,z-1),z-2 do b(x,y,h,slate) end
    b(x,y,z-1,tone)
end
function Y.keep(b,n,zone,ghost,seal,surface)
    local x,y,z=table.unpack(ghost)
    local dx,dy=seal[1]-x,seal[2]-y
    local axis,side=0,0
    if math.abs(dx)>=math.abs(dy) then axis=dx<0 and -1 or 1 else side=dy<0 and -1 or 1 end
    local function voxel(d,l,h,color)
        local xx,yy=point(axis,side,d,l,x,y); b(xx,yy,z+h,color)
    end
    local function ashlar(d,l,h)
        local grain=(d*11+l*9+h*5)%15
        return grain<2 and moss or grain<6 and cut or grain==7 and lime or slate
    end
    for d=-6,6 do for l=-5,5 do
        local xx,yy=point(axis,side,d,l,x,y)
        floorAt(b,surface,xx,yy,z,ashlar(d,l,-1))
        if math.abs(l)==5 then
            local archRib=d==-6 or d==-2 or d==3 or d==6
            local top=archRib and 7 or (l<0 and d>-2 and d<3) and 1 or 3+(d+11)%3
            for h=0,top do voxel(d,l,h,ashlar(d,l,h)) end
        end
    end end
    -- Open successive stepped arches, with a missing outside bay on the return side.
    for _,d in ipairs({-6,-2,3,6}) do
        for _,hand in ipairs({-1,1}) do
            for l=0,3 do
                local h=4+l
                for j=h,8 do voxel(d,hand*(4-l),j,ashlar(d,hand*l,j)) end
            end
        end
        voxel(d,0,8,lime)
    end
    -- Cover the innermost bays. A loss of roof on the sunny end frames the
    -- moving green eyes when the traveler looks in across the seal.
    for d=-6,5 do for l=-4,4 do
        local intact=d<=-1 or (d<=2 and l>0) or (d<=4 and l>=3)
        if intact then
            local height=8-math.max(0,math.abs(l)-1)
            voxel(d,l,height,ashlar(d,l,height))
        end
    end end
    for _,l in ipairs({-4,4}) do
        voxel(-4,l,1,shadow);voxel(-4,l,2,{87,139,114})
        local xx,yy=point(axis,side,-4,l,x,y); n.light(zone,xx,yy,z+2,"votive")
    end
    local sx,sy,sz=table.unpack(seal)
    local mouth={x+axis*6,y+side*6}
    local threshold={sx-axis*3,sy-side*3}
    local function length(a,c) return math.max(math.abs(a[1]-c[1]),math.abs(a[2]-c[2])) end
    local route={mouth}
    local direct=length(mouth,threshold)
    if math.abs(sz-z)>direct then
        -- A cliff between the two independently selected feet needs real treads.
        -- Turn on the side with most room in this zone, then regain the court.
        local nx,ny=-side,axis
        local function room(p)
            return nx==1 and 251-p[1] or nx==-1 and p[1]-4 or ny==1 and 251-p[2] or p[2]-4
        end
        local available=math.min(room(mouth),room(threshold))
        if available<123 then nx,ny=-nx,-ny;available=math.min(room(mouth),room(threshold)) end
        local reach=math.min(available,math.ceil((math.abs(sz-z)-direct)/2)+3)
        route[#route+1]={mouth[1]+nx*reach,mouth[2]+ny*reach}
        route[#route+1]={threshold[1]+nx*reach,threshold[2]+ny*reach}
    end
    route[#route+1]=threshold
    local total=0
    for i=2,#route do total=total+length(route[i-1],route[i]) end
    local walked=0
    for i=2,#route do
        local a,c=route[i-1],route[i]
        local steps=length(a,c)
        local vx,vy=c[1]-a[1],c[2]-a[2]
        local alongX=math.abs(vx)>=math.abs(vy)
        for d=1,steps do
            local xx=math.floor(a[1]+vx*d/steps+.5)
            local yy=math.floor(a[2]+vy*d/steps+.5)
            local h=math.floor(z+(sz-z)*(walked+d)/total+.5)
            for l=-1,1 do floorAt(b,surface,xx+(alongX and 0 or l),yy+(alongX and l or 0),h,l==0 and cut or moss) end
        end
        walked=walked+steps
    end
    for u=-4,4 do for v=-4,4 do
        local ring=u*u+v*v
        if ring<=16 then floorAt(b,surface,sx+u,sy+v,sz,
            ring>=11 and (u==0 or v==0) and brass or ring>=11 and lime or cut) end
    end end
end
function Y.solarWatch(b,n,zone,p,surface)
    local x,y,z=table.unpack(p)
    for dx=-5,5 do for dy=-4,4 do
        floorAt(b,surface,x+dx,y+dy,z,(dx+dy)%4==0 and lime or cut)
    end end
    for _,side in ipairs({-1,1}) do
        for _,dy in ipairs({-4,4}) do
            local xx,yy=x+side*5,y+dy
            for h=0,6 do
                b(xx,yy,z+h,(h==0 or h==5) and brass or lime)
                if h==0 or h>=5 then b(xx-side,yy,z+h,cut) end
            end
        end
        for dy=-3,3 do b(x+side*5,y+dy,z+6,lime) end
    end
    for h=0,8 do
        b(x-4,y+2,z+h,h==0 and cut or brass)
        b(x-4,y+3,z+h,h<7 and {213,168,61} or lime)
    end
    n.light(zone,x-4,y+2,z+8,"sun")
end
function Y.harbor(b,n,zone,p,surface)
    local x,y,z=table.unpack(p)
    -- Two short, uneven bonded-stone ranges around the survivors. Four open
    -- central entrances keep the original beach barrel and Wolfrek reachable.
    for _,side in ipairs({-1,1}) do
        for dy=-3,4 do
            local xx,yy=x+side*6,y+dy
            floorAt(b,surface,xx,yy,z,cut)
            local height=dy>1 and 4 or 1+((dy+6)%3)
            for h=0,height do
                local color=(dy+h)%4==0 and lime or (dy-h)%3==0 and cut or slate
                b(xx,yy,z+h,color)
            end
        end
        for _,yy in ipairs({y-3,y+4}) do
            for h=0,5 do b(x+side*5,yy,z+h,h==5 and pitch or oak) end
        end
        b(x+side*5,y+4,z+6,brass); b(x+side*5,y+4,z+7,glass)
        n.light(zone,x+side*5,y+4,z+7,"ember")
    end
    for j=1,3 do b(x-5+j,y+4,z+4,oak);b(x-5+j,y+4,z+5,pine) end
end
function Y.cutter(b,n,zone,p,large)
    local x,y=table.unpack(p)
    local length,width=large and 12 or 6,large and 4 or 2
    for i=-length,length do
        local w=math.min(width,length-math.abs(i))
        for j=-w,w do
            local rim=math.abs(j)==w
            b(x+i,y+j,0,rim and pine or (i+math.abs(j))%4==0 and oak or {133,91,56})
            if rim then
                b(x+i,y+j,-1,pitch)
                if w>0 and (math.abs(i)>2 and (large or i<0)) then b(x+i,y+j,1,oak) end
            elseif math.abs(j)>=w-1 then b(x+i,y+j,-2,oak) end
        end
        b(x+i,y,-3,pitch)
    end
    local mastX=x-(large and 7 or 3)
    local high=large and 10 or 7
    for h=1,high+1 do b(mastX,y,h,h==high and cord or oak) end
    -- Broken fly edge and two eye sockets read from either shore.
    local flag={"BBBBBB ","BWWWBBB","BWBBWBB","BWWWBB ","BBWWB  "}
    for i,line in ipairs(flag) do for j=1,#line do
        local c=line:sub(j,j)
        if c~=" " then b(mastX-j+1,y,high+2-i,c=="W" and bone or cloth) end
    end end
    if large then
        for h=1,8 do b(x+7,y,h,oak) end
        for j=-3,3 do
            b(x+7,y+j,8,pine)
            for h=4,7 do if math.abs(j)<3 or h>=6 then
                b(x+7+(h==5 and 1 or 0),y+j,h,(j+h)%7==0 and {141,119,85} or {169,150,109})
            end end
        end
        for _,j in ipairs({-2,2}) do
            for i=-5,-3 do b(x+i,y+j,1,i%2==0 and cord or pine) end
            b(x+8,y+j,1,pitch);b(x+8,y+j,2,glass)
        end
        n.light(zone,x+8,y-2,2,"ember")
    end
    -- The skull's black eye sockets sit above the real water, on the aft strake.
    -- The forward side opening remains at water level on both ships.
    for _,hand in ipairs({-1,1}) do
        local row=y+hand*width
        local skullX=x-(large and 4 or 2)
        for j=-2,2 do
            b(skullX+j,row,1,math.abs(j)==1 and pitch or bone)
            if math.abs(j)<=1 then b(skullX+j,row,2,bone) end
        end
        b(skullX,row,0,bone)
    end
    for _,endX in ipairs({-1,1}) do b(x+endX*length,y,1,pine) end
    p[3]=1
end
function Y.airframe(b,n,zone,x,y,floor)
    n.airship_clear(zone,x,y,floor)
    for i=-14,14 do
        local width=math.min(6,14-math.abs(i))
        for j=-width,width do
            local rim=math.abs(j)==width
            b(x+i,y+j,floor-1,rim and rivet or (i%5==0 and steel or i%2==0 and {92,81,71} or {103,90,77}))
            if rim then
                b(x+i,y+j,floor-2,i%4==0 and rivet or gun)
                if i~=-12 and math.abs(i)>7 then b(x+i,y+j,floor,steel) end
            end
        end
    end
    for _,i in ipairs({-9,9}) do for _,j in ipairs({-4,4}) do
        for h=0,7 do b(x+i,y+j,floor+h,h==1 and rivet or steel) end
        b(x+i,y+j,floor+2,glass); n.light(zone,x+i,y+j,floor+2,"signal")
    end end
    for i=-14,14 do for j=-6,6 do
        local ring=1-(i/16)^2-(j/7)^2
        if ring>0 then
            local h=math.max(1,math.floor(4*math.sqrt(ring)))
            for k=-h,h do
                -- B03/08: both long fabric stripes run from bow to stern.
                local stripe=k==-1 or k==1 or (h>=3 and k==2)
                local color=stripe and (k<0 and redEdge or scarlet) or
                    i%5==0 and steel or k==-h and gun or {65,72,83}
                b(x+i,y+j,floor+10+k,color)
            end
        end
    end end
end
function Y.lookout(b,n,zone,p)
    local x,y,z=table.unpack(p)
    for _,i in ipairs({-4,4}) do for _,j in ipairs({-4,4}) do
        for dz=2,8 do b(x+i,y+j,z+dz,dz==3 and brass or dz==7 and cut or slate) end
        b(x+i,y+j,z+9,brass)
    end end
    for _,i in ipairs({-3,3}) do
        b(x+i,y-5,z+3,glass); n.light(zone,x+i,y-5,z+3,"signal")
        for j=0,3 do b(x+i,y+5,z+8-j,j==3 and brass or scarlet) end
    end
end
return Y
