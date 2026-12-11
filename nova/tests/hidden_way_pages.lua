package.path=arg[1].."/wollay-quests/?.lua;"..package.path
local guide=require("chronicle")
local database={}
local function store(k,v) if v~=nil then database[k]=v;return true end return database[k] end
local book=guide.open(store,308,470)
for k=1,4 do
    for _,day in ipairs({11+k,20+k}) do
        guide.record(book,{record="hidden-way",layer=k,px=308+k,py=470,pz=53,day=day},store,store)
    end
end
book=guide.open(store,308,470)
for k=1,4 do
    local e=assert(book.lookup["hidden-way-"..k.."-"..(308+k).."-470"])
    assert(e.first==11+k and e.x==308+k and e.y==470 and #e.name>8)
end
local atlas=database.atlas
guide.record(book,{record="hidden-way",layer=5,px=412,py=520,pz=30,day=10},store,store)
assert(database.atlas==atlas)
print("PASS four hidden ways, personal pages, first day, authentic place, wrong kind and cold reading.")
