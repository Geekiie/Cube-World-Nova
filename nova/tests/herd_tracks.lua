package.path=arg[1].."/wollay-quests/?.lua;"..package.path
local guide=require("chronicle")
local db={}
local function access(key,value) if value~=nil then db[key]=value;return true end return db[key] end
local book=guide.open(access,83,124)
local function printAt(species,title,day)
    guide.sketch(book,{x=83,y=124,z=50,day=day,facts={{"wildlife-hoof-"..species,title,3,0}}},nil,access,access)
end
printAt("deer","Red deer tracks, northeast",2)
printAt("deer","Red deer tracks, southwest",8)
printAt("horse","Wild horse tracks, south",8)
book=guide.open(access,83,124)
local deer=assert(book.lookup["wildlife-hoof-deer"])
local horse=assert(book.lookup["wildlife-hoof-horse"])
assert(deer.first==2 and deer.name=="Red deer tracks, northeast" and deer.x==83 and deer.y==124)
assert(horse.first==8 and horse.name=="Wild horse tracks, south")
print("PASS two field drawings, first date and bearing preserved across repeated sketches and cold return.")
