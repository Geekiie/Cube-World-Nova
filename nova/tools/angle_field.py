"""Cast, react to the native cork and play a fish using one opted-in client's normal controls."""
import argparse
import json
import math
from pathlib import Path
import time

from navigate_field import Controls, Tail, Telemetry, clock_ms, shortest, tick, wait_frame
from playtest_ui import Client


def point(controls,telemetry,yaw,pitch):
    observation=wait_frame(telemetry,clock_ms()-1250,35)
    frame=observation[0]
    if int(frame["cursor"]) or float(frame["hp"])<=0:
        raise RuntimeError("A living player with the game cursor closed is required")
    for _ in range(3):
        dx=round(-shortest(yaw-float(frame["yaw"]))/.25)
        dy=round((pitch-float(frame["pitch"]))/.25)
        if abs(dx)<=4 and abs(dy)<=4:
            return {"yaw":float(frame["yaw"]),"pitch":float(frame["pitch"])}
        controls.command(duration=1,dx=dx,dy=dy)
        frame=wait_frame(telemetry,max(tick(frame),clock_ms()+600),35)[0]
    if abs(shortest(yaw-float(frame["yaw"])))>1 or abs(pitch-float(frame["pitch"]))>1:
        raise RuntimeError("The rendered camera did not settle on the intended cast")
    return {"yaw":float(frame["yaw"]),"pitch":float(frame["pitch"])}


def trip(args,report):
    controls=Controls(args.folder)
    telemetry=Telemetry(args.folder)
    line=Tail((getattr(args,"authority",None) or args.folder)/"travel.tsv.angling.tsv")
    try:
        report["aim"]=point(controls,telemetry,args.yaw,args.pitch)
        requested=getattr(args,"fish",None)
        targets=None
        if requested:
            subjects,_=telemetry.subjects()
            targets={actor["id"] for actor in subjects if actor["kind"]=="actor" and actor["name_or_type"].casefold()==requested.casefold()}
            if not targets:raise RuntimeError("The requested fish is absent from the observed local school")
            report["observed_school"]=sorted(targets)
        if getattr(args,"launch_net",False):
            end=time.monotonic()+3
            while time.monotonic()<end:
                foot=telemetry.latest()[2]
                if foot.get("grounded")=="1" and clock_ms()-tick(foot)<1100:break
                time.sleep(.035)
            else:raise RuntimeError("Begin the glider approach on a measured launch ledge")
            if not getattr(args,"open_wing",False):
                Client(args.folder/"ui.txt",20).command("key","G")
            controls.command(["jump","forward"] if getattr(args,"flying_start",False) else ["jump"],320)
            limit=time.monotonic()+3
            while time.monotonic()<limit:
                live=telemetry.latest()[2]
                if tick(live)>tick(foot) and live.get("grounded")=="0":
                    report["airborne_launch"]=live
                    break
                time.sleep(.025)
            else:raise RuntimeError("The jump never took the angler off the ledge")
        started=clock_ms()
        controls.command(["angle","forward"] if getattr(args,"flying_start",False) else ["angle"],150)
        seen=started-1
        deadline=time.monotonic()+args.seconds
        last_input=started
        last_sweep=started
        alternate=False
        paying_out=False
        last_sample=None
        moored=False
        events=set()
        while time.monotonic()<deadline:
            rows=[row for row in line.read() if row["player"]==args.player and tick(row)>seen]
            if not rows:
                if clock_ms()-started>7500 and not events:raise RuntimeError("No cast reached a valid habitat")
                time.sleep(.045)
                continue
            seen=max(map(tick,rows))
            for row in rows:
                event=row["event"]
                if event not in events:
                    events.add(event);report["stages"].append(row)
                if event=="landed":return
                if event in ("released","line-broke"):raise RuntimeError("The line ended at "+event)
            row=rows[-1]
            now=clock_ms()
            if now-last_input<145:continue
            actions=[]
            if int(row["hooked"]):
                # An airborne mesh closes around the fish by itself after the tug.
                # Hold the flight path while the pilot draws the hoop to the harness.
                if row.get("net")=="1" and getattr(args,"launch_net",False):
                    continue
                if getattr(args,"moor_on_hook",False) and not moored:
                    # Lower the native anchor with Shift+G only after the drifting
                    # vessel has attracted the fish and the tug is confirmed.
                    controls.command(["shift"],700)
                    time.sleep(.15)
                    Client(args.folder/"ui.txt",12).command("key","G")
                    time.sleep(.14)
                    controls.command()
                    moored=True
                    report["anchored_after_hook"]=row
                observation=telemetry.latest()
                if not observation:continue
                # A drifting boat or gliding angler moves throughout a fight.
                feet=tuple(float(observation[2][k]) for k in ("x","y","z"))
                strain=float(row["strain"])
                # Start paying out while the meter is climbing and give a surging
                # fish some slack before taking another turn of the reel.
                separation=math.dist(feet,tuple(float(row[k]) for k in ("lure_x","lure_y","lure_z")))
                expected=strain
                if last_sample and tick(row)>last_sample[0]:
                    expected+=max(0,strain-last_sample[1])*min(2,290/(tick(row)-last_sample[0]))
                last_sample=(tick(row),strain)
                if expected>.64 or separation-float(row["line_blocks"])>3.2:paying_out=True
                elif strain<.35:paying_out=False
                actions=["shift","angle"] if paying_out else ["angle"]
                # Lowering the rod / changing its direction at the bank restores a working
                # bend when a tired fish is holding beneath the rod tip.
                stamina=float(row["stamina"])
                tired=stamina<.38 and strain<.14
                if (stamina<.18 or tired) and now-last_sweep>=1600:
                    current=float(observation[0]["yaw"])
                    alternate=not alternate
                    target=args.yaw+(104 if alternate else -95)
                    if stamina<.18:
                        dx=float(row["lure_x"])-feet[0]
                        dy=float(row["lure_y"])-feet[1]
                        if dx*dx+dy*dy>.1:
                            target=math.degrees(math.atan2(dx,-dy))
                        else:target=args.yaw
                    dx=round(-shortest(target-current)/.25)
                    controls.command(actions,390,dx=dx)
                    last_sweep=now
                    last_input=now
                    continue
            elif (int(row["biting"]) and int(row["bite_age_ms"])>=160 and
                  (targets is None or row["biting"] in targets)):
                actions=["angle"]
            elif args.sink>0 and int(row["line_age_ms"])<args.sink:
                actions=["shift","angle"]
            if getattr(args,"flying_start",False) and not int(row["hooked"]) and now-started<850:
                actions.append("forward")
            if actions:
                controls.command(actions,260);last_input=now
        raise RuntimeError("The allotted fishing time elapsed")
    finally:
        controls.command()
        report["controls"]=controls.history


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("folder",type=Path)
    p.add_argument("--yaw",type=float,required=True)
    p.add_argument("--pitch",type=float,required=True)
    p.add_argument("--sink",type=int,default=0,help="Feed the line for this many milliseconds after casting")
    p.add_argument("--launch-net",action="store_true",help="Open a folded, equipped glider on a ledge, jump, then cast once airborne")
    p.add_argument("--moor-on-hook",action="store_true",help="Lower the deployed boat anchor after an offshore fish is hooked")
    p.add_argument("--flying-start",action="store_true",help="Hold normal forward movement during glider launch and the first sweep")
    p.add_argument("--open-wing",action="store_true",help="Begin a flying start with the glider already unfolded")
    p.add_argument("--fish",help="Strike only a fish identified by name in the observed local school")
    p.add_argument("--seconds",type=float,default=100)
    p.add_argument("--player",default="1")
    p.add_argument("--authority",type=Path,help="Read server angling cues while replaying the selected client controls")
    p.add_argument("--go",action="store_true",required=True)
    p.add_argument("--report",type=Path,required=True)
    args=p.parse_args()
    if not args.folder.is_dir() or not 0<args.pitch<180 or args.seconds<=0 or args.sink<0:
        p.error("Choose an existing capture directory and a valid aim/duration")
    report={"stages":[]}
    try:
        import msvcrt
        with (args.folder/"navigation.lock").open("a+b") as task_lock:
            task_lock.seek(0);msvcrt.locking(task_lock.fileno(),msvcrt.LK_NBLCK,1)
            trip(args,report)
        report["landed"]=True
    except (OSError,RuntimeError,ValueError,KeyboardInterrupt) as err:
        report["landed"]=False;report["error"]=str(err)
    args.report.write_text(json.dumps(report,indent=2)+"\n",encoding="utf8")
    print(json.dumps({"landed":report["landed"],"events":[r["event"] for r in report["stages"]],"error":report.get("error")}))
    return 0 if report["landed"] else 2


if __name__=="__main__":raise SystemExit(main())
