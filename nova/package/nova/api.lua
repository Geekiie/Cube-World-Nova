---@meta
-- Lua language-server declarations for Nova API 1. The host supplies the live global.
---@alias NovaEventName
---| '"ready"' | '"world.tick"' | '"terrain.height"' | '"zone.generate"'
---| '"creature.spawn"' | '"creature.tick"' | '"stat.max_hp"' | '"stat.attack"'
---| '"combat.damage"' | '"effect.duration"' | '"ability.cooldown"' | '"animation.time"'
---| '"input.key"' | '"ui.draw"' | '"sound.volume"' | '"item.use"' | '"net.message"'
---| '"combat.damage_applied"' | '"animation.pose"' | '"render.frame_complete"'
---@alias NovaCreatureField '"hp"'|'"mp"'|'"level"'|'"xp"'|'"ability"'|'"stun_ms"'|'"sprint_ms"'|'"vz"'|'"head_model"'|'"chest_model"'|'"head_scale"'

---@class NovaEvent
---@field value number Current result or elapsed milliseconds, by event
---@field seed? integer
---@field remote? integer 1 on a remote-client world
---@field local_player? integer 1 for the local client's player
---@field id? integer Creature ID
---@field name? string Creature name
---@field race? integer
---@field level? integer
---@field class? integer
---@field hostility? integer
---@field hp? number
---@field hp_before? number HP before the resolved hit in combat.damage_applied
---@field hp_after? number HP after the resolved hit in combat.damage_applied
---@field local_attacker? integer 1 when the attacker is the local player
---@field mp? number
---@field x? number Absolute creature or terrain x; zone index on zone.generate
---@field y? number Absolute creature or terrain y; zone index on zone.generate
---@field z? number Creature height
---@field ability? integer Current ability or queried cooldown ability
---@field attacker? integer
---@field critical? integer
---@field hit_type? integer
---@field effect? integer Buff type
---@field source? integer Buff creator ID
---@field points? integer
---@field key? integer Windows virtual-key code
---@field width? integer Viewport width
---@field height? integer Viewport height
---@field sound_id? integer Audio cache ID
---@field item? string Fully qualified custom item ID
---@field peer? integer 0 for the server, positive for a client
---@field payload? string Binary-safe message payload
---@field world? lightuserdata Borrowed cube::World*
---@field zone? lightuserdata Borrowed cube::Zone*
---@field creature? lightuserdata Borrowed cube::Creature*
---@field game? lightuserdata Borrowed cube::GameController*
---@field pose? lightuserdata Borrowed cube::Creature::AnimationState*
---@field frame? lightuserdata Borrowed cube::NovaPoseFrame* in the Lantern Vale engine extension
---@field device? lightuserdata Borrowed IDirect3DDevice9*

---@class NovaApi
---@field id string
---@field root string
---@field storage string
---@field side '"client"'|'"server"'
---@field checking boolean
---@field ids table<string,integer> See ids.lua
nova = {}
---@param name NovaEventName
---@param callback fun(event:NovaEvent):number?
function nova.on(name, callback) end
---@param message string
function nova.log(message) end
---@param field NovaCreatureField
---@param value number
function nova.set(field, value) end
---@param x integer Local x within generated zone
---@param y integer Local y within generated zone
---@return integer firstEmptyZ
function nova.surface(x, y) end
---@param x integer
---@param y integer
---@param z integer Absolute z in blocks
---@param blockType integer
---@param red integer
---@param green integer
---@param blue integer
function nova.block(x, y, z, blockType, red, green, blue) end
---@param x integer
---@param y integer
---@param z number
---@param race integer
---@param level integer
---@param name string Maximum 15 bytes
function nova.spawn(x, y, z, race, level, name) end
---@param file string Relative to this mod's models directory
---@return integer spriteId
function nova.model(file) end
---@param localKey string
---@param displayName string
---@param spriteId integer
---@return string qualifiedKey
function nova.define_item(localKey, displayName, spriteId) end
---@param qualifiedKey string
---@param count integer
function nova.give(qualifiedKey, count) end
---@param payload string Maximum 8192 bytes
---@param peer? integer Default 0, server broadcasts with -1
---@return integer recipientsQueued
function nova.send(payload, peer) end
---@param x number
---@param y number
---@param text string
---@param size? number
function nova.text(x, y, text, size) end
---@param wavKey string
---@param volume? number
---@return boolean loaded
function nova.sound(wavKey, volume) end
---@param oggFile string Relative to the mod folder
---@param loop? boolean
---@return boolean playing
function nova.music(oggFile, loop) end
