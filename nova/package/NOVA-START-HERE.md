# Cube World Nova — Living World

The Player-Server ZIP contains the Windows client, dedicated server, launcher and runtime mods. The AI Kit embeds that exact ZIP under `distribution` alongside its portable source recipe. The Source ZIP contains the indexed build inputs. `SHA256SUMS.txt` lists the release files, and `PACK-FINGERPRINT.txt` identifies a multiplayer-compatible installation.

## Install and play

1. Extract the Player-Server ZIP and run its `Install-Living-World.ps1`, or put the standalone installer beside the numbered ZIP. A source kit with an embedded distribution uses its matching version. Supply an owned 2013 Alpha installation and a new destination. In a PowerShell window, run the command below with your paths.

   ```powershell
   powershell.exe -NoProfile -ExecutionPolicy Bypass -File ".\Install-Living-World.ps1" -Game "D:\Games\Cube World Alpha"
   ```

   The installer copies the required Alpha resources, verifies each distribution file and checks the installed multiplayer fingerprint before publishing the new folder. With only `-Game`, it creates `Play Nova <release version>` alongside the supplied game. Use `-Destination` for another new folder. The standalone installer picks the newest numbered Player-Server ZIP beside it. Use `-Distribution` to select an earlier ZIP. Existing installation folders are preserved. Fresh installations start with default settings and their own saves. The client requires the legacy DirectX End-User Runtime with x86 XAudio 2.7.

2. Open `Launch Modded Cube World.cmd` from the new installation, create a character and start a new world. Look for the local settlement and its central tower. Its seed, location and size determine the depth of its mine. The Crown Capital has its own continuing descent.
3. Install the same release with matching owned resources on the dedicated host and each player's computer. Write the chosen numerical world seed alone in `server.cfg` beside `NovaServer.exe`. Start `Launch Modded Server.cmd` there. Connect from the multiplayer menu to the host's reachable address on TCP port 12345. Type `q` in the server console to save and close. Keep using the same server installation path for that world.

## Rebuild from an extracted kit

Use Windows, Python 3.12 or later, Git, Visual Studio C++ with the x86 toolchain and redistributables, Windows SDK, CMake and Ninja. Launcher compilation also uses the x86 .NET Framework 4.x C# compiler. Supply the clean Infinite Cubes Alpha decompilation including Plasma and third-party source, plus an owned 2013 Alpha installation. The kit provides the SDK, launcher source, mod sources, native assets and ordered patches.

Choose a new output directory outside the inputs. Both the top-level release command and the SDK build use one below-normal-priority compiler job. The release builder verifies the indexed source, builds both hosts and their native mods, verifies the runtime receipts, writes the three archives and compares fingerprints in two independent extractions.

```bat
Build-Living-World.cmd --alpha "D:\source\Infinite-Cubes-main\alpha" --game "D:\Games\Cube World Alpha" --output "D:\artifacts\living-world-build"
```

### Exploring a new world

The first region has difficulty 1–4 and a personal ceiling of level 6. To raise that ceiling, travel at least 160 blocks along either map axis inside another region, staying at least 192 blocks from its boundary. Each distinct interior grants four more levels. The character keeps that discovery across visits. Nineteen additional interiors give a ceiling of 82. XP that would carry a character beyond their current ceiling is discarded. The Crown admits characters from level 80.

The world map uses the geographic center as its origin. The regional roads converge on the Crown approaches. At the far end are the canal quays, workshops and spire court. The Scar stair lies beneath the court.

### Special items and fishing

Everything worn in the special-item slot uses the same key as Alpha's hang glider and boat: **G** by default, listed as "Use special item" in Options > Controls and rebindable there. R stays the key for talking, trading and using objects, and E picks up. When a pickup lies at your feet while you face someone or something, the reticle names both keys.

- **Split-cane Rod**. Aim at water and press G to cast. Wait for the cork to dip, then strike with G or the prompted R. Keep the fish inside the band until the catch meter fills. Hold to lift the band and release to let it sink. Tap to hover. Ctrl+G cuts the line. Pick up a landed fish with E.
- **Wood Boat:** press G in the water to board. Afloat, tap G to step out, or hold it to cast the handline. During a catch, hold G to lift the band and release to let it sink. Ctrl+G cuts the line. With no line out, Shift+G lowers or raises the stone anchor when its rope can reach bottom. Release the helm over deep water to drift. Swimming and Boat Driving train active rowing.
- **Hang Glider:** press G at a ledge to open it. In flight, tap G to close it, or hold G to spread the net over a sky shoal. A tug at the rim is the moment to draw the net in with G.
- **Reed Pipe:** press G to play. Face a keeper or another traveler and press G to learn their tune. R still talks to them.
- **Traveler's Camp Roll:** stand still on open ground and press G to pitch camp.
- **Cliff Hook**. Aim at rock, a trunk or leaves and press G. Steer to swing. Hold Space to shorten the rope and release Space to coast. Press G again, attack or dodge to detach.
- **Votive Wing**. Press and release G in the air to wing-surge. Shift with the weapon-art key still works.
- **Traveler's Oath:** face a keeper or sponsor and press G to swear or retire. The keeper asks again before the oath binds. R still talks.

### Mining and inlays

Look for a raised, stepped vein on an exposed rock face. A glint alone can be decoration. Use a pickaxe and watch for a flash and spreading cracks. The damage fades after 20 seconds without another hit.

At a customization bench, pick worn gear from **Equipped** on the left or choose a piece in your bag. Choose a weapon infusion in the cube editor. Check the ingredients and cost, put the colored cubes on the weapon, then apply the upgrade.

### Party expeditions

Gathering jobs list the floor and its underground biome separately from the town where you return the goods. Look beside the entrance path. Only one party member needs to turn the job in. That player receives the reward.

Leave together for a fresh dungeon visit. If someone stays behind, the current visit continues. Solved puzzles and one-time rewards carry over.

Controls saved by 2.2.15 still load. The retired fishing key (F9) falls back to G, and any other binding that no longer fits returns to its default. F1 shows the current keys.

### Returning to an existing world

To bring earlier progress forward, first close the old client and dedicated server. Back up the old installation, then copy its `Save` directory and `nova/state` directory, when present, to the freshly installed version before starting it. Keep each server's `server.cfg` with its own world. The installer starts fresh by default. A town with saved evidence of its original six-floor mine keeps that layout. Evidence includes saved underground zone data, mine clears or surveys, accepted or completed guild jobs, and a hired partner from that town. Other towns in the same world use size-based depths if their settlement layout supports town mines. A visit that left no saved trace cannot identify an old mine.

## Edit the source

Read `sdk/AUTHORING.md` for the pack format and `package/nova/AI-MODDING.md` for the script API. `recipe/pack.json` records patch order and native targets. Neighborhood generation, residents, speaker rendering, the Rune Grove art, and the build's other extensions are located through their recipe entries. Edit the portable recipe and its runtime sources for a follow-up mod. The exact first-gate release cases and the historical reference index are in `RELEASE-MANIFEST.md` and `reference-index.md`. `NEIGHBORHOOD-ROUTE.md` contains the optional test route.

`Build-Living-World.cmd` verifies the published source fingerprints. To build your own edited recipe, invoke the included SDK directly in a separate extraction:

```bat
sdk\Build.cmd --alpha "D:\source\Infinite-Cubes-main\alpha" --pack "recipe\pack.json" --work "D:\artifacts\my-mod-work" --output "D:\artifacts\my-mod-build"
```

Give peers your newly built distribution so the launcher can compare matching multiplayer fingerprints.

For new NPC interactions, see `recipe/mods/wollay-quests/quest_ui.lua` and the engine patch `03-nearby-speech.patch`. On the client, `nova.speak(actorId, words, deliberate)` takes the current actor's network ID and returns whether the native speech slot accepted the line. Set the last argument for a deliberate interaction. Call once per spoken turn. `nova.interaction_focus()` returns the selected creature ID, false when another interface or object owns the interaction, or nil when the reticle is free. Use `nova.interaction_hint(words)` for a current-frame crosshair action and `nova.heard_rumors()` when the player opens their notes. The settlement's weather, resident actions, stock and barter live in the shared authority code.

## Reproduce the lightweight checks

From the extracted kit, the following command validates the recipe and leaves inspectable patched files in a new scratch directory. Use the original Alpha include directory as the fallback for headers outside the patch list.

```bat
python tests\check_composition.py --pack recipe\pack.json --alpha "D:\source\Infinite-Cubes-main\alpha" --sdk sdk --scratch "D:\artifacts\ward-check"
```

From an x86 Visual Studio developer prompt, run the standalone fixtures on that composed directory. The runner uses temporary files and runs one check at a time. Supply Lua 5.4 and the exact release Ninja build directory for the script, database and native gameplay checks.

```bat
python tools\run_fixtures.py --composed "D:\artifacts\ward-check" --alpha "D:\source\Infinite-Cubes-main\alpha" --lua "D:\tools\lua54.exe" --server-build "D:\artifacts\x86\build"
```

The runner finds the materialized mods under `recipe\mods`. For another recipe, supply `--mods` with its materialized mods directory. It checks the production rules, saved records, speech timing, registered Lua callbacks and authored asset bytes. Each check reports passed, failed or unverified. Exit code 0 indicates all checks passed, 1 indicates a failure and 2 indicates an unmet prerequisite or an unchecked fixture. The live gameplay criteria are in `ACCEPTANCE.md`.
