"""Walk a disposable expedition by normal remapped controls and observed reticle focus."""
import argparse
import csv
import ctypes
import io
import json
import math
import os
from pathlib import Path
import tempfile
import time


def clock_ms():
    if os.name=="nt":
        call=ctypes.windll.kernel32.GetTickCount64
        call.restype=ctypes.c_ulonglong
        return call()
    return int(time.monotonic()*1000)


def tick(row):
    return int(row["tick_ms"])


def vector(row):
    return tuple(float(row[k]) for k in ("x","y","z"))


def shortest(degrees):
    return (degrees+180)%360-180


class Tail:
    def __init__(self,path,limit=65536):
        self.path=path
        self.limit=limit
        self.size=-1
        self.rows=[]

    def read(self):
        if not self.path.is_file():return []
        size=self.path.stat().st_size
        if size==self.size:return self.rows
        with self.path.open("rb") as f:
            header=f.readline()
            if size-self.limit>f.tell():
                f.seek(size-self.limit)
                f.readline()
            data=f.read()
        # A write can be observed between any two bytes, including newline.
        end=data.rfind(b"\n")
        if end<0:return []
        reader=csv.DictReader(io.StringIO((header+data[:end+1]).decode("utf-8","replace")),delimiter="\t",quoting=csv.QUOTE_NONE)
        self.rows=[row for row in reader if row.get("tick_ms","").isdecimal() and None not in row and None not in row.values()]
        self.size=size
        return self.rows


class Telemetry:
    def __init__(self,folder):
        self.folder=folder
        self.old=(folder/"session.json").is_file() and not (folder/"travel.tsv").exists()
        self.travel=Tail(folder/("walk.tsv" if self.old else "travel.tsv"))
        self.frames=self.travel if self.old else Tail(folder/"travel.tsv.frames.tsv")
        self.actors=Tail(folder/"travel.tsv.actors.tsv",768*1024)
        self.walk=None

    def latest(self):
        frames=self.frames.read(); positions=self.travel.read()
        if not frames or not positions:return None
        frame=frames[-1]; travel=positions[-1]
        if self.old:
            frame=dict(frame,selected_npc="0",object_zone_x="-1",object_zone_y="-1",object_index="0",map="0",
                       loaded_mesh_radius=frame["mesh_radius"])
            fast=travel
        else:
            if self.walk is None or not self.walk.path.name.startswith(travel["seed"]+"-"):
                choices=list(self.folder.glob(travel["seed"]+"-*-walk.tsv"))
                if choices:self.walk=Tail(max(choices,key=lambda p:p.stat().st_mtime_ns))
            fast_rows=self.walk.read() if self.walk else []
            fast=fast_rows[-1] if fast_rows and tick(fast_rows[-1])>=tick(travel) else travel
        return frame,travel,fast

    def subjects(self):
        rows=self.actors.read()
        if not rows:return [],0
        when=tick(rows[-1])
        origin=next((r for r in reversed(self.travel.read()) if tick(r)==when),None)
        if origin is None:return [],0
        ox,oy,oz=vector(origin)
        result=[]
        for row in reversed(rows):
            if tick(row)!=when:break
            # The native reticle can select an oath-bound patient whose HP is
            # zero and who is resting in AbilitySleep while awaiting a rescue.
            if row["kind"]=="actor" and float(row["hp"])<=0:
                if row.get("hostility")!="0" or row.get("ability")!="84":continue
            result.append(dict(row,pos=(ox+float(row["dx"]),oy+float(row["dy"]),oz+float(row["dz"]))))
        return result,when


def actual_focus(frame):
    obj=None if int(frame["object_zone_x"])<0 else ",".join(frame[k] for k in ("object_zone_x","object_zone_y","object_index"))
    return {"actor_id":frame["selected_npc"],"object_id":obj}


def select_target(subjects,kind,query,pos,pinned=None):
    matches=[row for row in subjects if row["kind"]==kind and
             (row["id"]==(pinned or query) or (not pinned and row["name_or_type"].casefold()==query.casefold()))]
    return min(matches,key=lambda row:math.dist(pos,row["pos"])) if matches else None


def movement(dx,dy,yaw):
    # GameControllerMovement rotates (0,-1) for forward and (-1,0) for right.
    a=math.radians(yaw)
    f=dx*math.sin(a)-dy*math.cos(a)
    r=-dx*math.cos(a)-dy*math.sin(a)
    result=[]
    if abs(f)>abs(r)*.414:result.append("forward" if f>0 else "back")
    if abs(r)>abs(f)*.414:result.append("right" if r>0 else "left")
    return result


class Controls:
    def __init__(self,folder):
        self.path=folder/"input.txt"
        self.sent=False
        self.history=[]

    def command(self,actions=(),duration=0,dx=0,dy=0):
        identifier=time.time_ns()
        line=f"{identifier} {duration} {dx} {dy} "+" ".join(actions)
        with tempfile.NamedTemporaryFile(mode="w",encoding="ascii",dir=self.path.parent,delete=False) as f:
            f.write(line)
            temporary=Path(f.name)
        try:
            for attempt in range(90):
                try:os.replace(temporary,self.path);break
                except PermissionError:
                    if attempt==89:raise
                    time.sleep(min(.06,.012+.002*attempt))
        finally:
            temporary.unlink(missing_ok=True)
        self.sent=True
        self.history.append({"tick_ms":clock_ms(),"id":identifier,"hold_ms":duration,"mouse":[dx,dy],"actions":list(actions)})


def describe(observation,subjects):
    frame,travel,foot=observation
    focus=actual_focus(frame)
    for key,kind in (("actor_id","actor"),("object_id","object")):
        display=next((s["name_or_type"] for s in subjects if s["kind"]==kind and s["id"]==focus[key]),None)
        if display:focus[kind]=display
    return {"world":travel["world"],"seed":travel["seed"],"tick_ms":tick(frame),"frame_age_ms":clock_ms()-tick(frame),
            "position":vector(foot),"feet_block":foot.get("feet",foot.get("feet_block",foot.get("feet_type"))),
            "grounded":foot.get("grounded"),"pitch":float(frame["pitch"]),"yaw":float(foot.get("yaw",frame["yaw"])),
            "cursor":int(frame["cursor"]),"map":int(frame["map"]),"hp":float(frame["hp"]),"focus":focus}


def wait_frame(telemetry,after,limit,stop=None):
    end=time.monotonic()+limit
    while time.monotonic()<end:
        if stop and stop():raise RuntimeError("Navigation was stopped")
        observation=telemetry.latest()
        if observation:
            frame,travel,_=observation
            # Require both files to belong to an actual fresh update. The
            # game flushes travel and then the frame table on the same tick.
            if tick(frame)>after and 0<=clock_ms()-tick(frame)<2400 and abs(tick(travel)-tick(frame))<=250:
                return observation
        time.sleep(.055)
    raise RuntimeError("Timed out waiting for a newly written matching live frame and player position")


def ready(observation,world):
    frame,travel,_=observation
    if (travel["seed"],travel["world"])!=world:raise RuntimeError("The active world changed")
    if float(frame["hp"])<=0:raise RuntimeError("The player died")
    if int(frame["cursor"]) or int(frame["map"]):raise RuntimeError("A game menu or free cursor is open")
    if clock_ms()-tick(frame)>2600:raise RuntimeError("The live frame stream stopped")


def points(args):
    if args.point:
        return [("coordinate",(args.point[0],args.point[1]))]
    if args.road_end:
        with (args.folder/"session.json").open(encoding="utf8") as f:origin=json.load(f)["origin"]
        if origin.get("kind")!="staged-road":raise ValueError("--road-end requires an observed 2.1.1 staged road session")
        segment=origin["road"]
        return [("observed road end",(float(segment["end_x"]),float(segment["end_y"])))]
    if not args.lane:return []
    with args.lane.open(encoding="utf-8",newline="") as f:
        rows=[r for r in csv.DictReader(f,delimiter="\t") if int(r["route"])==args.route]
    if args.reverse:rows.reverse()
    rows=rows[args.start_index:args.stop_index]
    if not rows:raise ValueError("No waypoints matched that lane and index range")
    return [(r["section"],(float(r["x"]),float(r["y"]))) for r in rows]


def drive(args,telemetry,control,report):
    started=clock_ms()
    expires=time.monotonic()+args.timeout
    marker=args.folder/"navigation.stop"
    began_ns=time.time_ns()
    def stopped():return marker.exists() and marker.stat().st_mtime_ns>=began_ns
    def check_time():
        if stopped():raise RuntimeError("Navigation was stopped")
        if time.monotonic()>=expires:raise RuntimeError("Navigation exceeded its time limit")
    observation=wait_frame(telemetry,started,args.fresh_timeout,stopped)
    frame,travel,foot=observation
    world=(travel["seed"],travel["world"])
    ready(observation,world)
    subject_kind="actor" if args.actor else "object"
    query=args.actor or args.object
    if query and telemetry.old:raise ValueError("The 2.1.1 comparison has no reticle identity table")
    checkpoints=[("via",tuple(coords)) for coords in getattr(args,"via",[])]+points(args)
    if not query and not checkpoints:raise ValueError("Choose a coordinate, lane, actor or object")
    if args.interact and not query:raise ValueError("Interact requires an identified actor or object")
    index=0; pinned=None; last_foot=0; last_obs=None; target=None; target_row=None
    best=float("inf"); progress=tick(foot); previous=vector(foot); stall_jump=0; last_climb_turn=0
    report["start"]=describe(observation,telemetry.subjects()[0])
    while query or index<len(checkpoints):
        check_time()
        observation=telemetry.latest()
        if not observation:raise RuntimeError("Player telemetry disappeared")
        if clock_ms()-tick(observation[0])>2400:
            control.command()
            observation=wait_frame(telemetry,tick(observation[0]),args.fresh_timeout,stopped)
        ready(observation,world)
        frame,travel,foot=observation
        if tick(foot)<=last_foot:
            time.sleep(.045);continue
        p=vector(foot)
        elapsed=max(0,tick(foot)-last_foot)*.001
        distance=math.dist(p,previous)
        if last_foot and distance>max(24,min(75,16*elapsed+8)):
            raise RuntimeError(f"Player position changed discontinuously ({distance:.1f} blocks in {elapsed:.2f} seconds)")
        previous=p;last_foot=tick(foot)
        seeking=bool(query) and index>=len(checkpoints)
        if seeking:
            actors,when=telemetry.subjects()
            if when<started or clock_ms()-when>4500:
                if last_obs is None and clock_ms()-started<args.fresh_timeout*1000:time.sleep(.075);continue
                raise RuntimeError("The actor/object snapshot is stale or has no matching position")
            last_obs=when
            target_row=select_target(actors,subject_kind,query,p,pinned)
            if not target_row:
                raise RuntimeError(f"{subject_kind} {pinned or query!r} is absent from the latest local observation")
            pinned=target_row["id"];target=target_row["pos"];name=target_row["name_or_type"]
            report["target"]={"kind":subject_kind,"id":pinned,"name_or_type":name,"observed_tick":when,"position":target}
        else:name,target=checkpoints[index]
        dx,dy=target[0]-p[0],target[1]-p[1]
        dist=math.hypot(dx,dy)
        tol=args.tolerance or (2.5 if seeking else 1.2 if index==len(checkpoints)-1 else 1.8)
        if seeking and actual_focus(frame)["actor_id" if args.actor else "object_id"]==pinned:break
        if dist<=tol:
            if not query and index==len(checkpoints)-1:
                if control.sent:control.command()
                rested=wait_frame(telemetry,max(tick(frame),clock_ms()+200),args.fresh_timeout,stopped)
                ready(rested,world)
                p=vector(rested[2])
                dist=math.hypot(target[0]-p[0],target[1]-p[1])
                if dist>tol+.15:
                    last_foot=tick(rested[2]);previous=p
                    continue
                report["checkpoints"].append({"index":index,"name":name,"tick_ms":tick(rested[2]),"position":p,"remaining":dist})
                report["finish"]=describe(rested,telemetry.subjects()[0])
                return
            report["checkpoints"].append({"index":index,"name":name,"tick_ms":last_foot,"position":p,"remaining":dist})
            if seeking:break
            index+=1;best=float("inf");progress=last_foot;stall_jump=0
            continue
        if dist<best-.30:best=dist;progress=last_foot;stall_jump=0
        stalled=last_foot-progress
        report["approach"]={"checkpoint":index,"name":name,"position":p,"target":target,"remaining":round(dist,2),
                            "stalled_ms":stalled,"feet_block":foot.get("feet",foot.get("feet_block",foot.get("feet_type")))}
        if stalled>args.stall*1000:raise RuntimeError(f"Walk stalled {dist:.2f} blocks from {name} at {p}")
        yaw=float(foot.get("yaw",frame["yaw"]))
        actions=movement(dx,dy,yaw)
        if args.climb and stalled>950:
            # Native climbing is relative to the face in front of the character.
            # Sidestepping into it with the climb button held never gains height.
            heading=math.degrees(math.atan2(dx,-dy))
            turn=shortest(heading-yaw)
            if abs(turn)>5 and last_foot-last_climb_turn>250:
                mx=round(-turn/(args.camera_speed*.005))
                control.command(["climb"],100,dx=max(-1440,min(1440,mx)))
                last_climb_turn=last_foot
                continue
            actions=["forward","climb"]
        if args.jump and stalled>2000 and last_foot-stall_jump>1400:
            actions.append("jump");stall_jump=last_foot
        # The pulse expires if the observer stalls. The next ordinary sample
        # replaces it promptly at bends, or before taking a short final step.
        duration=min(460,max(85,round((dist-tol*.65)*1000/12)))
        control.command(actions,duration)
    if control.sent:control.command()
    # Wait out movement inertia. Actor tables can update independently of the
    # faster foot-position trace. Every click is gated on a newer real frame.
    observation=wait_frame(telemetry,tick(frame),args.fresh_timeout,stopped)
    aim_offsets=(0.,0.,-.65,.65,-1.15,1.25,0.,-.35,.35)
    focus_key="actor_id" if args.actor else "object_id"
    for attempt,offset in enumerate(aim_offsets):
        check_time()
        ready(observation,world)
        frame,travel,foot=observation;p=vector(foot)
        actors,when=telemetry.subjects()
        target_row=select_target(actors,subject_kind,query,p,pinned)
        if not target_row or clock_ms()-when>4500:raise RuntimeError("The requested target left the live observation")
        target=target_row["pos"]
        focused=actual_focus(frame)[focus_key]==pinned
        if not focused and math.dist(p,target)>9:raise RuntimeError("The requested target moved out of reach")
        report["aim"].append({"tick_ms":tick(frame),"target":pinned,"position":p,"observed_target":target,"focus":actual_focus(frame)})
        if focused:
            report["confirmed_focus"]=describe(observation,actors)
            if args.interact:
                control.command(["interact"],150)
                report["interact_issued"]=True
                after=wait_frame(telemetry,max(tick(frame),clock_ms()+160),args.fresh_timeout,stopped)
                report["after_interact"]=describe(after,telemetry.subjects()[0])
            report["finish"]=report.get("after_interact",report["confirmed_focus"])
            return
        dx,dy=target[0]-p[0],target[1]-p[1]
        dz=target[2]-p[2]-args.focus_height+(args.object_height if args.object else 0)+offset
        yaw=math.degrees(math.atan2(dx,-dy))
        pitch=math.degrees(math.atan2(math.hypot(dx,dy),dz))
        gain=args.camera_speed*.005
        mx=round(-shortest(yaw-float(frame["yaw"]))/gain)
        my=round((pitch-float(frame["pitch"]))/gain)*(-1 if args.invert_y else 1)
        control.command(duration=1,dx=max(-1440,min(1440,mx)),dy=max(-720,min(720,my)))
        observation=wait_frame(telemetry,max(tick(frame),clock_ms()+300),args.fresh_timeout,stopped)
    raise RuntimeError("The game did not confirm the requested actor/object under the reticle")


def main():
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("folder",type=Path,help="Existing per-session capture directory")
    choice=cli.add_mutually_exclusive_group()
    choice.add_argument("--point",nargs=2,type=float,metavar=("X","Y"),help="Absolute game block coordinates")
    choice.add_argument("--actor",help="Exact displayed name or creature ID")
    choice.add_argument("--object",help="Numeric native object type or zoneX,zoneY,index")
    choice.add_argument("--lane",type=Path,help="An actual route queue TSV from this world")
    choice.add_argument("--road-end",action="store_true",help="Walk to the endpoint of the staged baseline road")
    cli.add_argument("--via",type=float,nargs=2,action="append",default=[],metavar=("X","Y"),
                     help="Walk these observed waypoints first, repeatable in travel order")
    cli.add_argument("--list",choices=("actors","objects"),help="List observed nearby subjects in distance order")
    cli.add_argument("--route",type=int,default=0)
    cli.add_argument("--start-index",type=int,default=0)
    cli.add_argument("--stop-index",type=int)
    cli.add_argument("--reverse",action="store_true")
    cli.add_argument("--go",action="store_true",help="Wait for active live telemetry, then send normal input")
    cli.add_argument("--interact",action="store_true",help="Tap Interact after exact reticle confirmation")
    cli.add_argument("--jump",action="store_true",help="Try normal jump for a persisting obstacle")
    cli.add_argument("--climb",action="store_true",help="Hold the normal climb control when a wall blocks progress")
    cli.add_argument("--camera-speed",type=float,default=50)
    cli.add_argument("--invert-y",action="store_true")
    cli.add_argument("--focus-height",type=float,default=1.6)
    cli.add_argument("--object-height",type=float,default=1.)
    cli.add_argument("--tolerance",type=float)
    cli.add_argument("--timeout",type=float,default=900)
    cli.add_argument("--stall",type=float,default=8)
    cli.add_argument("--fresh-timeout",type=float,default=12)
    cli.add_argument("--report",type=Path,help="Optional JSON output, including accepted focus and issued controls")
    args=cli.parse_args()
    if not args.folder.is_dir() or args.camera_speed<=0 or min(args.timeout,args.stall,args.fresh_timeout)<=0:
        cli.error("An existing capture folder and positive time/sensitivity settings are required")
    if args.tolerance is not None and args.tolerance<=0:cli.error("Tolerance must be positive")
    telemetry=Telemetry(args.folder)
    if not args.go:
        obs=telemetry.latest()
        if not obs:cli.error("No completed frame and player position in this capture")
        subjects,when=telemetry.subjects(); report=describe(obs,subjects)
        if args.actor or args.object:
            report["subject"]=select_target(subjects,"actor" if args.actor else "object",args.actor or args.object,vector(obs[2]))
            report["subject_tick"]=when
        if args.list:
            p=vector(obs[2]);kind="actor" if args.list=="actors" else "object"
            by_distance=sorted((s for s in subjects if s["kind"]==kind),key=lambda s:math.dist(p,s["pos"]))
            report["nearby"]=[{"id":s["id"],"name_or_type":s["name_or_type"],"distance":round(math.dist(p,s["pos"]),2),
                               "position":s["pos"]} for s in by_distance]
            report["subject_tick"]=when
        print(json.dumps(report,indent=2));return 0
    control=Controls(args.folder); report={"checkpoints":[],"aim":[],"interact_issued":False,"complete":False}
    task_lock=None
    try:
        if os.name=="nt":
            import msvcrt
            task_lock=(args.folder/"navigation.lock").open("a+b")
            task_lock.seek(0);msvcrt.locking(task_lock.fileno(),msvcrt.LK_NBLCK,1)
        drive(args,telemetry,control,report);report["complete"]=True
    except (RuntimeError,ValueError,OSError,KeyboardInterrupt) as error:
        report["failure"]=str(error) or "Interrupted"
        obs=telemetry.latest()
        if obs:report["last_observation"]=describe(obs,telemetry.subjects()[0])
    finally:
        if control.sent:control.command()
        if task_lock:task_lock.close()
        report["controls"]=control.history
    if args.report:
        args.report.write_text(json.dumps(report,indent=2)+"\n",encoding="utf8")
    summary={k:v for k,v in report.items() if k not in ("aim","controls","checkpoints")}
    summary.update(checkpoints=len(report["checkpoints"]),control_count=len(control.history))
    print(json.dumps(summary,indent=2))
    return 0 if report["complete"] else 2


if __name__=="__main__":
    raise SystemExit(main())
