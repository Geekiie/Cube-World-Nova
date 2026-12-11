-- Ink studies of the four processional sites in geographical order.
-- Each page is filed only after the original field observation or acquisition.
local M={}
local landmarks={
    {note="The iron gantries stand over a pair of hollow winding drums. Only a thin line of light passes through the end of each bearing.",
     ink={"  ####       ####","  #66#       #66#","  #66#########66#","  #44#  44   #44#","  #44#  44   #44#","  #  ######  #  #",
          " ##  #7447#  #  ##"," #  #177771#  #  #"," #  #14  41#  #  #"," #  #177771#  #  #","##   #7447#   #  ##","6666  ####  6666666",
          "  .####66####.   ","  ..        .."}},
    {note="Three lintels cross the caern. Their undersides carry an ochre course. The pillar feet spread into the earth below the old flood mark.",
     ink={"      66666666","     #6666666#","  ########  6#"," #6666666#  6#","#######16#  6#","#66666# 6#  6#","#11111# 6#  6#",
          "#6# #6# 6# 6##","#6# #6# 6#  ..","#6# #6# 6#","#6# #6#6##","#1# #1# ..","666 666    .",
          "#66 #666 .66#"," ..  ...  ..."}},
    {note="A standing brass circle faces the meridian. Behind it stepped piers meet the open sky, with small lights at the tops of the outer feet.",
     ink={"       11111","     #177771#","    #17     71#","    17       71","   #7    .    7#","  #117       711#",
          " ## 17       71 ##","#1#  #17   71#  #1#","#6#   #17771#   #6#","#6#    11111    #6#","#6#   64  46   #6#",
          "6616 66444466 6166","   ##44444444##","      6....6"}},
    {note="The cut slopes below the old roof. Brass caps hold up the stone beams. The short vents in the side benches are level with a kneeling smith.",
     ink={"      66666666666","    ##66666666666#","  ##66666666666##6","##66666666666## 66","#777777777777#  66",
          "#16#  #16# #16# 66","#66#  #66# #66# 66","#66#  #66# #66#  6","#66#  #66# #66#  #","#66#  #66# #66# ##",
          " 777##777##777#1#","   66##77777777#","     66##777#","       666#"}}
}
local keepsakes={
    {note="A wire turns back on itself around a dark center. I drew the gap between the coil and its square clamp.",
     ink={"   1111111","  176666671"," 1711111171","1714    4171","174  44  471","174  44  471","1714    4171"," 1711111171","  17777771","   6#  #6","  #66  66#"}},
    {note="The caern horn widens toward the bell. A narrow strap is fixed to the turned end and a darker band holds the rim.",
     ink={"          1111","         15551#","        155555#","       1555555#","      1555511#","     755511#","    75511#","   7511#","  711#","  7#","  #7#","   ##"}},
    {note="The prism has two pale edges and one dark face. The metal collar keeps the pointed stone upright.",
     ink={"     4","    554","   55544","  5554444"," 555544444"," 555544446","  5554446","   55446","    546","   11111","   77777"}},
    {note="The sealwright's wedge is broad at one end and thin at the other. Two brass bands interrupt its long iron face.",
     ink={"     #66666","    #644446","   #6444411","   #4441176","  #441176#","  #411766"," #41766#"," #1766#"," 7666#"," 766#"," 76#"," #"}}
}
local words={"shade","star","root","beneath"}
-- 2.2.39: the myths cut into the old peoples' ruins, gate tablets and hidden halls (AncientLayers.inl;
-- the same words appear in the speech bubble). Index 0-2 the relics, 3 history, 4 the gate, 5 the hall.
local peoples={"a relay builders' myth","a caern bearers' myth","a meridian astronomers' myth","a sealwrights' myth"}
local mythTitles={
    {"The Long Spring","The Governor","The Signal Lens","Rust","The Winding Rule","The Heart Engine"},
    {"The Counting-Bone","The Flood Mark","The King's Ring","The Tall Stair","The Knocking","The Sleeping King"},
    {"Star Metal","The Empty Notch","The Sky-Glass Eye","The Floating Stones","The Greeting","The Star Dome",
     "The Winged Choir","The Whale's Rest"}, -- 2.2.40: 6-7 on the sky islands' upper reaches (WollayHeights SkyReaches.inl)
    {"The Promise in Iron","The Last Ember","The Deep-Key","The Last Stair","The Tuning","The First Seal"}}
local myths={
    {"The relay builders said the world was wound, not made. Each dawn a spring as long as a river was turned one notch tighter, and the land kept going.",
     "When the great engine ran too fast the hills shook loose. A wheel of brass weights was set upon it, and it learned to keep time.",
     "Their towers spoke in light across the dry country. One lens was ground so true it could read a lamp a week's walk away.",
     "No enemy ended the relay. The rain did, and the patience of rust. The crews sealed their heart engine and walked into the dust.",
     "Here the crews wound the heart awake: the small wheel first, then the middle, the great wheel last. Out of turn, the teeth slip.",
     "It still turns, a tooth a year. Someone wound it once more before the door was sealed."},
    {"A giant counted the years on her fingers until the fingers wore away. They buried her counting-bone under the first caern.",
     "The bearers carried the high-water stone inland on their backs, so the sea would always know how far it had come, and no farther.",
     "The last caern-king wore a ring a man could walk through. When he lay down to sleep, his people broke it in three and hid the pieces.",
     "Every stair they built is too tall for us. They did not build for us. They built so their children could climb to the old ones and sit at their knees.",
     "Giants knock as they age: with the great fist when young, last with the small one. Knock so, and the old door knows its own.",
     "He is not dead, the bearers said. He lies down between floods. When the sea comes again he will stand and carry the mark."},
    {"Some stars fall cold. The astronomers forged them into rails for their instruments, and the rails still point where the stars went.",
     "On the plate every star has its notch. One notch is empty, for the star they saw go out the night their court was finished.",
     "They ground an eye from a fallen star's heart and set it in the dome, so the dome could watch the sky while they slept.",
     "Where they worked longest the stones forgot which way was down. They stay in the air, waiting for the sums to be finished.",
     "At night the door was opened as the stars are greeted: first where they rise, then where they stand highest, last where they set.",
     "The dome is open to one patch of sky. Lie on the floor and you see what they saw: one star, and the dark where its neighbour was.",
     "The last astronomers climbed the floating stones to finish their sums under the open sky, and the sky lent them wings for the final stair. Their figures still look toward the one that came down before them.",
     "The great whales are the sky's own slow sums. When one is finished it comes down on the highest stone it can find. The astronomers kept its bones as a calendar: one rib for every age it swam."},
    {"A seal is not a lock, the sealwrights said. It is a promise struck into iron, and only the promised may open it.",
     "The deep forge was lit once and never again. Its last ember was carried up in a clay pot and passed from hand to hand.",
     "A key that fits no lock above ground. It was cut to turn in a door below the roots of the hills.",
     "When the halls emptied, one sealwright stayed on the last stair. He is there still, they say, and he does not let the unread pass.",
     "Every seal is tuned before it is struck: the deepest note first, then the middle, the highest last. A seal struck out of tune will not hold.",
     "Here the first seal was struck. The anvils are still warm, though no one has worked them since the roots grew over the door."}}
local halls={{"The Heart Engine","the Sealed Relay"},{"Hall of the Sleeping King","the Door of the Caern-Kings"},
    {"The Star Dome","the Meridian Gate"},{"The Sealwright's Forge","the Deep Door"}}
-- One small emblem per people, copied beside its myths: a winding wheel, a giant's stair, a star ring, an anvil.
local emblems={
    {"   1 111 1   ","  11177711   "," 117#####711 ","  7#66666#7  "," 17#6#4#6#71 ","117#6444#6711",
     " 17#6#4#6#71 ","  7#66666#7  "," 117#####711 ","  11177711   ","   1 111 1   "},
    {"            ####","            #66#","        ####6666","        #666666#","    ####66666666","    #66666666666",
     "####666666666666","#666666666666666","6666666666666666","   5555 5 55    "},
    {"     1111     ","   11    11   ","  1   44   1  "," 1   4554   1 "," 1  455554  1 ","1 4455555544 1",
     " 1  455554  1 "," 1   4554   1 ","  1   44   1  ","   11    11   ","     1111     "},
    {"  ###########   "," #66666666666###","  #6666666666#  ","     #6666#     ","     #6666#     ","    #666666#    ",
     "   #77777777#   ","  #7777777777#  ","   1  1  1  1   "}}
function M.mythTitle(culture,index)
    local titles=culture and mythTitles[culture+1]
    local title=titles and index and titles[index+1]
    return title and (title..", "..peoples[culture+1]) or nil
end
function M.hallTitle(culture)
    local hall=culture and halls[culture+1]
    return hall and hall[1] or nil
end
function M.lookup(key)
    local culture,index=key:match("^myth%-(%d)%-(%d)$")
    culture,index=tonumber(culture),tonumber(index)
    if culture and myths[culture+1] and myths[culture+1][index+1] then
        return {note=myths[culture+1][index+1],ink=emblems[culture+1]}
    end
    culture=tonumber(key:match("^gatehall%-(%d)$"))
    if culture and halls[culture+1] then
        return {note="I opened "..halls[culture+1][2].." and walked into "..halls[culture+1][1]..".",ink=emblems[culture+1]}
    end
    local group,index=key:match("^([a-z]+)%-(%d+)$")
    index=tonumber(index)
    if not index or index>3 then return nil end
    if group=="architecture" then return landmarks[index+1] end
    if group=="artifact" then return keepsakes[index+1] end
    if group=="word" then return {note="I can read the sign for '"..words[index+1].."' in this inscription."} end
end
return M
