local function model(name)
    return nova.model("zz-travel-"..name..".cub")
end
local cab,chassis,armour,gauntlet,tread=model("cab"),model("chassis"),model("armour"),model("gauntlet"),model("tread")
local skull,jaw,teeth=model("hood"),model("shroud"),model("sleeve")
local helm,coat=model("helm"),model("coat")
local function garment(name)
    return nova.model("zzz-attire-"..name..".cub")
end
local id=nova.ids
local cowl,habit=garment("pact-cowl"),garment("pact-habit")
local raiderCoat=garment("raider-coat")
-- Head, hair socket, torso, shoulder, wing, optional hands and feet.
-- Both peers resolve the models through their own normal mod registration.
local attire={
    ["Lord Aurus"]={id.SpriteHumanHeadM01,garment("pilgrim-crown"),id.SpriteGoldChest,id.SpriteGoldShoulder,-1,id.SpriteHand2},
    ["Light Warden"]={id.SpriteElfHeadF01,garment("warden-hair"),garment("warden-robe"),-1,nova.model("angel-wing.cub")},
    ["Empress Cyphera"]={id.SpriteHumanHeadF02,garment("imperial-diadem"),garment("imperial-plate"),id.SpriteIronShoulder1,-1,id.SpriteHand2},
    Gaar={id.SpriteUndeadHeadM01,cowl,habit,-1,-1},
    Zul={id.SpriteUndeadHeadF01,cowl,habit,-1,-1},
    Moko={id.SpriteUndeadHeadM03,cowl,habit,-1,-1},
    ["Sea Raider"]={id.SpriteElfHeadFemale,garment("raider-kerchief"),raiderCoat,-1,-1},
    ["Skiff Captain"]={id.SpriteElfHeadFemale,garment("captain-kerchief"),raiderCoat,-1,-1},
    Thesen={id.SpritePolarGnollHead,garment("burial-hat"),id.SpritePolarGnollBody,-1,-1,id.SpritePolarGnollHand,id.SpritePolarGnollFoot}
}
return function(native,creature,node)
    if node.model=="mech" then
        native.travel_look(creature,1,cab,chassis,armour,gauntlet,tread)
    elseif node.model=="wraith" then
        native.travel_look(creature,2,skull,jaw,teeth)
    elseif node.attire=="soldier" then
        native.travel_look(creature,3,helm,coat)
    elseif attire[node.name] then
        native.travel_look(creature,4,table.unpack(attire[node.name]))
    else
        return false
    end
    return true
end

