"""Run Living World's standalone source, asset and script fixtures in serial."""
import argparse
from collections import Counter
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile


ROOT = Path(__file__).resolve().parents[1]
TESTS = ROOT / "tests"
# Each executable below has one console-only main; generated-method fixtures use their drivers.
NATIVE = (
    "ward_geometry", "folded_gorges", "ward_ore_shift", "market_routines", "regional_freight", "crown_roads", "crown_boroughs", "fishing", "vertical_routes", "scar_depths",
    "weather_cycle", "legend_routes", "pilgrim_roads", "omens", "journey_combat", "old_voices",
    "ecology_ambience", "roost_visitors", "inland_ford", "memorial_footing", "hud_draws", "field_sound", "field_sky", "local_discoveries", "camp_music", "block_history", "cavern_routes", "cavern_traps", "stillwater_ferry", "airship_frame", "typefoundry", "pitch_court", "ash_archive", "rescue_book",
)
DRIVERS = {"inn_speech": True, "companions": True, "traveling_camp": True, "legacy": False,
           "legacy_layout": True, "traveler_identity": True, "ground_item_render": True}
SCRIPT = ("quiet_hud", "release_hud_controls", "chronicle", "chronicle_callbacks", "quest_costumes", "eavesdrop")
# Operator tools have separate entry points and require live or captured game state.
OPERATOR_TOOLS = ("walk_survey.py", "stage_expeditions.py", "debug_disposable_client.py", "symbolize_release.py")


def executable(name):
    if not name:
        return None
    if Path(name).is_file():
        return str(Path(name).resolve())
    return shutil.which(str(name))


def x86_compiler(work):
    cl = shutil.which("cl")
    if not cl:
        return None, "open an x86 Visual Studio developer prompt"
    probe = work / "toolchain.cpp"
    probe.write_text('#include <windows.h>\n#ifndef _M_IX86\n#error x86 required\n#endif\n', encoding="ascii")
    try:
        result = subprocess.run([cl, "/nologo", "/Zs", str(probe)], cwd=work, capture_output=True)
    except OSError as exc:
        return None, f"MSVC could not run ({exc})"
    if result.returncode:
        return None, "x86 MSVC and Windows SDK headers are required"
    return cl, None


def check_grove(work, mods):
    output = work / "grove-models"
    subprocess.run([sys.executable, "-B", str(ROOT / "tools/grove_models.py"), "--out", str(output)], check=True, cwd=work)
    expected = mods / "wollay-quests/models"
    actual = sorted(p.name for p in output.glob("*.cub"))
    inventory = sorted([p.name for p in expected.glob("zz-grove-*.cub")] + ["thorn.cub", "runestone.cub"])
    if len(actual) != 11 or actual != inventory:
        raise ValueError("Grove model inventory differs from the shipped eleven pieces")
    for name in actual:
        if (output / name).read_bytes() != (expected / name).read_bytes():
            raise ValueError(f"Grove model bytes differ in {name}")
    print("Eleven Grove models reproduced byte for byte.", flush=True)


def run(args):
    composed, alpha = args.composed.resolve(), args.alpha.resolve()
    valid_sources = (composed / "src/cube/World.cpp").is_file() and (alpha / "plasma/include").is_dir()
    if args.mods:
        mods = args.mods.resolve()
    elif (ROOT / "recipe/mods").is_dir():
        mods = ROOT / "recipe/mods"
    else:
        mods = composed.parent / "recipe/mods"
    mods_reason = None if (mods / "wollay-quests").is_dir() else "supply the materialized recipe/mods with --mods"
    lua = executable(args.lua) if args.lua else executable("lua54") or executable("lua5.4") or executable("lua")
    lua_reason = None
    if not lua:
        lua_reason = "supply a stock Lua 5.4 interpreter with --lua"
    else:
        try:
            version = subprocess.run([lua, "-e", "assert(_VERSION=='Lua 5.4')"], capture_output=True)
            if version.returncode:
                lua_reason = f"the Lua 5.4 version probe failed (exit code {version.returncode})"
        except OSError as exc:
            lua_reason = f"Lua could not run ({exc})"
    sqlite = args.sqlite_lib.resolve() if args.sqlite_lib else None
    results = []

    def record(label, action, missing=None):
        if missing:
            result, detail = "UNVERIFIED", missing
        else:
            print(f"Checking {label}", flush=True)
            try:
                action()
            except subprocess.CalledProcessError as exc:
                result, detail = "FAILED", f"exit code {exc.returncode}"
            except (OSError, ValueError) as exc:
                result, detail = "FAILED", str(exc)
            else:
                result, detail = "PASSED", ""
        results.append(result)
        print(f"{result:<10} {label}" + (f" ({detail})" if detail else ""), flush=True)

    with tempfile.TemporaryDirectory(prefix="nova-serial-fixtures-") as scratch:
        work = Path(scratch)
        compiler, native_reason = x86_compiler(work) if valid_sources else (
            None, "supply the composed source and original Alpha directories")
        includes = ["/I" + str(p) for p in (composed / "include", alpha / "include", alpha / "plasma/include")]
        def native(name, additional_sources=()):
            exe = work / (name + ".exe")
            subprocess.run([compiler, "/nologo", "/std:c++17", "/EHsc", "/DNOMINMAX", "/UNDEBUG",
                            *includes, str(TESTS / (name + ".cpp")), *map(str,additional_sources), "/Fe:" + str(exe)], check=True, cwd=work)
            subprocess.run([str(exe)], check=True, cwd=work)

        for name in NATIVE:
            if name=="inland_ford" and valid_sources and not (composed/"src/cube/RiverIce.inl").is_file():
                print(f"SKIPPED    {name} (earlier engine source)", flush=True)
                continue
            if name == "hud_draws":
                if valid_sources and not (composed / "plasma/include/plasma/TextDrawAudit.h").is_file():
                    print(f"SKIPPED    {name} (earlier engine source)", flush=True)
                    continue
                record(name, lambda: native(name, ("/I" + str(composed / "plasma/include"),)), native_reason)
                continue
            if name=="field_sound" and valid_sources and not (composed/"include/cube/FieldSound.h").is_file():
                print(f"SKIPPED    {name} (earlier engine source)", flush=True)
                continue
            if name=="memorial_footing" and valid_sources and not (composed/"src/cube/MemorialFooting.inl").is_file():
                print(f"SKIPPED    {name} (earlier engine source)", flush=True)
                continue
            if name=="roost_visitors" and valid_sources and not (composed/"src/cube/WhisperRoost.inl").is_file():
                print(f"SKIPPED    {name} (earlier engine source)", flush=True)
                continue
            required_header={"folded_gorges":"FoldedGorges.h","regional_freight":"RegionalFreight.h","airship_frame":"AirshipSnapshot.h","typefoundry":"Typefoundry.h","pitch_court":"PitchCourt.h"}.get(name)
            if required_header and valid_sources and not (composed/"include/cube"/required_header).is_file():
                print(f"SKIPPED    {name} (earlier engine source)", flush=True)
                continue
            record(name, lambda name=name: native(name), native_reason)
        grove_header = composed / "include/cube/WollayGrovePortal.h"
        if grove_header.is_file() and "groveArrivalPads" in grove_header.read_text(encoding="utf8"):
            record("archival_actor_fits", lambda: native("archival_actor_fits"), native_reason)
        worker_header=composed/"include/Thread.h"
        if valid_sources and worker_header.is_file() and "JoinThread(" in worker_header.read_text(encoding="utf-8"):
            record("joinable_workers", lambda: native("joinable_workers",(composed/"src/Thread.cpp",)),native_reason)
        for name, needs_alpha in DRIVERS.items():
            args_py = [sys.executable, "-B", str(TESTS / ("check_" + name + ".py")), "--composed", str(composed)]
            if needs_alpha:
                args_py.extend(("--alpha", str(alpha)))
            missing = native_reason
            if name == "legacy_layout":
                if args.server_build:
                    args_py.extend(("--server-build", str(args.server_build.resolve())))
                elif sqlite and sqlite.is_file():
                    args_py.extend(("--sqlite-lib", str(sqlite)))
                else:
                    missing = "supply the x86 Ninja build with --server-build"
            record(name, lambda cmd=args_py: subprocess.run(cmd, cwd=work, check=True), missing)

        def script(cmd):
            return subprocess.run(cmd, check=True, cwd=work)
        record("expedition_navigation", lambda: script([sys.executable, "-B", str(TESTS / "expedition_navigation.py")]))
        record("settlement_charts", lambda: script([sys.executable, "-B", str(TESTS / "check_settlement_charts.py")]))
        for name in SCRIPT:
            record(name, lambda name=name: script([lua, str(TESTS / (name + ".lua")), str(mods)]), lua_reason or mods_reason)
        if mods and (mods / "wollay-quests/archival_yards.lua").is_file():
            record("archival_berths", lambda: script([lua, str(TESTS / "archival_berths.lua"), str(mods)]), lua_reason or mods_reason)
        record("grove_art", lambda: check_grove(work, mods), mods_reason)
        record("stillwater_punt_asset", lambda: script([sys.executable, "-B", str(Path(__file__).with_name("stillwater_punt.py")),
                   "--check", "--output", str(mods / "zz-nova-fieldcraft" / "models")]), mods_reason)
        if (composed / "include/cube/PitchCourt.h").is_file():
            record("archive_flues", lambda: script([sys.executable, "-B", str(Path(__file__).with_name("archive_flues.py")),
                                      str(mods / "lantern-vale/assets/db/data2.db"), "--check",
                                      *([] if (composed/"include/cube/BellCasting.h").is_file() else ["--old-flues-only"]),
                                      *(["--witness"] if (composed/"src/cube/WitnessRegister.inl").is_file() else [])]), mods_reason)
        if (composed / "include/cube/Typefoundry.h").is_file():
            record("typefoundry_castings", lambda: script([sys.executable, "-B", str(Path(__file__).with_name("typefounder_models.py")),
                                              "--check", "--output", str(mods / "zz-nova-fieldcraft" / "models")]), mods_reason)
        if (composed/"include/cube/ScarWorks.h").is_file():
            record("scar_work_models", lambda: script([sys.executable, "-B", str(Path(__file__).with_name("scar_work_models.py")),
                "--check","--output",str(mods/"zz-nova-fieldcraft"/"models")]), mods_reason)
        if (composed / "include/cube/LowerCourtTools.h").is_file():
            record("lower_workings_tools", lambda: script([sys.executable, "-B", str(Path(__file__).with_name("lower_workings_tools.py")),
                "--output", str(mods / "zz-nova-fieldcraft/models"), "--check"]), mods_reason)
        record("fieldcraft_assets", lambda: script([sys.executable, "-B", str(TESTS / "fieldcraft_assets.py"),
            "--engine", str(composed), "--models", str(mods / "zz-nova-fieldcraft/models")]),
            mods_reason or (None if valid_sources else "supply the composed source"))
        server_build = (args.server_build or (composed.parent / "build")).resolve()
        shader_header = composed / "include/cube/CubeShader.h"
        if shader_header.is_file() and "applyInterfaceModel" in shader_header.read_text(encoding="utf8"):
            shader_object = server_build / "CMakeFiles/Cube.dir/src/cube/CubeShader.cpp.obj"
            missing = native_reason or (None if shader_object.is_file() else "supply the matched client build's CubeShader object")
            record("interface_models", lambda: native("interface_models", ("/MD", shader_object, "d3d9.lib", "user32.lib")), missing)
        guard_header=composed/"include/cube/CavernGuard.h"
        rotations=guard_header.is_file() and "NOVA_CAVERN_GUARD_ROTATIONS" in guard_header.read_text()
        linked=["fieldcraft_recipes","cavern_pressure","actor_names","inn_worksite"]
        if rotations:linked.append("cavern_duel")
        if (composed/"include/cube/CrownShop.h").is_file():linked.append("crown_shops")
        if (composed/"include/cube/CrownGatehouse.h").is_file():linked.append("cottage_and_gatehouse")
        if (composed/"include/cube/GuildSurveyFinds.h").is_file():linked.append("zone_furnishing_replay")
        if (composed/"src/cube/RetiredLivelihood.inl").is_file():linked.append("retired_travelers")
        world_cases = ["aquatic_habitat", "fieldcraft_surface_survey", "boat_socket_interval", "shoal_recovery", "sky_net_landing", "earth_eruption"]
        cave_source=composed/"src/cube/WollayCaves.cpp"
        if cave_source.is_file() and "const bool springer=" in cave_source.read_text(encoding="utf-8"):
            world_cases.append("cinder_bank")
        if (composed/"src/cube/FoundryPump.inl").is_file():
            world_cases.append("foundry_pump")
        if (composed/"include/cube/BeaconBoundary.h").is_file():world_cases.append("beacon_wildlife")
        if (composed/"include/cube/ShoreBanks.h").is_file():world_cases.append("shore_life")
        if (composed/"include/cube/FoldedGorges.h").is_file():world_cases.append("town_arrival")
        if (composed/"include/cube/HamletGateYards.h").is_file():world_cases.append("hamlet_gate_yards")
        if "hasSmithyPassage" in (composed/"include/cube/WollayWard.h").read_text(encoding="utf-8"):
            world_cases.append("smithy_passage")
        if (composed/"src/cube/AccordSupper.inl").is_file():world_cases.append("accord_pantry")
        if (composed/"src/cube/StreetWatch.inl").is_file():world_cases.append("working_street")
        if (composed/"include/cube/TownHouseLanes.inl").is_file():world_cases.append("household_lanes")
        if (composed / "include/cube/WollayWagonWitness.h").is_file():
            world_cases.append("wagon_witnesses")
        if (composed/"include/cube/BasinCraft.h").is_file():world_cases.append("basin_workings")
        if (composed/"include/cube/MineCounter.h").is_file():world_cases.append("mine_counters")
        if (composed/"include/cube/ScarAtlas.h").is_file():world_cases.append("scar_pages")
        if (composed/"include/cube/ScarWorks.h").is_file():world_cases.append("scar_crews")
        if (composed/"src/cube/WitnessRegister.inl").is_file():world_cases.append("witness_register")
        if (composed/"include/cube/PartyStrikes.h").is_file():world_cases.append("party_contacts")
        server_header=composed/"include/cube/Server.h"
        if server_header.is_file() and "PacketTravelerReady" in server_header.read_text():
            world_cases.append("traveler_arrival")
        guild_header=composed/"include/cube/TownGuild.h"
        if guild_header.is_file() and "DeskDisplay" in guild_header.read_text():world_cases.append("guild_workshops")
        if (composed/"include/cube/RedWatch.h").is_file():world_cases.append("red_watch")
        if (composed/"src/cube/WollayOmens.cpp").is_file() and "openWindLane" in (composed/"src/cube/WollayOmens.cpp").read_text():
            world_cases.append("windglass_clear")
        wild_companion = composed / "include/cube/WildCompanion.h"
        if wild_companion.is_file():
            world_cases.append("pond_companion")
            if "updateCompanionBond" in wild_companion.read_text(encoding="utf-8"):
                world_cases.append("companion_expedition")
        meals = (composed / "include/cube/TravelCamp.h").read_text(encoding="utf-8")
        hook = (composed / "include/cube/WollayJourney.h").read_text(encoding="utf-8")
        if "CampSupper" in meals and "restoreHollowHook" in hook:
            world_cases.append("hook_and_supper")
        ecology_source = composed / "src/cube/WollayEcology.cpp"
        omen_source = composed / "src/cube/WollayOmens.cpp"
        if (ecology_source.is_file() and omen_source.is_file() and
                "woodlandPitch" in ecology_source.read_text() and "growOrchard" in omen_source.read_text()):
            world_cases.append("woodland_footing")
        if (composed/"src/cube/World.cpp").is_file() and "trailSupply(" in (composed/"src/cube/World.cpp").read_text():
            linked.append("trail_supplies")
        linked.extend(world_cases)
        for scenario in linked:
            command = [sys.executable, "-B", str(TESTS / "check_fieldcraft_recipes.py"),
                       "--composed", str(composed), "--server-build", str(server_build), "--scenario", scenario]
            missing = native_reason or (None if (server_build / "build.ninja").is_file() else "supply the x86 server build")
            if scenario in world_cases:
                if args.installed:
                    command.extend(("--world-assets", str(args.installed.resolve())))
                else:
                    missing = "supply the owned-resource play directory with --installed"
            record(scenario, lambda cmd=command: script(cmd), missing)
        def run_driver(name, *parameters):
            script([sys.executable, "-B", str(TESTS / name), *(str(p) for p in parameters)])
        record("tide_seam", lambda: run_driver("check_tide_seam.py", "--composed", composed,
               "--models", mods / "zz-nova-fieldcraft/models"), native_reason or mods_reason)
        baseline = args.legacy_save and args.legacy_save.resolve()
        missing_save = None if baseline else "supply the original 2.1.1 test save with --legacy-save"
        record("landscape_files", lambda: run_driver("check_landscape_files.py", baseline / "map_alder.db"), missing_save)
        record("region_transactions", lambda: run_driver("check_region_transactions.py", "--composed", composed,
               "--world", baseline / "world_alder.db", "--bundled-lib", sqlite),
               missing_save or native_reason or (None if sqlite else "supply the x86 SQLite library"))
        old_inputs = all((args.installed, baseline, args.recovery_save, args.plan))
        record("old_launch", lambda: run_driver("check_old_launch.py", "--build", server_build,
               "--install", args.installed.resolve(), "--baseline", baseline,
               "--intermediate", args.recovery_save.resolve(), "--plan", args.plan.resolve()),
               native_reason or (None if old_inputs else "supply --installed, --legacy-save, --recovery-save and --plan"))

        record("travel_art", lambda: script([sys.executable, "-B", str(TESTS / "travel_art.py"), "--mods", str(mods)]), mods_reason)
        record("camp_audio", lambda: script([sys.executable, "-B", str(TESTS / "camp_audio.py"),
                                             "--mods", str(mods), "--composed", str(composed)]),
               mods_reason or (None if valid_sources else "supply the composed source"))
        if (composed/"include/cube/FieldMusic.h").is_file():
            record("field_score_assets", lambda: script([sys.executable, "-B", str(TESTS/"field_score_assets.py"),
                   "--mods", str(mods)]), mods_reason)
        zone_types=composed/"include/cube/Zone.h"
        if zone_types.is_file() and "PlantInnRoadMap" in zone_types.read_text(encoding="utf8"):
            record("wayside_inn_art",lambda: script([sys.executable, "-B", str(TESTS/"wayside_inn_art.py"),
                   "--mods",str(mods)]),mods_reason)
        field_anatomy = composed/"include/cube/FieldAnatomy.h"
        if field_anatomy.is_file() and "NOVA_FITTED_FIELD_SHELLS" in field_anatomy.read_text(encoding="utf8"):
            record("fitted_field_shells", lambda: script([sys.executable, "-B", str(TESTS/"fitted_field_shells.py"),
                   "--composed", str(composed), "--mods", str(mods), "--installed", str(args.installed.resolve())]),
                   mods_reason or (None if args.installed else "supply the installed Alpha resource database"))
        legend_sounds = composed/"include/cube/WollayLegends.h"
        if valid_sources and legend_sounds.is_file() and "CloudWhaleSong" in legend_sounds.read_text(encoding="utf-8"):
            record("native_sound_bank", lambda: script([sys.executable, "-B", str(TESTS / "native_sound_bank.py"),
                   "--composed", str(composed), "--mods", str(mods), "--installed", str(args.installed.resolve())]),
                   mods_reason or (None if args.installed else "supply an installed copy with the owned sound database"))

        covered = {name + ".cpp" for name in (*NATIVE, *DRIVERS)}
        covered |= {"check_" + name + ".py" for name in DRIVERS}
        covered |= {name + ".lua" for name in SCRIPT}
        covered.add("archival_berths.lua")
        covered |= {"party_contacts.cpp", "check_composition.py", "travel_art.py", "camp_audio.py", "fieldcraft_assets.py", "check_fieldcraft_recipes.py", "fieldcraft_recipes.cpp", "cavern_pressure.cpp", "actor_names.cpp", "inn_worksite.cpp"}
        covered.update(("traveler_arrival.cpp","beacon_wildlife.cpp","shore_life.cpp"))
        covered.update(("native_sound_bank.py", "field_score_assets.py", "fitted_field_shells.py", "wayside_inn_art.py"))
        covered.add("joinable_workers.cpp")
        covered.update(name + ".cpp" for name in linked)
        covered.update(("tide_seam.cpp","check_tide_seam.py","check_landscape_files.py","region_sqlite.cpp",
                        "check_region_transactions.py","old_launch.cpp","check_old_launch.py"))
        covered.update(OPERATOR_TOOLS)
        covered.update(("cinder_bank.cpp","foundry_pump.cpp"))
        covered.add("interface_models.cpp")
        covered.add("archival_actor_fits.cpp")
        covered.update(("mine_counters.cpp","basin_workings.cpp","scar_crews.cpp","witness_register.cpp","scar_pages.cpp","expedition_navigation.py","check_settlement_charts.py","cavern_duel.cpp","retired_travelers.cpp","zone_furnishing_replay.cpp","pond_companion.cpp","companion_expedition.cpp","hook_and_supper.cpp","woodland_footing.cpp","trail_supplies.cpp","crown_shops.cpp","red_watch.cpp","windglass_clear.cpp","guild_workshops.cpp"))
        for f in sorted(TESTS.iterdir()):
            if f.suffix in {".cpp", ".lua", ".py"} and f.name not in covered:
                record(f.name, None, "fixture has no registered standalone command")
    counts = Counter(results)
    print(f"{counts['PASSED']} passed, {counts['FAILED']} failed, {counts['UNVERIFIED']} unverified.")
    return 1 if counts["FAILED"] else 2 if counts["UNVERIFIED"] else 0


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--composed", type=Path, required=True)
    parser.add_argument("--alpha", type=Path, required=True)
    parser.add_argument("--mods", type=Path, help="Materialized recipe/mods; detected in extracted kits")
    parser.add_argument("--lua", help="Path or name of stock Lua 5.4")
    parser.add_argument("--sqlite-lib", type=Path, help="Optional x86 SQLite library")
    parser.add_argument("--server-build", type=Path, help="Compiled Ninja build directory for the native fieldcraft recipe fixture")
    parser.add_argument("--installed", type=Path, help="Matched playable copy with the owned game resources")
    parser.add_argument("--legacy-save", type=Path, help="Original seed 2015 2.1.1 save directory")
    parser.add_argument("--recovery-save", type=Path, help="Previously played copy carrying the earlier arrival recovery")
    parser.add_argument("--plan", type=Path, help="The playtest launcher's text plan for the installed runtime")
    try:
        sys.exit(run(parser.parse_args()))
    except (OSError, ValueError) as error:
        parser.exit(2, f"UNVERIFIED  {error}\n")
