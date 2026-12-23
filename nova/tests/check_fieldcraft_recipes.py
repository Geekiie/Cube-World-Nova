"""Link standalone gameplay and database fixtures against their production server objects."""
import argparse
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile


def run(composed, build, scenario, extra_includes=(), world_assets=None, area_sites=None, area_output=None):
    if scenario=="cavern_footprint" and (not area_sites or not area_output):
        raise ValueError("The floor census needs --area-sites and --area-output")
    lines=(build/"build.ninja").read_text(encoding="utf-8").splitlines()
    find=lambda prefix: next(i for i,line in enumerate(lines) if line.startswith(prefix))
    server=find("build NovaServer.exe ")
    rule=lines[server].partition(": ")[2].split(" | ")[0].split()[1:]
    omit=(r"server\main.cpp.obj","Fieldcraft.cpp.obj") if scenario=="fieldcraft_recipes" else (r"server\main.cpp.obj",)
    objects=[str(build / p) for p in rule if not p.endswith(omit)]
    libs=next(s.partition(" = ")[2] for s in lines[server+1:server+12] if "LINK_LIBRARIES =" in s).split()
    if not objects or any(not Path(p).is_file() for p in objects):
        raise ValueError("The production server object set is incomplete")
    libs=[str(build / lib) if (build / lib).is_file() else lib for lib in libs]
    obj_rule=next(i for i,s in enumerate(lines) if s.startswith("build ") and r"Server.dir\src\cube\Fieldcraft.cpp.obj:" in s)
    include_row=next(s for s in lines[obj_rule+1:obj_rule+10] if "INCLUDES =" in s)
    headers=re.findall(r'-I"([^"]+)"|-I([^" ]+)',include_row)
    includes=[flag for pair in headers for flag in pair if flag] + list(map(str,extra_includes))
    fixture=Path(__file__).with_name(scenario+".cpp")
    with tempfile.TemporaryDirectory(prefix="nova-fieldcraft-") as temp:
        work=Path(temp)
        subprocess.run(["cl","/nologo","/c","/EHsc","/O2","/Gy","/MD","/std:c++17","/DNOMINMAX","/DWIN32_LEAN_AND_MEAN",
            "/DPUGIXML_WCHAR_MODE","/DCUBE_SCRIPTING=1","/DCUBE_SERVER","/I"+str(composed),"/I"+str(composed/"include"),
            *["/I"+p for p in includes],str(fixture),"/Fofixture.obj"],cwd=work,check=True)
        (work/"objects.rsp").write_text("\n".join('"'+p+'"' for p in objects+libs),encoding="utf-8")
        subprocess.run(["link","/nologo","/SUBSYSTEM:CONSOLE","/OPT:REF","fixture.obj","@objects.rsp","/OUT:fixture.exe"],cwd=work,check=True)
        shutil.copy2(build/"nova-lua.dll",work/"nova-lua.dll")
        if scenario in ("cavern_footprint","aquatic_habitat","beacon_wildlife","shore_life","fieldcraft_surface_survey","boat_socket_interval","cinder_bank","foundry_pump","shoal_recovery","sky_net_landing","earth_eruption","basin_workings","mine_counters","scar_pages","scar_crews","witness_register","pond_companion","companion_expedition","hook_and_supper","woodland_footing","red_watch","windglass_clear","guild_workshops","party_contacts","traveler_arrival","town_arrival","hamlet_gate_yards","smithy_passage","accord_pantry","working_street","household_lanes","wagon_witnesses"):
            if not world_assets:raise ValueError("The native world generator needs --world-assets")
            shutil.copyfile(Path(world_assets)/"data1.db",work/"data1.db")
        env=os.environ.copy()
        if scenario=="party_contacts" and "NOVA_JOURNEY_ARENA" in (composed/"include/cube/WollayJourneyRules.h").read_text():
            # Isolate the real Beacon Control mod from other fixtures and from
            # real player storage. This case uses its normal Lua message handlers.
            shutil.copytree(Path(world_assets)/"mods/wollay-pvp",work/"mods/wollay-pvp")
            plan=work/"party.plan"
            plan.write_text("0"*64+"\nwollay-pvp\n",encoding="ascii")
            env["NOVA_PLAN"]=str(plan)
        arguments=[str(work/"fixture.exe")]
        if scenario=="cavern_footprint":
            arguments.extend((str(area_sites.resolve()),str(area_output.resolve())))
        subprocess.run(arguments,cwd=work,env=env,check=True)


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--composed",type=Path,required=True)
    parser.add_argument("--server-build",type=Path,required=True)
    parser.add_argument("--scenario",choices=("cavern_footprint","fieldcraft_recipes","cavern_pressure","cavern_duel","legacy_layout","actor_names","inn_worksite","retired_travelers","zone_furnishing_replay","aquatic_habitat","beacon_wildlife","shore_life","fieldcraft_surface_survey","boat_socket_interval","cinder_bank","foundry_pump","shoal_recovery","sky_net_landing","earth_eruption","basin_workings","mine_counters","scar_pages","scar_crews","witness_register","pond_companion","companion_expedition","hook_and_supper","woodland_footing","red_watch","windglass_clear","guild_workshops","trail_supplies","crown_shops","party_contacts","traveler_arrival","town_arrival","hamlet_gate_yards","smithy_passage","accord_pantry","working_street","household_lanes","wagon_witnesses","cottage_and_gatehouse","workbench_and_water","pantry_islands","kneel_beside_me","skill_progression","vanilla_layout","prepared_sets","turning_the_skill_pages","guild_lessons","journey_combat","a_choice_while_downed"),default="fieldcraft_recipes")
    parser.add_argument("--world-assets",type=Path)
    parser.add_argument("--area-sites",type=Path)
    parser.add_argument("--area-output",type=Path)
    args=parser.parse_args()
    run(args.composed.resolve(),args.server_build.resolve(),args.scenario,world_assets=args.world_assets,area_sites=args.area_sites,area_output=args.area_output)
