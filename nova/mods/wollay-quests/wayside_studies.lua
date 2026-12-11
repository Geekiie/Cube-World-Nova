-- Marginal drawings for the ground underfoot, the open sky and the two tools
-- carried to a fishing bank. The chart on the facing page holds the actual route.
local sky={
    [1]={note="I marked the break in the cloud where the lightning came through.",ink={
        "      ...666..", "    .666666666..", "  .6644444666666..", " .6444444444466666..", "  '''##44444##''''",
        "    4  11#  4  4", "   4  11#  4  4", "  4   1111#  4", "      11#   4", "     1#",
        "    .#         ..", " .33#3..   ..33333..", "####333#####3333333##"}},
    [2]={note="The moon rose the color of fired clay. I left the trees in dark ink beneath it.",ink={
        "          ..2222..", "        .2222222222.", "       .222777222222.", "       22777222772222", "       22227772222722",
        "       '222222277222'", "        '2222772222'", "          ''2222''", "    #                #", "   ###      #       ###",
        "  #####    ###     #####", "    #     #####      #", "....#.......#........#..."}},
    [3]={note="I could see the near bank. The farther trees disappeared into the morning mist.",ink={
        "        .3.         .3.", "   .3.  333        .333.", "  .333. 3333  .3. 333333", "   33333#333 33333  3#",
        "     6666....     ....66", " ..6666....   ..6666...", "     #  ..66666...  #", " ..4444444..    ..4444..",
        "     ..4444444444..", "         ....4444.."}},
    [4]={note="Several pale bands crossed the night sky together. I drew the folds above the ridge.",ink={
        "   .       .           .", "           34          3", "    43    3344      3 34", "   4433  334443    33344", " 443333333344433 3333444",
        "  4443333444  43334444", "     44444      4444", " .               .", "       ..    ..##..", "   ..##33#..#33333#..", "..#3333333##333333333##"}},
    [5]={note="The falling lights left short, bright strokes before the dark closed behind them.",ink={
        "                  .", "        .       .1     .", "              .15", "     .      .155", "          .155    .", "   .     1155",
        "        1115    .   .", "       11#        .1", "      .#        .15", "               11#    .", "   ..##..     .#",
        "..##33333#...   ..#..", "33333333333####333333##"}}
}
local routes={
    [0]={note="I marked this stretch of open ground on my route.",ink={
        "        .3.     7...", "    .3.  #      '777.", "     #       ...777'", "          ..7777''   .3.",
        "  .3.   .7777''       #", "   #   7777'     .3.", "       7777.      #", "   .    '777..",
        "  3#3     '7777..  .3.", "   #         '7777. #", "               '7777."}},
    [1]={note="The paving was firm underfoot. I put its course on the facing map.",ink={
        "         .665#665#66.", "        .6665#665#666.", "       '#####665######'", "      .6665#665#665#66.",
        "     .6666#665#666#6666.", "    '#######665#########'", "   .66665#6665#66665#666.", "  .66665#66665#6665#66666.",
        " '##########665###########'"," 3.  .3              .3. 3."}},
    [2]={note="I marked the water here and drew the moving surface against its bank.",ink={
        "  33  .3.            3", "  3#3  #  ...    .  3#3", "  77###....         .#7",
        "   7777##.  ..4444.. '7", " ...'777##.     ..44..", "        '7##. .4444..",
        "   ..44..  '##.    ..", "       ..44. '##..", "   ..4444..   '7###3..", "       ..444.  '773333.."}}
}
local rod={note="The cane bends above its bindings. The line runs from the grip to a hook finer than the tip.",ink={
    "                 ..11..", "              .11111  '4", "            .1111      4", "          .11#         4",
    "        .11#           4", "      .11#             4", "    .11#               4", "   11#    ....         4",
    "  77#    .6666.        4", " 77#... 6##66#6        4", "77##66166#  ##6        #", "##    '666666'       # #",
    "                     ###"}}
local bait={note="The glowcap paste holds together in a small lump. I marked it with the light ink I use for the cap.",ink={
    "     ..551..       .55.", "   .55555555.    .555551.", "  555551115555  551555155", " '77###77###77' '77###77'",
    "      55#          55#", "      55#    ..  ..55#", "  ..77777...6666.777..", " .7664444444466456667.",
    " 766444444444444444667", " '7766444444444446677'", "    '7776666666777'"}}
local inkedSeal={
    "      ...5555555555.", "   .55555555555555557", "  755..77777..5555557", "  755....777..5555557",
    "  755..777777...55557", "  755....77..  .55557", "  75555555..@@@..5557", "  75555555.@@5@@.5557",
    "  755555555.@@@.55557", "  '7777777777@777777'", "             @@ @", "             @  @"
}
local function sealed(wax)
    local ink={}
    for i,line in ipairs(inkedSeal) do ink[i]=line:gsub("@",wax) end
    return {ink=ink}
end
local seals={[0]=sealed("2"),[1]=sealed("4")}
local goblin={ink={
    "      ..33333..", "    .33333333333.", "   333333333333333", "33.333#333333#333.33", " 33335#533355#53333",
    "  '33333311333333'", "     3331111333", "      33##3333", "     .77333377.", "  ..777755577777..",
    " .7777775557777777.", " 7777777#5577777777"}}
local M={}
function M.find(key)
    local path=key:match("^path%-(%d+)%-%d+%-%d+$")
    if path then return routes[tonumber(path)] end
    local weather=key:match("^sky%-(%d+)$")
    if weather then return sky[tonumber(weather)] end
    if key:match("^collection%-23%-28%-%d+$") then return rod end
    if key:match("^collection%-11%-198%-%d+$") then return bait end
    local court=key:match("^road%-accord%-([01])$")
    if court then return seals[tonumber(court)] end
    if key:match("^traveler%-[45]%-%x+$") then return goblin end
end
return M
