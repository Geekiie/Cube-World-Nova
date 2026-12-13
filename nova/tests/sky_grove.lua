-- Standalone terrain sampler. Only the two geometry functions run, with
-- table-backed blocks and flat, sloping and tall synthetic surface heights.
local dir=assert(arg[1],"pass the wollay-quests source directory").."/"
for _,file in ipairs({"sites.lua","main.lua","stories.lua","quest_ui.lua"}) do
    assert(loadfile(dir..file))
end
local file=assert(io.open(dir.."sites.lua","rb"))
local source=file:read("a")
file:close()
local ids={BlockGrass=4,BlockTree=7,BlockLeaves=8,BlockBuilding=3}
local floor,blocks,lights,gate
local function key(x,y,z) return z*65536+256*y+x end
local function solid(x,y,z)
    return blocks[key(x,y,z)] or z<floor(x,y)
end
local function put(x,y,z,t)
    assert(x>=0 and y>=0 and x<256 and y<256)
    blocks[key(x,y,z)]=t~=0 and t or nil
end
local env=setmetatable({nova={ids=ids,block=put},require=function()return {}end},{__index=_G})
local entry=assert(source:find("return S%s*$"))
local threshold,grove=assert(load(source:sub(1,entry-1).."return groveThreshold,highGrove","geometry","t",env))()
local function light(zone,x,y,z) lights=lights+1 end
local total=0
for _,gx in ipairs({12,86,127,128,185,243}) do
    for _,gy in ipairs({12,110,179,243}) do
        for _,rise in ipairs({0,37}) do
            blocks={};lights=0
            floor=function(x,y) return 66+(x+2*y)%3+((math.abs(x-gx)>45) and rise or 0) end
            gate={gx,gy,floor(gx,gy)}
            local nodes={[4]=gate}
            threshold(gate,{gx+4,gy,gate[3]},floor)
            for dx=-6,6 do for dy=1,2 do for h=4,10 do
                assert(not blocks[key(gx+dx,gy+dy,gate[3]+h)],"duplicate arch")
            end end end
            grove({light=light},nil,nodes,floor)
            local x,y,z=table.unpack(nodes[7])
            assert(z>=gate[3]+74 and z>=floor(x,y)+26)
            local distance=math.sqrt((gx-x)^2+(gy-y)^2+(gate[3]-z)^2)
            assert(distance>=110 and distance<330 and lights==3)
            local function check(a,b,height)
                assert(solid(a,b,z-1),"unsupported")
                for dz=0,height-1 do assert(not solid(a,b,z+dz),"blocked") end
            end
            for _,p in ipairs({{0,-5},{-3,-3},{3,-3},{0,-10},{0,4}}) do
                check(x+p[1],y+p[2],3)
            end
            for i=7,10 do
                local a,b=table.unpack(nodes[i])
                for dy=i>8 and -6 or 0,0 do
                    for dx=-1,1 do check(a+dx,b+dy,i==7 and 3 or 10) end
                end
            end
            for dx=-7,0 do check(x+dx,y-2,3) end
            total=total+1
        end
    end
end
print("Passed "..total.." sky grove layouts, native scripts parsed, gate and return pads clear.")
