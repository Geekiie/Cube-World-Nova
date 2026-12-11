-- Exercise appearance dispatch on the actual story nodes with Alpha's sprite ids.
local mod=assert(arg[1]).."/wollay-quests/"
local sprites=arg[2] and dofile(arg[2]) or {
    SpriteGoldChest=2062,SpriteGoldShoulder=2063,SpriteIronShoulder1=1149,
    SpriteElfHeadFemale=10,SpriteHand2=430,SpriteElfHeadF01=1240,SpriteHumanHeadM01=1246,
    SpriteHumanHeadF02=1268,SpritePolarGnollFoot=19,SpritePolarGnollHand=18,
    SpritePolarGnollBody=17,SpritePolarGnollHead=16,SpriteUndeadHeadM01=303,
    SpriteUndeadHeadM03=305,SpriteUndeadHeadF01=315,
}
local function model(name)
    local file=assert(io.open(mod.."models/"..name,"rb"),name)
    file:close()
    return name
end
nova={ids=sprites,model=model}
local draw=dofile(mod.."travel_art.lua")
local slots={}
local native={travel_look=function(who,form,...)
    if form==4 then slots[who]=table.pack(...) end
end}
for _,story in ipairs(dofile(mod.."stories.lua")) do
    for _,node in ipairs(story.nodes) do draw(native,node.name,node) end
end
assert(not draw(native,"Villager",{name="Villager",race="RaceHumanMale"}))
local expected={
    ["Lord Aurus"]={1246,"pilgrim-crown"},["Light Warden"]={1240,"warden-hair"},
    ["Empress Cyphera"]={1268,"imperial-diadem"},Gaar={303,"pact-cowl"},Zul={315,"pact-cowl"},
    Moko={305,"pact-cowl"},["Sea Raider"]={10,"raider-kerchief"},
    ["Skiff Captain"]={10,"captain-kerchief"},Thesen={16,"burial-hat"},
}
local count=0
for name,sockets in pairs(slots) do
    local target=assert(expected[name])
    assert(sockets.n>=5 and sockets[1]==target[1] and sockets[2]=="zzz-attire-"..target[2]..".cub",name)
    for i=1,sockets.n do assert(sockets[i]~=nil,name) end
    count=count+1
end
assert(count==9)
assert(slots["Lord Aurus"][3]==2062 and slots["Lord Aurus"][4]==2063)
assert(slots["Light Warden"][5]=="angel-wing.cub")
assert(slots.Thesen[3]==17 and slots.Thesen[6]==18 and slots.Thesen[7]==19)
print("Nine named story actors resolved their native faces and fitted costume sockets.")
