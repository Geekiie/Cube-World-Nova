# Writing Cube World Nova mods

Target the Windows x86 Cube World Alpha rebuild and Nova API 1. The files in this directory are the contract for this release. Start with **examples/lantern-vale** for a working item, enemy, voxel model, key binding, HUD, terrain feature and multiplayer request. **examples/highland-ridges** changes the elevation function. **examples/native-compass** ships a compiled C++ module and its source.

## Smallest working mod

Create the two files below. The folder and manifest ID must match exactly. IDs start with a lowercase letter, can contain lowercase letters, digits, dots, hyphens and underscores, and have a 64-character maximum.

`mods/tough-wildlife/mod.json`

```json
{"api":1,"id":"tough-wildlife","version":"1.0.0"}
```

`mods/tough-wildlife/main.lua`

```lua
nova.on("stat.max_hp", function(e)
    if e.hostility == nova.ids.HostilityEnemy then return e.value * 1.5 end
end)
```

On launch, each mod gets its own Lua 5.4 interpreter and standard libraries. `require("settings")` loads `settings.lua` from that mod. The launcher sorts mods by dependencies, then chooses the next eligible ID in ordinal order. Add `"requires":{"shared-library":"1.2.0"}` for an exact dependency, or use `"*"` for any installed version. Each mod's callbacks run in registration order. Mods can register handlers and items at the top level of `main.lua` and modules it requires during startup.

| Value | Meaning |
| --- | --- |
| `nova.id`, `nova.root` | Current ID and mod directory, relative to the game root |
| `nova.storage` | Writable per-side directory under `nova/state`. Use this for settings written at runtime or persistent mod state. Include world and character identifiers in filenames if the state belongs to a specific save. |
| `nova.side`, `nova.checking` | `"client"` or `"server"`, and whether the launcher is validating startup |
| `nova.ids` | Named Alpha IDs, including races, classes, abilities, skills, sprites, effects, particles, sounds and block types. Search **ids.lua** for exact spelling. |

## Events

Use `nova.on(name, function(e) ... end)`. Event tables are snapshots. Return a finite number to replace `e.value` for the next callback. Return nothing to preserve it. Use the mutation functions below for game state. An uncaught callback error stops the affected host and identifies the mod and event in its log.

| Event | When and what it supplies | Effect of a numeric return |
| --- | --- | --- |
| `ready` | All mods loaded, before game initialization. Also fires during `--check`. | None |
| `world.tick` | Simulation step. `value` is elapsed milliseconds. Includes world context. | None |
| `terrain.height` | Final terrain height at absolute block coordinates `x,y`; includes seed. Called very frequently, including terrain queries. | Height in blocks |
| `zone.generate` | Zone coordinates `x,y`, after vanilla terrain placement and before spawn IDs, saved edits and lighting. Zone operations use local coordinates 0–255. | None |
| `creature.spawn` | A zone spawn becomes a live creature in the authoritative simulation. | None |
| `creature.tick` | Per-creature simulation step. `value` is elapsed milliseconds. | None |
| `stat.max_hp`, `stat.attack` | Calculated stat and the creature that owns it. | Final stat |
| `combat.damage` | Damage before application. The creature is the target; `attacker`, `critical`, `hit_type` describe the hit. | Damage, including Alpha's signed values |
| `combat.damage_applied` | Nova 1.0 combat extension. On the side that applies the hit, `value` equals `hp_before - hp_after` after clamping. The event carries target and attacker identity. | Read-only |
| `effect.duration` | Buff application. `effect` is the buff type, `source` is its creator's creature ID. | Lifetime in milliseconds |
| `ability.cooldown` | A creature's cooldown query. `ability` is the queried ability, `points` the supplied skill points. | Cooldown in milliseconds |
| `animation.time` | Pose update with the creature and native `pose` pointer. | Pose blending interval in milliseconds |
| `animation.pose` | Lantern Vale engine extension. Native `frame` exposes the mesh pose targets, D3D9 device and camera matrices before blending. See the Warden example for field lifetimes and a world-space render pass. | None |
| `render.frame_complete` | Lantern Vale engine extension. The fully drawn world frame is available on `device` after the scene ends and before presentation. | None |
| `input.key` | Client gameplay key-down, outside active text entry. `key` is a Windows virtual-key code, for example `0x4C` for L. | Nonzero consumes the key |
| `ui.draw` | Client overlay, with `width,height` in pixels and a D3D9 `device` pointer. Can run on menus as well as in a world. | None |
| `sound.volume` | Client playback of a cached sound. `sound_id` is the audio engine's cache ID. | Volume; zero suppresses playback |
| `item.use` | Client uses a registered item. Only its defining mod receives this event. `item` is the fully qualified key. | Nonzero consumes one item; zero keeps it |
| `net.message` | An installed peer sent data to this mod. Queued on receive and delivered during simulation. `payload` is a binary-safe Lua string. `peer` is the server-assigned player ID on the server, zero on the client. | None |

World context supplies `seed` and integer `remote` (1 for a remote-client world, 0 for a local or server world). Creature context supplies `id,name,race,hostility,class,ability,level,hp,mp,x,y,z`. With both contexts, `local_player` is 1 for the owning client's player. Compare these flags explicitly with 1. Lua treats 0 as true. Store 64-bit creature IDs as Lua integers.

## Creating content

- **Terrain and structures.** `nova.surface(x,y)` returns the first height above the column. `nova.block(x,y,z,type,r,g,b)` writes a voxel. `nova.spawn(x,y,z,race,level,name)` appends an enemy spawn at local x/y and absolute z. Names fit 15 bytes. Use all three inside `zone.generate`. For reproducible generation, derive choices from the world seed and coordinates. Sample continuous functions at absolute coordinates to keep zone boundaries aligned.
- **Models.** Put a new model at `models/lantern.cub`. `nova.model("lantern.cub")` returns its sprite slot in this pack. Binary CUB files contain three little-endian signed 32-bit dimensions followed by RGB triples with x varying fastest, then y, then z. Black is empty. Subdirectories are supported. IDs are assigned above the vanilla sprite table. Resolve model names on startup; changing the pack can reassign numeric slots in existing saves.
- **Items.** During initialization call `key = nova.define_item("lantern", "Vale Lantern", modelId)` on both sides. It returns `"your-mod:lantern"`. `nova.give(key,count)` adds 1–999 to the current creature's inventory. Alpha persists the custom item's key hash in a vanilla item record. The loader detects duplicate registrations and key-hash collisions. The Lua registry provides inventory items with custom use behavior. Native mods can implement equipment categories, recipes, and alternative inventory UIs using the engine headers.
- **Creature changes and abilities.** In `creature.spawn`, `creature.tick`, or `item.use`, use `nova.set(field,value)`. Supported fields are `hp,mp,level,xp,ability,stun_ms,sprint_ms,vz,head_model,chest_model,head_scale`. Setting `ability` restarts the ability clock. Custom actions can combine key input, a timer, creature changes, audio, and messages. Full pose matrices, AI behaviors, particles and ability dispatch are accessible from C++.
- **UI.** During `ui.draw`, call `nova.text(x,y,utf8Text,size)`. The default size is 16. For interactive widgets or custom shaders, use a native client module with `e.game`, its Plasma engine, or `e.device`. Restore any Direct3D state your drawing changes.
- **Audio.** In `input.key`, `ui.draw`, or client `item.use`, call `nova.sound("custom.wav",volume)` to play a sound from the audio database, or `nova.music("music/theme.ogg",true)` to stream an Ogg Vorbis file relative to the mod. Both functions return success. Trigger playback on transitions so it starts once.
- **Files.** Use `nova.root` to read additional files, `nova.storage` for mutable state, and `nova.log("message")` for diagnostics. Every file under the installed mod directory contributes to the multiplayer pack ID.

## Asset overrides

Plain decoded files under `assets/db/<database>/<key>` override individual entries. Keys match the original case. `data1.db` contains voxel models, `data2.db` WAV sounds, `data3.db` texture images, and `data4.db` dictionaries. For example, `assets/db/data2.db/Explosion.wav` replaces that sound and `assets/db/data2.db/lantern-chime.wav` adds a sound available by name. Use PCM WAV for effects. `assets/gui.plx` and other requested Plasma scene paths override loose UI files; matching loose music paths override tracks. Later mods in load order win a conflicting asset key. An asset-only mod can omit `main.lua`.

## Multiplayer

```lua
nova.on("net.message", function(e)
    if nova.side == "server" and e.payload == "ping" then
        nova.send("pong", e.peer)
    end
end)
```

From the client, `nova.send(payload)` queues to the server. On the server, `nova.send(payload,playerId)` replies, and `nova.send(payload,-1)` broadcasts. The return value is the number of recipients queued. A message holds up to 8192 bytes; each connection allows 128 pending messages per direction. The sender's mod ID selects the recipient mod. Validate player requests on the server and use the connection-provided `e.peer` to identify the player. Send initial state to new players as well as subsequent changes. Base game networking replicates its existing entity fields. Mods own replication and save migration for additional state. The example demonstrates a server decision followed by a client-owned inventory update.

## Native modules

The x86 MSVC C++ SDK is in **native/**. It includes the Alpha and Plasma headers and import libraries for the exact shipped executables. Use source-level methods and fields, with the matching role-specific import library. Every native module is an ordinary Lua C module. Build from the game directory, for example:

```bat
nova\native\Build-Native.cmd client nova\examples\native-compass\compass.cpp nova\examples\native-compass\compass.dll compass
```

The last argument selects the `luaopen_compass` export for `require("compass")`. Use `server` for dedicated modules. Ship both DLLs in one mod folder and select the role in Lua. Build in Release for Win32 using the supplied helper and an ABI-compatible MSVC toolset. Rebuild native modules when changing the host SDK. Players use the distributed DLLs.

During a matching callback the native pointers are `world → cube::World*`, `zone → cube::Zone*`, `creature → cube::Creature*`, `game → cube::GameController*`, `pose → cube::Creature::AnimationState*`, and `device → IDirect3DDevice9*`. A generation callback runs on its caller's thread. Use pointers only for their current callback, preserve engine ownership and lock order, and keep rendering and audio on client callbacks. Lua handlers are serialized across game threads. Native code that waits for another callback can deadlock.

For an engine path with no callback or public method, follow **sdk/AUTHORING.md** in the AI kit. Its build command accepts a pack recipe and applies the named patches in order to a private copy of Alpha. Extend the current recipe in **nova/engine-pack/pack.json** to keep the modded renderer and combat events when creating the next engine pack.

## Handoff prompt

Use **MAKE-MY-MOD.md** alongside this guide. It gives the next author the implementation choices, build command, test permissions and release format.
