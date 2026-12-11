local A={}
local prefix=string.rep("z",109).."-coast-and-watch-"
local loaded={}
local function model(name)
    if loaded[name]==nil then loaded[name]=nova.model(prefix..name..".cub","zz-nova-fieldcraft") or false end
    return loaded[name]~=-1 and loaded[name]
end
function A.draw(native,creature,kind,node,flags,shape,helmet)
    if kind==3 and node==1 then
        local coat=model("dispatch-coat")
        if coat then native.travel_look(creature,3,helmet,coat);return true end
    end
    local name
    if kind==6 and node==4 then name=flags&1~=0 and "signal-raised" or "signal-housing"
    elseif kind==4 and node==4 then name=flags&4~=0 and "opened-freight" or "sealed-freight"
    elseif kind==1 and node==5 then name=flags&2~=0 and "waking-sun" or "sleeping-sun"
    else return false end
    local id=model(name)
    if not id then return false end
    native.appearance(creature,id,shape.scale or 1,true,nil,-1)
    return true
end
function A.event(kind,node,verb,prior)
    if kind==1 and node==5 then
        if verb=="examine" and prior&2==0 then return 1 end
        if verb=="lure" and prior&4==0 then return 2 end
    elseif kind==3 and node==3 and verb=="deliver" and prior&1==0 then return 5
    elseif kind==4 and node==4 and verb=="recover" and prior&4==0 then return 3
    elseif kind==6 and node==4 and verb=="examine" and prior&1==0 then return 4 end
end
function A.warn(p,k,clock)
    if p.cargoWarning and p.cargoWarning.key==k and clock<p.cargoWarning.untilTime then return false end
    p.cargoWarning={key=k,untilTime=clock+3700}
    return true
end
return A
