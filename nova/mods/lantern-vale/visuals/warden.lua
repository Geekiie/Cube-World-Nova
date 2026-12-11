-- Each key is {fraction of the server phase, pose}. The pose channels are
-- torso pitch, torso twist, head pitch, body lift, hand spread, reach, lift and wrist pitch.
-- Angles are degrees. Offsets are the model units used by Alpha's creature animator.
local rest   = {  0,   0,  0,  0,  0,  0,  0,   0}
local gather = { 10, -12, -8, -1,  6,  1,  6,  30}
local raise  = { 17, -20,-10,  1,  9, -2, 18, 115}
local slam   = {-34,  16, 17, -3,  3, 10, -4, -55}
local settle = {-14,   5,  6, -1,  4,  5, -1, -20}

return {
    poses = {
        idle     = {{0, rest}, {1, rest}},
        windup   = {{0, rest}, {0.20, gather}, {0.66, raise}, {1, raise}},
        impact   = {{0, raise}, {0.22, slam}, {0.78, slam}, {1, settle}},
        cooldown = {{0, settle}, {0.32, rest}, {1, rest}},
    },
    -- ARGB vertex colors. The inner band closes toward the attack origin during windup.
    -- At impact a second band expands to the authoritative damage radius.
    material = {
        windup = {color = 0xffffbd42, width = 0.38, glow = 0x68ff8427},
        impact = {color = 0xff60ffe3, width = 0.52, glow = 0x7894ffe8},
    }
}
