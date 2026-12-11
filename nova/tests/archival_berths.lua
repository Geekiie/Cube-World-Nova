-- Run with the actual installed mod root. Exercise the same Lua builders,
-- model lookups and event predicates used by the dedicated and solo modules.
local root=assert(arg[1])
local mod=root.."/wollay-quests/"
local yards=dofile(mod.."archival_yards.lua")
local field={}
local lamps={}
local clearance
local function put(x,y,z,c,t)
    assert(math.tointeger(x) and math.tointeger(y) and math.tointeger(z))
    field[("%d/%d/%d"):format(x,y,z)]=(t~=0 and c or nil)
end
local function at(x,y,z) return field[("%d/%d/%d"):format(x,y,z)] end
local native={light=function(zone,x,y,z,which) lamps[#lamps+1]={x,y,z,which} end,
    airship_clear=function(zone,x,y,z) clearance={x,y,z} end}
local function pigment(x,y,z,r,g,b)
    local c=at(x,y,z);return c and c[1]==r and c[2]==g and c[3]==b
end
for _,large in ipairs({false,true}) do
    field={};lamps={}
    local p={85,85,0}
    yards.cutter(put,native,{},p,large)
    local w=large and 4 or 2
    assert(p[3]==1 and at(85,85,0) and not at(85,85,1))
    -- Captain, cargo and deckhand keep their exact story positions.
    if large then assert(at(88,85,0) and not at(88,85,1) and #lamps==1) end
    for _,s in ipairs({-1,1}) do
        local skull=85-(large and 4 or 2)
        assert(pigment(skull,85+s*w,1,221,214,184))
        assert(pigment(skull-1,85+s*w,1,65,48,40))
        assert(at(86,85+s*w,0) and not at(86,85+s*w,1))
    end
end
field={};lamps={}
yards.airframe(put,native,{},90,92,80)
assert(clearance[1]==90 and clearance[2]==92 and clearance[3]==80 and #lamps==4)
for x=84,96 do
    assert(pigment(x,97,89,121,39,44) and pigment(x,97,91,171,43,48))
    assert(not pigment(x,97,90,171,43,48))
end
for i=3,6 do
    local x,y=90+(i-3)*2,92+(i%2)*2
    assert(at(x,y,79))
    for h=80,84 do assert(not at(x,y,h)) end
end
local function walkable(start,dest)
    local todo={start};local seen={}
    for _,p in ipairs(todo) do
        if p[1]==dest[1] and p[2]==dest[2] and p[3]==dest[3] then return true end
        for _,delta in ipairs({{1,0},{-1,0},{0,1},{0,-1}}) do
            local x,y=p[1]+delta[1],p[2]+delta[2]
            for dz=-1,1 do
                local z=p[3]+dz
                local key=("%d/%d/%d"):format(x,y,z)
                if not seen[key] and at(x,y,z-1) and not at(x,y,z)
                   and not at(x,y,z+1) and not at(x,y,z+2) then
                    seen[key]=true;todo[#todo+1]={x,y,z}
                end
            end
        end
    end
    return false
end
for _,endfoot in ipairs({{132,114,50},{106,86,63},{80,108,43},{130,109,72}}) do
    field={};lamps={}
    local shade={112,109,50}
    yards.keep(put,native,{},shade,endfoot,function()return 40 end)
    assert(#lamps==2 and walkable(shade,endfoot),"shade and true seal need a connected walking floor")
end
local loaded={}
nova={model=function(filename,owner)
    assert(owner=="zz-nova-fieldcraft");local f=assert(io.open(root.."/"..owner.."/models/"..filename,"rb"))
    local data=f:read("a");f:close()
    local w,d,h=string.unpack("<iii",data)
    assert(#data==12+3*w*d*h)
    loaded[filename]=data;return filename
end}
local signals=dofile(mod.."archival_signals.lua")
local mounted={}
native.appearance=function(who,id) mounted[#mounted+1]=id end
native.travel_look=function(who,form,helm,coat) assert(form==3);mounted[#mounted+1]=coat end
for _,v in ipairs({{1,5,0},{1,5,2},{4,4,0},{4,4,4},{6,4,0},{6,4,1},{3,1,0}}) do
    assert(signals.draw(native,{},v[1],v[2],v[3],{scale=1},1))
end
assert(#mounted==7)
for i=1,6,2 do assert(loaded[mounted[i]]~=loaded[mounted[i+1]]) end
assert(not signals.draw(native,{},3,2,0,{},1))
assert(signals.event(1,5,"examine",0)==1 and signals.event(1,5,"lure",2)==2)
assert(signals.event(4,4,"recover",2)==3 and not signals.event(4,4,"recover",6))
assert(signals.event(6,4,"examine",0)==4 and not signals.event(6,4,"examine",1))
assert(signals.event(3,3,"deliver",0)==5 and not signals.event(3,3,"deliver",1))
local one,two={},{};assert(signals.warn(one,"hold",0));assert(not signals.warn(one,"hold",100))
assert(signals.warn(two,"hold",100));assert(signals.warn(one,"hold",3800))
print("Pirate hulls and wet boarding, both airship stripes and four clear crew berths, four fortress approaches and seven working models")
