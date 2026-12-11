-- Keep the traveler's ink with the region. The markings survive a change to
-- equipment, an absent traveler, and a later change in the voxel model table.
local M={}
local function decode(ink)
    if type(ink)~="string" or #ink==0 or #ink>619 or ink:find("[^ #.1-7/]") then return end
    local rows={}
    for row in (ink.."/"):gmatch("([^/]*)/") do
        if #row>29 or #rows>=20 then return end
        rows[#rows+1]=row
    end
    if #rows>0 and ink:find("#",1,true) then return rows end
end
function M.read(get,region)
    local portraits={}
    if not region then return portraits end
    local all=get("ink-"..region)
    if not all then return portraits end
    for line in all:gmatch("[^\n]+") do
        local key,level,ink=line:match("^([%w-]+)|([1234])|(.+)$")
        local rows=decode(ink)
        if not rows then error("Invalid Chronicle portrait") end
        portraits[key]={level=tonumber(level),ink=ink,rows=rows}
    end
    return portraits
end
function M.keep(get,set,region,key,level,ink)
    local pages=M.read(get,region)
    if pages[key] and pages[key].level>=level then return pages end
    local rows=decode(ink)
    if not rows then return pages end
    pages[key]={level=level,ink=ink,rows=rows}
    local lines={}
    for subject,study in pairs(pages) do lines[#lines+1]=subject.."|"..study.level.."|"..study.ink end
    table.sort(lines)
    set("ink-"..region,table.concat(lines,"\n"))
    return pages
end
-- Coarse sketches preserve the broad mass of a fieldcraft specimen. A closer
-- study fills in eyes, markings and joints on the existing page.
local silhouettes={}
function M.outline(plate)
    if silhouettes[plate] then return silhouettes[plate] end
    local width=0
    for _,row in ipairs(plate) do width=math.max(width,#row) end
    local stride=math.max(1,math.ceil(math.max(width/11,#plate/8)))
    local ink={}
    for y=1,#plate,stride do
        local row={}
        for x=1,width,stride do
            local filled=0
            for j=y,math.min(y+stride-1,#plate) do
                for i=x,x+stride-1 do
                    if plate[j]:sub(i,i):find("%S") then filled=filled+1 end
                end
            end
            row[#row+1]=filled==0 and " " or filled*2>=stride*stride and "#" or "."
        end
        ink[#ink+1]=table.concat(row)
    end
    silhouettes[plate]=ink
    return ink
end
return M
