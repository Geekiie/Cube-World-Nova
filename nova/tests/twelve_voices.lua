package.path=arg[1].."/wollay-quests/?.lua;"..package.path
local guide=require("chronicle")
local data={}
local function store(k,v) if v~=nil then data[k]=v;return true end return data[k] end
local book=guide.open(store,20,40)
for choir=0,1 do
    for voice=0,11 do
        guide.record(book,{record="kindred-voice",species=choir,layer=voice,day=4+voice+20*choir,marks=(1<<(voice+1))-1,
            px=20+voice*2048,py=40,pz=80+choir,reached=voice==11 and 1 or 0},store,store)
    end
end
for voice=0,11 do
    book=guide.open(store,20+voice*2048,40)
    for choir=0,1 do
        local row=assert(book.lookup["spirit-voice-"..choir.."-"..voice])
        assert(row.first==4+voice+20*choir and row.z==80+choir and book.voices[choir]==4095)
        assert((book.lookup["title-twelve-voices-"..choir]~=nil)==(voice==11))
    end
end
print("PASS: twelve actual voices, two first-heard dates and places each, both closing pages, remote regions and cold return.")
