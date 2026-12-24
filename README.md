# Cube World Nova

> [!IMPORTANT]
> **Disclaimer: the very large majority of this project was created with AI assistance.** That covers the code, the models, the music and sounds, the writing, and this page.

Cube World Nova is a large fan-made expansion for **Cube World Alpha** (the 2013 release). It keeps the look and feel of the Alpha and grows it into a fuller, living world: more to find, more to do, more people to meet, and more ways to play together.

Nova is a patcher. **This repository contains none of Cube World's game files**: no data, models, sounds or music, and none of its original programs. You need your own copy of Cube World Alpha. Nova takes the game data it needs from your copy and ends up in a folder of its own. Your original game is left untouched.

> Nova is an unofficial fan project. It is not affiliated with or endorsed by Picroma. Cube World is the work of Wolfram von Funck and Picroma.

This repository is a fork of [Infinite Cubes](https://github.com/coremaze/Infinite-Cubes), coremaze's decompilation of Cube World. Nova is built on that work and would not exist without it. Its original README is kept as [INFINITE-CUBES.md](INFINITE-CUBES.md).

## What Nova adds

Nova is still growing, so this is a list of the kinds of things it adds rather than a full tour. The rest is better found by playing.

- **A living world.** Settlements of many sizes, from small hamlets to great capitals, with people who have homes, trades and daily lives.
- **Places to explore.** New landmarks and points of interest on the surface, and much deeper and more varied caves and dungeons below it.
- **Roads and travel.** Roads that connect the world, and new ways of getting around it.
- **Quests and guilds.** Requests from the people you meet, work from guilds, and rewards for helping out.
- **Combat.** New abilities, weapon moves and effects, more varied enemies and bosses, and arenas for those who want a fight.
- **Items and crafts.** New gear, special items, weapon customization, and crafts and pastimes such as fishing, cooking and camping.
- **Characters and companions.** More choices when creating a character, plus pets, mounts and people you can hire.
- **Shops and trade.** Shops with their own keepers and wares, markets, and an economy that uses the game's own coins.
- **Sights and sounds.** An original adaptive soundtrack, new sound effects, and improved lighting, shadows, water and weather.
- **Interface.** A better map, controller support, rebindable keys, and translations into many languages.
- **Multiplayer.** Easier hosting, a standalone dedicated server, and fights that scale with the size of the party.
- **Modding.** A mod loader with a Lua scripting API and a native SDK, so Nova itself can be extended.

## Skills and interface

You earn two class points for each level after level 1. At level 20 you have 38 to share between your class and your active specialization. Each rank costs one point. Spend 20 in a tree to reach its ultimate at level 20. You can train past the old rank limits for smaller gains. Click a learned skill to train it again, or drag it to a key. The six general trees still grow through practice.

When you open an older character, class ranks within the new budget stay in place. If the old build spent more, you get a free class reset and can reassign the new total. General practice and ranks are separate.

Choose **Vanilla** in the interface settings for the Alpha inventory and facing equipment columns. The Skills screen keeps the specialization icons, four ability keys and travel skills on the left. Select a specialization, class or character skill group to see its full tree on the adjoining page. Use **Learn** to confirm changes and **Set I** or **Set II** to switch loadouts.

## Requirements

- Windows 10 or 11.
- Your own copy of Cube World Alpha (2013). Nova uses the original files `data1.db` through `data4.db` and does not require or copy `db.dat`.
- The legacy [DirectX End-User Runtime (June 2010)](https://www.microsoft.com/en-us/download/details.aspx?id=8109), which provides the audio component the Alpha uses.

## Install

You need a vanilla Cube World Alpha folder and this download. Nothing else.

1. **Download this repository**: the green **Code** button, then **Download ZIP**, and extract it.
2. **Drag everything from the download into your Cube World Alpha folder**, the one that holds `Cube.exe` and `data1.db`. Dragging the whole folder in works just as well.
3. **Run `Install Nova.cmd`.**

It takes about a minute. The installer makes a `Play Nova` folder inside your Cube World Alpha folder, copies Nova and the game data it needs into it, and rebuilds a set of models from your own game (see [Models based on the game's own models](#models-based-on-the-games-own-models)). Nothing is installed anywhere else, and nothing in your original game is changed.

To play, start `NovaCube.exe` in `Play Nova`, create a character and begin a new world. `NovaServer.exe` is the dedicated server. `nova\docs\NOVA-START-HERE.md` in the same folder covers controls, special items, and how to carry an earlier Nova world forward. Windows may ask you to confirm the first start, because the programs are not signed.

When a newer build is available, click **Update** in the bottom-left corner of the title screen. The game closes and starts the updater. You can also run **Update Nova.exe** directly in **Play Nova**. Close any server running from that folder so the update can finish. It checks GitHub for a newer prebuilt package, verifies the files and rebuilds models using your local Alpha data. Your characters, worlds, maps and settings stay in place. If an update is interrupted, run the same file again to recover. Everyone joining a server should use the same build.

After a successful update, Nova reopens automatically. If you are upgrading from an older updater, open **NovaCube.exe** once after that update. This installs the new updater for future releases.

For the new region, see [A first evening in Moonlit Glades](nova/Moonlit-Glades.md).

### Playing together

Everyone who plays together must run the same Nova build: the game compares a fingerprint of the installed files and refuses a mismatch instead of failing in play. Everyone who installs the same download has the same build, and the installer tells you so at the end. A group can host from inside the game, or run `NovaServer.exe` for a dedicated server.

### Building from the source instead

The programs in `nova/prebuilt/` are compiled from the source in `alpha/`. To compile them yourself you need [Python](https://www.python.org/downloads/) 3.12 or later and [Visual Studio](https://visualstudio.microsoft.com/downloads/) 2022 or later with the "Desktop development with C++" workload. Then run `nova\Build-From-Source.cmd`. It makes the same `Play Nova` folder, in roughly a quarter of an hour on a recent computer. A build you compile yourself is not identical to the published one, so it cannot join players who use the published build.

## Models based on the game's own models

Many creatures and items in Nova are recolours or edits of models that come with Cube World Alpha. Those shapes belong to the game, so they are not in this repository. `nova/vanilla-models/` holds only Nova's changes to them: which game model each one starts from, and which voxels Nova recoloured, removed or added. The installer rebuilds the finished models from your own `data1.db` and checks every one against a recorded SHA-256.

## Working on the source

`alpha/` is the game's source with Nova's changes in place, so it can be read, compared with Infinite Cubes and changed like any other fork. To write your own mod for Nova without touching the engine, start with `nova/package/nova/AI-MODDING.md` and `nova/sdk/AUTHORING.md`.

## What is in this repository

| Path | Contents |
| --- | --- |
| `alpha/` | The Cube World Alpha source from Infinite Cubes, with Nova's engine changes. `alpha/nova-engine/` is the engine side of the mod loader. |
| `nova/mods/` | Nova's content packs: scripts, models, sounds, music and translations. `nova/pack.json` lists them in load order. |
| `nova/vanilla-models/` | Nova's changes to models that come from the game. |
| `nova/sdk/` | The build tools, the launcher source and the authoring guide. |
| `nova/package/` | Files copied into every build as they are: the Lua API reference, the modding guides and third-party licence texts. |
| `nova/tools/` | The build and model restore tools, and the scripts that generate Nova's models, sounds and other assets. |
| `nova/prebuilt/` | Nova's programs, compiled from `alpha/`, and the list of files that make up a finished install. |
| `nova/setup/` | The installer that `Install Nova.cmd` runs. |
| `nova/tests/` | File-based checks and fixtures for the content and the game rules. |
| `Install Nova.cmd` | Installs Nova into a `Play Nova` folder inside your Cube World Alpha folder. |
| `nova/Build-From-Source.cmd` | For developers: compiles Nova from this repository and your own game. |
| `plasma/`, `release/` | The other parts of Infinite Cubes, unchanged. Nova does not use them. |

## Credits and legal

- Thanks to [coremaze](https://github.com/coremaze) for the [Cube World System Time Overflow Fix](https://github.com/coremaze/Cube-World-System-Time-Overflow-Fix). Nova uses the same idea in the client and server. A monotonic clock counts milliseconds from startup, so long Windows uptime no longer affects the game timer. No separate DLL is required.

- Cube World is © Picroma. This repository contains none of its original programs, data files, models, sounds or music. The programs in `nova/prebuilt/` are Nova's, compiled from the source in `alpha/`; they do nothing without the data files of your own copy of the game. The sounds, music, images and translations here were made for Nova, and so were the models stored here. Models that build on the game's own are stored only as Nova's changes and are completed from your copy of the game.
- This repository is a fork of the [Infinite Cubes](https://github.com/coremaze/Infinite-Cubes) decompilation by coremaze, and all credit for the decompilation goes to that project. `alpha/` is its Cube World Alpha source with Nova's changes; `plasma/` and `release/` are unchanged. As that project says, you must own the game to use it.
- The soundtrack was written for Nova and rendered with FluidSynth using the MuseScore General SoundFont.
- Bundled third-party components keep their own licences: Lua, zlib, FreeType, libogg, libvorbis and pugixml (texts in `nova/package/nova/licenses/`), and the Fusion Pixel font under the SIL Open Font License (text beside the fonts).
