# Seed 2015 release comparison

Run commands from the workspace root. The build command compiles the clean 2.1.1 client in its own cache with one below-normal-priority compiler job. Its replacement executable, source receipt and generated QA patch stay in `.nova-work/baseline-211`. Each run copies the frozen release into a new disposable folder. The ordinary launcher loads the original mods.

```powershell
$comparison = 'Wollay Reconstruction/LivingWorld/tools/baseline211/compare.py'
python $comparison prepare
python $comparison build
python $comparison run old-natural
```

Create a normal new warrior and a new world with seed **2015** in the original menus. Record the natural arrival and ordinary attempts to walk out. Save and exit through the game. The resulting character can then be used for a separate road survey.

```powershell
python $comparison run old-survey --resume old-natural --scan
```

Enter the copied character and world. The survey looks for exposed `BlockRoad` terrain, from the loaded game, along uninterrupted parallel strips three blocks wide and at least sixteen blocks long. It excludes roofs, water and two-block cliffs. The report includes the direction, length, two endpoints and actual ground elevations. Streaming and movable objects can still affect an attempted walk. Save and exit this survey separately. Read `.nova-work/baseline-211/records/old-survey/roads.tsv`, choose a suitable numbered **data** row and start its staged counterpart.

```powershell
python $comparison run old-staged --resume old-natural --roads old-survey --row 1 --character 0
```

The staged run clones the saved world, edits only that character's saved XYZ position and retains the natural arrival in the parent save. Its `session.json` records the previous position, selected verified road and before/after character checksums. The first row is an example. Select a longer segment for sustained timing when one is present. Compare naturally reached destinations separately from these staged road-only samples.

Each run produces `walk.tsv` with raw frame durations, player position, feet material, camera, grounded status and loaded mesh radius. `display.tsv` records the actual resolution and render settings. A road walk should show feet material **11** across the measured segment. A blocked starting position still supplies evidence about the natural arrival. Use equivalent display settings and wait for mesh streaming to reach a steady radius before timing.

Normal input can come from the keyboard or the fixture file `records/<run>/input.txt`. Its ASCII line is an increasing integer ID, hold duration in milliseconds, mouse X and Y deltas in pixels, then zero or more action names from the current binding layout. For example, `101 1200 0 0 forward` holds the configured Move Forward button for 1.2 seconds. A newer `102 0 0 0` releases it. The game logs accepted controls in `accepted-input.tsv`. Mouse deltas use the player's actual sensitivity. `transactions.tsv` ties a landed fish receipt and its successful inventory pickup to the matching species and length on a sale. It includes the native price, merchant and balance after the transaction.
