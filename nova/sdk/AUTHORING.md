# Build a Cube World Nova engine pack

Use this guide from an extracted **Nova-AI-Kit**. The kit contains a ready-to-use runtime template and matching x86 native headers and libraries in **package/**. The SDK under **sdk/** includes the Nova host implementation, its integration patch, the launcher, pinned Lua and zlib archives, examples and build tools. Supply the **Infinite-Cubes-main/alpha** source separately. Players supply Alpha game assets.

## Choose the deliverable

| Change | Implement it with | Give the player |
| --- | --- | --- |
| Terrain, inventory items, effects, scripts, menus or an existing callback | Lua API 1, assets and a manifest | One folder under `mods` |
| Native code that can use an existing callback and existing engine methods | A Lua C module linked to the matching client or server import library | One mod folder including its compiled role DLLs |
| New engine event, changed AI, pose dispatch, renderer pass, save format, packet or a replacement inside an engine method | A source patch plus any modules and runtime assets it needs | One prebuilt, matched client/server pack for everyone |

Read **package/nova/AI-MODDING.md**, **api.lua**, and **ids.lua** for Lua. **package/nova/native/Build-Native.cmd** compiles an individual role module against the supplied SDK. **sdk/examples/author-demo.json** builds a complete example with a source patch and a client DLL.

## Find and change an engine path

Use Windows x64, Python 3.12+, Git for Windows, and Visual Studio with MSVC x86/x64, Windows SDK, CMake and Ninja components. Builds use the x86 Release runtime. The supplied executables were built with MSVC 14.51.

1. Identify the lowest-level operation that owns the behavior and both of its callers. In Alpha, `src/cube/World.cpp` and `WorldUpdate.cpp` handle simulation, `WorldGeneration.cpp` handles terrain, `Animation.cpp` and `GameControllerRender.cpp` drive poses and rendering, and `Server.cpp` / `GameController.cpp` implement the two network endpoints. Headers are under `include/cube` and `plasma/include`.
2. Create an integrated source tree in an empty directory:

   ```bat
   python sdk\build.py --alpha "D:\source\Infinite-Cubes-main\alpha" --prepare "D:\work\engine"
   ```

   The staged **nova-engine/** directory is the Nova host code used for compilation. Its **Nova.h** event list and **Nova.cpp** callback dispatcher control Lua bindings. Patch paths use this integrated source root. For a change based on an existing pack, add `--pack package\nova\engine-pack\pack.json` to preparation. A previous custom build embeds its ordered recipe there.
3. In the prepared tree, create a local Git baseline with `git init`, `git config core.autocrlf false`, `git add -A` and `git -c user.name=Nova -c user.email=nova@local.invalid commit -m baseline`. Edit code, add any new compilation units to the appropriate CMake target, then stage with `git add -A`. Export with `git diff --cached --binary --output=D:/work/my-change.patch`. Git's output option preserves the bytes on Windows. This format supports additions, replacements and deletions.
4. Place runtime code and assets into an ordinary mod folder. Use a namespaced Lua entry, deterministic world generation, the correct network authority, and a versioned migration for changes to saved state. Re-read the call site to check pointer lifetimes and the thread on which a callback runs.

The Nova 1.0 pack exposes the native post-damage observer in `cube/NovaPostDamage.h`. When a native mod owns a hit, capture the target's HP, commit the resulting HP, then call `nova::damageApplied(world, target, hit, hpBefore)`. Set the hit's attacker, target, damage and position. The observer measures the actual loss from the updated target. The Lantern Warden uses this API on the authority and on the owning client when it receives the server's result. ACK processing and stale-network health corrections bypass the observer. See `package/nova/examples/lantern-vale/vale_world.cpp` and the separate `damage-display` Lua mod.

## Declare the pack and build once

A pack descriptor has a display name, integer format 1, an optional boolean `shaders`, and an ordered `mods` array. Each entry has a unique lowercase mod ID. Paths for runtime folders and patches resolve relative to the descriptor's own directory. Native source paths resolve inside their mod folder.

```json
{
  "format": 1,
  "name": "My world pack",
  "mods": [
    {"id": "new-rules", "patches": ["engine/new-rules.patch"]},
    {
      "id": "my-feature",
      "path": "mods/my-feature",
      "patches": ["engine/feature.patch"],
      "native": [
        {"side":"client","module":"feature_ui","source":"native/ui.cpp"},
        {"side":"server","module":"feature_server","sources":["native/state.cpp","native/store.cpp"]}
      ]
    }
  ]
}
```

Use a `path` alone for Lua or prebuilt DLL mods. Use `patches` alone for engine-only mods. Within a native recipe, `module` selects both the output filename and the `luaopen_<module>` export. Choose distinct names for client and server modules and `require` the appropriate one in Lua. Optional `libraries` lists additional Windows SDK import libraries, e.g. `["d3d9.lib"]`. Set `"shaders":true` to recompile HLSL using the Windows SDK fxc compiler.

```bat
sdk\Build.cmd --alpha "D:\source\Infinite-Cubes-main\alpha" --pack "D:\work\pack.json" --output "D:\builds\my-pack"
```

This command stages clean Alpha source and the Nova host, applies mod patches in declaration order, builds both executables, generates matching import libraries and headers, builds requested native modules, and stages the launcher and all runtime mod folders. It names the failing mod, patch, affected paths and earlier mod edits to those files if a patch conflicts. Fix the incompatible hunks against the predecessor's result, then rerun. Runtime Lua initialization uses each mod's `mod.json` dependency declarations. Use `requires` there when one mod consumes another's API.

Successful builds publish the staged result and keep an earlier output of the same kind as a sibling backup. A failed build leaves the prior pack in place. New destinations should be empty. Author builds default to **dist/<descriptor filename without extension>/** inside the kit if you omit `--output`.

The built **nova/engine-pack/pack.json** points to the shipped runtime mod folders and exact patch copies. **build-sha256.json** records the compiled pair, matching import libraries and patch digests. Start from this recipe to extend a pack, preserving its existing mod entries and patch order. When moving a descriptor, adjust its relative paths or use absolute paths until the next build emits a portable recipe.

## Verify and release

Inspect the pack output, read the engine diffs and compile both sides. The supplied **sdk/tests/pack_conflicts.py** exercises composition and conflict reporting without starting the game. Use a separate test machine for runtime acceptance or obtain the user's explicit permission before running locally. Runtime testing needs an owned installation, disposable saves, and `Cube World Mod Launcher.exe --check` for both roles. Exercise the modified engine path with real gameplay, check replication with two clients, and check loading old saves for persistence changes.

```bat
python sdk\release.py --distribution "D:\builds\my-pack" --output "D:\releases\my-pack"
```

Distribute **Cube-World-Nova.zip** to players and server operators. Extract it into a fresh copy of each player's game installation and launch through the supplied scripts. Give **Nova-AI-Kit.zip** plus the Alpha source to the next AI author. The kit includes the matched runtime template, native SDK, source patches, build tools, and vendor archives.

### Living World model registrations

For a public pack with permanent model slots, put model-slots.tsv beside your mod.json. Each row contains the agreed unused appearance number, one literal tab, and the owner's relative model name. For example, your-mod/stone-lantern.cub names the file models/stone-lantern.cub in your-mod. Keep the rows and names assigned to released models. The native signed appearance limit is 32767. Existing public Longmere models occupy 2569 to 3283. The Living World successor reserves motion slots through 3339 and assigns slot 3340 to wollay-items/restored-artifact.cub and slots 3341–3343 to the three wollay-items Reedwake line states. The loader reports collisions and missing registered models.
