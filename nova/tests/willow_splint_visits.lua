package.path=arg[1].."/wollay-quests/?.lua;"..package.path
local dialogue=require("site_dialogue")
local story={nodes={{name="Drizic"},{name="Healer Marda"}},steps={{}}}
for node=1,2 do
    local old=dialogue.line(story,2,node);local seen={}
    for _,day in ipairs({0,1,3,7}) do
        local words=dialogue.line(story,2,node,day);assert(words~=old and not seen[words]);seen[words]=true
    end
    assert(dialogue.line(story,2,node,99)==dialogue.line(story,2,node,7))
end
print("PASS: two witnesses, four actual ages of a splint, older undated rescues and late revisits.")
