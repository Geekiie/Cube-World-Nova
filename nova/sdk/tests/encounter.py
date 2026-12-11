"""Drive the shipped encounter through real Windows clients. Requires an announced GUI session."""
import argparse
import csv
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import time

from server_workspace import server_workspace


def install(root, game, package, probe):
    root.mkdir(parents=True, exist_ok=True)
    for f in game.iterdir():
        if f.is_file() and f.suffix.lower() in {".dat", ".db", ".plx", ".bmp", ".dll"}:
            shutil.copy2(f, root/f.name)
    for f in package.iterdir():
        if f.is_file():
            shutil.copy2(f, root/f.name)
    shutil.copytree(package/"mods", root/"mods")
    mod = root/"mods/zz-encounter-observer"
    mod.mkdir()
    (mod/"mod.json").write_text(json.dumps({"id":mod.name, "version":"1", "api":1}))
    shutil.copy2(probe, mod/"encounter_probe.dll")
    shutil.copy2(Path(__file__).with_name("encounter_probe.lua"), mod/"main.lua")
    (root/"options.cfg").write_text("fullscreen 0\nantiAliasing 0\nsoundVolume 0\nmusicVolume 0\n")
    (root/"server.cfg").write_text("341127\n")


class Session:
    def __init__(self, evidence, controls):
        self.evidence = evidence
        self.controls = controls
        self.processes = {}
        self.files = {}

    def start(self, role, root):
        frames = self.evidence/role
        frames.mkdir()
        env = dict(os.environ, NOVA_QA_ROLE=role, NOVA_QA_CONTROLS=str(self.controls))
        if role in {"client-a", "client-b"}:
            env["NOVA_VALE_CAPTURE_DIR"] = str(frames)
        log = (self.evidence/(role+".log")).open("w")
        args = [str(root/"Cube World Mod Launcher.exe")]
        if role == "server":
            args.append("--server")
        self.files[role] = log
        self.processes[role] = subprocess.Popen(args, cwd=root, env=env, stdin=subprocess.PIPE,
                                                 stdout=log, stderr=subprocess.STDOUT,
                                                 creationflags=subprocess.CREATE_NO_WINDOW)
        print("Started", role, flush=True)

    def log(self, role):
        return (self.evidence/(role+".log")).read_text(errors="replace")

    def wait(self, check, label, roles, timeout):
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            value = check()
            if value:
                print(label, flush=True)
                return value
            for role in roles:
                code = self.processes[role].poll()
                if code is not None:
                    raise RuntimeError(f"{role} exited {code} waiting for {label}\n{self.log(role)[-2500:]}")
            time.sleep(0.15)
        details = "\n".join(role + ": " + self.log(role)[-1100:] for role in roles)
        raise TimeoutError(f"Waiting for {label}\n{details}")

    def close(self):
        for role in self.processes:
            if role != "server":
                (self.controls/(role+"-stop")).touch()
        try:
            for role, proc in reversed(self.processes.items()):
                if role == "server" and proc.poll() is None:
                    try:
                        proc.stdin.write(b"q\n")
                        proc.stdin.flush()
                    except (OSError, ValueError):
                        pass
                try:
                    proc.wait(timeout=25)
                except subprocess.TimeoutExpired:
                    subprocess.run(["taskkill", "/PID", str(proc.pid), "/T", "/F"], capture_output=True)
                    proc.wait(timeout=15)
                finally:
                    proc.stdin.close()
        finally:
            for f in self.files.values():
                f.close()


STATE = re.compile(r"VALE STATE phase=(\w+) seq=(\d+) elapsed=(\d+) id=(-?\d+)")
OUTCOME = re.compile(r"VALE OUTCOME seq=(\d+) peer=(\d+) hp=([\d.]+)")
HEALTH = re.compile(r"PROBE HEALTH peer=(\d+) hp=([\d.]+)")


def states(session, role):
    return STATE.findall(session.log(role))


def matching_attack(session):
    roles = ("server", "client-a", "client-b")
    sequences = []
    common_outcomes = None
    for role in roles:
        samples = states(session, role)
        winds = {(seq, id_) for phase, seq, _, id_ in samples if phase == "windup"}
        impacts = {(seq, id_) for phase, seq, _, id_ in samples if phase == "impact"}
        sequences.append(winds & impacts)
        observed = set(OUTCOME.findall(session.log(role)))
        common_outcomes = observed if common_outcomes is None else common_outcomes & observed
    applied_outcomes = set()
    for role in roles[1:]:
        recent = {}
        for line in session.log(role).splitlines():
            delivered = OUTCOME.search(line)
            if delivered:
                seq, peer, hp = delivered.groups()
                recent[peer] = (seq, peer, hp)
            actual = HEALTH.search(line)
            if actual:
                peer, hp = actual.groups()
                event = recent.get(peer)
                if event and hp == event[2]:
                    applied_outcomes.add(event)
    for seq, warden in sorted(set.intersection(*sequences), key=lambda item:int(item[0])):
        matching = {peer: hp for n, peer, hp in common_outcomes & applied_outcomes if n == seq}
        if len(matching) == 2:
            engine_events = {}
            for role in roles[1:]:
                for peer, hp, lost, source in re.findall(
                        r"PROBE POST peer=(\d+) before=[\d.]+ after=([\d.]+) lost=([\d.]+) attacker=(-?\d+)",
                        session.log(role)):
                    if matching.get(peer) == hp and source == warden and float(lost) > 0:
                        engine_events[peer] = float(lost)
            if engine_events.keys() == matching.keys():
                return {"sequence":int(seq), "warden":int(warden), "victim_hp":matching,
                        "post_damage_event_hp_lost":engine_events}


def capture_pair(root):
    table = root/"captures.tsv"
    if not table.exists():
        return
    with table.open(encoding="utf8") as f:
        rows = list(csv.DictReader(f, delimiter="\t"))
    for wind in rows:
        if wind.get("phase") != "windup":
            continue
        for impact in rows:
            if (impact.get("phase") == "impact" and wind["id"] == impact["id"] and
                    wind["sequence"] == impact["sequence"]):
                pair = [wind, impact]
                if all(row.get("material_pixels") and int(row["triangles"]) > 0 and
                       int(row["material_pixels"]) >= 8 and (root/row["file"]).is_file()
                       for row in pair):
                    return pair


def test(args):
    game, package, evidence = args.game.resolve(), args.package.resolve(), args.evidence.resolve()
    evidence.mkdir(parents=True, exist_ok=False)
    with tempfile.TemporaryDirectory(prefix="nova-encounter-") as tmp:
        base = Path(tmp)
        controls = base/"controls"
        controls.mkdir()
        probe = base/"encounter_probe.dll"
        subprocess.run([str(package/"nova/native/Build-Native.cmd"), "client",
                        str(Path(__file__).with_name("encounter_probe.cpp").resolve()), str(probe),
                        "encounter_probe"], check=True)
        with server_workspace() as server_root:
            session = Session(evidence, controls)
            roots = {"server":server_root, **{s:base/s for s in ("client-a","client-b","mismatch")}}
            for root in roots.values():
                install(root, game, package, probe)
            (roots["mismatch"]/"mods/zz-encounter-observer/extra.txt").write_text("different pack")
            result = {}
            try:
                session.start("server", server_root)
                session.wait(lambda: "Server started" in session.log("server"), "Server ready", ["server"], 90)
                session.start("mismatch", roots["mismatch"])
                expected = "accepted=false error_screen=true message=Nova mod pack mismatch"
                session.wait(lambda: expected in session.log("mismatch"), "Mismatched pack rejected in client's connect screen",
                             ["server","mismatch"], 120)
                if session.processes["mismatch"].wait(timeout=40) != 0:
                    raise RuntimeError("Rejected client exited abnormally")
                result["mismatch"] = expected
                session.start("client-a", roots["client-a"])
                session.wait(lambda: any(p == "impact" for p, *_ in states(session, "client-a")),
                             "First client observed an authoritative impact", ["server","client-a"], 210)
                # Save the precise server frontier before creating the late client's process.
                result["last_server_state_before_late_join"] = states(session, "server")[-1]
                session.start("client-b", roots["client-b"])
                b_states = session.wait(lambda: states(session, "client-b"), "Late join received current encounter",
                                        ["server","client-a","client-b"], 160)
                result["late_client_first_state"] = b_states[0]
                if int(b_states[0][1]) < int(result["last_server_state_before_late_join"][1]):
                    raise AssertionError("Late join received an obsolete sequence")
                active = ["server","client-a","client-b"]
                result["shared_attack"] = session.wait(lambda: matching_attack(session),
                    "Both clients observed the same Warden windup, impact and both victims' actual HP",
                    active, 160)
                for role in active[1:]:
                    result[role+"_render"] = session.wait(lambda: capture_pair(evidence/role),
                        f"{role} captured the same Warden's windup and impact from the game backbuffer", active, 110)
                (controls/"client-b-hit").touch()
                session.wait(lambda: "PROBE DAMAGE FRAME SAVED" in session.log("client-b"),
                             "Actual damage display captured", active, 30)
                b_log = session.log("client-b")
                if ("PROBE DAMAGE requested=50 before=7.0 after=0.0 lost=7.0" not in b_log or
                        not re.search(r"PROBE POST peer=\d+ before=7.0000 after=0.0000 lost=7.0000", b_log)):
                    raise AssertionError("Actual health lost and post-damage event did not agree")
                shutil.copy2(controls/"client-b-damage.ppm", evidence/"damage-display.ppm")
                result["damage"] = {"requested":50, "actual_hp_lost":7, "event_value":7}
            finally:
                session.close()
                result["launcher_exit_codes"] = {s:p.returncode for s,p in session.processes.items()}
                (evidence/"observations.json").write_text(json.dumps(result, indent=2)+"\n")
            if any(result["launcher_exit_codes"].values()):
                raise RuntimeError("A launcher exited abnormally")
            print("PASS: encounter runtime checks. Inspect the recorded images to verify visible poses and HUD.", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("game", "package", "evidence"):
        parser.add_argument(name, type=Path)
    test(parser.parse_args())
